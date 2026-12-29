// NSCAD 2D CAD Kernel - exact orientation sign for double coordinates.
//
// orient_sign(a, b, c) is the exact sign of (b - a) x (c - a) for finite
// doubles whose partial products neither overflow nor underflow: every
// coordinate within MAX_COORDINATE and every nonzero coordinate at least
// 2^-400 in magnitude. Precondition: exact_range_ok on a, b, and c.
// Debug builds assert that. The return is only -1, 0, or +1.
// A floating filter with Shewchuk's ccwerrboundA decides
// most calls; otherwise the differences are split exactly (two_diff),
// every partial product is split exactly (fma), and the sixteen terms are
// summed into a nonoverlapping expansion whose largest component carries
// the sign. Used by the offset_rings output check and, through
// exact_crossing.hpp, by the polygon boolean's proper crossing test;
// is_simple and the boolean's coincidence test keep the tolerance-based
// predicate.
#pragma once

#include "nscad/geometry.hpp"
#include "nscad/precision.hpp"
#include <cassert>
#include <cmath>
#include <cstddef>
#include <limits>

namespace nscad::kernel::detail::exact {

inline void two_sum(double a, double b, double& x, double& y) noexcept {
    x = a + b;
    const double bv = x - a;
    const double av = x - bv;
    y = (a - av) + (b - bv);
}

inline void two_prod(double a, double b, double& x, double& y) noexcept {
    x = a * b;
    y = std::fma(a, b, -x);
}

// Adds b into the nonoverlapping, increasing expansion e[0..n) with zero
// elimination (Shewchuk grow_expansion). e must have space for n + 1.
inline std::size_t grow(double* e, std::size_t n, double b) noexcept {
    double q = b;
    std::size_t m = 0;
    for (std::size_t i = 0; i < n; ++i) {
        double sum = 0.0;
        double err = 0.0;
        two_sum(q, e[i], sum, err);
        if (std::fpclassify(err) != FP_ZERO) {
            e[m++] = err;
        }
        q = sum;
    }
    if (std::fpclassify(q) != FP_ZERO) {
        e[m++] = q;
    }
    return m;
}

[[nodiscard]] inline bool exact_range_ok(const Point2D& p) noexcept {
    const double tiny = std::ldexp(1.0, -400);
    const auto ok = [tiny](double v) {
        const double a = std::abs(v);
        return std::isfinite(v) && a <= policy::MAX_COORDINATE && (std::fpclassify(v) == FP_ZERO || a >= tiny);
    };
    return ok(p.x) && ok(p.y);
}

// Precondition: exact_range_ok(a), exact_range_ok(b), and exact_range_ok(c).
// Debug builds assert it. There is no non-finite sentinel; the return is
// only -1, 0, or +1. A release build (NDEBUG) does not check.
[[nodiscard]] inline int orient_sign(const Point2D& a, const Point2D& b, const Point2D& c) noexcept {
    assert(exact_range_ok(a) && exact_range_ok(b) && exact_range_ok(c));
    const double eps = std::numeric_limits<double>::epsilon() / 2.0;
    const double det_left = (b.x - a.x) * (c.y - a.y);
    const double det_right = (b.y - a.y) * (c.x - a.x);
    const double det = det_left - det_right;
    const double bound = (3.0 + 16.0 * eps) * eps * (std::abs(det_left) + std::abs(det_right));
    if (det > bound) {
        return 1;
    }
    if (-det > bound) {
        return -1;
    }
    double u[2][2];
    double v[2][2];
    two_sum(b.x, -a.x, u[0][0], u[0][1]);
    two_sum(b.y, -a.y, u[1][0], u[1][1]);
    two_sum(c.x, -a.x, v[0][0], v[0][1]);
    two_sum(c.y, -a.y, v[1][0], v[1][1]);
    double e[17];
    std::size_t n = 0;
    for (int i = 0; i < 2; ++i) {
        for (int j = 0; j < 2; ++j) {
            double hi = 0.0;
            double lo = 0.0;
            two_prod(u[0][i], v[1][j], hi, lo);
            n = grow(e, n, lo);
            n = grow(e, n, hi);
            two_prod(u[1][i], v[0][j], hi, lo);
            n = grow(e, n, -lo);
            n = grow(e, n, -hi);
        }
    }
    for (std::size_t i = n; i-- > 0;) {
        if (std::fpclassify(e[i]) != FP_ZERO) {
            return e[i] > 0.0 ? 1 : -1;
        }
    }
    return 0;
}

// Ordered equality, not a bitwise compare. +0 equals -0. +Inf equals +Inf
// and -Inf equals -Inf. NaN is equal to no value, including another NaN.
// operator== is not used, so -Wfloat-equal stays quiet.
[[nodiscard]] inline bool same_value(double a, double b) noexcept {
    if (std::isnan(a) || std::isnan(b)) {
        return false;
    }
    return !(a < b) && !(b < a);
}

// A NaN in either coordinate is not the same point.
[[nodiscard]] inline bool same_point(const Point2D& a, const Point2D& b) noexcept {
    return same_value(a.x, b.x) && same_value(a.y, b.y);
}

// c is known collinear with a and b: true when c lies on the closed
// segment a-b (exact coordinate comparisons).
[[nodiscard]] inline bool on_closed_segment(const Point2D& a, const Point2D& b,
                                            const Point2D& c) noexcept {
    return std::fmin(a.x, b.x) <= c.x && c.x <= std::fmax(a.x, b.x) &&
           std::fmin(a.y, b.y) <= c.y && c.y <= std::fmax(a.y, b.y);
}

// Closed segments a-b and c-d share at least one point.
[[nodiscard]] inline bool segments_meet(const Point2D& a, const Point2D& b, const Point2D& c,
                                        const Point2D& d) noexcept {
    if (std::fmax(a.x, b.x) < std::fmin(c.x, d.x) || std::fmax(c.x, d.x) < std::fmin(a.x, b.x) ||
        std::fmax(a.y, b.y) < std::fmin(c.y, d.y) || std::fmax(c.y, d.y) < std::fmin(a.y, b.y)) {
        return false;
    }
    const int o1 = orient_sign(a, b, c);
    const int o2 = orient_sign(a, b, d);
    const int o3 = orient_sign(c, d, a);
    const int o4 = orient_sign(c, d, b);
    if (o1 * o2 < 0 && o3 * o4 < 0) {
        return true;
    }
    return (o1 == 0 && on_closed_segment(a, b, c)) || (o2 == 0 && on_closed_segment(a, b, d)) ||
           (o3 == 0 && on_closed_segment(c, d, a)) || (o4 == 0 && on_closed_segment(c, d, b));
}

} // namespace nscad::kernel::detail::exact
