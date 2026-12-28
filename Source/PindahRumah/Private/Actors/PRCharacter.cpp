#include "Actors/PRCharacter.h"

#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "Net/UnrealNetwork.h"

#include "Actors/PRAmbience.h"
#include "Actors/PRBodyComponent.h"
#include "Framework/PRGameState.h"
#include "PRCommon.h"

float UPRCharacterMovement::GetMaxSpeed() const
{
    // SpeedScale tidak bergantung pada cuaca, jadi instans statis ini aman dipakai bersama.
    static const PRSim::LevelMap Level;
    const float Base = Super::GetMaxSpeed();
    if (MovementMode != MOVE_Walking || !UpdatedComponent) { return Base; }
    const PRSim::Vec3 At = PR::ToM(UpdatedComponent->GetComponentLocation());
    return Base * static_cast<float>(Level.Sample(At.X, At.Y).SpeedScale);
}

APRCharacter::APRCharacter(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer.SetDefaultSubobjectClass<UPRCharacterMovement>(ACharacter::CharacterMovementComponentName))
{
    PrimaryActorTick.bCanEverTick = true;
    SpawnCollisionHandlingMethod = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    bUseControllerRotationYaw = false;
    // Posisi pemain lain datang dari snapshot, jadi replikasi gerakan bawaan tidak dipakai.
    SetReplicateMovement(false);
    // Paling banyak delapan pawn; level lebih panjang daripada jarak relevansi bawaan.
    bAlwaysRelevant = true;

    GetCapsuleComponent()->InitCapsuleSize(30.0f, static_cast<float>(HalfHeight));
    GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
    GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
    UCharacterMovementComponent* Movement = GetCharacterMovement();
    Movement->MaxWalkSpeed = 420.0f;
    Movement->MaxAcceleration = 1400.0f;
    Movement->BrakingDecelerationWalking = 1200.0f;
    Movement->bOrientRotationToMovement = false;
    Movement->SetWalkableFloorAngle(50.0f);
    Movement->MaxStepHeight = 50.0f;

    Body = CreateDefaultSubobject<UPRBodyComponent>(TEXT("Body"));
    Body->SetupAttachment(GetRootComponent());
}

void APRCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME_CONDITION(APRCharacter, Slot, COND_InitialOnly);
}

void APRCharacter::BeginPlay()
{
    Super::BeginPlay();
    if (APRGameState* State = GetWorld()->GetGameState<APRGameState>()) { AddTickPrerequisiteActor(State); }
}

void APRCharacter::SetSlot(int32 InSlot) { Slot = static_cast<int8>(InSlot); }
PRSim::Vec3 APRCharacter::GetFeet() const { return PR::ToM(GetActorLocation() - FVector(0.0, 0.0, HalfHeight)); }

void APRCharacter::SetWalking(bool bWalk)
{
    if (bWalking == bWalk) { return; }
    bWalking = bWalk;
    UCharacterMovementComponent* Movement = GetCharacterMovement();
    Movement->StopMovementImmediately();
    Movement->SetComponentTickEnabled(bWalk);
    Movement->SetMovementMode(bWalk ? MOVE_Falling : MOVE_None);
    GetCapsuleComponent()->SetCollisionEnabled(bWalk ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
}

void APRCharacter::ServerPlace(const PRSim::Vec3& Feet)
{
    SetWalking(true);
    TeleportTo(PR::ToCm(Feet) + FVector(0.0, 0.0, HalfHeight + 3.0), GetActorRotation(), false, true);
}

void APRCharacter::PlaceFeet(const PRSim::Vec3& Feet)
{
    SetActorLocation(PR::ToCm(Feet) + FVector(0.0, 0.0, HalfHeight), false, nullptr, ETeleportType::TeleportPhysics);
}

void APRCharacter::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
    const APRGameState* State = GetWorld()->GetGameState<APRGameState>();
    if (IsNetMode(NM_DedicatedServer) || !State || !State->HasView() || Slot < 0) { return; }
    const PRSim::NetPlayer& Me = State->GetView().Players[Slot];
    SetActorHiddenInGame(!Me.bActive);
    if (!Me.bActive) { return; }
    FollowView(*State, Me);
    AnimateBody(DeltaTime, *State, Me);
}

void APRCharacter::FollowView(const APRGameState& State, const PRSim::NetPlayer& Me)
{
    // Server sudah menempatkan pawn dari simulasi; klien melakukannya dari snapshot yang diinterpolasi.
    if (HasAuthority()) { return; }
    const bool bWalkHere = IsLocallyControlled() && Me.Mode == PRSim::PlayerMode::Free;
    if (bWalkHere && !bWalking)
    {
        PlaceFeet(Me.Pos);
        SetWalking(true);
    }
    else if (!bWalkHere)
    {
        SetWalking(false);
        PlaceFeet(Me.Pos);
    }
    else if ((Me.Pos - GetFeet()).Length2D() > 6.0) { PlaceFeet(Me.Pos); } // dipindahkan server (hanyut atau checkpoint)
}

void APRCharacter::AnimateBody(float DeltaTime, const APRGameState& State, const PRSim::NetPlayer& Me)
{
    const int32 Character = State.Slots.IsValidIndex(Slot) ? State.Slots[Slot].Character : 0;
    if (BuiltCharacter < 0)
    {
        BuiltCharacter = Character;
        Body->Build(UPRBodyComponent::GetLook(Character));
    }
    const PRSim::Snapshot& View = State.GetView();
    const PRSim::CarryTuning Tuning;
    PRSim::BodyInput Input;
    float Fear = 0.0f, Effort = 0.0f;
    const double HouseYaw = View.Rot.Yaw();
    PRSim::Vec3 Feet = Me.Mode == PRSim::PlayerMode::Free ? GetFeet() : Me.Pos;
    const PRSim::NetGrip* Grip = nullptr;
    int32 GripIndex = -1;
    for (int32 I = 0; I < PRSim::kGripCount; ++I) { if (View.Grips[I].PlayerId == Slot) { Grip = &View.Grips[I]; GripIndex = I; } }

    if (Me.Mode == PRSim::PlayerMode::Inside)
    {
        const FQuat Rotation = PR::ToUE(View.Rot);
        const FVector Up = Rotation.GetUpVector();
        Input.Up = PRSim::Vec3(Up.X, Up.Y, Up.Z);
        const PRSim::Vec3 Floor = View.Pos + View.Rot.Rotate({0.0, 0.0, Tuning.FloorZ});
        Input.Ground = [Floor, Up](double X, double Y) { return Floor.Z - ((X - Floor.X) * Up.X + (Y - Floor.Y) * Up.Y) / FMath::Max(Up.Z, 0.5); };
        Input.bDown = View.GuardStun > 0.05;
        Effort = View.GuardTarget != PRSim::TargetKind::None ? 0.4f : 0.0f;
        Fear = View.Balance == PRSim::BalanceState::Critical ? 0.8f : 0.0f;
        for (int32 I = 0; I < PRSim::kItemCount; ++I)
        {
            if (!View.Items[I].bHeld) { continue; }
            const PRSim::ItemDef& Def = PRSim::GetItemDef(I);
            const PRSim::Vec3 Hold = View.Pos + View.Rot.Rotate({View.Items[I].X, View.Items[I].Y, Tuning.FloorZ + PRSim::Clamp(Def.Half.Z * 1.4, 0.3, 1.2)});
            const PRSim::Vec3 Toward = Hold - Feet;
            Facing = FMath::Atan2(Toward.Y, Toward.X);
            Input.bHands = true;
            Effort = 0.9f;
            for (int32 H = 0; H < 2; ++H) { Input.Hands[H] = Hold + PRSim::Vec3(-FMath::Sin(Facing), FMath::Cos(Facing), 0.0) * (H == 0 ? -0.18 : 0.18); }
        }
    }
    else
    {
        Input.Ground = [&State](double X, double Y) { return State.GroundHeight(X, Y); };
        Input.bDown = Me.Mode == PRSim::PlayerMode::Down;
        Fear = Input.bDown ? 1.0f : 0.0f;
    }
    if (Grip)
    {
        // Berdiri di sisi luar balok, sedikit menghadap rumah, dengan kedua tangan di pegangan.
        const PRSim::Vec3 Local = PRSim::HouseCarryingSystem::GripLocal(GripIndex, Tuning);
        const PRSim::Vec3 Handle = View.Pos + View.Rot.Rotate(Local);
        const bool bEnd = GripIndex >= 8;
        const double Side = bEnd ? 0.0 : (Local.Y < 0.0 ? -1.0 : 1.0);
        const PRSim::Quat YawOnly = PRSim::Quat::FromYaw(HouseYaw);
        const PRSim::Vec3 Out = YawOnly.Rotate(bEnd ? PRSim::Vec3(GripIndex == 8 ? 1.0 : -1.0, 0.0, 0.0) : PRSim::Vec3(0.0, Side, 0.0));
        const PRSim::Vec3 Along = YawOnly.Rotate(bEnd ? PRSim::Vec3(0.0, 1.0, 0.0) : PRSim::Vec3(1.0, 0.0, 0.0));
        Feet = Handle + Out * 0.34;
        Facing = bEnd ? FMath::Atan2(-Out.Y, -Out.X) : HouseYaw - Side * 0.75;
        const PRSim::Vec3 Right(-FMath::Sin(Facing), FMath::Cos(Facing), 0.0);
        const double Order = PRSim::Dot(Along, Right) >= 0.0 ? 1.0 : -1.0;
        Input.bHands = true;
        Input.Hands[0] = Handle - Along * (0.17 * Order);
        Input.Hands[1] = Handle + Along * (0.17 * Order);
        Effort = static_cast<float>(FMath::Clamp(Grip->Load * 0.8 + (1.0 - Grip->Stamina) * 0.5, 0.0, 1.0));
        Fear = FMath::Max(Fear, static_cast<float>(FMath::Clamp(Grip->Slip * 1.4 - 0.4, 0.0, 1.0)));
        if (View.Balance == PRSim::BalanceState::Critical) { Fear = FMath::Max(Fear, 0.7f); }
    }
    if (Me.Mode != PRSim::PlayerMode::Inside) { Feet.Z = State.GroundHeight(Feet.X, Feet.Y); }

    const FVector FeetCm = PR::ToCm(Feet);
    const bool bJump = FVector::Dist(FeetCm, LastFeet) > 200.0;
    const FVector Raw = bJump || DeltaTime <= 0.0f ? FVector::ZeroVector : (FeetCm - LastFeet) / DeltaTime;
    SmoothVelocity = FMath::VInterpTo(SmoothVelocity, Raw, DeltaTime, 12.0f);
    LastFeet = FeetCm;
    if (!Input.bHands && SmoothVelocity.Size2D() > 40.0) { Facing = FMath::Atan2(SmoothVelocity.Y, SmoothVelocity.X); }

    Input.Root = Feet;
    Input.Yaw = Facing;
    Input.Vel = PR::ToM(SmoothVelocity);
    Input.Vel.Z = 0.0;
    Input.Strain = Effort * 0.8;
    Input.bWave = View.bCallout && Me.Mode == PRSim::PlayerMode::Free;
    Body->Animate(DeltaTime, Input, Fear, Effort);
    if (Body->FootLanded())
    {
        const bool bInside = Me.Mode == PRSim::PlayerMode::Inside;
        const PRSim::TerrainSample Ground = State.GetViewLevel().Sample(Feet.X, Feet.Y);
        APRAmbience::Footstep(GetWorld(), FeetCm, bInside ? PRSim::Surface::WoodBridge : Ground.Type, bInside ? 0.0 : Ground.WaterDepth, SmoothVelocity.Size2D() / 420.0);
    }
}
