#include "PRSim/PRBots.h"

namespace PRSim
{
namespace
{
// Tiga pengangkat: segitiga beban rata. Empat ke atas: sudut dulu, lalu ujung, lalu sisi.
constexpr int kGripOrder[kGripCount] = {0, 4, 3, 7, 9, 8, 1, 5, 2, 6};
constexpr int kGripOrderThree[3] = {1, 5, 9};
constexpr double kYieldRange = 3.0; // meter

int CountBits(std::uint32_t V) { int N = 0; for (; V; V &= V - 1) { ++N; } return N; }

constexpr double kLost = 25.0; // detik tanpa memegang sebelum bot puas dengan pegangan terdekat

// Formasi dianggap berat sebelah bila pindah satu orang memangkas beban terberat sampai di bawah bagian ini.
constexpr double kLopsided = 0.6;

// Apakah garis lurus dari A ke B, di ruang rumah, melewati barisan tiangnya.
bool CrossesHouse(const Vec3& A, const Vec3& B)
{
    double Near = 0.0, Far = 1.0;
    const auto Slab = [&](double From, double To, double Half)
    {
        const double D = To - From;
        if (std::fabs(D) < 1e-9) { return std::fabs(From) < Half; }
        const double T0 = (-Half - From) / D, T1 = (Half - From) / D;
        Near = std::max(Near, std::min(T0, T1));
        Far = std::min(Far, std::max(T0, T1));
        return Near < Far;
    };
    return Slab(A.X, B.X, 2.8) && Slab(A.Y, B.Y, 1.6);
}

// Titik berikutnya menuju Goal (ruang rumah) lewat jalur terpendek di luar barisan tiang: langsung, atau memutari sudut rumah.
Vec3 WalkAround(const MatchSim& M, const Vec3& From, const Vec3& Goal)
{
    const HouseCarryingSystem& H = M.GetHouse();
    const HouseState& S = H.GetState();
    const Vec3 Here = S.Rot.Unrotate(From - S.Pos);
    if (!CrossesHouse(Here, Goal)) { return H.WorldPoint(Goal); }
    // Sudut berurutan mengelilingi rumah. Di titian, sudutnya ditarik masuk ke lantainya.
    constexpr int kCorners = 4;
    Vec3 World[kCorners], Local[kCorners];
    double Left[kCorners];
    for (int I = 0; I < kCorners; ++I)
    {
        World[I] = H.WorldPoint({I == 0 || I == 3 ? 4.4 : -4.4, I < 2 ? 3.0 : -3.0, 0.0});
        if (const double Half = M.GetLevel().DeckHalf(World[I].X); Half > 0.0)
        {
            const double Mid = M.GetLevel().DeckMid(World[I].X), Edge = Half - 0.35;
            World[I].Y = Clamp(World[I].Y, Mid - Edge, Mid + Edge);
        }
        Local[I] = S.Rot.Unrotate(World[I] - S.Pos);
        Left[I] = CrossesHouse(Local[I], Goal) ? 1e6 : (Goal - Local[I]).Length2D();
    }
    for (int Pass = 0; Pass < 2; ++Pass)
    {
        for (int I = 0; I < kCorners; ++I)
        {
            for (const int J : {(I + 1) % kCorners, (I + 3) % kCorners}) { Left[I] = std::min(Left[I], Left[J] + (Local[J] - Local[I]).Length2D()); }
        }
    }
    int Next = -1, Nearest = 0;
    double Least = 1e9;
    for (int I = 0; I < kCorners; ++I)
    {
        const double Dist = (Local[I] - Here).Length2D();
        if (Dist < (Local[Nearest] - Here).Length2D()) { Nearest = I; }
        if (Dist < 0.5 || CrossesHouse(Here, Local[I]) || Dist + Left[I] >= Least) { continue; } // sudut yang sudah dicapai dilewati
        Least = Dist + Left[I];
        Next = I;
    }
    return World[Next >= 0 ? Next : Nearest];
}

// Pegangan yang menggantung di atas air dalam atau di bibir titian tidak bisa dipakai.
bool IsReachable(const MatchSim& M, int Grip)
{
    const HouseCarryingSystem& H = M.GetHouse();
    return M.GetLevel().HasFooting(H.WorldPoint(HouseCarryingSystem::GripLocal(Grip, H.GetTuning())));
}

// Tanda petir sudah menyala di dekat titik ini.
bool BoltNear(const MatchSim& M, const Vec3& At)
{
    const Hazard& F = M.GetHazard();
    return F.IsActive() && F.Kind == HazardKind::Lightning && F.Left < 1.4 && (At - F.Pos).Length2D() < MatchSim::kBoltRadius + 1.0;
}

struct Holders { std::uint32_t All = 0, Human = 0; int Carriers = 0; };
Holders ReadHolders(const MatchSim& M, std::uint32_t Humans)
{
    Holders Out;
    for (const MatchPlayer& P : M.GetPlayers()) { Out.Carriers += P.IsActive() && P.Role == PlayerRole::Carrier ? 1 : 0; }
    for (int G = 0; G < kGripCount; ++G)
    {
        const Carrier& C = M.GetHouse().GetCarriers()[G];
        if (!C.IsActive()) { continue; }
        Out.All |= 1u << G;
        if ((Humans >> C.PlayerId) & 1u) { Out.Human |= 1u << G; }
    }
    return Out;
}
}

Bot::Lead Bot::ReadLead(const MatchSim& M, std::uint32_t Humans)
{
    Lead L;
    for (const MatchPlayer& P : M.GetPlayers())
    {
        if (!P.IsActive() || P.Role != PlayerRole::Carrier || !((Humans >> P.Id) & 1u)) { continue; }
        ++L.Present;
        L.Down += P.Mode == PlayerMode::Down ? 1 : 0;
        if (P.Mode != PlayerMode::Carrying) { continue; }
        ++L.Holding;
        L.Want.Move += P.Input.Move;
        L.Want.Lift += P.Input.Lift;
        L.Want.Turn += P.Input.Turn;
        L.Want.bBrace |= P.Input.bBrace;
    }
    const double Part = 1.0 / std::max(1, L.Holding);
    L.Want.Move *= Part;
    L.Want.Lift *= Part;
    L.Want.Turn *= Part;
    return L;
}

double Bot::WorstShare(const HouseCarryingSystem& H, std::uint32_t Grips)
{
    // Pegas yang sama kaku di bawah papan rata membagi beban secara linear menurut posisi: w = a + b x + c y.
    const Vec3 Center = H.CenterOfMassLocal();
    double N = 0, X = 0, Y = 0, XX = 0, YY = 0, XY = 0;
    const auto Each = [&](auto&& Do)
    {
        for (int G = 0; G < kGripCount; ++G)
        {
            if ((Grips >> G) & 1u) { const Vec3 P = HouseCarryingSystem::GripLocal(G, H.GetTuning()) - Center; Do(P.X, P.Y); }
        }
    };
    Each([&](double PX, double PY) { N += 1; X += PX; Y += PY; XX += PX * PX; YY += PY * PY; XY += PX * PY; });
    const double CA = XX * YY - XY * XY, CB = XY * Y - X * YY, CC = X * XY - XX * Y;
    const double Det = N * CA + X * CB + Y * CC;
    if (N < 3 || Det < 1e-6) { return 1e6; }
    double Most = 0.0, Least = 0.0;
    Each([&](double PX, double PY) { const double W = (CA + CB * PX + CC * PY) / Det; Most = std::max(Most, W); Least = std::min(Least, W); });
    return Most - 4.0 * Least; // beban negatif berarti rumah pasti terguling ke sana
}

int Bot::Misplaced(const MatchSim& M, int Carriers)
{
    const HouseCarryingSystem& H = M.GetHouse();
    const std::uint32_t All = ReadHolders(M, 0u).All;
    if (Carriers < 3 || CountBits(All) != Carriers) { return -1; }
    double Least = kLopsided * WorstShare(H, All);
    int Wrong = -1;
    for (int G = 0; G < kGripCount; ++G)
    {
        if (!((All >> G) & 1u)) { continue; }
        const std::uint32_t Best = BestFormation(M, All & ~(1u << G), Carriers);
        const double Share = Best ? WorstShare(H, Best) : 1e9;
        if (Share < Least) { Least = Share; Wrong = G; }
    }
    return Wrong;
}

std::uint32_t Bot::BestFormation(const MatchSim& M, std::uint32_t Fixed, int Carriers)
{
    const HouseCarryingSystem& H = M.GetHouse();
    std::uint32_t Usable = Fixed;
    for (int G = 0; G < kGripCount; ++G) { if (IsReachable(M, G)) { Usable |= 1u << G; } }
    std::uint32_t Best = 0;
    double BestCost = 1e9;
    for (std::uint32_t Set = 0; Set < (1u << kGripCount); ++Set)
    {
        if ((Set & Fixed) != Fixed || (Set & ~Usable) || CountBits(Set) != Carriers) { continue; }
        // Bila bebannya sama rata, pilih kuda-kuda yang lebih lebar supaya rumah lebih sulit miring.
        double X = 0, Y = 0, XX = 0, YY = 0, XY = 0;
        for (int G = 0; G < kGripCount; ++G)
        {
            if (!((Set >> G) & 1u)) { continue; }
            const Vec3 P = HouseCarryingSystem::GripLocal(G, H.GetTuning());
            X += P.X; Y += P.Y; XX += P.X * P.X; YY += P.Y * P.Y; XY += P.X * P.Y;
        }
        const double A = XX / Carriers - X * X / (Carriers * Carriers), B = YY / Carriers - Y * Y / (Carriers * Carriers), C = XY / Carriers - X * Y / (Carriers * Carriers);
        const double Narrow = 0.5 * (A + B) - std::sqrt(0.25 * (A - B) * (A - B) + C * C);
        const double Cost = WorstShare(H, Set) - 0.01 * Narrow;
        if (Cost < BestCost - 1e-9) { BestCost = Cost; Best = Set; }
    }
    return Best;
}

BotCommand Bot::Think(double Dt, const MatchSim& M, std::uint32_t Humans)
{
    const MatchPlayer* P = M.FindPlayer(Id);
    if (!P) { return {}; }
    NextThink -= Dt;
    Last.Grab = -1;
    Last.bRelease = false;
    Last.bCallout = false;
    if (NextThink > 0.0) { return Last; }
    NextThink = Lerp(0.35, 0.10, Skill);
    const double Amp = Lerp(0.45, 0.06, Skill);
    Noise = Noise * 0.8 + Vec3{Rng.Range(-Amp, Amp), Rng.Range(-Amp, Amp), 0.0} * 0.6;

    LostTime = std::max(0.0, LostTime + (P->Mode == PlayerMode::Carrying ? -0.5 : 1.0) * NextThink);
    if (LostTime > 3.0 * kLost) { LostTime = 0.0; } // yang terdekat pun tidak berhasil: coba lagi tempat yang semestinya
    bSettled = LostTime > kLost || (bSettled && LostTime > 0.0);
    const Lead L = ReadLead(M, Humans);
    switch (P->Mode)
    {
    case PlayerMode::Carrying: Last = ThinkCarrier(M, L, Humans); break;
    case PlayerMode::Free: Last = ThinkFree(M, L, Humans); break;
    case PlayerMode::Inside: Last = ThinkGuard(M); break;
    default: Last = {}; break;
    }
    return Last;
}

BotCommand Bot::ThinkFree(const MatchSim& M, const Lead& Leader, std::uint32_t Humans) const
{
    BotCommand Out;
    const MatchPlayer* P = M.FindPlayer(Id);
    int Rank = 0, Total = 0;
    for (const MatchPlayer& O : M.GetPlayers())
    {
        if (!O.IsActive() || O.Role != PlayerRole::Carrier) { continue; }
        Rank += O.Id < Id ? 1 : 0;
        ++Total;
    }
    const HouseCarryingSystem& H = M.GetHouse();
    int Grip = Total <= 3 ? kGripOrderThree[Rank % 3] : kGripOrder[Rank % kGripCount];
    const auto Open = [&](int G) { return !H.GetCarriers()[G].IsActive() && IsReachable(M, G); };
    // Pegangan kosong yang terdekat dari pemain sungguhan disisakan untuk pemain itu, juga selagi ia terjatuh.
    std::uint32_t Reserved = 0;
    int Coming = 0;
    for (const MatchPlayer& O : M.GetPlayers())
    {
        if (!O.IsActive() || O.Id == Id || O.Role != PlayerRole::Carrier || O.Mode == PlayerMode::Carrying || !((Humans >> O.Id) & 1u)) { continue; }
        double Best = kYieldRange;
        int Nearest = -1;
        for (int G = 0; G < kGripCount; ++G)
        {
            if (!Open(G)) { continue; }
            const double Dist = (H.WorldPoint(HouseCarryingSystem::GripLocal(G, H.GetTuning())) - O.Pos).Length2D();
            if (Dist < Best) { Best = Dist; Nearest = G; }
        }
        if (Nearest >= 0) { Reserved |= 1u << Nearest; ++Coming; }
    }
    // Tanpa pemimpin, orang terakhir mengisi celah yang membuat rumah seimbang bila tempat biasanya terpakai atau tidak cocok lagi.
    if (Leader.Present == 0)
    {
        const std::uint32_t Held = ReadHolders(M, 0u).All;
        if (CountBits(Held) == Total - 1 && Total >= 3)
        {
            const std::uint32_t Best = BestFormation(M, Held, Total);
            const bool bFits = Open(Grip) && kLopsided * WorstShare(H, Held | (1u << Grip)) <= WorstShare(H, Best);
            for (int G = 0; G < kGripCount && Best && !bFits; ++G) { if ((Best & ~Held) & (1u << G)) { Grip = G; } }
        }
    }
    // Semua pengangkat manusia sudah memegang atau hampir memegang: bot mengisi sisa formasi yang paling seimbang terhadap mereka.
    if (Leader.Present > 0 && Leader.Holding + Coming == Leader.Present)
    {
        const Holders Now = ReadHolders(M, Humans);
        std::uint32_t Empty = BestFormation(M, Now.Human | Reserved, Now.Carriers) & ~(Now.All | Reserved);
        int Before = 0;
        for (const MatchPlayer& O : M.GetPlayers()) { Before += O.IsActive() && O.Id < Id && O.Role == PlayerRole::Carrier && O.Mode == PlayerMode::Free && !((Humans >> O.Id) & 1u) ? 1 : 0; }
        for (; Before > 0 && Empty; --Before) { Empty &= Empty - 1; }
        for (int G = 0; G < kGripCount; ++G) { if (Empty & (1u << G)) { Grip = G; break; } }
    }
    const auto Usable = [&](int G) { return !((Reserved >> G) & 1u) && Open(G); };
    for (int I = 0; I < kGripCount && !Usable(Grip); ++I) { Grip = kGripOrder[I]; }
    // Pegangan yang sama tidak kunjung tercapai, misalnya karena sisinya terlalu dekat ke tepi titian: ambil yang terdekat saja.
    // Yang membuat rumah berat sebelah dihindari dulu, karena akan segera dilepas lagi. Bila yang seimbang pun tidak tercapai, apa saja boleh.
    if (LostTime > kLost)
    {
        const std::uint32_t Held = ReadHolders(M, 0u).All;
        const double Even = WorstShare(H, BestFormation(M, Held, Total));
        double Least = 1e9;
        for (int G = 0; G < kGripCount; ++G)
        {
            if (!Usable(G)) { continue; }
            const bool bLopsided = LostTime < 2.0 * kLost && Total >= 3 && kLopsided * WorstShare(H, BestFormation(M, Held | (1u << G), Total)) > Even;
            const double Dist = (H.WorldPoint(HouseCarryingSystem::GripLocal(G, H.GetTuning())) - P->Pos).Length2D() + (bLopsided ? 1e3 : 0.0);
            if (Dist < Least) { Least = Dist; Grip = G; }
        }
    }
    if (!Usable(Grip)) { return Out; }

    const Vec3 L = HouseCarryingSystem::GripLocal(Grip, H.GetTuning());
    const Vec3 Target = H.WorldPoint(L);
    const Vec3 Way = WalkAround(M, P->Pos, L);
    Vec3 D = ClampLength({Way.X - P->Pos.X, Way.Y - P->Pos.Y, 0.0}, 1.0);
    // Di titian, langkahnya ditarik masuk supaya tidak menginjak tepi saat menyusuri rumah yang letaknya miring.
    const LevelMap& Map = M.GetLevel();
    if (const double Half = Map.DeckHalf(P->Pos.X + 0.5 * D.X); Half > 0.0)
    {
        const double Mid = Map.DeckMid(P->Pos.X + 0.5 * D.X), Edge = Half - 0.3;
        D.Y = (Clamp(P->Pos.Y + 0.5 * D.Y, Mid - Edge, Mid + Edge) - P->Pos.Y) * 2.0;
    }
    Out.Input.Move = ClampLength(D, 1.0);
    if ((Target - P->Pos).Length2D() < 1.4) { Out.Grab = Grip; }
    Out.Input.bInteract = M.GetPhase() == MatchPhase::Broken;
    return Out;
}

// Mengikuti pengangkat manusia: arah, laju, putaran, angkat, dan kuda-kudanya. Bot hanya menambah keseimbangan.
BotCommand Bot::Follow(const MatchSim& M, const Lead& L, std::uint32_t Humans)
{
    BotCommand Out;
    const HouseCarryingSystem& H = M.GetHouse();
    const HouseState& S = H.GetState();
    const CarryTuning& T = H.GetTuning();
    const int Grip = H.GripOf(Id);
    Out.Input.Lift = -1.0;
    Out.Input.bInteract = M.GetPhase() == MatchPhase::Broken;
    if (Out.Input.bInteract) { return Out; }
    const bool bGrounded = S.PostsOnGround >= 3; // di tanah tidak rata, rumah bisa bertumpu pada tiga tiang saja

    if (L.Holding == 0)
    {
        // Pemimpin terjatuh: tahan rumah di tempat sampai ia sempat kembali. Pemimpin pergi: turunkan dan tunggu.
        HoldTime = L.Down > 0 ? 4.0 : HoldTime - Lerp(0.35, 0.10, Skill);
        if (HoldTime > 0.0 && !bGrounded) { Out.Input.Lift = 0.0; Out.Input.bBrace = true; }
        return Out;
    }
    HoldTime = 0.0;
    const Holders Now = ReadHolders(M, Humans);
    if (bGrounded && L.Holding == L.Present)
    {
        const std::uint32_t Best = BestFormation(M, Now.Human, Now.Carriers);
        const bool bGoodEnough = CountBits(Now.All) >= Now.Carriers && WorstShare(H, Now.All) < (bSettled ? 1.0 / kLopsided : 1.12) * WorstShare(H, Best);
        if (Best && !bGoodEnough && !((Best >> Grip) & 1u)) { Out.bRelease = true; return Out; }
    }
    const bool bCallout = M.GetCalloutTime() > 0.0;
    if (L.Want.Lift < -0.5 && !bCallout) { WaitTime = 0.0; return Out; }
    // Tunggu rekan yang masih berjalan ke pegangannya, supaya rumah tidak terangkat sebelah.
    WaitTime = bGrounded && CountBits(Now.All) < Now.Carriers ? WaitTime + Lerp(0.35, 0.10, Skill) : 0.0;
    if (WaitTime > 0.0 && WaitTime < 5.0) { return Out; }

    Vec3 Go = L.Want.Move;
    // Rekan yang melihat rintangan tidak ikut mendorong ke arahnya. Pemimpin tetap bisa memaksa.
    const Quat Yaw = Quat::FromYaw(S.Rot.Yaw());
    for (const Obstacle& O : M.GetLevel().GetObstacles())
    {
        const Vec3 Rel = Yaw.Unrotate({O.Base.X - S.Pos.X, O.Base.Y - S.Pos.Y, 0.0});
        if (O.Height <= 0.0 || std::fabs(Rel.X) > T.HalfExtents.X + 3.0 || std::fabs(Rel.Y) > T.HalfExtents.Y + 3.0) { continue; }
        Vec3 Away = Vec3{Clamp(Rel.X, -T.HalfExtents.X, T.HalfExtents.X), Clamp(Rel.Y, -T.HalfExtents.Y, T.HalfExtents.Y), 0.0} - Vec3{Rel.X, Rel.Y, 0.0};
        const double Dist = Away.Length2D(), Gap = Dist - O.Radius;
        if (Dist < 1e-6 || Gap > 1.0) { continue; }
        Away = Yaw.Rotate(Away * (1.0 / Dist));
        const double Into = -Dot(Go, Away);
        if (Into > 0.0) { Go += Away * (Into * Clamp(1.1 - Gap, 0.0, 1.0)); }
    }
    if (const double Half = M.GetLevel().DeckHalf(S.Pos.X); Half > 0.0)
    {
        const double Off = S.Pos.Y - M.GetLevel().DeckMid(S.Pos.X), Over = std::fabs(Off) - (0.5 * Half - 1.25), Out1 = Off > 0.0 ? 1.0 : -1.0;
        if (Over > 0.0) { Go.Y = Out1 * std::min(Go.Y * Out1, 0.0) - Out1 * std::min(0.35, Over * 0.8); }
    }

    // Tanpa perintah putar, rumah dihadapkan pelan ke arah jalan. Kuda-kuda berarti teliti: hadapnya tidak diubah.
    double Spin = L.Want.Turn * T.TurnRate;
    const Vec3 Facing = Yaw.Rotate({1.0, 0.0, 0.0});
    const double Along = Dot(Go, Facing), Pace = Go.Length2D();
    const double ToGoal = M.DistanceToGoal();
    if (std::fabs(L.Want.Turn) < 0.1 && ToGoal < 2.2 && Pace < 0.2)
    {
        // Di atas umpak, tim merapikan letak rumah sendiri begitu pemimpin berhenti mendorong.
        const Vec3 Left = M.GetLevel().GoalPosition() - S.Pos;
        Go = ClampLength(Vec3{Left.X, Left.Y, 0.0} * 0.5, 0.3);
        Spin = Clamp(-WrapAngle(S.Rot.Yaw()) * 0.8, -0.25, 0.25);
    }
    else if (std::fabs(L.Want.Turn) < 0.1 && !L.Want.bBrace && Pace > 0.4 && Along > 0.5 * Pace)
    {
        const double Want = ToGoal < 3.0 ? 0.0 : std::atan2(Go.Y, Go.X);
        Spin = Clamp(WrapAngle(Want - S.Rot.Yaw()) * 0.8, -0.3, 0.3);
    }

    const Carrier& Self = H.GetCarriers()[static_cast<size_t>(Grip)];
    Out.Input.bBrace = L.Want.bBrace || S.Balance == BalanceState::Critical || Self.SlipMeter > Lerp(0.95, 0.45, Skill) || BoltNear(M, M.FindPlayer(Id)->Pos);
    Out.Input.Move = ClampLength(Go + Noise * std::min(1.0, Pace + 0.2), 1.0);
    Out.Input.Turn = Clamp(Spin / T.TurnRate, -1.0, 1.0);

    // Angkat seirama pemimpin, lalu sisi yang lebih rendah menambah sedikit.
    const double Low = -(S.Rot.Rotate(HouseCarryingSystem::GripLocal(Grip, T)).Z - T.GripZ);
    const double Base = bCallout ? 1.0 : std::max(L.Want.Lift, S.PostsOnGround > 0 ? 0.4 : 0.0);
    Out.Input.Lift = Clamp(Base + Low * 2.5 * Skill + Noise.X * 0.4, -0.6, 1.0);
    return Out;
}

BotCommand Bot::ThinkCarrier(const MatchSim& M, const Lead& L, std::uint32_t Humans)
{
    if (L.Present > 0) { return Follow(M, L, Humans); }
    BotCommand Out;
    const HouseCarryingSystem& H = M.GetHouse();
    const HouseState& S = H.GetState();
    Out.Input.bInteract = M.GetPhase() == MatchPhase::Broken;

    int Wanted = 0;
    double MinStamina = 1.0;
    for (const MatchPlayer& P : M.GetPlayers()) { Wanted += (P.IsActive() && P.Role == PlayerRole::Carrier) ? 1 : 0; }
    for (const Carrier& C : H.GetCarriers()) { if (C.IsActive()) { MinStamina = std::min(MinStamina, C.Stamina); } }
    // Tunggu teman, tetapi tidak selamanya bila tiga orang sudah cukup untuk mengangkat.
    WaitTime = H.NumCarriers() >= Wanted ? 0.0 : WaitTime + Lerp(0.35, 0.10, Skill);
    const bool bAllHere = H.NumCarriers() >= Wanted || (WaitTime > 10.0 && H.NumCarriers() >= 3);
    if (MinStamina < 0.18) { bResting = true; }
    if (MinStamina > 0.85) { bResting = false; }
    // Rekan yang kembali setelah terpeleset bisa memegang sisi yang salah. Turunkan rumah dulu, lalu ia pindah.
    if (H.NumCarriers() >= Wanted && (S.PostsOnGround >= 3 || S.Balance != BalanceState::Stable))
    {
        const int Wrong = Misplaced(M, Wanted);
        if (Wrong >= 0 && S.PostsOnGround < 3) { bResting = true; }
        else if (Wrong >= 0 && Wrong == H.GripOf(Id)) { Out.Input.Lift = -1.0; Out.bRelease = true; return Out; }
    }

    const Vec3 Goal = M.GetLevel().GoalPosition();
    const double ToGoal = Goal.X - S.Pos.X;
    const bool bAtGoal = M.DistanceToGoal() < 0.45 && std::fabs(S.Rot.Yaw()) < DegToRad(7);
    if (!bAllHere || bResting || bAtGoal || M.GetPhase() == MatchPhase::Broken)
    {
        Out.Input.Lift = -1.0;
        return Out;
    }

    if (H.SnaggedPost() >= 0) { Out.Input.Lift = 1.0; Out.bCallout = Rng.Unit() < 0.05; return Out; }
    if (M.GetCalloutTime() > 0.0) { Out.Input.Lift = 1.0; }

    // Kecepatan rumah yang diinginkan, lalu ubah ke gerakan titik pegangan bot ini.
    const double Ahead = Clamp(ToGoal, -2.0, 3.5);
    const double TX = S.Pos.X + Ahead;
    Vec3 Dir{Ahead, (ToGoal > 3.5 ? M.GetLevel().DeckMid(TX) : Goal.Y) - S.Pos.Y, 0.0};
    double Pace = ToGoal > 3.5 ? 1.0 : Clamp(Dir.Length2D() / 1.5, 0.15, 1.0);

    // Hindari rintangan sementara (gerobak) dengan bergeser ke sisi berlawanan.
    const std::vector<Obstacle>& Obs = M.GetLevel().GetObstacles();
    for (const Obstacle& O : Obs)
    {
        const double DX = O.Base.X - S.Pos.X, Off = O.Base.Y - M.GetLevel().PathY(O.Base.X);
        const double Shift = O.Kind == ObstacleKind::Buffalo ? 1.7 : 1.1;
        if (O.Height > 0.0 && std::fabs(Off) < 3.0 && DX > -4.0 && DX < 8.0) { Dir.Y += Off > 0 ? -Shift : Shift; Pace = std::min(Pace, 0.7); }
    }
    for (const Puddle& W : M.GetLevel().Def().Puddles)
    {
        const double DX = W.X - S.Pos.X;
        if (DX > -4.5 && DX < 8.0) { Dir.Y += W.Offset > 0 ? -1.4 : 1.4; }
    }
    const TerrainSample Here = M.GetLevel().Sample(S.Pos.X, S.Pos.Y);
    Dir.Y -= 0.6 * Here.Current.Y; // lawan lumpur, arus, dan ombak
    // Menepi dari jalur batu begitu diperingatkan, dan dari tanda jatuhnya kelapa.
    const ActiveEvent& Now = M.GetDirector().Current();
    const Obstacle* Stone = M.GetCart();
    if (Now.Type == EventType::Boulder && (!Now.bStarted || (Stone && std::fabs(Stone->Base.X - S.Pos.X) < 30.0))) { Dir.Y -= 1.5 * Now.Side; Pace = std::min(Pace, 0.8); }
    const Hazard& F = M.GetHazard();
    if (F.IsActive() && F.Kind == HazardKind::Coconut && std::fabs(F.Pos.X - S.Pos.X) < 5.0) { Dir.Y += F.Pos.Y > S.Pos.Y ? -2.5 : 2.5; }
    for (int I = 0; I < M.GetLevel().NumHerd(); ++I)
    {
        const double DX = M.GetLevel().HerdAt(I).Base.X - S.Pos.X;
        if (M.GetLevel().GetHerdAway(I) <= 0.0 && DX > 0.0 && DX < MatchSim::kShooRange) { Out.bCallout = Rng.Unit() < 0.04; }
    }
    Dir *= 1.0 / std::max(0.05, Dir.Length2D());
    if (M.GetLevel().DeckHalf(S.Pos.X) > 0.0) { Pace = std::min(Pace, 0.72); }
    if (S.Balance == BalanceState::Critical) { Pace *= 0.2; Out.Input.bBrace = true; }
    else if (S.Balance == BalanceState::Unsteady) { Pace *= 0.6; }
    // Rumah yang mulai oleng ditenangkan dulu dengan melambat.
    if (S.Sway > 0.55) { bCalming = true; }
    if (S.Sway < 0.2) { bCalming = false; }
    if (bCalming) { Pace = std::min(Pace, 0.72); }
    const Carrier& Self = H.GetCarriers()[H.GripOf(Id)];
    if (Self.SlipMeter > Lerp(0.95, 0.45, Skill)) { Out.Input.bBrace = true; Pace *= 0.6; }
    const EventType E = M.GetDirector().Current().Type;
    if (E == EventType::Chicken || E == EventType::Ducks || E == EventType::Gust || BoltNear(M, M.FindPlayer(Id)->Pos)) { Out.Input.bBrace = true; }
    if (std::fabs(M.GetWind()) > 420.0) { Out.Input.bBrace = true; } // tahan embusan yang paling kencang

    const double YawGoal = ToGoal > 3.5 ? M.GetLevel().PathYaw(S.Pos.X + 1.0) : 0.0;
    const double Spin = Clamp(WrapAngle(YawGoal - S.Rot.Yaw()) * 0.8, -0.35, 0.35);
    const Vec3 Arm = S.Rot.Rotate(HouseCarryingSystem::GripLocal(H.GripOf(Id), H.GetTuning()));
    Out.Input.Move = ClampLength(Dir * Pace + Vec3{-Arm.Y, Arm.X, 0.0} * (Spin / H.GetTuning().WalkSpeed) + Noise, 1.0);

    // Bantu meratakan: sisi yang lebih rendah mengangkat sedikit.
    const double Low = -(S.Rot.Rotate(Arm * 0.0 + HouseCarryingSystem::GripLocal(H.GripOf(Id), H.GetTuning())).Z - H.GetTuning().GripZ);
    Out.Input.Lift = Clamp(Out.Input.Lift + Low * 2.5 * Skill + Noise.X * 0.4, -0.6, 1.0);
    if (S.PostsOnGround > 0) { Out.Input.Lift = std::max(Out.Input.Lift, 0.8); }
    if (M.GetLevel().RootNear(S.Pos.X, 4.0) >= 0) { Out.Input.Lift = std::max(Out.Input.Lift, 0.9); } // tiang harus lewat di atas akar
    return Out;
}

BotCommand Bot::ThinkGuard(const MatchSim& M)
{
    BotCommand Out;
    const HouseInteriorSystem& I = M.GetInterior();
    const Vec3 Me = I.GetGuard().Motion.Pos;
    Vec3 Target = I.GetGrandma().Pos;
    double Best = I.GetGrandma().Pose == GrandmaPose::OnFloor ? 60.0 : (I.GetGrandma().Pose == GrandmaPose::Slipping ? 55.0 : (I.GetGrandma().Composure < 65.0 ? 30.0 : 5.0));
    if (I.IsOnFire()) { Best = 100.0; Target = I.GetItems()[1].Pos; }
    for (int K = 0; K < kItemCount; ++K)
    {
        const Item& T = I.GetItems()[K];
        double Need = 0.0;
        if (T.State == ItemState::Tipping) { Need = 50.0 + T.Tip * 20.0; }
        else if (T.State == ItemState::Fallen) { Need = K == 1 ? 90.0 : 40.0; }
        else if (I.GetLean().Length2D() > 0.10) { Need = 0.4 * GetItemDef(K).Value; }
        Need -= (T.Pos - Me).Length2D() * 3.0;
        if (Need > Best) { Best = Need; Target = T.Pos; }
    }
    const Vec3 D = Target - Me;
    const double Dist = D.Length2D();
    Out.Input.bInteract = Dist < 0.85;
    // Gerak kecil ke arah target menjaga arah hadap tetap benar.
    Out.Input.Move = ClampLength(D * (Dist < 0.85 ? 0.25 : 2.0), 1.0);
    return Out;
}
} // namespace PRSim
