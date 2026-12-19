// Probe-matrix batch 3 scale-end, degenerate, and overflow follow-up.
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

bool iseg(const Point2D& p1, const Point2D& p2, const Point2D& p3, const Point2D& p4,
          Point2D& out) {
    const bool r = Geometry::intersect_segments(p1, p2, p3, p4, out);
    g_sink = out.x + out.y;
    return r;
}

bool same_d(double a, double b) {
    if (std::isnan(a) && std::isnan(b)) {
        return true;
    }
    return !(a < b) && !(b < a);
}

bool same_p(const Point2D& a, const Point2D& b) {
    return same_d(a.x, b.x) && same_d(a.y, b.y);
}

}  // namespace

int main() {
    const double maxc = MAX_COORDINATE;
    const double dmax = std::numeric_limits<double>::max();
    const double dmin = std::numeric_limits<double>::min();
    const double denorm = std::numeric_limits<double>::denorm_min();
    const Point2D origin = V(0.0, 0.0);

    {
        Point2D out = V(7.0, 7.0);
        const bool ok = iseg(V(-dmax, 0.0), V(dmax, 0.0), V(0.0, -1.0), V(0.0, 1.0), out);
        std::printf("CELL F06.p1.C5");
        print_b("opp_dmax_cross", ok);
        print_p("opp_out", out);
        std::printf("\n");
    }
    {
        Point2D out = V(7.0, 7.0);
        const bool ok = iseg(V(-1.0, 0.0), V(dmax, 0.0), V(0.0, -1.0), V(0.0, 1.0), out);
        std::printf("CELL F06.p2.C5");
        print_b("dmax_cross", ok);
        print_p("dmax_out", out);
        std::printf("\n");
    }
    {
        Point2D out = V(7.0, 7.0);
        const bool ok = iseg(V(0.0, -1.0), V(0.0, 1.0), V(-dmax, 0.0), V(dmax, 0.0), out);
        std::printf("CELL F06.p3.C5");
        print_b("opp_dmax_cross", ok);
        print_p("opp_out", out);
        std::printf("\n");
    }
    {
        Point2D outd = V(7.0, 7.0);
        const bool dmax_ok = iseg(V(0.0, -1.0), V(0.0, 1.0), V(-1.0, 0.0), V(dmax, 0.0), outd);
        Point2D outn = V(7.0, 7.0);
        const bool dmin_ok = iseg(V(-1.0, 0.0), V(1.0, 0.0), V(0.0, -1.0), V(dmin, 1.0), outn);
        Point2D outs = V(7.0, 7.0);
        const bool den_ok = iseg(V(-1.0, 0.0), V(1.0, 0.0), V(0.0, -1.0), V(denorm, 1.0), outs);
        std::printf("CELL F06.p4.C5");
        print_b("dmax_cross", dmax_ok);
        print_p("dmax_out", outd);
        print_b("dmin_cross", dmin_ok);
        print_p("dmin_out", outn);
        print_b("denorm_cross", den_ok);
        print_p("denorm_out", outs);
        std::printf("\n");
    }
    {
        Point2D outz = V(7.0, 7.0);
        const bool on = iseg(V(1.0, 1.0), V(1.0, 1.0), V(0.0, 0.0), V(2.0, 2.0), outz);
        const Point2D on_out = outz;
        Point2D oute = V(7.0, 7.0);
        const bool endp = iseg(origin, origin, origin, V(2.0, 0.0), oute);
        std::printf("CELL F06.C10");
        print_b("zero_on_seg", on);
        print_p("zero_on_out", on_out);
        print_b("zero_at_end", endp);
        print_p("zero_at_end_out", oute);
        std::printf("\n");
    }
    {
        Point2D o1 = V(7.0, 7.0);
        const bool a = iseg(V(-dmax, 0.0), V(dmax, 0.0), V(0.0, -1.0), V(0.0, 1.0), o1);
        Point2D o2 = V(7.0, 7.0);
        const bool b = iseg(V(-dmax, -dmax), V(dmax, dmax), V(-dmax, dmax), V(dmax, -dmax), o2);
        Point2D o3 = V(7.0, 7.0);
        const bool c = iseg(V(1.0e200, 0.0), V(1.0e200, 1.0e200), V(0.0, 0.0), V(1.0, 2.0), o3);
        Point2D o4 = V(7.0, 7.0);
        const bool d = iseg(V(-maxc, 0.0), V(maxc, 0.0), V(0.0, -maxc), V(0.0, maxc), o4);
        std::printf("CELL F06.C12");
        print_b("opp_dmax_ok", a);
        print_p("opp_dmax_out", o1);
        print_b("opp_dmax_preserved", same_p(o1, V(7.0, 7.0)));
        print_b("diag_dmax_ok", b);
        print_p("diag_dmax_out", o2);
        print_b("diag_dmax_preserved", same_p(o2, V(7.0, 7.0)));
        print_b("e200_ok", c);
        print_p("e200_out", o3);
        print_b("e200_preserved", same_p(o3, V(7.0, 7.0)));
        print_b("envelope_ok", d);
        print_p("envelope_out", o4);
        std::printf("\n");
    }
    {
        Point2D outl = V(7.0, 7.0);
        const bool long_miss = iseg(V(0.0, 0.0), V(1.0e6, 0.0), V(1.0e6 + 0.5, -1.0),
                                    V(1.0e6 + 0.5, 1.0), outl);
        Point2D outs = V(7.0, 7.0);
        const bool short_miss = iseg(V(0.0, 0.0), V(0.1, 0.0), V(0.1 + 5.0e-7, -1.0),
                                     V(0.1 + 5.0e-7, 1.0), outs);
        Point2D outm = V(7.0, 7.0);
        const bool maxc_miss = iseg(V(-maxc, 0.0), V(maxc, 0.0), V(maxc + 0.5, -1.0),
                                    V(maxc + 0.5, 1.0), outm);
        std::printf("CELL F06.C11");
        print_b("long_0p5m_past", long_miss);
        print_p("long_out", outl);
        print_b("short_0p5um_past", short_miss);
        print_p("short_out", outs);
        print_b("maxc_0p5m_past", maxc_miss);
        print_p("maxc_out", outm);
        std::printf("\n");
    }

    return 0;
}
