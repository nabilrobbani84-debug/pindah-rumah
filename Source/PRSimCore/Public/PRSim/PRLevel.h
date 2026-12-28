// Level sebagai data: jalur, urutan bagian, dan rintangannya. Satu sumber kebenaran untuk fisika server, bot, dan gambar.
#pragma once

#include <vector>

#include "PRSim/PRTerrain.h"

namespace PRSim
{
enum class LevelId : unsigned char { Kampung, Count };
constexpr int kLevelCount = static_cast<int>(LevelId::Count);

// Jenis bagian menentukan bentuk medan dan kejadian yang boleh muncul. Urutannya di tiap level ada di LevelDef.
enum class Section : unsigned char { Start, RiceField, Mud, Bridge, River, Village, Goal, Count };
constexpr int kSectionCount = static_cast<int>(Section::Count);
constexpr int kMaxStages = 8;

struct Stage { double From; Section Kind; };
struct Bend { double From, To, Shift; }; // antara From dan To, jalur bergeser Shift meter ke samping
struct Prop { double X, Offset, Radius, Height; ObstacleKind Kind; }; // Offset diukur dari jalur

struct LevelDef
{
    const char* NameKey;
    double GoalX;
    double Length;
    double ParTime; // detik; lebih cepat dari ini berarti nilai waktu penuh
    std::vector<Stage> Stages; // yang pertama selalu mulai dari 0, yang terakhir selalu Goal
    std::vector<Bend> Bends;
    std::vector<Prop> Props;
};
PRSIMCORE_API const LevelDef& GetLevelDef(LevelId Id);

class PRSIMCORE_API LevelMap final : public ITerrain
{
public:
    static constexpr double kBridgeHalfWidth = 3.4;

    explicit LevelMap(LevelId InId = LevelId::Kampung);

    virtual TerrainSample Sample(double X, double Y) const override;

    LevelId Id() const { return LevelKey; }
    const LevelDef& Def() const { return *Data; }
    double PathY(double X) const;
    double PathYaw(double X) const { return std::atan2(PathY(X + 0.5) - PathY(X - 0.5), 1.0); }
    int NumStages() const { return static_cast<int>(Data->Stages.size()); }
    int StageAt(double X) const;
    double StageFrom(int Index) const; // Index == NumStages() memberi ujung level
    Section StageKind(int Index) const { return Data->Stages[static_cast<size_t>(Index)].Kind; }
    Section SectionAt(double X) const { return StageKind(StageAt(X)); }
    double SectionStart(Section S) const; // awal bagian pertama dari jenis ini; Length bila tidak ada
    double GoalX() const { return Data->GoalX; }
    double Length() const { return Data->Length; }
    Vec3 GoalPosition() const { return {GoalX(), PathY(GoalX()), 0.0}; }
    static double WaterLevel() { return -0.05; }
    static const char* SectionKey(Section S);

    void SetWetness(double W) { Wetness = Clamp(W, 0.0, 1.0); }
    double GetWetness() const { return Wetness; }
    void SetBridgeRoll(double Radians) { BridgeRoll = Radians; }
    double GetBridgeRoll() const { return BridgeRoll; }
    const std::vector<Obstacle>& GetObstacles() const { return Obstacles; }
    std::vector<Obstacle>& GetObstaclesMutable() { return Obstacles; }

private:
    const LevelDef* Data;
    LevelId LevelKey;
    std::vector<Obstacle> Obstacles;
    double Wetness = 0.0;
    double BridgeRoll = 0.0;
};
} // namespace PRSim
