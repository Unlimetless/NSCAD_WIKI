// Shared line+arc queries: interior sample, sweep self-intersection,
// hole gates, and curve distances. ArrangementTrace, CurveBoolean,
// OffsetRingsCheck, and OffsetCurveRings use this one helper.
#pragma once

#include "nscad/geometry.hpp"
#include "nscad/math.hpp"
#include "nscad/precision.hpp"
#include "nscad/region.hpp"
#include "internal/arc_angle.hpp"
#include "internal/arrangement.hpp"
#include "internal/segment_sweep.hpp"
#include "internal/tolerance.hpp"
#include "internal/work_budget.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <utility>
#include <vector>

namespace nscad::kernel::detail {

[[nodiscard]] inline double curve_ring_bulge(const BulgeRing& ring, std::size_t i) noexcept {
    if (ring.bulges.empty() || i >= ring.bulges.size()) {
        return 0.0;
    }
    return ring.bulges[i];
}

[[nodiscard]] inline bool curve_edge_is_arc(const Point2D& a, const Point2D& b,
                                            double bulge) noexcept {
    return Geometry::bulge_kind(a, b, bulge) == BulgeKind::Arc;
}

[[nodiscard]] inline bool curve_ring_interior_sample(const BulgeRing& ring, Point2D& sample) noexcept {
    const std::size_t n = ring.vertices.size();
    if (n < 2) {
        return false;
    }
    for (std::size_t i = 0; i < n; ++i) {
        const Point2D& a = ring.vertices[i];
        const Point2D& b = ring.vertices[(i + 1) % n];
        const double bulge = curve_ring_bulge(ring, i);
        const Point2D mid = Geometry::bulge_midpoint(a, b, bulge);
        if (!std::isfinite(mid.x) || !std::isfinite(mid.y)) {
            continue;
        }
        const Point2D chord = b - a;
        const double len = chord.length();
        if (!(len > 0.0) || !std::isfinite(len)) {
            continue;
        }
        const Point2D left = chord.perpendicular() * (1.0 / len);
        double step = policy::GEOMETRIC_EPS * 8.0;
        for (int half = 0; half < 24; ++half) {
            if (!charge_work()) {
                return false;
            }
            const Point2D cand = mid + left * step;
            if (arrangement::winding_on_curve_ray(cand, ring) != 0) {
                sample = cand;
                return true;
            }
            const Point2D other = mid - left * step;
            if (arrangement::winding_on_curve_ray(other, ring) != 0) {
                sample = other;
                return true;
            }
            step *= 0.5;
        }
    }
    return false;
}

[[nodiscard]] inline bool point_on_curve_arc(const Point2D& p, const Point2D& a, const Point2D& b,
                                             double bulge, const BulgeArc& arc) noexcept {
    const double ang_a =
        Geometry::normalize_angle(math::atan2(a.y - arc.center.y, a.x - arc.center.x));
    const double ang_b =
        Geometry::normalize_angle(math::atan2(b.y - arc.center.y, b.x - arc.center.x));
    const double start = bulge > 0.0 ? ang_a : ang_b;
    const double end = bulge > 0.0 ? ang_b : ang_a;
    const double ang = math::atan2(p.y - arc.center.y, p.x - arc.center.x);
    return angle_on_arc(ang, start, end, arc.radius);
}

[[nodiscard]] inline double point_curve_distance(const Point2D& p, const Point2D& a, const Point2D& b,
                                                 double bulge) noexcept {
    if (!curve_edge_is_arc(a, b, bulge)) {
        return Geometry::distance_to_segment(p, a, b);
    }
    BulgeArc arc;
    if (!Geometry::bulge_arc(a, b, bulge, arc) || !(arc.radius > 0.0)) {
        return Geometry::distance_to_segment(p, a, b);
    }
    const double dc = Geometry::distance(p, arc.center);
    if (!(dc > 0.0)) {
        return arc.radius;
    }
    const Point2D radial = arc.center + (p - arc.center) * (arc.radius / dc);
    if (point_on_curve_arc(radial, a, b, bulge, arc)) {
        return std::abs(dc - arc.radius);
    }
    return std::min(Geometry::distance(p, a), Geometry::distance(p, b));
}

[[nodiscard]] inline double curve_curve_distance(const Point2D& a1, const Point2D& a2, double ba,
                                                 const Point2D& b1, const Point2D& b2,
                                                 double bb) noexcept {
    Point2D h1{};
    Point2D h2{};
    const int hits = arrangement::curve_pair_hits(a1, a2, ba, b1, b2, bb, h1, h2);
    if (hits > 0) {
        return 0.0;
    }
    double best = std::min(point_curve_distance(a1, b1, b2, bb), point_curve_distance(a2, b1, b2, bb));
    best = std::min(best, point_curve_distance(b1, a1, a2, ba));
    best = std::min(best, point_curve_distance(b2, a1, a2, ba));
    BulgeArc arc_a;
    BulgeArc arc_b;
    const bool a_arc = curve_edge_is_arc(a1, a2, ba) && Geometry::bulge_arc(a1, a2, ba, arc_a);
    const bool b_arc = curve_edge_is_arc(b1, b2, bb) && Geometry::bulge_arc(b1, b2, bb, arc_b);
    if (a_arc && b_arc) {
        const double d = Geometry::distance(arc_a.center, arc_b.center);
        if (d > 0.0) {
            const Point2D pa = arc_a.center + (arc_b.center - arc_a.center) * (arc_a.radius / d);
            const Point2D pb = arc_b.center + (arc_a.center - arc_b.center) * (arc_b.radius / d);
            if (point_on_curve_arc(pa, a1, a2, ba, arc_a) &&
                point_on_curve_arc(pb, b1, b2, bb, arc_b)) {
                best = std::min(best, std::abs(d - arc_a.radius - arc_b.radius));
            }
            const Point2D pa_in = arc_a.center + (arc_a.center - arc_b.center) * (arc_a.radius / d);
            const Point2D pb_in = arc_b.center + (arc_b.center - arc_a.center) * (arc_b.radius / d);
            if (point_on_curve_arc(pa_in, a1, a2, ba, arc_a) &&
                point_on_curve_arc(pb_in, b1, b2, bb, arc_b)) {
                best = std::min(best, std::abs(d - std::abs(arc_a.radius - arc_b.radius)));
            }
        }
    } else if (a_arc && !b_arc) {
        const Point2D dir = b2 - b1;
        const double len = dir.length();
        if (len > 0.0) {
            const Point2D n{-dir.y / len, dir.x / len};
            const double side = (arc_a.center - b1).dot(n);
            const Point2D foot = arc_a.center - n * side;
            const double dc = Geometry::distance(foot, arc_a.center);
            if (dc > 0.0) {
                const Point2D radial = arc_a.center + (foot - arc_a.center) * (arc_a.radius / dc);
                if (point_on_curve_arc(radial, a1, a2, ba, arc_a) &&
                    Geometry::distance_to_segment(foot, b1, b2) <= policy::GEOMETRIC_EPS) {
                    best = std::min(best, std::abs(std::abs(side) - arc_a.radius));
                }
            }
        }
    } else if (!a_arc && b_arc) {
        return curve_curve_distance(b1, b2, bb, a1, a2, ba);
    }
    return best;
}

[[nodiscard]] inline double min_distance_to_curve_ring(const Point2D& p, const BulgeRing& ring) noexcept {
    const std::size_t n = ring.vertices.size();
    double best = 0.0;
    bool any = false;
    for (std::size_t i = 0; i < n; ++i) {
        const double d = point_curve_distance(p, ring.vertices[i], ring.vertices[(i + 1) % n],
                                              curve_ring_bulge(ring, i));
        if (!any || d < best) {
            best = d;
            any = true;
        }
    }
    return any ? best : 0.0;
}

inline bool split_curve_ring_for_sweep(const BulgeRing& ring, BulgeRing& mono) {
    if (arrangement::rings_are_straight({ring})) {
        mono = ring;
        if (mono.bulges.size() < mono.vertices.size()) {
            mono.bulges.resize(mono.vertices.size(), 0.0);
        }
        return mono.vertices.size() >= 2;
    }
    return arrangement::split_ring_xy_monotone(ring, mono);
}

inline void curve_ring_sweep_segments(const BulgeRing& ring, std::vector<SweepSegment>& segs,
                                      std::vector<double>& bulges) {
    segs.clear();
    bulges.clear();
    const std::size_t n = ring.vertices.size();
    segs.reserve(n);
    bulges.reserve(n);
    for (std::size_t i = 0; i < n; ++i) {
        segs.push_back(SweepSegment{ring.vertices[i], ring.vertices[(i + 1) % n], i});
        bulges.push_back(curve_ring_bulge(ring, i));
    }
}

[[nodiscard]] inline bool hit_is_shared_vertex(const Point2D& hit, const Point2D& a1, const Point2D& a2,
                                               const Point2D& b1, const Point2D& b2) noexcept {
    return hit.nearly_equals(a1) || hit.nearly_equals(a2) || hit.nearly_equals(b1) ||
           hit.nearly_equals(b2);
}

[[nodiscard]] inline bool adjacent_curve_edges_cross(const Point2D& a1, const Point2D& a2, double ba,
                                                     const Point2D& b1, const Point2D& b2,
                                                     double bb) noexcept {
    if (!curve_edge_is_arc(a1, a2, ba) && !curve_edge_is_arc(b1, b2, bb)) {
        return false;
    }
    Point2D h1{};
    Point2D h2{};
    const int hits = arrangement::curve_pair_hits(a1, a2, ba, b1, b2, bb, h1, h2);
    if (hits <= 0) {
        return false;
    }
    if (hits == 1 && hit_is_shared_vertex(h1, a1, a2, b1, b2)) {
        return false;
    }
    if (hits >= 2 && hit_is_shared_vertex(h1, a1, a2, b1, b2) &&
        hit_is_shared_vertex(h2, a1, a2, b1, b2)) {
        return false;
    }
    return true;
}

[[nodiscard]] inline double bulge_from_arc_center(const Point2D& p1, const Point2D& p2,
                                                 const Point2D& center, bool ccw) noexcept {
    const double a1 = math::atan2(p1.y - center.y, p1.x - center.x);
    const double a2 = math::atan2(p2.y - center.y, p2.x - center.x);
    double sweep = Geometry::normalize_angle(ccw ? a2 - a1 : a1 - a2);
    if (ccw) {
        if (sweep < 0.0) {
            sweep += TWO_PI;
        }
    } else {
        if (sweep < 0.0) {
            sweep += TWO_PI;
        }
        sweep = -sweep;
    }
    if (!std::isfinite(sweep) || std::abs(sweep) <= policy::ANGLE_EPS) {
        return 0.0;
    }
    const double bulge = math::tan(sweep * 0.25);
    return std::isfinite(bulge) ? bulge : 0.0;
}

inline bool append_monotone_edge(const Point2D& a, const Point2D& b, double bulge, BulgeRing& out) {
    out.vertices.push_back(a);
    if (!curve_edge_is_arc(a, b, bulge)) {
        out.bulges.push_back(0.0);
        return true;
    }
    BulgeArc arc;
    if (!Geometry::bulge_arc(a, b, bulge, arc) || !(arc.radius > 0.0)) {
        out.bulges.push_back(0.0);
        return true;
    }
    const Point2D extrema[4] = {
        {arc.center.x + arc.radius, arc.center.y},
        {arc.center.x - arc.radius, arc.center.y},
        {arc.center.x, arc.center.y + arc.radius},
        {arc.center.x, arc.center.y - arc.radius},
    };
    std::vector<std::pair<double, Point2D>> splits;
    for (const Point2D& q : extrema) {
        if (q.nearly_equals(a) || q.nearly_equals(b)) {
            continue;
        }
        if (!point_on_curve_arc(q, a, b, bulge, arc)) {
            continue;
        }
        const double ang_a =
            Geometry::normalize_angle(math::atan2(a.y - arc.center.y, a.x - arc.center.x));
        const double ang_q =
            Geometry::normalize_angle(math::atan2(q.y - arc.center.y, q.x - arc.center.x));
        const double key = bulge > 0.0 ? Geometry::normalize_angle(ang_q - ang_a)
                                       : Geometry::normalize_angle(ang_a - ang_q);
        splits.emplace_back(key, q);
    }
    std::sort(splits.begin(), splits.end(),
              [](const auto& lhs, const auto& rhs) { return lhs.first < rhs.first; });
    Point2D prev = a;
    const bool ccw = bulge > 0.0;
    for (const auto& item : splits) {
        if (item.second.nearly_equals(prev)) {
            continue;
        }
        out.bulges.push_back(bulge_from_arc_center(prev, item.second, arc.center, ccw));
        out.vertices.push_back(item.second);
        prev = item.second;
    }
    out.bulges.push_back(bulge_from_arc_center(prev, b, arc.center, ccw));
    return true;
}

[[nodiscard]] inline bool split_chain_xy_monotone(const BulgeRing& chain, BulgeRing& out,
                                                 std::vector<std::size_t>* owner = nullptr) {
    out = BulgeRing{};
    if (owner != nullptr) {
        owner->clear();
    }
    const std::size_t n = chain.vertices.size();
    if (n < 2) {
        return false;
    }
    for (std::size_t i = 0; i + 1 < n; ++i) {
        if (!charge_work()) {
            out = BulgeRing{};
            if (owner != nullptr) {
                owner->clear();
            }
            return false;
        }
        const std::size_t start = out.vertices.size();
        if (!append_monotone_edge(chain.vertices[i], chain.vertices[i + 1], curve_ring_bulge(chain, i),
                                  out)) {
            out = BulgeRing{};
            if (owner != nullptr) {
                owner->clear();
            }
            return false;
        }
        if (owner != nullptr) {
            for (std::size_t s = start; s < out.vertices.size(); ++s) {
                owner->push_back(i);
            }
        }
    }
    out.vertices.push_back(chain.vertices.back());
    out.bulges.push_back(0.0);
    return out.vertices.size() >= 2 && out.vertices.size() == out.bulges.size() &&
           (owner == nullptr || owner->size() + 1 == out.vertices.size());
}

[[nodiscard]] inline bool curve_ring_self_intersects(const BulgeRing& ring) {
    BulgeRing mono;
    if (!split_curve_ring_for_sweep(ring, mono)) {
        return true;
    }
    const std::size_t n = mono.vertices.size();
    if (n < 2) {
        return false;
    }
    std::vector<SweepSegment> segs;
    std::vector<double> bulges;
    curve_ring_sweep_segments(mono, segs, bulges);
    std::vector<std::pair<std::size_t, std::size_t>> cand;
    if (!detail::sweep_overlap_pairs(segs, 0.0, cand)) {
        return true;
    }
    for (const auto& pair : cand) {
        const std::size_t i = pair.first;
        const std::size_t j = pair.second;
        if (!charge_work()) {
            return true;
        }
        const Point2D& a1 = mono.vertices[i];
        const Point2D& a2 = mono.vertices[(i + 1) % n];
        const Point2D& b1 = mono.vertices[j];
        const Point2D& b2 = mono.vertices[(j + 1) % n];
        const bool adjacent = (j == i + 1) || (i == 0 && j + 1 == n);
        if (adjacent) {
            if (adjacent_curve_edges_cross(a1, a2, bulges[i], b1, b2, bulges[j])) {
                return true;
            }
            continue;
        }
        Point2D h1{};
        Point2D h2{};
        if (arrangement::curve_pair_hits(a1, a2, bulges[i], b1, b2, bulges[j], h1, h2) > 0) {
            return true;
        }
    }
    return false;
}

[[nodiscard]] inline bool curve_chain_self_intersects(const BulgeRing& chain) {
    const std::size_t n = chain.vertices.size();
    if (n < 3) {
        return false;
    }
    BulgeRing mono;
    std::vector<std::size_t> owner;
    if (!split_chain_xy_monotone(chain, mono, &owner)) {
        return true;
    }
    const std::size_t m = mono.vertices.size();
    std::vector<SweepSegment> segs;
    std::vector<double> bulges;
    for (std::size_t i = 0; i + 1 < m; ++i) {
        segs.push_back(SweepSegment{mono.vertices[i], mono.vertices[i + 1], i});
        bulges.push_back(curve_ring_bulge(mono, i));
    }
    std::vector<std::pair<std::size_t, std::size_t>> cand;
    if (!detail::sweep_overlap_pairs(segs, 0.0, cand)) {
        return true;
    }
    for (const auto& pair : cand) {
        const std::size_t i = pair.first;
        const std::size_t j = pair.second;
        if (!charge_work()) {
            return true;
        }
        const Point2D& a1 = mono.vertices[i];
        const Point2D& a2 = mono.vertices[i + 1];
        const Point2D& b1 = mono.vertices[j];
        const Point2D& b2 = mono.vertices[j + 1];
        if (owner[i] == owner[j]) {
            continue;
        }
        if (owner[j] == owner[i] + 1) {
            if (adjacent_curve_edges_cross(a1, a2, bulges[i], b1, b2, bulges[j])) {
                return true;
            }
            continue;
        }
        Point2D h1{};
        Point2D h2{};
        if (arrangement::curve_pair_hits(a1, a2, bulges[i], b1, b2, bulges[j], h1, h2) > 0) {
            return true;
        }
    }
    return false;
}

[[nodiscard]] inline bool curve_rings_meet(const BulgeRing& a, const BulgeRing& b) {
    BulgeRing ma;
    BulgeRing mb;
    if (!split_curve_ring_for_sweep(a, ma) || !split_curve_ring_for_sweep(b, mb)) {
        return true;
    }
    std::vector<SweepSegment> sa;
    std::vector<SweepSegment> sb;
    std::vector<double> ba;
    std::vector<double> bb;
    curve_ring_sweep_segments(ma, sa, ba);
    curve_ring_sweep_segments(mb, sb, bb);
    std::vector<std::pair<std::size_t, std::size_t>> cand;
    if (!detail::sweep_cross_pairs(sa, sb, 0.0, cand)) {
        return true;
    }
    const std::size_t na = ma.vertices.size();
    const std::size_t nb = mb.vertices.size();
    for (const auto& pair : cand) {
        if (!charge_work()) {
            return true;
        }
        Point2D h1{};
        Point2D h2{};
        if (arrangement::curve_pair_hits(ma.vertices[pair.first], ma.vertices[(pair.first + 1) % na],
                                         ba[pair.first], mb.vertices[pair.second],
                                         mb.vertices[(pair.second + 1) % nb], bb[pair.second], h1,
                                         h2) > 0) {
            return true;
        }
    }
    return false;
}

[[nodiscard]] inline bool curve_hole_strictly_inside(const BulgeRing& hole, const BulgeRing& outer) {
    if (curve_rings_meet(hole, outer)) {
        return false;
    }
    for (const Point2D& p : hole.vertices) {
        if (!charge_work()) {
            return false;
        }
        if (arrangement::winding_on_curve_ray(p, outer) == 0) {
            return false;
        }
    }
    Point2D sample{};
    if (!curve_ring_interior_sample(hole, sample)) {
        return false;
    }
    return arrangement::winding_on_curve_ray(sample, outer) != 0;
}

[[nodiscard]] inline bool curve_holes_conflict(const BulgeRing& a, const BulgeRing& b) {
    if (curve_rings_meet(a, b)) {
        return true;
    }
    Point2D sa{};
    Point2D sb{};
    if (!curve_ring_interior_sample(a, sa) || !curve_ring_interior_sample(b, sb)) {
        return true;
    }
    return arrangement::winding_on_curve_ray(sa, b) != 0 ||
           arrangement::winding_on_curve_ray(sb, a) != 0;
}

[[nodiscard]] inline bool curve_chain_clearance_ok(const BulgeRing& result, const BulgeRing& src,
                                                  double distance) {
    const double min_abs = std::abs(distance);
    double magnitude = 1.0;
    for (const Point2D& p : result.vertices) {
        magnitude = std::max(magnitude, std::max(std::abs(p.x), std::abs(p.y)));
    }
    for (const Point2D& p : src.vertices) {
        magnitude = std::max(magnitude, std::max(std::abs(p.x), std::abs(p.y)));
    }
    const double slack = clearance_slack(magnitude);
    const double need = min_abs - slack;
    if (!(need > 0.0)) {
        return true;
    }
    BulgeRing mr;
    BulgeRing ms;
    if (!split_chain_xy_monotone(result, mr) || !split_chain_xy_monotone(src, ms)) {
        return false;
    }
    std::vector<SweepSegment> out_edges;
    std::vector<SweepSegment> src_edges;
    for (std::size_t i = 0; i + 1 < mr.vertices.size(); ++i) {
        out_edges.push_back(SweepSegment{mr.vertices[i], mr.vertices[i + 1], i});
    }
    for (std::size_t i = 0; i + 1 < ms.vertices.size(); ++i) {
        src_edges.push_back(SweepSegment{ms.vertices[i], ms.vertices[i + 1], i});
    }
    std::vector<std::pair<std::size_t, std::size_t>> cand;
    if (!detail::sweep_cross_pairs(out_edges, src_edges, min_abs, cand)) {
        return false;
    }
    for (const auto& pair : cand) {
        if (!charge_work()) {
            return false;
        }
        const double dist = curve_curve_distance(
            mr.vertices[pair.first], mr.vertices[pair.first + 1], curve_ring_bulge(mr, pair.first),
            ms.vertices[pair.second], ms.vertices[pair.second + 1],
            curve_ring_bulge(ms, pair.second));
        if (!(dist >= need)) {
            return false;
        }
    }
    return true;
}

}  // namespace nscad::kernel::detail
