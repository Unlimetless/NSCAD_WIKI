// NSCAD 2D CAD Kernel - INTERNAL arrangement engine types and helpers.
// Shared by ArrangementGraph.cpp, ArrangementWinding.cpp, and
// ArrangementTrace.cpp. Public shells include arrangement.hpp only.
#pragma once

#include "internal/arrangement.hpp"
#include "nscad/math.hpp"
#include "nscad/precision.hpp"
#include "internal/polygon_boolean_internal.hpp"
#include "internal/work_budget.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <map>
#include <numeric>
#include <utility>
#include <vector>

namespace nscad::kernel::arrangement {

using internal::closest_on_segment;
using internal::coincident;

inline bool lex_less(const Point2D& a, const Point2D& b) noexcept {
    if (a.x < b.x) return true;
    if (b.x < a.x) return false;
    return a.y < b.y;
}

inline std::vector<std::size_t> order_by_x(const std::vector<Point2D>& pts) {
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

[[nodiscard]] inline bool finite_pt(const Point2D& p) noexcept {
    return std::isfinite(p.x) && std::isfinite(p.y);
}

[[nodiscard]] inline bool point_outside_segment_box(const Point2D& p, const Point2D& a,
                                                    const Point2D& b) noexcept {
    const double eps = policy::GEOMETRIC_EPS;
    return p.x < std::min(a.x, b.x) - eps || p.x > std::max(a.x, b.x) + eps ||
           p.y < std::min(a.y, b.y) - eps || p.y > std::max(a.y, b.y) + eps;
}

inline bool boxes_apart(const Point2D& a1, const Point2D& a2, const Point2D& b1,
                        const Point2D& b2) noexcept {
    return std::max(a1.x, a2.x) < std::min(b1.x, b2.x) ||
           std::max(b1.x, b2.x) < std::min(a1.x, a2.x) ||
           std::max(a1.y, a2.y) < std::min(b1.y, b2.y) ||
           std::max(b1.y, b2.y) < std::min(a1.y, a2.y);
}

inline std::vector<std::size_t> cluster_points(const std::vector<Point2D>& pts,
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

inline RingEdges ring_edges(const std::vector<std::size_t>& node_of, std::size_t first,
                            std::size_t count) {
    RingEdges out;
    for (std::size_t i = 0; i < count; ++i) {
        out.from.push_back(node_of[first + i]);
        out.to.push_back(node_of[first + (i + 1) % count]);
    }
    return out;
}

inline bool edge_alive(const Arrangement& arr, std::size_t e) noexcept {
    return arr.edge_from[e] != arr.edge_to[e];
}

inline bool has_member(const std::vector<std::size_t>& list, std::size_t node) noexcept {
    return std::find(list.begin(), list.end(), node) != list.end();
}

inline std::uint64_t segment_key(std::size_t lo, std::size_t hi) noexcept {
    return (static_cast<std::uint64_t>(lo) << 32U) | static_cast<std::uint64_t>(hi);
}

struct Piece {
    std::size_t from;
    std::size_t to;
    std::size_t edge;
};

struct BoundaryEdge {
    std::size_t from;
    std::size_t to;
    std::vector<std::size_t> edges;
};

bool edges_cross(const Point2D& a1, const Point2D& a2, const Point2D& b1,
                 const Point2D& b2) noexcept;

Arrangement build_arrangement(const std::vector<std::vector<Point2D>>& rings, const Policy& policy);

std::vector<Piece> pieces_of(const Arrangement& arr, std::size_t first_edge, std::size_t last_edge);

std::vector<BoundaryEdge> select_boundary(const Arrangement& arr, const std::vector<Piece>& subject,
                                          const std::vector<Piece>& clip, PolygonBoolOp op);

}  // namespace nscad::kernel::arrangement
