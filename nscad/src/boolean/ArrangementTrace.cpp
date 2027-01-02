// ArrangementTrace.cpp - tracing, thin-part cuts, nesting, and boolean loops.
#include "internal/arrangement_impl.hpp"
#include "nscad/math.hpp"
#include "nscad/precision.hpp"
#include "internal/loop_width.hpp"
#include "internal/segment_sweep.hpp"
#include "internal/polygon_boolean_internal.hpp"
#include "internal/work_budget.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <unordered_map>
#include <utility>
#include <vector>

namespace nscad::kernel {
namespace arrangement {

void split_repeated_nodes(std::vector<std::size_t> cycle,
                          std::vector<std::vector<std::size_t>>& out);

void cut_thin_parts(std::vector<Point2D>& loop);

double turn_angle(const Point2D& reversed, const Point2D& out) noexcept {
    double ang = math::atan2(reversed.cross(out), reversed.dot(out));
    if (ang < 0.0) {
        ang += 2.0 * PI;
    }
    return ang;
}

void split_by_keys(std::vector<std::size_t> cycle, const std::vector<std::size_t>& keys,
                   std::vector<std::vector<std::size_t>>& out, std::size_t min_keep) {
    std::vector<std::vector<std::size_t>> pending_cycle;
    std::vector<std::vector<std::size_t>> pending_keys;
    pending_cycle.push_back(std::move(cycle));
    pending_keys.push_back(keys);
    while (!pending_cycle.empty()) {
        std::vector<std::size_t> cur = std::move(pending_cycle.back());
        std::vector<std::size_t> cur_keys = std::move(pending_keys.back());
        pending_cycle.pop_back();
        pending_keys.pop_back();
        std::size_t ia = cur.size();
        std::size_t ib = cur.size();
        std::unordered_map<std::size_t, std::size_t> seen;
        for (std::size_t j = 0; j < cur.size() && ia == cur.size(); ++j) {
            const auto it = seen.find(cur_keys[j]);
            if (it != seen.end()) {
                ia = it->second;
                ib = j;
            } else {
                seen.emplace(cur_keys[j], j);
            }
        }
        if (ia == cur.size()) {
            if (cur.size() >= min_keep) {
                out.push_back(std::move(cur));
            }
            continue;
        }
        std::vector<std::size_t> between(cur.begin() + static_cast<std::ptrdiff_t>(ia),
                                         cur.begin() + static_cast<std::ptrdiff_t>(ib));
        std::vector<std::size_t> between_keys(cur_keys.begin() + static_cast<std::ptrdiff_t>(ia),
                                              cur_keys.begin() + static_cast<std::ptrdiff_t>(ib));
        std::vector<std::size_t> rest(cur.begin(), cur.begin() + static_cast<std::ptrdiff_t>(ia));
        std::vector<std::size_t> rest_keys(cur_keys.begin(),
                                           cur_keys.begin() + static_cast<std::ptrdiff_t>(ia));
        rest.insert(rest.end(), cur.begin() + static_cast<std::ptrdiff_t>(ib), cur.end());
        rest_keys.insert(rest_keys.end(), cur_keys.begin() + static_cast<std::ptrdiff_t>(ib),
                         cur_keys.end());
        pending_cycle.push_back(std::move(between));
        pending_keys.push_back(std::move(between_keys));
        pending_cycle.push_back(std::move(rest));
        pending_keys.push_back(std::move(rest_keys));
    }
}

std::vector<std::vector<std::size_t>> split_at_repeated_nodes(
    const std::vector<BoundaryEdge>& edges, std::vector<std::size_t> cycle) {
    std::vector<std::size_t> keys;
    keys.reserve(cycle.size());
    for (const std::size_t k : cycle) {
        keys.push_back(edges[k].from);
    }
    std::vector<std::vector<std::size_t>> done;
    split_by_keys(std::move(cycle), keys, done, 0);
    return done;
}

std::vector<std::size_t> common_edges(const std::vector<std::size_t>& a,
                                      const std::vector<std::size_t>& b) {
    std::vector<std::size_t> out;
    for (const std::size_t e : a) {
        if (std::find(b.begin(), b.end(), e) != b.end()) {
            out.push_back(e);
        }
    }
    return out;
}

struct Step {
    std::size_t node;
    const std::vector<std::size_t>* edges;
};

std::vector<std::size_t> loop_nodes(const std::vector<Step>& steps,
                                    const std::vector<std::size_t>& out_degree,
                                    const std::vector<std::uint64_t>& blocked_segments) {
    const std::size_t m = steps.size();
    std::vector<char> passes(m, 0);
    std::size_t start = m;
    for (std::size_t j = 0; j < m; ++j) {
        const Step& in = steps[(j + m - 1) % m];
        const Step& out = steps[j];
        passes[j] = static_cast<char>(out_degree[out.node] == 1 &&
                                      !common_edges(*in.edges, *out.edges).empty());
        if (passes[j] == 0 && start == m) {
            start = j;
        }
    }
    std::vector<std::size_t> nodes;
    nodes.reserve(m);
    if (start == m) {
        for (const Step& st : steps) {
            nodes.push_back(st.node);
        }
        return nodes;
    }
    std::vector<std::size_t> kept_pos;
    kept_pos.reserve(m);
    std::vector<std::size_t> run;
    for (std::size_t step = 0; step < m; ++step) {
        const std::size_t j = (start + step) % m;
        const Step& out = steps[j];
        if (passes[j] != 0) {
            std::vector<std::size_t> shared = common_edges(run, *out.edges);
            if (!shared.empty()) {
                run = std::move(shared);
                continue;
            }
        }
        kept_pos.push_back(step);
        run = *out.edges;
    }
    const std::size_t kcount = kept_pos.size();
    for (std::size_t k = 0; k < kcount; ++k) {
        const std::size_t p1 = kept_pos[k];
        const std::size_t p2 = k + 1 < kcount ? kept_pos[k + 1] : kept_pos[0] + m;
        const std::size_t a = steps[(start + p1) % m].node;
        const std::size_t b = steps[(start + p2) % m].node;
        nodes.push_back(a);
        if (p2 > p1 + 1) {
            const std::uint64_t key = segment_key(std::min(a, b), std::max(a, b));
            if (std::binary_search(blocked_segments.begin(), blocked_segments.end(), key)) {
                for (std::size_t p = p1 + 1; p < p2; ++p) {
                    nodes.push_back(steps[(start + p) % m].node);
                }
            }
        }
    }
    return nodes;
}

std::vector<std::vector<std::size_t>> trace_cycles(const Arrangement& arr,
                                                   const std::vector<BoundaryEdge>& edges,
                                                   bool& all_closed) {
    all_closed = true;
    std::vector<std::vector<std::size_t>> outgoing(arr.nodes.size());
    for (std::size_t k = 0; k < edges.size(); ++k) {
        outgoing[edges[k].from].push_back(k);
    }
    std::vector<char> used(edges.size(), 0);
    std::vector<std::vector<std::size_t>> cycles;
    for (std::size_t start = 0; start < edges.size(); ++start) {
        if (used[start] != 0) {
            continue;
        }
        used[start] = 1;
        std::vector<std::size_t> cycle{start};
        std::size_t prev = edges[start].from;
        std::size_t current = edges[start].to;
        while (current != edges[start].from) {
            if (!detail::charge_work()) {
                all_closed = false;
                return {};
            }
            const Point2D reversed = arr.nodes[prev] - arr.nodes[current];
            std::size_t best = edges.size();
            double best_ang = 0.0;
            for (const std::size_t k : outgoing[current]) {
                if (used[k] != 0) {
                    continue;
                }
                const double ang = turn_angle(reversed, arr.nodes[edges[k].to] - arr.nodes[current]);
                if (best == edges.size() || ang > best_ang) {
                    best = k;
                    best_ang = ang;
                }
            }
            if (best == edges.size()) {
                all_closed = false;
                return {};
            }
            used[best] = 1;
            cycle.push_back(best);
            prev = current;
            current = edges[best].to;
        }
        for (std::vector<std::size_t>& part : split_at_repeated_nodes(edges, std::move(cycle))) {
            cycles.push_back(std::move(part));
        }
    }
    return cycles;
}

bool fewer_than_three_distinct(const std::vector<Point2D>& loop) noexcept {
    if (loop.size() < 3) {
        return true;
    }
    const Point2D* last = &loop.front();
    std::size_t count = 1;
    for (std::size_t i = 1; i < loop.size(); ++i) {
        if (!last->nearly_equals(loop[i], policy::GEOMETRIC_EPS)) {
            last = &loop[i];
            ++count;
        }
    }
    if (count > 1 && loop.front().nearly_equals(*last, policy::GEOMETRIC_EPS)) {
        --count;
    }
    return count < 3;
}

bool drop_thin_loop(const std::vector<Point2D>& loop) noexcept {
    if (fewer_than_three_distinct(loop)) {
        return true;
    }
    return detail::thinner_than_width_cut(loop);
}

bool chord_is_clear_loop(const std::vector<Point2D>& kept, std::size_t ia, std::size_t ib) noexcept {
    const Point2D& a = kept[ia];
    const Point2D& b = kept[ib];
    const std::size_t n = kept.size();
    for (std::size_t k = 0; k < n; ++k) {
        if (k != ia && k != ib && coincident(kept[k], a, b)) {
            return false;
        }
        const std::size_t k2 = (k + 1) % n;
        if (k == ia || k == ib || k2 == ia || k2 == ib) {
            continue;
        }
        if (edges_cross(a, b, kept[k], kept[k2])) {
            return false;
        }
    }
    return true;
}

double part_twice_area(const std::vector<Point2D>& part) noexcept {
    const Point2D& o = part.front();
    double twice = 0.0;
    for (std::size_t k = 1; k + 1 < part.size(); ++k) {
        const Point2D a = part[k] - o;
        const Point2D b = part[k + 1] - o;
        twice += a.x * b.y - a.y * b.x;
    }
    return twice;
}

bool next_thin_cut(const std::vector<Point2D>& pts, std::size_t& i, std::size_t& j,
                   bool& inner_thin) {
    const std::size_t m = pts.size();
    const double cut = 2.0 * policy::GEOMETRIC_EPS + detail::placement_ulp(pts);
    const std::vector<std::size_t> order = order_by_x(pts);
    std::vector<std::pair<std::size_t, std::size_t>> pairs;
    for (std::size_t k = 0; k < m; ++k) {
        const Point2D& p = pts[order[k]];
        for (std::size_t q = k + 1; q < m; ++q) {
            if (!detail::charge_work()) {
                return false;
            }
            const Point2D& r = pts[order[q]];
            if (r.x - p.x > cut) {
                break;
            }
            if ((r - p).length_sq() > cut * cut) {
                continue;
            }
            const std::size_t lo = std::min(order[k], order[q]);
            const std::size_t hi = std::max(order[k], order[q]);
            if (hi == lo + 1 || (lo == 0 && hi == m - 1)) {
                continue;
            }
            pairs.emplace_back(lo, hi);
        }
    }
    std::sort(pairs.begin(), pairs.end());
    for (const auto& pair : pairs) {
        const std::size_t a = pair.first;
        const std::size_t b = pair.second;
        std::vector<Point2D> inner(pts.begin() + static_cast<std::ptrdiff_t>(a),
                                   pts.begin() + static_cast<std::ptrdiff_t>(b) + 1);
        std::vector<Point2D> outer(pts.begin(), pts.begin() + static_cast<std::ptrdiff_t>(a) + 1);
        outer.insert(outer.end(), pts.begin() + static_cast<std::ptrdiff_t>(b), pts.end());
        const bool inner_is_thin = drop_thin_loop(inner);
        const bool outer_is_thin = drop_thin_loop(outer);
        if (inner_is_thin == outer_is_thin) {
            continue;
        }
        if (part_twice_area(inner_is_thin ? inner : outer) < 0.0) {
            continue;
        }
        if (inner_is_thin) {
            if (!chord_is_clear_loop(outer, a, a + 1)) {
                continue;
            }
        } else if (!chord_is_clear_loop(inner, 0, inner.size() - 1)) {
            continue;
        }
        i = a;
        j = b;
        inner_thin = inner_is_thin;
        return true;
    }
    return false;
}

void cut_thin_parts_steps(const Arrangement& arr, std::vector<Step>& steps,
                          const std::vector<std::size_t>& no_edges) {
    bool changed = true;
    while (changed && steps.size() > 3) {
        changed = false;
        std::vector<Point2D> pts(steps.size());
        for (std::size_t k = 0; k < steps.size(); ++k) {
            pts[k] = arr.nodes[steps[k].node];
        }
        std::size_t i = 0;
        std::size_t j = 0;
        bool inner_thin = false;
        if (!next_thin_cut(pts, i, j, inner_thin)) {
            break;
        }
        if (inner_thin) {
            steps[i].edges = &no_edges;
            steps.erase(steps.begin() + static_cast<std::ptrdiff_t>(i) + 1,
                        steps.begin() + static_cast<std::ptrdiff_t>(j));
        } else {
            steps[j].edges = &no_edges;
            std::vector<Step> kept(steps.begin() + static_cast<std::ptrdiff_t>(i),
                                   steps.begin() + static_cast<std::ptrdiff_t>(j) + 1);
            steps.swap(kept);
        }
        changed = true;
    }
}

std::vector<std::vector<Point2D>> trace_loops(const Arrangement& arr,
                                              const std::vector<BoundaryEdge>& edges,
                                              bool& all_closed) {
    const std::vector<std::vector<std::size_t>> cycles = trace_cycles(arr, edges, all_closed);
    std::vector<std::size_t> out_degree(arr.nodes.size(), 0);
    std::vector<std::uint64_t> blocked_segments;
    blocked_segments.reserve(edges.size());
    for (const BoundaryEdge& e : edges) {
        ++out_degree[e.from];
        blocked_segments.push_back(segment_key(std::min(e.from, e.to), std::max(e.from, e.to)));
    }
    std::sort(blocked_segments.begin(), blocked_segments.end());
    blocked_segments.erase(std::unique(blocked_segments.begin(), blocked_segments.end()),
                           blocked_segments.end());
    const std::vector<std::size_t> no_edges;
    std::vector<std::vector<Point2D>> loops;
    for (const std::vector<std::size_t>& cycle : cycles) {
        std::vector<Step> steps;
        steps.reserve(cycle.size());
        for (const std::size_t k : cycle) {
            steps.push_back(Step{edges[k].from, &edges[k].edges});
        }
        const auto lowest = std::min_element(
            steps.begin(), steps.end(),
            [](const Step& a, const Step& b) { return a.node < b.node; });
        std::rotate(steps.begin(), lowest, steps.end());
        cut_thin_parts_steps(arr, steps, no_edges);
        std::vector<Point2D> raw;
        raw.reserve(steps.size());
        for (const Step& st : steps) {
            raw.push_back(arr.nodes[st.node]);
        }
        if (drop_thin_loop(raw)) {
            continue;
        }
        const std::vector<std::size_t> nodes = loop_nodes(steps, out_degree, blocked_segments);
        if (nodes.size() < 3) {
            continue;
        }
        std::vector<Point2D> loop;
        loop.reserve(nodes.size());
        for (const std::size_t node : nodes) {
            loop.push_back(arr.nodes[node]);
        }
        if (std::abs(Geometry::signed_area(loop)) > 0.0) {
            loops.push_back(std::move(loop));
        }
    }
    return loops;
}

std::vector<Point2D> as_clockwise(const std::vector<Point2D>& loop) {
    std::vector<Point2D> out = loop;
    if (Geometry::signed_area(out) > 0.0) {
        std::reverse(out.begin(), out.end());
    }
    return out;
}

std::vector<BoundaryEdge> close_coincident_gaps(const Arrangement& arr,
                                                std::vector<BoundaryEdge> edges) {
    std::vector<BoundaryEdge> reversed;
    reversed.reserve(edges.size());
    for (const BoundaryEdge& e : edges) {
        reversed.push_back(BoundaryEdge{e.to, e.from, {}});
    }
    bool closed = true;
    const std::vector<std::vector<std::size_t>> faces = trace_cycles(arr, reversed, closed);
    if (!closed) {
        return edges;
    }
    std::vector<char> removed(edges.size(), 0);
    bool any = false;
    for (const std::vector<std::size_t>& face : faces) {
        std::vector<Point2D> loop;
        loop.reserve(face.size());
        for (auto it = face.rbegin(); it != face.rend(); ++it) {
            loop.push_back(arr.nodes[edges[*it].from]);
        }
        const double cut = policy::GEOMETRIC_EPS + detail::placement_ulp(loop);
        if (!(detail::loop_width(loop) > cut)) {
            for (const std::size_t k : face) {
                removed[k] = 1;
            }
            any = true;
        }
    }
    if (!any) {
        return edges;
    }
    std::vector<BoundaryEdge> kept;
    kept.reserve(edges.size());
    for (std::size_t k = 0; k < edges.size(); ++k) {
        if (removed[k] == 0) {
            kept.push_back(std::move(edges[k]));
        }
    }
    return kept;
}

bool hole_inside_outer(const Polygon2D& outer, const Polygon2D& hole) noexcept;

[[nodiscard]] bool on_outer_boundary(const Polygon2D& outer, const Point2D& p) noexcept {
    for (std::size_t i = 0; i < outer.size(); ++i) {
        if (!detail::charge_work()) {
            return false;
        }
        if (coincident(p, outer[i], outer[(i + 1) % outer.size()])) {
            return true;
        }
    }
    return false;
}

PolyBoolResult loops_to_result(std::vector<std::vector<Point2D>> loops) {
    loops.erase(std::remove_if(loops.begin(), loops.end(),
                               [](const std::vector<Point2D>& loop) {
                                   return drop_thin_loop(loop);
                               }),
                loops.end());
    if (loops.empty()) {
        return PolyBoolResult{};
    }

    std::vector<std::vector<Point2D>> outer_loops;
    std::vector<std::vector<Point2D>> hole_loops;
    for (auto& loop : loops) {
        if (Geometry::signed_area(loop) > 0.0) {
            outer_loops.push_back(std::move(loop));
        } else {
            hole_loops.push_back(std::move(loop));
        }
    }
    if (outer_loops.empty() && !hole_loops.empty()) {
        PolyBoolResult topo_error;
        topo_error.error = KernelError::BooleanTopologyError;
        return topo_error;
    }

    std::vector<Polygon2D> outer_polys;
    outer_polys.reserve(outer_loops.size());
    for (const auto& loop : outer_loops) {
        outer_polys.emplace_back(loop);
    }
    std::vector<std::vector<std::size_t>> holes_of(outer_loops.size());
    for (std::size_t h = 0; h < hole_loops.size(); ++h) {
        const Polygon2D hole(hole_loops[h]);
        std::size_t best = outer_loops.size();
        double best_area = 0.0;
        for (std::size_t i = 0; i < outer_polys.size(); ++i) {
            if (!hole_inside_outer(outer_polys[i], hole)) {
                if (detail::budget_exceeded()) {
                    PolyBoolResult over;
                    over.error = KernelError::WorkBudgetExceeded;
                    return over;
                }
                continue;
            }
            const double a = std::abs(Geometry::signed_area(outer_loops[i]));
            if (best == outer_loops.size() || a < best_area) {
                best = i;
                best_area = a;
            }
        }
        if (best < outer_loops.size()) {
            holes_of[best].push_back(h);
        } else {
            PolyBoolResult topo_error;
            topo_error.error = detail::budget_exceeded() ? KernelError::WorkBudgetExceeded
                                                         : KernelError::BooleanTopologyError;
            return topo_error;
        }
    }

    std::vector<PolygonWithHoles> shapes;
    for (std::size_t i = 0; i < outer_loops.size(); ++i) {
        PolygonWithHoles pwh;
        pwh.outer = Polygon2D(outer_loops[i]);
        for (const std::size_t h : holes_of[i]) {
            pwh.holes.push_back(Polygon2D(as_clockwise(hole_loops[h])));
        }
        ensure_winding(pwh);
        shapes.push_back(std::move(pwh));
    }

    PolyBoolResult res;
    for (const auto& l : outer_loops) {
        res.polygons.push_back(l);
    }
    for (const auto& l : hole_loops) {
        res.polygons.push_back(as_clockwise(l));
    }
    res.shapes = std::move(shapes);
    return res;
}

double heading(const Point2D& a, const Point2D& b) noexcept {
    return math::atan2(b.y - a.y, b.x - a.x);
}

bool hole_inside_outer(const Polygon2D& outer, const Polygon2D& hole) noexcept {
    bool any_off = false;
    for (const Point2D& p : hole.vertices) {
        if (!detail::charge_work()) {
            return false;
        }
        if (on_outer_boundary(outer, p)) {
            if (detail::budget_exceeded()) {
                return false;
            }
            continue;
        }
        if (detail::budget_exceeded()) {
            return false;
        }
        any_off = true;
        return outer.contains_point(p);
    }
    if (any_off) {
        return false;
    }
    const std::size_t n = hole.size();
    for (std::size_t i = 0; i < n; ++i) {
        if (!detail::charge_work()) {
            return false;
        }
        const Point2D& a = hole[i];
        const Point2D& b = hole[(i + 1) % n];
        const Point2D mid{(a.x + b.x) * 0.5, (a.y + b.y) * 0.5};
        if (on_outer_boundary(outer, mid)) {
            if (detail::budget_exceeded()) {
                return false;
            }
            continue;
        }
        if (detail::budget_exceeded()) {
            return false;
        }
        return outer.contains_point(mid);
    }
    return false;
}

bool ring_self_intersects(const std::vector<Point2D>& poly) noexcept {
    const std::size_t n = poly.size();
    if (n < 4) return false;
    std::vector<detail::SweepSegment> segs = detail::ring_sweep_segments(poly);
    std::vector<std::pair<std::size_t, std::size_t>> pairs;
    if (!detail::sweep_overlap_pairs(segs, 0.0, pairs)) {
        return false;
    }
    for (const auto& pair : pairs) {
        const std::size_t i = pair.first;
        const std::size_t j = pair.second;
        if (j == i + 1 || (i == 0 && j + 1 == n)) {
            continue;
        }
        if (!detail::charge_work()) {
            return false;
        }
        if (edges_cross(poly[i], poly[(i + 1) % n], poly[j], poly[(j + 1) % n])) {
            return true;
        }
    }
    return false;
}
bool build_halves(const Graph& g, std::vector<Half>& halves) {
    halves.clear();
    halves.reserve(g.edges.size() * 2);
    for (const auto& e : g.edges) {
        if (e.first >= g.nodes.size() || e.second >= g.nodes.size()) {
            return false;
        }
        const std::size_t i = halves.size();
        halves.push_back(Half{e.first, e.second, i + 1, 0, false});
        halves.push_back(Half{e.second, e.first, i, 0, false});
    }
    return true;
}

bool loop_contains_sample(const std::vector<Point2D>& loop, const Point2D& p) noexcept {
    int winding = 0;
    const std::size_t n = loop.size();
    for (std::size_t i = 0; i < n; ++i) {
        if (!detail::charge_work()) {
            return false;
        }
        if (ray_crosses(p, loop[i], loop[(i + 1) % n])) {
            winding += loop[i].y < loop[(i + 1) % n].y ? 1 : -1;
        }
    }
    return winding != 0;
}

// The centroid of a convex corner is inside a convex face. On a concave
// face that centroid can fall outside, so each convex corner is tried
// until the sample lies in the face.
bool face_sample(const std::vector<Point2D>& loop, Point2D& sample) noexcept {
    if (loop.size() < 3) {
        return false;
    }
    for (std::size_t i = 0; i < loop.size(); ++i) {
        const Point2D& a = loop[(i + loop.size() - 1) % loop.size()];
        const Point2D& b = loop[i];
        const Point2D& c = loop[(i + 1) % loop.size()];
        if (!((b - a).cross(c - b) > 0.0)) {
            continue;
        }
        const Point2D cand{(a.x + b.x + c.x) / 3.0, (a.y + b.y + c.y) / 3.0};
        if (loop_contains_sample(loop, cand)) {
            sample = cand;
            return true;
        }
        if (detail::budget_exceeded()) {
            return false;
        }
    }
    return false;
}

bool classify_faces(const Graph& g, const std::vector<Half>& halves, FaceSampleMaterial material,
                    void* ctx, std::vector<char>& keep) {
    if (material == nullptr) {
        return false;
    }
    std::vector<std::vector<std::size_t>> outgoing(g.nodes.size());
    for (std::size_t i = 0; i < halves.size(); ++i) {
        if (halves[i].from >= outgoing.size()) {
            return false;
        }
        outgoing[halves[i].from].push_back(i);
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
    std::vector<std::size_t> next(halves.size(), halves.size());
    for (std::size_t i = 0; i < halves.size(); ++i) {
        const auto& out = outgoing[halves[i].to];
        if (out.empty()) {
            return false;
        }
        const std::size_t twin = halves[i].twin;
        std::size_t twin_at = out.size();
        for (std::size_t t = 0; t < out.size(); ++t) {
            if (out[t] == twin) {
                twin_at = t;
                break;
            }
        }
        if (twin_at == out.size()) {
            return false;
        }
        next[i] = out[(twin_at + out.size() - 1) % out.size()];
    }
    std::vector<char> seen(halves.size(), 0);
    std::vector<char> face_material(halves.size(), 0);
    std::vector<std::size_t> face_of(halves.size(), halves.size());
    keep.assign(halves.size(), 0);
    for (std::size_t i = 0; i < halves.size(); ++i) {
        if (seen[i] != 0) {
            continue;
        }
        std::vector<std::size_t> cycle;
        std::size_t h = i;
        bool closed = false;
        for (std::size_t step = 0; step <= halves.size(); ++step) {
            if (!detail::charge_work()) {
                return false;
            }
            if (seen[h] != 0) {
                return false;
            }
            seen[h] = 1;
            cycle.push_back(h);
            h = next[h];
            if (h == i) {
                closed = true;
                break;
            }
        }
        if (!closed) {
            return false;
        }
        if (cycle.size() < 3) {
            continue;
        }
        std::vector<Point2D> loop;
        loop.reserve(cycle.size());
        for (const std::size_t e : cycle) {
            loop.push_back(g.nodes[halves[e].from]);
            face_of[e] = i;
        }
        bool kept_material = false;
        if (Geometry::signed_area(loop) > 0.0) {
            Point2D sample{};
            if (!face_sample(loop, sample)) {
                return false;
            }
            kept_material = material(ctx, sample);
            if (detail::budget_exceeded()) {
                return false;
            }
        }
        if (kept_material) {
            face_material[i] = 1;
        }
    }
    for (std::size_t i = 0; i < halves.size(); ++i) {
        const std::size_t left = face_of[i];
        const std::size_t right =
            halves[i].twin < face_of.size() ? face_of[halves[i].twin] : halves.size();
        const bool left_mat = left < face_material.size() && face_material[left] != 0;
        const bool right_mat = right < face_material.size() && face_material[right] != 0;
        if (left_mat && !right_mat) {
            keep[i] = 1;
        }
    }
    return true;
}

bool trace_selected_loops(const Graph& g, const std::vector<Half>& halves,
                          const std::vector<char>& keep,
                          std::vector<std::vector<Point2D>>& loops, KernelError& error) {
    loops.clear();
    std::vector<std::vector<std::size_t>> boundary(g.nodes.size());
    for (std::size_t i = 0; i < halves.size(); ++i) {
        if (keep[i] != 0) {
            boundary[halves[i].from].push_back(i);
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
            return false;
        }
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
    for (std::size_t i = 0; i < halves.size(); ++i) {
        if (keep[i] == 0 || used[i] != 0) {
            continue;
        }
        std::vector<std::size_t> cycle;
        std::size_t h = i;
        bool closed = false;
        for (std::size_t step = 0; step <= halves.size(); ++step) {
            if (!detail::charge_work()) {
                error = KernelError::WorkBudgetExceeded;
                return false;
            }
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
            return false;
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
    return true;
}

void split_repeated_nodes(std::vector<std::size_t> cycle,
                          std::vector<std::vector<std::size_t>>& out) {
    const std::vector<std::size_t> keys = cycle;
    split_by_keys(std::move(cycle), keys, out, 3);
}

void cut_thin_parts(std::vector<Point2D>& loop) {
    bool changed = true;
    while (changed && loop.size() > 3) {
        changed = false;
        std::size_t i = 0;
        std::size_t j = 0;
        bool inner_thin = false;
        if (!next_thin_cut(loop, i, j, inner_thin)) {
            break;
        }
        if (inner_thin) {
            loop.erase(loop.begin() + static_cast<std::ptrdiff_t>(i) + 1,
                       loop.begin() + static_cast<std::ptrdiff_t>(j));
        } else {
            std::vector<Point2D> kept(loop.begin() + static_cast<std::ptrdiff_t>(i),
                                      loop.begin() + static_cast<std::ptrdiff_t>(j) + 1);
            loop.swap(kept);
        }
        changed = true;
    }
}

std::vector<Region> nest_loops(std::vector<std::vector<Point2D>> loops, KernelError& error) {
    loops.erase(std::remove_if(loops.begin(), loops.end(),
                               [](const std::vector<Point2D>& loop) {
                                   return loop.size() < 3 || detail::thinner_than_width_cut(loop);
                               }),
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
                if (detail::budget_exceeded()) {
                    error = KernelError::WorkBudgetExceeded;
                    return {};
                }
                continue;
            }
            const double area = out[i].outer.area();
            if (best == out.size() || area < best_area) {
                best = i;
                best_area = area;
            }
        }
        if (best == out.size()) {
            error = detail::budget_exceeded() ? KernelError::WorkBudgetExceeded
                                              : KernelError::BooleanTopologyError;
            return {};
        }
        out[best].holes.push_back(hole);
    }
    for (Region& reg : out) {
        ensure_winding(reg);
        if (!detail::charge_work()) {
            error = KernelError::WorkBudgetExceeded;
            return {};
        }
        if (validate(reg) != KernelError::None || !reg.outer.is_simple()) {
            error = KernelError::BooleanTopologyError;
            return {};
        }
        for (const Polygon2D& hole : reg.holes) {
            if (!detail::charge_work()) {
                error = KernelError::WorkBudgetExceeded;
                return {};
            }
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

PolyBoolResult polygon_boolean_arranged(const std::vector<Point2D>& subject,
                                        const std::vector<Point2D>& clip,
                                        PolygonBoolOp op) {
    detail::WorkBudget local;
    const bool nested = detail::current_budget() != nullptr;
    detail::BudgetScope scope(nested ? *detail::current_budget() : local);

    auto budget_fail = [&]() {
        PolyBoolResult over;
        over.error = KernelError::WorkBudgetExceeded;
        return over;
    };

    Policy policy;
    policy.kind = Kind::Boolean;
    policy.subject_first = op == PolygonBoolOp::Difference;
    const Arrangement arr = build_arrangement({subject, clip}, policy);
    if (detail::budget_exceeded()) {
        return budget_fail();
    }
    const std::vector<Piece> s_pieces = pieces_of(arr, 0, arr.subject_edges);
    const std::vector<Piece> c_pieces = pieces_of(arr, arr.subject_edges, arr.edge_from.size());
    const std::vector<BoundaryEdge> selected =
        close_coincident_gaps(arr, select_boundary(arr, s_pieces, c_pieces, op));
    if (detail::budget_exceeded()) {
        return budget_fail();
    }
    bool all_closed = true;
    auto loops = trace_loops(arr, selected, all_closed);
    if (detail::budget_exceeded()) {
        return budget_fail();
    }
    if (!all_closed) {
        PolyBoolResult topo_error;
        topo_error.error = KernelError::BooleanTopologyError;
        return topo_error;
    }
    PolyBoolResult result = loops_to_result(std::move(loops));
    if (detail::budget_exceeded()) {
        return budget_fail();
    }
    return result;
}

bool build_curve_halves(const CurveGraph& g, std::vector<Half>& halves,
                        std::vector<double>& half_bulge) {
    halves.clear();
    half_bulge.clear();
    halves.reserve(g.edges.size() * 2);
    half_bulge.reserve(g.edges.size() * 2);
    for (std::size_t e = 0; e < g.edges.size(); ++e) {
        if (g.edges[e].first >= g.nodes.size() || g.edges[e].second >= g.nodes.size()) {
            return false;
        }
        const double bulge = e < g.bulges.size() ? g.bulges[e] : 0.0;
        const std::size_t i = halves.size();
        halves.push_back(Half{g.edges[e].first, g.edges[e].second, i + 1, 0, false});
        halves.push_back(Half{g.edges[e].second, g.edges[e].first, i, 0, false});
        half_bulge.push_back(bulge);
        half_bulge.push_back(-bulge);
    }
    return true;
}

double curve_exit_heading(const Point2D& from, const Point2D& to, double bulge) noexcept {
    return Geometry::normalize_angle(curve_edge_heading(from, to, bulge));
}

bool curve_headings_equal(double ha, double hb) noexcept {
    const double d = std::abs(ha - hb);
    return d <= policy::ANGLE_EPS || d >= TWO_PI - policy::ANGLE_EPS;
}

bool curve_exit_less(double ha, double ka, double hb, double kb) noexcept {
    if (curve_headings_equal(ha, hb)) {
        return ka < kb;
    }
    return ha < hb;
}

bool curve_face_sample(const CurveGraph& g, const std::vector<Half>& halves,
                       const std::vector<double>& half_bulge, const std::vector<std::size_t>& cycle,
                       Point2D& sample) noexcept {
    BulgeRing ring;
    for (const std::size_t h : cycle) {
        ring.vertices.push_back(g.nodes[halves[h].from]);
        ring.bulges.push_back(h < half_bulge.size() ? half_bulge[h] : 0.0);
    }
    const std::size_t n = ring.vertices.size();
    if (n < 2) {
        return false;
    }
    for (std::size_t i = 0; i < n; ++i) {
        const Point2D& a = ring.vertices[i];
        const Point2D& b = ring.vertices[(i + 1) % n];
        const double bulge = i < ring.bulges.size() ? ring.bulges[i] : 0.0;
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
            if (!detail::charge_work()) {
                return false;
            }
            const Point2D cand = mid + left * step;
            if (winding_on_curve_ray(cand, ring) != 0) {
                sample = cand;
                return true;
            }
            const Point2D other = mid - left * step;
            if (winding_on_curve_ray(other, ring) != 0) {
                sample = other;
                return true;
            }
            step *= 0.5;
        }
    }
    return false;
}

bool classify_curve_faces(const CurveGraph& g, const std::vector<Half>& halves,
                          const std::vector<double>& half_bulge, FaceSampleMaterial material,
                          void* ctx, std::vector<char>& keep) {
    if (material == nullptr) {
        return false;
    }
    std::vector<std::vector<std::size_t>> outgoing(g.nodes.size());
    for (std::size_t i = 0; i < halves.size(); ++i) {
        if (halves[i].from >= outgoing.size()) {
            return false;
        }
        outgoing[halves[i].from].push_back(i);
    }
    for (std::size_t n = 0; n < outgoing.size(); ++n) {
        auto& out = outgoing[n];
        std::sort(out.begin(), out.end(), [&](std::size_t a, std::size_t b) {
            const double ba = a < half_bulge.size() ? half_bulge[a] : 0.0;
            const double bb = b < half_bulge.size() ? half_bulge[b] : 0.0;
            const double ha = curve_exit_heading(g.nodes[n], g.nodes[halves[a].to], ba);
            const double hb = curve_exit_heading(g.nodes[n], g.nodes[halves[b].to], bb);
            const double ka = curve_edge_curvature(g.nodes[n], g.nodes[halves[a].to], ba);
            const double kb = curve_edge_curvature(g.nodes[n], g.nodes[halves[b].to], bb);
            if (curve_exit_less(ha, ka, hb, kb)) {
                return true;
            }
            if (curve_exit_less(hb, kb, ha, ka)) {
                return false;
            }
            return a < b;
        });
    }
    std::vector<std::size_t> next(halves.size(), halves.size());
    for (std::size_t i = 0; i < halves.size(); ++i) {
        const auto& out = outgoing[halves[i].to];
        if (out.empty()) {
            return false;
        }
        const std::size_t twin = halves[i].twin;
        std::size_t twin_at = out.size();
        for (std::size_t t = 0; t < out.size(); ++t) {
            if (out[t] == twin) {
                twin_at = t;
                break;
            }
        }
        if (twin_at == out.size()) {
            return false;
        }
        next[i] = out[(twin_at + out.size() - 1) % out.size()];
    }
    std::vector<char> seen(halves.size(), 0);
    std::vector<char> face_material(halves.size(), 0);
    std::vector<std::size_t> face_of(halves.size(), halves.size());
    keep.assign(halves.size(), 0);
    for (std::size_t i = 0; i < halves.size(); ++i) {
        if (seen[i] != 0) {
            continue;
        }
        std::vector<std::size_t> cycle;
        std::size_t h = i;
        bool closed = false;
        for (std::size_t step = 0; step <= halves.size(); ++step) {
            if (!detail::charge_work()) {
                return false;
            }
            if (seen[h] != 0) {
                return false;
            }
            seen[h] = 1;
            cycle.push_back(h);
            h = next[h];
            if (h == i) {
                closed = true;
                break;
            }
        }
        if (!closed) {
            return false;
        }
        if (cycle.size() < 2) {
            continue;
        }
        for (const std::size_t e : cycle) {
            face_of[e] = i;
        }
        BulgeRing ring;
        for (const std::size_t e : cycle) {
            ring.vertices.push_back(g.nodes[halves[e].from]);
            ring.bulges.push_back(e < half_bulge.size() ? half_bulge[e] : 0.0);
        }
        const double area = Geometry::bulge_ring_signed_area(ring.vertices, ring.bulges);
        bool kept_material = false;
        if (area > 0.0) {
            Point2D sample{};
            if (!curve_face_sample(g, halves, half_bulge, cycle, sample)) {
                return false;
            }
            kept_material = material(ctx, sample);
            if (detail::budget_exceeded()) {
                return false;
            }
        }
        if (kept_material) {
            face_material[i] = 1;
        }
    }
    for (std::size_t i = 0; i < halves.size(); ++i) {
        const std::size_t left = face_of[i];
        const std::size_t right =
            halves[i].twin < face_of.size() ? face_of[halves[i].twin] : halves.size();
        const bool left_mat = left < face_material.size() && face_material[left] != 0;
        const bool right_mat = right < face_material.size() && face_material[right] != 0;
        if (left_mat && !right_mat) {
            keep[i] = 1;
        }
    }
    return true;
}

bool trace_curve_loops(const CurveGraph& g, const std::vector<Half>& halves,
                       const std::vector<double>& half_bulge, const std::vector<char>& keep,
                       std::vector<BulgeRing>& loops, KernelError& error) {
    loops.clear();
    std::vector<std::vector<std::size_t>> boundary(g.nodes.size());
    for (std::size_t i = 0; i < halves.size(); ++i) {
        if (keep[i] != 0) {
            boundary[halves[i].from].push_back(i);
        }
    }
    for (std::size_t n = 0; n < boundary.size(); ++n) {
        auto& out = boundary[n];
        std::sort(out.begin(), out.end(), [&](std::size_t a, std::size_t b) {
            const double ba = a < half_bulge.size() ? half_bulge[a] : 0.0;
            const double bb = b < half_bulge.size() ? half_bulge[b] : 0.0;
            const double ha = curve_exit_heading(g.nodes[n], g.nodes[halves[a].to], ba);
            const double hb = curve_exit_heading(g.nodes[n], g.nodes[halves[b].to], bb);
            const double ka = curve_edge_curvature(g.nodes[n], g.nodes[halves[a].to], ba);
            const double kb = curve_edge_curvature(g.nodes[n], g.nodes[halves[b].to], bb);
            if (curve_exit_less(ha, ka, hb, kb)) {
                return true;
            }
            if (curve_exit_less(hb, kb, ha, ka)) {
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
            return false;
        }
        const double back_b = i < half_bulge.size() ? -half_bulge[i] : 0.0;
        const double back = curve_exit_heading(g.nodes[halves[i].to], g.nodes[halves[i].from], back_b);
        const double back_k =
            curve_edge_curvature(g.nodes[halves[i].to], g.nodes[halves[i].from], back_b);
        std::size_t best = out.size() - 1;
        for (std::size_t t = 0; t < out.size(); ++t) {
            const double bt = out[t] < half_bulge.size() ? half_bulge[out[t]] : 0.0;
            const double hdg = curve_exit_heading(g.nodes[halves[i].to], g.nodes[halves[out[t]].to], bt);
            const double curv =
                curve_edge_curvature(g.nodes[halves[i].to], g.nodes[halves[out[t]].to], bt);
            if (curve_exit_less(back, back_k, hdg, curv)) {
                best = (t + out.size() - 1) % out.size();
                break;
            }
        }
        next[i] = out[best];
    }
    std::vector<char> used(halves.size(), 0);
    for (std::size_t i = 0; i < halves.size(); ++i) {
        if (keep[i] == 0 || used[i] != 0) {
            continue;
        }
        std::vector<std::size_t> cycle;
        std::vector<std::size_t> keys;
        std::size_t h = i;
        bool closed = false;
        for (std::size_t step = 0; step <= halves.size(); ++step) {
            if (!detail::charge_work()) {
                error = KernelError::WorkBudgetExceeded;
                return false;
            }
            used[h] = 1;
            cycle.push_back(h);
            keys.push_back(halves[h].from);
            h = next[h];
            if (h == i) {
                closed = true;
                break;
            }
        }
        if (!closed || cycle.size() < 2) {
            error = KernelError::BooleanTopologyError;
            return false;
        }
        std::vector<std::vector<std::size_t>> simple;
        split_by_keys(std::move(cycle), keys, simple, 2);
        for (const std::vector<std::size_t>& part : simple) {
            if (part.size() < 2) {
                continue;
            }
            BulgeRing loop;
            for (const std::size_t e : part) {
                loop.vertices.push_back(g.nodes[halves[e].from]);
                loop.bulges.push_back(e < half_bulge.size() ? half_bulge[e] : 0.0);
            }
            loops.push_back(std::move(loop));
        }
    }
    return true;
}

namespace {

struct CurveBoolCtx {
    const BulgeRing* subject = nullptr;
    const BulgeRing* clip = nullptr;
    PolygonBoolOp op = PolygonBoolOp::Union;
};

bool curve_material(void* ctx, const Point2D& sample) {
    const auto* c = static_cast<const CurveBoolCtx*>(ctx);
    const bool a = winding_on_curve_ray(sample, *c->subject) != 0;
    const bool b = winding_on_curve_ray(sample, *c->clip) != 0;
    switch (c->op) {
    case PolygonBoolOp::Union: return a || b;
    case PolygonBoolOp::Intersection: return a && b;
    case PolygonBoolOp::Difference: return a && !b;
    case PolygonBoolOp::Xor: return a != b;
    }
    return false;
}

}  // namespace

CurveBoolResult curve_boolean_arranged(const BulgeRing& subject, const BulgeRing& clip,
                                       PolygonBoolOp op) {
    detail::WorkBudget local;
    const bool nested = detail::current_budget() != nullptr;
    detail::BudgetScope scope(nested ? *detail::current_budget() : local);

    CurveBoolResult result;
    Policy policy;
    policy.kind = Kind::Boolean;
    policy.subject_first = op == PolygonBoolOp::Difference;
    const CurveGraph g = build_curves({subject, clip}, policy);
    if (g.error != KernelError::None) {
        result.error = g.error;
        return result;
    }
    std::vector<Half> halves;
    std::vector<double> half_bulge;
    if (!build_curve_halves(g, halves, half_bulge)) {
        result.error = KernelError::BooleanTopologyError;
        return result;
    }
    CurveBoolCtx ctx{&subject, &clip, op};
    std::vector<char> keep;
    if (!classify_curve_faces(g, halves, half_bulge, curve_material, &ctx, keep)) {
        result.error = detail::budget_exceeded() ? KernelError::WorkBudgetExceeded
                                                 : KernelError::BooleanTopologyError;
        return result;
    }
    if (!trace_curve_loops(g, halves, half_bulge, keep, result.loops, result.error)) {
        if (result.error == KernelError::None) {
            result.error = KernelError::BooleanTopologyError;
        }
        result.loops.clear();
    }
    return result;
}

}  // namespace arrangement
}  // namespace nscad::kernel
