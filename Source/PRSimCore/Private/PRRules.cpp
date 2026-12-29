#include "PRSim/PRRules.h"

namespace PRSim
{
namespace
{
const TwistDef kTwists[kTwistCount] = {
    //                                         berat rusak lantai kejadian lelah pulih
    {nullptr, nullptr,                         1.00, 1.0,  1.0,   1.0,     1.0,  1.0},
    {"Rule.Rain", "Rule.RainNote",             1.00, 1.0,  1.0,   1.0,     1.0,  1.0},
    {"Rule.NoBrace", "Rule.NoBraceNote",       1.00, 1.0,  1.0,   1.0,     1.0,  1.0},
    {"Rule.Hungry", "Rule.HungryNote",         1.00, 1.0,  1.0,   1.0,     1.8,  0.8},
    {"Rule.Heavy", "Rule.HeavyNote",           1.35, 1.0,  1.0,   1.0,     1.0,  1.0},
    {"Rule.Fragile", "Rule.FragileNote",       1.00, 2.0,  1.0,   1.0,     1.0,  1.0},
    {"Rule.Slippery", "Rule.SlipperyNote",     1.00, 1.0,  0.5,   1.0,     1.0,  1.0},
    {"Rule.Busy", "Rule.BusyNote",             1.00, 1.0,  1.0,   4.0,     1.0,  1.0},
    {"Rule.OneChance", "Rule.OneChanceNote",   1.00, 1.0,  1.0,   1.0,     1.0,  1.0},
};
}

const TwistDef& GetTwistDef(Twist T) { return kTwists[static_cast<int>(T) % kTwistCount]; }
} // namespace PRSim
