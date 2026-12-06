#if defined(_MSC_VER) && !defined(__clang__)
#  pragma fp_contract(off)
#elif defined(__clang__)
#  pragma STDC FP_CONTRACT OFF
#endif

// NSCAD 2D CAD Kernel - Deterministic Tangent Function
#include "nscad/math.hpp"
#include "math/TrigReduce.hpp"

#include <bit>
#include <cmath>
#include <cstdint>

namespace nscad::kernel::math {

namespace {

inline constexpr std::uint32_t TAN_TINY_HI = UINT32_C(0x3e300000); // 2^-28
inline constexpr std::uint32_t TAN_BIG_HI  = UINT32_C(0x3fe59428); // 0.67434

// fdlibm k_tan.c constants
inline const double PIO4   = std::bit_cast<double>(UINT64_C(0x3fe921fb54442d18)); // 7.85398163397448278999e-01
inline const double PIO4LO = std::bit_cast<double>(UINT64_C(0x3c81a62633145c07)); // 3.06161699786838301793e-17

inline const double T0  = std::bit_cast<double>(UINT64_C(0x3fd5555555555563)); //  3.33333333333334091986e-01
inline const double T1  = std::bit_cast<double>(UINT64_C(0x3fc111111110fe7a)); //  1.33333333333201242699e-01
inline const double T2  = std::bit_cast<double>(UINT64_C(0x3faba1ba1bb341fe)); //  5.39682539762260521377e-02
inline const double T3  = std::bit_cast<double>(UINT64_C(0x3f9664f48406d637)); //  2.18694882948595424599e-02
inline const double T4  = std::bit_cast<double>(UINT64_C(0x3f8226e3e96e8493)); //  8.86323982359930005737e-03
inline const double T5  = std::bit_cast<double>(UINT64_C(0x3f6d6d22c9560328)); //  3.59207910759131235356e-03
inline const double T6  = std::bit_cast<double>(UINT64_C(0x3f57dbc8fee08315)); //  1.45620945432529025516e-03
inline const double T7  = std::bit_cast<double>(UINT64_C(0x3f4344d8f2f26501)); //  5.88041240820264096874e-04
inline const double T8  = std::bit_cast<double>(UINT64_C(0x3f3026f71a8d1068)); //  2.46463134818469906812e-04
inline const double T9  = std::bit_cast<double>(UINT64_C(0x3f147e88a03792a6)); //  7.81794442939557092300e-05
inline const double T10 = std::bit_cast<double>(UINT64_C(0x3f12b80f32f0a7e9)); //  7.14072491382608190305e-05
inline const double T11 = std::bit_cast<double>(UINT64_C(0xbef375cbdb605373)); // -1.85586374855275456654e-05
inline const double T12 = std::bit_cast<double>(UINT64_C(0x3efb2a7074bf7ad4)); //  2.59073051863633712884e-05

inline double trunc_low32(double v) noexcept {
    return std::bit_cast<double>(std::bit_cast<std::uint64_t>(v) & UINT64_C(0xffffffff00000000));
}

// fdlibm __kernel_tan(x, y, iy) on |x| <= pi/4; iy = 1 (even) or -1 (odd quadrant).
double kernel_tan(double x, double y, int iy) noexcept {
    const std::uint64_t bits = std::bit_cast<std::uint64_t>(x);
    const bool neg_x = (bits & detail::SIGN_MASK) != 0;
    const std::uint32_t ix = static_cast<std::uint32_t>((bits & detail::ABS_MASK) >> 32);

    if (ix < TAN_TINY_HI) {
        if (iy == 1) {
            return x;
        }
        const double z = trunc_low32(x);
        const double v = y - (z - x);
        const double a = -1.0 / (x + y);
        const double t = trunc_low32(a);
        const double s = 1.0 + t * z;
        return t + a * (s + t * v);
    }

    if (ix >= TAN_BIG_HI) {
        if (neg_x) {
            x = -x;
            y = -y;
        }
        const double z = PIO4 - x;
        const double w = PIO4LO - y;
        x = z + w;
        y = 0.0;
    }

    const double z = x * x;
    const double w = z * z;
    double r = T1 + w * (T3 + w * (T5 + w * (T7 + w * (T9 + w * T11))));
    const double v = z * (T2 + w * (T4 + w * (T6 + w * (T8 + w * (T10 + w * T12)))));
    const double s = z * x;
    r = y + z * (s * (r + v) + y);
    r += T0 * s;
    const double sum = x + r;

    if (ix >= TAN_BIG_HI) {
        const double dv = static_cast<double>(iy);
        const double res = dv - 2.0 * (x - (sum * sum / (sum + dv) - r));
        return neg_x ? -res : res;
    }

    if (iy == 1) {
        return sum;
    }

    const double z_hi = trunc_low32(sum);
    const double v_lo = r - (z_hi - x);
    const double a = -1.0 / sum;
    const double t = trunc_low32(a);
    const double s_rem = 1.0 + t * z_hi;
    return t + a * (s_rem + t * v_lo);
}

} // namespace

double tan(double x) {
    const std::uint64_t bits = std::bit_cast<std::uint64_t>(x);
    const std::uint64_t ux = bits & detail::ABS_MASK;
    if (ux > detail::MAX_RAD_BITS) {
        return detail::quiet_nan();
    }

    const bool neg = (bits & detail::SIGN_MASK) != 0;
    const double ax = std::fabs(x);
    double r_hi = 0.0;
    double r_lo = 0.0;
    const std::int64_t n = detail::reduce_pio2(ax, r_hi, r_lo);
    const int iy = ((n & 1) != 0) ? -1 : 1;
    const double t = kernel_tan(r_hi, r_lo, iy);
    return neg ? -t : t;
}

} // namespace nscad::kernel::math
