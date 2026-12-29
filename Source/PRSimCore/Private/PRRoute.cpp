#include "PRSim/PRRoute.h"

#include "PRSim/PRRandom.h"

namespace PRSim
{
namespace
{
constexpr double kStart = 16.0, kApron = 9.0; // panjang halaman awal, dan jarak dari akhir bagian terakhir ke garis tujuan

struct Piece { Section Kind; double Length; int MinLeg; };
struct Theme { Piece Pieces[5]; int Count; };
// Di gunung, tanjakan selalu yang pertama supaya turunan dan punggungannya berada di atas.
const Theme kThemes[kLevelCount] = {
    {{{Section::RiceField, 36, 0}, {Section::Mud, 32, 0}, {Section::Bridge, 30, 0}, {Section::Village, 38, 0}, {Section::River, 30, 1}}, 5},
    {{{Section::Wallow, 38, 0}, {Section::Pasture, 38, 0}, {Section::Mud, 32, 0}, {Section::Slope, 38, 1}, {Section::Roots, 34, 1}}, 5},
    {{{Section::Grove, 40, 0}, {Section::River, 32, 0}, {Section::Bridge, 30, 0}, {Section::Narrow, 34, 1}, {Section::Raft, 38, 1}}, 5},
    {{{Section::Climb, 40, 0}, {Section::Terrace, 32, 0}, {Section::Descent, 40, 0}, {Section::Bridge, 32, 1}, {Section::Ridge, 28, 2}}, 5},
    {{{Section::Beach, 38, 0}, {Section::Dunes, 38, 0}, {Section::Cape, 32, 1}, {Section::Tide, 36, 1}}, 4},
};

double Hardness(int Leg) { return std::min(1.0, Leg / 7.0); }

// Tikungan satu bagian: pecahan panjangnya, dan geseran paling jauh dalam meter.
struct Curve { double From, To, Shift; };
void Bendings(Section Kind, Curve (&Out)[3], int& Count)
{
    const auto Set = [&](std::initializer_list<Curve> List) { Count = 0; for (const Curve& C : List) { Out[Count++] = C; } };
    switch (Kind)
    {
    case Section::RiceField: Set({{0.12, 0.80, 4.5}}); break;
    case Section::Mud: Set({{0.12, 0.88, 4.5}}); break;
    case Section::River: Set({{0.10, 0.88, 4.0}}); break;
    case Section::Village: Set({{0.05, 0.50, -5.0}, {0.54, 0.97, 4.5}}); break;
    case Section::Wallow: Set({{0.12, 0.70, 3.5}}); break;
    case Section::Slope: Set({{0.06, 0.56, 5.0}, {0.62, 0.98, -3.5}}); break;
    case Section::Pasture: Set({{0.06, 0.90, 3.5}}); break;
    case Section::Grove: Set({{0.05, 0.35, 4.5}, {0.38, 0.67, -5.0}, {0.70, 0.98, 3.5}}); break;
    case Section::Narrow: Set({{0.15, 0.85, 6.0}}); break;
    case Section::Climb: Set({{0.10, 0.90, 6.0}}); break;
    case Section::Descent: Set({{0.10, 0.90, -6.0}}); break;
    case Section::Terrace: Set({{0.09, 0.90, 5.0}}); break;
    case Section::Ridge: Set({{0.08, 0.92, 3.0}}); break;
    case Section::Beach: Set({{0.10, 0.44, -4.5}, {0.50, 0.86, 4.5}}); break;
    case Section::Tide: Set({{0.11, 0.84, 2.5}}); break;
    case Section::Cape: Set({{0.07, 0.86, 4.0}}); break;
    case Section::Dunes: Set({{0.05, 0.84, 4.0}}); break;
    default: Count = 0; break;
    }
}

// Sepasang benda di kiri dan kanan jalan. Rumah selebar 4 m, jadi sisi dalamnya selalu paling sedikit 2.9 m dari jalur.
void Pair(LevelDef& D, double X, double Gap, double Offset, double Radius, double Height, ObstacleKind Kind)
{
    D.Props.push_back({X, Offset, Radius, Height, Kind});
    D.Props.push_back({X + Gap, -Offset, Radius, Height, Kind});
}

void Furnish(LevelDef& D, Section Kind, double X, double Length, double Hard, Random& R)
{
    const double Tight = 0.3 * Hard, Side = R.Unit() < 0.5 ? -1.0 : 1.0;
    const auto At = [&](double Part) { return X + Length * Part + R.Range(-0.8, 0.8); };
    switch (Kind)
    {
    case Section::Mud:
        for (const double P : {0.15, 0.5, 0.82}) { Pair(D, At(P), -4.0, 4.7 - Tight, 0.45, 1.0, ObstacleKind::Rock); }
        break;
    case Section::River:
        for (const double P : {0.28, 0.62}) { Pair(D, At(P), 5.0, Side * (4.5 - Tight), 0.6, 1.2, ObstacleKind::Rock); }
        break;
    case Section::Village:
        for (int I = 0; I < 6; ++I) { Pair(D, X + 4.0 + 6.0 * I, 0.0, 3.8, 0.12, 1.3, ObstacleKind::Fence); }
        D.Props.push_back({X + 7.0, -Side * 3.4, 0.25, 8.0, ObstacleKind::Tree});
        D.Props.push_back({X + 19.0, Side * 3.4, 0.25, 8.0, ObstacleKind::Tree});
        D.Props.push_back({X + 31.0, -Side * 3.5, 0.6, 1.0, ObstacleKind::Well});
        break;
    case Section::Wallow:
    {
        const int Count = Hard > 0.25 ? 3 : 2;
        for (int I = 0; I < Count; ++I) { D.Puddles.push_back({X + 8.5 + 11.0 * I + R.Range(-1.0, 1.0), Side * (I % 2 ? -2.0 : 2.0), 2.1 + 0.2 * Hard, 1.9 + 0.1 * Hard}); }
        Pair(D, At(0.36), 9.0, 5.0, 0.5, 1.0, ObstacleKind::Rock);
        break;
    }
    case Section::Slope:
        for (const double P : {0.3, 0.8}) { Pair(D, At(P), 0.0, 5.4, 0.45, 1.0, ObstacleKind::Rock); }
        break;
    case Section::Roots:
        for (int I = 0; I < (Hard > 0.4 ? 3 : 2); ++I) { D.Roots.push_back(X + 6.0 + 10.0 * I); Pair(D, X + 4.5 + 10.0 * I, 3.0, 5.2, 0.45, 9.0, ObstacleKind::Tree); }
        break;
    case Section::Pasture:
        for (int I = 0; I < (Hard > 0.4 ? 3 : 2); ++I) { const double S = I % 2 ? -Side : Side; D.Herd.push_back({X + 8.0 + 11.0 * I + R.Range(-1.0, 1.0), S * 1.9, S * 5.6}); }
        for (const double P : {0.05, 0.35, 0.63, 0.92}) { Pair(D, X + Length * P, 0.0, 7.5, 0.12, 1.3, ObstacleKind::Fence); }
        break;
    case Section::Grove:
        for (const double P : {0.10, 0.30, 0.52, 0.75}) { Pair(D, X + Length * P, 4.0, 4.5 - 0.7 * Tight, 0.7, 7.0, ObstacleKind::Bamboo); }
        break;
    case Section::Climb:
        for (const double P : {0.2, 0.6}) { Pair(D, At(P), 7.0, Side * 5.6, 0.6, 1.3, ObstacleKind::Rock); }
        break;
    case Section::Descent:
        for (const double P : {0.2, 0.55}) { Pair(D, At(P), 6.0, Side * 5.3, 0.6, 1.3, ObstacleKind::Rock); }
        break;
    case Section::Beach:
        for (const double P : {0.18, 0.62}) { Pair(D, At(P), 8.0, Side * (4.6 - 0.7 * Tight), 0.9, 1.2, ObstacleKind::Boat); Pair(D, X + Length * (P + 0.12), 5.0, 6.0, 0.25, 9.0, ObstacleKind::Palm); }
        break;
    case Section::Cape:
        for (const double P : {0.2, 0.65}) { Pair(D, At(P), 5.0, Side * 4.9, 0.6, 1.2, ObstacleKind::Rock); }
        break;
    case Section::Dunes:
        for (const double P : {0.2, 0.58}) { Pair(D, X + Length * P, 5.0, 6.0, 0.25, 9.0, ObstacleKind::Palm); }
        break;
    default: break;
    }
}

int ClampRoute(int Route) { return std::max(0, std::min(kRoutes - 1, Route)); }
int ClampLeg(int Leg) { return std::max(0, std::min(kMaxLeg, Leg)); }
} // namespace

std::uint64_t LegSeed(int Route, int Leg) { return Random(static_cast<std::uint64_t>(ClampRoute(Route)) * 1009 + static_cast<std::uint64_t>(ClampLeg(Leg)) * 7919 + 77).Next(); }

LevelId LegTheme(int Route, int Leg)
{
    // Kelima alam diacak per putaran, jadi semuanya kebagian sebelum ada yang berulang.
    const auto Shuffle = [Route](int Round, int (&Out)[kLevelCount])
    {
        Random R(LegSeed(Route, 0) ^ (static_cast<std::uint64_t>(Round) * 0x9E3779B9ull + 0x5450ull));
        for (int I = 0; I < kLevelCount; ++I) { Out[I] = I; }
        for (int I = kLevelCount - 1; I > 0; --I) { std::swap(Out[I], Out[R.Index(I + 1)]); }
    };
    // Pertukaran di awal putaran tidak menyentuh urutan terakhirnya, jadi putaran sebelumnya cukup diacak ulang.
    const int At = ClampLeg(Leg), Round = At / kLevelCount;
    int Order[kLevelCount], Before[kLevelCount];
    Shuffle(Round, Order);
    if (Round > 0) { Shuffle(Round - 1, Before); if (Order[0] == Before[kLevelCount - 1]) { std::swap(Order[0], Order[1]); } }
    return static_cast<LevelId>(Order[At % kLevelCount]);
}

LegStrain GetStrain(int Leg)
{
    const double N = ClampLeg(Leg), Late = std::max(0.0, N - 7.0);
    LegStrain S;
    S.Difficulty = std::min(1.0, 0.3 + 0.1 * N);
    S.Topple = 1.0 + 0.20 * Late;
    S.Damage = 1.0 + 0.25 * N;
    S.Drain = 1.0 + 0.05 * N;
    S.Wear = 0.02 * std::max(0.0, N - 1.0);
    S.Repair = std::max(4.0, 16.0 - 2.0 * N);
    return S;
}

LevelDef MakeLeg(int Route, int Leg)
{
    Random R(LegSeed(Route, Leg));
    const int N = ClampLeg(Leg);
    const LevelId Look = LegTheme(Route, Leg);
    const LevelDef& Home = GetLevelDef(Look);
    const Theme& T = kThemes[static_cast<int>(Look)];
    const double Hard = Hardness(N);

    LevelDef D{};
    D.NameKey = Home.NameKey;
    D.Sky = Home.Sky;
    D.BaseWetness = std::min(0.75, Home.BaseWetness + 0.2 * Hard);
    D.Current = Lerp(1.0, 1.5, Hard);
    D.Chasm = Home.Chasm;
    // Selain etape pertama, cuaca awalnya diambil dari iklim alam itu.
    if (N > 0)
    {
        double Total = 0.0;
        for (const double O : D.Sky.Odds) { Total += O; }
        double At = R.Range(0.0, Total);
        for (int I = 0; I < kWeatherCount; ++I) { At -= D.Sky.Odds[I]; if (D.Sky.Odds[I] > 0.0 && At <= 0.0) { D.Sky.Start = static_cast<Weather>(I); break; } }
    }

    // Pilih bagian yang berbeda-beda; yang sulit baru muncul di etape berikutnya.
    int Order[5], Open = 0;
    for (int I = 0; I < T.Count; ++I) { if (N >= T.Pieces[I].MinLeg) { Order[Open++] = I; } }
    const int Fixed = Look == LevelId::Gunung ? 1 : 0;
    for (int I = Open - 1; I > Fixed; --I) { std::swap(Order[I], Order[Fixed + R.Index(I + 1 - Fixed)]); }
    const int Count = std::min(Open, N < 2 ? 2 : 3);

    D.Stages.push_back({0.0, Section::Start});
    for (const double X : {5.0, 12.0}) { Pair(D, X, 1.0, 6.3, 0.25, 9.0, Look == LevelId::Gunung ? ObstacleKind::Tree : ObstacleKind::Palm); }
    double X = kStart, Y = 0.0;
    for (int I = 0; I < Count; ++I)
    {
        const Piece& P = T.Pieces[Order[I]];
        D.Stages.push_back({X, P.Kind});
        Curve Curves[3];
        int Bends = 0;
        Bendings(P.Kind, Curves, Bends);
        // Jalan dijaga tetap dekat ke tengah dunia: tikungan pertama menuju ke sana bila sudah jauh.
        const double Turn = (std::fabs(Y) > 5.0 ? (Curves[0].Shift * Y > 0.0) : R.Unit() < 0.5) ? -1.0 : 1.0;
        for (int B = 0; B < Bends; ++B)
        {
            const double Shift = Turn * Curves[B].Shift * Lerp(0.65, 1.0, Hard) * R.Range(0.85, 1.0);
            D.Bends.push_back({X + P.Length * Curves[B].From, X + P.Length * Curves[B].To, Shift});
            Y += Shift;
        }
        if (P.Kind == Section::Climb) { D.Rises.push_back({X + 2.0, X + P.Length - 2.0, 3.3}); }
        if (P.Kind == Section::Descent) { D.Rises.push_back({X + 2.0, X + P.Length - 3.0, -3.3}); }
        if (P.Kind == Section::Terrace) { for (int K = 0; K < 6; ++K) { D.Steps.push_back(X + 4.0 + 5.0 * K); } }
        Furnish(D, P.Kind, X, P.Length, Hard, R);
        X += P.Length;
    }
    D.Stages.push_back({X, Section::Goal});
    D.GoalX = X + kApron;
    D.Length = D.GoalX + 10.0;
    D.ParTime = D.GoalX;
    for (int I = 0; I < 3; ++I) { D.Medals[I] = D.GoalX * (1.0 + 0.2 * I); }
    return D;
}

std::shared_ptr<const LevelDef> FindDef(LevelId Id, int Route, int Leg)
{
    if (Route < 0) { return {std::shared_ptr<const LevelDef>(), &GetLevelDef(Id)}; } // data tetap hidup selama program berjalan
    return std::shared_ptr<const LevelDef>(new LevelDef(MakeLeg(Route, Leg))); // make_shared butuh bagian libstdc++ yang tidak ada di wasm
}
} // namespace PRSim
