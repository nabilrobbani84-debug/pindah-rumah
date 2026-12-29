#include "PRSim/PRNet.h"

#include <cstring>

namespace PRSim
{
namespace
{
class BitWriter
{
public:
    void Bits(std::uint32_t V, int Count)
    {
        for (int I = 0; I < Count; ++I)
        {
            if ((Pos & 7) == 0) { Bytes.push_back(0); }
            Bytes.back() = static_cast<std::uint8_t>(Bytes.back() | (((V >> I) & 1u) << (Pos & 7)));
            ++Pos;
        }
    }
    void Ranged(double V, double Lo, double Hi, int Count)
    {
        const double Max = static_cast<double>((1ull << Count) - 1);
        Bits(static_cast<std::uint32_t>(std::llround((Clamp(V, Lo, Hi) - Lo) / (Hi - Lo) * Max)), Count);
    }
    std::vector<std::uint8_t> Bytes;

private:
    size_t Pos = 0;
};

class BitReader
{
public:
    explicit BitReader(const std::vector<std::uint8_t>& In) : Bytes(In) {}
    std::uint32_t Bits(int Count)
    {
        std::uint32_t V = 0;
        for (int I = 0; I < Count; ++I, ++Pos)
        {
            if ((Pos >> 3) >= Bytes.size()) { bOk = false; return 0; }
            V |= static_cast<std::uint32_t>((Bytes[Pos >> 3] >> (Pos & 7)) & 1u) << I;
        }
        return V;
    }
    double Ranged(double Lo, double Hi, int Count)
    {
        return Lo + (Hi - Lo) * Bits(Count) / static_cast<double>((1ull << Count) - 1);
    }
    template <typename E> E Enum(int Count, int Limit)
    {
        const std::uint32_t V = Bits(Count);
        if (static_cast<int>(V) >= Limit) { bOk = false; return static_cast<E>(0); }
        return static_cast<E>(V);
    }
    bool bOk = true;
    bool AtEnd() const { return (Pos + 7) / 8 == Bytes.size(); }

private:
    const std::vector<std::uint8_t>& Bytes;
    size_t Pos = 0;
};

constexpr double kInvSqrt2 = 0.70710678118654752;

void WriteQuat(BitWriter& W, const Quat& Q)
{
    // "Smallest three": komponen terbesar dihilangkan lalu direkonstruksi.
    const double C[4] = {Q.W, Q.X, Q.Y, Q.Z};
    int Big = 0;
    for (int I = 1; I < 4; ++I) { if (std::fabs(C[I]) > std::fabs(C[Big])) { Big = I; } }
    const double Sign = C[Big] < 0.0 ? -1.0 : 1.0;
    W.Bits(static_cast<std::uint32_t>(Big), 2);
    for (int I = 0; I < 4; ++I) { if (I != Big) { W.Ranged(C[I] * Sign, -kInvSqrt2, kInvSqrt2, 13); } }
}
Quat ReadQuat(BitReader& R)
{
    const int Big = static_cast<int>(R.Bits(2));
    double C[4] = {}, Sum = 0.0;
    for (int I = 0; I < 4; ++I) { if (I != Big) { C[I] = R.Ranged(-kInvSqrt2, kInvSqrt2, 13); Sum += C[I] * C[I]; } }
    C[Big] = std::sqrt(std::max(0.0, 1.0 - Sum));
    return Quat{C[0], C[1], C[2], C[3]}.Normalized();
}

constexpr double kWorldMinX = -40.0, kWorldMaxX = 260.0, kWorldY = 64.0, kWorldZ = 16.0;
void WritePos(BitWriter& W, const Vec3& P)
{
    W.Ranged(P.X, kWorldMinX, kWorldMaxX, 16);
    W.Ranged(P.Y, -kWorldY, kWorldY, 14);
    W.Ranged(P.Z, -kWorldZ, kWorldZ, 12);
}
Vec3 ReadPos(BitReader& R)
{
    Vec3 P;
    P.X = R.Ranged(kWorldMinX, kWorldMaxX, 16);
    P.Y = R.Ranged(-kWorldY, kWorldY, 14);
    P.Z = R.Ranged(-kWorldZ, kWorldZ, 12);
    return P;
}
}

Snapshot CaptureSnapshot(const MatchSim& M)
{
    Snapshot S;
    const HouseState& H = M.GetHouse().GetState();
    S.Tick = M.GetTick();
    S.Pos = H.Pos;
    S.Vel = H.Vel;
    S.Rot = H.Rot;
    S.Integrity = H.Integrity;
    S.Stability = H.Stability;
    S.Balance = H.Balance;
    S.Phase = M.GetPhase();
    S.Level = M.GetLevel().Id();
    S.Mode = M.GetMode();
    S.Rule = M.GetRule();
    S.Route = M.GetLevel().Route();
    S.Leg = M.GetLevel().Leg();
    S.Meters = M.GetStats().Meters;
    S.Rest = M.GetRest();
    S.bFailed = M.HasFailed();
    S.Stage = M.GetStage();
    S.Where = M.GetSection();
    for (int I = 0; I < M.GetLevel().NumHerd(); ++I) { S.Herd[I] = M.GetLevel().GetHerdAway(I); }
    S.Event = M.GetDirector().Current().Type;
    S.bEventStarted = M.GetDirector().Current().bStarted;
    S.EventSide = M.GetDirector().Current().Side < 0.0 ? -1.0 : 1.0;
    S.Sky = M.GetWeather();
    S.Forecast = M.GetForecast();
    S.Wind = M.GetWind();
    S.Clock = S.Tick / 60.0;
    S.Topple = H.Topple;
    S.Sway = H.Sway;
    S.Falling = M.GetHazard();
    if (const Obstacle* Cart = M.GetCart()) { S.CartX = Cart->Base.X; S.CartSide = Cart->Base.Y > M.GetLevel().PathY(Cart->Base.X) ? 1.0 : -1.0; }
    S.bCallout = M.GetCalloutTime() > 0.0;
    S.bBoost = M.IsBoosted();
    S.SnaggedPost = M.GetHouse().SnaggedPost();
    S.Wetness = M.GetLevel().GetWetness();
    S.BridgeRoll = M.GetLevel().GetBridgeRoll();
    S.Time = M.GetStats().Time;
    S.Repair = M.GetRepair();
    S.Fire = M.GetInterior().FireLevel();
    for (int I = 0; I < kGripCount; ++I)
    {
        const Carrier& C = M.GetHouse().GetCarriers()[I];
        S.Grips[I] = {C.PlayerId, C.Stamina, C.SlipMeter, C.LoadN / M.GetHouse().GetTuning().MaxLiftForce, C.LiftSmoothed};
    }
    for (int I = 0; I < kItemCount; ++I)
    {
        const Item& T = M.GetInterior().GetItems()[I];
        S.Items[I] = {T.Pos.X, T.Pos.Y, T.Tip, T.TipAxis, T.State, T.bHeld};
    }
    const Grandma& N = M.GetInterior().GetGrandma();
    S.GrandmaComposure = N.Composure;
    S.GrandmaPoseState = N.Pose;
    const Guard& G = M.GetInterior().GetGuard();
    S.GuardPos = G.Motion.Pos;
    S.GuardStun = G.Motion.Stun;
    S.GuardTarget = G.Target;
    for (int I = 0; I < kMaxPlayers; ++I)
    {
        const MatchPlayer& P = M.GetPlayers()[I];
        S.Players[I] = {P.IsActive(), P.Role, P.Mode, P.Pos};
    }
    return S;
}

std::vector<std::uint8_t> EncodeSnapshot(const Snapshot& S)
{
    BitWriter W;
    W.Bits(S.Tick, 32);
    WritePos(W, S.Pos);
    W.Ranged(S.Vel.X, -4, 4, 9);
    W.Ranged(S.Vel.Y, -4, 4, 9);
    W.Ranged(S.Vel.Z, -4, 4, 9);
    WriteQuat(W, S.Rot);
    W.Ranged(S.Integrity, 0, 100, 10);
    W.Ranged(S.Stability, 0, 1, 7);
    W.Ranged(S.Wetness, 0, 1, 6);
    W.Ranged(S.BridgeRoll, -0.12, 0.12, 9);
    W.Ranged(S.Time, 0, 6553.5, 16);
    W.Ranged(S.Repair, 0, 1, 6);
    W.Ranged(S.Fire, 0, 1, 5);
    W.Bits(static_cast<std::uint32_t>(S.Balance), 2);
    W.Bits(static_cast<std::uint32_t>(S.Phase), 3);
    W.Bits(S.bFailed ? 1 : 0, 1);
    W.Bits(static_cast<std::uint32_t>(S.Level), 3);
    W.Bits(static_cast<std::uint32_t>(S.Mode), 2);
    W.Bits(static_cast<std::uint32_t>(S.Stage), 3);
    if (S.Mode == MatchMode::Challenge) { W.Bits(static_cast<std::uint32_t>(S.Rule), 4); }
    if (S.Mode == MatchMode::Endless)
    {
        W.Bits(static_cast<std::uint32_t>(S.Route), 14);
        W.Bits(static_cast<std::uint32_t>(S.Leg), 7);
        W.Bits(static_cast<std::uint32_t>(std::min(65535.0, S.Meters)), 16);
        W.Ranged(S.Rest, 0, 8, 6);
    }
    for (size_t I = 0; I < FindDef(S.Level, S.Route, S.Leg)->Herd.size(); ++I) { W.Ranged(S.Herd[I], 0, 1, 6); }
    W.Bits(static_cast<std::uint32_t>(S.Event), 4);
    W.Bits((S.bEventStarted ? 1u : 0u) | (S.EventSide > 0.0 ? 2u : 0u) | (S.bCallout ? 4u : 0u) | (S.bBoost ? 8u : 0u), 4);
    W.Bits(static_cast<std::uint32_t>(S.Sky), 3);
    W.Bits(static_cast<std::uint32_t>(S.Forecast), 3);
    W.Ranged(S.Wind, -700, 700, 7);
    W.Ranged(S.Topple, 0, 1, 6);
    W.Ranged(S.Sway, 0, 1, 5);
    W.Bits(S.Falling.IsActive() ? 1 : 0, 1);
    if (S.Falling.IsActive()) { W.Bits(static_cast<std::uint32_t>(S.Falling.Kind), 1); WritePos(W, S.Falling.Pos); W.Ranged(S.Falling.Left, 0.01, 4, 6); }
    W.Bits(S.CartX > 0.0 ? 1 : 0, 1);
    if (S.CartX > 0.0) { W.Ranged(S.CartX, 0, 255, 12); W.Bits(S.CartSide > 0.0 ? 1 : 0, 1); }
    W.Bits(static_cast<std::uint32_t>(S.SnaggedPost + 1), 3);
    for (const NetGrip& G : S.Grips)
    {
        W.Bits(G.PlayerId >= 0 ? 1 : 0, 1);
        if (G.PlayerId < 0) { continue; }
        W.Bits(static_cast<std::uint32_t>(G.PlayerId), 3);
        W.Ranged(G.Stamina, 0, 1, 6);
        W.Ranged(G.Slip, 0, 1, 5);
        W.Ranged(G.Load, 0, 1.3, 6);
        W.Ranged(G.Lift, -1, 1, 5);
    }
    for (const NetItem& I : S.Items)
    {
        W.Ranged(I.X, -2.8, 2.8, 10);
        W.Ranged(I.Y, -1.8, 1.8, 9);
        W.Bits(static_cast<std::uint32_t>(I.State), 2);
        W.Bits(I.bHeld ? 1 : 0, 1);
        W.Bits(I.Tip > 0.005 ? 1 : 0, 1);
        if (I.Tip > 0.005) { W.Ranged(I.Tip, 0, 1.6, 8); W.Bits(static_cast<std::uint32_t>(I.TipAxis), 2); }
    }
    W.Ranged(S.GrandmaComposure, 0, 100, 7);
    W.Bits(static_cast<std::uint32_t>(S.GrandmaPoseState), 2);
    W.Ranged(S.GuardPos.X, -2.8, 2.8, 10);
    W.Ranged(S.GuardPos.Y, -1.8, 1.8, 9);
    W.Ranged(S.GuardStun, 0, 2, 5);
    W.Bits(static_cast<std::uint32_t>(S.GuardTarget), 2);
    for (const NetPlayer& P : S.Players)
    {
        W.Bits(P.bActive ? 1 : 0, 1);
        if (!P.bActive) { continue; }
        W.Bits(static_cast<std::uint32_t>(P.Role), 1);
        W.Bits(static_cast<std::uint32_t>(P.Mode), 2);
        // Pengangkat dan penjaga mengikuti rumah, jadi posisi dunia hanya dikirim bila bebas atau jatuh.
        if (P.Mode == PlayerMode::Free || P.Mode == PlayerMode::Down) { WritePos(W, P.Pos); }
    }
    return std::move(W.Bytes);
}

bool DecodeSnapshot(const std::vector<std::uint8_t>& Bytes, Snapshot& Out)
{
    BitReader R(Bytes);
    Snapshot S;
    S.Tick = R.Bits(32);
    S.Pos = ReadPos(R);
    S.Vel.X = R.Ranged(-4, 4, 9);
    S.Vel.Y = R.Ranged(-4, 4, 9);
    S.Vel.Z = R.Ranged(-4, 4, 9);
    S.Rot = ReadQuat(R);
    S.Integrity = R.Ranged(0, 100, 10);
    S.Stability = R.Ranged(0, 1, 7);
    S.Wetness = R.Ranged(0, 1, 6);
    S.BridgeRoll = R.Ranged(-0.12, 0.12, 9);
    S.Time = R.Ranged(0, 6553.5, 16);
    S.Repair = R.Ranged(0, 1, 6);
    S.Fire = R.Ranged(0, 1, 5);
    S.Balance = R.Enum<BalanceState>(2, 4);
    S.Phase = R.Enum<MatchPhase>(3, 5);
    S.bFailed = R.Bits(1) != 0;
    S.Level = R.Enum<LevelId>(3, kLevelCount);
    S.Mode = R.Enum<MatchMode>(2, static_cast<int>(MatchMode::Count));
    S.Stage = static_cast<int>(R.Bits(3));
    if (S.Mode == MatchMode::Challenge) { S.Rule = R.Enum<Twist>(4, kTwistCount); }
    if (S.Mode == MatchMode::Endless)
    {
        S.Route = static_cast<int>(R.Bits(14));
        S.Leg = static_cast<int>(R.Bits(7));
        S.Meters = R.Bits(16);
        S.Rest = R.Ranged(0, 8, 6);
        if (!R.bOk || S.Route >= kRoutes || S.Level != LegTheme(S.Route, S.Leg)) { return false; }
    }
    if (!R.bOk) { return false; }
    const std::shared_ptr<const LevelDef> Def = FindDef(S.Level, S.Route, S.Leg);
    if (S.Stage >= static_cast<int>(Def->Stages.size())) { return false; }
    S.Where = Def->Stages[static_cast<size_t>(S.Stage)].Kind;
    for (size_t I = 0; I < Def->Herd.size(); ++I) { S.Herd[I] = R.Ranged(0, 1, 6); }
    S.Event = R.Enum<EventType>(4, kEventCount);
    const std::uint32_t Flags = R.Bits(4);
    S.bEventStarted = (Flags & 1u) != 0;
    S.EventSide = (Flags & 2u) != 0 ? 1.0 : -1.0;
    S.bCallout = (Flags & 4u) != 0;
    S.bBoost = (Flags & 8u) != 0;
    S.Sky = R.Enum<Weather>(3, kWeatherCount);
    S.Forecast = R.Enum<Weather>(3, kWeatherCount);
    S.Wind = R.Ranged(-700, 700, 7);
    S.Topple = R.Ranged(0, 1, 6);
    S.Sway = R.Ranged(0, 1, 5);
    S.Clock = S.Tick / 60.0;
    if (R.Bits(1) != 0) { S.Falling.Kind = R.Enum<HazardKind>(1, 2); S.Falling.Pos = ReadPos(R); S.Falling.Left = R.Ranged(0.01, 4, 6); }
    if (R.Bits(1) != 0) { S.CartX = R.Ranged(0, 255, 12); S.CartSide = R.Bits(1) != 0 ? 1.0 : -1.0; }
    S.SnaggedPost = static_cast<int>(R.Bits(3)) - 1;
    if (S.SnaggedPost >= kPostCount) { return false; }
    for (NetGrip& G : S.Grips)
    {
        if (R.Bits(1) == 0) { G = NetGrip(); continue; }
        G.PlayerId = static_cast<int>(R.Bits(3));
        G.Stamina = R.Ranged(0, 1, 6);
        G.Slip = R.Ranged(0, 1, 5);
        G.Load = R.Ranged(0, 1.3, 6);
        G.Lift = R.Ranged(-1, 1, 5);
    }
    for (NetItem& I : S.Items)
    {
        I.X = R.Ranged(-2.8, 2.8, 10);
        I.Y = R.Ranged(-1.8, 1.8, 9);
        I.State = R.Enum<ItemState>(2, 4);
        I.bHeld = R.Bits(1) != 0;
        if (R.Bits(1) != 0) { I.Tip = R.Ranged(0, 1.6, 8); I.TipAxis = static_cast<int>(R.Bits(2)); }
    }
    S.GrandmaComposure = R.Ranged(0, 100, 7);
    S.GrandmaPoseState = R.Enum<GrandmaPose>(2, 3);
    S.GuardPos.X = R.Ranged(-2.8, 2.8, 10);
    S.GuardPos.Y = R.Ranged(-1.8, 1.8, 9);
    S.GuardStun = R.Ranged(0, 2, 5);
    S.GuardTarget = R.Enum<TargetKind>(2, 4);
    for (int I = 0; I < kMaxPlayers; ++I)
    {
        NetPlayer& P = S.Players[I];
        P.bActive = R.Bits(1) != 0;
        if (!P.bActive) { continue; }
        P.Role = R.Enum<PlayerRole>(1, 2);
        P.Mode = R.Enum<PlayerMode>(2, 4);
        if (P.Mode == PlayerMode::Free || P.Mode == PlayerMode::Down) { P.Pos = ReadPos(R); }
    }
    if (!R.bOk || !R.AtEnd()) { return false; }
    // Posisi pemain yang menempel pada rumah direkonstruksi dari keadaan rumah.
    const CarryTuning T;
    for (int G = 0; G < kGripCount; ++G)
    {
        if (S.Grips[G].PlayerId >= 0) { S.Players[S.Grips[G].PlayerId].Pos = S.Pos + S.Rot.Rotate(HouseCarryingSystem::GripLocal(G, T)); }
    }
    for (NetPlayer& P : S.Players)
    {
        if (P.bActive && P.Mode == PlayerMode::Inside) { P.Pos = S.Pos + S.Rot.Rotate({S.GuardPos.X, S.GuardPos.Y, T.FloorZ}); }
    }
    Out = S;
    return true;
}

static const char* PickHint(const Snapshot& S, int Slot)
{
    if (Slot < 0 || Slot >= kMaxPlayers || !S.Players[Slot].bActive || S.Phase == MatchPhase::Finished || S.Phase == MatchPhase::Rest || S.bFailed) { return nullptr; }
    const std::shared_ptr<const LevelDef> Def = FindDef(S.Level, S.Route, S.Leg);
    const NetPlayer& P = S.Players[Slot];
    if (P.Mode == PlayerMode::Down) { return "Tutorial.Down"; }
    if (P.Mode == PlayerMode::Inside)
    {
        if (S.Fire > 0.0) { return "Tutorial.GuardFire"; }
        if (S.GrandmaPoseState == GrandmaPose::OnFloor) { return "Tutorial.GuardRescue"; }
        bool bFallen = false, bSliding = false;
        for (const NetItem& I : S.Items) { bFallen |= I.State == ItemState::Fallen; bSliding |= I.State == ItemState::Sliding || I.State == ItemState::Tipping; }
        if (bSliding) { return "Tutorial.GuardHold"; }
        if (bFallen) { return "Tutorial.GuardRecover"; }
        return S.Phase == MatchPhase::Preparing ? "Tutorial.GuardMove" : nullptr;
    }
    if (S.Phase == MatchPhase::Broken) { return "Tutorial.Repair"; }
    if (P.Mode == PlayerMode::Free) { return "Tutorial.Grab"; }
    if (S.SnaggedPost >= 0) { return "Tutorial.Snag"; }
    if (S.Mode != MatchMode::Endless && std::fabs(S.Pos.X - Def->GoalX) < 2.5) { return std::fabs(WrapAngle(S.Rot.Yaw())) < DegToRad(10) ? "Tutorial.Lower" : "Tutorial.Turn"; }
    int Carriers = 0, Holding = 0;
    double Weakest = 1.0;
    for (const NetPlayer& O : S.Players) { Carriers += O.bActive && O.Role == PlayerRole::Carrier ? 1 : 0; }
    for (const NetGrip& G : S.Grips) { if (G.PlayerId >= 0) { ++Holding; Weakest = std::min(Weakest, G.Stamina); } }
    if (S.Balance == BalanceState::Resting)
    {
        if (Weakest < 0.5) { return "Tutorial.Recover"; }
        return Holding < Carriers ? "Tutorial.Wait" : "Tutorial.Lift";
    }
    if (Weakest < 0.2) { return "Tutorial.Rest"; }
    for (const NetGrip& G : S.Grips) { if (G.PlayerId == Slot && G.Slip > 0.45) { return "Tutorial.Slip"; } }
    // Bila satu ujung tidak dipegang, tiangnya terseret dan rumah hanya seperempat laju biasanya, padahal tampak stabil.
    int Front = 0, Rear = 0;
    for (int G = 0; G < kGripCount; ++G) { if (S.Grips[G].PlayerId >= 0) { ++(HouseCarryingSystem::GripLocal(G, CarryTuning()).X > 0.0 ? Front : Rear); } }
    if (Front + Rear >= 3 && Front == 0) { return "Tutorial.Front"; }
    if (Front + Rear >= 3 && Rear == 0) { return "Tutorial.Rear"; }
    if (S.Falling.IsActive() && (S.Falling.Pos - P.Pos).Length2D() < 7.0) { return S.Falling.Kind == HazardKind::Lightning ? "Tutorial.Lightning" : "Tutorial.Coconut"; }
    if (S.Topple > 0.3) { return "Tutorial.Topple"; }
    if (S.Sway > 0.5) { return "Tutorial.Sway"; }
    if (S.Balance == BalanceState::Unsteady || S.Balance == BalanceState::Critical) { return "Tutorial.Balance"; }
    if (S.Where == Section::Bridge) { return "Tutorial.Bridge"; }
    if (S.Where == Section::Grove) { return "Tutorial.Grove"; }
    if (S.Where == Section::Narrow) { return "Tutorial.Narrow"; }
    if (S.Where == Section::Raft) { return "Tutorial.Raft"; }
    if (S.Where == Section::Climb) { return "Tutorial.Climb"; }
    if (S.Where == Section::Terrace) { return "Tutorial.Terrace"; }
    if (S.Where == Section::Descent) { return "Tutorial.Descent"; }
    if (S.Where == Section::Ridge || S.Where == Section::Cape) { return "Tutorial.Wind"; }
    if (S.Where == Section::Beach || S.Where == Section::Dunes) { return "Tutorial.Sand"; }
    if (S.Where == Section::Tide) { return "Tutorial.Tide"; }
    // Terseret ke tepi, rumah menyangkut di batu dan berjalan lurus tidak melepaskannya.
    if (S.Where == Section::River) { return std::fabs(S.Pos.Y - PathCenter(*Def, S.Pos.X)) > 1.6 ? "Tutorial.Current" : "Tutorial.Callout"; }
    if (S.Where == Section::Wallow) { return "Tutorial.Wallow"; }
    if (S.Where == Section::Slope) { return "Tutorial.Slope"; }
    for (const double Root : Def->Roots) { if (Root > S.Pos.X - 3.6 && Root < S.Pos.X + 7.0) { return "Tutorial.Roots"; } }
    for (size_t I = 0; I < Def->Herd.size(); ++I) { if (S.Herd[I] <= 0.0 && std::fabs(Def->Herd[I].X - S.Pos.X) < MatchSim::kShooRange) { return "Tutorial.Buffalo"; } }
    return S.Where == Section::Start ? "Tutorial.Walk" : nullptr;
}

const char* TutorialKey(const Snapshot& S, int Slot)
{
    const char* Key = PickHint(S, Slot);
    if (!Key || S.Rule != Twist::NoBrace) { return Key; }
    // Petunjuk yang menyarankan kuda-kuda diganti, karena di aturan ini kuda-kuda tidak berlaku.
    if (std::strcmp(Key, "Tutorial.Lightning") == 0) { return "Tutorial.LightningMove"; }
    for (const char* Leaning : {"Tutorial.Slip", "Tutorial.Slope", "Tutorial.Topple", "Tutorial.Sway", "Tutorial.Climb", "Tutorial.Descent", "Tutorial.Wind", "Tutorial.Tide"})
    {
        if (std::strcmp(Key, Leaning) == 0) { return "Tutorial.NoBrace"; }
    }
    return Key;
}

void InterpolationBuffer::Push(const Snapshot& S, double LocalTime)
{
    const auto At = std::lower_bound(Buffer.begin(), Buffer.end(), S.Tick, [](const Snapshot& A, std::uint32_t T) { return A.Tick < T; });
    if (At != Buffer.end() && At->Tick == S.Tick) { return; } // duplikat
    // Paket yang datang paling awal paling mendekati latensi sebenarnya: ikuti cepat ke atas, turun perlahan.
    const double Seen = S.Tick / TickRate - LocalTime;
    if (!bHasOffset || std::fabs(Seen - Offset) > 1.0) { Offset = Seen; bHasOffset = true; }
    else { Offset += (Seen - Offset) * (Seen > Offset ? 0.2 : 0.01); }
    Spread = std::max(std::min(Offset - Seen, 0.4), Spread - 0.0015);
    Buffer.insert(At, S);
    if (Buffer.size() > 32) { Buffer.erase(Buffer.begin()); }
}

bool InterpolationBuffer::Sample(double LocalTime, Snapshot& Out) const
{
    if (Buffer.empty()) { return false; }
    double Want = (LocalTime + Offset - GetDelay()) * TickRate;
    if (bSteady)
    {
        // Waktu tampil dikejar dengan mempercepat atau memperlambat sedikit. Saat kiriman terhenti ia menunggu, lalu melanjutkan dari situ.
        const double Passed = LocalTime - PlayedAt, Gap = (Want - Playhead) / TickRate - Passed;
        if (!bPlaying || std::fabs(Gap) > 1.0) { Playhead = Want; }
        else { Playhead = std::max(Playhead, std::min(Playhead + Passed * (1.0 + std::max(-0.25, std::min(0.25, Gap * 2.0))) * TickRate, Buffer.back().Tick + 0.12 * TickRate)); }
        bPlaying = true;
        PlayedAt = LocalTime;
        Want = Playhead;
    }
    if (Want <= Buffer.front().Tick) { Out = Buffer.front(); return true; }
    if (Want >= Buffer.back().Tick)
    {
        // Ekstrapolasi singkat saja, supaya kehilangan paket tidak melempar rumah.
        Out = Buffer.back();
        const double Ahead = std::min((Want - Buffer.back().Tick) / TickRate, 0.12);
        if (Ahead > 0.0) { ++ExtrapolationCount; }
        Out.Pos += Out.Vel * Ahead;
        Out.Clock += Ahead;
        return true;
    }
    size_t I = 1;
    while (Buffer[I].Tick < Want) { ++I; }
    const Snapshot& A = Buffer[I - 1];
    const Snapshot& B = Buffer[I];
    const double T = (Want - A.Tick) / static_cast<double>(B.Tick - A.Tick);
    Out = T < 0.5 ? A : B; // keadaan diskret
    Out.Tick = B.Tick;
    if (A.Leg != B.Leg || (B.Pos - A.Pos).Length() > 3.0) { Out = B; return true; } // teleport checkpoint atau etape baru: jangan digeser perlahan
    Out.Pos = LerpVec(A.Pos, B.Pos, T);
    Out.Vel = LerpVec(A.Vel, B.Vel, T);
    Out.Rot = Nlerp(A.Rot, B.Rot, T);
    Out.BridgeRoll = Lerp(A.BridgeRoll, B.BridgeRoll, T);
    Out.Clock = Lerp(A.Clock, B.Clock, T);
    Out.Wind = Lerp(A.Wind, B.Wind, T);
    Out.Topple = Lerp(A.Topple, B.Topple, T);
    if (A.CartX > 0.0 && B.CartX > 0.0 && std::fabs(A.CartX - B.CartX) < 3.0) { Out.CartX = Lerp(A.CartX, B.CartX, T); }
    for (int K = 0; K < kMaxHerd; ++K) { Out.Herd[K] = Lerp(A.Herd[K], B.Herd[K], T); }
    Out.GuardPos = LerpVec(A.GuardPos, B.GuardPos, T);
    for (int K = 0; K < kItemCount; ++K)
    {
        Out.Items[K].X = Lerp(A.Items[K].X, B.Items[K].X, T);
        Out.Items[K].Y = Lerp(A.Items[K].Y, B.Items[K].Y, T);
        Out.Items[K].Tip = Lerp(A.Items[K].Tip, B.Items[K].Tip, T);
    }
    for (int K = 0; K < kMaxPlayers; ++K)
    {
        if (A.Players[K].bActive && B.Players[K].bActive && (A.Players[K].Pos - B.Players[K].Pos).Length() < 3.0)
        {
            Out.Players[K].Pos = LerpVec(A.Players[K].Pos, B.Players[K].Pos, T);
        }
    }
    return true;
}
} // namespace PRSim
