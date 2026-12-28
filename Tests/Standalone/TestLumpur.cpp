// Jalan Berlumpur: setiap rintangan harus terasa, bisa dilawan dengan cara yang diajarkan, dan tidak pernah membuat buntu.
#include "PRSim/PRNet.h"
#include "Teams.h"

namespace
{
constexpr LevelId kLumpur = LevelId::Lumpur;
int CountCues(LedTeam& T, double Seconds, const PlayerInput& In, CueType Type)
{
    int Out = 0;
    for (int I = 0; I < int(Seconds * 60); ++I) { T.Sim.SetInput(0, In); T.StepBots(); for (const Cue& C : T.Sim.GetCues()) { Out += C.Type == Type; } }
    return Out;
}
}

PR_TEST(Lumpur_BotDanPemimpinSampaiTujuan)
{
    for (int N = 4; N <= 8; ++N) for (std::uint64_t Seed = 1; Seed <= 2; ++Seed)
    {
        Playthrough P(N, Seed, 0.8, 6.0, true, kLumpur); EXPECT_TRUE(P.Finish(900)); EXPECT_GT(P.Sim.GetScore().Stars, 2);
        for (const bool bCareful : {true, false})
        {
            LedTeam T(N, Seed, 6.0, true, kLumpur); LeaderProxy Lead; Lead.bCareful = bCareful;
            for (int I = 0; I < 60 * 900 && T.Sim.GetPhase() != MatchPhase::Finished; ++I) { Lead.Drive(T.Sim, 0); T.StepBots(); }
            EXPECT_TRUE(T.Sim.GetPhase() == MatchPhase::Finished); if (bCareful) { EXPECT_GT(T.Sim.GetScore().Stars, 2); }
        }
    }
}
PR_TEST(Lumpur_LerengMenarikKeSisiRendahDanKudaKudaMenahannya)
{
    for (int N : {4, 6, 8})
    {
        const auto Drift = [&](bool bBrace) { LedTeam T(N, 1, 66, false, kLumpur); T.Ready(0); const double Y = T.House().Pos.Y; PlayerInput In = Want(0, 0); In.bBrace = bBrace; T.Run(6, In); return T.House().Pos.Y - Y; };
        const double Loose = Drift(false), Braced = Drift(true);
        EXPECT_GT(Loose, 0.8); EXPECT_LT(Braced, 0.5 * Loose);
        // Mengarahkan langkah ke atas lereng membatalkan tarikannya.
        LedTeam T(N, 1, 66, false, kLumpur); T.Ready(0); const double Y = T.House().Pos.Y; T.Run(5, Want(0, -0.7)); EXPECT_LT(T.House().Pos.Y, Y);
    }
    const LevelMap L(kLumpur);
    EXPECT_GT(L.Sample(66, L.PathY(66)).Current.Y, 1.0); EXPECT_LT(L.Sample(85, L.PathY(85)).Current.Y, -1.0);
    EXPECT_GT(L.Sample(66, L.PathY(66) - 2).Height, L.Sample(66, L.PathY(66) + 2).Height + 0.2);
}
PR_TEST(Lumpur_AkarMenahanTiangYangRendahDanMelepasYangTinggi)
{
    for (int N : {4, 6, 8})
    {
        LedTeam Low(N, 1, 95, false, kLumpur); Low.Ready(0); Low.Run(1.5, Want(0, 0)); EXPECT_GT(CountCues(Low, 6, Want(1, 0), CueType::PostCaught), 0);
        EXPECT_TRUE(Low.Sim.GetHouse().SnaggedPost() >= 0); const double X = Low.House().Pos.X; EXPECT_LT(X, 98);
        Low.Run(9, Want(1, 0, 1)); EXPECT_GT(Low.House().Pos.X, X + 3); // mengangkat melepaskannya
        LedTeam High(N, 1, 95, false, kLumpur); High.Ready(0); EXPECT_TRUE(CountCues(High, 9, Want(1, 0, 1), CueType::PostCaught) == 0); EXPECT_GT(High.House().Pos.X, 101);
    }
}
PR_TEST(Lumpur_AkarTidakPernahMembuatBuntu)
{
    // Tim yang tidak pernah mengangkat lebih tinggi tetap lewat, hanya jauh lebih lambat.
    LedTeam T(5, 1, 95, false, kLumpur); T.Ready(0); T.Run(1.5, Want(0, 0));
    const int Caught = CountCues(T, 110, Want(0.8, 0), CueType::PostCaught); EXPECT_GT(Caught, 1); EXPECT_TRUE(Caught <= 2 * kPostCount); EXPECT_GT(T.House().Pos.X, 104);
}
PR_TEST(Lumpur_KerbauMinggirBilaDiteriaki)
{
    LedTeam T(6, 1, 127, false, kLumpur); T.Ready(0); const LevelMap& L = T.Sim.GetLevel();
    EXPECT_TRUE(L.NumHerd() == 3); EXPECT_LT(std::fabs(L.HerdAt(0).Base.Y - L.PathY(134)), 2.5); // rebah di badan jalan
    T.Run(3, Want(0, 0)); EXPECT_TRUE(L.GetHerdAway(0) == 0.0);
    EXPECT_TRUE(T.Sim.RequestCallout(0)); T.Run(5, Want(0, 0));
    EXPECT_NEAR(L.GetHerdAway(0), 1, 1e-9); EXPECT_GT(std::fabs(L.HerdAt(0).Base.Y - L.PathY(134)), 5); EXPECT_TRUE(L.GetHerdAway(2) == 0.0); // yang jauh tidak mendengar
    const Snapshot S = CaptureSnapshot(T.Sim); Snapshot Back; EXPECT_TRUE(DecodeSnapshot(EncodeSnapshot(S), Back)); EXPECT_NEAR(Back.Herd[0], 1, 0.02); EXPECT_NEAR(Back.Herd[2], 0, 0.02);
    EXPECT_TRUE(Back.Level == kLumpur && Back.Where == Section::Pasture && Back.Stage == 4);
}
PR_TEST(Lumpur_KerbauYangDisenggolJugaBangun)
{
    LedTeam T(6, 1, 128, false, kLumpur); T.Ready(0); const LevelMap& L = T.Sim.GetLevel();
    for (int I = 0; I < 60 * 14; ++I) { T.Sim.SetInput(0, Want(0.8, L.HerdAt(0).Base.Y - T.House().Pos.Y)); T.StepBots(); }
    EXPECT_GT(L.GetHerdAway(0), 0.9);
}
PR_TEST(Lumpur_KubanganMemperlambatTetapiBisaDihindari)
{
    const LevelMap L(kLumpur);
    for (const Puddle& P : L.Def().Puddles)
    {
        const TerrainSample In = L.Sample(P.X, L.PathY(P.X) + P.Offset), Out = L.Sample(P.X, L.PathY(P.X) - P.Offset);
        EXPECT_LT(In.SpeedScale, 0.6); EXPECT_GT(Out.SpeedScale, 0.85); EXPECT_GT(In.WaterDepth, 0.1); EXPECT_LT(In.Traction, Out.Traction - 0.1);
    }
}
PR_TEST(Lumpur_SelaluBasahDanMendung)
{
    Playthrough P(5, 1, 0.8, 6.0, false, kLumpur); for (int I = 0; I < 60 * 60; ++I) { P.Tick(); EXPECT_GT(P.Sim.GetLevel().GetWetness(), 0.49); EXPECT_TRUE(P.Sim.GetWeather() == Weather::Cloudy); }
}
PR_TEST(Balap_TanpaKejadianAcakDanHukumanDihitung)
{
    for (int Id = 0; Id < kLevelCount; ++Id)
    {
        MatchConfig C; C.Seed = 5; C.Level = static_cast<LevelId>(Id); C.Mode = MatchMode::TimeAttack; C.Difficulty = 1.0;
        Playthrough P(6, 5, 0.8); P.Sim = MatchSim(C); for (int I = 0; I < 6; ++I) { P.Sim.AddPlayer(I, I == 5 ? PlayerRole::Guard : PlayerRole::Carrier); }
        for (int I = 0; I < 60 * 600 && P.Sim.GetPhase() != MatchPhase::Finished; ++I) { P.Tick(); EXPECT_TRUE(P.Sim.GetDirector().Current().Type == EventType::None); }
        const RaceCard& R = P.Sim.GetRace(); EXPECT_TRUE(P.Sim.GetPhase() == MatchPhase::Finished);
        EXPECT_NEAR(R.Total, P.Sim.GetStats().Time + R.Items + R.Grandma + R.House, 1e-9); EXPECT_TRUE(R.Won != Medal::None);
        EXPECT_TRUE(CaptureSnapshot(P.Sim).Mode == MatchMode::TimeAttack);
    }
}
PR_TEST(Balap_MedaliMengikutiBatasWaktu)
{
    const double Limits[3] = {100, 120, 150}; const HouseInteriorSystem I; MatchStats M;
    const auto Won = [&](double Time, double Integrity) { M.Time = Time; return ComputeRace(M, Integrity, I, Limits).Won; };
    EXPECT_TRUE(Won(100, 100) == Medal::Gold && Won(110, 100) == Medal::Silver && Won(150, 100) == Medal::Bronze && Won(151, 100) == Medal::None);
    EXPECT_TRUE(Won(95, 50) == Medal::Silver); // rumah setengah rusak menambah sepuluh detik
}
