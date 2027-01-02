// NSCAD 2D CAD Kernel - width of one closed loop.
//
// The minimum, over the loop's edges, of the maximum perpendicular
// distance from that edge's line to a vertex. Distances are
// (p - a) cross (b - a) / |b - a|, so a translation cancels.
// Shared by Polygon2D::validate and the boolean thin-loop drop.
// The arithmetic is the boolean original. A second formula is not
// written here.
//
// n <= 64 keeps the allocation-free O(n^2) scan. Larger loops build a
// deterministic convex hull and, for each edge, take the two hull
// extremes of the edge normal by O(log h) binary search.
#pragma once

#include "nscad/geometry.hpp"
#include "nscad/precision.hpp"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <vector>

namespace nscad::kernel::detail {

inline double edge_reach_scan(const std::vector<Point2D>& pts, const Point2D& a, const Point2D& dir,
                              double len) noexcept {
    double reach = 0.0;
    for (const Point2D& p : pts) {
        const double dist = std::abs((p - a).cross(dir)) / len;
        if (dist > reach) {
            reach = dist;
        }
    }
    return reach;
}

inline bool hull_less(const Point2D& a, const Point2D& b) noexcept {
    if (a.x < b.x) return true;
    if (b.x < a.x) return false;
    return a.y < b.y;
}

inline bool same_xy(const Point2D& a, const Point2D& b) noexcept {
    return !(a.x < b.x) && !(b.x < a.x) && !(a.y < b.y) && !(b.y < a.y);
}

// Andrew monotone chain. Collinear boundary points stay, so a linear
// extreme on a hull edge is not dropped. lower_size is the lower-chain
// length after the left-to-right pass; the rightmost vertex is at
// lower_size - 1.
inline std::vector<Point2D> convex_hull(std::vector<Point2D> pts, std::size_t& lower_size) {
    std::sort(pts.begin(), pts.end(), hull_less);
    pts.erase(std::unique(pts.begin(), pts.end(), same_xy), pts.end());
    if (pts.size() <= 2) {
        lower_size = pts.size();
        return pts;
    }
    std::vector<Point2D> hull;
    hull.reserve(pts.size() * 2);
    const auto push = [&](const Point2D& p) {
        while (hull.size() >= 2) {
            const Point2D& u = hull[hull.size() - 2];
            const Point2D& v = hull[hull.size() - 1];
            if ((v - u).cross(p - u) < 0.0) {
                hull.pop_back();
            } else {
                break;
            }
        }
        hull.push_back(p);
    };
    for (const Point2D& p : pts) {
        push(p);
    }
    lower_size = hull.size();
    for (std::size_t i = pts.size() - 1; i > 0; --i) {
        push(pts[i - 1]);
    }
    if (hull.size() > 1) {
        hull.pop_back();
    }
    return hull;
}

inline double hull_dot(const Point2D& p, const Point2D& n) noexcept {
    return p.x * n.x + p.y * n.y;
}

// Maximum of p.n on a chain whose dot product is unimodal.
inline std::size_t chain_support(const std::vector<Point2D>& hull, std::size_t first, std::size_t last,
                                 const Point2D& n) noexcept {
    std::size_t lo = first;
    std::size_t hi = last;
    while (lo < hi) {
        const std::size_t mid = lo + (hi - lo) / 2;
        if (hull_dot(hull[mid], n) < hull_dot(hull[mid + 1], n)) {
            lo = mid + 1;
        } else {
            hi = mid;
        }
    }
    return lo;
}

inline std::size_t hull_support(const std::vector<Point2D>& hull, std::size_t right,
                                const Point2D& n) noexcept {
    const std::size_t h = hull.size();
    if (h <= 1) {
        return 0;
    }
    if (h == 2) {
        return hull_dot(hull[1], n) > hull_dot(hull[0], n) ? 1 : 0;
    }
    const std::size_t lower = chain_support(hull, 0, right, n);
    std::size_t upper = right;
    if (right + 1 < h) {
        // Upper chain runs right -> ... -> left, stored after `right`.
        // Walk it as the reverse unimodal chain by searching the segment
        // [right, h-1] together with hull[0] handled below.
        std::size_t lo = right;
        std::size_t hi = h - 1;
        while (lo < hi) {
            const std::size_t mid = lo + (hi - lo) / 2;
            if (hull_dot(hull[mid], n) < hull_dot(hull[mid + 1], n)) {
                lo = mid + 1;
            } else {
                hi = mid;
            }
        }
        upper = lo;
    }
    std::size_t best = lower;
    if (hull_dot(hull[upper], n) > hull_dot(hull[best], n) ||
        (!(hull_dot(hull[best], n) > hull_dot(hull[upper], n)) && upper < best)) {
        best = upper;
    }
    if (hull_dot(hull[0], n) > hull_dot(hull[best], n)) {
        best = 0;
    }
    return best;
}

inline double hull_vertex_dist(const Point2D& p, const Point2D& a, const Point2D& dir,
                               double len) noexcept {
    return std::abs((p - a).cross(dir)) / len;
}

// Binary search finds the geometric support. Rounding of the original
// distance formula can put the computed maximum on a neighbour, so the
// two support neighbourhoods are evaluated with that same formula.
inline double hull_reach(const std::vector<Point2D>& hull, std::size_t right, const Point2D& a,
                         const Point2D& dir, double len) noexcept {
    if (hull.empty()) {
        return 0.0;
    }
    const std::size_t h = hull.size();
    const Point2D n{dir.y, -dir.x};
    const Point2D nn{-dir.y, dir.x};
    const std::size_t s[2] = {hull_support(hull, right, n), hull_support(hull, right, nn)};
    double reach = 0.0;
    for (const std::size_t support : s) {
        const std::size_t neigh[3] = {(support + h - 1) % h, support, (support + 1) % h};
        for (const std::size_t k : neigh) {
            const double dist = hull_vertex_dist(hull[k], a, dir, len);
            if (dist > reach) {
                reach = dist;
            }
        }
    }
    return reach;
}

// A loop with no positive-length edge has width 0.
[[nodiscard]] inline double loop_width(const std::vector<Point2D>& loop) noexcept {
    const std::size_t n = loop.size();
    double best = 0.0;
    bool any = false;
    std::vector<Point2D> hull;
    std::size_t right = 0;
    const bool use_hull = n > 64;
    if (use_hull) {
        std::size_t lower_size = 0;
        hull = convex_hull(loop, lower_size);
        right = lower_size > 0 ? lower_size - 1 : 0;
        if (right >= hull.size() && !hull.empty()) {
            right = hull.size() - 1;
        }
    }
    for (std::size_t i = 0; i < n; ++i) {
        const Point2D& a = loop[i];
        const Point2D& b = loop[(i + 1) % n];
        const Point2D dir = b - a;
        const double len = dir.length();
        if (!(len > 0.0)) {
            continue;
        }
        const double reach =
            use_hull ? hull_reach(hull, right, a, dir, len) : edge_reach_scan(loop, a, dir, len);
        if (!any || reach < best) {
            best = reach;
            any = true;
        }
    }
    return any ? best : 0.0;
}

// One ulp of the largest absolute coordinate on the loop. That is the
// rounding of storing a translated vertex inside the envelope. A loop
// at the origin has an ulp far below GEOMETRIC_EPS.
[[nodiscard]] inline double placement_ulp(const std::vector<Point2D>& loop) noexcept {
    double max_abs = 0.0;
    for (const Point2D& v : loop) {
        max_abs = std::max(max_abs, std::abs(v.x));
        max_abs = std::max(max_abs, std::abs(v.y));
    }
    if (!(max_abs > 0.0) || !std::isfinite(max_abs)) {
        return 0.0;
    }
    return std::ldexp(std::numeric_limits<double>::epsilon(), std::ilogb(max_abs));
}

// Closed cut: exactly 2*GEOMETRIC_EPS plus one ulp is thin.
[[nodiscard]] inline bool thinner_than_width_cut(const std::vector<Point2D>& loop) noexcept {
    const double cut = 2.0 * policy::GEOMETRIC_EPS + placement_ulp(loop);
    return !(loop_width(loop) > cut);
}

} // namespace nscad::kernel::detail
