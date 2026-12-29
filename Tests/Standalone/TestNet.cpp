#include <map>
#include "PRSim/PRBots.h"
#include "PRSim/PRNet.h"
#include "PRSim/PRSession.h"
#include "TestFramework.h"

using namespace PRSim;

namespace
{
// Jalur satu arah dengan latensi, jitter, kehilangan paket, dan urutan acak.
struct LossyLink
{
    double Latency, Jitter, Loss; Random Rng; std::multimap<double, std::vector<std::uint8_t>> Queue; size_t Bytes = 0, Sent = 0;
    LossyLink(double L, double J, double P, std::uint64_t S) : Latency(L), Jitter(J), Loss(P), Rng(S) {}
    void Send(double Now, const std::vector<std::uint8_t>& B) { Bytes += B.size(); ++Sent; if (Rng.Unit() >= Loss) { Queue.emplace(Now + Latency + Rng.Range(0, Jitter), B); } }
    template <typename F> void Receive(double Now, F&& Fn) { while (!Queue.empty() && Queue.begin()->first <= Now) { Fn(Queue.begin()->second); Queue.erase(Queue.begin()); } }
};
struct InputPacket { PlayerInput In; };
std::vector<std::uint8_t> Pack(const PlayerInput& I)
{
    const auto Q = [](double V) { return static_cast<std::uint8_t>(std::lround((Clamp(V, -1, 1) + 1) * 127.5)); };
    return {Q(I.Move.X), Q(I.Move.Y), Q(I.Lift), static_cast<std::uint8_t>(I.bBrace | I.bInteract << 1 | I.bPush << 2)};
}
PlayerInput Unpack(const std::vector<std::uint8_t>& B)
{
    PlayerInput I; I.Move = {B[0] / 127.5 - 1, B[1] / 127.5 - 1, 0}; I.Lift = B[2] / 127.5 - 1; I.bBrace = B[3] & 1; I.bInteract = B[3] & 2; I.bPush = B[3] & 4; return I;
}

struct NetResult { bool bDone = false; double MaxErr = 0, MaxStep = 0, KBps = 0, AvgBytes = 0; bool bAgree = true; };
// Server otoritatif + N klien: input naik lewat jalur lossy, snapshot turun 20 Hz, tiap klien merender sendiri.
NetResult RunNet(int N, double Latency, double Loss, std::uint64_t Seed, double DropAt = -1)
{
    NetResult Out; Session Lobby;
    for (int I = 0; I < N; ++I) { Lobby.Join("Pemain" + std::to_string(I), "token" + std::to_string(I)); Lobby.SetReady(I, true); }
    EXPECT_TRUE(Lobby.RequestStart(0)); while (!Lobby.Step(1.0 / 60)) {}
    MatchConfig C; C.Seed = Seed; MatchSim Server(C); std::vector<Bot> Bots; std::vector<LossyLink> Up, Down; std::vector<InterpolationBuffer> View; std::vector<Vec3> LastPos(N); std::vector<bool> HasLast(N);
    for (int I = 0; I < N; ++I)
    {
        Server.AddPlayer(I, Lobby.GetSlots()[I].Role); Bots.emplace_back(I, 0.8, Seed);
        Up.emplace_back(Latency, 0.02, Loss, Seed * 100 + I); Down.emplace_back(Latency, 0.02, Loss, Seed * 200 + I); View.emplace_back(0.13);
    }
    std::map<unsigned, HouseState> History; double Now = 0; int Gone = -1;
    for (; Now < 1200 && Server.GetPhase() != MatchPhase::Finished; Now += 1.0 / 60)
    {
        if (DropAt > 0 && Gone < 0 && Now >= DropAt) { Gone = 1; Lobby.Disconnect(1); }
        if (Gone == 1 && Now >= DropAt + 20) { const JoinResult J = Lobby.Join("Siapa", "token1"); EXPECT_TRUE(J.bReconnected && J.Slot == 1); Gone = 99; }
        Lobby.Step(1.0 / 60);
        for (int I = 0; I < N; ++I)
        {
            // Bot berpikir memakai keadaan server, tetapi perintahnya tetap menempuh jalur lossy.
            const BotCommand K = Bots[I].Think(1.0 / 60, Server);
            if (Lobby.GetSlots()[I].bConnected) { Up[I].Send(Now, Pack(K.Input)); Up[I].Receive(Now, [&](const auto& B) { Server.SetInput(I, Unpack(B)); }); }
            else { Server.SetInput(I, K.Input); } // bot pengganti di server
            if (K.Grab >= 0) { Server.RequestGrab(I, K.Grab); } if (K.bCallout) { Server.RequestCallout(I); }
        }
        Server.Step(1.0 / 60); History[Server.GetTick()] = Server.GetHouse().GetState(); if (History.size() > 120) { History.erase(History.begin()); }
        if (Server.GetTick() % 3 == 0) { const auto B = EncodeSnapshot(CaptureSnapshot(Server)); for (int I = 0; I < N; ++I) { if (Lobby.GetSlots()[I].bConnected) { Down[I].Send(Now, B); } } }
        for (int I = 0; I < N; ++I)
        {
            if (!Lobby.GetSlots()[I].bConnected) { HasLast[I] = false; continue; }
            Down[I].Receive(Now, [&](const auto& B) { Snapshot S; EXPECT_TRUE(DecodeSnapshot(B, S)); View[I].Push(S, Now); });
            Snapshot V; if (!View[I].Sample(Now, V) || Now < 2) { continue; }
            // Galat terhadap keadaan server pada saat yang sedang ditampilkan (terdekat dalam riwayat).
            double Err = 1e9; for (const auto& H : History) { Err = std::min(Err, (H.second.Pos - V.Pos).Length()); }
            Out.MaxErr = std::max(Out.MaxErr, Err);
            if (HasLast[I] && Now > 3) { Out.MaxStep = std::max(Out.MaxStep, (V.Pos - LastPos[I]).Length()); } LastPos[I] = V.Pos; HasLast[I] = true;
        }
    }
    Out.bDone = Server.GetPhase() == MatchPhase::Finished;
    // Setelah selesai, seluruh klien harus melihat hasil akhir yang sama.
    const auto Final = EncodeSnapshot(CaptureSnapshot(Server));
    for (int I = 0; I < N; ++I) { Snapshot S; Out.bAgree &= DecodeSnapshot(Final, S) && S.Phase == MatchPhase::Finished; }
    Out.KBps = Down[0].Bytes / Now / 1024; Out.AvgBytes = double(Down[0].Bytes) / Down[0].Sent; return Out;
}
}

PR_TEST(Net_SnapshotBolakBalikDalamToleransi)
{
    MatchConfig C; MatchSim M(C); std::vector<Bot> B; for (int I = 0; I < 8; ++I) { M.AddPlayer(I, I == 7 ? PlayerRole::Guard : PlayerRole::Carrier); B.emplace_back(I, 0.5, 1); }
    for (int T = 0; T < 60 * 60; ++T)
    {
        for (int I = 0; I < 8; ++I) { const BotCommand K = B[I].Think(1.0 / 60, M); M.SetInput(I, K.Input); if (K.Grab >= 0) { M.RequestGrab(I, K.Grab); } } M.Step(1.0 / 60);
        if (T % 30) { continue; }
        const Snapshot A = CaptureSnapshot(M); Snapshot D; EXPECT_TRUE(DecodeSnapshot(EncodeSnapshot(A), D));
        EXPECT_LT((A.Pos - D.Pos).Length(), 0.012); EXPECT_LT((A.Rot.Rotate({3, 2, 1}) - D.Rot.Rotate({3, 2, 1})).Length(), 0.005); EXPECT_NEAR(A.Integrity, D.Integrity, 0.1);
        for (int I = 0; I < kItemCount; ++I) { EXPECT_NEAR(A.Items[I].X, D.Items[I].X, 0.01); EXPECT_NEAR(A.Items[I].Tip, D.Items[I].Tip, 0.01); EXPECT_TRUE(A.Items[I].State == D.Items[I].State); }
        for (int I = 0; I < 8; ++I) { EXPECT_TRUE(A.Players[I].Mode == D.Players[I].Mode); }
    }
}
PR_TEST(Net_DataRusakDitolakTanpaCrash)
{
    MatchSim M; const auto Good = EncodeSnapshot(CaptureSnapshot(M)); Snapshot S;
    for (size_t L = 0; L < Good.size(); ++L) { EXPECT_TRUE(!DecodeSnapshot({Good.begin(), Good.begin() + long(L)}, S)); }
    Random R(5); int Accepted = 0;
    for (int I = 0; I < 20000; ++I) { std::vector<std::uint8_t> B(size_t(R.Index(200))); for (auto& X : B) { X = std::uint8_t(R.Next()); } Accepted += DecodeSnapshot(B, S); EXPECT_TRUE(S.Pos.IsFinite()); }
    EXPECT_LT(Accepted, 2000);
}
PR_TEST(Net_InterpolasiUrutanAcakDanDuplikat)
{
    InterpolationBuffer B(0.1); Snapshot S; EXPECT_TRUE(!B.Sample(0, S));
    for (const unsigned T : {0u, 6u, 3u, 3u, 9u, 12u}) { Snapshot A; A.Tick = T; A.Pos = {T / 60.0, 0, 0}; A.Vel = {1, 0, 0}; B.Push(A, 0.2 + T / 60.0); }
    EXPECT_TRUE(B.Size() == 5); EXPECT_TRUE(B.Sample(0.4, S)); EXPECT_NEAR(S.Pos.X, 0.1, 0.02); B.Sample(9, S); EXPECT_LT(S.Pos.X, 0.35);
}
// Seperti WebSocket: kiriman selalu urut, dan yang hilang menahan semua di belakangnya seperempat detik.
PR_TEST(Net_JaringanTersendatTidakMelompat)
{
    double Worst[2] = {0.0, 0.0}, Lag = 0.0, Calm = 0.0;
    for (int Steady = 0; Steady < 2; ++Steady)
    {
        InterpolationBuffer B(0.12, 60.0, Steady == 1);
        std::vector<std::pair<double, Snapshot>> Line;
        double Free = 0.0, Last = 0.0;
        for (int Tick = 0; Tick < 60 * 60; ++Tick)
        {
            const double Now = Tick / 60.0;
            if (Tick % 3 == 0)
            {
                Snapshot A; A.Tick = static_cast<std::uint32_t>(Tick); A.Pos = {1.5 * Now, 0, 0}; A.Vel = {1.5, 0, 0};
                Free = std::max(Free, Now + 0.06 + (Tick % 90 == 0 && Now < 40.0 ? 0.25 : 0.0));
                Line.push_back({Free, A});
            }
            while (!Line.empty() && Line.front().first <= Now) { B.Push(Line.front().second, Now); Line.erase(Line.begin()); }
            Snapshot Out;
            if (!B.Sample(Now, Out)) { continue; }
            if (Now > 3.0) { Worst[Steady] = std::max(Worst[Steady], std::fabs(Out.Pos.X - Last)); EXPECT_TRUE(Out.Pos.X >= Last - 1e-9); }
            if (Steady && Now > 3.0) { Lag = std::max(Lag, Now - Out.Pos.X / 1.5); }
            if (Steady && Now > 55.0) { Calm = std::max(Calm, Now - Out.Pos.X / 1.5); }
            Last = Out.Pos.X;
        }
    }
    std::printf("    lompatan %.3f m, dulu %.3f m; tertinggal paling banyak %.2f dtk, %.2f dtk setelah tenang\n", Worst[1], Worst[0], Lag, Calm);
    EXPECT_LT(Worst[1], 0.034); // berjalan biasa 0,025 m per frame
    EXPECT_LT(Worst[1] * 2.0, Worst[0]);
    EXPECT_LT(Lag, 0.5);
    EXPECT_LT(Calm, 0.25);
}
PR_TEST(NetEmpat_KlienLatensi80Loss5) { const NetResult R = RunNet(4, 0.04, 0.05, 1); EXPECT_TRUE(R.bDone && R.bAgree); EXPECT_LT(R.MaxErr, 0.08); EXPECT_LT(R.MaxStep, 0.12); std::printf("      %.0f byte/snapshot, %.2f KB/s, galat %.3f m\n", R.AvgBytes, R.KBps, R.MaxErr); }
PR_TEST(NetDelapan_KlienLatensi80Loss5) { const NetResult R = RunNet(8, 0.04, 0.05, 2); EXPECT_TRUE(R.bDone && R.bAgree); EXPECT_LT(R.MaxErr, 0.08); EXPECT_LT(R.MaxStep, 0.12); std::printf("      %.0f byte/snapshot, %.2f KB/s, galat %.3f m\n", R.AvgBytes, R.KBps, R.MaxErr); }
PR_TEST(NetBuruk_KlienLatensi240Loss15) { const NetResult R = RunNet(6, 0.12, 0.15, 3); EXPECT_TRUE(R.bDone && R.bAgree); EXPECT_LT(R.MaxErr, 0.2); std::printf("      galat %.3f m, lompatan/frame %.3f m\n", R.MaxErr, R.MaxStep); }
PR_TEST(NetPutus_SambungUlangDiTengahPertandingan) { const NetResult R = RunNet(5, 0.04, 0.03, 4, 45); EXPECT_TRUE(R.bDone && R.bAgree); }

PR_TEST(Sesi_AlurLobbyLengkap)
{
    Session S; for (int I = 0; I < 3; ++I) { EXPECT_TRUE(S.Join("P" + std::to_string(I), "t" + std::to_string(I)).Slot == I); S.SetReady(I, true); }
    EXPECT_TRUE(!S.RequestStart(0)); S.Join("P3", "t3"); EXPECT_TRUE(!S.RequestStart(0)); EXPECT_TRUE(S.SetWantsGuard(2, true)); S.SetReady(3, true);
    EXPECT_TRUE(!S.RequestStart(1)); EXPECT_TRUE(S.RequestStart(0)); bool bStart = false; for (int I = 0; I < 400; ++I) { bStart |= S.Step(1.0 / 60); }
    EXPECT_TRUE(bStart && S.GetPhase() == SessionPhase::InMatch); int Guards = 0; for (const SessionSlot& T : S.GetSlots()) { Guards += T.bUsed && T.Role == PlayerRole::Guard; }
    EXPECT_TRUE(Guards == 1 && S.GetSlots()[2].Role == PlayerRole::Guard); EXPECT_TRUE(S.Join("Baru", "t9").Error == JoinError::MatchRunning);
}
PR_TEST(Sesi_BotMenjadiPenjagaBilaTidakAdaYangMemintanya)
{
    const auto Guards = [](int TeamSize, bool bWants)
    {
        Session S;
        S.MinPlayersToStart = 1;
        S.TeamSize = TeamSize;
        for (int I = 0; I < 3; ++I) { S.Join("Pemain", "t" + std::to_string(I)); }
        S.SetWantsGuard(1, bWants);
        for (int I = 0; I < 3; ++I) { S.SetReady(I, true); }
        EXPECT_TRUE(S.RequestStart(0));
        while (!S.Step(0.1)) {}
        int Count = 0;
        for (const SessionSlot& P : S.GetSlots()) { Count += P.bUsed && P.Role == PlayerRole::Guard; }
        return Count;
    };
    EXPECT_TRUE(Guards(5, false) == 0); // masih ada tempat untuk bot
    EXPECT_TRUE(Guards(3, false) == 1); // tim penuh orang: salah satu harus menjaga
    EXPECT_TRUE(Guards(0, false) == 1); // tanpa bot
    EXPECT_TRUE(Guards(5, true) == 1);
}
PR_TEST(Sesi_BatasDelapanDanKarakterUnik)
{
    Session S; for (int I = 0; I < 8; ++I) { EXPECT_TRUE(S.Join("P", "t" + std::to_string(I)).Error == JoinError::None); } EXPECT_TRUE(S.Join("P", "t8").Error == JoinError::Full);
    EXPECT_TRUE(!S.SelectCharacter(0, S.GetSlots()[1].Character)); S.Leave(1); EXPECT_TRUE(S.SelectCharacter(0, 1)); EXPECT_TRUE(S.SelectCharacter(0, kCharacterCount - 1) && !S.SelectCharacter(0, kCharacterCount));
}
PR_TEST(Sesi_SambungUlangTokenDanHost)
{
    Session S; for (int I = 0; I < 4; ++I) { S.Join("P", "t" + std::to_string(I)); S.SetReady(I, true); } S.RequestStart(0); while (!S.Step(0.1)) {}
    EXPECT_TRUE(S.Join("Maling", "t0").Error == JoinError::InvalidToken); S.Disconnect(0); EXPECT_TRUE(S.GetSlots()[1].bHost && !S.GetSlots()[0].bHost);
    const JoinResult J = S.Join("P", "t0"); EXPECT_TRUE(J.bReconnected && J.Slot == 0); S.Disconnect(3); for (int I = 0; I < 1300; ++I) { S.Step(0.1); } EXPECT_TRUE(!S.GetSlots()[3].bUsed);
}
PR_TEST(Sesi_NamaDibersihkan)
{
    EXPECT_TRUE(Session::SanitizeName("  Daeng\n\t ") == "Daeng"); EXPECT_TRUE(Session::SanitizeName("\x01\x02 ").empty()); Session S; EXPECT_TRUE(S.Join("   ", "t").Error == JoinError::InvalidName); EXPECT_TRUE(S.Join("A", "").Error == JoinError::InvalidToken);
    const std::string Long = Session::SanitizeName("aaaaaaaaaaaaaaaaaaaaaaa\xC3\xA9zzz"); EXPECT_TRUE(Long.size() == 23);
}
