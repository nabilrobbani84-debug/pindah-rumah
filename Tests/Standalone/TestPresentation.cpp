#include <cstring>
#include <set>

#include "PRSim/PRBody.h"
#include "PRSim/PRBots.h"
#include "PRSim/PRNet.h"
#include "PRSim/PRSynth.h"
#include "TestFramework.h"

using namespace PRSim;

PR_TEST(Tubuh_IkMenjagaPanjangTulang)
{
    Random R(3);
    for (int I = 0; I < 5000; ++I)
    {
        const Vec3 A{R.Range(-1, 1), R.Range(-1, 1), R.Range(-1, 1)}, T{R.Range(-2, 2), R.Range(-2, 2), R.Range(-2, 2)}, P{R.Range(-1, 1), R.Range(-1, 1), R.Range(-1, 1)};
        const TwoBone B = SolveTwoBone(A, T, P, 0.44, 0.46);
        EXPECT_NEAR((B.Mid - A).Length(), 0.44, 1e-6);
        EXPECT_NEAR((B.End - B.Mid).Length(), 0.46, 1e-6);
        const double D = (T - A).Length();
        if (D > 0.03 && D < 0.89) { EXPECT_LT((B.End - T).Length(), 1e-6); }
    }
    EXPECT_TRUE(SolveTwoBone({}, {}, {}, 0.3, 0.3).Mid.IsFinite());
}
PR_TEST(Tubuh_BerjalanDiMedanTanpaSentakan)
{
    // Berjalan, berlari, mengangkat, jatuh, lalu bangkit di atas medan Level 01; tidak boleh ada sendi yang melompat.
    LevelMap L; BodySolver B; BodyInput In; In.Ground = [&](double X, double Y) { return L.Sample(X, Y).Height; };
    double X = 61; BodyPose Prev; int Steps = 0; double MaxJump = 0, MaxBelow = 0, MaxSlide = 0;
    for (int I = 0; I < 60 * 20; ++I)
    {
        const double T = I / 60.0, Speed = T < 4 ? 1.4 : T < 8 ? 4.2 : T < 14 ? 1.2 : 0.0; X += Speed / 60;
        In.Vel = {Speed, 0, 0}; In.Root = {X, L.PathY(X), L.Sample(X, L.PathY(X)).Height}; In.Yaw = L.PathYaw(X); In.bHands = T > 9 && T < 14; In.Strain = In.bHands ? 0.8 : 0.0; In.bDown = T > 15 && T < 17;
        for (int H = 0; H < 2; ++H) { In.Hands[H] = In.Root + Vec3{0.35, H ? 0.25 : -0.25, 1.1}; }
        const BodyPose P = B.Step(1.0 / 60, In); Steps += B.FootLanded();
        for (int S = 0; S < 2; ++S)
        {
            EXPECT_TRUE(P.Foot[S].IsFinite() && P.Head.IsFinite()); EXPECT_NEAR((P.Knee[S] - P.Hip[S]).Length(), BodySolver::kThigh, 1e-6);
            if (T < 14) { MaxBelow = std::max(MaxBelow, L.Sample(P.Foot[S].X, P.Foot[S].Y).Height - P.Foot[S].Z); }
            if (In.bHands && T > 9.5) { EXPECT_LT((P.Hand[S] - In.Hands[S]).Length(), 0.12); }
            if (I && T > 1) { MaxJump = std::max(MaxJump, (P.Foot[S] - Prev.Foot[S]).Length()); }
            if (I && Speed == 0 && T > 19) { MaxSlide = std::max(MaxSlide, (P.Foot[S] - Prev.Foot[S]).Length()); }
        }
        if (I && T > 1) { MaxJump = std::max(MaxJump, (P.Head - Prev.Head).Length()); }
        Prev = P;
    }
    std::printf("      langkah %d, lompatan maks %.3f m/frame, kaki menembus %.3f m\n", Steps, MaxJump, MaxBelow);
    EXPECT_GT(Steps, 20); EXPECT_LT(MaxJump, 0.26); EXPECT_LT(MaxBelow, 0.05); EXPECT_LT(MaxSlide, 1e-6);
}
PR_TEST(Suara_SemuaTerdengarTanpaKlip)
{
    for (int S = 0; S < static_cast<int>(SoundId::Count); ++S)
    {
        const auto W = RenderSound(static_cast<SoundId>(S), 1.0, 7), Q = RenderSound(static_cast<SoundId>(S), 0.2, 7); double Peak = 0, E = 0, Eq = 0;
        for (size_t I = 0; I < W.size(); ++I) { Peak = std::max(Peak, std::fabs(double(W[I]))); E += double(W[I]) * W[I]; Eq += double(Q[I]) * Q[I]; }
        const double Rms = std::sqrt(E / double(W.size()));
        if (Peak < 0.12 || Rms < 0.015 || Peak >= 1 || Eq >= E) { std::printf("      suara %d puncak %.3f rms %.3f\n", S, Peak, Rms); }
        EXPECT_GT(Peak, 0.12); EXPECT_GT(Rms, 0.015); EXPECT_LT(Peak, 1.0); EXPECT_LT(Eq, E); EXPECT_LT(std::fabs(W.front()), 0.01); EXPECT_LT(std::fabs(W.back()), 0.01);
    }
}
PR_TEST(Suara_LatarMengikutiCuacaTanpaKlik)
{
    AmbientSynth A; std::vector<float> B(kSampleRate); const auto Rms = [&] { double E = 0; for (float V : B) { E += double(V) * V; } return std::sqrt(E / kSampleRate); };
    AmbientParams P; P.Wind = 0.1; P.Birds = 0; for (int I = 0; I < 4; ++I) { A.Render(B.data(), kSampleRate, P); } const double Quiet = Rms();
    P.Rain = P.River = 1; for (int I = 0; I < 4; ++I) { A.Render(B.data(), kSampleRate, P); } EXPECT_GT(Rms(), Quiet * 3);
    P = {0, 0, 0, 0, 1, 1}; for (int I = 0; I < 5; ++I) { A.Render(B.data(), kSampleRate, P); } double Jump = 0; for (size_t I = 1; I < B.size(); ++I) { Jump = std::max(Jump, std::fabs(double(B[I]) - B[I - 1])); } EXPECT_LT(Jump, 0.35); EXPECT_GT(Rms(), 0.01);
}
PR_TEST(Tutorial_MenjelaskanUjungTerseretDanRumahBelumLurus)
{
    Snapshot S;
    S.Phase = MatchPhase::Carrying; S.Balance = BalanceState::Stable; S.Where = Section::RiceField; S.Pos.X = 40.0;
    const auto Hold = [&S](std::initializer_list<int> Grips)
    {
        for (NetGrip& G : S.Grips) { G.PlayerId = -1; }
        int Id = 0;
        for (int G : Grips) { S.Players[Id].bActive = true; S.Players[Id].Mode = PlayerMode::Carrying; S.Grips[G].PlayerId = Id++; }
    };
    const auto Key = [&S] { const char* K = TutorialKey(S, 0); return std::string(K ? K : ""); };
    Hold({3, 7, 9}); EXPECT_TRUE(Key() == "Tutorial.Front");
    Hold({0, 4, 8}); EXPECT_TRUE(Key() == "Tutorial.Rear");
    // Di tanah: tunggu rekan, angkat bersama, atau pulihkan tenaga. Di udara: istirahat sebelum tenaga habis.
    Hold({1, 5, 9}); S.Balance = BalanceState::Resting; EXPECT_TRUE(Key() == "Tutorial.Lift");
    S.Players[5].bActive = true; EXPECT_TRUE(Key() == "Tutorial.Wait"); S.Players[5].bActive = false;
    S.Grips[5].Stamina = 0.3; EXPECT_TRUE(Key() == "Tutorial.Recover");
    S.Balance = BalanceState::Stable; EXPECT_TRUE(Key().empty()); S.Grips[5].Stamina = 0.1; EXPECT_TRUE(Key() == "Tutorial.Rest"); S.Grips[5].Stamina = 1.0;
    Hold({1, 5, 9}); EXPECT_TRUE(Key().empty());
    S.Where = Section::River; S.Pos.Y = PathCenter(GetLevelDef(S.Level), S.Pos.X); EXPECT_TRUE(Key() == "Tutorial.Callout"); S.Pos.Y += 2.4; EXPECT_TRUE(Key() == "Tutorial.Current");
    S.Pos.X = GetLevelDef(S.Level).GoalX; EXPECT_TRUE(Key() == "Tutorial.Lower");
    S.Rot = Quat::FromAxisAngle({0.0, 0.0, 1.0}, DegToRad(16)); EXPECT_TRUE(Key() == "Tutorial.Turn");
}
PR_TEST(Tutorial_MengikutiKeadaanDanCuacaBerubah)
{
    std::set<std::string> Seen; std::set<int> Skies;
    for (int Seed = 1; Seed <= 6; ++Seed)
    {
        MatchConfig C; C.Seed = std::uint64_t(Seed); MatchSim M(C); std::vector<Bot> B; for (int I = 0; I < 5; ++I) { M.AddPlayer(I, I == 4 ? PlayerRole::Guard : PlayerRole::Carrier); B.emplace_back(I, 0.3, Seed); }
        for (int T = 0; T < 60 * 500 && M.GetPhase() != MatchPhase::Finished; ++T)
        {
            for (int I = 0; I < 5; ++I) { const BotCommand K = B[size_t(I)].Think(1.0 / 60, M); M.SetInput(I, K.Input); if (K.Grab >= 0) { M.RequestGrab(I, K.Grab); } if (K.bCallout) { M.RequestCallout(I); } }
            M.Step(1.0 / 60); if (T % 5) { continue; }
            const Snapshot S = CaptureSnapshot(M); Skies.insert(int(S.Sky)); for (int I = 0; I < 5; ++I) { if (const char* K = TutorialKey(S, I)) { Seen.insert(K); } }
        }
        EXPECT_TRUE(TutorialKey(CaptureSnapshot(M), 0) == nullptr);
    }
    for (const char* K : {"Tutorial.Grab", "Tutorial.Lift", "Tutorial.Walk", "Tutorial.Bridge", "Tutorial.Callout", "Tutorial.Lower", "Tutorial.GuardMove", "Tutorial.GuardHold", "Tutorial.GuardRecover"}) { if (!Seen.count(K)) { std::printf("      tidak pernah muncul: %s\n", K); } EXPECT_TRUE(Seen.count(K) == 1); }
    EXPECT_GT(Skies.size(), 3); Snapshot Z; EXPECT_TRUE(TutorialKey(Z, -1) == nullptr && TutorialKey(Z, 99) == nullptr);
}
PR_TEST(Tubuh_BarangTerjungkalTidakMenembusLantai)
{
    for (int I = 0; I < kItemCount; ++I) { for (int A = 0; A < 4; ++A) { for (double Tip = 0; Tip <= 1.58; Tip += 0.1)
    {
        Vec3 C; Quat Q; ItemPose(I, 0.4, -0.3, Tip, A, -0.6, C, Q); const Vec3 H = GetItemDef(I).Half; double Low = 9;
        for (int K = 0; K < 8; ++K) { Low = std::min(Low, (C + Q.Rotate({K & 1 ? H.X : -H.X, K & 2 ? H.Y : -H.Y, K & 4 ? H.Z : -H.Z})).Z); }
        EXPECT_NEAR(Low, -0.6, 0.012);
    } } }
}
