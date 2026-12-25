#pragma once

#include "Components/SceneComponent.h"
#include "CoreMinimal.h"

#include "PRSim/PRBody.h"

#include "PRBodyComponent.generated.h"

class UMaterialInstanceDynamic;
class UStaticMeshComponent;

struct FPRBodyLook
{
    FLinearColor Skin = FLinearColor(0.45f, 0.26f, 0.15f);
    FLinearColor Shirt = FLinearColor(0.6f, 0.2f, 0.15f);
    FLinearColor Sarong = FLinearColor(0.2f, 0.25f, 0.5f);
    FLinearColor Hat = FLinearColor(0.05f, 0.05f, 0.06f);
    bool bConeHat = false; // caping; selain itu songkok
    float Scale = 1.0f;
};

// Tampilan manusia PLACEHOLDER dari bentuk dasar, digerakkan PRSim::BodySolver (langkah terkunci dan IK).
UCLASS()
class UPRBodyComponent : public USceneComponent
{
    GENERATED_BODY()

public:
    static FPRBodyLook GetLook(int32 Character);

    void Build(const FPRBodyLook& InLook);
    bool IsBuilt() const { return Parts.Num() > 0; }
    // Fear dan Effort 0..1 menggerakkan alis, mata, dan mulut.
    void Animate(float DeltaTime, const PRSim::BodyInput& Input, float Fear, float Effort);
    bool FootLanded() const { return Solver.FootLanded(); }
    FVector GetHeadLocation() const;

private:
    enum EPart : int32
    {
        Torso, Belly, Head, Hat, Skirt, UpperArmL, UpperArmR, ForearmL, ForearmR, HandL, HandR,
        ThighL, ThighR, ShinL, ShinR, FootL, FootR, EyeL, EyeR, BrowL, BrowR, Mouth, PartCount
    };
    void Place(EPart Part, const FTransform& Transform);

    UPROPERTY()
    TArray<TObjectPtr<UStaticMeshComponent>> Parts;

    PRSim::BodySolver Solver;
    FPRBodyLook Look;
    float SmoothFear = 0.0f;
    float SmoothEffort = 0.0f;
};
