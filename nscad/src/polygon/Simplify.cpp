// NSCAD 2D CAD Kernel - Douglas-Peucker LOD Implementation
// Iterative stack-based vertex reduction: no recursion (deep-input safe),
// deterministic, input order preserved. Pure math - Point2D + standard
// containers only; zero database coupling.
#include "nscad/simplify.hpp"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <utility>
#include <vector>

namespace nscad::kernel {

namespace {

// True when every coordinate of the point is finite.
[[nodiscard]] bool all_finite(std::span<const Point2D> pts) noexcept {
    for (const auto& p : pts) {
        if (!std::isfinite(p.x) || !std::isfinite(p.y)) {
            return false;
        }
    }
    return true;
}

// True distance from `pt` to the SEGMENT (a -> b), not to the infinite line
// through it: the projection parameter t is clamped to [0, 1], so a point
// beyond an endpoint measures to that endpoint. A degenerate segment
// (|b - a| == 0) falls back to the point-to-point distance |p - a|.
[[nodiscard]] double chord_distance(const Point2D& pt, const Point2D& a,
                                    const Point2D& b) noexcept {
    const double dx = b.x - a.x;
    const double dy = b.y - a.y;
    const double len_sq = dx * dx + dy * dy;
    if (len_sq <= 0.0) {
        const double ex = pt.x - a.x;
        const double ey = pt.y - a.y;
        return std::sqrt(ex * ex + ey * ey);
    }
    // Projection parameter of `pt` onto the segment direction.
    const double t = ((pt.x - a.x) * dx + (pt.y - a.y) * dy) / len_sq;
    if (t < 0.0) {
        // Projection falls before `a`: closest point is the endpoint `a`.
        const double ex = pt.x - a.x;
        const double ey = pt.y - a.y;
        return std::sqrt(ex * ex + ey * ey);
    }
    if (t > 1.0) {
        // Projection falls beyond `b`: closest point is the endpoint `b`.
        const double ex = pt.x - b.x;
        const double ey = pt.y - b.y;
        return std::sqrt(ex * ex + ey * ey);
    }
    // Projection falls inside the segment: perpendicular height.
    const double cross = (pt.x - a.x) * dy - (pt.y - a.y) * dx;
    return std::abs(cross) / std::sqrt(len_sq);
}

} // namespace

SimplifyResult simplify_dp(std::span<const Point2D> pts, double epsilon) noexcept {
    // Input rails: an invalid epsilon or a non-finite coordinate is
    // reported instead of producing a silently wrong point list.
    if (!std::isfinite(epsilon) || epsilon < 0.0) {
        SimplifyResult res;
        res.error = KernelError::InvalidTolerance;
        return res;
    }
    if (!all_finite(pts)) {
        SimplifyResult res;
        res.error = KernelError::InvalidCoordinates;
        return res;
    }

    const std::size_t n = pts.size();
    if (n <= 2) {
        SimplifyResult res;
        res.points.assign(pts.begin(), pts.end());
        return res;
    }
    const double eps = epsilon;

    std::vector<bool> keep(n, false);
    keep.front() = true;
    keep.back() = true;

    // Explicit LIFO stack of (first, last) index ranges: iterative DP,
    // immune to deep-input stack overflow.
    std::vector<std::pair<std::size_t, std::size_t>> pending;
    pending.emplace_back(0, n - 1);

    while (!pending.empty()) {
        const auto [first, last] = pending.back();
        pending.pop_back();
        if (last <= first + 1) {
            continue; // Adjacent anchors - no interior to consider.
        }
        std::size_t best = first;
        double best_dist = -1.0;
        for (std::size_t i = first + 1; i < last; ++i) {
            const double d = chord_distance(pts[i], pts[first], pts[last]);
            if (d > best_dist) {
                best_dist = d;
                best = i;
            }
        }
        if (best_dist > eps) {
            keep[best] = true;
            pending.emplace_back(first, best);
            pending.emplace_back(best, last);
        }
    }

    SimplifyResult res;
    res.points.reserve(n);
    for (std::size_t i = 0; i < n; ++i) {
        if (keep[i]) {
            res.points.push_back(pts[i]);
        }
    }
    return res;
}

SimplifyResult simplify_dp_closed(std::span<const Point2D> ring, double epsilon) noexcept {
    // Same input rails as simplify_dp.
    if (!std::isfinite(epsilon) || epsilon < 0.0) {
        SimplifyResult res;
        res.error = KernelError::InvalidTolerance;
        return res;
    }
    if (!all_finite(ring)) {
        SimplifyResult res;
        res.error = KernelError::InvalidCoordinates;
        return res;
    }

    const std::size_t n = ring.size();
    if (n <= 3) {
        SimplifyResult res; // Minimal ring: keep verbatim.
        res.points.assign(ring.begin(), ring.end());
        return res;
    }

    // Anchor split: vertex 0 and the vertex farthest from it. Simplifying
    // both open chains avoids the single-anchor bias that skews closed
    // shapes toward one side.
    std::size_t far = 1;
    double far_dist = -1.0;
    for (std::size_t i = 1; i < n; ++i) {
        const double dx = ring[i].x - ring[0].x;
        const double dy = ring[i].y - ring[0].y;
        const double dist_sq = dx * dx + dy * dy;
        if (dist_sq > far_dist) {
            far_dist = dist_sq;
            far = i;
        }
    }

    // Chain B = ring[far..n-1] wrapped back to ring[0] (ring closure).
    std::vector<Point2D> chain_b(ring.begin() + static_cast<std::ptrdiff_t>(far), ring.end());
    chain_b.push_back(ring[0]);

    const SimplifyResult kept_a =
        simplify_dp(std::span<const Point2D>(ring.data(), far + 1), epsilon);
    const SimplifyResult kept_b = simplify_dp(chain_b, epsilon);

    // Ring order: kept_a covers [0..far]; kept_b's interior (excluding the
    // shared anchor `far` and the trailing wrap vertex 0) covers (far..n-1].
    SimplifyResult res;
    res.points.reserve(kept_a.points.size() + kept_b.points.size());
    res.points.insert(res.points.end(), kept_a.points.begin(), kept_a.points.end());
    for (std::size_t i = 1; i + 1 < kept_b.points.size(); ++i) {
        res.points.push_back(kept_b.points[i]);
    }

    // A simplified ring that no longer spans an area (fewer than three
    // vertices) is not a polygon: report it instead of handing back a
    // degenerate shape the caller cannot tessellate.
    if (res.points.size() < 3) {
        SimplifyResult degenerate;
        degenerate.error = KernelError::DegeneratePolygon;
        return degenerate;
    }
    return res;
}

} // namespace nscad::kernel
