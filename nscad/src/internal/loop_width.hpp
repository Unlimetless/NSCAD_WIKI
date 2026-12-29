// NSCAD 2D CAD Kernel - width of one closed loop.
//
// The minimum, over the loop's edges, of the maximum perpendicular
// distance from that edge's line to a vertex. Distances are
// (p - a) cross (b - a) / |b - a|, so a translation cancels.
// Shared by Polygon2D::validate and the boolean thin-loop drop.
// The arithmetic is the boolean original. A second formula is not
// written here.
#pragma once

#include "nscad/geometry.hpp"
#include "nscad/precision.hpp"
#include <algorithm>
#include <cmath>
#include <limits>
#include <vector>

namespace nscad::kernel::detail {

// A loop with no positive-length edge has width 0.
[[nodiscard]] inline double loop_width(const std::vector<Point2D>& loop) noexcept {
    const std::size_t n = loop.size();
    double best = 0.0;
    bool any = false;
    for (std::size_t i = 0; i < n; ++i) {
        const Point2D& a = loop[i];
        const Point2D& b = loop[(i + 1) % n];
        const Point2D dir = b - a;
        const double len = dir.length();
        if (!(len > 0.0)) {
            continue;
        }
        double reach = 0.0;
        for (const Point2D& p : loop) {
            const double dist = std::abs((p - a).cross(dir)) / len;
            if (dist > reach) {
                reach = dist;
            }
        }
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
