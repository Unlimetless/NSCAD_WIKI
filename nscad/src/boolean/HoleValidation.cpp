// HoleValidation.cpp - one owner of hole and well-formed region checks.
#include "internal/hole_validation.hpp"
#include "nscad/math.hpp"
#include "nscad/precision.hpp"
#include "internal/polygon_boolean_internal.hpp"
#include "internal/segment_sweep.hpp"
#include "internal/work_budget.hpp"

#include <cmath>
#include <cstddef>
#include <vector>

namespace nscad::kernel {
namespace internal {
namespace {

[[nodiscard]] bool on_boundary(const Polygon2D& poly, const Point2D& p) noexcept {
    const std::size_t n = poly.size();
    for (std::size_t i = 0; i < n; ++i) {
        if (!detail::charge_work()) {
            return false;
        }
        if (coincident(p, poly[i], poly[(i + 1) % n])) {
            return true;
        }
    }
    return false;
}

[[nodiscard]] bool edges_meet(const Point2D& a, const Point2D& b, const Point2D& c,
                              const Point2D& d) noexcept {
    if (!detail::charge_work()) {
        return false;
    }
    if (coincident(a, c, d) || coincident(b, c, d) || coincident(c, a, b) ||
        coincident(d, a, b)) {
        return true;
    }
    if (Geometry::segments_overlap(a, b, c, d)) {
        return true;
    }
    Point2D hit{};
    return Geometry::intersect_segments(a, b, c, d, hit);
}

[[nodiscard]] bool rings_meet(const Polygon2D& a, const Polygon2D& b) noexcept {
    std::vector<detail::SweepSegment> sa = detail::ring_sweep_segments(a.vertices);
    std::vector<detail::SweepSegment> sb = detail::ring_sweep_segments(b.vertices);
    std::vector<std::pair<std::size_t, std::size_t>> cand;
    if (!detail::sweep_cross_pairs(sa, sb, policy::GEOMETRIC_EPS, cand)) {
        return true;
    }
    for (const auto& pair : cand) {
        if (edges_meet(a[pair.first], a[(pair.first + 1) % a.size()], b[pair.second],
                       b[(pair.second + 1) % b.size()])) {
            return true;
        }
        if (detail::budget_exceeded()) {
            return true;
        }
    }
    return false;
}

[[nodiscard]] bool same_point(const Point2D& a, const Point2D& b) noexcept {
    return coincident(a, b, b);
}

[[nodiscard]] bool strictly_inside_hole(const Polygon2D& hole, const Point2D& p) noexcept {
    return hole.contains_point(p) && !on_boundary(hole, p);
}

// Counter-clockwise delta in [0, TWO_PI). Identical angles return 0, so
// same_ray recognises one ray compared with itself.
[[nodiscard]] double ccw_delta(double from, double to) noexcept {
    double delta = to - from;
    while (delta < 0.0) {
        delta += TWO_PI;
    }
    while (delta >= TWO_PI) {
        delta -= TWO_PI;
    }
    return delta;
}

}  // namespace

bool same_ray(const Point2D& a, const Point2D& b) noexcept {
    const double aa = math::atan2(a.y, a.x);
    const double bb = math::atan2(b.y, b.x);
    const double d1 = ccw_delta(aa, bb);
    const double d2 = ccw_delta(bb, aa);
    return d1 <= policy::ANGLE_EPS || d2 <= policy::ANGLE_EPS;
}

namespace {

[[nodiscard]] bool ray_strictly_inside_sector(const Point2D& r0, const Point2D& r1,
                                              const Point2D& d) noexcept {
    if (same_ray(d, r0) || same_ray(d, r1)) {
        return false;
    }
    const double span = ccw_delta(math::atan2(r0.y, r0.x), math::atan2(r1.y, r1.x));
    const double to_d = ccw_delta(math::atan2(r0.y, r0.x), math::atan2(d.y, d.x));
    return to_d > policy::ANGLE_EPS && to_d + policy::ANGLE_EPS < span;
}

void interior_rays(const Polygon2D& hole, std::size_t i, Point2D& r0, Point2D& r1) noexcept {
    const std::size_t n = hole.size();
    const Point2D& prev = hole[(i + n - 1) % n];
    const Point2D& next = hole[(i + 1) % n];
    const Point2D& v = hole[i];
    if (hole.signed_area() > 0.0) {
        r0 = next - v;
        r1 = prev - v;
    } else {
        r0 = prev - v;
        r1 = next - v;
    }
}

[[nodiscard]] bool wedges_overlap_at(const Polygon2D& a, std::size_t ia, const Polygon2D& b,
                                     std::size_t ib) noexcept {
    Point2D a0{};
    Point2D a1{};
    Point2D b0{};
    Point2D b1{};
    interior_rays(a, ia, a0, a1);
    interior_rays(b, ib, b0, b1);
    const bool same = (same_ray(a0, b0) && same_ray(a1, b1)) || (same_ray(a0, b1) && same_ray(a1, b0));
    if (same) {
        return true;
    }
    return ray_strictly_inside_sector(b0, b1, a0) || ray_strictly_inside_sector(b0, b1, a1) ||
           ray_strictly_inside_sector(a0, a1, b0) || ray_strictly_inside_sector(a0, a1, b1);
}

[[nodiscard]] bool hole_samples_inside(const Polygon2D& inner, const Polygon2D& outer) noexcept {
    for (std::size_t i = 0; i < inner.size(); ++i) {
        if (!detail::charge_work()) {
            return true;
        }
        if (strictly_inside_hole(outer, inner[i])) {
            return true;
        }
        const Point2D mid{(inner[i].x + inner[(i + 1) % inner.size()].x) * 0.5,
                          (inner[i].y + inner[(i + 1) % inner.size()].y) * 0.5};
        if (strictly_inside_hole(outer, mid)) {
            return true;
        }
    }
    return false;
}

[[nodiscard]] bool same_segment(const Point2D& a0, const Point2D& a1, const Point2D& b0,
                                const Point2D& b1) noexcept {
    return (same_point(a0, b0) && same_point(a1, b1)) || (same_point(a0, b1) && same_point(a1, b0));
}

[[nodiscard]] bool endpoint_strictly_on(const Point2D& p, const Point2D& s0,
                                        const Point2D& s1) noexcept {
    return coincident(p, s0, s1) && !same_point(p, s0) && !same_point(p, s1);
}

[[nodiscard]] bool positive_length_overlap(const Point2D& a0, const Point2D& a1, const Point2D& b0,
                                           const Point2D& b1) noexcept {
    if (!Geometry::segments_overlap(a0, a1, b0, b1)) {
        return false;
    }
    if (same_segment(a0, a1, b0, b1)) {
        return true;
    }
    return endpoint_strictly_on(a0, b0, b1) || endpoint_strictly_on(a1, b0, b1) ||
           endpoint_strictly_on(b0, a0, a1) || endpoint_strictly_on(b1, a0, a1);
}

[[nodiscard]] bool holes_conflict(const Polygon2D& a, const Polygon2D& b) noexcept {
    for (std::size_t i = 0; i < a.size(); ++i) {
        const Point2D& a0 = a[i];
        const Point2D& a1 = a[(i + 1) % a.size()];
        for (std::size_t j = 0; j < b.size(); ++j) {
            if (!detail::charge_work()) {
                return true;
            }
            const Point2D& b0 = b[j];
            const Point2D& b1 = b[(j + 1) % b.size()];
            if (positive_length_overlap(a0, a1, b0, b1)) {
                return true;
            }
            const bool a0_on_b = coincident(a0, b0, b1);
            const bool a1_on_b = coincident(a1, b0, b1);
            const bool b0_on_a = coincident(b0, a0, a1);
            const bool b1_on_a = coincident(b1, a0, a1);
            if ((a0_on_b && !same_point(a0, b0) && !same_point(a0, b1)) ||
                (a1_on_b && !same_point(a1, b0) && !same_point(a1, b1)) ||
                (b0_on_a && !same_point(b0, a0) && !same_point(b0, a1)) ||
                (b1_on_a && !same_point(b1, a0) && !same_point(b1, a1))) {
                return true;
            }
            Point2D hit{};
            if (Geometry::intersect_segments(a0, a1, b0, b1, hit) && !same_point(hit, a0) &&
                !same_point(hit, a1) && !same_point(hit, b0) && !same_point(hit, b1)) {
                return true;
            }
        }
    }
    if (hole_samples_inside(a, b) || hole_samples_inside(b, a)) {
        return true;
    }
    for (std::size_t i = 0; i < a.size(); ++i) {
        for (std::size_t j = 0; j < b.size(); ++j) {
            if (!detail::charge_work()) {
                return true;
            }
            if (same_point(a[i], b[j]) && wedges_overlap_at(a, i, b, j)) {
                return true;
            }
        }
    }
    return detail::budget_exceeded();
}

[[nodiscard]] bool charge_simple(const Polygon2D& ring) noexcept {
    (void)ring;
    return detail::charge_work();
}

}  // namespace

bool hole_strictly_inside(const Polygon2D& hole, const Polygon2D& outer) noexcept {
    for (std::size_t i = 0; i < hole.size(); ++i) {
        if (!detail::charge_work()) {
            return false;
        }
        if (!outer.contains_point(hole[i]) || on_boundary(outer, hole[i])) {
            return false;
        }
    }
    return !rings_meet(hole, outer);
}

bool holes_disjoint(const std::vector<Polygon2D>& holes) noexcept {
    for (std::size_t i = 0; i < holes.size(); ++i) {
        for (std::size_t j = i + 1; j < holes.size(); ++j) {
            if (holes_conflict(holes[i], holes[j])) {
                return false;
            }
        }
    }
    return true;
}

bool well_formed(const Region& r) noexcept {
    if (!charge_simple(r.outer) || !r.outer.is_simple()) {
        return false;
    }
    for (const Polygon2D& hole : r.holes) {
        if (!charge_simple(hole) || !hole.is_simple() || !hole_strictly_inside(hole, r.outer)) {
            return false;
        }
    }
    return holes_disjoint(r.holes);
}

KernelError check_region(const Region& r) noexcept {
    const KernelError valid = validate(r);
    if (valid != KernelError::None) {
        return valid;
    }
    if (!charge_simple(r.outer) || !r.outer.is_simple()) {
        return detail::budget_exceeded() ? KernelError::WorkBudgetExceeded
                                         : KernelError::SelfIntersectingPolygon;
    }
    for (const Polygon2D& hole : r.holes) {
        if (!charge_simple(hole) || !hole.is_simple()) {
            return detail::budget_exceeded() ? KernelError::WorkBudgetExceeded
                                             : KernelError::SelfIntersectingPolygon;
        }
        if (!hole_strictly_inside(hole, r.outer)) {
            return detail::budget_exceeded() ? KernelError::WorkBudgetExceeded
                                             : KernelError::BooleanTopologyError;
        }
    }
    if (!holes_disjoint(r.holes)) {
        return detail::budget_exceeded() ? KernelError::WorkBudgetExceeded
                                         : KernelError::BooleanTopologyError;
    }
    return KernelError::None;
}

}  // namespace internal
}  // namespace nscad::kernel
