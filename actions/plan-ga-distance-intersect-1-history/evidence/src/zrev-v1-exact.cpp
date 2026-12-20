#include "nscad/geometry.hpp"
#include <cmath>
#include <cstdint>
#include <cstdio>

using namespace nscad::kernel;

// Independent exact closed-form check using exact integer rational arithmetic
// for orthogonal projections onto axis-aligned integer segments.
struct ExactFoot {
    std::int64_t num_x;
    std::int64_t den;
    std::int64_t y;
};

static ExactFoot exact_horiz_foot(std::int64_t qx, std::int64_t ax, std::int64_t bx, std::int64_t y0) {
    // Segment [(ax, y0), (bx, y0)] with ax < bx:
    // Orthogonal projection of (qx, qy) onto horizontal segment has x = clamp(qx, ax, bx), y = y0.
    std::int64_t cx = qx;
    if (cx < ax) cx = ax;
    if (cx > bx) cx = bx;
    return ExactFoot{cx, 1, y0};
}

int main() {
    // Case 1: interior foot of (5, 10) on (0, 0)-(10, 0) -> exact (5, 0), dist = 10
    const ExactFoot f1 = exact_horiz_foot(5, 0, 10, 0);
    const Point2D m1 = Geometry::closest_point_on_segment({5.0, 10.0}, {0.0, 0.0}, {10.0, 0.0});
    const double d1 = Geometry::distance_to_segment({5.0, 10.0}, {0.0, 0.0}, {10.0, 0.0});
    const double e1x = static_cast<double>(f1.num_x) / static_cast<double>(f1.den);
    const double e1y = static_cast<double>(f1.y);
    std::printf("exact_cp_interior x=%.17g y=%.17g ref_x=%.17g ref_y=%.17g abs_x=%.17g abs_y=%.17g\n",
                m1.x, m1.y, e1x, e1y, std::abs(m1.x - e1x), std::abs(m1.y - e1y));
    std::printf("exact_ds_interior d=%.17g ref=10 abs=%.17g\n", d1, std::abs(d1 - 10.0));

    // Case 2: clamped before-start foot of (-1, 5) on (0, 0)-(10, 0) -> exact (0, 0)
    const ExactFoot f2 = exact_horiz_foot(-1, 0, 10, 0);
    const Point2D m2 = Geometry::closest_point_on_segment({-1.0, 5.0}, {0.0, 0.0}, {10.0, 0.0});
    const double e2x = static_cast<double>(f2.num_x);
    const double e2y = static_cast<double>(f2.y);
    std::printf("exact_cp_before x=%.17g y=%.17g ref_x=%.17g ref_y=%.17g abs_x=%.17g abs_y=%.17g\n",
                m2.x, m2.y, e2x, e2y, std::abs(m2.x - e2x), std::abs(m2.y - e2y));

    // Case 3: before-end distance of (-3, 4) to (0, 0)-(4, 0): foot=(0,0), dist^2 = (-3)^2 + 4^2 = 25 = 5^2
    const ExactFoot f3 = exact_horiz_foot(-3, 0, 4, 0);
    const std::int64_t dx3 = -3 - f3.num_x;
    const std::int64_t dy3 = 4 - f3.y;
    const std::int64_t dist3_sq = dx3 * dx3 + dy3 * dy3;
    const std::int64_t ref3 = 5;
    const double d3 = Geometry::distance_to_segment({-3.0, 4.0}, {0.0, 0.0}, {4.0, 0.0});
    std::printf("exact_ds_before d=%.17g ref=%lld ref_sq=%lld dist_sq=%lld abs=%.17g\n",
                d3, static_cast<long long>(ref3), static_cast<long long>(ref3 * ref3),
                static_cast<long long>(dist3_sq), std::abs(d3 - static_cast<double>(ref3)));

    // Case 4: envelope foot of (0, 1) on (-1e8, 0)-(1e8, 0) -> exact (0, 0)
    const ExactFoot f4 = exact_horiz_foot(0, -100000000, 100000000, 0);
    const Point2D m4 = Geometry::closest_point_on_segment({0.0, 1.0}, {-100000000.0, 0.0}, {100000000.0, 0.0});
    std::printf("exact_cp_env x=%.17g y=%.17g ref_x=%lld ref_y=%lld abs_x=%.17g abs_y=%.17g\n",
                m4.x, m4.y, static_cast<long long>(f4.num_x), static_cast<long long>(f4.y),
                std::abs(m4.x - static_cast<double>(f4.num_x)),
                std::abs(m4.y - static_cast<double>(f4.y)));
    return 0;
}
