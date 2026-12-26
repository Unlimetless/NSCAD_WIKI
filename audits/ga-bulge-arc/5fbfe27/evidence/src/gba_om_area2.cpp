// Stable independent segment area: sector minus triangle via atan2.
#include "nscad/geometry.hpp"

#include <cmath>
#include <cstdio>

using nscad::kernel::Geometry;
using nscad::kernel::Point2D;

namespace {

volatile double g_sink = 0.0;

double vol(double x) {
    volatile double v = x;
    return v;
}

Point2D pt(double x, double y) { return Point2D{vol(x), vol(y)}; }

double closed_segment_area(Point2D p1, Point2D p2, double bulge) {
    const double dx = p2.x - p1.x;
    const double dy = p2.y - p1.y;
    const double c = std::sqrt(dx * dx + dy * dy);
    if (!(c > 0.0) || (!(bulge > 0.0) && !(bulge < 0.0))) {
        return 0.0;
    }
    const double h = 0.5 * std::fabs(bulge) * c;
    const double r = ((0.5 * c) * (0.5 * c) + h * h) / (2.0 * h);
    const double half = 0.5 * c;
    double area = 0.0;
    if (h <= r) {
        const double d = r - h;
        area = r * r * std::atan2(half, d) - half * d;
    } else {
        const double d = h - r;
        area = r * r * (std::acos(-1.0) - std::atan2(half, d)) + half * d;
    }
    return bulge > 0.0 ? area : -area;
}

void dump_area(const char* id, Point2D p1, Point2D p2, double bulge) {
    const double kernel = Geometry::bulge_segment_area(p1, p2, bulge);
    const double closed = closed_segment_area(p1, p2, bulge);
    std::printf("AREA %s kernel=%.17g closed=%.17g abs=%.17g\n", id, kernel, closed,
                std::fabs(kernel - closed));
    g_sink = g_sink + kernel + closed;
}

}  // namespace

int main() {
    dump_area("unit_semi", pt(0.0, 0.0), pt(2.0, 0.0), vol(1.0));
    dump_area("half", pt(0.0, 0.0), pt(2.0, 0.0), vol(0.5));
    dump_area("quarter", pt(0.0, 0.0), pt(2.0, 0.0), vol(0.41421356237309503));
    dump_area("above_eps", pt(0.0, 0.0), pt(2.0, 0.0), vol(2.0e-6));
    dump_area("envelope", pt(-1.0e8, 0.0), pt(1.0e8, 0.0), vol(1.0));
    std::printf("SINK %.17g\n", g_sink);
    return 0;
}
