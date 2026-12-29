// Level sebagai data: jalur, urutan bagian, dan rintangannya. Satu sumber kebenaran untuk fisika server, bot, dan gambar.
#pragma once

#include <memory>
#include <vector>

#include "PRSim/PRTerrain.h"
#include "PRSim/PRWeather.h"

namespace PRSim
{
enum class LevelId : unsigned char { Kampung, Lumpur, Sungai, Gunung, Pesisir, Count };
constexpr int kLevelCount = static_cast<int>(LevelId::Count);

// Jenis bagian menentukan bentuk medan dan kejadian yang boleh muncul. Urutannya di tiap level ada di LevelDef.
enum class Section : unsigned char
{
    Start, RiceField, Mud, Bridge, River, Village, Goal, Wallow, Slope, Roots, Pasture,
    Grove, Narrow, Raft, Climb, Terrace, Ridge, Descent, Beach, Tide, Cape, Dunes, Count
};
constexpr int kSectionCount = static_cast<int>(Section::Count);
constexpr int kMaxStages = 8;
constexpr int kMaxHerd = 3;

struct Stage { double From; Section Kind; };
struct Bend { double From, To, Shift; }; // antara From dan To, jalur bergeser Shift meter ke samping
struct Prop { double X, Offset, Radius, Height; ObstacleKind Kind; }; // Offset diukur dari jalur
struct Puddle { double X, Offset, HalfX, HalfY; }; // kubangan lonjong di badan jalan
struct Rise { double From, To, Height; }; // tanjakan, atau turunan bila Height negatif
struct Beast { double X, Offset, Aside; }; // kerbau rebah di Offset dan menyingkir ke Aside bila diteriaki

struct LevelDef
{
    const char* NameKey;
    double GoalX;
    double Length;
    double ParTime; // detik; lebih cepat dari ini berarti nilai waktu penuh
    double Medals[3]; // Balap Waktu: batas detik untuk emas, perak, dan perunggu
    std::vector<Stage> Stages; // yang pertama selalu mulai dari 0, yang terakhir selalu Goal
    std::vector<Bend> Bends;
    std::vector<Prop> Props;
    Climate Sky;
    double BaseWetness = 0.0; // tanah tidak pernah lebih kering dari ini
    std::vector<Puddle> Puddles;
    std::vector<double> Roots; // akar melintang jalan
    std::vector<Beast> Herd;
    std::vector<Rise> Rises;
    std::vector<double> Steps; // tepi undakan, naik kStepHeight ke depan
    double Current = 1.0;      // pengali arus sungai
    double Chasm = 1.3;        // m, dalamnya air atau jurang di samping jembatan
};
PRSIMCORE_API const LevelDef& GetLevelDef(LevelId Id);
PRSIMCORE_API double PathCenter(const LevelDef& Def, double X); // tengah jalan di X

class PRSIMCORE_API LevelMap final : public ITerrain
{
public:
    static constexpr double kBridgeHalfWidth = 3.4, kNarrowHalfWidth = 2.95, kRaftHalfWidth = 3.2, kRidgeHalfWidth = 3.5;
    static constexpr double kStepHeight = 0.24, kPontoon = 6.0, kWavePeriod = 11.0;

    explicit LevelMap(LevelId InId = LevelId::Kampung);
    LevelMap(int InRoute, int InLeg); // satu etape Tanpa Akhir, dirakit di PRRoute

    virtual TerrainSample Sample(double X, double Y) const override;

    LevelId Id() const { return LevelKey; } // untuk etape: level yang alamnya dipakai
    int Route() const { return RouteCode; } // kode jalur, atau -1 untuk level tetap
    int Leg() const { return LegIndex; }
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
    Vec3 GoalPosition() const { return {GoalX(), PathY(GoalX()), Elevation(GoalX())}; }
    double Elevation(double X) const; // tinggi jalan karena tanjakan dan undakan, tanpa gelombang tanahnya
    double Grade(double X) const { return (Elevation(X + 0.25) - Elevation(X - 0.25)) * 2.0; }
    // Titian yang tepinya jurang atau air dalam: setengah lebarnya, atau 0 di jalan biasa. Mid ikut bergeser bersama rakit.
    double DeckHalf(double X) const;
    double DeckMid(double X) const;
    bool HasFooting(const Vec3& At) const; // pijakan pemegang rumah: bukan air dalam atau bibir titian
    double WindAt(double X) const; // N, angin khas bagian ini, di luar cuaca
    static double WaterLevel() { return -0.05; }
    static const char* SectionKey(Section S);

    void SetWetness(double W) { Wetness = Clamp(W, 0.0, 1.0); }
    double GetWetness() const { return Wetness; }
    void SetBridgeRoll(double Radians) { BridgeRoll = Radians; }
    double GetBridgeRoll() const { return BridgeRoll; }
    // Rakit dan ombak bergerak menurut jam pertandingan, jadi server dan tampilan melihat hal yang sama.
    void SetClock(double Seconds) { Clock = Seconds; }
    double Wash() const; // 0 surut, 1 ombak pasang sampai ke jalan
    // Akar terdekat dari X dalam jarak Reach, atau -1.
    int RootNear(double X, double Reach) const;
    // Kerbau tersimpan di belakang rintangan tetap. Away 0 rebah di jalan, 1 sudah menyingkir.
    int NumHerd() const { return static_cast<int>(Data->Herd.size()); }
    int HerdIndex(int Obstacle) const { const int I = Obstacle - static_cast<int>(Data->Props.size()); return I >= 0 && I < NumHerd() ? I : -1; }
    const Obstacle& HerdAt(int Index) const { return Obstacles[Data->Props.size() + static_cast<size_t>(Index)]; }
    double GetHerdAway(int Index) const { return HerdAway[Index]; }
    void SetHerdAway(int Index, double Away);
    const std::vector<Obstacle>& GetObstacles() const { return Obstacles; }
    std::vector<Obstacle>& GetObstaclesMutable() { return Obstacles; }

private:
    void Build();

    std::shared_ptr<const LevelDef> Data;
    LevelId LevelKey;
    int RouteCode = -1;
    int LegIndex = 0;
    std::vector<Obstacle> Obstacles;
    double Wetness = 0.0;
    double BridgeRoll = 0.0;
    double Clock = 0.0;
    double HerdAway[kMaxHerd] = {};
};
} // namespace PRSim
