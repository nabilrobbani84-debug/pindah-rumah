#include "PRSim/PRDirector.h"

namespace PRSim
{
namespace
{
struct EventDef { const char* Key; double Telegraph; double Duration; double Weight; unsigned Sections; };
constexpr unsigned Bit(Section S) { return 1u << static_cast<unsigned>(S); }
const EventDef kEvents[kEventCount] = {
    {"Event.None", 0, 0, 0, 0},
    {"Event.Chicken", 3.0, 6.0, 1.0, Bit(Section::RiceField) | Bit(Section::Village) | Bit(Section::Wallow) | Bit(Section::Grove) | Bit(Section::Terrace)},
    {"Event.Ducks", 3.0, 8.0, 0.8, Bit(Section::RiceField) | Bit(Section::Terrace) | Bit(Section::River) | Bit(Section::Wallow)},
    {"Event.Boulder", 4.0, 9.0, 2.0, Bit(Section::Climb) | Bit(Section::Descent)},
    {"Event.BridgeSway", 3.0, 9.0, 2.0, Bit(Section::Bridge) | Bit(Section::Narrow)},
    {"Event.PostSnag", 2.5, 25.0, 1.0, Bit(Section::Mud) | Bit(Section::River) | Bit(Section::Wallow)},
    {"Event.RoadBlock", 5.0, 20.0, 0.8, Bit(Section::Village)},
    {"Event.Gust", 3.0, 4.0, 0.7, Bit(Section::RiceField) | Bit(Section::Bridge) | Bit(Section::River) | Bit(Section::Slope) | Bit(Section::Raft) | Bit(Section::Ridge) | Bit(Section::Dunes)},
    {"Event.Coconut", 3.0, 7.0, 1.6, Bit(Section::Beach) | Bit(Section::Dunes)},
};
}

bool EventDirector::AllowedIn(EventType T, Section S) { return (kEvents[static_cast<int>(T)].Sections & Bit(S)) != 0; }
const char* EventDirector::WarningKey(EventType T) { return kEvents[static_cast<int>(T)].Key; }

bool EventDirector::Step(double Dt, const DirectorContext& C)
{
    // Tensi naik cepat saat tim kesulitan dan turun pelan saat aman.
    const double Target = Clamp((1.0 - C.Stability) * 0.6 + 0.2 * C.PlayersDown + 0.12 * C.ItemsFallen, 0.0, 1.0);
    TensionValue += (Target - TensionValue) * (1.0 - std::exp(-Dt / (Target > TensionValue ? 0.8 : 5.0)));

    if (Active.Type != EventType::None)
    {
        if (!Active.bStarted)
        {
            Active.Telegraph -= Dt;
            if (Active.Telegraph > 0.0) { return false; }
            Active.bStarted = true;
            return true;
        }
        Active.Remaining -= Dt;
        if (Active.Remaining <= 0.0)
        {
            Last = Active.Type;
            Active = ActiveEvent();
            Cooldown = Lerp(13.0, 5.0, C.Difficulty) + Rng.Range(0.0, 3.0);
        }
        return false;
    }

    if (C.bRecovering || !C.bMoving) { return false; }
    // Tim yang sedang kewalahan mendapat ruang bernapas.
    Cooldown -= Dt * C.Pace * (TensionValue > 0.5 ? 0.25 : 1.0);
    if (Cooldown > 0.0 || TensionValue > 0.6 || C.PlayersDown > 0) { return false; }

    double Total = 0.0;
    double Weights[kEventCount] = {};
    for (int I = 1; I < kEventCount; ++I)
    {
        const EventType T = static_cast<EventType>(I);
        if (!AllowedIn(T, C.Where) || T == Last) { continue; }
        Weights[I] = kEvents[I].Weight / (1.0 + Counts[I]);
        Total += Weights[I];
    }
    if (Total <= 0.0) { Last = EventType::None; Cooldown = 3.0; return false; }
    double Pick = Rng.Range(0.0, Total);
    for (int I = 1; I < kEventCount; ++I)
    {
        if (Weights[I] <= 0.0) { continue; }
        Pick -= Weights[I];
        if (Pick > 0.0) { continue; }
        Active = {static_cast<EventType>(I), std::max(kMinTelegraph, kEvents[I].Telegraph), kEvents[I].Duration, Rng.Unit() < 0.5 ? -1.0 : 1.0, false};
        ++Counts[I];
        break;
    }
    return false;
}
} // namespace PRSim
