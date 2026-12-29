// Matematika milik versi web dibandingkan dengan pustaka C. Yang dituntut: selisih beberapa angka terakhir saja, dan batas khususnya benar.
#include "TestFramework.h"
#include <cmath>
#include <limits>
#include <random>

#include "../../Web/src/math.cpp"

namespace
{
template <class Ours, class Real> double Worst(Ours F, Real G, double Low, double High, int Count = 200000)
{
    std::mt19937_64 Rng(7);
    std::uniform_real_distribution<double> Any(Low, High);
    double Most = 0.0;
    for (int I = 0; I < Count; ++I)
    {
        const double X = Any(Rng), Want = G(X), Unit = std::fabs(std::nextafter(Want, 1e308) - Want);
        Most = std::max(Most, std::fabs(F(X) - Want) / Unit);
    }
    return Most;
}
} // namespace

PR_TEST(WebMath_SedekatPustakaC)
{
    const auto Say = [](const char* Name, double Units) { std::printf("    %s %.2f\n", Name, Units); return Units; };
    EXPECT_LT(Say("sin", Worst(WebMath::Sin, [](double X) { return std::sin(X); }, -50.0, 50.0)), 1.5);
    EXPECT_LT(Say("cos", Worst(WebMath::Cos, [](double X) { return std::cos(X); }, -50.0, 50.0)), 1.5);
    EXPECT_LT(Say("sin jauh", Worst(WebMath::Sin, [](double X) { return std::sin(X); }, -9.0e4, 9.0e4)), 1.5);
    EXPECT_LT(Say("tan", Worst(WebMath::Tan, [](double X) { return std::tan(X); }, -1.5, 1.5)), 3.0);
    EXPECT_LT(Say("atan", Worst(WebMath::Atan, [](double X) { return std::atan(X); }, -8.0, 8.0)), 1.5);
    EXPECT_LT(Say("acos", Worst(WebMath::Acos, [](double X) { return std::acos(X); }, -1.0, 1.0)), 4.0);
    EXPECT_LT(Say("exp", Worst(WebMath::Exp, [](double X) { return std::exp(X); }, -40.0, 40.0)), 1.5);
    EXPECT_LT(Say("exp kecil", Worst(WebMath::Exp, [](double X) { return std::exp(X); }, -0.3, 0.3)), 1.5);
    EXPECT_LT(Say("tanh", Worst(WebMath::Tanh, [](double X) { return std::tanh(X); }, -6.0, 6.0)), 6.0);
    EXPECT_LT(Say("log", Worst(WebMath::Log, [](double X) { return std::log(X); }, 1e-6, 40.0)), 1.5);
    EXPECT_LT(Say("pow 1,6", Worst([](double X) { return WebMath::Pow(X, 1.6); }, [](double X) { return std::pow(X, 1.6); }, 0.001, 4.0)), 20.0);
}

PR_TEST(WebMath_SisaBagiTepat)
{
    std::mt19937_64 Rng(3);
    std::uniform_real_distribution<double> Top(-1e6, 1e6), Bottom(1e-3, 50.0);
    for (int I = 0; I < 200000; ++I)
    {
        const double A = Top(Rng), B = Bottom(Rng);
        if (WebMath::Fmod(A, B) != std::fmod(A, B)) { EXPECT_TRUE(false); return; }
    }
    EXPECT_TRUE(WebMath::Fmod(7.0, -2.5) == 2.0);
    EXPECT_TRUE(WebMath::Fmod(-6.0, 3.0) == 0.0);
}

PR_TEST(WebMath_BatasKhusus)
{
    using namespace WebMath;
    const double Inf = std::numeric_limits<double>::infinity(), NaN = std::numeric_limits<double>::quiet_NaN();
    for (const double Y : {-Inf, -2.0, -0.0, 0.0, 2.0, Inf}) { for (const double X : {-Inf, -3.0, -0.0, 0.0, 3.0, Inf}) { EXPECT_NEAR(Atan2(Y, X), std::atan2(Y, X), 1e-15); } }
    for (const double X : {Inf, -Inf, NaN}) { EXPECT_TRUE(std::isnan(Sin(X)) && std::isnan(Cos(X)) && std::isnan(Tan(X)) && std::isnan(Fmod(X, 2.0))); }
    EXPECT_TRUE(std::isnan(Fmod(1.0, 0.0)) && std::isnan(Acos(1.5)) && std::isnan(Exp(NaN)) && std::isnan(Tanh(NaN)) && std::isnan(Log(-1.0)));
    EXPECT_TRUE(Sin(0.0) == 0.0 && Cos(0.0) == 1.0 && Exp(0.0) == 1.0 && Tanh(0.0) == 0.0 && Acos(1.0) == 0.0 && Log(1.0) == 0.0);
    EXPECT_NEAR(Acos(-1.0), std::acos(-1.0), 0.0);
    EXPECT_TRUE(Exp(1000.0) == Inf && Exp(-1000.0) == 0.0 && Tanh(50.0) == 1.0 && Tanh(-50.0) == -1.0 && Log(0.0) == -Inf);
    EXPECT_TRUE(Pow(0.0, 1.3) == 0.0 && Pow(1.0, 9.0) == 1.0 && Pow(5.0, 0.0) == 1.0);
    EXPECT_NEAR(Pow(10.0, -3.0), 1e-3, 1e-17);
    EXPECT_NEAR(Exp(-740.0) / std::exp(-740.0), 1.0, 1e-2); // di ujung terkecil
    EXPECT_TRUE(std::fabs(Sin(1e9)) <= 1.0 && std::fabs(Sin(1e300)) <= 1.0);
}
