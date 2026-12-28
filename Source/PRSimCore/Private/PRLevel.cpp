#include "PRSim/PRLevel.h"

namespace PRSim
{
namespace
{
const char* const kKeys[kSectionCount] = {"Section.Start", "Section.RiceField", "Section.Mud", "Section.Bridge",
                                          "Section.River", "Section.Village", "Section.Goal"};

LevelDef MakeKampung()
{
    LevelDef D;
    D.NameKey = "Level.Kampung";
    D.GoalX = 206.0;
    D.Length = 215.0;
    D.ParTime = 210.0;
    D.Stages = {{0.0, Section::Start}, {20.0, Section::RiceField}, {60.0, Section::Mud}, {92.0, Section::Bridge},
                {128.0, Section::River}, {156.0, Section::Village}, {196.0, Section::Goal}};
    D.Bends = {{24, 46, 4.0}, {64, 90, -4.0}, {130, 152, 3.0}, {158, 176, -5.0}, {178, 195, 4.0}};
    // Denah rumah setengah lebar 2.0 m, jadi 2.9 m dari jalur menyisakan celah sempit tetapi adil.
    for (const double X : {6.0, 14.0}) { D.Props.push_back({X, 6.0, 0.25, 9.0, ObstacleKind::Palm}); D.Props.push_back({X, -6.5, 0.25, 9.0, ObstacleKind::Palm}); }
    for (const double X : {63.0, 76.0, 88.0}) { D.Props.push_back({X, 4.6, 0.45, 1.0, ObstacleKind::Rock}); D.Props.push_back({X - 5.0, -4.8, 0.45, 1.0, ObstacleKind::Rock}); }
    D.Props.push_back({136.0, 4.0, 0.6, 1.2, ObstacleKind::Rock}); // batu sungai
    D.Props.push_back({143.0, -4.0, 0.6, 1.2, ObstacleKind::Rock});
    D.Props.push_back({150.0, 4.2, 0.5, 1.2, ObstacleKind::Rock});
    for (const double X : {160.0, 166.0, 172.0, 178.0, 184.0, 190.0}) { D.Props.push_back({X, 3.7, 0.12, 1.3, ObstacleKind::Fence}); D.Props.push_back({X, -3.7, 0.12, 1.3, ObstacleKind::Fence}); }
    D.Props.push_back({163.0, -3.3, 0.25, 8.0, ObstacleKind::Tree});
    D.Props.push_back({175.0, 3.3, 0.25, 8.0, ObstacleKind::Tree});
    D.Props.push_back({187.0, -3.3, 0.6, 1.0, ObstacleKind::Well});
    return D;
}
}

const LevelDef& GetLevelDef(LevelId Id)
{
    static const LevelDef Levels[kLevelCount] = {MakeKampung()};
    return Levels[Id < LevelId::Count ? static_cast<int>(Id) : 0];
}

LevelMap::LevelMap(LevelId InId) : Data(&GetLevelDef(InId)), LevelKey(InId < LevelId::Count ? InId : LevelId::Kampung)
{
    for (const Prop& P : Data->Props)
    {
        const double Y = PathY(P.X) + P.Offset;
        Obstacles.push_back({{P.X, Y, Sample(P.X, Y).Height}, P.Radius, P.Height, P.Kind});
    }
}

double LevelMap::PathY(double X) const
{
    double Y = 0.0;
    for (const Bend& B : Data->Bends) { Y += B.Shift * SmoothStep(B.From, B.To, X); }
    return Y;
}

int LevelMap::StageAt(double X) const
{
    for (int I = NumStages() - 1; I > 0; --I) { if (X >= Data->Stages[static_cast<size_t>(I)].From) { return I; } }
    return 0;
}
double LevelMap::StageFrom(int Index) const { return Index < NumStages() ? Data->Stages[static_cast<size_t>(std::max(0, Index))].From : Length(); }
double LevelMap::SectionStart(Section S) const
{
    for (const Stage& G : Data->Stages) { if (G.Kind == S) { return G.From; } }
    return Length();
}
const char* LevelMap::SectionKey(Section S) { return kKeys[static_cast<int>(S) % kSectionCount]; }

TerrainSample LevelMap::Sample(double X, double Y) const
{
    TerrainSample S;
    const int Index = StageAt(X);
    const double From = StageFrom(Index), To = StageFrom(Index + 1), GoalFrom = StageFrom(NumStages() - 1);
    const double Off = Y - PathY(X);
    const double Side = std::fabs(Off);
    const double DryTraction = Lerp(1.0, 0.72, Wetness);
    S.Traction = DryTraction;
    S.Type = Wetness > 0.4 ? Surface::WetDirt : Surface::DryDirt;
    S.Height = (0.05 * std::sin(X * 0.45) * std::cos(Y * 0.6) + 0.035 * std::sin(X * 1.2) * std::sin(Y * 0.8)) * SmoothStep(4, 12, X) * (1.0 - SmoothStep(GoalFrom - 2, GoalFrom + 3, X));

    switch (StageKind(Index))
    {
    case Section::RiceField:
    {
        // Pematang lebar; di luarnya petak sawah berlumpur yang lebih rendah.
        const double Fade = SmoothStep(From, From + 3, X) * (1.0 - SmoothStep(To - 3, To, X));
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
        const double M = SmoothStep(From, From + 4, X) * (1.0 - SmoothStep(To - 5, To - 1, X)) * (1.0 - SmoothStep(12, 16, Side));
        S.Height += M * (0.12 * std::sin(X * 1.1) * std::sin(Y * 1.0) - 0.05);
        S.Traction = Lerp(DryTraction, Lerp(0.55, 0.42, Wetness), M);
        S.SpeedScale = Lerp(1.0, 0.7, M);
        if (M > 0.4) { S.Type = Surface::Mud; }
        break;
    }
    case Section::Bridge:
    {
        const double Deck = SmoothStep(From, From + 5, X) * (1.0 - SmoothStep(To - 5, To, X));
        if (Side <= kBridgeHalfWidth)
        {
            S.Height = 0.45 * Deck + Off * std::tan(BridgeRoll) * SmoothStep(From + 5, From + 12, X) * (1.0 - SmoothStep(To - 12, To - 5, X));
            S.Traction = Lerp(0.9, 0.68, Wetness);
            S.Type = Surface::WoodBridge;
        }
        else
        {
            S.Height = Lerp(S.Height, -1.3, SmoothStep(From + 1, From + 6, X) * (1.0 - SmoothStep(To - 6, To - 1, X)));
            S.WaterDepth = std::max(0.0, WaterLevel() - S.Height);
            S.Type = S.WaterDepth > 0.05 ? Surface::RiverBed : S.Type;
            S.Traction = 0.6;
            S.SpeedScale = 0.6;
        }
        break;
    }
    case Section::River:
    {
        const double Bed = SmoothStep(From + 1, From + 9, X) * (1.0 - SmoothStep(To - 9, To - 1, X));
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
        if (Side < 7.0 && X > From + 2.0) { S.Type = Surface::Stone; }
        S.Traction = Lerp(1.0, 0.8, Wetness);
        break;
    default: break;
    }
    return S;
}
} // namespace PRSim
