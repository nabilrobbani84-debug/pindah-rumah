#include "PRSim/PRLevel01.h"

namespace PRSim
{
namespace
{
constexpr double kStarts[kSectionCount + 1] = {0.0, 20.0, 60.0, 92.0, 128.0, 156.0, 196.0, 215.0};
const char* const kKeys[kSectionCount] = {"Section.Start", "Section.RiceField", "Section.Mud", "Section.Bridge",
                                          "Section.River", "Section.Village", "Section.Goal"};
}

double Level01::PathY(double X)
{
    return 4.0 * SmoothStep(24, 46, X) - 4.0 * SmoothStep(64, 90, X) + 3.0 * SmoothStep(130, 152, X)
         - 5.0 * SmoothStep(158, 176, X) + 4.0 * SmoothStep(178, 195, X);
}
double Level01::PathYaw(double X) { return std::atan2(PathY(X + 0.5) - PathY(X - 0.5), 1.0); }

Section Level01::SectionAt(double X)
{
    for (int I = kSectionCount - 1; I > 0; --I) { if (X >= kStarts[I]) { return static_cast<Section>(I); } }
    return Section::Start;
}
double Level01::SectionStart(Section S) { return kStarts[static_cast<int>(S)]; }
const char* Level01::SectionKey(Section S) { return kKeys[static_cast<int>(S) % kSectionCount]; }

Level01::Level01()
{
    // Offset lateral dari jalur. Denah rumah setengah lebar 2.0 m, jadi 2.9 m menyisakan celah sempit tetapi adil.
    const auto Add = [this](double X, double Offset, double R, double H, ObstacleKind K)
    {
        const double Y = PathY(X) + Offset;
        Obstacles.push_back({{X, Y, Sample(X, Y).Height}, R, H, K});
    };
    for (const double X : {6.0, 14.0}) { Add(X, 6.0, 0.25, 9.0, ObstacleKind::Palm); Add(X, -6.5, 0.25, 9.0, ObstacleKind::Palm); }          // pohon kelapa
    for (const double X : {63.0, 76.0, 88.0}) { Add(X, 4.6, 0.45, 1.0, ObstacleKind::Rock); Add(X - 5.0, -4.8, 0.45, 1.0, ObstacleKind::Rock); } // batu besar
    Add(136.0, 4.0, 0.6, 1.2, ObstacleKind::Rock);
    Add(143.0, -4.0, 0.6, 1.2, ObstacleKind::Rock);
    Add(150.0, 4.2, 0.5, 1.2, ObstacleKind::Rock);                                                                        // batu sungai
    for (const double X : {160.0, 166.0, 172.0, 178.0, 184.0, 190.0}) { Add(X, 3.7, 0.12, 1.3, ObstacleKind::Fence); Add(X, -3.7, 0.12, 1.3, ObstacleKind::Fence); } // pagar
    Add(163.0, -3.3, 0.25, 8.0, ObstacleKind::Tree);
    Add(175.0, 3.3, 0.25, 8.0, ObstacleKind::Tree);
    Add(187.0, -3.3, 0.6, 1.0, ObstacleKind::Well);                                                                       // sumur
}

TerrainSample Level01::Sample(double X, double Y) const
{
    TerrainSample S;
    const double Off = Y - PathY(X);
    const double Side = std::fabs(Off);
    const double DryTraction = Lerp(1.0, 0.72, Wetness);
    S.Traction = DryTraction;
    S.Type = Wetness > 0.4 ? Surface::WetDirt : Surface::DryDirt;
    S.Height = (0.05 * std::sin(X * 0.45) * std::cos(Y * 0.6) + 0.035 * std::sin(X * 1.2) * std::sin(Y * 0.8)) * SmoothStep(4, 12, X) * (1.0 - SmoothStep(194, 199, X));

    switch (SectionAt(X))
    {
    case Section::RiceField:
    {
        // Pematang lebar; di luarnya petak sawah berlumpur yang lebih rendah.
        const double Fade = SmoothStep(20, 23, X) * (1.0 - SmoothStep(57, 60, X));
        const double Drop = SmoothStep(3.5, 4.1, Side) * Fade;
        S.Height += -0.40 * Drop + 0.03 * std::sin(X * 1.3 + Y);
        if (Drop > 0.5)
        {
            S.Type = Surface::Mud;
            S.Traction = Lerp(0.55, 0.45, Wetness);
            S.SpeedScale = 0.6;
            S.WaterDepth = 0.12;
        }
        break;
    }
    case Section::Mud:
    {
        const double M = SmoothStep(60, 64, X) * (1.0 - SmoothStep(87, 91, X)) * (1.0 - SmoothStep(12, 16, Side));
        S.Height += M * (0.12 * std::sin(X * 1.1) * std::sin(Y * 1.0) - 0.05);
        S.Traction = Lerp(DryTraction, Lerp(0.55, 0.42, Wetness), M);
        S.SpeedScale = Lerp(1.0, 0.7, M);
        if (M > 0.4) { S.Type = Surface::Mud; }
        break;
    }
    case Section::Bridge:
    {
        const double Deck = SmoothStep(92, 97, X) * (1.0 - SmoothStep(123, 128, X));
        if (Side <= kBridgeHalfWidth)
        {
            S.Height = 0.45 * Deck + Off * std::tan(BridgeRoll) * SmoothStep(97, 104, X) * (1.0 - SmoothStep(116, 123, X));
            S.Traction = Lerp(0.9, 0.68, Wetness);
            S.Type = Surface::WoodBridge;
        }
        else
        {
            S.Height = Lerp(S.Height, -1.3, SmoothStep(93, 98, X) * (1.0 - SmoothStep(122, 127, X)));
            S.WaterDepth = std::max(0.0, WaterLevel() - S.Height);
            S.Type = S.WaterDepth > 0.05 ? Surface::RiverBed : S.Type;
            S.Traction = 0.6;
            S.SpeedScale = 0.6;
        }
        break;
    }
    case Section::River:
    {
        const double Bed = SmoothStep(129, 137, X) * (1.0 - SmoothStep(147, 155, X));
        S.Height = S.Height * (1.0 - Bed) - 0.55 * Bed + 0.04 * Bed * std::sin(X * 0.9 + Y * 0.7);
        S.WaterDepth = std::max(0.0, WaterLevel() - S.Height);
        if (S.WaterDepth > 0.05)
        {
            S.Type = Surface::RiverBed;
            S.Traction = 0.72;
            S.SpeedScale = Lerp(1.0, 0.65, Clamp(S.WaterDepth / 0.5, 0.0, 1.0));
            S.Current = {0.0, 0.9 * Clamp(S.WaterDepth / 0.5, 0.0, 1.0), 0.0};
        }
        break;
    }
    case Section::Goal:
        // Halaman baru diperkeras batu; di luarnya tetap tanah kampung.
        if (Side < 7.0 && X > 198.0) { S.Type = Surface::Stone; }
        S.Traction = Lerp(1.0, 0.8, Wetness);
        break;
    default: break;
    }
    return S;
}
} // namespace PRSim
