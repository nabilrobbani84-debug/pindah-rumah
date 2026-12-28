#include "PRSim/PRLevel.h"

namespace PRSim
{
namespace
{
const char* const kKeys[kSectionCount] = {"Section.Start", "Section.RiceField", "Section.Mud", "Section.Bridge",
                                          "Section.River", "Section.Village", "Section.Goal", "Section.Wallow",
                                          "Section.Slope", "Section.Roots", "Section.Pasture"};

LevelDef MakeKampung()
{
    LevelDef D{};
    D.NameKey = "Level.Kampung";
    D.GoalX = 206.0;
    D.Length = 215.0;
    D.ParTime = 210.0;
    D.Medals[0] = 205.0; D.Medals[1] = 240.0; D.Medals[2] = 300.0;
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

// Jalan tanah merah setelah hujan: laju dan kuda-kuda menentukan.
LevelDef MakeLumpur()
{
    LevelDef D{};
    D.NameKey = "Level.Lumpur";
    D.GoalX = 174.0;
    D.Length = 184.0;
    D.ParTime = 180.0;
    D.Medals[0] = 180.0; D.Medals[1] = 215.0; D.Medals[2] = 275.0;
    D.BaseWetness = 0.5;
    D.bOvercast = true;
    D.Stages = {{0.0, Section::Start}, {18.0, Section::Wallow}, {56.0, Section::Slope}, {94.0, Section::Roots}, {126.0, Section::Pasture}, {164.0, Section::Goal}};
    D.Bends = {{22, 44, -3.0}, {58, 78, 5.0}, {80, 98, -4.0}, {128, 160, 3.0}};
    D.Puddles = {{26.0, 1.9, 2.1, 1.9}, {37.0, -2.0, 2.2, 1.9}, {48.0, 2.0, 2.3, 2.0}};
    D.Roots = {99.5, 109.5, 119.5};
    D.Herd = {{134.0, -1.9, -5.6}, {145.0, 1.9, 5.6}, {156.0, -1.8, -5.6}};
    for (const double X : {5.0, 13.0}) { D.Props.push_back({X, 6.2, 0.25, 8.0, ObstacleKind::Tree}); D.Props.push_back({X + 2.0, -6.4, 0.25, 9.0, ObstacleKind::Palm}); }
    for (const double X : {31.0, 53.0}) { D.Props.push_back({X, 5.0, 0.5, 1.0, ObstacleKind::Rock}); D.Props.push_back({X + 9.0, -5.0, 0.5, 1.0, ObstacleKind::Rock}); }
    for (const double X : {67.0, 87.0}) { D.Props.push_back({X, 5.4, 0.45, 1.0, ObstacleKind::Rock}); D.Props.push_back({X, -5.4, 0.45, 1.0, ObstacleKind::Rock}); }
    for (const double X : {98.0, 108.0, 118.0}) { D.Props.push_back({X, 5.2, 0.45, 9.0, ObstacleKind::Tree}); D.Props.push_back({X + 3.0, -5.2, 0.45, 9.0, ObstacleKind::Tree}); }
    for (const double X : {128.0, 139.0, 150.0, 161.0}) { D.Props.push_back({X, 7.5, 0.12, 1.3, ObstacleKind::Fence}); D.Props.push_back({X, -7.5, 0.12, 1.3, ObstacleKind::Fence}); }
    return D;
}
}

const LevelDef& GetLevelDef(LevelId Id)
{
    static const LevelDef Levels[kLevelCount] = {MakeKampung(), MakeLumpur()};
    return Levels[Id < LevelId::Count ? static_cast<int>(Id) : 0];
}

LevelMap::LevelMap(LevelId InId) : Data(&GetLevelDef(InId)), LevelKey(InId < LevelId::Count ? InId : LevelId::Kampung)
{
    for (const Prop& P : Data->Props)
    {
        const double Y = PathY(P.X) + P.Offset;
        Obstacles.push_back({{P.X, Y, Sample(P.X, Y).Height}, P.Radius, P.Height, P.Kind});
    }
    for (int I = 0; I < NumHerd(); ++I)
    {
        Obstacles.push_back({Vec3(), 0.9, 1.2, ObstacleKind::Buffalo});
        SetHerdAway(I, 0.0);
    }
}

void LevelMap::SetHerdAway(int Index, double Away)
{
    if (Index < 0 || Index >= NumHerd()) { return; }
    HerdAway[Index] = Clamp(Away, 0.0, 1.0);
    const Beast& B = Data->Herd[static_cast<size_t>(Index)];
    const double Y = PathY(B.X) + Lerp(B.Offset, B.Aside, SmoothStep(0.15, 1.0, HerdAway[Index])); // berdiri dulu, baru berjalan
    Obstacles[Data->Props.size() + static_cast<size_t>(Index)].Base = {B.X, Y, Sample(B.X, Y).Height};
}

int LevelMap::RootNear(double X, double Reach) const
{
    int Best = -1;
    for (int I = 0; I < static_cast<int>(Data->Roots.size()); ++I)
    {
        const double D = std::fabs(Data->Roots[static_cast<size_t>(I)] - X);
        if (D < Reach) { Reach = D; Best = I; }
    }
    return Best;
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
    case Section::Wallow:
    {
        // Jalan basah biasa dengan kubangan yang bisa dihindari dengan bergeser.
        const double M = SmoothStep(From, From + 4, X) * (1.0 - SmoothStep(To - 4, To, X));
        S.Traction = Lerp(DryTraction, Lerp(0.72, 0.60, Wetness), M);
        S.SpeedScale = Lerp(1.0, 0.9, M);
        for (const Puddle& P : Data->Puddles)
        {
            const double DX = (X - P.X) / P.HalfX, DY = (Off - P.Offset) / P.HalfY;
            const double In = 1.0 - SmoothStep(0.55, 1.1, std::sqrt(DX * DX + DY * DY));
            if (In <= 0.0) { continue; }
            S.Height -= 0.20 * In;
            S.Traction = Lerp(S.Traction, 0.42, In);
            S.SpeedScale = Lerp(S.SpeedScale, 0.45, In);
            S.WaterDepth = std::max(S.WaterDepth, 0.16 * In - 0.03);
            if (In > 0.25) { S.Type = Surface::Mud; }
        }
        break;
    }
    case Section::Slope:
    {
        // Badan jalan miring ke samping, lalu berganti arah di tengah. Lumpurnya menyeret kaki ke sisi rendah.
        const double Mid = 0.5 * (From + To);
        const double Lean = SmoothStep(From + 2, From + 8, X) - 2.0 * SmoothStep(Mid - 4, Mid + 4, X) + SmoothStep(To - 8, To - 2, X); // positif: sisi +Y rendah
        const double M = SmoothStep(From, From + 4, X) * (1.0 - SmoothStep(To - 4, To, X));
        const double Down = Lean * (Off > 0.0 ? 1.0 : -1.0);
        S.Height -= 0.08 * Lean * Clamp(Off, -4.5, 4.5);
        S.Height += Down > 0.0 ? -0.45 * Down * SmoothStep(3.9, 5.2, Side) : -0.30 * Down * Clamp(Side - 4.2, 0.0, 4.0);
        S.Traction = Lerp(DryTraction, Lerp(0.62, 0.48, Wetness), M);
        S.SpeedScale = Lerp(1.0, 0.8, M);
        S.Current = {0.0, 1.5 * Lean * M, 0.0};
        if (M > 0.4) { S.Type = Surface::Mud; }
        break;
    }
    case Section::Roots:
        for (const double Root : Data->Roots)
        {
            const double D = std::fabs(X - Root - 0.22 * std::sin(Y * 0.8));
            if (D > 0.55 || Side > 9.0) { continue; }
            S.Height += 0.16 * (1.0 - SmoothStep(0.10, 0.55, D)) * (1.0 - SmoothStep(7.0, 9.0, Side));
            if (D < 0.30 && Side < 7.5) { S.Snag = 0.13; }
        }
        break;
    case Section::Pasture:
    {
        const double M = SmoothStep(From, From + 4, X) * (1.0 - SmoothStep(To - 4, To, X));
        S.Height += M * 0.05 * std::sin(X * 0.9) * std::sin(Y * 0.8);
        S.Traction = Lerp(DryTraction, Lerp(0.66, 0.52, Wetness), M);
        S.SpeedScale = Lerp(1.0, 0.85, M);
        if (M > 0.4) { S.Type = Surface::Mud; }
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
