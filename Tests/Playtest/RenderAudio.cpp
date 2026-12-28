// Mengekspor seluruh suara prosedural ke WAV: pr_render_audio <folder>
#include <cstdio>
#include <cstdint>
#include <string>

#include "PRSim/PRSynth.h"

using namespace PRSim;

static bool WriteWav(const std::string& Path, const std::vector<float>& S)
{
    std::FILE* F = std::fopen(Path.c_str(), "wb");
    if (!F) { std::perror(Path.c_str()); return false; }
    const auto U32 = [F](std::uint32_t V) { for (int I = 0; I < 4; ++I) { std::fputc(static_cast<int>((V >> (8 * I)) & 255u), F); } };
    const auto U16 = [F](std::uint32_t V) { std::fputc(static_cast<int>(V & 255u), F); std::fputc(static_cast<int>((V >> 8) & 255u), F); };
    const std::uint32_t Bytes = static_cast<std::uint32_t>(S.size() * 2);
    std::fputs("RIFF", F); U32(36 + Bytes); std::fputs("WAVEfmt ", F); U32(16); U16(1); U16(1);
    U32(kSampleRate); U32(kSampleRate * 2); U16(2); U16(16); std::fputs("data", F); U32(Bytes);
    for (const float V : S) { U16(static_cast<std::uint32_t>(static_cast<std::uint16_t>(static_cast<std::int16_t>(V * 32767.0f)))); }
    return std::fclose(F) == 0;
}

int main(int Argc, char** Argv)
{
    if (Argc < 2) { std::fprintf(stderr, "pakai: pr_render_audio <folder>\n"); return 2; }
    static const char* const Names[] = {"StepDirt", "StepMud", "StepWood", "StepWater", "WoodCreak", "BambooRub", "HouseImpact", "FurnitureThud", "Clatter",
        "Splash", "Chicken", "Duck", "Shout", "GrandmaGasp", "GrandmaPraise", "Warning", "Click", "Fanfare", "Buffalo", "Thunder", "Collapse", "Rumble", "Wave"};
    static_assert(sizeof(Names) / sizeof(Names[0]) == static_cast<size_t>(SoundId::Count), "Nama tiap suara harus lengkap");
    const std::string Dir = Argv[1];
    for (int I = 0; I < static_cast<int>(SoundId::Count); ++I)
    {
        if (!WriteWav(Dir + "/SFX_PH_" + Names[I] + ".wav", RenderSound(static_cast<SoundId>(I), 0.9, 1))) { return 1; }
    }
    AmbientSynth A;
    std::vector<float> Bed(kSampleRate * 20);
    AmbientParams P;
    P.Music = 0.7;
    A.Render(Bed.data(), kSampleRate * 10, P);
    P.Rain = 0.8;
    P.River = 0.5;
    P.Tension = 0.8;
    A.Render(Bed.data() + kSampleRate * 10, kSampleRate * 10, P);
    return WriteWav(Dir + "/AMB_PH_CerahLaluHujan.wav", Bed) ? 0 : 1;
}
