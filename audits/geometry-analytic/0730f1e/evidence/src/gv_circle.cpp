#include "nscad/geometry.hpp"
#include "nscad/policy.hpp"

#include <cmath>
#include <cstdio>
#include <limits>

namespace {
void show(const char* tag, int ok, int count, const nscad::kernel::Point2D& a, const nscad::kernel::Point2D& b) {
    std::printf("%s %d %d %.17g %.17g %.17g %.17g\n", tag, ok, count, a.x, a.y, b.x, b.y);
}
}  // namespace

int main() {
    using nscad::kernel::Geometry;
    using nscad::kernel::Point2D;
    const double nan = std::numeric_limits<double>::quiet_NaN();

    // Unit circles.
    {
        Point2D i1{7.25, -7.25}, i2{7.25, -7.25};
        int count = 99;
        const bool ok = Geometry::intersect_circle_circle(Point2D{0.0, 0.0}, 1.0, Point2D{1.0, 0.0}, 1.0, i1, i2, count);
        show("CC_UNIT", ok ? 1 : 0, count, i1, i2);
    }
    // Near-tangent pair: distance nextafter(2e8, 0), radii 1e8.
    const double d = std::nextafter(2e8, 0.0);
    {
        Point2D i1{7.25, -7.25}, i2{7.25, -7.25};
        int count = 99;
        const bool ok = Geometry::intersect_circle_circle(Point2D{0.0, 0.0}, 1e8, Point2D{d, 0.0}, 1e8, i1, i2, count);
        show("CC_NEARTAN", ok ? 1 : 0, count, i1, i2);
    }
    // Sibling line-circle form on the matching near-tangent chord line.
    {
        const double x = 0.5 * d;
        Point2D i1{7.25, -7.25}, i2{7.25, -7.25};
        int count = 99;
        const bool ok = Geometry::intersect_line_circle(Point2D{x, -1e8}, Point2D{x, 1e8}, Point2D{0.0, 0.0}, 1e8, i1, i2, count);
        show("LC_NEARTAN", ok ? 1 : 0, count, i1, i2);
    }
    // Separated pair at distance 199999999.
    {
        Point2D i1{7.25, -7.25}, i2{7.25, -7.25};
        int count = 99;
        const bool ok = Geometry::intersect_circle_circle(Point2D{0.0, 0.0}, 1e8, Point2D{199999999.0, 0.0}, 1e8, i1, i2, count);
        show("CC_SEP", ok ? 1 : 0, count, i1, i2);
    }
    // Negative radius: points preserved, count cleared.
    {
        Point2D i1{7.25, -7.25}, i2{7.25, -7.25};
        int count = 99;
        const bool ok = Geometry::intersect_circle_circle(Point2D{0.0, 0.0}, -1.0, Point2D{1.0, 0.0}, 1.0, i1, i2, count);
        show("CC_NEG_R", ok ? 1 : 0, count, i1, i2);
    }
    // Non-finite centre: points preserved, count cleared.
    {
        Point2D i1{7.25, -7.25}, i2{7.25, -7.25};
        int count = 99;
        const bool ok = Geometry::intersect_circle_circle(Point2D{nan, nan}, 1.0, Point2D{1.0, 0.0}, 1.0, i1, i2, count);
        show("CC_NAN_C", ok ? 1 : 0, count, i1, i2);
    }
    // Line-circle early reject keeps the points and clears the count.
    {
        Point2D i1{7.25, -7.25}, i2{7.25, -7.25};
        int count = 99;
        const bool ok = Geometry::intersect_line_circle(Point2D{nan, 0.0}, Point2D{1.0, 0.0}, Point2D{0.0, 0.0}, 1.0, i1, i2, count);
        show("LC_NAN_P1", ok ? 1 : 0, count, i1, i2);
    }
    return 0;
}
