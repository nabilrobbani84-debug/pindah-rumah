// Rekaman input satu orang selama satu Balap Waktu. Server papan peringkat memutarnya ulang di simulasi yang sama dan
// menghitung sendiri waktunya, jadi angka kiriman pemain tidak pernah dipercaya.
#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include "PRSim/PRMatch.h"

namespace PRSim
{
constexpr std::uint64_t kRaceSeed = 7;             // Balap Waktu selalu memakai benih yang sama, jadi waktu bisa dibandingkan
constexpr double kTierDifficulty[3] = {0.35, 0.6, 0.85}; // tingkat 1 sampai 3 yang dipilih pemain
constexpr double kCrewSkill = 0.8;                 // keterampilan bot di perjalanan pemain
constexpr int kMaxReplayTicks = 15 * 60 * 60;      // 15 menit; lebih lama dari itu tidak masuk papan peringkat
constexpr size_t kMaxReplayBytes = 240000;

struct ReplayHead
{
    int Level = 0;
    int Team = 5;
    int Tier = 1; // 1 sampai 3
    bool bGuard = false;
};

enum class ReplayAct : unsigned char { Grab, Release, Callout, Count };
struct ReplayRequest
{
    ReplayAct Act = ReplayAct::Grab;
    int Value = -1; // titik pegangan untuk Grab
};

// Perekam. Input dibulatkan ke seperseratus sebelum dipakai simulasi, supaya yang direkam sama persis dengan yang terjadi.
class PRSIMCORE_API ReplayTape
{
public:
    explicit ReplayTape(const ReplayHead& Head);
    static PlayerInput Rounded(const PlayerInput& In);
    // Urutannya sama dengan di permainan: permintaan dulu, lalu satu langkah dengan input yang sedang berlaku.
    void Request(const ReplayRequest& R);
    void Step(const PlayerInput& Rounded);
    bool IsValid() const { return !bOverflow; }
    const std::vector<std::uint8_t>& Bytes(); // menutup rekaman; panggil setelah perjalanan selesai

private:
    void Flush();
    bool HasRoom(size_t Count);

    std::vector<std::uint8_t> Data;
    std::int8_t Now[5] = {}; // gerak X dan Y, angkat, putar, tombol
    int Run = 0, Ticks = 0;
    bool bOverflow = false, bClosed = false;
};

// Pembaca. Isinya datang dari luar, jadi setiap bagian diperiksa dan bacaan berhenti di bagian pertama yang tidak masuk akal.
class PRSIMCORE_API ReplayReader
{
public:
    ReplayReader(const std::uint8_t* Bytes, size_t Size);
    bool IsValid() const { return bValid; }
    const ReplayHead& GetHead() const { return Head; }
    // Permintaan dan input untuk satu langkah berikutnya. false bila rekaman habis atau rusak (lihat IsValid).
    bool Next(std::vector<ReplayRequest>& Requests, PlayerInput& In);

private:
    bool Fail() { bValid = false; return false; }

    const std::uint8_t* At;
    const std::uint8_t* End;
    ReplayHead Head;
    std::int8_t Now[5] = {};
    int Run = 0, Ticks = 0;
    bool bValid = false;
};
} // namespace PRSim
