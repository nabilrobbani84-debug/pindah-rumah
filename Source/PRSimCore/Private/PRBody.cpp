#include "PRSim/PRBody.h"

namespace PRSim
{
namespace
{
Vec3 Unit(const Vec3& V, const Vec3& Fallback)
{
    const double L = V.Length();
    return L > 1e-6 ? V * (1.0 / L) : Fallback;
}
}

TwoBone SolveTwoBone(const Vec3& Root, const Vec3& Target, const Vec3& Pole, double L1, double L2)
{
    const Vec3 D = Target - Root;
    const Vec3 Dir = Unit(D, {0.0, 0.0, -1.0});
    const double Len = Clamp(D.Length(), std::fabs(L1 - L2) + 1e-4, L1 + L2 - 1e-4);
    Vec3 Bend = Pole - Dir * Dot(Pole, Dir);
    if (Bend.Length() < 1e-4) { Bend = Cross(Dir, std::fabs(Dir.Z) < 0.9 ? Vec3{0, 0, 1} : Vec3{1, 0, 0}); }
    Bend = Unit(Bend, {1.0, 0.0, 0.0});
    const double A = (L1 * L1 - L2 * L2 + Len * Len) / (2.0 * Len);
    const double H = std::sqrt(std::max(0.0, L1 * L1 - A * A));
    return {Root + Dir * A + Bend * H, Root + Dir * Len};
}

const BodyPose& BodySolver::Step(double Dt, const BodyInput& In)
{
    Dt = Clamp(Dt, 0.0, 0.1);
    Clock += Dt;
    bLanded = false;
    const auto GroundZ = [&In](double X, double Y) { return In.Ground ? In.Ground(X, Y) : In.Root.Z; };
    const bool bTeleport = !bInit || (In.Root - LastRoot).Length() > 1.5;
    if (bTeleport) { SmoothYaw = In.Yaw; SmoothUp = In.Up; }
    SmoothYaw = WrapAngle(SmoothYaw + WrapAngle(In.Yaw - SmoothYaw) * (1.0 - std::exp(-12.0 * Dt)));
    SmoothUp = Unit(LerpVec(SmoothUp, In.Up, 1.0 - std::exp(-8.0 * Dt)), {0.0, 0.0, 1.0});
    DownBlend = Clamp(DownBlend + (In.bDown ? 4.0 : -2.2) * Dt, 0.0, 1.0);
    SeatBlend = Clamp(SeatBlend + (In.bSeated ? 3.0 : -3.0) * Dt, 0.0, 1.0);
    if (In.bCheer && CheerBlend <= 0.0) { Offbeat = std::fabs(std::sin(In.Root.X * 12.9898 + In.Root.Y * 78.233)) * 2.0 * kPi; }
    CheerBlend = Clamp(CheerBlend + (In.bCheer ? 3.0 : -3.0) * Dt, 0.0, 1.0);
    HammerBlend = Clamp(HammerBlend + (In.bHammer ? 3.0 : -3.0) * Dt, 0.0, 1.0);
    DroopBlend += (Clamp(In.Droop, 0.0, 1.0) - DroopBlend) * (1.0 - std::exp(-2.5 * Dt));

    const Vec3 Fwd{std::cos(SmoothYaw), std::sin(SmoothYaw), 0.0};
    const Vec3 Right{-Fwd.Y, Fwd.X, 0.0};
    const double Speed = In.Vel.Length2D();
    // Tangan meraih dan melepas pegangan dalam sekejap, bukan berpindah seketika.
    HoldBlend = bTeleport ? (In.bHands ? 1.0 : 0.0) : Clamp(HoldBlend + (In.bHands ? 7.0 : -5.0) * Dt, 0.0, 1.0);
    if (In.bHands) { for (int I = 0; I < 2; ++I) { Held[I] = In.Hands[I] - In.Root; } }
    const double Fall = SmoothStep(0.0, 1.0, DownBlend);
    const double Seat = SmoothStep(0.0, 1.0, SeatBlend);
    const double Cheer = SmoothStep(0.0, 1.0, CheerBlend) * (1.0 - Fall), Beat = Clock * 7.5 + Offbeat;
    const double Hop = 0.13 * Cheer * (1.0 - Seat) * std::max(0.0, std::sin(Beat));
    const double Nail = SmoothStep(0.0, 1.0, HammerBlend) * (1.0 - Fall);

    // Kaki: tetap menapak di dunia sampai tertinggal terlalu jauh, lalu melangkah melengkung ke posisi ideal.
    for (int I = 0; I < 2; ++I)
    {
        const double Side = I == 0 ? -1.0 : 1.0;
        FootState& F = Feet[I];
        Vec3 Ideal = In.Root + Right * (Side * (0.11 + 0.06 * In.Strain)) + In.Vel * 0.17;
        Ideal += Fwd * (Seat * 0.42);
        Ideal.Z = GroundZ(Ideal.X, Ideal.Y);
        if (bTeleport) { F.Planted = F.From = Ideal; F.T = 1.0; }
        if (F.T >= 1.0)
        {
            const double Limit = 0.14 + 0.09 * Speed;
            const bool bOtherBusy = Feet[1 - I].T < (Speed > 2.8 ? 0.6 : 1.0);
            if ((Ideal - F.Planted).Length2D() > Limit && !bOtherBusy) { F.From = F.Planted; F.T = 0.0; }
            else { F.Planted.Z = GroundZ(F.Planted.X, F.Planted.Y); }
        }
        if (F.T < 1.0)
        {
            F.T = std::min(1.0, F.T + Dt / Lerp(0.34, 0.2, Clamp(Speed / 4.0, 0.0, 1.0)));
            const double S = SmoothStep(0.0, 1.0, F.T);
            F.Planted = LerpVec(F.From, Ideal, S);
            F.Planted.Z += std::sin(kPi * F.T) * (0.09 + 0.03 * Speed);
            if (F.T >= 1.0) { bLanded = true; }
        }
    }

    const double Swing = std::sin(kPi * (Feet[0].T < 1.0 ? Feet[0].T : 0.0)) - std::sin(kPi * (Feet[1].T < 1.0 ? Feet[1].T : 0.0));
    const double Breath = 0.008 * std::sin(Clock * (1.8 + 3.0 * In.Strain));
    double HipHeight = 0.86 - 0.10 * In.Strain - 0.02 * std::fabs(Swing);
    HipHeight += -0.05 * Cheer * std::max(0.0, -std::sin(Beat)) - 0.16 * Nail - 0.03 * DroopBlend; // ancang-ancang sebelum melompat, dan merunduk saat memaku
    HipHeight = Lerp(HipHeight, 0.42, Seat);
    HipHeight = Lerp(HipHeight, 0.16, Fall);
    // Panggul turun bila kaki terjauh tak terjangkau, supaya kaki tidak pernah mulur.
    const Vec3 Mid = (Feet[0].Planted + Feet[1].Planted) * 0.5;
    const Vec3 Lean = ClampLength(In.Vel * 0.03, 0.10) + Vec3{SmoothUp.X, SmoothUp.Y, 0.0} * 0.35;
    Pose.Pelvis = In.Root + SmoothUp * HipHeight + Lean * 0.4 + Vec3{0.0, 0.0, Hop};
    Pose.Pelvis.X = Lerp(Pose.Pelvis.X, Mid.X, 0.25 * (1.0 - Seat));
    Pose.Pelvis.Y = Lerp(Pose.Pelvis.Y, Mid.Y, 0.25 * (1.0 - Seat));

    const Vec3 Stand = Unit(SmoothUp + Lean + Fwd * (0.10 + 0.22 * In.Strain - 0.05 * Seat + 0.30 * DroopBlend + 0.34 * Nail - 0.10 * Cheer), SmoothUp);
    const Vec3 Lying = Unit(Right * 0.35 - Fwd + SmoothUp * 0.12, Right);
    const Vec3 Spine = Unit(LerpVec(Stand, Lying, Fall), SmoothUp);
    Pose.Chest = Pose.Pelvis + Spine * (0.46 + Breath);
    Pose.Neck = Pose.Chest + Spine * 0.10;
    Pose.Head = Pose.Neck + Unit(Spine + Vec3{0.0, 0.0, 0.6 * (1.0 - Fall) * (1.0 - DroopBlend)} + Fwd * (0.55 * DroopBlend * (1.0 - Fall)), SmoothUp) * 0.15;
    Pose.Yaw = SmoothYaw;

    for (int I = 0; I < 2; ++I)
    {
        const double Side = I == 0 ? -1.0 : 1.0;
        const Vec3 Out = Right * Side;
        Pose.Hip[I] = Pose.Pelvis + Out * 0.10;
        const Vec3 FallFoot = Pose.Pelvis + Fwd * 0.62 + Out * 0.22;
        const Vec3 FootTarget = LerpVec(Feet[I].Planted + Vec3{0.0, 0.0, Hop}, {FallFoot.X, FallFoot.Y, GroundZ(FallFoot.X, FallFoot.Y) + 0.05}, Fall);
        const TwoBone Leg = SolveTwoBone(Pose.Hip[I], FootTarget, Fwd + Vec3{0.0, 0.0, 0.2 + Seat}, kThigh, kShin);
        Pose.Knee[I] = Leg.Mid;
        Pose.Foot[I] = Leg.End;

        Pose.Shoulder[I] = Pose.Chest + Out * 0.19;
        const double ArmSwing = Side * Swing * Clamp(Speed * 0.12, 0.0, 0.35);
        Vec3 HandTarget = Pose.Shoulder[I] - SmoothUp * 0.50 + Out * 0.08 + Fwd * (0.06 + ArmSwing);
        HandTarget = LerpVec(HandTarget, Pose.Pelvis + Fwd * 0.34 + Out * 0.10 + SmoothUp * 0.08, Seat);
        if (In.bWave && I == 1) { HandTarget = Pose.Shoulder[I] + Vec3{0, 0, 0.48} + Out * (0.12 + 0.16 * std::sin(Clock * 9.0)); }
        HandTarget = LerpVec(HandTarget, Pose.Shoulder[I] + Vec3{0.0, 0.0, 0.47 + 0.05 * std::sin(Beat + I)} + Out * (0.14 + 0.06 * std::sin(Beat * 0.5 + I * 2.0)) + Fwd * 0.08, Cheer);
        // Ayunan palu: naik pelan, turun cepat. Tangan kiri memegangi pakunya.
        const double Stroke = std::fmod(Clock * 1.9 + Offbeat, 1.0), Raise = Stroke < 0.72 ? SmoothStep(0.0, 0.72, Stroke) : 1.0 - SmoothStep(0.72, 0.96, Stroke);
        HandTarget = LerpVec(HandTarget, I == 1 ? Pose.Shoulder[I] + Fwd * (0.46 - 0.24 * Raise) + Vec3{0.0, 0.0, -0.24 + 0.52 * Raise} - Out * 0.1 : Pose.Shoulder[I] + Fwd * 0.44 + Vec3{0.0, 0.0, -0.28} - Out * 0.1, Nail);
        HandTarget = LerpVec(HandTarget, In.Root + Held[I], SmoothStep(0.0, 1.0, HoldBlend));
        HandTarget = LerpVec(HandTarget, Pose.Chest + Out * 0.45 + Vec3{0.0, 0.0, 0.05}, Fall);
        const TwoBone Arm = SolveTwoBone(Pose.Shoulder[I], HandTarget, Out * 0.6 - SmoothUp - Fwd * 0.4, kUpperArm, kForearm);
        Pose.Elbow[I] = Arm.Mid;
        Pose.Hand[I] = Arm.End;
    }
    LastRoot = In.Root;
    bInit = true;
    return Pose;
}
} // namespace PRSim
