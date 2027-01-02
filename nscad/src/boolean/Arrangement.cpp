// Arrangement.cpp - one N-ring planar arrangement engine.
// Clustering, snap, crossings, winding, tracing, thin-part cuts, and
// loop nesting live here. Material selection stays in the public shells.
#include "internal/arrangement.hpp"
#include "nscad/math.hpp"
#include "nscad/precision.hpp"
#include "internal/exact_crossing.hpp"
#include "internal/loop_width.hpp"
#include "internal/polygon_boolean_internal.hpp"
#include "internal/work_budget.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <map>
#include <numeric>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace nscad::kernel {
namespace arrangement {

bool proper_crossing(const Point2D& a1, const Point2D& a2, const Point2D& b1, const Point2D& b2,
                     Point2D& hit) noexcept;

void split_repeated_nodes(std::vector<std::size_t> cycle,
                          std::vector<std::vector<std::size_t>>& out);

void cut_thin_parts(std::vector<Point2D>& loop);

namespace {

using internal::closest_on_segment;
using internal::coincident;

bool edges_cross(const Point2D& a1, const Point2D& a2, const Point2D& b1,
                 const Point2D& b2) noexcept {
    if (coincident(a1, b1, b2) || coincident(a2, b1, b2) || coincident(b1, a1, a2) ||
        coincident(b2, a1, a2)) {
        return false;
    }
    const Point2D da = a2 - a1;
    const Point2D db = b2 - b1;
    const double o1 = da.cross(b1 - a1);
    const double o2 = da.cross(b2 - a1);
    const double o3 = db.cross(a1 - b1);
    const double o4 = db.cross(a2 - b1);
    const bool a_splits = (o1 > 0.0 && o2 < 0.0) || (o1 < 0.0 && o2 > 0.0);
    const bool b_splits = (o3 > 0.0 && o4 < 0.0) || (o3 < 0.0 && o4 > 0.0);
    if (!a_splits || !b_splits) {
        return false;
    }
    const double den = da.cross(db);
    const Point2D meet = a1 + da * ((b1 - a1).cross(db) / den);
    return std::isfinite(meet.x) && std::isfinite(meet.y) && coincident(meet, a1, a2) &&
           coincident(meet, b1, b2);
}

std::vector<std::size_t> order_by_x(const std::vector<Point2D>& pts) {
    std::vector<std::size_t> order(pts.size());
    std::iota(order.begin(), order.end(), std::size_t{0});
    std::sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {
        if (pts[a].x < pts[b].x) return true;
        if (pts[b].x < pts[a].x) return false;
        if (pts[a].y < pts[b].y) return true;
        if (pts[b].y < pts[a].y) return false;
        return a < b;
    });
    return order;
}

bool lex_less(const Point2D& a, const Point2D& b) noexcept {
    if (a.x < b.x) return true;
    if (b.x < a.x) return false;
    return a.y < b.y;
}

[[nodiscard]] bool finite_pt(const Point2D& p) noexcept {
    return std::isfinite(p.x) && std::isfinite(p.y);
}

[[nodiscard]] bool point_outside_segment_box(const Point2D& p, const Point2D& a,
                                             const Point2D& b) noexcept {
    const double eps = policy::GEOMETRIC_EPS;
    return p.x < std::min(a.x, b.x) - eps || p.x > std::max(a.x, b.x) + eps ||
           p.y < std::min(a.y, b.y) - eps || p.y > std::max(a.y, b.y) + eps;
}

std::vector<std::size_t> cluster_points(const std::vector<Point2D>& pts,
                                        const std::vector<char>& first) {
    const std::size_t n = pts.size();
    const auto marked = [&](std::size_t i) { return !first.empty() && first[i] != 0; };
    std::vector<std::size_t> order(n);
    std::iota(order.begin(), order.end(), std::size_t{0});
    std::sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {
        if (marked(a) != marked(b)) return marked(a);
        if (lex_less(pts[b], pts[a])) return true;
        if (lex_less(pts[a], pts[b])) return false;
        return a < b;
    });
    std::vector<std::size_t> rep(n, n);
    std::multimap<double, std::size_t> reps_by_x;
    for (const std::size_t i : order) {
        if (!detail::charge_work()) {
            return {};
        }
        const Point2D& p = pts[i];
        std::size_t best = n;
        double best_sq = 0.0;
        for (auto it = reps_by_x.lower_bound(p.x - policy::GEOMETRIC_EPS);
             it != reps_by_x.end() && !(it->first > p.x + policy::GEOMETRIC_EPS); ++it) {
            const std::size_t r = it->second;
            if (!coincident(p, pts[r], pts[r])) {
                continue;
            }
            const double d_sq = (p - pts[r]).length_sq();
            if (best == n || d_sq < best_sq || (!(best_sq < d_sq) && lex_less(pts[best], pts[r]))) {
                best = r;
                best_sq = d_sq;
            }
        }
        if (best == n) {
            rep[i] = i;
            reps_by_x.emplace(p.x, i);
        } else {
            rep[i] = best;
        }
    }
    return rep;
}

struct Arrangement {
    std::vector<Point2D> nodes;
    std::vector<std::size_t> edge_from;
    std::vector<std::size_t> edge_to;
    std::size_t subject_edges = 0;
    std::vector<Point2D> input_from;
    std::vector<Point2D> input_to;
    std::vector<std::vector<std::size_t>> members;
    std::vector<char> node_snapped;
    std::vector<Point2D> input_vertex;
    std::vector<std::size_t> node_of_vertex;
    std::vector<std::size_t> ring_first_edge;
    std::vector<std::size_t> ring_edge_count;
};

struct RingEdges {
    std::vector<std::size_t> from;
    std::vector<std::size_t> to;
};

RingEdges ring_edges(const std::vector<std::size_t>& node_of, std::size_t first, std::size_t count) {
    RingEdges out;
    for (std::size_t i = 0; i < count; ++i) {
        out.from.push_back(node_of[first + i]);
        out.to.push_back(node_of[first + (i + 1) % count]);
    }
    return out;
}

Point2D snapped_position(const Point2D& p, const std::vector<Point2D>& coords,
                         const RingEdges& other) {
    double best_sq = 0.0;
    bool found = false;
    Point2D best = p;
    for (std::size_t i = 0; i < other.from.size(); ++i) {
        if (other.from[i] == other.to[i]) {
            continue;
        }
        if (!detail::charge_work()) {
            return p;
        }
        Point2D a = coords[other.from[i]];
        Point2D b = coords[other.to[i]];
        if (lex_less(b, a)) {
            std::swap(a, b);
        }
        if (!coincident(p, a, b)) {
            continue;
        }
        const Point2D foot = closest_on_segment(p, a, b);
        const double d_sq = (p - foot).length_sq();
        if (!found || d_sq < best_sq || (!(best_sq < d_sq) && lex_less(best, foot))) {
            found = true;
            best_sq = d_sq;
            best = foot;
        }
    }
    return best;
}

bool edge_alive(const Arrangement& arr, std::size_t e) noexcept {
    return arr.edge_from[e] != arr.edge_to[e];
}

bool has_member(const std::vector<std::size_t>& list, std::size_t node) noexcept {
    return std::find(list.begin(), list.end(), node) != list.end();
}

void add_coincident_members(Arrangement& arr, std::size_t first) {
    const std::size_t count = arr.nodes.size() - first;
    std::vector<Point2D> pts(arr.nodes.begin() + static_cast<std::ptrdiff_t>(first),
                             arr.nodes.end());
    const std::vector<std::size_t> order = order_by_x(pts);
    std::vector<double> xs(count);
    for (std::size_t k = 0; k < count; ++k) {
        xs[k] = pts[order[k]].x;
    }
    for (std::size_t e = 0; e < arr.edge_from.size(); ++e) {
        if (!edge_alive(arr, e)) {
            continue;
        }
        const Point2D& a = arr.nodes[arr.edge_from[e]];
        const Point2D& b = arr.nodes[arr.edge_to[e]];
        const double lo = std::min(a.x, b.x) - policy::GEOMETRIC_EPS;
        const double hi = std::max(a.x, b.x) + policy::GEOMETRIC_EPS;
        const double ylo = std::min(a.y, b.y) - policy::GEOMETRIC_EPS;
        const double yhi = std::max(a.y, b.y) + policy::GEOMETRIC_EPS;
        auto it = std::lower_bound(xs.begin(), xs.end(), lo);
        for (; it != xs.end() && !(*it > hi); ++it) {
            if (!detail::charge_work()) {
                return;
            }
            const std::size_t k = order[static_cast<std::size_t>(it - xs.begin())];
            const std::size_t node = first + k;
            const Point2D& p = arr.nodes[node];
            if (p.y < ylo || p.y > yhi) {
                continue;
            }
            if (node == arr.edge_from[e] || node == arr.edge_to[e]) {
                continue;
            }
            if (coincident(p, a, b) && !has_member(arr.members[e], node)) {
                arr.members[e].push_back(node);
            }
        }
    }
}

bool canonical_crossing(Point2D a1, Point2D a2, Point2D b1, Point2D b2, Point2D& hit) noexcept {
    if (lex_less(a2, a1)) std::swap(a1, a2);
    if (lex_less(b2, b1)) std::swap(b1, b2);
    if (lex_less(b1, a1) || (!lex_less(a1, b1) && lex_less(b2, a2))) {
        std::swap(a1, b1);
        std::swap(a2, b2);
    }
    return proper_crossing(a1, a2, b1, b2, hit);
}

std::size_t vertex_node_at(const Arrangement& arr, const Point2D& p,
                           const std::size_t (&piece_ends)[4],
                           const std::vector<std::size_t>& vertex_order,
                           const std::vector<double>& vertex_xs) {
    std::size_t best = arr.nodes.size();
    double best_sq = 0.0;
    const auto consider = [&](std::size_t node) {
        if (!coincident(p, arr.nodes[node], arr.nodes[node])) {
            return;
        }
        const double d_sq = (p - arr.nodes[node]).length_sq();
        if (best == arr.nodes.size() || d_sq < best_sq || (!(best_sq < d_sq) && node < best)) {
            best = node;
            best_sq = d_sq;
        }
    };
    for (const std::size_t node : piece_ends) {
        consider(node);
    }
    if (best != arr.nodes.size()) {
        return best;
    }
    auto it = std::lower_bound(vertex_xs.begin(), vertex_xs.end(), p.x - policy::GEOMETRIC_EPS);
    for (; it != vertex_xs.end() && !(*it > p.x + policy::GEOMETRIC_EPS); ++it) {
        consider(vertex_order[static_cast<std::size_t>(it - vertex_xs.begin())]);
    }
    return best;
}

void add_member(Arrangement& arr, std::size_t e, std::size_t node) {
    if (node != arr.edge_from[e] && node != arr.edge_to[e] && !has_member(arr.members[e], node)) {
        arr.members[e].push_back(node);
    }
}

std::vector<std::size_t> edge_chain(const Arrangement& arr, std::size_t e) {
    const Point2D a = arr.nodes[arr.edge_from[e]];
    const Point2D d = arr.nodes[arr.edge_to[e]] - a;
    std::vector<std::pair<double, std::size_t>> keyed;
    keyed.reserve(arr.members[e].size());
    for (const std::size_t node : arr.members[e]) {
        keyed.emplace_back((arr.nodes[node] - a).dot(d), node);
    }
    std::stable_sort(keyed.begin(), keyed.end(), [](const auto& p, const auto& q) {
        if (p.first < q.first) return true;
        if (q.first < p.first) return false;
        return p.second < q.second;
    });
    std::vector<std::size_t> chain;
    chain.reserve(keyed.size() + 2);
    chain.push_back(arr.edge_from[e]);
    for (const auto& item : keyed) {
        chain.push_back(item.second);
    }
    chain.push_back(arr.edge_to[e]);
    return chain;
}

bool boxes_apart(const Point2D& a1, const Point2D& a2, const Point2D& b1,
                 const Point2D& b2) noexcept {
    return std::max(a1.x, a2.x) < std::min(b1.x, b2.x) ||
           std::max(b1.x, b2.x) < std::min(a1.x, a2.x) ||
           std::max(a1.y, a2.y) < std::min(b1.y, b2.y) ||
           std::max(b1.y, b2.y) < std::min(a1.y, a2.y);
}

bool collect_offset_near_crossings(
    Arrangement& arr, std::vector<Point2D>& input_hits,
    std::vector<std::pair<Point2D, std::vector<Point2D>>>& near_crosses);
bool collect_offset_pair_hits(Arrangement& arr, std::vector<Point2D>& hits);
bool add_offset_crossings(Arrangement& arr,
                          const std::vector<Point2D>& hits,
                          const std::vector<Point2D>& input_hits,
                          const std::vector<std::pair<Point2D, std::vector<Point2D>>>& near_crosses);

bool add_crossings(Arrangement& arr, bool allow_rebuild, bool all_pairs,
                   std::vector<std::size_t>& unsnap_vertices,
                   std::vector<std::size_t>& prefer_vertices, const Policy& policy) {
    if (policy.kind == Kind::Offset) {
        unsnap_vertices.clear();
        prefer_vertices.clear();
        std::vector<Point2D> hits;
        std::vector<Point2D> input_hits;
        std::vector<std::pair<Point2D, std::vector<Point2D>>> near_crosses;
        if (policy.keep_near_crossings &&
            !collect_offset_near_crossings(arr, input_hits, near_crosses)) {
            return false;
        }
        if (!collect_offset_pair_hits(arr, hits)) {
            return false;
        }
        return add_offset_crossings(arr, hits, input_hits, near_crosses);
    }
    const std::size_t first_crossing = arr.nodes.size();
    const std::vector<std::size_t> vertex_order = order_by_x(arr.nodes);
    std::vector<double> vertex_xs(vertex_order.size());
    for (std::size_t k = 0; k < vertex_order.size(); ++k) {
        vertex_xs[k] = arr.nodes[vertex_order[k]].x;
    }
    const std::size_t n1 = arr.subject_edges;
    const std::size_t total = arr.edge_from.size();
    std::vector<std::vector<std::size_t>> chains(total);
    for (std::size_t e = 0; e < total; ++e) {
        if (edge_alive(arr, e)) {
            chains[e] = edge_chain(arr, e);
        }
    }
    std::vector<Point2D> hits;
    std::vector<std::pair<std::size_t, std::size_t>> hit_edges;
    std::vector<std::pair<std::size_t, std::size_t>> existing_links;
    unsnap_vertices.clear();
    prefer_vertices.clear();
    for (;;) {
        hits.clear();
        hit_edges.clear();
        existing_links.clear();
        std::vector<std::pair<std::size_t, std::size_t>> drop_members;
        const std::size_t i_end = all_pairs ? total : n1;
        for (std::size_t i = 0; i < i_end; ++i) {
            if (!edge_alive(arr, i)) {
                continue;
            }
            const Point2D ei_from = arr.nodes[arr.edge_from[i]];
            const Point2D di = arr.nodes[arr.edge_to[i]] - ei_from;
            const std::vector<std::size_t>& ci = chains[i];
            const std::size_t j_begin = all_pairs ? i + 1 : n1;
            for (std::size_t j = j_begin; j < total; ++j) {
                if (!edge_alive(arr, j)) {
                    continue;
                }
                if (boxes_apart(ei_from, arr.nodes[arr.edge_to[i]],
                                arr.nodes[arr.edge_from[j]], arr.nodes[arr.edge_to[j]])) {
                    continue;
                }
                const Point2D ej_from = arr.nodes[arr.edge_from[j]];
                const Point2D dj = arr.nodes[arr.edge_to[j]] - ej_from;
                const std::vector<std::size_t>& cj = chains[j];
                for (std::size_t pi = 0; pi + 1 < ci.size(); ++pi) {
                    const std::size_t u = ci[pi];
                    const std::size_t v = ci[pi + 1];
                    for (std::size_t pj = 0; pj + 1 < cj.size(); ++pj) {
                        const std::size_t w = cj[pj];
                        const std::size_t x = cj[pj + 1];
                        if (u == v || w == x || u == w || u == x || v == w || v == x) {
                            continue;
                        }
                        const Point2D a1 = arr.nodes[u];
                        const Point2D a2 = arr.nodes[v];
                        const Point2D b1 = arr.nodes[w];
                        const Point2D b2 = arr.nodes[x];
                        if (boxes_apart(a1, a2, b1, b2)) {
                            continue;
                        }
                        if (!detail::charge_work()) {
                            return false;
                        }
                        Point2D hit{};
                        if (!canonical_crossing(a1, a2, b1, b2, hit)) {
                            continue;
                        }
                        Point2D input_hit{};
                        const bool input_crosses = canonical_crossing(
                            arr.input_from[i], arr.input_to[i],
                            arr.input_from[j], arr.input_to[j], input_hit);
                        if (input_crosses) {
                            const double ih_i = (input_hit - ei_from).dot(di);
                            const double u_i = (a1 - ei_from).dot(di);
                            const double v_i = (a2 - ei_from).dot(di);
                            const double ih_j = (input_hit - ej_from).dot(dj);
                            const double w_j = (b1 - ej_from).dot(dj);
                            const double x_j = (b2 - ej_from).dot(dj);
                            bool off = false;
                            if (ih_i <= u_i && u != arr.edge_from[i] &&
                                !coincident(input_hit, a1, a1)) {
                                drop_members.emplace_back(i, u);
                                off = true;
                            } else if (ih_i >= v_i && v != arr.edge_to[i] &&
                                       !coincident(input_hit, a2, a2)) {
                                drop_members.emplace_back(i, v);
                                off = true;
                            }
                            if (ih_j <= w_j && w != arr.edge_from[j] &&
                                !coincident(input_hit, b1, b1)) {
                                drop_members.emplace_back(j, w);
                                off = true;
                            } else if (ih_j >= x_j && x != arr.edge_to[j] &&
                                       !coincident(input_hit, b2, b2)) {
                                drop_members.emplace_back(j, x);
                                off = true;
                            }
                            if (off) {
                                continue;
                            }
                            hit = input_hit;
                        }
                        const std::size_t ends[4] = {u, v, w, x};
                        const std::size_t node =
                            vertex_node_at(arr, hit, ends, vertex_order, vertex_xs);
                        if (node == arr.nodes.size()) {
                            if (allow_rebuild && !input_crosses) {
                                bool any_marked = false;
                                for (const std::size_t n : ends) {
                                    if (n < arr.node_snapped.size() && arr.node_snapped[n] != 0) {
                                        for (std::size_t k = 0; k < arr.node_of_vertex.size(); ++k) {
                                            if (arr.node_of_vertex[k] == n) {
                                                unsnap_vertices.push_back(k);
                                            }
                                        }
                                        any_marked = true;
                                    }
                                }
                                if (!any_marked) {
                                    const auto ring_vertex = [&](std::size_t edge, bool at_end) {
                                        std::size_t base = 0;
                                        for (std::size_t r = 0; r < arr.ring_first_edge.size(); ++r) {
                                            const std::size_t first = arr.ring_first_edge[r];
                                            const std::size_t count = arr.ring_edge_count[r];
                                            if (edge >= first && edge < first + count) {
                                                const std::size_t local = edge - first;
                                                return base + (at_end ? (local + 1) % count : local);
                                            }
                                            base += count;
                                        }
                                        return edge;
                                    };
                                    const std::size_t ep[4] = {
                                        ring_vertex(i, false), ring_vertex(i, true),
                                        ring_vertex(j, false), ring_vertex(j, true)};
                                    for (const std::size_t k : ep) {
                                        if (k < arr.node_of_vertex.size() &&
                                            !arr.nodes[arr.node_of_vertex[k]].exact_equal(
                                                arr.input_vertex[k])) {
                                            prefer_vertices.push_back(k);
                                            any_marked = true;
                                        }
                                    }
                                }
                                if (any_marked) {
                                    continue;
                                }
                            }
                            hits.push_back(hit);
                            hit_edges.emplace_back(i, j);
                            continue;
                        }
                        existing_links.emplace_back(i, node);
                        existing_links.emplace_back(j, node);
                    }
                }
            }
        }
        if (!unsnap_vertices.empty() || !prefer_vertices.empty()) {
            return false;
        }
        if (drop_members.empty()) {
            break;
        }
        bool changed = false;
        for (const auto& dm : drop_members) {
            auto& mem = arr.members[dm.first];
            const auto it = std::find(mem.begin(), mem.end(), dm.second);
            if (it != mem.end()) {
                mem.erase(it);
                changed = true;
            }
        }
        if (!changed) {
            break;
        }
        for (std::size_t e = 0; e < total; ++e) {
            if (edge_alive(arr, e)) {
                chains[e] = edge_chain(arr, e);
            }
        }
    }
    for (const auto& link : existing_links) {
        add_member(arr, link.first, link.second);
    }
    const std::vector<std::size_t> rep = cluster_points(hits, {});
    if (rep.empty() && !hits.empty()) {
        return false;
    }
    std::vector<std::size_t> reps;
    for (std::size_t h = 0; h < hits.size(); ++h) {
        if (rep[h] == h) {
            reps.push_back(h);
        }
    }
    std::sort(reps.begin(), reps.end(),
              [&](std::size_t a, std::size_t b) { return lex_less(hits[a], hits[b]); });
    std::vector<std::size_t> node_of_rep(hits.size(), 0);
    for (const std::size_t r : reps) {
        node_of_rep[r] = arr.nodes.size();
        if (!detail::charge_work()) {
            return false;
        }
        arr.nodes.push_back(hits[r]);
    }
    for (std::size_t h = 0; h < hits.size(); ++h) {
        const std::size_t node = node_of_rep[rep[h]];
        add_member(arr, hit_edges[h].first, node);
        add_member(arr, hit_edges[h].second, node);
    }
    add_coincident_members(arr, first_crossing);
    return true;
}

void node_order_x(const Arrangement& arr, std::vector<std::size_t>& order,
                  std::vector<double>& xs) {
    order = order_by_x(arr.nodes);
    xs.resize(order.size());
    for (std::size_t k = 0; k < order.size(); ++k) {
        xs[k] = arr.nodes[order[k]].x;
    }
}

bool collect_offset_near_crossings(Arrangement& arr, std::vector<Point2D>& input_hits,
                                   std::vector<std::pair<Point2D, std::vector<Point2D>>>& near_crosses) {
    std::vector<std::size_t> vertex_order;
    std::vector<double> vertex_xs;
    node_order_x(arr, vertex_order, vertex_xs);
    for (std::size_t r = 0; r < arr.ring_first_edge.size(); ++r) {
        const std::size_t first_r = arr.ring_first_edge[r];
        const std::size_t count_r = arr.ring_edge_count[r];
        for (std::size_t i = 0; i < count_r; ++i) {
            const Point2D& a1 = arr.input_from[first_r + i];
            const Point2D& a2 = arr.input_to[first_r + i];
            for (std::size_t s = r + 1; s < arr.ring_first_edge.size(); ++s) {
                const std::size_t first_s = arr.ring_first_edge[s];
                const std::size_t count_s = arr.ring_edge_count[s];
                for (std::size_t j = 0; j < count_s; ++j) {
                    if (!detail::charge_work()) {
                        return false;
                    }
                    const Point2D& b1 = arr.input_from[first_s + j];
                    const Point2D& b2 = arr.input_to[first_s + j];
                    if (boxes_apart(a1, a2, b1, b2)) {
                        continue;
                    }
                    Point2D hit{};
                    if (!proper_crossing(a1, a2, b1, b2, hit)) {
                        continue;
                    }
                    bool exact = false;
                    bool foreign = false;
                    auto it = std::lower_bound(vertex_xs.begin(), vertex_xs.end(),
                                               hit.x - policy::GEOMETRIC_EPS);
                    for (; it != vertex_xs.end() && !(*it > hit.x + policy::GEOMETRIC_EPS); ++it) {
                        if (!detail::charge_work()) {
                            return false;
                        }
                        const Point2D& node =
                            arr.nodes[vertex_order[static_cast<std::size_t>(it - vertex_xs.begin())]];
                        if (node.exact_equal(hit)) {
                            exact = true;
                            break;
                        }
                        if (!coincident(hit, node, node)) {
                            continue;
                        }
                        const bool on_edge =
                            node.exact_equal(a1) || node.exact_equal(a2) ||
                            node.exact_equal(b1) || node.exact_equal(b2) ||
                            coincident(node, a1, a1) || coincident(node, a2, a2) ||
                            coincident(node, b1, b1) || coincident(node, b2, b2);
                        if (!on_edge) {
                            foreign = true;
                            break;
                        }
                    }
                    const bool end_a = coincident(hit, a1, a1) || coincident(hit, a2, a2);
                    const bool end_b = coincident(hit, b1, b1) || coincident(hit, b2, b2);
                    if (!exact && !foreign && end_a && end_b) {
                        input_hits.push_back(hit);
                        near_crosses.push_back({hit, {a1, a2, b1, b2}});
                    }
                }
            }
        }
    }
    return true;
}

bool add_offset_hits(Arrangement& arr, const std::vector<Point2D>& src_hits, bool exact_only) {
    if (src_hits.empty()) {
        return true;
    }
    const std::vector<std::size_t> hrep = cluster_points(src_hits, {});
    if (hrep.size() != src_hits.size()) {
        return false;
    }
    std::vector<std::size_t> hreps;
    for (std::size_t h = 0; h < src_hits.size(); ++h) {
        if (hrep[h] == h) {
            hreps.push_back(h);
        }
    }
    std::sort(hreps.begin(), hreps.end(),
              [&](std::size_t a, std::size_t b) { return lex_less(src_hits[a], src_hits[b]); });
    // hreps are cluster_points representatives, so they stay pairwise
    // farther than GEOMETRIC_EPS. Search only the nodes present on entry.
    std::multimap<double, std::size_t> nodes_by_x;
    for (std::size_t i = 0; i < arr.nodes.size(); ++i) {
        nodes_by_x.emplace(arr.nodes[i].x, i);
    }
    for (const std::size_t h : hreps) {
        bool have = false;
        const Point2D& p = src_hits[h];
        auto it = nodes_by_x.lower_bound(p.x - policy::GEOMETRIC_EPS);
        if (exact_only) {
            for (; it != nodes_by_x.end() && !(it->first > p.x + policy::GEOMETRIC_EPS); ++it) {
                if (!detail::charge_work()) {
                    return false;
                }
                if (arr.nodes[it->second].exact_equal(p)) {
                    have = true;
                    break;
                }
            }
        } else {
            std::size_t best = arr.nodes.size();
            double best_sq = 0.0;
            for (; it != nodes_by_x.end() && !(it->first > p.x + policy::GEOMETRIC_EPS); ++it) {
                if (!detail::charge_work()) {
                    return false;
                }
                const std::size_t node = it->second;
                if (!coincident(p, arr.nodes[node], arr.nodes[node])) {
                    continue;
                }
                const double d_sq = (p - arr.nodes[node]).length_sq();
                if (best == arr.nodes.size() || d_sq < best_sq ||
                    (!(best_sq < d_sq) && node < best)) {
                    best = node;
                    best_sq = d_sq;
                }
            }
            have = best != arr.nodes.size();
        }
        if (have) {
            continue;
        }
        if (!detail::charge_work()) {
            return false;
        }
        arr.nodes.push_back(p);
    }
    return true;
}

bool collect_offset_pair_hits(Arrangement& arr, std::vector<Point2D>& hits) {
    std::vector<std::size_t> vertex_order;
    std::vector<double> vertex_xs;
    node_order_x(arr, vertex_order, vertex_xs);
    for (std::size_t i = 0; i < arr.edge_from.size(); ++i) {
        for (std::size_t j = i + 1; j < arr.edge_from.size(); ++j) {
            if (!detail::charge_work()) {
                return false;
            }
            if (arr.edge_from[i] == arr.edge_from[j] || arr.edge_from[i] == arr.edge_to[j] ||
                arr.edge_to[i] == arr.edge_from[j] || arr.edge_to[i] == arr.edge_to[j]) {
                continue;
            }
            Point2D hit{};
            if (boxes_apart(arr.nodes[arr.edge_from[i]], arr.nodes[arr.edge_to[i]],
                            arr.nodes[arr.edge_from[j]], arr.nodes[arr.edge_to[j]])) {
                continue;
            }
            if (proper_crossing(arr.nodes[arr.edge_from[i]], arr.nodes[arr.edge_to[i]],
                                arr.nodes[arr.edge_from[j]], arr.nodes[arr.edge_to[j]], hit)) {
                const std::size_t ends[4] = {arr.edge_from[i], arr.edge_to[i], arr.edge_from[j],
                                             arr.edge_to[j]};
                if (vertex_node_at(arr, hit, ends, vertex_order, vertex_xs) == arr.nodes.size()) {
                    if (detail::budget_exceeded()) {
                        return false;
                    }
                    hits.push_back(hit);
                }
            }
        }
    }
    return true;
}

bool add_offset_crossings(Arrangement& arr,
                          const std::vector<Point2D>& hits,
                          const std::vector<Point2D>& input_hits,
                          const std::vector<std::pair<Point2D, std::vector<Point2D>>>& near_crosses) {
    if (!add_offset_hits(arr, input_hits, true) || !add_offset_hits(arr, hits, false)) {
        return false;
    }
    if (!near_crosses.empty()) {
        for (const auto& nc : near_crosses) {
            for (Point2D& node : arr.nodes) {
                if (node.exact_equal(nc.first) || !coincident(node, nc.first, nc.first)) {
                    continue;
                }
                bool endpoint = false;
                for (const Point2D& end : nc.second) {
                    if (node.exact_equal(end) || coincident(node, end, end)) {
                        endpoint = true;
                        break;
                    }
                }
                if (endpoint) {
                    node = nc.first;
                }
            }
        }
        std::vector<std::size_t> remap(arr.nodes.size(), 0);
        std::vector<Point2D> uniq;
        for (std::size_t n = 0; n < arr.nodes.size(); ++n) {
            std::size_t found = uniq.size();
            for (std::size_t u = 0; u < uniq.size(); ++u) {
                if (uniq[u].exact_equal(arr.nodes[n])) {
                    found = u;
                    break;
                }
            }
            if (found == uniq.size()) {
                uniq.push_back(arr.nodes[n]);
            }
            remap[n] = found;
        }
        arr.nodes.swap(uniq);
        for (std::size_t e = 0; e < arr.edge_from.size(); ++e) {
            arr.edge_from[e] = remap[arr.edge_from[e]];
            arr.edge_to[e] = remap[arr.edge_to[e]];
        }
        for (std::size_t& node : arr.node_of_vertex) {
            if (node < remap.size()) {
                node = remap[node];
            }
        }
    }
    arr.members.assign(arr.edge_from.size(), {});
    add_coincident_members(arr, 0);
    return !detail::budget_exceeded();
}

void order_members(Arrangement& arr) {
    for (std::size_t e = 0; e < arr.edge_from.size(); ++e) {
        if (!edge_alive(arr, e)) {
            arr.members[e].clear();
            continue;
        }
        arr.members[e] = edge_chain(arr, e);
    }
}

void build_vertex_nodes(const std::vector<std::vector<Point2D>>& rings, Arrangement& arr,
                        const Policy& policy, const std::vector<char>& no_snap_vertex,
                        const std::vector<char>& prefer_first) {
    std::vector<std::vector<Point2D>> work = rings;
    if (policy.skip_zero_edges) {
        work.clear();
        work.resize(rings.size());
        for (std::size_t r = 0; r < rings.size(); ++r) {
            if (rings[r].empty()) {
                arr.nodes.clear();
                return;
            }
            for (std::size_t i = 0; i < rings[r].size(); ++i) {
                const Point2D& p = rings[r][i];
                const Point2D& nxt = rings[r][(i + 1) % rings[r].size()];
                if (!finite_pt(p) || !finite_pt(nxt)) {
                    arr.nodes.clear();
                    return;
                }
                if (coincident(p, nxt, nxt)) {
                    continue;
                }
                work[r].push_back(p);
            }
            if (work[r].size() < 3) {
                arr.nodes.clear();
                return;
            }
        }
    }
    std::vector<Point2D> cand;
    std::vector<std::size_t> ring_of;
    std::vector<std::size_t> ring_first;
    std::vector<std::size_t> ring_count;
    for (std::size_t r = 0; r < work.size(); ++r) {
        ring_first.push_back(cand.size());
        for (const Point2D& p : work[r]) {
            cand.push_back(p);
            ring_of.push_back(r);
        }
        ring_count.push_back(work[r].size());
    }
    const std::size_t n = cand.size();
    std::vector<char> first = prefer_first;
    if (first.empty() && policy.subject_first && !work.empty()) {
        first.assign(n, 0);
        std::fill(first.begin(), first.begin() + static_cast<std::ptrdiff_t>(work[0].size()),
                  char{1});
    }
    std::vector<std::size_t> cluster_of(n, 0);
    std::vector<Point2D> q;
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
            arr.nodes.clear();
            return;
        }
        std::vector<std::size_t> p_node(p_cand.size(), p_cand.size());
        for (std::size_t i = 0; i < p_cand.size(); ++i) {
            const std::size_t r = p_rep[i];
            if (p_node[r] == p_cand.size()) {
                p_node[r] = q.size();
                q.push_back(p_cand[r]);
            }
            cluster_of[p_index[i]] = p_node[r];
        }
        for (std::size_t i = 0; i < n; ++i) {
            if (ring_of[i] == 0) {
                continue;
            }
            bool on_p = false;
            for (std::size_t j = 0; j < p_cand.size(); ++j) {
                if (cand[i].exact_equal(p_cand[j])) {
                    cluster_of[i] = cluster_of[p_index[j]];
                    on_p = true;
                    break;
                }
            }
            if (!on_p) {
                piece_index.push_back(i);
                piece_cand.push_back(cand[i]);
            }
        }
        const std::vector<std::size_t> piece_rep =
            piece_cand.empty() ? std::vector<std::size_t>{} : cluster_points(piece_cand, {});
        if (!piece_cand.empty() && piece_rep.size() != piece_cand.size()) {
            arr.nodes.clear();
            return;
        }
        std::vector<std::size_t> piece_node(piece_cand.size(), piece_cand.size());
        for (std::size_t i = 0; i < piece_cand.size(); ++i) {
            const std::size_t r = piece_rep[i];
            if (piece_node[r] == piece_cand.size()) {
                piece_node[r] = q.size();
                q.push_back(piece_cand[r]);
            }
            cluster_of[piece_index[i]] = piece_node[r];
        }
    } else {
        const std::vector<std::size_t> rep = cluster_points(cand, first);
        if (rep.empty() && n != 0) {
            arr.nodes.clear();
            return;
        }
        std::vector<std::size_t> id_of_rep(n, n);
        for (std::size_t i = 0; i < n; ++i) {
            const std::size_t r = rep[i];
            if (id_of_rep[r] == n) {
                id_of_rep[r] = q.size();
                q.push_back(cand[r]);
            }
            cluster_of[i] = id_of_rep[r];
        }
    }
    const std::size_t m = q.size();
    std::vector<char> no_snap(m, 0);
    if (!no_snap_vertex.empty()) {
        for (std::size_t i = 0; i < n; ++i) {
            if (no_snap_vertex[i] != 0) {
                no_snap[cluster_of[i]] = 1;
            }
        }
    }
    std::vector<std::vector<char>> in_ring(m, std::vector<char>(work.size(), 0));
    for (std::size_t i = 0; i < n; ++i) {
        in_ring[cluster_of[i]][ring_of[i]] = 1;
    }
    if (policy.axis_straighten) {
        for (std::size_t r = 1; r < work.size(); ++r) {
            for (std::size_t i = 0; i < ring_count[r]; ++i) {
                const std::size_t ia = ring_first[r] + i;
                const std::size_t ib = ring_first[r] + (i + 1) % ring_count[r];
                const std::size_t ka = cluster_of[ia];
                const std::size_t kb = cluster_of[ib];
                if (ka == kb) {
                    continue;
                }
                const Point2D& pa = cand[ia];
                const Point2D& pb = cand[ib];
                const auto same = [](double u, double v) {
                    return Point2D{u, 0.0}.exact_equal(Point2D{v, 0.0});
                };
                if (same(pa.x, pb.x) && !same(q[ka].x, q[kb].x) &&
                    std::abs(q[ka].x - q[kb].x) <= policy::GEOMETRIC_EPS) {
                    if (same(q[ka].x, pa.x) && !same(q[kb].x, pb.x)) {
                        q[ka].x = q[kb].x;
                    } else if (same(q[kb].x, pb.x) && !same(q[ka].x, pa.x)) {
                        q[kb].x = q[ka].x;
                    }
                } else if (same(pa.y, pb.y) && !same(q[ka].y, q[kb].y) &&
                           std::abs(q[ka].y - q[kb].y) <= policy::GEOMETRIC_EPS) {
                    if (same(q[ka].y, pa.y) && !same(q[kb].y, pb.y)) {
                        q[ka].y = q[kb].y;
                    } else if (same(q[kb].y, pb.y) && !same(q[ka].y, pa.y)) {
                        q[kb].y = q[ka].y;
                    }
                }
            }
        }
    }
    std::vector<RingEdges> edges_of(work.size());
    for (std::size_t r = 0; r < work.size(); ++r) {
        edges_of[r] = ring_edges(cluster_of, ring_first[r], ring_count[r]);
    }
    std::vector<Point2D> foot(q);
    std::vector<char> proposes(m, 0);
    const bool offset_snap =
        policy.no_snap_onto_first || policy.stay_parallel || policy.second_edge_snap;
    for (std::size_t k = 0; k < m; ++k) {
        if (no_snap[k] != 0) {
            continue;
        }
        Point2D best = q[k];
        if (offset_snap) {
            double best_sq = 0.0;
            bool found = false;
            for (std::size_t r = 0; r < work.size(); ++r) {
                if (in_ring[k][r] != 0) {
                    continue;
                }
                if (policy.no_snap_onto_first && r == 0 && in_ring[k][0] == 0) {
                    continue;
                }
                for (std::size_t i = 0; i < ring_count[r]; ++i) {
                    const std::size_t ia = cluster_of[ring_first[r] + i];
                    const std::size_t ib = cluster_of[ring_first[r] + (i + 1) % ring_count[r]];
                    if (ia == ib) {
                        continue;
                    }
                    Point2D a = q[ia];
                    Point2D b = q[ib];
                    if (lex_less(b, a)) {
                        std::swap(a, b);
                    }
                    if (point_outside_segment_box(q[k], a, b)) {
                        continue;
                    }
                    if (!detail::charge_work()) {
                        arr.nodes.clear();
                        return;
                    }
                    if (!coincident(q[k], a, b)) {
                        continue;
                    }
                    const Point2D hit = closest_on_segment(q[k], a, b);
                    const double d_sq = (q[k] - hit).length_sq();
                    if (!found || d_sq < best_sq || (!(best_sq < d_sq) && lex_less(best, hit))) {
                        found = true;
                        best_sq = d_sq;
                        best = hit;
                    }
                }
            }
            if (policy.second_edge_snap && found && best.exact_equal(q[k])) {
                bool second = false;
                double second_sq = 0.0;
                Point2D second_hit = q[k];
                for (std::size_t r = 0; r < work.size(); ++r) {
                    if (in_ring[k][r] != 0) {
                        continue;
                    }
                    if (policy.no_snap_onto_first && r == 0 && in_ring[k][0] == 0) {
                        continue;
                    }
                    for (std::size_t i = 0; i < ring_count[r]; ++i) {
                        const std::size_t ia = cluster_of[ring_first[r] + i];
                        const std::size_t ib = cluster_of[ring_first[r] + (i + 1) % ring_count[r]];
                        if (ia == ib) {
                            continue;
                        }
                        Point2D a = q[ia];
                        Point2D b = q[ib];
                        if (lex_less(b, a)) {
                            std::swap(a, b);
                        }
                        if (point_outside_segment_box(q[k], a, b)) {
                            continue;
                        }
                        if (!detail::charge_work()) {
                            arr.nodes.clear();
                            return;
                        }
                        if (!coincident(q[k], a, b)) {
                            continue;
                        }
                        const Point2D hit = closest_on_segment(q[k], a, b);
                        if (hit.exact_equal(q[k])) {
                            continue;
                        }
                        bool stays = true;
                        for (std::size_t s = 0; s < work.size() && stays; ++s) {
                            if (in_ring[k][s] != 0) {
                                continue;
                            }
                            for (std::size_t j = 0; j < ring_count[s]; ++j) {
                                const std::size_t ja = cluster_of[ring_first[s] + j];
                                const std::size_t jb =
                                    cluster_of[ring_first[s] + (j + 1) % ring_count[s]];
                                if (ja == jb) {
                                    continue;
                                }
                                Point2D c = q[ja];
                                Point2D d = q[jb];
                                if (lex_less(d, c)) {
                                    std::swap(c, d);
                                }
                                if (point_outside_segment_box(q[k], c, d) &&
                                    point_outside_segment_box(hit, c, d)) {
                                    continue;
                                }
                                if (!detail::charge_work()) {
                                    arr.nodes.clear();
                                    return;
                                }
                                if (closest_on_segment(q[k], c, d).exact_equal(q[k]) &&
                                    !coincident(hit, c, d)) {
                                    stays = false;
                                    break;
                                }
                            }
                        }
                        if (!stays) {
                            continue;
                        }
                        const double d_sq = (q[k] - hit).length_sq();
                        if (!second || d_sq < second_sq ||
                            (!(second_sq < d_sq) && lex_less(second_hit, hit))) {
                            second = true;
                            second_sq = d_sq;
                            second_hit = hit;
                        }
                    }
                }
                if (second) {
                    best = second_hit;
                }
            }
            if (!best.exact_equal(q[k]) && in_ring[k][0] == 0 &&
                (policy.no_snap_onto_first || policy.stay_parallel)) {
                bool onto_p = false;
                if (policy.no_snap_onto_first && !ring_count.empty()) {
                    for (std::size_t i = 0; i < ring_count[0]; ++i) {
                        const std::size_t ia = cluster_of[ring_first[0] + i];
                        const std::size_t ib = cluster_of[ring_first[0] + (i + 1) % ring_count[0]];
                        if (ia == ib) {
                            continue;
                        }
                        Point2D a = q[ia];
                        Point2D b = q[ib];
                        if (lex_less(b, a)) {
                            std::swap(a, b);
                        }
                        if (point_outside_segment_box(best, a, b)) {
                            continue;
                        }
                        if (!detail::charge_work()) {
                            arr.nodes.clear();
                            return;
                        }
                        if (closest_on_segment(best, a, b).exact_equal(best)) {
                            onto_p = true;
                            break;
                        }
                    }
                }
                if (onto_p) {
                    best = q[k];
                } else if (policy.stay_parallel) {
                    bool left_edge = false;
                    bool left_parallel = false;
                    for (std::size_t r = 1; r < work.size(); ++r) {
                        if (in_ring[k][r] == 0) {
                            continue;
                        }
                        for (std::size_t i = 0; i < ring_count[r]; ++i) {
                            const std::size_t ia = cluster_of[ring_first[r] + i];
                            const std::size_t ib =
                                cluster_of[ring_first[r] + (i + 1) % ring_count[r]];
                            if (ia == ib) {
                                continue;
                            }
                            Point2D a = q[ia];
                            Point2D b = q[ib];
                            if (lex_less(b, a)) {
                                std::swap(a, b);
                            }
                            if (point_outside_segment_box(q[k], a, b) &&
                                point_outside_segment_box(best, a, b)) {
                                continue;
                            }
                            if (!detail::charge_work()) {
                                arr.nodes.clear();
                                return;
                            }
                            if (closest_on_segment(q[k], a, b).exact_equal(q[k]) &&
                                !closest_on_segment(best, a, b).exact_equal(best)) {
                                left_edge = true;
                                const Point2D own = b - a;
                                bool parallel = false;
                                for (std::size_t s = 1; s < work.size() && !parallel; ++s) {
                                    if (in_ring[k][s] != 0) {
                                        continue;
                                    }
                                    for (std::size_t j = 0; j < ring_count[s]; ++j) {
                                        const std::size_t ja = cluster_of[ring_first[s] + j];
                                        const std::size_t jb =
                                            cluster_of[ring_first[s] + (j + 1) % ring_count[s]];
                                        if (ja == jb) {
                                            continue;
                                        }
                                        Point2D c = q[ja];
                                        Point2D d = q[jb];
                                        if (lex_less(d, c)) {
                                            std::swap(c, d);
                                        }
                                        if (point_outside_segment_box(best, c, d)) {
                                            continue;
                                        }
                                        if (!detail::charge_work()) {
                                            arr.nodes.clear();
                                            return;
                                        }
                                        if (!closest_on_segment(best, c, d).exact_equal(best)) {
                                            continue;
                                        }
                                        const Point2D other = d - c;
                                        const double cross = own.cross(other);
                                        const double olen = math::hypot(own.x, own.y);
                                        const double tlen = math::hypot(other.x, other.y);
                                        const double cross_bound =
                                            64.0 * std::numeric_limits<double>::epsilon() * olen *
                                            tlen;
                                        if (!(std::abs(cross) > cross_bound)) {
                                            parallel = true;
                                            break;
                                        }
                                    }
                                }
                                if (parallel) {
                                    left_parallel = true;
                                }
                            }
                        }
                    }
                    if (left_edge && !left_parallel) {
                        best = q[k];
                    }
                }
            }
        } else {
            double best_sq = 0.0;
            bool found = false;
            for (std::size_t r = 0; r < work.size(); ++r) {
                if (in_ring[k][r] != 0) {
                    continue;
                }
                const Point2D hit = snapped_position(q[k], q, edges_of[r]);
                if (hit.exact_equal(q[k])) {
                    continue;
                }
                const double d_sq = (q[k] - hit).length_sq();
                if (!found || d_sq < best_sq || (!(best_sq < d_sq) && lex_less(best, hit))) {
                    found = true;
                    best_sq = d_sq;
                    best = hit;
                }
            }
        }
        foot[k] = best;
        proposes[k] = best.exact_equal(q[k]) ? 0 : 1;
    }
    std::vector<Point2D> moved(q);
    for (std::size_t k = 0; k < m; ++k) {
        if (proposes[k] != 0) {
            moved[k] = foot[k];
        }
    }
    for (std::size_t i = 0; i < n; ++i) {
        const std::size_t k = cluster_of[i];
        if (proposes[k] != 0 && !coincident(foot[k], cand[i], cand[i])) {
            moved[k] = q[k];
        }
    }
    std::vector<char> in_first;
    if (policy.subject_first) {
        in_first.assign(m, 0);
        for (std::size_t k = 0; k < m; ++k) {
            in_first[k] = in_ring[k][0];
        }
    }
    std::vector<std::size_t> group(m, 0);
    for (;;) {
        std::vector<std::size_t> grep = cluster_points(moved, in_first);
        if (grep.empty() && m != 0) {
            arr.nodes.clear();
            return;
        }
        if (policy.split_first_cluster) {
            for (std::size_t k = 0; k < m; ++k) {
                if (in_ring[k][0] != 0) {
                    continue;
                }
                const std::size_t r = grep[k];
                bool mixed_p = false;
                bool exact_p = false;
                for (std::size_t j = 0; j < m; ++j) {
                    if (!detail::charge_work()) {
                        arr.nodes.clear();
                        return;
                    }
                    if (grep[j] != r || in_ring[j][0] == 0) {
                        continue;
                    }
                    mixed_p = true;
                    if (moved[k].exact_equal(moved[j])) {
                        exact_p = true;
                        break;
                    }
                }
                if (mixed_p && !exact_p) {
                    grep[k] = k;
                }
            }
            for (std::size_t k = 0; k < m; ++k) {
                if (in_ring[k][0] != 0 || grep[k] != k) {
                    continue;
                }
                for (std::size_t j = 0; j < m; ++j) {
                    if (!detail::charge_work()) {
                        arr.nodes.clear();
                        return;
                    }
                    if (j == k || in_ring[j][0] != 0 || grep[j] == k) {
                        continue;
                    }
                    if (grep[j] != j) {
                        continue;
                    }
                    if (coincident(moved[k], moved[j], moved[j])) {
                        grep[k] = j;
                        break;
                    }
                }
            }
        }
        std::vector<char> bad(m, 0);
        for (std::size_t i = 0; i < n; ++i) {
            const std::size_t r = grep[cluster_of[i]];
            if (!coincident(moved[r], cand[i], cand[i])) {
                bad[r] = 1;
            }
        }
        bool any = false;
        for (std::size_t k = 0; k < m; ++k) {
            if (bad[grep[k]] != 0 && !moved[k].exact_equal(q[k])) {
                moved[k] = q[k];
                any = true;
            }
        }
        if (!any) {
            group = grep;
            break;
        }
    }
    std::vector<std::size_t> reps;
    for (std::size_t k = 0; k < m; ++k) {
        if (group[k] == k) {
            reps.push_back(k);
        }
    }
    std::sort(reps.begin(), reps.end(),
              [&](std::size_t a, std::size_t b) { return lex_less(moved[a], moved[b]); });
    std::vector<std::size_t> node_of_rep(m, 0);
    arr.nodes.clear();
    arr.node_snapped.clear();
    for (const std::size_t r : reps) {
        node_of_rep[r] = arr.nodes.size();
        if (!detail::charge_work()) {
            arr.nodes.clear();
            arr.node_snapped.clear();
            return;
        }
        arr.nodes.push_back(moved[r]);
        arr.node_snapped.push_back(moved[r].exact_equal(q[r]) ? char{0} : char{1});
    }
    std::vector<std::size_t> node_of(n, 0);
    for (std::size_t i = 0; i < n; ++i) {
        node_of[i] = node_of_rep[group[cluster_of[i]]];
    }
    arr.input_vertex = cand;
    arr.node_of_vertex = node_of;
    arr.edge_from.clear();
    arr.edge_to.clear();
    arr.input_from.clear();
    arr.input_to.clear();
    arr.ring_first_edge.clear();
    arr.ring_edge_count.clear();
    for (std::size_t r = 0; r < work.size(); ++r) {
        arr.ring_first_edge.push_back(arr.edge_from.size());
        std::size_t kept = 0;
        for (std::size_t i = 0; i < ring_count[r]; ++i) {
            const std::size_t a = node_of[ring_first[r] + i];
            const std::size_t b = node_of[ring_first[r] + (i + 1) % ring_count[r]];
            if (policy.skip_zero_edges && a == b) {
                continue;
            }
            arr.edge_from.push_back(a);
            arr.edge_to.push_back(b);
            arr.input_from.push_back(work[r][i]);
            arr.input_to.push_back(work[r][(i + 1) % ring_count[r]]);
            ++kept;
        }
        arr.ring_edge_count.push_back(policy.skip_zero_edges ? kept : ring_count[r]);
    }
    arr.subject_edges = work.empty() ? 0 : arr.ring_edge_count[0];
    arr.members.assign(arr.edge_from.size(), {});
}

Arrangement build_arrangement(const std::vector<std::vector<Point2D>>& rings, const Policy& policy) {
    Arrangement arr;
    std::vector<char> no_snap;
    std::vector<char> prefer_first;
    std::size_t total_v = 0;
    for (const auto& ring : rings) {
        total_v += ring.size();
    }
    if (policy.kind == Kind::Offset) {
        build_vertex_nodes(rings, arr, policy, no_snap, prefer_first);
        if (detail::budget_exceeded() || arr.nodes.empty()) {
            return arr;
        }
        std::vector<std::size_t> unsnap_v;
        std::vector<std::size_t> prefer_v;
        if (!add_crossings(arr, false, true, unsnap_v, prefer_v, policy)) {
            arr.nodes.clear();
            return arr;
        }
        order_members(arr);
        return arr;
    }
    const bool all_pairs = policy.kind != Kind::Boolean;
    for (;;) {
        build_vertex_nodes(rings, arr, policy, no_snap, prefer_first);
        if (detail::budget_exceeded()) {
            return arr;
        }
        add_coincident_members(arr, 0);
        std::vector<std::size_t> unsnap_v;
        std::vector<std::size_t> prefer_v;
        if (add_crossings(arr, true, all_pairs, unsnap_v, prefer_v, policy)) {
            break;
        }
        if (detail::budget_exceeded()) {
            return arr;
        }
        if (no_snap.empty()) {
            no_snap.assign(total_v, 0);
        }
        if (prefer_first.empty() && !prefer_v.empty()) {
            prefer_first.assign(total_v, 0);
        }
        bool added = false;
        for (const std::size_t v : unsnap_v) {
            if (v < no_snap.size() && no_snap[v] == 0) {
                no_snap[v] = 1;
                added = true;
            }
        }
        for (const std::size_t v : prefer_v) {
            if (v < prefer_first.size() && prefer_first[v] == 0) {
                prefer_first[v] = 1;
                added = true;
            }
        }
        if (!added) {
            add_crossings(arr, false, all_pairs, unsnap_v, prefer_v, policy);
            break;
        }
    }
    order_members(arr);
    return arr;
}

std::uint64_t segment_key(std::size_t lo, std::size_t hi) noexcept {
    return (static_cast<std::uint64_t>(lo) << 32U) | static_cast<std::uint64_t>(hi);
}

Graph graph_from_arrangement(const Arrangement& arr) {
    Graph g;
    g.nodes = arr.nodes;
    std::unordered_set<std::uint64_t> seen;
    seen.reserve(arr.members.size() * 2);
    for (std::size_t e = 0; e < arr.members.size(); ++e) {
        const std::vector<std::size_t>& list = arr.members[e];
        for (std::size_t k = 0; k + 1 < list.size(); ++k) {
            if (list[k] == list[k + 1]) {
                continue;
            }
            std::size_t a = list[k];
            std::size_t b = list[k + 1];
            if (a > b) {
                std::swap(a, b);
            }
            const std::uint64_t key = segment_key(a, b);
            if (!seen.insert(key).second) {
                continue;
            }
            if (!detail::charge_work()) {
                g.error = KernelError::WorkBudgetExceeded;
                g.nodes.clear();
                g.edges.clear();
                g.arranged.clear();
                return g;
            }
            g.edges.emplace_back(a, b);
        }
    }
    for (std::size_t r = 0; r < arr.ring_first_edge.size(); ++r) {
        std::vector<Point2D> verts;
        const std::size_t first = arr.ring_first_edge[r];
        const std::size_t count = arr.ring_edge_count[r];
        for (std::size_t i = 0; i < count; ++i) {
            const std::vector<std::size_t>& list = arr.members[first + i];
            for (std::size_t k = 0; k + 1 < list.size(); ++k) {
                const Point2D& p = arr.nodes[list[k]];
                if (verts.empty() || !verts.back().exact_equal(p)) {
                    verts.push_back(p);
                }
            }
        }
        if (verts.size() > 1 && verts.front().exact_equal(verts.back())) {
            verts.pop_back();
        }
        g.arranged.push_back(std::move(verts));
    }
    if (detail::budget_exceeded()) {
        g.error = KernelError::WorkBudgetExceeded;
        g.nodes.clear();
        g.edges.clear();
        g.arranged.clear();
    }
    return g;
}

struct Piece {
    std::size_t from;
    std::size_t to;
    std::size_t edge;
};

std::vector<Piece> pieces_of(const Arrangement& arr, std::size_t first_edge,
                             std::size_t last_edge) {
    std::vector<Piece> out;
    for (std::size_t e = first_edge; e < last_edge; ++e) {
        const std::vector<std::size_t>& list = arr.members[e];
        for (std::size_t k = 0; k + 1 < list.size(); ++k) {
            if (list[k] != list[k + 1]) {
                out.push_back(Piece{list[k], list[k + 1], e});
            }
        }
    }
    return out;
}

struct Segment {
    std::size_t lo;
    std::size_t hi;
    int subject_dir = 0;
    int clip_dir = 0;
    std::vector<std::size_t> edges;
};

void add_edge_once(std::vector<std::size_t>& edges, std::size_t e) {
    if (std::find(edges.begin(), edges.end(), e) == edges.end()) {
        edges.push_back(e);
    }
}

std::vector<Segment> tally_segments(const std::vector<Piece>& subject,
                                    const std::vector<Piece>& clip) {
    std::vector<Segment> segments;
    std::unordered_map<std::uint64_t, std::size_t> index;
    index.reserve(subject.size() + clip.size());
    const auto add = [&](const Piece& p, bool is_subject) {
        const std::size_t lo = std::min(p.from, p.to);
        const std::size_t hi = std::max(p.from, p.to);
        const std::uint64_t key = segment_key(lo, hi);
        auto it = index.find(key);
        if (it == index.end()) {
            it = index.emplace(key, segments.size()).first;
            segments.push_back(Segment{lo, hi, 0, 0, {}});
        }
        Segment& s = segments[it->second];
        add_edge_once(s.edges, p.edge);
        const int dir = p.from == lo ? 1 : -1;
        if (is_subject) {
            s.subject_dir += dir;
        } else {
            s.clip_dir += dir;
        }
    };
    for (const Piece& p : subject) add(p, true);
    for (const Piece& p : clip) add(p, false);
    return segments;
}

class RayIndex {
public:
    RayIndex(const Arrangement& arr, const std::vector<Piece>& pieces, bool rotated)
        : arr_(arr), pieces_(pieces), rotated_(rotated),
          buckets_(std::min<std::size_t>(pieces.size(), 4096)) {
        if (pieces.empty()) {
            return;
        }
        double lo = 0.0;
        double hi = 0.0;
        for (std::size_t k = 0; k < pieces.size(); ++k) {
            for (const std::size_t node : {pieces[k].from, pieces[k].to}) {
                const double y = frame(arr.nodes[node]).y;
                if ((k == 0 && node == pieces[k].from) || y < lo) lo = y;
                if ((k == 0 && node == pieces[k].from) || y > hi) hi = y;
            }
        }
        const std::size_t count = buckets_.size();
        y0_ = lo;
        scale_ = hi > lo ? static_cast<double>(count) / (hi - lo) : 0.0;
        for (std::size_t k = 0; k < pieces.size(); ++k) {
            const double ya = frame(arr.nodes[pieces[k].from]).y;
            const double yb = frame(arr.nodes[pieces[k].to]).y;
            const std::size_t b0 = bucket(std::min(ya, yb));
            const std::size_t b1 = bucket(std::max(ya, yb));
            for (std::size_t b = b0; b <= b1; ++b) {
                buckets_[b].push_back(k);
            }
        }
    }

    int winding(const Point2D& at, std::size_t lo, std::size_t hi) const noexcept {
        if (buckets_.empty()) {
            return 0;
        }
        const Point2D pt = frame(at);
        int w = 0;
        for (const std::size_t k : buckets_[bucket(pt.y)]) {
            const Piece& p = pieces_[k];
            if (std::min(p.from, p.to) == lo && std::max(p.from, p.to) == hi) {
                continue;
            }
            if (!detail::charge_work()) {
                return 0;
            }
            const Point2D a = frame(arr_.nodes[p.from]);
            const Point2D b = frame(arr_.nodes[p.to]);
            if (ray_crosses(pt, a, b)) {
                w += a.y < b.y ? 1 : -1;
            }
        }
        return w;
    }

private:
    Point2D frame(const Point2D& p) const noexcept {
        return rotated_ ? Point2D{p.y, -p.x} : p;
    }
    std::size_t bucket(double y) const noexcept {
        const double f = (y - y0_) * scale_;
        if (!(f > 0.0)) {
            return 0;
        }
        const std::size_t b = static_cast<std::size_t>(f);
        return b < buckets_.size() ? b : buckets_.size() - 1;
    }

    const Arrangement& arr_;
    const std::vector<Piece>& pieces_;
    bool rotated_;
    double y0_ = 0.0;
    double scale_ = 0.0;
    std::vector<std::vector<std::size_t>> buckets_;
};

struct OperandSides {
    bool left;
    bool right;
};

OperandSides operand_sides(int dir, const Point2D& from, const Point2D& to, std::size_t lo,
                    std::size_t hi, const RayIndex& x_ray, const RayIndex& y_ray) noexcept {
    const Point2D mid = (from + to) * 0.5;
    const bool steep = !(std::abs(to.y - from.y) < std::abs(to.x - from.x));
    const double rise = steep ? to.y - from.y : from.x - to.x;
    const int w = steep ? x_ray.winding(mid, lo, hi) : y_ray.winding(mid, lo, hi);
    const int left = rise < 0.0 ? w : w + dir;
    const int right = rise < 0.0 ? w - dir : w;
    return OperandSides{left != 0, right != 0};
}

bool apply_op(PolygonBoolOp op, bool a, bool b) noexcept {
    switch (op) {
    case PolygonBoolOp::Union: return a || b;
    case PolygonBoolOp::Intersection: return a && b;
    case PolygonBoolOp::Difference: return a && !b;
    case PolygonBoolOp::Xor: return a != b;
    }
    return false;
}

struct BoundaryEdge {
    std::size_t from;
    std::size_t to;
    std::vector<std::size_t> edges;
};

std::vector<BoundaryEdge> select_boundary(const Arrangement& arr,
                                          const std::vector<Piece>& subject,
                                          const std::vector<Piece>& clip, PolygonBoolOp op) {
    std::vector<Segment> segments = tally_segments(subject, clip);
    const RayIndex s_x(arr, subject, false);
    const RayIndex s_y(arr, subject, true);
    const RayIndex c_x(arr, clip, false);
    const RayIndex c_y(arr, clip, true);
    std::vector<BoundaryEdge> out;
    for (Segment& s : segments) {
        const Point2D& from = arr.nodes[s.lo];
        const Point2D& to = arr.nodes[s.hi];
        const OperandSides a = operand_sides(s.subject_dir, from, to, s.lo, s.hi, s_x, s_y);
        const OperandSides b = operand_sides(s.clip_dir, from, to, s.lo, s.hi, c_x, c_y);
        const bool left = apply_op(op, a.left, b.left);
        const bool right = apply_op(op, a.right, b.right);
        if (left && !right) {
            out.push_back(BoundaryEdge{s.lo, s.hi, std::move(s.edges)});
        } else if (right && !left) {
            out.push_back(BoundaryEdge{s.hi, s.lo, std::move(s.edges)});
        }
    }
    std::sort(out.begin(), out.end(), [](const BoundaryEdge& a, const BoundaryEdge& b) {
        return a.from < b.from || (a.from == b.from && a.to < b.to);
    });
    return out;
}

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

}  // namespace

bool ray_crosses(const Point2D& pt, Point2D a, Point2D b) noexcept {
    if (b.y < a.y || (!(a.y < b.y) && b.x < a.x)) {
        std::swap(a, b);
    }
    if (!(a.y <= pt.y && pt.y < b.y)) {
        return false;
    }
    return (b - a).cross(pt - a) > 0.0;
}

int winding_on_ray(const Point2D& pt, const std::vector<Point2D>& ring, bool rotated,
                   const Point2D& skip_from, const Point2D& skip_to) noexcept {
    int winding = 0;
    const Point2D q = rotated ? Point2D{pt.y, -pt.x} : pt;
    const std::size_t n = ring.size();
    for (std::size_t i = 0; i < n; ++i) {
        if (!detail::charge_work()) {
            return 0;
        }
        const Point2D& a0 = ring[i];
        const Point2D& b0 = ring[(i + 1) % n];
        if (coincident(skip_from, a0, b0) && coincident(skip_to, a0, b0) &&
            coincident(pt, a0, b0)) {
            continue;
        }
        const Point2D a = rotated ? Point2D{a0.y, -a0.x} : a0;
        const Point2D b = rotated ? Point2D{b0.y, -b0.x} : b0;
        if (ray_crosses(q, a, b)) {
            winding += a.y < b.y ? 1 : -1;
        }
    }
    return winding;
}

int ring_dir_on_segment(const std::vector<Point2D>& ring, const Point2D& from,
                        const Point2D& to) noexcept {
    int dir = 0;
    const std::size_t n = ring.size();
    const Point2D mid{(from.x + to.x) * 0.5, (from.y + to.y) * 0.5};
    for (std::size_t i = 0; i < n; ++i) {
        if (!detail::charge_work()) {
            return 0;
        }
        const Point2D& a = ring[i];
        const Point2D& b = ring[(i + 1) % n];
        if (point_outside_segment_box(from, a, b) || point_outside_segment_box(to, a, b) ||
            point_outside_segment_box(mid, a, b)) {
            continue;
        }
        if (!coincident(from, a, b) || !coincident(to, a, b) || !coincident(mid, a, b)) {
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

arrangement::Sides ring_sides(const std::vector<Point2D>& ring, const Point2D& from,
                              const Point2D& to) noexcept {
    const int dir = ring_dir_on_segment(ring, from, to);
    const Point2D mid{(from.x + to.x) * 0.5, (from.y + to.y) * 0.5};
    const bool steep = !(std::abs(to.y - from.y) < std::abs(to.x - from.x));
    const double rise = steep ? to.y - from.y : from.x - to.x;
    const int w = winding_on_ray(mid, ring, !steep, from, to);
    const int left = rise < 0.0 ? w : w + dir;
    const int right = rise < 0.0 ? w - dir : w;
    return arrangement::Sides{left != 0, right != 0};
}

bool ring_self_intersects(const std::vector<Point2D>& poly) noexcept {
    const std::size_t n = poly.size();
    if (n < 4) return false;
    for (std::size_t i = 0; i < n; ++i) {
        const Point2D& a1 = poly[i];
        const Point2D& a2 = poly[(i + 1) % n];
        for (std::size_t j = i + 2; j < n; ++j) {
            if (i == 0 && j == n - 1) continue;
            if (!detail::charge_work()) {
                return false;
            }
            if (edges_cross(a1, a2, poly[j], poly[(j + 1) % n])) {
                return true;
            }
        }
    }
    return false;
}

Graph build(const std::vector<std::vector<Point2D>>& rings, const Policy& policy) {
    detail::WorkBudget local;
    const bool nested = detail::current_budget() != nullptr;
    detail::BudgetScope scope(nested ? *detail::current_budget() : local);
    Graph g;
    if (rings.empty()) {
        g.error = KernelError::BooleanTopologyError;
        return g;
    }
    Arrangement arr;
    arr = build_arrangement(rings, policy);
    if (detail::budget_exceeded()) {
        g.error = KernelError::WorkBudgetExceeded;
        return g;
    }
    if (arr.nodes.empty()) {
        g.error = KernelError::BooleanTopologyError;
        return g;
    }
    g = graph_from_arrangement(arr);
    if (policy.kind == Kind::Offset) {
        if (g.arranged.size() != rings.size()) {
            g.nodes.clear();
            g.edges.clear();
            g.arranged.clear();
            g.error = KernelError::BooleanTopologyError;
            return g;
        }
        for (const auto& ring : g.arranged) {
            if (ring.size() < 3) {
                g.nodes.clear();
                g.edges.clear();
                g.arranged.clear();
                g.error = KernelError::BooleanTopologyError;
                return g;
            }
        }
    }
    return g;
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
        const std::size_t outer_n = reg.outer.size();
        if (outer_n >= 2 &&
            !detail::charge_work(outer_n * (outer_n - 1) / 2)) {
            error = KernelError::WorkBudgetExceeded;
            return {};
        }
        if (validate(reg) != KernelError::None || !reg.outer.is_simple()) {
            error = KernelError::BooleanTopologyError;
            return {};
        }
        for (const Polygon2D& hole : reg.holes) {
            const std::size_t hole_n = hole.size();
            if (hole_n >= 2 &&
                !detail::charge_work(hole_n * (hole_n - 1) / 2)) {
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

bool segments_apart(const Point2D& a1, const Point2D& a2, const Point2D& b1,
                    const Point2D& b2) noexcept {
    return boxes_apart(a1, a2, b1, b2);
}

bool proper_crossing(const Point2D& a1, const Point2D& a2, const Point2D& b1, const Point2D& b2,
                     Point2D& hit) noexcept {
    if (detail::exact::exact_range_ok(a1) && detail::exact::exact_range_ok(a2) &&
        detail::exact::exact_range_ok(b1) && detail::exact::exact_range_ok(b2)) {
        if (!detail::exact::exact_proper_crossing(a1, a2, b1, b2, hit)) {
            return false;
        }
        return internal::coincident(hit, a1, a2) && internal::coincident(hit, b1, b2);
    }
    const Point2D da = a2 - a1;
    const Point2D db = b2 - b1;
    const double denom = da.cross(db);
    if (!(std::abs(denom) > 0.0)) {
        return false;
    }
    const Point2D dp = b1 - a1;
    const double ta = dp.cross(db) / denom;
    const double tb = dp.cross(da) / denom;
    if (!(ta > 0.0 && ta < 1.0 && tb > 0.0 && tb < 1.0)) {
        return false;
    }
    hit = a1 + da * ta;
    const auto zero = [](double v) noexcept {
        return Point2D{v, 0.0}.exact_equal(Point2D{0.0, 0.0});
    };
    if (zero(da.x)) hit.x = a1.x;
    if (zero(da.y)) hit.y = a1.y;
    if (zero(db.x)) hit.x = b1.x;
    if (zero(db.y)) hit.y = b1.y;
    return internal::coincident(hit, a1, a2) && internal::coincident(hit, b1, b2);
}

}  // namespace arrangement
}  // namespace nscad::kernel
