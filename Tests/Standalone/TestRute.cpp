// Mode Tanpa Akhir: kode jalur yang sama memberi rintangan yang sama, dan setiap etape bisa dilewati.
#include <set>

#include "PRSim/PRNet.h"
#include "PRSim/PRProgress.h"
#include "Teams.h"

namespace
{
MatchConfig Run(int Route, int Leg = 0) { MatchConfig C; C.Mode = MatchMode::Endless; C.Route = Route; C.Leg = Leg; return C; }
// Sidik jari sebuah etape: semua angka yang menentukan medan dan rintangannya.
std::string Print(const LevelDef& D)
{
    std::string S = D.NameKey;
    const auto Add = [&](double V) { char B[32]; std::snprintf(B, sizeof(B), " %.6f", V); S += B; };
    for (const double V : {D.GoalX, D.Length, D.BaseWetness, D.Current, D.Chasm, double(D.Sky.Start)}) { Add(V); }
    for (const Stage& G : D.Stages) { Add(G.From); Add(double(G.Kind)); }
    for (const Bend& B : D.Bends) { Add(B.From); Add(B.To); Add(B.Shift); }
    for (const Prop& P : D.Props) { Add(P.X); Add(P.Offset); Add(P.Radius); Add(double(P.Kind)); }
    for (const Puddle& P : D.Puddles) { Add(P.X); Add(P.Offset); Add(P.HalfX); }
    for (const double R : D.Roots) { Add(R); }
    for (const Beast& B : D.Herd) { Add(B.X); Add(B.Offset); }
    for (const Rise& R : D.Rises) { Add(R.From); Add(R.Height); }
    for (const double E : D.Steps) { Add(E); }
    return S;
}
}

PR_TEST(Rute_KodeSamaMemberiRintanganSama)
{
    std::set<std::string> All;
    for (int Route = 0; Route < 200; ++Route)
    {
        for (int Leg = 0; Leg < 10; ++Leg)
        {
            const std::string A = Print(MakeLeg(Route, Leg)); EXPECT_TRUE(A == Print(MakeLeg(Route, Leg))); All.insert(A);
            EXPECT_TRUE(LegTheme(Route, Leg) != LegTheme(Route, Leg + 1));
        }
        std::set<int> Looks; for (int Leg = 0; Leg < kLevelCount; ++Leg) { Looks.insert(int(LegTheme(Route, Leg))); } EXPECT_TRUE(Looks.size() == size_t(kLevelCount));
    }
    EXPECT_TRUE(All.size() == 2000); // tidak ada dua etape yang kembar
    // Kejadian, cuaca, dan bahayanya juga sama, apa pun seed pertandingannya.
    std::string First;
    for (const std::uint64_t Seed : {1ull, 99ull})
    {
        MatchConfig C = Run(4321); C.Seed = Seed; Playthrough P(5, C); std::string Log;
        for (int I = 0; I < 60 * 300; ++I)
        {
            P.Tick();
            for (const Cue& Q : P.Sim.GetCues()) { if (Q.Type == CueType::EventStarted || Q.Type == CueType::WeatherTurned || Q.Type == CueType::HazardAimed || Q.Type == CueType::LegBegan) { Log += std::to_string(int(Q.Type)) + ":" + std::to_string(Q.A) + "@" + std::to_string(P.Sim.GetTick()) + " "; } }
        }
        if (First.empty()) { First = Log; EXPECT_GT(double(Log.size()), 40); } else { EXPECT_TRUE(First == Log); }
    }
}
PR_TEST(Rute_BentukSetiapEtapeWajar)
{
    std::set<int> Kinds;
    for (int Route = 0; Route < 150; ++Route)
    {
        for (int Leg = 0; Leg < 14; ++Leg)
        {
            const LevelMap L(Route, Leg); const LevelDef& D = L.Def();
            EXPECT_TRUE(L.Route() == Route && L.Leg() == Leg && L.Id() == LegTheme(Route, Leg));
            EXPECT_TRUE(L.NumStages() >= 4 && L.NumStages() <= 6 && L.NumHerd() <= kMaxHerd && D.Roots.size() <= 8);
            EXPECT_TRUE(D.Stages.front().Kind == Section::Start && D.Stages.back().Kind == Section::Goal);
            EXPECT_LT(D.Length, 170); EXPECT_GT(D.GoalX, 70);
            std::set<int> Here; for (const Stage& G : D.Stages) { Here.insert(int(G.Kind)); Kinds.insert(int(G.Kind)); } EXPECT_TRUE(Here.size() == D.Stages.size()); // tidak ada bagian kembar
            for (const Prop& P : D.Props) { EXPECT_TRUE(std::fabs(P.Offset) - P.Radius > 2.85 && P.X > 0 && P.X < D.GoalX); if (L.DeckHalf(P.X) > 0) { EXPECT_TRUE(false); } }
            double Prev = L.Sample(0, L.PathY(0)).Height;
            for (double X = 0; X < D.Length; X += 0.5)
            {
                EXPECT_TRUE(std::fabs(L.PathY(X)) < 24 && std::fabs(L.PathYaw(X)) < 0.75 && L.Elevation(X) > -0.01);
                const TerrainSample S = L.Sample(X, L.PathY(X)); EXPECT_TRUE(std::isfinite(S.Height) && S.WaterDepth < 0.9);
                EXPECT_LT(std::fabs(S.Height - Prev), 0.36); Prev = S.Height;
            }
        }
    }
    EXPECT_TRUE(Kinds.size() == size_t(kSectionCount)); // semua jenis bagian pernah muncul
}
PR_TEST(Rute_BotMelewatiSetiapEtape)
{
    int Tried = 0, Passed = 0; double Longest = 0;
    for (int Route = 11; Route < 9000; Route += 599)
    {
        for (int Leg = 0; Leg < 6; ++Leg)
        {
            Playthrough P(5, Run(Route, Leg)); ++Tried;
            for (int I = 0; I < 60 * 420 && P.Sim.GetStats().Legs == 0 && P.Sim.GetPhase() != MatchPhase::Finished; ++I) { P.Tick(); }
            Passed += P.Sim.GetStats().Legs > 0; Longest = std::max(Longest, P.Sim.GetStats().Time);
            if (P.Sim.GetStats().Legs == 0) { std::printf("      jalur %d etape %d berhenti di x=%.1f, utuh %.0f\n", Route, Leg, P.Sim.GetHouse().GetState().Pos.X, P.Sim.GetHouse().GetState().Integrity); }
        }
    }
    std::printf("      %d dari %d etape dilewati, paling lama %.0f s\n", Passed, Tried, Longest);
    EXPECT_TRUE(Passed == Tried);
}
PR_TEST(Rute_JedaMemperbaikiLaluBerganti)
{
    Playthrough P(6, Run(77)); int Done = 0, Began = 0; double Rested = 0, Gain = 0;
    const_cast<HouseCarryingSystem&>(P.Sim.GetHouse()).Repair(-40);
    const LevelId First = P.Sim.GetLevel().Id(); const double Goal = P.Sim.GetLevel().GoalX();
    for (int I = 0; I < 60 * 400 && Began == 0; ++I)
    {
        P.Tick(); Rested += P.Sim.GetPhase() == MatchPhase::Rest ? 1.0 / 60 : 0.0;
        for (const Cue& C : P.Sim.GetCues()) { if (C.Type == CueType::LegDone) { ++Done; Gain = C.Value; } Began += C.Type == CueType::LegBegan; }
    }
    EXPECT_TRUE(Done == 1 && Began == 1 && P.Sim.GetLevel().Leg() == 1 && P.Sim.GetLevel().Id() != First && P.Sim.GetPhase() == MatchPhase::Preparing);
    EXPECT_NEAR(Rested, MatchSim::kRest, 0.1); EXPECT_GT(Gain, 6); EXPECT_LT(Gain, 16.1);
    EXPECT_NEAR(P.Sim.GetStats().Meters, Goal - 7.0, 0.01); EXPECT_NEAR(P.Sim.GetHouse().GetState().Pos.X, 6, 0.1);
    EXPECT_TRUE(P.Sim.GetInterior().GetItems().size() == size_t(kItemCount) && P.Sim.GetHouse().GetState().Integrity < 80);
}
PR_TEST(Rute_RumahRusakTotalMengakhiri)
{
    Playthrough P(5, Run(5)); for (int I = 0; I < 60 * 30; ++I) { P.Tick(); }
    const double Far = P.Sim.GetStats().Meters; EXPECT_GT(Far, 5);
    HouseCarryingSystem& H = const_cast<HouseCarryingSystem&>(P.Sim.GetHouse());
    H.Repair(-100); P.Tick(); EXPECT_TRUE(P.Sim.HasFailed()); EXPECT_TRUE(P.Finish(MatchSim::kLastStand + 0.2)); EXPECT_NEAR(P.Sim.GetStats().Meters, Far, 0.2);
    const TripReport T = MakeReport(P.Sim, 0, 2, 1); EXPECT_TRUE(T.Mode == 3 && T.Legs == 0 && T.Meters == int(P.Sim.GetStats().Meters) && T.Stars == 0);
}
PR_TEST(Rute_MakinBeratTanpaBatas)
{
    for (int Leg = 0; Leg < 40; ++Leg)
    {
        const LegStrain A = GetStrain(Leg), B = GetStrain(Leg + 1);
        EXPECT_TRUE(B.Difficulty >= A.Difficulty && B.Topple >= A.Topple && B.Damage > A.Damage && B.Wear >= A.Wear && B.Repair <= A.Repair);
    }
    EXPECT_TRUE(GetStrain(0).Wear == 0.0 && GetStrain(0).Difficulty < 0.5);
    // Tim yang sangat teliti pun akhirnya berhenti, dan etape terakhirnya jauh melewati yang pertama.
    for (const int Players : {4, 7}) { Playthrough P(Players, Run(2718)); EXPECT_TRUE(P.Finish(3600)); EXPECT_GT(P.Sim.GetStats().Legs, 1); EXPECT_LT(P.Sim.GetStats().Legs, 16); }
}
PR_TEST(Rute_SnapshotMembawaEtape)
{
    Playthrough P(5, Run(8080)); bool bRest = false; int Legs = 0;
    for (int I = 0; I < 60 * 420; ++I)
    {
        P.Tick(); if (I % 20) { continue; }
        const Snapshot A = CaptureSnapshot(P.Sim); Snapshot D; const auto Bytes = EncodeSnapshot(A); EXPECT_TRUE(DecodeSnapshot(Bytes, D));
        EXPECT_TRUE(D.Mode == MatchMode::Endless && D.Route == 8080 && D.Leg == A.Leg && D.Level == A.Level && D.Phase == A.Phase && D.Where == A.Where); EXPECT_NEAR(D.Meters, A.Meters, 1.0); EXPECT_NEAR(D.Rest, A.Rest, 0.1);
        for (int H = 0; H < kMaxHerd; ++H) { EXPECT_NEAR(D.Herd[H], A.Herd[H], 0.02); }
        bRest |= D.Phase == MatchPhase::Rest; Legs = std::max(Legs, D.Leg); TutorialKey(D, 0);
    }
    EXPECT_TRUE(bRest && Legs >= 1);
    // Perpindahan etape tidak digeser perlahan melintasi layar.
    InterpolationBuffer B(0.1); Snapshot X, Y, Out; X.Tick = 0; Y.Tick = 6; X.Mode = Y.Mode = MatchMode::Endless; X.Route = Y.Route = 1; Y.Leg = 1; X.Pos = {7, 0, 0}; Y.Pos = {6, 0, 0}; B.Push(X, 0); B.Push(Y, 0.1); B.Sample(0.15, Out);
    EXPECT_TRUE(Out.Leg == 1 && Out.Pos.X == 6);
}
PR_TEST(Rute_HadiahMengikutiJarak)
{
    TripReport T; T.Mode = static_cast<int>(MatchMode::Endless); T.Legs = 2; T.Meters = 210; T.GrandmaFalls = 0; T.Integrity = 0;
    Progress P; const Reward A = Collect(P, T, 20000); EXPECT_TRUE(A.NewBest && A.Xp == 250 && P.BestMeters == 210 && P.BestLegs == 2 && P.Levels == 0 && A.NewBadges == 0);
    T.Meters = 100; T.Legs = 1; EXPECT_TRUE(!Collect(P, T, 20000).NewBest && P.BestMeters == 210);
    T.Meters = 640; T.Legs = 5; const Reward B = Collect(P, T, 20000); EXPECT_TRUE(B.NewBest && (B.NewBadges & (1 << static_cast<int>(Badge::FarAway))));
    T.Meters = T.Legs = 1 << 30; const Reward C = Collect(P, T, 20000); EXPECT_TRUE(C.Xp <= 2040 && P.BestMeters <= 65535 && P.BestLegs <= 999);
    std::set<int> Codes; for (int D = 20000; D < 20300; ++D) { const int R = RouteOfDay(D); EXPECT_TRUE(R >= 0 && R < kRoutes && R == RouteOfDay(D)); Codes.insert(R); } EXPECT_GT(double(Codes.size()), 285);
}
