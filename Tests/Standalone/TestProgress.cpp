// Aturan hadiah, lemari, pencapaian, dan tantangan harian.
#include <set>

#include "PRSim/PRProgress.h"
#include "Teams.h"
#include "TestFramework.h"

using namespace PRSim;

namespace
{
constexpr int kToday = 20000;
TripReport Story(int Stars, int Score, int ItemsUp = kItemCount, int Tier = 1)
{
    TripReport T;
    T.Stars = Stars; T.Score = Score; T.ItemsUp = ItemsUp; T.Tier = Tier;
    T.Seconds = 210; T.ItemFalls = 5; T.GrandmaFalls = 1; T.Integrity = 80; // tanpa pencapaian selain perjalanan pertama
    return T;
}
TripReport Race(Medal M)
{
    TripReport T = Story(3, 7000);
    T.Mode = static_cast<int>(MatchMode::TimeAttack); T.Medal = static_cast<int>(M);
    return T;
}
int Bit(Badge B) { return 1 << static_cast<int>(B); }
// Badge yang didapat dari satu perjalanan pemain yang sudah pernah menyelesaikan perjalanan pertamanya.
int Badges(const TripReport& T) { Progress P; P.Badges = Bit(Badge::FirstTrip); return Collect(P, T, kToday).NewBadges; }
} // namespace

PR_TEST(Kemajuan_XpDanKoinMengikutiHasil)
{
    Progress P;
    const Reward A = Collect(P, Story(3, 7000, 6), kToday);
    EXPECT_TRUE(A.Xp == 240 && A.LevelBefore == 1 && A.LevelAfter == 2);
    EXPECT_TRUE(A.Coins == 30 + 12 + 20); // tiga bintang, enam barang, satu tingkat
    EXPECT_TRUE(P.Xp == 240 && P.Coins == 62 && P.Trips == 1 && P.Levels == 1);

    Progress Q, H; // hasil dan tantangan yang lebih tinggi tidak pernah membayar lebih sedikit
    const Reward Low = Collect(Q, Story(2, 5000, 5, 1), kToday), High = Collect(H, Story(5, 9500, 8, 3), kToday);
    EXPECT_TRUE(High.Xp > Low.Xp && High.Coins > Low.Coins);
    Progress G, N;
    EXPECT_TRUE(Collect(G, Race(Medal::Gold), kToday).Xp == 250 && Collect(N, Race(Medal::None), kToday).Xp == 100);
}
PR_TEST(Kemajuan_TingkatNaikTeratur)
{
    EXPECT_TRUE(LevelForXp(0) == 1 && LevelForXp(199) == 1 && LevelForXp(200) == 2 && LevelForXp(499) == 2 && LevelForXp(500) == 3);
    for (int L = 1; L < 60; ++L)
    {
        EXPECT_TRUE(XpForLevel(L + 1) > XpForLevel(L));
        EXPECT_TRUE(LevelForXp(XpForLevel(L)) == L && LevelForXp(XpForLevel(L + 1) - 1) == L);
    }
    EXPECT_TRUE(LevelForXp(kMaxXp) < 400);
    for (int C = 0; C < kStarterCharacters; ++C) { EXPECT_TRUE(UnlockLevel(C) == 1); } // delapan tokoh lama tidak pernah dikunci
    for (int C = kStarterCharacters; C < kCharacterCount; ++C) { EXPECT_TRUE(UnlockLevel(C) > 1 && UnlockLevel(C) <= 8); }
}
PR_TEST(Kemajuan_LemariHanyaMenerimaKoinYangCukup)
{
    Progress P;
    for (int K = 0; K < kWearKinds; ++K) { EXPECT_TRUE(WearPrice(K * kWearPerKind) == 0 && P.Owns(K * kWearPerKind)); }
    const int Wear = 1, Price = WearPrice(Wear);
    P.Coins = Price - 1;
    EXPECT_TRUE(!P.Buy(Wear) && P.Coins == Price - 1 && !P.Owns(Wear));
    P.Coins = Price + 5;
    EXPECT_TRUE(P.Buy(Wear) && P.Coins == 5 && P.Owns(Wear));
    P.Coins = 5000;
    EXPECT_TRUE(!P.Buy(Wear) && P.Coins == 5000); // tidak dibayar dua kali
    EXPECT_TRUE(!P.Buy(-1) && !P.Buy(kWearCount) && !P.Buy(0) && P.Coins == 5000 && !P.Owns(-1) && !P.Owns(kWearCount));
    EXPECT_TRUE(!P.Has(Badge::WellDressed));
    for (int I = 0; I < kWearCount; ++I) { P.Buy(I); }
    EXPECT_TRUE(P.Has(Badge::WellDressed) && P.Coins >= 0);
    int Sum = 0;
    for (int I = 0; I < kWearCount; ++I) { EXPECT_TRUE(P.Owns(I)); Sum += WearPrice(I); }
    EXPECT_TRUE(P.Coins == 5000 - Sum + Price);
}
PR_TEST(Kemajuan_PencapaianSesuaiSyaratDanSekali)
{
    EXPECT_TRUE(Badges(Story(3, 7000)) == 0);
    TripReport T = Story(3, 7000); T.GrandmaFalls = 0; EXPECT_TRUE(Badges(T) == Bit(Badge::GrandmaSafe));
    T.Guard = 1; EXPECT_TRUE(Badges(T) == (Bit(Badge::GrandmaSafe) | Bit(Badge::GuardPerfect)));
    T.ItemsUp = 7; EXPECT_TRUE(Badges(T) == Bit(Badge::GrandmaSafe));
    T = Story(3, 7000); T.ItemFalls = 1; EXPECT_TRUE(Badges(T) == Bit(Badge::NothingFell));
    T = Story(3, 7000); T.Integrity = 99; EXPECT_TRUE(Badges(T) == Bit(Badge::Spotless));
    T = Story(1, 3000); T.Collapses = 2; EXPECT_TRUE(Badges(T) == 0); T.Collapses = 3; EXPECT_TRUE(Badges(T) == Bit(Badge::Phoenix));
    T = Story(3, 7000); T.Callouts = 5; EXPECT_TRUE(Badges(T) == Bit(Badge::OneVoice));
    T = Story(3, 7000); T.Slips = 3; EXPECT_TRUE(Badges(T) == Bit(Badge::MudGym));
    T = Story(3, 7000); T.Swept = 1; EXPECT_TRUE(Badges(T) == Bit(Badge::RiverBath));
    T = Story(3, 7000); T.People = 2; EXPECT_TRUE(Badges(T) == Bit(Badge::Together));
    T = Story(3, 7000); T.Herd = 1; EXPECT_TRUE(Badges(T) == Bit(Badge::Buffalo));
    EXPECT_TRUE(Badges(Story(5, 9500)) == Bit(Badge::FiveStars));
    EXPECT_TRUE(Badges(Race(Medal::Gold)) == Bit(Badge::GoldMedal) && Badges(Race(Medal::Silver)) == 0);

    Progress P;
    EXPECT_TRUE(Collect(P, Story(5, 9500), kToday).NewBadges == (Bit(Badge::FirstTrip) | Bit(Badge::FiveStars)));
    EXPECT_TRUE(Collect(P, Story(5, 9500), kToday).NewBadges == 0);
    for (int L = 1; L < kLevelCount - 1; ++L) { T = Story(3, 7000); T.Level = L; T.Collapses = 1; EXPECT_TRUE(Collect(P, T, kToday).NewBadges == 0); }
    T.Level = kLevelCount - 1;
    EXPECT_TRUE(Collect(P, T, kToday).NewBadges == Bit(Badge::AllLevels));
    T.Storm = 30; EXPECT_TRUE(Collect(P, T, kToday).NewBadges == Bit(Badge::StormRider));
    T.Collapses = 0; EXPECT_TRUE(Collect(P, T, kToday).NewBadges == Bit(Badge::SteadyHands));
}
PR_TEST(Kemajuan_SimpananRusakDirapikan)
{
    Progress P;
    P.Xp = -5; P.Coins = 2000000000; P.Trips = -1; P.Badges = -1; P.Owned = -1; P.Levels = -1; P.Dailies = -9; P.LastDaily = kToday + 900; P.LastGoal = kToday + 990; P.DailyBest = 1 << 30;
    P.Repair(kToday);
    EXPECT_TRUE(P.Xp == 0 && P.Coins == kMaxCoins && P.Trips == 0 && P.Dailies == 0 && P.DailyBest == 10000);
    EXPECT_TRUE(P.Badges == (1 << kBadgeCount) - 1 && P.Owned == (1 << kWearCount) - 1 && P.Levels == (1 << kLevelCount) - 1);
    EXPECT_TRUE(P.LastDaily == kToday + 1 && P.LastGoal <= P.LastDaily);
    P.Xp = kMaxXp;
    TripReport Wild; // laporan dari host yang tidak dipercaya tidak boleh membayar di luar batas
    Wild.Stars = Wild.Medal = Wild.Score = Wild.ItemsUp = Wild.Tier = Wild.Level = 1 << 30;
    const Reward R = Collect(P, Wild, kToday);
    EXPECT_TRUE(R.Xp <= 400 && R.Coins <= 100 && P.Coins == kMaxCoins && P.Xp == kMaxXp);
}
PR_TEST(Harian_TanggalYangSamaMemberiTantanganYangSama)
{
    int Levels[kLevelCount] = {}, Goals[static_cast<int>(DailyGoal::Count)] = {};
    std::set<int> Seeds;
    for (int Day = kToday; Day < kToday + 600; ++Day)
    {
        const DailyChallenge A = GetDaily(Day), B = GetDaily(Day), Next = GetDaily(Day + 1);
        EXPECT_TRUE(A.Seed == B.Seed && A.Level == B.Level && A.Goal == B.Goal && A.Target == B.Target && A.Tier == B.Tier && A.Day == Day);
        EXPECT_TRUE(A.Goal != Next.Goal && A.Seed > 0);
        ++Levels[static_cast<int>(A.Level)]; ++Goals[static_cast<int>(A.Goal)]; Seeds.insert(A.Seed);
    }
    EXPECT_TRUE(Seeds.size() == 600);
    for (const int N : Levels) { EXPECT_GT(N, 480 / kLevelCount); }
    for (const int N : Goals) { EXPECT_GT(N, 90); EXPECT_LT(N, 110); }
}
PR_TEST(Harian_DibayarSekaliPerTanggal)
{
    Progress P;
    TripReport Win = Story(5, 9400);
    Win.GrandmaFalls = 0; Win.ItemFalls = 0; Win.Callouts = 9; Win.Seconds = 1; Win.Integrity = 100; Win.Day = kToday; // memenuhi semua sasaran
    TripReport Miss = Story(1, 3000);
    Miss.Seconds = 900; Miss.Day = kToday;

    const Reward A = Collect(P, Miss, kToday);
    EXPECT_TRUE(A.DailyFirst == 1 && A.GoalMet == 0 && A.GoalFirst == 0 && P.Dailies == 1 && P.DailyBest == 3000);
    const int Before = P.Coins;
    const Reward B = Collect(P, Win, kToday);
    EXPECT_TRUE(B.DailyFirst == 0 && B.GoalMet == 1 && B.GoalFirst == 1 && P.DailyBest == 9400 && P.Dailies == 1);
    EXPECT_TRUE(P.Coins - Before == 50 + 16 + 40 + 20 * (B.LevelAfter - B.LevelBefore));
    const Reward C = Collect(P, Win, kToday);
    EXPECT_TRUE(C.DailyFirst == 0 && C.GoalMet == 1 && C.GoalFirst == 0);

    Win.Day = kToday - 1; // memundurkan jam tidak membayar lagi, dan tidak menyentuh nilai hari ini
    const Reward D = Collect(P, Win, kToday - 1);
    EXPECT_TRUE(D.DailyFirst == 0 && D.GoalFirst == 0 && P.LastDaily == kToday && P.LastGoal == kToday);
    Win.Day = kToday + 40; // tanggal asal-asalan dari host dianggap perjalanan biasa
    const Reward E = Collect(P, Win, kToday);
    EXPECT_TRUE(E.DailyFirst == 0 && E.GoalMet == 0 && P.LastDaily == kToday);

    Win.Day = kToday + 1;
    EXPECT_TRUE(Collect(P, Win, kToday + 1).DailyFirst == 1 && P.Dailies == 2);
    for (int I = 2; I < 7; ++I) { Win.Day = kToday + I; EXPECT_TRUE(!P.Has(Badge::SevenDays)); Collect(P, Win, kToday + I); }
    EXPECT_TRUE(P.Has(Badge::SevenDays) && P.Dailies == 7);
}
PR_TEST(Kemajuan_LaporanBerasalDariPertandingan)
{
    for (int Id = 0; Id < kLevelCount; ++Id)
    {
        const DailyChallenge D = GetDaily(kToday + Id);
        Playthrough P(5, static_cast<std::uint64_t>(D.Seed), 0.8, 6.0, false, static_cast<LevelId>(Id));
        int Slips[kMaxPlayers] = {}, Falls = 0;
        for (int I = 0; I < 60 * 600 && P.Sim.GetPhase() != MatchPhase::Finished; ++I)
        {
            P.Tick();
            for (const Cue& Q : P.Sim.GetCues())
            {
                if (Q.Type == CueType::PlayerSlipped) { ++Slips[Q.A]; }
                Falls += Q.Type == CueType::Interior && Q.A == static_cast<int>(InteriorEventType::ItemFell);
            }
        }
        const TripReport A = MakeReport(P.Sim, 0, 2, 1, D.Day), G = MakeReport(P.Sim, 4, 2, 1, D.Day);
        EXPECT_TRUE(A.Level == Id && A.Mode == 0 && A.Tier == 2 && A.Day == D.Day && A.People == 1);
        EXPECT_TRUE(A.Stars == P.Sim.GetScore().Stars && A.Score == P.Sim.GetScore().Total && A.ItemFalls == Falls);
        EXPECT_TRUE(A.Seconds >= P.Sim.GetStats().Time && A.Seconds < P.Sim.GetStats().Time + 1.0);
        EXPECT_TRUE(A.Slips == Slips[0] && A.Guard == 0 && G.Guard == 1);
        EXPECT_TRUE((A.Herd > 0) == (Id == 1));
        EXPECT_TRUE(MakeReport(P.Sim, 7, 2, 1).Guard == 0 && MakeReport(P.Sim, -1, 2, 1).Slips == 0); // slot kosong aman
    }
}
