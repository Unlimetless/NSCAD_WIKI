// Probe-matrix batch 5: intersect_circle_circle (F08).
#include "nscad/geometry.hpp"
#include "nscad/policy.hpp"

#include <cmath>
#include <cstdio>
#include <limits>

using nscad::kernel::Geometry;
using nscad::kernel::Point2D;
using nscad::kernel::policy::GEOMETRIC_EPS;
using nscad::kernel::policy::MAX_COORDINATE;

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

Hit call(const Point2D& c1, double r1, const Point2D& c2, double r2) {
    Hit h;
    h.i1 = pt(7.0, 7.0);
    h.i2 = pt(8.0, 8.0);
    h.count = 99;
    h.ok = Geometry::intersect_circle_circle(c1, vol(r1), c2, vol(r2), h.i1, h.i2, h.count);
    return h;
}

Hit call_seeded(const Point2D& c1, double r1, const Point2D& c2, double r2, Point2D i1, Point2D i2,
                int count) {
    Hit h;
    h.i1 = i1;
    h.i2 = i2;
    h.count = count;
    h.ok = Geometry::intersect_circle_circle(c1, vol(r1), c2, vol(r2), h.i1, h.i2, h.count);
    return h;
}

void print_hit_result(const char* prefix, const Hit& h) {
    const int hit = (h.ok && h.count > 0 && finite_pt(h.i1) == 1 &&
                     (h.count < 2 || finite_pt(h.i2) == 1))
                        ? 1
                        : 0;
    const int empty = h.ok ? 0 : 1;
    std::printf(" %s_hit=%d %s_empty=%d %s_out_ok=%d %s_out_count=%d %s_out_i1_x=", prefix, hit,
                prefix, empty, prefix, h.ok ? 1 : 0, prefix, h.count, prefix);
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

Point2D base_c1() { return pt(0.0, 0.0); }
Point2D base_c2() { return pt(1.0, 0.0); }
double base_r() { return vol(1.0); }

void cell_pt_c1(const char* cid, int which) {
    const double nan = qnan();
    Point2D c1 = base_c1();
    Point2D c2 = base_c2();
    Point2D a = c1;
    if (which == 1) {
        a = c2;
    } else if (which == 2) {
        a = pt(7.0, 7.0);
    } else if (which == 3) {
        a = pt(8.0, 8.0);
    }
    std::printf("CELL %s", cid);

    Point2D nx = a;
    nx.x = nan;
    Hit hx;
    if (which == 0) {
        hx = call(nx, base_r(), c2, base_r());
    } else if (which == 1) {
        hx = call(c1, base_r(), nx, base_r());
    } else if (which == 2) {
        hx = call_seeded(c1, base_r(), c2, base_r(), nx, pt(8.0, 8.0), 99);
    } else {
        hx = call_seeded(c1, base_r(), c2, base_r(), pt(7.0, 7.0), nx, 99);
    }
    print_vec2("nan_x_in", nx.x, nx.y);
    print_hit_result("nan_x", hx);

    Point2D ny = a;
    ny.y = nan;
    Hit hy;
    if (which == 0) {
        hy = call(ny, base_r(), c2, base_r());
    } else if (which == 1) {
        hy = call(c1, base_r(), ny, base_r());
    } else if (which == 2) {
        hy = call_seeded(c1, base_r(), c2, base_r(), ny, pt(8.0, 8.0), 99);
    } else {
        hy = call_seeded(c1, base_r(), c2, base_r(), pt(7.0, 7.0), ny, 99);
    }
    print_vec2("nan_y_in", ny.x, ny.y);
    print_hit_result("nan_y", hy);
    std::printf("\n");
}

void cell_pt_c2(const char* cid, int which) {
    Point2D c1 = base_c1();
    Point2D c2 = base_c2();
    Point2D a = c1;
    if (which == 1) {
        a = c2;
    } else if (which == 2) {
        a = pt(7.0, 7.0);
    } else if (which == 3) {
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
            hx = call(vx, base_r(), c2, base_r());
        } else if (which == 1) {
            hx = call(c1, base_r(), vx, base_r());
        } else if (which == 2) {
            hx = call_seeded(c1, base_r(), c2, base_r(), vx, pt(8.0, 8.0), 99);
        } else {
            hx = call_seeded(c1, base_r(), c2, base_r(), pt(7.0, 7.0), vx, 99);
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
            hy = call(vy, base_r(), c2, base_r());
        } else if (which == 1) {
            hy = call(c1, base_r(), vy, base_r());
        } else if (which == 2) {
            hy = call_seeded(c1, base_r(), c2, base_r(), vy, pt(8.0, 8.0), 99);
        } else {
            hy = call_seeded(c1, base_r(), c2, base_r(), pt(7.0, 7.0), vy, 99);
        }
        std::snprintf(key_in, sizeof(key_in), "%s_y_in", tags[t]);
        std::snprintf(key_res, sizeof(key_res), "%s_y", tags[t]);
        print_vec2(key_in, vy.x, vy.y);
        print_hit_result(key_res, hy);
    }
    std::printf("\n");
}

}  // namespace

int main() {
    const Point2D c1 = base_c1();
    const Point2D c2 = base_c2();
    const double r = base_r();

    cell_pt_c1("F08.c1.C1", 0);
    cell_pt_c2("F08.c1.C2", 0);
    {
        Hit pz = call(pt(nz(), 0.0), r, c2, r);
        Hit nzy = call(pt(0.0, nz()), r, c2, r);
        std::printf("CELL F08.c1.C3 pz_in_x=");
        print_num(nz());
        std::printf(" pz_in_y=0");
        print_hit_result("pz", pz);
        std::printf(" nz_in_x=0 nz_in_y=");
        print_num(nz());
        print_hit_result("nz", nzy);
        std::printf("\n");
    }
    {
        Hit h = call(pt(-3.0, -4.0), r, pt(-2.0, -4.0), r);
        std::printf("CELL F08.c1.C4 neg_in_x=-3 neg_in_y=-4");
        print_hit_result("neg", h);
        std::printf("\n");
    }
    {
        Hit hm = call(pt(-MAX_COORDINATE, 0.0), r, pt(-MAX_COORDINATE + 1.0, 0.0), r);
        Hit hd = call(pt(dmax(), 0.0), r, c2, r);
        Hit hn = call(pt(denorm(), 0.0), r, c2, r);
        std::printf("CELL F08.c1.C5 maxcoord_in_x=");
        print_num(-MAX_COORDINATE);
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
        Hit h = call(c1, qnan(), c2, r);
        std::printf("CELL F08.r1.C1 val_in=nan");
        print_hit_result("val", h);
        std::printf("\n");
    }
    {
        Hit hp = call(c1, pinf(), c2, r);
        Hit hn = call(c1, ninf(), c2, r);
        std::printf("CELL F08.r1.C2 pinf_in=+inf");
        print_hit_result("pinf", hp);
        std::printf(" ninf_in=-inf");
        print_hit_result("ninf", hn);
        std::printf("\n");
    }
    {
        Hit pz = call(c1, 0.0, pt(1.0, 0.0), r);
        Hit nzz = call(c1, nz(), pt(1.0, 0.0), r);
        std::printf("CELL F08.r1.C3 pz_in=0");
        print_hit_result("pz", pz);
        std::printf(" nz_in=");
        print_num(nz());
        print_hit_result("nz", nzz);
        std::printf("\n");
    }
    {
        Hit h = call(c1, -1.0, c2, r);
        std::printf("CELL F08.r1.C4 neg_in=-1");
        print_hit_result("neg", h);
        std::printf("\n");
    }
    {
        Hit hm = call(pt(-MAX_COORDINATE, 0.0), MAX_COORDINATE, pt(MAX_COORDINATE, 0.0),
                      MAX_COORDINATE);
        Hit hd = call(c1, dmax(), c2, r);
        Hit hn = call(c1, denorm(), pt(1.0, 0.0), r);
        std::printf("CELL F08.r1.C5 maxcoord_in=");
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

    cell_pt_c1("F08.c2.C1", 1);
    cell_pt_c2("F08.c2.C2", 1);
    {
        Hit pz = call(c1, r, pt(nz() + 1.0, 0.0), r);
        Hit nzy = call(c1, r, pt(1.0, nz()), r);
        std::printf("CELL F08.c2.C3 pz_in_x=");
        print_num(nz() + 1.0);
        std::printf(" pz_in_y=0");
        print_hit_result("pz", pz);
        std::printf(" nz_in_x=1 nz_in_y=");
        print_num(nz());
        print_hit_result("nz", nzy);
        std::printf("\n");
    }
    {
        Hit h = call(pt(-3.0, -4.0), r, pt(-2.0, -4.0), r);
        std::printf("CELL F08.c2.C4 neg_in_x=-2 neg_in_y=-4");
        print_hit_result("neg", h);
        std::printf("\n");
    }
    {
        Hit hm = call(pt(-MAX_COORDINATE, 0.0), r, pt(-MAX_COORDINATE + 1.0, 0.0), r);
        Hit hd = call(c1, r, pt(dmax(), 0.0), r);
        Hit hn = call(c1, r, pt(1.0, denorm()), r);
        std::printf("CELL F08.c2.C5 maxcoord_in_x=");
        print_num(-MAX_COORDINATE + 1.0);
        print_hit_result("maxcoord", hm);
        std::printf(" dmax_in_x=");
        print_num(dmax());
        print_hit_result("dmax", hd);
        std::printf(" denorm_in_y=");
        print_num(denorm());
        print_hit_result("denorm", hn);
        std::printf("\n");
    }

    {
        Hit h = call(c1, r, c2, qnan());
        std::printf("CELL F08.r2.C1 val_in=nan");
        print_hit_result("val", h);
        std::printf("\n");
    }
    {
        Hit hp = call(c1, r, c2, pinf());
        Hit hn = call(c1, r, c2, ninf());
        std::printf("CELL F08.r2.C2 pinf_in=+inf");
        print_hit_result("pinf", hp);
        std::printf(" ninf_in=-inf");
        print_hit_result("ninf", hn);
        std::printf("\n");
    }
    {
        Hit pz = call(c1, r, pt(1.0, 0.0), 0.0);
        Hit nzz = call(c1, r, pt(1.0, 0.0), nz());
        std::printf("CELL F08.r2.C3 pz_in=0");
        print_hit_result("pz", pz);
        std::printf(" nz_in=");
        print_num(nz());
        print_hit_result("nz", nzz);
        std::printf("\n");
    }
    {
        Hit h = call(c1, r, c2, -1.0);
        std::printf("CELL F08.r2.C4 neg_in=-1");
        print_hit_result("neg", h);
        std::printf("\n");
    }
    {
        Hit hm = call(pt(-MAX_COORDINATE, 0.0), MAX_COORDINATE, pt(MAX_COORDINATE, 0.0),
                      MAX_COORDINATE);
        Hit hd = call(c1, r, c2, dmax());
        Hit hn = call(c1, r, pt(1.0, 0.0), denorm());
        std::printf("CELL F08.r2.C5 maxcoord_in=");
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

    cell_pt_c1("F08.out_i1.C1", 2);
    cell_pt_c2("F08.out_i1.C2", 2);
    {
        Hit pz = call_seeded(c1, r, c2, r, pt(nz(), 7.0), pt(8.0, 8.0), 99);
        Hit nzy = call_seeded(c1, r, c2, r, pt(7.0, nz()), pt(8.0, 8.0), 99);
        std::printf("CELL F08.out_i1.C3 pz_in_x=");
        print_num(nz());
        std::printf(" pz_in_y=7");
        print_hit_result("pz", pz);
        std::printf(" nz_in_x=7 nz_in_y=");
        print_num(nz());
        print_hit_result("nz", nzy);
        std::printf("\n");
    }
    {
        Hit h = call_seeded(c1, r, c2, r, pt(-7.0, -7.0), pt(8.0, 8.0), 99);
        std::printf("CELL F08.out_i1.C4 neg_in_x=-7 neg_in_y=-7");
        print_hit_result("neg", h);
        std::printf("\n");
    }
    {
        Hit hm = call_seeded(c1, r, c2, r, pt(MAX_COORDINATE, -MAX_COORDINATE), pt(8.0, 8.0), 99);
        Hit hd = call_seeded(c1, r, c2, r, pt(dmax(), dmax()), pt(8.0, 8.0), 99);
        Hit hn = call_seeded(c1, r, c2, r, pt(denorm(), denorm()), pt(8.0, 8.0), 99);
        std::printf("CELL F08.out_i1.C5 maxcoord_in_x=");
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

    cell_pt_c1("F08.out_i2.C1", 3);
    cell_pt_c2("F08.out_i2.C2", 3);
    {
        Hit pz = call_seeded(c1, r, c2, r, pt(7.0, 7.0), pt(nz(), 8.0), 99);
        Hit nzy = call_seeded(c1, r, c2, r, pt(7.0, 7.0), pt(8.0, nz()), 99);
        std::printf("CELL F08.out_i2.C3 pz_in_x=");
        print_num(nz());
        std::printf(" pz_in_y=8");
        print_hit_result("pz", pz);
        std::printf(" nz_in_x=8 nz_in_y=");
        print_num(nz());
        print_hit_result("nz", nzy);
        std::printf("\n");
    }
    {
        Hit h = call_seeded(c1, r, c2, r, pt(7.0, 7.0), pt(-8.0, -8.0), 99);
        std::printf("CELL F08.out_i2.C4 neg_in_x=-8 neg_in_y=-8");
        print_hit_result("neg", h);
        std::printf("\n");
    }
    {
        Hit hm = call_seeded(c1, r, c2, r, pt(7.0, 7.0), pt(MAX_COORDINATE, -MAX_COORDINATE), 99);
        Hit hd = call_seeded(c1, r, c2, r, pt(7.0, 7.0), pt(dmax(), dmax()), 99);
        Hit hn = call_seeded(c1, r, c2, r, pt(7.0, 7.0), pt(denorm(), denorm()), 99);
        std::printf("CELL F08.out_i2.C5 maxcoord_in_x=");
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
        Hit h = call_seeded(c1, r, c2, r, pt(7.0, 7.0), pt(8.0, 8.0), -3);
        std::printf("CELL F08.out_count.C4 neg_in=-3");
        print_hit_result("neg", h);
        std::printf("\n");
    }

    {
        Hit fwd = call(c1, r, c2, r);
        Hit swp = call(c2, r, c1, r);
        const int same_set =
            ((same_pt(fwd.i1, swp.i1) && same_pt(fwd.i2, swp.i2)) ||
             (same_pt(fwd.i1, swp.i2) && same_pt(fwd.i2, swp.i1)))
                ? 1
                : 0;
        std::printf("CELL F08.C8");
        print_hit_result("fwd", fwd);
        print_hit_result("swp", swp);
        std::printf(" same_set=%d reversed=%d\n", same_set,
                    (same_pt(fwd.i1, swp.i2) && same_pt(fwd.i2, swp.i1)) ? 1 : 0);
    }
    {
        Hit pos = call(c1, r, c2, r);
        Hit negy = call(pt(0.0, nz()), r, pt(1.0, nz()), r);
        Hit left = call(pt(0.0, 0.0), r, pt(-1.0, 0.0), r);
        Hit up = call(pt(0.0, -1.0), r, pt(0.0, 1.0), r);
        std::printf("CELL F08.C9");
        print_hit_result("pos", pos);
        print_hit_result("negy", negy);
        print_hit_result("left", left);
        print_hit_result("up", up);
        std::printf("\n");
    }
    {
        const double below = vol(0.5 * GEOMETRIC_EPS);
        const double above = vol(1.5 * GEOMETRIC_EPS);
        Hit hb = call(c1, r, pt(below, 0.0), r);
        Hit ha = call(c1, r, pt(above, 0.0), r);
        const double miss_below = vol(2.0 + 0.5 * GEOMETRIC_EPS);
        const double miss_above = vol(2.0 + 1.5 * GEOMETRIC_EPS);
        Hit mb = call(c1, r, pt(miss_below, 0.0), r);
        Hit ma = call(c1, r, pt(miss_above, 0.0), r);
        Hit deg = call(c1, r, c1, r);
        Hit miss = call(c1, r, pt(4.0, 0.0), r);
        std::printf("CELL F08.C10 eps_val=");
        print_num(GEOMETRIC_EPS);
        std::printf(" below_eps_in=");
        print_num(below);
        print_hit_result("below_eps", hb);
        std::printf(" above_eps_in=");
        print_num(above);
        print_hit_result("above_eps", ha);
        std::printf(" miss_below_in=");
        print_num(miss_below);
        print_hit_result("miss_below", mb);
        std::printf(" miss_above_in=");
        print_num(miss_above);
        print_hit_result("miss_above", ma);
        print_hit_result("deg", deg);
        print_hit_result("miss", miss);
        std::printf("\n");
    }
    {
        Hit sep = call(c1, 1.0, pt(3.0, 0.0), 1.0);
        Hit touch = call(c1, 1.0, pt(2.0, 0.0), 1.0);
        Hit two = call(c1, 1.0, pt(1.0, 0.0), 1.0);
        Hit inside = call(c1, 5.0, pt(1.0, 0.0), 1.0);
        Hit env = call(pt(-MAX_COORDINATE, 0.0), 1.0, pt(MAX_COORDINATE, 0.0), 1.0);
        std::printf("CELL F08.C11");
        print_hit_result("sep", sep);
        print_hit_result("touch", touch);
        print_hit_result("two", two);
        print_hit_result("inside", inside);
        print_hit_result("env_miss", env);
        std::printf("\n");
    }
    {
        Point2D s1 = pt(7.0, 7.0);
        Point2D s2 = pt(8.0, 8.0);
        int sc = 99;
        const bool nan_ok =
            Geometry::intersect_circle_circle(pt(qnan(), 0.0), r, c2, r, s1, s2, sc);
        const int nan_i1 = same_pt(s1, pt(7.0, 7.0));
        const int nan_i2 = same_pt(s2, pt(8.0, 8.0));
        const int nan_c = (sc == 0) ? 1 : 0;

        Point2D m1 = pt(7.0, 7.0);
        Point2D m2 = pt(8.0, 8.0);
        int mc = 99;
        const bool miss_ok =
            Geometry::intersect_circle_circle(c1, r, pt(4.0, 0.0), r, m1, m2, mc);
        const int miss_i1 = same_pt(m1, pt(7.0, 7.0));
        const int miss_i2 = same_pt(m2, pt(8.0, 8.0));

        Point2D o1 = pt(7.0, 7.0);
        Point2D o2 = pt(8.0, 8.0);
        int oc = 99;
        const bool ov_ok =
            Geometry::intersect_circle_circle(c1, dmax(), c2, dmax(), o1, o2, oc);
        const int ov_i1 = same_pt(o1, pt(7.0, 7.0));
        const int ov_i2 = same_pt(o2, pt(8.0, 8.0));

        Point2D n1 = pt(7.0, 7.0);
        Point2D n2 = pt(8.0, 8.0);
        int nc = 99;
        const bool nr_ok = Geometry::intersect_circle_circle(c1, -1.0, c2, r, n1, n2, nc);
        const int nr_i1 = same_pt(n1, pt(7.0, 7.0));
        const int nr_i2 = same_pt(n2, pt(8.0, 8.0));

        Point2D d1 = pt(7.0, 7.0);
        Point2D d2 = pt(8.0, 8.0);
        int dc = 99;
        const bool same_ok = Geometry::intersect_circle_circle(c1, r, c1, r, d1, d2, dc);
        const int same_i1 = same_pt(d1, pt(7.0, 7.0));
        const int same_i2 = same_pt(d2, pt(8.0, 8.0));

        std::printf("CELL F08.C12 nan_ok=%d nan_count=%d nan_i1_preserved=%d nan_i2_preserved=%d "
                    "nan_count_zero=%d miss_ok=%d miss_i1_preserved=%d miss_i2_preserved=%d "
                    "ov_ok=%d ov_count=%d ov_i1_preserved=%d ov_i2_preserved=%d ov_i1_x=",
                    nan_ok ? 1 : 0, sc, nan_i1, nan_i2, nan_c, miss_ok ? 1 : 0, miss_i1, miss_i2,
                    ov_ok ? 1 : 0, oc, ov_i1, ov_i2);
        print_num(o1.x);
        std::printf(" ov_i1_y=");
        print_num(o1.y);
        std::printf(" ov_i2_x=");
        print_num(o2.x);
        std::printf(" ov_i2_y=");
        print_num(o2.y);
        std::printf(" nr_ok=%d nr_i1_preserved=%d nr_i2_preserved=%d same_ok=%d "
                    "same_i1_preserved=%d same_i2_preserved=%d hit=0 empty=1\n",
                    nr_ok ? 1 : 0, nr_i1, nr_i2, same_ok ? 1 : 0, same_i1, same_i2);
    }
    {
        Point2D a1 = c1;
        Point2D a2 = c2;
        Point2D o2 = pt(8.0, 8.0);
        int ac = 99;
        const bool alias_c1 = Geometry::intersect_circle_circle(a1, r, a2, r, a1, o2, ac);
        const int c1_count = ac;
        const Point2D c1_i1 = a1;
        const Point2D c1_i2 = o2;

        Point2D b1 = c1;
        Point2D b2 = c2;
        Point2D both = pt(7.0, 7.0);
        int bc = 99;
        const bool alias_outs = Geometry::intersect_circle_circle(b1, r, b2, r, both, both, bc);
        std::printf("CELL F08.C13 alias_c1_ok=%d alias_c1_count=%d alias_c1_i1_x=",
                    alias_c1 ? 1 : 0, c1_count);
        print_num(c1_i1.x);
        std::printf(" alias_c1_i1_y=");
        print_num(c1_i1.y);
        std::printf(" alias_c1_i2_x=");
        print_num(c1_i2.x);
        std::printf(" alias_c1_i2_y=");
        print_num(c1_i2.y);
        std::printf(" alias_outs_ok=%d alias_outs_count=%d alias_outs_x=", alias_outs ? 1 : 0, bc);
        print_num(both.x);
        std::printf(" alias_outs_y=");
        print_num(both.y);
        std::printf(" hit=1 empty=0\n");
    }
    return 0;
}
