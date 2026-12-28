#include "PRSim/PRHouseCarrying.h"
#include "TestFramework.h"

using namespace PRSim;

namespace
{
struct FlatTerrain : ITerrain
{
    double SlopeY = 0.0, Traction = 1.0;
    TerrainSample Sample(double, double Y) const override
    {
        TerrainSample S; S.Height = SlopeY * Y; S.Traction = Traction; return S;
    }
};
const std::vector<Obstacle> kNoObstacles;

void Run(HouseCarryingSystem& H, const ITerrain& T, double Seconds, const std::vector<Obstacle>& O = kNoObstacles)
{
    for (int I = 0, N = static_cast<int>(Seconds * 60.0); I < N; ++I) { H.Step(1.0 / 60.0, T, O); }
}
HouseCarryingSystem MakeCarried(const std::vector<int>& Grips, const ITerrain& T)
{
    HouseCarryingSystem H;
    H.SetMassForCarriers(static_cast<int>(Grips.size()));
    H.Reset(0, 0, 0, T);
    for (size_t I = 0; I < Grips.size(); ++I) { H.Attach(static_cast<int>(I), Grips[I]); }
    Run(H, T, 4.0);
    return H;
}
void SetAll(HouseCarryingSystem& H, const Vec3& Move, double Lift = 0.0)
{
    for (int P = 0; P < kMaxPlayers; ++P) { CarrierInput In; In.Move = Move; In.Lift = Lift; H.SetInput(P, In); }
}
}

PR_TEST(Quat_RotasiDanYaw)
{
    const Quat Q = Quat::FromYaw(DegToRad(90));
    const Vec3 V = Q.Rotate({1, 0, 0});
    EXPECT_NEAR(V.X, 0, 1e-9); EXPECT_NEAR(V.Y, 1, 1e-9);
    EXPECT_NEAR(Q.Yaw(), kPi / 2, 1e-9); EXPECT_NEAR(Q.Tilt(), 0, 1e-6);
    EXPECT_NEAR(Quat::FromAxisAngle({1, 0, 0}, 0.3).Tilt(), 0.3, 1e-9);
}
PR_TEST(Rumah_DiamDiTanahTanpaPengangkat)
{
    FlatTerrain T; HouseCarryingSystem H; H.Reset(0, 0, 0, T); Run(H, T, 5);
    EXPECT_TRUE(H.GetState().Balance == BalanceState::Resting);
    EXPECT_NEAR(H.GetState().Vel.Length(), 0, 1e-3);
    EXPECT_NEAR(H.GetState().Integrity, 100, 1e-9);
}
PR_TEST(Angkat_EmpatOrangMengangkatDanBebanSamaDenganBerat)
{
    FlatTerrain T; HouseCarryingSystem H = MakeCarried({0, 3, 4, 7}, T);
    EXPECT_TRUE(H.GetState().PostsOnGround == 0);
    EXPECT_TRUE(H.GetState().Balance == BalanceState::Stable);
    double Sum = 0; for (const Carrier& C : H.GetCarriers()) { Sum += C.LoadN; }
    EXPECT_NEAR(Sum, H.TotalMass() * kGravity, 30);
    EXPECT_NEAR(H.GetCarriers()[0].LoadN, H.GetCarriers()[7].LoadN, 20);
}
PR_TEST(Angkat_SatuOrangTidakCukup)
{
    FlatTerrain T; HouseCarryingSystem H; H.SetMassForCarriers(3); H.Reset(0, 0, 0, T); H.Attach(0, 1); Run(H, T, 5);
    EXPECT_GT(H.GetState().PostsOnGround, 1);
    EXPECT_LT(H.GetState().Vel.Length(), 0.02);
}
PR_TEST(Angkat_TigaOrangSegitigaBisa)
{
    FlatTerrain T; HouseCarryingSystem H = MakeCarried({0, 4, 9}, T);
    EXPECT_TRUE(H.GetState().PostsOnGround == 0);
    EXPECT_LT(RadToDeg(H.GetState().Rot.Tilt()), 5);
}
PR_TEST(Posisi_SemuaDiSatuSisiMembuatMiring)
{
    FlatTerrain T; HouseCarryingSystem H = MakeCarried({0, 1, 2, 3}, T);
    EXPECT_GT(RadToDeg(H.GetState().Rot.Tilt()), 3.0);
    EXPECT_GT(H.GetState().PostsOnGround, 0);
}
PR_TEST(Gerak_SearahMajuKonflikDiam)
{
    FlatTerrain T; HouseCarryingSystem H = MakeCarried({0, 3, 4, 7}, T);
    SetAll(H, {1, 0, 0}); Run(H, T, 5);
    EXPECT_GT(H.GetState().Pos.X, 4.0); EXPECT_LT(std::fabs(H.GetState().Pos.Y), 0.05);

    HouseCarryingSystem C = MakeCarried({0, 3, 4, 7}, T);
    for (int P = 0; P < 4; ++P) { CarrierInput In; In.Move = {P % 2 ? -1.0 : 1.0, 0, 0}; C.SetInput(P, In); }
    Run(C, T, 5);
    EXPECT_LT(std::fabs(C.GetState().Pos.X), 0.3);
}
PR_TEST(Gerak_SetiapPemainMemengaruhiRumah)
{
    FlatTerrain T;
    const std::vector<int> Grips{0, 2, 3, 4, 5, 7, 8};
    for (size_t P = 0; P < Grips.size(); ++P)
    {
        HouseCarryingSystem H = MakeCarried(Grips, T);
        CarrierInput In; In.Move = {1, 0, 0}; In.Lift = 1; H.SetInput(static_cast<int>(P), In);
        Run(H, T, 2);
        EXPECT_GT(H.GetState().Pos.X, 0.03);
        EXPECT_GT(RadToDeg(H.GetState().Rot.Tilt()), 0.2);
    }
}
PR_TEST(Gerak_DorongBerlawananSisiMemutar)
{
    FlatTerrain T; HouseCarryingSystem H = MakeCarried({0, 3, 4, 7}, T);
    for (int P = 0; P < 4; ++P) { CarrierInput In; In.Move = {P < 2 ? 1.0 : -1.0, 0, 0}; H.SetInput(P, In); }
    Run(H, T, 2);
    EXPECT_GT(std::fabs(H.GetState().Rot.Yaw()), DegToRad(15));
}
PR_TEST(Keseimbangan_AngkatSatuSisiMiringLaluPulih)
{
    FlatTerrain T; HouseCarryingSystem H = MakeCarried({0, 3, 4, 7}, T);
    for (int P = 0; P < 2; ++P) { CarrierInput In; In.Lift = 1; H.SetInput(P, In); }
    Run(H, T, 2);
    const double Tilted = RadToDeg(H.GetState().Rot.Tilt());
    EXPECT_GT(Tilted, 2);
    SetAll(H, {0, 0, 0}); Run(H, T, 3);
    EXPECT_LT(RadToDeg(H.GetState().Rot.Tilt()), 0.5);
}
PR_TEST(Keseimbangan_BebanGeserMenggeserTitikBerat)
{
    FlatTerrain T; HouseCarryingSystem H = MakeCarried({0, 3, 4, 7}, T);
    H.SetCargo({{{0, 1.5, -0.5}, 120}}); Run(H, T, 3);
    EXPECT_GT(H.CenterOfMassLocal().Y, 0.1);
    EXPECT_GT(H.GetCarriers()[4].LoadN, H.GetCarriers()[0].LoadN + 200);
}
PR_TEST(Batas_MiringTidakMelebihiMaksimum)
{
    FlatTerrain T; T.SlopeY = 0.6; HouseCarryingSystem H; H.SetMassForCarriers(4); H.Reset(0, 0, 0, T);
    for (int P = 0; P < 4; ++P) { H.Attach(P, P); }
    double Max = 0;
    for (int I = 0; I < 1200; ++I)
    {
        for (int P = 0; P < 4; ++P) { CarrierInput In; In.Lift = (I / 30) % 2 ? 1 : -1; In.Move = {0, (I / 45) % 2 ? 1.0 : -1.0, 0}; H.SetInput(P, In); }
        H.Step(1.0 / 60, T, kNoObstacles); Max = std::max(Max, RadToDeg(H.GetState().Rot.Tilt()));
        EXPECT_TRUE(H.GetState().Pos.IsFinite());
    }
    EXPECT_LT(Max, H.GetTuning().MaxTiltDeg + 0.01);
}
PR_TEST(Pemulihan_SatuPemainLepasTimMasihMenahan)
{
    FlatTerrain T; HouseCarryingSystem H = MakeCarried({0, 1, 3, 4, 7}, T);
    H.Detach(1); Run(H, T, 3);
    EXPECT_TRUE(H.GetState().PostsOnGround == 0);
    EXPECT_LT(RadToDeg(H.GetState().Rot.Tilt()), 5);
}
PR_TEST(Turunkan_PelanTanpaKerusakan)
{
    FlatTerrain T; HouseCarryingSystem H = MakeCarried({0, 3, 4, 7}, T);
    SetAll(H, {0, 0, 0}, -1); Run(H, T, 4);
    EXPECT_TRUE(H.GetState().Balance == BalanceState::Resting);
    EXPECT_NEAR(H.GetState().Integrity, 100, 0.01);
}
PR_TEST(Benturan_PohonMerusakDanMenghentikan)
{
    FlatTerrain T; HouseCarryingSystem H = MakeCarried({0, 3, 4, 7}, T);
    const std::vector<Obstacle> Tree{{{6, 0.3, 0}, 0.3, 5}};
    SetAll(H, {1, 0, 0}); Run(H, T, 8, Tree);
    EXPECT_LT(H.GetState().Pos.X, 3.3);
    EXPECT_LT(H.GetState().Integrity, 99);
    EXPECT_GT(H.GetState().Integrity, 50);
}
PR_TEST(Licin_MemaksaDiLumpurMembuatTerpeleset)
{
    FlatTerrain T; HouseCarryingSystem H = MakeCarried({0, 3, 4, 7}, T); T.Traction = 0.3;
    bool bSlip = false;
    for (int I = 0; I < 600 && !bSlip; ++I)
    {
        SetAll(H, {(I / 40) % 2 ? 1.0 : -1.0, 0, 0}); H.Step(1.0 / 60, T, kNoObstacles);
        for (const Carrier& C : H.GetCarriers()) { bSlip |= C.Event == CarrierEvent::Slipped; }
    }
    EXPECT_TRUE(bSlip);
}
PR_TEST(Stamina_HabisLaluPulihSaatDiturunkan)
{
    FlatTerrain T; HouseCarryingSystem H = MakeCarried({0, 4, 9}, T); Run(H, T, 60);
    const double Tired = H.GetCarriers()[0].Stamina;
    EXPECT_LT(Tired, 0.85);
    SetAll(H, {0, 0, 0}, -1); Run(H, T, 8);
    EXPECT_GT(H.GetCarriers()[0].Stamina, std::min(0.99, Tired + 0.15));
}
PR_TEST(Tersangkut_LepasSetelahDiangkatTinggi)
{
    FlatTerrain T; HouseCarryingSystem H = MakeCarried({0, 3, 4, 7}, T); H.SnagPost(0);
    SetAll(H, {1, 0, 0}); Run(H, T, 4);
    EXPECT_TRUE(H.SnaggedPost() == 0); EXPECT_LT(H.GetState().Pos.X, 1.5);
    SetAll(H, {0, 0, 0}, 1); Run(H, T, 3);
    EXPECT_TRUE(H.SnaggedPost() == -1);
}
PR_TEST(Angkat_KurangDariTigaOrangHanyaBersiapTanpaMengungkit)
{
    FlatTerrain T;
    for (const int Lifting : {1, 2, 3})
    {
        HouseCarryingSystem H; H.SetMassForCarriers(4); H.Reset(0, 0, 0, T);
        const int Grips[4] = {0, 7, 3, 4}; for (int I = 0; I < 4; ++I) { H.Attach(I, Grips[I]); CarrierInput In; In.Lift = I < Lifting ? 1.0 : -1.0; H.SetInput(I, In); }
        Run(H, T, 3);
        if (Lifting < 3) { EXPECT_LT(RadToDeg(H.GetState().Rot.Tilt()), 0.5); EXPECT_TRUE(H.GetState().Balance == BalanceState::Resting); }
        else { EXPECT_LT(H.GetState().PostsOnGround, 5); }
    }
}
PR_TEST(Gerak_PutarBersamaMemutarDiTempat)
{
    FlatTerrain T; HouseCarryingSystem H = MakeCarried({0, 3, 4, 7}, T);
    for (int P = 0; P < 4; ++P) { CarrierInput In; In.Turn = 1.0; H.SetInput(P, In); } Run(H, T, 2.5);
    EXPECT_GT(RadToDeg(H.GetState().Rot.Yaw()), 35); EXPECT_LT(H.GetState().Pos.Length2D(), 0.2); EXPECT_LT(H.GetState().AngVel.Length(), 0.7);
}
PR_TEST(Input_NaNDanBerlebihDitolak)
{
    FlatTerrain T; HouseCarryingSystem H = MakeCarried({0, 3, 4, 7}, T);
    CarrierInput Bad; Bad.Move = {NAN, 0, 0}; H.SetInput(0, Bad);
    CarrierInput Spun; Spun.Turn = NAN; H.SetInput(2, Spun); EXPECT_TRUE(H.GetCarriers()[4].Input.Turn == 0.0);
    CarrierInput Big; Big.Move = {1000, 0, 0}; Big.Lift = 50; Big.Turn = -9; H.SetInput(1, Big);
    EXPECT_NEAR(H.GetCarriers()[3].Input.Turn, -1, 1e-9); EXPECT_NEAR(H.GetCarriers()[3].Input.Move.Length(), 1, 1e-9); EXPECT_NEAR(H.GetCarriers()[3].Input.Lift, 1, 1e-9);
    Run(H, T, 1); EXPECT_TRUE(H.GetState().Pos.IsFinite());
    EXPECT_TRUE(!H.Attach(7, 0)); EXPECT_TRUE(!H.Attach(0, 1)); EXPECT_TRUE(!H.Attach(9, 99));
}
PR_TEST(Determinisme_HasilIdentik)
{
    FlatTerrain T; T.SlopeY = 0.05;
    HouseCarryingSystem A = MakeCarried({0, 3, 4, 7}, T), B = MakeCarried({0, 3, 4, 7}, T);
    SetAll(A, {0.7, 0.3, 0}); SetAll(B, {0.7, 0.3, 0}); Run(A, T, 10); Run(B, T, 10);
    EXPECT_TRUE(A.GetState().Pos.X == B.GetState().Pos.X && A.GetState().Rot.W == B.GetState().Rot.W);
}
