#include "Actors/PRBodyComponent.h"

#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

#include "Actors/PRShapes.h"
#include "PRCommon.h"

FPRBodyLook UPRBodyComponent::GetLook(int32 Character)
{
    static const FLinearColor Shirts[] = {{0.55f, 0.12f, 0.08f}, {0.10f, 0.35f, 0.30f}, {0.70f, 0.48f, 0.10f}, {0.16f, 0.20f, 0.45f},
        {0.35f, 0.10f, 0.32f}, {0.65f, 0.62f, 0.55f}, {0.12f, 0.12f, 0.14f}, {0.20f, 0.42f, 0.12f}};
    static const FLinearColor Sarongs[] = {{0.12f, 0.10f, 0.25f}, {0.50f, 0.10f, 0.12f}, {0.10f, 0.22f, 0.14f}, {0.55f, 0.35f, 0.10f},
        {0.10f, 0.28f, 0.34f}, {0.36f, 0.08f, 0.10f}, {0.45f, 0.40f, 0.20f}, {0.22f, 0.12f, 0.08f}};
    const int32 Index = FMath::Abs(Character) % 8;
    FPRBodyLook Result;
    Result.Shirt = Shirts[Index];
    Result.Sarong = Sarongs[Index];
    Result.bConeHat = Index % 3 == 1;
    Result.Hat = Result.bConeHat ? FLinearColor(0.62f, 0.48f, 0.25f) : FLinearColor(0.04f, 0.04f, 0.05f);
    Result.Skin = FLinearColor(0.40f, 0.23f, 0.13f) * (0.85f + 0.05f * (Index % 5));
    Result.Skin.A = 1.0f;
    return Result;
}

void UPRBodyComponent::Build(const FPRBodyLook& InLook)
{
    Look = InLook;
    if (IsBuilt()) { return; }
    UMaterialInstanceDynamic* Skin = PR::MakeColor(this, Look.Skin);
    UMaterialInstanceDynamic* Shirt = PR::MakeColor(this, Look.Shirt);
    UMaterialInstanceDynamic* Sarong = PR::MakeColor(this, Look.Sarong);
    UMaterialInstanceDynamic* Hatted = PR::MakeColor(this, Look.Hat);
    UMaterialInstanceDynamic* White = PR::MakeColor(this, FLinearColor(0.9f, 0.9f, 0.88f));
    UMaterialInstanceDynamic* Dark = PR::MakeColor(this, FLinearColor(0.03f, 0.02f, 0.02f));

    const auto Add = [this](PR::EShape Shape, UMaterialInstanceDynamic* Material)
    {
        UStaticMeshComponent* Mesh = PR::AddShape(this, Shape, FVector::ZeroVector, FVector(1.0), Material);
        // Ditempatkan langsung di dunia tiap frame, jadi tidak ikut transform induknya.
        Mesh->SetUsingAbsoluteLocation(true);
        Mesh->SetUsingAbsoluteRotation(true);
        Mesh->SetUsingAbsoluteScale(true);
        Parts.Add(Mesh);
    };
    using PR::EShape;
    Add(EShape::Cylinder, Shirt);                                  // Torso
    Add(EShape::Sphere, Shirt);                                    // Belly
    Add(EShape::Sphere, Skin);                                     // Head
    Add(Look.bConeHat ? EShape::Cone : EShape::Cylinder, Hatted);  // Hat
    Add(EShape::Cone, Sarong);                                     // Skirt
    for (int32 I = 0; I < 2; ++I) { Add(EShape::Cylinder, Shirt); }   // lengan atas
    for (int32 I = 0; I < 2; ++I) { Add(EShape::Cylinder, Skin); }    // lengan bawah
    for (int32 I = 0; I < 2; ++I) { Add(EShape::Sphere, Skin); }      // tangan
    for (int32 I = 0; I < 2; ++I) { Add(EShape::Cylinder, Sarong); }  // paha
    for (int32 I = 0; I < 2; ++I) { Add(EShape::Cylinder, Skin); }    // betis
    for (int32 I = 0; I < 2; ++I) { Add(EShape::Sphere, Skin); }      // telapak
    for (int32 I = 0; I < 2; ++I) { Add(EShape::Sphere, White); }     // mata
    for (int32 I = 0; I < 2; ++I) { Add(EShape::Cube, Dark); }        // alis
    Add(EShape::Sphere, Dark);                                     // Mouth
    check(Parts.Num() == PartCount);
}

void UPRBodyComponent::Place(EPart Part, const FTransform& Transform) { Parts[Part]->SetWorldTransform(Transform); }

FVector UPRBodyComponent::GetHeadLocation() const { return PR::ToCm(Solver.GetPose().Head); }

void UPRBodyComponent::Animate(float DeltaTime, const PRSim::BodyInput& Input, float Fear, float Effort)
{
    if (!IsBuilt()) { return; }
    const PRSim::BodyPose& Pose = Solver.Step(DeltaTime, Input);
    SmoothFear = FMath::FInterpTo(SmoothFear, Fear, DeltaTime, 6.0f);
    SmoothEffort = FMath::FInterpTo(SmoothEffort, Effort, DeltaTime, 4.0f);

    const FVector Pelvis = PR::ToCm(Pose.Pelvis), Chest = PR::ToCm(Pose.Chest), Neck = PR::ToCm(Pose.Neck), HeadAt = PR::ToCm(Pose.Head);
    const FVector Forward(FMath::Cos(Pose.Yaw), FMath::Sin(Pose.Yaw), 0.0);
    const FVector Up = (HeadAt - Neck).GetSafeNormal(UE_SMALL_NUMBER, FVector::UpVector);
    const FMatrix HeadBasis = FRotationMatrix::MakeFromZX(Up, Forward);
    const FVector Face = HeadBasis.GetUnitAxis(EAxis::X), Side = HeadBasis.GetUnitAxis(EAxis::Y);
    const FQuat HeadRotation = HeadBasis.ToQuat();

    Place(Torso, PR::SegmentTransform(Pelvis, Chest + (Neck - Chest) * 0.6, 16.0f));
    Place(Belly, PR::ShapeTransform(Pelvis + (Chest - Pelvis) * 0.25, FVector(33.0, 35.0, 34.0)));
    Place(Head, PR::ShapeTransform(HeadAt, FVector(20.0, 18.0, 24.0), HeadRotation));
    Place(Hat, PR::ShapeTransform(HeadAt + Up * (Look.bConeHat ? 14.0 : 11.0), Look.bConeHat ? FVector(46.0, 46.0, 17.0) : FVector(20.5, 19.5, 9.0), HeadRotation));
    Place(Skirt, PR::ShapeTransform(Pelvis - FVector(0.0, 0.0, 14.0), FVector(44.0, 44.0, 62.0)));
    for (int32 I = 0; I < 2; ++I)
    {
        const auto At = [I](EPart Left) { return static_cast<EPart>(Left + I); };
        Place(At(UpperArmL), PR::SegmentTransform(PR::ToCm(Pose.Shoulder[I]), PR::ToCm(Pose.Elbow[I]), 5.2f));
        Place(At(ForearmL), PR::SegmentTransform(PR::ToCm(Pose.Elbow[I]), PR::ToCm(Pose.Hand[I]), 4.2f));
        Place(At(HandL), PR::ShapeTransform(PR::ToCm(Pose.Hand[I]), FVector(9.0)));
        Place(At(ThighL), PR::SegmentTransform(PR::ToCm(Pose.Hip[I]), PR::ToCm(Pose.Knee[I]), 7.4f));
        Place(At(ShinL), PR::SegmentTransform(PR::ToCm(Pose.Knee[I]), PR::ToCm(Pose.Foot[I]) + FVector(0.0, 0.0, 5.0), 5.0f));
        Place(At(FootL), PR::ShapeTransform(PR::ToCm(Pose.Foot[I]) + FVector(0.0, 0.0, 4.0) + Forward * 5.0, FVector(24.0, 10.0, 8.0), Forward.ToOrientationQuat()));

        // Takut: mata membelalak dan alis naik. Menahan beban: mata menyipit dan alis turun ke tengah.
        const double Sign = I == 0 ? -1.0 : 1.0;
        const FVector Eye = HeadAt + Face * 8.8 + Side * (Sign * 4.0) + Up * 2.0;
        const double Open = 3.0 + 2.2 * SmoothFear - 1.6 * SmoothEffort;
        Place(At(EyeL), PR::ShapeTransform(Eye, FVector(2.4, 3.6, FMath::Max(Open, 0.9)), HeadRotation));
        const FQuat BrowRoll(Face, FMath::DegreesToRadians(Sign * (14.0 * SmoothFear - 20.0 * SmoothEffort)));
        Place(At(BrowL), PR::ShapeTransform(Eye + Up * (3.0 + 1.8 * SmoothFear - 0.9 * SmoothEffort) + Face * 0.4, FVector(1.2, 4.8, 1.1), BrowRoll * HeadRotation));
    }
    Place(Mouth, PR::ShapeTransform(HeadAt + Face * 8.6 - Up * 5.2, FVector(1.8, 5.5 - 1.5 * SmoothFear + 1.0 * SmoothEffort, 1.0 + 4.5 * SmoothFear), HeadRotation));
}
