// NSCAD 2D CAD Kernel - INTERNAL radius-scaled arc angle membership.
//
// Tests whether an angle lies on a CCW arc [start_angle, end_angle] of
// known radius using detail::arc_angle_tol(radius) (same-point GEOMETRIC_EPS
// arc-length slack at both ends, symmetric via TWO_PI - tol wrap).
//
// Contract:
//   - Negative, NaN, or non-finite radius: arc_angle_tol returns quiet_NaN
//     and this predicate returns false (fail-closed).
//   - Non-finite angle, start_angle, or end_angle: returns false.
//   - Zero radius (+0.0 or -0.0): arc_angle_tol returns +Inf; a zero-radius
//     arc is a single point at its center and matches any finite angle range.
//   - start_angle == end_angle (after normalization): treated as a full turn
//     (span = TWO_PI), matching Geometry::is_angle_on_arc.
//
// angle_on_arc_tol is the shared span walk. Geometry::is_angle_on_arc
// passes ANGLE_EPS. detail::angle_on_arc passes arc_angle_tol(radius).
//
// Used by:
//   - src/geometry/Geometry.cpp (is_angle_on_arc, intersect_line_arc)
//   - src/edit/EditTrim.cpp (cut_by_round)
//   - src/snap/SnapEngine.cpp (Circle-Arc, Arc-Arc, snap_tangent)
//
// WARNING: PRIVATE HEADER. Not installed. Public API is in include/nscad/*.hpp.
#ifndef NSCAD_SRC_INTERNAL_ARC_ANGLE_HPP
#define NSCAD_SRC_INTERNAL_ARC_ANGLE_HPP

#include "nscad/geometry.hpp"
#include "internal/tolerance.hpp"
#include <cmath>

namespace nscad::kernel::detail {

// Shared CCW span membership with an explicit angular tolerance.
// Does not inspect radius. Non-finite normalized angles fail the
// comparisons and return false.
[[nodiscard]] inline bool angle_on_arc_tol(double angle, double start_angle,
                                           double end_angle, double tol) noexcept {
    const double s = Geometry::normalize_angle(start_angle);
    const double e = Geometry::normalize_angle(end_angle);
    const double a = Geometry::normalize_angle(angle);
    double span = e - s;
    if (span <= 0.0) {
        span += TWO_PI;
    }
    double cur = a - s;
    if (cur < 0.0) {
        cur += TWO_PI;
    }
    return cur <= span + tol || cur >= TWO_PI - tol;
}

[[nodiscard]] inline bool angle_on_arc(double angle, double start_angle,
                                       double end_angle, double radius) noexcept {
    const double tol = arc_angle_tol(radius);
    if (std::isnan(tol)) {
        return false;
    }
    const double s = Geometry::normalize_angle(start_angle);
    const double e = Geometry::normalize_angle(end_angle);
    const double a = Geometry::normalize_angle(angle);
    if (!std::isfinite(s) || !std::isfinite(e) || !std::isfinite(a)) {
        return false;
    }
    return angle_on_arc_tol(angle, start_angle, end_angle, tol);
}

} // namespace nscad::kernel::detail

#endif // NSCAD_SRC_INTERNAL_ARC_ANGLE_HPP
