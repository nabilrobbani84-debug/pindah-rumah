#include "PRSim/PRHouseCarrying.h"

namespace PRSim
{
namespace
{
constexpr double kSubstep = 1.0 / 120.0;
}

HouseCarryingSystem::HouseCarryingSystem(const CarryTuning& InTuning) : Tuning(InTuning) { SetMassForCarriers(4); }

Vec3 HouseCarryingSystem::GripLocal(int Grip, const CarryTuning& T)
{
    // 0-3 sisi kiri (depan ke belakang), 4-7 sisi kanan, 8 depan, 9 belakang.
    // Pasangan 1/5 dengan 9 membagi beban tepat sepertiga: formasi terbaik untuk tim 3 pengangkat.
    const double SideX[4] = {2.5, 1.65, -1.65, -2.5};
    const double Side = T.HalfExtents.Y + 0.3;
    if (Grip < 4) { return {SideX[Grip], -Side, T.GripZ}; }
    if (Grip < 8) { return {SideX[Grip - 4], Side, T.GripZ}; }
    return {(Grip == 8 ? 1.0 : -1.0) * (T.HalfExtents.X + 0.3), 0.0, T.GripZ};
}

Vec3 HouseCarryingSystem::PostLocal(int Post, const CarryTuning& T)
{
    const double Xs[3] = {T.HalfExtents.X - 0.4, 0.0, -(T.HalfExtents.X - 0.4)};
    const double Y = (T.HalfExtents.Y - 0.3) * (Post < 3 ? -1.0 : 1.0);
    return {Xs[Post % 3], Y, T.PostBottomZ};
}

void HouseCarryingSystem::Reset(double X, double Y, double Yaw, const ITerrain& Terrain)
{
    const double Integrity = State.Integrity;
    State = HouseState();
    State.Integrity = Integrity;
    State.Rot = Quat::FromYaw(Yaw);
    double Highest = -1e9;
    for (int I = 0; I < kPostCount; ++I)
    {
        const Vec3 P = State.Rot.Rotate(PostLocal(I, Tuning));
        Highest = std::max(Highest, Terrain.Sample(X + P.X, Y + P.Y).Height);
    }
    State.Pos = {X, Y, Highest - Tuning.PostBottomZ};
    PostTouching.fill(true);
    SnagIndex = -1;
    for (Carrier& C : Carriers) { C.LiftSmoothed = -1.0; }
}

void HouseCarryingSystem::SetMassForCarriers(int NumCarriersIn)
{
    StructureMass = Tuning.BaseMass + Tuning.MassPerCarrier * std::max(1, NumCarriersIn);
}

bool HouseCarryingSystem::Attach(int PlayerId, int Grip)
{
    if (PlayerId < 0 || Grip < 0 || Grip >= kGripCount || Carriers[Grip].IsActive() || GripOf(PlayerId) >= 0)
    {
        return false;
    }
    Carriers[Grip] = Carrier();
    Carriers[Grip].PlayerId = PlayerId;
    return true;
}

void HouseCarryingSystem::Detach(int PlayerId)
{
    const int Grip = GripOf(PlayerId);
    if (Grip >= 0) { Carriers[Grip] = Carrier(); }
}

int HouseCarryingSystem::GripOf(int PlayerId) const
{
    for (int I = 0; I < kGripCount; ++I)
    {
        if (Carriers[I].IsActive() && Carriers[I].PlayerId == PlayerId) { return I; }
    }
    return -1;
}

int HouseCarryingSystem::NumCarriers() const
{
    return static_cast<int>(std::count_if(Carriers.begin(), Carriers.end(), [](const Carrier& C) { return C.IsActive(); }));
}

void HouseCarryingSystem::SetInput(int PlayerId, const CarrierInput& Input)
{
    const int Grip = GripOf(PlayerId);
    // Input berasal dari klien: tolak NaN dan batasi besarannya.
    if (Grip < 0 || !Input.Move.IsFinite() || !std::isfinite(Input.Lift) || !std::isfinite(Input.Turn)) { return; }
    CarrierInput Safe = Input;
    Safe.Move.Z = 0.0;
    Safe.Move = ClampLength(Safe.Move, 1.0);
    Safe.Lift = Clamp(Safe.Lift, -1.0, 1.0);
    Safe.Turn = Clamp(Safe.Turn, -1.0, 1.0);
    Carriers[Grip].Input = Safe;
}

double HouseCarryingSystem::TotalMass() const
{
    double M = StructureMass;
    for (const CargoLoad& C : Cargo) { M += C.Mass; }
    return M;
}

Vec3 HouseCarryingSystem::CenterOfMassLocal() const
{
    Vec3 Sum;
    for (const CargoLoad& C : Cargo) { Sum += C.Local * C.Mass; }
    return Sum * (1.0 / TotalMass());
}

Vec3 HouseCarryingSystem::PointVelocity(const Vec3& Local) const
{
    return State.Vel + Cross(State.AngVel, State.Rot.Rotate(Local));
}

void HouseCarryingSystem::SnagPost(int Post, double Release)
{
    if (Post < 0 || Post >= kPostCount) { return; }
    SnagIndex = Post;
    SnagRelease = Release;
    SnagAnchor = WorldPoint(PostLocal(Post, Tuning));
}

Vec3 HouseCarryingSystem::PostNow(int Post) const
{
    Vec3 P = PostLocal(Post, Tuning);
    P.Z += Sag[static_cast<size_t>(Post)] * State.Ruin;
    return P;
}

void HouseCarryingSystem::Collapse()
{
    if (State.Ruin > 0.0) { return; }
    const Vec3 Up = State.Rot.Unrotate({0.0, 0.0, 1.0});
    Vec3 Low{-Up.X, -Up.Y, 0.0};
    Low = Low.Length2D() > 0.02 ? Low * (1.0 / Low.Length2D()) : Vec3{0.0, 1.0, 0.0};
    for (int I = 0; I < kPostCount; ++I)
    {
        const Vec3 P = PostLocal(I, Tuning);
        const double Side = Clamp(P.X / Tuning.HalfExtents.X * Low.X + P.Y / Tuning.HalfExtents.Y * Low.Y, -1.0, 1.0);
        Sag[static_cast<size_t>(I)] = 0.68 + 0.24 * Side;
    }
    SnagIndex = -1;
    State.Integrity = std::max(0.0, State.Integrity - Tuning.ToppleDamage);
    SetRuin(1.0);
}

void HouseCarryingSystem::RegisterImpact(const Vec3& Point, double Speed, int ObstacleIndex)
{
    if (Speed <= Tuning.ImpactThreshold) { return; }
    // Rumah biasanya mendarat di beberapa tiang sekaligus, jadi tiap tiang hanya menyumbang sebagian.
    const double Share = ObstacleIndex < 0 ? 0.35 : 1.0;
    const double Damage = State.Ruin > 0.0 ? 0.0 : (Speed - Tuning.ImpactThreshold) * Tuning.ImpactDamage * Share; // kerusakan roboh sudah dihitung
    State.Integrity = std::max(0.0, State.Integrity - Damage);
    Impacts.push_back({Point, Speed, Damage, ObstacleIndex});
}

void HouseCarryingSystem::ApplyCarriers(double Dt, const ITerrain& Terrain, Vec3& Force, Vec3& Torque)
{
    const int N = std::max(1, NumCarriers());
    const double PushGain = TotalMass() / (N * Tuning.PushResponse);
    // Rumah diangkat bersama. Selama masih bertumpu di tanah, satu atau dua orang hanya bisa bersiap, tidak mengungkit satu sudut.
    int Heaving = 0;
    for (const Carrier& C : Carriers) { Heaving += C.IsActive() && C.Input.Lift > -0.7 ? 1 : 0; }
    const double MostLift = State.PostsOnGround > 0 && Heaving < 3 ? Tuning.ReadyLift : 1.0;

    for (int I = 0; I < kGripCount; ++I)
    {
        Carrier& C = Carriers[I];
        if (!C.IsActive()) { continue; }

        const Vec3 Local = GripLocal(I, Tuning);
        const Vec3 Arm = State.Rot.Rotate(Local);
        const Vec3 Grip = State.Pos + Arm;
        const Vec3 GripVel = State.Vel + Cross(State.AngVel, Arm);
        const TerrainSample Ground = Terrain.Sample(Grip.X, Grip.Y);
        C.Foot = {Grip.X, Grip.Y, Ground.Height};

        // Vertikal: pegas-peredam ke tinggi bahu. Beban terbagi sendiri menurut posisi dan medan.
        C.LiftSmoothed += Clamp(std::min(C.Input.Lift, MostLift) - C.LiftSmoothed, -0.8 * Dt, 1.6 * Dt);
        const double RestHeight = Tuning.GripZ - Tuning.PostBottomZ;
        const double Pace = Clamp(GripVel.Length2D() / Tuning.WalkSpeed, 0.0, 1.3);
        C.Gait += GripVel.Length2D() * Dt * 2.0 * kPi / Tuning.StrideLength;
        const double Rough = Ground.Type == Surface::Mud || Ground.Type == Surface::RiverBed ? 1.5 : 1.0;
        const double Bob = Tuning.StepBob * Pace * Pace * Rough * (C.Input.bBrace ? 0.4 : 1.0) * std::sin(C.Gait + 2.1 * I);
        const double Roll = Tuning.SwayLift * State.Sway * (C.Input.bBrace ? 0.5 : 1.0)
            * (Local.Y / Tuning.HalfExtents.Y * std::sin(SwayPhase) + 0.5 * Local.X / Tuning.HalfExtents.X * std::sin(0.7 * SwayPhase + 1.0));
        const double Wanted = (C.LiftSmoothed < 0.0
            ? Lerp(Tuning.CarryHeight, RestHeight, -C.LiftSmoothed)
            : Tuning.CarryHeight + Tuning.LiftRange * C.LiftSmoothed) + Bob + Roll;
        // Beban baru dilepas setelah pegangan mencapai tinggi istirahat, supaya rumah tidak jatuh bebas.
        const double Engage = C.LiftSmoothed > -0.98 ? 1.0 : Clamp((Grip.Z - Ground.Height - RestHeight) / 0.08, 0.0, 1.0);
        const double Capacity = Tuning.MaxLiftForce * LiftBoost
            * Lerp(Tuning.ExhaustedLiftScale, 1.0, Clamp(C.Stamina * 4.0, 0.0, 1.0));
        const double Raw = Tuning.GripStiffness * (Ground.Height + Wanted - Grip.Z) - Tuning.GripDamping * GripVel.Z;
        const double Lift = Clamp(Raw * Engage, 0.0, Capacity);

        // Horizontal: dorong menuju kecepatan yang diminta, dibatasi daya cengkeram kaki.
        const double Traction = Ground.Traction * (C.Input.bBrace ? Tuning.BraceTraction : 1.0);
        const double Speed = Tuning.WalkSpeed * Ground.SpeedScale * (C.Input.bBrace ? 0.55 : 1.0);
        // Memutar berarti berjalan menyusuri lingkaran di sekeliling rumah. Laju kaki totalnya tetap terbatas.
        const Vec3 Around = Vec3{-Arm.Y, Arm.X, 0.0} * (C.Input.Turn * Tuning.TurnRate * Speed / Tuning.WalkSpeed);
        const Vec3 Want = ClampLength(C.Input.Move * Speed + Around, Speed * 1.15);
        Vec3 Push{(Want.X - GripVel.X) * PushGain, (Want.Y - GripVel.Y) * PushGain, 0.0};
        const double Demand = Push.Length2D();
        const double Grippy = Tuning.MaxPushForce * Traction * Engage;
        Push = ClampLength(Push, Grippy);

        C.Force = {Push.X, Push.Y, Lift};
        C.LoadN = Lift;
        Force += C.Force;
        Torque += Cross(Arm, C.Force);

        // Terpeleset hanya bila pemain memaksa atau terburu-buru di permukaan licin, bukan acak.
        double Excess = -1.0;
        if (Ground.Traction < 0.75 && Grippy > 1.0)
        {
            const double Hurry = C.Input.bBrace ? 0.0 : (Pace / std::max(0.3, Ground.SpeedScale) - 0.72) * (0.8 - Ground.Traction) * 8.0;
            Excess = std::max(Demand / Grippy - 1.0, Hurry);
        }
        C.SlipMeter = Clamp(C.SlipMeter + (Excess > 0.0 ? std::min(Excess, 1.0) : -0.8) * Tuning.SlipRate * Dt, 0.0, 1.0);
        if (C.SlipMeter >= 1.0) { C.Event = CarrierEvent::Slipped; }

        const double Ratio = Lift / Tuning.MaxLiftForce;
        const double Before = C.Stamina;
        C.Stamina += (Ratio > 0.25 ? -Tuning.StaminaDrain * DrainScale * std::pow(Ratio, 1.6) * (1.0 + Tuning.HighLiftDrain * std::max(0.0, C.LiftSmoothed)) : Tuning.StaminaRegen * RegenScale * (1.0 - Ratio)) * Dt;
        C.Stamina = Clamp(C.Stamina, 0.0, 1.0);
        if (Before > 0.0 && C.Stamina <= 0.0) { C.Event = CarrierEvent::Exhausted; }
    }
}

void HouseCarryingSystem::ApplyContacts(const ITerrain& Terrain, const std::vector<Obstacle>& Obstacles, Vec3& Force, Vec3& Torque)
{
    State.PostsOnGround = 0;
    // Redaman dan gesekan yang terlalu kaku untuk massa rumah membuatnya bergetar di tempat; batasi menurut panjang langkah.
    // Pada berat rumah yang sebenarnya batas ini tidak berpengaruh.
    const double Stiffest = 0.08 * TotalMass() / kSubstep;
    const double PostDamping = std::min(Tuning.ContactDamping, Stiffest), PostFriction = std::min(6000.0, Stiffest);
    for (int I = 0; I < kPostCount; ++I)
    {
        const Vec3 Arm = State.Rot.Rotate(PostNow(I));
        const Vec3 P = State.Pos + Arm;
        const Vec3 V = State.Vel + Cross(State.AngVel, Arm);
        const TerrainSample Ground = Terrain.Sample(P.X, P.Y);
        const double Pen = Ground.Height - P.Z;

        if (I == SnagIndex)
        {
            if (-Pen > SnagRelease) { SnagIndex = -1; }
            else
            {
                Vec3 Pull{(SnagAnchor.X - P.X) * 14000.0 - V.X * 900.0, (SnagAnchor.Y - P.Y) * 14000.0 - V.Y * 900.0, 0.0};
                Pull = ClampLength(Pull, 7000.0);
                Force += Pull;
                Torque += Cross(Arm, Pull);
            }
        }

        if (Pen <= 0.0) { PostTouching[I] = false; continue; }
        ++State.PostsOnGround;
        if (!PostTouching[I]) { RegisterImpact(P, -V.Z, -1); }
        PostTouching[I] = true;

        const double Normal = Clamp(Tuning.ContactStiffness * Pen - PostDamping * V.Z, 0.0, 30000.0);
        const double Mu = Lerp(0.35, 0.7, Clamp(Ground.Traction, 0.0, 1.0));
        const Vec3 Friction = ClampLength({-V.X * PostFriction, -V.Y * PostFriction, 0.0}, Mu * Normal);
        const Vec3 F{Friction.X, Friction.Y, Normal};
        Force += F;
        Torque += Cross(Arm, F);
    }

    ObstacleTouching.resize(Obstacles.size(), 0);
    const Quat YawRot = Quat::FromYaw(State.Rot.Yaw());
    for (size_t I = 0; I < Obstacles.size(); ++I)
    {
        const Obstacle& O = Obstacles[I];
        const double Bottom = State.Pos.Z + Tuning.PostBottomZ;
        if (O.Base.Z + O.Height < Bottom || O.Base.Z > State.Pos.Z + Tuning.HalfExtents.Z) { ObstacleTouching[I] = 0; continue; }
        const Vec3 Rel = YawRot.Unrotate({O.Base.X - State.Pos.X, O.Base.Y - State.Pos.Y, 0.0});
        const Vec3 Near{Clamp(Rel.X, -Tuning.HalfExtents.X, Tuning.HalfExtents.X),
                        Clamp(Rel.Y, -Tuning.HalfExtents.Y, Tuning.HalfExtents.Y), 0.0};
        Vec3 Out = Near - Rel; // dari rintangan ke rumah
        double Dist = Out.Length2D();
        double Pen = O.Radius - Dist;
        if (Pen <= 0.0) { ObstacleTouching[I] = 0; continue; }
        if (Dist < 1e-6)
        {
            // Pusat rintangan sudah di dalam denah: dorong lewat sisi terdekat.
            const double DX = Tuning.HalfExtents.X - std::fabs(Rel.X), DY = Tuning.HalfExtents.Y - std::fabs(Rel.Y);
            Out = DX < DY ? Vec3{Rel.X > 0 ? -1.0 : 1.0, 0.0, 0.0} : Vec3{0.0, Rel.Y > 0 ? -1.0 : 1.0, 0.0};
            Pen = O.Radius + std::min(DX, DY);
            Dist = 1.0;
        }
        const Vec3 N = YawRot.Rotate(Out * (1.0 / Dist));
        Vec3 Arm = YawRot.Rotate(Near);
        const Vec3 V = State.Vel + Cross(State.AngVel, Arm);
        const double Closing = -Dot(V, N);
        if (!ObstacleTouching[I]) { RegisterImpact(State.Pos + Arm, Closing, static_cast<int>(I)); }
        ObstacleTouching[I] = 1;
        const double Mag = Clamp(Tuning.ObstacleStiffness * Pen + Tuning.ObstacleDamping * Closing, 0.0, 14000.0);
        Force += N * Mag;
        // Hanya komponen yaw: benturan samping tidak boleh menggulingkan rumah secara ekstrem.
        Torque.Z += Cross(Arm, N * Mag).Z;
    }
}

void HouseCarryingSystem::Substep(double Dt, const ITerrain& Terrain, const std::vector<Obstacle>& Obstacles)
{
    const double Mass = TotalMass();
    Vec3 Force{0.0, 0.0, -StructureMass * kGravity};
    Vec3 Torque;
    for (const CargoLoad& C : Cargo)
    {
        const Vec3 W{0.0, 0.0, -C.Mass * kGravity};
        Force += W;
        Torque += Cross(State.Rot.Rotate(C.Local), W);
    }
    Force += ExternalForce;
    ApplyCarriers(Dt, Terrain, Force, Torque);
    ApplyContacts(Terrain, Obstacles, Force, Torque);

    // Torsi penegak: bantuan kecil selalu aktif, lalu dinding lunak mendekati batas miring.
    const Vec3 Up = State.Rot.Rotate({0.0, 0.0, 1.0});
    const Vec3 ToUpright = Cross(Up, {0.0, 0.0, 1.0});
    const double Tilt = State.Rot.Tilt();
    const double Over = std::max(0.0, Tilt - DegToRad(Tuning.SoftTiltDeg));
    if (Tilt > 1e-6) { Torque += ToUpright * ((Tuning.TiltAssist * Tilt + 220000.0 * Over) / std::sin(Tilt)); }

    const Vec3 H = Tuning.HalfExtents;
    const Vec3 Inertia{Mass / 3.0 * (H.Y * H.Y + H.Z * H.Z), Mass / 3.0 * (H.X * H.X + H.Z * H.Z), Mass / 3.0 * (H.X * H.X + H.Y * H.Y)};
    const Vec3 LocalTorque = State.Rot.Unrotate(Torque);
    const Vec3 LocalOmega = State.Rot.Unrotate(State.AngVel);
    const Vec3 Gyro = Cross(LocalOmega, {LocalOmega.X * Inertia.X, LocalOmega.Y * Inertia.Y, LocalOmega.Z * Inertia.Z});
    const Vec3 Alpha{(LocalTorque.X - Gyro.X) / Inertia.X, (LocalTorque.Y - Gyro.Y) / Inertia.Y, (LocalTorque.Z - Gyro.Z) / Inertia.Z};

    State.Vel += Force * (Dt / Mass);
    State.AngVel += State.Rot.Rotate(Alpha) * Dt;
    State.Vel *= 1.0 / (1.0 + Tuning.LinearDamping * Dt);
    State.AngVel *= 1.0 / (1.0 + Tuning.AngularDamping * Dt);
    State.Vel = ClampLength(State.Vel, Tuning.MaxLinearSpeed);
    State.AngVel = ClampLength(State.AngVel, Tuning.MaxAngularSpeed);

    State.Pos += State.Vel * Dt;
    const Quat Spin{0.0, State.AngVel.X * 0.5 * Dt, State.AngVel.Y * 0.5 * Dt, State.AngVel.Z * 0.5 * Dt};
    const Quat D = Spin * State.Rot;
    State.Rot = Quat{State.Rot.W + D.W, State.Rot.X + D.X, State.Rot.Y + D.Y, State.Rot.Z + D.Z}.Normalized();

    // Batas keras: kembalikan ke sudut maksimum dan buang kecepatan putar yang memperparah.
    const double MaxTilt = DegToRad(Tuning.MaxTiltDeg);
    const double NewTilt = State.Rot.Tilt();
    if (NewTilt > MaxTilt)
    {
        const Vec3 NewUp = State.Rot.Rotate({0.0, 0.0, 1.0});
        Vec3 Axis = Cross(NewUp, {0.0, 0.0, 1.0});
        Axis *= 1.0 / std::max(1e-9, Axis.Length());
        State.Rot = (Quat::FromAxisAngle(Axis, NewTilt - MaxTilt) * State.Rot).Normalized();
        const double Rate = Dot(State.AngVel, Axis);
        if (Rate < 0.0) { State.AngVel -= Axis * Rate; }
    }
}

double HouseCarryingSystem::BracedShare() const
{
    int Holding = 0, Braced = 0;
    for (const Carrier& C : Carriers) { if (C.IsActive()) { ++Holding; Braced += C.Input.bBrace ? 1 : 0; } }
    return Holding > 0 ? static_cast<double>(Braced) / Holding : 0.0;
}

void HouseCarryingSystem::UpdateSway(double Dt, const ITerrain& Terrain)
{
    int Holding = 0;
    double Limit = 0.0;
    for (const Carrier& C : Carriers)
    {
        if (!C.IsActive()) { continue; }
        ++Holding;
        Limit += Terrain.Sample(C.Foot.X, C.Foot.Y).SpeedScale;
    }
    SwayPhase += 2.0 * kPi / Tuning.SwayPeriod * Dt;
    const double Pace = Holding > 0 ? State.Vel.Length2D() * Holding / (Tuning.WalkSpeed * std::max(0.1, Limit)) : 0.0;
    double Rate = 0.0;
    if (State.PostsOnGround >= 3 || Holding == 0) { Rate = -0.6; }
    else if (Pace > Tuning.SwayPace) { Rate = (Pace - Tuning.SwayPace) / (0.95 - Tuning.SwayPace) / Tuning.SwayBuild * Tuning.ToppleRate; }
    else { Rate = -(0.35 + 0.65 * (1.0 - Pace / Tuning.SwayPace) + 0.8 * BracedShare()) / Tuning.SwayCalm; }
    State.Sway = Clamp(State.Sway + Rate * Dt, 0.0, 1.0);
}

void HouseCarryingSystem::UpdateBalance(double Dt)
{
    const double TiltDeg = RadToDeg(State.Rot.Tilt());
    double MinLoad = 1e9, MaxLoad = 0.0, Carried = 0.0;
    int Loaded = 0;
    for (const Carrier& C : Carriers)
    {
        if (!C.IsActive()) { continue; }
        MinLoad = std::min(MinLoad, C.LoadN);
        MaxLoad = std::max(MaxLoad, C.LoadN);
        Carried += C.LoadN;
        ++Loaded;
    }
    const double Uneven = (Loaded > 1 && MaxLoad > 1.0) ? (MaxLoad - MinLoad) / Tuning.MaxLiftForce : 0.0;
    const double Wobble = Vec3{State.AngVel.X, State.AngVel.Y, 0.0}.Length();

    State.Stability = Clamp(1.0 - std::max(TiltDeg / Tuning.SoftTiltDeg, Wobble / 0.9) - 0.15 * Uneven, 0.0, 1.0);
    State.Stress = Clamp(0.55 * TiltDeg / Tuning.SoftTiltDeg + 0.35 * Uneven + 0.4 * Wobble, 0.0, 1.0);
    if (State.Stress > 0.7 && State.Ruin <= 0.0)
    {
        State.Integrity = std::max(0.0, State.Integrity - Tuning.StressDamage * (State.Stress - 0.7) / 0.3 * Dt);
    }

    // Di tanah bergelombang rumah bisa bertumpu pada tiga tiang saja; yang menentukan adalah siapa yang memikul beratnya.
    const bool bResting = State.PostsOnGround >= 5 || (State.PostsOnGround >= 3 && Carried < 0.35 * TotalMass() * kGravity);
    if (bResting && TiltDeg < Tuning.CriticalTiltDeg) { State.Balance = BalanceState::Resting; }
    else if (TiltDeg >= Tuning.CriticalTiltDeg) { State.Balance = BalanceState::Critical; }
    else if (TiltDeg >= Tuning.UnsteadyTiltDeg || Wobble > 0.35) { State.Balance = BalanceState::Unsteady; }
    else { State.Balance = BalanceState::Stable; }

    // Miring kritis atau olengan penuh yang dibiarkan akhirnya merobohkan rumah. Menurunkannya ke tanah selalu menyelamatkan.
    const bool bFalling = (State.Balance == BalanceState::Critical || State.Sway > 0.97) && !bResting && Loaded > 0 && State.Ruin <= 0.0;
    const double Deep = Clamp((TiltDeg - Tuning.CriticalTiltDeg) / (Tuning.SoftTiltDeg - Tuning.CriticalTiltDeg), 0.0, 1.0);
    State.Topple = Clamp(State.Topple + (bFalling ? Tuning.ToppleRate / Lerp(Tuning.ToppleSlow, Tuning.ToppleFast, Deep) : -Tuning.ToppleRecover) * Dt, 0.0, 1.0);
}

void HouseCarryingSystem::Step(double Dt, const ITerrain& Terrain, const std::vector<Obstacle>& Obstacles)
{
    if (!(Dt > 0.0)) { return; }
    Impacts.clear();
    for (Carrier& C : Carriers) { C.Event = CarrierEvent::None; }
    const Vec3 VelBefore = State.Vel;
    const int Count = std::max(1, static_cast<int>(std::ceil(Dt / kSubstep - 1e-9)));
    for (int I = 0; I < Count; ++I) { Substep(Dt / Count, Terrain, Obstacles); }
    State.Accel = (State.Vel - VelBefore) * (1.0 / Dt);
    UpdateSway(Dt, Terrain);
    UpdateBalance(Dt);
}
} // namespace PRSim
