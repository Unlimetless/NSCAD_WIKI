// NSCAD 2D CAD Kernel - INTERNAL ellipse helpers shared by Ellipse.cpp
// (point, box, closest point, tessellation, line hits) and
// EllipseIntersect.cpp (circle/arc/ellipse intersections).
// WARNING: PRIVATE HEADER. Not installed.
#ifndef NSCAD_SRC_INTERNAL_ELLIPSE_INTERNAL_HPP
#define NSCAD_SRC_INTERNAL_ELLIPSE_INTERNAL_HPP

#include "nscad/geometry.hpp"
#include "nscad/math.hpp"
#include "nscad/precision.hpp"
#include "internal/angle_reduce.hpp"
#include "internal/finite_point.hpp"
#include "internal/tolerance.hpp"

#include <cmath>
#include <limits>

namespace nscad::kernel::ellipse {

[[nodiscard]] inline Point2D nan_point() noexcept {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    return {nan, nan};
}

[[nodiscard]] inline Point2D minor_vec_of(const Point2D& major_axis, double axis_ratio) noexcept {
    return {-major_axis.y * axis_ratio, major_axis.x * axis_ratio};
}

[[nodiscard]] inline bool valid_ratio(double axis_ratio) noexcept {
    return std::isfinite(axis_ratio) && axis_ratio > 0.0 && axis_ratio <= 1.0;
}

[[nodiscard]] inline bool valid_ellipse(const Point2D& center, const Point2D& major_axis,
                                        double axis_ratio) noexcept {
    if (!finite_pt(center) || !finite_pt(major_axis) || !valid_ratio(axis_ratio)) {
        return false;
    }
    const double a_len = major_axis.length();
    return std::isfinite(a_len) && !policy::is_zero(a_len);
}

[[nodiscard]] inline Point2D eval_point(const Point2D& center, const Point2D& major_axis,
                                        const Point2D& minor_vec, double t) noexcept {
    double s = 0.0;
    double c = 0.0;
    detail::sincos_reduced(t, s, c);
    return center + major_axis * c + minor_vec * s;
}

inline void ellipse_span(double start_angle, double end_angle, double& ns, double& span,
                         bool& full) noexcept {
    ns = Geometry::normalize_angle(start_angle);
    const double ne = Geometry::normalize_angle(end_angle);
    span = ne - ns;
    if (span < 0.0) {
        span += TWO_PI;
    }
    full = span <= policy::ANGLE_EPS || span >= TWO_PI - policy::ANGLE_EPS;
}

[[nodiscard]] inline bool recover_param(const Point2D& hit, const Point2D& center,
                                        const Point2D& major_axis, const Point2D& minor_vec,
                                        double& t) noexcept {
    const double a2 = major_axis.length_sq();
    const double b2 = minor_vec.length_sq();
    if (!(a2 > 0.0) || !(b2 > 0.0)) {
        return false;
    }
    const Point2D rel = hit - center;
    const double c = rel.dot(major_axis) / a2;
    const double s = rel.dot(minor_vec) / b2;
    if (!std::isfinite(c) || !std::isfinite(s)) {
        return false;
    }
    t = math::atan2(s, c);
    return std::isfinite(t);
}

[[nodiscard]] inline bool on_partial_arc(const Point2D& hit, double t, const Point2D& start_pt,
                                         const Point2D& end_pt, double ns, double span) noexcept {
    if (hit.distance_to(start_pt) <= policy::GEOMETRIC_EPS ||
        hit.distance_to(end_pt) <= policy::GEOMETRIC_EPS) {
        return true;
    }
    double cur = Geometry::normalize_angle(t);
    if (!std::isfinite(cur)) {
        return false;
    }
    if (cur < ns) {
        cur += TWO_PI;
    }
    return cur >= ns && cur <= ns + span;
}

[[nodiscard]] inline double ccw_delta(double t0, double t1) noexcept {
    double d = t1 - t0;
    if (d < 0.0) {
        d += TWO_PI;
    }
    return d;
}

} // namespace nscad::kernel::ellipse

#endif // NSCAD_SRC_INTERNAL_ELLIPSE_INTERNAL_HPP
