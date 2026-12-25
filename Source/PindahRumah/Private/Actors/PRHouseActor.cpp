#include "Actors/PRHouseActor.h"

#include "Components/StaticMeshComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

#include "Actors/PRBodyComponent.h"
#include "Actors/PRShapes.h"
#include "Framework/PRGameMode.h"
#include "Framework/PRGameState.h"
#include "Framework/PRMatchComponent.h"
#include "Framework/PRPlayerController.h"
#include "PRCommon.h"

static TAutoConsoleVariable<int32> CVarPRDebug(TEXT("pr.Debug"), 0,
    TEXT("1: tampilkan titik berat, pegangan, gaya, keseimbangan, tabrakan, dan kecepatan sudut rumah. Gaya hanya ada di host."), ECVF_Cheat);

namespace
{
const PRSim::CarryTuning GHouse{};
const FLinearColor GWood(0.24f, 0.13f, 0.06f);
const FLinearColor GWoodLight(0.42f, 0.26f, 0.13f);
const FLinearColor GBamboo(0.55f, 0.47f, 0.20f);
const FLinearColor GThatch(0.20f, 0.15f, 0.10f);
}

APRHouseActor::APRHouseActor()
{
    PrimaryActorTick.bCanEverTick = true;
    Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    SetRootComponent(Root);
    Cutaway = CreateDefaultSubobject<USceneComponent>(TEXT("Cutaway"));
    Cutaway->SetupAttachment(Root);
    Roof = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Roof"));
    Roof->SetupAttachment(Cutaway);
    Roof->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Grandma = CreateDefaultSubobject<UPRBodyComponent>(TEXT("Grandma"));
    Grandma->SetupAttachment(Root);
}

void APRHouseActor::BeginPlay()
{
    Super::BeginPlay();
    BuildHouse();
    BuildRoof();
    BuildItems();
    FPRBodyLook Look;
    Look.Shirt = FLinearColor(0.45f, 0.10f, 0.22f);
    Look.Sarong = FLinearColor(0.30f, 0.20f, 0.08f);
    Look.Hat = FLinearColor(0.55f, 0.55f, 0.56f); // sanggul beruban
    Grandma->Build(Look);
}

void APRHouseActor::BuildHouse()
{
    using PR::EShape;
    UMaterialInstanceDynamic* Wood = PR::MakeColor(this, GWood);
    UMaterialInstanceDynamic* Floor = PR::MakeColor(this, GWoodLight);
    UMaterialInstanceDynamic* Bamboo = PR::MakeColor(this, GBamboo);
    WallColor = PR::MakeColor(this, FLinearColor(0.36f, 0.22f, 0.11f));

    const double HX = GHouse.HalfExtents.X * 100.0, HY = GHouse.HalfExtents.Y * 100.0, FloorZ = GHouse.FloorZ * 100.0;
    for (int32 I = 0; I < PRSim::kPostCount; ++I)
    {
        const FVector Foot = PR::ToCm(PRSim::HouseCarryingSystem::PostLocal(I, GHouse));
        const double Top = FloorZ + 215.0;
        PR::AddShape(Root, EShape::Cylinder, FVector(Foot.X, Foot.Y, (Foot.Z + Top) * 0.5), FVector(17.0, 17.0, Top - Foot.Z), Wood);
        PR::AddShape(Root, EShape::Cylinder, Foot + FVector(0.0, 0.0, 6.0), FVector(26.0, 26.0, 12.0), Wood);
    }
    // Papan lantai terpisah supaya arah rumah dan kemiringan mudah terbaca.
    for (int32 I = 0; I < 12; ++I)
    {
        PR::AddShape(Root, EShape::Cube, FVector(-HX + 25.0 + 50.0 * I, 0.0, FloorZ - 4.0), FVector(48.0, HY * 2.0, 7.0), I % 2 ? Floor : Wood);
    }
    // Balok usungan bambu: dua panjang di sisi, dua melintang di ujung.
    const double GripZ = GHouse.GripZ * 100.0;
    for (const double Side : {-1.0, 1.0})
    {
        PR::AddShape(Root, EShape::Cylinder, FVector(0.0, Side * (HY + 30.0), GripZ), FVector(11.0, 11.0, HX * 2.0 + 90.0), Bamboo, FRotator(90.0, 0.0, 0.0));
        PR::AddShape(Root, EShape::Cylinder, FVector(Side * (HX + 30.0), 0.0, GripZ - 9.0), FVector(11.0, 11.0, HY * 2.0 + 90.0), Bamboo, FRotator(0.0, 0.0, 90.0));
    }
    for (const double X : {-200.0, 0.0, 200.0})
    {
        PR::AddShape(Root, EShape::Cylinder, FVector(X, 0.0, GripZ + 9.0), FVector(10.0, 10.0, HY * 2.0 + 70.0), Bamboo, FRotator(0.0, 0.0, 90.0));
    }

    // Dinding setinggi 1.9 m dengan bukaan jendela; bagian atas ikut hilang dalam tampilan potongan.
    const auto Wall = [this, FloorZ](USceneComponent* Parent, const FVector& Center, const FVector& Size) { PR::AddShape(Parent, EShape::Cube, Center + FVector(0.0, 0.0, FloorZ), Size, WallColor); };
    for (const double Side : {-1.0, 1.0})
    {
        Wall(Root, FVector(0.0, Side * (HY - 4.0), 32.0), FVector(HX * 2.0, 6.0, 64.0));
        Wall(Cutaway, FVector(0.0, Side * (HY - 4.0), 175.0), FVector(HX * 2.0, 6.0, 40.0));
        for (const double X : {-HX + 40.0, -95.0, 95.0, HX - 40.0}) { Wall(Cutaway, FVector(X, Side * (HY - 4.0), 110.0), FVector(75.0, 6.0, 92.0)); }
    }
    Wall(Root, FVector(-HX + 4.0, 0.0, 32.0), FVector(6.0, HY * 2.0, 64.0));
    Wall(Cutaway, FVector(-HX + 4.0, 0.0, 130.0), FVector(6.0, HY * 2.0, 132.0));
    // Sisi depan punya pintu.
    for (const double Side : {-1.0, 1.0})
    {
        Wall(Root, FVector(HX - 4.0, Side * 122.0, 32.0), FVector(6.0, 150.0, 64.0));
        Wall(Cutaway, FVector(HX - 4.0, Side * 122.0, 130.0), FVector(6.0, 150.0, 132.0));
    }
    // Tangga dilepas dan diikat di samping selama rumah berpindah.
    for (const double Rail : {-14.0, 14.0}) { PR::AddShape(Root, EShape::Cube, FVector(40.0, HY + 12.0, FloorZ - 40.0 + Rail), FVector(190.0, 5.0, 6.0), Wood); }
    for (int32 I = 0; I < 6; ++I) { PR::AddShape(Root, EShape::Cube, FVector(-40.0 + 32.0 * I, HY + 12.0, FloorZ - 40.0), FVector(6.0, 5.0, 30.0), Wood); }

    UMaterialInstanceDynamic* Free = PR::MakeColor(this, PR::WarnColor());
    for (int32 I = 0; I < PRSim::kGripCount; ++I)
    {
        GripMarks.Add(PR::AddShape(Root, EShape::Sphere, PR::ToCm(PRSim::HouseCarryingSystem::GripLocal(I, GHouse)), FVector(19.0), Free));
    }
    Snag = PR::AddShape(Root, EShape::Sphere, FVector::ZeroVector, FVector(70.0, 70.0, 26.0), PR::MakeColor(this, FLinearColor(0.10f, 0.20f, 0.05f)));
    Snag->SetVisibility(false);
}

void APRHouseActor::BuildRoof()
{
    // Atap pelana curam khas rumah panggung Bugis, dengan timpalaja bersusun di kedua ujung.
    TArray<FVector> Vertices;
    TArray<int32> Triangles;
    TArray<FVector> Normals;
    TArray<FVector2D> UVs;
    const auto Quad = [&](const FVector& A, const FVector& B, const FVector& C, const FVector& D)
    {
        const FVector Normal = FVector::CrossProduct(C - A, B - A).GetSafeNormal();
        for (const double Flip : {1.0, -1.0})
        {
            const int32 Base = Vertices.Num();
            Vertices.Append({A, B, C, D});
            for (int32 I = 0; I < 4; ++I) { Normals.Add(Normal * Flip); }
            UVs.Append({FVector2D(0.0, 0.0), FVector2D(1.0, 0.0), FVector2D(1.0, 1.0), FVector2D(0.0, 1.0)});
            if (Flip > 0.0) { Triangles.Append({Base, Base + 1, Base + 2, Base, Base + 2, Base + 3}); }
            else { Triangles.Append({Base, Base + 2, Base + 1, Base, Base + 3, Base + 2}); }
        }
    };
    const double HX = GHouse.HalfExtents.X * 100.0 + 45.0, HY = GHouse.HalfExtents.Y * 100.0 + 45.0, Eave = GHouse.FloorZ * 100.0 + 185.0, Ridge = Eave + 185.0;
    for (const double Side : {-1.0, 1.0})
    {
        Quad(FVector(-HX, Side * HY, Eave), FVector(HX, Side * HY, Eave), FVector(HX, 0.0, Ridge), FVector(-HX, 0.0, Ridge));
    }
    Roof->CreateMeshSection_LinearColor(0, Vertices, Triangles, Normals, UVs, TArray<FLinearColor>(), TArray<FProcMeshTangent>(), false);
    Roof->SetMaterial(0, PR::MakeColor(this, GThatch));

    Vertices.Reset();
    Triangles.Reset();
    Normals.Reset();
    UVs.Reset();
    for (const double End : {-1.0, 1.0})
    {
        for (int32 Tier = 0; Tier < 3; ++Tier)
        {
            const double X = End * (HX - 22.0 + 6.0 * Tier), Low = Eave + 58.0 * Tier, High = Low + 54.0;
            const auto Half = [HY, Eave, Ridge](double Z) { return HY * (Ridge - Z) / (Ridge - Eave) * 0.94; };
            Quad(FVector(X, -Half(Low), Low), FVector(X, Half(Low), Low), FVector(X, Half(High), High), FVector(X, -Half(High), High));
        }
    }
    Roof->CreateMeshSection_LinearColor(1, Vertices, Triangles, Normals, UVs, TArray<FLinearColor>(), TArray<FProcMeshTangent>(), false);
    Roof->SetMaterial(1, PR::MakeColor(this, GWoodLight));
}

void APRHouseActor::BuildItems()
{
    using PR::EShape;
    UMaterialInstanceDynamic* Wood = PR::MakeColor(this, FLinearColor(0.33f, 0.15f, 0.05f));
    UMaterialInstanceDynamic* Clay = PR::MakeColor(this, FLinearColor(0.48f, 0.20f, 0.10f));
    UMaterialInstanceDynamic* Metal = PR::MakeColor(this, FLinearColor(0.35f, 0.36f, 0.38f));
    UMaterialInstanceDynamic* Cloth = PR::MakeColor(this, FLinearColor(0.75f, 0.68f, 0.45f));
    for (int32 I = 0; I < PRSim::kItemCount; ++I)
    {
        // Titik nol tiap barang ada di pusat kotaknya, sama dengan PRSim::ItemPose.
        USceneComponent* Pivot = NewObject<USceneComponent>(this);
        Pivot->SetupAttachment(Root);
        Pivot->RegisterComponent();
        Items.Add(Pivot);
        const FVector Size = PR::ToCm(PRSim::GetItemDef(I).Half) * 2.0;
        const auto Legs = [&](double Height, double Inset)
        {
            for (const double X : {-1.0, 1.0}) { for (const double Y : {-1.0, 1.0}) { PR::AddShape(Pivot, EShape::Cube, FVector(X * (Size.X * 0.5 - Inset), Y * (Size.Y * 0.5 - Inset), (Height - Size.Z) * 0.5), FVector(5.0, 5.0, Height), Wood); } }
        };
        switch (static_cast<PRSim::ItemKind>(I))
        {
        case PRSim::ItemKind::Cabinet:
            PR::AddShape(Pivot, EShape::Cube, FVector::ZeroVector, Size, Wood);
            for (const double Side : {-1.0, 1.0}) { PR::AddShape(Pivot, EShape::Cube, FVector(Size.X * 0.5, Side * Size.Y * 0.24, 0.0), FVector(3.0, Size.Y * 0.42, Size.Z * 0.86), WallColor); }
            break;
        case PRSim::ItemKind::Stove:
            PR::AddShape(Pivot, EShape::Cube, FVector(0.0, 0.0, -Size.Z * 0.1), FVector(Size.X, Size.Y, Size.Z * 0.8), Clay);
            PR::AddShape(Pivot, EShape::Sphere, FVector(0.0, 0.0, Size.Z * 0.42), FVector(30.0, 30.0, 22.0), Metal);
            Fire = PR::AddShape(Pivot, EShape::Cone, FVector(0.0, 0.0, Size.Z * 0.8), FVector(40.0, 40.0, 70.0), PR::MakeColor(this, FLinearColor(4.0f, 1.1f, 0.1f)));
            Fire->SetVisibility(false);
            break;
        case PRSim::ItemKind::Table:
            PR::AddShape(Pivot, EShape::Cube, FVector(0.0, 0.0, Size.Z * 0.5 - 3.0), FVector(Size.X, Size.Y, 6.0), Wood);
            Legs(Size.Z - 6.0, 6.0);
            break;
        case PRSim::ItemKind::ChairA:
        case PRSim::ItemKind::ChairB:
            PR::AddShape(Pivot, EShape::Cube, FVector(0.0, 0.0, -2.0), FVector(Size.X, Size.Y, 5.0), Wood);
            PR::AddShape(Pivot, EShape::Cube, FVector(-Size.X * 0.5 + 3.0, 0.0, Size.Z * 0.25), FVector(5.0, Size.Y, Size.Z * 0.5), Wood);
            Legs(Size.Z * 0.5, 4.0);
            break;
        case PRSim::ItemKind::Utensils:
            PR::AddShape(Pivot, EShape::Cylinder, FVector(0.0, 0.0, -Size.Z * 0.2), FVector(Size.X, Size.Y, Size.Z * 0.6), Metal);
            PR::AddShape(Pivot, EShape::Sphere, FVector(4.0, -3.0, Size.Z * 0.2), FVector(Size.X * 0.7, Size.Y * 0.7, Size.Z * 0.5), Metal);
            break;
        case PRSim::ItemKind::Jar:
            PR::AddShape(Pivot, EShape::Sphere, FVector::ZeroVector, Size, Clay);
            PR::AddShape(Pivot, EShape::Cylinder, FVector(0.0, 0.0, Size.Z * 0.44), FVector(Size.X * 0.5, Size.Y * 0.5, Size.Z * 0.14), Clay);
            break;
        case PRSim::ItemKind::Photo:
            PR::AddShape(Pivot, EShape::Cube, FVector::ZeroVector, Size, Wood);
            PR::AddShape(Pivot, EShape::Cube, FVector::ZeroVector, FVector(Size.X * 1.06, Size.Y * 0.8, Size.Z * 0.8), Cloth);
            break;
        }
    }
}

void APRHouseActor::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
    const APRGameState* State = GetWorld()->GetGameState<APRGameState>();
    if (!State || !State->HasView()) { return; }
    const PRSim::Snapshot& View = State->GetView();
    SetActorTransform(PR::ToTransform(View.Pos, View.Rot));
    UpdateCutaway();
    UpdateItems(*State);
    UpdateGrandma(*State, DeltaTime);
    UpdateGrips(*State);

    if (FMath::Abs(static_cast<float>(View.Integrity) - ShownIntegrity) > 0.5f)
    {
        ShownIntegrity = static_cast<float>(View.Integrity);
        PR::SetColor(WallColor, FMath::Lerp(FLinearColor(0.10f, 0.08f, 0.07f), FLinearColor(0.36f, 0.22f, 0.11f), ShownIntegrity / 100.0f));
    }
    Snag->SetVisibility(View.SnaggedPost >= 0);
    if (View.SnaggedPost >= 0) { Snag->SetRelativeLocation(PR::ToCm(PRSim::HouseCarryingSystem::PostLocal(View.SnaggedPost, GHouse))); }
#if ENABLE_DRAW_DEBUG
    if (CVarPRDebug.GetValueOnGameThread() > 0) { DrawDebug(*State); }
#endif
}

void APRHouseActor::UpdateCutaway()
{
    const APRPlayerController* PC = Cast<APRPlayerController>(GEngine->GetFirstLocalPlayerController(GetWorld()));
    const PRSim::NetPlayer* Me = PC ? PC->GetMyView() : nullptr;
    const bool bInside = Me && Me->Mode == PRSim::PlayerMode::Inside && PC->GetPRGameState()->Stage == EPRStage::Match;
    if (Cutaway->IsVisible() == bInside) { Cutaway->SetVisibility(!bInside, true); }
}

void APRHouseActor::UpdateItems(const APRGameState& State)
{
    const PRSim::Snapshot& View = State.GetView();
    for (int32 I = 0; I < Items.Num(); ++I)
    {
        PRSim::Vec3 Center;
        PRSim::Quat Rotation;
        const PRSim::NetItem& Item = View.Items[I];
        PRSim::ItemPose(I, Item.X, Item.Y, Item.Tip, Item.TipAxis, GHouse.FloorZ, Center, Rotation);
        Items[I]->SetRelativeTransform(PR::ToTransform(Center, Rotation));
    }
    const bool bFire = View.Fire > 0.01;
    Fire->SetVisibility(bFire);
    if (bFire)
    {
        const double Flicker = 0.85 + 0.25 * FMath::Sin(GetWorld()->GetTimeSeconds() * 23.0);
        Fire->SetRelativeScale3D(FVector(0.35 + 0.6 * View.Fire, 0.35 + 0.6 * View.Fire, (0.5 + 1.1 * View.Fire) * Flicker));
    }
}

void APRHouseActor::UpdateGrandma(const APRGameState& State, float DeltaTime)
{
    const PRSim::Snapshot& View = State.GetView();
    const FVector Up = GetActorQuat().GetUpVector();
    static const PRSim::Vec3 Seat = PRSim::Grandma().Pos;
    const double Slide = View.GrandmaPoseState == PRSim::GrandmaPose::Seated ? 0.0 : 0.35;
    PRSim::BodyInput Input;
    Input.Root = View.Pos + View.Rot.Rotate({Seat.X + Slide, Seat.Y, GHouse.FloorZ});
    Input.Yaw = View.Rot.Yaw() + 0.5;
    Input.Up = PRSim::Vec3(Up.X, Up.Y, Up.Z);
    Input.Vel = View.Vel;
    Input.bSeated = View.GrandmaPoseState != PRSim::GrandmaPose::OnFloor;
    Input.bDown = View.GrandmaPoseState == PRSim::GrandmaPose::OnFloor;
    const PRSim::Vec3 Floor = Input.Root;
    Input.Ground = [Floor, Up](double X, double Y) { return Floor.Z - ((X - Floor.X) * Up.X + (Y - Floor.Y) * Up.Y) / FMath::Max(Up.Z, 0.5); };
    const float Fear = FMath::Clamp(1.1f - static_cast<float>(View.GrandmaComposure) / 80.0f, 0.0f, 1.0f);
    // Saat takut, nenek mengangkat kedua tangan.
    if (Fear > 0.5f && !Input.bDown)
    {
        const double Shake = 0.05 * FMath::Sin(GetWorld()->GetTimeSeconds() * 14.0);
        Input.bHands = true;
        for (int32 H = 0; H < 2; ++H) { Input.Hands[H] = Input.Root + PRSim::Quat::FromYaw(Input.Yaw).Rotate({0.25, H == 0 ? -0.24 : 0.24, 1.15 + Shake}); }
    }
    Grandma->Animate(DeltaTime, Input, Fear, 0.0f);
}

void APRHouseActor::UpdateGrips(const APRGameState& State)
{
    // Penanda hanya muncul bagi pengangkat yang sedang bebas; yang terdekat membesar.
    const APRPlayerController* PC = Cast<APRPlayerController>(GEngine->GetFirstLocalPlayerController(GetWorld()));
    const PRSim::NetPlayer* Me = PC ? PC->GetMyView() : nullptr;
    const bool bShow = Me && Me->Role == PRSim::PlayerRole::Carrier && Me->Mode == PRSim::PlayerMode::Free;
    for (int32 I = 0; I < GripMarks.Num(); ++I)
    {
        const bool bFree = bShow && State.GetView().Grips[I].PlayerId < 0;
        GripMarks[I]->SetVisibility(bFree);
        if (bFree) { GripMarks[I]->SetRelativeScale3D(FVector(PC->GetNearbyGrip() == I ? 0.30 + 0.03 * FMath::Sin(GetWorld()->GetTimeSeconds() * 8.0) : 0.17)); }
    }
}

void APRHouseActor::DrawDebug(const APRGameState& State) const
{
#if ENABLE_DRAW_DEBUG
    const UWorld* World = GetWorld();
    const PRSim::Snapshot& View = State.GetView();
    const FTransform Transform = GetActorTransform();
    for (int32 I = 0; I < PRSim::kGripCount; ++I)
    {
        const FVector Grip = Transform.TransformPosition(PR::ToCm(PRSim::HouseCarryingSystem::GripLocal(I, GHouse)));
        const PRSim::NetGrip& Hold = View.Grips[I];
        DrawDebugSphere(World, Grip, 12.0f, 8, Hold.PlayerId >= 0 ? FColor::Green : FColor(90, 90, 90), false, -1.0f, SDPG_Foreground);
        if (Hold.PlayerId >= 0) { DrawDebugString(World, Grip, FString::Printf(TEXT("P%d %.0f%% st%.0f%%"), Hold.PlayerId, Hold.Load * 100.0, Hold.Stamina * 100.0), nullptr, FColor::White, 0.0f); }
    }
    const TCHAR* const Names[] = {TEXT("DIAM"), TEXT("STABIL"), TEXT("GOYAH"), TEXT("KRITIS")};
    DrawDebugString(World, Transform.GetLocation() + FVector(0.0, 0.0, 260.0),
        FString::Printf(TEXT("%s  miring %.1f  stabil %.2f  utuh %.0f"), Names[static_cast<int32>(View.Balance)], FMath::RadiansToDegrees(View.Rot.Tilt()), View.Stability, View.Integrity), nullptr, FColor::Yellow, 0.0f);

    const APRGameMode* Mode = World->GetAuthGameMode<APRGameMode>();
    const PRSim::MatchSim* Sim = Mode ? Mode->GetMatch()->GetSim() : nullptr;
    if (!Sim) { return; }
    const PRSim::HouseCarryingSystem& House = Sim->GetHouse();
    const FVector Mass = PR::ToCm(House.WorldPoint(House.CenterOfMassLocal()));
    DrawDebugSphere(World, Mass, 16.0f, 12, FColor::Magenta, false, -1.0f, SDPG_Foreground, 2.0f);
    DrawDebugLine(World, Mass, FVector(Mass.X, Mass.Y, State.GroundHeight(Mass.X / 100.0, Mass.Y / 100.0) * 100.0), FColor::Magenta, false, -1.0f, SDPG_Foreground, 2.0f);
    for (int32 I = 0; I < PRSim::kGripCount; ++I)
    {
        const PRSim::Carrier& Carrier = House.GetCarriers()[I];
        if (!Carrier.IsActive()) { continue; }
        const FVector From = PR::ToCm(House.WorldPoint(PRSim::HouseCarryingSystem::GripLocal(I, GHouse)));
        DrawDebugDirectionalArrow(World, From, From + FVector(Carrier.Force.X, Carrier.Force.Y, Carrier.Force.Z) * 0.08, 20.0f, FColor::Cyan, false, -1.0f, SDPG_Foreground, 3.0f);
    }
    const PRSim::HouseState& S = House.GetState();
    const FVector Center = PR::ToCm(S.Pos);
    DrawDebugDirectionalArrow(World, Center, Center + FVector(S.AngVel.X, S.AngVel.Y, S.AngVel.Z) * 400.0, 24.0f, FColor::Orange, false, -1.0f, SDPG_Foreground, 4.0f);
    for (const PRSim::ImpactEvent& Impact : House.GetImpacts()) { DrawDebugPoint(World, PR::ToCm(Impact.Point), 22.0f, FColor::Red, false, 1.5f, SDPG_Foreground); }
#endif
}
