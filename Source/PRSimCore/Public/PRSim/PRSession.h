// Lobby dan keanggotaan sesi: registrasi, pilihan karakter, peran, siap, terputus, dan sambung ulang.
// Tidak tahu apa-apa soal transport; GameMode Unreal dan tes memakai kelas yang sama.
#pragma once

#include <array>
#include <string>

#include "PRSim/PRMatch.h"

namespace PRSim
{
constexpr int kMinPlayers = 4;
constexpr int kCharacterCount = 12, kStarterCharacters = 8; // sisanya terbuka lewat tingkat (PRProgress.h)

enum class SessionPhase : unsigned char { Lobby, Countdown, InMatch, Results };
enum class JoinError : unsigned char { None, Full, InvalidName, InvalidToken, MatchRunning };

struct SessionSlot
{
    bool bUsed = false;
    bool bConnected = false;
    bool bReady = false;
    bool bHost = false;
    int Character = -1;
    bool bWantsGuard = false;
    PlayerRole Role = PlayerRole::Carrier;
    double Offline = 0.0;
    std::string Name;
    std::string Token; // rahasia milik klien; jangan pernah direplikasi ke pemain lain
};

struct JoinResult
{
    JoinError Error = JoinError::None;
    int Slot = -1;
    bool bReconnected = false;
};

class PRSIMCORE_API Session
{
public:
    static constexpr double kReconnectGrace = 120.0;
    static constexpr double kCountdown = 5.0;

    // Pemeriksaan tanpa mengubah keadaan, untuk PreLogin.
    JoinError CanJoin(const std::string& Name, const std::string& Token) const;
    JoinResult Join(const std::string& Name, const std::string& Token);
    void Disconnect(int Slot);
    void Leave(int Slot);
    bool SelectCharacter(int Slot, int Character);
    bool SetWantsGuard(int Slot, bool bWants);
    bool SetReady(int Slot, bool bReady);
    bool RequestStart(int Slot); // hanya host
    void ReturnToLobby();
    void FinishMatch() { if (Phase == SessionPhase::InMatch) { Phase = SessionPhase::Results; } }

    // Mengembalikan true tepat saat hitung mundur selesai; peran sudah ditetapkan.
    bool Step(double Dt);

    bool CanStart() const;
    int NumConnected() const;
    int NumUsed() const;
    SessionPhase GetPhase() const { return Phase; }
    double GetCountdown() const { return Countdown; }
    const std::array<SessionSlot, kMaxPlayers>& GetSlots() const { return Slots; }

    static std::string SanitizeName(const std::string& Raw);
    int MinPlayersToStart = kMinPlayers;
    int TeamSize = 0; // besar tim setelah diisi bot; 0 = tanpa bot

private:
    bool Valid(int Slot) const { return Slot >= 0 && Slot < kMaxPlayers && Slots[Slot].bUsed; }
    int FreeCharacter() const;
    void AssignRoles();
    void PromoteHost();

    std::array<SessionSlot, kMaxPlayers> Slots;
    SessionPhase Phase = SessionPhase::Lobby;
    double Countdown = 0.0;
};
} // namespace PRSim
