#include "TestFramework.h"
#include <random>

#include "PRSim/PRBots.h"
#include "PRSim/PRReplay.h"

using namespace PRSim;

namespace
{
MatchConfig Race() { MatchConfig C; C.Seed = kRaceSeed; C.Mode = MatchMode::TimeAttack; C.Difficulty = 0.35; return C; }

// Slot 0 digerakkan satu sumber input (bot saat merekam, rekaman saat memutar); sisanya bot biasa.
template <class Source> double Drive(Source&& Slot0)
{
    MatchSim Sim(Race());
    std::vector<Bot> Bots;
    for (int I = 0; I < 5; ++I) { Sim.AddPlayer(I, I == 4 ? PlayerRole::Guard : PlayerRole::Carrier); Bots.emplace_back(I, 0.8, kRaceSeed); }
    for (int Tick = 0; Tick < 60 * 600 && Sim.GetPhase() != MatchPhase::Finished; ++Tick)
    {
        for (int I = 1; I < 5; ++I)
        {
            const BotCommand K = Bots[static_cast<size_t>(I)].Think(1.0 / 60.0, Sim, 0);
            Sim.SetInput(I, K.Input);
            if (K.Grab >= 0) { Sim.RequestGrab(I, K.Grab); }
            if (K.bRelease) { Sim.RequestRelease(I); }
            if (K.bCallout) { Sim.RequestCallout(I); }
        }
        if (!Slot0(Sim, Bots[0])) { break; }
        Sim.Step(1.0 / 60.0);
    }
    return Sim.GetPhase() == MatchPhase::Finished ? Sim.GetRace().Total : -1.0;
}
void Apply(MatchSim& Sim, const ReplayRequest& R)
{
    if (R.Act == ReplayAct::Grab) { Sim.RequestGrab(0, R.Value); }
    else if (R.Act == ReplayAct::Release) { Sim.RequestRelease(0); }
    else { Sim.RequestCallout(0); }
}
} // namespace

PR_TEST(Rekaman_DiputarUlangSampaiAngkaTerakhir)
{
    ReplayTape Tape(ReplayHead{0, 5, 1, false});
    const double Played = Drive([&](MatchSim& Sim, Bot& B)
    {
        const BotCommand K = B.Think(1.0 / 60.0, Sim, 0);
        const auto Ask = [&](ReplayAct Act, int Value) { const ReplayRequest R{Act, Value}; Tape.Request(R); Apply(Sim, R); };
        if (K.Grab >= 0) { Ask(ReplayAct::Grab, K.Grab); }
        if (K.bRelease) { Ask(ReplayAct::Release, -1); }
        if (K.bCallout) { Ask(ReplayAct::Callout, -1); }
        const PlayerInput In = ReplayTape::Rounded(K.Input);
        Tape.Step(In);
        Sim.SetInput(0, In);
        return true;
    });
    EXPECT_TRUE(Played > 0.0 && Tape.IsValid());
    const std::vector<std::uint8_t> Bytes = Tape.Bytes();
    ReplayReader Reader(Bytes.data(), Bytes.size());
    std::vector<ReplayRequest> Requests;
    const double Again = Drive([&](MatchSim& Sim, Bot&)
    {
        PlayerInput In;
        if (!Reader.Next(Requests, In)) { return false; }
        for (const ReplayRequest& R : Requests) { Apply(Sim, R); }
        Sim.SetInput(0, In);
        return true;
    });
    std::printf("    waktu %.6f dan %.6f, %zu byte\n", Played, Again, Bytes.size());
    EXPECT_TRUE(Again == Played);
    EXPECT_LT(double(Bytes.size()), double(kMaxReplayBytes));
    PlayerInput Rest;
    EXPECT_TRUE(!Reader.Next(Requests, Rest) && Reader.IsValid());
}

PR_TEST(Rekaman_BolakBalikDanDipadatkan)
{
    ReplayTape Tape(ReplayHead{3, 8, 2, true});
    std::vector<PlayerInput> Sent;
    std::mt19937 Rng(4);
    std::uniform_real_distribution<double> Any(-1.4, 1.4);
    PlayerInput In;
    for (int I = 0; I < 4000; ++I)
    {
        if (I % 40 == 0) { In.Move = {Any(Rng), Any(Rng), 0.0}; In.Lift = Any(Rng); In.Turn = I % 80 ? 1.0 : 0.0; In.bBrace = I % 3 == 0; In.bInteract = I % 5 == 0; In.bPush = I % 7 == 0; }
        if (I == 1000) { Tape.Request({ReplayAct::Grab, 9}); Tape.Request({ReplayAct::Callout, -1}); }
        Sent.push_back(ReplayTape::Rounded(In));
        Tape.Step(Sent.back());
    }
    const auto Bytes = Tape.Bytes();
    EXPECT_LT(double(Bytes.size()), 900.0);
    ReplayReader Reader(Bytes.data(), Bytes.size());
    EXPECT_TRUE(Reader.GetHead().Level == 3 && Reader.GetHead().Team == 8 && Reader.GetHead().Tier == 2 && Reader.GetHead().bGuard);
    std::vector<ReplayRequest> Requests;
    PlayerInput Out;
    bool bSame = true;
    for (int I = 0; I < 4000; ++I)
    {
        EXPECT_TRUE(Reader.Next(Requests, Out));
        const PlayerInput& Want = Sent[static_cast<size_t>(I)];
        bSame = bSame && Out.Move.X == Want.Move.X && Out.Move.Y == Want.Move.Y && Out.Lift == Want.Lift && Out.Turn == Want.Turn && Out.bBrace == Want.bBrace && Out.bInteract == Want.bInteract && Out.bPush == Want.bPush;
        if (I == 1000) { EXPECT_TRUE(Requests.size() == 2 && Requests[0].Value == 9 && Requests[1].Act == ReplayAct::Callout); } else { EXPECT_TRUE(Requests.empty()); }
    }
    EXPECT_TRUE(bSame);
    EXPECT_TRUE(!Reader.Next(Requests, Out) && Reader.IsValid());
}

PR_TEST(Rekaman_RusakAtauTerlaluPanjangDitolak)
{
    ReplayTape Tape(ReplayHead{});
    PlayerInput In;
    for (int I = 0; I < 300; ++I) { In.Lift = I % 50 / 50.0; Tape.Step(ReplayTape::Rounded(In)); }
    const auto Good = Tape.Bytes();
    const auto Read = [](const std::vector<std::uint8_t>& B) { ReplayReader R(B.data(), B.size()); std::vector<ReplayRequest> Q; PlayerInput P; int N = 0; while (R.Next(Q, P)) { ++N; } return R.IsValid() ? N : -1; };
    EXPECT_TRUE(Read(Good) == 300);
    for (size_t N = 0; N < Good.size(); ++N) { EXPECT_TRUE(Read(std::vector<std::uint8_t>(Good.begin(), Good.begin() + static_cast<std::ptrdiff_t>(N))) == -1); } // terpotong
    std::vector<std::uint8_t> Extra = Good; Extra.push_back(0); EXPECT_TRUE(Read(Extra) == -1);
    const std::vector<std::uint8_t> Bad[] = {{2, 0, 5, 1, 0, 255}, {1, 9, 5, 1, 0, 255}, {1, 0, 3, 1, 0, 255}, {1, 0, 9, 1, 0, 255}, {1, 0, 5, 0, 0, 255}, {1, 0, 5, 1, 2, 255},
        {1, 0, 5, 1, 0, 128, 255}, {1, 0, 5, 1, 0, 130, 101, 255}, {1, 0, 5, 1, 0, 136, 8, 255}, {1, 0, 5, 1, 0, 200, 255}, {1, 0, 5, 1, 0, 160}};
    for (const auto& B : Bad) { EXPECT_TRUE(Read(B) == -1); }
    std::mt19937 Rng(9);
    for (int I = 0; I < 20000; ++I) { auto B = Good; for (int K = 0; K < 3; ++K) { B[Rng() % B.size()] = static_cast<std::uint8_t>(Rng()); } Read(B); } // tidak boleh macet atau membaca di luar batas
    std::vector<std::uint8_t> Long = {1, 0, 5, 1, 0}; Long.insert(Long.end(), 500, 127); Long.push_back(255); EXPECT_TRUE(Read(Long) == -1); // lebih dari 15 menit
    ReplayTape Slow(ReplayHead{}); for (int I = 0; I <= kMaxReplayTicks; ++I) { Slow.Step(PlayerInput()); } EXPECT_TRUE(!Slow.IsValid());
    ReplayTape Busy(ReplayHead{}); for (int I = 0; I < kMaxReplayTicks; ++I) { In.Move = {I % 2 ? 0.5 : -0.5, I % 3 / 3.0, 0.0}; In.Lift = I % 2; In.Turn = I % 2; In.bBrace = I % 2; Busy.Step(In); }
    EXPECT_TRUE(!Busy.IsValid() && Busy.Bytes().size() <= kMaxReplayBytes);
}
