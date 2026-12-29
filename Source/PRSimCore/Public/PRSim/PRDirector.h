// EventDirector: memilih kejadian berdasarkan bagian level, tensi, dan kondisi tim. Selalu ada peringatan dulu.
#pragma once

#include "PRSim/PRLevel.h"
#include "PRSim/PRRandom.h"

namespace PRSim
{
enum class EventType : unsigned char { None, Chicken, Ducks, Boulder, BridgeSway, PostSnag, RoadBlock, Gust, Coconut, Count };
constexpr int kEventCount = static_cast<int>(EventType::Count);

struct ActiveEvent
{
    EventType Type = EventType::None;
    double Telegraph = 0.0; // sisa waktu peringatan
    double Remaining = 0.0; // sisa durasi setelah peringatan
    double Side = 1.0;
    bool bStarted = false;
};

struct DirectorContext
{
    Section Where = Section::Start;
    double Stability = 1.0;
    int PlayersDown = 0;
    int ItemsFallen = 0;
    bool bMoving = false;
    bool bRecovering = false; // rumah rusak, istirahat, atau baru kembali ke checkpoint
    double Difficulty = 0.5;  // 0..1
    double Pace = 1.0;        // pengali laju datangnya kejadian
};

class PRSIMCORE_API EventDirector
{
public:
    static constexpr double kMinTelegraph = 2.5;

    explicit EventDirector(std::uint64_t Seed = 1) : Rng(Seed) {}
    // Mengembalikan true tepat pada saat kejadian mulai berlaku.
    bool Step(double Dt, const DirectorContext& C);
    const ActiveEvent& Current() const { return Active; }
    double Tension() const { return TensionValue; }
    int Count(EventType T) const { return Counts[static_cast<int>(T)]; }
    static bool AllowedIn(EventType T, Section S);
    static const char* WarningKey(EventType T);

private:
    Random Rng;
    ActiveEvent Active;
    double Cooldown = 8.0;
    double TensionValue = 0.0;
    EventType Last = EventType::None;
    int Counts[kEventCount] = {};
};
} // namespace PRSim
