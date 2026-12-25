#include "Actors/PRLevelActor.h"

#include "Camera/PlayerCameraManager.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "Scalability.h"

#include "Actors/PRShapes.h"
#include "Framework/PRGameState.h"
#include "PRCommon.h"

namespace
{
constexpr double kMinX = -30.0, kMaxX = 242.0, kHalfY = 34.0, kCell = 0.5;
constexpr int32 kChunkCells = 64;
constexpr double kPlank = 0.36;
}

APRLevelActor::APRLevelActor()
{
    PrimaryActorTick.bCanEverTick = true;
    Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    // Statis: CharacterMovement tidak menganggapnya pijakan bergerak, yang tidak bisa dirujuk lintas jaringan.
    Root->SetMobility(EComponentMobility::Static);
    SetRootComponent(Root);
}

void APRLevelActor::BeginPlay()
{
    Super::BeginPlay();
    BuildTerrain();
    BuildBridge();
    BuildObstacles();
    if (!IsNetMode(NM_DedicatedServer)) { BuildScenery(); }
}

double APRLevelActor::TerrainHeight(const PRSim::Level01& Source, double X, double Y)
{
    // Di jembatan, Sample() mengembalikan tinggi papan; mesh tanah memerlukan dasar sungai di bawahnya.
    if (PRSim::Level01::SectionAt(X) == PRSim::Section::Bridge)
    {
        const double Center = PRSim::Level01::PathY(X), Edge = PRSim::Level01::kBridgeHalfWidth + 0.02;
        if (FMath::Abs(Y - Center) < Edge) { Y = Center + (Y >= Center ? Edge : -Edge); }
    }
    // Perbukitan rendah di tepi supaya cakrawala tidak kosong.
    const double Rim = PRSim::SmoothStep(20.0, 33.0, FMath::Abs(Y));
    return Source.Sample(X, Y).Height + Rim * (2.2 + 1.2 * FMath::Sin(X * 0.07) + 0.6 * FMath::Sin(X * 0.19 + Y));
}

void APRLevelActor::BuildTerrain()
{
    using PRSim::Surface;
    const FLinearColor Colors[] = {
        FLinearColor(0.30f, 0.20f, 0.11f), FLinearColor(0.20f, 0.13f, 0.07f), FLinearColor(0.13f, 0.09f, 0.05f), FLinearColor(0.22f, 0.32f, 0.12f),
        FLinearColor(0.20f, 0.18f, 0.13f), FLinearColor(0.38f, 0.37f, 0.35f), FLinearColor(0.12f, 0.24f, 0.06f)};
    constexpr int32 Grass = 6, Kinds = 7;
    TArray<UMaterialInstanceDynamic*> Materials;
    for (const FLinearColor& Color : Colors) { Materials.Add(PR::MakeColor(this, Color)); }

    const int32 CellsX = FMath::RoundToInt((kMaxX - kMinX) / kCell), CellsY = FMath::RoundToInt(2.0 * kHalfY / kCell);
    for (int32 StartX = 0; StartX < CellsX; StartX += kChunkCells)
    {
        const int32 Width = FMath::Min(kChunkCells, CellsX - StartX);
        struct FSection { TArray<FVector> V; TArray<int32> T; TArray<FVector> N; TArray<FVector2D> UV; TMap<int32, int32> Map; };
        TArray<FSection> Sections;
        Sections.SetNum(Kinds);
        const auto Vertex = [&](FSection& Out, int32 CX, int32 CY)
        {
            const int32 Key = CY * (kChunkCells + 1) + CX;
            if (const int32* Found = Out.Map.Find(Key)) { return *Found; }
            const double X = kMinX + (StartX + CX) * kCell, Y = -kHalfY + CY * kCell;
            const double DX = TerrainHeight(Level, X + 0.1, Y) - TerrainHeight(Level, X - 0.1, Y), DY = TerrainHeight(Level, X, Y + 0.1) - TerrainHeight(Level, X, Y - 0.1);
            const int32 Index = Out.V.Add(FVector(X, Y, TerrainHeight(Level, X, Y)) * 100.0);
            Out.N.Add(FVector(-DX / 0.2, -DY / 0.2, 1.0).GetSafeNormal());
            Out.UV.Add(FVector2D(X * 0.5, Y * 0.5));
            Out.Map.Add(Key, Index);
            return Index;
        };
        for (int32 CX = 0; CX < Width; ++CX)
        {
            for (int32 CY = 0; CY < CellsY; ++CY)
            {
                const double X = kMinX + (StartX + CX + 0.5) * kCell, Y = -kHalfY + (CY + 0.5) * kCell;
                const double Off = FMath::Abs(Y - PRSim::Level01::PathY(X));
                const PRSim::TerrainSample Ground = Level.Sample(X, Y);
                int32 Kind = static_cast<int32>(Ground.Type);
                const bool bOpen = Ground.Type == Surface::DryDirt && Off > 3.2 + 0.5 * FMath::Sin(X * 0.8);
                if (bOpen) { Kind = Grass; }
                if (Ground.Type == Surface::WoodBridge) { Kind = static_cast<int32>(Surface::RiverBed); }
                FSection& Out = Sections[Kind];
                const int32 A = Vertex(Out, CX, CY), B = Vertex(Out, CX + 1, CY), C = Vertex(Out, CX + 1, CY + 1), D = Vertex(Out, CX, CY + 1);
                Out.T.Append({A, D, C, A, C, B});
            }
        }
        UProceduralMeshComponent* Chunk = NewObject<UProceduralMeshComponent>(this);
        Chunk->SetMobility(EComponentMobility::Static);
        Chunk->SetupAttachment(Root);
        Chunk->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
        Chunk->RegisterComponent();
        int32 Index = 0;
        for (int32 Kind = 0; Kind < Kinds; ++Kind)
        {
            FSection& Out = Sections[Kind];
            if (Out.T.Num() == 0) { continue; }
            Chunk->CreateMeshSection_LinearColor(Index, Out.V, Out.T, Out.N, Out.UV, TArray<FLinearColor>(), TArray<FProcMeshTangent>(), true);
            Chunk->SetMaterial(Index++, Materials[Kind]);
        }
        Chunks.Add(Chunk);
    }
}

void APRLevelActor::BuildBridge()
{
    const double From = PRSim::Level01::SectionStart(PRSim::Section::Bridge), To = PRSim::Level01::SectionStart(PRSim::Section::River);
    // Pijakan tetap untuk CharacterMovement; ayunan hanya mengubah tampilan papan dan fisika rumah.
    TArray<FVector> V;
    TArray<int32> T;
    TArray<FVector> N;
    TArray<FVector2D> UV;
    for (double X = From; X <= To + 0.01; X += 1.0)
    {
        const double Center = PRSim::Level01::PathY(X), Z = Level.Sample(X, Center).Height;
        for (const double Side : {-1.0, 1.0})
        {
            V.Add(FVector(X, Center + Side * PRSim::Level01::kBridgeHalfWidth, Z) * 100.0);
            N.Add(FVector::UpVector);
            UV.Add(FVector2D(X, Side));
        }
        const int32 Base = V.Num() - 4;
        if (Base >= 0) { T.Append({Base, Base + 1, Base + 3, Base, Base + 3, Base + 2}); }
    }
    DeckCollision = NewObject<UProceduralMeshComponent>(this);
    DeckCollision->SetMobility(EComponentMobility::Static);
    DeckCollision->SetupAttachment(Root);
    DeckCollision->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
    DeckCollision->RegisterComponent();
    DeckCollision->CreateMeshSection_LinearColor(0, V, T, N, UV, TArray<FLinearColor>(), TArray<FProcMeshTangent>(), true);
    DeckCollision->SetVisibility(false);
    if (IsNetMode(NM_DedicatedServer)) { return; }

    Planks = PR::AddInstances(Root, PR::EShape::Cube, PR::MakeColor(this, FLinearColor(0.33f, 0.21f, 0.11f)), true);
    for (double X = From + kPlank * 0.5; X < To; X += kPlank) { Planks->AddInstance(FTransform::Identity); }
    UInstancedStaticMeshComponent* Posts = PR::AddInstances(Root, PR::EShape::Cylinder, PR::MakeColor(this, FLinearColor(0.20f, 0.12f, 0.07f)), true);
    for (double X = From + 3.0; X < To - 2.0; X += 4.0)
    {
        for (const double Side : {-1.0, 1.0})
        {
            const FVector Top(X * 100.0, (PRSim::Level01::PathY(X) + Side * (PRSim::Level01::kBridgeHalfWidth + 0.05)) * 100.0, 130.0);
            Posts->AddInstance(PR::SegmentTransform(Top - FVector(0.0, 0.0, 300.0), Top, 9.0f));
        }
    }
}

void APRLevelActor::BuildObstacles()
{
    using PR::EShape;
    using PRSim::ObstacleKind;
    FRandomStream Random(77);
    UMaterialInterface* Rock = PR::MakeColor(this, FLinearColor(0.28f, 0.28f, 0.27f));
    UMaterialInterface* Wood = PR::MakeColor(this, FLinearColor(0.26f, 0.16f, 0.08f));
    UMaterialInterface* Leaf = PR::MakeColor(this, FLinearColor(0.08f, 0.22f, 0.05f));
    Trunks = PR::AddInstances(Root, EShape::Cylinder, PR::MakeColor(this, FLinearColor(0.33f, 0.26f, 0.18f)), true);
    Leaves = PR::AddInstances(Root, EShape::Cube, PR::MakeColor(this, FLinearColor(0.10f, 0.28f, 0.06f)), true);
    for (const PRSim::Obstacle& Item : Level.GetObstacles())
    {
        const FVector Base = PR::ToCm(Item.Base);
        const double Diameter = Item.Radius * 200.0, Height = Item.Height * 100.0;
        // Tabrakan pemain memakai silinder dengan ukuran yang sama seperti di simulasi.
        UStaticMeshComponent* Shape = PR::AddShape(Root, EShape::Cylinder, Base + FVector(0.0, 0.0, Height * 0.5), FVector(Diameter, Diameter, Height), Wood);
        Shape->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
        Shape->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
        switch (Item.Kind)
        {
        case ObstacleKind::Palm:
            Shape->SetVisibility(false);
            AddPalm(Base, Height, Random);
            break;
        case ObstacleKind::Tree:
            for (int32 I = 0; I < 5; ++I)
            {
                UStaticMeshComponent* Crown = PR::AddShape(Root, EShape::Sphere, Base + FVector(Random.FRandRange(-130.0f, 130.0f), Random.FRandRange(-130.0f, 130.0f), Height * Random.FRandRange(0.75f, 1.05f)), FVector(Random.FRandRange(230.0f, 340.0f)) * FVector(1.0, 1.0, 0.7), Leaf);
                Crown->SetCastHiddenShadow(true);
                Canopy.Add(Crown);
            }
            break;
        case ObstacleKind::Rock:
            Shape->SetVisibility(false);
            PR::AddShape(Root, EShape::Sphere, Base + FVector(0.0, 0.0, Height * 0.32), FVector(Diameter * 1.15, Diameter, Height * 1.25), Rock, FRotator(Random.FRandRange(-12.0f, 12.0f), Random.FRandRange(0.0f, 180.0f), 0.0f));
            break;
        case ObstacleKind::Well:
            Shape->SetMaterial(0, Rock);
            break;
        default: break;
        }
    }
    // Bilah pagar di antara tiang-tiang permukiman.
    UInstancedStaticMeshComponent* Rails = PR::AddInstances(Root, EShape::Cylinder, PR::MakeColor(this, FLinearColor(0.50f, 0.42f, 0.18f)), true);
    for (const PRSim::Obstacle& A : Level.GetObstacles())
    {
        for (const PRSim::Obstacle& B : Level.GetObstacles())
        {
            if (A.Kind != ObstacleKind::Fence || B.Kind != ObstacleKind::Fence || B.Base.X <= A.Base.X || B.Base.X - A.Base.X > 6.5 || FMath::Abs(B.Base.Y - A.Base.Y) > 4.0) { continue; }
            for (const double Z : {50.0, 100.0}) { Rails->AddInstance(PR::SegmentTransform(PR::ToCm(A.Base) + FVector(0.0, 0.0, Z), PR::ToCm(B.Base) + FVector(0.0, 0.0, Z), 3.5f)); }
        }
    }
    // Gerobak untuk kejadian penghalang jalan; muncul hanya bila snapshot menyebutkannya.
    Cart = NewObject<USceneComponent>(this);
    Cart->SetupAttachment(Root);
    Cart->RegisterComponent();
    PR::AddShape(Cart, EShape::Cube, FVector(0.0, 0.0, 80.0), FVector(150.0, 90.0, 55.0), Wood);
    for (const double Side : {-1.0, 1.0}) { PR::AddShape(Cart, EShape::Cylinder, FVector(0.0, Side * 52.0, 45.0), FVector(90.0, 90.0, 9.0), Wood, FRotator(0.0, 0.0, 90.0)); }
    PR::AddShape(Cart, EShape::Sphere, FVector(0.0, 0.0, 115.0), FVector(130.0, 85.0, 70.0), PR::MakeColor(this, FLinearColor(0.62f, 0.52f, 0.20f)));
    Cart->SetVisibility(false, true);
}

void APRLevelActor::AddPalm(const FVector& Base, double Height, FRandomStream& Random)
{
    // Batang melengkung sedikit; pelepah menjuntai dari pucuk.
    const FVector Bend(Random.FRandRange(-90.0f, 90.0f), Random.FRandRange(-90.0f, 90.0f), 0.0);
    FVector Last = Base;
    for (int32 I = 1; I <= 5; ++I)
    {
        const double U = I / 5.0;
        const FVector Next = Base + FVector(0.0, 0.0, Height * U) + Bend * (U * U);
        Trunks->AddInstance(PR::SegmentTransform(Last, Next, static_cast<float>(17.0 - 7.0 * U)));
        Last = Next;
    }
    for (int32 I = 0; I < 9; ++I)
    {
        const double Angle = I * 2.0 * UE_DOUBLE_PI / 9.0 + Random.FRandRange(-0.15f, 0.15f);
        const FVector Out(FMath::Cos(Angle), FMath::Sin(Angle), 0.0);
        const FVector Elbow = Last + Out * 150.0 + FVector(0.0, 0.0, 45.0), Tip = Last + Out * 300.0 - FVector(0.0, 0.0, 60.0);
        for (const TPair<FVector, FVector>& Piece : {TPair<FVector, FVector>(Last, Elbow), TPair<FVector, FVector>(Elbow, Tip)})
        {
            const FVector Along = Piece.Value - Piece.Key;
            Leaves->AddInstance(FTransform(FRotationMatrix::MakeFromXZ(Along, FVector::UpVector).ToQuat(), (Piece.Key + Piece.Value) * 0.5, FVector(Along.Size() * 0.0104, 0.42, 0.03)));
        }
    }
}

void APRLevelActor::AddVillageHouse(const FVector& Base, double Yaw, UMaterialInterface* Wall, UMaterialInterface* RoofMaterial)
{
    using PR::EShape;
    USceneComponent* House = NewObject<USceneComponent>(this);
    House->SetupAttachment(Root);
    House->SetRelativeLocationAndRotation(Base, FRotator(0.0, Yaw, 0.0));
    House->RegisterComponent();
    for (const double X : {-250.0, 0.0, 250.0}) { for (const double Y : {-170.0, 170.0}) { PR::AddShape(House, EShape::Cylinder, FVector(X, Y, 80.0), FVector(18.0, 18.0, 160.0), Wall); } }
    PR::AddShape(House, EShape::Cube, FVector(0.0, 0.0, 255.0), FVector(560.0, 390.0, 190.0), Wall);
    // Dua bidang atap miring dari kubus tipis.
    for (const double Side : {-1.0, 1.0}) { PR::AddShape(House, EShape::Cube, FVector(0.0, Side * 118.0, 425.0), FVector(650.0, 330.0, 10.0), RoofMaterial, FRotator(0.0, 0.0, Side * 42.0)); }
    for (int32 I = 0; I < 6; ++I) { PR::AddShape(House, EShape::Cube, FVector(330.0 + 24.0 * (5 - I), 0.0, 14.0 + 28.0 * I), FVector(26.0, 90.0, 6.0), Wall); }
}

void APRLevelActor::BuildScenery()
{
    using PR::EShape;
    // Kerapatan mengikuti mutu dedaunan, jadi preset Rendah benar-benar mengurangi beban.
    const int32 Quality = FMath::Clamp(Scalability::GetQualityLevels().FoliageQuality, 0, 3);
    const float Density = Quality == 0 ? 0.3f : Quality == 1 ? 0.6f : 1.0f;
    FRandomStream Random(2024);
    const auto Ground = [this](double X, double Y) { return FVector(X, Y, TerrainHeight(Level, X, Y)) * 100.0; };

    // Padi berbaris di petak sawah.
    UInstancedStaticMeshComponent* Rice = PR::AddInstances(Root, EShape::Cone, PR::MakeColor(this, FLinearColor(0.28f, 0.42f, 0.08f)), Quality >= 2);
    Rice->SetCullDistances(4000, Quality >= 2 ? 9000 : 6000);
    for (double X = 23.0; X < 57.0; X += 0.55 / Density)
    {
        for (double Off = 4.6; Off < 19.0; Off += 0.5)
        {
            for (const double Side : {-1.0, 1.0})
            {
                const double Y = PRSim::Level01::PathY(X) + Side * Off + Random.FRandRange(-0.08f, 0.08f);
                Rice->AddInstance(PR::ShapeTransform(Ground(X, Y) + FVector(0.0, 0.0, 30.0), FVector(17.0, 17.0, Random.FRandRange(62.0f, 86.0f))));
            }
        }
    }
    // Rumput liar di luar jalur.
    UInstancedStaticMeshComponent* Tufts = PR::AddInstances(Root, EShape::Cone, PR::MakeColor(this, FLinearColor(0.13f, 0.30f, 0.07f)), false);
    Tufts->SetCullDistances(3000, 6500);
    for (int32 I = 0; I < FMath::RoundToInt(5200 * Density); ++I)
    {
        const double X = Random.FRandRange(-25.0f, 238.0f), Off = Random.FRandRange(3.8f, 26.0f) * (Random.FRand() < 0.5f ? -1.0f : 1.0f), Y = PRSim::Level01::PathY(X) + Off;
        const PRSim::TerrainSample At = Level.Sample(X, Y);
        if (At.Type != PRSim::Surface::DryDirt || At.WaterDepth > 0.0) { continue; }
        Tufts->AddInstance(PR::ShapeTransform(Ground(X, Y) + FVector(0.0, 0.0, 9.0), FVector(16.0, 16.0, Random.FRandRange(20.0f, 46.0f))));
    }
    // Barisan kelapa dan rumpun bambu sebagai bingkai.
    for (int32 I = 0; I < FMath::RoundToInt(64 * FMath::Max(Density, 0.5f)); ++I)
    {
        const double X = Random.FRandRange(-22.0f, 236.0f), Side = Random.FRand() < 0.5f ? -1.0 : 1.0, Off = Random.FRandRange(12.0f, 30.0f);
        const PRSim::Section Where = PRSim::Level01::SectionAt(X);
        if (Where == PRSim::Section::Bridge || Where == PRSim::Section::River || (Where == PRSim::Section::RiceField && Off < 21.0)) { continue; }
        AddPalm(Ground(X, PRSim::Level01::PathY(X) + Side * Off), Random.FRandRange(650.0f, 1050.0f), Random);
    }
    UInstancedStaticMeshComponent* Bamboo = PR::AddInstances(Root, EShape::Cylinder, PR::MakeColor(this, FLinearColor(0.36f, 0.42f, 0.12f)), true);
    for (const double X : {66.0, 74.0, 85.0, 131.0, 153.0})
    {
        for (int32 I = 0; I < 16; ++I)
        {
            const FVector Foot = Ground(X + Random.FRandRange(-1.2f, 1.2f), PRSim::Level01::PathY(X) + (FMath::Fmod(X, 2.0) < 1.0 ? 9.0 : -9.0) + Random.FRandRange(-1.2f, 1.2f));
            Bamboo->AddInstance(PR::SegmentTransform(Foot, Foot + FVector(Random.FRandRange(-120.0f, 120.0f), Random.FRandRange(-120.0f, 120.0f), Random.FRandRange(620.0f, 900.0f)), 5.0f));
        }
    }
    // Rumah warga di permukiman dan di awal jalur.
    UMaterialInterface* Wall = PR::MakeColor(this, FLinearColor(0.32f, 0.20f, 0.11f));
    UMaterialInterface* RoofMaterial = PR::MakeColor(this, FLinearColor(0.17f, 0.11f, 0.08f));
    for (const FVector2D& Spot : {FVector2D(162.0, 10.5), FVector2D(171.0, -11.0), FVector2D(181.0, 11.0), FVector2D(190.0, -10.5), FVector2D(-2.0, 12.0), FVector2D(9.0, -13.0)})
    {
        AddVillageHouse(Ground(Spot.X, PRSim::Level01::PathY(Spot.X) + Spot.Y), Spot.Y > 0.0 ? -90.0 : 90.0, Wall, RoofMaterial);
    }
    // Umpak batu dan umbul-umbul di titik tujuan.
    UMaterialInterface* Stone = PR::MakeColor(this, FLinearColor(0.55f, 0.54f, 0.50f));
    const FVector Goal = PR::ToCm(PRSim::Level01::GoalPosition());
    for (int32 I = 0; I < PRSim::kPostCount; ++I)
    {
        const FVector Post = PR::ToCm(PRSim::HouseCarryingSystem::PostLocal(I, PRSim::CarryTuning()));
        PR::AddShape(Root, EShape::Cylinder, Goal + FVector(Post.X, Post.Y, 1.0), FVector(70.0, 70.0, 5.0), Stone);
    }
    UMaterialInterface* Banner = PR::MakeColor(this, FLinearColor(0.75f, 0.12f, 0.08f));
    for (const double X : {-420.0, 420.0}) { for (const double Y : {-330.0, 330.0})
    {
        PR::AddShape(Root, EShape::Cylinder, Goal + FVector(X, Y, 200.0), FVector(8.0, 8.0, 400.0), Wall);
        PR::AddShape(Root, EShape::Cube, Goal + FVector(X, Y + 26.0, 300.0), FVector(3.0, 46.0, 170.0), Banner);
    } }
    // Air sungai dan genangan sawah.
    UMaterialInterface* Water = PR::MakeColor(this, FLinearColor(0.05f, 0.16f, 0.18f));
    const double RiverFrom = 93.5, RiverTo = 153.0;
    PR::AddShape(Root, EShape::Cube, FVector((RiverFrom + RiverTo) * 50.0, 0.0, PRSim::Level01::WaterLevel() * 100.0 - 1.0), FVector((RiverTo - RiverFrom) * 100.0, 5600.0, 2.0), Water)->SetCastShadow(false);
    PR::AddShape(Root, EShape::Cube, FVector(4000.0, 200.0, -34.0), FVector(3300.0, 4300.0, 2.0), Water)->SetCastShadow(false);
}

void APRLevelActor::ClearCameraView(const FVector& Target)
{
    const APlayerCameraManager* Camera = UGameplayStatics::GetPlayerCameraManager(this, 0);
    if (!Camera) { return; }
    const FVector Eye = Camera->GetCameraLocation();
    for (UStaticMeshComponent* Crown : Canopy)
    {
        const bool bClear = FMath::PointDistToSegment(Crown->GetComponentLocation(), Eye, Target) > 260.0;
        if (Crown->IsVisible() != bClear) { Crown->SetVisibility(bClear); }
    }
}

void APRLevelActor::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
    const APRGameState* State = GetWorld()->GetGameState<APRGameState>();
    if (!Planks || !State || !State->HasView()) { return; }
    const PRSim::Level01& Now = State->GetViewLevel();
    const double From = PRSim::Level01::SectionStart(PRSim::Section::Bridge);
    TArray<FTransform> Transforms;
    Transforms.Reserve(Planks->GetInstanceCount());
    for (int32 I = 0; I < Planks->GetInstanceCount(); ++I)
    {
        const double X = From + kPlank * (I + 0.5), Center = PRSim::Level01::PathY(X);
        const double Z = Now.Sample(X, Center).Height, Edge = Now.Sample(X, Center + 1.0).Height;
        const FQuat Roll(FVector::ForwardVector, FMath::Atan2(Edge - Z, 1.0));
        Transforms.Add(FTransform(Roll, FVector(X, Center, Z - 0.03) * 100.0, FVector(kPlank * 0.93, PRSim::Level01::kBridgeHalfWidth * 2.0, 0.06)));
    }
    Planks->BatchUpdateInstancesTransforms(0, Transforms, true, true, true);

    const PRSim::Snapshot& View = State->GetView();
    ClearCameraView(PR::ToCm(View.Pos));
    const bool bCart = View.CartX > 0.0;
    if (Cart->IsVisible() != bCart) { Cart->SetVisibility(bCart, true); }
    if (bCart)
    {
        const double Y = PRSim::Level01::PathY(View.CartX) + View.CartSide * 2.6;
        Cart->SetWorldLocationAndRotation(FVector(View.CartX, Y, Now.Sample(View.CartX, Y).Height) * 100.0, FRotator(0.0, 70.0, 0.0));
    }
}
