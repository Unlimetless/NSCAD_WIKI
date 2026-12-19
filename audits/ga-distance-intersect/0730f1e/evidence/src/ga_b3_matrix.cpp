// Probe-matrix batch 3: Geometry::intersect_segments.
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
    const double nan = qnan();
    const double inf = pinf();
    const double ninfv = ninf();
    const double maxc = MAX_COORDINATE;
    const double dmax = std::numeric_limits<double>::max();
    const double dmin = std::numeric_limits<double>::min();
    const double denorm = std::numeric_limits<double>::denorm_min();
    const double eps = GEOMETRIC_EPS;

    const Point2D a1 = V(0.0, 0.0);
    const Point2D a2 = V(2.0, 2.0);
    const Point2D b1 = V(0.0, 2.0);
    const Point2D b2 = V(2.0, 0.0);
    const Point2D origin = V(0.0, 0.0);
    const Point2D ten0 = V(10.0, 0.0);

    // ----- vary p1 -----
    {
        Point2D out = V(7.0, 7.0);
        const bool okx = iseg(V(nan, 0.0), a2, b1, b2, out);
        const Point2D ox = out;
        out = V(7.0, 7.0);
        const bool oky = iseg(V(0.0, nan), a2, b1, b2, out);
        std::printf("CELL F06.p1.C1");
        print_b("nan_x", okx);
        print_p("nan_x_out", ox);
        print_b("nan_y", oky);
        print_p("nan_y_out", out);
        std::printf("\n");
    }
    {
        Point2D out = V(7.0, 7.0);
        const bool px = iseg(V(inf, 0.0), a2, b1, b2, out);
        const Point2D ox = out;
        out = V(7.0, 7.0);
        const bool nx = iseg(V(ninfv, 0.0), a2, b1, b2, out);
        const Point2D onx = out;
        out = V(7.0, 7.0);
        const bool py = iseg(V(0.0, inf), a2, b1, b2, out);
        const Point2D oy = out;
        out = V(7.0, 7.0);
        const bool ny = iseg(V(0.0, ninfv), a2, b1, b2, out);
        std::printf("CELL F06.p1.C2");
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
        const bool pp = iseg(V(pz(), pz()), a2, b1, b2, outp);
        Point2D outn = V(7.0, 7.0);
        const bool nn = iseg(V(nz(), nz()), a2, b1, b2, outn);
        std::printf("CELL F06.p1.C3");
        print_b("pz", pp);
        print_p("pz_out", outp);
        print_b("nz", nn);
        print_p("nz_out", outn);
        print_b("same", same_p(outp, outn));
        std::printf("\n");
    }
    {
        Point2D out = V(7.0, 7.0);
        const bool ok = iseg(V(-2.0, -2.0), V(2.0, 2.0), V(-2.0, 2.0), V(2.0, -2.0), out);
        std::printf("CELL F06.p1.C4");
        print_b("ok", ok);
        print_p("out", out);
        std::printf("\n");
    }
    {
        Point2D outm = V(7.0, 7.0);
        const bool maxc_ok = iseg(V(-maxc, 0.0), V(maxc, 0.0), V(0.0, -maxc), V(0.0, maxc), outm);
        Point2D outd = V(7.0, 7.0);
        const bool dmax_ok = iseg(V(dmax, 0.0), V(dmax, 1.0), V(0.0, 0.0), V(1.0, 2.0), outd);
        Point2D outn = V(7.0, 7.0);
        const bool dmin_ok = iseg(V(dmin, 0.0), V(1.0, 0.0), V(0.0, -1.0), V(0.0, 1.0), outn);
        Point2D outs = V(7.0, 7.0);
        const bool den_ok = iseg(V(denorm, 0.0), V(1.0, 0.0), V(0.0, -1.0), V(0.0, 1.0), outs);
        Point2D outo = V(7.0, 7.0);
        const bool opp_ok = iseg(V(-dmax, 0.0), V(dmax, 0.0), V(0.0, -1.0), V(0.0, 1.0), outo);
        std::printf("CELL F06.p1.C5");
        print_b("maxc", maxc_ok);
        print_p("maxc_out", outm);
        print_b("dmax", dmax_ok);
        print_p("dmax_out", outd);
        print_b("dmin", dmin_ok);
        print_p("dmin_out", outn);
        print_b("denorm", den_ok);
        print_p("denorm_out", outs);
        print_b("opp_dmax", opp_ok);
        print_p("opp_out", outo);
        std::printf("\n");
    }

    // ----- vary p2 -----
    {
        Point2D out = V(7.0, 7.0);
        const bool okx = iseg(a1, V(nan, 2.0), b1, b2, out);
        const Point2D ox = out;
        out = V(7.0, 7.0);
        const bool oky = iseg(a1, V(2.0, nan), b1, b2, out);
        std::printf("CELL F06.p2.C1");
        print_b("nan_x", okx);
        print_p("nan_x_out", ox);
        print_b("nan_y", oky);
        print_p("nan_y_out", out);
        std::printf("\n");
    }
    {
        Point2D out = V(7.0, 7.0);
        const bool px = iseg(a1, V(inf, 2.0), b1, b2, out);
        const Point2D ox = out;
        out = V(7.0, 7.0);
        const bool nx = iseg(a1, V(ninfv, 2.0), b1, b2, out);
        const Point2D onx = out;
        out = V(7.0, 7.0);
        const bool py = iseg(a1, V(2.0, inf), b1, b2, out);
        const Point2D oy = out;
        out = V(7.0, 7.0);
        const bool ny = iseg(a1, V(2.0, ninfv), b1, b2, out);
        std::printf("CELL F06.p2.C2");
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
        const bool pp = iseg(V(-2.0, 0.0), V(pz(), pz()), V(-2.0, -2.0), V(2.0, 2.0), outp);
        Point2D outn = V(7.0, 7.0);
        const bool nn = iseg(V(-2.0, 0.0), V(nz(), nz()), V(-2.0, -2.0), V(2.0, 2.0), outn);
        std::printf("CELL F06.p2.C3");
        print_b("pz", pp);
        print_p("pz_out", outp);
        print_b("nz", nn);
        print_p("nz_out", outn);
        print_b("same", same_p(outp, outn));
        std::printf("\n");
    }
    {
        Point2D out = V(7.0, 7.0);
        const bool ok = iseg(V(2.0, 2.0), V(-2.0, -2.0), V(-2.0, 2.0), V(2.0, -2.0), out);
        std::printf("CELL F06.p2.C4");
        print_b("ok", ok);
        print_p("out", out);
        std::printf("\n");
    }
    {
        Point2D outm = V(7.0, 7.0);
        const bool maxc_ok = iseg(V(-maxc, 0.0), V(maxc, 0.0), V(0.0, -maxc), V(0.0, maxc), outm);
        Point2D outd = V(7.0, 7.0);
        const bool dmax_ok = iseg(V(-1.0, 0.0), V(dmax, 0.0), V(0.0, -1.0), V(0.0, 1.0), outd);
        Point2D outn = V(7.0, 7.0);
        const bool dmin_ok = iseg(origin, V(dmin, 0.0), V(0.0, -1.0), V(0.0, 1.0), outn);
        Point2D outs = V(7.0, 7.0);
        const bool den_ok = iseg(origin, V(denorm, 0.0), V(0.0, -1.0), V(0.0, 1.0), outs);
        std::printf("CELL F06.p2.C5");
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

    // ----- vary p3 -----
    {
        Point2D out = V(7.0, 7.0);
        const bool okx = iseg(a1, a2, V(nan, 2.0), b2, out);
        const Point2D ox = out;
        out = V(7.0, 7.0);
        const bool oky = iseg(a1, a2, V(0.0, nan), b2, out);
        std::printf("CELL F06.p3.C1");
        print_b("nan_x", okx);
        print_p("nan_x_out", ox);
        print_b("nan_y", oky);
        print_p("nan_y_out", out);
        std::printf("\n");
    }
    {
        Point2D out = V(7.0, 7.0);
        const bool px = iseg(a1, a2, V(inf, 2.0), b2, out);
        const Point2D ox = out;
        out = V(7.0, 7.0);
        const bool nx = iseg(a1, a2, V(ninfv, 2.0), b2, out);
        const Point2D onx = out;
        out = V(7.0, 7.0);
        const bool py = iseg(a1, a2, V(0.0, inf), b2, out);
        const Point2D oy = out;
        out = V(7.0, 7.0);
        const bool ny = iseg(a1, a2, V(0.0, ninfv), b2, out);
        std::printf("CELL F06.p3.C2");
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
        const bool pp = iseg(V(-2.0, -2.0), V(2.0, 2.0), V(pz(), pz()), V(2.0, -2.0), outp);
        Point2D outn = V(7.0, 7.0);
        const bool nn = iseg(V(-2.0, -2.0), V(2.0, 2.0), V(nz(), nz()), V(2.0, -2.0), outn);
        std::printf("CELL F06.p3.C3");
        print_b("pz", pp);
        print_p("pz_out", outp);
        print_b("nz", nn);
        print_p("nz_out", outn);
        print_b("same", same_p(outp, outn));
        std::printf("\n");
    }
    {
        Point2D out = V(7.0, 7.0);
        const bool ok = iseg(V(-2.0, -2.0), V(2.0, 2.0), V(-2.0, 2.0), V(2.0, -2.0), out);
        std::printf("CELL F06.p3.C4");
        print_b("ok", ok);
        print_p("out", out);
        std::printf("\n");
    }
    {
        Point2D outm = V(7.0, 7.0);
        const bool maxc_ok = iseg(V(-maxc, 0.0), V(maxc, 0.0), V(0.0, -maxc), V(0.0, maxc), outm);
        Point2D outd = V(7.0, 7.0);
        const bool dmax_ok = iseg(V(0.0, -1.0), V(0.0, 1.0), V(dmax, 0.0), V(dmax, 1.0), outd);
        Point2D outn = V(7.0, 7.0);
        const bool dmin_ok = iseg(V(-1.0, 0.0), V(1.0, 0.0), V(dmin, 0.0), V(0.0, 1.0), outn);
        Point2D outs = V(7.0, 7.0);
        const bool den_ok = iseg(V(-1.0, 0.0), V(1.0, 0.0), V(denorm, 0.0), V(0.0, 1.0), outs);
        std::printf("CELL F06.p3.C5");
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

    // ----- vary p4 -----
    {
        Point2D out = V(7.0, 7.0);
        const bool okx = iseg(a1, a2, b1, V(nan, 0.0), out);
        const Point2D ox = out;
        out = V(7.0, 7.0);
        const bool oky = iseg(a1, a2, b1, V(2.0, nan), out);
        std::printf("CELL F06.p4.C1");
        print_b("nan_x", okx);
        print_p("nan_x_out", ox);
        print_b("nan_y", oky);
        print_p("nan_y_out", out);
        std::printf("\n");
    }
    {
        Point2D out = V(7.0, 7.0);
        const bool px = iseg(a1, a2, b1, V(inf, 0.0), out);
        const Point2D ox = out;
        out = V(7.0, 7.0);
        const bool nx = iseg(a1, a2, b1, V(ninfv, 0.0), out);
        const Point2D onx = out;
        out = V(7.0, 7.0);
        const bool py = iseg(a1, a2, b1, V(2.0, inf), out);
        const Point2D oy = out;
        out = V(7.0, 7.0);
        const bool ny = iseg(a1, a2, b1, V(2.0, ninfv), out);
        std::printf("CELL F06.p4.C2");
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
        const bool pp = iseg(V(-2.0, 0.0), V(2.0, 0.0), V(0.0, -2.0), V(pz(), pz()), outp);
        Point2D outn = V(7.0, 7.0);
        const bool nn = iseg(V(-2.0, 0.0), V(2.0, 0.0), V(0.0, -2.0), V(nz(), nz()), outn);
        std::printf("CELL F06.p4.C3");
        print_b("pz", pp);
        print_p("pz_out", outp);
        print_b("nz", nn);
        print_p("nz_out", outn);
        print_b("same", same_p(outp, outn));
        std::printf("\n");
    }
    {
        Point2D out = V(7.0, 7.0);
        const bool ok = iseg(V(-2.0, -2.0), V(2.0, 2.0), V(2.0, -2.0), V(-2.0, 2.0), out);
        std::printf("CELL F06.p4.C4");
        print_b("ok", ok);
        print_p("out", out);
        std::printf("\n");
    }
    {
        Point2D outm = V(7.0, 7.0);
        const bool maxc_ok = iseg(V(-maxc, 0.0), V(maxc, 0.0), V(0.0, -maxc), V(0.0, maxc), outm);
        Point2D outd = V(7.0, 7.0);
        const bool dmax_ok = iseg(V(0.0, -1.0), V(0.0, 1.0), V(-1.0, 0.0), V(dmax, 0.0), outd);
        Point2D outn = V(7.0, 7.0);
        const bool dmin_ok = iseg(V(-1.0, 0.0), V(1.0, 0.0), origin, V(dmin, 0.0), outn);
        Point2D outs = V(7.0, 7.0);
        const bool den_ok = iseg(V(-1.0, 0.0), V(1.0, 0.0), origin, V(denorm, 0.0), outs);
        std::printf("CELL F06.p4.C5");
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

    // ----- vary initial out_intersection -----
    {
        Point2D out = V(nan, nan);
        const bool ok = iseg(a1, a2, b1, b2, out);
        std::printf("CELL F06.out_intersection.C1");
        print_b("ok", ok);
        print_p("out", out);
        std::printf("\n");
    }
    {
        Point2D outp = V(inf, inf);
        const bool okp = iseg(a1, a2, b1, b2, outp);
        Point2D outn = V(ninfv, ninfv);
        const bool okn = iseg(a1, a2, b1, b2, outn);
        std::printf("CELL F06.out_intersection.C2");
        print_b("pinf", okp);
        print_p("pinf_out", outp);
        print_b("ninf", okn);
        print_p("ninf_out", outn);
        std::printf("\n");
    }
    {
        Point2D outp = V(pz(), pz());
        const bool okp = iseg(a1, a2, b1, b2, outp);
        Point2D outn = V(nz(), nz());
        const bool okn = iseg(a1, a2, b1, b2, outn);
        std::printf("CELL F06.out_intersection.C3");
        print_b("pz", okp);
        print_p("pz_out", outp);
        print_b("nz", okn);
        print_p("nz_out", outn);
        print_b("same", same_p(outp, outn));
        std::printf("\n");
    }
    {
        Point2D out = V(-9.0, -8.0);
        const bool ok = iseg(a1, a2, b1, b2, out);
        std::printf("CELL F06.out_intersection.C4");
        print_b("ok", ok);
        print_p("out", out);
        std::printf("\n");
    }
    {
        Point2D outm = V(maxc, -maxc);
        const bool okm = iseg(a1, a2, b1, b2, outm);
        Point2D outd = V(dmax, dmax);
        const bool okd = iseg(a1, a2, b1, b2, outd);
        Point2D outn = V(dmin, denorm);
        const bool okn = iseg(a1, a2, b1, b2, outn);
        std::printf("CELL F06.out_intersection.C5");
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
        const bool ok12 = iseg(a1, a2, b1, b2, out12);
        Point2D out21 = V(7.0, 7.0);
        const bool ok21 = iseg(b1, b2, a1, a2, out21);
        Point2D out_rev = V(7.0, 7.0);
        const bool ok_rev = iseg(a2, a1, b1, b2, out_rev);
        Point2D out_rev2 = V(7.0, 7.0);
        const bool ok_rev2 = iseg(a1, a2, b2, b1, out_rev2);
        std::printf("CELL F06.C8");
        print_b("ok12", ok12);
        print_p("hit12", out12);
        print_b("ok21", ok21);
        print_p("hit21", out21);
        print_b("ok_rev", ok_rev);
        print_p("hit_rev", out_rev);
        print_b("ok_rev2", ok_rev2);
        print_p("hit_rev2", out_rev2);
        print_b("swap_segs_eq", same_p(out12, out21));
        print_b("rev_p1p2_eq", same_p(out12, out_rev));
        print_b("rev_p3p4_eq", same_p(out12, out_rev2));
        std::printf("\n");
    }
    {
        Point2D outp = V(7.0, 7.0);
        const bool okp = iseg(a1, a2, b1, b2, outp);
        Point2D outn = V(7.0, 7.0);
        const bool okn = iseg(V(0.0, 0.0), V(-2.0, -2.0), V(0.0, -2.0), V(-2.0, 0.0), outn);
        Point2D outh = V(7.0, 7.0);
        const bool okh = iseg(V(0.0, 0.0), V(2.0, -2.0), V(0.0, -2.0), V(2.0, 0.0), outh);
        std::printf("CELL F06.C9");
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
        const bool par = iseg(origin, ten0, V(0.0, 5.0), V(10.0, 5.0), outp);
        const Point2D par_out = outp;
        Point2D outc = V(7.0, 7.0);
        const bool coin = iseg(origin, ten0, V(2.0, 0.0), V(8.0, 0.0), outc);
        const Point2D coin_out = outc;
        Point2D outz = V(7.0, 7.0);
        const bool zero = iseg(origin, origin, b1, b2, outz);
        const Point2D zero_out = outz;
        Point2D outt = V(7.0, 7.0);
        const bool touch = iseg(origin, V(2.0, 0.0), V(2.0, 0.0), V(2.0, 2.0), outt);
        const Point2D touch_out = outt;
        Point2D outj = V(7.0, 7.0);
        const bool tjun = iseg(origin, ten0, V(5.0, 0.0), V(5.0, 4.0), outj);
        std::printf("CELL F06.C10");
        print_b("parallel", par);
        print_p("parallel_out", par_out);
        print_b("collinear_overlap", coin);
        print_p("collinear_out", coin_out);
        print_b("zero_len", zero);
        print_p("zero_len_out", zero_out);
        print_b("endpoint_touch", touch);
        print_p("touch_out", touch_out);
        print_b("t_junction", tjun);
        print_p("tjun_out", outj);
        std::printf("\n");
    }
    {
        Point2D outx = V(7.0, 7.0);
        const bool outside = iseg(V(0.0, 0.0), V(2.0, 2.0), V(0.0, 10.0), V(2.0, 8.0), outx);
        const Point2D outside_out = outx;
        Point2D oute = V(7.0, 7.0);
        const bool env = iseg(V(-maxc, 0.0), V(maxc, 0.0), V(0.0, -maxc), V(0.0, maxc), oute);
        const Point2D env_out = oute;
        Point2D outf = V(7.0, 7.0);
        const bool farp = iseg(V(45'000'000.0, 5'000'000.0), V(45'000'100.0, 5'000'000.0),
                               V(45'000'000.0, 5'000'050.0), V(45'000'100.0, 5'000'050.000001),
                               outf);
        const Point2D far_out = outf;
        // Long edge: line crossing 0.5 m past the end. t = 1 + 5e-7 on a 1e6 m edge.
        Point2D outl = V(7.0, 7.0);
        const bool long_miss = iseg(V(0.0, 0.0), V(1.0e6, 0.0), V(1.0e6 + 0.5, -1.0),
                                    V(1.0e6 + 0.5, 1.0), outl);
        const Point2D long_out = outl;
        // Short edge: 0.5 um past the end of a 0.1 m segment.
        Point2D outs = V(7.0, 7.0);
        const bool short_miss = iseg(V(0.0, 0.0), V(0.1, 0.0), V(0.1 + 5.0e-7, -1.0),
                                     V(0.1 + 5.0e-7, 1.0), outs);
        const Point2D short_out = outs;
        // Inclusive window: t = 1 + GEOMETRIC_EPS on a 1 m edge (1 um past the end).
        Point2D outw = V(7.0, 7.0);
        const bool win_eq = iseg(V(0.0, 0.0), V(1.0, 0.0), V(1.0 + eps, -1.0), V(1.0 + eps, 1.0),
                                 outw);
        const Point2D win_out = outw;
        // Just outside the parametric window: t = 1 + 2*GEOMETRIC_EPS on a 1 m edge.
        Point2D outo = V(7.0, 7.0);
        const bool win_outb = iseg(V(0.0, 0.0), V(1.0, 0.0), V(1.0 + 2.0 * eps, -1.0),
                                   V(1.0 + 2.0 * eps, 1.0), outo);
        std::printf("CELL F06.C11");
        print_b("outside_segs", outside);
        print_p("outside_out", outside_out);
        print_b("envelope", env);
        print_p("envelope_out", env_out);
        print_b("near_parallel_1e8", farp);
        print_p("near_parallel_out", far_out);
        print_b("long_0p5m_past", long_miss);
        print_p("long_out", long_out);
        print_b("short_0p5um_past", short_miss);
        print_p("short_out", short_out);
        print_b("win_eq_eps", win_eq);
        print_p("win_out", win_out);
        print_b("win_2eps", win_outb);
        print_p("win2_out", outo);
        std::printf("\n");
    }
    {
        Point2D out_nan = V(7.0, 7.0);
        const bool nan_ok = iseg(V(nan, 0.0), a2, b1, b2, out_nan);
        Point2D out_par = V(7.0, 7.0);
        const bool par_ok = iseg(origin, ten0, V(0.0, 5.0), V(10.0, 5.0), out_par);
        Point2D out_miss = V(7.0, 7.0);
        const bool miss_ok = iseg(V(0.0, 0.0), V(2.0, 2.0), V(0.0, 10.0), V(2.0, 8.0), out_miss);
        Point2D out_ov = V(7.0, 7.0);
        const bool ov_ok = iseg(V(-dmax, 0.0), V(dmax, 0.0), V(0.0, -1.0), V(0.0, 1.0), out_ov);
        Point2D out_ok = V(7.0, 7.0);
        const bool hit_ok = iseg(a1, a2, b1, b2, out_ok);
        std::printf("CELL F06.C12");
        print_b("nan_ok", nan_ok);
        print_p("nan_out", out_nan);
        print_b("nan_preserved", same_p(out_nan, V(7.0, 7.0)));
        print_b("par_ok", par_ok);
        print_p("par_out", out_par);
        print_b("par_preserved", same_p(out_par, V(7.0, 7.0)));
        print_b("miss_ok", miss_ok);
        print_p("miss_out", out_miss);
        print_b("miss_preserved", same_p(out_miss, V(7.0, 7.0)));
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
        const bool a_p1 = iseg(p1, p2, p3, p4, p1);
        const Point2D hit_p1 = p1;
        p1 = a1;
        p2 = a2;
        p3 = b1;
        p4 = b2;
        const bool a_p2 = iseg(p1, p2, p3, p4, p2);
        const Point2D hit_p2 = p2;
        p1 = a1;
        p2 = a2;
        p3 = b1;
        p4 = b2;
        const bool a_p3 = iseg(p1, p2, p3, p4, p3);
        const Point2D hit_p3 = p3;
        p1 = a1;
        p2 = a2;
        p3 = b1;
        p4 = b2;
        const bool a_p4 = iseg(p1, p2, p3, p4, p4);
        const Point2D hit_p4 = p4;
        Point2D indep = V(7.0, 7.0);
        const bool a_ind = iseg(a1, a2, b1, b2, indep);
        std::printf("CELL F06.C13");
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
