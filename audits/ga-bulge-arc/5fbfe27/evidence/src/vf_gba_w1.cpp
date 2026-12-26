// Verifier probe for ga-bulge-arc wave 1: re-measures the cells that internal.md
// marks WRONG or SILENT_DROP, with the exact Phase 1 input values.
#include "nscad/geometry.hpp"
#include "nscad/policy.hpp"

#include <cmath>
#include <cstdio>
#include <limits>
#include <span>
#include <vector>

using nscad::kernel::Geometry;
using nscad::kernel::Point2D;
using nscad::kernel::policy::GEOMETRIC_EPS;
using nscad::kernel::policy::MAX_COORDINATE;

namespace {

volatile double g_acc = 0.0;

double hold(double v) {
    volatile double t = v;
    return t;
}

Point2D P(double x, double y) { return Point2D{hold(x), hold(y)}; }

void put(double v) {
    if (std::isnan(v)) {
        std::printf("nan");
    } else if (std::isinf(v)) {
        std::printf(v > 0.0 ? "+inf" : "-inf");
    } else {
        std::printf("%.17g", v);
    }
}

void kv(const char* k, double v) {
    std::printf(" %s=", k);
    put(v);
}

void ki(const char* k, int v) { std::printf(" %s=%d", k, v); }

int fin(double v) { return std::isfinite(v) ? 1 : 0; }

int kind_of(const Point2D& a, const Point2D& b, double bulge) {
    return static_cast<int>(Geometry::bulge_kind(a, b, hold(bulge)));
}

int arc_of(const Point2D& a, const Point2D& b, double bulge) {
    nscad::kernel::BulgeArc seed;
    seed.radius = hold(7.0);
    const bool ok = Geometry::bulge_arc(a, b, hold(bulge), seed);
    g_acc += seed.radius;
    return ok ? 1 : 0;
}

Point2D mid_of(const Point2D& a, const Point2D& b, double bulge) {
    const Point2D m = Geometry::bulge_midpoint(a, b, hold(bulge));
    g_acc += m.x + m.y;
    return m;
}

double len_of(const Point2D& a, const Point2D& b, double bulge) {
    const double v = Geometry::bulge_segment_length(a, b, hold(bulge));
    g_acc += v;
    return v;
}

double area_of(const Point2D& a, const Point2D& b, double bulge) {
    const double v = Geometry::bulge_segment_area(a, b, hold(bulge));
    g_acc += v;
    return v;
}

double ring_of(std::span<const Point2D> pts, std::span<const double> bulges) {
    const double v = Geometry::bulge_ring_signed_area(pts, bulges);
    g_acc += v;
    return v;
}

void head(const char* cell) { std::printf("CELL %s", cell); }

}  // namespace

int main() {
    const double qnan = std::numeric_limits<double>::quiet_NaN();
    const double pinf = std::numeric_limits<double>::infinity();
    const double ninf = -pinf;
    const double dmax = std::numeric_limits<double>::max();
    const double dmin = std::numeric_limits<double>::min();
    const double den = std::numeric_limits<double>::denorm_min();
    const Point2D o = P(0.0, 0.0);
    const Point2D two = P(2.0, 0.0);
    const double one = 1.0;

    // F05 bulge C1/C2: the chord midpoint on a non-finite bulge.
    {
        const Point2D m = mid_of(o, two, qnan);
        head("F05.bulge.C1");
        std::printf(" val_in=nan");
        ki("val_kind", kind_of(o, two, qnan));
        ki("val_is_arc", Geometry::is_arc_bulge(o, two, hold(qnan)) ? 1 : 0);
        ki("val_arc_hit", arc_of(o, two, qnan));
        kv("val_out_x", m.x);
        kv("val_out_y", m.y);
        ki("val_finite", (fin(m.x) != 0 && fin(m.y) != 0) ? 1 : 0);
        std::printf("\n");
    }
    {
        const Point2D mp = mid_of(o, two, pinf);
        const Point2D mn = mid_of(o, two, ninf);
        head("F05.bulge.C2");
        std::printf(" pinf_in=+inf");
        ki("pinf_kind", kind_of(o, two, pinf));
        ki("pinf_arc_hit", arc_of(o, two, pinf));
        kv("pinf_out_x", mp.x);
        kv("pinf_out_y", mp.y);
        ki("pinf_finite", (fin(mp.x) != 0 && fin(mp.y) != 0) ? 1 : 0);
        std::printf(" ninf_in=-inf");
        ki("ninf_kind", kind_of(o, two, ninf));
        kv("ninf_out_x", mn.x);
        kv("ninf_out_y", mn.y);
        ki("ninf_finite", (fin(mn.x) != 0 && fin(mn.y) != 0) ? 1 : 0);
        std::printf("\n");
    }

    // F06 bulge C1/C2: the chord length on a non-finite bulge.
    {
        head("F06.bulge.C1");
        std::printf(" val_in=nan");
        ki("val_kind", kind_of(o, two, qnan));
        ki("val_arc_hit", arc_of(o, two, qnan));
        kv("val_out", len_of(o, two, qnan));
        ki("val_finite", fin(len_of(o, two, qnan)));
        std::printf("\n");
    }
    {
        head("F06.bulge.C2");
        std::printf(" pinf_in=+inf");
        kv("pinf_out", len_of(o, two, pinf));
        ki("pinf_finite", fin(len_of(o, two, pinf)));
        std::printf(" ninf_in=-inf");
        kv("ninf_out", len_of(o, two, ninf));
        ki("ninf_finite", fin(len_of(o, two, ninf)));
        std::printf("\n");
    }

    // F07 point C1/C2 on p1 and on p2.
    {
        head("F07.p1.C1");
        std::printf(" nan_x_in=[nan,0]");
        kv("nan_x_out", area_of(P(qnan, 0.0), two, one));
        kv("nan_x_mid_x", mid_of(P(qnan, 0.0), two, one).x);
        kv("nan_x_len", len_of(P(qnan, 0.0), two, one));
        std::printf(" nan_y_in=[0,nan]");
        kv("nan_y_out", area_of(P(0.0, qnan), two, one));
        kv("nan_y_mid_y", mid_of(P(0.0, qnan), two, one).y);
        kv("nan_y_len", len_of(P(0.0, qnan), two, one));
        std::printf("\n");
    }
    {
        head("F07.p1.C2");
        std::printf(" pinf_x_in=[+inf,0]");
        kv("pinf_x_out", area_of(P(pinf, 0.0), two, one));
        kv("pinf_x_len", len_of(P(pinf, 0.0), two, one));
        std::printf(" ninf_x_in=[-inf,0]");
        kv("ninf_x_out", area_of(P(ninf, 0.0), two, one));
        std::printf(" pinf_y_in=[0,+inf]");
        kv("pinf_y_out", area_of(P(0.0, pinf), two, one));
        std::printf(" ninf_y_in=[0,-inf]");
        kv("ninf_y_out", area_of(P(0.0, ninf), two, one));
        std::printf("\n");
    }
    {
        head("F07.p2.C1");
        std::printf(" nan_x_in=[nan,0]");
        kv("nan_x_out", area_of(o, P(qnan, 0.0), one));
        kv("nan_x_len", len_of(o, P(qnan, 0.0), one));
        std::printf(" nan_y_in=[2,nan]");
        kv("nan_y_out", area_of(o, P(2.0, qnan), one));
        kv("nan_y_len", len_of(o, P(2.0, qnan), one));
        std::printf("\n");
    }
    {
        head("F07.p2.C2");
        std::printf(" pinf_x_in=[+inf,0]");
        kv("pinf_x_out", area_of(o, P(pinf, 0.0), one));
        std::printf(" ninf_x_in=[-inf,0]");
        kv("ninf_x_out", area_of(o, P(ninf, 0.0), one));
        std::printf(" pinf_y_in=[2,+inf]");
        kv("pinf_y_out", area_of(o, P(2.0, pinf), one));
        std::printf(" ninf_y_in=[2,-inf]");
        kv("ninf_y_out", area_of(o, P(2.0, ninf), one));
        std::printf("\n");
    }

    // F07 bulge C1/C2.
    {
        head("F07.bulge.C1");
        std::printf(" val_in=nan");
        ki("val_kind", kind_of(o, two, qnan));
        kv("val_out", area_of(o, two, qnan));
        ki("val_finite", fin(area_of(o, two, qnan)));
        std::printf("\n");
    }
    {
        head("F07.bulge.C2");
        std::printf(" pinf_in=+inf");
        kv("pinf_out", area_of(o, two, pinf));
        std::printf(" ninf_in=-inf");
        kv("ninf_out", area_of(o, two, ninf));
        std::printf("\n");
    }

    // F07 scale ends (C5) on p1, on p2 and on the bulge.
    {
        head("F07.p1.C5");
        kv("maxcoord_out", area_of(P(-MAX_COORDINATE, 0.0), P(MAX_COORDINATE, 0.0), one));
        kv("dmax_out", area_of(P(dmax, 0.0), two, one));
        kv("dmin_out", area_of(P(dmin, 0.0), two, one));
        kv("denorm_out", area_of(P(den, 0.0), two, one));
        std::printf("\n");
    }
    {
        head("F07.p2.C5");
        kv("maxcoord_out", area_of(P(-MAX_COORDINATE, 0.0), P(MAX_COORDINATE, 0.0), one));
        kv("dmax_out", area_of(o, P(dmax, 0.0), one));
        kv("dmin_out", area_of(o, P(dmin, 0.0), one));
        kv("denorm_out", area_of(o, P(den, 0.0), one));
        std::printf("\n");
    }
    {
        head("F07.bulge.C5");
        kv("dmin_out", area_of(o, two, dmin));
        kv("denorm_out", area_of(o, two, den));
        kv("dmax_out", area_of(o, two, dmax));
        kv("maxcoord_out", area_of(o, two, MAX_COORDINATE));
        std::printf("\n");
    }

    // F07 degenerate (C10).
    {
        head("F07.C10");
        kv("coin_out", area_of(P(1.0, 1.0), P(1.0, 1.0), one));
        kv("zero_out", area_of(o, two, 0.0));
        kv("at_eps_out", area_of(o, two, GEOMETRIC_EPS));
        kv("above_out", area_of(o, two, 2.0e-6));
        kv("huge_out", area_of(o, two, 1.0e300));
        ki("huge_kind", kind_of(o, two, 1.0e300));
        std::printf("\n");
    }

    // F08 scale-end vertices and bulges, and the excess bulge.
    const std::vector<Point2D> donut{P(0.0, 0.0), P(2.0, 0.0)};
    const std::vector<double> donut_b{1.0, 1.0};
    {
        const std::vector<Point2D> env{P(-MAX_COORDINATE, 0.0), P(MAX_COORDINATE, 0.0)};
        const std::vector<Point2D> big{o, P(dmax, 0.0)};
        const std::vector<Point2D> small{o, P(dmin, 0.0)};
        const std::vector<Point2D> tiny{o, P(den, 0.0)};
        head("F08.pts.C5");
        kv("maxcoord_out", ring_of(env, donut_b));
        kv("dmax_out", ring_of(big, donut_b));
        kv("dmin_out", ring_of(small, donut_b));
        kv("denorm_out", ring_of(tiny, donut_b));
        std::printf("\n");
    }
    {
        const std::vector<double> b0{qnan, 1.0};
        const std::vector<double> b1{1.0, qnan};
        head("F08.bulges.C1");
        std::printf(" nan_i0_in=[nan,1]");
        kv("nan_i0_out", ring_of(donut, b0));
        std::printf(" nan_i1_in=[1,nan]");
        kv("nan_i1_out", ring_of(donut, b1));
        std::printf("\n");
    }
    {
        const std::vector<double> p0{pinf, 1.0};
        const std::vector<double> p1{1.0, pinf};
        const std::vector<double> n0{ninf, 1.0};
        const std::vector<double> n1{1.0, ninf};
        head("F08.bulges.C2");
        std::printf(" pinf_i0_in=[+inf,1]");
        kv("pinf_i0_out", ring_of(donut, p0));
        std::printf(" pinf_i1_in=[1,+inf]");
        kv("pinf_i1_out", ring_of(donut, p1));
        std::printf(" ninf_i0_in=[-inf,1]");
        kv("ninf_i0_out", ring_of(donut, n0));
        std::printf(" ninf_i1_in=[1,-inf]");
        kv("ninf_i1_out", ring_of(donut, n1));
        std::printf("\n");
    }
    {
        const std::vector<double> dmin_b{dmin, 1.0};
        const std::vector<double> den_b{den, 1.0};
        const std::vector<double> dmax_b{dmax, 1.0};
        const std::vector<double> maxc_b{MAX_COORDINATE, 1.0};
        head("F08.bulges.C5");
        kv("dmin_out", ring_of(donut, dmin_b));
        kv("denorm_out", ring_of(donut, den_b));
        kv("dmax_out", ring_of(donut, dmax_b));
        kv("maxcoord_out", ring_of(donut, maxc_b));
        std::printf("\n");
    }
    {
        const std::vector<double> over_nan{1.0, 1.0, qnan};
        const std::vector<double> over_pinf{1.0, 1.0, pinf};
        const std::vector<double> over_ninf{1.0, 1.0, ninf};
        const std::vector<double> short_b{1.0};
        head("F08.C11");
        std::printf(" base_n=2");
        kv("base_out", ring_of(donut, donut_b));
        std::printf(" over_nan_in=[1,1,nan]");
        kv("over_nan_out", ring_of(donut, over_nan));
        std::printf(" over_pinf_in=[1,1,+inf]");
        kv("over_pinf_out", ring_of(donut, over_pinf));
        std::printf(" over_ninf_in=[1,1,-inf]");
        kv("over_ninf_out", ring_of(donut, over_ninf));
        kv("short_out", ring_of(donut, short_b));
        std::printf("\n");
    }
    {
        const std::vector<Point2D> empty;
        const std::vector<Point2D> one_pt{P(0.0, 0.0)};
        const std::vector<Point2D> square{P(0.0, 0.0), P(2.0, 0.0), P(2.0, 2.0), P(0.0, 2.0)};
        const std::vector<double> square_b{0.0, 0.0, 0.0, 0.0};
        head("F08.pts.C6");
        kv("empty_out", ring_of(empty, donut_b));
        kv("one_out", ring_of(one_pt, donut_b));
        kv("two_out", ring_of(donut, donut_b));
        kv("four_out", ring_of(square, square_b));
        std::printf("\n");
    }

    // Ring rows that siblings and copy-sweep report.
    {
        const std::vector<Point2D> square{P(0.0, 0.0), P(2.0, 0.0), P(2.0, 2.0), P(0.0, 2.0)};
        const std::vector<double> zero_b{0.0, 0.0, 0.0, 0.0};
        const std::vector<double> nan_first{qnan, 0.0, 0.0, 0.0};
        const std::vector<double> semi_b{1.0, 0.0, 0.0, 0.0};
        const std::vector<double> semi_excess{1.0, 0.0, 0.0, 0.0, qnan};
        std::printf("SQ zero_ring=");
        put(ring_of(square, zero_b));
        kv("zero_signed", Geometry::signed_area(square));
        kv("nan_first_ring", ring_of(square, nan_first));
        kv("semi_ring", ring_of(square, semi_b));
        kv("semi_excess_ring", ring_of(square, semi_excess));
        std::printf("\n");
    }
    {
        const std::vector<Point2D> one_nan{P(qnan, 0.0)};
        const std::vector<double> zb{0.0};
        std::printf("ONENAN ring=");
        put(ring_of(one_nan, zb));
        kv("signed", Geometry::signed_area(one_nan));
        std::printf("\n");
    }
    {
        const std::vector<Point2D> two_nan{P(0.0, 0.0), P(qnan, 0.0)};
        const std::vector<double> zb{0.0, 0.0};
        std::printf("TWONAN ring=");
        put(ring_of(two_nan, zb));
        kv("signed", Geometry::signed_area(two_nan));
        std::printf("\n");
    }

    // Finite reference row for the family on the unit semicircle and on a
    // half arc, plus an asymmetric chord (a much larger than b).
    {
        const Point2D m = mid_of(o, two, one);
        std::printf("REF semi kind=%d mid_x=", kind_of(o, two, one));
        put(m.x);
        kv("mid_y", m.y);
        kv("length", len_of(o, two, one));
        kv("area", area_of(o, two, one));
        std::printf("\n");
    }
    {
        const Point2D m = mid_of(o, two, 0.5);
        std::printf("REF half kind=%d mid_x=", kind_of(o, two, 0.5));
        put(m.x);
        kv("mid_y", m.y);
        kv("length", len_of(o, two, 0.5));
        kv("area", area_of(o, two, 0.5));
        std::printf("\n");
    }
    {
        const Point2D a = P(0.0, 0.0);
        const Point2D b = P(1.0e8, 0.0);
        const Point2D m = mid_of(a, b, 1.0);
        std::printf("ASYM env kind=%d mid_x=", kind_of(a, b, 1.0));
        put(m.x);
        kv("mid_y", m.y);
        kv("length", len_of(a, b, 1.0));
        kv("area", area_of(a, b, 1.0));
        std::printf("\n");
    }
    {
        const Point2D m = mid_of(o, two, 1.0e-7);
        std::printf("ASYM tiny kind=%d mid_x=", kind_of(o, two, 1.0e-7));
        put(m.x);
        kv("mid_y", m.y);
        kv("length", len_of(o, two, 1.0e-7));
        kv("area", area_of(o, two, 1.0e-7));
        std::printf("\n");
    }

    std::printf("SINK ");
    put(g_acc);
    std::printf("\n");
    return 0;
}
