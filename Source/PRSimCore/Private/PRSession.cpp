#include "PRSim/PRSession.h"

namespace PRSim
{
std::string Session::SanitizeName(const std::string& Raw)
{
    // Buang karakter kontrol, rapikan spasi tepi, dan potong di batas karakter UTF-8 (maksimum 24 byte).
    std::string Out;
    for (const char Ch : Raw)
    {
        const unsigned char U = static_cast<unsigned char>(Ch);
        if (U >= 0x20 && U != 0x7F) { Out += Ch; }
    }
    const size_t First = Out.find_first_not_of(' ');
    if (First == std::string::npos) { return {}; }
    Out = Out.substr(First, Out.find_last_not_of(' ') - First + 1);
    if (Out.size() > 24)
    {
        size_t Cut = 24;
        while (Cut > 0 && (static_cast<unsigned char>(Out[Cut]) & 0xC0) == 0x80) { --Cut; }
        Out.resize(Cut);
    }
    return Out;
}

int Session::NumConnected() const
{
    return static_cast<int>(std::count_if(Slots.begin(), Slots.end(), [](const SessionSlot& S) { return S.bUsed && S.bConnected; }));
}
int Session::NumUsed() const
{
    return static_cast<int>(std::count_if(Slots.begin(), Slots.end(), [](const SessionSlot& S) { return S.bUsed; }));
}

int Session::FreeCharacter() const
{
    for (int C = 0; C < kCharacterCount; ++C)
    {
        if (std::none_of(Slots.begin(), Slots.end(), [C](const SessionSlot& S) { return S.bUsed && S.Character == C; })) { return C; }
    }
    return -1;
}

void Session::PromoteHost()
{
    for (const SessionSlot& S : Slots) { if (S.bUsed && S.bHost && S.bConnected) { return; } }
    for (SessionSlot& S : Slots) { S.bHost = false; }
    for (SessionSlot& S : Slots) { if (S.bUsed && S.bConnected) { S.bHost = true; return; } }
}

JoinError Session::CanJoin(const std::string& Name, const std::string& Token) const
{
    if (Token.empty() || Token.size() > 128) { return JoinError::InvalidToken; }
    for (const SessionSlot& S : Slots)
    {
        // Token yang masih tersambung ditolak supaya koneksi kedua tidak bisa membajak slot aktif.
        if (S.bUsed && S.Token == Token) { return S.bConnected ? JoinError::InvalidToken : JoinError::None; }
    }
    if (Phase == SessionPhase::InMatch || Phase == SessionPhase::Countdown) { return JoinError::MatchRunning; }
    if (SanitizeName(Name).empty()) { return JoinError::InvalidName; }
    return NumUsed() < kMaxPlayers ? JoinError::None : JoinError::Full;
}

JoinResult Session::Join(const std::string& Name, const std::string& Token)
{
    const JoinError Error = CanJoin(Name, Token);
    if (Error != JoinError::None) { return {Error, -1, false}; }
    for (int I = 0; I < kMaxPlayers; ++I)
    {
        if (!Slots[I].bUsed || Slots[I].Token != Token) { continue; }
        Slots[I].bConnected = true;
        Slots[I].Offline = 0.0;
        PromoteHost();
        return {JoinError::None, I, true};
    }
    int Free = 0;
    while (Slots[Free].bUsed) { ++Free; }
    const int Character = FreeCharacter();
    Slots[Free] = SessionSlot();
    Slots[Free].bUsed = Slots[Free].bConnected = true;
    Slots[Free].Name = SanitizeName(Name);
    Slots[Free].Token = Token;
    Slots[Free].Character = Character;
    PromoteHost();
    return {JoinError::None, Free, false};
}

void Session::Disconnect(int Slot)
{
    if (!Valid(Slot)) { return; }
    if (Phase == SessionPhase::Lobby || Phase == SessionPhase::Results) { Leave(Slot); return; }
    Slots[Slot].bConnected = false;
    Slots[Slot].bReady = false;
    Slots[Slot].Offline = 0.0;
    if (Phase == SessionPhase::Countdown) { Phase = SessionPhase::Lobby; }
    PromoteHost();
}

void Session::Leave(int Slot)
{
    if (!Valid(Slot)) { return; }
    Slots[Slot] = SessionSlot();
    if (Phase == SessionPhase::Countdown) { Phase = SessionPhase::Lobby; }
    PromoteHost();
}

bool Session::SelectCharacter(int Slot, int Character)
{
    if (!Valid(Slot) || Phase != SessionPhase::Lobby || Slots[Slot].bReady || Character < 0 || Character >= kCharacterCount) { return false; }
    for (int I = 0; I < kMaxPlayers; ++I) { if (I != Slot && Slots[I].bUsed && Slots[I].Character == Character) { return false; } }
    Slots[Slot].Character = Character;
    return true;
}

bool Session::SetWantsGuard(int Slot, bool bWants)
{
    if (!Valid(Slot) || Phase != SessionPhase::Lobby) { return false; }
    Slots[Slot].bWantsGuard = bWants;
    return true;
}

bool Session::SetReady(int Slot, bool bReady)
{
    if (!Valid(Slot) || (Phase != SessionPhase::Lobby && Phase != SessionPhase::Countdown)) { return false; }
    Slots[Slot].bReady = bReady;
    if (!bReady && Phase == SessionPhase::Countdown) { Phase = SessionPhase::Lobby; }
    return true;
}

bool Session::CanStart() const
{
    if (Phase != SessionPhase::Lobby || NumConnected() < MinPlayersToStart) { return false; }
    return std::all_of(Slots.begin(), Slots.end(), [](const SessionSlot& S) { return !S.bUsed || !S.bConnected || S.bReady; });
}

bool Session::RequestStart(int Slot)
{
    if (!Valid(Slot) || !Slots[Slot].bHost || !CanStart()) { return false; }
    Phase = SessionPhase::Countdown;
    Countdown = kCountdown;
    return true;
}

void Session::AssignRoles()
{
    int Guard = -1;
    for (int I = 0; I < kMaxPlayers && Guard < 0; ++I) { if (Slots[I].bUsed && Slots[I].bWantsGuard) { Guard = I; } }
    // Orang hanya ditunjuk menjadi penjaga bila tidak ada bot yang bisa mengisinya.
    const bool bBotGuard = Guard < 0 && NumUsed() < TeamSize;
    for (int I = kMaxPlayers - 1; I >= 0 && Guard < 0 && !bBotGuard; --I) { if (Slots[I].bUsed) { Guard = I; } }
    for (int I = 0; I < kMaxPlayers; ++I) { Slots[I].Role = I == Guard ? PlayerRole::Guard : PlayerRole::Carrier; }
}

void Session::ReturnToLobby()
{
    Phase = SessionPhase::Lobby;
    for (SessionSlot& S : Slots)
    {
        if (S.bUsed && !S.bConnected) { S = SessionSlot(); }
        S.bReady = false;
    }
    PromoteHost();
}

bool Session::Step(double Dt)
{
    if (Phase == SessionPhase::Countdown)
    {
        Countdown -= Dt;
        if (Countdown <= 0.0) { AssignRoles(); Phase = SessionPhase::InMatch; return true; }
    }
    if (Phase == SessionPhase::InMatch)
    {
        for (int I = 0; I < kMaxPlayers; ++I)
        {
            if (!Slots[I].bUsed || Slots[I].bConnected) { continue; }
            Slots[I].Offline += Dt;
            if (Slots[I].Offline > kReconnectGrace) { Leave(I); }
        }
    }
    return false;
}
} // namespace PRSim
