// Probe-matrix batch 1: Geometry::bulge_kind (F01) and Geometry::is_arc_bulge (F02).
#include "nscad/geometry.hpp"
#include "nscad/policy.hpp"

#include <cmath>
#include <cstdio>
#include <limits>

using nscad::kernel::BulgeKind;
using nscad::kernel::Geometry;
using nscad::kernel::Point2D;
using nscad::kernel::policy::GEOMETRIC_EPS;
using nscad::kernel::policy::MAX_COORDINATE;

namespace {

volatile double g_sink = 0.0;

double vol(double x) {
    volatile double v = x;
    return v;
}

Point2D pt(double x, double y) { return Point2D{vol(x), vol(y)}; }

const char* kind_name(BulgeKind k) {
    if (k == BulgeKind::Straight) {
        return "Straight";
    }
    if (k == BulgeKind::Arc) {
        return "Arc";
    }
    if (k == BulgeKind::Degenerate) {
        return "Degenerate";
    }
    return "Unknown";
}

int kind_hit(BulgeKind k) { return k == BulgeKind::Arc ? 1 : 0; }

void print_num(double v) {
    if (std::isnan(v)) {
        std::printf("nan");
        return;
    }
    if (std::isinf(v)) {
        std::printf(v > 0.0 ? "+inf" : "-inf");
        return;
    }
    std::printf("%.17g", v);
}

void print_vec2(double a, double b) {
    std::printf("[");
    print_num(a);
    std::printf(",");
    print_num(b);
    std::printf("]");
}

BulgeKind kind_of(const Point2D& p1, const Point2D& p2, double bulge) {
    const BulgeKind k = Geometry::bulge_kind(p1, p2, vol(bulge));
    g_sink += static_cast<double>(static_cast<int>(k));
    return k;
}

int arc_of(const Point2D& p1, const Point2D& p2, double bulge) {
    const bool a = Geometry::is_arc_bulge(p1, p2, vol(bulge));
    g_sink += a ? 1.0 : 0.0;
    return a ? 1 : 0;
}

void emit_f01_leaf_c1(const char* cell, const Point2D& base_p, const Point2D& other, double bulge,
                      bool drive_p1) {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const Point2D dx = pt(nan, base_p.y);
    const Point2D dy = pt(base_p.x, nan);
    const BulgeKind kx = drive_p1 ? kind_of(dx, other, bulge) : kind_of(other, dx, bulge);
    const BulgeKind ky = drive_p1 ? kind_of(dy, other, bulge) : kind_of(other, dy, bulge);
    std::printf("CELL %s nan_x_in=", cell);
    print_vec2(nan, base_p.y);
    std::printf(" nan_x_hit=%d nan_x_out=%s nan_y_in=", kind_hit(kx), kind_name(kx));
    print_vec2(base_p.x, nan);
    std::printf(" nan_y_hit=%d nan_y_out=%s\n", kind_hit(ky), kind_name(ky));
}

void emit_f01_leaf_c2(const char* cell, const Point2D& base_p, const Point2D& other, double bulge,
                      bool drive_p1) {
    const double pinf = std::numeric_limits<double>::infinity();
    const double ninf = -pinf;
    auto drive = [&](double vx, double vy) {
        const Point2D d = pt(vx, vy);
        return drive_p1 ? kind_of(d, other, bulge) : kind_of(other, d, bulge);
    };
    const BulgeKind kpx = drive(pinf, base_p.y);
    const BulgeKind knx = drive(ninf, base_p.y);
    const BulgeKind kpy = drive(base_p.x, pinf);
    const BulgeKind kny = drive(base_p.x, ninf);
    std::printf("CELL %s pinf_x_in=", cell);
    print_vec2(pinf, base_p.y);
    std::printf(" pinf_x_hit=%d pinf_x_out=%s ninf_x_in=", kind_hit(kpx), kind_name(kpx));
    print_vec2(ninf, base_p.y);
    std::printf(" ninf_x_hit=%d ninf_x_out=%s pinf_y_in=", kind_hit(knx), kind_name(knx));
    print_vec2(base_p.x, pinf);
    std::printf(" pinf_y_hit=%d pinf_y_out=%s ninf_y_in=", kind_hit(kpy), kind_name(kpy));
    print_vec2(base_p.x, ninf);
    std::printf(" ninf_y_hit=%d ninf_y_out=%s\n", kind_hit(kny), kind_name(kny));
}

void emit_f02_leaf_c1(const char* cell, const Point2D& base_p, const Point2D& other, double bulge,
                      bool drive_p1) {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    auto drive = [&](double vx, double vy) {
        const Point2D d = pt(vx, vy);
        return drive_p1 ? arc_of(d, other, bulge) : arc_of(other, d, bulge);
    };
    const int hx = drive(nan, base_p.y);
    const int hy = drive(base_p.x, nan);
    std::printf("CELL %s nan_x_in=", cell);
    print_vec2(nan, base_p.y);
    std::printf(" nan_x_hit=%d nan_y_in=", hx);
    print_vec2(base_p.x, nan);
    std::printf(" nan_y_hit=%d\n", hy);
}

void emit_f02_leaf_c2(const char* cell, const Point2D& base_p, const Point2D& other, double bulge,
                      bool drive_p1) {
    const double pinf = std::numeric_limits<double>::infinity();
    const double ninf = -pinf;
    auto drive = [&](double vx, double vy) {
        const Point2D d = pt(vx, vy);
        return drive_p1 ? arc_of(d, other, bulge) : arc_of(other, d, bulge);
    };
    const int hpx = drive(pinf, base_p.y);
    const int hnx = drive(ninf, base_p.y);
    const int hpy = drive(base_p.x, pinf);
    const int hny = drive(base_p.x, ninf);
    std::printf("CELL %s pinf_x_in=", cell);
    print_vec2(pinf, base_p.y);
    std::printf(" pinf_x_hit=%d ninf_x_in=", hpx);
    print_vec2(ninf, base_p.y);
    std::printf(" ninf_x_hit=%d pinf_y_in=", hnx);
    print_vec2(base_p.x, pinf);
    std::printf(" pinf_y_hit=%d ninf_y_in=", hpy);
    print_vec2(base_p.x, ninf);
    std::printf(" ninf_y_hit=%d\n", hny);
}

}  // namespace

int main() {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double pinf = std::numeric_limits<double>::infinity();
    const double ninf = -pinf;
    const double pz = 0.0;
    const double nz = -0.0;
    const Point2D o = pt(0.0, 0.0);
    const Point2D two = pt(2.0, 0.0);
    const double arc_b = 1.0;

    // ----- F01 bulge_kind -----
    emit_f01_leaf_c1("F01.p1.C1", o, two, arc_b, true);
    emit_f01_leaf_c2("F01.p1.C2", o, two, arc_b, true);
    {
        const BulgeKind kpp = kind_of(pt(pz, pz), two, arc_b);
        const BulgeKind knn = kind_of(pt(nz, nz), pt(2.0, nz), arc_b);
        const BulgeKind kmix = kind_of(pt(nz, pz), pt(2.0, nz), arc_b);
        std::printf("CELL F01.p1.C3 pz_out=%s nz_out=%s mix_out=%s pz_hit=%d nz_hit=%d\n",
                    kind_name(kpp), kind_name(knn), kind_name(kmix), kind_hit(kpp), kind_hit(knn));
    }
    {
        const BulgeKind kn = kind_of(pt(-3.0, -4.0), pt(0.0, 0.0), arc_b);
        const BulgeKind kb = kind_of(o, two, -1.0);
        std::printf("CELL F01.p1.C4 neg_pt_out=%s neg_pt_hit=%d neg_bulge_out=%s\n", kind_name(kn),
                    kind_hit(kn), kind_name(kb));
    }
    {
        const BulgeKind kmax = kind_of(pt(-MAX_COORDINATE, 0.0), pt(MAX_COORDINATE, 0.0), arc_b);
        const BulgeKind kdmax =
            kind_of(pt(-std::numeric_limits<double>::max(), 0.0),
                    pt(std::numeric_limits<double>::max(), 0.0), arc_b);
        const BulgeKind kdmin =
            kind_of(o, pt(std::numeric_limits<double>::min(), 0.0), arc_b);
        const BulgeKind kden =
            kind_of(o, pt(std::numeric_limits<double>::denorm_min(), 0.0), arc_b);
        std::printf(
            "CELL F01.p1.C5 maxcoord_out=%s dmax_out=%s dmin_out=%s denorm_out=%s maxcoord_hit=%d "
            "dmax_hit=%d\n",
            kind_name(kmax), kind_name(kdmax), kind_name(kdmin), kind_name(kden), kind_hit(kmax),
            kind_hit(kdmax));
    }

    emit_f01_leaf_c1("F01.p2.C1", two, o, arc_b, false);
    emit_f01_leaf_c2("F01.p2.C2", two, o, arc_b, false);
    {
        const BulgeKind kpp = kind_of(o, pt(2.0, pz), arc_b);
        const BulgeKind knn = kind_of(pt(nz, nz), pt(2.0, nz), arc_b);
        std::printf("CELL F01.p2.C3 pz_out=%s nz_out=%s pz_hit=%d nz_hit=%d\n", kind_name(kpp),
                    kind_name(knn), kind_hit(kpp), kind_hit(knn));
    }
    {
        const BulgeKind kn = kind_of(o, pt(-10.0, -1.0), arc_b);
        std::printf("CELL F01.p2.C4 neg_pt_out=%s neg_pt_hit=%d\n", kind_name(kn), kind_hit(kn));
    }
    {
        const BulgeKind kmax = kind_of(pt(0.0, 0.0), pt(MAX_COORDINATE, 0.0), arc_b);
        const BulgeKind kdmax = kind_of(o, pt(std::numeric_limits<double>::max(), 0.0), arc_b);
        const BulgeKind kdmin = kind_of(o, pt(std::numeric_limits<double>::min(), 0.0), 1.0e12);
        const BulgeKind kden =
            kind_of(o, pt(std::numeric_limits<double>::denorm_min(), 0.0), 1.0e12);
        std::printf(
            "CELL F01.p2.C5 maxcoord_out=%s dmax_out=%s dmin_huge_bulge_out=%s denorm_huge_bulge_out=%s "
            "maxcoord_hit=%d dmax_hit=%d\n",
            kind_name(kmax), kind_name(kdmax), kind_name(kdmin), kind_name(kden), kind_hit(kmax),
            kind_hit(kdmax));
    }

    {
        const BulgeKind kn = kind_of(o, two, nan);
        std::printf("CELL F01.bulge.C1 val_in=nan val_hit=%d val_out=%s\n", kind_hit(kn),
                    kind_name(kn));
    }
    {
        const BulgeKind kp = kind_of(o, two, pinf);
        const BulgeKind kn = kind_of(o, two, ninf);
        std::printf("CELL F01.bulge.C2 pinf_in=+inf pinf_hit=%d pinf_out=%s ninf_in=-inf ninf_hit=%d "
                    "ninf_out=%s\n",
                    kind_hit(kp), kind_name(kp), kind_hit(kn), kind_name(kn));
    }
    {
        const BulgeKind kp = kind_of(o, two, pz);
        const BulgeKind kn = kind_of(o, two, nz);
        std::printf("CELL F01.bulge.C3 pz_out=%s nz_out=%s pz_hit=%d nz_hit=%d\n", kind_name(kp),
                    kind_name(kn), kind_hit(kp), kind_hit(kn));
    }
    {
        const BulgeKind kn = kind_of(o, two, -1.0);
        const BulgeKind ks = kind_of(o, two, -1.0e-6);
        std::printf("CELL F01.bulge.C4 neg_arc_out=%s neg_straight_out=%s neg_arc_hit=%d\n",
                    kind_name(kn), kind_name(ks), kind_hit(kn));
    }
    {
        const BulgeKind ktiny = kind_of(o, two, std::numeric_limits<double>::min());
        const BulgeKind kden = kind_of(o, two, std::numeric_limits<double>::denorm_min());
        const BulgeKind khuge = kind_of(o, two, std::numeric_limits<double>::max());
        const BulgeKind kcoord = kind_of(o, two, MAX_COORDINATE);
        std::printf("CELL F01.bulge.C5 dmin_out=%s denorm_out=%s dmax_out=%s maxcoord_out=%s "
                    "dmax_hit=%d\n",
                    kind_name(ktiny), kind_name(kden), kind_name(khuge), kind_name(kcoord),
                    kind_hit(khuge));
    }
    {
        const BulgeKind fwd = kind_of(o, two, arc_b);
        const BulgeKind swp = kind_of(two, o, arc_b);
        const BulgeKind fwd_s = kind_of(o, two, 1.0e-6);
        const BulgeKind swp_s = kind_of(two, o, 1.0e-6);
        std::printf("CELL F01.C8 fwd_out=%s swap_out=%s fwd_straight_out=%s swap_straight_out=%s "
                    "same=%d\n",
                    kind_name(fwd), kind_name(swp), kind_name(fwd_s), kind_name(swp_s),
                    (fwd == swp && fwd_s == swp_s) ? 1 : 0);
    }
    {
        const BulgeKind kp = kind_of(o, two, 1.0);
        const BulgeKind kn = kind_of(o, two, -1.0);
        const BulgeKind krefn = kind_of(pt(0.0, -0.0), pt(2.0, -0.0), 1.0);
        std::printf("CELL F01.C9 pos_out=%s neg_out=%s reflect_out=%s same_sign=%d\n", kind_name(kp),
                    kind_name(kn), kind_name(krefn), (kp == kn) ? 1 : 0);
    }
    {
        const double below = 0.5 * GEOMETRIC_EPS;
        const double above = 1.5 * GEOMETRIC_EPS;
        const BulgeKind kb = kind_of(o, two, below);
        const BulgeKind ka = kind_of(o, two, above);
        const BulgeKind kcoin = kind_of(o, o, 1.0);
        const BulgeKind kshort = kind_of(o, pt(1.0e-7, 0.0), 1000.0);
        const BulgeKind kshort_s = kind_of(o, pt(1.0e-7, 0.0), 1.0);
        const BulgeKind kov =
            kind_of(pt(1.0e308, 0.0), pt(-1.0e308, 0.0), 1.0);
        std::printf("CELL F01.C10 eps_val=%.17g below_eps_in=%.17g below_eps_out=%s below_eps_hit=%d "
                    "above_eps_in=%.17g above_eps_out=%s above_eps_hit=%d coincident_out=%s "
                    "short_arc_out=%s short_straight_out=%s overflow_out=%s\n",
                    GEOMETRIC_EPS, below, kind_name(kb), kind_hit(kb), above, kind_name(ka),
                    kind_hit(ka), kind_name(kcoin), kind_name(kshort), kind_name(kshort_s),
                    kind_name(kov));
    }
    {
        const BulgeKind kenv = kind_of(pt(-MAX_COORDINATE, -MAX_COORDINATE),
                                       pt(MAX_COORDINATE, MAX_COORDINATE), 1.0);
        const BulgeKind klong = kind_of(pt(-1.0e7, 0.0), pt(1.0e7, 0.0), 5.0e-13);
        const BulgeKind ktinyb = kind_of(o, two, 5.0e-13);
        const BulgeKind kmix = kind_of(pt(-MAX_COORDINATE, 0.0), pt(MAX_COORDINATE, 1.0), 1.0e-20);
        std::printf("CELL F01.C11 env_diag_out=%s long_small_bulge_out=%s unit_tiny_bulge_out=%s "
                    "env_tiny_bulge_out=%s env_hit=%d long_hit=%d\n",
                    kind_name(kenv), kind_name(klong), kind_name(ktinyb), kind_name(kmix),
                    kind_hit(kenv), kind_hit(klong));
    }

    // ----- F02 is_arc_bulge -----
    emit_f02_leaf_c1("F02.p1.C1", o, two, arc_b, true);
    emit_f02_leaf_c2("F02.p1.C2", o, two, arc_b, true);
    {
        const int hpp = arc_of(pt(pz, pz), two, arc_b);
        const int hnn = arc_of(pt(nz, nz), pt(2.0, nz), arc_b);
        std::printf("CELL F02.p1.C3 pz_hit=%d nz_hit=%d\n", hpp, hnn);
    }
    {
        const int hn = arc_of(pt(-3.0, -4.0), pt(0.0, 0.0), arc_b);
        const int hb = arc_of(o, two, -1.0);
        std::printf("CELL F02.p1.C4 neg_pt_hit=%d neg_bulge_hit=%d\n", hn, hb);
    }
    {
        const int hmax = arc_of(pt(-MAX_COORDINATE, 0.0), pt(MAX_COORDINATE, 0.0), arc_b);
        const int hdmax = arc_of(pt(-std::numeric_limits<double>::max(), 0.0),
                                 pt(std::numeric_limits<double>::max(), 0.0), arc_b);
        const int hdmin = arc_of(o, pt(std::numeric_limits<double>::min(), 0.0), arc_b);
        const int hden = arc_of(o, pt(std::numeric_limits<double>::denorm_min(), 0.0), arc_b);
        std::printf("CELL F02.p1.C5 maxcoord_hit=%d dmax_hit=%d dmin_hit=%d denorm_hit=%d\n", hmax,
                    hdmax, hdmin, hden);
    }

    emit_f02_leaf_c1("F02.p2.C1", two, o, arc_b, false);
    emit_f02_leaf_c2("F02.p2.C2", two, o, arc_b, false);
    {
        const int hpp = arc_of(o, pt(2.0, pz), arc_b);
        const int hnn = arc_of(pt(nz, nz), pt(2.0, nz), arc_b);
        std::printf("CELL F02.p2.C3 pz_hit=%d nz_hit=%d\n", hpp, hnn);
    }
    {
        const int hn = arc_of(o, pt(-10.0, -1.0), arc_b);
        std::printf("CELL F02.p2.C4 neg_pt_hit=%d\n", hn);
    }
    {
        const int hmax = arc_of(o, pt(MAX_COORDINATE, 0.0), arc_b);
        const int hdmax = arc_of(o, pt(std::numeric_limits<double>::max(), 0.0), arc_b);
        const int hdmin = arc_of(o, pt(std::numeric_limits<double>::min(), 0.0), 1.0e12);
        const int hden = arc_of(o, pt(std::numeric_limits<double>::denorm_min(), 0.0), 1.0e12);
        std::printf("CELL F02.p2.C5 maxcoord_hit=%d dmax_hit=%d dmin_huge_bulge_hit=%d "
                    "denorm_huge_bulge_hit=%d\n",
                    hmax, hdmax, hdmin, hden);
    }

    {
        const int hn = arc_of(o, two, nan);
        std::printf("CELL F02.bulge.C1 val_in=nan val_hit=%d\n", hn);
    }
    {
        const int hp = arc_of(o, two, pinf);
        const int hn = arc_of(o, two, ninf);
        std::printf("CELL F02.bulge.C2 pinf_in=+inf pinf_hit=%d ninf_in=-inf ninf_hit=%d\n", hp, hn);
    }
    {
        const int hp = arc_of(o, two, pz);
        const int hn = arc_of(o, two, nz);
        std::printf("CELL F02.bulge.C3 pz_hit=%d nz_hit=%d\n", hp, hn);
    }
    {
        const int hn = arc_of(o, two, -1.0);
        const int hs = arc_of(o, two, -1.0e-6);
        std::printf("CELL F02.bulge.C4 neg_arc_hit=%d neg_straight_hit=%d\n", hn, hs);
    }
    {
        const int htiny = arc_of(o, two, std::numeric_limits<double>::min());
        const int hden = arc_of(o, two, std::numeric_limits<double>::denorm_min());
        const int hhuge = arc_of(o, two, std::numeric_limits<double>::max());
        const int hcoord = arc_of(o, two, MAX_COORDINATE);
        std::printf("CELL F02.bulge.C5 dmin_hit=%d denorm_hit=%d dmax_hit=%d maxcoord_hit=%d\n",
                    htiny, hden, hhuge, hcoord);
    }
    {
        const int fwd = arc_of(o, two, arc_b);
        const int swp = arc_of(two, o, arc_b);
        const int fwd_s = arc_of(o, two, 1.0e-6);
        const int swp_s = arc_of(two, o, 1.0e-6);
        std::printf("CELL F02.C8 fwd_hit=%d swap_hit=%d fwd_straight_hit=%d swap_straight_hit=%d "
                    "same=%d\n",
                    fwd, swp, fwd_s, swp_s, (fwd == swp && fwd_s == swp_s) ? 1 : 0);
    }
    {
        const int hp = arc_of(o, two, 1.0);
        const int hn = arc_of(o, two, -1.0);
        const int href = arc_of(pt(0.0, -0.0), pt(2.0, -0.0), 1.0);
        std::printf("CELL F02.C9 pos_hit=%d neg_hit=%d reflect_hit=%d same_sign=%d\n", hp, hn, href,
                    (hp == hn) ? 1 : 0);
    }
    {
        const double below = 0.5 * GEOMETRIC_EPS;
        const double above = 1.5 * GEOMETRIC_EPS;
        const int hb = arc_of(o, two, below);
        const int ha = arc_of(o, two, above);
        const int hcoin = arc_of(o, o, 1.0);
        const int hshort = arc_of(o, pt(1.0e-7, 0.0), 1000.0);
        const int hshort_s = arc_of(o, pt(1.0e-7, 0.0), 1.0);
        const int hov = arc_of(pt(1.0e308, 0.0), pt(-1.0e308, 0.0), 1.0);
        std::printf("CELL F02.C10 below_eps_in=%.17g below_eps_hit=%d above_eps_in=%.17g "
                    "above_eps_hit=%d coincident_hit=%d short_arc_hit=%d short_straight_hit=%d "
                    "overflow_hit=%d\n",
                    below, hb, above, ha, hcoin, hshort, hshort_s, hov);
    }
    {
        const int henv = arc_of(pt(-MAX_COORDINATE, -MAX_COORDINATE),
                                pt(MAX_COORDINATE, MAX_COORDINATE), 1.0);
        const int hlong = arc_of(pt(-1.0e7, 0.0), pt(1.0e7, 0.0), 5.0e-13);
        const int htinyb = arc_of(o, two, 5.0e-13);
        const int hmix = arc_of(pt(-MAX_COORDINATE, 0.0), pt(MAX_COORDINATE, 1.0), 1.0e-20);
        std::printf("CELL F02.C11 env_diag_hit=%d long_small_bulge_hit=%d unit_tiny_bulge_hit=%d "
                    "env_tiny_bulge_hit=%d\n",
                    henv, hlong, htinyb, hmix);
    }

    std::printf("sink=%.17g\n", static_cast<double>(g_sink));
    return 0;
}
