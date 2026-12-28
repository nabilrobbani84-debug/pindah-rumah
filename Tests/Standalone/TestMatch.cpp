#include "LeaderProxy.h"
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

// Pemain 0 adalah orang sungguhan pengangkat, penjaga dan pengangkat lain bot.
struct LedTeam
{
    MatchSim Sim; std::vector<Bot> Bots;
    LedTeam(int Players, std::uint64_t Seed, double StartX = 6.0, bool bEvents = true) : Sim(Playthrough::Make(Seed, StartX, bEvents))
    {
        for (int I = 0; I < Players; ++I) { Sim.AddPlayer(I, I == Players - 1 ? PlayerRole::Guard : PlayerRole::Carrier); Bots.emplace_back(I, 0.8, Seed); }
    }
    const HouseState& House() const { return Sim.GetHouse().GetState(); }
    void StepBots()
    {
        for (int I = 1; I < int(Bots.size()); ++I)
        {
            const BotCommand C = Bots[size_t(I)].Think(1.0 / 60, Sim, 1u);
            Sim.SetInput(I, C.Input); if (C.Grab >= 0) { Sim.RequestGrab(I, C.Grab); } if (C.bRelease) { Sim.RequestRelease(I); } if (C.bCallout) { Sim.RequestCallout(I); }
        }
        Sim.Step(1.0 / 60);
    }
    // Orangnya memegang Grip, menunggu semua rekan memegang, lalu mengangkat.
    void Ready(int Grip)
    {
        const int Carriers = int(Bots.size()) - 1;
        PlayerInput Hold; Hold.Lift = -1;
        for (int I = 0; I < 60 * 20 && !(Sim.GetHouse().NumCarriers() == Carriers && I > 60 * 8); ++I)
        {
            if (Sim.FindPlayer(0)->Mode == PlayerMode::Free) { Sim.SetFreePosition(0, Sim.GetHouse().WorldPoint(HouseCarryingSystem::GripLocal(Grip, Sim.GetHouse().GetTuning()))); Sim.RequestGrab(0, Grip); }
            Sim.SetInput(0, Hold); StepBots();
        }
        Run(3.0, {{}, 1.0});
    }
    void Run(double Seconds, const PlayerInput& In) { for (int I = 0; I < int(Seconds * 60); ++I) { Sim.SetInput(0, In); StepBots(); } }
};
static PlayerInput Want(double X, double Y, double Lift = 0.0, double Turn = 0.0) { PlayerInput In; In.Move = {X, Y, 0}; In.Lift = Lift; In.Turn = Turn; return In; }

PR_TEST(Match_PemimpinMembawaRumahBersamaBotSampaiTujuan)
{
    for (int N = 4; N <= 8; ++N) for (std::uint64_t Seed = 1; Seed <= 3; ++Seed)
    {
        LedTeam T(N, Seed); LeaderProxy Lead;
        for (int I = 0; I < 60 * 700 && T.Sim.GetPhase() != MatchPhase::Finished; ++I) { Lead.Drive(T.Sim, 0); T.StepBots(); }
        EXPECT_TRUE(T.Sim.GetPhase() == MatchPhase::Finished); EXPECT_GT(T.Sim.GetScore().Stars, 2);
        if (T.Sim.GetPhase() != MatchPhase::Finished) { std::printf("      N=%d seed=%d x=%.1f\n", N, int(Seed), T.House().Pos.X); }
    }
}
PR_TEST(Match_PemimpinYangMengaturLajuLebihBaikDaripadaYangNgebut)
{
    double Calm = 0, Rushed = 0;
    for (int N : {4, 5, 7}) for (std::uint64_t Seed = 1; Seed <= 3; ++Seed) for (const bool bCareful : {true, false})
    {
        LedTeam T(N, Seed); LeaderProxy Lead; Lead.bCareful = bCareful; if (!bCareful) { Lead.Pace = 1.0; }
        for (int I = 0; I < 60 * 700 && T.Sim.GetPhase() != MatchPhase::Finished; ++I) { Lead.Drive(T.Sim, 0); T.StepBots(); }
        (bCareful ? Calm : Rushed) += T.Sim.GetScore().Total / 9.0;
    }
    EXPECT_GT(Calm, Rushed + 1000);
}
PR_TEST(Match_RumahMenurutiSatuPemimpin)
{
    for (int N : {4, 5, 8}) for (int Grip : {0, 6, 8})
    {
        const auto Try = [&](const PlayerInput& In, double Seconds) { LedTeam T(N, 1, 12, false); T.Ready(Grip); const Vec3 From = T.House().Pos; T.Run(Seconds, In); return std::pair<Vec3, LedTeam>(T.House().Pos - From, T); };
        EXPECT_GT(Try(Want(1, 0), 5).first.X, 4.5);   // maju
        EXPECT_LT(Try(Want(-1, 0), 5).first.X, -4.5); // mundur
        EXPECT_LT(Try(Want(0, -1), 5).first.Y, -3.0); // kiri
        EXPECT_GT(Try(Want(0, 1), 5).first.Y, 3.0);   // kanan
        EXPECT_LT(Try(Want(0, 0), 5).first.Length2D(), 0.4); // diam
        EXPECT_TRUE(Try(Want(0, 0, -1), 4).second.House().Balance == BalanceState::Resting); // turunkan
    }
}
PR_TEST(Match_RumahBisaDiputarDiTempatLaluBerhenti)
{
    for (int N : {4, 5, 7}) for (const double Turn : {-1.0, 1.0})
    {
        LedTeam T(N, 2, 12, false); T.Ready(1); const Vec3 From = T.House().Pos; const double Yaw = T.House().Rot.Yaw();
        T.Run(3.0, Want(0, 0, 0, Turn)); const double Turned = WrapAngle(T.House().Rot.Yaw() - Yaw) * Turn;
        EXPECT_GT(RadToDeg(Turned), 45); EXPECT_LT((T.House().Pos - From).Length2D(), 0.6); EXPECT_LT(RadToDeg(T.House().Rot.Tilt()), 5);
        T.Run(1.5, Want(0, 0)); EXPECT_LT(std::fabs(T.House().AngVel.Z), 0.05);
    }
}
PR_TEST(Match_TimMenungguPemimpinYangBelumMemegang)
{
    LedTeam T(6, 1); T.Run(20, {}); EXPECT_LT(std::fabs(T.House().Pos.X - 6.0), 0.2); EXPECT_TRUE(T.Sim.GetPhase() == MatchPhase::Preparing);
    // Setelah berjalan, melepas rumah membuat tim menurunkannya dan menunggu lagi.
    int Open = 0; while (T.Sim.GetHouse().GetCarriers()[size_t(Open)].IsActive()) { ++Open; }
    T.Ready(Open); T.Run(4, Want(1, 0)); T.Sim.RequestRelease(0); T.Run(4, {}); const double X = T.House().Pos.X;
    EXPECT_GT(X, 8); EXPECT_TRUE(T.House().Balance == BalanceState::Resting); T.Run(5, {}); EXPECT_LT(std::fabs(T.House().Pos.X - X), 0.1);
}
PR_TEST(Match_PeganganBotMenyeimbangkanPosisiPemimpin)
{
    for (int N = 4; N <= 8; ++N) for (int Grip = 0; Grip < kGripCount; ++Grip)
    {
        LedTeam T(N, 1, 6, false); T.Ready(Grip); std::uint32_t Held = 0;
        for (int G = 0; G < kGripCount; ++G) { if (T.Sim.GetHouse().GetCarriers()[size_t(G)].IsActive()) { Held |= 1u << G; } }
        EXPECT_TRUE(T.Sim.GetHouse().GripOf(0) == Grip); EXPECT_TRUE(T.Sim.GetHouse().NumCarriers() == N - 1);
        EXPECT_LT(Bot::WorstShare(T.Sim.GetHouse(), Held) * (N - 1), 1.35); // tidak ada yang memikul jauh lebih berat
        EXPECT_LT(RadToDeg(T.House().Rot.Tilt()), 2.5); EXPECT_TRUE(T.House().PostsOnGround == 0);
    }
}
PR_TEST(Match_PermintaanDuaPemimpinDirataRata)
{
    // Dua orang mendorong berlawanan: rumah tetap di tempat. Searah: rumah jalan.
    for (const double Second : {-1.0, 1.0})
    {
        MatchSim M(Playthrough::Make(1, 12, false)); std::vector<Bot> B; for (int I = 0; I < 6; ++I) { M.AddPlayer(I, I == 5 ? PlayerRole::Guard : PlayerRole::Carrier); B.emplace_back(I, 0.8, 1); }
        for (int I = 0; I < 60 * 16; ++I)
        {
            for (int H = 0; H < 2; ++H) { if (M.FindPlayer(H)->Mode == PlayerMode::Free) { const int G = H ? 7 : 0; M.SetFreePosition(H, M.GetHouse().WorldPoint(HouseCarryingSystem::GripLocal(G, M.GetHouse().GetTuning()))); M.RequestGrab(H, G); } M.SetInput(H, Want(I < 60 * 11 ? 0 : (H ? Second : 1.0), 0, I < 60 * 11 ? 1 : 0)); }
            for (int I2 = 2; I2 < 6; ++I2) { const BotCommand C = B[size_t(I2)].Think(1.0 / 60, M, 3u); M.SetInput(I2, C.Input); if (C.Grab >= 0) { M.RequestGrab(I2, C.Grab); } if (C.bRelease) { M.RequestRelease(I2); } }
            M.Step(1.0 / 60);
        }
        const double Moved = M.GetHouse().GetState().Pos.X - 12; if (Second < 0) { EXPECT_LT(std::fabs(Moved), 0.8); } else { EXPECT_GT(Moved, 4); }
    }
}
PR_TEST(Match_PergiKeUjungPetaDikembalikanKeTitikAman)
{
    LedTeam T(5, 1, 6, false); T.Ready(0); bool bReset = false;
    for (int I = 0; I < 60 * 40 && !bReset; ++I) { T.Sim.SetInput(0, Want(-1, 0)); T.StepBots(); for (const Cue& C : T.Sim.GetCues()) { bReset |= C.Type == CueType::CheckpointReset; } EXPECT_GT(T.House().Pos.X, -16); }
    EXPECT_TRUE(bReset); EXPECT_GT(T.House().Pos.X, 5);
}
