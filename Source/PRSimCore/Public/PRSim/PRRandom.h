// RNG deterministik (SplitMix64) agar pertandingan bisa diulang dari seed.
#pragma once
#include <cstdint>

namespace PRSim
{
class Random
{
public:
    explicit Random(std::uint64_t Seed = 1) : S(Seed) {}
    std::uint64_t Next()
    {
        S += 0x9E3779B97F4A7C15ull;
        std::uint64_t Z = S;
        Z = (Z ^ (Z >> 30)) * 0xBF58476D1CE4E5B9ull;
        Z = (Z ^ (Z >> 27)) * 0x94D049BB133111EBull;
        return Z ^ (Z >> 31);
    }
    double Unit() { return static_cast<double>(Next() >> 11) * (1.0 / 9007199254740992.0); }
    double Range(double A, double B) { return A + (B - A) * Unit(); }
    int Index(int Count) { return Count > 0 ? static_cast<int>(Next() % static_cast<std::uint64_t>(Count)) : 0; }

private:
    std::uint64_t S;
};
} // namespace PRSim
