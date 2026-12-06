#if defined(_MSC_VER) && !defined(__clang__)
#  pragma fp_contract(off)
#elif defined(__clang__)
#  pragma STDC FP_CONTRACT OFF
#endif

// NSCAD 2D CAD Kernel - Deterministic Trigonometric Functions
#include "nscad/math.hpp"
#include "math/TrigReduce.hpp"

#include <bit>
#include <cmath>
#include <cstdint>

namespace nscad::kernel::math {

namespace {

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

} // namespace

void sincos(double x, double& out_sin, double& out_cos) {
    const std::uint64_t bits = std::bit_cast<std::uint64_t>(x);
    const std::uint64_t ux = bits & detail::ABS_MASK;
    if (ux > detail::MAX_RAD_BITS) {
        const double nan_val = detail::quiet_nan();
        out_sin = nan_val;
        out_cos = nan_val;
        return;
    }

    const bool neg = (bits & detail::SIGN_MASK) != 0;
    const double ax = std::fabs(x);
    double r_hi = 0.0;
    double r_lo = 0.0;
    const std::int64_t n = detail::reduce_pio2(ax, r_hi, r_lo);
    const int iy = ((std::bit_cast<std::uint64_t>(r_lo) & detail::ABS_MASK) != 0) ? 1 : 0;
    const double s = detail::kernel_sin(r_hi, r_lo, iy);
    const double c = detail::kernel_cos(r_hi, r_lo);
    eval_quadrant(n, s, c, neg, out_sin, out_cos);
}

double sin(double x) {
    double s = 0.0;
    double c = 0.0;
    sincos(x, s, c);
    return s;
}

double cos(double x) {
    double s = 0.0;
    double c = 0.0;
    sincos(x, s, c);
    return c;
}

void sincos_deg(double deg, double& out_sin, double& out_cos) {
    const std::uint64_t bits = std::bit_cast<std::uint64_t>(deg);
    const std::uint64_t ux = bits & detail::ABS_MASK;
    if (ux > detail::MAX_DEG_BITS) {
        const double nan_val = detail::quiet_nan();
        out_sin = nan_val;
        out_cos = nan_val;
        return;
    }

    const bool neg = (bits & detail::SIGN_MASK) != 0;
    const double arem = std::fabs(std::fmod(deg, 360.0));

    std::int64_t q = 0;
    double r_deg = 0.0;
    if (arem <= 45.0) {
        q = 0;
        r_deg = arem;
    } else if (arem <= 135.0) {
        q = 1;
        r_deg = arem - 90.0;
    } else if (arem <= 225.0) {
        q = 2;
        r_deg = arem - 180.0;
    } else if (arem <= 315.0) {
        q = 3;
        r_deg = arem - 270.0;
    } else {
        q = 0;
        r_deg = arem - 360.0;
    }

    const std::uint64_t ur = std::bit_cast<std::uint64_t>(r_deg) & detail::ABS_MASK;
    if (ur == 0) {
        switch (q) {
            case 0:
                out_sin = neg ? -0.0 : 0.0;
                out_cos = 1.0;
                break;
            case 1:
                out_sin = neg ? -1.0 : 1.0;
                out_cos = 0.0;
                break;
            case 2:
                out_sin = 0.0;
                out_cos = -1.0;
                break;
            default:
                out_sin = neg ? 1.0 : -1.0;
                out_cos = 0.0;
                break;
        }
        return;
    }

    const double r = r_deg * detail::DEG_TO_RAD;
    const double c = detail::kernel_cos(r, 0.0);
    // At |r_deg| == 45.0, match sin and cos bit-identically (sqrt(2)/2).
    const double s = (ur == UINT64_C(0x4046800000000000))
        ? std::copysign(c, r_deg)
        : detail::kernel_sin(r, 0.0, 0);
    eval_quadrant(q, s, c, neg, out_sin, out_cos);
}

double sin_deg(double deg) {
    double s = 0.0;
    double c = 0.0;
    sincos_deg(deg, s, c);
    return s;
}

double cos_deg(double deg) {
    double s = 0.0;
    double c = 0.0;
    sincos_deg(deg, s, c);
    return c;
}

} // namespace nscad::kernel::math
