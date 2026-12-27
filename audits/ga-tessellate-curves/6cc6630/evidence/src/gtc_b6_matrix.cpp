// Probe-matrix batch 6: intersect_line_arc (F09).
#include "nscad/geometry.hpp"
#include "nscad/policy.hpp"

#include <cmath>
#include <cstdio>
#include <limits>

using nscad::kernel::Geometry;
using nscad::kernel::PI;
using nscad::kernel::Point2D;
using nscad::kernel::TWO_PI;
using nscad::kernel::policy::ANGLE_EPS;
using nscad::kernel::policy::GEOMETRIC_EPS;
using nscad::kernel::policy::MAX_COORDINATE;
using nscad::kernel::policy::MIN_LEN_SQ;

namespace {

double vol(double x) {
    volatile double v = x;
    return v;
}

Point2D pt(double x, double y) { return Point2D{vol(x), vol(y)}; }

double qnan() { return vol(std::numeric_limits<double>::quiet_NaN()); }
double pinf() { return vol(std::numeric_limits<double>::infinity()); }
double ninf() { return vol(-std::numeric_limits<double>::infinity()); }
double dmax() { return vol(std::numeric_limits<double>::max()); }
double denorm() { return vol(std::numeric_limits<double>::denorm_min()); }
double nz() { return vol(-0.0); }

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

int finite_pt(const Point2D& p) {
    return (std::isfinite(p.x) && std::isfinite(p.y)) ? 1 : 0;
}

int same_pt(const Point2D& a, const Point2D& b) {
    return a.exact_equal(b) ? 1 : 0;
}

struct Hit {
    bool ok;
    int count;
    Point2D i1;
    Point2D i2;
};

Hit call(const Point2D& p1, const Point2D& p2, const Point2D& center, double radius,
         double start_angle, double end_angle) {
    Hit h;
    h.i1 = pt(7.0, 7.0);
    h.i2 = pt(8.0, 8.0);
    h.count = 99;
    h.ok = Geometry::intersect_line_arc(p1, p2, center, vol(radius), vol(start_angle),
                                        vol(end_angle), h.i1, h.i2, h.count);
    return h;
}

Hit call_seeded(const Point2D& p1, const Point2D& p2, const Point2D& center, double radius,
                double start_angle, double end_angle, Point2D i1, Point2D i2, int count) {
    Hit h;
    h.i1 = i1;
    h.i2 = i2;
    h.count = count;
    h.ok = Geometry::intersect_line_arc(p1, p2, center, vol(radius), vol(start_angle),
                                        vol(end_angle), h.i1, h.i2, h.count);
    return h;
}

void print_hit_result(const char* prefix, const Hit& h) {
    const int hit = (h.ok && h.count > 0 && finite_pt(h.i1) == 1 &&
                     (h.count < 2 || finite_pt(h.i2) == 1))
                        ? 1
                        : 0;
    const int empty = h.ok ? 0 : 1;
    std::printf(" %s_hit=%d %s_empty=%d %s_out_ok=%d %s_out_count=%d %s_out_i1_x=",
                prefix, hit, prefix, empty, prefix, h.ok ? 1 : 0, prefix, h.count, prefix);
    print_num(h.i1.x);
    std::printf(" %s_out_i1_y=", prefix);
    print_num(h.i1.y);
    std::printf(" %s_out_i2_x=", prefix);
    print_num(h.i2.x);
    std::printf(" %s_out_i2_y=", prefix);
    print_num(h.i2.y);
}

void print_vec2(const char* key, double a, double b) {
    std::printf(" %s=[", key);
    print_num(a);
    std::printf(",");
    print_num(b);
    std::printf("]");
}

Point2D base_p1() { return pt(-2.0, 0.0); }
Point2D base_p2() { return pt(2.0, 0.0); }
Point2D base_c() { return pt(0.0, 0.0); }
double base_r() { return vol(1.0); }
double base_s() { return vol(0.0); }
double base_e() { return vol(PI); }

void cell_pt_c1(const char* cid, int which) {
    const double nan = qnan();
    Point2D p1 = base_p1();
    Point2D p2 = base_p2();
    Point2D c = base_c();
    Point2D a = p1;
    if (which == 1) {
        a = p2;
    } else if (which == 2) {
        a = c;
    } else if (which == 3) {
        a = pt(7.0, 7.0);
    } else if (which == 4) {
        a = pt(8.0, 8.0);
    }
    std::printf("CELL %s", cid);

    Point2D nx = a;
    nx.x = nan;
    Hit hx;
    if (which == 0) {
        hx = call(nx, p2, c, base_r(), base_s(), base_e());
    } else if (which == 1) {
        hx = call(p1, nx, c, base_r(), base_s(), base_e());
    } else if (which == 2) {
        hx = call(p1, p2, nx, base_r(), base_s(), base_e());
    } else if (which == 3) {
        hx = call_seeded(p1, p2, c, base_r(), base_s(), base_e(), nx, pt(8.0, 8.0), 99);
    } else {
        hx = call_seeded(p1, p2, c, base_r(), base_s(), base_e(), pt(7.0, 7.0), nx, 99);
    }
    print_vec2("nan_x_in", nx.x, nx.y);
    print_hit_result("nan_x", hx);

    Point2D ny = a;
    ny.y = nan;
    Hit hy;
    if (which == 0) {
        hy = call(ny, p2, c, base_r(), base_s(), base_e());
    } else if (which == 1) {
        hy = call(p1, ny, c, base_r(), base_s(), base_e());
    } else if (which == 2) {
        hy = call(p1, p2, ny, base_r(), base_s(), base_e());
    } else if (which == 3) {
        hy = call_seeded(p1, p2, c, base_r(), base_s(), base_e(), ny, pt(8.0, 8.0), 99);
    } else {
        hy = call_seeded(p1, p2, c, base_r(), base_s(), base_e(), pt(7.0, 7.0), ny, 99);
    }
    print_vec2("nan_y_in", ny.x, ny.y);
    print_hit_result("nan_y", hy);
    std::printf("\n");
}

void cell_pt_c2(const char* cid, int which) {
    Point2D p1 = base_p1();
    Point2D p2 = base_p2();
    Point2D c = base_c();
    Point2D a = p1;
    if (which == 1) {
        a = p2;
    } else if (which == 2) {
        a = c;
    } else if (which == 3) {
        a = pt(7.0, 7.0);
    } else if (which == 4) {
        a = pt(8.0, 8.0);
    }
    std::printf("CELL %s", cid);

    const double infs[2] = {pinf(), ninf()};
    const char* tags[2] = {"pinf", "ninf"};
    for (int t = 0; t < 2; ++t) {
        Point2D vx = a;
        vx.x = infs[t];
        Hit hx;
        if (which == 0) {
            hx = call(vx, p2, c, base_r(), base_s(), base_e());
        } else if (which == 1) {
            hx = call(p1, vx, c, base_r(), base_s(), base_e());
        } else if (which == 2) {
            hx = call(p1, p2, vx, base_r(), base_s(), base_e());
        } else if (which == 3) {
            hx = call_seeded(p1, p2, c, base_r(), base_s(), base_e(), vx, pt(8.0, 8.0), 99);
        } else {
            hx = call_seeded(p1, p2, c, base_r(), base_s(), base_e(), pt(7.0, 7.0), vx, 99);
        }
        char key_in[32];
        char key_res[32];
        std::snprintf(key_in, sizeof(key_in), "%s_x_in", tags[t]);
        std::snprintf(key_res, sizeof(key_res), "%s_x", tags[t]);
        print_vec2(key_in, vx.x, vx.y);
        print_hit_result(key_res, hx);

        Point2D vy = a;
        vy.y = infs[t];
        Hit hy;
        if (which == 0) {
            hy = call(vy, p2, c, base_r(), base_s(), base_e());
        } else if (which == 1) {
            hy = call(p1, vy, c, base_r(), base_s(), base_e());
        } else if (which == 2) {
            hy = call(p1, p2, vy, base_r(), base_s(), base_e());
        } else if (which == 3) {
            hy = call_seeded(p1, p2, c, base_r(), base_s(), base_e(), vy, pt(8.0, 8.0), 99);
        } else {
            hy = call_seeded(p1, p2, c, base_r(), base_s(), base_e(), pt(7.0, 7.0), vy, 99);
        }
        std::snprintf(key_in, sizeof(key_in), "%s_y_in", tags[t]);
        std::snprintf(key_res, sizeof(key_res), "%s_y", tags[t]);
        print_vec2(key_in, vy.x, vy.y);
        print_hit_result(key_res, hy);
    }
    std::printf("\n");
}

void cell_scalar_c1(const char* cid, int which) {
    Point2D p1 = base_p1();
    Point2D p2 = base_p2();
    Point2D c = base_c();
    double r = base_r();
    double s = base_s();
    double e = base_e();
    if (which == 0) {
        r = qnan();
    } else if (which == 1) {
        s = qnan();
    } else {
        e = qnan();
    }
    Hit h = call(p1, p2, c, r, s, e);
    std::printf("CELL %s val_in=nan", cid);
    print_hit_result("val", h);
    std::printf("\n");
}

void cell_scalar_c2(const char* cid, int which) {
    Point2D p1 = base_p1();
    Point2D p2 = base_p2();
    Point2D c = base_c();
    double rp = base_r();
    double sp = base_s();
    double ep = base_e();
    double rn = base_r();
    double sn = base_s();
    double en = base_e();
    if (which == 0) {
        rp = pinf();
        rn = ninf();
    } else if (which == 1) {
        sp = pinf();
        sn = ninf();
    } else {
        ep = pinf();
        en = ninf();
    }
    Hit hp = call(p1, p2, c, rp, sp, ep);
    Hit hn = call(p1, p2, c, rn, sn, en);
    std::printf("CELL %s pinf_in=+inf", cid);
    print_hit_result("pinf", hp);
    std::printf(" ninf_in=-inf");
    print_hit_result("ninf", hn);
    std::printf("\n");
}

}  // namespace

int main() {
    const Point2D p1 = base_p1();
    const Point2D p2 = base_p2();
    const Point2D c = base_c();
    const double r = base_r();
    const double s = base_s();
    const double e = base_e();

    cell_pt_c1("F09.p1.C1", 0);
    cell_pt_c2("F09.p1.C2", 0);
    {
        Hit pz = call(pt(nz(), 0.0), p2, c, r, s, e);
        Hit nzy = call(pt(-2.0, nz()), p2, c, r, s, e);
        std::printf("CELL F09.p1.C3 pz_in_x=");
        print_num(nz());
        std::printf(" pz_in_y=0");
        print_hit_result("pz", pz);
        std::printf(" nz_in_x=-2 nz_in_y=");
        print_num(nz());
        print_hit_result("nz", nzy);
        std::printf("\n");
    }
    {
        Hit h = call(pt(-3.0, -4.0), pt(3.0, -4.0), pt(0.0, -4.0), 1.0, s, e);
        std::printf("CELL F09.p1.C4 neg_in_x=-3 neg_in_y=-4");
        print_hit_result("neg", h);
        std::printf("\n");
    }
    {
        Hit hm = call(pt(-MAX_COORDINATE, 0.0), pt(MAX_COORDINATE, 0.0), c, MAX_COORDINATE, s, e);
        Hit hd = call(pt(-1.0, 0.0), pt(1.0, 0.0), c, dmax(), s, e);
        Hit hn = call(pt(denorm(), 0.0), pt(2.0, 0.0), pt(1.0, 0.0), 1.0, s, e);
        std::printf("CELL F09.p1.C5 maxcoord_in_x=");
        print_num(-MAX_COORDINATE);
        print_hit_result("maxcoord", hm);
        std::printf(" dmax_radius=");
        print_num(dmax());
        print_hit_result("dmax", hd);
        std::printf(" denorm_in_x=");
        print_num(denorm());
        print_hit_result("denorm", hn);
        std::printf("\n");
    }

    cell_pt_c1("F09.p2.C1", 1);
    cell_pt_c2("F09.p2.C2", 1);
    {
        Hit pz = call(p1, pt(nz(), 0.0), c, r, s, e);
        Hit nzy = call(p1, pt(2.0, nz()), c, r, s, e);
        std::printf("CELL F09.p2.C3 pz_in_x=");
        print_num(nz());
        std::printf(" pz_in_y=0");
        print_hit_result("pz", pz);
        std::printf(" nz_in_x=2 nz_in_y=");
        print_num(nz());
        print_hit_result("nz", nzy);
        std::printf("\n");
    }
    {
        Hit h = call(pt(-3.0, -4.0), pt(3.0, -4.0), pt(0.0, -4.0), 1.0, s, e);
        std::printf("CELL F09.p2.C4 neg_in_x=3 neg_in_y=-4");
        print_hit_result("neg", h);
        std::printf("\n");
    }
    {
        Hit hm = call(pt(-MAX_COORDINATE, 0.0), pt(MAX_COORDINATE, 0.0), c, MAX_COORDINATE, s, e);
        Hit hd = call(p1, pt(dmax(), 0.0), c, r, s, e);
        Hit hn = call(p1, pt(2.0, denorm()), c, r, s, e);
        std::printf("CELL F09.p2.C5 maxcoord_in_x=");
        print_num(MAX_COORDINATE);
        print_hit_result("maxcoord", hm);
        std::printf(" dmax_in_x=");
        print_num(dmax());
        print_hit_result("dmax", hd);
        std::printf(" denorm_in_y=");
        print_num(denorm());
        print_hit_result("denorm", hn);
        std::printf("\n");
    }

    cell_pt_c1("F09.center.C1", 2);
    cell_pt_c2("F09.center.C2", 2);
    {
        Hit pz = call(p1, p2, pt(nz(), 0.0), r, s, e);
        Hit nzy = call(p1, p2, pt(0.0, nz()), r, s, e);
        std::printf("CELL F09.center.C3 pz_in_x=");
        print_num(nz());
        std::printf(" pz_in_y=0");
        print_hit_result("pz", pz);
        std::printf(" nz_in_x=0 nz_in_y=");
        print_num(nz());
        print_hit_result("nz", nzy);
        std::printf("\n");
    }
    {
        Hit h = call(pt(-3.0, -4.0), pt(3.0, -4.0), pt(0.0, -4.0), 1.0, s, e);
        std::printf("CELL F09.center.C4 neg_in_x=0 neg_in_y=-4");
        print_hit_result("neg", h);
        std::printf("\n");
    }
    {
        Hit hm = call(pt(-MAX_COORDINATE, 0.0), pt(MAX_COORDINATE, 0.0),
                      pt(MAX_COORDINATE, 0.0), 1.0, s, e);
        Hit hd = call(p1, p2, pt(dmax(), 0.0), r, s, e);
        Hit hn = call(p1, p2, pt(denorm(), 0.0), r, s, e);
        std::printf("CELL F09.center.C5 maxcoord_in_x=");
        print_num(MAX_COORDINATE);
        print_hit_result("maxcoord", hm);
        std::printf(" dmax_in_x=");
        print_num(dmax());
        print_hit_result("dmax", hd);
        std::printf(" denorm_in_x=");
        print_num(denorm());
        print_hit_result("denorm", hn);
        std::printf("\n");
    }

    cell_scalar_c1("F09.radius.C1", 0);
    cell_scalar_c2("F09.radius.C2", 0);
    {
        Hit pz = call(p1, p2, c, 0.0, s, e);
        Hit nzz = call(p1, p2, c, nz(), s, e);
        std::printf("CELL F09.radius.C3 pz_in=0");
        print_hit_result("pz", pz);
        std::printf(" nz_in=");
        print_num(nz());
        print_hit_result("nz", nzz);
        std::printf("\n");
    }
    {
        Hit h = call(p1, p2, c, -1.0, s, e);
        std::printf("CELL F09.radius.C4 neg_in=-1");
        print_hit_result("neg", h);
        std::printf("\n");
    }
    {
        Hit hm = call(pt(-MAX_COORDINATE, 0.0), pt(MAX_COORDINATE, 0.0), c, MAX_COORDINATE, s, e);
        Hit hd = call(p1, p2, c, dmax(), s, e);
        Hit hn = call(p1, p2, c, denorm(), s, e);
        std::printf("CELL F09.radius.C5 maxcoord_in=");
        print_num(MAX_COORDINATE);
        print_hit_result("maxcoord", hm);
        std::printf(" dmax_in=");
        print_num(dmax());
        print_hit_result("dmax", hd);
        std::printf(" denorm_in=");
        print_num(denorm());
        print_hit_result("denorm", hn);
        std::printf("\n");
    }

    cell_scalar_c1("F09.start_angle.C1", 1);
    cell_scalar_c2("F09.start_angle.C2", 1);
    {
        Hit pz = call(p1, p2, c, r, 0.0, e);
        Hit nzz = call(p1, p2, c, r, nz(), e);
        std::printf("CELL F09.start_angle.C3 pz_in=0");
        print_hit_result("pz", pz);
        std::printf(" nz_in=");
        print_num(nz());
        print_hit_result("nz", nzz);
        std::printf("\n");
    }
    {
        Hit h = call(p1, p2, c, r, -0.5 * PI, e);
        std::printf("CELL F09.start_angle.C4 neg_in=");
        print_num(-0.5 * PI);
        print_hit_result("neg", h);
        std::printf("\n");
    }
    {
        Hit hm = call(p1, p2, c, r, MAX_COORDINATE, e);
        Hit hd = call(p1, p2, c, r, dmax(), e);
        Hit hn = call(p1, p2, c, r, denorm(), e);
        std::printf("CELL F09.start_angle.C5 maxcoord_in=");
        print_num(MAX_COORDINATE);
        print_hit_result("maxcoord", hm);
        std::printf(" dmax_in=");
        print_num(dmax());
        print_hit_result("dmax", hd);
        std::printf(" denorm_in=");
        print_num(denorm());
        print_hit_result("denorm", hn);
        std::printf("\n");
    }

    cell_scalar_c1("F09.end_angle.C1", 2);
    cell_scalar_c2("F09.end_angle.C2", 2);
    {
        Hit pz = call(p1, p2, c, r, s, 0.0);
        Hit nzz = call(p1, p2, c, r, s, nz());
        std::printf("CELL F09.end_angle.C3 pz_in=0");
        print_hit_result("pz", pz);
        std::printf(" nz_in=");
        print_num(nz());
        print_hit_result("nz", nzz);
        std::printf("\n");
    }
    {
        Hit h = call(p1, p2, c, r, s, -0.5 * PI);
        std::printf("CELL F09.end_angle.C4 neg_in=");
        print_num(-0.5 * PI);
        print_hit_result("neg", h);
        std::printf("\n");
    }
    {
        Hit hm = call(p1, p2, c, r, s, MAX_COORDINATE);
        Hit hd = call(p1, p2, c, r, s, dmax());
        Hit hn = call(p1, p2, c, r, s, denorm());
        std::printf("CELL F09.end_angle.C5 maxcoord_in=");
        print_num(MAX_COORDINATE);
        print_hit_result("maxcoord", hm);
        std::printf(" dmax_in=");
        print_num(dmax());
        print_hit_result("dmax", hd);
        std::printf(" denorm_in=");
        print_num(denorm());
        print_hit_result("denorm", hn);
        std::printf("\n");
    }

    cell_pt_c1("F09.out_i1.C1", 3);
    cell_pt_c2("F09.out_i1.C2", 3);
    {
        Hit pz = call_seeded(p1, p2, c, r, s, e, pt(nz(), 7.0), pt(8.0, 8.0), 99);
        Hit nzy = call_seeded(p1, p2, c, r, s, e, pt(7.0, nz()), pt(8.0, 8.0), 99);
        std::printf("CELL F09.out_i1.C3 pz_in_x=");
        print_num(nz());
        std::printf(" pz_in_y=7");
        print_hit_result("pz", pz);
        std::printf(" nz_in_x=7 nz_in_y=");
        print_num(nz());
        print_hit_result("nz", nzy);
        std::printf("\n");
    }
    {
        Hit h = call_seeded(p1, p2, c, r, s, e, pt(-7.0, -7.0), pt(8.0, 8.0), 99);
        std::printf("CELL F09.out_i1.C4 neg_in_x=-7 neg_in_y=-7");
        print_hit_result("neg", h);
        std::printf("\n");
    }
    {
        Hit hm = call_seeded(p1, p2, c, r, s, e, pt(MAX_COORDINATE, -MAX_COORDINATE), pt(8.0, 8.0), 99);
        Hit hd = call_seeded(p1, p2, c, r, s, e, pt(dmax(), dmax()), pt(8.0, 8.0), 99);
        Hit hn = call_seeded(p1, p2, c, r, s, e, pt(denorm(), denorm()), pt(8.0, 8.0), 99);
        std::printf("CELL F09.out_i1.C5 maxcoord_in_x=");
        print_num(MAX_COORDINATE);
        print_hit_result("maxcoord", hm);
        std::printf(" dmax_in_x=");
        print_num(dmax());
        print_hit_result("dmax", hd);
        std::printf(" denorm_in_x=");
        print_num(denorm());
        print_hit_result("denorm", hn);
        std::printf("\n");
    }

    cell_pt_c1("F09.out_i2.C1", 4);
    cell_pt_c2("F09.out_i2.C2", 4);
    {
        Hit pz = call_seeded(p1, p2, c, r, s, e, pt(7.0, 7.0), pt(nz(), 8.0), 99);
        Hit nzy = call_seeded(p1, p2, c, r, s, e, pt(7.0, 7.0), pt(8.0, nz()), 99);
        std::printf("CELL F09.out_i2.C3 pz_in_x=");
        print_num(nz());
        std::printf(" pz_in_y=8");
        print_hit_result("pz", pz);
        std::printf(" nz_in_x=8 nz_in_y=");
        print_num(nz());
        print_hit_result("nz", nzy);
        std::printf("\n");
    }
    {
        Hit h = call_seeded(p1, p2, c, r, s, e, pt(7.0, 7.0), pt(-8.0, -8.0), 99);
        std::printf("CELL F09.out_i2.C4 neg_in_x=-8 neg_in_y=-8");
        print_hit_result("neg", h);
        std::printf("\n");
    }
    {
        Hit hm = call_seeded(p1, p2, c, r, s, e, pt(7.0, 7.0), pt(MAX_COORDINATE, -MAX_COORDINATE), 99);
        Hit hd = call_seeded(p1, p2, c, r, s, e, pt(7.0, 7.0), pt(dmax(), dmax()), 99);
        Hit hn = call_seeded(p1, p2, c, r, s, e, pt(7.0, 7.0), pt(denorm(), denorm()), 99);
        std::printf("CELL F09.out_i2.C5 maxcoord_in_x=");
        print_num(MAX_COORDINATE);
        print_hit_result("maxcoord", hm);
        std::printf(" dmax_in_x=");
        print_num(dmax());
        print_hit_result("dmax", hd);
        std::printf(" denorm_in_x=");
        print_num(denorm());
        print_hit_result("denorm", hn);
        std::printf("\n");
    }

    {
        Hit h = call_seeded(p1, p2, c, r, s, e, pt(7.0, 7.0), pt(8.0, 8.0), -3);
        std::printf("CELL F09.out_count.C4 neg_in=-3");
        print_hit_result("neg", h);
        std::printf("\n");
    }

    {
        Hit fwd = call(p1, p2, c, r, s, e);
        Hit swp = call(p2, p1, c, r, s, e);
        const int same_set =
            ((same_pt(fwd.i1, swp.i1) && same_pt(fwd.i2, swp.i2)) ||
             (same_pt(fwd.i1, swp.i2) && same_pt(fwd.i2, swp.i1)))
                ? 1
                : 0;
        std::printf("CELL F09.C8");
        print_hit_result("fwd", fwd);
        print_hit_result("swp", swp);
        std::printf(" same_set=%d reversed=%d\n", same_set,
                    (same_pt(fwd.i1, swp.i2) && same_pt(fwd.i2, swp.i1)) ? 1 : 0);
    }
    {
        Hit pos = call(p1, p2, c, r, s, e);
        Hit negy = call(pt(-2.0, nz()), pt(2.0, nz()), c, r, s, e);
        Hit left = call(pt(2.0, 0.0), pt(-2.0, 0.0), c, r, s, e);
        Hit upper = call(pt(0.0, -2.0), pt(0.0, 2.0), c, r, 0.0, PI);
        Hit lower = call(pt(0.0, -2.0), pt(0.0, 2.0), c, r, PI, 0.0);
        std::printf("CELL F09.C9");
        print_hit_result("pos", pos);
        print_hit_result("negy", negy);
        print_hit_result("left", left);
        print_hit_result("upper", upper);
        print_hit_result("lower", lower);
        std::printf("\n");
    }
    {
        const double below = vol(0.5 * GEOMETRIC_EPS);
        const double above = vol(1.5 * GEOMETRIC_EPS);
        Hit hb = call(pt(-5.0, 1.0 + below), pt(5.0, 1.0 + below), c, r, s, e);
        Hit ha = call(pt(-5.0, 1.0 + above), pt(5.0, 1.0 + above), c, r, s, e);
        const double chord_below = vol(0.5e-6);
        const double chord_above = vol(1.5e-6);
        Hit mb = call(pt(0.0, 0.0), pt(chord_below, 0.0), c, r, s, e);
        Hit ma = call(pt(0.0, 0.0), pt(chord_above, 0.0), c, r, s, e);
        Hit deg = call(p1, p1, c, r, s, e);
        Hit miss = call(pt(-5.0, 3.0), pt(5.0, 3.0), c, r, s, e);
        Hit off = call(p1, p2, c, r, 0.5 * PI, 1.5 * PI);
        Hit full = call(p1, p2, c, r, 0.0, 0.0);
        const double ang_below = vol(0.5 * ANGLE_EPS);
        const double ang_above = vol(1.5 * ANGLE_EPS);
        Hit ab = call(p1, p2, c, r, ang_below, PI);
        Hit aa = call(p1, p2, c, r, PI + ang_above, TWO_PI);
        std::printf("CELL F09.C10 eps_val=");
        print_num(GEOMETRIC_EPS);
        std::printf(" below_eps_in=");
        print_num(below);
        print_hit_result("below_eps", hb);
        std::printf(" above_eps_in=");
        print_num(above);
        print_hit_result("above_eps", ha);
        std::printf(" min_len_sq=");
        print_num(MIN_LEN_SQ);
        std::printf(" chord_below_in=");
        print_num(chord_below);
        print_hit_result("chord_below", mb);
        std::printf(" chord_above_in=");
        print_num(chord_above);
        print_hit_result("chord_above", ma);
        print_hit_result("deg", deg);
        print_hit_result("miss", miss);
        print_hit_result("off_arc", off);
        print_hit_result("full", full);
        std::printf(" angle_eps=");
        print_num(ANGLE_EPS);
        std::printf(" ang_below_in=");
        print_num(ang_below);
        print_hit_result("ang_below", ab);
        std::printf(" ang_above_in=");
        print_num(ang_above);
        print_hit_result("ang_above", aa);
        std::printf("\n");
    }
    {
        Hit r1 = call(pt(-5.0, 0.0), pt(5.0, 0.0), pt(0.0, 2.0), 1.0, s, e);
        Hit r2 = call(pt(-5.0, 0.0), pt(5.0, 0.0), pt(0.0, 2.0), 2.0, 0.0, 0.0);
        Hit r3 = call(pt(-5.0, 0.0), pt(5.0, 0.0), pt(0.0, 2.0), 3.0, 0.0, 0.0);
        Hit env = call(pt(-MAX_COORDINATE, 0.0), pt(MAX_COORDINATE, 0.0),
                       pt(0.0, MAX_COORDINATE), 1.0, s, e);
        Hit one = call(p1, p2, c, r, 0.25 * PI, 0.75 * PI);
        std::printf("CELL F09.C11");
        print_hit_result("r_lt_h", r1);
        print_hit_result("r_eq_h", r2);
        print_hit_result("r_gt_h", r3);
        print_hit_result("env_miss", env);
        print_hit_result("one_hit", one);
        std::printf("\n");
    }
    {
        Point2D s1 = pt(7.0, 7.0);
        Point2D s2 = pt(8.0, 8.0);
        int sc = 99;
        const bool nan_ok =
            Geometry::intersect_line_arc(p1, p2, pt(qnan(), 0.0), r, s, e, s1, s2, sc);
        const int nan_i1 = same_pt(s1, pt(7.0, 7.0));
        const int nan_i2 = same_pt(s2, pt(8.0, 8.0));
        const int nan_c = (sc == 0) ? 1 : 0;

        Point2D m1 = pt(7.0, 7.0);
        Point2D m2 = pt(8.0, 8.0);
        int mc = 99;
        const bool miss_ok =
            Geometry::intersect_line_arc(pt(-5.0, 3.0), pt(5.0, 3.0), c, r, s, e, m1, m2, mc);
        const int miss_i1 = same_pt(m1, pt(7.0, 7.0));
        const int miss_i2 = same_pt(m2, pt(8.0, 8.0));

        Point2D a1 = pt(7.0, 7.0);
        Point2D a2 = pt(8.0, 8.0);
        int ac = 99;
        const bool off_ok =
            Geometry::intersect_line_arc(p1, p2, c, r, 0.5 * PI, 1.5 * PI, a1, a2, ac);
        const int off_i1 = same_pt(a1, pt(7.0, 7.0));
        const int off_i2 = same_pt(a2, pt(8.0, 8.0));

        Point2D n1 = pt(7.0, 7.0);
        Point2D n2 = pt(8.0, 8.0);
        int nc = 99;
        const bool nang_ok =
            Geometry::intersect_line_arc(p1, p2, c, r, qnan(), e, n1, n2, nc);
        const int nang_i1 = same_pt(n1, pt(7.0, 7.0));
        const int nang_i2 = same_pt(n2, pt(8.0, 8.0));

        Point2D o1 = pt(7.0, 7.0);
        Point2D o2 = pt(8.0, 8.0);
        int oc = 99;
        const bool ov_ok = Geometry::intersect_line_arc(pt(-dmax(), 0.0), pt(dmax(), 0.0), c,
                                                        1.0, s, e, o1, o2, oc);
        const int ov_i1 = same_pt(o1, pt(7.0, 7.0));
        const int ov_i2 = same_pt(o2, pt(8.0, 8.0));

        Point2D nr1 = pt(7.0, 7.0);
        Point2D nr2 = pt(8.0, 8.0);
        int nrc = 99;
        const bool nr_ok =
            Geometry::intersect_line_arc(p1, p2, c, -1.0, s, e, nr1, nr2, nrc);
        const int nr_i1 = same_pt(nr1, pt(7.0, 7.0));
        const int nr_i2 = same_pt(nr2, pt(8.0, 8.0));

        std::printf("CELL F09.C12 nan_ok=%d nan_count=%d nan_i1_preserved=%d nan_i2_preserved=%d "
                    "nan_count_zero=%d miss_ok=%d miss_i1_preserved=%d miss_i2_preserved=%d "
                    "off_ok=%d off_count=%d off_i1_preserved=%d off_i2_preserved=%d "
                    "nang_ok=%d nang_count=%d nang_i1_preserved=%d nang_i2_preserved=%d "
                    "ov_ok=%d ov_count=%d ov_i1_preserved=%d ov_i2_preserved=%d ov_i1_x=",
                    nan_ok ? 1 : 0, sc, nan_i1, nan_i2, nan_c, miss_ok ? 1 : 0, miss_i1, miss_i2,
                    off_ok ? 1 : 0, ac, off_i1, off_i2, nang_ok ? 1 : 0, nc, nang_i1, nang_i2,
                    ov_ok ? 1 : 0, oc, ov_i1, ov_i2);
        print_num(o1.x);
        std::printf(" ov_i1_y=");
        print_num(o1.y);
        std::printf(" ov_i2_x=");
        print_num(o2.x);
        std::printf(" ov_i2_y=");
        print_num(o2.y);
        std::printf(" nr_ok=%d nr_i1_preserved=%d nr_i2_preserved=%d hit=0 empty=1\n",
                    nr_ok ? 1 : 0, nr_i1, nr_i2);
    }
    {
        Point2D a1 = p1;
        Point2D a2 = p2;
        Point2D o2 = pt(8.0, 8.0);
        int ac = 99;
        const bool alias_p1 =
            Geometry::intersect_line_arc(a1, a2, c, r, s, e, a1, o2, ac);
        const int p1_count = ac;
        const Point2D p1_i1 = a1;
        const Point2D p1_i2 = o2;

        Point2D b1 = p1;
        Point2D b2 = p2;
        Point2D both = pt(7.0, 7.0);
        int bc = 99;
        const bool alias_outs =
            Geometry::intersect_line_arc(b1, b2, c, r, s, e, both, both, bc);

        Point2D d1 = p1;
        Point2D d2 = p2;
        Point2D ctr = c;
        Point2D e2 = pt(8.0, 8.0);
        int dc = 99;
        const bool alias_c =
            Geometry::intersect_line_arc(d1, d2, ctr, r, s, e, ctr, e2, dc);
        const int c_count = dc;
        const Point2D c_i1 = ctr;
        const Point2D c_i2 = e2;

        std::printf("CELL F09.C13 alias_p1_ok=%d alias_p1_count=%d alias_p1_i1_x=",
                    alias_p1 ? 1 : 0, p1_count);
        print_num(p1_i1.x);
        std::printf(" alias_p1_i1_y=");
        print_num(p1_i1.y);
        std::printf(" alias_p1_i2_x=");
        print_num(p1_i2.x);
        std::printf(" alias_p1_i2_y=");
        print_num(p1_i2.y);
        std::printf(" alias_outs_ok=%d alias_outs_count=%d alias_outs_x=",
                    alias_outs ? 1 : 0, bc);
        print_num(both.x);
        std::printf(" alias_outs_y=");
        print_num(both.y);
        std::printf(" alias_c_ok=%d alias_c_count=%d alias_c_i1_x=",
                    alias_c ? 1 : 0, c_count);
        print_num(c_i1.x);
        std::printf(" alias_c_i1_y=");
        print_num(c_i1.y);
        std::printf(" alias_c_i2_x=");
        print_num(c_i2.x);
        std::printf(" alias_c_i2_y=");
        print_num(c_i2.y);
        std::printf(" hit=1 empty=0\n");
    }
    return 0;
}
