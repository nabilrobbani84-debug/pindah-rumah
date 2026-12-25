#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"

#include "PRSim/PRNet.h"

#include "PRCharacter.generated.h"

class APRGameState;
class UPRBodyComponent;

// Kecepatan jalan mengikuti medan Level 01. Dihitung dari posisi saja supaya prediksi klien dan server sama.
UCLASS()
class UPRCharacterMovement : public UCharacterMovementComponent
{
    GENERATED_BODY()

public:
    virtual float GetMaxSpeed() const override;
};

// Pawn pemain dan bot. Saat bebas memakai CharacterMovement; saat mengangkat, menjaga, atau jatuh mengikuti simulasi.
UCLASS()
class APRCharacter : public ACharacter
{
    GENERATED_BODY()

public:
    static constexpr double HalfHeight = 84.0;

    explicit APRCharacter(const FObjectInitializer& ObjectInitializer);
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaTime) override;

    int32 GetSlot() const { return Slot; }
    PRSim::Vec3 GetFeet() const;

    // Hanya server.
    void SetSlot(int32 InSlot);
    void ServerPlace(const PRSim::Vec3& Feet);
    void PlaceFeet(const PRSim::Vec3& Feet);

    void SetWalking(bool bWalk);

private:
    void FollowView(const APRGameState& State, const PRSim::NetPlayer& Me);
    void AnimateBody(float DeltaTime, const APRGameState& State, const PRSim::NetPlayer& Me);

    UPROPERTY(Replicated)
    int8 Slot = -1;

    UPROPERTY()
    TObjectPtr<UPRBodyComponent> Body;

    FVector LastFeet = FVector::ZeroVector;
    FVector SmoothVelocity = FVector::ZeroVector;
    double Facing = 0.0;
    int32 BuiltCharacter = -1;
    bool bWalking = true;
};
