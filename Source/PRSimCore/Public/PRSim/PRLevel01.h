// LEVEL 01 - KAMPUNG HALAMAN. Satu sumber kebenaran untuk fisika server, bot, dan graybox Unreal.
#pragma once

#include <vector>

#include "PRSim/PRTerrain.h"

namespace PRSim
{
enum class Section : unsigned char { Start, RiceField, Mud, Bridge, River, Village, Goal, Count };
constexpr int kSectionCount = static_cast<int>(Section::Count);

class PRSIMCORE_API Level01 final : public ITerrain
{
public:
    static constexpr double kLength = 215.0;
    static constexpr double kGoalX = 206.0;
    static constexpr double kBridgeHalfWidth = 3.4;

    Level01();

    virtual TerrainSample Sample(double X, double Y) const override;

    static double PathY(double X);
    static double PathYaw(double X);
    static Section SectionAt(double X);
    static double SectionStart(Section S);
    static const char* SectionKey(Section S);
    static Vec3 GoalPosition() { return {kGoalX, PathY(kGoalX), 0.0}; }
    static double WaterLevel() { return -0.05; }

    void SetWetness(double W) { Wetness = Clamp(W, 0.0, 1.0); }
    double GetWetness() const { return Wetness; }
    void SetBridgeRoll(double Radians) { BridgeRoll = Radians; }
    const std::vector<Obstacle>& GetObstacles() const { return Obstacles; }
    std::vector<Obstacle>& GetObstaclesMutable() { return Obstacles; }

private:
    std::vector<Obstacle> Obstacles;
    double Wetness = 0.0;
    double BridgeRoll = 0.0;
};
} // namespace PRSim
