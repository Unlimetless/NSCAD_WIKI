// ArrangementArc.cpp - Line+Arc split, AABB, intersections, overlap, curve build.
#include "internal/arrangement_impl.hpp"
#include "nscad/math.hpp"
#include "nscad/precision.hpp"
#include "internal/arc_angle.hpp"
#include "internal/segment_sweep.hpp"
#include "internal/work_budget.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <map>
#include <unordered_map>
#include <utility>
#include <vector>

namespace nscad::kernel {
namespace arrangement {

namespace {

double bulge_at(const BulgeRing& ring, std::size_t i) noexcept {
    if (ring.bulges.empty() || i >= ring.bulges.size()) {
        return 0.0;
    }
    return ring.bulges[i];
}

double canonical_bulge(double bulge) noexcept {
    if (!(bulge < 0.0) && !(bulge > 0.0)) {
        return 0.0;
    }
    return bulge;
}

double ccw_delta(double from, double to) noexcept {
    double d = Geometry::normalize_angle(to) - Geometry::normalize_angle(from);
    if (d < 0.0) {
        d += TWO_PI;
    }
    return d;
}

bool edge_is_arc(const Point2D& a, const Point2D& b, double bulge) noexcept {
    return Geometry::bulge_kind(a, b, bulge) == BulgeKind::Arc;
}

bool load_arc(const Point2D& a, const Point2D& b, double bulge, BulgeArc& arc) noexcept {
    return Geometry::bulge_arc(a, b, bulge, arc);
}

void ccw_range(const Point2D& a, const Point2D& b, double bulge, const BulgeArc& arc,
               double& start, double& end) noexcept {
    const double ang_a = Geometry::normalize_angle(math::atan2(a.y - arc.center.y, a.x - arc.center.x));
    const double ang_b = Geometry::normalize_angle(math::atan2(b.y - arc.center.y, b.x - arc.center.x));
    if (bulge > 0.0) {
        start = ang_a;
        end = ang_b;
    } else {
        start = ang_b;
        end = ang_a;
    }
}

bool angle_on_directed_arc(const Point2D& p, const Point2D& a, const Point2D& b, double bulge,
                           const BulgeArc& arc) noexcept {
    double start = 0.0;
    double end = 0.0;
    ccw_range(a, b, bulge, arc, start, end);
    const double ang = math::atan2(p.y - arc.center.y, p.x - arc.center.x);
    return detail::angle_on_arc(ang, start, end, arc.radius);
}

bool same_point(const Point2D& a, const Point2D& b) noexcept {
    return internal::coincident(a, b, b);
}

bool point_on_curve_edge(const Point2D& p, const Point2D& a, const Point2D& b,
                         double bulge) noexcept {
    if (!finite_pt(p) || !finite_pt(a) || !finite_pt(b) || !std::isfinite(bulge)) {
        return false;
    }
    if (!edge_is_arc(a, b, bulge)) {
        return internal::coincident(p, a, b);
    }
    BulgeArc arc;
    if (!load_arc(a, b, bulge, arc)) {
        return false;
    }
    const double dist = Geometry::distance(p, arc.center);
    if (!std::isfinite(dist) || std::abs(dist - arc.radius) > policy::GEOMETRIC_EPS) {
        return false;
    }
    return angle_on_directed_arc(p, a, b, bulge, arc);
}

double directed_sweep(const Point2D& from, const Point2D& to, const BulgeArc& arc,
                      double bulge) noexcept {
    const double ang_from =
        Geometry::normalize_angle(math::atan2(from.y - arc.center.y, from.x - arc.center.x));
    const double ang_to =
        Geometry::normalize_angle(math::atan2(to.y - arc.center.y, to.x - arc.center.x));
    if (bulge > 0.0) {
        return ccw_delta(ang_from, ang_to);
    }
    return -ccw_delta(ang_to, ang_from);
}

double sub_bulge(const Point2D& from, const Point2D& to, const Point2D& a, const Point2D& b,
                 double bulge) noexcept {
    if (!edge_is_arc(a, b, bulge)) {
        return 0.0;
    }
    BulgeArc arc;
    if (!load_arc(a, b, bulge, arc)) {
        return 0.0;
    }
    const double sweep = directed_sweep(from, to, arc, bulge);
    if (!std::isfinite(sweep) || std::abs(sweep) <= policy::ANGLE_EPS) {
        return 0.0;
    }
    const double out = math::tan(sweep * 0.25);
    if (!std::isfinite(out)) {
        return 0.0;
    }
    if (Geometry::bulge_kind(from, to, out) != BulgeKind::Arc) {
        return 0.0;
    }
    return out;
}

double member_key(const Point2D& q, const Point2D& a, const Point2D& b, double bulge) noexcept {
    if (edge_is_arc(a, b, bulge)) {
        BulgeArc arc;
        if (!load_arc(a, b, bulge, arc)) {
            return 0.0;
        }
        const double full = std::abs(directed_sweep(a, b, arc, bulge));
        if (!(full > 0.0)) {
            return 0.0;
        }
        return std::abs(directed_sweep(a, q, arc, bulge)) / full;
    }
    const Point2D d = b - a;
    const double den = d.dot(d);
    if (!(den > 0.0)) {
        return 0.0;
    }
    const double t = (q - a).dot(d) / den;
    if (t < 0.0) {
        return 0.0;
    }
    if (t > 1.0) {
        return 1.0;
    }
    return t;
}

Point2D closest_on_curve(const Point2D& p, const Point2D& a, const Point2D& b,
                         double bulge) noexcept {
    if (!edge_is_arc(a, b, bulge)) {
        return closest_on_segment(p, a, b);
    }
    BulgeArc arc;
    if (!load_arc(a, b, bulge, arc)) {
        return closest_on_segment(p, a, b);
    }
    const Point2D v = p - arc.center;
    const double len = v.length();
    if (!(len > 0.0) || !std::isfinite(len)) {
        return a;
    }
    const Point2D proj = arc.center + v * (arc.radius / len);
    if (point_on_curve_edge(proj, a, b, bulge)) {
        return proj;
    }
    return (p - a).length_sq() <= (p - b).length_sq() ? a : b;
}

bool same_circle(const BulgeArc& a, const BulgeArc& b) noexcept {
    return same_point(a.center, b.center) &&
           std::abs(a.radius - b.radius) <= policy::GEOMETRIC_EPS;
}

bool equivalent_curve_edge(const Point2D& a, const Point2D& b, double bulge_a,
                           double bulge_b) noexcept {
    const double ca = canonical_bulge(bulge_a);
    const double cb = canonical_bulge(bulge_b);
    const bool arc_a = edge_is_arc(a, b, ca);
    const bool arc_b = edge_is_arc(a, b, cb);
    if (!arc_a && !arc_b) {
        return true;
    }
    if (arc_a != arc_b) {
        return false;
    }
    const Point2D mid_a = Geometry::bulge_midpoint(a, b, ca);
    const Point2D mid_b = Geometry::bulge_midpoint(a, b, cb);
    return finite_pt(mid_a) && finite_pt(mid_b) && same_point(mid_a, mid_b);
}

bool box_outside_envelope(const Bounds2D& box) noexcept {
    if (box.is_empty()) {
        return true;
    }
    return std::abs(box.min_pt.x) > policy::MAX_COORDINATE ||
           std::abs(box.max_pt.x) > policy::MAX_COORDINATE ||
           std::abs(box.min_pt.y) > policy::MAX_COORDINATE ||
           std::abs(box.max_pt.y) > policy::MAX_COORDINATE;
}

struct CurveEdge {
    std::size_t from = 0;
    std::size_t to = 0;
    double bulge = 0.0;
    std::size_t ring = 0;
};

bool ring_valid(const BulgeRing& ring, KernelError& error) noexcept {
    const std::size_t n = ring.vertices.size();
    if (n < 2) {
        error = KernelError::BooleanTopologyError;
        return false;
    }
    if (!ring.bulges.empty() && ring.bulges.size() != n) {
        error = KernelError::InvalidEntityProperty;
        return false;
    }
    bool any_arc = false;
    for (std::size_t i = 0; i < n; ++i) {
        const Point2D& p = ring.vertices[i];
        const Point2D& q = ring.vertices[(i + 1) % n];
        const double bulge = bulge_at(ring, i);
        if (!finite_pt(p) || !std::isfinite(bulge)) {
            error = KernelError::InvalidCoordinates;
            return false;
        }
        if (std::abs(p.x) > policy::MAX_COORDINATE || std::abs(p.y) > policy::MAX_COORDINATE) {
            error = KernelError::CoordinateOutOfRange;
            return false;
        }
        const BulgeKind kind = Geometry::bulge_kind(p, q, bulge);
        if (kind == BulgeKind::Degenerate && !same_point(p, q)) {
            error = KernelError::DegenerateArc;
            return false;
        }
        if (kind == BulgeKind::Arc) {
            any_arc = true;
            const Bounds2D box = Geometry::arc_segment_bounds(p, q, bulge);
            if (box_outside_envelope(box)) {
                error = KernelError::CoordinateOutOfRange;
                return false;
            }
        }
    }
    if (n == 2 && !any_arc) {
        error = KernelError::BooleanTopologyError;
        return false;
    }
    if (n < 3 && !any_arc) {
        error = KernelError::BooleanTopologyError;
        return false;
    }
    return true;
}

CurveGraph empty_curve_graph(KernelError error) {
    CurveGraph g;
    g.error = error;
    return g;
}

CurveGraph curve_from_chord_graph(const Graph& chord) {
    CurveGraph g;
    g.nodes = chord.nodes;
    g.edges = chord.edges;
    g.bulges.assign(chord.edges.size(), 0.0);
    g.arranged.reserve(chord.arranged.size());
    for (const auto& loop : chord.arranged) {
        BulgeRing ring;
        ring.vertices = loop;
        g.arranged.push_back(std::move(ring));
    }
    g.error = chord.error;
    return g;
}

std::vector<std::vector<Point2D>> rings_as_chords(const std::vector<BulgeRing>& rings) {
    std::vector<std::vector<Point2D>> out;
    out.reserve(rings.size());
    for (const BulgeRing& ring : rings) {
        out.push_back(ring.vertices);
    }
    return out;
}

std::uint64_t coord_bits(double v) noexcept {
    if (v == 0.0) {
        v = 0.0;
    }
    return __builtin_bit_cast(std::uint64_t, v);
}

std::uint64_t point_bits(const Point2D& p) noexcept {
    return coord_bits(p.x) ^ (coord_bits(p.y) + 0x9e3779b97f4a7c15ULL + (coord_bits(p.x) << 6) +
                              (coord_bits(p.x) >> 2));
}

struct PointBitsHash {
    std::size_t operator()(const Point2D& p) const noexcept {
        return static_cast<std::size_t>(point_bits(p));
    }
};

struct PointExactEq {
    bool operator()(const Point2D& a, const Point2D& b) const noexcept { return a.exact_equal(b); }
};

bool cluster_curve_points(const std::vector<Point2D>& cand, const std::vector<std::size_t>& ring_of,
                          const Policy& policy, std::vector<Point2D>& nodes,
                          std::vector<std::size_t>& node_of) {
    const std::size_t n = cand.size();
    node_of.assign(n, 0);
    nodes.clear();
    std::vector<char> first;
    if (policy.subject_first && !ring_of.empty()) {
        first.assign(n, 0);
        for (std::size_t i = 0; i < n; ++i) {
            if (ring_of[i] == 0) {
                first[i] = 1;
            }
        }
    }
    if (policy.split_first_cluster) {
        std::vector<Point2D> p_cand;
        std::vector<Point2D> piece_cand;
        std::vector<std::size_t> p_index;
        std::vector<std::size_t> piece_index;
        for (std::size_t i = 0; i < n; ++i) {
            if (ring_of[i] == 0) {
                p_index.push_back(i);
                p_cand.push_back(cand[i]);
            }
        }
        const std::vector<std::size_t> p_rep = cluster_points(p_cand, {});
        if (p_rep.size() != p_cand.size()) {
            return false;
        }
        std::vector<std::size_t> p_node(p_cand.size(), p_cand.size());
        for (std::size_t i = 0; i < p_cand.size(); ++i) {
            const std::size_t r = p_rep[i];
            if (p_node[r] == p_cand.size()) {
                p_node[r] = nodes.size();
                nodes.push_back(p_cand[r]);
            }
            node_of[p_index[i]] = p_node[r];
        }
        std::unordered_map<Point2D, std::size_t, PointBitsHash, PointExactEq> first_node;
        first_node.reserve(p_cand.size());
        for (std::size_t j = 0; j < p_cand.size(); ++j) {
            first_node.emplace(p_cand[j], node_of[p_index[j]]);
        }
        for (std::size_t i = 0; i < n; ++i) {
            if (ring_of[i] == 0) {
                continue;
            }
            if (!detail::charge_work()) {
                return false;
            }
            const auto found = first_node.find(cand[i]);
            if (found != first_node.end()) {
                node_of[i] = found->second;
            } else {
                piece_index.push_back(i);
                piece_cand.push_back(cand[i]);
            }
        }
        if (!piece_cand.empty()) {
            const std::vector<std::size_t> piece_rep = cluster_points(piece_cand, {});
            if (piece_rep.size() != piece_cand.size()) {
                return false;
            }
            std::vector<std::size_t> piece_node(piece_cand.size(), piece_cand.size());
            for (std::size_t i = 0; i < piece_cand.size(); ++i) {
                const std::size_t r = piece_rep[i];
                if (piece_node[r] == piece_cand.size()) {
                    piece_node[r] = nodes.size();
                    nodes.push_back(piece_cand[r]);
                }
                node_of[piece_index[i]] = piece_node[r];
            }
        }
        return true;
    }
    const std::vector<std::size_t> rep = cluster_points(cand, first);
    if (rep.size() != n) {
        return false;
    }
    std::vector<std::size_t> id_of_rep(n, n);
    for (std::size_t i = 0; i < n; ++i) {
        const std::size_t r = rep[i];
        if (id_of_rep[r] == n) {
            id_of_rep[r] = nodes.size();
            nodes.push_back(cand[r]);
        }
        node_of[i] = id_of_rep[r];
    }
    return true;
}

}  // namespace

bool rings_are_straight(const std::vector<BulgeRing>& rings) noexcept {
    for (const BulgeRing& ring : rings) {
        const std::size_t n = ring.vertices.size();
        if (n < 2) {
            return false;
        }
        if (!ring.bulges.empty() && ring.bulges.size() != n) {
            return false;
        }
        for (std::size_t i = 0; i < n; ++i) {
            if (edge_is_arc(ring.vertices[i], ring.vertices[(i + 1) % n], bulge_at(ring, i))) {
                return false;
            }
        }
    }
    return !rings.empty();
}

bool split_ring_xy_monotone(const BulgeRing& in, BulgeRing& out) {
    out = BulgeRing{};
    KernelError error = KernelError::None;
    if (!ring_valid(in, error)) {
        return false;
    }
    const std::size_t n = in.vertices.size();
    for (std::size_t i = 0; i < n; ++i) {
        if (!detail::charge_work()) {
            out = BulgeRing{};
            return false;
        }
        const Point2D& a = in.vertices[i];
        const Point2D& b = in.vertices[(i + 1) % n];
        const double bulge = bulge_at(in, i);
        out.vertices.push_back(a);
        if (!edge_is_arc(a, b, bulge)) {
            out.bulges.push_back(0.0);
            continue;
        }
        BulgeArc arc;
        if (!load_arc(a, b, bulge, arc)) {
            out = BulgeRing{};
            return false;
        }
        const Point2D extrema[4] = {
            {arc.center.x + arc.radius, arc.center.y},
            {arc.center.x - arc.radius, arc.center.y},
            {arc.center.x, arc.center.y + arc.radius},
            {arc.center.x, arc.center.y - arc.radius},
        };
        std::vector<std::pair<double, Point2D>> splits;
        for (const Point2D& q : extrema) {
            if (!finite_pt(q) || same_point(q, a) || same_point(q, b)) {
                continue;
            }
            if (!angle_on_directed_arc(q, a, b, bulge, arc)) {
                continue;
            }
            splits.emplace_back(member_key(q, a, b, bulge), q);
        }
        std::sort(splits.begin(), splits.end(),
                  [](const auto& lhs, const auto& rhs) { return lhs.first < rhs.first; });
        Point2D prev = a;
        for (const auto& item : splits) {
            if (same_point(item.second, prev)) {
                continue;
            }
            out.bulges.push_back(sub_bulge(prev, item.second, a, b, bulge));
            out.vertices.push_back(item.second);
            prev = item.second;
        }
        out.bulges.push_back(sub_bulge(prev, b, a, b, bulge));
    }
    return out.vertices.size() >= 2 && out.vertices.size() == out.bulges.size();
}

Bounds2D monotone_arc_bounds(const Point2D& a, const Point2D& b, double bulge) noexcept {
    return Geometry::arc_segment_bounds(a, b, bulge);
}

double curve_edge_heading(const Point2D& from, const Point2D& to, double bulge) noexcept {
    if (!edge_is_arc(from, to, bulge)) {
        return math::atan2(to.y - from.y, to.x - from.x);
    }
    BulgeArc arc;
    if (!load_arc(from, to, bulge, arc)) {
        return math::atan2(to.y - from.y, to.x - from.x);
    }
    const Point2D radial = from - arc.center;
    const Point2D tangent =
        bulge > 0.0 ? Point2D{-radial.y, radial.x} : Point2D{radial.y, -radial.x};
    return math::atan2(tangent.y, tangent.x);
}

double curve_edge_curvature(const Point2D& from, const Point2D& to, double bulge) noexcept {
    if (!edge_is_arc(from, to, bulge)) {
        return 0.0;
    }
    BulgeArc arc;
    if (!load_arc(from, to, bulge, arc) || !(arc.radius > 0.0)) {
        return 0.0;
    }
    return (bulge > 0.0 ? 1.0 : -1.0) / arc.radius;
}

bool ray_crosses_curve(const Point2D& pt, const Point2D& a, const Point2D& b,
                       double bulge) noexcept {
    if (!edge_is_arc(a, b, bulge)) {
        return ray_crosses(pt, a, b);
    }
    BulgeArc arc;
    if (!load_arc(a, b, bulge, arc)) {
        return false;
    }
    Point2D lo = a;
    Point2D hi = b;
    if (hi.y < lo.y || (!(lo.y < hi.y) && hi.x < lo.x)) {
        std::swap(lo, hi);
    }
    if (!(lo.y <= pt.y && pt.y < hi.y)) {
        return false;
    }
    const double dy = pt.y - arc.center.y;
    const double r2 = arc.radius * arc.radius;
    const double dy2 = dy * dy;
    if (dy2 > r2 + policy::GEOMETRIC_EPS) {
        return false;
    }
    const double span = std::sqrt(std::max(0.0, r2 - dy2));
    const Point2D hits[2] = {{arc.center.x + span, pt.y}, {arc.center.x - span, pt.y}};
    const int count = span <= policy::GEOMETRIC_EPS ? 1 : 2;
    for (int i = 0; i < count; ++i) {
        const Point2D& hit = hits[i];
        if (!(hit.x > pt.x)) {
            continue;
        }
        if (!angle_on_directed_arc(hit, a, b, bulge, arc)) {
            continue;
        }
        if (same_point(hit, hi)) {
            continue;
        }
        return true;
    }
    return false;
}

int curve_pair_hits(const Point2D& a1, const Point2D& a2, double bulge_a, const Point2D& b1,
                    const Point2D& b2, double bulge_b, Point2D& hit1, Point2D& hit2) noexcept {
    if (!detail::charge_work()) {
        return 0;
    }
    const bool arc_a = edge_is_arc(a1, a2, bulge_a);
    const bool arc_b = edge_is_arc(b1, b2, bulge_b);
    Point2D found[2];
    int count = 0;
    const auto keep = [&](const Point2D& p) {
        if (!finite_pt(p)) {
            return;
        }
        if (count > 0 && same_point(p, found[0])) {
            return;
        }
        if (count > 1 && same_point(p, found[1])) {
            return;
        }
        if (count < 2) {
            found[count++] = p;
        }
    };

    if (!arc_a && !arc_b) {
        Point2D hit{};
        if (proper_crossing(a1, a2, b1, b2, hit)) {
            keep(hit);
        }
    } else if (arc_a != arc_b) {
        const Point2D& l1 = arc_a ? b1 : a1;
        const Point2D& l2 = arc_a ? b2 : a2;
        const Point2D& c1 = arc_a ? a1 : b1;
        const Point2D& c2 = arc_a ? a2 : b2;
        const double cb = arc_a ? bulge_a : bulge_b;
        BulgeArc arc;
        if (load_arc(c1, c2, cb, arc)) {
            Point2D i1{};
            Point2D i2{};
            int n = 0;
            if (Geometry::intersect_line_circle(l1, l2, arc.center, arc.radius, i1, i2, n)) {
                if (n >= 1 && internal::coincident(i1, l1, l2) &&
                    point_on_curve_edge(i1, c1, c2, cb)) {
                    keep(i1);
                }
                if (n >= 2 && internal::coincident(i2, l1, l2) &&
                    point_on_curve_edge(i2, c1, c2, cb)) {
                    keep(i2);
                }
            }
        }
    } else {
        BulgeArc arc_a_geom;
        BulgeArc arc_b_geom;
        if (load_arc(a1, a2, bulge_a, arc_a_geom) && load_arc(b1, b2, bulge_b, arc_b_geom)) {
            if (same_circle(arc_a_geom, arc_b_geom)) {
                const Point2D ends[4] = {a1, a2, b1, b2};
                const bool on_a[4] = {true, true, point_on_curve_edge(b1, a1, a2, bulge_a),
                                      point_on_curve_edge(b2, a1, a2, bulge_a)};
                const bool on_b[4] = {point_on_curve_edge(a1, b1, b2, bulge_b),
                                      point_on_curve_edge(a2, b1, b2, bulge_b), true, true};
                for (int i = 0; i < 4; ++i) {
                    if (on_a[i] && on_b[i]) {
                        keep(ends[i]);
                    }
                }
            } else {
                Point2D i1{};
                Point2D i2{};
                int n = 0;
                if (Geometry::intersect_circle_circle(arc_a_geom.center, arc_a_geom.radius,
                                                      arc_b_geom.center, arc_b_geom.radius, i1,
                                                      i2, n)) {
                    if (n >= 1 && point_on_curve_edge(i1, a1, a2, bulge_a) &&
                        point_on_curve_edge(i1, b1, b2, bulge_b)) {
                        keep(i1);
                    }
                    if (n >= 2 && point_on_curve_edge(i2, a1, a2, bulge_a) &&
                        point_on_curve_edge(i2, b1, b2, bulge_b)) {
                        keep(i2);
                    }
                }
            }
        }
    }

    if (count >= 1) {
        hit1 = found[0];
    }
    if (count >= 2) {
        hit2 = found[1];
    }
    return count;
}

CurveGraph build_curves(const std::vector<BulgeRing>& rings, const Policy& policy) {
    detail::WorkBudget local;
    const bool nested = detail::current_budget() != nullptr;
    detail::BudgetScope scope(nested ? *detail::current_budget() : local);

    if (rings.empty()) {
        return empty_curve_graph(KernelError::BooleanTopologyError);
    }
    for (const BulgeRing& ring : rings) {
        KernelError error = KernelError::None;
        if (!ring_valid(ring, error)) {
            return empty_curve_graph(error);
        }
    }
    if (rings_are_straight(rings)) {
        return curve_from_chord_graph(build(rings_as_chords(rings), policy));
    }

    std::vector<BulgeRing> split;
    split.reserve(rings.size());
    for (const BulgeRing& ring : rings) {
        BulgeRing mono;
        if (!split_ring_xy_monotone(ring, mono)) {
            if (detail::budget_exceeded()) {
                return empty_curve_graph(KernelError::WorkBudgetExceeded);
            }
            return empty_curve_graph(KernelError::BooleanTopologyError);
        }
        split.push_back(std::move(mono));
    }

    std::vector<Point2D> cand;
    std::vector<std::size_t> ring_of;
    std::vector<std::size_t> ring_first;
    std::vector<std::size_t> ring_count;
    for (std::size_t r = 0; r < split.size(); ++r) {
        ring_first.push_back(cand.size());
        ring_count.push_back(split[r].vertices.size());
        for (const Point2D& p : split[r].vertices) {
            cand.push_back(p);
            ring_of.push_back(r);
        }
    }
    std::vector<Point2D> nodes;
    std::vector<std::size_t> node_of;
    if (!cluster_curve_points(cand, ring_of, policy, nodes, node_of)) {
        return empty_curve_graph(detail::budget_exceeded() ? KernelError::WorkBudgetExceeded
                                                           : KernelError::BooleanTopologyError);
    }

    std::vector<CurveEdge> edges;
    std::vector<std::vector<char>> in_ring(nodes.size(), std::vector<char>(split.size(), 0));
    for (std::size_t r = 0; r < split.size(); ++r) {
        const std::size_t n = ring_count[r];
        for (std::size_t i = 0; i < n; ++i) {
            const std::size_t from = node_of[ring_first[r] + i];
            const std::size_t to = node_of[ring_first[r] + (i + 1) % n];
            in_ring[from][r] = 1;
            in_ring[to][r] = 1;
            if (from == to) {
                continue;
            }
            CurveEdge e;
            e.from = from;
            e.to = to;
            e.bulge = split[r].bulges[i];
            e.ring = r;
            edges.push_back(e);
        }
    }
    if (edges.empty() || nodes.empty()) {
        return empty_curve_graph(KernelError::BooleanTopologyError);
    }

    auto make_sweep = [&](const std::vector<Point2D>& pts, const std::vector<CurveEdge>& es) {
        std::vector<detail::SweepSegment> sweep;
        sweep.reserve(es.size());
        for (std::size_t i = 0; i < es.size(); ++i) {
            sweep.push_back(detail::SweepSegment{pts[es[i].from], pts[es[i].to], i});
        }
        return sweep;
    };

    std::vector<detail::SweepSegment> sweep = make_sweep(nodes, edges);
    const bool all_pairs = policy.kind != Kind::Boolean;
    std::vector<std::pair<std::size_t, std::size_t>> pairs;
    if (!detail::sweep_overlap_pairs(sweep, policy::GEOMETRIC_EPS, pairs)) {
        return empty_curve_graph(KernelError::WorkBudgetExceeded);
    }

    std::vector<Point2D> queries = nodes;
    auto add_query = [&](const Point2D& p) {
        if (!detail::charge_work()) {
            return queries.size();
        }
        queries.push_back(p);
        return queries.size() - 1;
    };

    for (const auto& pair : pairs) {
        const CurveEdge& ea = edges[pair.first];
        const CurveEdge& eb = edges[pair.second];
        if (!all_pairs && ea.ring != eb.ring && ea.ring != 0 && eb.ring != 0) {
            continue;
        }
        Point2D h1{};
        Point2D h2{};
        const int n = curve_pair_hits(nodes[ea.from], nodes[ea.to], ea.bulge, nodes[eb.from],
                                      nodes[eb.to], eb.bulge, h1, h2);
        if (detail::budget_exceeded()) {
            return empty_curve_graph(KernelError::WorkBudgetExceeded);
        }
        if (n >= 1 && add_query(h1) == queries.size()) {
            return empty_curve_graph(KernelError::WorkBudgetExceeded);
        }
        if (n >= 2 && add_query(h2) == queries.size()) {
            return empty_curve_graph(KernelError::WorkBudgetExceeded);
        }
    }

    std::vector<std::pair<std::size_t, std::size_t>> point_hits;
    if (!detail::sweep_point_hits(queries, sweep, policy::GEOMETRIC_EPS, point_hits)) {
        return empty_curve_graph(KernelError::WorkBudgetExceeded);
    }
    std::vector<Point2D> snapped = queries;
    for (const auto& hit : point_hits) {
        if (hit.first >= queries.size() || hit.second >= edges.size()) {
            continue;
        }
        if (!detail::charge_work()) {
            return empty_curve_graph(KernelError::WorkBudgetExceeded);
        }
        const CurveEdge& e = edges[hit.second];
        const bool query_on_first = hit.first < nodes.size() && in_ring[hit.first][0] != 0;
        if (policy.no_snap_onto_first && e.ring == 0 && !query_on_first) {
            continue;
        }
        if (hit.first < nodes.size() && in_ring[hit.first][e.ring] != 0) {
            continue;
        }
        if (!point_on_curve_edge(queries[hit.first], nodes[e.from], nodes[e.to], e.bulge) &&
            Geometry::distance(queries[hit.first],
                               closest_on_curve(queries[hit.first], nodes[e.from], nodes[e.to],
                                                e.bulge)) > policy::GEOMETRIC_EPS) {
            continue;
        }
        snapped[hit.first] =
            closest_on_curve(queries[hit.first], nodes[e.from], nodes[e.to], e.bulge);
    }
    queries.swap(snapped);

    std::vector<std::size_t> query_ring(queries.size(), split.size());
    for (std::size_t i = 0; i < nodes.size() && i < query_ring.size(); ++i) {
        for (std::size_t r = 0; r < split.size(); ++r) {
            if (in_ring[i][r] != 0) {
                query_ring[i] = r;
                break;
            }
        }
    }
    std::vector<Point2D> nodes2;
    std::vector<std::size_t> node2;
    if (!cluster_curve_points(queries, query_ring, policy, nodes2, node2)) {
        return empty_curve_graph(detail::budget_exceeded() ? KernelError::WorkBudgetExceeded
                                                           : KernelError::BooleanTopologyError);
    }

    sweep = make_sweep(nodes, edges);
    std::vector<std::pair<std::size_t, std::size_t>> member_hits;
    if (!detail::sweep_point_hits(nodes2, sweep, policy::GEOMETRIC_EPS, member_hits)) {
        return empty_curve_graph(KernelError::WorkBudgetExceeded);
    }
    std::vector<std::vector<std::size_t>> members(edges.size());
    for (std::size_t e = 0; e < edges.size(); ++e) {
        members[e].push_back(node2[edges[e].from]);
        members[e].push_back(node2[edges[e].to]);
    }
    for (const auto& hit : member_hits) {
        if (hit.first >= nodes2.size() || hit.second >= edges.size()) {
            continue;
        }
        if (!detail::charge_work()) {
            return empty_curve_graph(KernelError::WorkBudgetExceeded);
        }
        const CurveEdge& e = edges[hit.second];
        if (!point_on_curve_edge(nodes2[hit.first], nodes[e.from], nodes[e.to], e.bulge)) {
            continue;
        }
        members[hit.second].push_back(hit.first);
    }

    std::vector<std::vector<CurveEdge>> ring_edges(split.size());
    for (std::size_t ei = 0; ei < edges.size(); ++ei) {
        const CurveEdge& e = edges[ei];
        const Point2D& a = nodes[e.from];
        const Point2D& b = nodes[e.to];
        std::vector<std::pair<double, std::size_t>> keyed;
        keyed.reserve(members[ei].size());
        for (const std::size_t node : members[ei]) {
            if (!detail::charge_work()) {
                return empty_curve_graph(KernelError::WorkBudgetExceeded);
            }
            keyed.emplace_back(member_key(nodes2[node], a, b, e.bulge), node);
        }
        std::sort(keyed.begin(), keyed.end(), [](const auto& lhs, const auto& rhs) {
            if (lhs.first < rhs.first) {
                return true;
            }
            if (rhs.first < lhs.first) {
                return false;
            }
            return lhs.second < rhs.second;
        });
        keyed.erase(std::unique(keyed.begin(), keyed.end(),
                                [](const auto& lhs, const auto& rhs) {
                                    return lhs.second == rhs.second;
                                }),
                    keyed.end());
        for (std::size_t k = 0; k + 1 < keyed.size(); ++k) {
            if (keyed[k].second == keyed[k + 1].second) {
                continue;
            }
            if (!detail::charge_work()) {
                return empty_curve_graph(KernelError::WorkBudgetExceeded);
            }
            CurveEdge sub;
            sub.from = keyed[k].second;
            sub.to = keyed[k + 1].second;
            sub.ring = e.ring;
            sub.bulge = sub_bulge(nodes2[sub.from], nodes2[sub.to], a, b, e.bulge);
            ring_edges[e.ring].push_back(sub);
        }
    }

    CurveGraph out;
    out.nodes = std::move(nodes2);
    struct UniqueEdge {
        std::size_t lo = 0;
        std::size_t hi = 0;
        double bulge = 0.0;
        std::size_t from = 0;
        std::size_t to = 0;
    };
    std::unordered_map<std::uint64_t, std::vector<UniqueEdge>> unique;
    for (std::size_t r = 0; r < ring_edges.size(); ++r) {
        BulgeRing arranged;
        for (const CurveEdge& e : ring_edges[r]) {
            arranged.vertices.push_back(out.nodes[e.from]);
            arranged.bulges.push_back(e.bulge);
            std::size_t lo = e.from;
            std::size_t hi = e.to;
            double canon = canonical_bulge(e.bulge);
            if (hi < lo) {
                std::swap(lo, hi);
                canon = canonical_bulge(-canon);
            }
            bool found = false;
            std::vector<UniqueEdge>& bucket = unique[segment_key(lo, hi)];
            for (const UniqueEdge& u : bucket) {
                if (!detail::charge_work()) {
                    return empty_curve_graph(KernelError::WorkBudgetExceeded);
                }
                if (equivalent_curve_edge(out.nodes[lo], out.nodes[hi], u.bulge, canon)) {
                    found = true;
                    break;
                }
            }
            if (!found) {
                bucket.push_back(UniqueEdge{lo, hi, canon, e.from, e.to});
                out.edges.emplace_back(e.from, e.to);
                out.bulges.push_back(e.bulge);
            }
        }
        if (arranged.vertices.size() < 2) {
            return empty_curve_graph(KernelError::BooleanTopologyError);
        }
        out.arranged.push_back(std::move(arranged));
    }
    if (detail::budget_exceeded()) {
        return empty_curve_graph(KernelError::WorkBudgetExceeded);
    }
    return out;
}

}  // namespace arrangement
}  // namespace nscad::kernel
