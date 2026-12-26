// Probe-matrix batch 2: Geometry::bulge_arc (F03).
#include "nscad/geometry.hpp"
#include "nscad/policy.hpp"

#include <bit>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <limits>

using nscad::kernel::BulgeArc;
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

bool same_d(double a, double b) {
    return std::bit_cast<std::uint64_t>(a) == std::bit_cast<std::uint64_t>(b);
}

bool same_pt(const Point2D& a, const Point2D& b) { return same_d(a.x, b.x) && same_d(a.y, b.y); }

bool same_arc(const BulgeArc& a, const BulgeArc& b) {
    return same_pt(a.center, b.center) && same_d(a.radius, b.radius) &&
           same_d(a.start_angle, b.start_angle) && same_d(a.sweep, b.sweep) &&
           same_pt(a.midpoint, b.midpoint);
}

bool finite_arc(const BulgeArc& a) {
    return std::isfinite(a.center.x) && std::isfinite(a.center.y) && std::isfinite(a.radius) &&
           std::isfinite(a.start_angle) && std::isfinite(a.sweep) && std::isfinite(a.midpoint.x) &&
           std::isfinite(a.midpoint.y);
}

BulgeArc seed_arc() {
    BulgeArc a;
    a.center = Point2D{3.0, 4.0};
    a.radius = 5.0;
    a.start_angle = 0.25;
    a.sweep = 0.5;
    a.midpoint = Point2D{6.0, 7.0};
    return a;
}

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

void print_arc_leaves(const BulgeArc& a) {
    std::printf("[");
    print_num(a.center.x);
    std::printf(",");
    print_num(a.center.y);
    std::printf(",");
    print_num(a.radius);
    std::printf(",");
    print_num(a.start_angle);
    std::printf(",");
    print_num(a.sweep);
    std::printf(",");
    print_num(a.midpoint.x);
    std::printf(",");
    print_num(a.midpoint.y);
    std::printf("]");
}

struct Call {
    int hit;
    int preserved;
    int finite;
    BulgeArc out;
};

Call call_arc(const Point2D& p1, const Point2D& p2, double bulge, BulgeArc seed) {
    BulgeArc out = seed;
    const bool ok = Geometry::bulge_arc(p1, p2, vol(bulge), out);
    g_sink += ok ? 1.0 : 0.0;
    g_sink += out.radius;
    Call c;
    c.hit = ok ? 1 : 0;
    c.preserved = same_arc(out, seed) ? 1 : 0;
    c.finite = finite_arc(out) ? 1 : 0;
    c.out = out;
    return c;
}

void print_hit_out(const char* prefix, const Call& c) {
    std::printf(" %s_hit=%d %s_preserved=%d %s_finite=%d %s_out_radius=", prefix, c.hit, prefix,
                c.preserved, prefix, c.finite, prefix);
    print_num(c.out.radius);
    std::printf(" %s_out_cx=", prefix);
    print_num(c.out.center.x);
    std::printf(" %s_out_cy=", prefix);
    print_num(c.out.center.y);
}

void emit_p_c1(const char* cell, const Point2D& base_p, const Point2D& other, double bulge,
               bool drive_p1) {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const BulgeArc seed = seed_arc();
    const Point2D dx = pt(nan, base_p.y);
    const Point2D dy = pt(base_p.x, nan);
    const Call cx = drive_p1 ? call_arc(dx, other, bulge, seed) : call_arc(other, dx, bulge, seed);
    const Call cy = drive_p1 ? call_arc(dy, other, bulge, seed) : call_arc(other, dy, bulge, seed);
    std::printf("CELL %s nan_x_in=", cell);
    print_vec2(nan, base_p.y);
    print_hit_out("nan_x", cx);
    std::printf(" nan_y_in=");
    print_vec2(base_p.x, nan);
    print_hit_out("nan_y", cy);
    std::printf("\n");
}

void emit_p_c2(const char* cell, const Point2D& base_p, const Point2D& other, double bulge,
               bool drive_p1) {
    const double pinf = std::numeric_limits<double>::infinity();
    const double ninf = -pinf;
    const BulgeArc seed = seed_arc();
    auto drive = [&](double vx, double vy) {
        const Point2D d = pt(vx, vy);
        return drive_p1 ? call_arc(d, other, bulge, seed) : call_arc(other, d, bulge, seed);
    };
    const Call cpx = drive(pinf, base_p.y);
    const Call cnx = drive(ninf, base_p.y);
    const Call cpy = drive(base_p.x, pinf);
    const Call cny = drive(base_p.x, ninf);
    std::printf("CELL %s pinf_x_in=", cell);
    print_vec2(pinf, base_p.y);
    print_hit_out("pinf_x", cpx);
    std::printf(" ninf_x_in=");
    print_vec2(ninf, base_p.y);
    print_hit_out("ninf_x", cnx);
    std::printf(" pinf_y_in=");
    print_vec2(base_p.x, pinf);
    print_hit_out("pinf_y", cpy);
    std::printf(" ninf_y_in=");
    print_vec2(base_p.x, ninf);
    print_hit_out("ninf_y", cny);
    std::printf("\n");
}

BulgeArc with_leaf(BulgeArc a, int leaf, double v) {
    if (leaf == 0) {
        a.center.x = v;
    } else if (leaf == 1) {
        a.center.y = v;
    } else if (leaf == 2) {
        a.radius = v;
    } else if (leaf == 3) {
        a.start_angle = v;
    } else if (leaf == 4) {
        a.sweep = v;
    } else if (leaf == 5) {
        a.midpoint.x = v;
    } else {
        a.midpoint.y = v;
    }
    return a;
}

const char* kOutLeaves[7] = {"center_x", "center_y",     "radius",     "start_angle",
                             "sweep",    "midpoint_x",  "midpoint_y"};

void emit_out_c1(const Point2D& p1, const Point2D& p2, double bulge) {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const BulgeArc base = seed_arc();
    std::printf("CELL F03.out.C1");
    for (int i = 0; i < 7; ++i) {
        const BulgeArc seed = with_leaf(base, i, nan);
        const Call c = call_arc(p1, p2, bulge, seed);
        std::printf(" nan_%s_in=", kOutLeaves[i]);
        print_arc_leaves(seed);
        char pref[32];
        std::snprintf(pref, sizeof(pref), "nan_%s", kOutLeaves[i]);
        print_hit_out(pref, c);
    }
    std::printf("\n");
}

void emit_out_c2(const Point2D& p1, const Point2D& p2, double bulge) {
    const double pinf = std::numeric_limits<double>::infinity();
    const double ninf = -pinf;
    const BulgeArc base = seed_arc();
    std::printf("CELL F03.out.C2");
    for (int i = 0; i < 7; ++i) {
        const BulgeArc sp = with_leaf(base, i, pinf);
        const BulgeArc sn = with_leaf(base, i, ninf);
        const Call cp = call_arc(p1, p2, bulge, sp);
        const Call cn = call_arc(p1, p2, bulge, sn);
        std::printf(" pinf_%s_in=", kOutLeaves[i]);
        print_arc_leaves(sp);
        char ppref[32];
        std::snprintf(ppref, sizeof(ppref), "pinf_%s", kOutLeaves[i]);
        print_hit_out(ppref, cp);
        std::printf(" ninf_%s_in=", kOutLeaves[i]);
        print_arc_leaves(sn);
        char npref[32];
        std::snprintf(npref, sizeof(npref), "ninf_%s", kOutLeaves[i]);
        print_hit_out(npref, cn);
    }
    std::printf("\n");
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
    const BulgeArc seed = seed_arc();

    emit_p_c1("F03.p1.C1", o, two, arc_b, true);
    emit_p_c2("F03.p1.C2", o, two, arc_b, true);
    {
        const Call cpp = call_arc(pt(pz, pz), two, arc_b, seed);
        const Call cnn = call_arc(pt(nz, nz), pt(2.0, nz), arc_b, seed);
        const Call cmix = call_arc(pt(nz, pz), pt(2.0, nz), arc_b, seed);
        std::printf("CELL F03.p1.C3 pz_hit=%d nz_hit=%d mix_hit=%d pz_out_radius=", cpp.hit, cnn.hit,
                    cmix.hit);
        print_num(cpp.out.radius);
        std::printf(" nz_out_radius=");
        print_num(cnn.out.radius);
        std::printf("\n");
    }
    {
        const Call cn = call_arc(pt(-3.0, -4.0), pt(0.0, 0.0), arc_b, seed);
        std::printf("CELL F03.p1.C4 neg_hit=%d neg_out_radius=", cn.hit);
        print_num(cn.out.radius);
        std::printf(" neg_out_cx=");
        print_num(cn.out.center.x);
        std::printf(" neg_out_cy=");
        print_num(cn.out.center.y);
        std::printf("\n");
    }
    {
        const Call cmax = call_arc(pt(-MAX_COORDINATE, 0.0), pt(MAX_COORDINATE, 0.0), arc_b, seed);
        const Call cdmax = call_arc(pt(std::numeric_limits<double>::max(), 0.0), two, arc_b, seed);
        const Call cdmin = call_arc(pt(std::numeric_limits<double>::min(), 0.0), two, arc_b, seed);
        const Call cden = call_arc(pt(std::numeric_limits<double>::denorm_min(), 0.0), two, arc_b, seed);
        std::printf("CELL F03.p1.C5 maxcoord_hit=%d dmax_hit=%d dmin_hit=%d denorm_hit=%d "
                    "maxcoord_out_radius=",
                    cmax.hit, cdmax.hit, cdmin.hit, cden.hit);
        print_num(cmax.out.radius);
        std::printf(" dmax_preserved=%d dmin_out_radius=", cdmax.preserved);
        print_num(cdmin.out.radius);
        std::printf("\n");
    }

    emit_p_c1("F03.p2.C1", two, o, arc_b, false);
    emit_p_c2("F03.p2.C2", two, o, arc_b, false);
    {
        const Call cpp = call_arc(o, pt(2.0, pz), arc_b, seed);
        const Call cnn = call_arc(pt(nz, nz), pt(2.0, nz), arc_b, seed);
        std::printf("CELL F03.p2.C3 pz_hit=%d nz_hit=%d pz_out_radius=", cpp.hit, cnn.hit);
        print_num(cpp.out.radius);
        std::printf("\n");
    }
    {
        const Call cn = call_arc(pt(0.0, 0.0), pt(-3.0, -4.0), arc_b, seed);
        std::printf("CELL F03.p2.C4 neg_hit=%d neg_out_radius=", cn.hit);
        print_num(cn.out.radius);
        std::printf(" neg_out_cx=");
        print_num(cn.out.center.x);
        std::printf(" neg_out_cy=");
        print_num(cn.out.center.y);
        std::printf("\n");
    }
    {
        const Call cmax = call_arc(pt(-MAX_COORDINATE, 0.0), pt(MAX_COORDINATE, 0.0), arc_b, seed);
        const Call cdmax = call_arc(o, pt(std::numeric_limits<double>::max(), 0.0), arc_b, seed);
        const Call cdmin = call_arc(o, pt(std::numeric_limits<double>::min(), 0.0), arc_b, seed);
        const Call cden = call_arc(o, pt(std::numeric_limits<double>::denorm_min(), 0.0), arc_b, seed);
        std::printf("CELL F03.p2.C5 maxcoord_hit=%d dmax_hit=%d dmin_hit=%d denorm_hit=%d "
                    "maxcoord_out_radius=",
                    cmax.hit, cdmax.hit, cdmin.hit, cden.hit);
        print_num(cmax.out.radius);
        std::printf(" dmax_preserved=%d\n", cdmax.preserved);
    }

    {
        const Call cn = call_arc(o, two, nan, seed);
        std::printf("CELL F03.bulge.C1 val_in=nan");
        print_hit_out("val", cn);
        std::printf("\n");
    }
    {
        const Call cp = call_arc(o, two, pinf, seed);
        const Call cn = call_arc(o, two, ninf, seed);
        std::printf("CELL F03.bulge.C2 pinf_in=+inf");
        print_hit_out("pinf", cp);
        std::printf(" ninf_in=-inf");
        print_hit_out("ninf", cn);
        std::printf("\n");
    }
    {
        const Call cpp = call_arc(o, two, pz, seed);
        const Call cnn = call_arc(o, two, nz, seed);
        std::printf("CELL F03.bulge.C3 pz_hit=%d nz_hit=%d pz_preserved=%d nz_preserved=%d\n",
                    cpp.hit, cnn.hit, cpp.preserved, cnn.preserved);
    }
    {
        const Call cn = call_arc(o, two, -1.0, seed);
        std::printf("CELL F03.bulge.C4 neg_hit=%d neg_out_radius=", cn.hit);
        print_num(cn.out.radius);
        std::printf(" neg_out_cy=");
        print_num(cn.out.center.y);
        std::printf(" neg_out_sweep=");
        print_num(cn.out.sweep);
        std::printf("\n");
    }
    {
        const Call cdmin = call_arc(o, two, std::numeric_limits<double>::min(), seed);
        const Call cden = call_arc(o, two, std::numeric_limits<double>::denorm_min(), seed);
        const Call cdmax = call_arc(o, two, std::numeric_limits<double>::max(), seed);
        const Call cmax = call_arc(o, two, MAX_COORDINATE, seed);
        std::printf("CELL F03.bulge.C5 dmin_hit=%d denorm_hit=%d dmax_hit=%d maxcoord_hit=%d "
                    "dmax_preserved=%d maxcoord_out_radius=",
                    cdmin.hit, cden.hit, cdmax.hit, cmax.hit, cdmax.preserved);
        print_num(cmax.out.radius);
        std::printf("\n");
    }

    emit_out_c1(o, two, arc_b);
    emit_out_c2(o, two, arc_b);
    {
        BulgeArc sp = seed;
        sp.center.x = pz;
        sp.center.y = nz;
        sp.radius = pz;
        const Call cpp = call_arc(o, two, arc_b, sp);
        BulgeArc sn = seed;
        sn.center.x = nz;
        sn.center.y = nz;
        const Call cnn = call_arc(o, two, arc_b, sn);
        std::printf("CELL F03.out.C3 pz_hit=%d nz_hit=%d pz_out_radius=", cpp.hit, cnn.hit);
        print_num(cpp.out.radius);
        std::printf(" pz_finite=%d\n", cpp.finite);
    }
    {
        BulgeArc sn = seed;
        sn.center.x = -3.0;
        sn.center.y = -4.0;
        sn.radius = -5.0;
        sn.sweep = -0.5;
        const Call cn = call_arc(o, two, arc_b, sn);
        std::printf("CELL F03.out.C4 neg_hit=%d neg_out_radius=", cn.hit);
        print_num(cn.out.radius);
        std::printf(" neg_out_cy=");
        print_num(cn.out.center.y);
        std::printf("\n");
    }
    {
        BulgeArc smax = seed;
        smax.radius = MAX_COORDINATE;
        const Call cmax = call_arc(o, two, arc_b, smax);
        BulgeArc sdmax = seed;
        sdmax.radius = std::numeric_limits<double>::max();
        const Call cdmax = call_arc(o, two, arc_b, sdmax);
        BulgeArc sdmin = seed;
        sdmin.radius = std::numeric_limits<double>::min();
        const Call cdmin = call_arc(o, two, arc_b, sdmin);
        std::printf("CELL F03.out.C5 maxcoord_hit=%d dmax_hit=%d dmin_hit=%d maxcoord_out_radius=",
                    cmax.hit, cdmax.hit, cdmin.hit);
        print_num(cmax.out.radius);
        std::printf("\n");
    }

    {
        const Call fwd = call_arc(o, two, 0.5, seed);
        const Call swp = call_arc(two, o, 0.5, seed);
        const Call rec = call_arc(two, o, -0.5, seed);
        const int same_circle =
            (fwd.hit == 1 && rec.hit == 1 && same_d(fwd.out.radius, rec.out.radius) &&
             same_pt(fwd.out.center, rec.out.center) && same_pt(fwd.out.midpoint, rec.out.midpoint))
                ? 1
                : 0;
        std::printf("CELL F03.C8 fwd_hit=%d swap_same_hit=%d swap_neg_hit=%d same_circle=%d "
                    "fwd_out_cy=",
                    fwd.hit, swp.hit, rec.hit, same_circle);
        print_num(fwd.out.center.y);
        std::printf(" swap_same_out_cy=");
        print_num(swp.out.center.y);
        std::printf(" swap_neg_out_cy=");
        print_num(rec.out.center.y);
        std::printf(" fwd_out_radius=");
        print_num(fwd.out.radius);
        std::printf("\n");
    }
    {
        const Call pos = call_arc(o, two, 0.5, seed);
        const Call neg = call_arc(o, two, -0.5, seed);
        const Call refl = call_arc(pt(0.0, 0.0), pt(2.0, -0.0), -0.5, seed);
        std::printf("CELL F03.C9 pos_hit=%d neg_hit=%d pos_out_cy=", pos.hit, neg.hit);
        print_num(pos.out.center.y);
        std::printf(" neg_out_cy=");
        print_num(neg.out.center.y);
        std::printf(" pos_out_sweep=");
        print_num(pos.out.sweep);
        std::printf(" neg_out_sweep=");
        print_num(neg.out.sweep);
        std::printf(" pos_mid_y=");
        print_num(pos.out.midpoint.y);
        std::printf(" neg_mid_y=");
        print_num(neg.out.midpoint.y);
        std::printf(" refl_hit=%d\n", refl.hit);
    }
    {
        const Call coin = call_arc(pt(1.0, 1.0), pt(1.0, 1.0), arc_b, seed);
        const Call zb = call_arc(o, two, 0.0, seed);
        const Call at = call_arc(o, two, GEOMETRIC_EPS, seed);
        const Call above = call_arc(o, two, 2.0e-6, seed);
        const Call huge = call_arc(o, two, 1.0e300, seed);
        std::printf("CELL F03.C10 coincident_hit=%d zero_bulge_hit=%d at_eps_hit=%d above_eps_hit=%d "
                    "huge_hit=%d coincident_preserved=%d zero_preserved=%d at_eps_preserved=%d "
                    "above_out_radius=",
                    coin.hit, zb.hit, at.hit, above.hit, huge.hit, coin.preserved, zb.preserved,
                    at.preserved);
        print_num(above.out.radius);
        std::printf(" huge_preserved=%d\n", huge.preserved);
    }
    {
        const Call env = call_arc(pt(-MAX_COORDINATE, 0.0), pt(MAX_COORDINATE, 0.0), arc_b, seed);
        const Call lng = call_arc(pt(-1.0e7, 0.0), pt(1.0e7, 0.0), 5.0e-13, seed);
        const Call tiny = call_arc(o, two, 1.0e-12, seed);
        const Call mix = call_arc(o, pt(MAX_COORDINATE, 1.0e-8), arc_b, seed);
        std::printf("CELL F03.C11 env_hit=%d long_hit=%d tiny_hit=%d mix_hit=%d env_out_radius=",
                    env.hit, lng.hit, tiny.hit, mix.hit);
        print_num(env.out.radius);
        std::printf(" long_out_radius=");
        print_num(lng.out.radius);
        std::printf(" mix_out_radius=");
        print_num(mix.out.radius);
        std::printf(" tiny_preserved=%d\n", tiny.preserved);
    }
    {
        const Call zb = call_arc(o, two, 0.0, seed);
        const Call nanb = call_arc(o, two, nan, seed);
        const Call infb = call_arc(o, two, pinf, seed);
        const Call coin = call_arc(o, o, arc_b, seed);
        const Call huge = call_arc(o, two, 1.0e300, seed);
        const Call nanp = call_arc(pt(nan, 0.0), two, arc_b, seed);
        const Call ok = call_arc(o, two, arc_b, seed);
        std::printf("CELL F03.C12 zero_hit=%d zero_preserved=%d nan_hit=%d nan_preserved=%d "
                    "inf_hit=%d inf_preserved=%d coin_hit=%d coin_preserved=%d huge_hit=%d "
                    "huge_preserved=%d nanp_hit=%d nanp_preserved=%d ok_hit=%d ok_preserved=%d "
                    "ok_out_radius=",
                    zb.hit, zb.preserved, nanb.hit, nanb.preserved, infb.hit, infb.preserved,
                    coin.hit, coin.preserved, huge.hit, huge.preserved, nanp.hit, nanp.preserved,
                    ok.hit, ok.preserved);
        print_num(ok.out.radius);
        std::printf(" seed_radius=");
        print_num(seed.radius);
        std::printf("\n");
    }

    return g_sink == 0.0 ? 1 : 0;
}
