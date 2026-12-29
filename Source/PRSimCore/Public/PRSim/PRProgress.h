// Kemajuan satu pemain: XP, tingkat, koin, isi lemari, pencapaian, dan tantangan harian.
// Semuanya hanya penampilan dan penanda. Tidak ada yang mengubah tenaga, laju, atau skor, dan tidak ada harga dalam uang.
#pragma once

#include "PRSim/PRRoute.h"
#include "PRSim/PRSession.h"

namespace PRSim
{
constexpr int kWearKinds = 3, kWearPerKind = 6, kWearCount = kWearKinds * kWearPerKind;
constexpr int kMaxCoins = 999999, kMaxXp = 7999999;
constexpr int kPassStars = 2;      // bintang yang meluluskan satu aturan Mode Tantangan
constexpr int kPaidMeters = 2000;  // jarak Tanpa Akhir yang dibayar dalam satu perjalanan

enum class WearKind : unsigned char { Sarong, Hat, Roof };

enum class DailyGoal : unsigned char { Stars, GrandmaSafe, ItemsKept, Callouts, Fast, Intact, Count };

enum class Badge : unsigned char
{
    FirstTrip, GrandmaSafe, NothingFell, Spotless, Phoenix, OneVoice, MudGym, RiverBath,
    FiveStars, GoldMedal, GuardPerfect, Together, Buffalo, SevenDays, AllLevels, WellDressed,
    StormRider, SteadyHands, AllRules, FarAway, Count
};
constexpr int kBadgeCount = static_cast<int>(Badge::Count);

// Tantangan satu tanggal. Hari adalah nomor hari kalender sejak 1970, jadi tanggal yang sama memberi rintangan yang sama.
struct DailyChallenge
{
    int Day = 0;
    LevelId Level = LevelId::Kampung;
    int Tier = 2;
    int Seed = 1;
    DailyGoal Goal = DailyGoal::Stars;
    int Target = 0; // bintang, barang, aba-aba, detik, atau persen, menurut Goal
};
PRSIMCORE_API DailyChallenge GetDaily(int Day);
PRSIMCORE_API Twist RuleOfDay(int Day); // aturan Mode Tantangan yang dibayar lebih pada tanggal itu
PRSIMCORE_API int RouteOfDay(int Day);  // kode jalur Tanpa Akhir pada tanggal itu

// Fakta satu perjalanan menurut satu pemain. Semua anggota int supaya bisa dikirim apa adanya oleh host.
struct TripReport
{
    int Mode = 0, Level = 0, Tier = 1, Day = 0; // Day lebih dari 0: tantangan harian tanggal itu, atau tanggal aturan hari ini
    int Stars = 0, Medal = 0, Score = 0, Seconds = 0;
    int ItemsUp = 0, ItemFalls = 0, GrandmaFalls = 0, Collapses = 0, Callouts = 0, Integrity = 0, Herd = 0;
    int Guard = 0, Slips = 0, Swept = 0, People = 1, Storm = 0; // Storm: detik membawa rumah di tengah badai petir
    int Rule = 0;             // aturan Mode Tantangan
    int Legs = 0, Meters = 0; // etape yang selesai dan jarak di Tanpa Akhir
};
PRSIMCORE_API TripReport MakeReport(const MatchSim& Match, int Slot, int Tier, int People, int Day = 0);
PRSIMCORE_API bool MeetsGoal(const DailyChallenge& Daily, const TripReport& Trip);
PRSIMCORE_API bool PassesRule(const TripReport& Trip); // sampai tujuan dengan bintang yang cukup di bawah satu aturan

// Yang disimpan perangkat pemain. Isinya bisa rusak atau diubah orang, jadi Repair dipanggil setiap kali dibaca.
struct PRSIMCORE_API Progress
{
    int Xp = 0, Coins = 0, Trips = 0;
    int Badges = 0, Owned = 0, Levels = 0; // bit per pencapaian, barang lemari, dan level yang pernah diselesaikan
    int Dailies = 0, LastDaily = 0, LastGoal = 0, DailyBest = 0;
    int Passed[kLevelCount] = {};                  // per level, bit per aturan yang sudah lulus
    int LastRule = 0, BestMeters = 0, BestLegs = 0; // tanggal bonus aturan terakhir, lalu rekor Tanpa Akhir

    void Repair(int Today);
    bool Has(Badge B) const { return ((Badges >> static_cast<int>(B)) & 1) != 0; }
    bool Owns(int Wear) const; // Wear = jenis * kWearPerKind + urutan; urutan 0 adalah bawaan dan selalu dimiliki
    bool Buy(int Wear);
};

struct Reward
{
    int Xp = 0, Coins = 0, LevelBefore = 1, LevelAfter = 1;
    int NewBadges = 0;
    int DailyFirst = 0, GoalMet = 0, GoalFirst = 0; // penyelesaian pertama hari itu, sasaran tercapai, dan sasaran pertama kali dibayar
    int RulePassed = 0, RuleFirst = 0, RuleToday = 0; // aturan lulus, lulus pertama kali di level itu, dan bonus aturan hari ini
    int NewBest = 0;                                  // rekor jarak baru di Tanpa Akhir
};
// Catat satu perjalanan. Yang tidak sampai tujuan hanya membayar sedikit XP. Today menolak tanggal tantangan yang bukan hari ini, kemarin, atau besok.
PRSIMCORE_API Reward Collect(Progress& P, const TripReport& Trip, int Today);

PRSIMCORE_API int XpForLevel(int Level); // jumlah XP untuk mencapai tingkat ini
PRSIMCORE_API int LevelForXp(int Xp);
PRSIMCORE_API int UnlockLevel(int Character); // tingkat yang membuka tokoh ini; 1 berarti terbuka sejak awal
PRSIMCORE_API int WearPrice(int Wear);        // 0 untuk bawaan, -1 bila tidak ada
} // namespace PRSim
