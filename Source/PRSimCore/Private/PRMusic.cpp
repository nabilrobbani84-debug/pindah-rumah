#include "PRSim/PRMusic.h"

#include <algorithm>

#include "PRSim/PRNet.h"
#include "PRSim/PRSynth.h"

namespace PRSim
{
// Satu huruf = satu ketukan enam belasan. Angka dan huruf a, b, c menyebut derajat tangga nada; titik berarti diam.
struct ThemeDef
{
    double Bpm;
    int Root;
    int Scale[5];
    const char* Lute[4];  // empat kalimat, masing-masing 32 langkah
    const char* Flute[2]; // dua kalimat panjang
    const char* Drum[2];  // gendang ringan dan penuh, 16 langkah: D rendah, u tengah, k tepak
    const char* Wood;     // bilah bambu, 16 langkah
};

namespace
{
constexpr ThemeDef kTunes[kThemeCount] = {
    // Kampung Halaman: riang, seperti berjalan pagi.
    {96.0, 62, {0, 2, 4, 7, 9},
     {"5.3.4.5.6.5.3...4.3.1.2.3.......", "5.3.4.5.7.6.5...6.5.3.4.5.......", "7..76.5.6..65.3.4.5.6.4.3.......", "5.3.4.5.6.5.3...1.2.3.1.0......."},
     {"7.......8...7...5.......3.......", "8.......7...5...6.......5......."},
     {"D...k...u.D.k...", "D..kD.k.u.DkD.k."}, "..x...x...x...x."},
    // Jalan Berlumpur: jenaka, ketukannya tersandung-sandung.
    {104.0, 55, {0, 2, 5, 7, 9},
     {"5..7..8.a..8..7.5..7..8.7.......", "5..7..8.a..c..b.a..8..7.8.......", "d.c.a...c.b.a...b.a.8...a.8.7...", "5..7..8.a..8..7.6..7..6.5......."},
     {"a.....8.7.......8.....7.5.......", "7.....8.a.......8.....6.5......."},
     {"D..u..k.D..u..k.", "D.kuD.k.D.kuDkku"}, "x..x..x...x..x.."},
    // Penyeberangan Sungai: mengalir terus, suling di depan.
    {84.0, 57, {0, 2, 4, 7, 9},
     {"0.2.3.5.7.5.3.2.0.2.3.5.3.......", "1.3.4.6.8.6.4.3.1.3.4.6.4.......", "5.7.8.7.5.3.5.7.6.5.3.2.3.......", "0.2.3.5.7.5.3.2.1.2.1.0.0......."},
     {"8.......a.......9...8...7.......", "6.......8...7...6.......5......."},
     {"D.......u.......", "D...k.u.D...k.uu"}, "....x.......x..."},
    // Kampung Gunung: khidmat, langkahnya berat.
    {78.0, 52, {0, 3, 5, 7, 10},
     {"5...8...9...8...7.8.7...5.......", "5...8...a...9...8.9.8...7.......", "a..ba...9..a9...8.9.8.7.8.......", "a...9...8...7...6.7.6...5......."},
     {"a.......9...8...5.......8.......", "8.......5...7...8...6...5......."},
     {"D.......D...k...", "D..D..k.D..D..kk"}, "........x......."},
    // Kampung Pesisir: cerah dan melompat seperti ombak kecil.
    {110.0, 60, {0, 2, 4, 7, 9},
     {"5..7..8.7..5..3.5..7..8.9.......", "9..8..7.8..7..5.7..5..3.5.......", "a.9.8.7.8...9.8.7.5.7...8.7.5...", "5..7..8.7..5..3.4..5..4.5......."},
     {"8.....9.8.......7.....5.7.......", "9.....8.7.......6.....7.5......."},
     {"D..k..D.k..D..k.", "DkkDkkDkkDkkDkDk"}, "x..x..x..x..x.x."},
};
constexpr const char* kUrgent = "DkukDkukDkukDDuk";
constexpr const char* kWork[2] = {"x..x..x.x..x..x.", "x..x..x.x.x.x.x."}; // memaku dan mengikat rumah yang roboh
constexpr const char* kOstinato = "0.0.1.0.2.1.0.0.";
constexpr double kFlutes[] = {0.45, 0.9, 1.8};

int Degree(char C) { return C >= '0' && C <= '9' ? C - '0' : C >= 'a' && C <= 'f' ? 10 + C - 'a' : -1; }
// Hanya beberapa nada sekaligus dan sudah hampir urut, jadi cukup disisipkan.
void SortByTime(std::vector<MusicNote>& Notes, size_t From)
{
    for (size_t I = From + 1; I < Notes.size(); ++I) { for (size_t K = I; K > From && Notes[K].Time < Notes[K - 1].Time; --K) { std::swap(Notes[K], Notes[K - 1]); } }
}
double Hertz(double Pitch) { return 440.0 * std::exp((Pitch - 69.0) * 0.057762265046662105); }
}

const ThemeDef& GetTheme(int Theme) { return kTunes[(Theme % kThemeCount + kThemeCount) % kThemeCount]; }
int ThemePitch(int Theme, int Degree)
{
    const ThemeDef& D = GetTheme(Theme);
    const int Octave = Degree >= 0 ? Degree / 5 : -((4 - Degree) / 5);
    return D.Root + 12 * Octave + D.Scale[Degree - 5 * Octave];
}
// Gong selalu berada di oktaf paling bawah yang masih terdengar di pengeras suara kecil.
int GongPitch(int Theme)
{
    int Pitch = ThemePitch(Theme, -5);
    while (Pitch > 48) { Pitch -= 12; }
    return Pitch;
}
bool InScale(int Theme, int Pitch)
{
    const ThemeDef& D = GetTheme(Theme);
    const int Step = ((Pitch - D.Root) % 12 + 12) % 12;
    return std::find(std::begin(D.Scale), std::end(D.Scale), Step) != std::end(D.Scale);
}
VoiceMix GetVoiceMix(Instrument Voice)
{
    static constexpr VoiceMix kMix[] = {{0.62, -0.22}, {0.34, 0.28}, {0.55, 0.1}, {0.6, 0.0}, {0.2, -0.45}};
    return kMix[static_cast<int>(Voice) % static_cast<int>(Instrument::Count)];
}
double FluteLength(double Seconds)
{
    for (const double L : kFlutes) { if (Seconds <= L * 1.25) { return L; } }
    return kFlutes[2];
}

std::vector<float> RenderNote(Instrument Voice, int Pitch, double Length, std::uint64_t Seed)
{
    static constexpr double kDt = 1.0 / kMusicRate;
    Random R(Seed * 6271 + static_cast<std::uint64_t>(Pitch) * 131 + static_cast<std::uint64_t>(Voice));
    const double Hz = Hertz(Pitch);
    const double Dur = Voice == Instrument::Kacapi ? 1.5 : Voice == Instrument::Suling ? Length + 0.16 : Voice == Instrument::Gong ? 4.2 : Voice == Instrument::Gendang ? (Pitch == 0 ? 0.6 : 0.34) : 0.13;
    std::vector<double> W(static_cast<size_t>(Dur * kMusicRate));
    const auto Osc = [](double F, double T) { return std::sin(2.0 * kPi * F * T); };
    switch (Voice)
    {
    case Instrument::Kacapi:
    {
        // Dawai: getaran berputar di jalur tunda. Peredamnya menunda setengah langkah, sisanya digenapkan tapis serbalolos supaya nadanya tepat.
        const double Period = kMusicRate / Hz, Damp = 0.36;
        const int L = static_cast<int>(Period - Damp - 0.2);
        const double Rest = Period - Damp - L, C = (1.0 - Rest) / (1.0 + Rest);
        const double Keep = std::pow(10.0, -3.0 * Period / (kMusicRate * Lerp(1.9, 1.05, Clamp((Pitch - 50.0) / 36.0, 0.0, 1.0))));
        std::vector<double> Line(static_cast<size_t>(L));
        const int Pick = std::max(1, static_cast<int>(L * 0.17));
        double Low = 0.0;
        for (int I = 0; I < L; ++I)
        {
            // Dipetik dekat jembatan: bentuk segitiga ditambah gesekan kuku.
            const double Shape = I < Pick ? static_cast<double>(I) / Pick : 1.0 - static_cast<double>(I - Pick) / (L - Pick);
            Low += (R.Range(-1.0, 1.0) - Low) * 0.6;
            Line[static_cast<size_t>(I)] = (Shape - 0.5) * 1.1 + Low * 0.55;
        }
        double Last = 0.0, InA = 0.0, OutA = 0.0, B1 = 0.0, V1 = 0.0, B2 = 0.0, V2 = 0.0;
        int At = 0;
        for (size_t N = 0; N < W.size(); ++N)
        {
            const double X = Line[static_cast<size_t>(At)];
            const double Soft = (1.0 - Damp) * X + Damp * Last; Last = X;
            const double Y = C * Soft + InA - C * OutA; InA = Soft; OutA = Y;
            Line[static_cast<size_t>(At)] = Y * Keep;
            At = (At + 1) % L;
            // Badan kayu yang kecil: dua gema rendah.
            const auto Body = [&](double F, double Q, double& P, double& V) { const double K = 2.0 * std::sin(kPi * F * kDt); V += K * (X - P - Q * V); P += K * V; return V; };
            W[N] = X + 0.35 * Body(235.0, 0.25, B1, V1) + 0.25 * Body(520.0, 0.3, B2, V2);
        }
        break;
    }
    case Instrument::Suling:
    {
        double Phase = 0.0, Air = 0.0, Air2 = 0.0;
        const double Edge = std::min(0.07, Length * 0.2);
        for (size_t N = 0; N < W.size(); ++N)
        {
            const double T = N * kDt, Tremble = SmoothStep(0.28, 0.8, T);
            Phase += kDt * Hz * (1.0 - 0.018 * std::exp(-T * 26.0) + 0.0055 * Tremble * Osc(5.3, T));
            const double A = 2.0 * kPi * Phase, Noise = R.Range(-1.0, 1.0);
            Air += (Noise - Air) * 0.35; Air2 += (Air - Air2) * 0.12;
            const double Env = SmoothStep(0.0, Edge, T) * (1.0 - SmoothStep(Length - 0.05, Length + 0.13, T)) * (0.86 + 0.14 * std::exp(-T * 5.0) + 0.06 * Tremble * Osc(5.3, T + 0.05));
            const double S1 = std::sin(A), C2 = 2.0 * std::cos(A), S2 = C2 * S1, S3 = C2 * S2 - S1, S4 = C2 * S3 - S2;
            W[N] = (S1 + 0.24 * S2 + 0.10 * S3 + 0.03 * S4 + (Air - Air2) * (0.16 + 0.5 * std::exp(-T * 30.0))) * Env;
        }
        break;
    }
    case Instrument::Gendang:
    {
        double Phase = 0.0, Skin = 0.0;
        const double Base = Pitch == 0 ? 84.0 : Pitch == 1 ? 168.0 : 300.0, Fade = Pitch == 0 ? 8.5 : Pitch == 1 ? 14.0 : 30.0, Slap = Pitch == 2 ? 0.9 : 0.22;
        for (size_t N = 0; N < W.size(); ++N)
        {
            const double T = N * kDt, Noise = R.Range(-1.0, 1.0);
            Phase += kDt * Base * (1.0 + 0.55 * std::exp(-T * 32.0));
            const double A = 2.0 * kPi * Phase;
            Skin += (Noise - Skin) * (Pitch == 2 ? 0.55 : 0.2);
            W[N] = std::sin(A) * std::exp(-Fade * T) + 0.42 * std::sin(1.59 * A) * std::exp(-Fade * 1.9 * T) + 0.22 * std::sin(2.3 * A) * std::exp(-Fade * 2.6 * T) + Skin * Slap * std::exp(-(Pitch == 2 ? 70.0 : 110.0) * T);
        }
        break;
    }
    case Instrument::Gong:
    {
        // Nada dasar yang berdenyut pelan dan nada-nada atas yang tidak harmonis. Tiap nada berupa titik yang berputar sambil mengecil: tanpa sinus per contoh.
        static constexpr double kParts[][3] = {{1.0, 1.0, 1.0}, {1.009, 0.55, 1.0}, {2.0, 0.42, 1.7}, {2.74, 0.3, 2.6}, {4.07, 0.2, 4.2}, {5.43, 0.12, 7.0}}; // kali nada dasar, keras, pudar
        for (const double (&Part)[3] : kParts)
        {
            const double Turn = 2.0 * kPi * Hz * Part[0] * kDt, Fade = std::exp(-Part[2] * kDt), C = std::cos(Turn) * Fade, D = std::sin(Turn) * Fade;
            double X = Part[1], Y = 0.0;
            for (double& Value : W) { Value += Y; const double Next = X * C - Y * D; Y = X * D + Y * C; X = Next; }
        }
        break;
    }
    default:
        for (size_t N = 0; N < W.size(); ++N)
        {
            const double T = N * kDt;
            W[N] = Osc(Hz, T) * std::exp(-52.0 * T) + 0.5 * Osc(Hz * 2.71, T) * std::exp(-90.0 * T) + R.Range(-1.0, 1.0) * 0.4 * std::exp(-420.0 * T);
        }
        break;
    }
    double Peak = 1e-9;
    for (size_t N = 0; N < W.size(); ++N)
    {
        const double T = N * kDt;
        W[N] *= SmoothStep(0.0, 0.0012, T) * (1.0 - SmoothStep(Dur * 0.82, Dur * 0.995, T));
        Peak = std::max(Peak, std::fabs(W[N]));
    }
    std::vector<float> Out(W.size());
    for (size_t N = 0; N < W.size(); ++N) { Out[N] = static_cast<float>(W[N] * 0.85 / Peak); }
    return Out;
}

void MusicComposer::Compose(double Until, const MusicMood& Mood, std::vector<MusicNote>& Out)
{
    while (Time < Until) { Step(Mood, Out); }
}

void MusicComposer::Step(const MusicMood& Mood, std::vector<MusicNote>& Out)
{
    if (Mood.Theme != Theme) { Theme = Mood.Theme; Pos = 0; Phrase = 0; Tempo = 0.0; Since = 0; }
    if (Mood.bBroken != bWasBroken) { bWasBroken = Mood.bBroken; Pos = 0; Phrase = 0; Since = 0; if (bWasBroken) { Out.push_back({Time, Instrument::Gong, GongPitch(Theme), 1.0, 0.0}); } }
    const ThemeDef& D = GetTheme(Theme);
    const double Energy = Clamp(Mood.Energy, 0.0, 1.0), Tension = Mood.bBroken ? 0.0 : Clamp(Mood.Tension, 0.0, 1.0), Mellow = Clamp(Mood.Mellow, 0.0, 1.0);

    // Tingkat berganti di awal birama. Hanya keadaan mendesak yang boleh menyela di ketukan mana pun, dan ia bertahan sedikitnya dua birama.
    const int Wanted = Tension > 0.62 ? 3 : Energy < 0.2 ? 0 : Energy + Tension > 0.85 ? 2 : 1;
    if (Pos % 4 == 0 && Wanted != Level && (Pos % 16 == 0 || Wanted == 3) && !(Level == 3 && Since < 32)) { Level = Wanted; Since = 0; }
    ++Since;

    const double Goal = D.Bpm * (1.0 + 0.24 * Tension) * (1.0 - 0.08 * Mellow) * (Mood.bBroken ? 0.94 : 1.0);
    Tempo = Tempo <= 0.0 ? Goal : Tempo + (Goal - Tempo) * 0.08;
    const double Beat = 60.0 / Tempo, Tick = Beat / 4.0;
    const int Bar = Pos % 16, Cycle = Phrase % 10; // delapan kalimat, lalu dua kalimat bernapas
    const auto Human = [&] { return Rng.Range(0.0, 0.008); };
    const auto Add = [&](Instrument V, int P, double G, double Late = 0.0, double Long = 0.0) { Out.push_back({Time + Late + Human(), V, P, Clamp(G * Rng.Range(0.88, 1.0), 0.02, 1.0), Long}); };
    const size_t First = Out.size();

    if (Mood.bBroken)
    {
        // Orang-orang membangun lagi: bambu dan gendang pelan, dawai hanya sesekali.
        if (kWork[Phrase % 2][Bar] == 'x') { Add(Instrument::Bambu, 80 + (Bar % 8 == 0 ? 0 : 4), 0.9); }
        if (Bar == 0) { Add(Instrument::Gendang, 0, 0.6); }
        if (Bar == 8) { Add(Instrument::Gendang, 1, 0.4); }
        if (Pos % 32 == 24) { Add(Instrument::Kacapi, ThemePitch(Theme, Phrase % 2 ? 0 : 1), 0.5); }
    }
    else
    {
        const bool bRest = Cycle >= 8, bUrgent = Level == 3;
        const int Verse = Cycle % 4;
        if (bUrgent)
        {
            // Hampir roboh: melodi hilang, tinggal dawai rendah yang berulang.
            const int Low = Degree(kOstinato[Bar]);
            if (Low >= 0) { Add(Instrument::Kacapi, ThemePitch(Theme, Low), 0.75); }
        }
        else
        {
            const int Note = bRest ? -1 : Degree(D.Lute[Verse][Pos % 32]);
            if (Note >= 0)
            {
                const double G = (Pos % 4 == 0 ? 0.95 : 0.8) * (1.0 - 0.25 * Mellow);
                // Hiasan: nada tetangga yang disentuh sekilas sebelum nada utamanya.
                if (Pos % 8 == 0 && Rng.Unit() < 0.18 + 0.2 * Energy) { Add(Instrument::Kacapi, ThemePitch(Theme, Note + 1), G * 0.5); Add(Instrument::Kacapi, ThemePitch(Theme, Note), G, 0.055); }
                else { Add(Instrument::Kacapi, ThemePitch(Theme, Note), G); }
            }
            // Dawai rendah menjawab di sela-sela melodi.
            else if (Pos % 4 == 2 || (bRest && Pos % 4 == 0)) { Add(Instrument::Kacapi, ThemePitch(Theme, Pos % 16 < 8 ? 0 : -2), 0.34 + 0.1 * Energy); }
            const bool bFlute = Cycle >= 4 && !bRest ? true : Mellow > 0.5 && Cycle >= 2 && !bRest;
            const int Air = bFlute && Tension < 0.45 ? Degree(D.Flute[Phrase % 2][Pos % 32]) : -1;
            if (Air >= 0)
            {
                int Long = 1;
                while (Pos % 32 + Long < 32 && D.Flute[Phrase % 2][Pos % 32 + Long] == '.') { ++Long; }
                Add(Instrument::Suling, ThemePitch(Theme, Air), 0.85, 0.0, FluteLength(Long * Tick * 0.92));
            }
        }
        const char Hit = Level == 0 ? (Bar == 0 && Phrase % 2 == 1 ? 'D' : '.') : bUrgent ? kUrgent[Bar] : D.Drum[Level == 2 ? 1 : 0][Bar];
        if (Hit != '.') { Add(Instrument::Gendang, Hit == 'D' ? 0 : Hit == 'u' ? 1 : 2, (Bar % 4 == 0 ? 0.9 : 0.62) * (Level == 0 ? 0.45 : Level == 1 ? 0.7 : 1.0) * (1.0 - 0.3 * Mellow)); }
        // Isian menjelang kalimat baru.
        if ((Level == 1 || Level == 2) && Pos % 32 >= 29 && Verse == 3) { Add(Instrument::Gendang, Pos % 2 ? 2 : 1, 0.5); }
        if (Level >= 1 && D.Wood[Bar] == 'x' && Mellow < 0.7) { Add(Instrument::Bambu, Bar % 8 < 4 ? 84 : 79, 0.75); }
        if (bUrgent ? Bar == 0 : Pos % 32 == 0 && Phrase % 2 == 0) { Add(Instrument::Gong, GongPitch(Theme), bUrgent ? 0.8 : 0.6 + 0.25 * Energy); }
    }
    SortByTime(Out, First);
    Time += Tick;
    if (++Pos >= 32) { Pos = 0; ++Phrase; }
}

MusicMood MoodOf(const Snapshot& S, double Part, bool bHurry)
{
    MusicMood M;
    M.Theme = static_cast<int>(S.Level);
    M.bBroken = S.Phase == MatchPhase::Broken;
    M.Mellow = GetWeatherDef(S.Sky).Rain > 0.0 || S.Sky == Weather::Fog ? 0.6 : 0.0;
    if (S.Phase != MatchPhase::Carrying) { M.Energy = S.Phase == MatchPhase::Rest ? 0.25 : 0.1; return M; }
    // Rumah yang bergerak membuat gendang masuk; makin dekat tujuan makin penuh.
    const double Moving = S.Balance == BalanceState::Resting ? 0.0 : 0.35 + 0.35 * Clamp(S.Vel.Length2D() / 1.2, 0.0, 1.0);
    M.Energy = Clamp(0.18 + Moving + 0.2 * SmoothStep(0.72, 0.95, Part) + (bHurry ? 0.15 : 0.0) + (S.bBoost ? 0.25 : 0.0), 0.0, 1.0);
    const double Shaky = S.Balance == BalanceState::Resting ? 0.0 : (1.0 - S.Stability) * 0.8;
    const double Alarm = (S.Balance == BalanceState::Critical ? 0.45 : 0.0) + (S.Event != EventType::None ? 0.2 : 0.0) + (S.Fire > 0.0 ? 0.3 : 0.0) + (S.Integrity < 25.0 ? 0.15 : 0.0);
    M.Tension = Clamp(std::max(Shaky + Alarm, S.Topple > 0.0 ? 0.5 + S.Topple : 0.0), 0.0, 1.0);
    return M;
}

std::vector<MusicNote> MusicPalette(int Theme)
{
    std::vector<MusicNote> All, Out;
    for (int I = 0; I < 6; ++I)
    {
        MusicMood M;
        M.Theme = Theme; M.Energy = I * 0.25; M.Tension = I == 5 ? 1.0 : 0.0; M.Mellow = I == 1 ? 1.0 : 0.0; M.bBroken = I == 4;
        MusicComposer C(static_cast<std::uint64_t>(I) + 1);
        C.Compose(90.0, M, All);
    }
    for (const bool bWon : {true, false}) { const std::vector<MusicNote> End = MusicEnding(Theme, bWon); All.insert(All.end(), End.begin(), End.end()); }
    for (const MusicNote& N : All)
    {
        if (std::none_of(Out.begin(), Out.end(), [&](const MusicNote& O) { return O.Voice == N.Voice && O.Pitch == N.Pitch && O.Length == N.Length; })) { Out.push_back(N); }
    }
    return Out;
}

std::vector<MusicNote> MusicEnding(int Theme, bool bWon)
{
    std::vector<MusicNote> Out;
    const auto Lute = [&](double T, int Degree, double G) { Out.push_back({T, Instrument::Kacapi, ThemePitch(Theme, Degree), G, 0.0}); };
    if (bWon)
    {
        for (int I = 0; I < 6; ++I) { Lute(0.11 * I, 3 + I, 0.7 + 0.04 * I); Out.push_back({0.11 * I, Instrument::Gendang, I % 2 ? 2 : 1, 0.5 + 0.08 * I, 0.0}); }
        Out.push_back({0.68, Instrument::Gong, GongPitch(Theme), 1.0, 0.0});
        Out.push_back({0.68, Instrument::Gendang, 0, 1.0, 0.0});
        for (const int Degree : {0, 3, 5, 10}) { Lute(0.68 + 0.018 * Degree, Degree, 0.85); }
        Out.push_back({0.72, Instrument::Suling, ThemePitch(Theme, 8), 0.95, kFlutes[1]});
        Out.push_back({1.55, Instrument::Suling, ThemePitch(Theme, 9), 0.95, kFlutes[0]});
        Out.push_back({1.95, Instrument::Suling, ThemePitch(Theme, 10), 1.0, kFlutes[2]});
        for (int I = 0; I < 4; ++I) { Out.push_back({1.35 + 0.15 * I, Instrument::Gendang, I == 3 ? 0 : 2, 0.7, 0.0}); }
        for (const int Degree : {0, 3, 5, 7}) { Lute(1.95 + 0.02 * Degree, Degree, 0.9); }
        Out.push_back({1.95, Instrument::Gong, GongPitch(Theme), 0.8, 0.0});
    }
    else
    {
        Out.push_back({0.0, Instrument::Gendang, 0, 0.8, 0.0});
        const int Down[] = {5, 4, 3, 1};
        for (int I = 0; I < 4; ++I) { Out.push_back({0.1 + 0.55 * I, Instrument::Suling, ThemePitch(Theme, Down[I] + 5), 0.85, kFlutes[0]}); Lute(0.1 + 0.55 * I, Down[I], 0.6); }
        Out.push_back({2.35, Instrument::Suling, ThemePitch(Theme, 5), 0.8, kFlutes[2]});
        Lute(2.35, 0, 0.7);
        Out.push_back({2.35, Instrument::Gong, GongPitch(Theme), 0.9, 0.0});
    }
    SortByTime(Out, 0);
    return Out;
}

size_t MusicMixer::Find(const MusicNote& Note)
{
    for (size_t I = 0; I < Bank.size(); ++I) { if (Bank[I].Voice == Note.Voice && Bank[I].Pitch == Note.Pitch && Bank[I].Length == Note.Length) { return I; } }
    Bank.push_back({Note.Voice, Note.Pitch, Note.Length, RenderNote(Note.Voice, Note.Pitch, Note.Length)});
    return Bank.size() - 1;
}
void MusicMixer::Add(const MusicNote& Note)
{
    Voices.push_back({Find(Note), (Clock - Note.Time) * kMusicRate, Note.Gain * GetVoiceMix(Note.Voice).Gain});
}
void MusicMixer::Render(float* Out, int Count, const MusicMood& Mood, double Volume, bool bCompose)
{
    if (bCompose)
    {
        Fresh.clear();
        Composer.Compose(Clock + static_cast<double>(Count) / kSampleRate, Mood, Fresh);
        for (const MusicNote& Note : Fresh) { Add(Note); }
    }
    static constexpr double kStep = static_cast<double>(kMusicRate) / kSampleRate;
    for (Playing& V : Voices)
    {
        const std::vector<float>& Data = Bank[V.Sample].Data;
        for (int N = 0; N < Count; ++N, V.At += kStep)
        {
            if (V.At < 0.0) { continue; }
            const size_t I = static_cast<size_t>(V.At);
            if (I + 1 >= Data.size()) { break; }
            const double F = V.At - static_cast<double>(I);
            Out[N] += static_cast<float>((Data[I] * (1.0 - F) + Data[I + 1] * F) * V.Gain * Volume);
        }
    }
    Voices.erase(std::remove_if(Voices.begin(), Voices.end(), [&](const Playing& V) { return V.At + 1.0 >= static_cast<double>(Bank[V.Sample].Data.size()); }), Voices.end());
    Clock += static_cast<double>(Count) / kSampleRate;
}
} // namespace PRSim
