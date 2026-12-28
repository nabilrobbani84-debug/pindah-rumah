// Cuaca: setiap jenis harus mengubah permainan, selalu diramalkan, dan bahayanya selalu bisa dihindari.
#include <set>
#include "PRSim/PRNet.h"
#include "Teams.h"

namespace
{
MatchConfig Under(Weather W, LevelId Level = LevelId::Kampung, double StartX = 6.0)
{
    MatchConfig C; C.Sky = static_cast<int>(W); C.Level = Level; C.StartX = StartX; C.Difficulty = 0.6; return C;
}
struct Crew
{
    MatchSim Sim; std::vector<Bot> Bots;
    Crew(const MatchConfig& C, int N, bool bGuard = true) : Sim(C) { for (int I = 0; I < N; ++I) { Sim.AddPlayer(I, bGuard && I == N - 1 ? PlayerRole::Guard : PlayerRole::Carrier); Bots.emplace_back(I, 0.8, C.Seed); } }
    void Tick(const PlayerInput* All = nullptr)
    {
        for (int I = 0; I < int(Bots.size()); ++I)
        {
            const BotCommand C = Bots[size_t(I)].Think(1.0 / 60, Sim);
            Sim.SetInput(I, All && Sim.GetPlayers()[size_t(I)].Mode == PlayerMode::Carrying ? *All : C.Input);
            if (C.Grab >= 0) { Sim.RequestGrab(I, C.Grab); } if (!All && C.bRelease) { Sim.RequestRelease(I); }
        }
        Sim.Step(1.0 / 60);
    }
};
double Total(const Climate& C) { double T = 0; for (const double O : C.Odds) { T += O; } return T; }
}

PR_TEST(Cuaca_SelaluDiramalkanDanSemuaJenisMuncul)
{
    std::set<Weather> Seen;
    for (int L = 0; L < kLevelCount; ++L)
    {
        const Climate& Sky = GetLevelDef(static_cast<LevelId>(L)).Sky; EXPECT_GT(Total(Sky), 2);
        for (int Seed = 1; Seed <= 6; ++Seed)
        {
            WeatherSystem W(Seed, Sky, 0.6, -1, true); Weather Last = W.Now(), Hinted = Last; double Since = 0; int Turns = 0;
            EXPECT_TRUE(W.Now() == Sky.Start);
            for (int I = 0; I < 60 * 300; ++I)
            {
                const bool bTurned = W.Step(1.0 / 60); Seen.insert(W.Now());
                if (bTurned) { ++Turns; EXPECT_GT(Since, WeatherSystem::kForecast - 0.1); EXPECT_TRUE(W.Now() == Hinted && W.Now() != Last); EXPECT_TRUE(Last != Weather::Storm || (W.Now() == Weather::LightRain || W.Now() == Weather::Cloudy)); EXPECT_TRUE(Last == Weather::Storm || Sky.Odds[int(W.Now())] > 0); Last = W.Now(); Since = 0; }
                else { EXPECT_TRUE(W.Now() == Last); }
                if (W.Coming() != W.Now()) { Hinted = W.Coming(); Since += 1.0 / 60; }
                EXPECT_LT(std::fabs(W.WindForce()), 560); EXPECT_TRUE(W.Rain() > -1e-6 && W.Rain() < 1.001);
            }
            EXPECT_TRUE(Turns >= 5 && Turns <= 9);
        }
    }
    EXPECT_TRUE(int(Seen.size()) == kWeatherCount);
}
PR_TEST(Cuaca_PilihanPemainTetapDanBalapSelaluKhasLevel)
{
    MatchConfig C = Under(Weather::Fog); MatchSim Fixed(C); Fixed.AddPlayer(0, PlayerRole::Carrier); for (int I = 0; I < 60 * 200; ++I) { Fixed.Step(1.0 / 60); EXPECT_TRUE(Fixed.GetWeather() == Weather::Fog && Fixed.GetForecast() == Weather::Fog); }
    for (int L = 0; L < kLevelCount; ++L)
    {
        C = Under(Weather::Storm, static_cast<LevelId>(L)); C.Mode = MatchMode::TimeAttack; Crew T(C, 5); for (int I = 0; I < 60 * 90; ++I) { T.Tick(); EXPECT_TRUE(T.Sim.GetWeather() == T.Sim.GetLevel().Def().Sky.Start && !T.Sim.GetHazard().IsActive()); }
    }
}
PR_TEST(Cuaca_HujanMembasahiPanasMengeringkan)
{
    const auto After = [](Weather W, double From, double Seconds) { Crew T(Under(W, LevelId::Kampung), 4); const_cast<LevelMap&>(T.Sim.GetLevel()).SetWetness(From); for (int I = 0; I < int(Seconds * 60); ++I) { T.Tick(); } return T.Sim.GetLevel().GetWetness(); };
    EXPECT_GT(After(Weather::HeavyRain, 0, 12), 0.95); EXPECT_GT(After(Weather::LightRain, 0, 40), 0.55); EXPECT_LT(After(Weather::LightRain, 0, 40), 0.75);
    const double Dry = After(Weather::Clear, 0.9, 15), Hot = After(Weather::Hot, 0.9, 15), Fog = After(Weather::Fog, 0.9, 15); EXPECT_LT(Hot, Dry - 0.3); EXPECT_GT(Fog, Dry + 0.05); EXPECT_LT(Dry, 0.75);
    // Tanah basah lebih licin, dan sungai lebih deras.
    LevelMap L; const double Grip = L.Sample(170, L.PathY(170)).Traction, Flow = L.Sample(142, L.PathY(142)).Current.Y; L.SetWetness(1); EXPECT_LT(L.Sample(170, L.PathY(170)).Traction, Grip - 0.1); EXPECT_GT(L.Sample(142, L.PathY(142)).Current.Y, Flow * 1.5);
}
PR_TEST(Cuaca_TerikMelelahkanMendungMenyegarkan)
{
    const auto Left = [](Weather W) { MatchConfig C = Under(W); C.bEvents = false; Crew T(C, 5); PlayerInput Hold; Hold.Lift = 0.6; for (int I = 0; I < 60 * 12; ++I) { T.Tick(); } for (int I = 0; I < 60 * 25; ++I) { T.Tick(&Hold); } double S = 0; for (const Carrier& G : T.Sim.GetHouse().GetCarriers()) { S += G.IsActive() ? G.Stamina : 0; } return S; };
    const double Hot = Left(Weather::Hot), Clear = Left(Weather::Clear), Cloudy = Left(Weather::Cloudy); EXPECT_LT(Hot, Clear - 0.15); EXPECT_GT(Cloudy, Clear);
}
PR_TEST(Cuaca_AnginMendorongRumahDanKudaKudaMenahannya)
{
    const auto Blown = [](Weather W, bool bBrace) { MatchConfig C = Under(W); C.bEvents = false; Crew T(C, 6); for (int I = 0; I < 60 * 10; ++I) { T.Tick(); } PlayerInput Hold; Hold.Lift = 0.3; Hold.bBrace = bBrace; const double Y = T.Sim.GetHouse().GetState().Pos.Y; for (int I = 0; I < 60 * 7; ++I) { T.Tick(&Hold); } return std::pair{std::fabs(T.Sim.GetHouse().GetState().Pos.Y - Y), T.Sim.GetHouse().GetState().Sway}; };
    const auto Calm = Blown(Weather::Clear, false), Loose = Blown(Weather::Wind, false), Braced = Blown(Weather::Wind, true);
    EXPECT_GT(Loose.first, Calm.first + 0.3); EXPECT_LT(Braced.first, 0.6 * Loose.first); EXPECT_LT(Braced.second, 0.2);
}
PR_TEST(Cuaca_PetirDitandaiDuluDanHanyaMenjatuhkanYangTidakSiap)
{
    int Strikes = 0, Hits = 0;
    for (const bool bBrace : {false, true})
    {
        for (int Seed = 1; Seed <= 4; ++Seed)
        {
            MatchConfig C = Under(Weather::Storm); C.Seed = Seed; Crew T(C, 6); for (int I = 0; I < 60 * 10; ++I) { T.Tick(); }
            double Aimed = T.Sim.GetHazard().IsActive() ? -9 : 0; Vec3 Mark = T.Sim.GetHazard().Pos; PlayerInput Hold; Hold.Lift = 0.4; Hold.bBrace = bBrace;
            for (int I = 0; I < 60 * 60; ++I)
            {
                const double Calm = T.Sim.GetInterior().GetGrandma().Composure; T.Tick(&Hold);
                for (const Cue& Q : T.Sim.GetCues())
                {
                    if (Q.Type == CueType::HazardAimed) { Aimed = I / 60.0; Mark = Q.Pos; EXPECT_TRUE(Q.A == int(HazardKind::Lightning)); }
                    if (Q.Type == CueType::HazardLanded) { EXPECT_GT(I / 60.0 - Aimed, 3); EXPECT_LT((Q.Pos - Mark).Length(), 1e-9); ++Strikes; EXPECT_LT(T.Sim.GetInterior().GetGrandma().Composure, Calm - 2 * (Calm > 6)); if (bBrace) { EXPECT_TRUE(Q.B == 0); } Hits += Q.B; }
                    if (Q.Type == CueType::PlayerStruck) { EXPECT_TRUE(!bBrace && Q.B == int(StruckBy::Lightning)); EXPECT_LT((Q.Pos - Mark).Length2D(), MatchSim::kBoltRadius); }
                }
            }
            for (const int N : T.Sim.GetStats().Slips) { if (bBrace) { EXPECT_TRUE(N == 0); } }
        }
    }
    EXPECT_GT(Strikes, 24); EXPECT_GT(Hits, 5);
}
PR_TEST(Cuaca_SemuaCuacaBisaDitamatkanDiSemuaLevel)
{
    for (int L = 0; L < kLevelCount; ++L) { for (int W = 0; W < kWeatherCount; ++W) { Crew T(Under(static_cast<Weather>(W), static_cast<LevelId>(L)), 4 + (L + W) % 5); for (int I = 0; I < 60 * 700 && T.Sim.GetPhase() != MatchPhase::Finished; ++I) { T.Tick(); } EXPECT_TRUE(T.Sim.GetPhase() == MatchPhase::Finished); EXPECT_TRUE(T.Sim.GetStats().Collapses <= 3); } }
}
PR_TEST(Cuaca_SampaiUtuhLewatJaringan)
{
    for (int L = 0; L < kLevelCount; ++L)
    {
        Playthrough P(6, 3, 0.8, 6.0, true, static_cast<LevelId>(L)); bool bFell = false;
        for (int I = 0; I < 60 * 160; ++I)
        {
            P.Tick(); if (I % 7) { continue; }
            const Snapshot A = CaptureSnapshot(P.Sim); Snapshot B; EXPECT_TRUE(DecodeSnapshot(EncodeSnapshot(A), B));
            EXPECT_TRUE(A.Sky == B.Sky && A.Forecast == B.Forecast && A.Event == B.Event && A.Stage == B.Stage && A.Where == B.Where); EXPECT_NEAR(A.Wind, B.Wind, 6); EXPECT_NEAR(A.Topple, B.Topple, 0.01); EXPECT_NEAR(A.Sway, B.Sway, 0.02); EXPECT_NEAR(A.Clock, B.Clock, 1e-9);
            EXPECT_TRUE(A.Falling.IsActive() == B.Falling.IsActive()); if (A.Falling.IsActive()) { bFell = true; EXPECT_TRUE(A.Falling.Kind == B.Falling.Kind); EXPECT_LT((A.Falling.Pos - B.Falling.Pos).Length(), 0.03); EXPECT_NEAR(A.Falling.Left, B.Falling.Left, 0.04); }
        }
        if (L == int(LevelId::Pesisir)) { EXPECT_TRUE(bFell); }
    }
}
