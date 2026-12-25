#include "Actors/PRShapes.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/PackageName.h"

namespace PR
{
UStaticMesh* GetShape(EShape Shape)
{
    // Dimuat sekali lalu tetap direferensikan komponen; folder ini selalu ikut di-cook (Config/DefaultGame.ini).
    static const TCHAR* const Paths[] = {TEXT("/Engine/BasicShapes/Cube.Cube"), TEXT("/Engine/BasicShapes/Sphere.Sphere"),
        TEXT("/Engine/BasicShapes/Cylinder.Cylinder"), TEXT("/Engine/BasicShapes/Cone.Cone")};
    return LoadObject<UStaticMesh>(nullptr, Paths[static_cast<int32>(Shape)]);
}

UMaterialInterface* GetBaseMaterial()
{
    // M_Dasar dibuat Tools/Unreal/create_materials.py dengan izin instancing, yang dibutuhkan build paket.
    // Tanpa aset itu, editor memakai material bawaan engine.
    static const TCHAR* const Package = TEXT("/Game/PindahRumah/Materials/M_Dasar");
    if (FPackageName::DoesPackageExist(Package)) { return LoadObject<UMaterialInterface>(nullptr, Package); }
    return LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
}

UMaterialInstanceDynamic* MakeColor(UObject* Outer, const FLinearColor& Color)
{
    UMaterialInstanceDynamic* Material = UMaterialInstanceDynamic::Create(GetBaseMaterial(), Outer);
    SetColor(Material, Color);
    return Material;
}

void SetColor(UMaterialInstanceDynamic* Material, const FLinearColor& Color)
{
    if (Material) { Material->SetVectorParameterValue(TEXT("Color"), Color); }
}

UStaticMeshComponent* AddShape(USceneComponent* Parent, EShape Shape, const FVector& Center, const FVector& Size, UMaterialInterface* Material, const FRotator& Rotation)
{
    UStaticMeshComponent* Mesh = NewObject<UStaticMeshComponent>(Parent->GetOwner());
    Mesh->SetStaticMesh(GetShape(Shape));
    Mesh->SetMaterial(0, Material);
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Mesh->SetupAttachment(Parent);
    Mesh->SetRelativeTransform(ShapeTransform(Center, Size, Rotation.Quaternion()));
    Mesh->RegisterComponent();
    return Mesh;
}

UInstancedStaticMeshComponent* AddInstances(USceneComponent* Parent, EShape Shape, UMaterialInterface* Material, bool bShadow)
{
    UInstancedStaticMeshComponent* Mesh = NewObject<UInstancedStaticMeshComponent>(Parent->GetOwner());
    Mesh->SetStaticMesh(GetShape(Shape));
    Mesh->SetMaterial(0, Material);
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Mesh->SetCastShadow(bShadow);
    Mesh->SetupAttachment(Parent);
    Mesh->RegisterComponent();
    return Mesh;
}

FTransform SegmentTransform(const FVector& A, const FVector& B, float Radius)
{
    const FVector Axis = B - A;
    const double Length = FMath::Max(Axis.Size(), 0.1);
    return FTransform(FRotationMatrix::MakeFromZ(Axis / Length).ToQuat(), (A + B) * 0.5, FVector(Radius * 0.02, Radius * 0.02, Length * 0.01));
}

FTransform ShapeTransform(const FVector& Center, const FVector& Size, const FQuat& Rotation) { return FTransform(Rotation, Center, Size * 0.01); }
}
