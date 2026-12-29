// Bot rekan tim. Bila ada pengangkat manusia, bot mengikuti kemauannya; tanpa itu bot menentukan jalan sendiri.
// Dipakai juga sebagai pengganti pemain yang terputus dan penguji playthrough otomatis.
#pragma once

#include "PRSim/PRMatch.h"

namespace PRSim
{
struct BotCommand
{
    PlayerInput Input;
    int Grab = -1;
    bool bRelease = false; // lepas untuk pindah ke pegangan yang lebih seimbang
    bool bCallout = false;
};

class PRSIMCORE_API Bot
{
public:
    // Skill 0..1: makin rendah makin lambat bereaksi dan makin tidak kompak.
    explicit Bot(int InId = 0, double InSkill = 0.8, std::uint64_t Seed = 1) : Id(InId), Skill(InSkill), Rng(Seed * 977 + InId) {}
    // Humans: bit per slot yang dipegang pemain sungguhan. Pengangkat di antara mereka menjadi pemimpin.
    BotCommand Think(double Dt, const MatchSim& M, std::uint32_t Humans = 0);

    // Keinginan bersama para pengangkat manusia.
    struct Lead
    {
        int Present = 0; // pengangkat manusia dalam tim
        int Holding = 0; // yang sedang memegang rumah
        int Down = 0;    // yang sedang terjatuh
        PlayerInput Want; // rata-rata yang memegang
    };
    static Lead ReadLead(const MatchSim& M, std::uint32_t Humans);
    // Pegangan (bit) bagi Carriers orang yang membagi beban paling rata, dengan pegangan di Fixed sudah terisi.
    static std::uint32_t BestFormation(const MatchSim& M, std::uint32_t Fixed, int Carriers);
    // Bagian beban terbesar yang ditanggung satu orang pada formasi itu saat rumah rata. Besar sekali bila tidak seimbang.
    static double WorstShare(const HouseCarryingSystem& H, std::uint32_t Grips);
    // Pegangan terisi yang membuat rumah berat sebelah dan sebaiknya pindah, atau -1.
    static int Misplaced(const MatchSim& M, int Carriers);

private:
    BotCommand ThinkCarrier(const MatchSim& M, const Lead& L, std::uint32_t Humans);
    BotCommand Follow(const MatchSim& M, const Lead& L, std::uint32_t Humans);
    BotCommand ThinkFree(const MatchSim& M, const Lead& L, std::uint32_t Humans) const;
    BotCommand ThinkGuard(const MatchSim& M);

    int Id;
    double Skill;
    Random Rng;
    Vec3 Noise;
    double NextThink = 0.0;
    double WaitTime = 0.0;
    double LostTime = 0.0; // sudah lama tidak berhasil memegang rumah
    bool bSettled = false; // sesudah lama tersesat, pegangan yang didapat tidak dilepas lagi demi formasi yang lebih baik
    double HoldTime = 0.0; // menahan rumah sampai pemimpin yang terjatuh kembali
    bool bResting = false;
    bool bCalming = false; // melambat sampai olengan reda
    BotCommand Last;
};
} // namespace PRSim
