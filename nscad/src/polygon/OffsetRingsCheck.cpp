// NSCAD 2D CAD Kernel - output check of the offset_rings construction.
// ACT-GEOMETRY-037 stays OPEN: the unscaled sqrt lower bounds below are
// not changed here. Exact predicates are not loosened.
//
// Every list built by offset_rings_by_boolean is checked here against
// the ORIGINAL source before it is returned, and a list that fails any
// check is not returned. The checks are exact or provably conservative
// (they may reject a correct list, never accept a wrong one):
//   - every coordinate is in the range where exact_orient is exact;
//   - every ring is simple, decided with exact orientation signs: no
//     repeated vertex, no edge that folds back on its neighbour, no two
//     non-adjacent edges that share a point;
//   - every ring is at least |distance| - GEOMETRIC_EPS from every source
//     edge: segments that meet fail (exact); otherwise a rigorous lower
//     bound of the segment distance (forward error bound of the floating
//     evaluation) must reach the threshold rounded up;
//   - an inset ring lies inside the source, an outset ring encloses it
//     (exact point in polygon, valid because the boundaries are apart);
//   - the rings have disjoint interiors: no proper crossing and no
//     collinear overlap of positive length (exact); where two rings touch
//     at a point, the interior sectors of the two rings around that point
//     do not overlap (exact angular order); rings that do not touch do
//     not contain one another (exact point in polygon).
#include "nscad/geometry.hpp"
#include "nscad/math.hpp"
#include "nscad/precision.hpp"
#include "internal/arrangement.hpp"
#include "internal/arc_angle.hpp"
#include "internal/curve_query.hpp"
#include "internal/exact_orient.hpp"
#include "internal/offset_construction.hpp"
#include "internal/segment_sweep.hpp"
#include "internal/work_budget.hpp"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <vector>

namespace nscad::kernel::detail {

namespace {

using exact::on_closed_segment;
using exact::orient_sign;
using exact::same_point;
using exact::same_value;
using exact::segments_meet;

// Unit roundoff of double and the relative slack of every bound below. A
// forward error analysis of each expression gives at most 4 units; 16
// leaves a factor of four.
constexpr double kUnit = std::numeric_limits<double>::epsilon() / 2.0;
constexpr double kSlack = 16.0 * kUnit;

double endpoint_lower(double x, double y) noexcept {
    return std::sqrt(x * x + y * y) * (1.0 - kSlack);
}

// A lower bound of the distance from p to the closed segment a-b.
// dist(p, segment) >= dist(p, line) always; the endpoint distance is used
// only when the projection is certified to fall before a or past b.
double point_segment_lower(const Point2D& p, const Point2D& a, const Point2D& b) noexcept {
    const double floor_abs = std::numeric_limits<double>::min();
    const double ux = b.x - a.x;
    const double uy = b.y - a.y;
    const double wx = p.x - a.x;
    const double wy = p.y - a.y;
    const double vx = p.x - b.x;
    const double vy = p.y - b.y;
    const double len = std::sqrt(ux * ux + uy * uy);
    if (!(len > 0.0)) {
        return endpoint_lower(wx, wy);
    }
    const double dot_a = ux * wx + uy * wy;
    const double dot_a_err = kSlack * (std::abs(ux * wx) + std::abs(uy * wy)) + floor_abs;
    if (dot_a < -dot_a_err) {
        return endpoint_lower(wx, wy);
    }
    const double dot_b = ux * vx + uy * vy;
    const double dot_b_err = kSlack * (std::abs(ux * vx) + std::abs(uy * vy)) + floor_abs;
    if (dot_b > dot_b_err) {
        return endpoint_lower(vx, vy);
    }
    const double cross = ux * wy - uy * wx;
    const double cross_err = kSlack * (std::abs(ux * wy) + std::abs(uy * wx)) + floor_abs;
    const double num = std::abs(cross) - cross_err;
    if (!(num > 0.0)) {
        return 0.0;
    }
    return num / len * (1.0 - kSlack);
}

// A lower bound of the distance between closed segments p-q and a-b.
// Segments that do not meet are closest at an endpoint of one of them.
double segment_segment_lower(const Point2D& p, const Point2D& q, const Point2D& a,
                             const Point2D& b) noexcept {
    if (segments_meet(p, q, a, b)) {
        return 0.0;
    }
    return std::min(std::min(point_segment_lower(p, a, b), point_segment_lower(q, a, b)),
                    std::min(point_segment_lower(a, p, q), point_segment_lower(b, p, q)));
}

// The gap between the bounding boxes of two segments, rounded down.
double box_gap_lower(const Point2D& p, const Point2D& q, const Point2D& a,
                     const Point2D& b) noexcept {
    const double gx = std::max(std::min(p.x, q.x) - std::max(a.x, b.x),
                               std::min(a.x, b.x) - std::max(p.x, q.x));
    const double gy = std::max(std::min(p.y, q.y) - std::max(a.y, b.y),
                               std::min(a.y, b.y) - std::max(p.y, q.y));
    return std::max(gx, gy) * (1.0 - kSlack);
}

// -1 outside, 0 on the boundary, 1 inside (exact; crossing number with
// the half-open rule on y).
int point_in_ring(const Point2D& x, const std::vector<Point2D>& ring) noexcept {
    const std::size_t n = ring.size();
    bool inside = false;
    for (std::size_t i = 0; i < n; ++i) {
        const Point2D& a = ring[i];
        const Point2D& b = ring[(i + 1) % n];
        const int o = orient_sign(a, b, x);
        if (o == 0 && on_closed_segment(a, b, x)) {
            return 0;
        }
        const bool a_above = a.y > x.y;
        const bool b_above = b.y > x.y;
        if (a_above == b_above) {
            continue;
        }
        // lower -> upper is a's orientation when b is above.
        const int up = b_above ? o : -o;
        if (up > 0) {
            inside = !inside;
        }
    }
    return inside ? 1 : -1;
}

// Exact orientation of a simple ring: the turn at its lexicographically
// smallest vertex.
bool ring_is_ccw(const std::vector<Point2D>& ring) noexcept {
    const std::size_t n = ring.size();
    std::size_t k = 0;
    for (std::size_t i = 1; i < n; ++i) {
        if (ring[i].x < ring[k].x || (same_value(ring[i].x, ring[k].x) && ring[i].y < ring[k].y)) {
            k = i;
        }
    }
    return orient_sign(ring[(k + n - 1) % n], ring[k], ring[(k + 1) % n]) > 0;
}

// c is collinear with a and b, b != a: true when c lies on a's side of b.
bool same_side_of(const Point2D& b, const Point2D& a, const Point2D& c) noexcept {
    if (!same_value(a.x, b.x)) {
        return (a.x < b.x) == (c.x < b.x) && !same_value(c.x, b.x);
    }
    return (a.y < b.y) == (c.y < b.y) && !same_value(c.y, b.y);
}

bool ring_simple_exact(const std::vector<Point2D>& ring) {
    const std::size_t n = ring.size();
    if (n < 3) {
        return false;
    }
    std::vector<Point2D> sorted = ring;
    std::sort(sorted.begin(), sorted.end(), [](const Point2D& l, const Point2D& r) {
        return l.x < r.x || (same_value(l.x, r.x) && l.y < r.y);
    });
    for (std::size_t i = 1; i < n; ++i) {
        if (same_point(sorted[i - 1], sorted[i])) {
            return false;
        }
    }
    for (std::size_t i = 0; i < n; ++i) {
        const Point2D& a = ring[i];
        const Point2D& b = ring[(i + 1) % n];
        const Point2D& c = ring[(i + 2) % n];
        if (orient_sign(a, b, c) == 0 && same_side_of(b, a, c)) {
            return false;
        }
    }
    if (n == 3) {
        return orient_sign(ring[0], ring[1], ring[2]) != 0;
    }
    std::vector<SweepSegment> segs = ring_sweep_segments(ring);
    std::vector<std::pair<std::size_t, std::size_t>> cand;
    if (!::nscad::kernel::detail::sweep_overlap_pairs(segs, 0.0, cand)) {
        return false;
    }
    for (const auto& pair : cand) {
        const std::size_t i = pair.first;
        const std::size_t j = pair.second;
        if (j == i + 1 || (i == 0 && j + 1 == n)) {
            continue;
        }
        if (segments_meet(ring[i], ring[(i + 1) % n], ring[j], ring[(j + 1) % n])) {
            return false;
        }
    }
    return true;
}

// Half of the plane a direction from x points into: 0 for angles in
// [0, pi), 1 for [pi, 2pi) (exact coordinate comparisons).
int half_of(const Point2D& x, const Point2D& p) noexcept {
    return (p.y > x.y || (same_value(p.y, x.y) && p.x > x.x)) ? 0 : 1;
}

// Direction x->p comes before x->q in counter-clockwise order from +x.
bool angle_less(const Point2D& x, const Point2D& p, const Point2D& q) noexcept {
    const int hp = half_of(x, p);
    const int hq = half_of(x, q);
    if (hp != hq) {
        return hp < hq;
    }
    return orient_sign(x, p, q) > 0;
}

bool same_direction(const Point2D& x, const Point2D& p, const Point2D& q) noexcept {
    return half_of(x, p) == half_of(x, q) && orient_sign(x, p, q) == 0;
}

// Counter-clockwise angle from x->base to x->p is smaller than to x->q.
bool rel_less(const Point2D& x, const Point2D& base, const Point2D& p, const Point2D& q) noexcept {
    const bool p_wraps = angle_less(x, p, base);
    const bool q_wraps = angle_less(x, q, base);
    if (p_wraps != q_wraps) {
        return !p_wraps;
    }
    return angle_less(x, p, q);
}

// The two boundary rays of a ring at x (x a vertex of the ring or a point
// inside one of its edges), ordered so that the interior is the sector
// counter-clockwise from first to second.
bool interior_sector(const std::vector<Point2D>& ring, bool ccw, const Point2D& x,
                     Point2D& first, Point2D& second) noexcept {
    const std::size_t n = ring.size();
    bool found = false;
    for (std::size_t i = 0; i < n && !found; ++i) {
        if (same_point(ring[i], x)) {
            first = ring[(i + 1) % n];
            second = ring[(i + n - 1) % n];
            found = true;
        }
    }
    for (std::size_t i = 0; i < n && !found; ++i) {
        const Point2D& a = ring[i];
        const Point2D& b = ring[(i + 1) % n];
        if (orient_sign(a, b, x) == 0 && on_closed_segment(a, b, x)) {
            first = b;
            second = a;
            found = true;
        }
    }
    if (found && !ccw) {
        std::swap(first, second);
    }
    return found;
}

// Interiors of two simple rings are disjoint.
bool interiors_disjoint(const std::vector<Point2D>& A, const std::vector<Point2D>& B) {
    std::vector<Point2D> contacts;
    const auto add_contact = [&contacts](const Point2D& p) {
        for (const Point2D& c : contacts) {
            if (same_point(c, p)) {
                return;
            }
        }
        contacts.push_back(p);
    };
    std::vector<SweepSegment> sa = ring_sweep_segments(A);
    std::vector<SweepSegment> sb = ring_sweep_segments(B);
    std::vector<std::pair<std::size_t, std::size_t>> meet_cand;
    if (!::nscad::kernel::detail::sweep_cross_pairs(sa, sb, 0.0, meet_cand)) {
        return false;
    }
    for (const auto& pair : meet_cand) {
        const Point2D& a = A[pair.first];
        const Point2D& b = A[(pair.first + 1) % A.size()];
        const Point2D& c = B[pair.second];
        const Point2D& d = B[(pair.second + 1) % B.size()];
            if (!segments_meet(a, b, c, d)) {
                continue;
            }
            const int o1 = orient_sign(a, b, c);
            const int o2 = orient_sign(a, b, d);
            const int o3 = orient_sign(c, d, a);
            const int o4 = orient_sign(c, d, b);
            if (o1 * o2 < 0 && o3 * o4 < 0) {
                return false;   // proper crossing
            }
            const auto strictly_inside = [](const Point2D& s, const Point2D& e, const Point2D& p) {
                return on_closed_segment(s, e, p) && !same_point(p, s) && !same_point(p, e);
            };
            if (o1 == 0 && o2 == 0) {
                const bool overlap = strictly_inside(a, b, c) || strictly_inside(a, b, d) ||
                                     strictly_inside(c, d, a) || strictly_inside(c, d, b) ||
                                     (same_point(a, c) && same_point(b, d)) ||
                                     (same_point(a, d) && same_point(b, c));
                if (overlap) {
                    return false;   // collinear overlap of positive length
                }
            }
            if (o1 == 0 && on_closed_segment(a, b, c)) {
                add_contact(c);
            }
            if (o2 == 0 && on_closed_segment(a, b, d)) {
                add_contact(d);
            }
            if (o3 == 0 && on_closed_segment(c, d, a)) {
                add_contact(a);
            }
            if (o4 == 0 && on_closed_segment(c, d, b)) {
                add_contact(b);
            }
    }
    if (contacts.empty()) {
        return point_in_ring(A[0], B) < 0 && point_in_ring(B[0], A) < 0;
    }
    // Boundaries meet only at isolated points. Interiors are disjoint iff
    // around every such point the two interior sectors do not overlap:
    // then every arc of either boundary between contacts lies outside the
    // other ring, and neither ring can contain the other.
    const bool ccw_a = ring_is_ccw(A);
    const bool ccw_b = ring_is_ccw(B);
    for (const Point2D& x : contacts) {
        Point2D s1;
        Point2D e1;
        Point2D s2;
        Point2D e2;
        if (!interior_sector(A, ccw_a, x, s1, e1) || !interior_sector(B, ccw_b, x, s2, e2)) {
            return false;
        }
        if (same_direction(x, s2, s1) || rel_less(x, s1, s2, e1)) {
            return false;   // B's sector starts inside A's
        }
        if (!same_direction(x, e2, s1) && !rel_less(x, s1, s2, e2)) {
            return false;   // B's sector wraps past A's first ray
        }
    }
    return true;
}

} // namespace

int check_offset_rings(const Polygon2D& src, double distance,
                       const std::vector<Polygon2D>& rings) {
    for (const Point2D& p : src.vertices) {
        if (!exact::exact_range_ok(p)) {
            return 1;
        }
    }
    for (const Polygon2D& ring : rings) {
        for (const Point2D& p : ring.vertices) {
            if (!exact::exact_range_ok(p)) {
                return 1;
            }
        }
    }
    for (const Polygon2D& ring : rings) {
        if (!ring_simple_exact(ring.vertices)) {
            return 2;
        }
    }
    const double target = std::abs(distance) - policy::GEOMETRIC_EPS;
    if (!(target > 0.0)) {
        return 3;
    }
    // The threshold rounded up: the subtraction is within half an ulp.
    const double threshold = std::nextafter(std::nextafter(target, std::numeric_limits<double>::infinity()),
                                            std::numeric_limits<double>::infinity());
    const std::size_t m = src.size();
    // Inflate by threshold / (1 - kSlack), rounded up, so every pair whose
    // box_gap_lower is below threshold stays in the candidate set.
    double pad = threshold / (1.0 - kSlack);
    pad = std::nextafter(pad, std::numeric_limits<double>::infinity());
    std::vector<SweepSegment> src_edges = ring_sweep_segments(src.vertices);
    for (const Polygon2D& ring : rings) {
        std::vector<SweepSegment> ring_edges = ring_sweep_segments(ring.vertices);
        std::vector<std::pair<std::size_t, std::size_t>> cand;
        if (!::nscad::kernel::detail::sweep_cross_pairs(ring_edges, src_edges, pad, cand)) {
            return 3;
        }
        for (const auto& pair : cand) {
            const Point2D& p = ring[pair.first];
            const Point2D& q = ring[(pair.first + 1) % ring.size()];
            const Point2D& a = src[pair.second];
            const Point2D& b = src[(pair.second + 1) % m];
            if (box_gap_lower(p, q, a, b) >= threshold) {
                continue;
            }
            if (!(segment_segment_lower(p, q, a, b) >= threshold)) {
                return 3;
            }
        }
    }
    for (const Polygon2D& ring : rings) {
        const bool side_ok = distance > 0.0 ? point_in_ring(ring[0], src.vertices) > 0
                                            : point_in_ring(src[0], ring.vertices) > 0;
        if (!side_ok) {
            return 4;
        }
    }
    for (std::size_t i = 0; i < rings.size(); ++i) {
        for (std::size_t j = i + 1; j < rings.size(); ++j) {
            if (!interiors_disjoint(rings[i].vertices, rings[j].vertices)) {
                return 5;
            }
        }
    }
    return 0;
}

int check_offset_curve_rings(const BulgeRing& src, double distance,
                             const std::vector<BulgeRing>& rings) {
    for (const Point2D& p : src.vertices) {
        if (!exact::exact_range_ok(p)) {
            return 1;
        }
    }
    for (const BulgeRing& ring : rings) {
        for (const Point2D& p : ring.vertices) {
            if (!exact::exact_range_ok(p)) {
                return 1;
            }
        }
    }
    for (const BulgeRing& ring : rings) {
        if (curve_ring_self_intersects(ring)) {
            return 2;
        }
    }
    const double target = std::abs(distance) - policy::GEOMETRIC_EPS;
    if (!(target > 0.0)) {
        return 3;
    }
    const double threshold =
        std::nextafter(std::nextafter(target, std::numeric_limits<double>::infinity()),
                       std::numeric_limits<double>::infinity());
    BulgeRing src_mono;
    if (!split_curve_ring_for_sweep(src, src_mono)) {
        return 3;
    }
    std::vector<SweepSegment> src_segs;
    std::vector<double> src_bulges;
    curve_ring_sweep_segments(src_mono, src_segs, src_bulges);
    const std::size_t m = src_mono.vertices.size();
    for (const BulgeRing& ring : rings) {
        BulgeRing mono;
        if (!split_curve_ring_for_sweep(ring, mono)) {
            return 3;
        }
        std::vector<SweepSegment> segs;
        std::vector<double> bulges;
        curve_ring_sweep_segments(mono, segs, bulges);
        std::vector<std::pair<std::size_t, std::size_t>> cand;
        if (!detail::sweep_cross_pairs(segs, src_segs, std::abs(distance), cand)) {
            return 3;
        }
        const std::size_t n = mono.vertices.size();
        for (const auto& pair : cand) {
            if (!detail::charge_work()) {
                return 3;
            }
            const double dist = curve_curve_distance(
                mono.vertices[pair.first], mono.vertices[(pair.first + 1) % n], bulges[pair.first],
                src_mono.vertices[pair.second], src_mono.vertices[(pair.second + 1) % m],
                src_bulges[pair.second]);
            if (!(dist >= threshold)) {
                return 3;
            }
        }
    }
    for (const BulgeRing& ring : rings) {
        Point2D sample{};
        if (!curve_ring_interior_sample(ring, sample)) {
            return 4;
        }
        const bool side_ok = distance > 0.0 ? arrangement::winding_on_curve_ray(sample, src) != 0
                                            : arrangement::winding_on_curve_ray(src.vertices[0], ring) != 0;
        if (!side_ok) {
            return 4;
        }
    }
    for (std::size_t i = 0; i < rings.size(); ++i) {
        for (std::size_t j = i + 1; j < rings.size(); ++j) {
            Point2D si{};
            Point2D sj{};
            if (!curve_ring_interior_sample(rings[i], si) || !curve_ring_interior_sample(rings[j], sj)) {
                return 5;
            }
            if (arrangement::winding_on_curve_ray(si, rings[j]) != 0 ||
                arrangement::winding_on_curve_ray(sj, rings[i]) != 0) {
                return 5;
            }
        }
    }
    return 0;
}

} // namespace nscad::kernel::detail
