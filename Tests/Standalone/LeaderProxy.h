// Pemimpin tiruan: pemain sungguhan yang memegang rumah dan diikuti bot. Dipakai uji dan playtest.
#pragma once

#include "PRSim/PRBots.h"

struct LeaderProxy
{
    double Pace = 0.9;     // laju yang diminta, 0 sampai 1
    bool bCareful = true;  // membaca kemiringan, kejadian, dan tenaga tim
    int WantGrip = -1;     // -1 berarti pegangan kosong terdekat
    bool bResting = false;
    bool bCalming = false;
    int Hand = 0;
    bool bShout = false;
    bool bHigh = false;    // selalu mengangkat setinggi mungkin

    // Memberi input pemain Id untuk satu langkah, termasuk mencari pegangan saat bebas.
    void Drive(PRSim::MatchSim& M, int Id)
    {
        using namespace PRSim;
        const MatchPlayer& Me = *M.FindPlayer(Id);
        PlayerInput In;
        if (Me.Mode == PlayerMode::Free) { In = Approach(M, Me); }
        else if (Me.Mode == PlayerMode::Carrying) { In = Carry(M, Id); }
        M.SetInput(Id, In);
        if (bShout) { M.RequestCallout(Id); bShout = false; }
    }

private:
    PRSim::PlayerInput Approach(PRSim::MatchSim& M, const PRSim::MatchPlayer& Me)
    {
        using namespace PRSim;
        PlayerInput In;
        const HouseCarryingSystem& H = M.GetHouse();
        int Best = -1;
        double Near = 1e9;
        for (int G = 0; G < kGripCount; ++G)
        {
            if (H.GetCarriers()[G].IsActive() || !M.GetLevel().HasFooting(H.WorldPoint(HouseCarryingSystem::GripLocal(G, H.GetTuning())))) { continue; }
            const double D = (H.WorldPoint(HouseCarryingSystem::GripLocal(G, H.GetTuning())) - Me.Pos).Length2D() - (G == WantGrip ? 100.0 : 0.0);
            if (D < Near) { Near = D; Best = G; }
        }
        if (Best < 0) { return In; }
        Vec3 D = H.WorldPoint(HouseCarryingSystem::GripLocal(Best, H.GetTuning())) - Me.Pos;
        D.Z = 0.0;
        In.Move = ClampLength(D, 1.0);
        In.bInteract = M.GetPhase() == MatchPhase::Broken;
        if (D.Length2D() < 1.2 && ++Hand % 20 == 0) { M.RequestGrab(Me.Id, Best); }
        return In;
    }

    PRSim::PlayerInput Carry(const PRSim::MatchSim& M, int Id)
    {
        using namespace PRSim;
        PlayerInput In;
        In.Lift = -1.0;
        In.bInteract = M.GetPhase() == MatchPhase::Broken;
        const HouseCarryingSystem& H = M.GetHouse();
        const HouseState& S = H.GetState();
        double Weakest = 1.0;
        for (const Carrier& C : H.GetCarriers()) { if (C.IsActive()) { Weakest = std::min(Weakest, C.Stamina); } }
        if (Weakest < 0.2) { bResting = bCareful; }
        if (Weakest > 0.8) { bResting = false; }
        const double Far = M.DistanceToGoal();
        if (In.bInteract || bResting || (Far < 0.6 && std::fabs(S.Rot.Yaw()) < 0.15)) { return In; }

        In.Lift = S.PostsOnGround > 0 || H.SnaggedPost() >= 0 || M.GetCalloutTime() > 0.0 || bHigh ? 1.0 : 0.0;
        const double Ahead = std::min(S.Pos.X + 4.5, M.GetLevel().GoalX());
        Vec3 Way{Ahead - S.Pos.X, M.GetLevel().PathY(Ahead) - S.Pos.Y, 0.0};
        const double Length = std::max(0.05, Way.Length2D());
        double Speed = Far < 0.6 ? 0.0 : (Far < 4.0 ? std::max(0.2, Far / 4.0) : Pace);
        if (bCareful)
        {
            if (S.Sway > 0.6) { bCalming = true; }
            if (S.Sway < 0.2) { bCalming = false; }
            if (bCalming) { Speed = std::min(Speed, 0.7); }
            if (S.Balance == BalanceState::Unsteady) { Speed *= 0.5; }
            if (S.Balance == BalanceState::Critical) { Speed = 0.0; }
            const EventType E = M.GetDirector().Current().Type;
            In.bBrace = E == EventType::Chicken || E == EventType::Ducks || E == EventType::Gust || H.GetCarriers()[static_cast<size_t>(H.GripOf(Id))].SlipMeter > 0.45;
            const Obstacle* Cart = M.GetCart();
            const LevelMap& L = M.GetLevel();
            if (L.RootNear(S.Pos.X, 4.0) >= 0) { In.Lift = 1.0; }
            for (const Puddle& W : L.Def().Puddles) { if (std::fabs(W.X - S.Pos.X - 1.7) < 6.0) { Way.Y += W.Offset > 0.0 ? -1.5 : 1.5; } }
            const TerrainSample Here = L.Sample(S.Pos.X, S.Pos.Y);
            if (Here.Type == Surface::Mud) { Way.Y -= 0.7 * Here.Current.Y; }
            for (int I = 0; I < L.NumHerd(); ++I)
            {
                const Obstacle& B = L.HerdAt(I);
                if (std::fabs(B.Base.Y - L.PathY(B.Base.X)) < 3.0 && std::fabs(B.Base.X - S.Pos.X - 2.0) < 6.0) { Way.Y += B.Base.Y > L.PathY(B.Base.X) ? -1.7 : 1.7; }
                bShout |= L.GetHerdAway(I) <= 0.0 && B.Base.X > S.Pos.X && B.Base.X - S.Pos.X < 9.0;
            }
            if (Cart && std::fabs(Cart->Base.X - S.Pos.X - 2.5) < 6.5) { Way.Y += Cart->Base.Y > M.GetLevel().PathY(Cart->Base.X) ? -1.2 : 1.2; }
        }
        In.Move = Way * (Speed / Length);
        return In;
    }
};
