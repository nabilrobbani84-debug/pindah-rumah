#include "PRSim/PRInterior.h"

namespace PRSim
{
namespace
{
const ItemDef kDefs[kItemCount] = {
    {"Item.Cabinet", 48.0, {0.22, 0.50, 0.90}, 0.15, 25, {2.30, 0.95, 0.0}},
    {"Item.Stove", 14.0, {0.22, 0.22, 0.34}, 0.10, 20, {2.30, -1.30, 0.0}},
    {"Item.Table", 20.0, {0.55, 0.40, 0.36}, 0.13, 10, {0.50, 0.60, 0.0}},
    {"Item.ChairA", 6.0, {0.20, 0.20, 0.45}, 0.09, 8, {-0.40, 0.70, 0.0}},
    {"Item.ChairB", 6.0, {0.20, 0.20, 0.45}, 0.09, 8, {1.35, 0.55, 0.0}},
    {"Item.Utensils", 5.0, {0.20, 0.20, 0.18}, 0.055, 9, {1.50, -1.35, 0.0}},
    {"Item.Jar", 9.0, {0.16, 0.16, 0.38}, 0.08, 12, {-2.35, 1.25, 0.0}},
    {"Item.Photo", 3.0, {0.12, 0.25, 0.30}, 0.07, 8, {-1.20, 1.45, 0.0}},
};
constexpr double kFallenTip = 1.35;
constexpr double kSpillSpeed = 0.75;
constexpr double kGrandmaMass = 48.0;
constexpr double kGuardMass = 62.0;

Vec3 AxisDir(int Axis)
{
    switch (Axis)
    {
    case 0: return {1, 0, 0};
    case 1: return {-1, 0, 0};
    case 2: return {0, 1, 0};
    default: return {0, -1, 0};
    }
}
GrandmaMood MoodFor(double Composure)
{
    if (Composure > 70.0) { return GrandmaMood::Calm; }
    if (Composure > 45.0) { return GrandmaMood::Wary; }
    return Composure > 20.0 ? GrandmaMood::Scared : GrandmaMood::Panicked;
}
}

const ItemDef& GetItemDef(int Index) { return kDefs[Index < 0 || Index >= kItemCount ? 0 : Index]; }

void ItemPose(int Index, double X, double Y, double Tip, int TipAxis, double FloorZ, Vec3& OutCenter, Quat& OutRot)
{
    const Vec3 Half = GetItemDef(Index).Half;
    static const Vec3 kDirs[4] = {{1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}};
    const Vec3 Dir = kDirs[TipAxis & 3];
    const Vec3 Pivot{Dir.X * Half.X, Dir.Y * Half.Y, 0.0};
    OutRot = Quat::FromAxisAngle(Cross({0, 0, 1}, Dir), Tip);
    OutCenter = Vec3{X, Y, FloorZ} + Pivot + OutRot.Rotate(Vec3{0, 0, Half.Z} - Pivot);
}

HouseInteriorSystem::HouseInteriorSystem() { Reset(); }

void HouseInteriorSystem::Reset()
{
    for (int I = 0; I < kItemCount; ++I) { Items[I] = Item(); Items[I].Pos = kDefs[I].Start; }
    Nenek = Grandma();
    const bool bGuard = Penjaga.bActive;
    Penjaga = Guard();
    Penjaga.bActive = bGuard;
    Events.clear();
    AccelFiltered = Vec3();
    Lean = Vec3();
    Fire = StoveDownTime = CalmTime = 0.0;
}

void HouseInteriorSystem::EnterGuard()
{
    Penjaga = Guard();
    Penjaga.bActive = true;
}

void HouseInteriorSystem::LeaveGuard()
{
    for (Item& I : Items) { I.bHeld = false; }
    Penjaga = Guard();
}

void HouseInteriorSystem::SetGuardInput(const GuardInput& Input)
{
    if (!Input.Move.IsFinite()) { return; }
    Penjaga.Input = Input;
    Penjaga.Input.Move.Z = 0.0;
    Penjaga.Input.Move = ClampLength(Penjaga.Input.Move, 1.0);
}

int HouseInteriorSystem::NumFallen() const
{
    return static_cast<int>(std::count_if(Items.begin(), Items.end(), [](const Item& I) { return I.State == ItemState::Fallen; }));
}

Vec3 HouseInteriorSystem::ComputeLean(const Quat& Rot, const Vec3& Accel)
{
    const Vec3 G = Rot.Unrotate(Vec3{0.0, 0.0, -kGravity} - Accel);
    const double Down = std::max(2.0, -G.Z);
    return ClampLength(Vec3{G.X / Down, G.Y / Down, 0.0} * kLeanGain, 1.0);
}

void HouseInteriorSystem::MoveGuard(GuardMotion& G, const Vec3& Move, const Vec3& InLean, double SpeedScale, double Dt)
{
    if (G.Stun > 0.0) { G.Stun = std::max(0.0, G.Stun - Dt); }
    const Vec3 Want = G.Stun > 0.0 ? Vec3() : Move * (2.6 * SpeedScale);
    const double Blend = 1.0 - std::exp(-Dt * 10.0);
    G.Vel += (Want - G.Vel) * Blend;
    if (Move.Length2D() > 0.15) { G.Facing = Move * (1.0 / Move.Length2D()); }
    // Lantai miring menyeret penjaga begitu melewati ambang pijakan.
    const double L = InLean.Length2D();
    if (L > 0.12) { G.Vel += InLean * (kGravity * 0.9 * (L - 0.12) / L * Dt); }
    G.Pos += G.Vel * Dt;
    G.Pos.X = Clamp(G.Pos.X, -kRoomX + 0.25, kRoomX - 0.25);
    G.Pos.Y = Clamp(G.Pos.Y, -kRoomY + 0.25, kRoomY - 0.25);
    G.Pos.Z = 0.0;
}

void HouseInteriorSystem::PickTarget()
{
    Penjaga.Target = TargetKind::None;
    Penjaga.TargetItem = -1;
    double Best = 1e9;
    // Skor = jarak dikurangi urgensi dan arah hadap: darurat menang, lalu benda yang dihadapi pemain.
    const auto Facing = [this](const Vec3& P)
    {
        const Vec3 D = P - Penjaga.Motion.Pos;
        return 0.8 * Dot(D, Penjaga.Motion.Facing) / std::max(0.05, D.Length2D());
    };
    if (Fire > 0.0)
    {
        const double D = (Items[1].Pos - Penjaga.Motion.Pos).Length2D();
        if (D < kReach + 0.2) { Best = D - 3.0; Penjaga.Target = TargetKind::Fire; }
    }
    const double DN = (Nenek.Pos - Penjaga.Motion.Pos).Length2D();
    if (DN < kReach)
    {
        const double S = DN - Facing(Nenek.Pos) - (Nenek.Pose != GrandmaPose::Seated ? 2.5 : (Nenek.Composure < 60.0 ? 0.4 : -0.2));
        if (S < Best) { Best = S; Penjaga.Target = TargetKind::Grandma; }
    }
    for (int I = 0; I < kItemCount; ++I)
    {
        const double D = (Items[I].Pos - Penjaga.Motion.Pos).Length2D() - std::min(kDefs[I].Half.X, kDefs[I].Half.Y);
        if (D > kReach) { continue; }
        const double Urgent = Items[I].State == ItemState::Tipping ? 2.0 : (Items[I].State == ItemState::Fallen ? 0.6 : 0.0);
        const double S = D - Urgent - Facing(Items[I].Pos);
        if (S < Best) { Best = S; Penjaga.Target = TargetKind::Item; Penjaga.TargetItem = I; }
    }
}

double HouseInteriorSystem::GuardSpeed(TargetKind Target, int TargetItem, ItemState State, bool bInteract)
{
    if (!bInteract || Target == TargetKind::None) { return 1.0; }
    if (Target != TargetKind::Item) { return 0.25; }
    if (State == ItemState::Fallen || TargetItem < 0 || TargetItem >= kItemCount) { return 0.0; }
    return Clamp(1.0 - kDefs[TargetItem].Mass / 90.0, 0.35, 0.9);
}

void HouseInteriorSystem::StepGuard(double Dt)
{
    for (Item& I : Items) { I.bHeld = false; }
    if (!Penjaga.bActive) { return; }
    const bool bInteract = Penjaga.Input.bInteract && Penjaga.Motion.Stun <= 0.0;
    if (!bInteract || !Penjaga.bWasInteract) { PickTarget(); }
    // Target dilepas bila keluar jangkauan ketika masih ditahan.
    if (Penjaga.Target == TargetKind::Item && (Items[Penjaga.TargetItem].Pos - Penjaga.Motion.Pos).Length2D() > kReach + 0.8) { PickTarget(); }
    if (Penjaga.Target == TargetKind::Grandma && (Nenek.Pos - Penjaga.Motion.Pos).Length2D() > kReach + 0.4) { PickTarget(); }

    const double Speed = GuardSpeed(Penjaga.Target, Penjaga.TargetItem, Penjaga.TargetItem >= 0 ? Items[Penjaga.TargetItem].State : ItemState::Upright, bInteract);
    if (Penjaga.Target == TargetKind::Item)
    {
        Item& T = Items[Penjaga.TargetItem];
        const ItemDef& D = kDefs[Penjaga.TargetItem];
        if (bInteract)
        {
            if (!Penjaga.bWasInteract) { Penjaga.GrabOffset = T.Pos - Penjaga.Motion.Pos; }
            T.bHeld = true;
            if (T.State == ItemState::Fallen)
            {
                T.Recover += Dt / (1.0 + D.Mass / 40.0);
                if (T.Recover >= 1.0)
                {
                    T.State = ItemState::Upright;
                    T.Tip = T.TipVel = T.Recover = 0.0;
                    Emit(InteriorEventType::ItemRecovered, Penjaga.TargetItem);
                }
            }
            else
            {
                const Vec3 Pull = (Penjaga.Motion.Pos + Penjaga.GrabOffset - T.Pos) * 7.0 - T.Vel;
                T.Vel += ClampLength(Pull * 9.0, 420.0 / D.Mass) * Dt;
            }
        }
        else if (Penjaga.Input.bPush && !Penjaga.bWasPush && T.State != ItemState::Fallen)
        {
            Vec3 Dir = T.Pos - Penjaga.Motion.Pos;
            Dir *= 1.0 / std::max(0.05, Dir.Length2D());
            T.Vel += Dir * std::min(2.2, 40.0 / D.Mass);
        }
    }
    Penjaga.bWasInteract = bInteract;
    Penjaga.bWasPush = Penjaga.Input.bPush;
    MoveGuard(Penjaga.Motion, Penjaga.Input.Move, Lean, Speed, Dt);
}

void HouseInteriorSystem::Topple(int Index)
{
    Item& I = Items[Index];
    if (I.State == ItemState::Fallen) { return; }
    I.Tip = kPi * 0.5;
    I.TipVel = 0.0;
    I.State = ItemState::Fallen;
    I.Recover = 0.0;
    ++I.TimesFallen;
    Emit(InteriorEventType::ItemFell, Index, kDefs[Index].Mass);
}

void HouseInteriorSystem::StepItem(int Index, double Dt, double Shake)
{
    Item& I = Items[Index];
    const ItemDef& D = kDefs[Index];
    const double LeanLen = Lean.Length2D();

    if (I.State != ItemState::Fallen)
    {
        // Tumbang: bandul terbalik di tepi alas pada sumbu dominan.
        if (I.Tip <= 0.0) { I.TipAxis = std::fabs(Lean.X) > std::fabs(Lean.Y) ? (Lean.X > 0 ? 0 : 1) : (Lean.Y > 0 ? 2 : 3); }
        const Vec3 Axis = AxisDir(I.TipAxis);
        const double B = I.TipAxis < 2 ? D.Half.X : D.Half.Y;
        const double H = D.Half.Z;
        const double R = std::sqrt(B * B + H * H);
        const double Alpha = std::atan2(B, H);
        const double Along = Dot(Lean, Axis) * (1.0 + 0.35 * Shake);
        double Acc = 0.75 * kGravity / R * (Along * std::cos(Alpha - I.Tip) - std::sin(Alpha - I.Tip));
        if (I.bHeld) { Acc -= 0.75 / R * 260.0 / D.Mass; }
        I.TipVel += Acc * Dt;
        I.TipVel *= 1.0 / (1.0 + (I.bHeld ? 4.0 : 0.6) * Dt);
        I.Tip += I.TipVel * Dt;
        if (I.Tip <= 0.0) { I.Tip = I.TipVel = 0.0; }
        if (I.Tip > kFallenTip)
        {
            Topple(Index);
            // Lemari yang menimpa membuat penjaga oleng, tidak pernah mematikan.
            const Vec3 Rel = Penjaga.Motion.Pos - I.Pos;
            if (Penjaga.bActive && D.Mass > 30.0 && Dot(Rel, Axis) > 0.0 && Rel.Length2D() < 2.0 * H)
            {
                Penjaga.Motion.Stun = 1.5;
                Emit(InteriorEventType::GuardStunned);
            }
        }
    }

    const double Speed = I.Vel.Length2D();
    const double Mu = D.Friction * FloorGrip * (I.State == ItemState::Fallen ? 1.3 : 1.0) * (1.0 - 0.35 * Shake) * (I.bHeld ? 2.2 : 1.0);
    if (Speed < 0.02 && LeanLen < Mu * 1.15) { I.Vel = Vec3(); }
    else if (I.Tip < 0.06 || I.State == ItemState::Fallen)
    {
        I.Vel += Lean * (kGravity * Dt);
        const double Drop = Mu * kGravity * Dt;
        const double V = I.Vel.Length2D();
        I.Vel = V > Drop ? I.Vel * ((V - Drop) / V) : Vec3();
    }
    I.Pos += I.Vel * Dt;

    // Barang yang rebah memanjang ke arah jatuhnya; dinding menahan ujungnya, jadi alasnya terdorong ke dalam.
    const double Reach = 2.0 * D.Half.Z * std::sin(Clamp(I.Tip, 0.0, 0.5 * kPi));
    const auto Wall = [&](double& P, double& V, double Lim, int Axis)
    {
        const double Min = -Lim + (I.TipAxis == Axis + 1 ? Reach : 0.0), Max = Lim - (I.TipAxis == Axis ? Reach : 0.0);
        if (P >= Min && P <= Max) { return; }
        const bool bHigh = P > Max;
        P = bHigh ? Max : Min;
        if (std::fabs(V) > 0.35) { Emit(InteriorEventType::ItemBump, Index, std::fabs(V)); }
        // Barang ringan yang meluncur kencang akan tumpah atau pecah di dinding: alasan untuk menangkapnya.
        if (std::fabs(V) > kSpillSpeed && D.Mass < 12.0 && I.State != ItemState::Fallen)
        {
            I.TipAxis = bHigh ? Axis + 1 : Axis; // terpental, jadi rebah menjauhi dinding
            Topple(Index);
        }
        V *= -0.2;
    };
    Wall(I.Pos.X, I.Vel.X, kRoomX - D.Half.X, 0);
    Wall(I.Pos.Y, I.Vel.Y, kRoomY - D.Half.Y, 2);

    if (I.State != ItemState::Fallen)
    {
        I.State = I.Tip > 0.06 ? ItemState::Tipping : (I.Vel.Length2D() > 0.05 ? ItemState::Sliding : ItemState::Upright);
    }
}

void HouseInteriorSystem::CollideItems()
{
    for (int A = 0; A < kItemCount; ++A)
    {
        for (int B = A + 1; B < kItemCount; ++B)
        {
            const Vec3 D = Items[B].Pos - Items[A].Pos;
            const double OX = kDefs[A].Half.X + kDefs[B].Half.X - std::fabs(D.X);
            const double OY = kDefs[A].Half.Y + kDefs[B].Half.Y - std::fabs(D.Y);
            if (OX <= 0.0 || OY <= 0.0) { continue; }
            const bool bX = OX < OY;
            const Vec3 N = bX ? Vec3{D.X > 0 ? 1.0 : -1.0, 0, 0} : Vec3{0, D.Y > 0 ? 1.0 : -1.0, 0};
            const double Pen = bX ? OX : OY;
            const double MA = kDefs[A].Mass, MB = kDefs[B].Mass, Inv = 1.0 / (MA + MB);
            Items[A].Pos -= N * (Pen * MB * Inv);
            Items[B].Pos += N * (Pen * MA * Inv);
            const double Rel = Dot(Items[B].Vel - Items[A].Vel, N);
            if (Rel >= 0.0) { continue; }
            const double J = -(1.15) * Rel * MA * MB * Inv;
            Items[A].Vel -= N * (J / MA);
            Items[B].Vel += N * (J / MB);
            if (-Rel > 0.4) { Emit(InteriorEventType::ItemBump, A, -Rel); }
        }
    }
}

void HouseInteriorSystem::StepGrandma(double Dt, const HouseState& House, const std::vector<ImpactEvent>& Impacts)
{
    const bool bCared = Penjaga.bActive && Penjaga.Target == TargetKind::Grandma && Penjaga.bWasInteract;
    const double L = Lean.Length2D();
    const double Wobble = Vec3{House.AngVel.X, House.AngVel.Y, 0}.Length();

    double Rate = 0.8 - 42.0 * std::max(0.0, L - 0.06) - 7.0 * std::max(0.0, Wobble - 0.10) - (Fire > 0.0 ? 4.0 : 0.0);
    if (bCared) { Rate = std::max(Rate * 0.3, 0.0) + 7.0; }
    if (Nenek.Pose == GrandmaPose::OnFloor) { Rate = std::min(Rate, 0.0); }
    Nenek.Composure += Rate * Dt;
    for (const ImpactEvent& I : Impacts) { Nenek.Composure -= std::min(18.0, I.Speed * 7.0); }
    for (size_t E = 0; E < Events.size(); ++E)
    {
        const InteriorEvent Ev = Events[E];
        if (Ev.Type == InteriorEventType::ItemFell && (Items[Ev.Index].Pos - Nenek.Pos).Length2D() < 1.8) { Nenek.Composure -= 6.0 + Ev.Intensity * 0.3; }
    }

    // Merosot dari kursi hanya setelah miring bertahan, sehingga penjaga punya waktu bereaksi.
    if (Nenek.Pose != GrandmaPose::OnFloor)
    {
        const bool bSliding = L > 0.17 && !bCared;
        Nenek.SlipTime = Clamp(Nenek.SlipTime + (bSliding ? Dt * L / 0.2 : -Dt * 1.5), 0.0, 2.0);
        Nenek.Pose = Nenek.SlipTime > 0.35 ? GrandmaPose::Slipping : GrandmaPose::Seated;
        const bool bFaint = Nenek.Composure <= 0.0;
        if (Nenek.SlipTime >= 1.6 || bFaint)
        {
            Nenek.Pose = GrandmaPose::OnFloor;
            Nenek.Rescue = 0.0;
            if (bFaint) { ++Nenek.Faints; Emit(InteriorEventType::GrandmaFainted); }
            else { ++Nenek.Falls; Nenek.Composure -= 15.0; Emit(InteriorEventType::GrandmaFell); }
        }
    }
    else if (bCared)
    {
        Nenek.Rescue += Dt / 2.0;
        if (Nenek.Rescue >= 1.0)
        {
            Nenek.Pose = GrandmaPose::Seated;
            Nenek.SlipTime = 0.0;
            Nenek.Composure = std::max(Nenek.Composure, 35.0);
            Emit(InteriorEventType::GrandmaRescued);
        }
    }
    Nenek.Composure = Clamp(Nenek.Composure, 0.0, 100.0);

    const GrandmaMood M = MoodFor(Nenek.Composure);
    if (M != Nenek.Mood) { Nenek.Mood = M; Emit(InteriorEventType::GrandmaMood, static_cast<int>(M)); }
    CalmTime = (L < 0.06 && House.Balance == BalanceState::Stable) ? CalmTime + Dt : 0.0;
    if (CalmTime > 15.0) { CalmTime = 0.0; Emit(InteriorEventType::GrandmaPraise); }
}

void HouseInteriorSystem::StepFire(double Dt)
{
    StoveDownTime = Items[1].State == ItemState::Fallen ? StoveDownTime + Dt : 0.0;
    if (Fire <= 0.0)
    {
        // Jeda dua detik memberi kesempatan menegakkan kompor sebelum api muncul.
        if (StoveDownTime > 2.0) { Fire = 0.25; Emit(InteriorEventType::FireStarted); }
        return;
    }
    const bool bFighting = Penjaga.bActive && Penjaga.Target == TargetKind::Fire && Penjaga.bWasInteract;
    Fire = Clamp(Fire + (bFighting ? -0.6 : 0.06) * Dt, 0.0, 1.0);
    if (Fire <= 0.0) { StoveDownTime = -6.0; Emit(InteriorEventType::FireOut); }
}

void HouseInteriorSystem::Step(double Dt, const HouseState& House, const std::vector<ImpactEvent>& Impacts)
{
    Events.clear();
    AccelFiltered += (ClampLength(House.Accel, 6.0) - AccelFiltered) * (1.0 - std::exp(-Dt / 0.12));
    Lean = ComputeLean(House.Rot, AccelFiltered);
    double Shake = Clamp(Vec3{House.AngVel.X, House.AngVel.Y, 0}.Length() / 0.8, 0.0, 1.0);
    for (const ImpactEvent& I : Impacts) { Shake = std::max(Shake, Clamp(I.Speed / 1.5, 0.0, 1.0)); }

    StepGuard(Dt);
    for (int I = 0; I < kItemCount; ++I) { StepItem(I, Dt, Shake); }
    CollideItems();
    StepFire(Dt);
    StepGrandma(Dt, House, Impacts);
}

std::vector<CargoLoad> HouseInteriorSystem::BuildCargo(double FloorZ) const
{
    std::vector<CargoLoad> Out;
    Out.reserve(kItemCount + 2);
    for (int I = 0; I < kItemCount; ++I) { Out.push_back({{Items[I].Pos.X, Items[I].Pos.Y, FloorZ + kDefs[I].Half.Z}, kDefs[I].Mass}); }
    Out.push_back({{Nenek.Pos.X, Nenek.Pos.Y, FloorZ + 0.6}, kGrandmaMass});
    if (Penjaga.bActive) { Out.push_back({{Penjaga.Motion.Pos.X, Penjaga.Motion.Pos.Y, FloorZ + 0.9}, kGuardMass}); }
    return Out;
}
} // namespace PRSim
