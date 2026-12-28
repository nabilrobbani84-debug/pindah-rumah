#include "Framework/PRGameState.h"

#include "Engine/World.h"
#include "Net/UnrealNetwork.h"

#include "Actors/PRAmbience.h"
#include "Actors/PRHouseActor.h"
#include "Actors/PRLevelActor.h"
#include "Framework/PRGameMode.h"
#include "Framework/PRMatchComponent.h"
#include "PRCommon.h"

APRGameState::APRGameState()
{
    PrimaryActorTick.bCanEverTick = true;
    // Bawaan GameState 10 Hz terlalu lambat untuk snapshot 20 Hz.
    SetNetUpdateFrequency(30.0f);
    SetMinNetUpdateFrequency(20.0f);
}

void APRGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(APRGameState, Slots);
    DOREPLIFETIME(APRGameState, Stage);
    DOREPLIFETIME(APRGameState, Countdown);
    DOREPLIFETIME(APRGameState, bFillBots);
    DOREPLIFETIME(APRGameState, Tier);
    DOREPLIFETIME(APRGameState, UnlockedTier);
    DOREPLIFETIME(APRGameState, Score);
    DOREPLIFETIME(APRGameState, NetSnapshot);
}

void APRGameState::PostInitializeComponents()
{
    Super::PostInitializeComponents();
    // Sebelum BeginPlay: GameMode di server dan replikasi pertama di klien sudah mengisi buffer lebih dulu.
    // Server tidak menunggu jaringan, jadi tundaannya cukup untuk meratakan 60 Hz ke laju gambar.
    Buffer = PRSim::InterpolationBuffer(HasAuthority() ? 0.035 : 0.10);
}

void APRGameState::BeginPlay()
{
    Super::BeginPlay();

    // Dunia dibangun di tiap mesin dari PRSim::LevelMap, bukan direplikasi.
    UWorld* World = GetWorld();
    FActorSpawnParameters Params;
    Params.Owner = this;
    LocalStage.Add(World->SpawnActor<APRLevelActor>(APRLevelActor::StaticClass(), FTransform::Identity, Params));
    if (!IsNetMode(NM_DedicatedServer))
    {
        LocalStage.Add(World->SpawnActor<APRHouseActor>(APRHouseActor::StaticClass(), FTransform::Identity, Params));
        LocalStage.Add(World->SpawnActor<APRAmbience>(APRAmbience::StaticClass(), FTransform::Identity, Params));
    }
    for (AActor* Actor : LocalStage) { if (Actor) { Actor->AddTickPrerequisiteActor(this); } }
    if (const APRGameMode* Mode = World->GetAuthGameMode<APRGameMode>()) { AddTickPrerequisiteComponent(Mode->GetMatch()); }
}

void APRGameState::EndPlay(const EEndPlayReason::Type Reason)
{
    for (AActor* Actor : LocalStage) { if (IsValid(Actor)) { Actor->Destroy(); } }
    LocalStage.Reset();
    Super::EndPlay(Reason);
}

void APRGameState::PushView(uint8 MatchId, const PRSim::Snapshot& Snapshot)
{
    if (BufferMatchId != MatchId)
    {
        BufferMatchId = MatchId;
        Buffer.Clear();
    }
    Buffer.Push(Snapshot, GetWorld()->GetRealTimeSeconds());
}

void APRGameState::PublishSnapshot(uint8 MatchId, const PRSim::Snapshot& Snapshot)
{
    const std::vector<std::uint8_t> Encoded = PRSim::EncodeSnapshot(Snapshot);
    check(static_cast<int32>(Encoded.size()) <= FPRNetSnapshot::MaxBytes);
    NetSnapshot.MatchId = MatchId;
    NetSnapshot.Bytes = TArray<uint8>(Encoded.data(), static_cast<int32>(Encoded.size()));
}

void APRGameState::OnRep_Snapshot()
{
    PRSim::Snapshot Decoded;
    if (PRSim::DecodeSnapshot(std::vector<std::uint8_t>(NetSnapshot.Bytes.GetData(), NetSnapshot.Bytes.GetData() + NetSnapshot.Bytes.Num()), Decoded))
    {
        PushView(NetSnapshot.MatchId, Decoded);
    }
    else { UE_LOG(LogPindahRumah, Warning, TEXT("Snapshot %d byte tidak bisa dibaca"), NetSnapshot.Bytes.Num()); }
}

void APRGameState::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    bHasView = Buffer.Sample(GetWorld()->GetRealTimeSeconds(), View);
    ViewLevel.SetWetness(View.Wetness);
    ViewLevel.SetBridgeRoll(View.BridgeRoll);
}

void APRGameState::SendCues(const TArray<FPRCue>& Important, const TArray<FPRCue>& Effects)
{
    if (Important.Num() > 0) { MulticastImportant(Important); }
    if (Effects.Num() > 0) { MulticastEffects(Effects); }
}

void APRGameState::MulticastImportant_Implementation(const TArray<FPRCue>& Cues) { Broadcast(Cues); }
void APRGameState::MulticastEffects_Implementation(const TArray<FPRCue>& Cues) { Broadcast(Cues); }

void APRGameState::Broadcast(const TArray<FPRCue>& Cues)
{
    for (const FPRCue& Cue : Cues) { OnCue.Broadcast(Cue); }
}
