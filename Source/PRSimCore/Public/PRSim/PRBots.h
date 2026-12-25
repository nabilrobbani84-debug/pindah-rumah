// Bot pengganti pemain yang terputus, sekaligus penguji playthrough otomatis.
#pragma once

#include "PRSim/PRMatch.h"

namespace PRSim
{
struct BotCommand
{
    PlayerInput Input;
    int Grab = -1;
    bool bCallout = false;
};

class PRSIMCORE_API Bot
{
public:
    // Skill 0..1: makin rendah makin lambat bereaksi dan makin tidak kompak.
    explicit Bot(int InId = 0, double InSkill = 0.8, std::uint64_t Seed = 1) : Id(InId), Skill(InSkill), Rng(Seed * 977 + InId) {}
    BotCommand Think(double Dt, const MatchSim& M);

private:
    BotCommand ThinkCarrier(const MatchSim& M);
    BotCommand ThinkFree(const MatchSim& M) const;
    BotCommand ThinkGuard(const MatchSim& M);

    int Id;
    double Skill;
    Random Rng;
    Vec3 Noise;
    double NextThink = 0.0;
    double WaitTime = 0.0;
    bool bResting = false;
    BotCommand Last;
};
} // namespace PRSim
