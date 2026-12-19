// Probe-matrix batch 2: Geometry::distance_to_segment and Geometry::intersect_lines.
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

double qnan() { return std::numeric_limits<double>::quiet_NaN(); }
double pinf() { return std::numeric_limits<double>::infinity(); }
double ninf() { return -std::numeric_limits<double>::infinity(); }
double pz() { return VD(0.0); }
double nz() { return VD(-0.0); }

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
    const double nan = qnan();
    const double inf = pinf();
    const double ninfv = ninf();
    const double maxc = MAX_COORDINATE;
    const double dmax = std::numeric_limits<double>::max();
    const double dmin = std::numeric_limits<double>::min();
    const double denorm = std::numeric_limits<double>::denorm_min();

    const Point2D origin = V(0.0, 0.0);
    const Point2D ten0 = V(10.0, 0.0);
    const Point2D q = V(5.0, 10.0);

    // ----- F04 distance_to_segment, vary pt -----
    {
        std::printf("CELL F04.pt.C1");
        print_d("nan_x", dts(V(nan, 10.0), origin, ten0));
        print_d("nan_y", dts(V(5.0, nan), origin, ten0));
        std::printf("\n");
    }
    {
        std::printf("CELL F04.pt.C2");
        print_d("pinf_x", dts(V(inf, 10.0), origin, ten0));
        print_d("ninf_x", dts(V(ninfv, 10.0), origin, ten0));
        print_d("pinf_y", dts(V(5.0, inf), origin, ten0));
        print_d("ninf_y", dts(V(5.0, ninfv), origin, ten0));
        std::printf("\n");
    }
    {
        std::printf("CELL F04.pt.C3");
        print_d("pz", dts(V(pz(), pz()), origin, ten0));
        print_d("nz", dts(V(nz(), nz()), origin, ten0));
        std::printf("\n");
    }
    {
        std::printf("CELL F04.pt.C4");
        print_d("neg", dts(V(-3.0, -4.0), V(-10.0, 0.0), V(10.0, 0.0)));
        print_d("mixed", dts(V(-3.0, 4.0), V(-10.0, 0.0), V(10.0, 0.0)));
        std::printf("\n");
    }
    {
        std::printf("CELL F04.pt.C5");
        print_d("maxc", dts(V(0.0, maxc), V(-maxc, 0.0), V(maxc, 0.0)));
        print_d("dmax", dts(V(dmax, 0.0), origin, V(1.0, 0.0)));
        print_d("dmin", dts(V(dmin, dmin), origin, V(1.0, 0.0)));
        print_d("denorm", dts(V(denorm, denorm), origin, V(1.0, 0.0)));
        std::printf("\n");
    }

    // ----- F04 vary seg_a -----
    {
        std::printf("CELL F04.seg_a.C1");
        print_d("nan_x", dts(q, V(nan, 0.0), ten0));
        print_d("nan_y", dts(q, V(0.0, nan), ten0));
        std::printf("\n");
    }
    {
        std::printf("CELL F04.seg_a.C2");
        print_d("pinf_x", dts(q, V(inf, 0.0), ten0));
        print_d("ninf_x", dts(q, V(ninfv, 0.0), ten0));
        print_d("pinf_y", dts(q, V(0.0, inf), ten0));
        print_d("ninf_y", dts(q, V(0.0, ninfv), ten0));
        std::printf("\n");
    }
    {
        std::printf("CELL F04.seg_a.C3");
        print_d("pz", dts(q, V(pz(), pz()), ten0));
        print_d("nz", dts(q, V(nz(), nz()), ten0));
        std::printf("\n");
    }
    {
        std::printf("CELL F04.seg_a.C4");
        print_d("neg", dts(V(0.0, 5.0), V(-10.0, 0.0), V(10.0, 0.0)));
        std::printf("\n");
    }
    {
        std::printf("CELL F04.seg_a.C5");
        print_d("maxc", dts(V(0.0, 1.0), V(-maxc, 0.0), V(maxc, 0.0)));
        print_d("dmax", dts(V(0.0, 1.0), V(dmax, 0.0), V(1.0, 0.0)));
        print_d("dmin", dts(V(0.0, 1.0), V(dmin, 0.0), V(1.0, 0.0)));
        print_d("denorm", dts(V(0.0, 1.0), V(denorm, 0.0), V(1.0, 0.0)));
        std::printf("\n");
    }

    // ----- F04 vary seg_b -----
    {
        std::printf("CELL F04.seg_b.C1");
        print_d("nan_x", dts(q, origin, V(nan, 0.0)));
        print_d("nan_y", dts(q, origin, V(10.0, nan)));
        std::printf("\n");
    }
    {
        std::printf("CELL F04.seg_b.C2");
        print_d("pinf_x", dts(q, origin, V(inf, 0.0)));
        print_d("ninf_x", dts(q, origin, V(ninfv, 0.0)));
        print_d("pinf_y", dts(q, origin, V(10.0, inf)));
        print_d("ninf_y", dts(q, origin, V(10.0, ninfv)));
        std::printf("\n");
    }
    {
        std::printf("CELL F04.seg_b.C3");
        print_d("pz", dts(q, origin, V(10.0, pz())));
        print_d("nz", dts(q, origin, V(10.0, nz())));
        std::printf("\n");
    }
    {
        std::printf("CELL F04.seg_b.C4");
        print_d("neg", dts(V(0.0, 5.0), V(-10.0, 0.0), V(-1.0, 0.0)));
        std::printf("\n");
    }
    {
        std::printf("CELL F04.seg_b.C5");
        print_d("maxc", dts(V(0.0, 1.0), V(-maxc, 0.0), V(maxc, 0.0)));
        print_d("dmax", dts(V(0.0, 1.0), origin, V(dmax, 0.0)));
        print_d("dmin", dts(V(0.0, 1.0), origin, V(dmin, 0.0)));
        print_d("denorm", dts(V(0.0, 1.0), origin, V(denorm, 0.0)));
        std::printf("\n");
    }

    {
        const double ab = dts(q, origin, ten0);
        const double ba = dts(q, ten0, origin);
        std::printf("CELL F04.C8");
        print_d("ab", ab);
        print_d("ba", ba);
        print_b("swap_eq", same_d(ab, ba));
        std::printf("\n");
    }
    {
        const double pos = dts(q, origin, ten0);
        const double neg = dts(V(-5.0, -10.0), origin, V(-10.0, 0.0));
        const double refl = dts(V(5.0, -10.0), origin, ten0);
        std::printf("CELL F04.C9");
        print_d("pos", pos);
        print_d("neg", neg);
        print_d("refl_y", refl);
        print_b("sign_eq", same_d(pos, neg));
        print_b("hand_eq", same_d(pos, refl));
        std::printf("\n");
    }
    {
        const Point2D a = V(2.0, 3.0);
        std::printf("CELL F04.C10");
        print_d("zero_len", dts(V(9.0, 9.0), a, a));
        print_d("on_a", dts(a, a, V(12.0, 3.0)));
        print_d("on_b", dts(V(12.0, 3.0), a, V(12.0, 3.0)));
        print_d("on_mid", dts(V(5.0, 0.0), origin, ten0));
        std::printf("\n");
    }
    {
        std::printf("CELL F04.C11");
        print_d("beyond_b", dts(V(20.0, 4.0), origin, ten0));
        print_d("beyond_a", dts(V(-5.0, 4.0), origin, ten0));
        print_d("envelope", dts(V(0.0, 1.0), V(-maxc, 0.0), V(maxc, 0.0)));
        print_d("unit", dts(q, origin, ten0));
        std::printf("\n");
    }

    // ----- F05 intersect_lines, vary p1 -----
    const Point2D a1 = V(0.0, 0.0);
    const Point2D a2 = V(2.0, 2.0);
    const Point2D b1 = V(0.0, 2.0);
    const Point2D b2 = V(2.0, 0.0);

    {
        Point2D out = V(7.0, 7.0);
        const bool okx = ilines(V(nan, 0.0), a2, b1, b2, out);
        const Point2D ox = out;
        out = V(7.0, 7.0);
        const bool oky = ilines(V(0.0, nan), a2, b1, b2, out);
        std::printf("CELL F05.p1.C1");
        print_b("nan_x", okx);
        print_p("nan_x_out", ox);
        print_b("nan_y", oky);
        print_p("nan_y_out", out);
        std::printf("\n");
    }
    {
        Point2D out = V(7.0, 7.0);
        const bool px = ilines(V(inf, 0.0), a2, b1, b2, out);
        const Point2D ox = out;
        out = V(7.0, 7.0);
        const bool nx = ilines(V(ninfv, 0.0), a2, b1, b2, out);
        const Point2D onx = out;
        out = V(7.0, 7.0);
        const bool py = ilines(V(0.0, inf), a2, b1, b2, out);
        const Point2D oy = out;
        out = V(7.0, 7.0);
        const bool ny = ilines(V(0.0, ninfv), a2, b1, b2, out);
        std::printf("CELL F05.p1.C2");
        print_b("pinf_x", px);
        print_p("pinf_x_out", ox);
        print_b("ninf_x", nx);
        print_p("ninf_x_out", onx);
        print_b("pinf_y", py);
        print_p("pinf_y_out", oy);
        print_b("ninf_y", ny);
        print_p("ninf_y_out", out);
        std::printf("\n");
    }
    {
        Point2D outp = V(7.0, 7.0);
        const bool pp = ilines(V(pz(), pz()), a2, b1, b2, outp);
        Point2D outn = V(7.0, 7.0);
        const bool nn = ilines(V(nz(), nz()), a2, b1, b2, outn);
        std::printf("CELL F05.p1.C3");
        print_b("pz", pp);
        print_p("pz_out", outp);
        print_b("nz", nn);
        print_p("nz_out", outn);
        print_b("same", same_p(outp, outn));
        std::printf("\n");
    }
    {
        Point2D out = V(7.0, 7.0);
        const bool ok = ilines(V(-2.0, -2.0), V(2.0, 2.0), V(-2.0, 2.0), V(2.0, -2.0), out);
        std::printf("CELL F05.p1.C4");
        print_b("ok", ok);
        print_p("out", out);
        std::printf("\n");
    }
    {
        Point2D outm = V(7.0, 7.0);
        const bool maxc_ok = ilines(V(-maxc, 0.0), V(maxc, 0.0), V(0.0, -maxc), V(0.0, maxc), outm);
        Point2D outd = V(7.0, 7.0);
        const bool dmax_ok = ilines(V(dmax, 0.0), V(dmax, 1.0), V(0.0, 0.0), V(1.0, 2.0), outd);
        Point2D outn = V(7.0, 7.0);
        const bool dmin_ok = ilines(V(dmin, 0.0), V(1.0, 0.0), V(0.0, -1.0), V(0.0, 1.0), outn);
        Point2D outs = V(7.0, 7.0);
        const bool den_ok = ilines(V(denorm, 0.0), V(1.0, 0.0), V(0.0, -1.0), V(0.0, 1.0), outs);
        std::printf("CELL F05.p1.C5");
        print_b("maxc", maxc_ok);
        print_p("maxc_out", outm);
        print_b("dmax", dmax_ok);
        print_p("dmax_out", outd);
        print_b("dmin", dmin_ok);
        print_p("dmin_out", outn);
        print_b("denorm", den_ok);
        print_p("denorm_out", outs);
        std::printf("\n");
    }

    // ----- F05 vary p2 -----
    {
        Point2D out = V(7.0, 7.0);
        const bool okx = ilines(a1, V(nan, 2.0), b1, b2, out);
        const Point2D ox = out;
        out = V(7.0, 7.0);
        const bool oky = ilines(a1, V(2.0, nan), b1, b2, out);
        std::printf("CELL F05.p2.C1");
        print_b("nan_x", okx);
        print_p("nan_x_out", ox);
        print_b("nan_y", oky);
        print_p("nan_y_out", out);
        std::printf("\n");
    }
    {
        Point2D out = V(7.0, 7.0);
        const bool px = ilines(a1, V(inf, 2.0), b1, b2, out);
        const Point2D ox = out;
        out = V(7.0, 7.0);
        const bool nx = ilines(a1, V(ninfv, 2.0), b1, b2, out);
        const Point2D onx = out;
        out = V(7.0, 7.0);
        const bool py = ilines(a1, V(2.0, inf), b1, b2, out);
        const Point2D oy = out;
        out = V(7.0, 7.0);
        const bool ny = ilines(a1, V(2.0, ninfv), b1, b2, out);
        std::printf("CELL F05.p2.C2");
        print_b("pinf_x", px);
        print_p("pinf_x_out", ox);
        print_b("ninf_x", nx);
        print_p("ninf_x_out", onx);
        print_b("pinf_y", py);
        print_p("pinf_y_out", oy);
        print_b("ninf_y", ny);
        print_p("ninf_y_out", out);
        std::printf("\n");
    }
    {
        Point2D outp = V(7.0, 7.0);
        const bool pp = ilines(V(-2.0, 0.0), V(pz(), pz()), V(-2.0, -2.0), V(2.0, 2.0), outp);
        Point2D outn = V(7.0, 7.0);
        const bool nn = ilines(V(-2.0, 0.0), V(nz(), nz()), V(-2.0, -2.0), V(2.0, 2.0), outn);
        std::printf("CELL F05.p2.C3");
        print_b("pz", pp);
        print_p("pz_out", outp);
        print_b("nz", nn);
        print_p("nz_out", outn);
        print_b("same", same_p(outp, outn));
        std::printf("\n");
    }
    {
        Point2D out = V(7.0, 7.0);
        const bool ok = ilines(V(2.0, 2.0), V(-2.0, -2.0), V(-2.0, 2.0), V(2.0, -2.0), out);
        std::printf("CELL F05.p2.C4");
        print_b("ok", ok);
        print_p("out", out);
        std::printf("\n");
    }
    {
        Point2D outm = V(7.0, 7.0);
        const bool maxc_ok = ilines(V(-maxc, 0.0), V(maxc, 0.0), V(0.0, -maxc), V(0.0, maxc), outm);
        Point2D outd = V(7.0, 7.0);
        const bool dmax_ok = ilines(V(-1.0, 0.0), V(dmax, 0.0), V(0.0, -1.0), V(0.0, 1.0), outd);
        Point2D outn = V(7.0, 7.0);
        const bool dmin_ok = ilines(origin, V(dmin, 0.0), V(0.0, -1.0), V(0.0, 1.0), outn);
        Point2D outs = V(7.0, 7.0);
        const bool den_ok = ilines(origin, V(denorm, 0.0), V(0.0, -1.0), V(0.0, 1.0), outs);
        std::printf("CELL F05.p2.C5");
        print_b("maxc", maxc_ok);
        print_p("maxc_out", outm);
        print_b("dmax", dmax_ok);
        print_p("dmax_out", outd);
        print_b("dmin", dmin_ok);
        print_p("dmin_out", outn);
        print_b("denorm", den_ok);
        print_p("denorm_out", outs);
        std::printf("\n");
    }

    // ----- F05 vary p3 -----
    {
        Point2D out = V(7.0, 7.0);
        const bool okx = ilines(a1, a2, V(nan, 2.0), b2, out);
        const Point2D ox = out;
        out = V(7.0, 7.0);
        const bool oky = ilines(a1, a2, V(0.0, nan), b2, out);
        std::printf("CELL F05.p3.C1");
        print_b("nan_x", okx);
        print_p("nan_x_out", ox);
        print_b("nan_y", oky);
        print_p("nan_y_out", out);
        std::printf("\n");
    }
    {
        Point2D out = V(7.0, 7.0);
        const bool px = ilines(a1, a2, V(inf, 2.0), b2, out);
        const Point2D ox = out;
        out = V(7.0, 7.0);
        const bool nx = ilines(a1, a2, V(ninfv, 2.0), b2, out);
        const Point2D onx = out;
        out = V(7.0, 7.0);
        const bool py = ilines(a1, a2, V(0.0, inf), b2, out);
        const Point2D oy = out;
        out = V(7.0, 7.0);
        const bool ny = ilines(a1, a2, V(0.0, ninfv), b2, out);
        std::printf("CELL F05.p3.C2");
        print_b("pinf_x", px);
        print_p("pinf_x_out", ox);
        print_b("ninf_x", nx);
        print_p("ninf_x_out", onx);
        print_b("pinf_y", py);
        print_p("pinf_y_out", oy);
        print_b("ninf_y", ny);
        print_p("ninf_y_out", out);
        std::printf("\n");
    }
    {
        Point2D outp = V(7.0, 7.0);
        const bool pp = ilines(V(-2.0, -2.0), V(2.0, 2.0), V(pz(), pz()), V(2.0, -2.0), outp);
        Point2D outn = V(7.0, 7.0);
        const bool nn = ilines(V(-2.0, -2.0), V(2.0, 2.0), V(nz(), nz()), V(2.0, -2.0), outn);
        std::printf("CELL F05.p3.C3");
        print_b("pz", pp);
        print_p("pz_out", outp);
        print_b("nz", nn);
        print_p("nz_out", outn);
        print_b("same", same_p(outp, outn));
        std::printf("\n");
    }
    {
        Point2D out = V(7.0, 7.0);
        const bool ok = ilines(V(-2.0, -2.0), V(2.0, 2.0), V(-2.0, 2.0), V(2.0, -2.0), out);
        std::printf("CELL F05.p3.C4");
        print_b("ok", ok);
        print_p("out", out);
        std::printf("\n");
    }
    {
        Point2D outm = V(7.0, 7.0);
        const bool maxc_ok = ilines(V(-maxc, 0.0), V(maxc, 0.0), V(0.0, -maxc), V(0.0, maxc), outm);
        Point2D outd = V(7.0, 7.0);
        const bool dmax_ok = ilines(V(0.0, -1.0), V(0.0, 1.0), V(dmax, 0.0), V(dmax, 1.0), outd);
        Point2D outn = V(7.0, 7.0);
        const bool dmin_ok = ilines(V(-1.0, 0.0), V(1.0, 0.0), V(dmin, 0.0), V(0.0, 1.0), outn);
        Point2D outs = V(7.0, 7.0);
        const bool den_ok = ilines(V(-1.0, 0.0), V(1.0, 0.0), V(denorm, 0.0), V(0.0, 1.0), outs);
        std::printf("CELL F05.p3.C5");
        print_b("maxc", maxc_ok);
        print_p("maxc_out", outm);
        print_b("dmax", dmax_ok);
        print_p("dmax_out", outd);
        print_b("dmin", dmin_ok);
        print_p("dmin_out", outn);
        print_b("denorm", den_ok);
        print_p("denorm_out", outs);
        std::printf("\n");
    }

    // ----- F05 vary p4 -----
    {
        Point2D out = V(7.0, 7.0);
        const bool okx = ilines(a1, a2, b1, V(nan, 0.0), out);
        const Point2D ox = out;
        out = V(7.0, 7.0);
        const bool oky = ilines(a1, a2, b1, V(2.0, nan), out);
        std::printf("CELL F05.p4.C1");
        print_b("nan_x", okx);
        print_p("nan_x_out", ox);
        print_b("nan_y", oky);
        print_p("nan_y_out", out);
        std::printf("\n");
    }
    {
        Point2D out = V(7.0, 7.0);
        const bool px = ilines(a1, a2, b1, V(inf, 0.0), out);
        const Point2D ox = out;
        out = V(7.0, 7.0);
        const bool nx = ilines(a1, a2, b1, V(ninfv, 0.0), out);
        const Point2D onx = out;
        out = V(7.0, 7.0);
        const bool py = ilines(a1, a2, b1, V(2.0, inf), out);
        const Point2D oy = out;
        out = V(7.0, 7.0);
        const bool ny = ilines(a1, a2, b1, V(2.0, ninfv), out);
        std::printf("CELL F05.p4.C2");
        print_b("pinf_x", px);
        print_p("pinf_x_out", ox);
        print_b("ninf_x", nx);
        print_p("ninf_x_out", onx);
        print_b("pinf_y", py);
        print_p("pinf_y_out", oy);
        print_b("ninf_y", ny);
        print_p("ninf_y_out", out);
        std::printf("\n");
    }
    {
        Point2D outp = V(7.0, 7.0);
        const bool pp = ilines(V(-2.0, 0.0), V(2.0, 0.0), V(0.0, -2.0), V(pz(), pz()), outp);
        Point2D outn = V(7.0, 7.0);
        const bool nn = ilines(V(-2.0, 0.0), V(2.0, 0.0), V(0.0, -2.0), V(nz(), nz()), outn);
        std::printf("CELL F05.p4.C3");
        print_b("pz", pp);
        print_p("pz_out", outp);
        print_b("nz", nn);
        print_p("nz_out", outn);
        print_b("same", same_p(outp, outn));
        std::printf("\n");
    }
    {
        Point2D out = V(7.0, 7.0);
        const bool ok = ilines(V(-2.0, -2.0), V(2.0, 2.0), V(2.0, -2.0), V(-2.0, 2.0), out);
        std::printf("CELL F05.p4.C4");
        print_b("ok", ok);
        print_p("out", out);
        std::printf("\n");
    }
    {
        Point2D outm = V(7.0, 7.0);
        const bool maxc_ok = ilines(V(-maxc, 0.0), V(maxc, 0.0), V(0.0, -maxc), V(0.0, maxc), outm);
        Point2D outd = V(7.0, 7.0);
        const bool dmax_ok = ilines(V(0.0, -1.0), V(0.0, 1.0), V(-1.0, 0.0), V(dmax, 0.0), outd);
        Point2D outn = V(7.0, 7.0);
        const bool dmin_ok = ilines(V(-1.0, 0.0), V(1.0, 0.0), origin, V(dmin, 0.0), outn);
        Point2D outs = V(7.0, 7.0);
        const bool den_ok = ilines(V(-1.0, 0.0), V(1.0, 0.0), origin, V(denorm, 0.0), outs);
        std::printf("CELL F05.p4.C5");
        print_b("maxc", maxc_ok);
        print_p("maxc_out", outm);
        print_b("dmax", dmax_ok);
        print_p("dmax_out", outd);
        print_b("dmin", dmin_ok);
        print_p("dmin_out", outn);
        print_b("denorm", den_ok);
        print_p("denorm_out", outs);
        std::printf("\n");
    }

    // ----- F05 vary initial out_intersection -----
    {
        Point2D out = V(nan, nan);
        const bool ok = ilines(a1, a2, b1, b2, out);
        std::printf("CELL F05.out_intersection.C1");
        print_b("ok", ok);
        print_p("out", out);
        std::printf("\n");
    }
    {
        Point2D outp = V(inf, inf);
        const bool okp = ilines(a1, a2, b1, b2, outp);
        Point2D outn = V(ninfv, ninfv);
        const bool okn = ilines(a1, a2, b1, b2, outn);
        std::printf("CELL F05.out_intersection.C2");
        print_b("pinf", okp);
        print_p("pinf_out", outp);
        print_b("ninf", okn);
        print_p("ninf_out", outn);
        std::printf("\n");
    }
    {
        Point2D outp = V(pz(), pz());
        const bool okp = ilines(a1, a2, b1, b2, outp);
        Point2D outn = V(nz(), nz());
        const bool okn = ilines(a1, a2, b1, b2, outn);
        std::printf("CELL F05.out_intersection.C3");
        print_b("pz", okp);
        print_p("pz_out", outp);
        print_b("nz", okn);
        print_p("nz_out", outn);
        print_b("same", same_p(outp, outn));
        std::printf("\n");
    }
    {
        Point2D out = V(-9.0, -8.0);
        const bool ok = ilines(a1, a2, b1, b2, out);
        std::printf("CELL F05.out_intersection.C4");
        print_b("ok", ok);
        print_p("out", out);
        std::printf("\n");
    }
    {
        Point2D outm = V(maxc, -maxc);
        const bool okm = ilines(a1, a2, b1, b2, outm);
        Point2D outd = V(dmax, dmax);
        const bool okd = ilines(a1, a2, b1, b2, outd);
        Point2D outn = V(dmin, denorm);
        const bool okn = ilines(a1, a2, b1, b2, outn);
        std::printf("CELL F05.out_intersection.C5");
        print_b("maxc", okm);
        print_p("maxc_out", outm);
        print_b("dmax", okd);
        print_p("dmax_out", outd);
        print_b("tiny", okn);
        print_p("tiny_out", outn);
        std::printf("\n");
    }

    {
        Point2D out12 = V(7.0, 7.0);
        const bool ok12 = ilines(a1, a2, b1, b2, out12);
        Point2D out21 = V(7.0, 7.0);
        const bool ok21 = ilines(b1, b2, a1, a2, out21);
        Point2D out_rev = V(7.0, 7.0);
        const bool ok_rev = ilines(a2, a1, b1, b2, out_rev);
        std::printf("CELL F05.C8");
        print_b("ok12", ok12);
        print_p("hit12", out12);
        print_b("ok21", ok21);
        print_p("hit21", out21);
        print_b("ok_rev", ok_rev);
        print_p("hit_rev", out_rev);
        print_b("swap_lines_eq", same_p(out12, out21));
        print_b("rev_p1p2_eq", same_p(out12, out_rev));
        std::printf("\n");
    }
    {
        Point2D outp = V(7.0, 7.0);
        const bool okp = ilines(a1, a2, b1, b2, outp);
        Point2D outn = V(7.0, 7.0);
        const bool okn = ilines(V(0.0, 0.0), V(-2.0, -2.0), V(0.0, -2.0), V(-2.0, 0.0), outn);
        Point2D outh = V(7.0, 7.0);
        const bool okh = ilines(V(0.0, 0.0), V(2.0, -2.0), V(0.0, -2.0), V(2.0, 0.0), outh);
        std::printf("CELL F05.C9");
        print_b("pos", okp);
        print_p("pos_out", outp);
        print_b("neg", okn);
        print_p("neg_out", outn);
        print_b("hand", okh);
        print_p("hand_out", outh);
        print_b("sign_eq", same_d(outp.x, -outn.x) && same_d(outp.y, -outn.y));
        print_b("hand_eq", same_d(outp.x, outh.x) && same_d(outp.y, -outh.y));
        std::printf("\n");
    }
    {
        Point2D outp = V(7.0, 7.0);
        const bool par = ilines(origin, ten0, V(0.0, 5.0), V(10.0, 5.0), outp);
        const Point2D par_out = outp;
        Point2D outc = V(7.0, 7.0);
        const bool coin = ilines(origin, ten0, V(2.0, 0.0), V(8.0, 0.0), outc);
        const Point2D coin_out = outc;
        Point2D outz = V(7.0, 7.0);
        const bool zero = ilines(origin, origin, b1, b2, outz);
        std::printf("CELL F05.C10");
        print_b("parallel", par);
        print_p("parallel_out", par_out);
        print_b("coincident", coin);
        print_p("coincident_out", coin_out);
        print_b("zero_len", zero);
        print_p("zero_len_out", outz);
        std::printf("\n");
    }
    {
        Point2D outx = V(7.0, 7.0);
        const bool outside = ilines(V(0.0, 0.0), V(2.0, 2.0), V(0.0, 10.0), V(2.0, 8.0), outx);
        Point2D oute = V(7.0, 7.0);
        const bool env = ilines(V(-maxc, 0.0), V(maxc, 0.0), V(0.0, -maxc), V(0.0, maxc), oute);
        Point2D outf = V(7.0, 7.0);
        const bool farp = ilines(V(45'000'000.0, 5'000'000.0), V(45'000'100.0, 5'000'000.0),
                                 V(45'000'000.0, 5'000'050.0), V(45'000'100.0, 5'000'050.000001),
                                 outf);
        std::printf("CELL F05.C11");
        print_b("outside_segs", outside);
        print_p("outside_out", outx);
        print_b("envelope", env);
        print_p("envelope_out", oute);
        print_b("near_parallel_1e8", farp);
        print_p("near_parallel_out", outf);
        std::printf("\n");
    }
    {
        Point2D out_nan = V(7.0, 7.0);
        const bool nan_ok = ilines(V(nan, 0.0), a2, b1, b2, out_nan);
        Point2D out_par = V(7.0, 7.0);
        const bool par_ok = ilines(origin, ten0, V(0.0, 5.0), V(10.0, 5.0), out_par);
        Point2D out_ov = V(7.0, 7.0);
        const bool ov_ok = ilines(V(1.0e308, 0.0), V(1.0e308, 1.0), V(0.0, 0.0), V(1.0, 2.0), out_ov);
        Point2D out_ok = V(7.0, 7.0);
        const bool hit_ok = ilines(a1, a2, b1, b2, out_ok);
        std::printf("CELL F05.C12");
        print_b("nan_ok", nan_ok);
        print_p("nan_out", out_nan);
        print_b("nan_preserved", same_p(out_nan, V(7.0, 7.0)));
        print_b("par_ok", par_ok);
        print_p("par_out", out_par);
        print_b("par_preserved", same_p(out_par, V(7.0, 7.0)));
        print_b("ov_ok", ov_ok);
        print_p("ov_out", out_ov);
        print_b("ov_preserved", same_p(out_ov, V(7.0, 7.0)));
        print_b("hit_ok", hit_ok);
        print_p("hit_out", out_ok);
        std::printf("\n");
    }
    {
        Point2D p1 = a1;
        Point2D p2 = a2;
        Point2D p3 = b1;
        Point2D p4 = b2;
        const bool a_p1 = ilines(p1, p2, p3, p4, p1);
        const Point2D hit_p1 = p1;
        p1 = a1;
        p2 = a2;
        p3 = b1;
        p4 = b2;
        const bool a_p2 = ilines(p1, p2, p3, p4, p2);
        const Point2D hit_p2 = p2;
        p1 = a1;
        p2 = a2;
        p3 = b1;
        p4 = b2;
        const bool a_p3 = ilines(p1, p2, p3, p4, p3);
        const Point2D hit_p3 = p3;
        p1 = a1;
        p2 = a2;
        p3 = b1;
        p4 = b2;
        const bool a_p4 = ilines(p1, p2, p3, p4, p4);
        const Point2D hit_p4 = p4;
        Point2D indep = V(7.0, 7.0);
        const bool a_ind = ilines(a1, a2, b1, b2, indep);
        std::printf("CELL F05.C13");
        print_b("alias_p1", a_p1);
        print_p("hit_p1", hit_p1);
        print_b("alias_p2", a_p2);
        print_p("hit_p2", hit_p2);
        print_b("alias_p3", a_p3);
        print_p("hit_p3", hit_p3);
        print_b("alias_p4", a_p4);
        print_p("hit_p4", hit_p4);
        print_b("indep", a_ind);
        print_p("hit_ind", indep);
        print_b("p1_eq", same_p(hit_p1, indep));
        print_b("p2_eq", same_p(hit_p2, indep));
        print_b("p3_eq", same_p(hit_p3, indep));
        print_b("p4_eq", same_p(hit_p4, indep));
        std::printf("\n");
    }

    return 0;
}
