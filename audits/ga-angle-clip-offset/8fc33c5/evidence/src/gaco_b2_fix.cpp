// Probe driver for ga-angle-clip-offset probe-matrix batch 2.
// Functions: extend_segment, offset_polygon_variable.
#include "nscad/geometry.hpp"
#include "nscad/policy.hpp"

#include <cmath>
#include <cstdio>
#include <limits>
#include <span>
#include <utility>
#include <vector>

using nscad::kernel::Geometry;
using nscad::kernel::Point2D;
using nscad::kernel::policy::GEOMETRIC_EPS;
using nscad::kernel::policy::MAX_COORDINATE;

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

static void print_vec(const double* v, int n) {
    char buf[64];
    std::fputc('[', stdout);
    for (int i = 0; i < n; ++i) {
        if (i) {
            std::fputc(',', stdout);
        }
        std::fputs(fmt(v[i], buf, sizeof buf), stdout);
    }
    std::fputc(']', stdout);
}

static std::pair<Point2D, Point2D> ext_of(Point2D p1, Point2D p2, double d1, double d2) {
    const auto r = Geometry::extend_segment(p1, p2, vd(d1), vd(d2));
    g_sink = r.first.x + r.first.y + r.second.x + r.second.y;
    return r;
}

static std::vector<Point2D> off_of(const std::vector<Point2D>& poly, const std::vector<double>& insets) {
    const auto r = Geometry::offset_polygon_variable(poly, std::span<const double>(insets.data(), insets.size()));
    if (!r.empty()) {
        g_sink = r[0].x + r[0].y;
    } else {
        g_sink = 0.0;
    }
    return r;
}

static void print_ext_keys(const char* prefix, const std::pair<Point2D, Point2D>& r) {
    char b0[64];
    char b1[64];
    char b2[64];
    char b3[64];
    std::printf(" %s_out0x=%s %s_out0y=%s %s_out1x=%s %s_out1y=%s",
                prefix, fmt(r.first.x, b0, sizeof b0),
                prefix, fmt(r.first.y, b1, sizeof b1),
                prefix, fmt(r.second.x, b2, sizeof b2),
                prefix, fmt(r.second.y, b3, sizeof b3));
}

static void print_off_keys(const char* prefix, const std::vector<Point2D>& r) {
    const int empty = r.empty() ? 1 : 0;
    std::printf(" %s_empty=%d %s_outn=%zu", prefix, empty, prefix, r.size());
    if (!r.empty()) {
        char b0[64];
        char b1[64];
        std::printf(" %s_out0x=%s %s_out0y=%s",
                    prefix, fmt(r[0].x, b0, sizeof b0),
                    prefix, fmt(r[0].y, b1, sizeof b1));
    }
}

static std::vector<Point2D> square10() {
    return {vp(0.0, 0.0), vp(10.0, 0.0), vp(10.0, 10.0), vp(0.0, 10.0)};
}

static std::vector<double> insets1() {
    return {vd(1.0), vd(1.0), vd(1.0), vd(1.0)};
}

static void flatten_poly(const std::vector<Point2D>& p, double* out) {
    for (std::size_t i = 0; i < p.size(); ++i) {
        out[2 * i] = p[i].x;
        out[2 * i + 1] = p[i].y;
    }
}

static std::vector<Point2D> poly_from(const double* v, int nleaf) {
    std::vector<Point2D> p;
    p.reserve(static_cast<std::size_t>(nleaf / 2));
    for (int i = 0; i < nleaf; i += 2) {
        p.push_back(vp(v[i], v[i + 1]));
    }
    return p;
}

int main() {
    const double nanv = vd(std::numeric_limits<double>::quiet_NaN());
    const double pinf = vd(std::numeric_limits<double>::infinity());
    const double ninf = vd(-std::numeric_limits<double>::infinity());
    const double dmax = vd(std::numeric_limits<double>::max());
    const double dmin = vd(std::numeric_limits<double>::min());
    const double denorm = vd(std::numeric_limits<double>::denorm_min());
    const double posz = vd(0.0);
    const double negz = vd(-0.0);

    const Point2D a = vp(0.0, 0.0);
    const Point2D b = vp(10.0, 0.0);
    const double d1 = 1.0;
    const double d2 = 1.0;

    // ----- F05.p1 C1/C2 -----
    {
        Point2D p1 = a;
        p1.x = nanv;
        auto r = ext_of(p1, b, d1, d2);
        std::printf("CELL F05.p1.C1 nan_x_in=[nan,0] ");
        print_ext_keys("nan_x", r);
        p1 = a;
        p1.y = nanv;
        r = ext_of(p1, b, d1, d2);
        std::printf(" nan_y_in=[0,nan] ");
        print_ext_keys("nan_y", r);
        std::printf("\n");
    }
    {
        Point2D p1 = a;
        p1.x = pinf;
        auto r = ext_of(p1, b, d1, d2);
        std::printf("CELL F05.p1.C2 pinf_x_in=[+inf,0] ");
        print_ext_keys("pinf_x", r);
        p1 = a;
        p1.x = ninf;
        r = ext_of(p1, b, d1, d2);
        std::printf(" ninf_x_in=[-inf,0] ");
        print_ext_keys("ninf_x", r);
        p1 = a;
        p1.y = pinf;
        r = ext_of(p1, b, d1, d2);
        std::printf(" pinf_y_in=[0,+inf] ");
        print_ext_keys("pinf_y", r);
        p1 = a;
        p1.y = ninf;
        r = ext_of(p1, b, d1, d2);
        std::printf(" ninf_y_in=[0,-inf] ");
        print_ext_keys("ninf_y", r);
        std::printf("\n");
    }

    // ----- F05.p2 C1/C2 -----
    {
        Point2D p2 = b;
        p2.x = nanv;
        auto r = ext_of(a, p2, d1, d2);
        std::printf("CELL F05.p2.C1 nan_x_in=[nan,0] ");
        print_ext_keys("nan_x", r);
        p2 = b;
        p2.y = nanv;
        r = ext_of(a, p2, d1, d2);
        std::printf(" nan_y_in=[10,nan] ");
        print_ext_keys("nan_y", r);
        std::printf("\n");
    }
    {
        Point2D p2 = b;
        p2.x = pinf;
        auto r = ext_of(a, p2, d1, d2);
        std::printf("CELL F05.p2.C2 pinf_x_in=[+inf,0] ");
        print_ext_keys("pinf_x", r);
        p2 = b;
        p2.x = ninf;
        r = ext_of(a, p2, d1, d2);
        std::printf(" ninf_x_in=[-inf,0] ");
        print_ext_keys("ninf_x", r);
        p2 = b;
        p2.y = pinf;
        r = ext_of(a, p2, d1, d2);
        std::printf(" pinf_y_in=[10,+inf] ");
        print_ext_keys("pinf_y", r);
        p2 = b;
        p2.y = ninf;
        r = ext_of(a, p2, d1, d2);
        std::printf(" ninf_y_in=[10,-inf] ");
        print_ext_keys("ninf_y", r);
        std::printf("\n");
    }

    // ----- F05.d1 / d2 C1/C2 -----
    {
        auto r = ext_of(a, b, nanv, d2);
        std::printf("CELL F05.d1.C1 val_in=nan ");
        print_ext_keys("val", r);
        std::printf("\n");
        r = ext_of(a, b, pinf, d2);
        std::printf("CELL F05.d1.C2 pinf_in=+inf ");
        print_ext_keys("pinf", r);
        r = ext_of(a, b, ninf, d2);
        std::printf(" ninf_in=-inf ");
        print_ext_keys("ninf", r);
        std::printf("\n");
    }
    {
        auto r = ext_of(a, b, d1, nanv);
        std::printf("CELL F05.d2.C1 val_in=nan ");
        print_ext_keys("val", r);
        std::printf("\n");
        r = ext_of(a, b, d1, pinf);
        std::printf("CELL F05.d2.C2 pinf_in=+inf ");
        print_ext_keys("pinf", r);
        r = ext_of(a, b, d1, ninf);
        std::printf(" ninf_in=-inf ");
        print_ext_keys("ninf", r);
        std::printf("\n");
    }

    // ----- F05 C3 signed zero -----
    {
        auto rp = ext_of(vp(posz, posz), b, d1, d2);
        auto rn = ext_of(vp(negz, negz), b, d1, d2);
        std::printf("CELL F05.p1.C3 ");
        print_ext_keys("posz", rp);
        print_ext_keys("negz", rn);
        std::printf("\n");
    }
    {
        auto rp = ext_of(a, vp(10.0, posz), d1, d2);
        auto rn = ext_of(a, vp(10.0, negz), d1, d2);
        std::printf("CELL F05.p2.C3 ");
        print_ext_keys("posz", rp);
        print_ext_keys("negz", rn);
        std::printf("\n");
    }
    {
        auto rp = ext_of(a, b, posz, d2);
        auto rn = ext_of(a, b, negz, d2);
        std::printf("CELL F05.d1.C3 ");
        print_ext_keys("posz", rp);
        print_ext_keys("negz", rn);
        std::printf("\n");
    }
    {
        auto rp = ext_of(a, b, d1, posz);
        auto rn = ext_of(a, b, d1, negz);
        std::printf("CELL F05.d2.C3 ");
        print_ext_keys("posz", rp);
        print_ext_keys("negz", rn);
        std::printf("\n");
    }

    // ----- F05 C4 negative -----
    {
        auto r = ext_of(vp(-4.0, -3.0), vp(6.0, -3.0), d1, d2);
        std::printf("CELL F05.p1.C4 ");
        print_ext_keys("neg", r);
        std::printf("\n");
    }
    {
        auto r = ext_of(vp(0.0, 0.0), vp(-10.0, 0.0), d1, d2);
        std::printf("CELL F05.p2.C4 ");
        print_ext_keys("neg", r);
        std::printf("\n");
    }
    {
        auto r = ext_of(a, b, -2.0, d2);
        std::printf("CELL F05.d1.C4 ");
        print_ext_keys("neg", r);
        std::printf("\n");
    }
    {
        auto r = ext_of(a, b, d1, -2.0);
        std::printf("CELL F05.d2.C4 ");
        print_ext_keys("neg", r);
        std::printf("\n");
    }

    // ----- F05 C5 scale ends -----
    {
        auto renv = ext_of(vp(-MAX_COORDINATE, 0.0), vp(MAX_COORDINATE, 0.0), 1.0, 1.0);
        auto rdmax = ext_of(vp(-dmax, 0.0), vp(dmax, 0.0), 1.0, 1.0);
        auto rdmin = ext_of(vp(dmin, 0.0), vp(10.0, 0.0), 1.0, 1.0);
        auto rden = ext_of(vp(denorm, 0.0), vp(10.0, 0.0), 1.0, 1.0);
        std::printf("CELL F05.p1.C5 ");
        print_ext_keys("env", renv);
        print_ext_keys("dmax", rdmax);
        print_ext_keys("dmin", rdmin);
        print_ext_keys("denorm", rden);
        std::printf("\n");
    }
    {
        auto renv = ext_of(vp(0.0, 0.0), vp(MAX_COORDINATE, 0.0), 1.0, 1.0);
        auto rdmax = ext_of(vp(0.0, 0.0), vp(dmax, 0.0), 1.0, 1.0);
        auto rdmin = ext_of(vp(0.0, 0.0), vp(dmin, 0.0), 1.0, 1.0);
        auto rden = ext_of(vp(0.0, 0.0), vp(denorm, 0.0), 1.0, 1.0);
        std::printf("CELL F05.p2.C5 ");
        print_ext_keys("env", renv);
        print_ext_keys("dmax", rdmax);
        print_ext_keys("dmin", rdmin);
        print_ext_keys("denorm", rden);
        std::printf("\n");
    }
    {
        auto renv = ext_of(a, b, MAX_COORDINATE, 1.0);
        auto rdmax = ext_of(a, b, dmax, 1.0);
        auto rdmin = ext_of(a, b, dmin, 1.0);
        auto rden = ext_of(a, b, denorm, 1.0);
        std::printf("CELL F05.d1.C5 ");
        print_ext_keys("env", renv);
        print_ext_keys("dmax", rdmax);
        print_ext_keys("dmin", rdmin);
        print_ext_keys("denorm", rden);
        std::printf("\n");
    }
    {
        auto renv = ext_of(a, b, 1.0, MAX_COORDINATE);
        auto rdmax = ext_of(a, b, 1.0, dmax);
        auto rdmin = ext_of(a, b, 1.0, dmin);
        auto rden = ext_of(a, b, 1.0, denorm);
        std::printf("CELL F05.d2.C5 ");
        print_ext_keys("env", renv);
        print_ext_keys("dmax", rdmax);
        print_ext_keys("dmin", rdmin);
        print_ext_keys("denorm", rden);
        std::printf("\n");
    }

    // ----- F05 function cells -----
    {
        auto fwd = ext_of(a, b, 2.0, 3.0);
        auto swp = ext_of(b, a, 3.0, 2.0);
        std::printf("CELL F05.C8 ");
        print_ext_keys("fwd", fwd);
        print_ext_keys("swap", swp);
        std::printf("\n");
    }
    {
        auto pos = ext_of(vp(1.0, 2.0), vp(4.0, 6.0), 1.0, 1.0);
        auto neg = ext_of(vp(-1.0, -2.0), vp(-4.0, -6.0), 1.0, 1.0);
        std::printf("CELL F05.C9 ");
        print_ext_keys("pos", pos);
        print_ext_keys("neg", neg);
        std::printf("\n");
    }
    {
        const double eps = GEOMETRIC_EPS;
        const double below = 0.5 * eps;
        const double above = 1.5 * eps;
        auto rdeg = ext_of(a, a, 2.0, 3.0);
        auto rbelow = ext_of(a, vp(below, 0.0), 1.0, 1.0);
        auto rabove = ext_of(a, vp(above, 0.0), 1.0, 1.0);
        char be[64];
        char ae[64];
        char ev[64];
        std::printf("CELL F05.C10 eps_val=%s below_eps_in=%s above_eps_in=%s ",
                    fmt(eps, ev, sizeof ev), fmt(below, be, sizeof be), fmt(above, ae, sizeof ae));
        print_ext_keys("deg", rdeg);
        print_ext_keys("below_eps", rbelow);
        print_ext_keys("above_eps", rabove);
        std::printf("\n");
    }
    {
        auto rshort = ext_of(a, b, 20.0, 20.0);
        auto rfar = ext_of(vp(-MAX_COORDINATE, -MAX_COORDINATE),
                           vp(MAX_COORDINATE, MAX_COORDINATE), 1.0, 1.0);
        std::printf("CELL F05.C11 ");
        print_ext_keys("over", rshort);
        print_ext_keys("far", rfar);
        std::printf("\n");
    }

    // ----- F06.polygon C1/C2 -----
    {
        const int nleaf = 8;
        double base[8];
        flatten_poly(square10(), base);
        const char* leaves[8] = {"i0_x", "i0_y", "i1_x", "i1_y", "i2_x", "i2_y", "i3_x", "i3_y"};
        std::printf("CELL F06.polygon.C1 in_n=4");
        for (int k = 0; k < nleaf; ++k) {
            double v[8];
            for (int i = 0; i < nleaf; ++i) {
                v[i] = base[i];
            }
            v[k] = nanv;
            auto r = off_of(poly_from(v, nleaf), insets1());
            char pref[32];
            std::snprintf(pref, sizeof pref, "nan_%s", leaves[k]);
            std::printf(" %s_in=", pref);
            print_vec(v, nleaf);
            print_off_keys(pref, r);
        }
        std::printf("\n");

        std::printf("CELL F06.polygon.C2 in_n=4");
        for (int k = 0; k < nleaf; ++k) {
            double vpinf[8];
            double vninf[8];
            for (int i = 0; i < nleaf; ++i) {
                vpinf[i] = base[i];
                vninf[i] = base[i];
            }
            vpinf[k] = pinf;
            vninf[k] = ninf;
            auto rp = off_of(poly_from(vpinf, nleaf), insets1());
            auto rn = off_of(poly_from(vninf, nleaf), insets1());
            char pp[32];
            char np[32];
            std::snprintf(pp, sizeof pp, "pinf_%s", leaves[k]);
            std::snprintf(np, sizeof np, "ninf_%s", leaves[k]);
            std::printf(" %s_in=", pp);
            print_vec(vpinf, nleaf);
            print_off_keys(pp, rp);
            std::printf(" %s_in=", np);
            print_vec(vninf, nleaf);
            print_off_keys(np, rn);
        }
        std::printf("\n");
    }

    // ----- F06.edge_insets C1/C2 -----
    {
        const int n = 4;
        double base[4] = {1.0, 1.0, 1.0, 1.0};
        std::printf("CELL F06.edge_insets.C1 in_n=4");
        for (int k = 0; k < n; ++k) {
            double v[4];
            for (int i = 0; i < n; ++i) {
                v[i] = base[i];
            }
            v[k] = nanv;
            std::vector<double> ins = {vd(v[0]), vd(v[1]), vd(v[2]), vd(v[3])};
            auto r = off_of(square10(), ins);
            char pref[32];
            std::snprintf(pref, sizeof pref, "nan_i%d_val", k);
            std::printf(" %s_in=", pref);
            print_vec(v, n);
            print_off_keys(pref, r);
        }
        std::printf("\n");

        std::printf("CELL F06.edge_insets.C2 in_n=4");
        for (int k = 0; k < n; ++k) {
            double vpinf[4];
            double vninf[4];
            for (int i = 0; i < n; ++i) {
                vpinf[i] = base[i];
                vninf[i] = base[i];
            }
            vpinf[k] = pinf;
            vninf[k] = ninf;
            std::vector<double> insp = {vd(vpinf[0]), vd(vpinf[1]), vd(vpinf[2]), vd(vpinf[3])};
            std::vector<double> insn = {vd(vninf[0]), vd(vninf[1]), vd(vninf[2]), vd(vninf[3])};
            auto rp = off_of(square10(), insp);
            auto rn = off_of(square10(), insn);
            char pp[32];
            char np[32];
            std::snprintf(pp, sizeof pp, "pinf_i%d_val", k);
            std::snprintf(np, sizeof np, "ninf_i%d_val", k);
            std::printf(" %s_in=", pp);
            print_vec(vpinf, n);
            print_off_keys(pp, rp);
            std::printf(" %s_in=", np);
            print_vec(vninf, n);
            print_off_keys(np, rn);
        }
        std::printf("\n");
    }

    // ----- F06 C3 signed zero -----
    {
        auto rp = off_of({vp(posz, posz), vp(10.0, 0.0), vp(10.0, 10.0), vp(0.0, 10.0)}, insets1());
        auto rn = off_of({vp(negz, negz), vp(10.0, 0.0), vp(10.0, 10.0), vp(0.0, 10.0)}, insets1());
        std::printf("CELL F06.polygon.C3 in_n=4 ");
        print_off_keys("posz", rp);
        print_off_keys("negz", rn);
        std::printf("\n");
    }
    {
        auto rp = off_of(square10(), {vd(posz), vd(1.0), vd(1.0), vd(1.0)});
        auto rn = off_of(square10(), {vd(negz), vd(1.0), vd(1.0), vd(1.0)});
        std::printf("CELL F06.edge_insets.C3 in_n=4 ");
        print_off_keys("posz", rp);
        print_off_keys("negz", rn);
        std::printf("\n");
    }

    // ----- F06 C4 negative -----
    {
        auto r = off_of({vp(-10.0, -10.0), vp(0.0, -10.0), vp(0.0, 0.0), vp(-10.0, 0.0)}, insets1());
        std::printf("CELL F06.polygon.C4 in_n=4 ");
        print_off_keys("neg", r);
        std::printf("\n");
    }
    {
        auto r = off_of(square10(), {vd(-1.0), vd(-1.0), vd(-1.0), vd(-1.0)});
        std::printf("CELL F06.edge_insets.C4 in_n=4 ");
        print_off_keys("neg", r);
        std::printf("\n");
    }

    // ----- F06 C5 scale ends -----
    {
        auto renv = off_of({vp(0.0, 0.0), vp(MAX_COORDINATE, 0.0),
                            vp(MAX_COORDINATE, MAX_COORDINATE), vp(0.0, MAX_COORDINATE)},
                           insets1());
        auto rdmax = off_of({vp(0.0, 0.0), vp(dmax, 0.0), vp(dmax, dmax), vp(0.0, dmax)}, insets1());
        auto rdmin = off_of({vp(0.0, 0.0), vp(dmin, 0.0), vp(dmin, dmin), vp(0.0, dmin)}, insets1());
        auto rden = off_of({vp(0.0, 0.0), vp(denorm, 0.0), vp(denorm, denorm), vp(0.0, denorm)}, insets1());
        std::printf("CELL F06.polygon.C5 in_n=4 ");
        print_off_keys("env", renv);
        print_off_keys("dmax", rdmax);
        print_off_keys("dmin", rdmin);
        print_off_keys("denorm", rden);
        std::printf("\n");
    }
    {
        auto renv = off_of(square10(), {vd(MAX_COORDINATE), vd(1.0), vd(1.0), vd(1.0)});
        auto rdmax = off_of(square10(), {vd(dmax), vd(1.0), vd(1.0), vd(1.0)});
        auto rdmin = off_of(square10(), {vd(dmin), vd(1.0), vd(1.0), vd(1.0)});
        auto rden = off_of(square10(), {vd(denorm), vd(1.0), vd(1.0), vd(1.0)});
        std::printf("CELL F06.edge_insets.C5 in_n=4 ");
        print_off_keys("env", renv);
        print_off_keys("dmax", rdmax);
        print_off_keys("dmin", rdmin);
        print_off_keys("denorm", rden);
        std::printf("\n");
    }

    // ----- F06 C6 sizes -----
    {
        const std::vector<double> ins4 = insets1();
        auto n0 = off_of({}, ins4);
        auto n1 = off_of({vp(0.0, 0.0)}, {vd(1.0)});
        auto n2 = off_of({vp(0.0, 0.0), vp(10.0, 0.0)}, {vd(1.0), vd(1.0)});
        auto n3 = off_of({vp(0.0, 0.0), vp(10.0, 0.0), vp(0.0, 10.0)}, {vd(1.0), vd(1.0), vd(1.0)});
        auto n4 = off_of(square10(), ins4);
        std::printf("CELL F06.polygon.C6 ");
        print_off_keys("n0", n0);
        print_off_keys("n1", n1);
        print_off_keys("n2", n2);
        print_off_keys("n3", n3);
        print_off_keys("n4", n4);
        std::printf("\n");
    }
    {
        auto n0 = off_of(square10(), {});
        auto n1 = off_of(square10(), {vd(1.0)});
        auto n2 = off_of(square10(), {vd(1.0), vd(1.0)});
        auto n3 = off_of(square10(), {vd(1.0), vd(1.0), vd(1.0)});
        auto n4 = off_of(square10(), insets1());
        auto n5 = off_of(square10(), {vd(1.0), vd(1.0), vd(1.0), vd(1.0), vd(1.0)});
        std::printf("CELL F06.edge_insets.C6 ");
        print_off_keys("n0", n0);
        print_off_keys("n1", n1);
        print_off_keys("n2", n2);
        print_off_keys("n3", n3);
        print_off_keys("n4", n4);
        print_off_keys("n5", n5);
        std::printf("\n");
    }

    // ----- F06 function cells -----
    {
        auto ccw = off_of(square10(), insets1());
        auto cw = off_of({vp(0.0, 0.0), vp(0.0, 10.0), vp(10.0, 10.0), vp(10.0, 0.0)}, insets1());
        std::printf("CELL F06.C8 in_n=4 ");
        print_off_keys("ccw", ccw);
        print_off_keys("cw", cw);
        std::printf("\n");
    }
    {
        auto pos = off_of(square10(), insets1());
        auto mir = off_of({vp(0.0, 0.0), vp(0.0, 10.0), vp(-10.0, 10.0), vp(-10.0, 0.0)}, insets1());
        std::printf("CELL F06.C9 in_n=4 ");
        print_off_keys("pos", pos);
        print_off_keys("mir", mir);
        std::printf("\n");
    }
    {
        auto col = off_of({vp(0.0, 0.0), vp(5.0, 0.0), vp(10.0, 0.0), vp(15.0, 0.0)}, insets1());
        auto same = off_of({vp(1.0, 1.0), vp(1.0, 1.0), vp(1.0, 1.0), vp(1.0, 1.0)}, insets1());
        std::printf("CELL F06.C10 in_n=4 ");
        print_off_keys("col", col);
        print_off_keys("same", same);
        std::printf("\n");
    }
    {
        const double over_nan[5] = {1.0, 1.0, 1.0, 1.0, nanv};
        const double over_pinf[5] = {1.0, 1.0, 1.0, 1.0, pinf};
        const double over_ninf[5] = {1.0, 1.0, 1.0, 1.0, ninf};
        std::vector<double> inan = {vd(1.0), vd(1.0), vd(1.0), vd(1.0), vd(nanv)};
        std::vector<double> ipinf = {vd(1.0), vd(1.0), vd(1.0), vd(1.0), vd(pinf)};
        std::vector<double> ininf = {vd(1.0), vd(1.0), vd(1.0), vd(1.0), vd(ninf)};
        auto rnan = off_of(square10(), inan);
        auto rpinf = off_of(square10(), ipinf);
        auto rninf = off_of(square10(), ininf);
        std::printf("CELL F06.C11 base_n=4 over_nan_in=");
        print_vec(over_nan, 5);
        print_off_keys("over_nan", rnan);
        std::printf(" over_pinf_in=");
        print_vec(over_pinf, 5);
        print_off_keys("over_pinf", rpinf);
        std::printf(" over_ninf_in=");
        print_vec(over_ninf, 5);
        print_off_keys("over_ninf", rninf);
        std::printf("\n");
    }

    return 0;
}
