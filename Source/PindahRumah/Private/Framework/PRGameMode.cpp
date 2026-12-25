#include "Framework/PRGameMode.h"

#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/HUD.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

#include "Actors/PRCharacter.h"
#include "Framework/PRGameInstance.h"
#include "Framework/PRGameState.h"
#include "Framework/PRGameUserSettings.h"
#include "Framework/PRMatchComponent.h"
#include "Framework/PRPlayerController.h"
#include "Framework/PRPlayerState.h"
#include "PRCommon.h"

namespace
{
FString JoinErrorKey(PRSim::JoinError Error)
{
    switch (Error)
    {
    case PRSim::JoinError::Full: return TEXT("Error.Full");
    case PRSim::JoinError::InvalidName: return TEXT("Error.InvalidName");
    case PRSim::JoinError::InvalidToken: return TEXT("Error.InvalidToken");
    case PRSim::JoinError::MatchRunning: return TEXT("Error.MatchRunning");
    default: return FString();
    }
}
std::string OptionName(const FString& Options)
{
    return std::string(TCHAR_TO_UTF8(*UPRGameInstance::HexDecode(UGameplayStatics::ParseOption(Options, TEXT("PRName")))));
}
std::string OptionToken(const FString& Options)
{
    return std::string(TCHAR_TO_UTF8(*UGameplayStatics::ParseOption(Options, TEXT("PRToken"))));
}
}

APRGameMode::APRGameMode()
{
    PrimaryActorTick.bCanEverTick = true;
    GameStateClass = APRGameState::StaticClass();
    PlayerControllerClass = APRPlayerController::StaticClass();
    PlayerStateClass = APRPlayerState::StaticClass();
    DefaultPawnClass = APRCharacter::StaticClass();
    HUDClass = AHUD::StaticClass(); // hanya untuk teks pr.Debug; HUD pemain memakai Slate
    // Pawn baru dibuat saat pertandingan mulai, bukan saat pemain masuk lobi.
    bStartPlayersAsSpectators = true;
    Match = CreateDefaultSubobject<UPRMatchComponent>(TEXT("Match"));
}

void APRGameMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
    Super::InitGame(MapName, Options, ErrorMessage);
    bPractice = UGameplayStatics::HasOption(Options, TEXT("PRPractice"));
    bMenuWorld = GetNetMode() == NM_Standalone && !bPractice && !UGameplayStatics::HasOption(Options, TEXT("listen"));
    FParse::Value(FCommandLine::Get(), TEXT("PRAutoStart="), AutoStartPlayers);
}

void APRGameMode::PreLogin(const FString& Options, const FString& Address, const FUniqueNetIdRepl& UniqueId, FString& ErrorMessage)
{
    Super::PreLogin(Options, Address, UniqueId, ErrorMessage);
    if (ErrorMessage.IsEmpty()) { ErrorMessage = JoinErrorKey(Lobby.CanJoin(OptionName(Options), OptionToken(Options))); }
}

FString APRGameMode::InitNewPlayer(APlayerController* NewPlayerController, const FUniqueNetIdRepl& UniqueId, const FString& Options, const FString& Portal)
{
    FString Error = Super::InitNewPlayer(NewPlayerController, UniqueId, Options, Portal);
    if (!Error.IsEmpty() || bMenuWorld) { return Error; }
    std::string Name = OptionName(Options);
    std::string Token = OptionToken(Options);
    // Pemain lokal yang membuka level langsung dari editor belum punya opsi; beri nilai aman.
    if (NewPlayerController->IsLocalController() && Token.empty()) { Token = "lokal"; }
    if (NewPlayerController->IsLocalController() && PRSim::Session::SanitizeName(Name).empty()) { Name = "Pemain"; }
    const PRSim::JoinResult Result = Lobby.Join(Name, Token);
    if (Result.Error != PRSim::JoinError::None) { return JoinErrorKey(Result.Error); }
    if (APRPlayerState* State = NewPlayerController->GetPlayerState<APRPlayerState>())
    {
        State->Slot = static_cast<int8>(Result.Slot);
        State->SetPlayerName(UTF8_TO_TCHAR(Lobby.GetSlots()[Result.Slot].Name.c_str()));
    }
    UE_LOG(LogPindahRumah, Display, TEXT("Pemain masuk slot %d%s"), Result.Slot, Result.bReconnected ? TEXT(" (sambung ulang)") : TEXT(""));
    return Error;
}

void APRGameMode::HandleStartingNewPlayer_Implementation(APlayerController* NewPlayer)
{
    Super::HandleStartingNewPlayer_Implementation(NewPlayer);
    const int32 Slot = SlotOf(NewPlayer);
    // Kembali di tengah pertandingan: ambil alih lagi dari bot pengganti.
    if (Slot >= 0 && Match->IsRunning() && Match->GetSim()->FindPlayer(Slot))
    {
        Match->SetBot(Slot, false);
        GiveHumanPawn(NewPlayer, Slot);
    }
}

void APRGameMode::Logout(AController* Exiting)
{
    const int32 Slot = SlotOf(Exiting);
    if (Slot >= 0 && !GetWorld()->bIsTearingDown)
    {
        Lobby.Disconnect(Slot);
        if (Match->IsRunning())
        {
            Match->SetPawn(Slot, nullptr);
            Match->SetBot(Slot, true);
        }
        UE_LOG(LogPindahRumah, Display, TEXT("Slot %d terputus"), Slot);
    }
    Super::Logout(Exiting);
}

void APRGameMode::BeginPlay()
{
    Super::BeginPlay();
    APRGameState* State = GetPRGameState();
    if (const UPRGameUserSettings* Settings = UPRGameUserSettings::Get())
    {
        State->UnlockedTier = static_cast<uint8>(FMath::Clamp(Settings->UnlockedTier, 1, 3));
    }
    State->bFillBots = bPractice;
    Match->ShowIdle();
    SyncState();
}

int32 APRGameMode::SlotOf(const AController* Controller)
{
    const APRPlayerState* State = Controller ? Controller->GetPlayerState<APRPlayerState>() : nullptr;
    return State ? State->Slot : -1;
}
APRGameState* APRGameMode::GetPRGameState() const { return GetGameState<APRGameState>(); }

bool APRGameMode::IsHost(const APRPlayerController* Player) const
{
    const int32 Slot = SlotOf(Player);
    return Slot >= 0 && Lobby.GetSlots()[Slot].bHost;
}

APRPlayerController* APRGameMode::FindController(int32 Slot) const
{
    for (TActorIterator<APRPlayerController> It(GetWorld()); It; ++It)
    {
        if (SlotOf(*It) == Slot) { return *It; }
    }
    return nullptr;
}

void APRGameMode::SelectCharacter(const APRPlayerController* Player, int32 Character) { Lobby.SelectCharacter(SlotOf(Player), Character); }
void APRGameMode::SetWantsGuard(const APRPlayerController* Player, bool bWants) { Lobby.SetWantsGuard(SlotOf(Player), bWants); }
void APRGameMode::SetReady(const APRPlayerController* Player, bool bReady) { Lobby.SetReady(SlotOf(Player), bReady); }
void APRGameMode::SetFillBots(const APRPlayerController* Player, bool bFill) { if (IsHost(Player)) { GetPRGameState()->bFillBots = bFill; } }

void APRGameMode::SetTier(const APRPlayerController* Player, int32 Tier)
{
    APRGameState* State = GetPRGameState();
    if (IsHost(Player) && Lobby.GetPhase() == PRSim::SessionPhase::Lobby) { State->Tier = static_cast<uint8>(FMath::Clamp(Tier, 1, static_cast<int32>(State->UnlockedTier))); }
}

void APRGameMode::RequestStart(const APRPlayerController* Player)
{
    Lobby.MinPlayersToStart = GetPRGameState()->bFillBots ? 1 : PRSim::kMinPlayers;
    Lobby.RequestStart(SlotOf(Player));
}

void APRGameMode::RequestLobby(const APRPlayerController* Player)
{
    if (!IsHost(Player) || Lobby.GetPhase() != PRSim::SessionPhase::Results) { return; }
    Match->StopMatch();
    for (TActorIterator<APRCharacter> It(GetWorld()); It; ++It) { It->Destroy(); }
    Lobby.ReturnToLobby();
    Match->ShowIdle();
}

void APRGameMode::SetAutopilot(const APRPlayerController* Player, bool bAuto)
{
#if !UE_BUILD_SHIPPING
    const int32 Slot = SlotOf(Player);
    if (Slot >= 0 && Match->IsRunning()) { Match->SetBot(Slot, bAuto); }
#endif
}

void APRGameMode::GiveHumanPawn(APlayerController* Controller, int32 Slot)
{
    const PRSim::MatchPlayer* Player = Match->GetSim()->FindPlayer(Slot);
    if (!Player) { return; }
    for (TActorIterator<APRCharacter> It(GetWorld()); It; ++It) { if (It->GetSlot() == Slot) { It->Destroy(); } }
    RestartPlayerAtTransform(Controller, FTransform(FRotator::ZeroRotator, PR::ToCm(Player->Pos) + FVector(0.0, 0.0, APRCharacter::HalfHeight)));
    if (APRCharacter* Pawn = Cast<APRCharacter>(Controller->GetPawn()))
    {
        Pawn->SetSlot(Slot);
        Match->SetPawn(Slot, Pawn);
    }
}

void APRGameMode::EnsureBotPawns()
{
    for (int32 Slot = 0; Slot < PRSim::kMaxPlayers; ++Slot)
    {
        const PRSim::MatchPlayer* Player = Match->GetSim()->FindPlayer(Slot);
        if (!Player || !Match->IsBot(Slot) || FindController(Slot)) { continue; }
        bool bHasPawn = false;
        for (TActorIterator<APRCharacter> It(GetWorld()); It; ++It) { bHasPawn |= It->GetSlot() == Slot && !It->IsActorBeingDestroyed(); }
        if (bHasPawn) { continue; }
        FActorSpawnParameters Params;
        Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        const FTransform Where(PR::ToCm(Player->Pos) + FVector(0.0, 0.0, APRCharacter::HalfHeight));
        if (APRCharacter* Pawn = GetWorld()->SpawnActor<APRCharacter>(APRCharacter::StaticClass(), Where, Params))
        {
            Pawn->SetSlot(Slot);
            Match->SetPawn(Slot, Pawn);
        }
    }
}

void APRGameMode::StartMatch()
{
    const APRGameState* State = GetPRGameState();
    const float Difficulty = State->Tier == 1 ? 0.35f : State->Tier == 2 ? 0.60f : 0.85f;
    Match->BeginMatch(static_cast<uint64>(FMath::Rand()) + 1, Difficulty);
    bool bHasGuard = false;
    int32 Team = 0;
    const auto& Members = Lobby.GetSlots();
    bool bGuardWanted = false;
    for (const PRSim::SessionSlot& Member : Members) { bGuardWanted |= Member.bUsed && Member.bWantsGuard; }
    // Slot yang dipakai manusia dulu, lalu bot mengisi sisanya bila host memintanya.
    const bool bSoloCarrier = State->bFillBots && Lobby.NumUsed() == 1 && !bGuardWanted;
    for (int32 Slot = 0; Slot < PRSim::kMaxPlayers; ++Slot)
    {
        if (!Members[Slot].bUsed) { continue; }
        // Pemain tunggal hanya menjadi penjaga bila memintanya; bot mengambil peran yang kosong.
        const PRSim::PlayerRole TeamRole = bSoloCarrier ? PRSim::PlayerRole::Carrier : Members[Slot].Role;
        Match->AddSlot(Slot, TeamRole, !Members[Slot].bConnected);
        bHasGuard |= TeamRole == PRSim::PlayerRole::Guard;
        ++Team;
    }
    for (int32 Slot = 0; Slot < PRSim::kMaxPlayers && State->bFillBots && Team < BotTeamSize; ++Slot)
    {
        if (Members[Slot].bUsed) { continue; }
        Match->AddSlot(Slot, bHasGuard ? PRSim::PlayerRole::Carrier : PRSim::PlayerRole::Guard, true);
        bHasGuard = true;
        ++Team;
    }
    for (int32 Slot = 0; Slot < PRSim::kMaxPlayers; ++Slot)
    {
        if (APRPlayerController* Controller = FindController(Slot)) { GiveHumanPawn(Controller, Slot); }
    }
    FinishDelay = -1.0;
    UE_LOG(LogPindahRumah, Display, TEXT("Pertandingan mulai: %d pemain, tantangan %d"), Team, State->Tier);
}

void APRGameMode::FinishMatch()
{
    APRGameState* State = GetPRGameState();
    const PRSim::MatchSim& Sim = *Match->GetSim();
    const PRSim::ScoreCard& Card = Sim.GetScore();
    FPRScore Score;
    Score.Time = Card.Time;
    Score.House = Card.House;
    Score.Furniture = Card.Furniture;
    Score.Grandma = Card.Grandma;
    Score.Teamwork = Card.Teamwork;
    Score.Total = Card.Total;
    Score.Stars = Card.Stars;
    Score.bNextUnlocked = Card.bNextUnlocked;
    Score.Seconds = static_cast<float>(Sim.GetStats().Time);
    State->Score = Score;
    if (Card.bNextUnlocked && State->Tier >= State->UnlockedTier && State->UnlockedTier < 3)
    {
        ++State->UnlockedTier;
        if (UPRGameUserSettings* Settings = UPRGameUserSettings::Get())
        {
            Settings->UnlockedTier = State->UnlockedTier;
            Settings->SaveSettings();
        }
    }
    Lobby.FinishMatch();
    UE_LOG(LogPindahRumah, Display, TEXT("PR_RESULT total=%d bintang=%d waktu=%.1f"), Score.Total, Score.Stars, Score.Seconds);
}

void APRGameMode::SyncState()
{
    APRGameState* State = GetPRGameState();
    if (!State) { return; }
    const PRSim::MatchSim* Sim = Match->IsRunning() ? Match->GetSim() : nullptr;
    TArray<FPRLobbySlot> Slots;
    Slots.SetNum(PRSim::kMaxPlayers);
    int32 NextLook = 0;
    for (int32 I = 0; I < Slots.Num(); ++I)
    {
        const PRSim::SessionSlot& Member = Lobby.GetSlots()[I];
        const PRSim::MatchPlayer* Player = Sim ? Sim->FindPlayer(I) : nullptr;
        FPRLobbySlot& Out = Slots[I];
        Out.bUsed = Member.bUsed || Player;
        if (!Out.bUsed) { continue; }
        Out.bBot = Player && Match->IsBot(I);
        Out.bConnected = Member.bConnected;
        Out.bReady = Member.bReady;
        Out.bHost = Member.bHost;
        Out.bGuard = Player ? Player->Role == PRSim::PlayerRole::Guard : Member.bWantsGuard;
        Out.Name = Member.bUsed ? FString(UTF8_TO_TCHAR(Member.Name.c_str())) : FString::Printf(TEXT("Bot %d"), I + 1);
        if (Member.bUsed) { Out.Character = static_cast<uint8>(FMath::Max(Member.Character, 0)); continue; }
        const auto IsTaken = [this](int32 Look)
        {
            for (const PRSim::SessionSlot& S : Lobby.GetSlots()) { if (S.bUsed && S.Character == Look) { return true; } }
            return false;
        };
        while (IsTaken(NextLook) && NextLook < PRSim::kCharacterCount - 1) { ++NextLook; }
        Out.Character = static_cast<uint8>(NextLook);
        NextLook = FMath::Min(NextLook + 1, PRSim::kCharacterCount - 1);
    }
    if (State->Slots != Slots) { State->Slots = MoveTemp(Slots); }

    EPRStage Stage = EPRStage::Menu;
    if (!bMenuWorld)
    {
        switch (Lobby.GetPhase())
        {
        case PRSim::SessionPhase::Lobby: Stage = EPRStage::Lobby; break;
        case PRSim::SessionPhase::Countdown: Stage = EPRStage::Countdown; break;
        case PRSim::SessionPhase::InMatch: Stage = EPRStage::Match; break;
        case PRSim::SessionPhase::Results: Stage = EPRStage::Results; break;
        }
    }
    State->Stage = Stage;
    State->Countdown = FMath::CeilToFloat(static_cast<float>(Lobby.GetCountdown()));
}

void APRGameMode::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (bMenuWorld) { return; }

    if (AutoStartPlayers > 0 && Lobby.GetPhase() == PRSim::SessionPhase::Lobby && Lobby.NumConnected() >= AutoStartPlayers)
    {
        // Dipakai Tools/RunLocalMultiplayer.ps1: host menekan mulai begitu semua klien siap.
        for (int32 Slot = 0; Slot < PRSim::kMaxPlayers; ++Slot) { if (Lobby.GetSlots()[Slot].bHost) { Lobby.RequestStart(Slot); } }
    }
    if (Lobby.Step(DeltaSeconds)) { StartMatch(); }
    if (Match->IsRunning())
    {
        EnsureBotPawns();
        if (FinishDelay < 0.0 && Lobby.GetPhase() == PRSim::SessionPhase::InMatch && Match->GetSim()->GetPhase() == PRSim::MatchPhase::Finished) { FinishDelay = 3.0; }
        if (FinishDelay > 0.0)
        {
            FinishDelay -= DeltaSeconds;
            if (FinishDelay <= 0.0) { FinishDelay = 0.0; FinishMatch(); }
        }
    }
    SyncState();
}
