// Extra C5 cases: p3 or p4 at DBL_MAX with a long second segment.
#include "nscad/geometry.hpp"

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

void print_b(const char* key, bool v) {
    std::printf(" %s=%d", key, v ? 1 : 0);
}

bool ov(const Point2D& p1, const Point2D& p2, const Point2D& p3, const Point2D& p4) {
    const bool r = Geometry::segments_overlap(p1, p2, p3, p4);
    g_sink = r ? 1.0 : 0.0;
    return r;
}

}  // namespace

int main() {
    const double dmax = std::numeric_limits<double>::max();
    const bool p3_far = ov(V(-1.0, 0.0), V(1.0, 0.0), V(dmax, 0.0), V(0.0, 0.0));
    const bool p3_half = ov(V(dmax * 0.5, 0.0), V(dmax * 0.5 + 1.0, 0.0), V(dmax, 0.0), V(-1.0, 0.0));
    const bool p4_half = ov(V(dmax * 0.5, 0.0), V(dmax * 0.5 + 1.0, 0.0), V(-1.0, 0.0), V(dmax, 0.0));
    std::printf("CELL F07.p3.C5");
    print_b("p3_dmax_to_0", p3_far);
    print_b("p3_dmax_half", p3_half);
    std::printf("\n");
    std::printf("CELL F07.p4.C5");
    print_b("p4_dmax_half", p4_half);
    std::printf("\n");
    return 0;
}
