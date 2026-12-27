#include "PRSim/PRBots.h"
#include "TestFramework.h"

using namespace PRSim;

struct Playthrough
{
    MatchSim Sim; std::vector<Bot> Bots; double MaxTilt = 0; int Slips = 0;
    Playthrough(int Players, std::uint64_t Seed, double Skill, double StartX = 6.0, bool bEvents = true) : Sim(Make(Seed, StartX, bEvents))
    {
        for (int I = 0; I < Players; ++I) { Sim.AddPlayer(I, I == Players - 1 ? PlayerRole::Guard : PlayerRole::Carrier); Bots.emplace_back(I, Skill, Seed); }
    }
    static MatchConfig Make(std::uint64_t Seed, double StartX, bool bEvents) { MatchConfig C; C.Seed = Seed; C.StartX = StartX; C.bEvents = bEvents; return C; }
    void Tick()
    {
        for (size_t I = 0; I < Bots.size(); ++I)
        {
            const BotCommand C = Bots[I].Think(1.0 / 60, Sim); const int Id = static_cast<int>(I);
            Sim.SetInput(Id, C.Input); if (C.Grab >= 0) { Sim.RequestGrab(Id, C.Grab); } if (C.bCallout) { Sim.RequestCallout(Id); }
        }
        Sim.Step(1.0 / 60); MaxTilt = std::max(MaxTilt, RadToDeg(Sim.GetHouse().GetState().Rot.Tilt()));
        for (const Cue& C : Sim.GetCues()) { Slips += C.Type == CueType::PlayerSlipped; }
    }
    bool Finish(double Limit) { for (double T = 0; T < Limit && Sim.GetPhase() != MatchPhase::Finished; T += 1.0 / 60) { Tick(); } return Sim.GetPhase() == MatchPhase::Finished; }
};

PR_TEST(Match_BotEmpatSampaiDelapanMenyelesaikanLevel)
{
    for (int N = 4; N <= 8; ++N)
    {
        for (std::uint64_t Seed = 1; Seed <= 4; ++Seed)
        {
            Playthrough P(N, Seed, 0.8);
            const bool bDone = P.Finish(1500);
            EXPECT_TRUE(bDone);
            if (!bDone) { std::printf("      N=%d seed=%d x=%.1f fase=%d\n", N, int(Seed), P.Sim.GetHouse().GetState().Pos.X, int(P.Sim.GetPhase())); }
            EXPECT_GT(P.Sim.GetScore().Total, 0);
        }
    }
}
PR_TEST(Match_TimKurangTerampilTetapBisaSelesaiDenganSkorLebihRendah)
{
    double Good = 0, Bad = 0;
    for (std::uint64_t Seed = 1; Seed <= 4; ++Seed)
    {
        Playthrough A(5, Seed, 0.95), B(5, Seed, 0.25);
        EXPECT_TRUE(A.Finish(1500)); EXPECT_TRUE(B.Finish(2400));
        Good += A.Sim.GetScore().Total; Bad += B.Sim.GetScore().Total;
    }
    EXPECT_GT(Good, Bad);
}
PR_TEST(Match_BotTidakMerebutPeganganYangDidekatiPemain)
{
    for (int Grip = 0; Grip < kGripCount; ++Grip)
    {
        Playthrough P(6, 1 + Grip, 0.8);
        MatchSim& M = P.Sim;
        const Vec3 At = M.GetHouse().WorldPoint(HouseCarryingSystem::GripLocal(Grip, M.GetHouse().GetTuning()));
        // Pemain 0 berdiri di depan pegangan tanpa menekan apa pun selama enam detik.
        for (int I = 0; I < 360; ++I)
        {
            M.SetFreePosition(0, {At.X, At.Y, M.FindPlayer(0)->Pos.Z});
            for (int B = 1; B < 6; ++B)
            {
                const BotCommand C = P.Bots[size_t(B)].Think(1.0 / 60, M, 1u);
                M.SetInput(B, {}); // rumah tetap di tempat; hanya perebutan pegangan yang diuji
                if (M.FindPlayer(B)->Mode == PlayerMode::Free) { M.SetInput(B, C.Input); }
                if (C.Grab >= 0) { M.RequestGrab(B, C.Grab); }
            }
            M.Step(1.0 / 60);
        }
        int Held = 0;
        for (int B = 1; B < 5; ++B) { Held += M.GetHouse().GripOf(B) >= 0; }
        EXPECT_TRUE(!M.GetHouse().GetCarriers()[Grip].IsActive());
        EXPECT_TRUE(Held == 4); // bot lain tetap mendapat pegangan
        EXPECT_TRUE(M.RequestGrab(0, Grip));
    }
}
PR_TEST(Match_BotPenggantiMelanjutkanPemainYangTerputusSaatBerjalan)
{
    Playthrough P(5, 3, 0.8);
    MatchSim& M = P.Sim;
    const Vec3 Start = M.FindPlayer(0)->Pos;
    for (int I = 0; I < 60; ++I) { M.SetFreePosition(0, {Start.X, Start.Y - 2.0, Start.Z}); M.Step(1.0 / 60); } // pemain sungguhan berjalan
    M.ReleaseFreePosition(0); // terputus; bot mengambil alih
    for (int I = 0; I < 60 * 12 && M.GetHouse().GripOf(0) < 0; ++I) { P.Tick(); }
    EXPECT_TRUE(M.GetHouse().GripOf(0) >= 0);
}
PR_TEST(Match_PeranPenjagaHanyaSatuDanSlotUnik)
{
    MatchSim M; EXPECT_TRUE(M.AddPlayer(0, PlayerRole::Guard)); EXPECT_TRUE(!M.AddPlayer(1, PlayerRole::Guard));
    EXPECT_TRUE(!M.AddPlayer(0, PlayerRole::Carrier)); EXPECT_TRUE(!M.AddPlayer(8, PlayerRole::Carrier)); EXPECT_TRUE(!M.RequestGrab(0, 1));
}
PR_TEST(Match_PeganganDitolakBilaTerlaluJauh)
{
    MatchSim M; M.AddPlayer(0, PlayerRole::Carrier); M.SetFreePosition(0, {50, 50, 0}); EXPECT_TRUE(!M.RequestGrab(0, 0));
    M.SetFreePosition(0, M.GetHouse().WorldPoint(HouseCarryingSystem::GripLocal(0, M.GetHouse().GetTuning()))); EXPECT_TRUE(M.RequestGrab(0, 0));
}
PR_TEST(Match_AbaAbaSerempakMemberiDorongan)
{
    Playthrough P(5, 1, 0.9, 6, false); for (int I = 0; I < 600; ++I) { P.Tick(); }
    PlayerInput In; In.Lift = 1;
    EXPECT_TRUE(P.Sim.RequestCallout(0)); EXPECT_TRUE(!P.Sim.RequestCallout(1));
    for (int I = 0; I < 5; ++I) { P.Sim.SetInput(I, In); } P.Sim.Step(1.0 / 60);
    EXPECT_TRUE(P.Sim.GetStats().CalloutsSynced == 1);
}
PR_TEST(Match_RumahAmbrukBisaDiperbaiki)
{
    Playthrough P(5, 1, 0.9, 6, false); for (int I = 0; I < 900; ++I) { P.Tick(); }
    const_cast<HouseCarryingSystem&>(P.Sim.GetHouse()).Repair(-200);
    bool bBroken = false, bBack = false;
    for (int I = 0; I < 60 * 40; ++I) { P.Tick(); bBroken |= P.Sim.GetPhase() == MatchPhase::Broken; bBack |= bBroken && P.Sim.GetPhase() == MatchPhase::Carrying; }
    EXPECT_TRUE(bBroken && bBack); EXPECT_TRUE(P.Sim.GetStats().Collapses == 1);
}
PR_TEST(Match_PemainKeluarDiTengahDigantikanBotDanSelesai)
{
    Playthrough P(5, 2, 0.8); for (int I = 0; I < 60 * 30; ++I) { P.Tick(); }
    P.Sim.RemovePlayer(1); for (int I = 0; I < 60 * 5; ++I) { P.Tick(); }
    EXPECT_TRUE(P.Sim.AddPlayer(1, PlayerRole::Carrier)); EXPECT_TRUE(P.Finish(1500));
}
PR_TEST(Match_TigaPengangkatMengangkatPenuhTanpaMenyeret)
{
    // Regresi: muatan interior pernah membuat tim 4 pemain menyeret rumah sepanjang level.
    Playthrough P(4, 1, 0.9, 6, false); int Dragging = 0, Ticks = 0;
    for (int I = 0; I < 60 * 40; ++I) { P.Tick(); if (I > 60 * 6) { ++Ticks; Dragging += P.Sim.GetHouse().GetState().PostsOnGround > 0; } }
    EXPECT_LT(double(Dragging) / Ticks, 0.05);
    for (const Carrier& C : P.Sim.GetHouse().GetCarriers()) { if (C.IsActive()) { EXPECT_LT(C.LoadN, 2650); } }
}
PR_TEST(Match_MenyeretPunTetapMemulaiFasePerjalanan)
{
    MatchSim M; HouseCarryingSystem& H = const_cast<HouseCarryingSystem&>(M.GetHouse());
    for (int I = 0; I < 3; ++I) { M.AddPlayer(I, PlayerRole::Carrier); }
    const int Grips[3] = {0, 1, 2}; PlayerInput In; In.Move = {1, 0, 0};
    for (int I = 0; I < 3; ++I) { M.SetFreePosition(I, H.WorldPoint(HouseCarryingSystem::GripLocal(Grips[I], H.GetTuning()))); EXPECT_TRUE(M.RequestGrab(I, Grips[I])); M.SetInput(I, In); }
    for (int I = 0; I < 60 * 20; ++I) { M.Step(1.0 / 60); }
    EXPECT_TRUE(M.GetPhase() == MatchPhase::Carrying);
}
