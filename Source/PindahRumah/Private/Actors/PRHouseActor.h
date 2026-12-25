#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "PRHouseActor.generated.h"

class APRGameState;
class UMaterialInstanceDynamic;
class UPRBodyComponent;
class UProceduralMeshComponent;
class UStaticMeshComponent;

// Tampilan rumah, perabot, dan nenek. Ada di tiap mesin yang punya layar dan hanya membaca snapshot.
UCLASS()
class APRHouseActor : public AActor
{
    GENERATED_BODY()

public:
    APRHouseActor();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaTime) override;

private:
    void BuildHouse();
    void BuildRoof();
    void BuildItems();
    void UpdateCutaway();
    void UpdateItems(const APRGameState& State);
    void UpdateGrandma(const APRGameState& State, float DeltaTime);
    void UpdateGrips(const APRGameState& State);
    void DrawDebug(const APRGameState& State) const;

    UPROPERTY() TObjectPtr<USceneComponent> Root;
    UPROPERTY() TObjectPtr<USceneComponent> Cutaway; // atap dan dinding yang disembunyikan bagi penjaga
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Roof;
    UPROPERTY() TObjectPtr<UPRBodyComponent> Grandma;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Fire;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Snag;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> WallColor;
    UPROPERTY() TArray<TObjectPtr<USceneComponent>> Items;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> GripMarks;

    float ShownIntegrity = -1.0f;
};
