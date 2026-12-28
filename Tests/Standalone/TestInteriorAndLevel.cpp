#include "PRSim/PRDirector.h"
#include "PRSim/PRScore.h"
#include "TestFramework.h"

using namespace PRSim;

namespace
{
const std::vector<ImpactEvent> kNoImpacts;
HouseState Tilted(double Deg, const Vec3& Axis = {1, 0, 0})
{
    HouseState H; H.Rot = Quat::FromAxisAngle(Axis, DegToRad(Deg)); H.Balance = BalanceState::Stable; return H;
}
bool Run(HouseInteriorSystem& S, const HouseState& H, double Sec, InteriorEventType Watch = InteriorEventType::GrandmaPraise)
{
    bool bSeen = false;
    for (int I = 0, N = static_cast<int>(Sec * 60); I < N; ++I)
    {
        S.Step(1.0 / 60, H, kNoImpacts);
        for (const InteriorEvent& E : S.GetEvents()) { bSeen |= E.Type == Watch; }
    }
    return bSeen;
}
}

PR_TEST(Interior_DatarTidakAdaYangBergerak)
{
    HouseInteriorSystem S; Run(S, Tilted(0), 20);
    for (int I = 0; I < kItemCount; ++I) { EXPECT_NEAR((S.GetItems()[I].Pos - GetItemDef(I).Start).Length2D(), 0, 1e-6); }
    EXPECT_TRUE(S.GetGrandma().Mood == GrandmaMood::Calm);
}
PR_TEST(Interior_MiringRinganBarangLicinBergeserDulu)
{
    HouseInteriorSystem S; Run(S, Tilted(4), 3);
    EXPECT_GT((S.GetItems()[5].Pos - GetItemDef(5).Start).Length2D(), 0.1);
    EXPECT_NEAR((S.GetItems()[0].Pos - GetItemDef(0).Start).Length2D(), 0, 0.02);
}
PR_TEST(Interior_MiringBeratLemariTumbang)
{
    HouseInteriorSystem S; EXPECT_TRUE(Run(S, Tilted(20, {0, 1, 0}), 6, InteriorEventType::ItemFell));
    EXPECT_TRUE(S.GetItems()[0].State == ItemState::Fallen);
    for (const Item& I : S.GetItems()) { EXPECT_TRUE(std::fabs(I.Pos.X) <= 2.7 && std::fabs(I.Pos.Y) <= 1.7); }
}
PR_TEST(Interior_PenjagaMenahanLemariTetapTegak)
{
    HouseInteriorSystem S; S.EnterGuard();
    GuardInput In; In.Move = Vec3{GetItemDef(0).Start.X - 0.7, GetItemDef(0).Start.Y, 0} * 0.5;
    for (int I = 0; I < 240 && (S.GetGuard().Motion.Pos - GetItemDef(0).Start).Length2D() > 0.8; ++I) { S.SetGuardInput(In); S.Step(1.0 / 60, Tilted(0), kNoImpacts); }
    In.Move = Vec3(); In.bInteract = true; S.SetGuardInput(In);
    Run(S, Tilted(20, {0, 1, 0}), 5);
    EXPECT_TRUE(S.GetItems()[0].State != ItemState::Fallen);
}
PR_TEST(Interior_MenegakkanBarangJatuh)
{
    HouseInteriorSystem S; S.EnterGuard();
    Item& Chair = S.MutableItemsForTest()[3]; Chair.State = ItemState::Fallen; Chair.Tip = kPi / 2; Chair.Pos = {0.6, 0, 0};
    GuardInput In; In.bInteract = true; S.SetGuardInput(In);
    EXPECT_TRUE(Run(S, Tilted(0), 3, InteriorEventType::ItemRecovered));
    EXPECT_TRUE(S.GetItems()[3].State != ItemState::Fallen);
}
PR_TEST(Interior_DorongMemindahkanBarang)
{
    HouseInteriorSystem S; S.EnterGuard(); S.MutableItemsForTest()[3].Pos = {0.7, -0.2, 0};
    GuardInput In; In.bPush = true; S.SetGuardInput(In); Run(S, Tilted(0), 1);
    EXPECT_GT(S.GetItems()[3].Pos.X, 0.9);
}
PR_TEST(Interior_KomporJatuhMenyalaDanBisaDipadamkan)
{
    HouseInteriorSystem S; S.EnterGuard();
    Item& Stove = S.MutableItemsForTest()[1]; Stove.State = ItemState::Fallen; Stove.Tip = kPi / 2; Stove.Pos = {0.6, 0, 0};
    EXPECT_TRUE(Run(S, Tilted(0), 3, InteriorEventType::FireStarted)); EXPECT_TRUE(S.IsOnFire());
    GuardInput In; In.bInteract = true; S.SetGuardInput(In);
    EXPECT_TRUE(Run(S, Tilted(0), 3, InteriorEventType::FireOut)); EXPECT_TRUE(!S.IsOnFire());
}
PR_TEST(Nenek_TakutMerosotLaluDiselamatkan)
{
    HouseInteriorSystem S; EXPECT_TRUE(Run(S, Tilted(16), 5, InteriorEventType::GrandmaFell));
    EXPECT_TRUE(S.GetGrandma().Pose == GrandmaPose::OnFloor);
    EXPECT_LT(S.GetGrandma().Composure, 85);
    S.EnterGuard(); GuardInput In;
    for (int I = 0; I < 300; ++I)
    {
        const Vec3 D = S.GetGrandma().Pos - S.GetGuard().Motion.Pos; In.bInteract = D.Length2D() < 0.7;
        In.Move = In.bInteract ? Vec3() : D; S.SetGuardInput(In); S.Step(1.0 / 60, Tilted(0), kNoImpacts);
    }
    EXPECT_TRUE(S.GetGrandma().Pose == GrandmaPose::Seated);
}
PR_TEST(Nenek_MemujiPerjalananMulus)
{
    HouseInteriorSystem S; EXPECT_TRUE(Run(S, Tilted(1), 16, InteriorEventType::GrandmaPraise));
}
PR_TEST(Interior_BarangRebahTidakMenembusDinding)
{
    // Tiap arah miring dan tiap barang: ujung yang rebah tetap di dalam ruangan, dan tidak ada lompatan posisi.
    for (int Dir = 0; Dir < 8; ++Dir)
    {
        const double A = Dir * kPi / 4.0;
        HouseInteriorSystem S;
        const HouseState H = Tilted(16, {std::cos(A), std::sin(A), 0});
        double Worst = -10.0; // jarak terjauh melewati dinding 3 x 2 m
        for (int T = 0; T < 60 * 25; ++T)
        {
            S.Step(1.0 / 60, H, kNoImpacts);
            for (int I = 0; I < kItemCount; ++I)
            {
                const Item& It = S.GetItems()[I];
                const Vec3 Half = GetItemDef(I).Half;
                Vec3 Center; Quat Rot;
                ItemPose(I, It.Pos.X, It.Pos.Y, It.Tip, It.TipAxis, 0.0, Center, Rot);
                for (int C = 0; C < 8; ++C)
                {
                    const Vec3 P = Center + Rot.Rotate({C & 1 ? Half.X : -Half.X, C & 2 ? Half.Y : -Half.Y, C & 4 ? Half.Z : -Half.Z});
                    Worst = std::max({Worst, std::fabs(P.X) - 3.0, std::fabs(P.Y) - 2.0});
                }
            }
        }
        EXPECT_TRUE(Worst < 0.0);
    }
}
PR_TEST(Interior_TidakAdaNaNPadaGoncanganEkstrem)
{
    HouseInteriorSystem S; S.EnterGuard(); Random R(7); HouseState H;
    for (int I = 0; I < 6000; ++I)
    {
        H.Rot = Quat::FromAxisAngle({std::cos(I * 0.1), std::sin(I * 0.1), 0}, R.Range(0, 0.38)); H.Accel = {R.Range(-40, 40), R.Range(-40, 40), R.Range(-40, 40)};
        GuardInput In; In.Move = {R.Range(-1, 1), R.Range(-1, 1), 0}; In.bInteract = R.Unit() > 0.5; In.bPush = R.Unit() > 0.5; S.SetGuardInput(In);
        S.Step(1.0 / 60, H, kNoImpacts);
    }
    for (const Item& I : S.GetItems()) { EXPECT_TRUE(I.Pos.IsFinite() && I.Vel.IsFinite() && std::isfinite(I.Tip)); }
}
PR_TEST(Level_JalurMenerusDanBolehDilalui)
{
    for (int Id = 0; Id < kLevelCount; ++Id)
    {
        LevelMap L(static_cast<LevelId>(Id)); double Prev = L.Sample(0, L.PathY(0)).Height;
        for (int I = 0; I < L.NumHerd(); ++I) { L.SetHerdAway(I, 1.0); }
        for (double X = 0; X < L.Length(); X += 0.1)
        {
            const double H = L.Sample(X, L.PathY(X)).Height;
            EXPECT_LT(std::fabs(H - Prev), 0.06); Prev = H;
            EXPECT_LT(std::fabs(L.PathYaw(X)), DegToRad(35));
            EXPECT_LT(L.Sample(X, L.PathY(X)).WaterDepth, 0.7);
        }
        // Rumah yang mengikuti jalur tidak boleh terhalang.
        for (double X = 4; X < L.GoalX(); X += 0.25)
        {
            const Quat Q = Quat::FromYaw(L.PathYaw(X));
            for (const Obstacle& O : L.GetObstacles())
            {
                const Vec3 R = Q.Unrotate({O.Base.X - X, O.Base.Y - L.PathY(X), 0});
                const Vec3 N{Clamp(R.X, -3, 3), Clamp(R.Y, -2, 2), 0};
                EXPECT_GT((R - N).Length2D(), O.Radius + 0.25);
            }
        }
    }
}
PR_TEST(Level_DataSetiapLevelLengkap)
{
    for (int Id = 0; Id < kLevelCount; ++Id)
    {
        const LevelMap L(static_cast<LevelId>(Id)); const LevelDef& D = L.Def();
        EXPECT_TRUE(L.Id() == static_cast<LevelId>(Id)); EXPECT_TRUE(L.NumStages() >= 3 && L.NumStages() <= kMaxStages && L.NumHerd() <= kMaxHerd);
        EXPECT_TRUE(D.Stages.front().From == 0.0 && D.Stages.front().Kind == Section::Start && D.Stages.back().Kind == Section::Goal);
        for (int I = 0; I < L.NumStages(); ++I) { EXPECT_GT(L.StageFrom(I + 1), L.StageFrom(I) + 10); EXPECT_TRUE(L.StageAt(L.StageFrom(I) + 1) == I); }
        EXPECT_GT(D.GoalX, D.Stages.back().From + 5); EXPECT_GT(D.Length, D.GoalX + 5);
        EXPECT_TRUE(D.Medals[0] < D.Medals[1] && D.Medals[1] < D.Medals[2] && D.ParTime > 60);
    }
}
PR_TEST(Level_KesulitanNaikBertahap)
{
    LevelMap L;
    EXPECT_NEAR(L.Sample(10, 0).Traction, 1, 1e-9);
    EXPECT_LT(L.Sample(75, L.PathY(75)).Traction, 0.6);
    EXPECT_TRUE(L.Sample(110, 0).Type == Surface::WoodBridge);
    EXPECT_GT(L.Sample(110, 5).WaterDepth, 1.0);
    EXPECT_GT(L.Sample(142, L.PathY(142)).WaterDepth, 0.3);
    L.SetWetness(1); EXPECT_LT(L.Sample(10, 0).Traction, 0.8);
}
PR_TEST(Director_SelaluAdaPeringatanDanHanyaDiTempatnya)
{
    for (int Seed = 1; Seed <= 40; ++Seed)
    {
        EventDirector D(Seed); DirectorContext C; C.bMoving = true; double Since = 0; EventType Prev = EventType::None;
        for (int I = 0; I < 60 * 300; ++I)
        {
            C.Where = static_cast<Section>(I / (60 * 45) % kSectionCount);
            const bool bStart = D.Step(1.0 / 60, C);
            if (D.Current().Type != Prev && D.Current().Type != EventType::None) { Since = 0; EXPECT_TRUE(EventDirector::AllowedIn(D.Current().Type, C.Where)); }
            Prev = D.Current().Type; Since += 1.0 / 60;
            if (bStart) { EXPECT_GT(Since, 2.4); }
        }
    }
}
PR_TEST(Director_MemberiJedaSaatTimKewalahan)
{
    EventDirector D(3); DirectorContext C; C.bMoving = true; C.Where = Section::Mud; C.Stability = 0; C.PlayersDown = 1;
    for (int I = 0; I < 60 * 120; ++I) { D.Step(1.0 / 60, C); EXPECT_TRUE(D.Current().Type == EventType::None); }
}
PR_TEST(Skor_SempurnaDanBuruk)
{
    HouseInteriorSystem S; MatchStats M; M.Time = 200; M.StabilitySum = 200; M.CarriedTime = 200; M.ComposureSum = 200 * 100; M.CalloutsSynced = 3;
    const ScoreCard A = ComputeScore(M, 100, S, 300); EXPECT_TRUE(A.Total == 10000 && A.Stars == 5 && A.bNextUnlocked);
    for (Item& I : S.MutableItemsForTest()) { I.State = ItemState::Fallen; }
    M.Time = 2000; M.ComposureSum = 0; M.StabilitySum = 0; M.CalloutsSynced = 0; M.Collapses = 3;
    const ScoreCard B = ComputeScore(M, 20, S, 300); EXPECT_LT(B.Total, 1500); EXPECT_TRUE(B.Stars == 1 && !B.bNextUnlocked);
}
