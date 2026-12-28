// MatchSim: satu pertandingan utuh di sisi server. Merangkai rumah, interior, level, director, dan skor.
#pragma once

#include <array>
#include <vector>

#include "PRSim/PRDirector.h"
#include "PRSim/PRHouseCarrying.h"
#include "PRSim/PRInterior.h"
#include "PRSim/PRLevel.h"
#include "PRSim/PRScore.h"

namespace PRSim
{
enum class PlayerRole : unsigned char { Carrier, Guard };
enum class PlayerMode : unsigned char { Free, Carrying, Inside, Down };
enum class MatchPhase : unsigned char { Preparing, Carrying, Broken, Finished };
enum class Weather : unsigned char { Clear, Cloudy, LightRain, HeavyRain };
enum class CueType : unsigned char
{
    PhaseChanged, SectionReached, EventWarning, EventStarted, EventEnded, HouseImpact, PlayerSlipped, PlayerSwept,
    CalloutStarted, CalloutSuccess, CalloutFailed, CheckpointReset, SnagReleased, Interior,
    PostCaught, BuffaloUp, HouseCollapsed
};

// Kejadian sesaat untuk audio, VFX, dan UI. Keadaan yang harus bertahan ada di snapshot, bukan di sini.
struct Cue
{
    CueType Type;
    int A = 0;
    int B = 0;
    double Value = 0.0;
    Vec3 Pos;
};

struct PlayerInput
{
    Vec3 Move; // dunia untuk pengangkat, lokal rumah untuk penjaga
    double Lift = 0.0;
    double Turn = 0.0; // memutar rumah, -1 kiri sampai +1 kanan
    bool bBrace = false;
    bool bInteract = false;
    bool bPush = false;
};

struct MatchPlayer
{
    int Id = -1; // -1 = slot kosong
    PlayerRole Role = PlayerRole::Carrier;
    PlayerMode Mode = PlayerMode::Free;
    PlayerInput Input;
    Vec3 Pos;
    double DownTime = 0.0;
    bool bExternalMove = false; // Unreal: posisi bebas berasal dari CharacterMovement
    bool IsActive() const { return Id >= 0; }
};

struct MatchConfig
{
    std::uint64_t Seed = 1;
    LevelId Level = LevelId::Kampung;
    MatchMode Mode = MatchMode::Story;
    double Difficulty = 0.5;
    double StartX = 6.0; // tes dapat mulai dari bagian tertentu
    bool bEvents = true;
    CarryTuning Carry;
};

class PRSIMCORE_API MatchSim
{
public:
    static constexpr double kGrabReach = 1.7;
    static constexpr double kGoalRadius = 0.9;
    static constexpr double kShooRange = 11.0; // m, jangkauan teriakan ke kerbau

    explicit MatchSim(const MatchConfig& InConfig = MatchConfig());

    // Slot = Id pemain 0..7. Peran penjaga hanya boleh satu.
    bool AddPlayer(int Id, PlayerRole Role);
    void RemovePlayer(int Id);
    void SetInput(int Id, const PlayerInput& Input);
    void SetFreePosition(int Id, const Vec3& Pos); // hanya berlaku dalam mode Free
    void ReleaseFreePosition(int Id); // pemain diganti bot: simulasi kembali menggerakkannya sendiri
    bool RequestGrab(int Id, int Grip);
    void RequestRelease(int Id);
    bool RequestCallout(int Id);

    void Step(double Dt);

    const std::array<MatchPlayer, kMaxPlayers>& GetPlayers() const { return Players; }
    const MatchPlayer* FindPlayer(int Id) const;
    const HouseCarryingSystem& GetHouse() const { return House; }
    const HouseInteriorSystem& GetInterior() const { return Interior; }
    const EventDirector& GetDirector() const { return Director; }
    const LevelMap& GetLevel() const { return Level; }
    const std::vector<Cue>& GetCues() const { return Cues; } // hanya dari Step terakhir
    const MatchStats& GetStats() const { return Stats; }
    const ScoreCard& GetScore() const { return Score; }
    const RaceCard& GetRace() const { return Race; }
    MatchMode GetMode() const { return Config.Mode; }
    MatchPhase GetPhase() const { return Phase; }
    int GetStage() const { return CurrentStage; } // urutan bagian di level ini
    Section GetSection() const { return Level.StageKind(CurrentStage); }
    unsigned GetTick() const { return Tick; }
    double GetCalloutTime() const { return CalloutWindow; }
    double GetRepair() const { return RepairProgress; }
    bool IsBoosted() const { return BoostTime > 0.0; }
    Weather GetWeather() const;
    const Obstacle* GetCart() const; // gerobak penghalang jalan, nullptr bila tidak ada
    int NumPlayers() const;
    double DistanceToGoal() const;

private:
    void SetPhase(MatchPhase P);
    void StepPlayers(double Dt);
    void StepCallout(double Dt);
    void StepWorld(double Dt);
    void StepRoots(double Dt);
    void StepHerd(double Dt);
    void WakeBuffalo(int Index);
    void StepEvents(double Dt);
    void StepObjective(double Dt);
    void KnockDown(MatchPlayer& P, double Seconds, CueType Why);
    void ResetToCheckpoint();
    void Topple();
    void RefreshMass();
    void Push(CueType T, int A = 0, int B = 0, double V = 0.0, const Vec3& P = Vec3()) { Cues.push_back({T, A, B, V, P}); }

    MatchConfig Config;
    LevelMap Level;
    HouseCarryingSystem House;
    HouseInteriorSystem Interior;
    EventDirector Director;
    std::array<MatchPlayer, kMaxPlayers> Players;
    std::vector<Cue> Cues;
    MatchStats Stats;
    ScoreCard Score;
    RaceCard Race;
    MatchPhase Phase = MatchPhase::Preparing;
    int CurrentStage = 0;
    int Checkpoint = 0;
    unsigned Tick = 0;
    double CalloutWindow = 0.0;
    double CalloutCooldown = 0.0;
    double BoostTime = 0.0;
    double RainTime = 0.0;
    bool bHeavyRain = false;
    double SwayPhase = 0.0;
    double SwayAmp = 0.0;
    double RepairProgress = 0.0;
    double StuckTime = 0.0;
    double NoProgressTime = 0.0;
    Vec3 ProgressAnchor;
    double PlacedTime = 0.0;
    double Grace = 0.0;
    int RoadBlockIndex = -1;
    int LastSnag = -1;
    double RootTime = 0.0; // sisa waktu tersangkut akar sebelum lepas sendiri
    std::array<unsigned, kPostCount> RootsPassed{}; // bit per akar yang sudah pernah menahan tiang ini
    std::array<double, kMaxHerd> HerdNudge{}; // detik rumah menempel pada kerbau yang masih rebah
    std::array<bool, kMaxHerd> HerdUp{};
};
} // namespace PRSim
