// Pembuat bentuk PLACEHOLDER dari mesh dasar engine. Aset final menggantikannya lewat Documentation/BLENDER_PIPELINE.md.
#pragma once

#include "CoreMinimal.h"

class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class USceneComponent;
class UStaticMesh;
class UStaticMeshComponent;

namespace PR
{
enum class EShape : uint8 { Cube, Sphere, Cylinder, Cone };

UStaticMesh* GetShape(EShape Shape);
UMaterialInterface* GetBaseMaterial();
UMaterialInstanceDynamic* MakeColor(UObject* Outer, const FLinearColor& Color);
void SetColor(UMaterialInstanceDynamic* Material, const FLinearColor& Color);

// Size adalah ukuran penuh dalam sentimeter. Komponen langsung terdaftar dan tanpa tabrakan.
UStaticMeshComponent* AddShape(USceneComponent* Parent, EShape Shape, const FVector& Center, const FVector& Size, UMaterialInterface* Material,
    const FRotator& Rotation = FRotator::ZeroRotator);
UInstancedStaticMeshComponent* AddInstances(USceneComponent* Parent, EShape Shape, UMaterialInterface* Material, bool bShadow);
// Silinder/kapsul yang membentang dari A ke B.
FTransform SegmentTransform(const FVector& A, const FVector& B, float Radius);
FTransform ShapeTransform(const FVector& Center, const FVector& Size, const FQuat& Rotation = FQuat::Identity);
}
