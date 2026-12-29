// Snapshot terkuantisasi dan buffer interpolasi klien. Transport-nya milik Unreal (properti tereplikasi).
#pragma once

#include <cstdint>
#include <vector>

#include "PRSim/PRMatch.h"

namespace PRSim
{
struct NetGrip { int PlayerId = -1; double Stamina = 1.0, Slip = 0.0, Load = 0.0, Lift = 0.0; };
struct NetItem { double X = 0.0, Y = 0.0, Tip = 0.0; int TipAxis = 0; ItemState State = ItemState::Upright; bool bHeld = false; };
struct NetPlayer { bool bActive = false; PlayerRole Role = PlayerRole::Carrier; PlayerMode Mode = PlayerMode::Free; Vec3 Pos; };

struct Snapshot
{
    std::uint32_t Tick = 0;
    Vec3 Pos, Vel;
    Quat Rot;
    double Integrity = 100.0, Stability = 1.0, Wetness = 0.0, BridgeRoll = 0.0, Time = 0.0, Repair = 0.0, Fire = 0.0;
    BalanceState Balance = BalanceState::Resting;
    MatchPhase Phase = MatchPhase::Preparing;
    LevelId Level = LevelId::Kampung;
    MatchMode Mode = MatchMode::Story;
    Twist Rule = Twist::None;       // Mode Tantangan
    int Route = -1, Leg = 0;        // Tanpa Akhir: kode jalur dan etapenya, atau -1
    double Meters = 0.0, Rest = 0.0; // Tanpa Akhir: jarak sejauh ini dan jeda antaretape yang tersisa
    bool bFailed = false;           // rumah roboh dan perjalanan berakhir
    int Stage = 0;                  // urutan bagian di level itu
    double Herd[kMaxHerd] = {};     // kerbau: 0 rebah di jalan, 1 sudah menyingkir
    Section Where = Section::Start; // jenis bagiannya; tidak dikirim, dihitung dari Level dan Stage
    EventType Event = EventType::None;
    bool bEventStarted = false;
    double EventSide = 1.0;
    Weather Sky = Weather::Clear, Forecast = Weather::Clear; // berbeda selama ramalan ditampilkan
    double Wind = 0.0;  // N dari samping
    double Clock = 0.0; // s; tidak dikirim, dihitung dari Tick supaya rakit dan ombak sama di semua layar
    double Topple = 0.0, Sway = 0.0;
    Hazard Falling;
    double CartX = 0.0; // 0 = tidak ada gerobak
    double CartSide = 1.0;
    bool bCallout = false; // jendela aba-aba sedang terbuka
    bool bBoost = false;
    int SnaggedPost = -1;
    NetGrip Grips[kGripCount];
    NetItem Items[kItemCount];
    double GrandmaComposure = 100.0;
    GrandmaPose GrandmaPoseState = GrandmaPose::Seated;
    Vec3 GuardPos;
    double GuardStun = 0.0;
    TargetKind GuardTarget = TargetKind::None;
    NetPlayer Players[kMaxPlayers];
};

// Petunjuk tutorial yang paling relevan bagi satu pemain saat ini (kunci lokalisasi), atau nullptr.
PRSIMCORE_API const char* TutorialKey(const Snapshot& S, int Slot);

PRSIMCORE_API Snapshot CaptureSnapshot(const MatchSim& M);
PRSIMCORE_API std::vector<std::uint8_t> EncodeSnapshot(const Snapshot& S);
// false bila data terpotong atau di luar jangkauan; Out tidak boleh dipakai.
PRSIMCORE_API bool DecodeSnapshot(const std::vector<std::uint8_t>& Bytes, Snapshot& Out);

// Klien menampilkan masa lalu sedikit (Delay) supaya selalu ada dua snapshot untuk diinterpolasi.
class PRSIMCORE_API InterpolationBuffer
{
public:
    explicit InterpolationBuffer(double InDelay = 0.1, double InTickRate = 60.0) : Delay(InDelay), TickRate(InTickRate) {}
    void Push(const Snapshot& S, double LocalTime);
    // false bila belum ada data sama sekali.
    bool Sample(double LocalTime, Snapshot& Out) const;
    void Clear() { Buffer.clear(); bHasOffset = false; }
    size_t Size() const { return Buffer.size(); }
    int Extrapolations() const { return ExtrapolationCount; }

private:
    double Delay;
    double TickRate;
    double Offset = 0.0; // waktu server dikurangi waktu lokal, dihaluskan
    bool bHasOffset = false;
    std::vector<Snapshot> Buffer; // terurut menurut Tick
    mutable int ExtrapolationCount = 0;
};
} // namespace PRSim
