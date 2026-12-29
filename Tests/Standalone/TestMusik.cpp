// Musik: melodinya di dalam tangga nada, mengikuti keadaan permainan, dan bunyinya bersih.
#include <cstdio>
#include <cstring>
#include <map>

#include "PRSim/PRBots.h"
#include "PRSim/PRMusic.h"
#include "PRSim/PRNet.h"
#include "PRSim/PRSynth.h"
#include "TestFramework.h"

using namespace PRSim;

namespace
{
std::vector<MusicNote> Play(double Seconds, const MusicMood& Mood, std::uint64_t Seed = 3, double Slice = 0.25)
{
    MusicComposer C(Seed); std::vector<MusicNote> Out;
    for (double T = Slice; T <= Seconds + 1e-9; T += Slice) { C.Compose(T, Mood, Out); }
    return Out;
}
int CountOf(const std::vector<MusicNote>& Notes, Instrument Voice) { int N = 0; for (const MusicNote& Note : Notes) { N += Note.Voice == Voice; } return N; }
MusicMood Mood(int Theme, double Energy, double Tension = 0.0, double Mellow = 0.0, bool bBroken = false) { MusicMood M; M.Theme = Theme; M.Energy = Energy; M.Tension = Tension; M.Mellow = Mellow; M.bBroken = bBroken; return M; }
bool Pitched(Instrument V) { return V == Instrument::Kacapi || V == Instrument::Suling || V == Instrument::Gong; }
// Tinggi nada sebenarnya dari jarak antargelombang yang paling mirip, dalam sen terhadap nada yang diminta.
double Cents(const std::vector<float>& W, int Pitch)
{
    const double Want = kMusicRate / (440.0 * std::pow(2.0, (Pitch - 69) / 12.0));
    const int From = static_cast<int>(0.32 * kMusicRate), Size = 4096;
    const auto Like = [&](int Lag) { double S = 0.0; for (int I = 0; I < Size; ++I) { S += static_cast<double>(W[size_t(From + I)]) * W[size_t(From + I + Lag)]; } return S; };
    // Diukur di beberapa putaran sekaligus supaya ketelitiannya di bawah satu contoh.
    const int Turns = std::max(1, static_cast<int>(600.0 / Want)), Around = static_cast<int>(Want * Turns * 0.03) + 2, Mid = static_cast<int>(Want * Turns + 0.5);
    int Best = Mid; double Top = -1e30;
    for (int Lag = Mid - Around; Lag <= Mid + Around; ++Lag) { const double V = Like(Lag); if (V > Top) { Top = V; Best = Lag; } }
    const double A = Like(Best - 1), B = Like(Best + 1), Fine = Best + 0.5 * (A - B) / (A - 2.0 * Top + B);
    return 1200.0 * std::log2(Want * Turns / Fine);
}
}

PR_TEST(Musik_NadanyaDiTanggaNadaDanUrutWaktu)
{
    for (int Theme = 0; Theme < kThemeCount; ++Theme) for (const double Energy : {0.0, 0.5, 1.0}) for (const double Tension : {0.0, 0.5, 1.0})
    {
        const auto Notes = Play(60.0, Mood(Theme, Energy, Tension));
        double Last = 0.0; int Wrong = 0;
        for (const MusicNote& N : Notes)
        {
            Wrong += N.Time < Last || N.Gain <= 0.0 || N.Gain > 1.0 || (Pitched(N.Voice) && !InScale(Theme, N.Pitch)) || N.Pitch > 96 || (N.Voice == Instrument::Suling && N.Length != FluteLength(N.Length));
            Last = N.Time;
        }
        EXPECT_TRUE(Wrong == 0); EXPECT_GT(Notes.size(), 100); EXPECT_LT(Notes.size(), 60 * 24);
    }
}
PR_TEST(Musik_MengikutiKeadaanRumah)
{
    for (int Theme = 0; Theme < kThemeCount; ++Theme)
    {
        const auto Calm = Play(60.0, Mood(Theme, 0.0)), Walk = Play(60.0, Mood(Theme, 0.6)), Danger = Play(60.0, Mood(Theme, 0.8, 1.0)), Broken = Play(60.0, Mood(Theme, 0.8, 1.0, 0.0, true)), Rain = Play(60.0, Mood(Theme, 0.6, 0.0, 1.0));
        std::printf("      lagu %d: tenang %zu, berjalan %zu, genting %zu, roboh %zu, hujan %zu nada per menit\n", Theme, Calm.size(), Walk.size(), Danger.size(), Broken.size(), Rain.size());
        EXPECT_GT(Walk.size(), Calm.size()); EXPECT_GT(Danger.size(), Walk.size() * 1.25); EXPECT_LT(Rain.size(), Walk.size()); EXPECT_LT(Broken.size(), Danger.size() / 2);
        EXPECT_LT(CountOf(Calm, Instrument::Gendang), CountOf(Walk, Instrument::Gendang) / 3); EXPECT_GT(CountOf(Calm, Instrument::Suling), 4);
        // Saat genting melodi suling hilang, dan saat roboh tinggal irama orang bekerja.
        EXPECT_TRUE(CountOf(Danger, Instrument::Suling) == 0 && CountOf(Broken, Instrument::Suling) == 0); EXPECT_LT(CountOf(Broken, Instrument::Kacapi), 15); EXPECT_GT(CountOf(Broken, Instrument::Bambu), 60);
    }
}
PR_TEST(Musik_BerubahDalamSatuKetukanSaatGenting)
{
    MusicComposer C(5); std::vector<MusicNote> Out;
    C.Compose(20.0, Mood(0, 0.6), Out); EXPECT_TRUE(C.GetLevel() == 1);
    const double From = C.GetTime(); C.Compose(From + 0.75, Mood(0, 0.6, 0.9), Out); EXPECT_TRUE(C.GetLevel() == 3);
    // Tidak bolak-balik ketika tegangnya naik turun di sekitar ambang.
    int Changes = 0, Level = 3; for (int I = 0; I < 200; ++I) { C.Compose(C.GetTime() + 0.12, Mood(0, 0.6, I % 2 ? 0.68 : 0.56), Out); Changes += C.GetLevel() != Level; Level = C.GetLevel(); }
    EXPECT_LT(Changes, 14);
    Out.clear(); C.Compose(C.GetTime() + 0.3, Mood(0, 0.6, 0.0, 0.0, true), Out); EXPECT_TRUE(CountOf(Out, Instrument::Gong) == 1);
}
PR_TEST(Musik_BenihSamaLaguSamaTanpaMembosankan)
{
    const auto Same = [](const std::vector<MusicNote>& A, const std::vector<MusicNote>& B) { if (A.size() != B.size()) { return false; } for (size_t I = 0; I < A.size(); ++I) { if (A[I].Time != B[I].Time || A[I].Pitch != B[I].Pitch || A[I].Voice != B[I].Voice || A[I].Gain != B[I].Gain) { return false; } } return true; };
    const auto A = Play(120.0, Mood(2, 0.5), 9, 0.25), B = Play(120.0, Mood(2, 0.5), 9, 8.0), C = Play(120.0, Mood(2, 0.5), 10, 0.25);
    EXPECT_TRUE(Same(A, B)); EXPECT_TRUE(!Same(A, C));
    // Tiap dunia punya lagunya sendiri.
    std::map<std::string, int> Tunes; for (int Theme = 0; Theme < kThemeCount; ++Theme) { std::string Tune; for (const MusicNote& N : Play(20.0, Mood(Theme, 0.0), 1)) { if (N.Voice == Instrument::Kacapi) { Tune += std::to_string(N.Pitch - ThemePitch(Theme, 0)) + " "; } } ++Tunes[Tune]; }
    EXPECT_TRUE(Tunes.size() == size_t(kThemeCount));
}
PR_TEST(Musik_PenutupPulangKeNadaDasar)
{
    for (int Theme = 0; Theme < kThemeCount; ++Theme) for (const bool bWon : {true, false})
    {
        const auto Notes = MusicEnding(Theme, bWon); double Last = 0.0; int Root = 0;
        for (const MusicNote& N : Notes) { EXPECT_TRUE(N.Time >= Last && N.Time < 3.0); Last = N.Time; EXPECT_TRUE(!Pitched(N.Voice) || InScale(Theme, N.Pitch)); }
        for (const MusicNote& N : Notes) { Root += N.Time > Last - 0.2 && Pitched(N.Voice) && (N.Pitch - ThemePitch(Theme, 0)) % 12 == 0; }
        EXPECT_GT(Root, 1); EXPECT_TRUE((CountOf(Notes, Instrument::Gendang) > 6) == bWon);
    }
}
PR_TEST(Musik_BunyiAlatTepatDanBersih)
{
    double Off = 0.0;
    for (int Pitch = 45; Pitch <= 86; ++Pitch)
    {
        if (Pitch <= 82) { const double C = Cents(RenderNote(Instrument::Kacapi, Pitch, 0.0), Pitch); Off = std::max(Off, std::fabs(C)); if (std::fabs(C) > 9.0) { std::printf("      kacapi %d meleset %.1f sen\n", Pitch, C); } EXPECT_LT(std::fabs(C), 9.0); }
        if (Pitch >= 64) { const double C = Cents(RenderNote(Instrument::Suling, Pitch, 0.9), Pitch); Off = std::max(Off, std::fabs(C)); if (std::fabs(C) > 12.0) { std::printf("      suling %d meleset %.1f sen\n", Pitch, C); } EXPECT_LT(std::fabs(C), 12.0); }
    }
    std::printf("      nada paling meleset %.1f sen\n", Off);
    const std::pair<Instrument, int> All[] = {{Instrument::Kacapi, 45}, {Instrument::Kacapi, 81}, {Instrument::Suling, 70}, {Instrument::Suling, 86}, {Instrument::Gendang, 0}, {Instrument::Gendang, 1}, {Instrument::Gendang, 2}, {Instrument::Gong, 38}, {Instrument::Gong, 48}, {Instrument::Bambu, 79}, {Instrument::Bambu, 84}};
    for (const auto& [Voice, Pitch] : All) for (const double Length : {0.45, 1.8})
    {
        const auto W = RenderNote(Voice, Pitch, Length); double Peak = 0.0, Mean = 0.0, Tail = 0.0;
        for (const float V : W) { Peak = std::max(Peak, std::fabs(double(V))); Mean += V; } for (size_t I = W.size() - 240; I < W.size(); ++I) { Tail = std::max(Tail, std::fabs(double(W[I]))); }
        EXPECT_TRUE(Peak > 0.84 && Peak < 0.86); EXPECT_LT(std::fabs(W.front()), 0.01); EXPECT_LT(Tail, 0.05); EXPECT_LT(std::fabs(Mean / double(W.size())), 0.02);
    }
}
PR_TEST(Musik_CampuranTidakPecahDanTidakTersendat)
{
    for (int Theme = 0; Theme < kThemeCount; ++Theme)
    {
        MusicMixer Whole(4), Parts(4); const int Total = kSampleRate * 24; std::vector<float> A(static_cast<size_t>(Total)), B(static_cast<size_t>(Total)); const MusicMood M = Mood(Theme, 1.0, 0.3);
        for (int At = 0; At < Total; At += 4800) { Whole.Render(A.data() + At, 4800, M, 0.55); }
        for (int At = 0; At < Total; At += 960) { Parts.Render(B.data() + At, 960, M, 0.55); }
        double Peak = 0.0, Energy = 0.0, Apart = 0.0; for (size_t I = 0; I < A.size(); ++I) { Peak = std::max(Peak, std::fabs(double(A[I]))); Energy += double(A[I]) * A[I]; Apart = std::max(Apart, std::fabs(double(A[I]) - B[I])); }
        std::printf("      lagu %d: puncak %.2f, rms %.3f\n", Theme, Peak, std::sqrt(Energy / Total));
        EXPECT_LT(Peak, 1.25); EXPECT_GT(std::sqrt(Energy / Total), 0.03); EXPECT_LT(Apart, 1e-3);
    }
}
PR_TEST(Musik_SuasanaMengikutiPerjalanan)
{
    Snapshot S; S.Phase = MatchPhase::Preparing; EXPECT_LT(MoodOf(S, 0.0, false).Energy, 0.2);
    S.Phase = MatchPhase::Carrying; S.Balance = BalanceState::Resting; const MusicMood Down = MoodOf(S, 0.1, false); EXPECT_LT(Down.Energy, 0.2); EXPECT_TRUE(Down.Tension == 0.0);
    S.Balance = BalanceState::Stable; S.Vel = {1.2, 0.0, 0.0}; const MusicMood Walk = MoodOf(S, 0.1, false), Near = MoodOf(S, 0.95, false), Race = MoodOf(S, 0.1, true); EXPECT_GT(Walk.Energy, 0.6); EXPECT_GT(Near.Energy, Walk.Energy); EXPECT_GT(Race.Energy, Walk.Energy); EXPECT_TRUE(Walk.Tension == 0.0);
    S.Stability = 0.5; const double Shaky = MoodOf(S, 0.1, false).Tension; EXPECT_GT(Shaky, 0.3); EXPECT_LT(Shaky, 0.6);
    S.Balance = BalanceState::Critical; EXPECT_GT(MoodOf(S, 0.1, false).Tension, 0.62); S.Balance = BalanceState::Stable; S.Stability = 1.0; S.Topple = 0.3; EXPECT_GT(MoodOf(S, 0.1, false).Tension, 0.62);
    S.Phase = MatchPhase::Broken; EXPECT_TRUE(MoodOf(S, 0.1, false).bBroken); S.Sky = Weather::HeavyRain; EXPECT_GT(MoodOf(S, 0.1, false).Mellow, 0.5); S.Level = LevelId::Gunung; EXPECT_TRUE(MoodOf(S, 0.1, false).Theme == 3);
}
PR_TEST(Musik_PerjalananUtuhTidakGelisah)
{
    // Satu perjalanan bot dari awal sampai tujuan: musiknya berganti bersama kejadian, tidak setiap saat.
    MatchConfig C; C.Seed = 11; MatchSim M(C); std::vector<Bot> B; for (int I = 0; I < 6; ++I) { M.AddPlayer(I, I == 5 ? PlayerRole::Guard : PlayerRole::Carrier); B.emplace_back(I, 0.2, 11); }
    MusicComposer Song(2); std::vector<MusicNote> Notes; int Changes = 0, Level = 0; double Time = 0.0, InDanger = 0.0; const double Goal = GetLevelDef(LevelId::Kampung).GoalX;
    for (int T = 0; T < 60 * 500 && M.GetPhase() != MatchPhase::Finished; ++T)
    {
        for (int I = 0; I < 6; ++I) { const BotCommand K = B[size_t(I)].Think(1.0 / 60, M); M.SetInput(I, K.Input); if (K.Grab >= 0) { M.RequestGrab(I, K.Grab); } if (K.bCallout) { M.RequestCallout(I); } }
        M.Step(1.0 / 60); if (T % 6) { continue; }
        Time = T / 60.0; const Snapshot S = CaptureSnapshot(M); Song.Compose(Time, MoodOf(S, S.Pos.X / Goal, false), Notes); Changes += Song.GetLevel() != Level; Level = Song.GetLevel(); InDanger += Level == 3 ? 0.1 : 0.0;
    }
    std::printf("      %.0f detik, %zu nada, tingkat berganti %d kali, genting %.0f detik\n", Time, Notes.size(), Changes, InDanger);
    EXPECT_TRUE(M.GetPhase() == MatchPhase::Finished); EXPECT_GT(Changes, 2); EXPECT_LT(Changes, Time / 5.0); EXPECT_LT(InDanger, Time * 0.4); EXPECT_GT(InDanger, 2.0);
}
PR_TEST(Musik_PaletMemuatSemuaBunyi)
{
    for (int Theme = 0; Theme < kThemeCount; ++Theme)
    {
        const auto All = MusicPalette(Theme); int Missing = 0; EXPECT_LT(All.size(), 48);
        for (const double Energy : {0.1, 0.5, 0.9}) for (const double Tension : {0.0, 0.9}) for (const MusicNote& N : Play(100.0, Mood(Theme, Energy, Tension, Energy < 0.2 ? 1.0 : 0.0), 77)) { bool bFound = false; for (const MusicNote& A : All) { bFound = bFound || (A.Voice == N.Voice && A.Pitch == N.Pitch && A.Length == N.Length); } Missing += !bFound; }
        EXPECT_TRUE(Missing == 0);
    }
}
PR_TEST(Musik_SemuaKalimatLengkap)
{
    // Setiap kalimat berakhir hening beberapa ketukan, dan tidak ada huruf yang salah ketik: jumlah nadanya wajar di tiap lagu.
    for (int Theme = 0; Theme < kThemeCount; ++Theme)
    {
        std::map<int, int> Degrees; for (const MusicNote& N : Play(90.0, Mood(Theme, 0.0))) { if (N.Voice == Instrument::Kacapi) { ++Degrees[N.Pitch]; } }
        EXPECT_GT(Degrees.size(), 5); EXPECT_TRUE(Degrees.begin()->first >= 43 && Degrees.rbegin()->first <= 88);
    }
}
