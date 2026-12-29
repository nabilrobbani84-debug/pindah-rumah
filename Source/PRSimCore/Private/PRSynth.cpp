#include "PRSim/PRSynth.h"

namespace PRSim
{
namespace
{
constexpr double kDt = 1.0 / kSampleRate;
double Sine(double Hz, double T) { return std::sin(2.0 * kPi * Hz * T); }
double Ring(double Hz, double Decay, double T) { return Sine(Hz, T) * std::exp(-Decay * T); }

struct LowPass
{
    double Y = 0.0;
    double Step(double X, double Hz) { Y += (X - Y) * (1.0 - std::exp(-2.0 * kPi * Hz * kDt)); return Y; }
};

// Vokal sederhana: gelombang gergaji lunak melewati dua resonansi formant.
struct Voice
{
    double Phase = 0.0, A1 = 0.0, B1 = 0.0, A2 = 0.0, B2 = 0.0;
    static double Resonate(double X, double Hz, double& A, double& B)
    {
        const double F = 2.0 * std::sin(kPi * std::min(Hz, 7000.0) * kDt);
        B += F * (X - A - 0.18 * B);
        A += F * B;
        return B;
    }
    double Step(double Hz, double F1, double F2)
    {
        Phase += Hz * kDt;
        Phase -= std::floor(Phase);
        const double Src = 2.0 * Phase - 1.0;
        return 0.5 * Resonate(Src, F1, A1, B1) + 0.35 * Resonate(Src, F2, A2, B2);
    }
};
}

std::vector<float> RenderSound(SoundId Id, double Intensity, std::uint64_t Seed)
{
    Random R(Seed * 7919 + static_cast<std::uint64_t>(Id));
    const double I = Clamp(Intensity, 0.0, 1.0);
    const double Vary = R.Range(0.93, 1.07);
    static constexpr double kSeconds[] = {0.16, 0.24, 0.18, 0.32, 0.7, 0.35, 0.8, 0.55, 0.6, 0.9, 0.5, 0.35, 0.45, 0.5, 0.8, 0.7, 0.05, 2.4, 1.3, 3.4, 2.6, 0.9, 3.0, 2.2, 1.7, 0.3};
    static_assert(sizeof(kSeconds) / sizeof(kSeconds[0]) == static_cast<size_t>(SoundId::Count), "Durasi tiap suara harus lengkap");
    const double Dur = kSeconds[static_cast<int>(Id) % static_cast<int>(SoundId::Count)];
    std::vector<float> Out(static_cast<size_t>(Dur * kSampleRate));
    LowPass L1, L2;
    Voice V;
    double Stick = 0.0;
    // Orang banyak: beberapa suara dengan tinggi dan saat mulai yang berbeda.
    static constexpr int kMouths = 6;
    Voice Crowd[kMouths];
    double Tone[kMouths], Late[kMouths];
    for (int K = 0; K < kMouths; ++K) { Tone[K] = R.Range(0.0, 1.0); Late[K] = K == 0 ? 0.0 : R.Range(0.0, 0.22); }
    for (size_t N = 0; N < Out.size(); ++N)
    {
        const double T = N * kDt, U = T / Dur;
        const double Noise = R.Range(-1.0, 1.0);
        double S = 0.0;
        switch (Id)
        {
        case SoundId::StepDirt: S = L1.Step(Noise, 700 + 500 * I) * std::exp(-34 * T) * 2.4 + Ring(82 * Vary, 40, T) * 0.7; break;
        case SoundId::StepMud: S = L1.Step(Noise, 420 + 900 * U) * std::exp(-14 * T) * 2.6 * (0.6 + 0.4 * Sine(31, T)); break;
        case SoundId::StepWood: S = Ring(190 * Vary, 32, T) + 0.5 * Ring(410 * Vary, 45, T) + Noise * 0.25 * std::exp(-160 * T); break;
        case SoundId::StepWater:
        case SoundId::Splash: S = (Noise - L1.Step(Noise, 600)) * std::exp(-(Id == SoundId::Splash ? 5 : 12) * T) * (0.5 + 0.5 * SmoothStep(0, 0.03, T)) + Ring(260 + 500 * U, 9, T) * 0.25; break;
        case SoundId::WoodCreak:
            // Gesekan lengket-lepas: denyut tak beraturan membunyikan resonansi kayu.
            Stick += kDt * (38 + 60 * I + 30 * Sine(1.7, T)) * Vary;
            if (Stick > 1.0) { Stick -= R.Range(0.8, 1.2); L2.Y += 1.0; }
            L2.Y *= std::exp(-420 * kDt);
            S = L2.Y * (Sine(520 * Vary, T) + 0.6 * Sine(1130 * Vary, T)) * std::sin(kPi * U);
            break;
        case SoundId::BambooRub: S = L1.Step(Noise, 2400) * std::sin(kPi * U) * (0.6 + 0.4 * Sine(24 * Vary, T)) * 1.4; break;
        case SoundId::HouseImpact: S = Ring(58 * Vary, 7, T) + 0.6 * Ring(133 * Vary, 11, T) + 0.4 * Ring(347 * Vary, 20, T) + L1.Step(Noise, 900) * std::exp(-20 * T); break;
        case SoundId::FurnitureThud: S = Ring(105 * Vary, 14, T) + 0.5 * Ring(236 * Vary, 20, T) + L1.Step(Noise, 1500) * std::exp(-38 * T); break;
        case SoundId::Clatter:
            for (int K = 0; K < 5; ++K) { const double T0 = T - 0.09 * K * Vary; if (T0 > 0) { S += Ring((1250 + 430 * K) * Vary, 26, T0) * (0.55 - 0.08 * K); } }
            break;
        case SoundId::Chicken: S = V.Step((U < 0.45 ? 480 : 720) * Vary * (1 + 0.15 * Sine(9, T)), 900, 2300) * (std::fmod(U * 3.0, 1.0) < 0.62 ? 1.6 : 0.0) * (1 - U); break;
        case SoundId::Duck: S = V.Step(240 * Vary * (1 - 0.3 * U), 1100, 2600) * std::sin(kPi * U) * 1.8; break;
        case SoundId::Shout: S = V.Step(170 * Vary * (1 + 0.35 * I - 0.35 * U), 640, 1190) * std::sin(kPi * std::sqrt(U)) * 1.7; break;
        case SoundId::GrandmaGasp: S = (V.Step((300 + 190 * U) * Vary, 760, 1500) * 1.3 + Noise * 0.05) * std::sin(kPi * U); break;
        case SoundId::GrandmaPraise: S = V.Step((U < 0.5 ? 285 : 240) * Vary * (1 + 0.03 * Sine(6, T)), 560, 1700) * std::fabs(std::sin(2 * kPi * U)) * 1.3; break;
        case SoundId::Warning: S = (Sine(784, T) + 0.4 * Sine(1568, T)) * std::exp(-9 * std::fmod(T, 0.23)) * 0.6; break;
        case SoundId::Buffalo: S = (V.Step((92 + 34 * std::sin(kPi * std::min(1.0, U * 1.3))) * Vary, 320 + 260 * std::sin(kPi * U), 880) * 1.9 + L1.Step(Noise, 260) * 0.4) * std::pow(std::sin(kPi * U), 0.6); break;
        case SoundId::Thunder:
        {
            // Retak tajam, lalu gemuruh rendah yang bergulung dan menjauh.
            const double Crack = std::exp(-18 * T) + 0.7 * std::exp(-26 * std::fabs(T - 0.11 * Vary)) + 0.45 * std::exp(-20 * std::fabs(T - 0.27 * Vary));
            const double Roll = SmoothStep(0.04, 0.3, T) * std::exp(-1.15 * T) * (0.62 + 0.38 * std::sin(2.0 * kPi * (2.3 * T + 0.7 * std::sin(1.9 * T * Vary))));
            S = (Noise - L2.Step(Noise, 1300)) * Crack * 1.1 * I + L1.Step(Noise, 95 + 240 * std::exp(-1.6 * T)) * Roll * 9.0;
            break;
        }
        case SoundId::Collapse:
        {
            // Kayu mengerang, tiang patah satu per satu, lalu badan rumah jatuh.
            Stick += kDt * (26 + 80 * U) * Vary;
            if (Stick > 1.0) { Stick -= R.Range(0.7, 1.3); L2.Y += 1.0; }
            L2.Y *= std::exp(-300 * kDt);
            S = L2.Y * (Sine(310 * Vary, T) + 0.6 * Sine(690 * Vary, T)) * (1.0 - SmoothStep(0.5, 0.8, T)) * 1.2;
            for (int K = 0; K < 6; ++K) { const double T0 = T - (0.16 + 0.12 * K) * Vary; if (T0 > 0) { S += Ring((210 + 47 * K) * Vary, 24, T0) * 0.8 + Noise * 0.7 * std::exp(-70 * T0); } }
            { const double T0 = T - 0.72; if (T0 > 0) { S += 1.6 * Ring(46 * Vary, 5, T0) + 0.8 * Ring(97 * Vary, 8, T0) + L1.Step(Noise, 700) * std::exp(-4.5 * T0) * 2.0; } }
            for (int K = 0; K < 4; ++K) { const double T0 = T - 1.1 - 0.17 * K * Vary; if (T0 > 0) { S += Ring((520 + 130 * K) * Vary, 20, T0) * 0.35; } }
            break;
        }
        case SoundId::Rumble: S = L1.Step(Noise, 170) * std::sin(kPi * U) * (0.6 + 0.4 * std::sin(2.0 * kPi * 7.0 * Vary * T)) * 6.0 + Ring(62 * Vary, 6, std::fmod(T, 0.21)) * 0.35 * std::sin(kPi * U); break;
        case SoundId::Wave: S = (Noise - L1.Step(Noise, 420 + 900 * std::sin(kPi * U))) * std::pow(std::sin(kPi * std::pow(U, 0.6)), 1.6) * 0.75 + L2.Step(Noise, 210) * std::sin(kPi * U) * 1.8; break;
        case SoundId::Cheer:
        case SoundId::Groan:
            // Sorak naik lalu bertahan dengan tepuk tangan; keluh turun perlahan.
            for (int K = 0; K < kMouths; ++K)
            {
                const double T0 = T - Late[K], U0 = Clamp(T0 / (Dur - 0.25), 0.0, 1.0);
                if (T0 <= 0.0) { continue; }
                const double Base = K % 2 ? 250.0 + 90.0 * Tone[K] : 140.0 + 50.0 * Tone[K];
                const bool bCheer = Id == SoundId::Cheer;
                const double Bend = bCheer ? 1.0 + 0.42 * SmoothStep(0.0, 0.18, U0) - 0.16 * SmoothStep(0.55, 1.0, U0) : 1.12 - 0.36 * SmoothStep(0.05, 0.9, U0);
                const double Hold = SmoothStep(0.0, 0.05, T0) * (1.0 - SmoothStep(bCheer ? 0.5 : 0.3, 1.0, U0));
                S += Crowd[K].Step(Base * Bend * (1.0 + 0.012 * Sine(5.0 + Tone[K], T0)), bCheer ? 620.0 + 120.0 * U0 : 660.0 - 260.0 * U0, bCheer ? 1080.0 : 1000.0 - 200.0 * U0) * Hold * 0.55;
            }
            if (Id == SoundId::Cheer) { for (int K = 0; K < 5; ++K) { const double T0 = std::fmod(T + Late[K], 0.19 + 0.035 * Tone[K]); S += (Noise - L1.Step(Noise, 900)) * std::exp(-90.0 * T0) * 0.3 * SmoothStep(0.25, 0.7, T) * (1.0 - SmoothStep(0.65, 1.0, U)); } }
            break;
        case SoundId::Hammer: S = Ring(620 * Vary, 38, T) + 0.6 * Ring(1480 * Vary, 60, T) + 0.5 * Ring(205 * Vary, 26, T) + Noise * 0.6 * std::exp(-240 * T); break;
        case SoundId::Click: S = Ring(1400, 90, T) * 0.7; break;
        default:
        {
            static constexpr double kNotes[] = {392.0, 440.0, 523.25, 587.33, 784.0};
            for (int K = 0; K < 5; ++K) { const double T0 = T - 0.17 * K; if (T0 > 0) { S += (Ring(kNotes[K], 2.6, T0) + 0.4 * Ring(kNotes[K] * 2, 4.5, T0)) * 0.42; } }
            break;
        }
        }
        const double Edge = SmoothStep(0.0, 0.002, T) * (1.0 - SmoothStep(0.88, 1.0, U));
        Out[N] = static_cast<float>(std::tanh(S * (0.35 + 0.65 * I)) * 0.9 * Edge);
    }
    return Out;
}

void AmbientSynth::Render(float* Out, int Count, const AmbientParams& Target)
{
    const double K = 1.0 - std::exp(-kDt / 0.6);
    const bool bMusic = Target.Music > 0.0 || P.Music > 1e-3;
    if (bMusic)
    {
        Tune.assign(static_cast<size_t>(std::max(0, Count)), 0.0f);
        MusicMood Mood;
        Mood.Theme = Target.Theme; Mood.Energy = Target.Energy; Mood.Tension = Target.Tension; Mood.Mellow = Target.Rain;
        Mixer.Render(Tune.data(), Count, Mood, 0.55);
    }
    for (int N = 0; N < Count; ++N)
    {
        P.Wind += (Clamp(Target.Wind, 0, 1) - P.Wind) * K;
        P.Rain += (Clamp(Target.Rain, 0, 1) - P.Rain) * K;
        P.River += (Clamp(Target.River, 0, 1) - P.River) * K;
        P.Birds += (Clamp(Target.Birds, 0, 1) - P.Birds) * K;
        P.Music += (Clamp(Target.Music, 0, 1) - P.Music) * K;
        Lfo += kDt * 0.13;
        if (Lfo > 1.0) { Lfo -= 1.0; }
        const double Noise = Rng.Range(-1.0, 1.0);
        const double Gust = 0.65 + 0.35 * std::sin(2.0 * kPi * Lfo);
        WindLow += (Noise - WindLow) * (0.02 + 0.03 * Gust * P.Wind);
        RainLow += (Noise - RainLow) * 0.35;
        RiverLow += (Noise - RiverLow) * 0.09;
        RiverBand += (RiverLow - RiverBand) * 0.012;
        double S = WindLow * Gust * P.Wind * 0.9 + (Noise - RainLow) * P.Rain * 0.20 + (RiverLow - RiverBand) * P.River * 0.55;

        BirdTime -= kDt;
        if (BirdTime <= 0.0) { BirdTime = Rng.Range(1.2, 5.0); BirdAge = 0.0; BirdBase = Rng.Range(2100.0, 3600.0); }
        if (BirdAge < 0.34)
        {
            BirdAge += kDt;
            BirdPhase += kDt * (BirdBase + 500.0 * std::sin(2.0 * kPi * 11.0 * BirdAge));
            BirdPhase -= std::floor(BirdPhase);
            S += std::sin(2.0 * kPi * BirdPhase) * std::sin(kPi * std::min(1.0, BirdAge / 0.34)) * 0.05 * P.Birds;
        }

        if (bMusic) { S += Tune[static_cast<size_t>(N)] * P.Music; }
        Out[N] = static_cast<float>(std::tanh(S));
    }
}
} // namespace PRSim
