// Musik asli: melodi pendek yang ditulis untuk gim ini, disusun aturan, dan dibunyikan dari rumus.
// Warna bunyinya terinspirasi kacapi, suling, gendang, gong, dan bilah bambu Bugis; bukan salinan lagu daerah, dan belum ditinjau pemusik setempat.
#pragma once

#include <vector>

#include "PRSim/PRMath.h"
#include "PRSim/PRRandom.h"

namespace PRSim
{
constexpr int kMusicRate = 24000;
constexpr int kThemeCount = 5; // satu lagu per dunia, menurut urutan LevelId

enum class Instrument : unsigned char { Kacapi, Suling, Gendang, Gong, Bambu, Count };

struct MusicNote
{
    double Time = 0.0;  // detik sejak awal lagu
    Instrument Voice = Instrument::Kacapi;
    int Pitch = 60;     // nomor nada MIDI; untuk gendang 0 rendah, 1 tengah, 2 tepak
    double Gain = 0.5;  // 0..1
    double Length = 0.0; // detik; hanya suling yang memakainya
};

struct MusicMood
{
    int Theme = 0;
    double Energy = 0.0;  // 0 tenang tanpa gendang, 1 penuh
    double Tension = 0.0; // 0 aman, 1 hampir roboh: lebih cepat, lebih rapat, melodi hilang
    double Mellow = 0.0;  // 1 saat malam atau hujan: lebih pelan dan lembut
    bool bBroken = false; // rumah roboh: melodi berhenti, tinggal irama orang bekerja
};

struct Snapshot;
// Suasana musik menurut keadaan rumah. Part = bagian jalan yang sudah ditempuh, 0..1; bHurry untuk mode yang memburu waktu.
PRSIMCORE_API MusicMood MoodOf(const Snapshot& S, double Part, bool bHurry);

// Satu bunyi, puncaknya selalu 0,85 dan ujungnya selalu hening. Length hanya berlaku untuk suling.
PRSIMCORE_API std::vector<float> RenderNote(Instrument Voice, int Pitch, double Length, std::uint64_t Seed = 1);
// Panjang suling dibulatkan ke salah satu dari ini supaya bunyinya bisa disimpan dan dipakai lagi.
PRSIMCORE_API double FluteLength(double Seconds);

struct ThemeDef;
PRSIMCORE_API const ThemeDef& GetTheme(int Theme);
PRSIMCORE_API int ThemePitch(int Theme, int Degree); // derajat 5 = satu oktaf di atas nada dasar
PRSIMCORE_API int GongPitch(int Theme);
PRSIMCORE_API bool InScale(int Theme, int Pitch);

class PRSIMCORE_API MusicComposer
{
public:
    explicit MusicComposer(std::uint64_t Seed = 1) : Rng(Seed) {}
    // Tambahkan nada-nada berikutnya sampai waktu Until, urut waktu. Suasana dibaca di setiap langkah.
    void Compose(double Until, const MusicMood& Mood, std::vector<MusicNote>& Out);
    double GetTime() const { return Time; }
    int GetLevel() const { return Level; } // 0 tanpa gendang, 1 ringan, 2 penuh, 3 mendesak

private:
    void Step(const MusicMood& Mood, std::vector<MusicNote>& Out);
    Random Rng;
    double Time = 0.0, Tempo = 0.0;
    int Pos = 0, Phrase = 0, Level = 0, Theme = -1, Since = 0;
    bool bWasBroken = false;
};

// Penutup lagu, mulai dari waktu 0: meriah saat sampai, turun perlahan saat gagal.
PRSIMCORE_API std::vector<MusicNote> MusicEnding(int Theme, bool bWon);
// Semua bunyi yang dipakai satu lagu, masing-masing sekali, supaya bisa disiapkan sebelum dibutuhkan.
PRSIMCORE_API std::vector<MusicNote> MusicPalette(int Theme);

// Pencampur sederhana untuk pemutar yang tidak punya penjadwal sendiri, dan untuk memeriksa hasilnya di luar gim.
class PRSIMCORE_API MusicMixer
{
public:
    explicit MusicMixer(std::uint64_t Seed = 1) : Composer(Seed) {}
    void Add(const MusicNote& Note);
    // Menambahkan musik ke Out pada laju kSampleRate.
    void Render(float* Out, int Count, const MusicMood& Mood, double Volume, bool bCompose = true);

private:
    struct Sample { Instrument Voice; int Pitch; double Length; std::vector<float> Data; };
    struct Playing { size_t Sample; double At; double Gain; };
    size_t Find(const MusicNote& Note);
    MusicComposer Composer;
    std::vector<Sample> Bank;
    std::vector<Playing> Voices;
    std::vector<MusicNote> Fresh;
    double Clock = 0.0;
};

// Kerasnya tiap alat terhadap yang lain dan letaknya kiri-kanan (-1..1).
struct VoiceMix { double Gain; double Pan; };
PRSIMCORE_API VoiceMix GetVoiceMix(Instrument Voice);
} // namespace PRSim
