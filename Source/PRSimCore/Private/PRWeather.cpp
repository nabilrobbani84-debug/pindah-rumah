#include "PRSim/PRWeather.h"

namespace PRSim
{
namespace
{
const WeatherDef kWeather[kWeatherCount] = {
    //                                              awan  hujan basah angin lelah pulih kering kabut petir
    {"Weather.Clear", "Weather.ClearNote",           0.0,  0.0,  0.0,   0, 1.00, 1.00, 1.0, 0.0, false},
    {"Weather.Cloudy", "Weather.CloudyNote",         0.55, 0.0,  0.0,   0, 0.95, 1.20, 1.0, 0.0, false},
    {"Weather.LightRain", "Weather.LightRainNote",   0.75, 0.45, 0.65,  0, 1.00, 1.10, 1.0, 0.1, false},
    {"Weather.HeavyRain", "Weather.HeavyRainNote",   1.0,  1.0,  1.0,  90, 1.05, 1.00, 1.0, 0.3, false},
    {"Weather.Storm", "Weather.StormNote",           1.0,  1.0,  1.0, 230, 1.05, 1.00, 1.0, 0.3, true},
    {"Weather.Fog", "Weather.FogNote",               0.6,  0.0,  0.3,   0, 1.00, 1.05, 0.6, 1.0, false},
    {"Weather.Wind", "Weather.WindNote",             0.35, 0.0,  0.0, 460, 1.00, 1.00, 1.5, 0.0, false},
    {"Weather.Hot", "Weather.HotNote",               0.0,  0.0,  0.0,   0, 1.45, 0.75, 3.0, 0.0, false},
};
bool IsHarsh(Weather W) { return W == Weather::HeavyRain || W == Weather::Storm || W == Weather::Wind || W == Weather::Hot; }
}

const WeatherDef& GetWeatherDef(Weather W) { return kWeather[static_cast<int>(W) % kWeatherCount]; }

WeatherSystem::WeatherSystem(std::uint64_t Seed, const Climate& InClimate, double InDifficulty, int Fixed, bool bInChanging)
    : Rng(Seed * 31 + 5), Weights(InClimate), Difficulty(Clamp(InDifficulty, 0.0, 1.0)), bChanging(bInChanging && Fixed < 0),
      Current(Fixed >= 0 && Fixed < kWeatherCount ? static_cast<Weather>(Fixed) : InClimate.Start), Next(Current)
{
    // Pemain menikmati cuaca khas level dulu sebelum yang pertama berganti.
    Left = Rng.Range(28.0, 40.0);
    WindSide = Rng.Unit() < 0.5 ? -1.0 : 1.0;
    RainNow = GetWeatherDef(Current).Rain;
}

Weather WeatherSystem::Pick()
{
    // Badai selalu mereda dulu, tidak langsung menjadi cerah.
    if (Current == Weather::Storm) { return Rng.Unit() < 0.5 ? Weather::LightRain : Weather::Cloudy; }
    double Total = 0.0, Odds[kWeatherCount] = {};
    for (int I = 0; I < kWeatherCount; ++I)
    {
        const Weather W = static_cast<Weather>(I);
        if (W == Current) { continue; }
        Odds[I] = Weights.Odds[I] * (IsHarsh(W) ? Lerp(0.5, 1.5, Difficulty) : 1.0);
        Total += Odds[I];
    }
    if (Total <= 0.0) { return Current; }
    double At = Rng.Range(0.0, Total);
    for (int I = 0; I < kWeatherCount; ++I)
    {
        At -= Odds[I];
        if (Odds[I] > 0.0 && At <= 0.0) { return static_cast<Weather>(I); }
    }
    return Current;
}

bool WeatherSystem::Step(double Dt, bool bTravelling)
{
    bool bTurned = false;
    if (bChanging && bTravelling)
    {
        Left -= Dt;
        if (Left <= kForecast && Next == Current) { Next = Pick(); if (Next == Current) { Left = 30.0; } }
        if (Left <= 0.0)
        {
            Current = Next;
            Left = Rng.Range(34.0, 52.0);
            WindSide = Rng.Unit() < 0.5 ? -1.0 : 1.0;
            bTurned = true;
        }
    }
    const WeatherDef& D = GetWeatherDef(Current);
    const double K = 1.0 - std::exp(-Dt / 1.6);
    RainNow += (D.Rain - RainNow) * K;
    // Angin datang bergelombang: ada saat reda untuk melangkah dan saat kencang untuk bertahan.
    GustPhase += 2.0 * kPi * Dt / 7.0;
    const double Swell = 0.55 + 0.45 * std::sin(GustPhase) + 0.12 * std::sin(GustPhase * 2.7 + 1.0);
    WindNow += (WindSide * D.Wind * Swell - WindNow) * K;
    return bTurned;
}
} // namespace PRSim
