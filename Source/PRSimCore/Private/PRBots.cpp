#include "PRSim/PRBots.h"

namespace PRSim
{
namespace
{
// Tiga pengangkat: segitiga beban rata. Empat ke atas: sudut dulu, lalu ujung, lalu sisi.
constexpr int kGripOrder[kGripCount] = {0, 4, 3, 7, 9, 8, 1, 5, 2, 6};
constexpr int kGripOrderThree[3] = {1, 5, 9};
constexpr double kYieldRange = 3.0; // meter
}

BotCommand Bot::Think(double Dt, const MatchSim& M, std::uint32_t Humans)
{
    const MatchPlayer* P = M.FindPlayer(Id);
    if (!P) { return {}; }
    NextThink -= Dt;
    Last.Grab = -1;
    Last.bCallout = false;
    if (NextThink > 0.0) { return Last; }
    NextThink = Lerp(0.35, 0.10, Skill);
    const double Amp = Lerp(0.45, 0.06, Skill);
    Noise = Noise * 0.8 + Vec3{Rng.Range(-Amp, Amp), Rng.Range(-Amp, Amp), 0.0} * 0.6;

    switch (P->Mode)
    {
    case PlayerMode::Carrying: Last = ThinkCarrier(M); break;
    case PlayerMode::Free: Last = ThinkFree(M, Humans); break;
    case PlayerMode::Inside: Last = ThinkGuard(M); break;
    default: Last = {}; break;
    }
    return Last;
}

BotCommand Bot::ThinkFree(const MatchSim& M, std::uint32_t Humans) const
{
    BotCommand Out;
    const MatchPlayer* P = M.FindPlayer(Id);
    int Rank = 0, Total = 0;
    for (const MatchPlayer& O : M.GetPlayers())
    {
        if (!O.IsActive() || O.Role != PlayerRole::Carrier) { continue; }
        Rank += O.Id < Id ? 1 : 0;
        ++Total;
    }
    const HouseCarryingSystem& H = M.GetHouse();
    int Grip = Total <= 3 ? kGripOrderThree[Rank % 3] : kGripOrder[Rank % kGripCount];
    // Pegangan yang menggantung di atas air dalam tidak bisa dipakai.
    const auto Open = [&](int G)
    {
        const Vec3 W = H.WorldPoint(HouseCarryingSystem::GripLocal(G, H.GetTuning()));
        return !H.GetCarriers()[G].IsActive() && M.GetLevel().Sample(W.X, W.Y).WaterDepth < 0.9;
    };
    // Pegangan kosong yang terdekat dari pemain sungguhan disisakan untuk pemain itu.
    std::uint32_t Reserved = 0;
    for (const MatchPlayer& O : M.GetPlayers())
    {
        if (!O.IsActive() || O.Id == Id || O.Role != PlayerRole::Carrier || O.Mode != PlayerMode::Free || !((Humans >> O.Id) & 1u)) { continue; }
        double Best = kYieldRange;
        int Nearest = -1;
        for (int G = 0; G < kGripCount; ++G)
        {
            if (!Open(G)) { continue; }
            const double Dist = (H.WorldPoint(HouseCarryingSystem::GripLocal(G, H.GetTuning())) - O.Pos).Length2D();
            if (Dist < Best) { Best = Dist; Nearest = G; }
        }
        if (Nearest >= 0) { Reserved |= 1u << Nearest; }
    }
    const auto Usable = [&](int G) { return !((Reserved >> G) & 1u) && Open(G); };
    for (int I = 0; I < kGripCount && !Usable(Grip); ++I) { Grip = kGripOrder[I]; }
    if (!Usable(Grip)) { return Out; }

    const Vec3 L = HouseCarryingSystem::GripLocal(Grip, H.GetTuning());
    const Vec3 Target = H.WorldPoint(L);
    // Berjalan memutar di luar denah rumah supaya tidak menembus tiang.
    const Vec3 Here = H.GetState().Rot.Unrotate(P->Pos - H.GetState().Pos);
    Vec3 Way = Target;
    if (L.Y * Here.Y < 0.0 || (std::fabs(Here.Y) < 2.4 && std::fabs(L.Y) > 1.0))
    {
        Way = H.WorldPoint({Here.X < 0 ? -4.4 : 4.4, L.Y > 0 ? 3.0 : -3.0, 0.0});
        if ((Way - P->Pos).Length2D() < 0.5) { Way = Target; }
    }
    if (Level01::SectionAt(P->Pos.X) == Section::Bridge)
    {
        const double Mid = Level01::PathY(Way.X), Edge = Level01::kBridgeHalfWidth - 0.35;
        Way.Y = Clamp(Way.Y, Mid - Edge, Mid + Edge);
    }
    const Vec3 D{Way.X - P->Pos.X, Way.Y - P->Pos.Y, 0.0};
    Out.Input.Move = ClampLength(D, 1.0);
    if ((Target - P->Pos).Length2D() < 1.4) { Out.Grab = Grip; }
    Out.Input.bInteract = M.GetPhase() == MatchPhase::Broken;
    return Out;
}

BotCommand Bot::ThinkCarrier(const MatchSim& M)
{
    BotCommand Out;
    const HouseCarryingSystem& H = M.GetHouse();
    const HouseState& S = H.GetState();
    Out.Input.bInteract = M.GetPhase() == MatchPhase::Broken;

    int Wanted = 0;
    double MinStamina = 1.0;
    for (const MatchPlayer& P : M.GetPlayers()) { Wanted += (P.IsActive() && P.Role == PlayerRole::Carrier) ? 1 : 0; }
    for (const Carrier& C : H.GetCarriers()) { if (C.IsActive()) { MinStamina = std::min(MinStamina, C.Stamina); } }
    // Tunggu teman, tetapi tidak selamanya bila tiga orang sudah cukup untuk mengangkat.
    WaitTime = H.NumCarriers() >= Wanted ? 0.0 : WaitTime + Lerp(0.35, 0.10, Skill);
    const bool bAllHere = H.NumCarriers() >= Wanted || (WaitTime > 10.0 && H.NumCarriers() >= 3);
    if (MinStamina < 0.18) { bResting = true; }
    if (MinStamina > 0.85) { bResting = false; }

    const Vec3 Goal = Level01::GoalPosition();
    const double ToGoal = Goal.X - S.Pos.X;
    const bool bAtGoal = M.DistanceToGoal() < 0.45 && std::fabs(S.Rot.Yaw()) < DegToRad(7);
    if (!bAllHere || bResting || bAtGoal || M.GetPhase() == MatchPhase::Broken)
    {
        Out.Input.Lift = -1.0;
        return Out;
    }

    if (H.SnaggedPost() >= 0) { Out.Input.Lift = 1.0; Out.bCallout = Rng.Unit() < 0.05; return Out; }
    if (M.GetCalloutTime() > 0.0) { Out.Input.Lift = 1.0; }

    // Kecepatan rumah yang diinginkan, lalu ubah ke gerakan titik pegangan bot ini.
    const double Ahead = Clamp(ToGoal, -2.0, 3.5);
    const double TX = S.Pos.X + Ahead;
    Vec3 Dir{Ahead, (ToGoal > 3.5 ? Level01::PathY(TX) : Goal.Y) - S.Pos.Y, 0.0};
    double Pace = ToGoal > 3.5 ? 1.0 : Clamp(Dir.Length2D() / 1.5, 0.15, 1.0);

    // Hindari rintangan sementara (gerobak) dengan bergeser ke sisi berlawanan.
    const std::vector<Obstacle>& Obs = M.GetLevel().GetObstacles();
    for (const Obstacle& O : Obs)
    {
        const double DX = O.Base.X - S.Pos.X, Off = O.Base.Y - Level01::PathY(O.Base.X);
        if (O.Height > 0.0 && std::fabs(Off) < 3.0 && DX > -4.0 && DX < 8.0) { Dir.Y += Off > 0 ? -1.1 : 1.1; Pace = std::min(Pace, 0.7); }
    }
    Dir *= 1.0 / std::max(0.05, Dir.Length2D());
    if (M.GetSection() == Section::Bridge) { Pace = std::min(Pace, 0.72); }
    if (S.Balance == BalanceState::Critical) { Pace *= 0.2; Out.Input.bBrace = true; }
    else if (S.Balance == BalanceState::Unsteady) { Pace *= 0.6; }
    const Carrier& Self = H.GetCarriers()[H.GripOf(Id)];
    if (Self.SlipMeter > Lerp(0.95, 0.45, Skill)) { Out.Input.bBrace = true; Pace *= 0.6; }
    const EventType E = M.GetDirector().Current().Type;
    if (E == EventType::Chicken || E == EventType::Ducks || E == EventType::Gust) { Out.Input.bBrace = true; }

    const double YawGoal = ToGoal > 3.5 ? Level01::PathYaw(S.Pos.X + 1.0) : 0.0;
    const double Spin = Clamp(WrapAngle(YawGoal - S.Rot.Yaw()) * 0.8, -0.35, 0.35);
    const Vec3 Arm = S.Rot.Rotate(HouseCarryingSystem::GripLocal(H.GripOf(Id), H.GetTuning()));
    Out.Input.Move = ClampLength(Dir * Pace + Vec3{-Arm.Y, Arm.X, 0.0} * (Spin / H.GetTuning().WalkSpeed) + Noise, 1.0);

    // Bantu meratakan: sisi yang lebih rendah mengangkat sedikit.
    const double Low = -(S.Rot.Rotate(Arm * 0.0 + HouseCarryingSystem::GripLocal(H.GripOf(Id), H.GetTuning())).Z - H.GetTuning().GripZ);
    Out.Input.Lift = Clamp(Out.Input.Lift + Low * 2.5 * Skill + Noise.X * 0.4, -0.6, 1.0);
    if (S.PostsOnGround > 0) { Out.Input.Lift = std::max(Out.Input.Lift, 0.8); }
    return Out;
}

BotCommand Bot::ThinkGuard(const MatchSim& M)
{
    BotCommand Out;
    const HouseInteriorSystem& I = M.GetInterior();
    const Vec3 Me = I.GetGuard().Motion.Pos;
    Vec3 Target = I.GetGrandma().Pos;
    double Best = I.GetGrandma().Pose == GrandmaPose::OnFloor ? 60.0 : (I.GetGrandma().Pose == GrandmaPose::Slipping ? 55.0 : (I.GetGrandma().Composure < 65.0 ? 30.0 : 5.0));
    if (I.IsOnFire()) { Best = 100.0; Target = I.GetItems()[1].Pos; }
    for (int K = 0; K < kItemCount; ++K)
    {
        const Item& T = I.GetItems()[K];
        double Need = 0.0;
        if (T.State == ItemState::Tipping) { Need = 50.0 + T.Tip * 20.0; }
        else if (T.State == ItemState::Fallen) { Need = K == 1 ? 90.0 : 40.0; }
        else if (I.GetLean().Length2D() > 0.10) { Need = 0.4 * GetItemDef(K).Value; }
        Need -= (T.Pos - Me).Length2D() * 3.0;
        if (Need > Best) { Best = Need; Target = T.Pos; }
    }
    const Vec3 D = Target - Me;
    const double Dist = D.Length2D();
    Out.Input.bInteract = Dist < 0.85;
    // Gerak kecil ke arah target menjaga arah hadap tetap benar.
    Out.Input.Move = ClampLength(D * (Dist < 0.85 ? 0.25 : 2.0), 1.0);
    return Out;
}
} // namespace PRSim
