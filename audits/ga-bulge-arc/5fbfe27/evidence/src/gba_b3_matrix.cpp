// Probe-matrix batch 3: Geometry::bulge_to_arc (F04).
#include "nscad/geometry.hpp"
#include "nscad/policy.hpp"

#include <bit>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <limits>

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

struct Seed {
    Point2D center;
    double radius;
    double start_angle;
    double end_angle;
};

Seed seed_out() {
    Seed s;
    s.center = Point2D{3.0, 4.0};
    s.radius = 5.0;
    s.start_angle = 0.25;
    s.end_angle = 0.75;
    return s;
}

bool same_seed(const Seed& a, const Seed& b) {
    return same_pt(a.center, b.center) && same_d(a.radius, b.radius) &&
           same_d(a.start_angle, b.start_angle) && same_d(a.end_angle, b.end_angle);
}

bool finite_seed(const Seed& s) {
    return std::isfinite(s.center.x) && std::isfinite(s.center.y) && std::isfinite(s.radius) &&
           std::isfinite(s.start_angle) && std::isfinite(s.end_angle);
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

struct Call {
    int hit;
    int preserved;
    int finite;
    Seed out;
};

Call call_to_arc(const Point2D& p1, const Point2D& p2, double bulge, Seed seed) {
    Seed out = seed;
    const bool ok = Geometry::bulge_to_arc(p1, p2, vol(bulge), out.center, out.radius,
                                           out.start_angle, out.end_angle);
    g_sink += ok ? 1.0 : 0.0;
    g_sink += out.radius;
    Call c;
    c.hit = ok ? 1 : 0;
    c.preserved = same_seed(out, seed) ? 1 : 0;
    c.finite = finite_seed(out) ? 1 : 0;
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
    std::printf(" %s_out_start=", prefix);
    print_num(c.out.start_angle);
    std::printf(" %s_out_end=", prefix);
    print_num(c.out.end_angle);
}

void emit_p_c1(const char* cell, const Point2D& base_p, const Point2D& other, double bulge,
               bool drive_p1) {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const Seed seed = seed_out();
    const Point2D dx = pt(nan, base_p.y);
    const Point2D dy = pt(base_p.x, nan);
    const Call cx = drive_p1 ? call_to_arc(dx, other, bulge, seed) : call_to_arc(other, dx, bulge, seed);
    const Call cy = drive_p1 ? call_to_arc(dy, other, bulge, seed) : call_to_arc(other, dy, bulge, seed);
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
    const Seed seed = seed_out();
    auto drive = [&](double vx, double vy) {
        const Point2D d = pt(vx, vy);
        return drive_p1 ? call_to_arc(d, other, bulge, seed) : call_to_arc(other, d, bulge, seed);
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

void emit_center_c1(const Point2D& p1, const Point2D& p2, double bulge) {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const Seed base = seed_out();
    Seed sx = base;
    sx.center.x = nan;
    Seed sy = base;
    sy.center.y = nan;
    const Call cx = call_to_arc(p1, p2, bulge, sx);
    const Call cy = call_to_arc(p1, p2, bulge, sy);
    std::printf("CELL F04.out_center.C1 nan_x_in=");
    print_vec2(nan, base.center.y);
    print_hit_out("nan_x", cx);
    std::printf(" nan_y_in=");
    print_vec2(base.center.x, nan);
    print_hit_out("nan_y", cy);
    std::printf("\n");
}

void emit_center_c2(const Point2D& p1, const Point2D& p2, double bulge) {
    const double pinf = std::numeric_limits<double>::infinity();
    const double ninf = -pinf;
    const Seed base = seed_out();
    auto drive_x = [&](double v) {
        Seed s = base;
        s.center.x = v;
        return call_to_arc(p1, p2, bulge, s);
    };
    auto drive_y = [&](double v) {
        Seed s = base;
        s.center.y = v;
        return call_to_arc(p1, p2, bulge, s);
    };
    const Call cpx = drive_x(pinf);
    const Call cnx = drive_x(ninf);
    const Call cpy = drive_y(pinf);
    const Call cny = drive_y(ninf);
    std::printf("CELL F04.out_center.C2 pinf_x_in=");
    print_vec2(pinf, base.center.y);
    print_hit_out("pinf_x", cpx);
    std::printf(" ninf_x_in=");
    print_vec2(ninf, base.center.y);
    print_hit_out("ninf_x", cnx);
    std::printf(" pinf_y_in=");
    print_vec2(base.center.x, pinf);
    print_hit_out("pinf_y", cpy);
    std::printf(" ninf_y_in=");
    print_vec2(base.center.x, ninf);
    print_hit_out("ninf_y", cny);
    std::printf("\n");
}

enum class ScalarOut { Radius, Start, End };

Seed with_scalar(Seed s, ScalarOut which, double v) {
    if (which == ScalarOut::Radius) {
        s.radius = v;
    } else if (which == ScalarOut::Start) {
        s.start_angle = v;
    } else {
        s.end_angle = v;
    }
    return s;
}

void emit_scalar_c1(const char* cell, const Point2D& p1, const Point2D& p2, double bulge,
                    ScalarOut which) {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const Call c = call_to_arc(p1, p2, bulge, with_scalar(seed_out(), which, nan));
    std::printf("CELL %s val_in=nan", cell);
    print_hit_out("val", c);
    std::printf("\n");
}

void emit_scalar_c2(const char* cell, const Point2D& p1, const Point2D& p2, double bulge,
                    ScalarOut which) {
    const double pinf = std::numeric_limits<double>::infinity();
    const double ninf = -pinf;
    const Call cp = call_to_arc(p1, p2, bulge, with_scalar(seed_out(), which, pinf));
    const Call cn = call_to_arc(p1, p2, bulge, with_scalar(seed_out(), which, ninf));
    std::printf("CELL %s pinf_in=+inf", cell);
    print_hit_out("pinf", cp);
    std::printf(" ninf_in=-inf");
    print_hit_out("ninf", cn);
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
    const Seed seed = seed_out();

    emit_p_c1("F04.p1.C1", o, two, arc_b, true);
    emit_p_c2("F04.p1.C2", o, two, arc_b, true);
    {
        const Call cpp = call_to_arc(pt(pz, pz), two, arc_b, seed);
        const Call cnn = call_to_arc(pt(nz, nz), pt(2.0, nz), arc_b, seed);
        const Call cmix = call_to_arc(pt(nz, pz), pt(2.0, nz), arc_b, seed);
        std::printf("CELL F04.p1.C3 pz_hit=%d nz_hit=%d mix_hit=%d pz_out_radius=", cpp.hit, cnn.hit,
                    cmix.hit);
        print_num(cpp.out.radius);
        std::printf(" nz_out_radius=");
        print_num(cnn.out.radius);
        std::printf("\n");
    }
    {
        const Call cn = call_to_arc(pt(-3.0, -4.0), pt(0.0, 0.0), arc_b, seed);
        std::printf("CELL F04.p1.C4 neg_hit=%d neg_out_radius=", cn.hit);
        print_num(cn.out.radius);
        std::printf(" neg_out_cx=");
        print_num(cn.out.center.x);
        std::printf(" neg_out_cy=");
        print_num(cn.out.center.y);
        std::printf("\n");
    }
    {
        const Call cmax = call_to_arc(pt(-MAX_COORDINATE, 0.0), pt(MAX_COORDINATE, 0.0), arc_b, seed);
        const Call cdmax =
            call_to_arc(pt(std::numeric_limits<double>::max(), 0.0), two, arc_b, seed);
        const Call cdmin =
            call_to_arc(pt(std::numeric_limits<double>::min(), 0.0), two, arc_b, seed);
        const Call cden =
            call_to_arc(pt(std::numeric_limits<double>::denorm_min(), 0.0), two, arc_b, seed);
        std::printf("CELL F04.p1.C5 maxcoord_hit=%d dmax_hit=%d dmin_hit=%d denorm_hit=%d "
                    "maxcoord_out_radius=",
                    cmax.hit, cdmax.hit, cdmin.hit, cden.hit);
        print_num(cmax.out.radius);
        std::printf(" dmax_preserved=%d dmin_out_radius=", cdmax.preserved);
        print_num(cdmin.out.radius);
        std::printf("\n");
    }

    emit_p_c1("F04.p2.C1", two, o, arc_b, false);
    emit_p_c2("F04.p2.C2", two, o, arc_b, false);
    {
        const Call cpp = call_to_arc(o, pt(2.0, pz), arc_b, seed);
        const Call cnn = call_to_arc(pt(nz, nz), pt(2.0, nz), arc_b, seed);
        std::printf("CELL F04.p2.C3 pz_hit=%d nz_hit=%d pz_out_radius=", cpp.hit, cnn.hit);
        print_num(cpp.out.radius);
        std::printf("\n");
    }
    {
        const Call cn = call_to_arc(pt(0.0, 0.0), pt(-3.0, -4.0), arc_b, seed);
        std::printf("CELL F04.p2.C4 neg_hit=%d neg_out_radius=", cn.hit);
        print_num(cn.out.radius);
        std::printf(" neg_out_cx=");
        print_num(cn.out.center.x);
        std::printf(" neg_out_cy=");
        print_num(cn.out.center.y);
        std::printf("\n");
    }
    {
        const Call cmax = call_to_arc(pt(-MAX_COORDINATE, 0.0), pt(MAX_COORDINATE, 0.0), arc_b, seed);
        const Call cdmax = call_to_arc(o, pt(std::numeric_limits<double>::max(), 0.0), arc_b, seed);
        const Call cdmin = call_to_arc(o, pt(std::numeric_limits<double>::min(), 0.0), arc_b, seed);
        const Call cden =
            call_to_arc(o, pt(std::numeric_limits<double>::denorm_min(), 0.0), arc_b, seed);
        std::printf("CELL F04.p2.C5 maxcoord_hit=%d dmax_hit=%d dmin_hit=%d denorm_hit=%d "
                    "maxcoord_out_radius=",
                    cmax.hit, cdmax.hit, cdmin.hit, cden.hit);
        print_num(cmax.out.radius);
        std::printf(" dmax_preserved=%d\n", cdmax.preserved);
    }

    {
        const Call cn = call_to_arc(o, two, nan, seed);
        std::printf("CELL F04.bulge.C1 val_in=nan");
        print_hit_out("val", cn);
        std::printf("\n");
    }
    {
        const Call cp = call_to_arc(o, two, pinf, seed);
        const Call cn = call_to_arc(o, two, ninf, seed);
        std::printf("CELL F04.bulge.C2 pinf_in=+inf");
        print_hit_out("pinf", cp);
        std::printf(" ninf_in=-inf");
        print_hit_out("ninf", cn);
        std::printf("\n");
    }
    {
        const Call cpp = call_to_arc(o, two, pz, seed);
        const Call cnn = call_to_arc(o, two, nz, seed);
        std::printf("CELL F04.bulge.C3 pz_hit=%d nz_hit=%d pz_preserved=%d nz_preserved=%d\n",
                    cpp.hit, cnn.hit, cpp.preserved, cnn.preserved);
    }
    {
        const Call cn = call_to_arc(o, two, -1.0, seed);
        std::printf("CELL F04.bulge.C4 neg_hit=%d neg_out_radius=", cn.hit);
        print_num(cn.out.radius);
        std::printf(" neg_out_cy=");
        print_num(cn.out.center.y);
        std::printf(" neg_out_start=");
        print_num(cn.out.start_angle);
        std::printf(" neg_out_end=");
        print_num(cn.out.end_angle);
        std::printf("\n");
    }
    {
        const Call cdmin = call_to_arc(o, two, std::numeric_limits<double>::min(), seed);
        const Call cden = call_to_arc(o, two, std::numeric_limits<double>::denorm_min(), seed);
        const Call cdmax = call_to_arc(o, two, std::numeric_limits<double>::max(), seed);
        const Call cmax = call_to_arc(o, two, MAX_COORDINATE, seed);
        std::printf("CELL F04.bulge.C5 dmin_hit=%d denorm_hit=%d dmax_hit=%d maxcoord_hit=%d "
                    "dmax_preserved=%d maxcoord_out_radius=",
                    cdmin.hit, cden.hit, cdmax.hit, cmax.hit, cdmax.preserved);
        print_num(cmax.out.radius);
        std::printf("\n");
    }

    emit_center_c1(o, two, arc_b);
    emit_center_c2(o, two, arc_b);
    {
        Seed sp = seed;
        sp.center.x = pz;
        sp.center.y = nz;
        const Call cpp = call_to_arc(o, two, arc_b, sp);
        Seed sn = seed;
        sn.center.x = nz;
        sn.center.y = nz;
        const Call cnn = call_to_arc(o, two, arc_b, sn);
        std::printf("CELL F04.out_center.C3 pz_hit=%d nz_hit=%d pz_out_radius=", cpp.hit, cnn.hit);
        print_num(cpp.out.radius);
        std::printf(" pz_finite=%d\n", cpp.finite);
    }
    {
        Seed sn = seed;
        sn.center.x = -3.0;
        sn.center.y = -4.0;
        const Call cn = call_to_arc(o, two, arc_b, sn);
        std::printf("CELL F04.out_center.C4 neg_hit=%d neg_out_radius=", cn.hit);
        print_num(cn.out.radius);
        std::printf(" neg_out_cy=");
        print_num(cn.out.center.y);
        std::printf("\n");
    }
    {
        Seed smax = seed;
        smax.center.x = MAX_COORDINATE;
        const Call cmax = call_to_arc(o, two, arc_b, smax);
        Seed sdmax = seed;
        sdmax.center.x = std::numeric_limits<double>::max();
        const Call cdmax = call_to_arc(o, two, arc_b, sdmax);
        Seed sdmin = seed;
        sdmin.center.x = std::numeric_limits<double>::min();
        const Call cdmin = call_to_arc(o, two, arc_b, sdmin);
        std::printf("CELL F04.out_center.C5 maxcoord_hit=%d dmax_hit=%d dmin_hit=%d "
                    "maxcoord_out_radius=",
                    cmax.hit, cdmax.hit, cdmin.hit);
        print_num(cmax.out.radius);
        std::printf("\n");
    }

    emit_scalar_c1("F04.out_radius.C1", o, two, arc_b, ScalarOut::Radius);
    emit_scalar_c2("F04.out_radius.C2", o, two, arc_b, ScalarOut::Radius);
    {
        const Call cpp = call_to_arc(o, two, arc_b, with_scalar(seed, ScalarOut::Radius, pz));
        const Call cnn = call_to_arc(o, two, arc_b, with_scalar(seed, ScalarOut::Radius, nz));
        std::printf("CELL F04.out_radius.C3 pz_hit=%d nz_hit=%d pz_out_radius=", cpp.hit, cnn.hit);
        print_num(cpp.out.radius);
        std::printf("\n");
    }
    {
        const Call cn = call_to_arc(o, two, arc_b, with_scalar(seed, ScalarOut::Radius, -5.0));
        std::printf("CELL F04.out_radius.C4 neg_hit=%d neg_out_radius=", cn.hit);
        print_num(cn.out.radius);
        std::printf("\n");
    }
    {
        const Call cmax =
            call_to_arc(o, two, arc_b, with_scalar(seed, ScalarOut::Radius, MAX_COORDINATE));
        const Call cdmax = call_to_arc(
            o, two, arc_b, with_scalar(seed, ScalarOut::Radius, std::numeric_limits<double>::max()));
        const Call cdmin = call_to_arc(
            o, two, arc_b, with_scalar(seed, ScalarOut::Radius, std::numeric_limits<double>::min()));
        std::printf("CELL F04.out_radius.C5 maxcoord_hit=%d dmax_hit=%d dmin_hit=%d "
                    "maxcoord_out_radius=",
                    cmax.hit, cdmax.hit, cdmin.hit);
        print_num(cmax.out.radius);
        std::printf("\n");
    }

    emit_scalar_c1("F04.out_start_angle.C1", o, two, arc_b, ScalarOut::Start);
    emit_scalar_c2("F04.out_start_angle.C2", o, two, arc_b, ScalarOut::Start);
    {
        const Call cpp = call_to_arc(o, two, arc_b, with_scalar(seed, ScalarOut::Start, pz));
        const Call cnn = call_to_arc(o, two, arc_b, with_scalar(seed, ScalarOut::Start, nz));
        std::printf("CELL F04.out_start_angle.C3 pz_hit=%d nz_hit=%d pz_out_start=", cpp.hit,
                    cnn.hit);
        print_num(cpp.out.start_angle);
        std::printf("\n");
    }
    {
        const Call cn = call_to_arc(o, two, arc_b, with_scalar(seed, ScalarOut::Start, -0.5));
        std::printf("CELL F04.out_start_angle.C4 neg_hit=%d neg_out_start=", cn.hit);
        print_num(cn.out.start_angle);
        std::printf("\n");
    }
    {
        const Call cmax =
            call_to_arc(o, two, arc_b, with_scalar(seed, ScalarOut::Start, MAX_COORDINATE));
        const Call cdmax = call_to_arc(
            o, two, arc_b,
            with_scalar(seed, ScalarOut::Start, std::numeric_limits<double>::max()));
        const Call cdmin = call_to_arc(
            o, two, arc_b,
            with_scalar(seed, ScalarOut::Start, std::numeric_limits<double>::min()));
        std::printf("CELL F04.out_start_angle.C5 maxcoord_hit=%d dmax_hit=%d dmin_hit=%d "
                    "maxcoord_out_start=",
                    cmax.hit, cdmax.hit, cdmin.hit);
        print_num(cmax.out.start_angle);
        std::printf("\n");
    }

    emit_scalar_c1("F04.out_end_angle.C1", o, two, arc_b, ScalarOut::End);
    emit_scalar_c2("F04.out_end_angle.C2", o, two, arc_b, ScalarOut::End);
    {
        const Call cpp = call_to_arc(o, two, arc_b, with_scalar(seed, ScalarOut::End, pz));
        const Call cnn = call_to_arc(o, two, arc_b, with_scalar(seed, ScalarOut::End, nz));
        std::printf("CELL F04.out_end_angle.C3 pz_hit=%d nz_hit=%d pz_out_end=", cpp.hit, cnn.hit);
        print_num(cpp.out.end_angle);
        std::printf("\n");
    }
    {
        const Call cn = call_to_arc(o, two, arc_b, with_scalar(seed, ScalarOut::End, -0.5));
        std::printf("CELL F04.out_end_angle.C4 neg_hit=%d neg_out_end=", cn.hit);
        print_num(cn.out.end_angle);
        std::printf("\n");
    }
    {
        const Call cmax =
            call_to_arc(o, two, arc_b, with_scalar(seed, ScalarOut::End, MAX_COORDINATE));
        const Call cdmax = call_to_arc(
            o, two, arc_b, with_scalar(seed, ScalarOut::End, std::numeric_limits<double>::max()));
        const Call cdmin = call_to_arc(
            o, two, arc_b, with_scalar(seed, ScalarOut::End, std::numeric_limits<double>::min()));
        std::printf("CELL F04.out_end_angle.C5 maxcoord_hit=%d dmax_hit=%d dmin_hit=%d "
                    "maxcoord_out_end=",
                    cmax.hit, cdmax.hit, cdmin.hit);
        print_num(cmax.out.end_angle);
        std::printf("\n");
    }

    {
        const Call fwd = call_to_arc(o, two, 0.5, seed);
        const Call swp = call_to_arc(two, o, 0.5, seed);
        const Call rec = call_to_arc(two, o, -0.5, seed);
        const int same_circle =
            (fwd.hit == 1 && rec.hit == 1 && same_d(fwd.out.radius, rec.out.radius) &&
             same_pt(fwd.out.center, rec.out.center))
                ? 1
                : 0;
        std::printf("CELL F04.C8 fwd_hit=%d swap_same_hit=%d swap_neg_hit=%d same_circle=%d "
                    "fwd_out_cy=",
                    fwd.hit, swp.hit, rec.hit, same_circle);
        print_num(fwd.out.center.y);
        std::printf(" swap_same_out_cy=");
        print_num(swp.out.center.y);
        std::printf(" swap_neg_out_cy=");
        print_num(rec.out.center.y);
        std::printf(" fwd_out_radius=");
        print_num(fwd.out.radius);
        std::printf(" fwd_out_start=");
        print_num(fwd.out.start_angle);
        std::printf(" fwd_out_end=");
        print_num(fwd.out.end_angle);
        std::printf(" rec_out_start=");
        print_num(rec.out.start_angle);
        std::printf(" rec_out_end=");
        print_num(rec.out.end_angle);
        std::printf("\n");
    }
    {
        const Call pos = call_to_arc(o, two, 0.5, seed);
        const Call neg = call_to_arc(o, two, -0.5, seed);
        const Call refl = call_to_arc(pt(0.0, 0.0), pt(2.0, -0.0), -0.5, seed);
        std::printf("CELL F04.C9 pos_hit=%d neg_hit=%d pos_out_cy=", pos.hit, neg.hit);
        print_num(pos.out.center.y);
        std::printf(" neg_out_cy=");
        print_num(neg.out.center.y);
        std::printf(" pos_out_start=");
        print_num(pos.out.start_angle);
        std::printf(" neg_out_start=");
        print_num(neg.out.start_angle);
        std::printf(" pos_out_end=");
        print_num(pos.out.end_angle);
        std::printf(" neg_out_end=");
        print_num(neg.out.end_angle);
        std::printf(" refl_hit=%d\n", refl.hit);
    }
    {
        const Call coin = call_to_arc(pt(1.0, 1.0), pt(1.0, 1.0), arc_b, seed);
        const Call zb = call_to_arc(o, two, 0.0, seed);
        const Call at = call_to_arc(o, two, GEOMETRIC_EPS, seed);
        const Call above = call_to_arc(o, two, 2.0e-6, seed);
        const Call huge = call_to_arc(o, two, 1.0e300, seed);
        std::printf("CELL F04.C10 coincident_hit=%d zero_bulge_hit=%d at_eps_hit=%d above_eps_hit=%d "
                    "huge_hit=%d coincident_preserved=%d zero_preserved=%d at_eps_preserved=%d "
                    "above_out_radius=",
                    coin.hit, zb.hit, at.hit, above.hit, huge.hit, coin.preserved, zb.preserved,
                    at.preserved);
        print_num(above.out.radius);
        std::printf(" huge_preserved=%d\n", huge.preserved);
    }
    {
        const Call env = call_to_arc(pt(-MAX_COORDINATE, 0.0), pt(MAX_COORDINATE, 0.0), arc_b, seed);
        const Call lng = call_to_arc(pt(-1.0e7, 0.0), pt(1.0e7, 0.0), 5.0e-13, seed);
        const Call tiny = call_to_arc(o, two, 1.0e-12, seed);
        const Call mix = call_to_arc(o, pt(MAX_COORDINATE, 1.0e-8), arc_b, seed);
        std::printf("CELL F04.C11 env_hit=%d long_hit=%d tiny_hit=%d mix_hit=%d env_out_radius=",
                    env.hit, lng.hit, tiny.hit, mix.hit);
        print_num(env.out.radius);
        std::printf(" long_out_radius=");
        print_num(lng.out.radius);
        std::printf(" mix_out_radius=");
        print_num(mix.out.radius);
        std::printf(" tiny_preserved=%d\n", tiny.preserved);
    }
    {
        const Call zb = call_to_arc(o, two, 0.0, seed);
        const Call nanb = call_to_arc(o, two, nan, seed);
        const Call infb = call_to_arc(o, two, pinf, seed);
        const Call coin = call_to_arc(o, o, arc_b, seed);
        const Call huge = call_to_arc(o, two, 1.0e300, seed);
        const Call nanp = call_to_arc(pt(nan, 0.0), two, arc_b, seed);
        const Call ok = call_to_arc(o, two, arc_b, seed);
        std::printf("CELL F04.C12 zero_hit=%d zero_preserved=%d nan_hit=%d nan_preserved=%d "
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
    {
        const Call base = call_to_arc(o, two, 0.5, seed);
        Point2D a1 = o;
        Point2D a2 = two;
        Seed alias_p1 = seed;
        const bool ok1 =
            Geometry::bulge_to_arc(a1, a2, vol(0.5), a1, alias_p1.radius, alias_p1.start_angle,
                                   alias_p1.end_angle);
        alias_p1.center = a1;
        g_sink += ok1 ? 1.0 : 0.0;
        Point2D b1 = o;
        Point2D b2 = two;
        Seed alias_p2 = seed;
        const bool ok2 =
            Geometry::bulge_to_arc(b1, b2, vol(0.5), b2, alias_p2.radius, alias_p2.start_angle,
                                   alias_p2.end_angle);
        alias_p2.center = b2;
        g_sink += ok2 ? 1.0 : 0.0;
        const int same_p1 =
            (base.hit == 1 && ok1 && same_pt(base.out.center, alias_p1.center) &&
             same_d(base.out.radius, alias_p1.radius) &&
             same_d(base.out.start_angle, alias_p1.start_angle) &&
             same_d(base.out.end_angle, alias_p1.end_angle))
                ? 1
                : 0;
        const int same_p2 =
            (base.hit == 1 && ok2 && same_pt(base.out.center, alias_p2.center) &&
             same_d(base.out.radius, alias_p2.radius) &&
             same_d(base.out.start_angle, alias_p2.start_angle) &&
             same_d(base.out.end_angle, alias_p2.end_angle))
                ? 1
                : 0;
        std::printf("CELL F04.C13 base_hit=%d alias_p1_hit=%d alias_p2_hit=%d same_p1=%d same_p2=%d "
                    "base_out_cx=",
                    base.hit, ok1 ? 1 : 0, ok2 ? 1 : 0, same_p1, same_p2);
        print_num(base.out.center.x);
        std::printf(" alias_p1_cx=");
        print_num(alias_p1.center.x);
        std::printf(" alias_p2_cx=");
        print_num(alias_p2.center.x);
        std::printf(" base_out_radius=");
        print_num(base.out.radius);
        std::printf("\n");
    }

    return g_sink == 0.0 ? 1 : 0;
}
