// Probe-matrix batch 4: Geometry::segments_overlap.
#include "nscad/geometry.hpp"
#include "nscad/policy.hpp"

#include <cmath>
#include <cstdio>
#include <limits>

namespace {

using nscad::kernel::Geometry;
using nscad::kernel::Point2D;
using nscad::kernel::policy::GEOMETRIC_EPS;
using nscad::kernel::policy::MAX_COORDINATE;

volatile double g_sink = 0.0;

Point2D V(double x, double y) {
    volatile double vx = x;
    volatile double vy = y;
    return Point2D{vx, vy};
}

double VD(double x) {
    volatile double v = x;
    return v;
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

void print_b(const char* key, bool v) {
    std::printf(" %s=%d", key, v ? 1 : 0);
}

double qnan() { return std::numeric_limits<double>::quiet_NaN(); }
double pinf() { return std::numeric_limits<double>::infinity(); }
double ninf() { return -std::numeric_limits<double>::infinity(); }
double pz() { return VD(0.0); }
double nz() { return VD(-0.0); }

bool ov(const Point2D& p1, const Point2D& p2, const Point2D& p3, const Point2D& p4) {
    const bool r = Geometry::segments_overlap(p1, p2, p3, p4);
    g_sink = r ? 1.0 : 0.0;
    return r;
}

}  // namespace

int main() {
    const double nan = qnan();
    const double inf = pinf();
    const double ninfv = ninf();
    const double maxc = MAX_COORDINATE;
    const double dmax = std::numeric_limits<double>::max();
    const double dmin = std::numeric_limits<double>::min();
    const double denorm = std::numeric_limits<double>::denorm_min();
    const double eps = GEOMETRIC_EPS;

    const Point2D o = V(0.0, 0.0);
    const Point2D a4 = V(4.0, 0.0);
    const Point2D a2 = V(2.0, 0.0);
    const Point2D a10 = V(10.0, 0.0);
    const Point2D a1 = V(1.0, 0.0);
    const Point2D a100 = V(100.0, 0.0);

    // Finite overlapping pair used as the C1/C2 base: (0,0)-(4,0) and (2,0)-(3,0).
    const Point2D b2 = V(2.0, 0.0);
    const Point2D b3 = V(3.0, 0.0);

    // ----- p1 -----
    {
        const bool nx = ov(V(nan, 0.0), a4, b2, b3);
        const bool ny = ov(V(0.0, nan), a4, b2, b3);
        std::printf("CELL F07.p1.C1");
        print_b("nan_x", nx);
        print_b("nan_y", ny);
        std::printf("\n");
    }
    {
        const bool px = ov(V(inf, 0.0), a4, b2, b3);
        const bool mx = ov(V(ninfv, 0.0), a4, b2, b3);
        const bool py = ov(V(0.0, inf), a4, b2, b3);
        const bool my = ov(V(0.0, ninfv), a4, b2, b3);
        std::printf("CELL F07.p1.C2");
        print_b("pinf_x", px);
        print_b("ninf_x", mx);
        print_b("pinf_y", py);
        print_b("ninf_y", my);
        std::printf("\n");
    }
    {
        const bool pp = ov(V(pz(), pz()), a4, b2, b3);
        const bool nn = ov(V(nz(), nz()), a4, b2, b3);
        std::printf("CELL F07.p1.C3");
        print_b("pz", pp);
        print_b("nz", nn);
        print_b("same", pp == nn);
        std::printf("\n");
    }
    {
        const bool ok = ov(V(-4.0, -1.0), V(4.0, -1.0), V(-1.0, -1.0), V(1.0, -1.0));
        std::printf("CELL F07.p1.C4");
        print_b("ok", ok);
        std::printf("\n");
    }
    {
        const bool maxc_ok = ov(V(-maxc, 0.0), V(maxc, 0.0), V(-1.0, 0.0), V(1.0, 0.0));
        const bool dmax_ok = ov(V(-1.0, 0.0), V(1.0, 0.0), V(0.0, 0.0), V(0.5, 0.0));
        const bool dmax_var = ov(V(dmax, 0.0), V(dmax, 1.0), V(dmax, 0.25), V(dmax, 0.75));
        const bool dmin_ok = ov(V(dmin, 0.0), V(1.0, 0.0), V(0.25, 0.0), V(0.75, 0.0));
        const bool den_ok = ov(V(denorm, 0.0), V(1.0, 0.0), V(0.25, 0.0), V(0.75, 0.0));
        std::printf("CELL F07.p1.C5");
        print_b("maxc", maxc_ok);
        print_b("unit", dmax_ok);
        print_b("dmax", dmax_var);
        print_b("dmin", dmin_ok);
        print_b("denorm", den_ok);
        std::printf("\n");
    }

    // ----- p2 -----
    {
        const bool nx = ov(o, V(nan, 0.0), b2, b3);
        const bool ny = ov(o, V(4.0, nan), b2, b3);
        std::printf("CELL F07.p2.C1");
        print_b("nan_x", nx);
        print_b("nan_y", ny);
        std::printf("\n");
    }
    {
        const bool px = ov(o, V(inf, 0.0), b2, b3);
        const bool mx = ov(o, V(ninfv, 0.0), b2, b3);
        const bool py = ov(o, V(4.0, inf), b2, b3);
        const bool my = ov(o, V(4.0, ninfv), b2, b3);
        std::printf("CELL F07.p2.C2");
        print_b("pinf_x", px);
        print_b("ninf_x", mx);
        print_b("pinf_y", py);
        print_b("ninf_y", my);
        std::printf("\n");
    }
    {
        const bool pp = ov(V(-4.0, 0.0), V(pz(), pz()), V(-2.0, 0.0), V(-1.0, 0.0));
        const bool nn = ov(V(-4.0, 0.0), V(nz(), nz()), V(-2.0, 0.0), V(-1.0, 0.0));
        std::printf("CELL F07.p2.C3");
        print_b("pz", pp);
        print_b("nz", nn);
        print_b("same", pp == nn);
        std::printf("\n");
    }
    {
        const bool ok = ov(V(-4.0, -1.0), V(4.0, -1.0), V(-1.0, -1.0), V(1.0, -1.0));
        std::printf("CELL F07.p2.C4");
        print_b("ok", ok);
        std::printf("\n");
    }
    {
        const bool maxc_ok = ov(V(-maxc, 0.0), V(maxc, 0.0), V(-1.0, 0.0), V(1.0, 0.0));
        const bool dmax_var = ov(V(-1.0, 0.0), V(dmax, 0.0), V(0.0, 0.0), V(0.5, 0.0));
        const bool dmin_ok = ov(o, V(dmin, 0.0), V(0.0, 0.0), V(1.0, 0.0));
        const bool den_ok = ov(o, V(denorm, 0.0), V(0.0, 0.0), V(1.0, 0.0));
        std::printf("CELL F07.p2.C5");
        print_b("maxc", maxc_ok);
        print_b("dmax", dmax_var);
        print_b("dmin", dmin_ok);
        print_b("denorm", den_ok);
        std::printf("\n");
    }

    // ----- p3 -----
    {
        const bool nx = ov(o, a4, V(nan, 0.0), b3);
        const bool ny = ov(o, a4, V(2.0, nan), b3);
        std::printf("CELL F07.p3.C1");
        print_b("nan_x", nx);
        print_b("nan_y", ny);
        std::printf("\n");
    }
    {
        const bool px = ov(o, a4, V(inf, 0.0), b3);
        const bool mx = ov(o, a4, V(ninfv, 0.0), b3);
        const bool py = ov(o, a4, V(2.0, inf), b3);
        const bool my = ov(o, a4, V(2.0, ninfv), b3);
        std::printf("CELL F07.p3.C2");
        print_b("pinf_x", px);
        print_b("ninf_x", mx);
        print_b("pinf_y", py);
        print_b("ninf_y", my);
        std::printf("\n");
    }
    {
        const bool pp = ov(o, a4, V(pz() + 2.0, pz()), b3);
        const bool nn = ov(o, a4, V(nz() + 2.0, nz()), b3);
        std::printf("CELL F07.p3.C3");
        print_b("pz", pp);
        print_b("nz", nn);
        print_b("same", pp == nn);
        std::printf("\n");
    }
    {
        const bool ok = ov(V(-4.0, -1.0), V(4.0, -1.0), V(-1.0, -1.0), V(1.0, -1.0));
        std::printf("CELL F07.p3.C4");
        print_b("ok", ok);
        std::printf("\n");
    }
    {
        const bool maxc_ok = ov(V(-maxc, 0.0), V(maxc, 0.0), V(-1.0, 0.0), V(1.0, 0.0));
        const bool dmax_var = ov(V(-1.0, 0.0), V(1.0, 0.0), V(dmax, 0.0), V(dmax, 1.0));
        const bool dmin_ok = ov(o, a1, V(dmin, 0.0), V(0.75, 0.0));
        const bool den_ok = ov(o, a1, V(denorm, 0.0), V(0.75, 0.0));
        std::printf("CELL F07.p3.C5");
        print_b("maxc", maxc_ok);
        print_b("dmax", dmax_var);
        print_b("dmin", dmin_ok);
        print_b("denorm", den_ok);
        std::printf("\n");
    }

    // ----- p4 -----
    {
        const bool nx = ov(o, a4, b2, V(nan, 0.0));
        const bool ny = ov(o, a4, b2, V(3.0, nan));
        const bool nx_d = ov(o, a1, V(3.0, 0.0), V(nan, 0.0));
        std::printf("CELL F07.p4.C1");
        print_b("nan_x", nx);
        print_b("nan_y", ny);
        print_b("nan_x_disjoint", nx_d);
        std::printf("\n");
    }
    {
        const bool px = ov(o, a4, b2, V(inf, 0.0));
        const bool mx = ov(o, a4, b2, V(ninfv, 0.0));
        const bool py = ov(o, a4, b2, V(3.0, inf));
        const bool my = ov(o, a4, b2, V(3.0, ninfv));
        std::printf("CELL F07.p4.C2");
        print_b("pinf_x", px);
        print_b("ninf_x", mx);
        print_b("pinf_y", py);
        print_b("ninf_y", my);
        std::printf("\n");
    }
    {
        const bool pp = ov(o, a4, b2, V(3.0, pz()));
        const bool nn = ov(o, a4, b2, V(3.0, nz()));
        std::printf("CELL F07.p4.C3");
        print_b("pz", pp);
        print_b("nz", nn);
        print_b("same", pp == nn);
        std::printf("\n");
    }
    {
        const bool ok = ov(V(-4.0, -1.0), V(4.0, -1.0), V(-1.0, -1.0), V(1.0, -1.0));
        std::printf("CELL F07.p4.C4");
        print_b("ok", ok);
        std::printf("\n");
    }
    {
        const bool maxc_ok = ov(V(-maxc, 0.0), V(maxc, 0.0), V(-1.0, 0.0), V(1.0, 0.0));
        const bool dmax_var = ov(V(-1.0, 0.0), V(1.0, 0.0), V(0.0, 0.0), V(dmax, 0.0));
        const bool dmin_ok = ov(o, a1, V(0.25, 0.0), V(dmin, 0.0));
        const bool den_ok = ov(o, a1, V(0.25, 0.0), V(denorm, 0.0));
        std::printf("CELL F07.p4.C5");
        print_b("maxc", maxc_ok);
        print_b("dmax", dmax_var);
        print_b("dmin", dmin_ok);
        print_b("denorm", den_ok);
        std::printf("\n");
    }

    // ----- C8 swap / reverse -----
    {
        const bool ab = ov(o, a10, V(5.0, 0.0), V(15.0, 0.0));
        const bool ba = ov(V(5.0, 0.0), V(15.0, 0.0), o, a10);
        const bool rev1 = ov(a10, o, V(5.0, 0.0), V(15.0, 0.0));
        const bool rev2 = ov(o, a10, V(15.0, 0.0), V(5.0, 0.0));
        const bool long_short = ov(o, a100, o, V(1.0, 5.0e-8));
        const bool short_long = ov(o, V(1.0, 5.0e-8), o, a100);
        const bool gap_short = ov(o, a1, V(1.0 + 5.0e-7, 0.0), V(2.0, 0.0));
        const bool gap_long = ov(o, a100, V(100.0 + 5.0e-7, 0.0), V(101.0, 0.0));
        std::printf("CELL F07.C8");
        print_b("ab", ab);
        print_b("ba", ba);
        print_b("rev1", rev1);
        print_b("rev2", rev2);
        print_b("swap_eq", ab == ba);
        print_b("rev_eq", (ab == rev1) && (ab == rev2));
        print_b("long_short", long_short);
        print_b("short_long", short_long);
        print_b("near_swap_eq", long_short == short_long);
        print_b("gap_short", gap_short);
        print_b("gap_long", gap_long);
        print_b("gap_swap_eq", gap_short == gap_long);
        std::printf("\n");
    }

    // ----- C9 sign / handedness -----
    {
        const bool pos = ov(o, a10, V(5.0, 0.0), V(15.0, 0.0));
        const bool neg = ov(V(0.0, 0.0), V(-10.0, 0.0), V(-5.0, 0.0), V(-15.0, 0.0));
        const bool hand = ov(o, V(0.0, 10.0), V(0.0, 5.0), V(0.0, 15.0));
        const bool refl = ov(o, V(10.0, 0.0), V(5.0, 0.0), V(15.0, 0.0));
        const bool miss_pos = ov(o, a10, V(0.0, 1.0), V(10.0, 1.0));
        const bool miss_neg = ov(o, V(-10.0, 0.0), V(0.0, -1.0), V(-10.0, -1.0));
        std::printf("CELL F07.C9");
        print_b("pos", pos);
        print_b("neg", neg);
        print_b("hand", hand);
        print_b("refl", refl);
        print_b("miss_pos", miss_pos);
        print_b("miss_neg", miss_neg);
        print_b("sign_eq", pos == neg);
        print_b("hand_eq", pos == hand);
        print_b("miss_eq", miss_pos == miss_neg);
        std::printf("\n");
    }

    // ----- C10 degenerate -----
    {
        const bool zero1 = ov(o, o, o, a10);
        const bool zero2 = ov(o, a10, a2, a2);
        const bool short_len = ov(o, V(5.0e-7, 0.0), o, a10);
        const bool just_over = ov(o, V(2.0e-6, 0.0), o, V(2.0e-6, 0.0));
        const bool corner = ov(o, a10, o, V(0.0, 10.0));
        const bool touch = ov(o, a10, a10, V(20.0, 0.0));
        const bool disjoint = ov(o, a10, V(12.0, 0.0), V(20.0, 0.0));
        const bool parallel = ov(o, a10, V(0.0, 5.0), V(10.0, 5.0));
        const bool contained = ov(o, a10, V(2.0, 0.0), V(8.0, 0.0));
        std::printf("CELL F07.C10");
        print_b("zero1", zero1);
        print_b("zero2", zero2);
        print_b("short_len", short_len);
        print_b("just_over", just_over);
        print_b("corner", corner);
        print_b("touch", touch);
        print_b("disjoint", disjoint);
        print_b("parallel", parallel);
        print_b("contained", contained);
        std::printf("\n");
    }

    // ----- C11 cross-argument bounds -----
    {
        const bool off_in = ov(o, a10, V(0.0, 0.5e-6), V(10.0, 0.5e-6));
        const bool off_out = ov(o, a10, V(0.0, 2.0e-6), V(10.0, 2.0e-6));
        const bool gap_in = ov(o, a10, V(10.0 + 0.5e-6, 0.0), V(20.0, 0.0));
        const bool gap_out = ov(o, a10, V(10.0 + 2.0e-6, 0.0), V(20.0, 0.0));
        const bool gap_long = ov(o, V(10000.0, 0.0), V(10000.005, 0.0), V(10001.0, 0.0));
        const bool env = ov(V(-maxc, 0.0), V(maxc, 0.0), V(maxc - 1.0, 0.0), V(maxc, 1.0));
        const bool env_off = ov(V(-maxc, 0.0), V(maxc, 0.0), V(-1.0, 2.0e-6), V(1.0, 2.0e-6));
        std::printf("CELL F07.C11");
        print_b("off_in", off_in);
        print_b("off_out", off_out);
        print_b("gap_in", gap_in);
        print_b("gap_out", gap_out);
        print_b("gap_long", gap_long);
        print_b("env_touch_perp", env);
        print_b("env_off", env_off);
        print_d("eps", eps);
        std::printf("\n");
    }

    return 0;
}
