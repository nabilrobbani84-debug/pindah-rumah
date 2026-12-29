// MatchSim: satu pertandingan utuh di sisi server. Merangkai rumah, interior, level, director, dan skor.
#pragma once

#include <array>
#include <vector>

#include "PRSim/PRDirector.h"
#include "PRSim/PRHouseCarrying.h"
#include "PRSim/PRInterior.h"
#include "PRSim/PRLevel.h"
#include "PRSim/PRRoute.h"
#include "PRSim/PRRules.h"
#include "PRSim/PRScore.h"
#include "PRSim/PRWeather.h"

namespace PRSim
{
enum class PlayerRole : unsigned char { Carrier, Guard };
enum class PlayerMode : unsigned char { Free, Carrying, Inside, Down };
enum class MatchPhase : unsigned char { Preparing, Carrying, Broken, Finished, Rest }; // Rest: jeda antaretape di Tanpa Akhir
enum class CueType : unsigned char
{
    PhaseChanged, SectionReached, EventWarning, EventStarted, EventEnded, HouseImpact, PlayerSlipped, PlayerSwept,
    CalloutStarted, CalloutSuccess, CalloutFailed, CheckpointReset, SnagReleased, Interior,
    PostCaught, BuffaloUp, HouseCollapsed,
    WeatherComing, WeatherTurned, HazardAimed, HazardLanded, BoulderHit, PlayerStruck,
    LegDone, LegBegan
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

// Bahaya yang jatuh dari atas. Tempatnya ditandai lebih dulu, jadi selalu bisa dihindari atau ditahan.
enum class HazardKind : unsigned char { Lightning, Coconut };
struct Hazard
{
    HazardKind Kind = HazardKind::Lightning;
    Vec3 Pos;
    double Left = 0.0; // s sampai jatuh; 0 berarti tidak ada
    bool IsActive() const { return Left > 0.0; }
};

enum class StruckBy : unsigned char { Lightning, Coconut, Boulder };

struct MatchConfig
{
    std::uint64_t Seed = 1;
    LevelId Level = LevelId::Kampung;
    MatchMode Mode = MatchMode::Story;
    Twist Rule = Twist::None; // hanya berlaku di Mode Tantangan
    int Route = 0, Leg = 0;   // Tanpa Akhir: kode jalur dan etape pertama. Level, Seed, Sky, dan Difficulty lalu tidak dipakai
    double Difficulty = 0.5;
    int Sky = -1; // cuaca pilihan pemain untuk Cerita, atau -1 bila mengikuti alam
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
    static constexpr double kRest = 5.0;       // s jeda antaretape
    static constexpr double kFinishLine = 1.0; // m sebelum titik tujuan; di Tanpa Akhir rumah cukup melewatinya
    static constexpr double kLastStand = 3.0;  // s rumah yang roboh terlihat sebelum perjalanan dinyatakan gagal
    static constexpr double kBoltRadius = 4.5, kBoltWarning = 3.2, kCoconutRadius = 1.6, kCoconutWarning = 2.2;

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
    Twist GetRule() const { return Config.Rule; }
    bool HasFailed() const { return bFailed; } // rumah roboh dan tidak boleh dibangun lagi
    MatchPhase GetPhase() const { return Phase; }
    int GetStage() const { return CurrentStage; } // urutan bagian di level ini
    Section GetSection() const { return Level.StageKind(CurrentStage); }
    unsigned GetTick() const { return Tick; }
    double GetCalloutTime() const { return CalloutWindow; }
    double GetRepair() const { return RepairProgress; }
    double GetRest() const { return RestLeft; } // s jeda antaretape yang tersisa
    bool IsBoosted() const { return BoostTime > 0.0; }
    Weather GetWeather() const { return Skies.Now(); }
    Weather GetForecast() const { return Skies.Coming(); } // sama dengan GetWeather() bila tidak ada perubahan
    double GetWind() const; // N dari samping, dari cuaca dan bagian jalannya
    const Hazard& GetHazard() const { return Falling; }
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
    void StepWeather(double Dt);
    void StepHazard(double Dt);
    void StepBoulder(double Dt);
    void Aim(HazardKind Kind, double Warning, double Ahead, double Spread);
    void StepObjective(double Dt);
    void KnockDown(MatchPlayer& P, double Seconds, CueType Why, StruckBy By = StruckBy::Lightning);
    void ResetToCheckpoint();
    void Gather(double X); // rumah dan semua pengangkat ke X, siap berangkat lagi
    void FinishLeg();
    void BeginLeg(int Leg);
    void Topple();
    void RefreshMass();
    void Push(CueType T, int A = 0, int B = 0, double V = 0.0, const Vec3& P = Vec3()) { Cues.push_back({T, A, B, V, P}); }

    MatchConfig Config;
    LevelMap Level;
    HouseCarryingSystem House;
    HouseInteriorSystem Interior;
    EventDirector Director;
    WeatherSystem Skies;
    Random Luck; // tempat petir dan kelapa jatuh
    Hazard Falling;
    double NextHazard = 7.0;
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
    double SwayPhase = 0.0;
    double SwayAmp = 0.0;
    double RepairProgress = 0.0;
    double StuckTime = 0.0;
    double NoProgressTime = 0.0;
    Vec3 ProgressAnchor;
    double PlacedTime = 0.0;
    double Grace = 0.0;
    double LastStand = 0.0;
    double RestLeft = 0.0;
    double MetersBefore = 0.0; // jarak etape-etape yang sudah selesai
    double Drain = 1.0;        // pengali lelah dari etape
    bool bFailed = false;
    int RoadBlockIndex = -1;
    int LastSnag = -1;
    double RootTime = 0.0; // sisa waktu tersangkut akar sebelum lepas sendiri
    std::array<unsigned, kPostCount> RootsPassed{}; // bit per akar yang sudah pernah menahan tiang ini
    std::array<double, kMaxHerd> HerdNudge{}; // detik rumah menempel pada kerbau yang masih rebah
    std::array<bool, kMaxHerd> HerdUp{};
};
} // namespace PRSim
