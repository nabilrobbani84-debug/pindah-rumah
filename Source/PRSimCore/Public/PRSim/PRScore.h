#pragma once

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
};

struct ScoreCard
{
    int Time = 0, House = 0, Furniture = 0, Grandma = 0, Teamwork = 0;
    int Total = 0;
    int Stars = 0; // 1..5, selalu minimal 1 bila tujuan tercapai
    bool bNextUnlocked = false;
};

PRSIMCORE_API ScoreCard ComputeScore(const MatchStats& S, double Integrity, const HouseInteriorSystem& Interior, double ParTime);
} // namespace PRSim
