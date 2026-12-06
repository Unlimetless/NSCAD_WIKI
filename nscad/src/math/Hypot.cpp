#if defined(_MSC_VER) && !defined(__clang__)
#  pragma fp_contract(off)
#elif defined(__clang__)
#  pragma STDC FP_CONTRACT OFF
#endif

// NSCAD 2D CAD Kernel - Deterministic Euclidean Hypotenuse Function
#include "nscad/math.hpp"
#include "math/TrigReduce.hpp"

#include <bit>
#include <cmath>
#include <cstdint>

namespace nscad::kernel::math {

namespace {

inline constexpr std::uint64_t INF_BITS       = UINT64_C(0x7ff0000000000000); // +Inf
inline constexpr std::uint32_t RATIO_60_HI    = UINT32_C(0x03c00000);         // 2^60 exponent delta
inline constexpr std::uint32_t BIG_500_HI     = UINT32_C(0x5f300000);         // 2^500
inline constexpr std::uint32_t SMALL_500_HI   = UINT32_C(0x20b00000);         // 2^-500
inline constexpr std::uint32_t SUBNORM_HI_MAX = UINT32_C(0x000fffff);         // max subnormal high word

inline const double SCALE_DOWN_600 = std::bit_cast<double>(UINT64_C(0x1a70000000000000)); // 2^-600
inline const double SCALE_UP_600   = std::bit_cast<double>(UINT64_C(0x6570000000000000)); // 2^+600
inline const double SCALE_UP_1022  = std::bit_cast<double>(UINT64_C(0x7fd0000000000000)); // 2^+1022

inline double trunc_low32(double v) noexcept {
    return std::bit_cast<double>(std::bit_cast<std::uint64_t>(v) & UINT64_C(0xffffffff00000000));
}

} // namespace

double hypot(double x, double y) {
    std::uint64_t ux = std::bit_cast<std::uint64_t>(x) & detail::ABS_MASK;
    std::uint64_t uy = std::bit_cast<std::uint64_t>(y) & detail::ABS_MASK;
    double a = std::fabs(x);
    double b = std::fabs(y);

    if (uy > ux) {
        const std::uint64_t tmp_u = ux;
        ux = uy;
        uy = tmp_u;
        const double tmp_d = a;
        a = b;
        b = tmp_d;
    }

    if (ux == INF_BITS || uy == INF_BITS) {
        return std::bit_cast<double>(INF_BITS);
    }
    if (ux > INF_BITS || uy > INF_BITS) {
        return detail::quiet_nan();
    }
    if (uy == 0) {
        return a;
    }

    const std::uint32_t ha = static_cast<std::uint32_t>(ux >> 32);
    const std::uint32_t hb = static_cast<std::uint32_t>(uy >> 32);
    if ((ha - hb) > RATIO_60_HI) {
        return a + b;
    }

    int k = 0;
    if (ha > BIG_500_HI) {
        a *= SCALE_DOWN_600;
        b *= SCALE_DOWN_600;
        k += 600;
    }
    if (hb < SMALL_500_HI) {
        if (hb <= SUBNORM_HI_MAX) {
            a *= SCALE_UP_1022;
            b *= SCALE_UP_1022;
            k -= 1022;
        } else {
            a *= SCALE_UP_600;
            b *= SCALE_UP_600;
            k -= 600;
        }
    }

    double w = a - b;
    if (w > b) {
        const double t1 = trunc_low32(a);
        const double t2 = a - t1;
        w = std::sqrt(t1 * t1 - (b * (-b) - t2 * (a + t1)));
    } else {
        a = a + a;
        const double y1 = trunc_low32(b);
        const double y2 = b - y1;
        const double t1 = trunc_low32(a);
        const double t2 = a - t1;
        w = std::sqrt(t1 * y1 - (w * (-w) - (t1 * y2 + t2 * b)));
    }

    if (k != 0) {
        const std::uint64_t exp_bits = static_cast<std::uint64_t>(1023 + k) << 52;
        return w * std::bit_cast<double>(exp_bits);
    }
    return w;
}

} // namespace nscad::kernel::math
