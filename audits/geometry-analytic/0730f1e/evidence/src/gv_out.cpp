#include "nscad/geometry.hpp"
#include "nscad/policy.hpp"

#include <cstdio>
#include <limits>

namespace {
void row(const char* tag, int ok, int count, const nscad::kernel::Point2D& a, const nscad::kernel::Point2D& b) {
    std::printf("%s %d %d %.17g %.17g %.17g %.17g\n", tag, ok, count, a.x, a.y, b.x, b.y);
}
}  // namespace

int main() {
    using nscad::kernel::Geometry;
    using nscad::kernel::Point2D;
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double inf = std::numeric_limits<double>::infinity();

    // intersect_line_circle reject paths: points preserved, count cleared.
    {
        Point2D i1{7.25, -7.25}, i2{7.25, -7.25};
        int count = 99;
        const bool ok = Geometry::intersect_line_circle(Point2D{0.0, 0.0}, Point2D{1.0, 0.0}, Point2D{0.5, 0.0}, -1.0, i1, i2, count);
        row("LC_NEG_R", ok ? 1 : 0, count, i1, i2);
        Point2D j1{7.25, -7.25}, j2{7.25, -7.25};
        int count2 = 99;
        const bool ok2 = Geometry::intersect_line_circle(Point2D{0.0, 0.0}, Point2D{1.0, 0.0}, Point2D{0.5, 0.0}, nan, j1, j2, count2);
        row("LC_NAN_R", ok2 ? 1 : 0, count2, j1, j2);
        Point2D k1{7.25, -7.25}, k2{7.25, -7.25};
        int count3 = 99;
        const bool ok3 = Geometry::intersect_line_circle(Point2D{0.0, 0.0}, Point2D{1.0, 0.0}, Point2D{0.5, 0.0}, inf, k1, k2, count3);
        row("LC_INF_R", ok3 ? 1 : 0, count3, k1, k2);
    }
    // intersect_line_arc full reject: both hits off the arc.
    {
        Point2D i1{7.25, -7.25}, i2{7.25, -7.25};
        int count = 99;
        const bool ok = Geometry::intersect_line_arc(Point2D{-2.0, 0.9}, Point2D{2.0, 0.9}, Point2D{0.0, 0.0}, 1.0,
                                                    0.0, 0.78539816339744828, i1, i2, count);
        row("LA_REJECT", ok ? 1 : 0, count, i1, i2);
        Point2D j1{7.25, -7.25}, j2{7.25, -7.25};
        int count2 = 99;
        const bool ok2 = Geometry::intersect_line_arc(Point2D{nan, 0.9}, Point2D{2.0, 0.9}, Point2D{0.0, 0.0}, 1.0,
                                                     0.0, 0.78539816339744828, j1, j2, count2);
        row("LA_NAN_LINE", ok2 ? 1 : 0, count2, j1, j2);
        Point2D k1{7.25, -7.25}, k2{7.25, -7.25};
        int count3 = 99;
        const bool ok3 = Geometry::intersect_line_arc(Point2D{-2.0, 0.9}, Point2D{2.0, 0.9}, Point2D{0.0, 0.0}, 1.0,
                                                     0.0, 3.1415926535897931, k1, k2, count3);
        row("LA_ONE_HIT", ok3 ? 1 : 0, count3, k1, k2);
    }
    return 0;
}
