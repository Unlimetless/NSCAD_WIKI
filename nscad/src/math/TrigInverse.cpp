#if defined(_MSC_VER) && !defined(__clang__)
#  pragma fp_contract(off)
#elif defined(__clang__)
#  pragma STDC FP_CONTRACT OFF
#endif

// NSCAD 2D CAD Kernel - Deterministic Inverse Trigonometric Functions
#include "nscad/math.hpp"
#include "math/TrigReduce.hpp"

#include <bit>
#include <cmath>
#include <cstdint>

namespace nscad::kernel::math {

namespace {

// fdlibm s_atan.c band thresholds
inline constexpr std::uint64_t ATAN_7_16   = UINT64_C(0x3fdc000000000000); // 7/16 = 0.4375
inline constexpr std::uint64_t ATAN_11_16  = UINT64_C(0x3fe6000000000000); // 11/16 = 0.6875
inline constexpr std::uint64_t ATAN_19_16  = UINT64_C(0x3ff3000000000000); // 19/16 = 1.1875
inline constexpr std::uint64_t ATAN_39_16  = UINT64_C(0x4003800000000000); // 39/16 = 2.4375
inline constexpr std::uint64_t ATAN_HUGE   = UINT64_C(0x4410000000000000); // 2^66
inline constexpr std::uint64_t INF_BITS    = UINT64_C(0x7ff0000000000000); // +Inf
inline constexpr std::uint64_t ONE_BITS    = UINT64_C(0x3ff0000000000000); // 1.0

// fdlibm s_atan.c constants
inline const double ATAN_HI[4] = {
    std::bit_cast<double>(UINT64_C(0x3fddac670561bb4f)), // 4.63647609000806093515e-01
    std::bit_cast<double>(UINT64_C(0x3fe921fb54442d18)), // 7.85398163397448278999e-01
    std::bit_cast<double>(UINT64_C(0x3fef730bd281f69b)), // 9.82793723247329054082e-01
    std::bit_cast<double>(UINT64_C(0x3ff921fb54442d18)), // 1.57079632679489655800e+00
};

inline const double ATAN_LO[4] = {
    std::bit_cast<double>(UINT64_C(0x3c7a2b7f222f65e2)), // 2.26987774529616870924e-17
    std::bit_cast<double>(UINT64_C(0x3c81a62633145c07)), // 3.06161699786838301793e-17
    std::bit_cast<double>(UINT64_C(0x3c7007887af0cbbd)), // 1.39033110312309984516e-17
    std::bit_cast<double>(UINT64_C(0x3c91a62633145c07)), // 6.12323399573676603587e-17
};

inline const double AT0  = std::bit_cast<double>(UINT64_C(0x3fd555555555550d)); //  3.33333333333329318027e-01
inline const double AT1  = std::bit_cast<double>(UINT64_C(0xbfc999999998ebc4)); // -1.99999999998764832476e-01
inline const double AT2  = std::bit_cast<double>(UINT64_C(0x3fc24924920083ff)); //  1.42857142725034663711e-01
inline const double AT3  = std::bit_cast<double>(UINT64_C(0xbfbc71c6fe231671)); // -1.11111104054623557880e-01
inline const double AT4  = std::bit_cast<double>(UINT64_C(0x3fb745cdc54c206e)); //  9.09088713343650656196e-02
inline const double AT5  = std::bit_cast<double>(UINT64_C(0xbfb3b0f2af749a6d)); // -7.69187620504482999495e-02
inline const double AT6  = std::bit_cast<double>(UINT64_C(0x3fb10d66a0d03d51)); //  6.66107313738753120669e-02
inline const double AT7  = std::bit_cast<double>(UINT64_C(0xbfadde2d52defd9a)); // -5.83357013379057348645e-02
inline const double AT8  = std::bit_cast<double>(UINT64_C(0x3fa97b4b24760deb)); //  4.97687799461593236017e-02
inline const double AT9  = std::bit_cast<double>(UINT64_C(0xbfa2b4442c6a6c2f)); // -3.65315727442169155270e-02
inline const double AT10 = std::bit_cast<double>(UINT64_C(0x3f90ad3ae322da11)); //  1.62858201153657823623e-02

// fdlibm e_atan2.c constants
inline const double PI_O_4 = std::bit_cast<double>(UINT64_C(0x3fe921fb54442d18)); // 7.8539816339744827900e-01
inline const double PI_O_2 = std::bit_cast<double>(UINT64_C(0x3ff921fb54442d18)); // 1.5707963267948965580e+00
inline const double PI_HI  = std::bit_cast<double>(UINT64_C(0x400921fb54442d18)); // 3.1415926535897931160e+00
inline const double PI_LO  = std::bit_cast<double>(UINT64_C(0x3ca1a62633145c07)); // 1.2246467991473531772e-16

} // namespace

double atan(double x) {
    const std::uint64_t bits = std::bit_cast<std::uint64_t>(x);
    const std::uint64_t ux = bits & detail::ABS_MASK;
    if (ux > INF_BITS) {
        return detail::quiet_nan();
    }

    const bool neg = (bits & detail::SIGN_MASK) != 0;
    if (ux >= ATAN_HUGE) {
        const double half_pi = ATAN_HI[3] + ATAN_LO[3];
        return neg ? -half_pi : half_pi;
    }

    if (ux < detail::TINY_X_BITS) {
        return x;
    }

    double ax = std::fabs(x);
    int id = -1;
    if (ux >= ATAN_7_16) {
        if (ux < ATAN_11_16) {
            id = 0;
            ax = (2.0 * ax - 1.0) / (2.0 + ax);
        } else if (ux < ATAN_19_16) {
            id = 1;
            ax = (ax - 1.0) / (ax + 1.0);
        } else if (ux < ATAN_39_16) {
            id = 2;
            ax = (ax - 1.5) / (1.0 + 1.5 * ax);
        } else {
            id = 3;
            ax = -1.0 / ax;
        }
    }

    const double z = ax * ax;
    const double w = z * z;
    const double s1 = z * (AT0 + w * (AT2 + w * (AT4 + w * (AT6 + w * (AT8 + w * AT10)))));
    const double s2 = w * (AT1 + w * (AT3 + w * (AT5 + w * (AT7 + w * AT9))));

    double res = 0.0;
    if (id < 0) {
        res = ax - ax * (s1 + s2);
    } else {
        res = ATAN_HI[id] - ((ax * (s1 + s2) - ATAN_LO[id]) - ax);
    }
    return neg ? -res : res;
}

double atan2(double y, double x) {
    const std::uint64_t bits_y = std::bit_cast<std::uint64_t>(y);
    const std::uint64_t bits_x = std::bit_cast<std::uint64_t>(x);
    const std::uint64_t uy = bits_y & detail::ABS_MASK;
    const std::uint64_t ux = bits_x & detail::ABS_MASK;

    if (uy > INF_BITS || ux > INF_BITS) {
        return detail::quiet_nan();
    }

    if (bits_x == ONE_BITS) {
        return atan(y);
    }

    std::uint64_t m = ((bits_y >> 63) & UINT64_C(1)) | ((bits_x >> 62) & UINT64_C(2));

    if (uy == 0) {
        switch (m) {
            case 0:
            case 1:
                return y;
            case 2:
                return PI_HI;
            default:
                return -PI_HI;
        }
    }

    if (ux == 0) {
        return (bits_y & detail::SIGN_MASK) != 0 ? -PI_O_2 : PI_O_2;
    }

    if (ux == INF_BITS) {
        if (uy == INF_BITS) {
            switch (m) {
                case 0:
                    return PI_O_4;
                case 1:
                    return -PI_O_4;
                case 2:
                    return 3.0 * PI_O_4;
                default:
                    return -3.0 * PI_O_4;
            }
        }
        switch (m) {
            case 0:
                return 0.0;
            case 1:
                return -0.0;
            case 2:
                return PI_HI;
            default:
                return -PI_HI;
        }
    }

    if (uy == INF_BITS) {
        return (bits_y & detail::SIGN_MASK) != 0 ? -PI_O_2 : PI_O_2;
    }

    const int ey = static_cast<int>(uy >> 52);
    const int ex = static_cast<int>(ux >> 52);
    const int k = ey - ex;
    double z = 0.0;
    if (k > 60) {
        z = PI_O_2 + 0.5 * PI_LO;
        m &= UINT64_C(1);
    } else if (m >= 2 && k < -60) {
        z = 0.0;
    } else {
        z = atan(std::fabs(y / x));
    }

    switch (m) {
        case 0:
            return z;
        case 1:
            return -z;
        case 2:
            return PI_HI - (z - PI_LO);
        default:
            return (z - PI_LO) - PI_HI;
    }
}

} // namespace nscad::kernel::math
