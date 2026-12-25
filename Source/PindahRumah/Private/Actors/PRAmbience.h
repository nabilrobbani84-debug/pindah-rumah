#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "Framework/PRNetTypes.h"
#include "PRSim/PRTerrain.h"

#include "PRAmbience.generated.h"

class APRGameState;
class UDirectionalLightComponent;
class UExponentialHeightFogComponent;
class UInstancedStaticMeshComponent;
class UPRBodyComponent;
class UPRSoundPlayer;
class USkyAtmosphereComponent;
class USkyLightComponent;

// Cahaya, cuaca, hewan, warga, percikan, dan audio. Seluruhnya kosmetik dan lokal di tiap mesin.
UCLASS()
class APRAmbience : public AActor
{
    GENERATED_BODY()

public:
    APRAmbience();
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual void Tick(float DeltaTime) override;

    static void Footstep(UWorld* World, const FVector& Feet, PRSim::Surface Surface, double WaterDepth, double Loudness);
    static void PlayUISound(UWorld* World, bool bConfirm);

private:
    enum class EPuff : uint8 { Dust, Mud, Water, Feather, Count };
    struct FPuff
    {
        FVector Pos = FVector::ZeroVector;
        FVector Vel = FVector::ZeroVector;
        float Life = 0.0f;
        float Size = 0.0f;
    };
    struct FAnimal
    {
        FVector Pos = FVector::ZeroVector;
        FVector Vel = FVector::ZeroVector;
        double Phase = 0.0;
        double NextCall = 0.0;
        bool bDuck = false;
    };
    static constexpr int32 PuffCount = 96;
    static constexpr int32 AnimalCount = 9;

    static APRAmbience* Find(UWorld* World);
    void OnCue(const FPRCue& Cue);
    void OnInteriorCue(const FPRCue& Cue, const FVector& House);
    void Burst(EPuff Kind, const FVector& At, int32 Count, float Speed, float Size);
    void UpdateLight(const APRGameState& State, float DeltaTime);
    void UpdateRain(float DeltaTime);
    void UpdatePuffs(float DeltaTime);
    void UpdateAnimals(const APRGameState& State, float DeltaTime);
    void UpdateVillagers(const APRGameState& State, float DeltaTime);
    void UpdateSound(const APRGameState& State, float DeltaTime);

    UPROPERTY() TObjectPtr<USceneComponent> Root;
    UPROPERTY() TObjectPtr<UDirectionalLightComponent> Sun;
    UPROPERTY() TObjectPtr<USkyLightComponent> Sky;
    UPROPERTY() TObjectPtr<USkyAtmosphereComponent> Atmosphere;
    UPROPERTY() TObjectPtr<UExponentialHeightFogComponent> Fog;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Rain;
    UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> PuffMeshes;
    UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> AnimalMeshes;
    UPROPERTY() TArray<TObjectPtr<UPRBodyComponent>> Villagers;
    UPROPERTY() TObjectPtr<UPRSoundPlayer> Sound;

    TArray<TArray<FPuff>> Puffs;
    TArray<FAnimal> Animals;
    TArray<FVector> Drops;
    float Cloud = 0.0f;
    float RainAmount = 0.0f;
    float Tension = 0.0f;
    float CreakTimer = 0.0f;
    bool bAnimalsOut = false;
};
