// Jembatan PRSimCore ke halaman web. Aturan permainan tetap di PRSimCore; berkas ini hanya meneruskan input,
// menggerakkan pemain yang sedang berjalan bebas, dan menulis keadaan ke satu larik angka untuk digambar.
// Susunan larik harus sama dengan konstanta di Web/js/core.js.
#include "PRSim/PRBody.h"
#include "PRSim/PRBots.h"
#include "PRSim/PRFace.h"
#include "PRSim/PRNet.h"
#include "PRSim/PRProgress.h"
#include "PRSim/PRReplay.h"
#include "PRSim/PRSynth.h"

#include <memory>

using namespace PRSim;

namespace
{
constexpr double kStep = 1.0 / 60.0;
constexpr int kVillagers = 8, kBodies = kMaxPlayers + 1 + kVillagers;
// Letak penonton per level: X, dan jarak ke samping jalur.
constexpr double kVillagerSpots[kLevelCount][kVillagers][2] = {
    {{16.0, 4.6}, {40.0, -4.4}, {90.0, 4.4}, {129.0, -4.5}, {158.0, 4.8}, {176.0, -5.0}, {193.0, 4.8}, {207.0, 6.5}},
    {{12.0, 4.8}, {33.0, -5.4}, {54.0, 6.2}, {75.0, 5.2}, {92.0, -5.4}, {122.5, 5.2}, {166.0, -5.0}, {176.0, 6.2}},
    {{12.0, 4.8}, {26.0, -5.2}, {44.0, 5.2}, {57.0, -5.0}, {58.5, 5.2}, {163.0, -5.0}, {168.0, 5.4}, {177.0, -6.2}},
    {{12.0, 4.8}, {30.0, -5.0}, {56.5, 5.0}, {87.0, -5.0}, {113.0, 5.2}, {145.0, -5.2}, {162.0, 5.4}, {199.0, 6.2}},
    {{12.0, 4.8}, {32.0, -5.4}, {50.0, -5.4}, {53.0, 5.6}, {89.0, -5.2}, {121.0, 5.4}, {138.0, -5.6}, {173.0, 6.2}}};
// Tempat dalam satu angka: di bawah kLevelCount level tetap, mulai kLegs etape Tanpa Akhir. Sama dengan legCode di Web/js/core.js.
constexpr int kLegs = 1000, kLegsPerRoute = kMaxLeg + 1;
constexpr int kGripsAt = 80, kItemsAt = 140, kPlayersAt = 220, kBodiesAt = 280, kBodySize = 64, kStateSize = kBodiesAt + kBodies * kBodySize;
constexpr int kCueSize = 7, kMaxCues = 64;

struct Figure
{
    BodySolver Solver;
    Vec3 LastFeet;
    Vec3 SmoothVel;
    double Facing = 0.0;
    Face Look;
    Gesture Act = Gesture::None;
};

// Gerak bebas satu pemain di luar rumah.
struct Walker
{
    Vec3 Pos, Vel;
    PlayerMode LastMode = PlayerMode::Down;
};

// Penonton di level tetap memakai letak di atas; di etape yang dirakit letaknya dicari di tepi jalan yang kering dan kosong.
struct Crowd
{
    double Spots[kVillagers][2] = {};
    int Count = 0;

    void Place(const LevelMap& L)
    {
        Count = 0;
        if (L.Route() < 0)
        {
            for (const double (&At)[2] : kVillagerSpots[static_cast<int>(L.Id())]) { Spots[Count][0] = At[0]; Spots[Count++][1] = At[1]; }
            return;
        }
        for (int I = 0; I < kVillagers; ++I)
        {
            const double Side = I % 2 ? -1.0 : 1.0;
            for (double X = 12.0 + (L.GoalX() + 2.0 - 12.0) * I / (kVillagers - 1), End = X + 9.0; X < End; X += 1.5)
            {
                if (!IsClear(L, X, Side * 5.6)) { continue; }
                Spots[Count][0] = X;
                Spots[Count++][1] = Side * 5.6;
                break;
            }
        }
    }
    static bool IsClear(const LevelMap& L, double X, double Off)
    {
        const double Y = L.PathY(X) + Off, Ground = L.Sample(X, L.PathY(X)).Height;
        const TerrainSample At = L.Sample(X, Y);
        if (L.DeckHalf(X) > 0.0 || At.WaterDepth > 0.0 || std::fabs(At.Height - Ground) > 0.8) { return false; }
        for (const Beast& B : L.Def().Herd) { if (std::fabs(B.X - X) < 3.0) { return false; } }
        for (const Obstacle& O : L.GetObstacles()) { if ((O.Base - Vec3(X, Y, O.Base.Z)).Length2D() < O.Radius + 1.0) { return false; } }
        return true;
    }
};

struct Trail { double Time = -1.0; Vec3 Pos; };
constexpr int kTrail = 150; // 2,5 detik jejak prediksi

struct Game
{
    MatchSim Sim;
    std::vector<Bot> Bots;
    InterpolationBuffer Buffer;
    Snapshot View, Latest;
    LevelMap ViewLevel;
    Crowd Watching;
    Figure Figures[kBodies];
    PlayerInput Inputs[kMaxPlayers];
    Walker Walkers[kMaxPlayers];
    std::uint32_t Humans = 0; // bit per slot yang dipegang orang; sisanya bot
    int Human = -1;           // slot milik halaman ini
    int Autopilot = 0;
    std::unique_ptr<ReplayTape> Tape; // hanya ada selama Balap Waktu yang dimainkan sendiri
    PlayerInput Asked;                // input terakhir yang direkam

    // Tamu tidak menjalankan simulasi: ia menampilkan snapshot host dan hanya memprediksi langkahnya sendiri.
    bool bGuest = false;
    int GuardItem = -1;
    GuardMotion OwnGuard;
    PlayerMode Predicted = PlayerMode::Down;
    Trail Trails[kTrail];
    int NextTrail = 0;
    Vec3 Shown, Offset; // posisi sendiri yang terakhir digambar, dan sisa selisih yang diluruhkan supaya tidak melompat
    PlayerMode ShownMode = PlayerMode::Down;
    bool bShown = false;

    Game(const MatchConfig& C, double Delay, bool bSteady = false) : Sim(C), Buffer(Delay, 60.0, bSteady) {}
};

Game* G = nullptr;
LevelMap Dry; // level yang sedang digambar, dalam keadaan kering dan diam
// Level yang gambarnya sedang disiapkan sedikit demi sedikit sementara level lama masih dimainkan. Selama bDrafting, pertanyaan tentang medan dijawab dari sini.
LevelMap Draft;
int DraftPlace = -1;
bool bDrafting = false;
const LevelMap& Plan() { return bDrafting ? Draft : Dry; }
const LevelMap& Live() { return bDrafting ? Draft : G ? G->ViewLevel : Dry; }
double S[kStateSize];
double CueData[kCueSize * kMaxCues];
int NumCues = 0;
double SampleData[8];
std::vector<float> Sound;
AmbientSynth Ambient;
MusicComposer Composer{static_cast<std::uint64_t>(20250817)};
std::vector<MusicNote> Notes;
std::vector<double> NoteData;
Session Party;
std::vector<std::uint8_t> Incoming; // rekaman yang akan diputar ulang
char Text[1024]; // penyangga teks dan snapshot dari JavaScript
std::vector<std::uint8_t> Packet;
float AmbientBuffer[16384];

// Kemajuan dibaca dan ditulis halaman sebagai larik int, dengan urutan anggota seperti di PRProgress.h.
Progress Mine;
TripReport Trip;
Reward Gained;
Figure Dolls[2]; // peraga: 0 untuk gambar kecil, 1 yang berdiri di depan rumah saat lemari dibuka
double DollData[kBodySize];
static_assert(sizeof(Progress) == 18 * sizeof(int) && sizeof(TripReport) == 23 * sizeof(int) && sizeof(Reward) == 12 * sizeof(int));

void Put(double*& Out, const Vec3& V) { *Out++ = V.X; *Out++ = V.Y; *Out++ = V.Z; }


// Pemain yang berjalan bebas: percepatan halus dan tidak menembus rintangan, seperti CharacterMovement di Unreal.
void StepWalker(Walker& W, const PlayerInput& In, const LevelMap& L)
{
    const double Speed = 4.2 * L.Sample(W.Pos.X, W.Pos.Y).SpeedScale * (In.bBrace ? 0.45 : 1.0);
    W.Vel += (In.Move * Speed - W.Vel) * Clamp(kStep * 11.0, 0.0, 1.0);
    W.Pos += W.Vel * kStep;
    for (const Obstacle& O : L.GetObstacles())
    {
        if (O.Height <= 0.0) { continue; }
        Vec3 Away = W.Pos - O.Base;
        Away.Z = 0.0;
        const double Gap = O.Radius + 0.30, Dist = Away.Length2D();
        if (Dist < Gap && Dist > 1e-6) { W.Pos += Away * ((Gap - Dist) / Dist); }
    }
    W.Pos.X = Clamp(W.Pos.X, -18.0, L.Length() + 11.0);
    const double Mid = L.PathY(W.Pos.X);
    W.Pos.Y = Clamp(W.Pos.Y, Mid - 17.0, Mid + 17.0);
}

void WalkHumans()
{
    for (int I = 0; I < kMaxPlayers; ++I)
    {
        const MatchPlayer* P = G->Sim.FindPlayer(I);
        if (!P || !((G->Humans >> I) & 1u)) { continue; }
        Walker& W = G->Walkers[I];
        if (P->Mode == PlayerMode::Free)
        {
            if (W.LastMode != PlayerMode::Free || !P->bExternalMove) { W.Pos = P->Pos; W.Vel = Vec3(); }
            StepWalker(W, G->Inputs[I], G->Sim.GetLevel());
            G->Sim.SetFreePosition(I, W.Pos);
        }
        W.LastMode = P->Mode;
    }
}

// ---- Prediksi tamu: aturan geraknya sama dengan di host, lalu dikoreksi perlahan ke jawaban host.
Vec3& PredictedPos() { return G->Predicted == PlayerMode::Inside ? G->OwnGuard.Pos : G->Walkers[G->Human].Pos; }
Vec3 HostPos()
{
    const NetPlayer& Me = G->Latest.Players[G->Human];
    return Me.Mode == PlayerMode::Inside ? Vec3(G->Latest.GuardPos.X, G->Latest.GuardPos.Y, 0.0) : Me.Pos;
}
bool IsPredicting() { return G->Predicted == PlayerMode::Free || G->Predicted == PlayerMode::Inside; }

void Predict(double Now)
{
    if (!IsPredicting()) { return; }
    const PlayerInput& In = G->Inputs[G->Human];
    if (G->Predicted == PlayerMode::Inside)
    {
        const Snapshot& V = G->Latest;
        const ItemState Held = G->GuardItem >= 0 ? V.Items[G->GuardItem].State : ItemState::Upright;
        const double Speed = HouseInteriorSystem::GuardSpeed(V.GuardTarget, G->GuardItem, Held, In.bInteract);
        HouseInteriorSystem::MoveGuard(G->OwnGuard, In.Move, HouseInteriorSystem::ComputeLean(V.Rot, Vec3()), Speed, kStep);
    }
    else { StepWalker(G->Walkers[G->Human], In, G->ViewLevel); }
    G->Trails[G->NextTrail] = {Now, PredictedPos()};
    G->NextTrail = (G->NextTrail + 1) % kTrail;
}

// At = saat halaman ini mengirim input yang sedang dipakai host, ditambah lama pemakaiannya. Negatif bila belum diketahui.
void Reconcile(double At)
{
    const NetPlayer& Me = G->Latest.Players[G->Human];
    if (!Me.bActive) { return; }
    const Vec3 Host = HostPos();
    if (Me.Mode != G->Predicted)
    {
        G->Predicted = Me.Mode;
        for (Trail& T : G->Trails) { T = Trail(); }
        if (!IsPredicting()) { return; } // langkah terakhir tetap ditampilkan sampai tampilan yang tertunda menyusul
        G->Walkers[G->Human] = Walker();
        G->OwnGuard = GuardMotion();
        PredictedPos() = Host;
        return;
    }
    if (!IsPredicting()) { return; }
    G->OwnGuard.Stun = G->Latest.GuardStun;
    const Trail* Then = nullptr;
    for (const Trail& T : G->Trails) { if (T.Time >= 0.0 && At >= 0.0 && (!Then || std::fabs(T.Time - At) < std::fabs(Then->Time - At))) { Then = &T; } }
    if (!Then) { return; }
    Vec3 Error = Host - Then->Pos;
    Error.Z = 0.0;
    const Vec3 Shift = Error.Length2D() > 2.0 ? Error : Error * 0.2;
    PredictedPos() += Shift;
    G->Offset -= Shift;
    for (Trail& T : G->Trails) { T.Pos += Shift; }
}

// Tubuh sendiri digambar dari prediksi, bukan dari snapshot yang tertunda. Setiap perpindahan sumber dan koreksi diluruhkan,
// jadi tubuh meluncur ke tempat barunya, misalnya saat memegang rumah.
void ShowOwn(Snapshot& V, double Dt)
{
    NetPlayer& Own = V.Players[G->Human];
    if (!Own.bActive) { return; }
    const bool bInside = Own.Mode == PlayerMode::Inside;
    Vec3 Pos = bInside ? Vec3(V.GuardPos.X, V.GuardPos.Y, 0.0) : Own.Pos;
    if (bInside && G->Predicted == PlayerMode::Inside) { Pos = G->OwnGuard.Pos; }
    else if (Own.Mode == PlayerMode::Free && G->Predicted != PlayerMode::Inside && G->Walkers[G->Human].Pos.Length2D() > 0.0) { Pos = G->Walkers[G->Human].Pos; }
    if (Own.Mode != G->ShownMode)
    {
        const bool bSameSpace = G->bShown && !bInside && G->ShownMode != PlayerMode::Inside;
        G->Offset = bSameSpace ? G->Shown - Pos : Vec3();
        G->ShownMode = Own.Mode;
    }
    G->Offset *= std::exp(-10.0 * std::max(0.0, Dt));
    G->Offset.Z = 0.0;
    if (!(G->Offset.Length2D() < 2.0)) { G->Offset = Vec3(); }
    Pos += G->Offset;
    G->Shown = Pos;
    G->bShown = true;
    if (bInside) { V.GuardPos = Pos; Own.Pos = V.Pos + V.Rot.Rotate({Pos.X, Pos.Y, CarryTuning().FloorZ}); }
    else { Own.Pos.X = Pos.X; Own.Pos.Y = Pos.Y; }
}

void Pose(BodyInput& In, Gesture Act)
{
    In.bWave = Act == Gesture::Wave;
    In.bCheer = Act == Gesture::Cheer;
    In.bHammer = Act == Gesture::Hammer;
    In.Droop = Act == Gesture::Droop ? 1.0 : 0.0;
}

// Salinan logika tampilan APRCharacter::AnimateBody.
void AnimatePlayer(int Slot, double Dt, double*& Out)
{
    const Snapshot& V = G->View;
    const NetPlayer& Me = V.Players[Slot];
    Figure& F = G->Figures[Slot];
    const CarryTuning T;
    BodyInput In;
    const Reaction React = ReactPlayer(V, Slot);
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
        for (int I = 0; I < kItemCount; ++I)
        {
            if (!V.Items[I].bHeld) { continue; }
            const Vec3 Hold = V.Pos + V.Rot.Rotate({V.Items[I].X, V.Items[I].Y, T.FloorZ + Clamp(GetItemDef(I).Half.Z * 1.4, 0.3, 1.2)});
            const Vec3 To = Hold - Feet;
            F.Facing = std::atan2(To.Y, To.X);
            In.bHands = true;
            for (int H = 0; H < 2; ++H) { In.Hands[H] = Hold + Vec3(-std::sin(F.Facing), std::cos(F.Facing), 0.0) * (H == 0 ? -0.18 : 0.18); }
        }
    }
    else
    {
        In.Ground = [](double X, double Y) { return G->ViewLevel.Sample(X, Y).Height; };
        In.bDown = Me.Mode == PlayerMode::Down;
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
        In.bHands = React.Act != Gesture::Cheer; // sudah sampai: pegangan dilepas untuk bersorak
        In.Hands[0] = Handle - Along * (0.17 * Order);
        In.Hands[1] = Handle + Along * (0.17 * Order);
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
    Ease(F.Look, React.Look, Dt);
    F.Act = React.Act == Gesture::Hammer && F.SmoothVel.Length2D() > 0.6 ? Gesture::None : React.Act; // memaku sambil berdiri di tempat
    In.Strain = F.Act == Gesture::Hammer ? 0.0 : F.Look.Effort * 0.8;
    Pose(In, F.Act);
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
    const Reaction React = ReactGrandma(V);
    Ease(F.Look, React.Look, Dt);
    Pose(In, React.Act);
    if (F.Look.Fear > 0.5 && !In.bDown)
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
    if (Index >= G->Watching.Count) { return false; }
    const double (&Spot)[2] = G->Watching.Spots[Index];
    const double X = Spot[0], Y = G->ViewLevel.PathY(X) + Spot[1];
    if (std::fabs(V.Pos.X - X) > 60.0) { return false; }
    Figure& F = G->Figures[kMaxPlayers + 1 + Index];
    const Reaction React = ReactVillager(V, std::fabs(V.Pos.X - X));
    BodyInput In;
    In.Root = {X, Y, G->ViewLevel.Sample(X, Y).Height};
    In.Yaw = std::atan2(V.Pos.Y - Y, V.Pos.X - X);
    Pose(In, React.Act);
    Ease(F.Look, React.Look, Dt);
    F.Solver.Step(Dt, In);
    return true;
}

void WriteFigure(const Figure& F, bool bVisible, double* Out)
{
    const BodyPose& P = F.Solver.GetPose();
    Out[0] = bVisible;
    Out[1] = P.Yaw;
    Out[2] = F.Look.Fear;
    Out[3] = F.Look.Effort;
    Out[4] = bVisible && F.Solver.FootLanded();
    double* At = Out + 8;
    for (const Vec3* V : {&P.Pelvis, &P.Chest, &P.Neck, &P.Head}) { Put(At, *V); }
    for (const Vec3(*V)[2] : {&P.Shoulder, &P.Elbow, &P.Hand, &P.Hip, &P.Knee, &P.Foot}) { Put(At, (*V)[0]); Put(At, (*V)[1]); }
    for (const double V : {F.Look.Joy, F.Look.Sad, F.Look.Cross, F.Look.Pain, F.Look.Talk, static_cast<double>(F.Act)}) { *At++ = V; }
}

int WriteNotes()
{
    NoteData.clear();
    for (const MusicNote& N : Notes) { NoteData.insert(NoteData.end(), {N.Time, static_cast<double>(N.Voice), static_cast<double>(N.Pitch), N.Gain, N.Length}); }
    return static_cast<int>(Notes.size());
}

LevelId ToLevel(int Level) { return static_cast<LevelId>(Level >= 0 && Level < kLevelCount ? Level : 0); }

LevelMap ToMap(int Place) { return Place >= kLegs ? LevelMap((Place - kLegs) / kLegsPerRoute, (Place - kLegs) % kLegsPerRoute) : LevelMap(ToLevel(Place)); }
int PlaceOf(const LevelMap& L) { return L.Route() < 0 ? static_cast<int>(L.Id()) : kLegs + L.Route() * kLegsPerRoute + L.Leg(); }
// Mode di halaman web: Tantangan Harian (2) memakai aturan Cerita, jadi nomor sesudahnya bergeser satu.
MatchMode ToMode(int Mode)
{
    constexpr MatchMode Modes[] = {MatchMode::Story, MatchMode::TimeAttack, MatchMode::Story, MatchMode::Challenge, MatchMode::Endless};
    return Modes[Mode >= 0 && Mode < 5 ? Mode : 0];
}

// Sky: cuaca pilihan pemain, atau -1 supaya berganti sepanjang jalan. Rule hanya dibaca Mode Tantangan. Untuk Tanpa Akhir, Level adalah tempat etape pertamanya.
// Gambar tertinggal tepat satu langkah: cukup untuk interpolasi tanpa menebak, dan tombol terasa secepat mungkin.
constexpr double kShowDelay = 1.0 / 60.0;
void NewGame(double Seed, int Level, int Mode, int Rule, int Sky, double Difficulty, double Skill, double Delay, bool bSteady = false)
{
    delete G;
    MatchConfig C;
    const LevelMap First = ToMap(Level);
    C.Level = First.Id();
    C.Mode = First.Route() >= 0 ? MatchMode::Endless : ToMode(Mode) == MatchMode::Endless ? MatchMode::Story : ToMode(Mode);
    C.Rule = Rule > 0 && Rule < kTwistCount ? static_cast<Twist>(Rule) : Twist::None;
    C.Route = std::max(0, First.Route());
    C.Leg = First.Leg();
    C.Seed = static_cast<std::uint64_t>(Seed);
    C.Difficulty = Clamp(Difficulty, 0.0, 1.0);
    C.Sky = Sky >= 0 && Sky < kWeatherCount ? Sky : -1;
    G = new Game(C, Delay, bSteady);
    G->ViewLevel = Dry = First;
    G->Watching.Place(First);
    for (int I = 0; I < kMaxPlayers; ++I) { G->Bots.emplace_back(I, Skill, C.Seed); }
    NumCues = 0;
}

// Input dari halaman lain tidak dipercaya: nilai tak hingga ditolak dan besarnya dibatasi.
void SetHumanInput(int Slot, double X, double Y, double Lift, double Turn, bool bBrace, bool bInteract, bool bPush)
{
    if (!std::isfinite(X) || !std::isfinite(Y) || !std::isfinite(Lift) || !std::isfinite(Turn)) { return; }
    PlayerInput& In = G->Inputs[Slot];
    In.Move = ClampLength({Clamp(X, -1.0, 1.0), Clamp(Y, -1.0, 1.0), 0.0}, 1.0);
    In.Lift = Clamp(Lift, -1.0, 1.0);
    In.Turn = Clamp(Turn, -1.0, 1.0);
    In.bBrace = bBrace;
    In.bInteract = bInteract;
    In.bPush = bPush;
}
void StartSolo(double Seed, int Level, int Mode, int Rule, int Sky, int Team, bool bHuman, bool bGuard, double Difficulty, double Skill)
{
    NewGame(Seed, Level, Mode, Rule, Sky, Difficulty, Skill, kShowDelay);
    Team = std::max(kMinPlayers, std::min(kMaxPlayers, Team));
    const int GuardSlot = bHuman && bGuard ? 0 : Team - 1;
    for (int I = 0; I < Team; ++I) { G->Sim.AddPlayer(I, I == GuardSlot ? PlayerRole::Guard : PlayerRole::Carrier); }
    if (!bHuman) { return; }
    G->Human = 0;
    G->Humans = 1u;
    if (G->Sim.GetMode() != MatchMode::TimeAttack || Seed != static_cast<double>(kRaceSeed) || Skill != kCrewSkill) { return; }
    for (int I = 0; I < 3; ++I) { if (Difficulty == kTierDifficulty[I]) { G->Tape = std::make_unique<ReplayTape>(ReplayHead{Level, Team, I + 1, bGuard}); } }
}
// Input pemain yang direkam: yang dipakai simulasi sama persis dengan yang disimpan.
void Ask(const PlayerInput& In)
{
    G->Asked = In;
    SetHumanInput(G->Human, In.Move.X, In.Move.Y, In.Lift, In.Turn, In.bBrace, In.bInteract, In.bPush);
}
bool Request(const ReplayRequest& R)
{
    if (!G || G->bGuest || G->Human < 0) { return false; }
    if (G->Tape && G->Sim.GetPhase() != MatchPhase::Finished) { G->Tape->Request(R); }
    if (R.Act == ReplayAct::Grab) { return G->Sim.RequestGrab(G->Human, R.Value); }
    if (R.Act == ReplayAct::Callout) { return G->Sim.RequestCallout(G->Human); }
    G->Sim.RequestRelease(G->Human);
    return true;
}
// Satu langkah permainan di host: bot berpikir, orang berjalan, lalu simulasi maju.
void Advance()
{
    for (int I = 0; I < kMaxPlayers; ++I)
    {
        if (!G->Sim.FindPlayer(I)) { continue; }
        const std::uint32_t People = G->Autopilot ? G->Humans & ~(1u << G->Human) : G->Humans;
        if ((People >> I) & 1u) { G->Sim.SetInput(I, G->Inputs[I]); continue; }
        const BotCommand K = G->Bots[static_cast<size_t>(I)].Think(kStep, G->Sim, People);
        G->Sim.SetInput(I, K.Input);
        G->Inputs[I] = K.Input;
        if (K.Grab >= 0) { G->Sim.RequestGrab(I, K.Grab); }
        if (K.bRelease) { G->Sim.RequestRelease(I); }
        if (K.bCallout) { G->Sim.RequestCallout(I); }
    }
    WalkHumans();
    if (G->Tape && G->Sim.GetPhase() != MatchPhase::Finished) { G->Tape->Step(G->Asked); }
    G->Sim.Step(kStep);
}
bool IsPerson(int Slot) { return G && Slot >= 0 && Slot < kMaxPlayers && ((G->Humans >> Slot) & 1u); }
bool ValidSlot(int Slot) { return Slot >= 0 && Slot < kMaxPlayers; }
} // namespace

extern "C"
{
void __wasm_call_ctors();
#define PR_EXPORT(Name) __attribute__((export_name(#Name))) Name

void PR_EXPORT(pr_boot)() { __wasm_call_ctors(); }

// Tanpa manusia, semua peran dijalankan bot (dipakai latar menu dan uji).
void PR_EXPORT(pr_start)(double Seed, int Level, int Mode, int Rule, int Sky, int Team, int bHuman, int bGuard, double Difficulty, double Skill)
{
    StartSolo(Seed, Level, Mode, Rule, Sky, Team, bHuman != 0, bGuard != 0, Difficulty, Skill);
    G->Buffer.Push(CaptureSnapshot(G->Sim), 0.0);
}

void PR_EXPORT(pr_input)(double X, double Y, double Lift, double Turn, int bBrace, int bInteract, int bPush)
{
    if (!G || G->Human < 0) { return; }
    if (G->Tape && std::isfinite(X) && std::isfinite(Y) && std::isfinite(Lift) && std::isfinite(Turn))
    {
        PlayerInput In;
        In.Move = {X, Y, 0.0};
        In.Lift = Lift;
        In.Turn = Turn;
        In.bBrace = bBrace != 0;
        In.bInteract = bInteract != 0;
        In.bPush = bPush != 0;
        Ask(ReplayTape::Rounded(In));
        return;
    }
    SetHumanInput(G->Human, X, Y, Lift, Turn, bBrace != 0, bInteract != 0, bPush != 0);
}

// Bot memegang kendali slot manusia. Dipakai uji otomatis untuk melewati jalur input yang sama dengan pemain.
void PR_EXPORT(pr_autopilot)(int bOn) { if (G && G->Human >= 0) { G->Autopilot = bOn; G->Tape.reset(); } }

int PR_EXPORT(pr_grab)(int Grip) { return Request({ReplayAct::Grab, Grip}); }
void PR_EXPORT(pr_release)() { Request({ReplayAct::Release, -1}); }
int PR_EXPORT(pr_callout)() { return Request({ReplayAct::Callout, -1}); }

// ---- Papan peringkat: rekaman Balap Waktu yang baru selesai, dan pemutarnya di server.
double PR_EXPORT(pr_race_seed)() { return static_cast<double>(kRaceSeed); }
double PR_EXPORT(pr_tier)(int Tier) { return kTierDifficulty[std::max(1, std::min(3, Tier)) - 1]; }
double PR_EXPORT(pr_crew_skill)() { return kCrewSkill; }
int PR_EXPORT(pr_tape_size)() { return G && G->Tape && G->Tape->IsValid() && G->Sim.GetPhase() == MatchPhase::Finished ? static_cast<int>(G->Tape->Bytes().size()) : 0; }
const std::uint8_t* PR_EXPORT(pr_tape)() { return G && G->Tape ? G->Tape->Bytes().data() : nullptr; }
std::uint8_t* PR_EXPORT(pr_tape_room)(int Size) { Incoming.assign(static_cast<size_t>(std::max(0, std::min(static_cast<int>(kMaxReplayBytes), Size))), 0); return Incoming.data(); }
// Memutar isi pr_tape_room. Hasil: 1 sampai di tujuan (baca pr_race), 0 tidak sampai, -1 rekamannya rusak.
int PR_EXPORT(pr_replay)()
{
    ReplayReader Reader(Incoming.data(), Incoming.size());
    if (!Reader.IsValid()) { return -1; }
    const ReplayHead& H = Reader.GetHead();
    StartSolo(static_cast<double>(kRaceSeed), H.Level, 1, 0, -1, H.Team, true, H.bGuard, kTierDifficulty[H.Tier - 1], kCrewSkill);
    G->Tape.reset();
    std::vector<ReplayRequest> Requests;
    PlayerInput In;
    while (G->Sim.GetPhase() != MatchPhase::Finished && Reader.Next(Requests, In))
    {
        for (const ReplayRequest& R : Requests) { Request(R); }
        Ask(In);
        Advance();
    }
    const bool bArrived = G->Sim.GetPhase() == MatchPhase::Finished;
    return (bArrived && Reader.Next(Requests, In)) || !Reader.IsValid() ? -1 : bArrived; // rekaman asli berakhir tepat saat tiba
}
int PR_EXPORT(pr_replay_head)(int Field)
{
    const ReplayHead H = ReplayReader(Incoming.data(), Incoming.size()).GetHead();
    const int Values[] = {H.Level, H.Team, H.Tier, H.bGuard};
    return Field >= 0 && Field < 4 ? Values[Field] : 0;
}

// ---- Main bersama, sisi host: PRSim::Session memegang aturan lobi, sama seperti GameMode di Unreal.
char* PR_EXPORT(pr_text)() { return Text; }
void PR_EXPORT(pr_party_open)() { Party = Session(); Party.MinPlayersToStart = 1; } // bot mengisi tempat kosong
// Text berisi nama lalu token, masing-masing diakhiri nol. Hasil: slot, atau -1 - JoinError.
int PR_EXPORT(pr_party_join)()
{
    Text[sizeof(Text) - 1] = 0;
    const std::string Name(Text);
    const char* Token = Text + std::min(Name.size() + 1, sizeof(Text) - 1);
    const JoinResult R = Party.Join(Name, Token);
    return R.Error == JoinError::None ? R.Slot : -1 - static_cast<int>(R.Error);
}
void PR_EXPORT(pr_party_drop)(int Slot) { Party.Disconnect(Slot); }
void PR_EXPORT(pr_party_leave)(int Slot) { Party.Leave(Slot); }
int PR_EXPORT(pr_party_character)(int Slot, int Character) { return Party.SelectCharacter(Slot, Character); }
void PR_EXPORT(pr_party_guard)(int Slot, int bWants) { Party.SetWantsGuard(Slot, bWants != 0); }
// Host yang memulai; hitung mundurnya memberi waktu bersiap, jadi tidak ada tombol siap per orang.
int PR_EXPORT(pr_party_go)(int Slot, int Team)
{
    Party.TeamSize = Team;
    for (int I = 0; I < kMaxPlayers; ++I) { Party.SetReady(I, true); }
    const bool bGo = Party.RequestStart(Slot);
    if (!bGo) { for (int I = 0; I < kMaxPlayers; ++I) { Party.SetReady(I, false); } }
    return bGo;
}
int PR_EXPORT(pr_party_step)(double Dt)
{
    // Hitung mundur yang batal menyisakan tanda siap, padahal tanda itu mengunci pilihan tokoh.
    if (Party.GetPhase() == SessionPhase::Lobby) { for (int I = 0; I < kMaxPlayers; ++I) { Party.SetReady(I, false); } }
    return Party.Step(Dt);
}
int PR_EXPORT(pr_party_phase)() { return static_cast<int>(Party.GetPhase()); }
double PR_EXPORT(pr_party_countdown)() { return Party.GetCountdown(); }
void PR_EXPORT(pr_party_finish)() { Party.FinishMatch(); }
void PR_EXPORT(pr_party_lobby)() { Party.ReturnToLobby(); }
int PR_EXPORT(pr_party_slot)(int Slot, int Field)
{
    if (!ValidSlot(Slot)) { return 0; }
    const SessionSlot& P = Party.GetSlots()[static_cast<size_t>(Slot)];
    const int Values[] = {P.bUsed, P.bConnected, P.Character, P.bWantsGuard, P.Role == PlayerRole::Guard};
    return Field >= 0 && Field < 5 ? Values[Field] : 0;
}
const char* PR_EXPORT(pr_party_name)(int Slot) { return ValidSlot(Slot) ? Party.GetSlots()[static_cast<size_t>(Slot)].Name.c_str() : ""; }

// Mulai pertandingan dari isi lobi. Bot mengisi sampai Team orang; urutannya sama dengan APRGameMode::StartMatch.
void PR_EXPORT(pr_party_begin)(double Seed, int Level, int Mode, int Rule, int Sky, int Team, double Difficulty, double Skill, int Self)
{
    NewGame(Seed, Level, Mode, Rule, Sky, Difficulty, Skill, kShowDelay);
    const auto& Members = Party.GetSlots();
    bool bGuard = false;
    int Count = 0;
    for (int I = 0; I < kMaxPlayers; ++I)
    {
        const SessionSlot& P = Members[static_cast<size_t>(I)];
        if (!P.bUsed) { continue; }
        G->Sim.AddPlayer(I, P.Role);
        if (P.bConnected) { G->Humans |= 1u << I; }
        bGuard |= P.Role == PlayerRole::Guard;
        ++Count;
    }
    Team = std::max(kMinPlayers, std::min(kMaxPlayers, Team));
    for (int I = 0; I < kMaxPlayers && Count < Team; ++I)
    {
        if (Members[static_cast<size_t>(I)].bUsed) { continue; }
        G->Sim.AddPlayer(I, bGuard ? PlayerRole::Carrier : PlayerRole::Guard);
        bGuard = true;
        ++Count;
    }
    G->Human = Self;
    G->Buffer.Push(CaptureSnapshot(G->Sim), 0.0);
}
// Orang pergi atau kembali: bot menggantikan selama ia tidak ada.
void PR_EXPORT(pr_person)(int Slot, int bOn)
{
    if (!G || G->bGuest || !G->Sim.FindPlayer(Slot)) { return; }
    G->Inputs[Slot] = PlayerInput();
    if (bOn) { G->Humans |= 1u << Slot; return; }
    G->Humans &= ~(1u << Slot);
    G->Sim.ReleaseFreePosition(Slot);
}
void PR_EXPORT(pr_remote)(int Slot, double X, double Y, double Lift, int Flags)
{
    if (IsPerson(Slot) && !G->bGuest) { SetHumanInput(Slot, X, Y, Lift, ((Flags & 16) != 0 ? 1.0 : 0.0) - ((Flags & 8) != 0 ? 1.0 : 0.0), (Flags & 1) != 0, (Flags & 2) != 0, (Flags & 4) != 0); }
}
// Permintaan sesaat dari pemain lain: 1 pegang, 2 lepas, 3 aba-aba. MatchSim memeriksa jarak dan perannya.
int PR_EXPORT(pr_remote_do)(int Slot, int Kind, int Value)
{
    if (!IsPerson(Slot) || G->bGuest) { return 0; }
    if (Kind == 1) { return G->Sim.RequestGrab(Slot, Value); }
    if (Kind == 2) { G->Sim.RequestRelease(Slot); return 1; }
    return Kind == 3 && G->Sim.RequestCallout(Slot);
}
const std::uint8_t* PR_EXPORT(pr_snapshot)() { Packet = G ? EncodeSnapshot(CaptureSnapshot(G->Sim)) : std::vector<std::uint8_t>(); return Packet.data(); }
int PR_EXPORT(pr_snapshot_len)() { return static_cast<int>(Packet.size()); }

// ---- Main bersama, sisi tamu
void PR_EXPORT(pr_guest)(int Slot, int Level)
{
    NewGame(1.0, Level, 0, 0, -1, 0.5, 0.8, 0.12, true);
    G->bGuest = true;
    G->Human = ValidSlot(Slot) ? Slot : 0;
}
// Snapshot sepanjang Length byte ada di Text. 0 bila rusak.
int PR_EXPORT(pr_receive)(int Length, double Now, double At, int GuardItem)
{
    if (!G || !G->bGuest || Length <= 0 || Length > static_cast<int>(sizeof(Text))) { return 0; }
    const std::vector<std::uint8_t> Bytes(reinterpret_cast<const std::uint8_t*>(Text), reinterpret_cast<const std::uint8_t*>(Text) + Length);
    Snapshot In;
    if (!DecodeSnapshot(Bytes, In) || (In.Route < 0 ? In.Level != Dry.Id() || Dry.Route() >= 0 : In.Route != Dry.Route())) { return 0; }
    G->Buffer.Push(In, Now);
    if (G->Buffer.Size() > 1 && In.Tick < G->Latest.Tick) { return 1; } // terlambat: cukup untuk interpolasi
    G->Latest = In;
    G->GuardItem = GuardItem >= 0 && GuardItem < kItemCount ? GuardItem : -1;
    Reconcile(At);
    return 1;
}

// Satu langkah tetap 1/60 detik. Now adalah jam tampilan, dipakai interpolasi.
void PR_EXPORT(pr_step)(double Now)
{
    if (!G) { return; }
    if (G->bGuest) { Predict(Now); return; }
    Advance();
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
    Snapshot& V = G->View;
    if (V.Route >= 0 && (V.Route != G->ViewLevel.Route() || V.Leg != G->ViewLevel.Leg())) { G->ViewLevel = LevelMap(V.Route, V.Leg); G->Watching.Place(G->ViewLevel); } // etape berikutnya
    G->ViewLevel.SetWetness(V.Wetness);
    G->ViewLevel.SetBridgeRoll(V.BridgeRoll);
    G->ViewLevel.SetClock(V.Clock);
    for (int I = 0; I < G->ViewLevel.NumHerd(); ++I) { G->ViewLevel.SetHerdAway(I, V.Herd[I]); }
    const CarryTuning T;
    if (G->bGuest) { ShowOwn(V, Dt); }
    const NetPlayer* Me = G->Human >= 0 ? &V.Players[G->Human] : nullptr;
    int NearGrip = -1, MyGrip = -1;
    bool Footing[kGripCount];
    for (int I = 0; I < kGripCount; ++I) { Footing[I] = G->ViewLevel.HasFooting(V.Pos + V.Rot.Rotate(HouseCarryingSystem::GripLocal(I, T))); }
    if (Me)
    {
        double Best = 1.6;
        for (int I = 0; I < kGripCount; ++I)
        {
            if (V.Grips[I].PlayerId == G->Human) { MyGrip = I; }
            if (Me->Mode != PlayerMode::Free || Me->Role != PlayerRole::Carrier || V.Grips[I].PlayerId >= 0 || !Footing[I]) { continue; }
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
        V.GuardStun, static_cast<double>(V.GuardTarget), static_cast<double>(G->bGuest ? G->GuardItem : G->Sim.GetInterior().GetGuard().TargetItem), V.CartX, V.CartSide,
        (V.Pos - G->ViewLevel.GoalPosition()).Length2D(), RadToDeg(V.Rot.Tilt()), V.Pos.X, V.Pos.Y, V.Pos.Z,
        V.Rot.W, V.Rot.X, V.Rot.Y, V.Rot.Z, V.Vel.X, V.Vel.Y, V.Vel.Z,
        Me ? static_cast<double>(Me->Mode) : -1.0, static_cast<double>(NearGrip), static_cast<double>(MyGrip),
        MyGrip >= 0 ? V.Grips[MyGrip].Stamina : 1.0, MyGrip >= 0 ? V.Grips[MyGrip].Slip : 0.0, MyGrip >= 0 ? V.Grips[MyGrip].Load : 0.0,
        LocalUp.X, LocalUp.Y, static_cast<double>(G->Human), V.Herd[0], V.Herd[1], V.Herd[2],
        static_cast<double>(V.Forecast), V.Wind, G->ViewLevel.Wash(), V.Topple, V.Sway,
        V.Phase == MatchPhase::Broken ? 1.0 - SmoothStep(0.0, 1.0, V.Repair) : 0.0,
        V.Falling.IsActive() ? static_cast<double>(V.Falling.Kind) : -1.0, V.Falling.Pos.X, V.Falling.Pos.Y, V.Falling.Pos.Z, V.Falling.Left,
        static_cast<double>(PlaceOf(G->ViewLevel)), V.Meters, V.Rest, static_cast<double>(V.bFailed)};
    static_assert(kMaxHerd == 3);
    static_assert(sizeof(Head) / sizeof(double) <= kGripsAt);
    std::copy(std::begin(Head), std::end(Head), S);

    double* Out = S + kGripsAt;
    for (int I = 0; I < kGripCount; ++I) { const NetGrip& N = V.Grips[I]; *Out++ = N.PlayerId; *Out++ = N.Stamina; *Out++ = N.Slip; *Out++ = N.Load; *Out++ = N.Lift; *Out++ = Footing[I]; }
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
        WriteFigure(G->Figures[I], bVisible, At);
    }
}

// Peraga di luar pertandingan: berdiri di tempat memakai pose yang sama dengan pemain.
double* PR_EXPORT(pr_doll)(int Which, double X, double Y, double Z, double Yaw, int Act, double Dt)
{
    Figure& F = Dolls[Which == 1];
    BodyInput In;
    In.Root = {X, Y, Z};
    In.Yaw = Yaw;
    F.Act = static_cast<Gesture>(Act);
    Pose(In, F.Act);
    Face Want;
    Want.Joy = Act == 0 ? 0.5 : 1.0;
    if (Dt > 0.0) { Ease(F.Look, Want, Dt); } else { F.Look = Want; }
    F.Solver.Step(Dt, In);
    WriteFigure(F, true, DollData);
    return DollData;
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

// Balap Waktu: hukuman barang, nenek, dan rumah dalam detik, waktu akhir, lalu medali (0 tanpa, 1 perunggu, 2 perak, 3 emas).
double PR_EXPORT(pr_race)(int Index)
{
    if (!G) { return 0.0; }
    const RaceCard& R = G->Sim.GetRace();
    const double Values[] = {R.Items, R.Grandma, R.House, R.Total, static_cast<double>(R.Won)};
    return Index >= 0 && Index < 5 ? Values[Index] : 0.0;
}
double PR_EXPORT(pr_medal)(int Level, int Index) { return Index >= 0 && Index < 3 ? GetLevelDef(ToLevel(Level)).Medals[Index] : 0.0; }

// ---- Kemajuan pemain di perangkat ini. Aturannya di PRProgress; halaman hanya menyimpan dan menampilkan.
int* PR_EXPORT(pr_progress)() { return reinterpret_cast<int*>(&Mine); }
void PR_EXPORT(pr_progress_repair)(int Today) { Mine.Repair(Today); }
int* PR_EXPORT(pr_trip)() { return reinterpret_cast<int*>(&Trip); }
void PR_EXPORT(pr_report)(int Slot, int Tier, int People, int Day) { Trip = G && !G->bGuest ? MakeReport(G->Sim, Slot, Tier, People, Day) : TripReport(); }
int* PR_EXPORT(pr_collect)(int Today) { Gained = Collect(Mine, Trip, Today); return reinterpret_cast<int*>(&Gained); }
int PR_EXPORT(pr_owns)(int Wear) { return Mine.Owns(Wear); }
int PR_EXPORT(pr_buy)(int Wear) { return Mine.Buy(Wear); }
int PR_EXPORT(pr_price)(int Wear) { return WearPrice(Wear); }
int PR_EXPORT(pr_unlock_level)(int Character) { return UnlockLevel(Character); }
int PR_EXPORT(pr_level_for)(int Xp) { return LevelForXp(Xp); }
int PR_EXPORT(pr_level_xp)(int Level) { return XpForLevel(Level); }
int PR_EXPORT(pr_rule_of_day)(int Day) { return static_cast<int>(RuleOfDay(Day)); }
int PR_EXPORT(pr_route_of_day)(int Day) { return RouteOfDay(Day); }
int PR_EXPORT(pr_daily)(int Day, int Field)
{
    const DailyChallenge D = GetDaily(Day);
    const int Values[] = {static_cast<int>(D.Level), D.Tier, D.Seed, static_cast<int>(D.Goal), D.Target};
    return Field >= 0 && Field < 5 ? Values[Field] : 0;
}

// Medan pada cuaca saat ini: tinggi, jenis permukaan, kedalaman air. bBase memberi dasar sungai di bawah papan jembatan.
double* PR_EXPORT(pr_sample)(double X, double Y, int bBase)
{
    const LevelMap& L = bBase ? Plan() : Live();
    if (bBase && L.DeckHalf(X) > 0.0 && L.SectionAt(X) != Section::Ridge) // punggungan adalah tanah, bukan papan
    {
        const double Mid = L.DeckMid(X), Edge = L.DeckHalf(X) + 0.02;
        if (std::fabs(Y - Mid) < Edge) { Y = Mid + (Y >= Mid ? Edge : -Edge); }
    }
    const TerrainSample T = L.Sample(X, Y);
    SampleData[0] = T.Height;
    SampleData[1] = static_cast<double>(T.Type);
    SampleData[2] = T.WaterDepth;
    SampleData[3] = L.PathY(X);
    return SampleData;
}
// Bentuk level: jumlah bagian, tujuan, panjang, lalu pasangan (awal, jenis) tiap bagian.
void PR_EXPORT(pr_level)(int Level) { Dry = ToMap(Level); }
// Mulai atau lanjutkan rancangan level; -1 mengembalikan semua pertanyaan medan ke level yang sedang dimainkan.
void PR_EXPORT(pr_draft)(int Level)
{
    bDrafting = Level >= 0;
    if (bDrafting && Level != DraftPlace) { Draft = ToMap(Level); DraftPlace = Level; }
}
double* PR_EXPORT(pr_stages)()
{
    static double Out[3 + 2 * (kMaxStages + 1)];
    const LevelMap& L = Plan();
    Out[0] = L.NumStages();
    Out[1] = L.GoalX();
    Out[2] = L.Length();
    for (int I = 0; I < L.NumStages(); ++I) { Out[3 + I * 2] = L.StageFrom(I); Out[4 + I * 2] = static_cast<double>(L.StageKind(I)); }
    return Out;
}
// Titian di X: tengahnya, yang ikut bergeser bersama rakit, dan setengah lebarnya (0 di jalan biasa).
double PR_EXPORT(pr_deck)(double X, int bHalf) { return bHalf ? Plan().DeckHalf(X) : Live().DeckMid(X); }
// Level yang suasananya dipakai sebuah tempat.
int PR_EXPORT(pr_look)(int Level) { return static_cast<int>(ToMap(Level).Id()); }
double PR_EXPORT(pr_elevation)(double X) { return Plan().Elevation(X); }
// Ukuran level: 0 dalamnya air atau jurang di samping titian, 1 panjang satu ruas rakit.
double PR_EXPORT(pr_measure)(int Index) { return Index == 0 ? Plan().Def().Chasm : LevelMap::kPontoon; }
// Sifat satu jenis cuaca: 0 awan, 1 hujan, 2 kabut, 3 angin, 4 pengali lelah, 5 petir.
double PR_EXPORT(pr_weather)(int Index, int Field)
{
    const WeatherDef& W = GetWeatherDef(static_cast<Weather>(Index));
    const double Values[] = {W.Cloud, W.Rain, W.Fog, W.Wind, W.Drain, static_cast<double>(W.bLightning)};
    return Index >= 0 && Index < kWeatherCount && Field >= 0 && Field < 6 ? Values[Field] : 0.0;
}
// Hiasan medan untuk digambar. Jenis 0 kubangan (X, jarak, setengah panjang, setengah lebar), 1 akar (X), 2 kerbau (X, jarak, jarak setelah menyingkir), 3 undakan (X).
int PR_EXPORT(pr_feature_count)(int Kind) { const LevelDef& D = Plan().Def(); return static_cast<int>(Kind == 0 ? D.Puddles.size() : Kind == 1 ? D.Roots.size() : Kind == 2 ? D.Herd.size() : D.Steps.size()); }
double* PR_EXPORT(pr_feature)(int Kind, int Index)
{
    const LevelDef& D = Plan().Def();
    const size_t I = static_cast<size_t>(Index);
    if (Kind == 0) { const Puddle& P = D.Puddles[I]; SampleData[0] = P.X; SampleData[1] = P.Offset; SampleData[2] = P.HalfX; SampleData[3] = P.HalfY; }
    else if (Kind == 1) { SampleData[0] = D.Roots[I]; }
    else if (Kind == 3) { SampleData[0] = D.Steps[I]; }
    else { const Beast& B = D.Herd[I]; SampleData[0] = B.X; SampleData[1] = B.Offset; SampleData[2] = B.Aside; }
    return SampleData;
}
double PR_EXPORT(pr_path)(double X) { return Plan().PathY(X); }
int PR_EXPORT(pr_obstacle_count)() { return static_cast<int>(Plan().GetObstacles().size()); }
double* PR_EXPORT(pr_obstacle)(int Index)
{
    const Obstacle& O = Plan().GetObstacles()[static_cast<size_t>(Index)];
    double* Out = SampleData;
    Put(Out, O.Base);
    *Out++ = O.Radius; *Out++ = O.Height; *Out++ = static_cast<double>(O.Kind);
    return SampleData;
}
double* PR_EXPORT(pr_grip)(int Index) { double* Out = SampleData; Put(Out, HouseCarryingSystem::GripLocal(Index, CarryTuning())); return SampleData; }
double* PR_EXPORT(pr_post)(int Index) { double* Out = SampleData; Put(Out, HouseCarryingSystem::PostLocal(Index, CarryTuning())); return SampleData; }

float* PR_EXPORT(pr_sound)(int Id, int Variant) { Sound = RenderSound(static_cast<SoundId>(Id), 1.0, static_cast<std::uint64_t>(Variant) + 1); return Sound.data(); }
int PR_EXPORT(pr_sound_len)() { return static_cast<int>(Sound.size()); }
// Musiknya tidak ikut dicampur di sini: halaman menjadwalkan tiap nada sendiri supaya pencampurannya tidak membebani utas utama.
float* PR_EXPORT(pr_ambient)(int Count, double Wind, double Rain, double River, double Birds)
{
    AmbientParams P;
    P.Wind = Wind; P.Rain = Rain; P.River = River; P.Birds = Birds;
    Ambient.Render(AmbientBuffer, std::min(Count, 16384), P);
    return AmbientBuffer;
}
// Nada-nada berikutnya sampai detik Until. Jawabannya jumlah nada; isinya di pr_notes: waktu, alat, nada, keras, panjang.
int PR_EXPORT(pr_music)(double Until, int Theme, int bLive, int bHurry, double Energy, double Mellow)
{
    MusicMood M;
    if (bLive && G) { M = MoodOf(G->View, G->ViewLevel.GoalX() > 0.0 ? G->View.Pos.X / G->ViewLevel.GoalX() : 0.0, bHurry != 0); }
    else { M.Energy = Energy; }
    M.Theme = Theme;
    M.Mellow = std::max(M.Mellow, Mellow);
    Notes.clear();
    Composer.Compose(std::min(Until, Composer.GetTime() + 5.0), M, Notes);
    return WriteNotes();
}
void PR_EXPORT(pr_music_restart)() { Composer = MusicComposer(20250817); }
int PR_EXPORT(pr_music_ending)(int Theme, int bWon) { Notes = MusicEnding(Theme, bWon != 0); return WriteNotes(); }
int PR_EXPORT(pr_music_palette)(int Theme) { Notes = MusicPalette(Theme); return WriteNotes(); }
double* PR_EXPORT(pr_notes)() { return NoteData.data(); }
float* PR_EXPORT(pr_note)(int Voice, int Pitch, double Length) { Sound = RenderNote(static_cast<Instrument>(Voice), Pitch, Length); return Sound.data(); }
double* PR_EXPORT(pr_voice)(int Voice) { const VoiceMix Mix = GetVoiceMix(static_cast<Instrument>(Voice)); SampleData[0] = Mix.Gain; SampleData[1] = Mix.Pan; return SampleData; }
}
