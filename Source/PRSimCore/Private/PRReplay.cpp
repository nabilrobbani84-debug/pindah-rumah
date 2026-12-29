#include "PRSim/PRReplay.h"
#include "PRSim/PRSession.h"

#include <algorithm>
#include <cmath>

namespace PRSim
{
namespace
{
// Isi rekaman setelah kepala: 0..127 = ulangi input yang sama (nilai + 1) langkah; 128 + bit = input berubah lalu satu langkah;
// 160 + jenis = permintaan sebelum langkah berikutnya; 255 = habis.
constexpr std::uint8_t kFormat = 1, kChange = 128, kRequest = 160, kEnd = 255;
constexpr int kMoveBit = 1, kLiftBit = 2, kTurnBit = 4, kKeysBit = 8;

std::int8_t Pack(double Value) { return static_cast<std::int8_t>(std::lround(Clamp(std::isfinite(Value) ? Value : 0.0, -1.0, 1.0) * 100.0)); }

void PackInput(const PlayerInput& In, std::int8_t (&Out)[5])
{
    Out[0] = Pack(In.Move.X);
    Out[1] = Pack(In.Move.Y);
    Out[2] = Pack(In.Lift);
    Out[3] = Pack(In.Turn);
    Out[4] = static_cast<std::int8_t>((In.bBrace ? 1 : 0) | (In.bInteract ? 2 : 0) | (In.bPush ? 4 : 0));
}

PlayerInput UnpackInput(const std::int8_t (&In)[5])
{
    PlayerInput Out;
    Out.Move = {In[0] / 100.0, In[1] / 100.0, 0.0};
    Out.Lift = In[2] / 100.0;
    Out.Turn = In[3] / 100.0;
    Out.bBrace = (In[4] & 1) != 0;
    Out.bInteract = (In[4] & 2) != 0;
    Out.bPush = (In[4] & 4) != 0;
    return Out;
}
} // namespace

ReplayTape::ReplayTape(const ReplayHead& Head)
{
    Data.reserve(65536);
    Data = {kFormat, static_cast<std::uint8_t>(Head.Level), static_cast<std::uint8_t>(Head.Team), static_cast<std::uint8_t>(Head.Tier), static_cast<std::uint8_t>(Head.bGuard)};
}

PlayerInput ReplayTape::Rounded(const PlayerInput& In)
{
    std::int8_t Packed[5];
    PackInput(In, Packed);
    return UnpackInput(Packed);
}

bool ReplayTape::HasRoom(size_t Count)
{
    bOverflow = bOverflow || Data.size() + Count + 1 > kMaxReplayBytes;
    return !bOverflow;
}

void ReplayTape::Flush()
{
    for (; Run > 0 && HasRoom(1); Run -= 128) { Data.push_back(static_cast<std::uint8_t>(std::min(Run, 128) - 1)); }
    Run = 0;
}

void ReplayTape::Request(const ReplayRequest& R)
{
    if (bClosed) { return; }
    Flush();
    if (!HasRoom(2)) { return; }
    Data.push_back(static_cast<std::uint8_t>(kRequest + static_cast<int>(R.Act)));
    if (R.Act == ReplayAct::Grab) { Data.push_back(static_cast<std::uint8_t>(R.Value)); }
}

void ReplayTape::Step(const PlayerInput& In)
{
    if (bClosed || bOverflow) { return; }
    if (++Ticks > kMaxReplayTicks) { bOverflow = true; return; }
    std::int8_t Next[5];
    PackInput(In, Next);
    const int Changed = (Next[0] != Now[0] || Next[1] != Now[1] ? kMoveBit : 0) | (Next[2] != Now[2] ? kLiftBit : 0) | (Next[3] != Now[3] ? kTurnBit : 0) | (Next[4] != Now[4] ? kKeysBit : 0);
    if (Changed == 0) { ++Run; return; }
    Flush();
    if (!HasRoom(6)) { return; }
    Data.push_back(static_cast<std::uint8_t>(kChange + Changed));
    if (Changed & kMoveBit) { Data.push_back(static_cast<std::uint8_t>(Next[0])); Data.push_back(static_cast<std::uint8_t>(Next[1])); }
    if (Changed & kLiftBit) { Data.push_back(static_cast<std::uint8_t>(Next[2])); }
    if (Changed & kTurnBit) { Data.push_back(static_cast<std::uint8_t>(Next[3])); }
    if (Changed & kKeysBit) { Data.push_back(static_cast<std::uint8_t>(Next[4])); }
    std::copy(std::begin(Next), std::end(Next), std::begin(Now));
}

const std::vector<std::uint8_t>& ReplayTape::Bytes()
{
    if (!bClosed)
    {
        Flush();
        Data.push_back(kEnd);
        bClosed = true;
    }
    return Data;
}

ReplayReader::ReplayReader(const std::uint8_t* Bytes, size_t Size) : At(Bytes), End(Bytes + Size)
{
    if (!Bytes || Size < 6 || Size > kMaxReplayBytes || Bytes[0] != kFormat) { return; }
    Head.Level = Bytes[1];
    Head.Team = Bytes[2];
    Head.Tier = Bytes[3];
    Head.bGuard = Bytes[4] == 1;
    At += 5;
    bValid = Head.Level < kLevelCount && Head.Team >= kMinPlayers && Head.Team <= kMaxPlayers && Head.Tier >= 1 && Head.Tier <= 3 && Bytes[4] <= 1;
}

bool ReplayReader::Next(std::vector<ReplayRequest>& Requests, PlayerInput& In)
{
    Requests.clear();
    if (!bValid) { return false; }
    while (Run == 0)
    {
        if (At >= End) { return Fail(); }
        const int Code = *At++;
        if (Code == kEnd) { return At == End ? false : Fail(); }
        if (Code < kChange) { Run = Code + 1; }
        else if (Code >= kRequest && Code < kRequest + static_cast<int>(ReplayAct::Count))
        {
            ReplayRequest R;
            R.Act = static_cast<ReplayAct>(Code - kRequest);
            if (R.Act == ReplayAct::Grab)
            {
                if (At >= End) { return Fail(); }
                R.Value = static_cast<std::int8_t>(*At++);
            }
            if (Requests.size() >= 16) { return Fail(); } // tidak ada orang yang menekan sebanyak itu dalam satu langkah
            Requests.push_back(R);
        }
        else if (Code > kChange && Code <= kChange + 15)
        {
            const int Bits = Code - kChange, Need = ((Bits & kMoveBit) ? 2 : 0) + ((Bits & kLiftBit) ? 1 : 0) + ((Bits & kTurnBit) ? 1 : 0) + ((Bits & kKeysBit) ? 1 : 0);
            if (End - At < Need) { return Fail(); }
            if (Bits & kMoveBit) { Now[0] = static_cast<std::int8_t>(*At++); Now[1] = static_cast<std::int8_t>(*At++); }
            if (Bits & kLiftBit) { Now[2] = static_cast<std::int8_t>(*At++); }
            if (Bits & kTurnBit) { Now[3] = static_cast<std::int8_t>(*At++); }
            if (Bits & kKeysBit) { Now[4] = static_cast<std::int8_t>(*At++); }
            for (int I = 0; I < 4; ++I) { if (Now[I] < -100 || Now[I] > 100) { return Fail(); } }
            if (Now[4] < 0 || Now[4] > 7) { return Fail(); }
            Run = 1;
        }
        else { return Fail(); }
    }
    --Run;
    if (++Ticks > kMaxReplayTicks) { return Fail(); }
    In = UnpackInput(Now);
    return true;
}
} // namespace PRSim
