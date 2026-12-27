// Jembatan PRSimCore ke halaman web. Aturan permainan tetap di PRSimCore; berkas ini hanya meneruskan input,
// menggerakkan pemain yang sedang berjalan bebas, dan menulis keadaan ke satu larik angka untuk digambar.
// Susunan larik harus sama dengan konstanta di Web/js/core.js.
#include "PRSim/PRBody.h"
#include "PRSim/PRBots.h"
#include "PRSim/PRNet.h"
#include "PRSim/PRSynth.h"

using namespace PRSim;

namespace
{
constexpr double kStep = 1.0 / 60.0;
constexpr int kVillagers = 8, kBodies = kMaxPlayers + 1 + kVillagers;
constexpr double kVillagerSpots[kVillagers][2] = {{16.0, 4.6}, {40.0, -4.4}, {90.0, 4.4}, {129.0, -4.5}, {158.0, 4.8}, {176.0, -5.0}, {193.0, 4.8}, {207.0, 6.5}};
constexpr int kGripsAt = 50, kItemsAt = 110, kPlayersAt = 190, kBodiesAt = 250, kBodySize = 56, kStateSize = kBodiesAt + kBodies * kBodySize;
constexpr int kCueSize = 7, kMaxCues = 64;

struct Figure
{
    BodySolver Solver;
    Vec3 LastFeet;
    Vec3 SmoothVel;
    double Facing = 0.0, Fear = 0.0, Effort = 0.0;
};

struct Game
{
    MatchSim Sim;
    std::vector<Bot> Bots;
    InterpolationBuffer Buffer{0.035};
    Snapshot View;
    Level01 ViewLevel;
    Figure Figures[kBodies];
    PlayerInput Input;
    Vec3 WalkPos, WalkVel;
    PlayerMode LastMode = PlayerMode::Down;
    int Human = -1;
    int Autopilot = 0;

    explicit Game(const MatchConfig& C) : Sim(C) {}
};

Game* G = nullptr;
double S[kStateSize];
double CueData[kCueSize * kMaxCues];
int NumCues = 0;
double SampleData[8];
std::vector<float> Sound;
AmbientSynth Ambient;
float AmbientBuffer[16384];

void Put(double*& Out, const Vec3& V) { *Out++ = V.X; *Out++ = V.Y; *Out++ = V.Z; }

double Toward(double From, double To, double Dt, double Speed) { return From + (To - From) * Clamp(Dt * Speed, 0.0, 1.0); }

// Pemain yang berjalan bebas: percepatan halus dan tidak menembus rintangan, seperti CharacterMovement di Unreal.
void WalkHuman()
{
    const MatchPlayer* P = G->Sim.FindPlayer(G->Human);
    if (!P) { return; }
    if (P->Mode == PlayerMode::Free)
    {
        if (G->LastMode != PlayerMode::Free || !P->bExternalMove) { G->WalkPos = P->Pos; G->WalkVel = Vec3(); }
        const double Speed = 4.2 * G->Sim.GetLevel().Sample(G->WalkPos.X, G->WalkPos.Y).SpeedScale * (G->Input.bBrace ? 0.45 : 1.0);
        G->WalkVel += (G->Input.Move * Speed - G->WalkVel) * Clamp(kStep * 11.0, 0.0, 1.0);
        G->WalkPos += G->WalkVel * kStep;
        for (const Obstacle& O : G->Sim.GetLevel().GetObstacles())
        {
            if (O.Height <= 0.0) { continue; }
            Vec3 Away = G->WalkPos - O.Base;
            Away.Z = 0.0;
            const double Gap = O.Radius + 0.30, Dist = Away.Length2D();
            if (Dist < Gap && Dist > 1e-6) { G->WalkPos += Away * ((Gap - Dist) / Dist); }
        }
        G->WalkPos.X = Clamp(G->WalkPos.X, -18.0, 226.0);
        const double Mid = Level01::PathY(G->WalkPos.X);
        G->WalkPos.Y = Clamp(G->WalkPos.Y, Mid - 17.0, Mid + 17.0);
        G->Sim.SetFreePosition(G->Human, G->WalkPos);
    }
    G->LastMode = P->Mode;
}

// Salinan logika tampilan APRCharacter::AnimateBody.
void AnimatePlayer(int Slot, double Dt, double*& Out)
{
    const Snapshot& V = G->View;
    const NetPlayer& Me = V.Players[Slot];
    Figure& F = G->Figures[Slot];
    const CarryTuning T;
    BodyInput In;
    double Fear = 0.0, Effort = 0.0;
    Vec3 Feet = Me.Pos;
    const NetGrip* Grip = nullptr;
    int GripIndex = -1;
    for (int I = 0; I < kGripCount; ++I) { if (V.Grips[I].PlayerId == Slot) { Grip = &V.Grips[I]; GripIndex = I; } }

    if (Me.Mode == PlayerMode::Inside)
    {
        const Vec3 Up = V.Rot.Rotate({0.0, 0.0, 1.0}), Floor = V.Pos + V.Rot.Rotate({0.0, 0.0, T.FloorZ});
        In.Up = Up;
        In.Ground = [Floor, Up](double X, double Y) { return Floor.Z - ((X - Floor.X) * Up.X + (Y - Floor.Y) * Up.Y) / std::max(Up.Z, 0.5); };
        In.bDown = V.GuardStun > 0.05;
        Effort = V.GuardTarget != TargetKind::None ? 0.4 : 0.0;
        Fear = V.Balance == BalanceState::Critical ? 0.8 : 0.0;
        for (int I = 0; I < kItemCount; ++I)
        {
            if (!V.Items[I].bHeld) { continue; }
            const Vec3 Hold = V.Pos + V.Rot.Rotate({V.Items[I].X, V.Items[I].Y, T.FloorZ + Clamp(GetItemDef(I).Half.Z * 1.4, 0.3, 1.2)});
            const Vec3 To = Hold - Feet;
            F.Facing = std::atan2(To.Y, To.X);
            In.bHands = true;
            Effort = 0.9;
            for (int H = 0; H < 2; ++H) { In.Hands[H] = Hold + Vec3(-std::sin(F.Facing), std::cos(F.Facing), 0.0) * (H == 0 ? -0.18 : 0.18); }
        }
    }
    else
    {
        In.Ground = [](double X, double Y) { return G->ViewLevel.Sample(X, Y).Height; };
        In.bDown = Me.Mode == PlayerMode::Down;
        Fear = In.bDown ? 1.0 : 0.0;
    }
    if (Grip)
    {
        // Berdiri di sisi luar balok, sedikit menghadap rumah, dengan kedua tangan di pegangan.
        const Vec3 Local = HouseCarryingSystem::GripLocal(GripIndex, T), Handle = V.Pos + V.Rot.Rotate(Local);
        const bool bEnd = GripIndex >= 8;
        const double Side = bEnd ? 0.0 : (Local.Y < 0.0 ? -1.0 : 1.0);
        const Quat Yaw = Quat::FromYaw(V.Rot.Yaw());
        const Vec3 OutDir = Yaw.Rotate(bEnd ? Vec3(GripIndex == 8 ? 1.0 : -1.0, 0.0, 0.0) : Vec3(0.0, Side, 0.0));
        const Vec3 Along = Yaw.Rotate(bEnd ? Vec3(0.0, 1.0, 0.0) : Vec3(1.0, 0.0, 0.0));
        Feet = Handle + OutDir * 0.34;
        F.Facing = bEnd ? std::atan2(-OutDir.Y, -OutDir.X) : V.Rot.Yaw() - Side * 0.75;
        const Vec3 Right(-std::sin(F.Facing), std::cos(F.Facing), 0.0);
        const double Order = Dot(Along, Right) >= 0.0 ? 1.0 : -1.0;
        In.bHands = true;
        In.Hands[0] = Handle - Along * (0.17 * Order);
        In.Hands[1] = Handle + Along * (0.17 * Order);
        Effort = Clamp(Grip->Load * 0.8 + (1.0 - Grip->Stamina) * 0.5, 0.0, 1.0);
        Fear = std::max(Fear, Clamp(Grip->Slip * 1.4 - 0.4, 0.0, 1.0));
        if (V.Balance == BalanceState::Critical) { Fear = std::max(Fear, 0.7); }
    }
    if (Me.Mode != PlayerMode::Inside) { Feet.Z = G->ViewLevel.Sample(Feet.X, Feet.Y).Height; }

    const Vec3 Move = Feet - F.LastFeet;
    const Vec3 Raw = Move.Length() > 2.0 || Dt <= 0.0 ? Vec3() : Move * (1.0 / Dt);
    F.SmoothVel += (Raw - F.SmoothVel) * Clamp(Dt * 12.0, 0.0, 1.0);
    F.LastFeet = Feet;
    if (!In.bHands && F.SmoothVel.Length2D() > 0.4) { F.Facing = std::atan2(F.SmoothVel.Y, F.SmoothVel.X); }
    In.Root = Feet;
    In.Yaw = F.Facing;
    In.Vel = {F.SmoothVel.X, F.SmoothVel.Y, 0.0};
    In.Strain = Effort * 0.8;
    In.bWave = V.bCallout && Me.Mode == PlayerMode::Free;
    F.Fear = Toward(F.Fear, Fear, Dt, 6.0);
    F.Effort = Toward(F.Effort, Effort, Dt, 4.0);
    F.Solver.Step(Dt, In);
    const TerrainSample At = G->ViewLevel.Sample(Feet.X, Feet.Y);
    const bool bInside = Me.Mode == PlayerMode::Inside;
    Out[5] = static_cast<double>(bInside ? Surface::WoodBridge : At.Type);
    Out[6] = bInside ? 0.0 : At.WaterDepth;
    Out[7] = F.SmoothVel.Length2D();
}

void AnimateGrandma(double Time, double Dt)
{
    const Snapshot& V = G->View;
    Figure& F = G->Figures[kMaxPlayers];
    static const Vec3 Seat = Grandma().Pos;
    const double Slide = V.GrandmaPoseState == GrandmaPose::Seated ? 0.0 : 0.35;
    const Vec3 Up = V.Rot.Rotate({0.0, 0.0, 1.0});
    BodyInput In;
    In.Root = V.Pos + V.Rot.Rotate({Seat.X + Slide, Seat.Y, CarryTuning().FloorZ});
    In.Yaw = V.Rot.Yaw() + 0.5;
    In.Up = Up;
    In.Vel = V.Vel;
    In.bSeated = V.GrandmaPoseState != GrandmaPose::OnFloor;
    In.bDown = V.GrandmaPoseState == GrandmaPose::OnFloor;
    const Vec3 Floor = In.Root;
    In.Ground = [Floor, Up](double X, double Y) { return Floor.Z - ((X - Floor.X) * Up.X + (Y - Floor.Y) * Up.Y) / std::max(Up.Z, 0.5); };
    F.Fear = Toward(F.Fear, Clamp(1.1 - V.GrandmaComposure / 80.0, 0.0, 1.0), Dt, 6.0);
    if (F.Fear > 0.5 && !In.bDown)
    {
        const double Shake = 0.05 * std::sin(Time * 14.0);
        In.bHands = true;
        for (int H = 0; H < 2; ++H) { In.Hands[H] = In.Root + Quat::FromYaw(In.Yaw).Rotate({0.25, H == 0 ? -0.24 : 0.24, 1.15 + Shake}); }
    }
    F.Solver.Step(Dt, In);
}

bool AnimateVillager(int Index, double Dt)
{
    const Snapshot& V = G->View;
    const double X = kVillagerSpots[Index][0], Y = Level01::PathY(X) + kVillagerSpots[Index][1];
    if (std::fabs(V.Pos.X - X) > 60.0) { return false; }
    Figure& F = G->Figures[kMaxPlayers + 1 + Index];
    const bool bWarn = V.Event != EventType::None && !V.bEventStarted;
    BodyInput In;
    In.Root = {X, Y, G->ViewLevel.Sample(X, Y).Height};
    In.Yaw = std::atan2(V.Pos.Y - Y, V.Pos.X - X);
    In.bWave = std::fabs(V.Pos.X - X) < 16.0;
    F.Fear = Toward(F.Fear, bWarn ? 0.7 : 0.0, Dt, 6.0);
    F.Solver.Step(Dt, In);
    return true;
}

void WriteFigure(int Index, bool bVisible, double* Out)
{
    const Figure& F = G->Figures[Index];
    const BodyPose& P = F.Solver.GetPose();
    Out[0] = bVisible;
    Out[1] = P.Yaw;
    Out[2] = F.Fear;
    Out[3] = F.Effort;
    Out[4] = bVisible && F.Solver.FootLanded();
    double* At = Out + 8;
    for (const Vec3* V : {&P.Pelvis, &P.Chest, &P.Neck, &P.Head}) { Put(At, *V); }
    for (const Vec3(*V)[2] : {&P.Shoulder, &P.Elbow, &P.Hand, &P.Hip, &P.Knee, &P.Foot}) { Put(At, (*V)[0]); Put(At, (*V)[1]); }
}
} // namespace

extern "C"
{
void __wasm_call_ctors();
#define PR_EXPORT(Name) __attribute__((export_name(#Name))) Name

void PR_EXPORT(pr_boot)() { __wasm_call_ctors(); }

// Human = -1 menjalankan semua peran dengan bot (dipakai latar menu dan uji).
void PR_EXPORT(pr_start)(double Seed, int Team, int bHuman, int bGuard, double Difficulty, double Skill)
{
    delete G;
    MatchConfig C;
    C.Seed = static_cast<std::uint64_t>(Seed);
    C.Difficulty = Clamp(Difficulty, 0.0, 1.0);
    G = new Game(C);
    Team = std::max(kMaxPlayers / 2, std::min(kMaxPlayers, Team));
    const int GuardSlot = bHuman && bGuard ? 0 : Team - 1;
    for (int I = 0; I < Team; ++I)
    {
        G->Sim.AddPlayer(I, I == GuardSlot ? PlayerRole::Guard : PlayerRole::Carrier);
        if (I == 0 && bHuman) { G->Human = 0; }
        G->Bots.emplace_back(I, Skill, C.Seed);
    }
    NumCues = 0;
    G->Buffer.Push(CaptureSnapshot(G->Sim), 0.0);
}

void PR_EXPORT(pr_input)(double X, double Y, double Lift, int bBrace, int bInteract, int bPush)
{
    if (!G) { return; }
    G->Input.Move = ClampLength({X, Y, 0.0}, 1.0);
    G->Input.Lift = Lift;
    G->Input.bBrace = bBrace != 0;
    G->Input.bInteract = bInteract != 0;
    G->Input.bPush = bPush != 0;
}

// Bot memegang kendali slot manusia. Dipakai uji otomatis untuk melewati jalur input yang sama dengan pemain.
void PR_EXPORT(pr_autopilot)(int bOn) { if (G) { G->Autopilot = bOn; } }

int PR_EXPORT(pr_grab)(int Grip) { return G && G->Human >= 0 && G->Sim.RequestGrab(G->Human, Grip); }
void PR_EXPORT(pr_release)() { if (G && G->Human >= 0) { G->Sim.RequestRelease(G->Human); } }
int PR_EXPORT(pr_callout)() { return G && G->Human >= 0 && G->Sim.RequestCallout(G->Human); }

// Satu langkah tetap 1/60 detik. Now adalah jam tampilan, dipakai interpolasi.
void PR_EXPORT(pr_step)(double Now)
{
    if (!G) { return; }
    for (int I = 0; I < kMaxPlayers; ++I)
    {
        if (!G->Sim.FindPlayer(I)) { continue; }
        if (I == G->Human && !G->Autopilot) { G->Sim.SetInput(I, G->Input); continue; }
        const BotCommand K = G->Bots[static_cast<size_t>(I)].Think(kStep, G->Sim, G->Human >= 0 && !G->Autopilot ? 1u << G->Human : 0u);
        G->Sim.SetInput(I, K.Input);
        if (I == G->Human) { G->Input = K.Input; }
        if (K.Grab >= 0) { G->Sim.RequestGrab(I, K.Grab); }
        if (K.bCallout) { G->Sim.RequestCallout(I); }
    }
    WalkHuman();
    G->Sim.Step(kStep);
    for (const Cue& Q : G->Sim.GetCues())
    {
        if (NumCues >= kMaxCues) { break; }
        double* Out = CueData + kCueSize * NumCues++;
        *Out++ = static_cast<double>(Q.Type);
        *Out++ = Q.A;
        *Out++ = Q.B;
        *Out++ = Q.Value;
        Put(Out, Q.Pos);
    }
    G->Buffer.Push(CaptureSnapshot(G->Sim), Now);
}

// Isi larik keadaan untuk gambar pada waktu Now.
void PR_EXPORT(pr_view)(double Now, double Dt)
{
    if (!G) { return; }
    G->Buffer.Sample(Now, G->View);
    const Snapshot& V = G->View;
    G->ViewLevel.SetWetness(V.Wetness);
    G->ViewLevel.SetBridgeRoll(V.BridgeRoll);
    const CarryTuning T;
    const NetPlayer* Me = G->Human >= 0 ? &V.Players[G->Human] : nullptr;
    int NearGrip = -1, MyGrip = -1;
    if (Me)
    {
        double Best = 1.6;
        for (int I = 0; I < kGripCount; ++I)
        {
            if (V.Grips[I].PlayerId == G->Human) { MyGrip = I; }
            if (Me->Mode != PlayerMode::Free || Me->Role != PlayerRole::Carrier || V.Grips[I].PlayerId >= 0) { continue; }
            const double Dist = (V.Pos + V.Rot.Rotate(HouseCarryingSystem::GripLocal(I, T)) - Me->Pos).Length2D();
            if (Dist < Best) { Best = Dist; NearGrip = I; }
        }
    }
    const Vec3 LocalUp = V.Rot.Unrotate({0.0, 0.0, 1.0});
    const double Head[] = {
        static_cast<double>(V.Tick), static_cast<double>(V.Phase), static_cast<double>(V.Where), static_cast<double>(V.Balance), static_cast<double>(V.Event),
        static_cast<double>(V.bEventStarted), V.EventSide, static_cast<double>(V.Sky), V.Time, V.Integrity,
        V.Stability, V.Wetness, V.BridgeRoll, V.Repair, V.Fire,
        static_cast<double>(V.bCallout), static_cast<double>(V.bBoost), static_cast<double>(V.SnaggedPost), V.GrandmaComposure, static_cast<double>(V.GrandmaPoseState),
        V.GuardStun, static_cast<double>(V.GuardTarget), static_cast<double>(G->Sim.GetInterior().GetGuard().TargetItem), V.CartX, V.CartSide,
        G->Sim.DistanceToGoal(), RadToDeg(V.Rot.Tilt()), V.Pos.X, V.Pos.Y, V.Pos.Z,
        V.Rot.W, V.Rot.X, V.Rot.Y, V.Rot.Z, V.Vel.X, V.Vel.Y, V.Vel.Z,
        Me ? static_cast<double>(Me->Mode) : -1.0, static_cast<double>(NearGrip), static_cast<double>(MyGrip),
        MyGrip >= 0 ? V.Grips[MyGrip].Stamina : 1.0, MyGrip >= 0 ? V.Grips[MyGrip].Slip : 0.0, MyGrip >= 0 ? V.Grips[MyGrip].Load : 0.0,
        LocalUp.X, LocalUp.Y, static_cast<double>(G->Human)};
    static_assert(sizeof(Head) / sizeof(double) <= kGripsAt);
    std::copy(std::begin(Head), std::end(Head), S);

    double* Out = S + kGripsAt;
    for (const NetGrip& N : V.Grips) { *Out++ = N.PlayerId; *Out++ = N.Stamina; *Out++ = N.Slip; *Out++ = N.Load; *Out++ = N.Lift; *Out++ = 0.0; }
    Out = S + kItemsAt;
    for (int I = 0; I < kItemCount; ++I)
    {
        Vec3 Center;
        Quat Rot;
        const NetItem& N = V.Items[I];
        ItemPose(I, N.X, N.Y, N.Tip, N.TipAxis, T.FloorZ, Center, Rot);
        Put(Out, Center);
        *Out++ = Rot.W; *Out++ = Rot.X; *Out++ = Rot.Y; *Out++ = Rot.Z;
        *Out++ = static_cast<double>(N.State);
        *Out++ = N.bHeld;
        *Out++ = GetItemDef(I).Half.Z;
    }
    Out = S + kPlayersAt;
    for (const NetPlayer& P : V.Players)
    {
        *Out++ = P.bActive; *Out++ = static_cast<double>(P.Role); *Out++ = static_cast<double>(P.Mode);
        Put(Out, P.Pos);
        *Out++ = 0.0;
    }
    for (int I = 0; I < kBodies; ++I)
    {
        double* At = S + kBodiesAt + I * kBodySize;
        bool bVisible = true;
        if (I < kMaxPlayers)
        {
            bVisible = V.Players[I].bActive;
            if (bVisible) { AnimatePlayer(I, Dt, At); }
        }
        else if (I == kMaxPlayers) { AnimateGrandma(Now, Dt); }
        else { bVisible = AnimateVillager(I - kMaxPlayers - 1, Dt); }
        WriteFigure(I, bVisible, At);
    }
}

double* PR_EXPORT(pr_state)() { return S; }
double* PR_EXPORT(pr_cues)() { return CueData; }
int PR_EXPORT(pr_cue_count)() { return NumCues; }
void PR_EXPORT(pr_cue_clear)() { NumCues = 0; }
const char* PR_EXPORT(pr_tutorial)() { return G && G->Human >= 0 ? TutorialKey(G->View, G->Human) : nullptr; }
const char* PR_EXPORT(pr_warning)(int Event) { return EventDirector::WarningKey(static_cast<EventType>(Event)); }

double PR_EXPORT(pr_score)(int Index)
{
    if (!G) { return 0.0; }
    const ScoreCard& C = G->Sim.GetScore();
    const double Values[] = {double(C.Time), double(C.House), double(C.Furniture), double(C.Grandma), double(C.Teamwork), double(C.Total), double(C.Stars), double(C.bNextUnlocked), G->Sim.GetStats().Time};
    return Index >= 0 && Index < 9 ? Values[Index] : 0.0;
}

// Medan pada cuaca saat ini: tinggi, jenis permukaan, kedalaman air. bBase memberi dasar sungai di bawah papan jembatan.
double* PR_EXPORT(pr_sample)(double X, double Y, int bBase)
{
    static Level01 Dry;
    const Level01& L = bBase || !G ? Dry : G->ViewLevel;
    if (bBase && Level01::SectionAt(X) == Section::Bridge)
    {
        const double Mid = Level01::PathY(X), Edge = Level01::kBridgeHalfWidth + 0.02;
        if (std::fabs(Y - Mid) < Edge) { Y = Mid + (Y >= Mid ? Edge : -Edge); }
    }
    const TerrainSample T = L.Sample(X, Y);
    SampleData[0] = T.Height;
    SampleData[1] = static_cast<double>(T.Type);
    SampleData[2] = T.WaterDepth;
    SampleData[3] = Level01::PathY(X);
    return SampleData;
}
double PR_EXPORT(pr_path)(double X) { return Level01::PathY(X); }
int PR_EXPORT(pr_obstacle_count)() { static const Level01 L; return static_cast<int>(L.GetObstacles().size()); }
double* PR_EXPORT(pr_obstacle)(int Index)
{
    static const Level01 L;
    const Obstacle& O = L.GetObstacles()[static_cast<size_t>(Index)];
    double* Out = SampleData;
    Put(Out, O.Base);
    *Out++ = O.Radius; *Out++ = O.Height; *Out++ = static_cast<double>(O.Kind);
    return SampleData;
}
double* PR_EXPORT(pr_grip)(int Index) { double* Out = SampleData; Put(Out, HouseCarryingSystem::GripLocal(Index, CarryTuning())); return SampleData; }
double* PR_EXPORT(pr_post)(int Index) { double* Out = SampleData; Put(Out, HouseCarryingSystem::PostLocal(Index, CarryTuning())); return SampleData; }

float* PR_EXPORT(pr_sound)(int Id, int Variant) { Sound = RenderSound(static_cast<SoundId>(Id), 1.0, static_cast<std::uint64_t>(Variant) + 1); return Sound.data(); }
int PR_EXPORT(pr_sound_len)() { return static_cast<int>(Sound.size()); }
float* PR_EXPORT(pr_ambient)(int Count, double Wind, double Rain, double River, double Birds, double Music, double Tension)
{
    Ambient.Render(AmbientBuffer, std::min(Count, 16384), {Wind, Rain, River, Birds, Music, Tension});
    return AmbientBuffer;
}
}
