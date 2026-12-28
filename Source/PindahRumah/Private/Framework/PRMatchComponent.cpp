#include "Framework/PRMatchComponent.h"

#include "Engine/World.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"

#include "Actors/PRCharacter.h"
#include "Framework/PRGameState.h"
#include "PRCommon.h"

UPRMatchComponent::UPRMatchComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
    // Sebelum GameState dan tampilan, supaya host melihat hasil langkah ini di frame yang sama.
    PrimaryComponentTick.TickGroup = TG_PrePhysics;
    Controls.SetNum(PRSim::kMaxPlayers);
}

APRGameState* UPRMatchComponent::GetPRGameState() const { return GetWorld()->GetGameState<APRGameState>(); }

void UPRMatchComponent::ShowIdle()
{
    bRunning = false;
    ++MatchId;
    Sim = MakeUnique<PRSim::MatchSim>();
    if (APRGameState* State = GetPRGameState())
    {
        const PRSim::Snapshot Snapshot = PRSim::CaptureSnapshot(*Sim);
        State->PushView(MatchId, Snapshot);
        State->PublishSnapshot(MatchId, Snapshot);
    }
}

void UPRMatchComponent::BeginMatch(uint64 Seed, float Difficulty)
{
    PRSim::MatchConfig Config;
    Config.Seed = Seed;
    Config.Difficulty = FMath::Clamp(Difficulty, 0.0f, 1.0f);
    Sim = MakeUnique<PRSim::MatchSim>(Config);
    for (FControl& Control : Controls) { Control = FControl(); }
    ++MatchId;
    Accumulator = 0.0;
    SincePublish = 0;
    bRunning = true;
}

void UPRMatchComponent::StopMatch()
{
    bRunning = false;
    for (FControl& Control : Controls) { Control = FControl(); }
}

void UPRMatchComponent::AddSlot(int32 Slot, PRSim::PlayerRole Role, bool bBot)
{
    if (Sim && Controls.IsValidIndex(Slot) && Sim->AddPlayer(Slot, Role)) { SetBot(Slot, bBot); }
}

void UPRMatchComponent::RemoveSlot(int32 Slot)
{
    if (!Sim || !Controls.IsValidIndex(Slot)) { return; }
    Sim->RemovePlayer(Slot);
    Controls[Slot] = FControl();
}

void UPRMatchComponent::SetBot(int32 Slot, bool bBot)
{
    if (!Controls.IsValidIndex(Slot)) { return; }
    FControl& Control = Controls[Slot];
    Control.bBot = bBot;
    Control.Input = PRSim::PlayerInput();
    Control.LastInput = Clock;
    if (bBot && Sim) { Sim->ReleaseFreePosition(Slot); }
    Control.Bot = bBot ? MakeUnique<PRSim::Bot>(Slot, 0.8, static_cast<std::uint64_t>(MatchId) + 1) : nullptr;
}

void UPRMatchComponent::SetPawn(int32 Slot, APRCharacter* Pawn)
{
    if (Controls.IsValidIndex(Slot)) { Controls[Slot].Pawn = Pawn; }
}

void UPRMatchComponent::SetInput(int32 Slot, const FPRInput& Input)
{
    if (!Controls.IsValidIndex(Slot) || Controls[Slot].bBot) { return; }
    FControl& Control = Controls[Slot];
    Control.Input.Move = PRSim::Vec3(Input.MoveX / 127.0, Input.MoveY / 127.0, 0.0);
    Control.Input.Lift = Input.Lift / 127.0;
    Control.Input.bBrace = (Input.Flags & 1) != 0;
    Control.Input.bInteract = (Input.Flags & 2) != 0;
    Control.Input.bPush = (Input.Flags & 4) != 0;
    Control.Input.Turn = ((Input.Flags & 16) != 0 ? 1.0 : 0.0) - ((Input.Flags & 8) != 0 ? 1.0 : 0.0);
    Control.LastInput = Clock;
}

void UPRMatchComponent::RequestGrab(int32 Slot, int32 Grip) { if (bRunning && !IsBot(Slot)) { Sim->RequestGrab(Slot, Grip); } }
void UPRMatchComponent::RequestRelease(int32 Slot) { if (bRunning && !IsBot(Slot)) { Sim->RequestRelease(Slot); } }
void UPRMatchComponent::RequestCallout(int32 Slot) { if (bRunning && !IsBot(Slot)) { Sim->RequestCallout(Slot); } }

void UPRMatchComponent::SyncPawnsToSim()
{
    for (int32 Slot = 0; Slot < Controls.Num(); ++Slot)
    {
        APRCharacter* Pawn = Controls[Slot].Pawn.Get();
        const PRSim::MatchPlayer* Player = Sim->FindPlayer(Slot);
        if (!Pawn || !Player || Controls[Slot].bBot || Player->Mode != PRSim::PlayerMode::Free) { continue; }
        // Simulasi menandai pemain yang ia pindahkan sendiri (muncul, hanyut, checkpoint): pawn yang menyusul.
        if (!Player->bExternalMove) { Pawn->ServerPlace(Player->Pos); }
        Sim->SetFreePosition(Slot, Pawn->GetFeet());
    }
}

void UPRMatchComponent::SyncPawnsFromSim()
{
    for (int32 Slot = 0; Slot < Controls.Num(); ++Slot)
    {
        APRCharacter* Pawn = Controls[Slot].Pawn.Get();
        const PRSim::MatchPlayer* Player = Sim->FindPlayer(Slot);
        if (!Pawn || !Player) { continue; }
        const bool bWalks = Player->Mode == PRSim::PlayerMode::Free && !Controls[Slot].bBot;
        Pawn->SetWalking(bWalks);
        if (!bWalks) { Pawn->PlaceFeet(Player->Pos); }
    }
}

void UPRMatchComponent::StepOnce()
{
    std::uint32_t Humans = 0;
    for (int32 Slot = 0; Slot < Controls.Num(); ++Slot)
    {
        if (!Controls[Slot].bBot) { Humans |= 1u << Slot; }
    }
    for (int32 Slot = 0; Slot < Controls.Num(); ++Slot)
    {
        FControl& Control = Controls[Slot];
        if (Control.bBot && Control.Bot)
        {
            const PRSim::BotCommand Command = Control.Bot->Think(StepSeconds, *Sim, Humans);
            Sim->SetInput(Slot, Command.Input);
            if (Command.Grab >= 0) { Sim->RequestGrab(Slot, Command.Grab); }
            if (Command.bRelease) { Sim->RequestRelease(Slot); }
            if (Command.bCallout) { Sim->RequestCallout(Slot); }
        }
        else
        {
            // Pemain yang diam terlalu lama karena lag berhenti mendorong, tetapi tetap menahan rumah.
            if (Clock - Control.LastInput > 1.0) { Control.Input.Move = PRSim::Vec3(); Control.Input.Turn = 0.0; }
            Sim->SetInput(Slot, Control.Input);
        }
    }
    Sim->Step(StepSeconds);
    Clock += StepSeconds;
    CollectCues();
}

void UPRMatchComponent::CollectCues()
{
    for (const PRSim::Cue& Cue : Sim->GetCues())
    {
        FPRCue Out;
        Out.Type = static_cast<uint8>(Cue.Type);
        Out.A = static_cast<int8>(FMath::Clamp(Cue.A, -128, 127));
        Out.B = static_cast<int8>(FMath::Clamp(Cue.B, -128, 127));
        Out.Value = static_cast<float>(Cue.Value);
        Out.Pos = PR::ToCm(Cue.Pos);
        const bool bEffect = Cue.Type == PRSim::CueType::HouseImpact || Cue.Type == PRSim::CueType::Interior;
        (bEffect ? Effects : Important).Add(Out);
    }
}

void UPRMatchComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
    TRACE_CPUPROFILER_EVENT_SCOPE(UPRMatchComponent::TickComponent);
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
    APRGameState* State = GetPRGameState();
    if (!bRunning || !Sim || !State) { return; }

    SyncPawnsToSim();
    // Bila server tersendat, waktu permainan melambat alih-alih menumpuk langkah tanpa batas.
    Accumulator = FMath::Min(Accumulator + DeltaTime, 0.1);
    while (Accumulator >= StepSeconds)
    {
        Accumulator -= StepSeconds;
        StepOnce();
        const bool bLocalView = !State->IsNetMode(NM_DedicatedServer);
        const bool bPublish = ++SincePublish >= PublishEvery;
        if (!bLocalView && !bPublish) { continue; }
        const PRSim::Snapshot Snapshot = PRSim::CaptureSnapshot(*Sim);
        if (bLocalView) { State->PushView(MatchId, Snapshot); }
        if (bPublish)
        {
            SincePublish = 0;
            State->PublishSnapshot(MatchId, Snapshot);
        }
    }
    SyncPawnsFromSim();
    State->SendCues(Important, Effects);
    Important.Reset();
    Effects.Reset();
}
