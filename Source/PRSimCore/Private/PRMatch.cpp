#include "PRSim/PRMatch.h"

namespace PRSim
{
namespace
{
constexpr double kFallSpeed = 9.0; // m/s, supaya yang terperosok ke jurang terlihat jatuh
constexpr double kResetDamage = 10.0; // poin; di Tanpa Akhir, dijemput ke checkpoint tidak gratis
constexpr double kBoulderRadius = 0.65, kBoulderSpeed = 5.0, kLane = 2.7;

CarryTuning TuneFor(const MatchConfig& C)
{
    CarryTuning T = C.Carry;
    T.ToppleRate *= Lerp(0.6, 1.4, Clamp(C.Difficulty, 0.0, 1.0));
    if (C.Mode == MatchMode::Endless)
    {
        const LegStrain S = GetStrain(C.Leg);
        T.ToppleRate *= S.Topple;
        T.ToppleDamage = 25.0 * S.Damage;
        T.ImpactDamage *= S.Damage;
        T.StressDamage *= S.Damage;
    }
    const TwistDef& Rule = GetTwistDef(C.Rule);
    // Tiga pengangkat sudah bekerja mendekati batasnya, jadi tambahan beratnya terutama ditanggung tim yang lebih besar.
    const double Extra = T.MassPerCarrier * (Rule.Mass - 1.0);
    T.MassPerCarrier += Extra;
    T.BaseMass -= 2.5 * Extra;
    T.ImpactDamage *= Rule.Damage;
    T.StressDamage *= Rule.Damage;
    T.ToppleDamage *= Rule.Damage;
    return T;
}

// Aturan khusus hanya ada di Mode Tantangan, dan aturan hujan menggantikan cuaca pilihan pemain.
MatchConfig Sanitize(MatchConfig C)
{
    if (C.Mode != MatchMode::Challenge || C.Rule >= Twist::Count) { C.Rule = Twist::None; }
    if (C.Mode == MatchMode::TimeAttack) { C.Sky = -1; }
    if (C.Rule == Twist::Rain) { C.Sky = static_cast<int>(Weather::HeavyRain); }
    if (C.Mode == MatchMode::Endless)
    {
        C.Route = std::max(0, std::min(kRoutes - 1, C.Route));
        C.Leg = std::max(0, std::min(kMaxLeg, C.Leg));
        C.Seed = LegSeed(C.Route, C.Leg);
        C.Level = LegTheme(C.Route, C.Leg);
        C.Difficulty = GetStrain(C.Leg).Difficulty;
        C.Sky = -1;
    }
    return C;
}
}

// Balap Waktu selalu memakai cuaca khas levelnya, supaya semua rekor dibandingkan dengan adil.
MatchSim::MatchSim(const MatchConfig& InConfig)
    : Config(Sanitize(InConfig)), Level(Config.Mode == MatchMode::Endless ? LevelMap(Config.Route, Config.Leg) : LevelMap(Config.Level)), House(TuneFor(Config)), Director(Config.Seed),
      Skies(Config.Seed, Level.Def().Sky, Config.Difficulty, Config.Sky, Config.bEvents && Config.Mode != MatchMode::TimeAttack),
      Luck(Config.Seed * 53 + 11)
{
    Level.SetWetness(Config.Rule == Twist::Rain ? 1.0 : Level.Def().BaseWetness);
    Interior.SetFloorGrip(GetTwistDef(Config.Rule).Grip);
    if (Config.Mode == MatchMode::Endless) { Drain = GetStrain(Config.Leg).Drain; }
    House.Reset(Config.StartX, Level.PathY(Config.StartX), Level.PathYaw(Config.StartX), Level);
    CurrentStage = Checkpoint = Level.StageAt(Config.StartX);
}

int MatchSim::NumPlayers() const
{
    return static_cast<int>(std::count_if(Players.begin(), Players.end(), [](const MatchPlayer& P) { return P.IsActive(); }));
}
const MatchPlayer* MatchSim::FindPlayer(int Id) const
{
    return (Id >= 0 && Id < kMaxPlayers && Players[Id].IsActive()) ? &Players[Id] : nullptr;
}
const Obstacle* MatchSim::GetCart() const
{
    return RoadBlockIndex >= 0 && Level.GetObstacles()[RoadBlockIndex].Height > 0.0 ? &Level.GetObstacles()[RoadBlockIndex] : nullptr;
}
double MatchSim::GetWind() const { return Clamp(Skies.WindForce() + Level.WindAt(House.GetState().Pos.X), -650.0, 650.0); }
double MatchSim::DistanceToGoal() const { return (House.GetState().Pos - Level.GoalPosition()).Length2D(); }

void MatchSim::RefreshMass()
{
    int Carriers = 0;
    for (const MatchPlayer& P : Players) { Carriers += (P.IsActive() && P.Role == PlayerRole::Carrier) ? 1 : 0; }
    House.SetMassForCarriers(Carriers);
}

bool MatchSim::AddPlayer(int Id, PlayerRole Role)
{
    if (Id < 0 || Id >= kMaxPlayers || Players[Id].IsActive()) { return false; }
    if (Role == PlayerRole::Guard)
    {
        for (const MatchPlayer& P : Players) { if (P.IsActive() && P.Role == PlayerRole::Guard) { return false; } }
        Interior.EnterGuard();
    }
    MatchPlayer& P = Players[Id];
    P = MatchPlayer();
    P.Id = Id;
    P.Role = Role;
    P.Mode = Role == PlayerRole::Guard ? PlayerMode::Inside : PlayerMode::Free;
    const Vec3 Spawn = House.WorldPoint({-5.0 - 0.8 * (Id / 4), -2.4 + 1.6 * (Id % 4), 0.0});
    P.Pos = {Spawn.X, Spawn.Y, Level.Sample(Spawn.X, Spawn.Y).Height};
    RefreshMass();
    return true;
}

void MatchSim::RemovePlayer(int Id)
{
    if (!FindPlayer(Id)) { return; }
    House.Detach(Id);
    if (Players[Id].Role == PlayerRole::Guard) { Interior.LeaveGuard(); }
    Players[Id] = MatchPlayer();
    RefreshMass();
}

void MatchSim::SetInput(int Id, const PlayerInput& Input)
{
    if (!FindPlayer(Id) || !Input.Move.IsFinite() || !std::isfinite(Input.Lift) || !std::isfinite(Input.Turn)) { return; }
    PlayerInput& I = Players[Id].Input;
    I = Input;
    I.Move.Z = 0.0;
    I.Move = ClampLength(I.Move, 1.0);
    I.Lift = Clamp(I.Lift, -1.0, 1.0);
    I.Turn = Clamp(I.Turn, -1.0, 1.0);
    I.bBrace &= Config.Rule != Twist::NoBrace;
}

void MatchSim::SetFreePosition(int Id, const Vec3& Pos)
{
    if (!FindPlayer(Id) || !Pos.IsFinite()) { return; }
    Players[Id].bExternalMove = true;
    if (Players[Id].Mode == PlayerMode::Free) { Players[Id].Pos = Pos; }
}

void MatchSim::ReleaseFreePosition(int Id) { if (FindPlayer(Id)) { Players[Id].bExternalMove = false; } }

bool MatchSim::RequestGrab(int Id, int Grip)
{
    if (!FindPlayer(Id) || Grip < 0 || Grip >= kGripCount || Phase == MatchPhase::Finished) { return false; }
    MatchPlayer& P = Players[Id];
    if (P.Role != PlayerRole::Carrier || P.Mode != PlayerMode::Free) { return false; }
    const Vec3 G = House.WorldPoint(HouseCarryingSystem::GripLocal(Grip, House.GetTuning()));
    // Pegangan tanpa pijakan ditolak: pemain akan langsung hanyut lagi, berulang-ulang.
    if ((G - P.Pos).Length2D() > kGrabReach || !Level.HasFooting(G) || !House.Attach(Id, Grip)) { return false; }
    P.Mode = PlayerMode::Carrying;
    return true;
}

void MatchSim::RequestRelease(int Id)
{
    if (!FindPlayer(Id) || Players[Id].Mode != PlayerMode::Carrying) { return; }
    House.Detach(Id);
    Players[Id].Mode = PlayerMode::Free;
}

bool MatchSim::RequestCallout(int Id)
{
    if (!FindPlayer(Id) || CalloutCooldown > 0.0 || Phase == MatchPhase::Finished) { return false; }
    CalloutWindow = 1.2;
    CalloutCooldown = 10.0;
    Push(CueType::CalloutStarted, Id);
    // Teriakan juga mengusir kerbau yang rebah di dekat rumah atau di dekat yang berteriak.
    for (int I = 0; I < Level.NumHerd(); ++I)
    {
        const Vec3 At = Level.HerdAt(I).Base;
        if ((At - House.GetState().Pos).Length2D() < kShooRange || (At - Players[Id].Pos).Length2D() < kShooRange) { WakeBuffalo(I); }
    }
    return true;
}

void MatchSim::SetPhase(MatchPhase P)
{
    if (P == Phase) { return; }
    Phase = P;
    Push(CueType::PhaseChanged, static_cast<int>(P), bFailed ? 1 : 0);
}

void MatchSim::KnockDown(MatchPlayer& P, double Seconds, CueType Why, StruckBy By)
{
    House.Detach(P.Id);
    P.Mode = PlayerMode::Down;
    P.DownTime = Seconds;
    if (Why != CueType::PlayerStruck) { ++(Why == CueType::PlayerSwept ? Stats.Swept : Stats.Slips)[static_cast<size_t>(P.Id)]; }
    Push(Why, P.Id, static_cast<int>(By), Seconds, P.Pos);
}

void MatchSim::StepPlayers(double Dt)
{
    for (MatchPlayer& P : Players)
    {
        if (!P.IsActive()) { continue; }
        if (P.Mode == PlayerMode::Carrying)
        {
            const Carrier& C = House.GetCarriers()[House.GripOf(P.Id)];
            P.Pos = C.Foot;
            const TerrainSample G = Level.Sample(P.Pos.X, P.Pos.Y);
            if (C.Event == CarrierEvent::Slipped) { KnockDown(P, 1.8, CueType::PlayerSlipped); }
            else if (G.WaterDepth > 1.0) { KnockDown(P, 2.6, CueType::PlayerSwept); }
        }
        else if (P.Mode == PlayerMode::Free)
        {
            if (!P.bExternalMove)
            {
                const TerrainSample G = Level.Sample(P.Pos.X, P.Pos.Y);
                P.Pos += P.Input.Move * (4.2 * G.SpeedScale * Dt);
            }
            const TerrainSample G = Level.Sample(P.Pos.X, P.Pos.Y);
            P.Pos.Z = std::max(G.Height, P.Pos.Z - kFallSpeed * Dt);
            if (G.WaterDepth > 1.0) { KnockDown(P, 2.6, CueType::PlayerSwept); }
        }
        else if (P.Mode == PlayerMode::Down)
        {
            P.DownTime -= Dt;
            P.Pos.Z = std::max(Level.Sample(P.Pos.X, P.Pos.Y).Height, P.Pos.Z - kFallSpeed * Dt);
            if (P.DownTime > 0.0) { continue; }
            P.Mode = PlayerMode::Free;
            // Pemain yang hanyut muncul lagi di jalur tepat di belakang rumah.
            if (Level.Sample(P.Pos.X, P.Pos.Y).WaterDepth > 0.6)
            {
                const double X = House.GetState().Pos.X - 5.0;
                P.Pos = {X, Level.PathY(X), Level.Sample(X, Level.PathY(X)).Height};
                P.bExternalMove = false;
            }
        }
        else
        {
            GuardInput G;
            G.Move = P.Input.Move;
            G.bInteract = P.Input.bInteract;
            G.bPush = P.Input.bPush;
            Interior.SetGuardInput(G);
            const Vec3 L = Interior.GetGuard().Motion.Pos;
            P.Pos = House.WorldPoint({L.X, L.Y, House.GetTuning().FloorZ});
        }
    }
}

void MatchSim::StepCallout(double Dt)
{
    CalloutCooldown = std::max(0.0, CalloutCooldown - Dt);
    if (CalloutWindow > 0.0)
    {
        CalloutWindow -= Dt;
        int Lifting = 0;
        for (const MatchPlayer& P : Players) { Lifting += (P.Mode == PlayerMode::Carrying && P.IsActive() && P.Input.Lift > 0.5) ? 1 : 0; }
        const int N = House.NumCarriers();
        if (N >= 2 && Lifting * 10 >= N * 7)
        {
            CalloutWindow = 0.0;
            BoostTime = 5.0;
            ++Stats.CalloutsSynced;
            Push(CueType::CalloutSuccess, Lifting);
        }
        else if (CalloutWindow <= 0.0) { Push(CueType::CalloutFailed, Lifting); }
    }
    BoostTime = std::max(0.0, BoostTime - Dt);
    House.SetLiftBoost(BoostTime > 0.0 ? 1.3 : 1.0);
}

void MatchSim::StepEvents(double Dt)
{
    const EventType Before = Director.Current().Type;
    DirectorContext C;
    C.Where = GetSection();
    C.Stability = House.GetState().Stability;
    C.ItemsFallen = Interior.NumFallen();
    for (const MatchPlayer& P : Players) { C.PlayersDown += (P.IsActive() && P.Mode == PlayerMode::Down) ? 1 : 0; }
    C.bMoving = House.GetState().Vel.Length2D() > 0.3;
    C.bRecovering = Phase != MatchPhase::Carrying || Grace > 0.0;
    C.Difficulty = Config.Difficulty;
    C.Pace = GetTwistDef(Config.Rule).EventPace;
    const bool bStart = Config.bEvents && Config.Mode != MatchMode::TimeAttack && Director.Step(Dt, C);
    const ActiveEvent& E = Director.Current();
    const int Type = static_cast<int>(E.Type);

    if (E.Type != Before)
    {
        if (E.Type != EventType::None) { Push(CueType::EventWarning, Type, 0, E.Telegraph); }
        else
        {
            Push(CueType::EventEnded, static_cast<int>(Before));
            // Jaminan tidak buntu: tiang lepas sendiri bila tim tidak sanggup mengangkatnya sampai kejadian berakhir.
            if (Before == EventType::PostSnag) { House.ReleaseSnag(); }
            if (RoadBlockIndex >= 0) { Level.GetObstaclesMutable()[RoadBlockIndex].Height = -100.0; }
        }
    }
    if (!bStart) { return; }

    Push(CueType::EventStarted, Type, 0, E.Side);
    const HouseState& H = House.GetState();
    if (E.Type == EventType::PostSnag) { House.SnagPost(E.Side < 0 ? 0 : 3); }
    else if (E.Type == EventType::RoadBlock || E.Type == EventType::Boulder)
    {
        // Gerobak menepi di salah satu sisi jauh di depan; masih menyisakan jalur selebar rumah. Batu datang dari sisi atas lereng.
        const bool bStone = E.Type == EventType::Boulder;
        const double X = bStone ? H.Pos.X + (Level.Grade(H.Pos.X) >= 0.0 ? 27.0 : -20.0) : std::min(H.Pos.X + 11.0, Level.SectionStart(Section::Goal) - 1.0);
        const double Y = Level.PathY(X) + E.Side * (bStone ? kLane : 2.6);
        const Obstacle O{{X, Y, Level.Sample(X, Y).Height}, bStone ? kBoulderRadius : 0.6, 1.4, bStone ? ObstacleKind::Rock : ObstacleKind::Cart};
        if (RoadBlockIndex < 0) { RoadBlockIndex = static_cast<int>(Level.GetObstacles().size()); Level.GetObstaclesMutable().push_back(O); }
        else { Level.GetObstaclesMutable()[RoadBlockIndex] = O; }
    }
    else if (E.Type == EventType::Coconut) { NextHazard = 0.0; }
    else if (E.Type == EventType::BridgeSway) { SwayAmp = std::max(SwayAmp, DegToRad(4.0)); }
}

void MatchSim::StepWeather(double Dt)
{
    const Weather Before = Skies.Coming();
    if (Skies.Step(Dt, Phase == MatchPhase::Carrying)) { Push(CueType::WeatherTurned, static_cast<int>(Skies.Now())); }
    if (Skies.Coming() != Before) { Push(CueType::WeatherComing, static_cast<int>(Skies.Coming()), 0, WeatherSystem::kForecast); }

    const WeatherDef& W = GetWeatherDef(Skies.Now());
    const double Base = Level.Def().BaseWetness * (W.Drying > 2.0 ? 0.7 : 1.0), Wet = Level.GetWetness();
    const bool bSoaking = Skies.Rain() > 0.1 && Wet < std::max(W.MaxWetness, Base);
    Level.SetWetness(std::max(Base, Wet + (bSoaking ? 0.14 * Skies.Rain() : -0.015 * W.Drying) * Dt));
    const TwistDef& Rule = GetTwistDef(Config.Rule);
    House.SetEffort(W.Drain * Rule.Drain * Drain, W.Regen * Rule.Regen);
    if (W.bLightning && Phase == MatchPhase::Carrying) { Stats.StormTime += Dt; }
}

void MatchSim::Aim(HazardKind Kind, double Warning, double Ahead, double Spread)
{
    const HouseState& H = House.GetState();
    const double X = Clamp(H.Pos.X + Ahead, 0.0, Level.GoalX() - 6.0), Y = Level.PathY(X) + (Luck.Unit() < 0.5 ? -1.0 : 1.0) * Spread;
    Falling = {Kind, {X, Y, Level.Sample(X, Y).Height}, Warning};
    Push(CueType::HazardAimed, static_cast<int>(Kind), 0, Warning, Falling.Pos);
}

// Petir selama badai, dan kelapa selama kejadiannya. Yang memasang kuda-kuda atau menjauh dari tandanya tidak apa-apa.
void MatchSim::StepHazard(double Dt)
{
    const bool bCoconuts = Director.Current().Type == EventType::Coconut && Director.Current().bStarted;
    if (!Falling.IsActive())
    {
        if (Phase != MatchPhase::Carrying || Grace > 0.0 || (!bCoconuts && !GetWeatherDef(Skies.Now()).bLightning)) { return; }
        NextHazard -= Dt;
        if (NextHazard > 0.0) { return; }
        const double Pace = std::max(0.0, House.GetState().Vel.X);
        if (bCoconuts) { NextHazard = 0.5; Aim(HazardKind::Coconut, kCoconutWarning, Pace * kCoconutWarning + Luck.Range(-3.5, 5.5), Luck.Range(1.7, 3.6)); }
        else { NextHazard = Lerp(15.0, 7.0, Config.Difficulty) + Luck.Range(0.0, 4.0); Aim(HazardKind::Lightning, kBoltWarning, Pace * kBoltWarning + Luck.Range(-1.0, 6.0), Luck.Range(3.0, 6.0)); }
        return;
    }
    Falling.Left -= Dt;
    if (Falling.Left > 0.0) { return; }
    Falling.Left = 0.0;
    const bool bBolt = Falling.Kind == HazardKind::Lightning;
    const double Radius = bBolt ? kBoltRadius : kCoconutRadius;
    int Hit = 0;
    for (MatchPlayer& P : Players)
    {
        if (!P.IsActive() || P.Mode == PlayerMode::Down || P.Mode == PlayerMode::Inside || (P.Pos - Falling.Pos).Length2D() > Radius) { continue; }
        if (P.Input.bBrace && bBolt) { continue; }
        ++Hit;
        KnockDown(P, bBolt ? 1.6 : 1.2, CueType::PlayerStruck, bBolt ? StruckBy::Lightning : StruckBy::Coconut);
    }
    const double Near = (House.GetState().Pos - Falling.Pos).Length2D();
    if (Near < Radius + 3.0 && House.GetState().Balance != BalanceState::Resting) { House.AddSway((bBolt ? 0.30 : 0.12) * (1.0 - 0.7 * House.BracedShare())); }
    if (bBolt) { Interior.Startle(Near < 9.0 ? 12.0 : 5.0); }
    Push(CueType::HazardLanded, static_cast<int>(Falling.Kind), Hit, 1.0, Falling.Pos);
}

// Batu menggelinding lurus di satu sisi jalan. Rumah yang sudah menepi ke sisi lain dilewatinya.
void MatchSim::StepBoulder(double Dt)
{
    const ActiveEvent& E = Director.Current();
    if (E.Type != EventType::Boulder || !E.bStarted || RoadBlockIndex < 0) { return; }
    Obstacle& O = Level.GetObstaclesMutable()[static_cast<size_t>(RoadBlockIndex)];
    if (O.Height <= 0.0) { return; }
    const HouseState& H = House.GetState();
    O.Base.X += (Level.Grade(H.Pos.X) >= 0.0 ? -kBoulderSpeed : kBoulderSpeed) * Dt;
    O.Base.Y = Level.PathY(O.Base.X) + E.Side * kLane;
    O.Base.Z = Level.Sample(O.Base.X, O.Base.Y).Height;
    for (MatchPlayer& P : Players)
    {
        if (P.IsActive() && (P.Mode == PlayerMode::Free || P.Mode == PlayerMode::Carrying) && (P.Pos - O.Base).Length2D() < O.Radius + 0.25) { KnockDown(P, 1.6, CueType::PlayerStruck, StruckBy::Boulder); }
    }
    const Vec3 Half = House.GetTuning().HalfExtents, Rel = Quat::FromYaw(H.Rot.Yaw()).Unrotate({O.Base.X - H.Pos.X, O.Base.Y - H.Pos.Y, 0.0});
    const Vec3 Gap{std::max(0.0, std::fabs(Rel.X) - Half.X), std::max(0.0, std::fabs(Rel.Y) - Half.Y), 0.0};
    if (Gap.Length2D() < O.Radius + 0.05)
    {
        House.AddSway(0.55);
        if (H.Ruin <= 0.0) { House.Repair(-8.0); }
        Push(CueType::BoulderHit, 0, 0, 1.0, O.Base);
        O.Height = -100.0; // pecah
    }
}

void MatchSim::StepWorld(double Dt)
{
    const HouseState& H = House.GetState();
    const ActiveEvent& E = Director.Current();

    // Rakit dan ombak mengikuti Tick, jadi klien bisa menghitungnya sendiri dari snapshot.
    Level.SetClock(Tick / 60.0);

    // Jembatan berayun karena kejadian, angin, atau karena tim berjalan terlalu cepat di atasnya.
    if (GetSection() == Section::Bridge || GetSection() == Section::Narrow)
    {
        const double Rush = std::max(0.0, H.Vel.Length2D() - 1.15), Gale = std::fabs(Skies.WindForce()) / 460.0;
        SwayAmp = Clamp(SwayAmp + (Rush * 0.05 + 0.016 * Gale - 0.012) * Dt, 0.0, DegToRad(5.0));
    }
    else { SwayAmp = std::max(0.0, SwayAmp - 0.05 * Dt); }
    if (E.Type == EventType::BridgeSway && E.bStarted) { SwayAmp = std::max(SwayAmp, DegToRad(3.5)); }
    SwayPhase += 2.0 * kPi * 0.35 * Dt;
    Level.SetBridgeRoll(SwayAmp * std::sin(SwayPhase));

    Vec3 Force;
    for (const Carrier& C : House.GetCarriers())
    {
        if (!C.IsActive()) { continue; }
        const TerrainSample G = Level.Sample(C.Foot.X, C.Foot.Y);
        // Kuda-kuda menahan lumpur yang meluncur dan tarikan lereng, tetapi tidak menahan arus sungai.
        Force += G.Current * (110.0 * (C.Input.bBrace ? 1.0 - G.Hold : 1.0));
    }
    if (E.Type == EventType::Gust && E.bStarted) { Force.Y += E.Side * 520.0 * std::sin(kPi * Clamp(E.Remaining / 4.0, 0.0, 1.0)); }
    // Angin menahan dinding rumah: mendorong ke samping dan membuatnya oleng, kecuali tim memasang kuda-kuda.
    if (H.Balance != BalanceState::Resting)
    {
        const double Wind = GetWind() * (1.0 - 0.6 * House.BracedShare());
        Force.Y += Wind;
        House.AddSway(0.045 * std::max(0.0, std::fabs(Wind) - 150.0) / 300.0 * Dt);
    }
    House.SetExternalForce(Force);

    const auto Critters = E.bStarted && (E.Type == EventType::Chicken || E.Type == EventType::Ducks);
    for (const MatchPlayer& P : Players)
    {
        if (!P.IsActive() || P.Mode != PlayerMode::Carrying) { continue; }
        CarrierInput In;
        In.Move = P.Input.Move;
        const bool bHalt = Phase == MatchPhase::Broken || Phase == MatchPhase::Rest;
        In.Lift = bHalt ? -1.0 : P.Input.Lift;
        In.Turn = P.Input.Turn;
        In.bBrace = P.Input.bBrace;
        if (bHalt) { In.Move = Vec3(); In.Turn = 0.0; }
        // Hewan di kaki: melangkah pelan (pasang kuda-kuda) aman, menerobos membuat langkah tersendat.
        if (Critters && !In.bBrace) { In.Move *= 0.55 + 0.35 * std::sin(SwayPhase * 3.0 + P.Id); }
        House.SetInput(P.Id, In);
    }
}

// Akar menahan tiang yang lewat terlalu rendah. Setiap tiang hanya bisa tersangkut sekali pada akar yang sama.
void MatchSim::StepRoots(double Dt)
{
    if (RootTime > 0.0)
    {
        RootTime = House.SnaggedPost() < 0 ? 0.0 : RootTime - Dt;
        if (RootTime <= 0.0) { House.ReleaseSnag(); RootTime = 0.0; } // jaminan tidak buntu
        return;
    }
    if (House.SnaggedPost() >= 0 || Phase != MatchPhase::Carrying || House.GetState().Vel.Length2D() < 0.12) { return; }
    for (int I = 0; I < kPostCount; ++I)
    {
        const Vec3 W = House.WorldPoint(HouseCarryingSystem::PostLocal(I, House.GetTuning()));
        const TerrainSample G = Level.Sample(W.X, W.Y);
        if (G.Snag <= 0.0 || W.Z - G.Height >= G.Snag) { continue; }
        const unsigned Bit = 1u << std::max(0, Level.RootNear(W.X, 2.0));
        if (RootsPassed[static_cast<size_t>(I)] & Bit) { continue; }
        RootsPassed[static_cast<size_t>(I)] |= Bit;
        House.SnagPost(I, 0.20);
        RootTime = 12.0;
        Push(CueType::PostCaught, I, 0, 0.0, W);
        return;
    }
}

void MatchSim::WakeBuffalo(int Index)
{
    if (Index < 0 || HerdUp[static_cast<size_t>(Index)]) { return; }
    HerdUp[static_cast<size_t>(Index)] = true;
    ++Stats.HerdMoved;
    Push(CueType::BuffaloUp, Index, 0, 1.0, Level.HerdAt(Index).Base);
}

void MatchSim::StepHerd(double Dt)
{
    const HouseState& H = House.GetState();
    const Vec3 Half = House.GetTuning().HalfExtents;
    for (int I = 0; I < Level.NumHerd(); ++I)
    {
        double& Nudge = HerdNudge[static_cast<size_t>(I)];
        if (HerdUp[static_cast<size_t>(I)]) { if (Level.GetHerdAway(I) < 1.0) { Level.SetHerdAway(I, Level.GetHerdAway(I) + Dt / 4.0); } continue; }
        // Yang tersenggol rumah juga bangun, jadi kerbau tidak pernah menutup jalan selamanya.
        const Obstacle& O = Level.HerdAt(I);
        const Vec3 Rel = Quat::FromYaw(H.Rot.Yaw()).Unrotate({O.Base.X - H.Pos.X, O.Base.Y - H.Pos.Y, 0.0});
        const Vec3 Gap{std::max(0.0, std::fabs(Rel.X) - Half.X), std::max(0.0, std::fabs(Rel.Y) - Half.Y), 0.0};
        Nudge = Gap.Length2D() < O.Radius + 0.12 ? Nudge + Dt : 0.0;
        if (Nudge > 1.5) { WakeBuffalo(I); }
    }
}

void MatchSim::ResetToCheckpoint()
{
    const double X = Level.StageFrom(Checkpoint) + (Checkpoint == 0 ? Config.StartX : 1.0);
    ++Stats.CheckpointResets;
    if (Config.Mode == MatchMode::Endless) { House.Repair(-kResetDamage); }
    Gather(X);
    Grace = 6.0;
    Push(CueType::CheckpointReset, static_cast<int>(Level.StageKind(Checkpoint)));
}

void MatchSim::Gather(double X)
{
    House.Reset(X, Level.PathY(X), Level.PathYaw(X), Level);
    for (MatchPlayer& P : Players)
    {
        if (!P.IsActive() || P.Role == PlayerRole::Guard) { continue; }
        House.Detach(P.Id);
        P.Mode = PlayerMode::Free;
        const Vec3 S = House.WorldPoint({-4.6, -2.0 + 1.3 * (P.Id % 4), 0.0});
        P.Pos = {S.X, S.Y, Level.Sample(S.X, S.Y).Height};
        P.bExternalMove = false;
    }
    RootsPassed.fill(0u);
    StuckTime = NoProgressTime = 0.0;
}

// Garis tujuan satu etape. Tetangga membantu memperbaiki rumah, lebih banyak bila isinya rapi dan nenek tenang.
void MatchSim::FinishLeg()
{
    ++Stats.Legs;
    const double Tidy = 0.4 + 0.4 * (kItemCount - Interior.NumFallen()) / kItemCount + 0.2 * Interior.GetGrandma().Composure / 100.0;
    const double Before = House.GetState().Integrity;
    House.Repair(GetStrain(Config.Leg).Repair * Tidy);
    MetersBefore += Level.GoalX() - kFinishLine - Config.StartX;
    Stats.Meters = MetersBefore;
    Falling.Left = 0.0;
    if (RoadBlockIndex >= 0) { Level.GetObstaclesMutable()[static_cast<size_t>(RoadBlockIndex)].Height = -100.0; }
    RestLeft = kRest;
    Push(CueType::LegDone, Stats.Legs, 0, House.GetState().Integrity - Before, House.GetState().Pos);
    SetPhase(MatchPhase::Rest);
}

void MatchSim::BeginLeg(int Leg)
{
    Config.Leg = Leg;
    Config = Sanitize(Config);
    Level = LevelMap(Config.Route, Config.Leg);
    Level.SetWetness(Level.Def().BaseWetness);
    Director = EventDirector(Config.Seed);
    Skies = WeatherSystem(Config.Seed, Level.Def().Sky, Config.Difficulty, Config.Sky, Config.bEvents);
    Luck = Random(Config.Seed * 53 + 11);
    House.SetTuning(TuneFor(Config));
    RefreshMass();
    Drain = GetStrain(Config.Leg).Drain;
    NextHazard = 7.0;
    RoadBlockIndex = LastSnag = -1;
    RootTime = SwayAmp = PlacedTime = CalloutWindow = CalloutCooldown = BoostTime = 0.0;
    HerdNudge.fill(0.0);
    HerdUp.fill(false);
    CurrentStage = Checkpoint = 0;
    Gather(Config.StartX);
    ProgressAnchor = House.GetState().Pos;
    Push(CueType::LegBegan, Config.Leg, static_cast<int>(Level.Id()));
    SetPhase(MatchPhase::Preparing);
}

// Rumah roboh. Semua yang sedang mengangkat terpental sebentar, lalu tim membangunnya kembali bersama.
void MatchSim::Topple()
{
    ++Stats.Collapses;
    RepairProgress = 0.0;
    House.Collapse();
    for (MatchPlayer& P : Players)
    {
        if (!P.IsActive() || P.Mode != PlayerMode::Carrying) { continue; }
        House.Detach(P.Id);
        P.Mode = PlayerMode::Down;
        P.DownTime = 1.6;
    }
    Push(CueType::HouseCollapsed, 0, 0, 1.0, House.GetState().Pos);
    // Di Tanpa Akhir keutuhan rumah adalah nyawanya: selama masih tersisa, rumah boleh dibangun lagi.
    bFailed = Config.Rule == Twist::OneChance || (Config.Mode == MatchMode::Endless && House.GetState().Integrity <= 0.0);
    LastStand = bFailed ? kLastStand : 0.0;
    SetPhase(MatchPhase::Broken);
}

void MatchSim::StepObjective(double Dt)
{
    if (Phase == MatchPhase::Rest)
    {
        RestLeft = std::max(0.0, RestLeft - Dt);
        if (RestLeft <= 0.0) { BeginLeg(Config.Leg + 1); }
        return;
    }
    const HouseState& H = House.GetState();
    const int Now = Level.StageAt(H.Pos.X);
    if (Now > CurrentStage)
    {
        CurrentStage = Checkpoint = Now;
        Push(CueType::SectionReached, static_cast<int>(GetSection()), Now);
    }

    // Menyeret rumah juga dihitung berangkat; tanpa ini tim yang kesulitan mengangkat tidak pernah bisa selesai.
    const bool bMovedAway = std::fabs(H.Pos.X - Config.StartX) > 1.0;
    if (Phase == MatchPhase::Preparing && (H.PostsOnGround == 0 || bMovedAway)) { SetPhase(MatchPhase::Carrying); }
    if (Phase == MatchPhase::Carrying && (H.Integrity <= 0.0 || (H.Topple >= 1.0 && Grace <= 0.0))) { Topple(); }
    if (Phase == MatchPhase::Broken && bFailed)
    {
        LastStand -= Dt;
        if (LastStand <= 0.0) { SetPhase(MatchPhase::Finished); }
        return;
    }
    if (Phase == MatchPhase::Broken)
    {
        int Hands = 0;
        for (const MatchPlayer& P : Players)
        {
            Hands += (P.IsActive() && P.Role == PlayerRole::Carrier && P.Mode != PlayerMode::Down && P.Input.bInteract
                      && (P.Pos - H.Pos).Length2D() < 6.0) ? 1 : 0;
        }
        RepairProgress = std::min(1.0, RepairProgress + Hands * Dt / 24.0);
        House.SetRuin(1.0 - SmoothStep(0.0, 1.0, RepairProgress));
        if (RepairProgress >= 1.0)
        {
            House.SetRuin(0.0);
            if (Config.Mode != MatchMode::Endless) { House.Repair(std::max(0.0, 45.0 - H.Integrity)); }
            Grace = 5.0;
            SetPhase(MatchPhase::Carrying);
        }
    }

    // Keluar jauh dari jalur atau tercebur: beri waktu untuk pulih sendiri sebelum dikembalikan ke checkpoint.
    const double Deck = Level.DeckHalf(H.Pos.X), Below = H.Pos.Z - Level.Elevation(H.Pos.X);
    const double Off = std::fabs(H.Pos.Y - (Deck > 0.0 ? Level.DeckMid(H.Pos.X) : Level.PathY(H.Pos.X)));
    const bool bLost = Off > 9.0 || H.Pos.X < -4.0 || H.Pos.X > Level.GoalX() + 9.0 || (Deck > 0.0 && Off > 0.65 * Deck && Below < 1.3);
    StuckTime = bLost ? StuckTime + (Below < -1.5 ? 3.0 : 1.0) * Dt : 0.0; // dari jurang lebih cepat dijemput
    // Pengawas kemajuan: tim yang terus mendorong tanpa hasil juga ditolong. Istirahat tidak dihitung.
    bool bPushing = false;
    for (const Carrier& C : House.GetCarriers()) { bPushing |= C.IsActive() && C.Input.Move.Length2D() > 0.5; }
    if ((H.Pos - ProgressAnchor).Length2D() > 1.0) { ProgressAnchor = H.Pos; NoProgressTime = 0.0; }
    else if (bPushing && Phase == MatchPhase::Carrying && DistanceToGoal() > 4.0) { NoProgressTime += Dt; }
    if (StuckTime > 6.0 || NoProgressTime > 40.0) { ResetToCheckpoint(); }
    Grace = std::max(0.0, Grace - Dt);

    if (LastSnag >= 0 && House.SnaggedPost() < 0) { Push(CueType::SnagReleased, LastSnag); }
    LastSnag = House.SnaggedPost();

    if (Config.Mode == MatchMode::Endless)
    {
        if (Phase == MatchPhase::Carrying) { House.Repair(-GetStrain(Config.Leg).Wear * Dt); }
        Stats.Meters = std::max(Stats.Meters, MetersBefore + Clamp(H.Pos.X - Config.StartX, 0.0, Level.GoalX() - kFinishLine - Config.StartX));
        if (Phase == MatchPhase::Carrying && H.Pos.X >= Level.GoalX() - kFinishLine) { FinishLeg(); }
        return;
    }
    const bool bPlaced = DistanceToGoal() < kGoalRadius && std::fabs(WrapAngle(H.Rot.Yaw())) < DegToRad(12)
        && H.Balance == BalanceState::Resting && H.Vel.Length() < 0.1;
    PlacedTime = bPlaced ? PlacedTime + Dt : 0.0;
    if (PlacedTime > 1.5 && Phase == MatchPhase::Carrying)
    {
        Score = ComputeScore(Stats, H.Integrity, Interior, Level.Def().ParTime);
        Race = ComputeRace(Stats, H.Integrity, Interior, Level.Def().Medals);
        SetPhase(MatchPhase::Finished);
    }
}

void MatchSim::Step(double Dt)
{
    Cues.clear();
    if (!(Dt > 0.0)) { return; }
    ++Tick;
    if (Phase == MatchPhase::Finished) { return; }

    StepPlayers(Dt);
    StepCallout(Dt);
    StepEvents(Dt);
    StepWeather(Dt);
    StepWorld(Dt);
    StepHazard(Dt);
    StepBoulder(Dt);
    StepRoots(Dt);
    StepHerd(Dt);
    House.SetCargo(Interior.BuildCargo(House.GetTuning().FloorZ));
    House.Step(Dt, Level, Level.GetObstacles());
    for (const ImpactEvent& I : House.GetImpacts()) { Push(CueType::HouseImpact, I.ObstacleIndex, 0, I.Speed, I.Point); WakeBuffalo(Level.HerdIndex(I.ObstacleIndex)); }
    Interior.Step(Dt, House.GetState(), House.GetImpacts());
    for (const InteriorEvent& E : Interior.GetEvents()) { Push(CueType::Interior, static_cast<int>(E.Type), E.Index, E.Intensity); }
    if (Interior.IsOnFire()) { House.Repair(-0.9 * Interior.FireLevel() * Dt); }

    // Waktu berjalan sejak rumah pertama kali terangkat, supaya persiapan dan tutorial tidak menghukum.
    if (Phase != MatchPhase::Preparing && Phase != MatchPhase::Rest)
    {
        Stats.Time += Dt;
        Stats.ComposureSum += Interior.GetGrandma().Composure * Dt;
        if (House.GetState().Balance != BalanceState::Resting)
        {
            Stats.CarriedTime += Dt;
            Stats.StabilitySum += House.GetState().Stability * Dt;
        }
    }
    StepObjective(Dt);
}
} // namespace PRSim
