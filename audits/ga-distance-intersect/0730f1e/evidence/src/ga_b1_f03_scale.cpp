// Extra scale-end measurements for closest_point_on_segment C5 cells.
#include "nscad/geometry.hpp"
#include "nscad/policy.hpp"

#include <cmath>
#include <cstdio>
#include <limits>

namespace {

using nscad::kernel::Geometry;
using nscad::kernel::Point2D;

volatile double g_sink = 0.0;

Point2D V(double x, double y) {
    volatile double vx = x;
    volatile double vy = y;
    return Point2D{vx, vy};
}

void print_d(const char* key, double v) {
    if (std::isnan(v)) {
        std::printf(" %s=nan", key);
    } else if (std::isinf(v)) {
        std::printf(" %s=%sinf", key, std::signbit(v) ? "-" : "+");
    } else {
        std::printf(" %s=%a", key, v);
    }
}

void print_p(const char* key, const Point2D& p) {
    char kx[32];
    char ky[32];
    std::snprintf(kx, sizeof(kx), "%s_x", key);
    std::snprintf(ky, sizeof(ky), "%s_y", key);
    print_d(kx, p.x);
    print_d(ky, p.y);
}

Point2D closest_of(const Point2D& pt, const Point2D& a, const Point2D& b) {
    const Point2D r = Geometry::closest_point_on_segment(pt, a, b);
    g_sink = r.x + r.y;
    return r;
}

}  // namespace

int main() {
    const double maxc = nscad::kernel::policy::MAX_COORDINATE;
    const double dmin = std::numeric_limits<double>::min();
    const double two_dmin = dmin * 2.0;
    const double dmax = std::numeric_limits<double>::max();

    std::printf("CELL F03.pt.C5");
    print_p("maxc", closest_of(V(maxc, 1.0), V(-maxc, 0.0), V(maxc, 0.0)));
    print_p("dmin_on_unit", closest_of(V(dmin, 1.0), V(0.0, 0.0), V(1.0, 0.0)));
    print_p("dmax_x", closest_of(V(dmax, 1.0), V(0.0, 0.0), V(1.0, 0.0)));
    std::printf("\n");

    std::printf("CELL F03.seg_a.C5");
    print_p("maxc", closest_of(V(0.0, 1.0), V(-maxc, 0.0), V(maxc, 0.0)));
    print_p("tiny_seg", closest_of(V(dmin, 1.0), V(0.0, 0.0), V(two_dmin, 0.0)));
    std::printf("\n");

    std::printf("CELL F03.seg_b.C5");
    print_p("maxc", closest_of(V(0.0, 1.0), V(-maxc, 0.0), V(maxc, 0.0)));
    print_p("tiny_seg", closest_of(V(dmin, 1.0), V(0.0, 0.0), V(two_dmin, 0.0)));
    std::printf("\n");

    return 0;
}
