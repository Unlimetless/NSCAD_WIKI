// RegionDecompose.cpp - split a complex Region into simple Regions.
//
// Fill rule: NonZeroWinding on every ring. Material is fill(outer) minus
// the union of fill(hole_i). A well-formed region returns one wound copy.
// Otherwise outer and holes are one planar arrangement.
#include "nscad/region.hpp"
#include "nscad/math.hpp"
#include "nscad/precision.hpp"
#include "internal/exact_crossing.hpp"
#include "internal/loop_width.hpp"
#include "internal/polygon_boolean_internal.hpp"
#include "internal/work_budget.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

namespace nscad::kernel {

namespace {

void write_err(KernelError* err, KernelError code) noexcept {
    if (err != nullptr) {
        *err = code;
    }
}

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
    if (rings_meet(hole, outer)) {
        return false;
    }
    const Point2D mid{(hole[0].x + hole[1].x) * 0.5, (hole[0].y + hole[1].y) * 0.5};
    const Point2D dir = hole[1] - hole[0];
    const double len = dir.length();
    if (!(len > 0.0)) {
        return false;
    }
    const Point2D left{-dir.y / len, dir.x / len};
    const Point2D sample{mid.x + left.x * (policy::GEOMETRIC_EPS * 4.0),
                         mid.y + left.y * (policy::GEOMETRIC_EPS * 4.0)};
    const Point2D probe = hole.contains_point(sample) ? sample : hole.centroid();
    return outer.contains_point(probe) && !on_boundary(outer, probe);
}

[[nodiscard]] bool holes_disjoint(const std::vector<Polygon2D>& holes) noexcept {
    for (std::size_t i = 0; i < holes.size(); ++i) {
        for (std::size_t j = i + 1; j < holes.size(); ++j) {
            if (rings_meet(holes[i], holes[j])) {
                return false;
            }
            if (holes[i].contains_point(holes[j][0]) && !on_boundary(holes[i], holes[j][0])) {
                return false;
            }
            if (holes[j].contains_point(holes[i][0]) && !on_boundary(holes[j], holes[i][0])) {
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

[[nodiscard]] bool well_formed(const Region& r) noexcept {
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
        // The query point sits on the classified piece. Skip every ring
        // edge that carries that piece so a midpoint rounded off the
        // supporting line is not counted as a crossing of itself.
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

[[nodiscard]] bool build_graph(const Region& r, Graph& g) {
    std::vector<Polygon2D> rings;
    rings.push_back(r.outer);
    rings.insert(rings.end(), r.holes.begin(), r.holes.end());

    std::vector<std::pair<Point2D, Point2D>> raw;
    for (const Polygon2D& ring : rings) {
        for (std::size_t i = 0; i < ring.size(); ++i) {
            const Point2D a = ring[i];
            const Point2D b = ring[(i + 1) % ring.size()];
            if (!finite_pt(a) || !finite_pt(b)) {
                return false;
            }
            if (!internal::coincident(a, b, b)) {
                raw.emplace_back(a, b);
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
        std::sort(along.begin(), along.end(), [](const auto& a, const auto& b) {
            if (a.first < b.first) {
                return true;
            }
            if (b.first < a.first) {
                return false;
            }
            return a.second < b.second;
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

[[nodiscard]] std::vector<Region> decompose_arrangement(const Region& r, KernelError& error) {
    Graph g;
    if (!build_graph(r, g)) {
        error = detail::budget_exceeded() ? KernelError::WorkBudgetExceeded
                                          : KernelError::BooleanTopologyError;
        return {};
    }
    std::vector<Half> halves;
    std::vector<std::vector<std::size_t>> outgoing;
    if (!build_halves(g, halves, outgoing)) {
        error = KernelError::BooleanTopologyError;
        return {};
    }
    (void)outgoing;
    std::vector<char> keep(halves.size(), 0);
    std::vector<std::vector<std::size_t>> boundary(g.nodes.size());
    for (std::size_t i = 0; i < halves.size(); ++i) {
        const Point2D& from = g.nodes[halves[i].from];
        const Point2D& to = g.nodes[halves[i].to];
        const bool left = material_side(r, from, to, true);
        const bool right = material_side(r, from, to, false);
        if (left != right && left) {
            keep[i] = 1;
            boundary[halves[i].from].push_back(i);
        }
        if (detail::budget_exceeded()) {
            error = KernelError::WorkBudgetExceeded;
            return {};
        }
    }
    for (std::size_t n = 0; n < boundary.size(); ++n) {
        auto& out = boundary[n];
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
    std::vector<std::size_t> next(halves.size(), 0);
    for (std::size_t i = 0; i < halves.size(); ++i) {
        if (keep[i] == 0) {
            continue;
        }
        const auto& out = boundary[halves[i].to];
        if (out.empty()) {
            error = KernelError::BooleanTopologyError;
            return {};
        }
        // Keep material on the left: the next kept half is the outgoing
        // immediately clockwise from the reverse heading. The reverse
        // itself is usually not kept, so the search uses heading, not
        // the twin index.
        const double back = heading(g.nodes[halves[i].to], g.nodes[halves[i].from]);
        std::size_t best = out.size() - 1;
        for (std::size_t t = 0; t < out.size(); ++t) {
            const double hdg = heading(g.nodes[halves[i].to], g.nodes[halves[out[t]].to]);
            if (back < hdg) {
                best = (t + out.size() - 1) % out.size();
                break;
            }
        }
        next[i] = out[best];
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
            error = KernelError::BooleanTopologyError;
            return {};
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
    if (loops.empty()) {
        error = KernelError::None;
        return {};
    }
    return nest_loops(std::move(loops), error);
}

}  // namespace

std::vector<Region> decompose_into_simple_regions(const Region& r, KernelError* err) noexcept {
    detail::WorkBudget local;
    const bool nested = detail::current_budget() != nullptr;
    detail::BudgetScope scope(nested ? *detail::current_budget() : local);

    const KernelError valid = validate(r);
    if (valid != KernelError::None) {
        write_err(err, valid);
        return {};
    }
    if (well_formed(r)) {
        if (detail::budget_exceeded()) {
            write_err(err, KernelError::WorkBudgetExceeded);
            return {};
        }
        Region copy = r;
        ensure_winding(copy);
        write_err(err, KernelError::None);
        return {std::move(copy)};
    }
    if (detail::budget_exceeded()) {
        write_err(err, KernelError::WorkBudgetExceeded);
        return {};
    }
    KernelError error = KernelError::None;
    std::vector<Region> parts = decompose_arrangement(r, error);
    if (detail::budget_exceeded()) {
        write_err(err, KernelError::WorkBudgetExceeded);
        return {};
    }
    write_err(err, error);
    if (error != KernelError::None) {
        return {};
    }
    return parts;
}

}  // namespace nscad::kernel
