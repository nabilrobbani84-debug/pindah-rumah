// Matematika minimal untuk inti simulasi. Satuan SI, Z ke atas, sumbu sama dengan Unreal (X depan, Y kanan).
// Rumus rotasi dan cross product identik secara aljabar dengan FQuat/FVector, jadi komponen bisa disalin langsung.
#pragma once

#include <algorithm>
#include <cmath>

#ifdef PRSIMCORE_API
#include "HAL/Platform.h" // UBT mengisi makro ini dengan DLLEXPORT/DLLIMPORT, yang didefinisikan di sini
#else
#define PRSIMCORE_API
#endif

namespace PRSim
{
constexpr double kPi = 3.14159265358979323846;
constexpr double kGravity = 9.81;

inline double Clamp(double V, double Lo, double Hi) { return V < Lo ? Lo : (V > Hi ? Hi : V); }
inline double Lerp(double A, double B, double T) { return A + (B - A) * T; }
inline double DegToRad(double D) { return D * kPi / 180.0; }
inline double RadToDeg(double R) { return R * 180.0 / kPi; }
inline double SmoothStep(double A, double B, double X)
{
    const double T = Clamp((X - A) / (B - A), 0.0, 1.0);
    return T * T * (3.0 - 2.0 * T);
}
inline double WrapAngle(double R)
{
    while (R > kPi) { R -= 2.0 * kPi; }
    while (R < -kPi) { R += 2.0 * kPi; }
    return R;
}

struct Vec3
{
    double X = 0.0, Y = 0.0, Z = 0.0;

    Vec3() = default;
    Vec3(double InX, double InY, double InZ) : X(InX), Y(InY), Z(InZ) {}

    Vec3 operator+(const Vec3& O) const { return {X + O.X, Y + O.Y, Z + O.Z}; }
    Vec3 operator-(const Vec3& O) const { return {X - O.X, Y - O.Y, Z - O.Z}; }
    Vec3 operator-() const { return {-X, -Y, -Z}; }
    Vec3 operator*(double S) const { return {X * S, Y * S, Z * S}; }
    Vec3& operator+=(const Vec3& O) { X += O.X; Y += O.Y; Z += O.Z; return *this; }
    Vec3& operator-=(const Vec3& O) { X -= O.X; Y -= O.Y; Z -= O.Z; return *this; }
    Vec3& operator*=(double S) { X *= S; Y *= S; Z *= S; return *this; }

    double Length() const { return std::sqrt(X * X + Y * Y + Z * Z); }
    double Length2D() const { return std::sqrt(X * X + Y * Y); }
    bool IsFinite() const { return std::isfinite(X) && std::isfinite(Y) && std::isfinite(Z); }
};

inline double Dot(const Vec3& A, const Vec3& B) { return A.X * B.X + A.Y * B.Y + A.Z * B.Z; }
inline Vec3 Cross(const Vec3& A, const Vec3& B)
{
    return {A.Y * B.Z - A.Z * B.Y, A.Z * B.X - A.X * B.Z, A.X * B.Y - A.Y * B.X};
}
inline Vec3 LerpVec(const Vec3& A, const Vec3& B, double T) { return A + (B - A) * T; }
inline Vec3 ClampLength(const Vec3& V, double MaxLen)
{
    const double L = V.Length();
    return (L > MaxLen && L > 1e-12) ? V * (MaxLen / L) : V;
}

struct Quat
{
    double W = 1.0, X = 0.0, Y = 0.0, Z = 0.0;

    static Quat FromAxisAngle(const Vec3& UnitAxis, double Radians)
    {
        const double S = std::sin(Radians * 0.5);
        return {std::cos(Radians * 0.5), UnitAxis.X * S, UnitAxis.Y * S, UnitAxis.Z * S};
    }
    static Quat FromYaw(double Radians) { return FromAxisAngle({0.0, 0.0, 1.0}, Radians); }

    Quat operator*(const Quat& O) const
    {
        return {W * O.W - X * O.X - Y * O.Y - Z * O.Z, W * O.X + X * O.W + Y * O.Z - Z * O.Y,
                W * O.Y - X * O.Z + Y * O.W + Z * O.X, W * O.Z + X * O.Y - Y * O.X + Z * O.W};
    }
    Quat Conjugate() const { return {W, -X, -Y, -Z}; }
    Quat Normalized() const
    {
        const double L = std::sqrt(W * W + X * X + Y * Y + Z * Z);
        return L > 1e-12 ? Quat{W / L, X / L, Y / L, Z / L} : Quat{};
    }
    Vec3 Rotate(const Vec3& V) const
    {
        const Vec3 Q{X, Y, Z};
        const Vec3 T = Cross(Q, V) * 2.0;
        return V + T * W + Cross(Q, T);
    }
    Vec3 Unrotate(const Vec3& V) const { return Conjugate().Rotate(V); }
    double Yaw() const { return std::atan2(2.0 * (W * Z + X * Y), 1.0 - 2.0 * (Y * Y + Z * Z)); }
    // Sudut antara sumbu atas rumah dan vertikal dunia.
    double Tilt() const { return std::acos(Clamp(1.0 - 2.0 * (X * X + Y * Y), -1.0, 1.0)); }
};

inline Quat Nlerp(const Quat& A, Quat B, double T)
{
    if (A.W * B.W + A.X * B.X + A.Y * B.Y + A.Z * B.Z < 0.0) { B = {-B.W, -B.X, -B.Y, -B.Z}; }
    return Quat{Lerp(A.W, B.W, T), Lerp(A.X, B.X, T), Lerp(A.Y, B.Y, T), Lerp(A.Z, B.Z, T)}.Normalized();
}
} // namespace PRSim
