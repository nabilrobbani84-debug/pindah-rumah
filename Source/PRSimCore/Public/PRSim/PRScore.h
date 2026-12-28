#pragma once

#include <array>

#include "PRSim/PRInterior.h"

namespace PRSim
{
struct MatchStats
{
    double Time = 0.0;
    double StabilitySum = 0.0; // integral stabilitas saat rumah terangkat
    double CarriedTime = 0.0;
    double ComposureSum = 0.0;
    int CalloutsSynced = 0;
    int Collapses = 0;
    int CheckpointResets = 0;
    int HerdMoved = 0; // kerbau yang bangun dan memberi jalan
    double StormTime = 0.0; // s membawa rumah di tengah badai petir
    std::array<int, kMaxPlayers> Slips{}, Swept{}; // per slot pemain
};

enum class MatchMode : unsigned char { Story, TimeAttack, Count }; // Balap Waktu: tanpa kejadian acak, yang dinilai waktu
enum class Medal : unsigned char { None, Bronze, Silver, Gold };

// Hasil Balap Waktu. Barang jatuh, nenek jatuh, dan rumah rusak menambah detik, jadi menerobos tidak selalu lebih cepat.
struct RaceCard
{
    double Items = 0.0, Grandma = 0.0, House = 0.0; // detik hukuman
    double Total = 0.0;                             // waktu ditambah semua hukuman
    Medal Won = Medal::None;
};

struct ScoreCard
{
    int Time = 0, House = 0, Furniture = 0, Grandma = 0, Teamwork = 0;
    int Total = 0;
    int Stars = 0; // 1..5, selalu minimal 1 bila tujuan tercapai
    bool bNextUnlocked = false;
};

PRSIMCORE_API ScoreCard ComputeScore(const MatchStats& S, double Integrity, const HouseInteriorSystem& Interior, double ParTime);
// Targets: batas detik untuk emas, perak, dan perunggu.
PRSIMCORE_API RaceCard ComputeRace(const MatchStats& S, double Integrity, const HouseInteriorSystem& Interior, const double (&Targets)[3]);
} // namespace PRSim
