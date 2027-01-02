// OffsetCurveRings.cpp - parallel curve of a closed or open line+arc chain.
// All-chord closed rings take offset_rings(Polygon2D). Arc edges stay arcs.
#include "nscad/offset_rings.hpp"
#include "nscad/geometry.hpp"
#include "nscad/math.hpp"
#include "nscad/precision.hpp"
#include "internal/arrangement.hpp"
#include "internal/curve_query.hpp"
#include "internal/hatch_curve.hpp"
#include "internal/offset_construction.hpp"
#include "internal/offset_curve.hpp"
#include "internal/tolerance.hpp"
#include "internal/work_budget.hpp"

#include <cmath>
#include <cstddef>
#include <vector>

namespace nscad::kernel {

namespace {

double ring_bulge(const BulgeRing& ring, std::size_t i) noexcept {
    if (ring.bulges.empty() || i >= ring.bulges.size()) {
        return 0.0;
    }
    return ring.bulges[i];
}

void pad_bulges(BulgeRing& ring) {
    if (ring.bulges.size() < ring.vertices.size()) {
        ring.bulges.resize(ring.vertices.size(), 0.0);
    }
}

Point2D left_normal(const Point2D& a, const Point2D& b) noexcept {
    const Point2D d = b - a;
    const double len = d.length();
    if (!(len > policy::GEOMETRIC_EPS)) {
        return {0.0, 0.0};
    }
    return Point2D{-d.y / len, d.x / len};
}

double ccw_delta(double from, double to) noexcept {
    double d = Geometry::normalize_angle(to) - Geometry::normalize_angle(from);
    if (d < 0.0) {
        d += TWO_PI;
    }
    return d;
}

double bulge_from_center(const Point2D& p1, const Point2D& p2, const Point2D& center,
                         bool ccw) noexcept {
    const double a1 = math::atan2(p1.y - center.y, p1.x - center.x);
    const double a2 = math::atan2(p2.y - center.y, p2.x - center.x);
    const double sweep = ccw ? ccw_delta(a1, a2) : -ccw_delta(a2, a1);
    if (!std::isfinite(sweep) || std::abs(sweep) <= policy::ANGLE_EPS) {
        return 0.0;
    }
    const double bulge = math::tan(sweep * 0.25);
    if (!std::isfinite(bulge)) {
        return 0.0;
    }
    return bulge;
}

struct OffEdge {
    Point2D a{};
    Point2D b{};
    Point2D center{};
    Point2D src_vertex{};
    Point2D src_a{};
    Point2D src_b{};
    double radius = 0.0;
    double bulge = 0.0;
    double src_bulge = 0.0;
    bool arc = false;
    bool ccw = true;
    bool join = false;
};

bool offset_one_edge(const Point2D& a, const Point2D& b, double bulge, double distance, OffEdge& out,
                     bool& collapsed) {
    collapsed = false;
    out = OffEdge{};
    out.src_vertex = b;
    out.src_a = a;
    out.src_b = b;
    out.src_bulge = bulge;
    if (Geometry::bulge_kind(a, b, bulge) != BulgeKind::Arc) {
        const Point2D n = left_normal(a, b);
        if (n.length_sq() <= policy::MIN_LEN_SQ) {
            collapsed = true;
            return true;
        }
        out.a = a + n * distance;
        out.b = b + n * distance;
        out.bulge = 0.0;
        out.arc = false;
        return std::isfinite(out.a.x) && std::isfinite(out.a.y) && std::isfinite(out.b.x) &&
               std::isfinite(out.b.y);
    }
    BulgeArc arc;
    if (!Geometry::bulge_arc(a, b, bulge, arc) || !(arc.radius > 0.0)) {
        return false;
    }
    const Point2D left = left_normal(a, b);
    const double side = (arc.center - arc.midpoint).dot(left);
    const double next_r = side >= 0.0 ? arc.radius - distance : arc.radius + distance;
    if (!(next_r > policy::GEOMETRIC_EPS)) {
        collapsed = true;
        return true;
    }
    const double scale = next_r / arc.radius;
    out.a = arc.center + (a - arc.center) * scale;
    out.b = arc.center + (b - arc.center) * scale;
    out.center = arc.center;
    out.radius = next_r;
    out.arc = true;
    out.ccw = bulge > 0.0;
    out.bulge = bulge_from_center(out.a, out.b, out.center, out.ccw);
    return std::isfinite(out.a.x) && std::isfinite(out.a.y) && std::isfinite(out.b.x) &&
           std::isfinite(out.b.y) && std::isfinite(out.bulge);
}

bool closer_to(const Point2D& p, const Point2D& q, const Point2D& ref) noexcept {
    return (p - ref).length_sq() < (q - ref).length_sq();
}

bool join_supports(const OffEdge& prev, const OffEdge& next, const Point2D& ref, double distance,
                   double miter_limit, Point2D& hit) noexcept {
    Point2D h1{};
    Point2D h2{};
    int count = 0;
    bool found = false;
    if (!prev.arc && !next.arc) {
        found = Geometry::intersect_lines(prev.a, prev.b, next.a, next.b, h1);
        count = found ? 1 : 0;
    } else if (!prev.arc && next.arc) {
        found = Geometry::intersect_line_circle(prev.a, prev.b, next.center, next.radius, h1, h2,
                                                count);
    } else if (prev.arc && !next.arc) {
        found = Geometry::intersect_line_circle(next.a, next.b, prev.center, prev.radius, h1, h2,
                                                count);
    } else {
        found = Geometry::intersect_circle_circle(prev.center, prev.radius, next.center, next.radius,
                                                  h1, h2, count);
    }
    if (!found || count <= 0) {
        return false;
    }
    hit = h1;
    if (count > 1 && closer_to(h2, h1, ref)) {
        hit = h2;
    }
    if (!prev.arc && !next.arc) {
        const double limit = miter_limit * std::abs(distance);
        if (limit > 0.0 && (hit - ref).length() > limit + policy::GEOMETRIC_EPS) {
            return false;
        }
    }
    return std::isfinite(hit.x) && std::isfinite(hit.y);
}

void refresh_edge(OffEdge& edge) noexcept {
    if (!edge.arc) {
        edge.bulge = 0.0;
        return;
    }
    edge.bulge = bulge_from_center(edge.a, edge.b, edge.center, edge.ccw);
}

bool join_pair(OffEdge& prev, OffEdge& next, double distance, double miter_limit, OffEdge& join,
               bool& has_join) {
    has_join = false;
    Point2D hit{};
    if (prev.b.nearly_equals(next.a)) {
        next.a = prev.b;
        return true;
    }
    if (join_supports(prev, next, prev.b, distance, miter_limit, hit)) {
        prev.b = hit;
        next.a = hit;
        refresh_edge(prev);
        refresh_edge(next);
        return true;
    }
    join = OffEdge{};
    join.a = prev.b;
    join.b = next.a;
    join.center = prev.src_vertex;
    join.radius = std::abs(distance);
    join.arc = true;
    join.ccw = distance < 0.0;
    join.join = true;
    join.src_vertex = prev.src_vertex;
    join.src_a = prev.src_vertex;
    join.src_b = prev.src_vertex;
    join.bulge = bulge_from_center(join.a, join.b, join.center, join.ccw);
    has_join = Geometry::bulge_kind(join.a, join.b, join.bulge) == BulgeKind::Arc;
    return has_join || prev.b.nearly_equals(next.a);
}

bool build_offset_edges(const BulgeRing& ring, bool closed, double distance, double miter_limit,
                        std::vector<OffEdge>& edges, KernelError& error) {
    edges.clear();
    const std::size_t n = ring.vertices.size();
    const std::size_t edge_count = closed ? n : (n > 0 ? n - 1 : 0);
    if (edge_count == 0) {
        error = KernelError::DegeneratePolyline;
        return false;
    }
    std::vector<OffEdge> raw;
    raw.reserve(edge_count);
    for (std::size_t i = 0; i < edge_count; ++i) {
        if (!detail::charge_work()) {
            error = KernelError::WorkBudgetExceeded;
            return false;
        }
        const Point2D& a = ring.vertices[i];
        const Point2D& b = ring.vertices[closed ? (i + 1) % n : i + 1];
        OffEdge edge;
        bool collapsed = false;
        if (!offset_one_edge(a, b, ring_bulge(ring, i), distance, edge, collapsed)) {
            error = KernelError::BooleanTopologyError;
            return false;
        }
        if (!collapsed) {
            raw.push_back(edge);
        }
    }
    if (raw.empty()) {
        error = KernelError::None;
        return true;
    }
    const std::size_t m = raw.size();
    const std::size_t join_count = closed ? m : (m - 1);
    std::vector<OffEdge> joins(join_count);
    std::vector<char> has_join(join_count, 0);
    for (std::size_t i = 0; i < join_count; ++i) {
        if (!detail::charge_work()) {
            error = KernelError::WorkBudgetExceeded;
            return false;
        }
        OffEdge& prev = raw[i];
        OffEdge& next = raw[(i + 1) % m];
        bool added = false;
        if (!join_pair(prev, next, distance, miter_limit, joins[i], added)) {
            error = KernelError::BooleanTopologyError;
            return false;
        }
        has_join[i] = added ? 1 : 0;
    }
    std::vector<OffEdge> joined;
    joined.reserve(m + join_count);
    for (std::size_t i = 0; i < m; ++i) {
        joined.push_back(raw[i]);
        if (i < join_count && has_join[i] != 0) {
            joined.push_back(joins[i]);
        }
    }
    edges = std::move(joined);
    error = KernelError::None;
    return true;
}

BulgeRing ring_from_edges(const std::vector<OffEdge>& edges, bool closed) {
    BulgeRing ring;
    if (edges.empty()) {
        return ring;
    }
    ring.vertices.reserve(edges.size() + (closed ? 0 : 1));
    ring.bulges.reserve(edges.size() + (closed ? 0 : 1));
    for (const OffEdge& edge : edges) {
        ring.vertices.push_back(edge.a);
        ring.bulges.push_back(edge.bulge);
    }
    if (!closed) {
        ring.vertices.push_back(edges.back().b);
        ring.bulges.push_back(0.0);
    }
    return ring;
}

bool reverse_if_cw(BulgeRing& ring) {
    const double area = Geometry::bulge_ring_signed_area(ring.vertices, ring.bulges);
    if (!std::isfinite(area)) {
        return false;
    }
    if (area < 0.0) {
        detail::reverse_bulge_ring(ring);
        return true;
    }
    return false;
}

std::vector<BulgeRing> wrap_chord_rings(const std::vector<Polygon2D>& rings) {
    std::vector<BulgeRing> out;
    out.reserve(rings.size());
    for (const Polygon2D& ring : rings) {
        BulgeRing curve;
        curve.vertices = ring.vertices;
        out.push_back(std::move(curve));
    }
    return out;
}

BulgeRing strip_from_edge(const Point2D& a, const Point2D& b, double bulge, const OffEdge& off) {
    BulgeRing strip;
    strip.vertices = {a, b, off.b, off.a};
    strip.bulges = {bulge, 0.0, -off.bulge, 0.0};
    return strip;
}

struct CurveOffsetCtx {
    const BulgeRing* src = nullptr;
    double distance = 0.0;
};

bool curve_offset_material(void* ctx, const Point2D& sample) {
    const auto* c = static_cast<const CurveOffsetCtx*>(ctx);
    if (c == nullptr || c->src == nullptr) {
        return false;
    }
    const bool inside = arrangement::winding_on_curve_ray(sample, *c->src) != 0;
    const double dist = detail::min_distance_to_curve_ring(sample, *c->src);
    const double ad = std::abs(c->distance);
    if (c->distance > 0.0) {
        return inside && dist >= ad - policy::GEOMETRIC_EPS;
    }
    return inside || dist <= ad + policy::GEOMETRIC_EPS;
}

bool arrange_curve_offset(const BulgeRing& src, const std::vector<OffEdge>& edges,
                          const BulgeRing& naive, double distance, std::vector<BulgeRing>& rings,
                          KernelError& error) {
    rings.clear();
    std::vector<BulgeRing> parts;
    parts.push_back(src);
    if (naive.vertices.size() >= 2 && detail::curve_ring_error(naive) == KernelError::None) {
        parts.push_back(naive);
    }
    const std::size_t n = src.vertices.size();
    for (const OffEdge& edge : edges) {
        if (edge.join) {
            continue;
        }
        if (edge.a.nearly_equals(edge.src_a) && edge.b.nearly_equals(edge.src_b)) {
            continue;
        }
        BulgeRing strip = strip_from_edge(edge.src_a, edge.src_b, edge.src_bulge, edge);
        if (detail::curve_ring_error(strip) == KernelError::None) {
            parts.push_back(std::move(strip));
        }
    }
    const double radius = std::abs(distance);
    if (radius > policy::GEOMETRIC_EPS) {
        for (std::size_t i = 0; i < n; ++i) {
            BulgeRing disk;
            disk.vertices = {{src.vertices[i].x - radius, src.vertices[i].y},
                             {src.vertices[i].x + radius, src.vertices[i].y}};
            disk.bulges = {1.0, 1.0};
            if (detail::curve_ring_error(disk) == KernelError::None) {
                parts.push_back(std::move(disk));
            }
        }
    }
    arrangement::Policy policy;
    policy.kind = arrangement::Kind::Offset;
    const arrangement::CurveGraph g = arrangement::build_curves(parts, policy);
    if (g.error != KernelError::None) {
        error = g.error;
        return false;
    }
    std::vector<arrangement::Half> halves;
    std::vector<double> half_bulge;
    if (!arrangement::build_curve_halves(g, halves, half_bulge)) {
        error = KernelError::BooleanTopologyError;
        return false;
    }
    CurveOffsetCtx ctx{&src, distance};
    std::vector<char> keep;
    if (!arrangement::classify_curve_faces(g, halves, half_bulge, curve_offset_material, &ctx, keep)) {
        error = detail::budget_exceeded() ? KernelError::WorkBudgetExceeded
                                          : KernelError::BooleanTopologyError;
        return false;
    }
    std::vector<BulgeRing> loops;
    if (!arrangement::trace_curve_loops(g, halves, half_bulge, keep, loops, error)) {
        if (error == KernelError::None) {
            error = KernelError::BooleanTopologyError;
        }
        return false;
    }
    for (BulgeRing& loop : loops) {
        const double area = Geometry::bulge_ring_signed_area(loop.vertices, loop.bulges);
        if (!std::isfinite(area)) {
            error = KernelError::BooleanTopologyError;
            rings.clear();
            return false;
        }
        if (area < 0.0) {
            error = KernelError::BooleanTopologyError;
            rings.clear();
            return false;
        }
        if (area > 0.0) {
            rings.push_back(std::move(loop));
        }
    }
    error = KernelError::None;
    return true;
}

bool open_curve_reversed(const std::vector<OffEdge>& edges) noexcept {
    for (const OffEdge& edge : edges) {
        if (edge.join) {
            continue;
        }
        const Point2D src_t = edge.src_b - edge.src_a;
        const Point2D off_t = edge.b - edge.a;
        if (src_t.dot(off_t) <= 0.0) {
            return true;
        }
    }
    return false;
}

}  // namespace

std::vector<BulgeRing> offset_rings(const BulgeRing& ring, double distance, double miter_limit,
                                    KernelError* err) {
    detail::WorkBudget local;
    const bool nested = detail::current_budget() != nullptr;
    detail::BudgetScope scope(nested ? *detail::current_budget() : local);
    auto fail = [&](KernelError code) {
        if (err != nullptr) {
            *err = code;
        }
        return std::vector<BulgeRing>{};
    };
    const KernelError valid = detail::curve_ring_error(ring);
    if (valid != KernelError::None) {
        return fail(valid);
    }
    if (!std::isfinite(distance) || !std::isfinite(miter_limit)) {
        return fail(KernelError::InvalidCoordinates);
    }
    if (miter_limit < 1.0) {
        return fail(KernelError::InvalidTolerance);
    }
    if (arrangement::rings_are_straight({ring})) {
        KernelError chord_err = KernelError::None;
        const std::vector<Polygon2D> chord =
            offset_rings(Polygon2D(ring.vertices), distance, miter_limit, &chord_err);
        if (err != nullptr) {
            *err = chord_err;
        }
        return wrap_chord_rings(chord);
    }
    if (detail::curve_ring_self_intersects(ring)) {
        return fail(detail::budget_exceeded() ? KernelError::WorkBudgetExceeded
                                              : KernelError::SelfIntersectingPolygon);
    }
    BulgeRing work = ring;
    pad_bulges(work);
    const bool reversed = reverse_if_cw(work);
    std::vector<OffEdge> edges;
    KernelError error = KernelError::None;
    if (!build_offset_edges(work, true, distance, miter_limit, edges, error)) {
        return fail(error);
    }
    if (edges.empty()) {
        if (err != nullptr) {
            *err = KernelError::None;
        }
        return {};
    }
    BulgeRing naive = ring_from_edges(edges, true);
    std::vector<BulgeRing> rings;
    if (detail::curve_ring_error(naive) == KernelError::None &&
        detail::check_offset_curve_rings(work, distance, {naive}) == 0) {
        rings.push_back(std::move(naive));
    } else {
        if (detail::budget_exceeded()) {
            return fail(KernelError::WorkBudgetExceeded);
        }
        if (!arrange_curve_offset(work, edges, naive, distance, rings, error)) {
            return fail(error != KernelError::None ? error : KernelError::BooleanTopologyError);
        }
        if (rings.empty()) {
            if (err != nullptr) {
                *err = KernelError::None;
            }
            return {};
        }
        const int check = detail::check_offset_curve_rings(work, distance, rings);
        if (check != 0) {
            if (detail::budget_exceeded()) {
                return fail(KernelError::WorkBudgetExceeded);
            }
            return fail(KernelError::BooleanTopologyError);
        }
    }
    if (reversed) {
        for (BulgeRing& out : rings) {
            detail::reverse_bulge_ring(out);
        }
    }
    if (err != nullptr) {
        *err = KernelError::None;
    }
    return rings;
}

namespace detail {

bool offset_open_curve(const BulgeRing& chain, double distance, BulgeRing& out, KernelError& error) {
    out = BulgeRing{};
    if (chain.vertices.size() < 2) {
        error = KernelError::DegeneratePolyline;
        return false;
    }
    if (!chain.bulges.empty() && chain.bulges.size() != chain.vertices.size()) {
        error = KernelError::InvalidEntityProperty;
        return false;
    }
    for (const Point2D& pt : chain.vertices) {
        if (!std::isfinite(pt.x) || !std::isfinite(pt.y)) {
            error = KernelError::InvalidCoordinates;
            return false;
        }
    }
    std::vector<OffEdge> edges;
    if (!build_offset_edges(chain, false, distance, 4.0, edges, error)) {
        return false;
    }
    if (edges.empty()) {
        error = KernelError::None;
        return false;
    }
    out = ring_from_edges(edges, false);
    if (out.vertices.size() < 2 || open_curve_reversed(edges) ||
        detail::curve_chain_self_intersects(out) ||
        !detail::curve_chain_clearance_ok(out, chain, distance)) {
        out = BulgeRing{};
        error = detail::budget_exceeded() ? KernelError::WorkBudgetExceeded
                                          : KernelError::DegeneratePolyline;
        return false;
    }
    error = KernelError::None;
    return true;
}

}  // namespace detail

}  // namespace nscad::kernel
