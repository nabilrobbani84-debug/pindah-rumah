#include "Actors/PRAmbience.h"

#include "Camera/PlayerCameraManager.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"

#include "Actors/PRBodyComponent.h"
#include "Actors/PRShapes.h"
#include "Actors/PRSoundPlayer.h"
#include "Framework/PRGameState.h"
#include "Framework/PRGameUserSettings.h"
#include "PRCommon.h"

namespace
{
constexpr int32 kDrops = 420;
constexpr double kRainBox = 1400.0;
// Warga berdiri di tepi jalur dan melambai saat ada peringatan. X, offset dari jalur.
const FVector2D kVillagerSpots[] = {{16.0, 4.6}, {40.0, -4.4}, {90.0, 4.4}, {129.0, -4.5}, {158.0, 4.8}, {176.0, -5.0}, {193.0, 4.8}, {207.0, 6.5}};
}

APRAmbience::APRAmbience()
{
    PrimaryActorTick.bCanEverTick = true;
    Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    SetRootComponent(Root);

    Sun = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("Sun"));
    Sun->SetupAttachment(Root);
    Sun->SetMobility(EComponentMobility::Movable);
    Sun->SetRelativeRotation(FRotator(-38.0, -52.0, 0.0));
    Sun->SetIntensity(9.0f);
    Sun->SetLightColor(FLinearColor(1.0f, 0.93f, 0.82f));
    Sun->SetAtmosphereSunLight(true);
    Atmosphere = CreateDefaultSubobject<USkyAtmosphereComponent>(TEXT("Atmosphere"));
    Atmosphere->SetupAttachment(Root);
    Sky = CreateDefaultSubobject<USkyLightComponent>(TEXT("Sky"));
    Sky->SetupAttachment(Root);
    Sky->SetMobility(EComponentMobility::Movable);
    Sky->bRealTimeCapture = true;
    Fog = CreateDefaultSubobject<UExponentialHeightFogComponent>(TEXT("Fog"));
    Fog->SetupAttachment(Root);
    Fog->SetFogDensity(0.012f);
    Fog->SetVolumetricFog(true);
    Sound = CreateDefaultSubobject<UPRSoundPlayer>(TEXT("Sound"));
}

void APRAmbience::BeginPlay()
{
    Super::BeginPlay();
    using PR::EShape;
    Rain = PR::AddInstances(Root, EShape::Cube, PR::MakeColor(this, FLinearColor(0.55f, 0.62f, 0.70f)), false);
    for (int32 I = 0; I < kDrops; ++I)
    {
        Drops.Add(FVector(FMath::FRandRange(-kRainBox, kRainBox), FMath::FRandRange(-kRainBox, kRainBox), FMath::FRandRange(-700.0, 900.0)));
        Rain->AddInstance(FTransform(FQuat::Identity, FVector::ZeroVector, FVector::ZeroVector));
    }
    const FLinearColor Colors[] = {FLinearColor(0.55f, 0.45f, 0.32f), FLinearColor(0.16f, 0.10f, 0.05f), FLinearColor(0.60f, 0.72f, 0.75f), FLinearColor(0.85f, 0.80f, 0.70f)};
    Puffs.SetNum(static_cast<int32>(EPuff::Count));
    for (int32 K = 0; K < Puffs.Num(); ++K)
    {
        PuffMeshes.Add(PR::AddInstances(Root, EShape::Sphere, PR::MakeColor(this, Colors[K]), false));
        Puffs[K].SetNum(PuffCount);
        for (int32 I = 0; I < PuffCount; ++I) { PuffMeshes[K]->AddInstance(FTransform(FQuat::Identity, FVector::ZeroVector, FVector::ZeroVector)); }
    }
    // Tiap hewan memakai lima bagian: badan, kepala, ekor, dan dua kaki.
    const FLinearColor AnimalColors[] = {FLinearColor(0.50f, 0.20f, 0.06f), FLinearColor(0.80f, 0.55f, 0.08f)};
    for (const FLinearColor& Color : AnimalColors)
    {
        UInstancedStaticMeshComponent* Mesh = PR::AddInstances(Root, EShape::Sphere, PR::MakeColor(this, Color), true);
        for (int32 I = 0; I < AnimalCount * 5; ++I) { Mesh->AddInstance(FTransform(FQuat::Identity, FVector::ZeroVector, FVector::ZeroVector)); }
        AnimalMeshes.Add(Mesh);
    }
    Animals.SetNum(AnimalCount);
    for (int32 I = 0; I < static_cast<int32>(UE_ARRAY_COUNT(kVillagerSpots)); ++I)
    {
        UPRBodyComponent* Body = NewObject<UPRBodyComponent>(this);
        Body->SetupAttachment(Root);
        Body->RegisterComponent();
        Body->Build(UPRBodyComponent::GetLook(I + 3));
        Villagers.Add(Body);
    }
    if (APRGameState* State = GetWorld()->GetGameState<APRGameState>()) { State->OnCue.AddUObject(this, &APRAmbience::OnCue); }
}

void APRAmbience::EndPlay(const EEndPlayReason::Type Reason)
{
    if (APRGameState* State = GetWorld()->GetGameState<APRGameState>()) { State->OnCue.RemoveAll(this); }
    Super::EndPlay(Reason);
}

APRAmbience* APRAmbience::Find(UWorld* World)
{
    if (!World) { return nullptr; }
    TActorIterator<APRAmbience> It(World);
    return It ? *It : nullptr;
}

void APRAmbience::PlayUISound(UWorld* World, bool bConfirm)
{
    if (APRAmbience* Self = Find(World)) { Self->Sound->PlayUI(PRSim::SoundId::Click, bConfirm ? 0.8f : 0.5f); }
}

void APRAmbience::Footstep(UWorld* World, const FVector& Feet, PRSim::Surface Surface, double WaterDepth, double Loudness)
{
    APRAmbience* Self = Find(World);
    if (!Self) { return; }
    const float Volume = FMath::Clamp(static_cast<float>(0.25 + 0.5 * Loudness), 0.2f, 0.75f);
    if (WaterDepth > 0.08)
    {
        Self->Sound->Play(PRSim::SoundId::StepWater, Feet, Volume);
        Self->Burst(EPuff::Water, Feet + FVector(0.0, 0.0, WaterDepth * 100.0), 5, 170.0f, 6.0f);
    }
    else if (Surface == PRSim::Surface::Mud)
    {
        Self->Sound->Play(PRSim::SoundId::StepMud, Feet, Volume);
        Self->Burst(EPuff::Mud, Feet, 4, 140.0f, 5.0f);
    }
    else if (Surface == PRSim::Surface::WoodBridge) { Self->Sound->Play(PRSim::SoundId::StepWood, Feet, Volume); }
    else
    {
        Self->Sound->Play(PRSim::SoundId::StepDirt, Feet, Volume);
        if (Surface == PRSim::Surface::DryDirt && Loudness > 0.5) { Self->Burst(EPuff::Dust, Feet, 2, 45.0f, 7.0f); }
    }
}

void APRAmbience::Burst(EPuff Kind, const FVector& At, int32 Count, float Speed, float Size)
{
    for (FPuff& Puff : Puffs[static_cast<int32>(Kind)])
    {
        if (Count <= 0) { return; }
        if (Puff.Life > 0.0f) { continue; }
        --Count;
        Puff.Pos = At;
        Puff.Vel = FVector(FMath::FRandRange(-1.0f, 1.0f), FMath::FRandRange(-1.0f, 1.0f), FMath::FRandRange(0.5f, 1.5f)) * Speed;
        Puff.Life = FMath::FRandRange(0.4f, 0.8f);
        Puff.Size = Size * FMath::FRandRange(0.6f, 1.3f);
    }
}

void APRAmbience::OnCue(const FPRCue& Cue)
{
    const APRGameState* State = GetWorld()->GetGameState<APRGameState>();
    if (!State || !State->HasView()) { return; }
    const PRSim::Snapshot& View = State->GetView();
    const FVector House = PR::ToCm(View.Pos);
    const FVector Player = View.Players[FMath::Clamp(static_cast<int32>(Cue.A), 0, PRSim::kMaxPlayers - 1)].bActive ? PR::ToCm(View.Players[FMath::Clamp(static_cast<int32>(Cue.A), 0, PRSim::kMaxPlayers - 1)].Pos) : House;
    using PRSim::CueType;
    using PRSim::SoundId;
    switch (static_cast<CueType>(Cue.Type))
    {
    case CueType::HouseImpact:
    {
        const float Hit = FMath::Clamp(Cue.Value / 2.0f, 0.15f, 1.0f);
        Sound->Play(SoundId::HouseImpact, Cue.Pos, Hit);
        Sound->Play(SoundId::WoodCreak, House, Hit * 0.7f);
        Burst(EPuff::Dust, Cue.Pos, FMath::RoundToInt(6.0f + 14.0f * Hit), 160.0f, 14.0f);
        break;
    }
    case CueType::EventWarning: Sound->PlayUI(SoundId::Warning, 0.55f); break;
    case CueType::PlayerSlipped:
        Sound->Play(SoundId::Shout, Player, 0.8f);
        Sound->Play(SoundId::StepMud, Player, 0.9f);
        Burst(EPuff::Mud, Player, 16, 260.0f, 8.0f);
        break;
    case CueType::PlayerSwept:
        Sound->Play(SoundId::Splash, Player, 1.0f);
        Burst(EPuff::Water, Player, 24, 340.0f, 10.0f);
        break;
    case CueType::CalloutStarted: Sound->Play(SoundId::Shout, Player, 1.0f); break;
    case CueType::CalloutSuccess:
        for (int32 I = 0; I < 3; ++I) { Sound->Play(SoundId::Shout, House + FVector(I * 150.0 - 150.0, 200.0, -100.0), 0.8f); }
        break;
    case CueType::SnagReleased:
        Sound->Play(SoundId::BambooRub, House, 0.8f);
        Burst(EPuff::Mud, House - FVector(0.0, 0.0, 170.0), 20, 260.0f, 9.0f);
        break;
    case CueType::SectionReached: Sound->PlayUI(SoundId::GrandmaPraise, 0.4f); break;
    case CueType::PhaseChanged:
        if (Cue.A == static_cast<int8>(PRSim::MatchPhase::Finished)) { Sound->PlayUI(SoundId::Fanfare, 0.8f); }
        else if (Cue.A == static_cast<int8>(PRSim::MatchPhase::Broken)) { Sound->Play(SoundId::HouseImpact, House, 1.0f); Burst(EPuff::Dust, House, 40, 320.0f, 22.0f); }
        break;
    case CueType::Interior: OnInteriorCue(Cue, House); break;
    default: break;
    }
}

void APRAmbience::OnInteriorCue(const FPRCue& Cue, const FVector& House)
{
    using PRSim::InteriorEventType;
    using PRSim::SoundId;
    const float Hit = FMath::Clamp(Cue.Value, 0.2f, 1.0f);
    switch (static_cast<InteriorEventType>(Cue.A))
    {
    case InteriorEventType::ItemBump: Sound->Play(SoundId::FurnitureThud, House, Hit * 0.5f); break;
    case InteriorEventType::ItemFell:
    {
        const bool bSmall = Cue.B >= static_cast<int8>(PRSim::ItemKind::Utensils);
        Sound->Play(bSmall ? SoundId::Clatter : SoundId::FurnitureThud, House, 0.9f);
        break;
    }
    case InteriorEventType::GrandmaFell:
    case InteriorEventType::GrandmaFainted: Sound->Play(SoundId::GrandmaGasp, House, 1.0f); break;
    case InteriorEventType::GrandmaMood: if (Cue.Value > 0.0f) { Sound->Play(SoundId::GrandmaGasp, House, 0.6f); } break;
    case InteriorEventType::GrandmaPraise:
    case InteriorEventType::GrandmaRescued: Sound->Play(SoundId::GrandmaPraise, House, 0.7f); break;
    case InteriorEventType::FireStarted: Sound->PlayUI(SoundId::Warning, 0.7f); break;
    case InteriorEventType::GuardStunned: Sound->Play(SoundId::Shout, House, 0.6f); break;
    default: break;
    }
}

void APRAmbience::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
    const APRGameState* State = GetWorld()->GetGameState<APRGameState>();
    if (!State || !State->HasView()) { return; }
    UpdateLight(*State, DeltaTime);
    UpdateRain(DeltaTime);
    UpdatePuffs(DeltaTime);
    UpdateAnimals(*State, DeltaTime);
    UpdateVillagers(*State, DeltaTime);
    UpdateSound(*State, DeltaTime);
}

void APRAmbience::UpdateLight(const APRGameState& State, float DeltaTime)
{
    const PRSim::Weather Weather = State.GetView().Sky;
    const PRSim::WeatherDef& Look = PRSim::GetWeatherDef(Weather);
    const float WantCloud = static_cast<float>(Look.Cloud), WantRain = static_cast<float>(Look.Rain);
    Cloud = FMath::FInterpTo(Cloud, WantCloud, DeltaTime, 0.6f);
    RainAmount = FMath::FInterpTo(RainAmount, WantRain, DeltaTime, 0.8f);
    Sun->SetIntensity(FMath::Lerp(9.0f, 1.6f, Cloud));
    Sun->SetLightColor(FMath::Lerp(FLinearColor(1.0f, 0.93f, 0.82f), FLinearColor(0.78f, 0.85f, 0.95f), Cloud));
    Fog->SetFogDensity(FMath::Lerp(0.012f, 0.045f, Cloud));
}

void APRAmbience::UpdateRain(float DeltaTime)
{
    const APlayerCameraManager* Camera = UGameplayStatics::GetPlayerCameraManager(this, 0);
    const int32 Active = FMath::RoundToInt(kDrops * RainAmount);
    Rain->SetVisibility(Active > 0);
    if (Active == 0 || !Camera) { return; }
    const FVector Eye = Camera->GetCameraLocation();
    const FVector Fall(120.0, 60.0, -1500.0);
    const FQuat Slant = FRotationMatrix::MakeFromZ(Fall.GetSafeNormal()).ToQuat();
    TArray<FTransform> Transforms;
    Transforms.Reserve(kDrops);
    for (int32 I = 0; I < kDrops; ++I)
    {
        FVector& Drop = Drops[I];
        Drop += Fall * DeltaTime;
        if (Drop.Z < -700.0) { Drop = FVector(FMath::FRandRange(-kRainBox, kRainBox), FMath::FRandRange(-kRainBox, kRainBox), 900.0); }
        Transforms.Add(FTransform(Slant, Eye + Drop, I < Active ? FVector(0.012, 0.012, 0.42) : FVector::ZeroVector));
    }
    Rain->BatchUpdateInstancesTransforms(0, Transforms, true, true, true);
}

void APRAmbience::UpdatePuffs(float DeltaTime)
{
    TArray<FTransform> Transforms;
    for (int32 K = 0; K < Puffs.Num(); ++K)
    {
        const bool bFloaty = K == static_cast<int32>(EPuff::Dust) || K == static_cast<int32>(EPuff::Feather);
        Transforms.Reset(PuffCount);
        for (FPuff& Puff : Puffs[K])
        {
            Puff.Life = FMath::Max(0.0f, Puff.Life - DeltaTime);
            Puff.Vel += FVector(0.0, 0.0, bFloaty ? -60.0 : -900.0) * DeltaTime;
            if (bFloaty) { Puff.Vel *= FMath::Exp(-3.0f * DeltaTime); }
            Puff.Pos += Puff.Vel * DeltaTime;
            const double Size = Puff.Life > 0.0f ? Puff.Size * (bFloaty ? 1.6 - Puff.Life : 1.0) * FMath::Min(1.0f, Puff.Life * 5.0f) : 0.0;
            Transforms.Add(FTransform(FQuat::Identity, Puff.Pos, FVector(Size * 0.01)));
        }
        PuffMeshes[K]->BatchUpdateInstancesTransforms(0, Transforms, true, true, true);
    }
}

void APRAmbience::UpdateAnimals(const APRGameState& State, float DeltaTime)
{
    const PRSim::Snapshot& View = State.GetView();
    const bool bWant = View.bEventStarted && (View.Event == PRSim::EventType::Chicken || View.Event == PRSim::EventType::Ducks);
    const FVector House = PR::ToCm(View.Pos);
    if (bWant && !bAnimalsOut)
    {
        // Masuk dari sisi kejadian, sedikit di depan rumah, lalu menyeberang.
        for (int32 I = 0; I < Animals.Num(); ++I)
        {
            FAnimal& Animal = Animals[I];
            Animal.bDuck = View.Event == PRSim::EventType::Ducks;
            Animal.Pos = House + FVector(180.0 + FMath::FRandRange(-260.0, 260.0), View.EventSide * (650.0 + 70.0 * I), 0.0);
            Animal.Vel = FVector(FMath::FRandRange(40.0, 120.0), -View.EventSide * FMath::FRandRange(170.0, 260.0), 0.0);
            Animal.Phase = I;
            Animal.NextCall = FMath::FRandRange(0.0, 1.5);
        }
    }
    bAnimalsOut = bWant;
    TArray<FTransform> Parts[2];
    for (FAnimal& Animal : Animals)
    {
        const bool bNear = FVector::Dist2D(Animal.Pos, House) < 2500.0 && !Animal.Vel.IsNearlyZero();
        if (bNear)
        {
            Animal.Pos += Animal.Vel * DeltaTime;
            Animal.Pos.Z = State.GroundHeight(Animal.Pos.X * 0.01, Animal.Pos.Y * 0.01) * 100.0;
            Animal.Phase += DeltaTime * 16.0;
            Animal.NextCall -= DeltaTime;
            if (Animal.NextCall <= 0.0)
            {
                Animal.NextCall = FMath::FRandRange(0.8, 2.4);
                Sound->Play(Animal.bDuck ? PRSim::SoundId::Duck : PRSim::SoundId::Chicken, Animal.Pos, 0.6f);
                if (!Animal.bDuck) { Burst(EPuff::Feather, Animal.Pos + FVector(0.0, 0.0, 25.0), 2, 60.0f, 4.0f); }
            }
        }
        const FQuat Facing = Animal.Vel.ToOrientationQuat();
        const double Bob = 2.0 * FMath::Abs(FMath::Sin(Animal.Phase)), Step = 6.0 * FMath::Sin(Animal.Phase);
        const FVector Offsets[] = {FVector(0.0, 0.0, 24.0 + Bob), FVector(15.0, 0.0, 41.0 + Bob), FVector(-17.0, 0.0, 32.0 + Bob), FVector(Step, 5.0, 7.0), FVector(-Step, -5.0, 7.0)};
        const FVector Sizes[] = {FVector(32.0, 19.0, 21.0), FVector(12.0, 10.0, 13.0), FVector(17.0, 7.0, 16.0), FVector(4.0, 4.0, 15.0), FVector(4.0, 4.0, 15.0)};
        for (int32 Kind = 0; Kind < 2; ++Kind)
        {
            const bool bShow = bNear && Animal.bDuck == (Kind == 1);
            for (int32 I = 0; I < 5; ++I) { Parts[Kind].Add(FTransform(Facing, Animal.Pos + Facing.RotateVector(Offsets[I]), bShow ? Sizes[I] * 0.01 : FVector::ZeroVector)); }
        }
    }
    for (int32 Kind = 0; Kind < 2; ++Kind) { AnimalMeshes[Kind]->BatchUpdateInstancesTransforms(0, Parts[Kind], true, true, true); }
}

void APRAmbience::UpdateVillagers(const APRGameState& State, float DeltaTime)
{
    const PRSim::Snapshot& View = State.GetView();
    const bool bWarn = View.Event != PRSim::EventType::None && !View.bEventStarted;
    for (int32 I = 0; I < Villagers.Num(); ++I)
    {
        const double X = kVillagerSpots[I].X, Y = State.GetViewLevel().PathY(X) + kVillagerSpots[I].Y;
        const double Distance = FMath::Abs(View.Pos.X - X);
        // Yang jauh tidak dianimasikan; di jarak itu gerakannya tidak terlihat.
        if (Distance > 45.0) { continue; }
        PRSim::BodyInput Input;
        Input.Root = PRSim::Vec3(X, Y, State.GroundHeight(X, Y));
        Input.Yaw = FMath::Atan2(View.Pos.Y - Y, View.Pos.X - X);
        Input.Ground = [&State](double GX, double GY) { return State.GroundHeight(GX, GY); };
        Input.bWave = Distance < 24.0 && (bWarn || View.Phase == PRSim::MatchPhase::Finished);
        Villagers[I]->Animate(DeltaTime, Input, bWarn && Distance < 24.0 ? 0.7f : 0.0f, 0.0f);
    }
}

void APRAmbience::UpdateSound(const APRGameState& State, float DeltaTime)
{
    const PRSim::Snapshot& View = State.GetView();
    const UPRGameUserSettings* Settings = UPRGameUserSettings::Get();
    const bool bMatch = State.Stage == EPRStage::Match;
    const float WantTension = !bMatch ? 0.0f : FMath::Clamp(1.0f - static_cast<float>(View.Stability) + (View.Event != PRSim::EventType::None ? 0.35f : 0.0f), 0.0f, 1.0f);
    Tension = FMath::FInterpTo(Tension, WantTension, DeltaTime, 0.8f);
    PRSim::AmbientParams Params;
    Params.Wind = 0.25 + 0.4 * Cloud + (View.Event == PRSim::EventType::Gust && View.bEventStarted ? 0.35 : 0.0);
    Params.Rain = RainAmount;
    Params.River = 1.0 - FMath::Clamp((FMath::Abs(View.Pos.X - 124.0) - 28.0) / 25.0, 0.0, 1.0);
    Params.Birds = 1.0 - Cloud;
    Params.Music = Settings ? Settings->MusicVolume : 0.5f;
    Params.Tension = Tension;
    // Lagu mengikuti dunia, dan iramanya mengikuti keadaan rumah.
    const PRSim::MusicMood Mood = PRSim::MoodOf(View, View.Pos.X / FMath::Max(1.0, State.GetViewLevel().GoalX()), View.Mode == PRSim::MatchMode::TimeAttack);
    Params.Theme = Mood.Theme;
    Params.Energy = bMatch ? Mood.Energy : 0.45;
    Sound->SetAmbient(Params);

    // Derit kayu mengikuti seberapa goyah rumah.
    CreakTimer -= DeltaTime;
    if (CreakTimer <= 0.0f && bMatch && View.Balance != PRSim::BalanceState::Resting)
    {
        const float Stress = FMath::Clamp(1.1f - static_cast<float>(View.Stability), 0.1f, 1.0f);
        CreakTimer = FMath::FRandRange(0.7f, 1.6f) / (0.4f + Stress);
        Sound->Play(FMath::RandBool() ? PRSim::SoundId::WoodCreak : PRSim::SoundId::BambooRub, PR::ToCm(View.Pos), 0.25f + 0.6f * Stress);
    }
}
