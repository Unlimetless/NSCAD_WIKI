// Verifier probe: signed_area and angle of ga-angle-clip-offset (independent driver, this session).
#include "nscad/geometry.hpp"
#include "nscad/policy.hpp"

#include <cmath>
#include <cstdio>
#include <limits>
#include <vector>

using nscad::kernel::Geometry;
using nscad::kernel::Point2D;
using nscad::kernel::Polygon2D;
using nscad::kernel::policy::MAX_COORDINATE;

namespace {

double keep(double x) {
    volatile double slot = x;
    return slot;
}

Point2D mkpt(double x, double y) {
    return Point2D{keep(x), keep(y)};
}

void show(const char* key, double v) {
    std::printf(" %s=", key);
    if (std::isnan(v)) {
        std::fputs("nan", stdout);
    } else if (std::isinf(v)) {
        std::fputs(v > 0.0 ? "+inf" : "-inf", stdout);
    } else if (v <= 0.0 && v >= 0.0 && std::signbit(v)) {
        std::fputs("-0", stdout);
    } else {
        std::printf("%.17g", v);
    }
}

void showi(const char* key, int v) {
    std::printf(" %s=%d", key, v);
}

} // namespace

int main() {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double pinf = std::numeric_limits<double>::infinity();
    const double env = keep(MAX_COORDINATE);

    const std::vector<Point2D> rect_ccw = {mkpt(0.0, 0.0), mkpt(2.0, 0.0), mkpt(2.0, 5.0), mkpt(0.0, 5.0)};
    const std::vector<Point2D> rect_cw = {mkpt(0.0, 0.0), mkpt(0.0, 5.0), mkpt(2.0, 5.0), mkpt(2.0, 0.0)};
    const std::vector<Point2D> tri = {mkpt(1.0, 1.0), mkpt(5.0, 1.0), mkpt(1.0, 4.0)};
    const std::vector<Point2D> envelope = {mkpt(-env, -env), mkpt(env, -env), mkpt(env, env), mkpt(-env, env)};
    const std::vector<Point2D> span2 = {mkpt(0.0, 0.0), mkpt(4.0, 3.0)};
    const std::vector<Point2D> ring_nan = {mkpt(0.0, 0.0), mkpt(4.0, nan), mkpt(0.0, 3.0)};
    const Polygon2D poly_nan(ring_nan);
    std::fputs("A1", stdout);
    show("rect_ccw", Geometry::signed_area(rect_ccw));
    show("rect_cw", Geometry::signed_area(rect_cw));
    show("tri", Geometry::signed_area(tri));
    show("envelope", Geometry::signed_area(envelope));
    show("span2", Geometry::signed_area(span2));
    show("ring_nan", Geometry::signed_area(ring_nan));
    show("poly_nan", poly_nan.signed_area());
    std::fputc(10, stdout);

    const Point2D origin = mkpt(0.0, 0.0);
    std::fputs("A2", stdout);
    show("east", Geometry::angle(origin, mkpt(1.0, 0.0)));
    show("north", Geometry::angle(origin, mkpt(0.0, 1.0)));
    show("west", Geometry::angle(origin, mkpt(-1.0, 0.0)));
    show("south", Geometry::angle(origin, mkpt(0.0, -1.0)));
    show("coincide", Geometry::angle(mkpt(1.0, 1.0), mkpt(1.0, 1.0)));
    show("from_nan", Geometry::angle(mkpt(nan, 0.0), mkpt(1.0, 0.0)));
    show("from_pinf", Geometry::angle(mkpt(pinf, 0.0), mkpt(1.0, 0.0)));
    showi("arc_nan", Geometry::is_angle_on_arc(keep(nan), keep(0.0), keep(3.1415926535897931)) ? 1 : 0);
    showi("arc_half", Geometry::is_angle_on_arc(keep(0.5), keep(0.0), keep(3.1415926535897931)) ? 1 : 0);
    std::fputc(10, stdout);

    return 0;
}