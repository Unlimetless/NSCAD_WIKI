// NSCAD 2D CAD Kernel - INTERNAL large-angle range guard.
//
// math::sin, math::cos, math::sincos, and math::tan are contracted for
// |x| <= 2^20 (1048576.0) and return quiet NaN beyond that bound, whereas
// stored kernel angles are only checked for isfinite. Reducing angles
// outside 2^20 with std::fmod(..., TWO_PI) keeps finite large angles
// finite and deterministic while preserving every bit within 2^20.
//
// WARNING: PRIVATE HEADER. Not installed. Public API is in include/nscad/*.hpp.
#ifndef NSCAD_SRC_INTERNAL_ANGLE_REDUCE_HPP
#define NSCAD_SRC_INTERNAL_ANGLE_REDUCE_HPP

#include "nscad/geometry.hpp"
#include <cmath>

namespace nscad::kernel::detail {

[[nodiscard]] inline double reduce_large_angle(double a) noexcept {
    if (!(std::abs(a) > 1048576.0)) {
        return a;
    }
    return std::fmod(a, TWO_PI);
}

} // namespace nscad::kernel::detail

#endif // NSCAD_SRC_INTERNAL_ANGLE_REDUCE_HPP
