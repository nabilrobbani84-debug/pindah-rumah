// Aturan khusus Mode Tantangan. Satu perjalanan memakai satu aturan yang mengubah cara bermain, bukan hanya angkanya.
#pragma once

#include "PRSim/PRMath.h"

namespace PRSim
{
// Urutannya dipakai simpanan pemain, jadi aturan baru ditambahkan di akhir.
enum class Twist : unsigned char { None, Rain, NoBrace, Hungry, Heavy, Fragile, Slippery, Busy, OneChance, Count };
constexpr int kTwistCount = static_cast<int>(Twist::Count);

struct TwistDef
{
    const char* NameKey;
    const char* NoteKey;    // satu kalimat: apa yang berubah
    double Mass = 1.0;      // pengali berat rumah per pengangkat
    double Damage = 1.0;    // pengali kerusakan rumah
    double Grip = 1.0;      // pengali gesekan lantai rumah
    double EventPace = 1.0; // pengali laju datangnya kejadian
    double Drain = 1.0;     // pengali lelah
    double Regen = 1.0;     // pengali pulih
};
PRSIMCORE_API const TwistDef& GetTwistDef(Twist T);
} // namespace PRSim
