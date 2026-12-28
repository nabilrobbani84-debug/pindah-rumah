#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "PRSim/PRLevel.h"

#include "PRLevelActor.generated.h"

class UInstancedStaticMeshComponent;
class UProceduralMeshComponent;
class UStaticMeshComponent;
class UMaterialInterface;

// Graybox LEVEL 01 - KAMPUNG HALAMAN yang dibangun langsung dari PRSim::LevelMap, jadi tanah yang terlihat
// selalu sama dengan tanah yang disimulasikan server. Tabrakannya juga dipakai CharacterMovement di server dedicated.
UCLASS()
class APRLevelActor : public AActor
{
    GENERATED_BODY()

public:
    APRLevelActor();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaTime) override;

private:
    void BuildTerrain();
    void BuildObstacles();
    void BuildBridge();
    void BuildScenery();
    void ClearCameraView(const FVector& Target);
    void AddPalm(const FVector& Base, double Height, FRandomStream& Random);
    void AddVillageHouse(const FVector& Base, double Yaw, UMaterialInterface* Wall, UMaterialInterface* RoofMaterial);
    static double TerrainHeight(const PRSim::LevelMap& Source, double X, double Y);

    UPROPERTY() TObjectPtr<USceneComponent> Root;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> Chunks;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> DeckCollision;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Planks;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Trunks;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Leaves;
    UPROPERTY() TObjectPtr<USceneComponent> Cart;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Canopy; // disembunyikan saat menghalangi kamera

    PRSim::LevelMap Level;
};
