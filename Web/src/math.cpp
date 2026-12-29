// Fungsi matematika untuk versi web. Math milik JavaScript boleh berbeda sedikit antarbrowser, padahal papan peringkat
// menghitung ulang perjalanan pemain di server dan hasilnya harus sama sampai angka terakhir. Di sini hanya dipakai tambah,
// kali, bagi, akar, dan pembulatan, yang hasilnya dijamin sama oleh WebAssembly.
// Koefisien polinom sinus, arkus tangen, eksponen, dan logaritma berasal dari FDLIBM:
//   Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved. Permission to use, copy, modify, and distribute this
//   software is freely granted, provided that this notice is preserved.
// Ketepatannya diuji terhadap pustaka C di Tests/Standalone/TestWebMath.cpp.
#include <cstdint>
#include <cstring>

namespace WebMath
{
constexpr double kNaN = __builtin_nan("");
constexpr double kInf = __builtin_inf();
constexpr double kPi = 3.14159265358979311600, kPiLow = 1.2246467991473531772e-16;

static double Abs(double X) { return __builtin_fabs(X); }
static bool IsBad(double X) { return !(Abs(X) < kInf); } // tak hingga atau bukan angka

double Fmod(double A, double B)
{
    if (IsBad(A) || B != B || B == 0.0) { return kNaN; }
    double Left = Abs(A);
    const double Unit = Abs(B);
    if (Left < Unit) { return A; }
    double Step = Unit;
    while (Step <= Left * 0.5) { Step *= 2.0; }
    for (;; Step *= 0.5) // setiap pengurangan tepat, karena Left selalu di bawah dua kali Step
    {
        if (Left >= Step) { Left -= Step; }
        if (Step == Unit) { return __builtin_copysign(Left, A); }
    }
}

// Sisa X terhadap kelipatan pi/2 terdekat, sebagai dua angka yang dijumlahkan. Hasil: kuadran 0 sampai 3.
static int Reduce(double X, double& High, double& Low)
{
    if (Abs(X) > 1.0e5) { X = Fmod(X, 2.0 * kPi); } // jauh di luar yang dipakai permainan; cukup konsisten
    const double N = __builtin_floor(X * 6.36619772367581382433e-01 + 0.5);
    const double First = X - N * 1.57079632673412561417e+00;
    const double Second = N * 6.07710050630396597660e-11;
    const double Rest = First - Second;
    const double Tail = N * 2.02226624879595063154e-21 - ((First - Rest) - Second);
    High = Rest - Tail;
    Low = (Rest - High) - Tail;
    return static_cast<int>(N - 4.0 * __builtin_floor(N * 0.25));
}
static double SinPart(double X, double Y)
{
    const double Z = X * X, V = Z * X;
    const double R = 8.33333333332248946124e-03 + Z * (-1.98412698298579493134e-04 + Z * (2.75573137070700676789e-06 + Z * (-2.50507602534068634195e-08 + Z * 1.58969099521155010221e-10)));
    return X - ((Z * (0.5 * Y - V * R) - Y) - V * -1.66666666666666324348e-01);
}
static double CosPart(double X, double Y)
{
    const double Z = X * X;
    const double R = Z * (4.16666666666666019037e-02 + Z * (-1.38888888888741095749e-03 + Z * (2.48015872894767294178e-05 + Z * (-2.75573143513906633035e-07 + Z * (2.08757232129817482790e-09 + Z * -1.13596475577881948265e-11)))));
    const double Half = 0.5 * Z, W = 1.0 - Half;
    return W + (((1.0 - W) - Half) + (Z * R - X * Y));
}
double Sin(double X)
{
    if (IsBad(X)) { return kNaN; }
    double High, Low;
    switch (Reduce(X, High, Low))
    {
        case 0: return X == 0.0 ? X : SinPart(High, Low);
        case 1: return CosPart(High, Low);
        case 2: return -SinPart(High, Low);
        default: return -CosPart(High, Low);
    }
}
double Cos(double X)
{
    if (IsBad(X)) { return kNaN; }
    double High, Low;
    switch (Reduce(X, High, Low))
    {
        case 0: return CosPart(High, Low);
        case 1: return -SinPart(High, Low);
        case 2: return -CosPart(High, Low);
        default: return SinPart(High, Low);
    }
}
double Tan(double X)
{
    if (IsBad(X)) { return kNaN; }
    double High, Low;
    const bool bOdd = Reduce(X, High, Low) & 1;
    const double S = SinPart(High, Low), C = CosPart(High, Low);
    return X == 0.0 ? X : bOdd ? -C / S : S / C;
}

double Atan(double X)
{
    if (X != X) { return kNaN; }
    const double A = Abs(X);
    if (A > 1.0e18) { return __builtin_copysign(0.5 * kPi, X); }
    double T = A, High = 0.0, Low = 0.0;
    if (A >= 2.4375) { T = -1.0 / A; High = 1.57079632679489655800e+00; Low = 6.12323399573676603587e-17; }
    else if (A >= 1.1875) { T = (A - 1.5) / (1.0 + 1.5 * A); High = 9.82793723247329054082e-01; Low = 1.39033110312309984516e-17; }
    else if (A >= 0.6875) { T = (A - 1.0) / (A + 1.0); High = 7.85398163397448278999e-01; Low = 3.06161699786838301793e-17; }
    else if (A >= 0.4375) { T = (2.0 * A - 1.0) / (2.0 + A); High = 4.63647609000806093515e-01; Low = 2.26987774529616870924e-17; }
    const double Z = T * T, W = Z * Z;
    const double Odd = Z * (3.33333333333329318027e-01 + W * (1.42857142725034663711e-01 + W * (9.09088713343650656196e-02 + W * (6.66107313738753120669e-02 + W * (4.97687799461593236017e-02 + W * 1.62858201153657823623e-02)))));
    const double Even = W * (-1.99999999998764832476e-01 + W * (-1.11111104054623557880e-01 + W * (-7.69187620504482999495e-02 + W * (-5.83357013379057348645e-02 + W * -3.65315727442169155270e-02))));
    const double R = High == 0.0 ? T - T * (Odd + Even) : High - ((T * (Odd + Even) - Low) - T);
    return __builtin_copysign(R, X);
}
double Atan2(double Y, double X)
{
    if (X != X || Y != Y) { return kNaN; }
    const bool bBack = __builtin_signbit(X);
    double R;
    if (Y == 0.0) { R = bBack ? kPi : 0.0; }
    else if (X == 0.0) { R = 0.5 * kPi; }
    else if (Abs(X) == kInf) { R = Abs(Y) == kInf ? (bBack ? 0.75 : 0.25) * kPi : bBack ? kPi : 0.0; }
    else if (Abs(Y) == kInf) { R = 0.5 * kPi; }
    else
    {
        R = Atan(Abs(Y / X));
        if (bBack) { R = kPi - (R - kPiLow); }
    }
    return __builtin_copysign(R, Y);
}
double Acos(double X) { return Abs(X) <= 1.0 ? 2.0 * Atan2(__builtin_sqrt(1.0 - X), __builtin_sqrt(1.0 + X)) : kNaN; }

// X dikali dua pangkat N.
static double Scale(double X, int N)
{
    const auto Power = [](int E) { const std::uint64_t Bits = static_cast<std::uint64_t>(E + 1023) << 52; double P; std::memcpy(&P, &Bits, 8); return P; };
    for (; N > 1000; N -= 1000) { X *= Power(1000); }
    for (; N < -1000; N += 1000) { X *= Power(-1000); }
    return X * Power(N);
}
// exp(X) - 1 = 2^N (1 + E) - 1, dengan E untuk sisa yang kecil.
static double Rise(double X, int& N)
{
    const double K = __builtin_floor(X * 1.44269504088896338700e+00 + 0.5);
    const double High = X - K * 6.93147180369123816490e-01, Low = K * 1.90821492927058770002e-10;
    const double R = High - Low, T = R * R;
    const double C = R - T * (1.66666666666666019037e-01 + T * (-2.77777777770155933842e-03 + T * (6.61375632143793436117e-05 + T * (-1.65339022054652515390e-06 + T * 4.13813679705723846039e-08))));
    N = static_cast<int>(K);
    return High - (Low - (R * C) / (2.0 - C));
}
double Exp(double X)
{
    if (X != X) { return kNaN; }
    if (X > 709.782712893383973096) { return kInf; }
    if (X < -745.133219101941108420) { return 0.0; }
    int N;
    const double E = Rise(X, N);
    return Scale(1.0 + E, N);
}
double Tanh(double X)
{
    if (X != X) { return kNaN; }
    const double A = Abs(X);
    if (A > 22.0) { return __builtin_copysign(1.0, X); }
    int N;
    const double E = Rise(-2.0 * A, N), Fall = N == 0 ? E : Scale(1.0 + E, N) - 1.0; // exp(-2A) - 1
    return __builtin_copysign(-Fall / (Fall + 2.0), X);
}

double Log(double X)
{
    if (X != X || X < 0.0) { return kNaN; }
    if (X == 0.0) { return -kInf; }
    if (X == kInf) { return kInf; }
    int N = 0;
    if (X < 2.2250738585072014e-308) { X *= 18014398509481984.0; N = -54; }
    std::uint64_t Bits;
    std::memcpy(&Bits, &X, 8);
    N += static_cast<int>(Bits >> 52) - 1023;
    Bits = (Bits & 0xFFFFFFFFFFFFFull) | (1023ull << 52);
    std::memcpy(&X, &Bits, 8);
    if (X > 1.41421356237309504880) { X *= 0.5; ++N; }
    const double F = X - 1.0, S = F / (2.0 + F), Z = S * S, W = Z * Z;
    const double Even = W * (3.999999999940941908e-01 + W * (2.222219843214978396e-01 + W * 1.531383769920937332e-01));
    const double Odd = Z * (6.666666666666735130e-01 + W * (2.857142874366239149e-01 + W * (1.818357216161805012e-01 + W * 1.479819860511658591e-01)));
    const double Half = 0.5 * F * F;
    return N * 6.93147180369123816490e-01 - ((Half - (S * (Half + Odd + Even) + N * 1.90821492927058770002e-10)) - F);
}
double Pow(double X, double Y)
{
    if (Y == 0.0 || X == 1.0) { return 1.0; }
    if (X == 0.0) { return Y > 0.0 ? 0.0 : kInf; }
    return X < 0.0 ? kNaN : Exp(Y * Log(X)); // dasar negatif tidak dipakai permainan
}
} // namespace WebMath

#ifdef __wasm__
extern "C"
{
double fmod(double A, double B) { return WebMath::Fmod(A, B); }
double sin(double X) { return WebMath::Sin(X); }
double cos(double X) { return WebMath::Cos(X); }
double tan(double X) { return WebMath::Tan(X); }
double atan2(double Y, double X) { return WebMath::Atan2(Y, X); }
double acos(double X) { return WebMath::Acos(X); }
double exp(double X) { return WebMath::Exp(X); }
double tanh(double X) { return WebMath::Tanh(X); }
double pow(double X, double Y) { return WebMath::Pow(X, Y); }
}
#endif
