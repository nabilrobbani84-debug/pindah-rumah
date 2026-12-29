#include "PRSim/PRFace.h"

namespace PRSim
{
namespace
{
constexpr double Face::* kMuscles[] = {&Face::Fear, &Face::Effort, &Face::Joy, &Face::Sad, &Face::Cross, &Face::Pain, &Face::Talk};
bool IsWarned(const Snapshot& S) { return S.Event != EventType::None && !S.bEventStarted; }
}

Reaction ReactPlayer(const Snapshot& S, int Slot)
{
    Reaction R;
    Face& F = R.Look;
    if (Slot < 0 || Slot >= kMaxPlayers) { return R; }
    const NetPlayer& Me = S.Players[Slot];
    const bool bInside = Me.Mode == PlayerMode::Inside;
    const NetGrip* Grip = nullptr;
    for (const NetGrip& G : S.Grips) { if (G.PlayerId == Slot) { Grip = &G; } }

    if (Me.Mode == PlayerMode::Down || (bInside && S.GuardStun > 0.05)) { F.Pain = 1.0; F.Fear = 0.35; return R; }
    if (S.bFailed) { F.Sad = 1.0; R.Act = Gesture::Droop; return R; }
    if (S.Phase == MatchPhase::Finished) { F.Joy = 1.0; F.Talk = 0.5; R.Act = Gesture::Cheer; return R; }
    if (S.Phase == MatchPhase::Broken)
    {
        // Yang sudah sampai di rumah ikut memaku; yang masih berjalan tampak lesu.
        const bool bThere = !bInside && (Me.Pos - S.Pos).Length2D() < 5.5;
        F.Sad = bThere ? 0.25 : 0.8;
        F.Effort = bThere ? 0.6 : 0.0;
        R.Act = bThere && S.Repair > 0.0 ? Gesture::Hammer : Gesture::None;
        return R;
    }
    if (S.Phase == MatchPhase::Rest) { F.Joy = 0.8; return R; }

    const bool bDanger = S.Balance == BalanceState::Critical || S.Topple > 0.0;
    if (bInside)
    {
        bool bHolding = false;
        for (const NetItem& Item : S.Items) { bHolding = bHolding || Item.bHeld; }
        F.Effort = bHolding ? 0.9 : S.GuardTarget != TargetKind::None ? 0.4 : 0.0;
        F.Fear = bDanger ? 0.8 : S.Fire > 0.0 ? 0.55 : 0.0;
    }
    else if (Grip)
    {
        F.Effort = Clamp(Grip->Load * 0.8 + (1.0 - Grip->Stamina) * 0.5, 0.0, 1.0);
        F.Fear = std::max(Clamp(Grip->Slip * 1.4 - 0.4, 0.0, 1.0), bDanger ? 0.7 : 0.0);
    }
    else { F.Fear = bDanger ? 0.6 : 0.0; }
    if (S.bCallout) { F.Talk = 1.0; }
    if (S.bBoost) { F.Joy = 0.6; F.Talk = 0.6; }
    // Selama tidak ada bahaya, orang yang sedang santai tersenyum.
    F.Joy = std::max(F.Joy, (S.Phase == MatchPhase::Preparing ? 0.45 : 0.3) * (1.0 - F.Effort) * (1.0 - F.Fear));
    if (Me.Mode == PlayerMode::Free && S.bCallout) { R.Act = Gesture::Wave; }
    return R;
}

Reaction ReactGrandma(const Snapshot& S)
{
    Reaction R;
    Face& F = R.Look;
    const double Calm = S.GrandmaComposure;
    F.Fear = Clamp(1.1 - Calm / 80.0, 0.0, 1.0);
    if (S.GrandmaPoseState == GrandmaPose::OnFloor) { F.Pain = 0.7; F.Cross = 0.6; return R; }
    if (S.bFailed) { F.Fear = 0.0; F.Cross = 1.0; F.Talk = 0.9; return R; } // rumahnya hancur, dan ia tahu siapa yang harus dimarahi
    if (S.Phase == MatchPhase::Finished) { F.Fear = 0.0; F.Joy = 1.0; F.Talk = 0.3; R.Act = Gesture::Cheer; return R; }
    // Sebelum ketakutan, Nenek jengkel lebih dulu.
    F.Cross = Clamp(1.0 - std::fabs(Calm - 62.0) / 20.0, 0.0, 1.0);
    F.Joy = 0.6 * SmoothStep(80.0, 95.0, Calm);
    F.Talk = F.Fear > 0.55 ? 1.0 : F.Cross * 0.5;
    return R;
}

Reaction ReactVillager(const Snapshot& S, double Distance)
{
    Reaction R;
    Face& F = R.Look;
    F.Joy = 0.25;
    if (Distance > 40.0) { return R; }
    if (S.bFailed || S.Phase == MatchPhase::Broken) { F.Joy = 0.0; F.Sad = 0.9; R.Act = Gesture::Droop; }
    else if (S.Phase == MatchPhase::Finished || S.Phase == MatchPhase::Rest) { F.Joy = 1.0; F.Talk = 0.6; R.Act = Gesture::Cheer; }
    else if (S.Topple > 0.0 && Distance < 24.0) { F.Joy = 0.0; F.Fear = 0.9; F.Talk = 0.5; }
    else if (IsWarned(S) && Distance < 24.0) { F.Joy = 0.0; F.Fear = 0.7; F.Talk = 1.0; R.Act = Gesture::Wave; }
    else if (Distance < 16.0) { F.Joy = 0.8; R.Act = Gesture::Wave; }
    return R;
}

void Ease(Face& Now, const Face& Want, double Dt)
{
    for (double Face::* M : kMuscles)
    {
        const double Rate = Now.*M < Want.*M ? 9.0 : 4.0;
        Now.*M += (Want.*M - Now.*M) * (1.0 - std::exp(-Rate * std::max(0.0, Dt)));
    }
}
} // namespace PRSim
