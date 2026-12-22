// Follow-up measurements for clip_line_to_box scale-end overflow.
#include "nscad/geometry.hpp"

#include <cmath>
#include <cstdio>
#include <limits>

using nscad::kernel::Bounds2D;
using nscad::kernel::Geometry;
using nscad::kernel::Point2D;

static volatile double g_sink = 0.0;

static double vd(double x) {
    volatile double v = x;
    return v;
}

static Point2D vp(double x, double y) {
    return Point2D{vd(x), vd(y)};
}

static const char* fmt(double x, char* buf, std::size_t n) {
    if (std::isnan(x)) {
        std::snprintf(buf, n, "nan");
    } else if (std::isinf(x)) {
        std::snprintf(buf, n, x > 0.0 ? "+inf" : "-inf");
    } else {
        std::snprintf(buf, n, "%.17g", x);
    }
    return buf;
}

static Bounds2D box_of(double xmin, double ymin, double xmax, double ymax) {
    Bounds2D b;
    b.min_pt = vp(xmin, ymin);
    b.max_pt = vp(xmax, ymax);
    b.empty = false;
    return b;
}

int main() {
    const double dmax = std::numeric_limits<double>::max();
    const double pz = 0.0;
    const double nz = -0.0;
    char b0[64], b1[64], b2[64], b3[64];

    const Bounds2D unit = box_of(-1, -1, 1, 1);
    Geometry::ClipLineResult r2 = Geometry::clip_line_to_box(vp(0, 0), vp(dmax, 0), unit);
    g_sink = r2.enter.x;
    std::printf("CELL F04.p2.C5 dmax_hit=%d dmax_out_enter_x=%s dmax_out_exit_x=%s dmax_out_enter_y=%s dmax_out_exit_y=%s\n",
                r2.intersects ? 1 : 0,
                fmt(r2.enter.x, b0, sizeof b0), fmt(r2.exit.x, b1, sizeof b1),
                fmt(r2.enter.y, b2, sizeof b2), fmt(r2.exit.y, b3, sizeof b3));

    Geometry::ClipLineResult r1 = Geometry::clip_line_to_box(vp(-dmax, 0), vp(dmax, 0), unit);
    g_sink = r1.enter.x;
    std::printf("EXTRA p1_dmax_hit=%d enter_x=%s exit_x=%s enter_y=%s exit_y=%s finite_enter=%d finite_exit=%d\n",
                r1.intersects ? 1 : 0,
                fmt(r1.enter.x, b0, sizeof b0), fmt(r1.exit.x, b1, sizeof b1),
                fmt(r1.enter.y, b2, sizeof b2), fmt(r1.exit.y, b3, sizeof b3),
                (std::isfinite(r1.enter.x) && std::isfinite(r1.enter.y)) ? 1 : 0,
                (std::isfinite(r1.exit.x) && std::isfinite(r1.exit.y)) ? 1 : 0);

    Geometry::ClipLineResult rzp = Geometry::clip_line_to_box(vp(-1, 5), vp(11, pz), box_of(0, 0, 10, 10));
    Geometry::ClipLineResult rzn = Geometry::clip_line_to_box(vp(-1, 5), vp(11, nz), box_of(0, 0, 10, 10));
    std::printf("EXTRA p2_y_posz_hit=%d p2_y_negz_hit=%d p2_y_posz_exit_y=%s p2_y_negz_exit_y=%s\n",
                rzp.intersects ? 1 : 0, rzn.intersects ? 1 : 0,
                fmt(rzp.exit.y, b0, sizeof b0), fmt(rzn.exit.y, b1, sizeof b1));

    Geometry::ClipLineResult rbox = Geometry::clip_line_to_box(vp(-1, 0), vp(1, 0), box_of(-dmax, -1, dmax, 1));
    std::printf("EXTRA box_dmax_hit=%d enter_x=%s exit_x=%s\n",
                rbox.intersects ? 1 : 0,
                fmt(rbox.enter.x, b0, sizeof b0), fmt(rbox.exit.x, b1, sizeof b1));

    return 0;
}
