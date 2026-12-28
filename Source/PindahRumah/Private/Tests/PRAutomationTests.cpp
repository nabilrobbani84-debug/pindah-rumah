#include "Misc/AutomationTest.h"

#include "Framework/PRGameInstance.h"
#include "Framework/PRNetTypes.h"
#include "PRCommon.h"
#include "PRSim/PRBots.h"
#include "PRSim/PRMatch.h"
#include "PRSim/PRNet.h"

#if WITH_DEV_AUTOMATION_TESTS

// Aturan permainan diuji lengkap di Tests/Standalone. Di sini hanya hal yang baru muncul setelah
// inti dikompilasi UnrealBuildTool dan dibungkus tipe Unreal.
namespace
{
constexpr EAutomationTestFlags kFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPRMatchCompletesTest, "PindahRumah.Core.MatchCompletes", kFlags)
bool FPRMatchCompletesTest::RunTest(const FString& Parameters)
{
    PRSim::MatchConfig Config;
    Config.Seed = 11;
    PRSim::MatchSim Sim(Config);
    std::vector<PRSim::Bot> Bots;
    for (int32 I = 0; I < 4; ++I)
    {
        Sim.AddPlayer(I, I == 0 ? PRSim::PlayerRole::Guard : PRSim::PlayerRole::Carrier);
        Bots.emplace_back(I, 0.9, 5 + I);
    }
    for (int32 Tick = 0; Tick < 60 * 600 && Sim.GetPhase() != PRSim::MatchPhase::Finished; ++Tick)
    {
        for (int32 I = 0; I < 4; ++I)
        {
            const PRSim::BotCommand Command = Bots[I].Think(1.0 / 60.0, Sim);
            Sim.SetInput(I, Command.Input);
            if (Command.Grab >= 0) { Sim.RequestGrab(I, Command.Grab); }
            if (Command.bRelease) { Sim.RequestRelease(I); }
            if (Command.bCallout) { Sim.RequestCallout(I); }
        }
        Sim.Step(1.0 / 60.0);
    }
    TestTrue(TEXT("Empat bot menyelesaikan Level 01"), Sim.GetPhase() == PRSim::MatchPhase::Finished);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPRSnapshotTest, "PindahRumah.Net.SnapshotRoundTrip", kFlags)
bool FPRSnapshotTest::RunTest(const FString& Parameters)
{
    PRSim::MatchSim Sim;
    Sim.AddPlayer(3, PRSim::PlayerRole::Carrier);
    const std::vector<std::uint8_t> Encoded = PRSim::EncodeSnapshot(PRSim::CaptureSnapshot(Sim));
    TestTrue(TEXT("Muat dalam FPRNetSnapshot"), Encoded.size() <= static_cast<size_t>(FPRNetSnapshot::MaxBytes));

    FPRNetSnapshot Sent;
    Sent.MatchId = 7;
    Sent.Bytes = TArray<uint8>(Encoded.data(), static_cast<int32>(Encoded.size()));
    bool bOk = false;
    FBitWriter Writer(8 * 1024);
    Sent.NetSerialize(Writer, nullptr, bOk);
    TestTrue(TEXT("Tulis"), bOk);
    FBitReader Reader(Writer.GetData(), Writer.GetNumBits());
    FPRNetSnapshot Received;
    Received.NetSerialize(Reader, nullptr, bOk);
    TestTrue(TEXT("Baca"), bOk);
    TestTrue(TEXT("Isi sama"), Received == Sent);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPRJoinOptionsTest, "PindahRumah.Session.NameEncoding", kFlags)
bool FPRJoinOptionsTest::RunTest(const FString& Parameters)
{
    // Nama tidak boleh menyelipkan opsi URL.
    const FString Name = TEXT("Besse?PRToken=x é");
    const FString Hex = UPRGameInstance::HexEncode(Name);
    TestFalse(TEXT("Tanpa pemisah opsi"), Hex.Contains(TEXT("?")));
    TestTrue(TEXT("Kembali utuh"), UPRGameInstance::HexDecode(Hex) == Name);
    TestTrue(TEXT("Masukan rusak ditolak"), UPRGameInstance::HexDecode(TEXT("zz")).IsEmpty());
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPRTextTest, "PindahRumah.Text.TablesLoaded", kFlags)
bool FPRTextTest::RunTest(const FString& Parameters)
{
    for (const TCHAR* Key : {TEXT("Game.Tagline"), TEXT("Lobby.Hint"), TEXT("Tutorial.Lift")})
    {
        const FString Value = PR::Text(Key).ToString();
        TestFalse(Key, Value.IsEmpty() || Value.Contains(TEXT("MISSING")));
    }
    return true;
}

#endif
