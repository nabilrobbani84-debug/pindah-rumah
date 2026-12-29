#include "Teams.h"
#include "TestFramework.h"

using namespace PRSim;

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
    Playthrough P(4, 1, 0.9, 6, false); int Dragging = 0, Ticks = 0, Holds = 0, AtCap = 0; double Load = 0;
    for (int I = 0; I < 60 * 40; ++I)
    {
        P.Tick(); if (I <= 60 * 6) { continue; }
        ++Ticks; Dragging += P.Sim.GetHouse().GetState().PostsOnGround > 0;
        for (const Carrier& C : P.Sim.GetHouse().GetCarriers()) { if (C.IsActive()) { ++Holds; Load += C.LoadN; AtCap += C.LoadN > 2650; } }
    }
    EXPECT_LT(double(Dragging) / Ticks, 0.05);
    // Ayunan langkah menyentuh batas 2.700 N sesaat; yang penting rata-ratanya menyisakan cadangan.
    EXPECT_LT(Load / Holds, 2200); EXPECT_LT(double(AtCap) / Holds, 0.2);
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

// Tiga seed ini dulu macet selamanya di jembatan dan sungai: seorang bot terpeleset lalu tidak pernah sampai lagi ke
// pegangannya, atau memegang sisi yang sama dengan rekannya.
PR_TEST(Match_BotLemahTidakMacetSetelahTerpelesetDiJembatan)
{
    for (const std::uint64_t Seed : {4u, 16u, 22u})
    {
        Playthrough P(4, Seed, 0.25);
        EXPECT_TRUE(P.Finish(420));
    }
}

// Semua pengangkat berkumpul di kanan dan belakang. Tanpa pemimpin pun tim harus menata diri, bukan menyeret rumah miring.
PR_TEST(Match_BotMemperbaikiFormasiYangBeratSebelah)
{
    Playthrough P(4, 1, 0.8, 6.0, false);
    const HouseCarryingSystem& H = P.Sim.GetHouse();
    const int Bad[3] = {4, 5, 9};
    for (int I = 0; I < 3; ++I) { P.Sim.SetFreePosition(I, H.WorldPoint(HouseCarryingSystem::GripLocal(Bad[I], H.GetTuning()))); EXPECT_TRUE(P.Sim.RequestGrab(I, Bad[I])); }
    for (int I = 0; I < 3; ++I) { P.Sim.ReleaseFreePosition(I); }
    EXPECT_TRUE(Bot::Misplaced(P.Sim, 3) >= 0);
    for (int I = 0; I < 60 * 25; ++I) { P.Tick(); }
    EXPECT_TRUE(H.NumCarriers() == 3);
    EXPECT_TRUE(Bot::Misplaced(P.Sim, 3) < 0);
    EXPECT_TRUE(H.GetState().Pos.X > 8.0);
}

// Dari sisi mana pun, bot sampai ke pegangan yang tersisa tanpa melewati kolong rumah.
PR_TEST(Match_BotMemutariRumahMenujuPegangannya)
{
    for (int First = 0; First < kGripCount; ++First)
    {
        for (const double X : {-4.6, 0.0, 4.6}) for (const double Y : {-3.0, 3.0})
        {
            MatchSim M(Playthrough::Make(1, 30.0, false));
            for (int I = 0; I < kMaxPlayers; ++I) { M.AddPlayer(I, PlayerRole::Carrier); }
            const HouseCarryingSystem& H = M.GetHouse();
            for (int I = 1; I < kMaxPlayers; ++I) // tujuh rekan sudah memegang; tiga pegangan berurutan tersisa
            {
                const int G = (First + I) % kGripCount;
                M.SetFreePosition(I, H.WorldPoint(HouseCarryingSystem::GripLocal(G, H.GetTuning())));
                EXPECT_TRUE(M.RequestGrab(I, G));
            }
            M.SetFreePosition(0, H.WorldPoint({X, Y, 0.0}));
            M.ReleaseFreePosition(0);
            Bot B(0, 0.8, 1);
            bool bUnder = false, bHeld = false;
            for (int I = 0; I < 60 * 12 && !bHeld; ++I)
            {
                const BotCommand C = B.Think(1.0 / 60, M);
                M.SetInput(0, C.Input);
                if (C.Grab >= 0) { M.RequestGrab(0, C.Grab); }
                M.Step(1.0 / 60);
                bHeld = H.GripOf(0) >= 0;
                const Vec3 L = H.GetState().Rot.Unrotate(M.FindPlayer(0)->Pos - H.GetState().Pos);
                bUnder |= !bHeld && std::fabs(L.X) < 2.5 && std::fabs(L.Y) < 1.4;
            }
            EXPECT_TRUE(bHeld);
            EXPECT_TRUE(!bUnder);
        }
    }
}

// Pemimpin yang berkali-kali terpeleset kembali ke pegangan yang sama. Bot menata diri terhadap tempat itu, bukan bolak-balik
// antara tempat bawaannya saat pemimpin jatuh dan formasi yang benar saat ia memegang lagi.
PR_TEST(Match_BotMenungguPemimpinDiTempatIaJatuh)
{
    for (int Human = 0; Human < kGripCount; ++Human)
    {
        LedTeam T(4, 1, 30.0, false);
        const HouseCarryingSystem& H = T.Sim.GetHouse();
        PlayerInput Down; Down.Lift = -1.0;
        int Ready = 0, Rounds = 0;
        for (int I = 0; I < 60 * 40; ++I)
        {
            const bool bHold = I % 240 < 100; // memegang kurang dari dua detik, lalu lepas lebih dari dua detik
            if (bHold && T.Sim.FindPlayer(0)->Mode == PlayerMode::Free)
            {
                T.Sim.SetFreePosition(0, H.WorldPoint(HouseCarryingSystem::GripLocal(Human, H.GetTuning())));
                T.Sim.RequestGrab(0, Human);
            }
            if (!bHold && T.Sim.FindPlayer(0)->Mode == PlayerMode::Carrying) { T.Sim.RequestRelease(0); }
            T.Sim.SetInput(0, Down);
            T.StepBots();
            if (I < 60 * 20 || I % 240 != 98) { continue; }
            ++Rounds;
            Ready += H.NumCarriers() == 3 && Bot::Misplaced(T.Sim, 3) < 0 ? 1 : 0;
        }
        EXPECT_TRUE(Rounds > 3 && Ready == Rounds);
    }
}

// Bot yang lama gagal mencapai pegangannya mengambil yang terdekat. Dulu pegangan itu langsung dilepas lagi karena berat sebelah,
// berulang-ulang tanpa henti, dan tim empat orang tidak pernah bisa mengangkat rumah lagi.
PR_TEST(Match_BotYangLamaTersesatTetapMemegang)
{
    for (const bool bLed : {true, false})
    {
        for (int Human = 0; Human < kGripCount; ++Human)
        {
            for (int Start = 0; Start < kGripCount; ++Start)
            {
                if (Start == Human) { continue; }
                LedTeam T(4, 1, 30.0, false);
                const HouseCarryingSystem& H = T.Sim.GetHouse();
                const auto Place = [&](int Id, int Grip) { T.Sim.SetFreePosition(Id, H.WorldPoint(HouseCarryingSystem::GripLocal(Grip, H.GetTuning()))); };
                Place(0, Human);
                EXPECT_TRUE(T.Sim.RequestGrab(0, Human));
                T.Sim.ReleaseFreePosition(0);
                Place(2, Start);
                PlayerInput Down; Down.Lift = -1.0;
                const std::uint32_t Leaders = bLed ? 1u : 0u;
                const auto Step = [&](bool bLost, const PlayerInput& Lead)
                {
                    for (int I = bLed ? 1 : 0; I < 4; ++I)
                    {
                        const BotCommand C = T.Bots[size_t(I)].Think(1.0 / 60, T.Sim, Leaders);
                        if (I == 2 && bLost) { continue; } // perintahnya tidak pernah sampai: ia merasa tersesat
                        T.Sim.SetInput(I, C.Input);
                        if (C.Grab >= 0) { T.Sim.RequestGrab(I, C.Grab); }
                        if (C.bRelease) { T.Sim.RequestRelease(I); }
                    }
                    if (bLed) { T.Sim.SetInput(0, Lead); }
                    T.Sim.Step(1.0 / 60);
                };
                for (int I = 0; I < 60 * 30; ++I) { Step(true, Down); }
                T.Sim.ReleaseFreePosition(2);
                for (int I = 0; I < 60 * 40; ++I) { Step(false, Want(0.6, 0.0, 1.0)); }
                if (H.GetState().Pos.X < 33.0) { std::printf("macet: %s orang %d bot dari %d, x %.1f, pemegang %d\n", bLed ? "dipimpin" : "semua bot", Human, Start, H.GetState().Pos.X, H.NumCarriers()); }
                EXPECT_TRUE(H.GetState().Pos.X > 33.0);
            }
        }
    }
}
