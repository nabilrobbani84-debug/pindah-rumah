// Mode Tantangan: tiap aturan benar-benar mengubah permainan, dan semuanya bisa diselesaikan.
#include <set>

#include "PRSim/PRNet.h"
#include "PRSim/PRProgress.h"
#include "Teams.h"

namespace
{
constexpr int kToday = 20000;
MatchConfig With(Twist Rule, LevelId Level = LevelId::Kampung, std::uint64_t Seed = 3)
{
    MatchConfig C; C.Mode = MatchMode::Challenge; C.Rule = Rule; C.Level = Level; C.Seed = Seed; C.Difficulty = 0.6;
    return C;
}
// Satu orang mengangkat rumah yang sudah terisi rekan, lalu semuanya memasang kuda-kuda.
double BracedAfter(Twist Rule)
{
    MatchSim M(With(Rule));
    for (int I = 0; I < 4; ++I) { M.AddPlayer(I, PlayerRole::Carrier); M.SetFreePosition(I, M.GetHouse().WorldPoint(HouseCarryingSystem::GripLocal(I * 2, M.GetHouse().GetTuning()))); M.RequestGrab(I, I * 2); }
    PlayerInput In; In.bBrace = true;
    for (int I = 0; I < 4; ++I) { M.SetInput(I, In); }
    M.Step(1.0 / 60);
    return M.GetHouse().BracedShare();
}
int CountEvents(Twist Rule)
{
    int N = 0;
    for (std::uint64_t Seed = 1; Seed <= 4; ++Seed)
    {
        Playthrough P(6, With(Rule, LevelId::Kampung, Seed));
        for (int I = 0; I < 60 * 400 && P.Sim.GetPhase() != MatchPhase::Finished; ++I) { P.Tick(); for (const Cue& C : P.Sim.GetCues()) { N += C.Type == CueType::EventStarted; } }
    }
    return N;
}
TripReport Trip(Twist Rule, int Level, int Stars)
{
    TripReport T; T.Mode = static_cast<int>(MatchMode::Challenge); T.Rule = static_cast<int>(Rule); T.Level = Level; T.Stars = Stars; T.Tier = 2; T.Day = kToday;
    T.Score = Stars * 1800; T.ItemsUp = 6; T.ItemFalls = 5; T.GrandmaFalls = 1; T.Integrity = 80; T.Collapses = 1;
    return T;
}
}

PR_TEST(Aturan_TiapAturanSelesaiDiTiapLevel)
{
    for (int L = 0; L < kLevelCount; ++L)
    {
        for (int R = 1; R < kTwistCount; ++R)
        {
            Playthrough P(5, With(static_cast<Twist>(R), static_cast<LevelId>(L)));
            const bool bDone = P.Finish(600) && !P.Sim.HasFailed();
            if (!bDone) { std::printf("      level %d aturan %d berhenti di x=%.1f\n", L, R, P.Sim.GetHouse().GetState().Pos.X); }
            EXPECT_TRUE(bDone && P.Sim.GetScore().Stars >= 1);
        }
    }
}
PR_TEST(Aturan_HujanBasahSejakAwal)
{
    MatchSim M(With(Twist::Rain));
    EXPECT_TRUE(M.GetLevel().GetWetness() == 1.0);
    for (int I = 0; I < 60 * 120; ++I) { M.Step(1.0 / 60); EXPECT_TRUE(M.GetWeather() == Weather::HeavyRain); }
    EXPECT_GT(M.GetLevel().GetWetness(), 0.98);
}
PR_TEST(Aturan_KudaKudaDanTenaga)
{
    EXPECT_TRUE(BracedAfter(Twist::None) == 1.0 && BracedAfter(Twist::NoBrace) == 0.0);
    const auto Least = [](Twist Rule)
    {
        Playthrough P(5, With(Rule)); double Low = 1.0;
        for (int I = 0; I < 60 * 60; ++I) { P.Tick(); for (const Carrier& C : P.Sim.GetHouse().GetCarriers()) { if (C.IsActive()) { Low = std::min(Low, C.Stamina); } } }
        return Low;
    };
    EXPECT_LT(Least(Twist::Hungry), Least(Twist::None) - 0.1);
}
PR_TEST(Aturan_HariPasarLebihRamai) { const int Usual = CountEvents(Twist::None), Busy = CountEvents(Twist::Busy); std::printf("      kejadian biasa %d, hari pasar %d\n", Usual, Busy); EXPECT_GT(Busy, 1.4 * Usual); }
PR_TEST(Aturan_LebihBeratRapuhDanLicin)
{
    const auto Mass = [](Twist Rule, int Carriers) { MatchSim M(With(Rule)); for (int I = 0; I < Carriers; ++I) { M.AddPlayer(I, PlayerRole::Carrier); } return M.GetHouse().TotalMass(); };
    EXPECT_GT(Mass(Twist::Heavy, 7), 1.15 * Mass(Twist::None, 7)); EXPECT_LT(Mass(Twist::Heavy, 3), 1.08 * Mass(Twist::None, 3)); EXPECT_GT(Mass(Twist::Heavy, 3), Mass(Twist::None, 3));
    MatchSim A(With(Twist::Fragile)), B(With(Twist::None));
    EXPECT_NEAR(A.GetHouse().GetTuning().ImpactDamage, 2.0 * B.GetHouse().GetTuning().ImpactDamage, 1e-9);
    // Lantai licin: pada kemiringan yang sama, lebih banyak barang yang berpindah.
    const auto Moved = [](double Grip)
    {
        HouseInteriorSystem I; I.SetFloorGrip(Grip); HouseState S; S.Rot = Quat::FromAxisAngle({0, 1, 0}, DegToRad(6)); double Sum = 0; const auto Before = I.GetItems();
        for (int T = 0; T < 120; ++T) { I.Step(1.0 / 60, S, {}); }
        for (int K = 0; K < kItemCount; ++K) { Sum += (I.GetItems()[size_t(K)].Pos - Before[size_t(K)].Pos).Length2D(); }
        return Sum;
    };
    EXPECT_GT(Moved(GetTwistDef(Twist::Slippery).Grip), Moved(1.0) + 0.3);
}
PR_TEST(Aturan_SatuKesempatanBerakhirSaatRoboh)
{
    for (const Twist Rule : {Twist::OneChance, Twist::None})
    {
        Playthrough P(5, With(Rule)); for (int I = 0; I < 60 * 25; ++I) { P.Tick(); }
        const_cast<HouseCarryingSystem&>(P.Sim.GetHouse()).Repair(-100); // rumah rusak total, jadi roboh pada langkah berikutnya
        P.Tick(); EXPECT_TRUE(P.Sim.GetPhase() == MatchPhase::Broken && P.Sim.GetStats().Collapses == 1 && P.Sim.HasFailed() == (Rule == Twist::OneChance));
        const bool bEnded = P.Finish(MatchSim::kLastStand + 0.2);
        EXPECT_TRUE(bEnded == (Rule == Twist::OneChance));
        const Snapshot S = CaptureSnapshot(P.Sim); Snapshot D; EXPECT_TRUE(DecodeSnapshot(EncodeSnapshot(S), D));
        EXPECT_TRUE(D.bFailed == bEnded && D.Rule == Rule && D.Mode == MatchMode::Challenge);
        if (bEnded) { EXPECT_TRUE(P.Sim.GetScore().Stars == 0 && TutorialKey(S, 0) == nullptr); }
    }
}
PR_TEST(Aturan_HanyaBerlakuDiModeTantangan)
{
    for (const MatchMode Mode : {MatchMode::Story, MatchMode::TimeAttack}) { MatchConfig C = With(Twist::Rain); C.Mode = Mode; MatchSim M(C); EXPECT_TRUE(M.GetRule() == Twist::None && M.GetLevel().GetWetness() == 0.0); }
    MatchConfig C = With(static_cast<Twist>(200)); EXPECT_TRUE(MatchSim(C).GetRule() == Twist::None);
    // Petunjuk tidak menyuruh memakai kuda-kuda yang sedang tidak berlaku.
    Snapshot S; S.Players[0] = {true, PlayerRole::Carrier, PlayerMode::Carrying, {}}; S.Grips[0].PlayerId = 0; S.Balance = BalanceState::Stable; S.Sway = 0.8;
    const std::string Usual = TutorialKey(S, 0); S.Mode = MatchMode::Challenge; S.Rule = Twist::NoBrace; const std::string Bare = TutorialKey(S, 0);
    EXPECT_TRUE(Usual == "Tutorial.Sway" && Bare == "Tutorial.NoBrace");
}
PR_TEST(Aturan_LulusDibayarSekaliPerLevel)
{
    const Twist Today = RuleOfDay(kToday), Other = Today == Twist::Heavy ? Twist::Busy : Twist::Heavy;
    Progress P;
    const Reward Low = Collect(P, Trip(Other, 0, 1), kToday); EXPECT_TRUE(!Low.RulePassed && !Low.RuleFirst && P.Passed[0] == 0);
    const Reward A = Collect(P, Trip(Other, 0, 3), kToday), B = Collect(P, Trip(Other, 0, 3), kToday), C = Collect(P, Trip(Other, 2, 3), kToday);
    EXPECT_TRUE(A.RulePassed && A.RuleFirst && !A.RuleToday && B.RulePassed && !B.RuleFirst && C.RuleFirst);
    EXPECT_TRUE(P.Passed[0] == 1 << static_cast<int>(Other) && P.Passed[2] == P.Passed[0] && P.Passed[1] == 0 && P.Dailies == 0);
    const Reward D = Collect(P, Trip(Today, 0, 3), kToday), E = Collect(P, Trip(Today, 1, 3), kToday);
    EXPECT_TRUE(D.RuleToday && D.RuleFirst && !E.RuleToday && E.RuleFirst && P.LastRule == kToday);

    const Progress Before = P; // perjalanan yang gagal hanya membayar sedikit XP
    const Reward F = Collect(P, Trip(Other, 3, 0), kToday);
    EXPECT_TRUE(F.Xp > 0 && F.Xp < 60 && F.NewBadges == 0 && P.Levels == Before.Levels && P.Passed[3] == 0);

    Progress Q; for (int R = 1; R < kTwistCount; ++R) { EXPECT_TRUE(!Q.Has(Badge::AllRules)); Collect(Q, Trip(static_cast<Twist>(R), R % kLevelCount, 2), kToday); }
    EXPECT_TRUE(Q.Has(Badge::AllRules));
    for (int& Mask : Q.Passed) { Mask = -1; } Q.LastRule = 1 << 30; Q.BestMeters = -4; Q.BestLegs = 1 << 30; Q.Repair(kToday);
    EXPECT_TRUE(Q.Passed[0] == (1 << kTwistCount) - 2 && Q.LastRule == kToday + 1 && Q.BestMeters == 0 && Q.BestLegs == 999);
}
PR_TEST(Aturan_HariIniBergiliran)
{
    int Counts[kTwistCount] = {};
    for (int Day = kToday; Day < kToday + 800; ++Day) { const Twist R = RuleOfDay(Day); EXPECT_TRUE(R != Twist::None && R == RuleOfDay(Day) && R != RuleOfDay(Day + 1)); ++Counts[static_cast<int>(R)]; }
    for (int I = 1; I < kTwistCount; ++I) { EXPECT_TRUE(Counts[I] == 100); }
}
