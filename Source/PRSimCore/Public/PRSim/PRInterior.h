// HouseInteriorSystem: perabot, nenek, dan penjaga, disimulasikan di ruang lokal rumah.
// Simulasi lokal jauh lebih stabil dan murah direplikasi daripada benda tegar bebas di atas lantai yang bergerak.
#pragma once

#include <array>
#include <vector>

#include "PRSim/PRHouseCarrying.h"

namespace PRSim
{
constexpr int kItemCount = 8;

enum class ItemKind : unsigned char { Cabinet, Stove, Table, ChairA, ChairB, Utensils, Jar, Photo };
enum class ItemState : unsigned char { Upright, Sliding, Tipping, Fallen };

struct ItemDef
{
    const char* Key; // kunci lokalisasi
    double Mass;
    Vec3 Half;
    double Friction;
    int Value; // bobot skor
    Vec3 Start;
};
PRSIMCORE_API const ItemDef& GetItemDef(int Index);
// Transform tampilan sebuah barang di ruang lokal rumah: berputar pada rusuk bawah sisi jatuhnya.
PRSIMCORE_API void ItemPose(int Index, double X, double Y, double Tip, int TipAxis, double FloorZ, Vec3& OutCenter, Quat& OutRot);

struct Item
{
    Vec3 Pos; // XY lokal rumah, Z tidak dipakai
    Vec3 Vel;
    double Tip = 0.0; // rad
    double TipVel = 0.0;
    int TipAxis = 0; // 0:+X 1:-X 2:+Y 3:-Y
    ItemState State = ItemState::Upright;
    bool bHeld = false;
    double Recover = 0.0; // 0..1
    int TimesFallen = 0;
};

enum class GrandmaMood : unsigned char { Calm, Wary, Scared, Panicked };
enum class GrandmaPose : unsigned char { Seated, Slipping, OnFloor };

struct Grandma
{
    Vec3 Pos{-1.6, -0.9, 0.0};
    double Composure = 100.0;
    GrandmaMood Mood = GrandmaMood::Calm;
    GrandmaPose Pose = GrandmaPose::Seated;
    double SlipTime = 0.0;
    double Rescue = 0.0;
    int Falls = 0;
    int Faints = 0;
};

struct GuardInput
{
    Vec3 Move; // lokal rumah, panjang 0..1
    bool bInteract = false;
    bool bPush = false; // tepi naik diproses di dalam
};

struct GuardMotion
{
    Vec3 Pos;
    Vec3 Vel;
    Vec3 Facing{1.0, 0.0, 0.0};
    double Stun = 0.0;
};

enum class TargetKind : unsigned char { None, Item, Grandma, Fire };

struct Guard
{
    bool bActive = false;
    GuardMotion Motion;
    GuardInput Input;
    TargetKind Target = TargetKind::None;
    int TargetItem = -1;
    Vec3 GrabOffset;
    bool bWasInteract = false;
    bool bWasPush = false;
};

enum class InteriorEventType : unsigned char
{
    ItemBump, ItemFell, ItemRecovered, FireStarted, FireOut, GrandmaMood, GrandmaFell, GrandmaRescued, GrandmaFainted, GrandmaPraise, GuardStunned
};
struct InteriorEvent
{
    InteriorEventType Type;
    int Index = -1;
    double Intensity = 0.0;
};

class PRSIMCORE_API HouseInteriorSystem
{
public:
    static constexpr double kRoomX = 2.7;
    static constexpr double kRoomY = 1.7;
    static constexpr double kReach = 1.15;
    // Lantai kayu licin: efek miring di dalam dilebihkan supaya goyangan kecil pun terasa oleh penjaga.
    static constexpr double kLeanGain = 1.8;

    HouseInteriorSystem();
    void Reset();
    void EnterGuard();
    void LeaveGuard();
    void SetGuardInput(const GuardInput& Input);
    void SetFloorGrip(double Scale) { FloorGrip = Clamp(Scale, 0.2, 2.0); } // di bawah 1: lantai lebih licin
    void Startle(double Amount) { Nenek.Composure = std::max(0.0, Nenek.Composure - Amount); } // petir di dekat rumah

    void Step(double Dt, const HouseState& House, const std::vector<ImpactEvent>& Impacts);

    // Gravitasi semu dibagi gravitasi normal pada sumbu lokal rumah (dipakai juga untuk prediksi klien).
    static Vec3 ComputeLean(const Quat& Rot, const Vec3& Accel);
    // Laju penjaga saat menahan sasaran (dipakai juga untuk prediksi klien).
    static double GuardSpeed(TargetKind Target, int TargetItem, ItemState State, bool bInteract);
    static void MoveGuard(GuardMotion& G, const Vec3& Move, const Vec3& Lean, double SpeedScale, double Dt);

    std::vector<CargoLoad> BuildCargo(double FloorZ) const;
    const std::array<Item, kItemCount>& GetItems() const { return Items; }
    const Grandma& GetGrandma() const { return Nenek; }
    const Guard& GetGuard() const { return Penjaga; }
    const std::vector<InteriorEvent>& GetEvents() const { return Events; }
    bool IsOnFire() const { return Fire > 0.0; }
    double FireLevel() const { return Fire; }
    Vec3 GetLean() const { return Lean; }
    int NumFallen() const;

    std::array<Item, kItemCount>& MutableItemsForTest() { return Items; }

private:
    void PickTarget();
    void StepGuard(double Dt);
    void StepItem(int Index, double Dt, double Shake);
    void CollideItems();
    void Topple(int Index);
    void StepGrandma(double Dt, const HouseState& House, const std::vector<ImpactEvent>& Impacts);
    void StepFire(double Dt);
    void Emit(InteriorEventType T, int Index = -1, double Intensity = 0.0) { Events.push_back({T, Index, Intensity}); }

    std::array<Item, kItemCount> Items;
    Grandma Nenek;
    Guard Penjaga;
    std::vector<InteriorEvent> Events;
    Vec3 AccelFiltered;
    Vec3 Lean;
    double Fire = 0.0;
    double StoveDownTime = 0.0;
    double CalmTime = 0.0;
    double FloorGrip = 1.0;
};
} // namespace PRSim
