#include "PRSim/PRLevel.h"

#include "PRSim/PRRoute.h"

namespace PRSim
{
namespace
{
const char* const kKeys[kSectionCount] = {"Section.Start", "Section.RiceField", "Section.Mud", "Section.Bridge",
                                          "Section.River", "Section.Village", "Section.Goal", "Section.Wallow",
                                          "Section.Slope", "Section.Roots", "Section.Pasture", "Section.Grove", "Section.Narrow",
                                          "Section.Raft", "Section.Climb", "Section.Terrace", "Section.Ridge", "Section.Descent",
                                          "Section.Beach", "Section.Tide", "Section.Cape", "Section.Dunes"};

// Urutan peluang: cerah, mendung, gerimis, hujan deras, badai petir, kabut, angin kencang, terik.
constexpr Climate kVillageSky{Weather::Clear, {0.7, 1.0, 1.0, 0.45, 0.3, 0.35, 0.35, 0.5}};
constexpr Climate kMudSky{Weather::Cloudy, {0.0, 0.6, 1.1, 1.1, 0.8, 0.6, 0.0, 0.0}};
constexpr Climate kRiverSky{Weather::Fog, {0.6, 0.9, 1.0, 1.1, 0.6, 0.8, 0.4, 0.0}};
constexpr Climate kMountainSky{Weather::Clear, {0.8, 0.7, 0.6, 0.0, 0.9, 1.2, 1.2, 0.5}};
constexpr Climate kCoastSky{Weather::Hot, {0.8, 0.7, 0.4, 0.7, 0.9, 0.0, 1.3, 1.1}};

LevelDef MakeKampung()
{
    LevelDef D{};
    D.NameKey = "Level.Kampung";
    D.Sky = kVillageSky;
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
    D.Sky = kMudSky;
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

// Rumah harus diputar mengikuti jalannya: rumpun bambu, titian miring, arus deras, lalu rakit yang tidak pernah diam.
LevelDef MakeSungai()
{
    LevelDef D{};
    D.NameKey = "Level.Sungai";
    D.GoalX = 172.0;
    D.Length = 182.0;
    D.ParTime = 190.0;
    D.Medals[0] = 172.0; D.Medals[1] = 205.0; D.Medals[2] = 260.0;
    D.Sky = kRiverSky;
    D.BaseWetness = 0.25;
    D.Current = 1.45;
    D.Stages = {{0.0, Section::Start}, {18.0, Section::Grove}, {58.0, Section::Narrow}, {92.0, Section::River}, {124.0, Section::Raft}, {162.0, Section::Goal}};
    D.Bends = {{20, 32, 4.5}, {33, 45, -5.0}, {46, 57, 3.5}, {63, 87, 6.0}, {95, 119, -5.0}};
    for (const double X : {5.0, 13.0}) { D.Props.push_back({X, 6.3, 0.25, 9.0, ObstacleKind::Palm}); D.Props.push_back({X + 1.5, -6.2, 0.25, 8.0, ObstacleKind::Tree}); }
    for (const double X : {22.0, 30.0, 39.0, 48.0}) { D.Props.push_back({X, 4.3, 0.7, 7.0, ObstacleKind::Bamboo}); D.Props.push_back({X + 4.0, -4.3, 0.7, 7.0, ObstacleKind::Bamboo}); }
    for (const double X : {100.0, 112.0}) { D.Props.push_back({X, 4.5, 0.6, 1.3, ObstacleKind::Rock}); D.Props.push_back({X + 5.0, -4.5, 0.6, 1.3, ObstacleKind::Rock}); }
    return D;
}

// Naik, melewati undakan dan punggungan berangin, menyeberangi jurang, lalu turun tanpa kebablasan.
LevelDef MakeGunung()
{
    LevelDef D{};
    D.NameKey = "Level.Gunung";
    D.GoalX = 194.0;
    D.Length = 204.0;
    D.ParTime = 215.0;
    D.Medals[0] = 195.0; D.Medals[1] = 230.0; D.Medals[2] = 295.0;
    D.Sky = kMountainSky;
    D.Chasm = 9.0;
    D.Stages = {{0.0, Section::Start}, {16.0, Section::Climb}, {56.0, Section::Terrace}, {88.0, Section::Ridge}, {114.0, Section::Bridge}, {144.0, Section::Descent}, {184.0, Section::Goal}};
    D.Rises = {{18, 54, 3.3}, {146, 181, -3.3}};
    D.Steps = {60.0, 65.0, 70.0, 75.0, 80.0, 85.0};
    D.Bends = {{20, 52, 6.0}, {59, 85, -5.0}, {90, 112, 3.0}, {148, 180, -6.0}};
    for (const double X : {5.0, 12.0}) { D.Props.push_back({X, 6.2, 0.25, 8.0, ObstacleKind::Tree}); D.Props.push_back({X + 1.0, -6.4, 0.25, 8.0, ObstacleKind::Tree}); }
    for (const double X : {24.0, 40.0}) { D.Props.push_back({X, 5.6, 0.6, 1.3, ObstacleKind::Rock}); D.Props.push_back({X + 7.0, -5.6, 0.6, 1.3, ObstacleKind::Rock}); }
    for (const double X : {152.0, 166.0}) { D.Props.push_back({X, 5.2, 0.6, 1.3, ObstacleKind::Rock}); D.Props.push_back({X + 6.0, -5.2, 0.6, 1.3, ObstacleKind::Rock}); }
    return D;
}

// Pasir memperlambat, ombak datang berkala, dan angin laut mendorong dinding rumah.
LevelDef MakePesisir()
{
    LevelDef D{};
    D.NameKey = "Level.Pesisir";
    D.GoalX = 168.0;
    D.Length = 178.0;
    D.ParTime = 210.0;
    D.Medals[0] = 195.0; D.Medals[1] = 230.0; D.Medals[2] = 295.0;
    D.Sky = kCoastSky;
    D.Stages = {{0.0, Section::Start}, {16.0, Section::Beach}, {54.0, Section::Tide}, {90.0, Section::Cape}, {120.0, Section::Dunes}, {158.0, Section::Goal}};
    D.Bends = {{20, 32, -4.0}, {35, 48, 4.5}, {58, 84, 2.5}, {92, 116, -4.0}, {122, 152, 4.0}};
    for (const double X : {5.0, 12.0}) { D.Props.push_back({X, 6.2, 0.25, 9.0, ObstacleKind::Palm}); D.Props.push_back({X + 1.0, -6.4, 0.25, 9.0, ObstacleKind::Palm}); }
    for (const double X : {23.0, 41.0}) { D.Props.push_back({X, 4.4, 0.9, 1.2, ObstacleKind::Boat}); D.Props.push_back({X + 8.0, -4.4, 0.9, 1.2, ObstacleKind::Boat}); }
    for (const double X : {28.0, 46.0, 128.0, 142.0}) { D.Props.push_back({X, 6.0, 0.25, 9.0, ObstacleKind::Palm}); D.Props.push_back({X + 5.0, -6.0, 0.25, 9.0, ObstacleKind::Palm}); }
    for (const double X : {96.0, 110.0}) { D.Props.push_back({X, 4.8, 0.6, 1.2, ObstacleKind::Rock}); D.Props.push_back({X + 5.0, -4.8, 0.6, 1.2, ObstacleKind::Rock}); }
    return D;
}

// Tanjakan dengan kemiringan tetap di tengah dan lengkung halus di kedua ujungnya.
double Ramp(const Rise& R, double X)
{
    constexpr double kEase = 3.0;
    const double L = R.To - R.From, T = Clamp(X - R.From, 0.0, L), Slope = R.Height / (L - kEase);
    if (T < kEase) { return 0.5 * Slope * T * T / kEase; }
    if (T > L - kEase) { return R.Height - 0.5 * Slope * (L - T) * (L - T) / kEase; }
    return Slope * (T - 0.5 * kEase);
}
// Masuk dan keluar satu bagian dengan halus.
double Within(double X, double From, double To, double Edge) { return SmoothStep(From, From + Edge, X) * (1.0 - SmoothStep(To - Edge, To, X)); }
}

const LevelDef& GetLevelDef(LevelId Id)
{
    static const LevelDef Levels[kLevelCount] = {MakeKampung(), MakeLumpur(), MakeSungai(), MakeGunung(), MakePesisir()};
    return Levels[Id < LevelId::Count ? static_cast<int>(Id) : 0];
}

LevelMap::LevelMap(LevelId InId) : Data(FindDef(InId, -1, 0)), LevelKey(InId < LevelId::Count ? InId : LevelId::Kampung) { Build(); }
LevelMap::LevelMap(int InRoute, int InLeg) : Data(FindDef(LevelId::Kampung, std::max(0, InRoute), InLeg)), LevelKey(LegTheme(InRoute, InLeg)), RouteCode(std::max(0, std::min(kRoutes - 1, InRoute))), LegIndex(std::max(0, std::min(kMaxLeg, InLeg))) { Build(); }

void LevelMap::Build()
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

double PathCenter(const LevelDef& Def, double X)
{
    double Y = 0.0;
    for (const Bend& B : Def.Bends) { Y += B.Shift * SmoothStep(B.From, B.To, X); }
    return Y;
}

double LevelMap::PathY(double X) const { return PathCenter(*Data, X); }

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
double LevelMap::Elevation(double X) const
{
    double H = 0.0;
    for (const Rise& R : Data->Rises) { H += Ramp(R, X); }
    for (const double Edge : Data->Steps) { H += kStepHeight * SmoothStep(Edge - 0.4, Edge + 0.4, X); }
    return H;
}
double LevelMap::DeckHalf(double X) const
{
    switch (SectionAt(X))
    {
    case Section::Bridge: return kBridgeHalfWidth;
    case Section::Narrow: return kNarrowHalfWidth;
    case Section::Raft: return kRaftHalfWidth;
    case Section::Ridge: return kRidgeHalfWidth;
    default: return 0.0;
    }
}
bool LevelMap::HasFooting(const Vec3& At) const
{
    const double Half = DeckHalf(At.X);
    if (Half > 0.0 && std::fabs(At.Y - DeckMid(At.X)) > Half - 0.12) { return false; }
    return Sample(At.X, At.Y).WaterDepth < 0.9;
}

double LevelMap::DeckMid(double X) const
{
    double Y = PathY(X);
    const int Index = StageAt(X);
    if (StageKind(Index) == Section::Raft) { Y += 0.5 * std::sin(Clock * 0.45 + X * 0.05) * Within(X, StageFrom(Index), StageFrom(Index + 1), 8.0); }
    return Y;
}
double LevelMap::WindAt(double X) const
{
    const int Index = StageAt(X);
    const double M = Within(X, StageFrom(Index), StageFrom(Index + 1), 5.0);
    return StageKind(Index) == Section::Cape ? -420.0 * M : StageKind(Index) == Section::Ridge ? 340.0 * M : 0.0;
}
double LevelMap::Wash() const { return std::pow(std::max(0.0, std::sin(2.0 * kPi * Clock / kWavePeriod)), 1.3); }
const char* LevelMap::SectionKey(Section S) { return kKeys[static_cast<int>(S) % kSectionCount]; }

namespace
{
// Di luar titian: tanah turun ke dasar sungai atau jurang.
void Chasm(TerrainSample& S, double Amount, double Depth)
{
    S.Height = Lerp(S.Height, -Depth, Amount);
    S.WaterDepth = std::max(0.0, LevelMap::WaterLevel() - S.Height);
    S.Type = S.WaterDepth > 0.05 ? Surface::RiverBed : S.Type;
    S.Traction = 0.6;
    S.SpeedScale = 0.6;
}
}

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
            S.Height = Lerp(S.Height, -Data->Chasm, SmoothStep(From + 1, From + 6, X) * (1.0 - SmoothStep(To - 6, To - 1, X)));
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
        // Hujan menderaskan dan menaikkan sungai.
        const double Flood = Clamp((Wetness - Data->BaseWetness) / (1.0 - Data->BaseWetness), 0.0, 1.0);
        S.WaterDepth = std::max(0.0, WaterLevel() - S.Height) + 0.08 * Bed * Flood;
        if (S.WaterDepth > 0.05)
        {
            S.Type = Surface::RiverBed;
            S.Traction = 0.72;
            S.SpeedScale = Lerp(1.0, 0.65, Clamp(S.WaterDepth / 0.5, 0.0, 1.0));
            S.Current = {0.0, 0.9 * Data->Current * (1.0 + 0.7 * Flood) * Clamp(S.WaterDepth / 0.5, 0.0, 1.0), 0.0};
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
        S.Hold = 0.7;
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
    case Section::Grove:
        S.Traction = Lerp(0.95, 0.7, Wetness); // serasah daun bambu
        break;
    case Section::Narrow:
    {
        const double Deck = Within(X, From, To, 5.0);
        if (Side <= kNarrowHalfWidth)
        {
            S.Height = 0.40 * Deck + Off * std::tan(BridgeRoll) * Within(X, From + 4, To - 4, 7.0);
            S.Traction = Lerp(0.88, 0.66, Wetness);
            S.Type = Surface::WoodBridge;
        }
        else { Chasm(S, SmoothStep(From + 1, From + 6, X) * (1.0 - SmoothStep(To - 6, To - 1, X)), Data->Chasm); }
        break;
    }
    case Section::Raft:
    {
        // Rakit bambu berjajar: tiap ruas naik turun sendiri, dan seluruhnya hanyut pelan ke kiri dan kanan.
        const double M = Within(X, From, To, 5.0), Across = Y - DeckMid(X);
        if (std::fabs(Across) <= kRaftHalfWidth)
        {
            const double Along = (X - From) / kPontoon, Joint = SmoothStep(0.86, 1.0, Along - std::floor(Along));
            const auto Bob = [&](double I) { return 0.055 * std::sin(Clock * 1.25 + I * 1.9) + Across * 0.022 * std::sin(Clock * 0.95 + I * 2.6); };
            S.Height = M * (0.22 + Lerp(Bob(std::floor(Along)), Bob(std::floor(Along) + 1.0), Joint));
            S.Traction = Lerp(0.82, 0.62, Wetness);
            S.SpeedScale = Lerp(1.0, 0.85, M);
            S.Type = Surface::WoodBridge;
        }
        else { Chasm(S, SmoothStep(From + 1, From + 6, X) * (1.0 - SmoothStep(To - 6, To - 1, X)), Data->Chasm); }
        break;
    }
    case Section::Climb:
        S.Traction = Lerp(0.85, 0.66, Wetness);
        S.Type = Surface::Gravel;
        break;
    case Section::Terrace:
    {
        // Undakan sawah; petaknya berair di kedua sisi jalan.
        const double Drop = SmoothStep(4.2, 4.8, Side) * Within(X, From, To, 3.0);
        S.Height -= 0.35 * Drop;
        if (Drop > 0.5) { S.Type = Surface::Mud; S.Traction = Lerp(0.55, 0.45, Wetness); S.SpeedScale = 0.6; S.WaterDepth = 0.12; }
        break;
    }
    case Section::Ridge:
    {
        const double M = Within(X, From, To, 5.0);
        S.Traction = Lerp(0.92, 0.68, Wetness);
        S.Type = Surface::Gravel;
        S.Height -= 8.0 * M * SmoothStep(kRidgeHalfWidth, kRidgeHalfWidth + 3.5, Side);
        if (Side > kRidgeHalfWidth + 1.2 && M > 0.5) { S.WaterDepth = 1.2; } // terperosok ke lereng: dijemput kembali seperti yang hanyut
        break;
    }
    case Section::Descent:
        S.Traction = Lerp(0.74, 0.55, Wetness);
        S.Type = Surface::Mud;
        break;
    case Section::Beach:
    case Section::Dunes:
    {
        // Pasir basah lebih padat, jadi hujan justru melancarkan langkah di pantai.
        const double M = Within(X, From, To, 4.0);
        if (StageKind(Index) == Section::Dunes) { S.Height += M * (0.30 * std::sin(X * 0.45) + 0.05 * std::sin(X * 0.45 + Y * 0.5)); }
        S.Traction = Lerp(1.0, Lerp(0.82, 0.86, Wetness), M);
        S.SpeedScale = Lerp(1.0, Lerp(0.74, 0.88, Wetness), M);
        S.Type = Surface::Sand;
        break;
    }
    case Section::Tide:
    {
        // Sisi +Y adalah laut. Ombak mendorong ke darat saat datang dan menyeret ke laut saat surut.
        const double M = Within(X, From, To, 5.0), Low = SmoothStep(-7.0, 9.0, Off), Reach = Wash();
        S.Height -= M * (0.5 * SmoothStep(-2.0, 12.0, Off) + 0.02 * Clamp(Off, -4.0, 4.0));
        S.WaterDepth = M * std::max(0.0, 0.85 * Reach * (0.3 + 0.7 * Low) - 0.10);
        const double Deep = Clamp(S.WaterDepth / 0.4, 0.0, 1.0);
        S.Current = {0.0, -2.6 * Deep * std::cos(2.0 * kPi * Clock / kWavePeriod), 0.0};
        S.Hold = 0.6;
        S.Traction = Lerp(1.0, 0.85, M);
        S.SpeedScale = Lerp(1.0, Lerp(0.95, 0.6, Deep), M);
        S.Type = Surface::Sand;
        break;
    }
    case Section::Cape:
    {
        const double M = Within(X, From, To, 4.0), Drop = M * SmoothStep(3.9, 5.4, Side);
        S.Height -= 0.75 * Drop;
        S.WaterDepth = std::max(0.0, 0.75 * Drop - 0.25);
        S.Traction = Lerp(0.9, 0.7, Wetness);
        S.SpeedScale = Lerp(1.0, 0.6, Drop);
        S.Type = Drop > 0.5 ? Surface::RiverBed : Surface::Gravel;
        break;
    }
    default: break;
    }

    // Di tanjakan beban menarik ke bawah; kuda-kuda menahannya.
    if (StageKind(Index) == Section::Climb || StageKind(Index) == Section::Descent) { S.Current.X = -13.0 * Grade(X); S.Hold = 0.75; }
    S.Height += Elevation(X);
    return S;
}
} // namespace PRSim
