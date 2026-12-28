// Penyeberangan Sungai, Kampung Gunung, dan Kampung Pesisir: mekaniknya terasa, bisa dilawan, dan tidak pernah buntu.
#include "PRSim/PRNet.h"
#include "Teams.h"

namespace
{
constexpr LevelId kNew[] = {LevelId::Sungai, LevelId::Gunung, LevelId::Pesisir};
void Travel(LevelId Level)
{
    for (int N = 4; N <= 8; ++N)
    {
        Playthrough P(N, std::uint64_t(N), 0.8, 6.0, true, Level); EXPECT_TRUE(P.Finish(900)); EXPECT_GT(P.Sim.GetScore().Stars, 1);
        for (const bool bCareful : {true, false})
        {
            LedTeam T(N, std::uint64_t(N), 6.0, true, Level); LeaderProxy Lead; Lead.bCareful = bCareful;
            for (int I = 0; I < 60 * 900 && T.Sim.GetPhase() != MatchPhase::Finished; ++I) { Lead.Drive(T.Sim, 0); T.StepBots(); }
            EXPECT_TRUE(T.Sim.GetPhase() == MatchPhase::Finished); if (bCareful) { EXPECT_GT(T.Sim.GetScore().Stars, 1); EXPECT_LT(T.Sim.GetStats().Collapses, 3); }
        }
    }
}
double StageAt(const LevelMap& L, Section S) { return L.SectionStart(S); }
}

PR_TEST(Dunia_SungaiSampaiTujuan) { Travel(LevelId::Sungai); }
PR_TEST(Dunia_GunungSampaiTujuan) { Travel(LevelId::Gunung); }
PR_TEST(Dunia_PesisirSampaiTujuan) { Travel(LevelId::Pesisir); }
PR_TEST(Dunia_TimLemahTidakMacet)
{
    for (const LevelId L : kNew) { for (std::uint64_t Seed : {2u, 11u, 26u, 46u}) { Playthrough P(4, Seed, 0.25, 6.0, true, L); EXPECT_TRUE(P.Finish(600)); } }
}
PR_TEST(Dunia_TitianSempitDanBerair)
{
    for (const LevelId Id : {LevelId::Kampung, LevelId::Sungai, LevelId::Gunung})
    {
        const LevelMap L(Id); int Decks = 0;
        for (double X = 0; X < L.Length(); X += 0.5)
        {
            const double Half = L.DeckHalf(X); if (Half <= 0) { continue; }
            ++Decks; EXPECT_GT(Half, 2.0 + 0.6); // rumah dan pengangkat di kedua sisi masih muat
            const int I = L.StageAt(X); if (X < L.StageFrom(I) + 8 || X > L.StageFrom(I + 1) - 8) { continue; }
            EXPECT_LT(L.Sample(X, L.DeckMid(X) + Half - 0.1).WaterDepth, 0.2);
            for (const double Side : {-1.0, 1.0}) { EXPECT_GT(L.Sample(X, L.DeckMid(X) + Side * (Half + 1.4)).WaterDepth, 1.0); }
        }
        EXPECT_GT(Decks, 40);
    }
}
PR_TEST(Dunia_PeganganTanpaPijakanDitolak)
{
    // Rumah yang melenceng di titian menyisakan pegangan di atas air. Memegangnya dulu berarti hanyut berulang-ulang.
    int Refused = 0;
    for (const double Off : {-0.7, 0.0, 0.7})
    {
        int Held = 0;
        for (int G = 0; G < kGripCount; ++G)
        {
            MatchConfig C; C.Level = LevelId::Sungai; C.bEvents = false; MatchSim M(C); M.AddPlayer(0, PlayerRole::Carrier); const double X = StageAt(M.GetLevel(), Section::Narrow) + 20;
            HouseCarryingSystem& H = const_cast<HouseCarryingSystem&>(M.GetHouse()); H.Reset(X, M.GetLevel().DeckMid(X) + Off, 0, M.GetLevel());
            const Vec3 At = H.WorldPoint(HouseCarryingSystem::GripLocal(G, H.GetTuning())); M.SetFreePosition(0, At); const bool bOk = M.GetLevel().HasFooting(At);
            EXPECT_TRUE(M.RequestGrab(0, G) == bOk); Held += bOk; Refused += !bOk; if (!bOk) { continue; }
            for (int I = 0; I < 60; ++I) { M.Step(1.0 / 60); } EXPECT_TRUE(M.FindPlayer(0)->Mode == PlayerMode::Carrying);
        }
        EXPECT_GT(Held, 4); // selalu ada cukup pegangan untuk mengangkat
    }
    EXPECT_GT(Refused, 3);
}
PR_TEST(Dunia_RakitBergerakMenurutJam)
{
    LevelMap L(LevelId::Sungai); const double X = StageAt(L, Section::Raft) + 18; double Lo = 9, Hi = -9, Left = 9, Right = -9, Step = 0, Prev = L.Sample(X, L.DeckMid(X)).Height;
    for (double T = 0; T < 30; T += 1.0 / 60) { L.SetClock(T); const double Z = L.Sample(X, L.DeckMid(X)).Height, Mid = L.DeckMid(X) - L.PathY(X); Lo = std::min(Lo, Z); Hi = std::max(Hi, Z); Left = std::min(Left, Mid); Right = std::max(Right, Mid); Step = std::max(Step, std::fabs(Z - Prev)); Prev = Z; }
    EXPECT_GT(Hi - Lo, 0.08); EXPECT_LT(Hi - Lo, 0.2); EXPECT_GT(Right - Left, 0.8); EXPECT_LT(Step, 0.01);
    // Klien menghitung hal yang sama hanya dari Tick.
    MatchConfig C; C.Level = LevelId::Sungai; MatchSim M(C); for (int I = 0; I < 500; ++I) { M.Step(1.0 / 60); } LevelMap View(LevelId::Sungai); View.SetClock(CaptureSnapshot(M).Clock); EXPECT_NEAR(View.DeckMid(X), M.GetLevel().DeckMid(X), 1e-9);
}
PR_TEST(Dunia_TanjakanMenarikMundurDanUndakanNaik)
{
    const LevelMap L(LevelId::Gunung); EXPECT_GT(L.Sample(56, 0).Height, 3); EXPECT_GT(L.Elevation(90), 4.5); EXPECT_LT(L.Elevation(190), 1.6); EXPECT_LT(L.Sample(36, L.PathY(36)).Current.X, -0.8); EXPECT_GT(L.Sample(164, L.PathY(164)).Current.X, 0.8);
    for (const int N : {4, 7})
    {
        const auto Roll = [&](bool bBrace) { LedTeam T(N, 1, 160, false, LevelId::Gunung); T.Ready(0); const double X = T.House().Pos.X; PlayerInput In = Want(0, 0); In.bBrace = bBrace; T.Run(5, In); return T.House().Pos.X - X; };
        const double Loose = Roll(false), Braced = Roll(true); EXPECT_GT(Loose, 0.3); EXPECT_LT(Braced, 0.6 * Loose);
    }
}
PR_TEST(Dunia_YangJatuhKeJurangTerlihatJatuhLaluKembali)
{
    MatchConfig C; C.Level = LevelId::Gunung; C.StartX = 128; C.bEvents = false; MatchSim M(C); M.AddPlayer(0, PlayerRole::Carrier); M.SetFreePosition(0, {128, M.GetLevel().PathY(128) + 5, M.GetPlayers()[0].Pos.Z}); M.ReleaseFreePosition(0);
    const double Top = M.GetPlayers()[0].Pos.Z; double Prev = Top, Low = Top, Jump = 0; bool bSwept = false;
    for (int I = 0; I < 60 * 2; ++I) { M.Step(1.0 / 60); const double Z = M.GetPlayers()[0].Pos.Z; Jump = std::max(Jump, std::fabs(Z - Prev)); Low = std::min(Low, Z); Prev = Z; for (const Cue& Q : M.GetCues()) { bSwept |= Q.Type == CueType::PlayerSwept; } }
    EXPECT_TRUE(bSwept); EXPECT_LT(Jump, 0.2); EXPECT_LT(Low, Top - 5);
    for (int I = 0; I < 60 * 2; ++I) { M.Step(1.0 / 60); } const Vec3 P = M.GetPlayers()[0].Pos; EXPECT_TRUE(M.GetPlayers()[0].Mode == PlayerMode::Free); EXPECT_LT(M.GetLevel().Sample(P.X, P.Y).WaterDepth, 0.3);
}
PR_TEST(Dunia_OmbakDatangBerkalaDanSurut)
{
    LevelMap L(LevelId::Pesisir); const double X = StageAt(L, Section::Tide) + 18, Y = L.PathY(X); double Deep = 0, In = 0, Out = 0; int Dry = 0, All = 0;
    for (double T = 0; T < 2 * LevelMap::kWavePeriod; T += 0.05) { L.SetClock(T); const TerrainSample S = L.Sample(X, Y); Deep = std::max(Deep, S.WaterDepth); Dry += S.WaterDepth < 0.05; ++All; In = std::min(In, S.Current.Y); Out = std::max(Out, S.Current.Y); }
    EXPECT_GT(Deep, 0.3); EXPECT_LT(Deep, 0.7); EXPECT_GT(Dry, All / 3); EXPECT_LT(In, -0.8); EXPECT_GT(Out, 0.8); // selalu ada jeda untuk melangkah
}
PR_TEST(Dunia_BatuMenggelindingBisaDihindari)
{
    int Rolled = 0, HitDodging = 0, HitStaying = 0;
    for (const bool bDodge : {true, false})
    {
        for (int Seed = 1; Seed <= 8; ++Seed)
        {
            MatchConfig C; C.Level = LevelId::Gunung; C.Seed = Seed; C.StartX = 24; C.Sky = 0; MatchSim M(C); std::vector<Bot> B; for (int I = 0; I < 6; ++I) { M.AddPlayer(I, I == 5 ? PlayerRole::Guard : PlayerRole::Carrier); B.emplace_back(I, 0.8, Seed); }
            for (int I = 0; I < 60 * 34; ++I)
            {
                const ActiveEvent& E = M.GetDirector().Current();
                for (int K = 0; K < 6; ++K) { BotCommand Q = B[size_t(K)].Think(1.0 / 60, M); if (!bDodge && E.Type == EventType::Boulder && M.GetPlayers()[size_t(K)].Mode == PlayerMode::Carrying) { Q.Input.Move = {0.0, 0.8 * Clamp(M.GetLevel().PathY(M.GetHouse().GetState().Pos.X) + 0.8 * E.Side - M.GetHouse().GetState().Pos.Y, -1, 1), 0}; } M.SetInput(K, Q.Input); if (Q.Grab >= 0) { M.RequestGrab(K, Q.Grab); } if (Q.bRelease) { M.RequestRelease(K); } }
                M.Step(1.0 / 60);
                for (const Cue& Q : M.GetCues()) { Rolled += bDodge && Q.Type == CueType::EventStarted && Q.A == int(EventType::Boulder); (bDodge ? HitDodging : HitStaying) += Q.Type == CueType::BoulderHit; }
            }
        }
    }
    EXPECT_GT(Rolled, 5); EXPECT_LT(HitDodging, 0.3 * Rolled); EXPECT_GT(HitStaying, 4);
}
PR_TEST(Dunia_MemaksaUjungPetaTidakBuntu)
{
    for (const LevelId L : kNew) { LedTeam T(5, 1, 6, false, L); T.Ready(0); bool bReset = false; for (int I = 0; I < 60 * 45 && !bReset; ++I) { T.Sim.SetInput(0, Want(0, 1)); T.StepBots(); for (const Cue& C : T.Sim.GetCues()) { bReset |= C.Type == CueType::CheckpointReset; } } EXPECT_TRUE(bReset); EXPECT_LT(std::fabs(T.House().Pos.Y), 4); }
}
