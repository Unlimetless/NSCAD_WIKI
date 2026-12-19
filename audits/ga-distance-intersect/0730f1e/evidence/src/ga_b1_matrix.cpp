// Probe-matrix batch 1: finite_pt, Geometry::distance, Geometry::closest_point_on_segment.
// finite_pt has internal linkage, so this driver includes Geometry.cpp from the
// audited kernel include path (src/) and calls the helper in this translation unit.
#include "nscad/geometry.hpp"
#include "nscad/policy.hpp"
#include "geometry/Geometry.cpp"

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

void print_p(const char* key, const Point2D& p) {
    char kx[32];
    char ky[32];
    std::snprintf(kx, sizeof(kx), "%s_x", key);
    std::snprintf(ky, sizeof(ky), "%s_y", key);
    print_d(kx, p.x);
    print_d(ky, p.y);
}

void print_b(const char* key, bool v) {
    std::printf(" %s=%d", key, v ? 1 : 0);
}

double qnan() { return std::numeric_limits<double>::quiet_NaN(); }
double snan() { return std::numeric_limits<double>::signaling_NaN(); }
double pinf() { return std::numeric_limits<double>::infinity(); }
double ninf() { return -std::numeric_limits<double>::infinity(); }
double pz() { return VD(0.0); }
double nz() { return VD(-0.0); }

bool finite_of(const Point2D& p) {
    const bool r = nscad::kernel::finite_pt(p);
    g_sink = r ? 1.0 : 0.0;
    return r;
}

double dist_of(const Point2D& a, const Point2D& b) {
    const double r = Geometry::distance(a, b);
    g_sink = r;
    return r;
}

Point2D closest_of(const Point2D& pt, const Point2D& a, const Point2D& b) {
    const Point2D r = Geometry::closest_point_on_segment(pt, a, b);
    g_sink = r.x + r.y;
    return r;
}

}  // namespace

int main() {
    const double nan = qnan();
    const double sn = snan();
    const double inf = pinf();
    const double ninfv = ninf();
    const double maxc = MAX_COORDINATE;
    const double dmax = std::numeric_limits<double>::max();
    const double dmin = std::numeric_limits<double>::min();
    const double denorm = std::numeric_limits<double>::denorm_min();

    // ----- F01 finite_pt -----
    {
        const Point2D nan_x = V(nan, 1.0);
        const Point2D nan_y = V(1.0, nan);
        const Point2D sn_x = V(sn, 1.0);
        std::printf("CELL F01.p.C1");
        print_b("nan_x", finite_of(nan_x));
        print_b("nan_y", finite_of(nan_y));
        print_b("snan_x", finite_of(sn_x));
        std::printf("\n");
    }
    {
        std::printf("CELL F01.p.C2");
        print_b("pinf_x", finite_of(V(inf, 1.0)));
        print_b("ninf_x", finite_of(V(ninfv, 1.0)));
        print_b("pinf_y", finite_of(V(1.0, inf)));
        print_b("ninf_y", finite_of(V(1.0, ninfv)));
        std::printf("\n");
    }
    {
        std::printf("CELL F01.p.C3");
        print_b("pp", finite_of(V(pz(), pz())));
        print_b("np", finite_of(V(nz(), pz())));
        print_b("pn", finite_of(V(pz(), nz())));
        print_b("nn", finite_of(V(nz(), nz())));
        std::printf("\n");
    }
    {
        std::printf("CELL F01.p.C4");
        print_b("neg", finite_of(V(-3.0, -4.0)));
        print_b("mixed", finite_of(V(-1.0, 2.0)));
        std::printf("\n");
    }
    {
        std::printf("CELL F01.p.C5");
        print_b("maxc", finite_of(V(maxc, -maxc)));
        print_b("dmax", finite_of(V(dmax, 0.0)));
        print_b("dmin", finite_of(V(dmin, 0.0)));
        print_b("denorm", finite_of(V(denorm, 0.0)));
        std::printf("\n");
    }
    {
        const bool a = finite_of(V(1.0, 2.0));
        const bool b = finite_of(V(2.0, 1.0));
        const bool na = finite_of(V(nan, 1.0));
        const bool nb = finite_of(V(1.0, nan));
        std::printf("CELL F01.C8");
        print_b("xy", a);
        print_b("yx", b);
        print_b("nan_x", na);
        print_b("nan_y", nb);
        print_b("finite_swap_eq", a == b);
        print_b("nan_swap_eq", na == nb);
        std::printf("\n");
    }
    {
        const bool p = finite_of(V(3.0, 4.0));
        const bool n = finite_of(V(-3.0, -4.0));
        std::printf("CELL F01.C9");
        print_b("pos", p);
        print_b("neg", n);
        print_b("sign_eq", p == n);
        std::printf("\n");
    }
    {
        std::printf("CELL F01.C10");
        print_b("origin", finite_of(V(0.0, 0.0)));
        print_b("nan_inf", finite_of(V(nan, inf)));
        std::printf("\n");
    }
    {
        std::printf("CELL F01.C11");
        print_b("x_ok_y_nan", finite_of(V(1.0, nan)));
        print_b("x_inf_y_ok", finite_of(V(inf, 1.0)));
        print_b("envelope", finite_of(V(maxc, -maxc)));
        std::printf("\n");
    }

    // ----- F02 distance, vary a -----
    {
        const Point2D b = V(0.0, 0.0);
        std::printf("CELL F02.a.C1");
        print_d("nan_x", dist_of(V(nan, 1.0), b));
        print_d("nan_y", dist_of(V(1.0, nan), b));
        std::printf("\n");
    }
    {
        const Point2D b = V(0.0, 0.0);
        std::printf("CELL F02.a.C2");
        print_d("pinf_x", dist_of(V(inf, 0.0), b));
        print_d("ninf_x", dist_of(V(ninfv, 0.0), b));
        print_d("pinf_y", dist_of(V(0.0, inf), b));
        print_d("ninf_y", dist_of(V(0.0, ninfv), b));
        std::printf("\n");
    }
    {
        std::printf("CELL F02.a.C3");
        print_d("pz_pz", dist_of(V(pz(), pz()), V(pz(), pz())));
        print_d("nz_to_pz", dist_of(V(nz(), pz()), V(pz(), pz())));
        print_d("nz_nz", dist_of(V(nz(), nz()), V(pz(), pz())));
        std::printf("\n");
    }
    {
        std::printf("CELL F02.a.C4");
        print_d("neg", dist_of(V(-3.0, -4.0), V(0.0, 0.0)));
        print_d("mixed", dist_of(V(-3.0, 4.0), V(0.0, 0.0)));
        std::printf("\n");
    }
    {
        std::printf("CELL F02.a.C5");
        print_d("maxc", dist_of(V(maxc, 0.0), V(-maxc, 0.0)));
        print_d("dmax", dist_of(V(dmax, 0.0), V(0.0, 0.0)));
        print_d("dmin", dist_of(V(dmin, 0.0), V(0.0, 0.0)));
        print_d("denorm", dist_of(V(denorm, 0.0), V(0.0, 0.0)));
        std::printf("\n");
    }

    // ----- F02 distance, vary b -----
    {
        const Point2D a = V(0.0, 0.0);
        std::printf("CELL F02.b.C1");
        print_d("nan_x", dist_of(a, V(nan, 1.0)));
        print_d("nan_y", dist_of(a, V(1.0, nan)));
        std::printf("\n");
    }
    {
        const Point2D a = V(0.0, 0.0);
        std::printf("CELL F02.b.C2");
        print_d("pinf_x", dist_of(a, V(inf, 0.0)));
        print_d("ninf_x", dist_of(a, V(ninfv, 0.0)));
        print_d("pinf_y", dist_of(a, V(0.0, inf)));
        print_d("ninf_y", dist_of(a, V(0.0, ninfv)));
        std::printf("\n");
    }
    {
        std::printf("CELL F02.b.C3");
        print_d("pz_pz", dist_of(V(pz(), pz()), V(pz(), pz())));
        print_d("pz_to_nz", dist_of(V(pz(), pz()), V(nz(), pz())));
        print_d("nz_nz", dist_of(V(pz(), pz()), V(nz(), nz())));
        std::printf("\n");
    }
    {
        std::printf("CELL F02.b.C4");
        print_d("neg", dist_of(V(0.0, 0.0), V(-3.0, -4.0)));
        print_d("mixed", dist_of(V(0.0, 0.0), V(-3.0, 4.0)));
        std::printf("\n");
    }
    {
        std::printf("CELL F02.b.C5");
        print_d("maxc", dist_of(V(-maxc, 0.0), V(maxc, 0.0)));
        print_d("dmax", dist_of(V(0.0, 0.0), V(dmax, 0.0)));
        print_d("dmin", dist_of(V(0.0, 0.0), V(dmin, 0.0)));
        print_d("denorm", dist_of(V(0.0, 0.0), V(denorm, 0.0)));
        std::printf("\n");
    }
    {
        const Point2D a = V(1.0, 2.0);
        const Point2D b = V(4.0, 6.0);
        const double ab = dist_of(a, b);
        const double ba = dist_of(b, a);
        std::printf("CELL F02.C8");
        print_d("ab", ab);
        print_d("ba", ba);
        print_b("swap_eq", !(ab < ba) && !(ba < ab));
        std::printf("\n");
    }
    {
        const Point2D a = V(1.0, 2.0);
        const Point2D b = V(4.0, 6.0);
        const double d = dist_of(a, b);
        const double nd = dist_of(V(-1.0, -2.0), V(-4.0, -6.0));
        std::printf("CELL F02.C9");
        print_d("pos", d);
        print_d("neg", nd);
        print_b("sign_eq", !(d < nd) && !(nd < d));
        std::printf("\n");
    }
    {
        const Point2D a = V(7.0, -8.0);
        std::printf("CELL F02.C10");
        print_d("same", dist_of(a, a));
        print_d("origin", dist_of(V(0.0, 0.0), V(0.0, 0.0)));
        std::printf("\n");
    }
    {
        std::printf("CELL F02.C11");
        print_d("envelope", dist_of(V(maxc, maxc), V(-maxc, -maxc)));
        print_d("unit", dist_of(V(0.0, 0.0), V(3.0, 4.0)));
        std::printf("\n");
    }

    // ----- F03 closest_point_on_segment, vary pt -----
    {
        const Point2D a = V(0.0, 0.0);
        const Point2D b = V(10.0, 0.0);
        std::printf("CELL F03.pt.C1");
        print_p("nan_x", closest_of(V(nan, 10.0), a, b));
        print_p("nan_y", closest_of(V(5.0, nan), a, b));
        std::printf("\n");
    }
    {
        const Point2D a = V(0.0, 0.0);
        const Point2D b = V(10.0, 0.0);
        std::printf("CELL F03.pt.C2");
        print_p("pinf_x", closest_of(V(inf, 10.0), a, b));
        print_p("ninf_x", closest_of(V(ninfv, 10.0), a, b));
        print_p("pinf_y", closest_of(V(5.0, inf), a, b));
        print_p("ninf_y", closest_of(V(5.0, ninfv), a, b));
        std::printf("\n");
    }
    {
        const Point2D a = V(0.0, 0.0);
        const Point2D b = V(10.0, 0.0);
        std::printf("CELL F03.pt.C3");
        print_p("pz", closest_of(V(pz(), pz()), a, b));
        print_p("nz", closest_of(V(nz(), nz()), a, b));
        std::printf("\n");
    }
    {
        std::printf("CELL F03.pt.C4");
        print_p("neg", closest_of(V(-3.0, -4.0), V(-10.0, 0.0), V(10.0, 0.0)));
        std::printf("\n");
    }
    {
        std::printf("CELL F03.pt.C5");
        print_p("maxc", closest_of(V(maxc, 1.0), V(-maxc, 0.0), V(maxc, 0.0)));
        print_p("dmin", closest_of(V(dmin, dmin), V(0.0, 0.0), V(1.0, 0.0)));
        std::printf("\n");
    }

    // ----- F03 vary seg_a -----
    {
        const Point2D pt = V(5.0, 10.0);
        const Point2D b = V(10.0, 0.0);
        std::printf("CELL F03.seg_a.C1");
        print_p("nan_x", closest_of(pt, V(nan, 0.0), b));
        print_p("nan_y", closest_of(pt, V(0.0, nan), b));
        std::printf("\n");
    }
    {
        const Point2D pt = V(5.0, 10.0);
        const Point2D b = V(10.0, 0.0);
        std::printf("CELL F03.seg_a.C2");
        print_p("pinf_x", closest_of(pt, V(inf, 0.0), b));
        print_p("ninf_x", closest_of(pt, V(ninfv, 0.0), b));
        print_p("pinf_y", closest_of(pt, V(0.0, inf), b));
        print_p("ninf_y", closest_of(pt, V(0.0, ninfv), b));
        std::printf("\n");
    }
    {
        const Point2D pt = V(5.0, 10.0);
        const Point2D b = V(10.0, 0.0);
        std::printf("CELL F03.seg_a.C3");
        print_p("pz", closest_of(pt, V(pz(), pz()), b));
        print_p("nz", closest_of(pt, V(nz(), nz()), b));
        std::printf("\n");
    }
    {
        std::printf("CELL F03.seg_a.C4");
        print_p("neg", closest_of(V(0.0, 5.0), V(-10.0, 0.0), V(10.0, 0.0)));
        std::printf("\n");
    }
    {
        std::printf("CELL F03.seg_a.C5");
        print_p("maxc", closest_of(V(0.0, 1.0), V(-maxc, 0.0), V(maxc, 0.0)));
        print_p("dmin", closest_of(V(0.0, 1.0), V(dmin, 0.0), V(1.0, 0.0)));
        std::printf("\n");
    }

    // ----- F03 vary seg_b -----
    {
        const Point2D pt = V(5.0, 10.0);
        const Point2D a = V(0.0, 0.0);
        std::printf("CELL F03.seg_b.C1");
        print_p("nan_x", closest_of(pt, a, V(nan, 0.0)));
        print_p("nan_y", closest_of(pt, a, V(10.0, nan)));
        std::printf("\n");
    }
    {
        const Point2D pt = V(5.0, 10.0);
        const Point2D a = V(0.0, 0.0);
        std::printf("CELL F03.seg_b.C2");
        print_p("pinf_x", closest_of(pt, a, V(inf, 0.0)));
        print_p("ninf_x", closest_of(pt, a, V(ninfv, 0.0)));
        print_p("pinf_y", closest_of(pt, a, V(10.0, inf)));
        print_p("ninf_y", closest_of(pt, a, V(10.0, ninfv)));
        std::printf("\n");
    }
    {
        const Point2D pt = V(5.0, 10.0);
        const Point2D a = V(0.0, 0.0);
        std::printf("CELL F03.seg_b.C3");
        print_p("pz", closest_of(pt, a, V(10.0, pz())));
        print_p("nz", closest_of(pt, a, V(10.0, nz())));
        std::printf("\n");
    }
    {
        std::printf("CELL F03.seg_b.C4");
        print_p("neg", closest_of(V(0.0, 5.0), V(-10.0, 0.0), V(-1.0, 0.0)));
        std::printf("\n");
    }
    {
        std::printf("CELL F03.seg_b.C5");
        print_p("maxc", closest_of(V(0.0, 1.0), V(-maxc, 0.0), V(maxc, 0.0)));
        print_p("dmin", closest_of(V(0.0, 1.0), V(0.0, 0.0), V(dmin, 0.0)));
        std::printf("\n");
    }
    {
        const Point2D pt = V(5.0, 10.0);
        const Point2D a = V(0.0, 0.0);
        const Point2D b = V(10.0, 0.0);
        const Point2D ab = closest_of(pt, a, b);
        const Point2D ba = closest_of(pt, b, a);
        std::printf("CELL F03.C8");
        print_p("ab", ab);
        print_p("ba", ba);
        print_b("swap_eq", ab.exact_equal(ba));
        std::printf("\n");
    }
    {
        const Point2D pt = V(5.0, 10.0);
        const Point2D a = V(0.0, 0.0);
        const Point2D b = V(10.0, 0.0);
        const Point2D pos = closest_of(pt, a, b);
        const Point2D neg = closest_of(V(-5.0, -10.0), V(0.0, 0.0), V(-10.0, 0.0));
        std::printf("CELL F03.C9");
        print_p("pos", pos);
        print_p("neg", neg);
        print_b("hand_eq", !(pos.x < -neg.x) && !(-neg.x < pos.x) &&
                !(pos.y < -neg.y) && !(-neg.y < pos.y));
        std::printf("\n");
    }
    {
        const Point2D a = V(2.0, 3.0);
        std::printf("CELL F03.C10");
        print_p("zero_len", closest_of(V(9.0, 9.0), a, a));
        print_p("on_a", closest_of(a, a, V(12.0, 3.0)));
        print_p("on_b", closest_of(V(12.0, 3.0), a, V(12.0, 3.0)));
        std::printf("\n");
    }
    {
        std::printf("CELL F03.C11");
        print_p("beyond_b", closest_of(V(20.0, 4.0), V(0.0, 0.0), V(10.0, 0.0)));
        print_p("beyond_a", closest_of(V(-5.0, 4.0), V(0.0, 0.0), V(10.0, 0.0)));
        print_p("envelope", closest_of(V(0.0, 1.0), V(-maxc, 0.0), V(maxc, 0.0)));
        std::printf("\n");
    }

    return 0;
}
