// Probe-matrix batch 2 scale-end follow-up for F04 and F05.
#include "nscad/geometry.hpp"
#include "nscad/policy.hpp"

#include <cmath>
#include <cstdio>
#include <limits>

namespace {

using nscad::kernel::Geometry;
using nscad::kernel::Point2D;
using nscad::kernel::policy::MAX_COORDINATE;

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
    char kx[40];
    char ky[40];
    std::snprintf(kx, sizeof(kx), "%s_x", key);
    std::snprintf(ky, sizeof(ky), "%s_y", key);
    print_d(kx, p.x);
    print_d(ky, p.y);
}

void print_b(const char* key, bool v) {
    std::printf(" %s=%d", key, v ? 1 : 0);
}

double dts(const Point2D& pt, const Point2D& a, const Point2D& b) {
    const double r = Geometry::distance_to_segment(pt, a, b);
    g_sink = r;
    return r;
}

bool ilines(const Point2D& p1, const Point2D& p2, const Point2D& p3, const Point2D& p4,
            Point2D& out) {
    const bool r = Geometry::intersect_lines(p1, p2, p3, p4, out);
    g_sink = out.x + out.y;
    return r;
}

}  // namespace

int main() {
    const double maxc = MAX_COORDINATE;
    const double dmax = std::numeric_limits<double>::max();
    const double dmin = std::numeric_limits<double>::min();
    const double denorm = std::numeric_limits<double>::denorm_min();
    const Point2D origin = V(0.0, 0.0);

    {
        std::printf("CELL F04.pt.C5");
        print_d("maxc", dts(V(0.0, maxc), V(-maxc, 0.0), V(maxc, 0.0)));
        print_d("dmax", dts(V(dmax, 0.0), origin, V(1.0, 0.0)));
        print_d("dmin_on_unit", dts(V(dmin, 1.0), origin, V(1.0, 0.0)));
        print_d("denorm_on_unit", dts(V(denorm, 1.0), origin, V(1.0, 0.0)));
        print_d("tiny_pt", dts(V(dmin, dmin), origin, V(1.0, 0.0)));
        std::printf("\n");
    }
    {
        std::printf("CELL F04.seg_a.C5");
        print_d("maxc", dts(V(0.0, 1.0), V(-maxc, 0.0), V(maxc, 0.0)));
        print_d("dmax_end", dts(V(0.0, 1.0), V(dmax, 0.0), V(1.0, 0.0)));
        print_d("tiny_seg_dmin", dts(V(0.0, 1.0), origin, V(dmin, 0.0)));
        print_d("tiny_seg_denorm", dts(V(0.0, 1.0), origin, V(denorm, 0.0)));
        std::printf("\n");
    }
    {
        std::printf("CELL F04.seg_b.C5");
        print_d("maxc", dts(V(0.0, 1.0), V(-maxc, 0.0), V(maxc, 0.0)));
        print_d("dmax_end", dts(V(0.0, 1.0), origin, V(dmax, 0.0)));
        print_d("tiny_seg_dmin", dts(V(0.0, 1.0), origin, V(dmin, 0.0)));
        print_d("tiny_seg_denorm", dts(V(0.0, 1.0), origin, V(denorm, 0.0)));
        std::printf("\n");
    }
    {
        Point2D outd = V(7.0, 7.0);
        const bool dmin_ok = ilines(V(-1.0, 0.0), V(1.0, 0.0), origin, V(dmin, 1.0), outd);
        Point2D outs = V(7.0, 7.0);
        const bool den_ok = ilines(V(-1.0, 0.0), V(1.0, 0.0), origin, V(denorm, 1.0), outs);
        Point2D outx = V(7.0, 7.0);
        const bool dmax_cross = ilines(V(0.0, -1.0), V(0.0, 1.0), V(-1.0, 0.0), V(dmax, 0.0), outx);
        std::printf("CELL F05.p4.C5");
        print_b("dmin_cross", dmin_ok);
        print_p("dmin_out", outd);
        print_b("denorm_cross", den_ok);
        print_p("denorm_out", outs);
        print_b("dmax_cross", dmax_cross);
        print_p("dmax_out", outx);
        std::printf("\n");
    }
    {
        Point2D outx = V(7.0, 7.0);
        const bool dmax_cross = ilines(V(-1.0, 0.0), V(dmax, 0.0), V(0.0, -1.0), V(0.0, 1.0), outx);
        Point2D out2 = V(7.0, 7.0);
        const bool dmax_opp = ilines(V(-dmax, 0.0), V(dmax, 0.0), V(0.0, -1.0), V(0.0, 1.0), out2);
        std::printf("CELL F05.p2.C5");
        print_b("dmax_cross", dmax_cross);
        print_p("dmax_out", outx);
        print_b("opp_dmax", dmax_opp);
        print_p("opp_out", out2);
        std::printf("\n");
    }
    {
        Point2D outx = V(7.0, 7.0);
        const bool dmax_cross = ilines(V(0.0, -1.0), V(0.0, 1.0), V(dmax, 0.0), V(-1.0, 0.0), outx);
        std::printf("CELL F05.p3.C5");
        print_b("dmax_cross", dmax_cross);
        print_p("dmax_out", outx);
        std::printf("\n");
    }
    {
        Point2D outx = V(7.0, 7.0);
        const bool opp = ilines(V(-dmax, 0.0), V(dmax, 0.0), V(0.0, -1.0), V(0.0, 1.0), outx);
        std::printf("CELL F05.p1.C5");
        print_b("opp_dmax", opp);
        print_p("opp_out", outx);
        std::printf("\n");
    }

    return 0;
}
