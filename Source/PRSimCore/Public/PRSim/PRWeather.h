// Cuaca yang berganti selama perjalanan. Tiap jenis mengubah cara bermain, bukan hanya langitnya, dan selalu diramalkan dulu.
#pragma once

#include "PRSim/PRMath.h"
#include "PRSim/PRRandom.h"

namespace PRSim
{
enum class Weather : unsigned char { Clear, Cloudy, LightRain, HeavyRain, Storm, Fog, Wind, Hot, Count };
constexpr int kWeatherCount = static_cast<int>(Weather::Count);

struct WeatherDef
{
    const char* NameKey;
    const char* NoteKey;    // satu kalimat: apa pengaruhnya
    double Cloud;           // 0..1, untuk gambar
    double Rain;            // 0..1
    double MaxWetness;      // tanah tidak menjadi lebih basah dari ini
    double Wind;            // N pada dinding rumah
    double Drain;           // pengali lelah
    double Regen;           // pengali pulih
    double Drying;          // pengali laju tanah mengering
    double Fog;             // 0..1, untuk gambar
    bool bLightning;
};
PRSIMCORE_API const WeatherDef& GetWeatherDef(Weather W);

// Peluang tiap jenis cuaca di satu level. 0 berarti tidak pernah.
struct Climate
{
    Weather Start = Weather::Clear;
    double Odds[kWeatherCount] = {};
};

class PRSIMCORE_API WeatherSystem
{
public:
    static constexpr double kForecast = 6.0; // s peringatan sebelum cuaca berganti

    // Fixed 0 ke atas: cuaca pilihan pemain yang tidak pernah berganti. bChanging false: selalu cuaca awal level.
    WeatherSystem(std::uint64_t Seed, const Climate& InClimate, double InDifficulty, int Fixed, bool bInChanging);

    // Mengembalikan true tepat saat cuaca baru berlaku. Jadwalnya hanya berjalan bila bTravelling.
    bool Step(double Dt, bool bTravelling = true);

    Weather Now() const { return Current; }
    Weather Coming() const { return Next; } // sama dengan Now() bila belum ada ramalan
    double Rain() const { return RainNow; } // sudah dihaluskan
    double WindForce() const { return WindNow; } // N, bertanda: positif ke sisi +Y

private:
    Weather Pick();

    Random Rng;
    Climate Weights;
    double Difficulty;
    bool bChanging;
    Weather Current, Next;
    double Left;
    double RainNow = 0.0, WindNow = 0.0, WindSide = 1.0, GustPhase = 0.0;
};
} // namespace PRSim
