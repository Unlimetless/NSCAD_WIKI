// ArrangementGraph.cpp - clustering, snap, crossings, and graph build.
#include "internal/arrangement_impl.hpp"
#include "nscad/math.hpp"
#include "nscad/precision.hpp"
#include "internal/exact_crossing.hpp"
#include "internal/segment_sweep.hpp"
#include "internal/work_budget.hpp"

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstdint>
#include <limits>
#include <map>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace nscad::kernel {
namespace arrangement {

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

void ring_sweep_edges(const std::vector<Point2D>& coords, const RingEdges& other,
                      std::vector<detail::SweepSegment>& segs, std::vector<std::size_t>& edge_of) {
    segs.clear();
    edge_of.clear();
    segs.reserve(other.from.size());
    edge_of.reserve(other.from.size());
    for (std::size_t i = 0; i < other.from.size(); ++i) {
        if (other.from[i] == other.to[i]) {
            continue;
        }
        segs.push_back(detail::SweepSegment{coords[other.from[i]], coords[other.to[i]], i});
        edge_of.push_back(i);
    }
}

Point2D snapped_from_hits(const Point2D& p, const std::vector<Point2D>& coords, const RingEdges& other,
                          const std::vector<std::size_t>& edge_of,
                          const std::vector<std::size_t>& seg_hits) {
    double best_sq = 0.0;
    bool found = false;
    Point2D best = p;
    for (const std::size_t seg : seg_hits) {
        if (seg >= edge_of.size()) {
            continue;
        }
        const std::size_t i = edge_of[seg];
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

bool snap_points_to_ring(const std::vector<Point2D>& points, const std::vector<char>& skip,
                         const std::vector<Point2D>& coords, const RingEdges& other,
                         std::vector<Point2D>& snapped) {
    snapped = points;
    std::vector<detail::SweepSegment> segs;
    std::vector<std::size_t> edge_of;
    ring_sweep_edges(coords, other, segs, edge_of);
    std::vector<Point2D> query;
    std::vector<std::size_t> query_of;
    query.reserve(points.size());
    query_of.reserve(points.size());
    for (std::size_t k = 0; k < points.size(); ++k) {
        if (k < skip.size() && skip[k] != 0) {
            continue;
        }
        query.push_back(points[k]);
        query_of.push_back(k);
    }
    std::vector<std::pair<std::size_t, std::size_t>> hits;
    if (!detail::sweep_point_hits(query, segs, policy::GEOMETRIC_EPS, hits)) {
        return false;
    }
    std::vector<std::vector<std::size_t>> by_query(query.size());
    for (const auto& hit : hits) {
        if (hit.first < by_query.size()) {
            by_query[hit.first].push_back(hit.second);
        }
    }
    for (std::size_t q = 0; q < query.size(); ++q) {
        snapped[query_of[q]] =
            snapped_from_hits(points[query_of[q]], coords, other, edge_of, by_query[q]);
        if (detail::budget_exceeded()) {
            return false;
        }
    }
    return true;
}

bool ring_point_edge_hits(const std::vector<Point2D>& points, const std::vector<char>& skip,
                          const std::vector<Point2D>& coords, const RingEdges& other,
                          std::vector<std::vector<std::size_t>>& edges_of_point,
                          std::vector<std::size_t>& edge_of) {
    edges_of_point.assign(points.size(), {});
    std::vector<detail::SweepSegment> segs;
    ring_sweep_edges(coords, other, segs, edge_of);
    std::vector<Point2D> query;
    std::vector<std::size_t> query_of;
    for (std::size_t k = 0; k < points.size(); ++k) {
        if (k < skip.size() && skip[k] != 0) {
            continue;
        }
        query.push_back(points[k]);
        query_of.push_back(k);
    }
    std::vector<std::pair<std::size_t, std::size_t>> hits;
    if (!detail::sweep_point_hits(query, segs, policy::GEOMETRIC_EPS, hits)) {
        return false;
    }
    for (const auto& hit : hits) {
        if (hit.first < query_of.size() && hit.second < edge_of.size()) {
            edges_of_point[query_of[hit.first]].push_back(edge_of[hit.second]);
        }
    }
    return true;
}

bool all_rings_point_edge_hits(const std::vector<Point2D>& points, const std::vector<char>& skip,
                               const std::vector<Point2D>& coords,
                               const std::vector<RingEdges>& edges_of,
                               std::vector<std::vector<std::vector<std::size_t>>>& hits_of_ring) {
    hits_of_ring.assign(edges_of.size(), std::vector<std::vector<std::size_t>>(points.size()));
    std::vector<detail::SweepSegment> segs;
    std::vector<std::size_t> ring_of;
    std::vector<std::size_t> edge_of;
    for (std::size_t r = 0; r < edges_of.size(); ++r) {
        std::vector<detail::SweepSegment> ring_segs;
        std::vector<std::size_t> ring_edges;
        ring_sweep_edges(coords, edges_of[r], ring_segs, ring_edges);
        for (std::size_t i = 0; i < ring_segs.size(); ++i) {
            segs.push_back(ring_segs[i]);
            ring_of.push_back(r);
            edge_of.push_back(ring_edges[i]);
        }
    }
    std::vector<Point2D> query;
    std::vector<std::size_t> query_of;
    for (std::size_t k = 0; k < points.size(); ++k) {
        if (k < skip.size() && skip[k] != 0) {
            continue;
        }
        query.push_back(points[k]);
        query_of.push_back(k);
    }
    std::vector<std::pair<std::size_t, std::size_t>> hits;
    if (!detail::sweep_point_hits(query, segs, policy::GEOMETRIC_EPS, hits)) {
        return false;
    }
    for (const auto& hit : hits) {
        if (hit.first >= query_of.size() || hit.second >= edge_of.size()) {
            continue;
        }
        const std::size_t r = ring_of[hit.second];
        hits_of_ring[r][query_of[hit.first]].push_back(edge_of[hit.second]);
    }
    return true;
}

void add_coincident_members(Arrangement& arr, std::size_t first) {
    if (first >= arr.nodes.size() || arr.edge_from.empty()) {
        return;
    }
    std::vector<Point2D> pts(arr.nodes.begin() + static_cast<std::ptrdiff_t>(first),
                             arr.nodes.end());
    std::vector<detail::SweepSegment> segs;
    std::vector<std::size_t> edge_of;
    segs.reserve(arr.edge_from.size());
    edge_of.reserve(arr.edge_from.size());
    for (std::size_t e = 0; e < arr.edge_from.size(); ++e) {
        if (!edge_alive(arr, e)) {
            continue;
        }
        segs.push_back(detail::SweepSegment{arr.nodes[arr.edge_from[e]], arr.nodes[arr.edge_to[e]], e});
        edge_of.push_back(e);
    }
    std::vector<std::pair<std::size_t, std::size_t>> hits;
    if (!detail::sweep_point_hits(pts, segs, policy::GEOMETRIC_EPS, hits)) {
        return;
    }
    for (const auto& hit : hits) {
        if (hit.first >= pts.size() || hit.second >= edge_of.size()) {
            continue;
        }
        const std::size_t node = first + hit.first;
        const std::size_t e = edge_of[hit.second];
        if (node == arr.edge_from[e] || node == arr.edge_to[e]) {
            continue;
        }
        const Point2D& a = arr.nodes[arr.edge_from[e]];
        const Point2D& b = arr.nodes[arr.edge_to[e]];
        if (point_outside_segment_box(arr.nodes[node], a, b)) {
            continue;
        }
        if (!detail::charge_work()) {
            return;
        }
        if (coincident(arr.nodes[node], a, b) && !has_member(arr.members[e], node)) {
            arr.members[e].push_back(node);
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
        std::vector<detail::SweepSegment> live;
        live.reserve(total);
        for (std::size_t e = 0; e < total; ++e) {
            if (!edge_alive(arr, e)) {
                continue;
            }
            live.push_back(detail::SweepSegment{arr.nodes[arr.edge_from[e]],
                                                arr.nodes[arr.edge_to[e]], e});
        }
        std::vector<std::pair<std::size_t, std::size_t>> cand;
        if (all_pairs) {
            if (!detail::sweep_overlap_pairs(live, 0.0, cand)) {
                return false;
            }
        } else {
            std::vector<detail::SweepSegment> subject;
            std::vector<detail::SweepSegment> clip;
            for (const detail::SweepSegment& seg : live) {
                if (seg.id < n1) {
                    subject.push_back(seg);
                } else {
                    clip.push_back(seg);
                }
            }
            std::vector<std::pair<std::size_t, std::size_t>> cross;
            if (!detail::sweep_cross_pairs(subject, clip, 0.0, cross)) {
                return false;
            }
            cand.reserve(cross.size());
            for (const auto& pair : cross) {
                cand.emplace_back(subject[pair.first].id, clip[pair.second].id);
            }
            std::sort(cand.begin(), cand.end());
        }
        for (const auto& pair : cand) {
            const std::size_t i = all_pairs ? live[pair.first].id : pair.first;
            const std::size_t j = all_pairs ? live[pair.second].id : pair.second;
            if (!edge_alive(arr, i) || !edge_alive(arr, j)) {
                continue;
            }
            const Point2D ei_from = arr.nodes[arr.edge_from[i]];
            const Point2D di = arr.nodes[arr.edge_to[i]] - ei_from;
            const std::vector<std::size_t>& ci = chains[i];
            {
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
    std::vector<detail::SweepSegment> input_edges;
    std::vector<std::size_t> edge_ring;
    input_edges.reserve(arr.input_from.size());
    edge_ring.reserve(arr.input_from.size());
    for (std::size_t r = 0; r < arr.ring_first_edge.size(); ++r) {
        const std::size_t first_r = arr.ring_first_edge[r];
        const std::size_t count_r = arr.ring_edge_count[r];
        for (std::size_t i = 0; i < count_r; ++i) {
            input_edges.push_back(
                detail::SweepSegment{arr.input_from[first_r + i], arr.input_to[first_r + i],
                                     first_r + i});
            edge_ring.push_back(r);
        }
    }
    std::vector<std::pair<std::size_t, std::size_t>> cand;
    if (!detail::sweep_overlap_pairs(input_edges, 0.0, cand)) {
        return false;
    }
    for (const auto& pair : cand) {
        const std::size_t ia = pair.first;
        const std::size_t ib = pair.second;
        if (edge_ring[ia] == edge_ring[ib]) {
            continue;
        }
        const std::size_t i = ia;
        const std::size_t j = ib;
        {
            {
                    if (!detail::charge_work()) {
                        return false;
                    }
                    const Point2D& a1 = input_edges[i].a;
                    const Point2D& a2 = input_edges[i].b;
                    const Point2D& b1 = input_edges[j].a;
                    const Point2D& b2 = input_edges[j].b;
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
    std::vector<detail::SweepSegment> segs;
    segs.reserve(arr.edge_from.size());
    for (std::size_t i = 0; i < arr.edge_from.size(); ++i) {
        segs.push_back(detail::SweepSegment{arr.nodes[arr.edge_from[i]], arr.nodes[arr.edge_to[i]], i});
    }
    std::vector<std::pair<std::size_t, std::size_t>> cand;
    if (!detail::sweep_overlap_pairs(segs, 0.0, cand)) {
        return false;
    }
    for (const auto& pair : cand) {
        const std::size_t i = pair.first;
        const std::size_t j = pair.second;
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
        std::unordered_map<Point2D, std::size_t, PointBitsHash, PointExactEq> seen;
        seen.reserve(arr.nodes.size());
        for (std::size_t n = 0; n < arr.nodes.size(); ++n) {
            const auto it = seen.find(arr.nodes[n]);
            if (it == seen.end()) {
                remap[n] = uniq.size();
                seen.emplace(arr.nodes[n], uniq.size());
                uniq.push_back(arr.nodes[n]);
            } else {
                remap[n] = it->second;
            }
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
        std::unordered_map<Point2D, std::size_t, PointBitsHash, PointExactEq> p_exact;
        p_exact.reserve(p_cand.size());
        for (std::size_t j = 0; j < p_cand.size(); ++j) {
            p_exact.emplace(p_cand[j], j);
        }
        for (std::size_t i = 0; i < n; ++i) {
            if (ring_of[i] == 0) {
                continue;
            }
            const auto it = p_exact.find(cand[i]);
            if (it != p_exact.end()) {
                cluster_of[i] = cluster_of[p_index[it->second]];
            } else {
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
    std::vector<std::vector<Point2D>> snapped_to;
    if (!offset_snap) {
        snapped_to.assign(work.size(), std::vector<Point2D>(m));
        for (std::size_t r = 0; r < work.size(); ++r) {
            std::vector<char> skip(m, 0);
            for (std::size_t k = 0; k < m; ++k) {
                skip[k] = (no_snap[k] != 0 || in_ring[k][r] != 0) ? char{1} : char{0};
            }
            if (!snap_points_to_ring(q, skip, q, edges_of[r], snapped_to[r])) {
                arr.nodes.clear();
                return;
            }
        }
    }
    std::vector<char> snap_skip(m, 0);
    for (std::size_t k = 0; k < m; ++k) {
        snap_skip[k] = no_snap[k] != 0 ? char{1} : char{0};
    }
    if (offset_snap) {
        std::vector<Point2D> best = q;
        std::vector<double> best_sq(m, 0.0);
        std::vector<char> found(m, 0);
        std::vector<std::vector<std::vector<std::size_t>>> q_hits;
        if (!all_rings_point_edge_hits(q, snap_skip, q, edges_of, q_hits)) {
            arr.nodes.clear();
            return;
        }
        for (std::size_t r = 0; r < work.size(); ++r) {
            const std::vector<std::vector<std::size_t>>& hits = q_hits[r];
            for (std::size_t k = 0; k < m; ++k) {
                if (no_snap[k] != 0 || in_ring[k][r] != 0) {
                    continue;
                }
                if (policy.no_snap_onto_first && r == 0 && in_ring[k][0] == 0) {
                    continue;
                }
                for (const std::size_t i : hits[k]) {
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
                    if (found[k] == 0 || d_sq < best_sq[k] ||
                        (!(best_sq[k] < d_sq) && lex_less(best[k], hit))) {
                        found[k] = 1;
                        best_sq[k] = d_sq;
                        best[k] = hit;
                    }
                }
            }
        }
        if (policy.second_edge_snap) {
            std::vector<char> need_second(m, 0);
            std::size_t need_count = 0;
            for (std::size_t k = 0; k < m; ++k) {
                if (no_snap[k] == 0 && found[k] != 0 && best[k].exact_equal(q[k])) {
                    need_second[k] = 1;
                    ++need_count;
                }
            }
            if (need_count != 0) {
                std::vector<std::vector<std::vector<std::size_t>>> second_hits(work.size());
                for (std::size_t r = 0; r < work.size(); ++r) {
                    second_hits[r].assign(m, {});
                    for (std::size_t k = 0; k < m; ++k) {
                        if (need_second[k] != 0) {
                            second_hits[r][k] = q_hits[r][k];
                        }
                    }
                }
                for (std::size_t k = 0; k < m; ++k) {
                    if (need_second[k] == 0) {
                        continue;
                    }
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
                        for (const std::size_t i : second_hits[r][k]) {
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
                                for (const std::size_t j : second_hits[s][k]) {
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
                        best[k] = second_hit;
                    }
                }
            }
        }
        std::vector<std::vector<std::size_t>> hits0;
        std::vector<std::vector<std::vector<std::size_t>>> best_hits;
        const bool need_best = (policy.no_snap_onto_first && !ring_count.empty()) || policy.stay_parallel;
        if (need_best) {
            if (!all_rings_point_edge_hits(best, snap_skip, q, edges_of, best_hits)) {
                arr.nodes.clear();
                return;
            }
        }
        if (policy.no_snap_onto_first && !ring_count.empty()) {
            hits0 = best_hits[0];
        }
        std::vector<std::vector<std::vector<std::size_t>>> own_q_hits;
        std::vector<std::vector<std::vector<std::size_t>>> best_edge_hits;
        if (policy.stay_parallel) {
            own_q_hits = q_hits;
            best_edge_hits = best_hits;
        }
        for (std::size_t k = 0; k < m; ++k) {
            if (no_snap[k] != 0 || best[k].exact_equal(q[k]) || in_ring[k][0] != 0) {
                foot[k] = best[k];
                proposes[k] = best[k].exact_equal(q[k]) ? char{0} : char{1};
                continue;
            }
            if (policy.no_snap_onto_first || policy.stay_parallel) {
                bool onto_p = false;
                if (policy.no_snap_onto_first && !ring_count.empty()) {
                    for (const std::size_t i : hits0[k]) {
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
                        if (point_outside_segment_box(best[k], a, b)) {
                            continue;
                        }
                        if (!detail::charge_work()) {
                            arr.nodes.clear();
                            return;
                        }
                        if (closest_on_segment(best[k], a, b).exact_equal(best[k])) {
                            onto_p = true;
                            break;
                        }
                    }
                }
                if (onto_p) {
                    best[k] = q[k];
                } else if (policy.stay_parallel) {
                    bool left_edge = false;
                    bool left_parallel = false;
                    for (std::size_t r = 1; r < work.size(); ++r) {
                        if (in_ring[k][r] == 0) {
                            continue;
                        }
                        for (const std::size_t i : own_q_hits[r][k]) {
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
                                point_outside_segment_box(best[k], a, b)) {
                                continue;
                            }
                            if (!detail::charge_work()) {
                                arr.nodes.clear();
                                return;
                            }
                            if (closest_on_segment(q[k], a, b).exact_equal(q[k]) &&
                                !closest_on_segment(best[k], a, b).exact_equal(best[k])) {
                                left_edge = true;
                                const Point2D own = b - a;
                                bool parallel = false;
                                for (std::size_t s = 1; s < work.size() && !parallel; ++s) {
                                    if (in_ring[k][s] != 0) {
                                        continue;
                                    }
                                    for (const std::size_t j : best_edge_hits[s][k]) {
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
                                        if (point_outside_segment_box(best[k], c, d)) {
                                            continue;
                                        }
                                        if (!detail::charge_work()) {
                                            arr.nodes.clear();
                                            return;
                                        }
                                        if (!closest_on_segment(best[k], c, d).exact_equal(best[k])) {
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
                        best[k] = q[k];
                    }
                }
            }
            foot[k] = best[k];
            proposes[k] = best[k].exact_equal(q[k]) ? char{0} : char{1};
        }
    }
    for (std::size_t k = 0; k < m; ++k) {
        if (no_snap[k] != 0) {
            continue;
        }
        if (offset_snap) {
            continue;
        }
        Point2D best = q[k];
        double best_sq = 0.0;
        bool found = false;
        for (std::size_t r = 0; r < work.size(); ++r) {
            if (in_ring[k][r] != 0) {
                continue;
            }
            const Point2D hit = snapped_to[r][k];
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
            std::vector<std::vector<std::size_t>> members(m);
            for (std::size_t j = 0; j < m; ++j) {
                members[grep[j]].push_back(j);
            }
            for (std::size_t k = 0; k < m; ++k) {
                if (in_ring[k][0] != 0) {
                    continue;
                }
                const std::size_t r = grep[k];
                bool mixed_p = false;
                bool exact_p = false;
                for (const std::size_t j : members[r]) {
                    if (in_ring[j][0] == 0) {
                        continue;
                    }
                    if (!detail::charge_work()) {
                        arr.nodes.clear();
                        return;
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
            std::vector<std::size_t> singles;
            for (std::size_t j = 0; j < m; ++j) {
                if (in_ring[j][0] == 0 && grep[j] == j) {
                    singles.push_back(j);
                }
            }
            std::vector<std::size_t> by_x = singles;
            std::sort(by_x.begin(), by_x.end(), [&](std::size_t a, std::size_t b) {
                if (moved[a].x < moved[b].x) return true;
                if (moved[b].x < moved[a].x) return false;
                return a < b;
            });
            std::vector<double> xs(by_x.size());
            for (std::size_t t = 0; t < by_x.size(); ++t) {
                xs[t] = moved[by_x[t]].x;
            }
            for (std::size_t k = 0; k < m; ++k) {
                if (in_ring[k][0] != 0 || grep[k] != k) {
                    continue;
                }
                auto it = std::lower_bound(xs.begin(), xs.end(), moved[k].x - policy::GEOMETRIC_EPS);
                std::vector<std::size_t> near;
                for (; it != xs.end() && !(*it > moved[k].x + policy::GEOMETRIC_EPS); ++it) {
                    near.push_back(by_x[static_cast<std::size_t>(it - xs.begin())]);
                }
                std::sort(near.begin(), near.end());
                for (const std::size_t j : near) {
                    if (j == k || grep[j] == k) {
                        continue;
                    }
                    if (!detail::charge_work()) {
                        arr.nodes.clear();
                        return;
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
