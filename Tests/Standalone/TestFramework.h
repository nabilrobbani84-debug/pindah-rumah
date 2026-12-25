// Kerangka tes kecil tanpa dependensi.
#pragma once
#include <cmath>
#include <cstdio>
#include <functional>
#include <string>
#include <vector>

struct TestCase { std::string Name; std::function<void()> Run; };
inline std::vector<TestCase>& Registry() { static std::vector<TestCase> R; return R; }
inline int& Failures() { static int F = 0; return F; }
struct Registrar { Registrar(const char* N, std::function<void()> F) { Registry().push_back({N, std::move(F)}); } };

#define PR_TEST(Name) static void Name(); static Registrar Reg_##Name(#Name, Name); static void Name()
#define EXPECT_TRUE(C) do { if (!(C)) { ++Failures(); std::printf("    GAGAL %s:%d  %s\n", __FILE__, __LINE__, #C); } } while (0)
#define EXPECT_NEAR(A, B, E) do { const double a_ = (A), b_ = (B); if (!(std::fabs(a_ - b_) <= (E))) { ++Failures(); \
    std::printf("    GAGAL %s:%d  %s=%g, harapan %g +/- %g\n", __FILE__, __LINE__, #A, a_, b_, double(E)); } } while (0)
#define EXPECT_GT(A, B) do { const double a_ = (A), b_ = (B); if (!(a_ > b_)) { ++Failures(); \
    std::printf("    GAGAL %s:%d  %s=%g harus > %g\n", __FILE__, __LINE__, #A, a_, b_); } } while (0)
#define EXPECT_LT(A, B) do { const double a_ = (A), b_ = (B); if (!(a_ < b_)) { ++Failures(); \
    std::printf("    GAGAL %s:%d  %s=%g harus < %g\n", __FILE__, __LINE__, #A, a_, b_); } } while (0)
