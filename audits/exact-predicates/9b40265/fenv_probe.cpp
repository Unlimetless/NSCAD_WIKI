// Reads the AArch64 FPSR around relational compares. fetestexcept is
// reported beside the register because the two can disagree.
#include "internal/exact_orient.hpp"

#include <cfenv>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <limits>

static std::uint64_t fpsr_read() {
    std::uint64_t v = 0;
    asm volatile("mrs %0, fpsr" : "=r"(v));
    return v;
}

static void fpsr_write(std::uint64_t v) { asm volatile("msr fpsr, %0" : : "r"(v)); }

__attribute__((noinline)) static int cmp_lt(double a, double b) { return a < b ? 1 : 0; }

__attribute__((noinline)) static int call_same(double a, double b) {
    return nscad::kernel::detail::exact::same_value(a, b) ? 1 : 0;
}

__attribute__((noinline)) static int call_orient(double x) {
    return nscad::kernel::detail::exact::orient_sign(nscad::kernel::Point2D{x, 0.0},
                                                     nscad::kernel::Point2D{0.0, 0.0},
                                                     nscad::kernel::Point2D{1.0, 0.0});
}

static void show(const char* name, int result, std::uint64_t before, std::uint64_t after, int fe) {
    std::printf("%s_result=%d\n", name, result);
    std::printf("%s_fpsr_before=%llu\n", name, static_cast<unsigned long long>(before));
    std::printf("%s_fpsr_after=%llu\n", name, static_cast<unsigned long long>(after));
    std::printf("%s_fpsr_ioc=%d\n", name, ((after & 1ull) != 0ull) ? 1 : 0);
    std::printf("%s_fetest=%d\n", name, fe);
}

int main() {
    volatile double nan_v = std::numeric_limits<double>::quiet_NaN();
    volatile double one_v = 1.0;
    const int fe_mask = FE_INVALID | FE_INEXACT | FE_DIVBYZERO | FE_OVERFLOW | FE_UNDERFLOW;

    fpsr_write(0);
    std::feclearexcept(FE_ALL_EXCEPT);
    const std::uint64_t b0 = fpsr_read();
    const int lt = cmp_lt(nan_v, one_v);
    const std::uint64_t a0 = fpsr_read();
    const int f0 = std::fetestexcept(fe_mask);
    show("cmp_lt_nan_one", lt, b0, a0, f0);

    fpsr_write(0);
    std::feclearexcept(FE_ALL_EXCEPT);
    const std::uint64_t b1 = fpsr_read();
    const int sv = call_same(nan_v, one_v);
    const std::uint64_t a1 = fpsr_read();
    const int f1 = std::fetestexcept(fe_mask);
    show("same_value_nan_one", sv, b1, a1, f1);

    fpsr_write(0);
    std::feclearexcept(FE_ALL_EXCEPT);
    const std::uint64_t b2 = fpsr_read();
    const int os = call_orient(nan_v);
    const std::uint64_t a2 = fpsr_read();
    const int f2 = std::fetestexcept(fe_mask);
    show("orient_nan", os, b2, a2, f2);

    return 0;
}
