// Tim lengkap untuk uji: seluruhnya bot, atau dipimpin satu orang yang diikuti bot.
#pragma once

#include "LeaderProxy.h"
#include "TestFramework.h"

using namespace PRSim;

struct Playthrough
{
    MatchSim Sim; std::vector<Bot> Bots; double MaxTilt = 0; int Slips = 0;
    Playthrough(int Players, std::uint64_t Seed, double Skill, double StartX = 6.0, bool bEvents = true, LevelId Level = LevelId::Kampung) : Sim(Make(Seed, StartX, bEvents, Level))
    {
        for (int I = 0; I < Players; ++I) { Sim.AddPlayer(I, I == Players - 1 ? PlayerRole::Guard : PlayerRole::Carrier); Bots.emplace_back(I, Skill, Seed); }
    }
    Playthrough(int Players, const MatchConfig& Config, double Skill = 0.8, std::uint64_t BotSeed = 7) : Sim(Config)
    {
        for (int I = 0; I < Players; ++I) { Sim.AddPlayer(I, I == Players - 1 ? PlayerRole::Guard : PlayerRole::Carrier); Bots.emplace_back(I, Skill, BotSeed); }
    }
    static MatchConfig Make(std::uint64_t Seed, double StartX, bool bEvents, LevelId Level = LevelId::Kampung) { MatchConfig C; C.Seed = Seed; C.Level = Level; C.StartX = StartX; C.bEvents = bEvents; return C; }
    void Tick()
    {
        for (size_t I = 0; I < Bots.size(); ++I)
        {
            const BotCommand C = Bots[I].Think(1.0 / 60, Sim); const int Id = static_cast<int>(I);
            Sim.SetInput(Id, C.Input); if (C.Grab >= 0) { Sim.RequestGrab(Id, C.Grab); } if (C.bRelease) { Sim.RequestRelease(Id); } if (C.bCallout) { Sim.RequestCallout(Id); }
        }
        Sim.Step(1.0 / 60); MaxTilt = std::max(MaxTilt, RadToDeg(Sim.GetHouse().GetState().Rot.Tilt()));
        for (const Cue& C : Sim.GetCues()) { Slips += C.Type == CueType::PlayerSlipped; }
    }
    bool Finish(double Limit) { for (double T = 0; T < Limit && Sim.GetPhase() != MatchPhase::Finished; T += 1.0 / 60) { Tick(); } return Sim.GetPhase() == MatchPhase::Finished; }
};

// Pemain 0 adalah orang sungguhan pengangkat, penjaga dan pengangkat lain bot.
struct LedTeam
{
    MatchSim Sim; std::vector<Bot> Bots;
    LedTeam(int Players, std::uint64_t Seed, double StartX = 6.0, bool bEvents = true, LevelId Level = LevelId::Kampung) : Sim(Playthrough::Make(Seed, StartX, bEvents, Level))
    {
        for (int I = 0; I < Players; ++I) { Sim.AddPlayer(I, I == Players - 1 ? PlayerRole::Guard : PlayerRole::Carrier); Bots.emplace_back(I, 0.8, Seed); }
    }
    const HouseState& House() const { return Sim.GetHouse().GetState(); }
    void StepBots()
    {
        for (int I = 1; I < int(Bots.size()); ++I)
        {
            const BotCommand C = Bots[size_t(I)].Think(1.0 / 60, Sim, 1u);
            Sim.SetInput(I, C.Input); if (C.Grab >= 0) { Sim.RequestGrab(I, C.Grab); } if (C.bRelease) { Sim.RequestRelease(I); } if (C.bCallout) { Sim.RequestCallout(I); }
        }
        Sim.Step(1.0 / 60);
    }
    // Orangnya memegang Grip, menunggu semua rekan memegang, lalu mengangkat.
    void Ready(int Grip)
    {
        const int Carriers = int(Bots.size()) - 1;
        PlayerInput Hold; Hold.Lift = -1;
        for (int I = 0; I < 60 * 20 && !(Sim.GetHouse().NumCarriers() == Carriers && I > 60 * 8); ++I)
        {
            if (Sim.FindPlayer(0)->Mode == PlayerMode::Free) { Sim.SetFreePosition(0, Sim.GetHouse().WorldPoint(HouseCarryingSystem::GripLocal(Grip, Sim.GetHouse().GetTuning()))); Sim.RequestGrab(0, Grip); }
            Sim.SetInput(0, Hold); StepBots();
        }
        Run(3.0, {{}, 1.0});
    }
    void Run(double Seconds, const PlayerInput& In) { for (int I = 0; I < int(Seconds * 60); ++I) { Sim.SetInput(0, In); StepBots(); } }
};
inline PlayerInput Want(double X, double Y, double Lift = 0.0, double Turn = 0.0) { PlayerInput In; In.Move = {X, Y, 0}; In.Lift = Lift; In.Turn = Turn; return In; }
