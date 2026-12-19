// Probe-matrix batch 4 scale and envelope cases for Geometry::segments_overlap.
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
    const double maxc = MAX_COORDINATE;
    const double dmax = std::numeric_limits<double>::max();
    const double dmin = std::numeric_limits<double>::min();
    const double denorm = std::numeric_limits<double>::denorm_min();

    {
        const bool env = ov(V(-maxc, 0.0), V(maxc, 0.0), V(-10.0, 0.0), V(10.0, 0.0));
        const bool dmax_v = ov(V(dmax, 0.0), V(dmax, 1.0), V(dmax, 0.25), V(dmax, 0.75));
        const bool opp = ov(V(-dmax, 0.0), V(dmax, 0.0), V(-1.0, 0.0), V(1.0, 0.0));
        const bool tiny = ov(V(dmin, 0.0), V(1.0, 0.0), V(0.25, 0.0), V(0.75, 0.0));
        const bool den = ov(V(denorm, 0.0), V(1.0, 0.0), V(0.25, 0.0), V(0.75, 0.0));
        std::printf("CELL F07.p1.C5");
        print_b("env", env);
        print_b("dmax_v", dmax_v);
        print_b("opp_dmax", opp);
        print_b("dmin", tiny);
        print_b("denorm", den);
        std::printf("\n");
    }
    {
        const bool env = ov(V(-maxc, 0.0), V(maxc, 0.0), V(-10.0, 0.0), V(10.0, 0.0));
        const bool dmax_end = ov(V(-1.0, 0.0), V(dmax, 0.0), V(0.0, 0.0), V(0.5, 0.0));
        const bool far = ov(V(-1.0, 0.0), V(dmax, 0.0), V(dmax * 0.5, 0.0), V(dmax * 0.5 + 1.0, 0.0));
        const bool tiny = ov(V(0.0, 0.0), V(2.0e-6, 0.0), V(0.0, 0.0), V(2.0e-6, 0.0));
        std::printf("CELL F07.p2.C5");
        print_b("env", env);
        print_b("dmax_end", dmax_end);
        print_b("dmax_far", far);
        print_b("tiny_ok", tiny);
        std::printf("\n");
    }
    {
        const bool env = ov(V(-maxc, 0.0), V(maxc, 0.0), V(-10.0, 0.0), V(10.0, 0.0));
        const bool dmax_v = ov(V(dmax, 0.0), V(dmax, 1.0), V(dmax, 0.25), V(dmax, 0.75));
        const bool miss = ov(V(-1.0, 0.0), V(1.0, 0.0), V(dmax, 0.0), V(dmax, 1.0));
        std::printf("CELL F07.p3.C5");
        print_b("env", env);
        print_b("dmax_v", dmax_v);
        print_b("dmax_miss", miss);
        std::printf("\n");
    }
    {
        const bool env = ov(V(-maxc, 0.0), V(maxc, 0.0), V(-10.0, 0.0), V(10.0, 0.0));
        const bool dmax_end = ov(V(-1.0, 0.0), V(1.0, 0.0), V(0.0, 0.0), V(dmax, 0.0));
        const bool dmax_v = ov(V(dmax, 0.0), V(dmax, 1.0), V(dmax, 0.25), V(dmax, 0.75));
        std::printf("CELL F07.p4.C5");
        print_b("env", env);
        print_b("dmax_end", dmax_end);
        print_b("dmax_v", dmax_v);
        std::printf("\n");
    }
    {
        const bool ab = ov(V(0.0, 0.0), V(100.0, 0.0), V(0.0, 0.0), V(1.0, 5.0e-8));
        const bool ba = ov(V(0.0, 0.0), V(1.0, 5.0e-8), V(0.0, 0.0), V(100.0, 0.0));
        const bool env_ab = ov(V(-maxc, 0.0), V(maxc, 0.0), V(0.0, 0.0), V(maxc, 0.0));
        const bool env_ba = ov(V(0.0, 0.0), V(maxc, 0.0), V(-maxc, 0.0), V(maxc, 0.0));
        std::printf("CELL F07.C8");
        print_b("long_short", ab);
        print_b("short_long", ba);
        print_b("near_swap_eq", ab == ba);
        print_b("env_ab", env_ab);
        print_b("env_ba", env_ba);
        print_b("env_swap_eq", env_ab == env_ba);
        std::printf("\n");
    }
    {
        const bool env_ov = ov(V(-maxc, 0.0), V(maxc, 0.0), V(maxc - 10.0, 0.0), V(maxc, 0.0));
        const bool env_in = ov(V(-maxc, 0.0), V(maxc, 0.0), V(-1.0, 0.5e-6), V(1.0, 0.5e-6));
        const bool env_out = ov(V(-maxc, 0.0), V(maxc, 0.0), V(-1.0, 2.0e-6), V(1.0, 2.0e-6));
        const bool env_gap = ov(V(-maxc, 0.0), V(maxc, 0.0), V(maxc + 2.0e-6, 0.0), V(maxc, 1.0));
        std::printf("CELL F07.C11");
        print_b("env_ov", env_ov);
        print_b("env_in", env_in);
        print_b("env_out", env_out);
        print_b("env_gap_perp", env_gap);
        std::printf("\n");
    }
    return 0;
}
