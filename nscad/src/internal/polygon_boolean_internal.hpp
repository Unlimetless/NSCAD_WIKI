// NSCAD 2D CAD Kernel - INTERNAL helpers for polygon booleans.
// The one coincidence predicate, a chain of directed edges into closed
// loops (used by tests to characterize loop tracing), the split of a
// cycle that visits one vertex twice, and the CCW normalization.
#pragma once

#include "nscad/geometry.hpp"
#include "nscad/math.hpp"
#include "nscad/precision.hpp"
#include <algorithm>
#include <cmath>
#include <vector>
#include <span>
#include <utility>

namespace nscad::kernel::internal {

struct Edge {
    Point2D p1, p2;
};

// Normalizes polygon to counter-clockwise orientation
inline std::vector<Point2D> normalize_ccw(std::span<const Point2D> pts) {
    std::vector<Point2D> res(pts.begin(), pts.end());
    if (Geometry::signed_area(pts) < 0.0) {
        std::reverse(res.begin(), res.end());
    }
    return res;
}

// Value v clamped to the closed interval between lo and hi (either order).
inline double clamp_between(double v, double lo, double hi) noexcept {
    if (hi < lo) {
        std::swap(lo, hi);
    }
    return v < lo ? lo : (v > hi ? hi : v);
}

// The point of the finite segment a->b nearest to p. The parameter is
// clamped to [0, 1], so a point past an end is measured to that end, and
// the clamped result is that end exactly (a or b as stored), never the
// rounded a + (b - a) * 1. coincident(p, a, b) past an end is therefore
// the same comparison as the vertex test coincident(p, b, b).
// A zero-length segment is the point a. On an axis-parallel segment the
// nearest point is written from the stored coordinates (the fixed one of
// the segment, the clamped one of p), which is its exact value; the
// general formula a + (b - a) * t would round it.
inline Point2D closest_on_segment(const Point2D& p, const Point2D& a, const Point2D& b) noexcept {
    const double vx = b.x - a.x;
    const double vy = b.y - a.y;
    const double len_sq = vx * vx + vy * vy;
    if (!(len_sq > 0.0)) {
        return a;
    }
    const bool vertical = Point2D{vx, 0.0}.exact_equal(Point2D{0.0, 0.0});
    const bool horizontal = Point2D{vy, 0.0}.exact_equal(Point2D{0.0, 0.0});
    if (vertical) {
        return Point2D{a.x, clamp_between(p.y, a.y, b.y)};
    }
    if (horizontal) {
        return Point2D{clamp_between(p.x, a.x, b.x), a.y};
    }
    const double t = ((p.x - a.x) * vx + (p.y - a.y) * vy) / len_sq;
    if (!(t > 0.0)) {
        return a;
    }
    if (!(t < 1.0)) {
        return b;
    }
    return Point2D{a.x + vx * t, a.y + vy * t};
}

// The one coincidence predicate of the polygon boolean. A point is on
// the finite segment a->b when its Euclidean distance to that segment is
// at most GEOMETRIC_EPS (closed: length_sq <= eps*eps). A vertex is the
// zero-length segment (pass it as both ends). A point more than
// GEOMETRIC_EPS past an end is not on the segment, on an edge of any
// length. Vertex merging, vertex-on-edge splitting, crossing merging,
// and the on-boundary test of point_in_poly all call this function.
inline bool coincident(const Point2D& p, const Point2D& a, const Point2D& b) noexcept {
    const double eps = policy::GEOMETRIC_EPS;
    const Point2D c = closest_on_segment(p, a, b);
    const double dx = p.x - c.x;
    const double dy = p.y - c.y;
    return dx * dx + dy * dy <= eps * eps;
}

// True when two different vertices are strictly less than GEOMETRIC_EPS
// apart. Points are sorted by (x, y); later points whose x has already
// moved by GEOMETRIC_EPS or more cannot be that close.
inline bool repeated_vertex(const std::vector<Point2D>& loop) {
    const double eps = policy::GEOMETRIC_EPS;
    const double eps_sq = eps * eps;
    const std::size_t n = loop.size();
    std::vector<std::size_t> order(n);
    for (std::size_t i = 0; i < n; ++i) {
        order[i] = i;
    }
    std::sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {
        if (loop[a].x < loop[b].x) return true;
        if (loop[b].x < loop[a].x) return false;
        if (loop[a].y < loop[b].y) return true;
        if (loop[b].y < loop[a].y) return false;
        return a < b;
    });
    for (std::size_t k = 0; k < n; ++k) {
        const Point2D& p = loop[order[k]];
        for (std::size_t m = k + 1; m < n; ++m) {
            const Point2D& q = loop[order[m]];
            const double dx = q.x - p.x;
            if (!(dx < eps)) {
                break;
            }
            const double dy = q.y - p.y;
            if (dx * dx + dy * dy < eps_sq) {
                return true;
            }
        }
    }
    return false;
}

// A traced cycle may visit one vertex twice when two faces meet there.
// Cut the cycle at that vertex: the span between the two visits is its
// own loop, and the vertex stays on both. Repeat from the loop's existing
// start, which is the lowest-index edge that began the trace, until no
// vertex repeats within GEOMETRIC_EPS. A span shorter than 3 vertices or
// with zero area is not a loop. A degenerate loop is left for the caller.
// A loop with no repeated vertex is returned unchanged.
inline std::vector<std::vector<Point2D>> split_repeated_vertices(std::vector<Point2D> loop) {
    std::vector<std::vector<Point2D>> done;
    if (!repeated_vertex(loop)) {
        if (loop.size() >= 3 && std::abs(Geometry::signed_area(loop)) > 0.0) {
            done.push_back(std::move(loop));
        }
        return done;
    }
    const double eps_sq = policy::GEOMETRIC_EPS * policy::GEOMETRIC_EPS;
    std::vector<std::vector<Point2D>> pending;
    pending.push_back(std::move(loop));
    while (!pending.empty()) {
        std::vector<Point2D> cur = std::move(pending.back());
        pending.pop_back();
        int ia = -1;
        int ib = -1;
        for (std::size_t i = 0; i < cur.size(); ++i) {
            for (std::size_t j = i + 1; j < cur.size(); ++j) {
                if ((cur[j] - cur[i]).length_sq() < eps_sq) {
                    ia = static_cast<int>(i);
                    ib = static_cast<int>(j);
                    break;
                }
            }
            if (ia >= 0) {
                break;
            }
        }
        if (ia < 0) {
            if (cur.size() >= 3 && std::abs(Geometry::signed_area(cur)) > 0.0) {
                done.push_back(std::move(cur));
            }
            continue;
        }
        const auto a = static_cast<std::size_t>(ia);
        const auto b = static_cast<std::size_t>(ib);
        std::vector<Point2D> between(cur.begin() + static_cast<std::ptrdiff_t>(a),
                                     cur.begin() + static_cast<std::ptrdiff_t>(b));
        std::vector<Point2D> rest;
        rest.reserve(cur.size() - (b - a));
        rest.insert(rest.end(), cur.begin(), cur.begin() + static_cast<std::ptrdiff_t>(a) + 1);
        if (b + 1 < cur.size()) {
            rest.insert(rest.end(), cur.begin() + static_cast<std::ptrdiff_t>(b) + 1, cur.end());
        }
        // Remainder keeps the original start, so it is split next.
        pending.push_back(std::move(between));
        pending.push_back(std::move(rest));
    }
    return done;
}

// Chain directed edges into closed polygon loops.
// The next edge and the loop closure both use coincident() with the
// current vertex. A chain that does not close is never silently
// discarded: the caller reports the topology failure instead of returning
// a partial result. polygon_boolean does not call this: its loops are
// traced on node identities (see PolygonBoolean.cpp).
inline std::vector<std::vector<Point2D>> chain_loops(std::vector<Edge>& edges, bool* all_closed = nullptr) {
    std::vector<std::vector<Point2D>> loops;
    std::vector<bool> used(edges.size(), false);
    if (all_closed != nullptr) *all_closed = true;

    for (std::size_t i = 0; i < edges.size(); ++i) {
        if (used[i]) continue;
        std::vector<Point2D> loop = {edges[i].p1, edges[i].p2};
        used[i] = true;
        Point2D current = edges[i].p2;

        bool closed = false;
        while (!closed) {
            int next_idx = -1;
            // Edges whose start is coincident with the current vertex.
            // Take the largest counterclockwise angle from the reversed
            // incoming edge. That keeps the bounded face on the left. An
            // equal angle keeps the lowest edge index. A vertex this walk
            // still visits twice is split after the loop closes.
            const Point2D reversed = loop[loop.size() - 2] - current;
            double best_ang = 0.0;
            for (std::size_t j = 0; j < edges.size(); ++j) {
                if (used[j]) continue;
                if (!coincident(edges[j].p1, current, current)) continue;
                const Point2D out = edges[j].p2 - current;
                double ang = math::atan2(reversed.cross(out), reversed.dot(out));
                if (ang < 0.0) {
                    ang += 2.0 * PI;
                }
                if (next_idx < 0 || ang > best_ang) {
                    best_ang = ang;
                    next_idx = static_cast<int>(j);
                }
            }
            if (next_idx != -1) {
                const auto u_idx = static_cast<std::size_t>(next_idx);
                used[u_idx] = true;
                current = edges[u_idx].p2;
                if (coincident(current, loop.front(), loop.front())) {
                    closed = true;
                } else {
                    loop.push_back(current);
                }
            } else {
                // The chain cannot be continued: it does not close.
                // The failure is reported through *all_closed, never swallowed.
                if (all_closed != nullptr) *all_closed = false;
                break;
            }
        }

        // No area gate: a closed loop with a non-zero signed area is
        // kept regardless of its size. The loop keeps its traced
        // orientation: outer boundaries are counter-clockwise and holes
        // clockwise, so the sign of the area tells them apart.
        if (closed && loop.size() >= 3 && std::abs(Geometry::signed_area(loop)) > 0.0) {
            for (auto& part : split_repeated_vertices(std::move(loop))) {
                loops.push_back(std::move(part));
            }
        }
    }
    return loops;
}

} // namespace nscad::kernel::internal
