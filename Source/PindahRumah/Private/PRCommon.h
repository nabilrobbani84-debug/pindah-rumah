// Jembatan kecil antara satuan inti (meter) dan Unreal (sentimeter), plus teks terlokalisasi.
#pragma once

#include "CoreMinimal.h"

#include "PRSim/PRMath.h"

DECLARE_LOG_CATEGORY_EXTERN(LogPindahRumah, Log, All);

namespace PR
{
constexpr double kCm = 100.0;
inline FVector ToCm(const PRSim::Vec3& V) { return FVector(V.X * kCm, V.Y * kCm, V.Z * kCm); }
inline PRSim::Vec3 ToM(const FVector& V) { return PRSim::Vec3(V.X / kCm, V.Y / kCm, V.Z / kCm); }
inline FQuat ToUE(const PRSim::Quat& Q) { return FQuat(Q.X, Q.Y, Q.Z, Q.W); }
inline FTransform ToTransform(const PRSim::Vec3& P, const PRSim::Quat& Q) { return FTransform(ToUE(Q), ToCm(P)); }

// Semua teks yang dilihat pemain lewat sini. Sumbernya Content/Strings/PR_<bahasa>.csv.
FText Text(const FString& Key);
void RegisterStringTables();

// Warna status juga selalu ditemani bentuk atau teks, jadi palet ini hanya penguat.
FLinearColor GoodColor();
FLinearColor WarnColor();
FLinearColor BadColor();
}
