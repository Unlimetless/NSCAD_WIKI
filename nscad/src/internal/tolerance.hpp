// NSCAD 2D CAD Kernel - tolerance rules derived from the one distance
// tolerance, policy::GEOMETRIC_EPS (1e-6, the same-point distance).
//
// Boundary with include/nscad/precision.hpp:
//   precision.hpp defines the fundamental scalar tolerances and raw scalar
//   predicates (nearly_equal, is_zero). This internal header holds the
//   length-scaled, radius-scaled, and magnitude-scaled predicates derived
//   from GEOMETRIC_EPS, ANGLE_ABS, and CLEARANCE_SLACK.
//
// A parameter t on a segment of length L is a distance only once
// it is multiplied by L: a fixed tolerance on t (1e-6) was 1 cm on a 10 km
// segment and 10 nm on a 1 cm line. Each rule below is the same-point rule
// applied to t L. Kernel-only, so it is compiled with the kernel flags.
#pragma once

#include "nscad/precision.hpp"
#include <algorithm>
#include <cmath>
#include <limits>

namespace nscad::kernel::detail {

// t is more than GEOMETRIC_EPS away from both ends of the segment.
[[nodiscard]] inline bool param_inside(double t, double len) noexcept {
    return t * len > policy::GEOMETRIC_EPS && (1.0 - t) * len > policy::GEOMETRIC_EPS;
}

// t lies more than GEOMETRIC_EPS before the start of the segment.
[[nodiscard]] inline bool param_before_start(double t, double len) noexcept {
    return -t * len > policy::GEOMETRIC_EPS;
}

// t lies more than GEOMETRIC_EPS beyond the end of the segment.
[[nodiscard]] inline bool param_after_end(double t, double len) noexcept {
    return (t - 1.0) * len > policy::GEOMETRIC_EPS;
}

// s is on the segment, or beyond an end by at most GEOMETRIC_EPS.
[[nodiscard]] inline bool param_on_segment(double s, double len) noexcept {
    return -s * len <= policy::GEOMETRIC_EPS && (s - 1.0) * len <= policy::GEOMETRIC_EPS;
}

// t1 and t2 on one segment name the same point.
[[nodiscard]] inline bool same_param(double t1, double t2, double len) noexcept {
    return std::abs(t1 - t2) * len <= policy::GEOMETRIC_EPS;
}

// On an arc of radius r an angle is a distance once multiplied by
// r: two directions closer than this name the same point on the arc.
// Both signed zeros are a point and return +Inf. A negative, NaN, or
// infinite r is not a radius and returns quiet_NaN, not ANGLE_ABS.
// Any positive finite r, including a denormal and a value above
// MAX_COORDINATE, keeps max(ANGLE_ABS, GEOMETRIC_EPS / r).
[[nodiscard]] inline double arc_angle_tol(double r) noexcept {
    if (std::fpclassify(r) == FP_ZERO) {
        return std::numeric_limits<double>::infinity();
    }
    if (!(r > 0.0) || !std::isfinite(r)) {
        return std::numeric_limits<double>::quiet_NaN();
    }
    return std::max(policy::ANGLE_ABS, policy::GEOMETRIC_EPS / r);
}

// A length far reaches need when it falls short by at most
// GEOMETRIC_EPS: the point it falls short of is its end.
[[nodiscard]] inline bool length_reaches(double far, double need) noexcept {
    return far >= need - policy::GEOMETRIC_EPS;
}

// Rounding allowance (metres) for offset clearance and shifted-line matching:
// CLEARANCE_SLACK (1 nm) at drawing scale, growing to 64 ULPs at large
// coordinates (e.g. near MAX_COORDINATE where 1 ULP is ~1.49e-8 m).
[[nodiscard]] inline double clearance_slack(double magnitude) noexcept {
    return std::max(policy::CLEARANCE_SLACK,
                    64.0 * std::numeric_limits<double>::epsilon() * std::abs(magnitude));
}

// Closed degeneracy predicate for squared lengths (m^2): true when
// len_sq <= MIN_LEN_SQ or len_sq is NaN (fail-closed).
[[nodiscard]] inline bool is_degenerate_length_sq(double len_sq) noexcept {
    return !(len_sq > policy::MIN_LEN_SQ);
}

// Relative parallelism threshold for two finite segments of lengths len1, len2:
// max(ANGLE_ABS, min(PARALLEL_REL_TOL, GEOMETRIC_EPS / max(len1, len2))).
// Caps at PARALLEL_REL_TOL for short segments (max_len <= 10 m), scales as
// GEOMETRIC_EPS / max_len above 10 m so the far-end offset stays at
// GEOMETRIC_EPS, and floors at ANGLE_ABS (1e-14).
// Returns quiet_NaN on non-finite or non-positive lengths (fail-closed).
[[nodiscard]] inline double segment_parallel_tol(double len1, double len2) noexcept {
    if (!std::isfinite(len1) || !std::isfinite(len2) || !(len1 > 0.0) || !(len2 > 0.0)) {
        return std::numeric_limits<double>::quiet_NaN();
    }
    const double max_len = std::max(len1, len2);
    return std::max(policy::ANGLE_ABS,
                    std::min(policy::PARALLEL_REL_TOL, policy::GEOMETRIC_EPS / max_len));
}

} // namespace nscad::kernel::detail
