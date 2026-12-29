// Raut wajah dan gerak tubuh yang mengikuti kejadian. Dihitung dari Snapshot supaya sama di layar host maupun tamu.
// Hanya untuk tampilan: tidak pernah memengaruhi simulasi.
#pragma once

#include "PRSim/PRNet.h"

namespace PRSim
{
struct Face
{
    double Fear = 0.0, Effort = 0.0, Joy = 0.0, Sad = 0.0, Cross = 0.0, Pain = 0.0, Talk = 0.0; // semuanya 0..1
};

enum class Gesture : unsigned char { None, Wave, Cheer, Droop, Hammer };

struct Reaction
{
    Face Look;
    Gesture Act = Gesture::None;
};

PRSIMCORE_API Reaction ReactPlayer(const Snapshot& S, int Slot);
PRSIMCORE_API Reaction ReactGrandma(const Snapshot& S);
// Distance = jarak penonton ke rumah sepanjang jalan, dalam meter.
PRSIMCORE_API Reaction ReactVillager(const Snapshot& S, double Distance);

// Raut berganti bertahap: kaget cepat, tenang kembali lebih pelan.
PRSIMCORE_API void Ease(Face& Now, const Face& Want, double Dt);
} // namespace PRSim
