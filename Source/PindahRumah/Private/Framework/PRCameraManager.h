#pragma once

#include "Camera/PlayerCameraManager.h"
#include "CoreMinimal.h"

#include "PRCameraManager.generated.h"

// Kamera per keadaan: orbit menu, bahu saat bebas, lebar saat mengangkat, dan potongan rumah bagi penjaga.
UCLASS()
class APRCameraManager : public APlayerCameraManager
{
    GENERATED_BODY()

protected:
    virtual void UpdateViewTarget(FTViewTarget& OutVT, float DeltaTime) override;

private:
    FVector SmoothPivot = FVector::ZeroVector;
    float SmoothDistance = 900.0f;
    float Trauma = 0.0f;
    float LastIntegrity = 100.0f;
    float OrbitYaw = 200.0f;
    bool bStarted = false;
};
