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
    int Legs = 0;           // etape Tanpa Akhir yang selesai
    double Meters = 0.0;    // jarak yang sudah ditempuh di Tanpa Akhir
    std::array<int, kMaxPlayers> Slips{}, Swept{}; // per slot pemain
};

// Balap Waktu: tanpa kejadian acak, yang dinilai waktu. Tantangan: satu aturan khusus dari PRRules.h. Tanpa Akhir: etape demi etape sampai rumah roboh.
enum class MatchMode : unsigned char { Story, TimeAttack, Challenge, Endless, Count };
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
    int Stars = 0; // 1..5, selalu minimal 1 bila tujuan tercapai; 0 berarti gagal atau tidak dinilai
    bool bNextUnlocked = false;
};

PRSIMCORE_API ScoreCard ComputeScore(const MatchStats& S, double Integrity, const HouseInteriorSystem& Interior, double ParTime);
// Targets: batas detik untuk emas, perak, dan perunggu.
PRSIMCORE_API RaceCard ComputeRace(const MatchStats& S, double Integrity, const HouseInteriorSystem& Interior, const double (&Targets)[3]);
} // namespace PRSim
