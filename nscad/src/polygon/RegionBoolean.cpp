// RegionBoolean.cpp - boolean of two well-formed Regions.
//
// Fill rule: NonZeroWinding on every ring. Material is fill(outer) minus
// the union of fill(hole_i). Hole-free inputs reuse polygon_boolean.
// Otherwise every ring of both Regions is one planar arrangement.
#include "nscad/polygon_boolean.hpp"
#include "nscad/math.hpp"
#include "nscad/precision.hpp"
#include "internal/exact_crossing.hpp"
#include "internal/loop_width.hpp"
#include "internal/polygon_boolean_internal.hpp"
#include "internal/work_budget.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <utility>
#include <vector>

namespace nscad::kernel {

namespace {

[[nodiscard]] bool finite_pt(const Point2D& p) noexcept {
    return std::isfinite(p.x) && std::isfinite(p.y);
}

[[nodiscard]] bool on_boundary(const Polygon2D& poly, const Point2D& p) noexcept {
    const std::size_t n = poly.size();
    for (std::size_t i = 0; i < n; ++i) {
        if (!detail::charge_work()) {
            return false;
        }
        if (internal::coincident(p, poly[i], poly[(i + 1) % n])) {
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
    if (internal::coincident(a, c, d) || internal::coincident(b, c, d) ||
        internal::coincident(c, a, b) || internal::coincident(d, a, b)) {
        return true;
    }
    if (Geometry::segments_overlap(a, b, c, d)) {
        return true;
    }
    Point2D hit{};
    return Geometry::intersect_segments(a, b, c, d, hit);
}

[[nodiscard]] bool rings_meet(const Polygon2D& a, const Polygon2D& b) noexcept {
    for (std::size_t i = 0; i < a.size(); ++i) {
        const Point2D& a0 = a[i];
        const Point2D& a1 = a[(i + 1) % a.size()];
        for (std::size_t j = 0; j < b.size(); ++j) {
            if (edges_meet(a0, a1, b[j], b[(j + 1) % b.size()])) {
                return true;
            }
            if (detail::budget_exceeded()) {
                return true;
            }
        }
    }
    return false;
}

[[nodiscard]] bool hole_strictly_inside(const Polygon2D& hole, const Polygon2D& outer) noexcept {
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

[[nodiscard]] bool same_point(const Point2D& a, const Point2D& b) noexcept {
    return internal::coincident(a, b, b);
}

[[nodiscard]] bool strictly_inside_hole(const Polygon2D& hole, const Point2D& p) noexcept {
    return hole.contains_point(p) && !on_boundary(hole, p);
}

[[nodiscard]] double ccw_delta(double from, double to) noexcept {
    double delta = to - from;
    while (delta <= 0.0) {
        delta += TWO_PI;
    }
    while (delta > TWO_PI) {
        delta -= TWO_PI;
    }
    return delta;
}

[[nodiscard]] bool same_ray(const Point2D& a, const Point2D& b) noexcept {
    const double aa = math::atan2(a.y, a.x);
    const double bb = math::atan2(b.y, b.x);
    const double d1 = ccw_delta(aa, bb);
    const double d2 = ccw_delta(bb, aa);
    return d1 <= policy::ANGLE_EPS || d2 <= policy::ANGLE_EPS;
}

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
    return internal::coincident(p, s0, s1) && !same_point(p, s0) && !same_point(p, s1);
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
            const bool a0_on_b = internal::coincident(a0, b0, b1);
            const bool a1_on_b = internal::coincident(a1, b0, b1);
            const bool b0_on_a = internal::coincident(b0, a0, a1);
            const bool b1_on_a = internal::coincident(b1, a0, a1);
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

[[nodiscard]] bool holes_disjoint(const std::vector<Polygon2D>& holes) noexcept {
    for (std::size_t i = 0; i < holes.size(); ++i) {
        for (std::size_t j = i + 1; j < holes.size(); ++j) {
            if (holes_conflict(holes[i], holes[j])) {
                return false;
            }
        }
    }
    return true;
}

[[nodiscard]] bool charge_simple(const Polygon2D& ring) noexcept {
    const std::size_t n = ring.size();
    if (n < 2) {
        return detail::charge_work();
    }
    return detail::charge_work(n * (n - 1) / 2);
}

[[nodiscard]] KernelError check_region(const Region& r) noexcept {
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

[[nodiscard]] Point2D ray_frame(const Point2D& p, bool rotated) noexcept {
    return rotated ? Point2D{p.y, -p.x} : p;
}

[[nodiscard]] bool ray_crosses(const Point2D& pt, Point2D a, Point2D b) noexcept {
    if (b.y < a.y || (!(a.y < b.y) && b.x < a.x)) {
        std::swap(a, b);
    }
    if (!(a.y <= pt.y && pt.y < b.y)) {
        return false;
    }
    return (b - a).cross(pt - a) > 0.0;
}

[[nodiscard]] int winding_on_ray(const Point2D& pt, const Polygon2D& ring, bool rotated,
                               const Point2D& skip_from, const Point2D& skip_to) noexcept {
    int winding = 0;
    const Point2D q = ray_frame(pt, rotated);
    const std::size_t n = ring.size();
    for (std::size_t i = 0; i < n; ++i) {
        if (!detail::charge_work()) {
            return 0;
        }
        const Point2D& a0 = ring[i];
        const Point2D& b0 = ring[(i + 1) % n];
        if (internal::coincident(skip_from, a0, b0) && internal::coincident(skip_to, a0, b0) &&
            internal::coincident(pt, a0, b0)) {
            continue;
        }
        const Point2D a = ray_frame(a0, rotated);
        const Point2D b = ray_frame(b0, rotated);
        if (ray_crosses(q, a, b)) {
            winding += a.y < b.y ? 1 : -1;
        }
    }
    return winding;
}

[[nodiscard]] int ring_dir_on_segment(const Polygon2D& ring, const Point2D& from,
                                      const Point2D& to) noexcept {
    int dir = 0;
    const std::size_t n = ring.size();
    const Point2D mid{(from.x + to.x) * 0.5, (from.y + to.y) * 0.5};
    for (std::size_t i = 0; i < n; ++i) {
        const Point2D& a = ring[i];
        const Point2D& b = ring[(i + 1) % n];
        if (!internal::coincident(from, a, b) || !internal::coincident(to, a, b) ||
            !internal::coincident(mid, a, b)) {
            continue;
        }
        const Point2D edge = b - a;
        const double along = (to - from).dot(edge);
        if (along > 0.0) {
            ++dir;
        } else if (along < 0.0) {
            --dir;
        }
    }
    return dir;
}

struct Sides {
    bool left = false;
    bool right = false;
};

[[nodiscard]] Sides ring_sides(const Polygon2D& ring, const Point2D& from,
                               const Point2D& to) noexcept {
    const int dir = ring_dir_on_segment(ring, from, to);
    const Point2D mid{(from.x + to.x) * 0.5, (from.y + to.y) * 0.5};
    const bool steep = !(std::abs(to.y - from.y) < std::abs(to.x - from.x));
    const double rise = steep ? to.y - from.y : from.x - to.x;
    const int w = winding_on_ray(mid, ring, !steep, from, to);
    const int left = rise < 0.0 ? w : w + dir;
    const int right = rise < 0.0 ? w - dir : w;
    return Sides{left != 0, right != 0};
}

[[nodiscard]] bool material_side(const Region& r, const Point2D& from, const Point2D& to,
                                 bool left) noexcept {
    const Sides outer = ring_sides(r.outer, from, to);
    if (!(left ? outer.left : outer.right)) {
        return false;
    }
    for (const Polygon2D& hole : r.holes) {
        const Sides hs = ring_sides(hole, from, to);
        if (left ? hs.left : hs.right) {
            return false;
        }
    }
    return true;
}

[[nodiscard]] bool apply_op(PolygonBoolOp op, bool a, bool b) noexcept {
    switch (op) {
    case PolygonBoolOp::Union:
        return a || b;
    case PolygonBoolOp::Intersection:
        return a && b;
    case PolygonBoolOp::Difference:
        return a && !b;
    case PolygonBoolOp::Xor:
        return a != b;
    }
    return false;
}

struct Graph {
    std::vector<Point2D> nodes;
    std::vector<std::pair<std::size_t, std::size_t>> edges;
};

[[nodiscard]] std::size_t find_or_add_node(Graph& g, const Point2D& p) {
    for (std::size_t i = 0; i < g.nodes.size(); ++i) {
        if (internal::coincident(p, g.nodes[i], g.nodes[i])) {
            return i;
        }
    }
    if (!detail::charge_work()) {
        return g.nodes.size();
    }
    g.nodes.push_back(p);
    return g.nodes.size() - 1;
}

void add_edge(Graph& g, std::size_t a, std::size_t b) {
    if (a == b) {
        return;
    }
    if (a > b) {
        std::swap(a, b);
    }
    for (const auto& e : g.edges) {
        if (e.first == a && e.second == b) {
            return;
        }
    }
    if (!detail::charge_work()) {
        return;
    }
    g.edges.emplace_back(a, b);
}

void collect_rings(const Region& r, std::vector<Polygon2D>& rings) {
    rings.push_back(r.outer);
    rings.insert(rings.end(), r.holes.begin(), r.holes.end());
}

[[nodiscard]] bool build_graph(const Region& a, const Region& b, Graph& g) {
    std::vector<Polygon2D> rings;
    collect_rings(a, rings);
    collect_rings(b, rings);

    std::vector<std::pair<Point2D, Point2D>> raw;
    for (const Polygon2D& ring : rings) {
        for (std::size_t i = 0; i < ring.size(); ++i) {
            const Point2D p = ring[i];
            const Point2D q = ring[(i + 1) % ring.size()];
            if (!finite_pt(p) || !finite_pt(q)) {
                return false;
            }
            if (!internal::coincident(p, q, q)) {
                raw.emplace_back(p, q);
            }
        }
    }

    std::vector<Point2D> splits;
    for (const auto& e : raw) {
        (void)find_or_add_node(g, e.first);
        (void)find_or_add_node(g, e.second);
        if (detail::budget_exceeded()) {
            return false;
        }
    }
    for (std::size_t i = 0; i < raw.size(); ++i) {
        for (std::size_t j = i + 1; j < raw.size(); ++j) {
            if (!detail::charge_work()) {
                return false;
            }
            Point2D hit{};
            if (detail::exact::exact_range_ok(raw[i].first) &&
                detail::exact::exact_range_ok(raw[i].second) &&
                detail::exact::exact_range_ok(raw[j].first) &&
                detail::exact::exact_range_ok(raw[j].second)) {
                if (detail::exact::exact_proper_crossing(raw[i].first, raw[i].second, raw[j].first,
                                                         raw[j].second, hit) &&
                    internal::coincident(hit, raw[i].first, raw[i].second) &&
                    internal::coincident(hit, raw[j].first, raw[j].second)) {
                    splits.push_back(hit);
                }
            } else {
                Point2D fallback{};
                if (Geometry::intersect_segments(raw[i].first, raw[i].second, raw[j].first,
                                                 raw[j].second, fallback)) {
                    splits.push_back(fallback);
                }
            }
        }
    }
    for (const Point2D& p : splits) {
        (void)find_or_add_node(g, p);
        if (detail::budget_exceeded()) {
            return false;
        }
    }

    for (const auto& e : raw) {
        std::vector<std::pair<double, std::size_t>> along;
        const Point2D d = e.second - e.first;
        for (std::size_t n = 0; n < g.nodes.size(); ++n) {
            if (!detail::charge_work()) {
                return false;
            }
            if (!internal::coincident(g.nodes[n], e.first, e.second)) {
                continue;
            }
            along.emplace_back((g.nodes[n] - e.first).dot(d), n);
        }
        std::sort(along.begin(), along.end(), [](const auto& x, const auto& y) {
            if (x.first < y.first) {
                return true;
            }
            if (y.first < x.first) {
                return false;
            }
            return x.second < y.second;
        });
        for (std::size_t k = 0; k + 1 < along.size(); ++k) {
            add_edge(g, along[k].second, along[k + 1].second);
            if (detail::budget_exceeded()) {
                return false;
            }
        }
    }
    return !g.nodes.empty() && !g.edges.empty();
}

struct Half {
    std::size_t from = 0;
    std::size_t to = 0;
    std::size_t twin = 0;
    std::size_t next = 0;
    bool used = false;
};

[[nodiscard]] double heading(const Point2D& a, const Point2D& b) noexcept {
    return math::atan2(b.y - a.y, b.x - a.x);
}

[[nodiscard]] bool build_halves(const Graph& g, std::vector<Half>& halves,
                                std::vector<std::vector<std::size_t>>& outgoing) {
    halves.clear();
    outgoing.assign(g.nodes.size(), {});
    halves.reserve(g.edges.size() * 2);
    for (const auto& e : g.edges) {
        const std::size_t i = halves.size();
        halves.push_back(Half{e.first, e.second, i + 1, 0, false});
        halves.push_back(Half{e.second, e.first, i, 0, false});
        outgoing[e.first].push_back(i);
        outgoing[e.second].push_back(i + 1);
    }
    for (std::size_t n = 0; n < outgoing.size(); ++n) {
        auto& out = outgoing[n];
        std::sort(out.begin(), out.end(), [&](std::size_t a, std::size_t b) {
            const double ha = heading(g.nodes[n], g.nodes[halves[a].to]);
            const double hb = heading(g.nodes[n], g.nodes[halves[b].to]);
            if (ha < hb) {
                return true;
            }
            if (hb < ha) {
                return false;
            }
            return a < b;
        });
    }
    for (Half& h : halves) {
        const auto& out = outgoing[h.to];
        const std::size_t deg = out.size();
        if (deg == 0) {
            return false;
        }
        std::size_t twin_k = deg;
        for (std::size_t t = 0; t < deg; ++t) {
            if (out[t] == h.twin) {
                twin_k = t;
                break;
            }
        }
        if (twin_k == deg) {
            return false;
        }
        h.next = out[(twin_k + deg - 1) % deg];
    }
    return true;
}

[[nodiscard]] bool drop_thin(const std::vector<Point2D>& loop) noexcept {
    if (loop.size() < 3) {
        return true;
    }
    return detail::thinner_than_width_cut(loop);
}

void split_repeated_nodes(std::vector<std::size_t> cycle,
                          std::vector<std::vector<std::size_t>>& out) {
    std::vector<std::vector<std::size_t>> pending;
    pending.push_back(std::move(cycle));
    while (!pending.empty()) {
        std::vector<std::size_t> cur = std::move(pending.back());
        pending.pop_back();
        std::size_t ia = cur.size();
        std::size_t ib = cur.size();
        for (std::size_t j = 0; j < cur.size() && ia == cur.size(); ++j) {
            for (std::size_t k = 0; k < j; ++k) {
                if (cur[k] == cur[j]) {
                    ia = k;
                    ib = j;
                    break;
                }
            }
        }
        if (ia == cur.size()) {
            if (cur.size() >= 3) {
                out.push_back(std::move(cur));
            }
            continue;
        }
        std::vector<std::size_t> between(cur.begin() + static_cast<std::ptrdiff_t>(ia),
                                         cur.begin() + static_cast<std::ptrdiff_t>(ib));
        std::vector<std::size_t> rest(cur.begin(), cur.begin() + static_cast<std::ptrdiff_t>(ia));
        rest.insert(rest.end(), cur.begin() + static_cast<std::ptrdiff_t>(ib), cur.end());
        pending.push_back(std::move(between));
        pending.push_back(std::move(rest));
    }
}

[[nodiscard]] bool hole_inside_outer(const Polygon2D& outer, const Polygon2D& hole) noexcept {
    for (const Point2D& p : hole.vertices) {
        if (on_boundary(outer, p)) {
            continue;
        }
        return outer.contains_point(p);
    }
    return outer.contains_point(hole.centroid());
}

[[nodiscard]] std::vector<Region> nest_loops(std::vector<std::vector<Point2D>> loops,
                                             KernelError& error) {
    loops.erase(std::remove_if(loops.begin(), loops.end(),
                               [](const std::vector<Point2D>& loop) { return drop_thin(loop); }),
                loops.end());
    std::vector<std::vector<Point2D>> outers;
    std::vector<std::vector<Point2D>> holes;
    for (auto& loop : loops) {
        if (Geometry::signed_area(loop) > 0.0) {
            outers.push_back(std::move(loop));
        } else {
            holes.push_back(std::move(loop));
        }
    }
    if (outers.empty()) {
        if (!holes.empty()) {
            error = KernelError::BooleanTopologyError;
        }
        return {};
    }
    std::vector<Region> out(outers.size());
    for (std::size_t i = 0; i < outers.size(); ++i) {
        out[i].outer = Polygon2D(outers[i]);
    }
    for (auto& hole_loop : holes) {
        const Polygon2D hole(hole_loop);
        std::size_t best = out.size();
        double best_area = 0.0;
        for (std::size_t i = 0; i < out.size(); ++i) {
            if (!hole_inside_outer(out[i].outer, hole)) {
                continue;
            }
            const double area = out[i].outer.area();
            if (best == out.size() || area < best_area) {
                best = i;
                best_area = area;
            }
        }
        if (best == out.size()) {
            error = KernelError::BooleanTopologyError;
            return {};
        }
        out[best].holes.push_back(hole);
    }
    for (Region& reg : out) {
        ensure_winding(reg);
        if (validate(reg) != KernelError::None || !reg.outer.is_simple()) {
            error = KernelError::BooleanTopologyError;
            return {};
        }
        for (const Polygon2D& hole : reg.holes) {
            if (!hole.is_simple()) {
                error = KernelError::BooleanTopologyError;
                return {};
            }
        }
    }
    std::sort(out.begin(), out.end(), [](const Region& a, const Region& b) {
        if (a.outer[0].x < b.outer[0].x) {
            return true;
        }
        if (b.outer[0].x < a.outer[0].x) {
            return false;
        }
        if (a.outer[0].y < b.outer[0].y) {
            return true;
        }
        if (b.outer[0].y < a.outer[0].y) {
            return false;
        }
        return a.outer.area() < b.outer.area();
    });
    return out;
}

[[nodiscard]] RegionBoolResult from_polygon_boolean(const Region& a, const Region& b,
                                                    PolygonBoolOp op) {
    const PolyBoolResult pb = polygon_boolean(a.outer.vertices, b.outer.vertices, op);
    RegionBoolResult out;
    out.error = pb.error;
    if (pb.error != KernelError::None) {
        return out;
    }
    out.shapes = pb.shapes;
    for (Region& reg : out.shapes) {
        ensure_winding(reg);
    }
    return out;
}

[[nodiscard]] RegionBoolResult boolean_arrangement(const Region& a, const Region& b,
                                                   PolygonBoolOp op) {
    RegionBoolResult out;
    Graph g;
    if (!build_graph(a, b, g)) {
        out.error = detail::budget_exceeded() ? KernelError::WorkBudgetExceeded
                                              : KernelError::BooleanTopologyError;
        return out;
    }
    std::vector<Half> halves;
    std::vector<std::vector<std::size_t>> outgoing;
    if (!build_halves(g, halves, outgoing)) {
        out.error = KernelError::BooleanTopologyError;
        return out;
    }
    (void)outgoing;
    std::vector<char> keep(halves.size(), 0);
    std::vector<std::vector<std::size_t>> boundary(g.nodes.size());
    for (std::size_t i = 0; i < halves.size(); ++i) {
        const Point2D& from = g.nodes[halves[i].from];
        const Point2D& to = g.nodes[halves[i].to];
        const bool left = apply_op(op, material_side(a, from, to, true),
                                   material_side(b, from, to, true));
        const bool right = apply_op(op, material_side(a, from, to, false),
                                    material_side(b, from, to, false));
        if (left != right && left) {
            keep[i] = 1;
            boundary[halves[i].from].push_back(i);
        }
        if (detail::budget_exceeded()) {
            out.error = KernelError::WorkBudgetExceeded;
            return out;
        }
    }
    for (std::size_t n = 0; n < boundary.size(); ++n) {
        auto& edges = boundary[n];
        std::sort(edges.begin(), edges.end(), [&](std::size_t x, std::size_t y) {
            const double hx = heading(g.nodes[n], g.nodes[halves[x].to]);
            const double hy = heading(g.nodes[n], g.nodes[halves[y].to]);
            if (hx < hy) {
                return true;
            }
            if (hy < hx) {
                return false;
            }
            return x < y;
        });
    }
    std::vector<std::size_t> next(halves.size(), 0);
    for (std::size_t i = 0; i < halves.size(); ++i) {
        if (keep[i] == 0) {
            continue;
        }
        const auto& edges = boundary[halves[i].to];
        if (edges.empty()) {
            out.error = KernelError::BooleanTopologyError;
            return out;
        }
        const double back = heading(g.nodes[halves[i].to], g.nodes[halves[i].from]);
        std::size_t best = edges.size() - 1;
        for (std::size_t t = 0; t < edges.size(); ++t) {
            const double hdg = heading(g.nodes[halves[i].to], g.nodes[halves[edges[t]].to]);
            if (back < hdg) {
                best = (t + edges.size() - 1) % edges.size();
                break;
            }
        }
        next[i] = edges[best];
    }

    std::vector<char> used(halves.size(), 0);
    std::vector<std::vector<Point2D>> loops;
    for (std::size_t i = 0; i < halves.size(); ++i) {
        if (keep[i] == 0 || used[i] != 0) {
            continue;
        }
        std::vector<std::size_t> cycle;
        std::size_t h = i;
        bool closed = false;
        for (std::size_t step = 0; step <= halves.size(); ++step) {
            used[h] = 1;
            cycle.push_back(halves[h].from);
            h = next[h];
            if (h == i) {
                closed = true;
                break;
            }
        }
        if (!closed || cycle.size() < 3) {
            out.error = KernelError::BooleanTopologyError;
            return out;
        }
        std::vector<std::vector<std::size_t>> simple;
        split_repeated_nodes(std::move(cycle), simple);
        for (const std::vector<std::size_t>& nodes : simple) {
            std::vector<Point2D> loop;
            loop.reserve(nodes.size());
            for (const std::size_t n : nodes) {
                loop.push_back(g.nodes[n]);
            }
            loops.push_back(std::move(loop));
        }
    }
    if (detail::budget_exceeded()) {
        out.error = KernelError::WorkBudgetExceeded;
        return out;
    }
    if (loops.empty()) {
        out.error = KernelError::None;
        return out;
    }
    KernelError error = KernelError::None;
    out.shapes = nest_loops(std::move(loops), error);
    if (detail::budget_exceeded()) {
        out.shapes.clear();
        out.error = KernelError::WorkBudgetExceeded;
        return out;
    }
    out.error = error;
    if (error != KernelError::None) {
        out.shapes.clear();
    }
    return out;
}

}  // namespace

RegionBoolResult region_boolean(const Region& a, const Region& b, PolygonBoolOp op) noexcept {
    detail::WorkBudget local;
    const bool nested = detail::current_budget() != nullptr;
    detail::BudgetScope scope(nested ? *detail::current_budget() : local);

    RegionBoolResult out;
    const KernelError a_err = check_region(a);
    if (a_err != KernelError::None) {
        out.error = a_err;
        return out;
    }
    const KernelError b_err = check_region(b);
    if (b_err != KernelError::None) {
        out.error = b_err;
        return out;
    }
    if (detail::budget_exceeded()) {
        out.error = KernelError::WorkBudgetExceeded;
        return out;
    }
    if (a.holes.empty() && b.holes.empty()) {
        return from_polygon_boolean(a, b, op);
    }
    return boolean_arrangement(a, b, op);
}

}  // namespace nscad::kernel
