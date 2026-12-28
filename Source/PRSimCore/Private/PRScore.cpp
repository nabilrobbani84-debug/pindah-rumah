#include "PRSim/PRScore.h"

namespace PRSim
{
ScoreCard ComputeScore(const MatchStats& S, double Integrity, const HouseInteriorSystem& Interior, double ParTime)
{
    ScoreCard R;
    const auto Points = [](double Max, double Ratio) { return static_cast<int>(std::lround(Max * Clamp(Ratio, 0.0, 1.0))); };

    R.Time = Points(2500, 1.0 - (S.Time / std::max(1.0, ParTime) - 1.0) / 1.5);
    R.House = Points(2500, Integrity / 100.0 - 0.15 * S.Collapses - 0.05 * S.CheckpointResets);

    double Kept = 0.0, Sum = 0.0;
    for (int I = 0; I < kItemCount; ++I)
    {
        const Item& It = Interior.GetItems()[I];
        const double V = GetItemDef(I).Value;
        Sum += V;
        // Barang yang jatuh lalu ditegakkan masih bernilai sebagian besar.
        Kept += V * (It.State == ItemState::Fallen ? 0.2 : std::max(0.6, 1.0 - 0.1 * It.TimesFallen));
    }
    R.Furniture = Points(2000, Kept / Sum);

    const Grandma& N = Interior.GetGrandma();
    const double Avg = S.Time > 0.0 ? S.ComposureSum / S.Time / 100.0 : 1.0;
    R.Grandma = Points(2000, Avg - 0.08 * N.Falls - 0.15 * N.Faints);

    const double Stable = S.CarriedTime > 0.0 ? S.StabilitySum / S.CarriedTime : 0.0;
    R.Teamwork = Points(1000, Stable * 0.85 + 0.05 * S.CalloutsSynced);

    R.Total = R.Time + R.House + R.Furniture + R.Grandma + R.Teamwork;
    R.Stars = R.Total >= 9200 ? 5 : R.Total >= 8000 ? 4 : R.Total >= 6500 ? 3 : R.Total >= 4500 ? 2 : 1;
    R.bNextUnlocked = R.Stars >= 2;
    return R;
}

RaceCard ComputeRace(const MatchStats& S, double Integrity, const HouseInteriorSystem& Interior, const double (&Targets)[3])
{
    RaceCard R;
    R.Items = 5.0 * Interior.NumFallen();
    R.Grandma = 5.0 * Interior.GetGrandma().Falls + 10.0 * Interior.GetGrandma().Faints;
    R.House = 0.2 * (100.0 - Clamp(Integrity, 0.0, 100.0));
    R.Total = S.Time + R.Items + R.Grandma + R.House;
    R.Won = R.Total <= Targets[0] ? Medal::Gold : R.Total <= Targets[1] ? Medal::Silver : R.Total <= Targets[2] ? Medal::Bronze : Medal::None;
    return R;
}
} // namespace PRSim
