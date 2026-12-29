// Jalur Mode Tanpa Akhir. Tiap etape dirakit dari kode jalur dan nomornya, jadi kode yang sama selalu memberi
// jalan, rintangan, cuaca, dan kejadian yang sama di semua perangkat.
#pragma once

#include <memory>

#include "PRSim/PRLevel.h"

namespace PRSim
{
constexpr int kRoutes = 10000; // kode jalur: 0 sampai 9999
constexpr int kMaxLeg = 127;   // etape terakhir yang berbeda; sesudahnya etape ini berulang

PRSIMCORE_API LevelId LegTheme(int Route, int Leg);   // alamnya mengikuti salah satu level; tidak pernah sama dua kali berturut-turut
PRSIMCORE_API LevelDef MakeLeg(int Route, int Leg);
PRSIMCORE_API std::uint64_t LegSeed(int Route, int Leg); // untuk kejadian, cuaca, dan bahaya di etape itu

// Seberapa berat satu etape. Etape pertama lebih ringan dari level Cerita, lalu terus bertambah tanpa batas.
struct LegStrain
{
    double Difficulty = 0.3; // 0..1, seperti tantangan di mode lain
    double Topple = 1.0;     // pengali laju roboh
    double Damage = 1.0;     // pengali kerusakan
    double Drain = 1.0;      // pengali lelah
    double Wear = 0.0;       // poin per detik: kayu yang terus dibawa makin lapuk, jadi berlama-lama juga ada harganya
    double Repair = 0.0;     // poin perbaikan paling banyak saat beristirahat sesudah etape ini
};
PRSIMCORE_API LegStrain GetStrain(int Leg);

// Data level tetap (Route di bawah 0) atau etape yang dirakit.
PRSIMCORE_API std::shared_ptr<const LevelDef> FindDef(LevelId Id, int Route, int Leg);
} // namespace PRSim
