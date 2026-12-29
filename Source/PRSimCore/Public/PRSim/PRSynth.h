// Suara prosedural PLACEHOLDER: seluruh audio dihasilkan dari rumus, tanpa berkas rekaman atau hak cipta pihak lain.
#pragma once

#include <vector>

#include "PRSim/PRMath.h"
#include "PRSim/PRMusic.h"
#include "PRSim/PRRandom.h"

namespace PRSim
{
constexpr int kSampleRate = 48000;

enum class SoundId : unsigned char
{
    StepDirt, StepMud, StepWood, StepWater, WoodCreak, BambooRub, HouseImpact, FurnitureThud, Clatter, Splash,
    Chicken, Duck, Shout, GrandmaGasp, GrandmaPraise, Warning, Click, Fanfare, Buffalo,
    Thunder, Collapse, Rumble, Wave, Cheer, Groan, Hammer, Count
};

// Intensitas 0..1 mengubah volume sekaligus warna suara. Hasil selalu dalam -1..1 dan berakhir hening.
PRSIMCORE_API std::vector<float> RenderSound(SoundId Id, double Intensity, std::uint64_t Seed);

struct AmbientParams
{
    double Wind = 0.3, Rain = 0.0, River = 0.0, Birds = 1.0, Music = 0.0, Tension = 0.0; // semuanya 0..1
    double Energy = 0.5;
    int Theme = 0; // dunia yang lagunya dimainkan
};

// Latar suara tanpa henti, dengan musik bila Music di atas nol. Parameter dihaluskan di dalam supaya tidak ada bunyi klik.
class PRSIMCORE_API AmbientSynth
{
public:
    void Render(float* Out, int Count, const AmbientParams& Target);

private:
    Random Rng{2024};
    AmbientParams P{0.0, 0.0, 0.0, 0.0, 0.0, 0.0};
    double WindLow = 0.0, RainLow = 0.0, RiverLow = 0.0, RiverBand = 0.0, Lfo = 0.0;
    double BirdTime = 2.0, BirdPhase = 0.0, BirdAge = 1.0, BirdBase = 2600.0;
    MusicMixer Mixer{2024};
    std::vector<float> Tune;
};
} // namespace PRSim
