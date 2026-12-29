// Playthrough headless untuk penyeimbangan:
// pr_playtest <seed per ukuran tim> <skill 0..1> [batas detik simulasi] [bot | teliti | ngebut] [level, bawaan 0] [mode: 0 cerita, 1 balap, 2 tantangan, 3 tanpa akhir] [aturan tantangan 1..8]
// Tanpa Akhir memakai seed sebagai kode jalur dan mencetak etape serta jaraknya; kolom level tidak dipakai.
// Gaya "jangkung" sama dengan teliti, tetapi rumah selalu diangkat setinggi mungkin.
// "teliti" dan "ngebut" menjadikan pemain 0 pemimpin tiruan yang diikuti bot; bawaannya semua bot.
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <future>
#include <string>

#include "../Standalone/LeaderProxy.h"

using namespace PRSim;

struct Result
{
    bool bDone = false;
    double Time = 0, Integrity = 0, Composure = 0, TiltMax = 0, TiltSum = 0, Us = 0, UsMax = 0;
    double Race = 0;
    int Legs = 0, Meters = 0;
    int Falls = 0, Recovered = 0, Slips = 0, Collapses = 0, Resets = 0, Score = 0, Stars = 0;
    long Ticks = 0;
    std::vector<int> Hist = std::vector<int>(300, 0);
};

static Result Play(int N, double Skill, int Seed, double Limit, std::string Style, LevelId Level, MatchMode Mode, Twist Rule)
{
    Result R;
    MatchConfig C;
    C.Seed = static_cast<std::uint64_t>(Seed);
    C.Level = Level;
    C.Mode = Mode;
    C.Rule = Rule;
    if (Mode == MatchMode::Challenge) { C.Difficulty = 0.6; }
    C.Route = Seed * 137;
    MatchSim M(C);
    std::vector<Bot> Bots;
    for (int I = 0; I < N; ++I) { M.AddPlayer(I, I == N - 1 ? PlayerRole::Guard : PlayerRole::Carrier); Bots.emplace_back(I, Skill, C.Seed); }
    const bool bLed = Style != "bot";
    LeaderProxy Lead;
    if (Style == "ngebut") { Lead.Pace = 1.0; Lead.bCareful = false; }
    Lead.bHigh = Style == "jangkung";
    for (; R.Ticks < 60 * Limit && M.GetPhase() != MatchPhase::Finished; ++R.Ticks)
    {
        if (bLed) { Lead.Drive(M, 0); }
        for (int I = bLed ? 1 : 0; I < N; ++I)
        {
            const BotCommand K = Bots[static_cast<size_t>(I)].Think(1.0 / 60, M, bLed ? 1u : 0u);
            M.SetInput(I, K.Input);
            if (K.Grab >= 0) { M.RequestGrab(I, K.Grab); }
            if (K.bRelease) { M.RequestRelease(I); }
            if (K.bCallout) { M.RequestCallout(I); }
        }
        const auto A = std::chrono::steady_clock::now();
        M.Step(1.0 / 60);
        const double Us = std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - A).count();
        R.Us += Us;
        R.UsMax = std::max(R.UsMax, Us);
        const double Tilt = RadToDeg(M.GetHouse().GetState().Rot.Tilt());
        R.TiltSum += Tilt;
        R.TiltMax = std::max(R.TiltMax, Tilt);
        ++R.Hist[static_cast<size_t>(std::min(299, static_cast<int>(Tilt * 10)))];
        for (const Cue& Q : M.GetCues())
        {
            R.Slips += Q.Type == CueType::PlayerSlipped;
            if (Q.Type == CueType::Interior)
            {
                R.Falls += Q.A == static_cast<int>(InteriorEventType::ItemFell);
                R.Recovered += Q.A == static_cast<int>(InteriorEventType::ItemRecovered);
            }
        }
    }
    R.bDone = M.GetPhase() == MatchPhase::Finished && (Mode == MatchMode::Endless || !M.HasFailed());
    R.Legs = M.GetStats().Legs;
    R.Meters = static_cast<int>(M.GetStats().Meters);
    R.Time = M.GetStats().Time;
    R.Integrity = M.GetHouse().GetState().Integrity;
    R.Composure = M.GetStats().ComposureSum / std::max(1.0, R.Time);
    R.Collapses = M.GetStats().Collapses;
    R.Resets = M.GetStats().CheckpointResets;
    R.Race = M.GetRace().Total;
    R.Score = M.GetScore().Total;
    R.Stars = M.GetScore().Stars;
    if (!R.bDone) { std::printf("  BELUM SELESAI: tim=%d seed=%d x=%.1f fase=%d\n", N, Seed, M.GetHouse().GetState().Pos.X, static_cast<int>(M.GetPhase())); }
    return R;
}

int main(int Argc, char** Argv)
{
    const int Seeds = Argc > 1 ? std::atoi(Argv[1]) : 10;
    const double Skill = Argc > 2 ? std::atof(Argv[2]) : 0.8;
    const double Limit = Argc > 3 ? std::atof(Argv[3]) : 900.0;
    const std::string Style = Argc > 4 ? Argv[4] : "bot";
    const LevelId Level = static_cast<LevelId>(Argc > 5 ? std::atoi(Argv[5]) : 0);
    const MatchMode Mode = static_cast<MatchMode>(Argc > 6 ? std::atoi(Argv[6]) : 0);
    const Twist Rule = static_cast<Twist>(Argc > 7 ? std::atoi(Argv[7]) : 0);
    std::printf("gaya %s, skill %.2f, %d seed/tim\n tim selesai waktu integ tilt_avg tilt_p95 tilt_max jatuh tegak nenek slip ambruk reset  skor bintang us/tick balap\n", Style.c_str(), Skill, Seeds);
    for (int N = 4; N <= 8; ++N)
    {
        std::vector<std::future<Result>> Jobs;
        for (int S = 1; S <= Seeds; ++S) { Jobs.push_back(std::async(std::launch::async, Play, N, Skill, S, Limit, Style, Level, Mode, Rule)); }
        Result T;
        int Done = 0;
        for (auto& J : Jobs)
        {
            const Result R = J.get();
            if (Mode == MatchMode::Endless) { std::printf(" %d/%dm", R.Legs, R.Meters); }
            Done += R.bDone;
            T.Time += R.Time; T.Race += R.Race; T.Integrity += R.Integrity; T.Composure += R.Composure; T.TiltSum += R.TiltSum; T.Us += R.Us; T.Ticks += R.Ticks;
            T.TiltMax = std::max(T.TiltMax, R.TiltMax);
            T.Falls += R.Falls; T.Recovered += R.Recovered; T.Slips += R.Slips; T.Collapses += R.Collapses; T.Resets += R.Resets; T.Score += R.Score; T.Stars += R.Stars;
            for (size_t I = 0; I < 300; ++I) { T.Hist[I] += R.Hist[I]; }
        }
        if (Mode == MatchMode::Endless) { std::printf("\n"); }
        long Acc = 0;
        double P95 = 0;
        for (size_t I = 0; I < 300 && P95 == 0; ++I) { Acc += T.Hist[I]; if (Acc >= T.Ticks * 0.95) { P95 = I / 10.0; } }
        const double D = Seeds;
        std::printf("%4d %3d/%-3d %5.0f %5.1f %8.2f %8.1f %8.1f %5.1f %5.1f %5.1f %4.1f %6.1f %5.1f %5.0f %7.2f %7.2f %5.0f\n", N, Done, Seeds, T.Time / D, T.Integrity / D,
            T.TiltSum / T.Ticks, P95, T.TiltMax, T.Falls / D, T.Recovered / D, T.Composure / D, T.Slips / D, T.Collapses / D, T.Resets / D, T.Score / D, T.Stars / D, T.Us / T.Ticks, T.Race / D);
    }
}
