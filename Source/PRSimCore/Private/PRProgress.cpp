#include "PRSim/PRProgress.h"

namespace PRSim
{
namespace
{
constexpr int kGoals = static_cast<int>(DailyGoal::Count);
constexpr int kUnlocks[kCharacterCount - kStarterCharacters] = {2, 4, 6, 8};
constexpr int kPrices[kWearCount] = {
    0, 60, 60, 90, 120, 240,    // sarung
    0, 80, 120, 180, 260, 400,  // tutup kepala
    0, 100, 100, 150, 250, 400, // atap
};
constexpr int kLevelCoins = 20, kDailyCoins = 40, kGoalCoins = 40, kDailyXp = 100;
constexpr int kRuleCoins = 25, kRuleTodayCoins = 40, kLostXp = 40, kMetersPerCoin = 7;
constexpr int kRules = kTwistCount - 1; // tanpa Twist::None

std::uint32_t Mix(std::uint32_t X)
{
    X += 0x9E3779B9u;
    X = (X ^ (X >> 16)) * 0x85EBCA6Bu;
    X = (X ^ (X >> 13)) * 0xC2B2AE35u;
    return X ^ (X >> 16);
}

// Pilihan harian diacak per putaran, jadi semuanya kebagian giliran dan tidak ada yang muncul dua hari berturut-turut.
template <int Count>
int TurnOf(int Day, std::uint32_t Salt)
{
    const auto Shuffle = [Salt](int Round, int (&Out)[Count])
    {
        for (int I = 0; I < Count; ++I) { Out[I] = I; }
        std::uint32_t H = Mix(static_cast<std::uint32_t>(Round) ^ Salt);
        for (int I = Count - 1; I > 0; --I) { H = Mix(H); std::swap(Out[I], Out[H % static_cast<std::uint32_t>(I + 1)]); }
    };
    int Order[Count], Before[Count];
    Shuffle(Day / Count, Order);
    Shuffle(Day / Count - 1, Before);
    if (Order[0] == Before[Count - 1]) { std::swap(Order[0], Order[1]); }
    return Order[Day % Count];
}

int Bits(int Count) { return static_cast<int>((1u << Count) - 1u); }
bool ValidWear(int Wear) { return Wear >= 0 && Wear < kWearCount; }

int NumOwned(const Progress& P)
{
    int N = 0;
    for (int I = 0; I < kWearCount; ++I) { N += kPrices[I] > 0 && P.Owns(I); }
    return N;
}
int Award(Progress& P, Badge B, bool bEarned)
{
    if (!bEarned || P.Has(B)) { return 0; }
    const int Bit = 1 << static_cast<int>(B);
    P.Badges |= Bit;
    return Bit;
}
} // namespace

DailyChallenge GetDaily(int Day)
{
    DailyChallenge D;
    D.Day = std::max(1, Day);
    const std::uint32_t H = Mix(static_cast<std::uint32_t>(D.Day));
    D.Seed = static_cast<int>(H % 1000000007u) + 1;
    D.Level = static_cast<LevelId>(Mix(H) % static_cast<std::uint32_t>(kLevelCount));

    D.Goal = static_cast<DailyGoal>(TurnOf<kGoals>(D.Day, 0x50525344u));
    // Diukur pada 480 perjalanan bot: tiap sasaran tercapai kira-kira pada 15 sampai 80 persen perjalanan.
    switch (D.Goal)
    {
    case DailyGoal::Stars: D.Target = 5; break;
    case DailyGoal::ItemsKept: D.Target = 4; break;
    case DailyGoal::Callouts: D.Target = 4; break;
    case DailyGoal::Fast: D.Target = static_cast<int>(GetLevelDef(D.Level).Medals[0]); break;
    case DailyGoal::Intact: D.Target = 99; break;
    default: break;
    }
    return D;
}

Twist RuleOfDay(int Day) { return static_cast<Twist>(1 + TurnOf<kRules>(std::max(1, Day), 0x5055524Cu)); }
int RouteOfDay(int Day) { return static_cast<int>(Mix(static_cast<std::uint32_t>(std::max(1, Day)) ^ 0x4A414C52u) % static_cast<std::uint32_t>(kRoutes)); }

TripReport MakeReport(const MatchSim& Match, int Slot, int Tier, int People, int Day)
{
    TripReport R;
    const MatchStats& S = Match.GetStats();
    const HouseInteriorSystem& In = Match.GetInterior();
    const MatchPlayer* Me = Match.FindPlayer(Slot);
    R.Mode = static_cast<int>(Match.GetMode());
    R.Level = static_cast<int>(Match.GetLevel().Id());
    R.Tier = Tier;
    R.Day = Day;
    R.Stars = Match.GetScore().Stars;
    R.Medal = Match.GetMode() == MatchMode::TimeAttack ? static_cast<int>(Match.GetRace().Won) : 0;
    R.Score = Match.GetScore().Total;
    R.Seconds = static_cast<int>(std::ceil(S.Time));
    R.ItemsUp = kItemCount - In.NumFallen();
    for (const Item& It : In.GetItems()) { R.ItemFalls += It.TimesFallen; }
    R.GrandmaFalls = In.GetGrandma().Falls;
    R.Collapses = S.Collapses;
    R.Callouts = S.CalloutsSynced;
    R.Integrity = static_cast<int>(Match.GetHouse().GetState().Integrity);
    R.Herd = S.HerdMoved;
    R.Guard = Me && Me->Role == PlayerRole::Guard;
    if (Me) { R.Slips = S.Slips[static_cast<size_t>(Slot)]; R.Swept = S.Swept[static_cast<size_t>(Slot)]; }
    R.People = People;
    R.Storm = static_cast<int>(S.StormTime);
    R.Rule = static_cast<int>(Match.GetRule());
    R.Legs = S.Legs;
    R.Meters = static_cast<int>(S.Meters);
    return R;
}

bool MeetsGoal(const DailyChallenge& D, const TripReport& T)
{
    switch (D.Goal)
    {
    case DailyGoal::Stars: return T.Stars >= D.Target;
    case DailyGoal::GrandmaSafe: return T.GrandmaFalls == 0;
    case DailyGoal::ItemsKept: return T.ItemFalls <= D.Target;
    case DailyGoal::Callouts: return T.Callouts >= D.Target;
    case DailyGoal::Fast: return T.Seconds <= D.Target;
    case DailyGoal::Intact: return T.Integrity >= D.Target;
    default: return false;
    }
}

bool PassesRule(const TripReport& T)
{
    return T.Mode == static_cast<int>(MatchMode::Challenge) && T.Rule > 0 && T.Rule < kTwistCount && T.Stars >= kPassStars;
}

int XpForLevel(int Level)
{
    const int N = std::max(1, std::min(400, Level)) - 1;
    return 200 * N + 50 * N * (N - 1);
}
int LevelForXp(int Xp)
{
    int Level = 1;
    while (Level < 400 && XpForLevel(Level + 1) <= Xp) { ++Level; }
    return Level;
}
int UnlockLevel(int Character)
{
    return Character < kStarterCharacters || Character >= kCharacterCount ? 1 : kUnlocks[Character - kStarterCharacters];
}
int WearPrice(int Wear) { return ValidWear(Wear) ? kPrices[Wear] : -1; }

bool Progress::Owns(int Wear) const { return ValidWear(Wear) && (kPrices[Wear] == 0 || ((Owned >> Wear) & 1) != 0); }
bool Progress::Buy(int Wear)
{
    if (!ValidWear(Wear) || Owns(Wear) || Coins < kPrices[Wear]) { return false; }
    Coins -= kPrices[Wear];
    Owned |= 1 << Wear;
    Award(*this, Badge::WellDressed, NumOwned(*this) >= 5);
    return true;
}

void Progress::Repair(int Today)
{
    const auto Within = [](int& V, int Max) { V = std::max(0, std::min(Max, V)); };
    Within(Xp, kMaxXp);
    Within(Coins, kMaxCoins);
    Within(Trips, kMaxXp);
    Within(Dailies, kMaxXp);
    // Jam perangkat yang pernah melompat ke depan tidak boleh mengunci tantangan berikutnya.
    Within(LastDaily, Today + 1);
    Within(LastGoal, LastDaily);
    Within(DailyBest, 10000);
    Badges &= Bits(kBadgeCount);
    Owned &= Bits(kWearCount);
    Levels &= Bits(kLevelCount);
    for (int& Mask : Passed) { Mask &= Bits(kTwistCount) & ~1; }
    Within(LastRule, Today + 1);
    Within(BestMeters, 65535);
    Within(BestLegs, 999);
}

Reward Collect(Progress& P, const TripReport& T, int Today)
{
    Reward R;
    R.LevelBefore = LevelForXp(P.Xp);
    const MatchMode Mode = T.Mode > 0 && T.Mode < static_cast<int>(MatchMode::Count) ? static_cast<MatchMode>(T.Mode) : MatchMode::Story;
    const bool bRace = Mode == MatchMode::TimeAttack, bEndless = Mode == MatchMode::Endless;
    const bool bArrived = !bEndless && !(Mode == MatchMode::Challenge && T.Stars <= 0);
    const int Tier = std::max(1, std::min(3, T.Tier)), Stars = std::max(0, std::min(5, T.Stars)), Medals = std::max(0, std::min(3, T.Medal));
    const int Items = std::max(0, std::min(kItemCount, T.ItemsUp)), Score = std::max(0, std::min(10000, T.Score));
    R.Xp = 100 + (bRace ? 50 * Medals : Score / 50 + 40 * (Tier - 1));
    R.Coins = (bRace ? 15 * Medals : 10 * Stars + 10 * (Tier - 1)) + 2 * Items;
    if (!bArrived)
    {
        const int Paid = bEndless ? std::max(0, std::min(kPaidMeters, T.Meters)) : 0;
        R.Xp = kLostXp + Paid;
        R.Coins = Paid / kMetersPerCoin;
    }
    if (bEndless)
    {
        R.NewBest = T.Meters > P.BestMeters;
        P.BestMeters = std::max(P.BestMeters, std::min(65535, T.Meters));
        P.BestLegs = std::max(P.BestLegs, std::min(999, T.Legs));
    }

    const bool bFresh = T.Day > 0 && std::abs(T.Day - Today) <= 1; // tanggalnya wajar menurut perangkat ini
    if (PassesRule(T))
    {
        R.RulePassed = 1;
        const int Rule = 1 << T.Rule;
        if (T.Level >= 0 && T.Level < kLevelCount && (P.Passed[T.Level] & Rule) == 0) { P.Passed[T.Level] |= Rule; R.RuleFirst = 1; R.Coins += kRuleCoins; }
        if (bFresh && T.Day > P.LastRule && T.Rule == static_cast<int>(RuleOfDay(T.Day))) { P.LastRule = T.Day; R.RuleToday = 1; R.Coins += kRuleTodayCoins; }
    }
    if (bFresh && Mode == MatchMode::Story)
    {
        R.GoalMet = MeetsGoal(GetDaily(T.Day), T);
        // Hanya tanggal yang lebih baru yang dibayar, jadi memundurkan jam tidak menambah koin.
        if (T.Day > P.LastDaily) { R.DailyFirst = 1; P.LastDaily = T.Day; P.DailyBest = 0; ++P.Dailies; R.Coins += kDailyCoins; R.Xp += kDailyXp; }
        if (R.GoalMet && T.Day == P.LastDaily && T.Day > P.LastGoal) { R.GoalFirst = 1; P.LastGoal = T.Day; R.Coins += kGoalCoins; }
        if (T.Day == P.LastDaily) { P.DailyBest = std::max(P.DailyBest, Score); }
    }

    P.Xp = std::min(kMaxXp, P.Xp + R.Xp);
    R.LevelAfter = LevelForXp(P.Xp);
    R.Coins += kLevelCoins * (R.LevelAfter - R.LevelBefore);
    P.Coins = std::min(kMaxCoins, P.Coins + R.Coins);
    ++P.Trips;
    if (bArrived && T.Level >= 0 && T.Level < kLevelCount) { P.Levels |= 1 << T.Level; }

    const auto Give = [&](Badge B, bool bEarned) { R.NewBadges |= Award(P, B, bEarned); };
    // Yang ini tidak perlu sampai tujuan. Sisanya hanya untuk rumah yang tiba.
    int Rules = 0;
    for (const int Mask : P.Passed) { Rules |= Mask; }
    Give(Badge::AllRules, Rules == (Bits(kTwistCount) & ~1));
    Give(Badge::FarAway, bEndless && T.Legs >= 5);
    Give(Badge::OneVoice, T.Callouts >= 5);
    Give(Badge::Buffalo, T.Herd >= 1);
    Give(Badge::StormRider, T.Storm >= 30);
    if (!bArrived) { return R; }
    Give(Badge::FirstTrip, true);
    Give(Badge::GrandmaSafe, T.GrandmaFalls == 0);
    Give(Badge::NothingFell, T.ItemFalls <= 1);
    Give(Badge::Spotless, T.Integrity >= 99);
    Give(Badge::Phoenix, T.Collapses >= 3);
    Give(Badge::MudGym, T.Slips >= 3);
    Give(Badge::RiverBath, T.Swept >= 1);
    Give(Badge::FiveStars, !bRace && Stars >= 5);
    Give(Badge::GoldMedal, bRace && Medals >= 3);
    Give(Badge::GuardPerfect, T.Guard != 0 && T.GrandmaFalls == 0 && Items == kItemCount);
    Give(Badge::Together, T.People >= 2);
    Give(Badge::SevenDays, P.Dailies >= 7);
    Give(Badge::AllLevels, P.Levels == Bits(kLevelCount));
    Give(Badge::SteadyHands, T.Level >= static_cast<int>(LevelId::Sungai) && T.Collapses == 0);
    return R;
}
} // namespace PRSim
