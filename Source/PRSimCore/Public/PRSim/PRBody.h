// Pose tubuh prosedural: langkah kaki terkunci ke tanah, IK dua tulang untuk tangan dan kaki, jatuh, dan duduk.
// Hanya untuk tampilan. Dipakai pemain, nenek, dan warga; mesh-nya disediakan sisi Unreal.
#pragma once

#include <functional>

#include "PRSim/PRMath.h"

namespace PRSim
{
struct TwoBone { Vec3 Mid; Vec3 End; };
// End = Target bila terjangkau, selain itu titik terjauh ke arah target. Pole menentukan arah tekukan.
PRSIMCORE_API TwoBone SolveTwoBone(const Vec3& Root, const Vec3& Target, const Vec3& Pole, double L1, double L2);

struct BodyInput
{
    Vec3 Root;       // titik di antara kedua kaki, pada permukaan pijakan
    double Yaw = 0.0;
    Vec3 Vel;
    Vec3 Up{0.0, 0.0, 1.0}; // normal lantai; condong mengikuti rumah bagi yang di dalam
    bool bHands = false;
    Vec3 Hands[2];   // 0 kiri, 1 kanan
    double Strain = 0.0; // 0..1, menekuk lutut dan mencondongkan badan
    bool bDown = false;
    bool bSeated = false;
    bool bWave = false;
    bool bCheer = false;  // kedua tangan ke atas sambil melompat kecil
    bool bHammer = false; // memaku: tangan kanan diayun ke depan
    double Droop = 0.0;   // 0..1, badan dan kepala tertunduk
    std::function<double(double, double)> Ground; // tinggi pijakan; kosong berarti bidang datar pada Root.Z
};

struct BodyPose
{
    Vec3 Pelvis, Chest, Neck, Head;
    Vec3 Shoulder[2], Elbow[2], Hand[2], Hip[2], Knee[2], Foot[2];
    double Yaw = 0.0;
};

class PRSIMCORE_API BodySolver
{
public:
    static constexpr double kThigh = 0.44, kShin = 0.46, kUpperArm = 0.30, kForearm = 0.28;

    const BodyPose& Step(double Dt, const BodyInput& In);
    const BodyPose& GetPose() const { return Pose; }
    // Bernilai true hanya pada langkah saat kaki menapak; dipakai suara langkah.
    bool FootLanded() const { return bLanded; }

private:
    struct FootState { Vec3 Planted; Vec3 From; double T = 1.0; };
    BodyPose Pose;
    FootState Feet[2];
    Vec3 LastRoot;
    Vec3 SmoothUp{0.0, 0.0, 1.0};
    double SmoothYaw = 0.0;
    double DownBlend = 0.0;
    double SeatBlend = 0.0;
    double CheerBlend = 0.0, HammerBlend = 0.0, DroopBlend = 0.0;
    double HoldBlend = 0.0;
    Vec3 Held[2]; // letak tangan terakhir di pegangan, terhadap Root
    double Offbeat = 0.0; // supaya orang yang bersorak bersama tidak melompat serempak
    double Clock = 0.0;
    bool bInit = false;
    bool bLanded = false;
};
} // namespace PRSim
