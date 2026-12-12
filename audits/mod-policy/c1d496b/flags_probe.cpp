// Verifier probe: sticky FP flags of policy.hpp predicates with runtime (non-foldable) inputs.
#include "nscad/policy.hpp"

#include <cfenv>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <limits>

namespace P = nscad::kernel::policy;

namespace {

volatile double g_inf = std::numeric_limits<double>::infinity();
volatile double g_qnan = std::numeric_limits<double>::quiet_NaN();
volatile double g_snan = std::numeric_limits<double>::signaling_NaN();
volatile double g_two_five = 2.5;
volatile double g_two = 2.0;
volatile double g_eps = P::GEOMETRIC_EPS;

void show(const char* name, int result) {
    const int f = std::fetestexcept(FE_ALL_EXCEPT);
    std::printf("%s result=%d flags=%d invalid=%d inexact=%d\n", name, result, f, (f & FE_INVALID) ? 1 : 0,
                (f & FE_INEXACT) ? 1 : 0);
}

__attribute__((noinline)) double opaque_abs(double x) { return std::fabs(x); }
__attribute__((noinline)) bool opaque_le(double a, double b) { return a <= b; }
__attribute__((noinline)) bool opaque_isfinite(double x) { return std::isfinite(x); }
__attribute__((noinline)) double opaque_floor(double x) { return std::floor(x); }

} // namespace

int main() {
    std::feclearexcept(FE_ALL_EXCEPT);
    show("nearly_equal_inf_inf_runtime", P::nearly_equal(g_inf, g_inf) ? 1 : 0);
    std::feclearexcept(FE_ALL_EXCEPT);
    show("nearly_equal_inf_inf_constant",
         P::nearly_equal(std::numeric_limits<double>::infinity(), std::numeric_limits<double>::infinity()) ? 1 : 0);
    std::feclearexcept(FE_ALL_EXCEPT);
    show("is_zero_qnan_runtime", P::is_zero(g_qnan) ? 1 : 0);
    std::feclearexcept(FE_ALL_EXCEPT);
    show("is_zero_inf_runtime", P::is_zero(g_inf) ? 1 : 0);
    std::feclearexcept(FE_ALL_EXCEPT);
    show("is_zero_snan_runtime", P::is_zero(g_snan) ? 1 : 0);

    // Which operation raises invalid for a signaling NaN: fabs or the <= compare?
    std::feclearexcept(FE_ALL_EXCEPT);
    const double a = opaque_abs(g_snan);
    std::uint64_t in_bits = 0, out_bits = 0;
    const double s = g_snan;
    std::memcpy(&in_bits, &s, 8);
    std::memcpy(&out_bits, &a, 8);
    std::printf("fabs_snan in_bits=%llx out_bits=%llx\n", (unsigned long long)in_bits, (unsigned long long)out_bits);
    show("fabs_snan_only", 0);
    std::feclearexcept(FE_ALL_EXCEPT);
    show("le_snan_only", opaque_le(g_snan, g_eps) ? 1 : 0);
    std::feclearexcept(FE_ALL_EXCEPT);
    show("le_qnan_only", opaque_le(g_qnan, g_eps) ? 1 : 0);
    std::feclearexcept(FE_ALL_EXCEPT);
    show("isfinite_snan_only", opaque_isfinite(g_snan) ? 1 : 0);

    std::int64_t out = 5;
    std::feclearexcept(FE_ALL_EXCEPT);
    show("floor_int64_qnan_runtime", P::checked_floor_to_int64(g_qnan, out) ? 1 : 0);
    std::printf("floor_int64_qnan_out=%lld\n", (long long)out);
    out = 99;
    std::feclearexcept(FE_ALL_EXCEPT);
    show("floor_int64_snan_runtime", P::checked_floor_to_int64(g_snan, out) ? 1 : 0);
    std::printf("floor_int64_snan_out=%lld\n", (long long)out);
    std::feclearexcept(FE_ALL_EXCEPT);
    show("floor_int64_2_5_runtime", P::checked_floor_to_int64(g_two_five, out) ? 1 : 0);
    std::feclearexcept(FE_ALL_EXCEPT);
    show("floor_int64_2_runtime", P::checked_floor_to_int64(g_two, out) ? 1 : 0);
    std::feclearexcept(FE_ALL_EXCEPT);
    const double fl = opaque_floor(g_two_five);
    show("std_floor_2_5_only", fl == 2.0 ? 1 : 0);
    return 0;
}
