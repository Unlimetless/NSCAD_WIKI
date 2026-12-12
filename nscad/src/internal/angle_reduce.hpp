#if defined(_MSC_VER) && !defined(__clang__)
#  pragma fp_contract(off)
#elif defined(__clang__)
#  pragma STDC FP_CONTRACT OFF
#endif

// NSCAD 2D CAD Kernel - INTERNAL large-angle reduction.
//
// math::sin, math::cos, math::sincos, and math::tan stay contracted to
// |x| <= 2^20 and still return quiet NaN past that bound.
// sincos_reduced evaluates stored angles. It calls math::sincos when
// |a| <= 2^20 (bit-identical, including -0 and NaN) and the Payne-Hanek
// reducer when |a| > 2^20. Neither branch calls libm fmod.
// reduce_large_angle is still the identity for |a| <= 2^20. Above that
// it returns one double in (-pi, pi]. That double is not the 1 ULP tail.
// Callers that need sin and cos use sincos_reduced.
//
// WARNING: PRIVATE HEADER. Not installed. Public API is in include/nscad/*.hpp.
#ifndef NSCAD_SRC_INTERNAL_ANGLE_REDUCE_HPP
#define NSCAD_SRC_INTERNAL_ANGLE_REDUCE_HPP

#include "nscad/geometry.hpp"
#include "math/TrigPayneHanek.hpp"

#include <bit>
#include <cmath>
#include <cstdint>

namespace nscad::kernel::detail {

void sincos_reduced(double a, double& out_sin, double& out_cos) noexcept;

[[nodiscard]] inline double reduce_large_angle(double a) noexcept {
    if (!(std::abs(a) > 1048576.0)) {
        return a;
    }
    if (!std::isfinite(a)) {
        return std::bit_cast<double>(UINT64_C(0x7ff8000000000000));
    }
    const std::uint64_t bits = std::bit_cast<std::uint64_t>(a);
    const double ax = std::bit_cast<double>(bits & UINT64_C(0x7fffffffffffffff));
    double r_hi = 0.0;
    double r_lo = 0.0;
    const int q = math::detail::reduce_pio2_large(ax, r_hi, r_lo);
    double folded = (static_cast<double>(q) * (PI * 0.5)) + (r_hi + r_lo);
    if (folded > PI) {
        folded -= TWO_PI;
    }
    if ((bits & UINT64_C(0x8000000000000000)) != 0) {
        folded = -folded;
    }
    return folded;
}

} // namespace nscad::kernel::detail

#endif