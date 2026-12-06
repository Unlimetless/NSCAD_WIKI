#if defined(_MSC_VER) && !defined(__clang__)
#  pragma fp_contract(off)
#elif defined(__clang__)
#  pragma STDC FP_CONTRACT OFF
#endif

// NSCAD 2D CAD Kernel - Deterministic Arc Sine and Arc Cosine Functions
#include "nscad/math.hpp"
#include "math/TrigReduce.hpp"

#include <bit>
#include <cmath>
#include <cstdint>

namespace nscad::kernel::math {

namespace {

inline constexpr std::uint64_t ONE_BITS       = UINT64_C(0x3ff0000000000000); // 1.0
inline constexpr std::uint64_t HALF_BITS      = UINT64_C(0x3fe0000000000000); // 0.5
inline constexpr std::uint64_t ASIN_0975_HI   = UINT64_C(0x3fef3333);         // fdlibm e_asin.c high word (ix >= 0x3fef3333)
inline constexpr std::uint64_t ACOS_TINY_HI   = UINT64_C(0x3c600000);         // fdlibm e_acos.c high word (ix <= 0x3c600000)

// fdlibm e_asin.c / e_acos.c constants
inline const double PIO2_HI = std::bit_cast<double>(UINT64_C(0x3ff921fb54442d18)); // 1.57079632679489655800e+00
inline const double PIO2_LO = std::bit_cast<double>(UINT64_C(0x3c91a62633145c07)); // 6.12323399573676603587e-17
inline const double PIO4_HI = std::bit_cast<double>(UINT64_C(0x3fe921fb54442d18)); // 7.85398163397448278999e-01
inline const double PI_HI   = std::bit_cast<double>(UINT64_C(0x400921fb54442d18)); // 3.14159265358979311600e+00

inline const double PS0 = std::bit_cast<double>(UINT64_C(0x3fc5555555555555)); //  1.66666666666666657415e-01
inline const double PS1 = std::bit_cast<double>(UINT64_C(0xbfd4d61203eb6f7d)); // -3.25565818622400915405e-01
inline const double PS2 = std::bit_cast<double>(UINT64_C(0x3fc9c1550e884455)); //  2.01212532134862925881e-01
inline const double PS3 = std::bit_cast<double>(UINT64_C(0xbfa48228b5688f3b)); // -4.00555345006794114027e-02
inline const double PS4 = std::bit_cast<double>(UINT64_C(0x3f49efe07501b288)); //  7.91534994289814532176e-04
inline const double PS5 = std::bit_cast<double>(UINT64_C(0x3f023de10dfdf709)); //  3.47933107596021167570e-05

inline const double QS1 = std::bit_cast<double>(UINT64_C(0xc0033a271c8a2d4b)); // -2.40339491173441421878e+00
inline const double QS2 = std::bit_cast<double>(UINT64_C(0x40002ae59c598ac8)); //  2.02094576023350569471e+00
inline const double QS3 = std::bit_cast<double>(UINT64_C(0xbfe6066c1b8d0159)); // -6.88283971605453293030e-01
inline const double QS4 = std::bit_cast<double>(UINT64_C(0x3fb3b8c5b12e9282)); //  7.70381505559019352791e-02

inline double trunc_low32(double v) noexcept {
    return std::bit_cast<double>(std::bit_cast<std::uint64_t>(v) & UINT64_C(0xffffffff00000000));
}

inline double eval_poly_ratio(double z) noexcept {
    const double p = z * (PS0 + z * (PS1 + z * (PS2 + z * (PS3 + z * (PS4 + z * PS5)))));
    const double q = 1.0 + z * (QS1 + z * (QS2 + z * (QS3 + z * QS4)));
    return p / q;
}

} // namespace

double asin(double x) {
    const std::uint64_t bits = std::bit_cast<std::uint64_t>(x);
    const std::uint64_t ux = bits & detail::ABS_MASK;
    if (ux > ONE_BITS) {
        return detail::quiet_nan();
    }
    if (ux == ONE_BITS) {
        return x * PIO2_HI + x * PIO2_LO;
    }
    if (ux < HALF_BITS) {
        if (ux < detail::TINY_X_BITS) {
            return x;
        }
        return x + x * eval_poly_ratio(x * x);
    }

    const double w = 1.0 - std::fabs(x);
    const double t = w * 0.5;
    const double r = eval_poly_ratio(t);
    const double s = std::sqrt(t);
    double out = 0.0;
    if ((ux >> 32) >= ASIN_0975_HI) {
        out = PIO2_HI - (2.0 * (s + s * r) - PIO2_LO);
    } else {
        const double w_hi = trunc_low32(s);
        const double c = (t - w_hi * w_hi) / (s + w_hi);
        const double p = 2.0 * s * r - (PIO2_LO - 2.0 * c);
        const double q = PIO4_HI - 2.0 * w_hi;
        out = PIO4_HI - (p - q);
    }
    return (bits & detail::SIGN_MASK) != 0 ? -out : out;
}

double acos(double x) {
    const std::uint64_t bits = std::bit_cast<std::uint64_t>(x);
    const std::uint64_t ux = bits & detail::ABS_MASK;
    const bool neg = (bits & detail::SIGN_MASK) != 0;

    if (ux > ONE_BITS) {
        return detail::quiet_nan();
    }
    if (ux == ONE_BITS) {
        return neg ? (PI_HI + 2.0 * PIO2_LO) : 0.0;
    }
    if (ux < HALF_BITS) {
        if ((ux >> 32) <= ACOS_TINY_HI) {
            return PIO2_HI + PIO2_LO;
        }
        const double r = eval_poly_ratio(x * x);
        return PIO2_HI - (x - (PIO2_LO - x * r));
    }
    if (neg) {
        const double z = (1.0 + x) * 0.5;
        const double s = std::sqrt(z);
        const double r = eval_poly_ratio(z);
        const double w = r * s - PIO2_LO;
        return PI_HI - 2.0 * (s + w);
    }

    const double z = (1.0 - x) * 0.5;
    const double s = std::sqrt(z);
    const double df = trunc_low32(s);
    const double c = (z - df * df) / (s + df);
    const double r = eval_poly_ratio(z);
    const double w = r * s + c;
    return 2.0 * (df + w);
}

} // namespace nscad::kernel::math
