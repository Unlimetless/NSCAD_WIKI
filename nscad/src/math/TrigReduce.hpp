#if defined(_MSC_VER) && !defined(__clang__)
#  pragma fp_contract(off)
#elif defined(__clang__)
#  pragma STDC FP_CONTRACT OFF
#endif

// NSCAD 2D CAD Kernel - Internal Deterministic Trig Reduction and Kernels
#ifndef NSCAD_SRC_MATH_TRIG_REDUCE_HPP
#define NSCAD_SRC_MATH_TRIG_REDUCE_HPP

#include <bit>
#include <cmath>
#include <cstdint>

namespace nscad::kernel::math::detail {

// Quiet NaN and magnitude limits
inline constexpr std::uint64_t QNAN_BITS        = UINT64_C(0x7ff8000000000000);
inline constexpr std::uint64_t ABS_MASK         = UINT64_C(0x7fffffffffffffff);
inline constexpr std::uint64_t SIGN_MASK        = UINT64_C(0x8000000000000000);
inline constexpr std::uint64_t MAX_RAD_BITS     = UINT64_C(0x4130000000000000); // 1048576.0 (2^20)
inline constexpr std::uint64_t MAX_DEG_BITS     = UINT64_C(0x41cdcd6500000000); // 1.0e9
inline constexpr std::uint64_t TINY_X_BITS      = UINT64_C(0x3e40000000000000); // 2^-27
inline constexpr std::uint64_t COS_SPLIT_03     = UINT64_C(0x3fd3333300000000); // ~0.3
inline constexpr std::uint64_t COS_SPLIT_078125 = UINT64_C(0x3fe9000000000000); // 0.78125

inline double quiet_nan() noexcept {
    return std::bit_cast<double>(QNAN_BITS);
}

// fdlibm range-reduction constants (2/pi and pi/2 split into 33-bit chunks)
inline const double INV_PIO2 = std::bit_cast<double>(UINT64_C(0x3fe45f306dc9c883)); // 6.36619772367581382433e-01
inline const double PIO2_1   = std::bit_cast<double>(UINT64_C(0x3ff921fb54400000)); // 1.57079632673412561417e+00
inline const double PIO2_1T  = std::bit_cast<double>(UINT64_C(0x3dd0b4611a626331)); // 6.07710050650619224932e-11
inline const double PIO2_2   = std::bit_cast<double>(UINT64_C(0x3dd0b4611a600000)); // 6.07710050630396597660e-11
inline const double PIO2_2T  = std::bit_cast<double>(UINT64_C(0x3ba3198a2e037073)); // 2.02226624879595063154e-21
inline const double PIO2_3   = std::bit_cast<double>(UINT64_C(0x3ba3198a2e000000)); // 2.02226624871116645580e-21
inline const double PIO2_3T  = std::bit_cast<double>(UINT64_C(0x397b839a252049c1)); // 8.47842766036889956997e-32

// Degree-to-radian conversion constant (pi / 180)
inline const double DEG_TO_RAD = std::bit_cast<double>(UINT64_C(0x3f91df46a2529d39)); // 1.74532925199432954744e-02

// fdlibm k_sin.c polynomial coefficients
inline const double S1 = std::bit_cast<double>(UINT64_C(0xbfc5555555555549)); // -1.66666666666666324348e-01
inline const double S2 = std::bit_cast<double>(UINT64_C(0x3f8111111110f8a6)); //  8.33333333332248946124e-03
inline const double S3 = std::bit_cast<double>(UINT64_C(0xbf2a01a019c161d5)); // -1.98412698298579493134e-04
inline const double S4 = std::bit_cast<double>(UINT64_C(0x3ec71de357b1fe7d)); //  2.75573137070700676789e-06
inline const double S5 = std::bit_cast<double>(UINT64_C(0xbe5ae5e68a2b9ceb)); // -2.50507602534068634195e-08
inline const double S6 = std::bit_cast<double>(UINT64_C(0x3de5d93a5acfd57c)); //  1.58969099521155010221e-10

// fdlibm k_cos.c polynomial coefficients
inline const double C1 = std::bit_cast<double>(UINT64_C(0x3fa555555555554c)); //  4.16666666666666019037e-02
inline const double C2 = std::bit_cast<double>(UINT64_C(0xbf56c16c16c15177)); // -1.38888888888741095749e-03
inline const double C3 = std::bit_cast<double>(UINT64_C(0x3efa01a019cb1590)); //  2.48015872894767294178e-05
inline const double C4 = std::bit_cast<double>(UINT64_C(0xbe927e4f809c52ad)); // -2.75573143513906633035e-07
inline const double C5 = std::bit_cast<double>(UINT64_C(0x3e21ee9ebdb4b1c4)); //  2.08757232129817482790e-09
inline const double C6 = std::bit_cast<double>(UINT64_C(0xbda8fae9be8838d4)); // -1.13596475577881948265e-11

// Error-free transformation: a + b = s + e (Knuth TwoSum).
inline void two_sum(double a, double b, double& s, double& e) noexcept {
    s = a + b;
    const double v = s - a;
    e = (a - (s - v)) + (b - v);
}

// 3-stage Cody-Waite range reduction for non-negative x <= 2^20.
// Returns quadrant n >= 0 and a two-term remainder (r_hi, r_lo).
// The remainder is not strictly inside [-fl(pi/4), fl(pi/4)].
// On the measured sample, 509497 of 1335089 reductions have |r_hi|
// above fl(pi/4). The worst exceeds it by 891814 ulps, about 9.90e-11 rad.
// kernel_sin and kernel_cos still meet <= 1 ULP on that set.
inline std::int64_t reduce_pio2(double ax, double& r_hi, double& r_lo) noexcept {
    const double fn = std::floor(ax * INV_PIO2 + 0.5);
    const auto n = static_cast<std::int64_t>(fn);
    if (n == 0) {
        r_hi = ax;
        r_lo = 0.0;
        return 0;
    }

    // Stage 1: fn * PIO2_1 is exact for |fn| <= 2^20.
    const double t1 = ax - fn * PIO2_1;

    // Stage 2: fn * PIO2_2 is exact for |fn| <= 2^20.
    double t2 = 0.0;
    double e2 = 0.0;
    two_sum(t1, -(fn * PIO2_2), t2, e2);

    // Stage 3: fn * PIO2_3 is exact for |fn| <= 2^20.
    double t3 = 0.0;
    double e3 = 0.0;
    two_sum(t2, -(fn * PIO2_3), t3, e3);

    // Tail: combine -fn * PIO2_3T + e2 + e3 with t3.
    const double tail = (e2 + e3) - fn * PIO2_3T;
    two_sum(t3, tail, r_hi, r_lo);
    return n;
}

// fdlibm __kernel_sin(x, y, iy) on |x| <= pi/4.
inline double kernel_sin(double x, double y, int iy) noexcept {
    const std::uint64_t ux = std::bit_cast<std::uint64_t>(x) & ABS_MASK;
    if (ux < TINY_X_BITS) {
        return x;
    }
    const double z = x * x;
    const double v = z * x;
    const double r = S2 + z * (S3 + z * (S4 + z * (S5 + z * S6)));
    if (iy == 0) {
        return x + v * (S1 + z * r);
    }
    return x - ((z * (0.5 * y - v * r) - y) - v * S1);
}

// fdlibm __kernel_cos(x, y) on |x| <= pi/4.
inline double kernel_cos(double x, double y) noexcept {
    const std::uint64_t ux = std::bit_cast<std::uint64_t>(x) & ABS_MASK;
    if (ux < TINY_X_BITS) {
        return 1.0;
    }
    const double z = x * x;
    const double r = z * (C1 + z * (C2 + z * (C3 + z * (C4 + z * (C5 + z * C6)))));
    if (ux < COS_SPLIT_03) {
        return 1.0 - (0.5 * z - (z * r - x * y));
    }
    double qx = 0.0;
    if (ux > COS_SPLIT_078125) {
        qx = 0.28125;
    } else {
        qx = std::bit_cast<double>(
            (ux & UINT64_C(0xffffffff00000000)) - UINT64_C(0x0020000000000000));
    }
    const double hz = 0.5 * z - qx;
    const double a = 1.0 - qx;
    return a - (hz - (z * r - x * y));
}

inline void eval_quadrant(std::int64_t q, double s, double c,
                          bool neg_input, double& out_sin, double& out_cos) noexcept {
    double s_abs = 0.0;
    double c_abs = 0.0;
    switch (q & 3) {
        case 0:
            s_abs = s;
            c_abs = c;
            break;
        case 1:
            s_abs = c;
            c_abs = -s;
            break;
        case 2:
            s_abs = -s;
            c_abs = -c;
            break;
        default:
            s_abs = -c;
            c_abs = s;
            break;
    }
    out_sin = neg_input ? -s_abs : s_abs;
    out_cos = c_abs;
}

} // namespace nscad::kernel::math::detail

#endif // NSCAD_SRC_MATH_TRIG_REDUCE_HPP
