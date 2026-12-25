#include "Framework/PRCameraManager.h"

#include "CollisionQueryParams.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"

#include "Framework/PRGameState.h"
#include "Framework/PRGameUserSettings.h"
#include "Framework/PRPlayerController.h"
#include "PRCommon.h"

void APRCameraManager::UpdateViewTarget(FTViewTarget& OutVT, float DeltaTime)
{
    const APRPlayerController* PC = Cast<APRPlayerController>(PCOwner);
    const APRGameState* State = PC ? PC->GetPRGameState() : nullptr;
    if (!State || !State->HasView())
    {
        Super::UpdateViewTarget(OutVT, DeltaTime);
        return;
    }
    const UPRGameUserSettings* Settings = UPRGameUserSettings::Get();
    const float Motion = Settings ? Settings->CameraMotion : 1.0f;
    const PRSim::Snapshot& View = State->GetView();
    const PRSim::NetPlayer* Me = PC->GetMyView();
    const FVector House = PR::ToCm(View.Pos);

    FVector Pivot = House;
    FRotator Look = PC->GetControlRotation();
    float Distance = 1150.0f;
    bool bCollide = true;
    if (!Me || State->Stage == EPRStage::Results)
    {
        // Menu, lobi, dan hasil: mengitari rumah perlahan.
        OrbitYaw += DeltaTime * 5.0f * FMath::Max(Motion, 0.2f);
        Look = FRotator(-14.0, OrbitYaw, 0.0);
        Distance = 1500.0f;
    }
    else if (Me->Mode == PRSim::PlayerMode::Carrying)
    {
        // Titik pandang di antara rumah dan pemain: pegangan sendiri dan rintangan di depan sama-sama terlihat.
        Pivot = FMath::Lerp(House, PR::ToCm(Me->Pos), 0.25) + FVector(0.0, 0.0, 90.0);
        Distance = 1200.0f;
    }
    else if (Me->Mode == PRSim::PlayerMode::Inside)
    {
        Pivot = House + PR::ToUE(View.Rot).RotateVector(PR::ToCm(View.GuardPos) * 0.6);
        Look.Pitch = FMath::Clamp(Look.Pitch, -65.0, -28.0);
        Look.Yaw += FMath::RadiansToDegrees(View.Rot.Yaw());
        Distance = 640.0f;
        bCollide = false;
    }
    else
    {
        Pivot = (PC->GetPawn() ? PC->GetPawn()->GetActorLocation() : PR::ToCm(Me->Pos)) + FVector(0.0, 0.0, 75.0);
        Distance = Me->Mode == PRSim::PlayerMode::Down ? 420.0f : 520.0f;
    }

    const bool bJump = !bStarted || FVector::Dist(Pivot, SmoothPivot) > 2500.0;
    bStarted = true;
    SmoothPivot = bJump ? Pivot : FMath::VInterpTo(SmoothPivot, Pivot, DeltaTime, 7.0f);
    SmoothDistance = bJump ? Distance : FMath::FInterpTo(SmoothDistance, Distance, DeltaTime, 3.0f);

    // Guncangan hanya dari kerusakan nyata, dan bisa dimatikan di aksesibilitas.
    const float Integrity = static_cast<float>(View.Integrity);
    if (Integrity < LastIntegrity - 0.4f) { Trauma = FMath::Min(1.0f, Trauma + (LastIntegrity - Integrity) * 0.08f); }
    LastIntegrity = Integrity;
    Trauma = FMath::Max(0.0f, Trauma - DeltaTime * 1.4f);
    const float Time = GetWorld()->GetTimeSeconds();
    const float Shake = Trauma * Trauma * Motion;
    Look.Pitch += Shake * 1.6f * FMath::PerlinNoise1D(Time * 17.0f);
    Look.Yaw += Shake * 1.6f * FMath::PerlinNoise1D(Time * 15.0f + 40.0f);
    Look.Roll += Shake * 1.2f * FMath::PerlinNoise1D(Time * 13.0f + 80.0f);

    FVector Eye = SmoothPivot - Look.Vector() * SmoothDistance;
    if (bCollide)
    {
        FHitResult Hit;
        const FCollisionQueryParams Query(SCENE_QUERY_STAT(PRCamera), false, PC->GetPawn());
        if (GetWorld()->SweepSingleByChannel(Hit, SmoothPivot, Eye, FQuat::Identity, ECC_Camera, FCollisionShape::MakeSphere(15.0f), Query)) { Eye = Hit.Location; }
    }
    OutVT.POV.Location = Eye;
    OutVT.POV.Rotation = Look;
    OutVT.POV.FOV = Me && Me->Mode == PRSim::PlayerMode::Inside ? 72.0f : 78.0f;
}
