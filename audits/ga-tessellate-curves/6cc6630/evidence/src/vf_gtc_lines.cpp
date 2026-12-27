// Verifier probe, unit ga-tessellate-curves: the out-of-unit sibling
// Geometry::intersect_lines on the same overflow and NaN inputs that mutate
// out_i1 in intersect_line_circle and intersect_circle_circle.
// Written by the Phase 2 verifier; it shares no source with the internal auditor.
#include "nscad/geometry.hpp"

#include <cmath>
#include <cstdio>
#include <limits>

using nscad::kernel::Geometry;
using nscad::kernel::Point2D;

namespace {

volatile double g_hold = 0.0;

double rd(double v) {
    volatile double t = v;
    g_hold = t;
    return t;
}

Point2D mk(double x, double y) { return Point2D{rd(x), rd(y)}; }

void put(const char* key, double v) {
    if (std::isnan(v)) {
        std::printf(" %s=nan", key);
        return;
    }
    if (std::isinf(v)) {
        std::printf(" %s=%cinf", key, v > 0.0 ? '+' : '-');
        return;
    }
    std::printf(" %s=%.17g", key, v);
}

void emit(const char* tag, const Point2D& p1, const Point2D& p2, const Point2D& p3,
          const Point2D& p4) {
    Point2D hit = mk(7.0, 7.0);
    const bool ok = Geometry::intersect_lines(p1, p2, p3, p4, hit);
    std::printf("%s ok=%d", tag, ok ? 1 : 0);
    put("hitx", hit.x);
    put("hity", hit.y);
    std::printf("\n");
}

}  // namespace

int main() {
    const double qnan = std::numeric_limits<double>::quiet_NaN();
    const double dmax = std::numeric_limits<double>::max();

    std::printf("L1 Geometry::intersect_lines on the sibling contrast inputs\n");
    emit("il_finite", mk(-2.0, 0.0), mk(2.0, 0.0), mk(0.0, -2.0), mk(0.0, 2.0));
    emit("il_nan_p1", mk(qnan, 0.0), mk(2.0, 0.0), mk(0.0, -2.0), mk(0.0, 2.0));
    emit("il_dmax", mk(-dmax, 0.0), mk(dmax, 0.0), mk(0.0, -2.0), mk(0.0, 2.0));

    g_hold = 0.0;
    return 0;
}
