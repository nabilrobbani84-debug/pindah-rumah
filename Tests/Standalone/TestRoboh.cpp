// Rumah roboh bila keseimbangan gagal: selalu didahului peringatan, bisa dicegah, dan bisa dibangun kembali.
#include "PRSim/PRNet.h"
#include "Teams.h"

namespace
{
struct Sprint { double WarnedAt = -1, FellAt = -1; };
// Berlari penuh dari awal sawah tanpa kejadian acak.
Sprint RunFlatOut(LedTeam& T, double Seconds)
{
    Sprint Out;
    LeaderProxy Lead; Lead.Pace = 1.0; Lead.bCareful = false;
    for (int I = 0; I < int(Seconds * 60) && Out.FellAt < 0; ++I)
    {
        Lead.Drive(T.Sim, 0); T.StepBots();
        if (Out.WarnedAt < 0 && T.House().Sway > 0.5) { Out.WarnedAt = I / 60.0; }
        if (T.Sim.GetPhase() == MatchPhase::Broken) { Out.FellAt = I / 60.0; }
    }
    return Out;
}
}

PR_TEST(Roboh_BerlariTerusAkhirnyaMerobohkanRumah)
{
    int Fell = 0;
    for (int N = 5; N <= 8; ++N)
    {
        LedTeam T(N, 1, 6, false); T.Ready(0); const Sprint R = RunFlatOut(T, 60);
        if (R.FellAt < 0) { continue; }
        ++Fell; EXPECT_GT(R.WarnedAt, 4); EXPECT_GT(R.FellAt, R.WarnedAt + 5); // cukup lama untuk melihat olengan dan melambat
        EXPECT_NEAR(T.House().Ruin, 1, 1e-9); EXPECT_TRUE(T.Sim.GetStats().Collapses == 1); EXPECT_NEAR(T.House().Integrity, 80, 8);
        for (const MatchPlayer& P : T.Sim.GetPlayers()) { if (P.IsActive() && P.Role == PlayerRole::Carrier) { EXPECT_TRUE(P.Mode == PlayerMode::Down); } }
    }
    EXPECT_GT(Fell, 1);
}
PR_TEST(Roboh_MelambatAtauKudaKudaMeredakanOlengan)
{
    for (const bool bBrace : {false, true})
    {
        LedTeam T(6, 1, 6, false); T.Ready(0); LeaderProxy Lead; Lead.Pace = 1.0; Lead.bCareful = false;
        for (int I = 0; I < 60 * 40 && T.House().Sway < 0.7; ++I) { Lead.Drive(T.Sim, 0); T.StepBots(); }
        const double Before = T.House().Sway; EXPECT_GT(Before, 0.69);
        PlayerInput In = Want(bBrace ? 0.9 : 0.6, 0); In.bBrace = bBrace; T.Run(5, In);
        EXPECT_LT(T.House().Sway, Before - 0.35); EXPECT_TRUE(T.Sim.GetPhase() == MatchPhase::Carrying);
    }
}
PR_TEST(Roboh_MiringKritisMenghitungMundurDanMenurunkanMenyelamatkan)
{
    // Dua sisi berlawanan diangkat berbeda di medan yang curam ke samping.
    struct Steep final : ITerrain { virtual TerrainSample Sample(double, double Y) const override { TerrainSample S; S.Height = 0.17 * Y; return S; } } T;
    const auto Carry = [&](double Lift, double Seconds, HouseCarryingSystem& H) { for (int P = 0; P < 4; ++P) { CarrierInput In; In.Lift = Lift; H.SetInput(P, In); } double At = -1; for (int I = 0; I < int(Seconds * 60); ++I) { H.Step(1.0 / 60, T, {}); if (At < 0 && H.GetState().Topple >= 1) { At = I / 60.0; } } return At; };
    HouseCarryingSystem H; H.SetMassForCarriers(4); H.Reset(0, 0, 0, T); int P = 0; for (const int G : {0, 3, 4, 7}) { H.Attach(P++, G); }
    const double At = Carry(0.0, 12, H); EXPECT_TRUE(H.GetState().Balance == BalanceState::Critical); EXPECT_GT(At, 1.2);
    HouseCarryingSystem S; S.SetMassForCarriers(4); S.Reset(0, 0, 0, T); P = 0; for (const int G : {0, 3, 4, 7}) { S.Attach(P++, G); }
    for (int I = 0; I < 60 * 12 && S.GetState().Topple < 0.5; ++I) { Carry(0.0, 1.0 / 60 + 1e-6, S); }
    EXPECT_GT(S.GetState().Topple, 0.49); EXPECT_TRUE(Carry(-1.0, 5, S) < 0); EXPECT_LT(S.GetState().Topple, 0.3);
}
PR_TEST(Roboh_DibangunKembaliBersamaLaluLanjut)
{
    for (int N : {4, 6, 8})
    {
        Playthrough P(N, 2, 0.8, 6, false); for (int I = 0; I < 60 * 20; ++I) { P.Tick(); }
        HouseCarryingSystem& H = const_cast<HouseCarryingSystem&>(P.Sim.GetHouse()); const double Floor = H.WorldPoint({0, 0, H.GetTuning().FloorZ}).Z;
        for (int I = 0; I < 60 * 20 && P.Sim.GetPhase() != MatchPhase::Broken; ++I) { H.AddSway(1.0); P.Tick(); }
        EXPECT_TRUE(P.Sim.GetPhase() == MatchPhase::Broken);
        for (int I = 0; I < 60 * 2; ++I) { P.Tick(); }
        const double Low = H.WorldPoint({0, 0, H.GetTuning().FloorZ}).Z; EXPECT_LT(Low, Floor - 0.6); EXPECT_GT(RadToDeg(H.GetState().Rot.Tilt()), 3); // lantai amblas dan miring
        double Took = 0; for (; Took < 40 && P.Sim.GetPhase() == MatchPhase::Broken; Took += 1.0 / 60) { P.Tick(); }
        EXPECT_LT(Took, 20); EXPECT_NEAR(H.GetState().Ruin, 0, 1e-9); EXPECT_GT(H.GetState().Integrity, 44);
        const double X = H.GetState().Pos.X; for (int I = 0; I < 60 * 25; ++I) { P.Tick(); } EXPECT_GT(H.GetState().Pos.X, X + 8); EXPECT_LT(RadToDeg(H.GetState().Rot.Tilt()), 7);
    }
}
PR_TEST(Roboh_TimHatiHatiTidakPernahRoboh)
{
    int Collapses = 0;
    for (int N = 4; N <= 8; ++N) { for (std::uint64_t Seed = 1; Seed <= 2; ++Seed) { Playthrough P(N, Seed, 0.8); EXPECT_TRUE(P.Finish(900)); Collapses += P.Sim.GetStats().Collapses; } }
    EXPECT_TRUE(Collapses <= 1);
}
PR_TEST(Roboh_TantanganSulitMemberiWaktuLebihSingkat)
{
    const auto Rate = [](double D) { MatchConfig C; C.Difficulty = D; return MatchSim(C).GetHouse().GetTuning().ToppleRate; };
    EXPECT_LT(Rate(0.35), 1); EXPECT_GT(Rate(0.9), 1.2);
}
