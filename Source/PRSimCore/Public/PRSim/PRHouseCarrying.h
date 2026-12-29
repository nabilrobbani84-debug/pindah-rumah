// HouseCarryingSystem: benda tegar 6-DOF yang digerakkan gaya pada titik pegangan.
// Hanya server yang memanggil Step(); klien menampilkan snapshot (lihat PRNet.h).
#pragma once

#include <array>
#include <vector>

#include "PRSim/PRMath.h"
#include "PRSim/PRTerrain.h"

namespace PRSim
{
constexpr int kGripCount = 10;
constexpr int kPostCount = 6;
constexpr int kMaxPlayers = 8;

struct CarryTuning
{
    // Massa "gameplay" struktur, belum termasuk muatan interior (sekitar 220 kg dengan nenek dan penjaga).
    // Dengan muatan penuh, 3 pengangkat memikul kira-kira 75% kapasitas masing-masing dan 7 pengangkat 55%.
    double BaseMass = 70.0;
    double MassPerCarrier = 110.0;
    Vec3 HalfExtents{3.0, 2.0, 1.6};
    double FloorZ = -0.6; // relatif titik berat struktur
    double GripZ = -0.8;
    double PostBottomZ = -1.75;

    double CarryHeight = 1.25; // tinggi pegangan di atas tanah saat diangkat
    double LiftRange = 0.28;   // jangkauan naik/turun lewat input
    double ReadyLift = -0.9;   // batas angkat selama kurang dari tiga orang ikut mengangkat
    double GripStiffness = 17000.0;
    double GripDamping = 2200.0;
    // Ayunan langkah: makin cepat berjalan makin goyang, jadi kecepatan selalu ditukar dengan kestabilan.
    double StepBob = 0.105; // m pada kecepatan penuh
    double StrideLength = 1.5;
    double MaxLiftForce = 2700.0; // batas per pengangkat, N
    double MaxPushForce = 850.0;
    double WalkSpeed = 1.5;
    double PushResponse = 0.35; // s
    double TurnRate = 0.45;     // rad/s saat seluruh tim memutar rumah

    double StaminaDrain = 1.0 / 70.0; // per detik pada beban penuh
    double HighLiftDrain = 0.8; // tambahan lelah selama mengangkat tinggi, supaya itu dipakai seperlunya
    double StaminaRegen = 1.0 / 14.0;
    double ExhaustedLiftScale = 0.55;
    double SlipRate = 0.9;
    double BraceTraction = 1.35;

    double SoftTiltDeg = 14.0; // mulai ditahan torsi pengaman
    double MaxTiltDeg = 22.0;  // batas keras
    // Di tanah datar tiang yang menyentuh tanah menahan rumah di bawah kira-kira 10 derajat. Tim yang hati-hati
    // paling miring 6 derajat dan tim yang ceroboh 8 sampai 11, jadi batas kritisnya berada di antaranya.
    double CriticalTiltDeg = 7.5;
    double UnsteadyTiltDeg = 5.0;
    // Roboh: lama rumah bertahan pada miring kritis, dan pada SoftTiltDeg ke atas. Selalu cukup untuk bereaksi.
    // Olengan: berjalan hampir secepat mungkin terus-menerus membuat rumah makin oleng. Melambat atau kuda-kuda meredakannya.
    double SwayPace = 0.86;     // bagian laju penuh; di bawah ini olengan mereda
    double SwayBuild = 12.0;    // s berlari penuh sampai olengan terbesar
    double SwayCalm = 5.0;      // s berjalan santai sampai tenang kembali
    double SwayLift = 0.28;     // m naik turunnya pegangan di sisi rumah pada olengan terbesar
    double SwayPeriod = 2.5;    // s
    double ToppleSlow = 2.8; // s
    double ToppleFast = 1.2;
    double ToppleRecover = 0.2; // per detik setelah kembali rata
    double ToppleRate = 1.0;    // pengali menurut tantangan
    double ToppleDamage = 20.0; // poin integritas
    double TiltAssist = 9000.0; // N*m/rad, selalu aktif agar rumah bisa dikendalikan
    double AngularDamping = 1.2;
    double LinearDamping = 0.15;
    double MaxLinearSpeed = 4.0;
    double MaxAngularSpeed = 1.6;

    double ContactStiffness = 60000.0;
    double ContactDamping = 5000.0;
    double ObstacleStiffness = 45000.0;
    double ObstacleDamping = 4000.0;
    double ImpactThreshold = 0.45; // m/s, di bawah ini tidak merusak
    double ImpactDamage = 9.0;     // poin integritas per m/s di atas ambang
    double StressDamage = 1.5;     // poin per detik saat tegangan struktur penuh
};

struct CarrierInput
{
    Vec3 Move;         // arah jalan di dunia, panjang 0..1
    double Lift = 0.0; // -1 turunkan, 0 tahan, +1 angkat tinggi
    double Turn = 0.0; // memutar rumah: -1 ke kiri, +1 ke kanan
    bool bBrace = false;
};

enum class CarrierEvent : unsigned char { None, Slipped, Exhausted };

struct Carrier
{
    int PlayerId = -1; // -1 = pegangan kosong
    CarrierInput Input;
    double LiftSmoothed = -1.0; // mulai dari posisi turun supaya angkatan halus
    double Stamina = 1.0;
    double SlipMeter = 0.0;
    double Gait = 0.0; // fase langkah, rad
    double LoadN = 0.0;
    Vec3 Force;
    Vec3 Foot;
    CarrierEvent Event = CarrierEvent::None;

    bool IsActive() const { return PlayerId >= 0; }
};

// Beban di dalam rumah (perabot, nenek, penjaga) yang menggeser titik berat.
struct CargoLoad
{
    Vec3 Local;
    double Mass = 0.0;
};

enum class BalanceState : unsigned char { Resting, Stable, Unsteady, Critical };

struct HouseState
{
    Vec3 Pos;
    Quat Rot;
    Vec3 Vel;
    Vec3 AngVel;
    Vec3 Accel; // rata-rata satu Step, dipakai interior
    double Integrity = 100.0;
    double Stress = 0.0; // 0..1
    double Stability = 1.0;
    BalanceState Balance = BalanceState::Resting;
    int PostsOnGround = 0;
    double Sway = 0.0;   // 0..1, olengan karena terburu-buru, angin, atau hantaman
    double Topple = 0.0; // 0..1; pada 1 rumah roboh
    double Ruin = 0.0;   // 0 tegak, 1 roboh dengan lantai hampir menyentuh tanah
};

struct ImpactEvent
{
    Vec3 Point;
    double Speed = 0.0;
    double Damage = 0.0;
    int ObstacleIndex = -1; // -1 = tiang menghantam tanah
};

class PRSIMCORE_API HouseCarryingSystem
{
public:
    explicit HouseCarryingSystem(const CarryTuning& InTuning = CarryTuning());

    static Vec3 GripLocal(int Grip, const CarryTuning& T);
    static Vec3 PostLocal(int Post, const CarryTuning& T);

    void Reset(double X, double Y, double Yaw, const ITerrain& Terrain);
    void SetMassForCarriers(int NumCarriers);
    void SetTuning(const CarryTuning& T) { Tuning = T; } // sesudahnya panggil SetMassForCarriers lagi

    bool Attach(int PlayerId, int Grip);
    void Detach(int PlayerId);
    int GripOf(int PlayerId) const;
    int NumCarriers() const;
    void SetInput(int PlayerId, const CarrierInput& Input);
    void SetCargo(const std::vector<CargoLoad>& InCargo) { Cargo = InCargo; }

    // Aba-aba serempak: menambah gaya angkat maksimum untuk sementara.
    void SetLiftBoost(double Scale) { LiftBoost = Clamp(Scale, 1.0, 1.5); }
    // Gaya luar (angin, arus) di titik berat.
    void SetExternalForce(const Vec3& F) { ExternalForce = F; }
    // Tiang tersangkut: titik kaki tiang ditahan ke posisi dunia sampai cukup terangkat.
    // Tiang lepas setelah terangkat setinggi Release di atas tanah.
    void SnagPost(int Post, double Release = 0.34);
    void ReleaseSnag() { SnagIndex = -1; }
    int SnaggedPost() const { return SnagIndex; }
    // Terik melelahkan, teduh menyegarkan.
    void SetEffort(double Drain, double Regen) { DrainScale = Drain; RegenScale = Regen; }
    double BracedShare() const; // bagian pengangkat yang memasang kuda-kuda
    void AddSway(double Amount) { State.Sway = Clamp(State.Sway + Amount, 0.0, 1.0); }
    // Robohkan rumah ke sisi yang sedang rendah. SetRuin menegakkannya kembali sedikit demi sedikit, dari 1 ke 0.
    void Collapse();
    void SetRuin(double Amount) { State.Ruin = Clamp(Amount, 0.0, 1.0); State.Topple = State.Sway = 0.0; }
    void Repair(double Amount) { State.Integrity = Clamp(State.Integrity + Amount, 0.0, 100.0); }

    void Step(double Dt, const ITerrain& Terrain, const std::vector<Obstacle>& Obstacles);

    const HouseState& GetState() const { return State; }
    const CarryTuning& GetTuning() const { return Tuning; }
    const std::array<Carrier, kGripCount>& GetCarriers() const { return Carriers; }
    const std::vector<ImpactEvent>& GetImpacts() const { return Impacts; } // hanya dari Step terakhir
    double TotalMass() const;
    Vec3 CenterOfMassLocal() const;
    Vec3 WorldPoint(const Vec3& Local) const { return State.Pos + State.Rot.Rotate(Local); }
    Vec3 PointVelocity(const Vec3& Local) const;

private:
    void Substep(double Dt, const ITerrain& Terrain, const std::vector<Obstacle>& Obstacles);
    void ApplyCarriers(double Dt, const ITerrain& Terrain, Vec3& Force, Vec3& Torque);
    void ApplyContacts(const ITerrain& Terrain, const std::vector<Obstacle>& Obstacles, Vec3& Force, Vec3& Torque);
    void RegisterImpact(const Vec3& Point, double Speed, int ObstacleIndex);
    void UpdateSway(double Dt, const ITerrain& Terrain);
    void UpdateBalance(double Dt);
    Vec3 PostNow(int Post) const; // kaki tiang, lebih pendek selama rumah roboh

    CarryTuning Tuning;
    HouseState State;
    std::array<Carrier, kGripCount> Carriers;
    std::vector<CargoLoad> Cargo;
    std::vector<ImpactEvent> Impacts;
    std::vector<unsigned char> ObstacleTouching;
    std::array<bool, kPostCount> PostTouching{};
    double StructureMass = 640.0;
    double LiftBoost = 1.0;
    double SwayPhase = 0.0;
    double DrainScale = 1.0, RegenScale = 1.0;
    Vec3 ExternalForce;
    int SnagIndex = -1;
    double SnagRelease = 0.34; // m
    Vec3 SnagAnchor;
    std::array<double, kPostCount> Sag{}; // m, amblasnya tiap tiang saat roboh penuh
};
} // namespace PRSim
