// Probe-matrix batch 2: tessellate_polyline (F03) and arc_segment_bounds (F04).
#include "nscad/geometry.hpp"
#include "nscad/policy.hpp"

#include <cmath>
#include <cstdio>
#include <limits>
#include <span>
#include <vector>

using nscad::kernel::Bounds2D;
using nscad::kernel::Geometry;
using nscad::kernel::Point2D;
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

int all_finite_poly(const std::vector<Point2D>& out) {
    for (const Point2D& p : out) {
        if (!std::isfinite(p.x) || !std::isfinite(p.y)) {
            return 0;
        }
    }
    return 1;
}

int box_finite(const Bounds2D& b) {
    if (b.empty) {
        return 1;
    }
    return (std::isfinite(b.min_pt.x) && std::isfinite(b.min_pt.y) && std::isfinite(b.max_pt.x) &&
            std::isfinite(b.max_pt.y))
               ? 1
               : 0;
}

void print_poly_result(const char* prefix, const std::vector<Point2D>& out) {
    const int empty = out.empty() ? 1 : 0;
    const int hit = (!out.empty() && all_finite_poly(out) == 1) ? 1 : 0;
    std::printf(" %s_empty=%d %s_hit=%d %s_out_n=%zu", prefix, empty, prefix, hit, prefix, out.size());
    if (!out.empty()) {
        std::printf(" %s_out0_x=", prefix);
        print_num(out.front().x);
        std::printf(" %s_out0_y=", prefix);
        print_num(out.front().y);
        std::printf(" %s_outL_x=", prefix);
        print_num(out.back().x);
        std::printf(" %s_outL_y=", prefix);
        print_num(out.back().y);
        double min_y = out.front().y;
        double max_y = out.front().y;
        for (const Point2D& p : out) {
            if (std::isfinite(p.y)) {
                if (p.y < min_y) {
                    min_y = p.y;
                }
                if (p.y > max_y) {
                    max_y = p.y;
                }
            }
        }
        std::printf(" %s_out_miny=", prefix);
        print_num(min_y);
        std::printf(" %s_out_maxy=", prefix);
        print_num(max_y);
    }
}

void print_box_result(const char* prefix, const Bounds2D& b) {
    const int empty = b.empty ? 1 : 0;
    const int hit = (!b.empty && box_finite(b) == 1) ? 1 : 0;
    std::printf(" %s_empty=%d %s_hit=%d", prefix, empty, prefix, hit);
    std::printf(" %s_out_min_x=", prefix);
    print_num(b.min_pt.x);
    std::printf(" %s_out_min_y=", prefix);
    print_num(b.min_pt.y);
    std::printf(" %s_out_max_x=", prefix);
    print_num(b.max_pt.x);
    std::printf(" %s_out_max_y=", prefix);
    print_num(b.max_pt.y);
}

void print_pts_vec(const Point2D* pts, int n) {
    std::printf("[");
    for (int i = 0; i < n; ++i) {
        if (i > 0) {
            std::printf(",");
        }
        print_num(pts[i].x);
        std::printf(",");
        print_num(pts[i].y);
    }
    std::printf("]");
}

void print_d_vec(const double* v, int n) {
    std::printf("[");
    for (int i = 0; i < n; ++i) {
        if (i > 0) {
            std::printf(",");
        }
        print_num(v[i]);
    }
    std::printf("]");
}

std::vector<Point2D> tess(const Point2D* pts, int np, const double* bulges, int nb, bool closed,
                          double err) {
    return Geometry::tessellate_polyline(std::span<const Point2D>(pts, static_cast<std::size_t>(np)),
                                         std::span<const double>(bulges, static_cast<std::size_t>(nb)),
                                         closed, err);
}

Bounds2D bounds_of(Point2D a, Point2D b, double bulge) {
    return Geometry::arc_segment_bounds(a, b, bulge);
}

void cell_f03_pts_c1() {
    Point2D base[2] = {pt(0.0, 0.0), pt(2.0, 0.0)};
    const double bulges[1] = {vol(1.0)};
    const double err = vol(0.01);
    const char* leaves[4] = {"i0_x", "i0_y", "i1_x", "i1_y"};
    std::printf("CELL F03.pts.C1 in_n=2");
    for (int k = 0; k < 4; ++k) {
        Point2D pts[2] = {base[0], base[1]};
        if (k == 0) {
            pts[0].x = qnan();
        } else if (k == 1) {
            pts[0].y = qnan();
        } else if (k == 2) {
            pts[1].x = qnan();
        } else {
            pts[1].y = qnan();
        }
        std::printf(" nan_%s_in=", leaves[k]);
        print_pts_vec(pts, 2);
        const std::vector<Point2D> out = tess(pts, 2, bulges, 1, false, err);
        char prefix[32];
        std::snprintf(prefix, sizeof(prefix), "nan_%s", leaves[k]);
        print_poly_result(prefix, out);
    }
    std::printf("\n");
}

void cell_f03_pts_c2() {
    Point2D base[2] = {pt(0.0, 0.0), pt(2.0, 0.0)};
    const double bulges[1] = {vol(1.0)};
    const double err = vol(0.01);
    const char* leaves[4] = {"i0_x", "i0_y", "i1_x", "i1_y"};
    const char* tags[2] = {"pinf", "ninf"};
    std::printf("CELL F03.pts.C2 in_n=2");
    for (int s = 0; s < 2; ++s) {
        const double infv = (s == 0) ? pinf() : ninf();
        for (int k = 0; k < 4; ++k) {
            Point2D pts[2] = {base[0], base[1]};
            if (k == 0) {
                pts[0].x = infv;
            } else if (k == 1) {
                pts[0].y = infv;
            } else if (k == 2) {
                pts[1].x = infv;
            } else {
                pts[1].y = infv;
            }
            std::printf(" %s_%s_in=", tags[s], leaves[k]);
            print_pts_vec(pts, 2);
            const std::vector<Point2D> out = tess(pts, 2, bulges, 1, false, err);
            char prefix[32];
            std::snprintf(prefix, sizeof(prefix), "%s_%s", tags[s], leaves[k]);
            print_poly_result(prefix, out);
        }
    }
    std::printf("\n");
}

void cell_f03_pts_c3() {
    const double bulges[1] = {vol(1.0)};
    const double err = vol(0.01);
    Point2D pz[2] = {pt(0.0, 0.0), pt(2.0, 0.0)};
    Point2D nz[2] = {pt(-0.0, -0.0), pt(2.0, 0.0)};
    const std::vector<Point2D> opz = tess(pz, 2, bulges, 1, false, err);
    const std::vector<Point2D> onz = tess(nz, 2, bulges, 1, false, err);
    std::printf("CELL F03.pts.C3");
    print_poly_result("pz", opz);
    print_poly_result("nz", onz);
    std::printf("\n");
}

void cell_f03_pts_c4() {
    const double bulges[1] = {vol(1.0)};
    const double err = vol(0.01);
    Point2D pts[2] = {pt(-2.0, -3.0), pt(0.0, -3.0)};
    const std::vector<Point2D> out = tess(pts, 2, bulges, 1, false, err);
    std::printf("CELL F03.pts.C4");
    print_poly_result("neg", out);
    std::printf("\n");
}

void cell_f03_pts_c5() {
    const double bulges[1] = {vol(0.0)};
    const double err = vol(0.01);
    Point2D env[2] = {pt(-MAX_COORDINATE, 0.0), pt(MAX_COORDINATE, 0.0)};
    Point2D dmax[2] = {pt(0.0, 0.0), pt(std::numeric_limits<double>::max(), 0.0)};
    Point2D den[2] = {pt(0.0, 0.0), pt(std::numeric_limits<double>::denorm_min(), 0.0)};
    const std::vector<Point2D> oenv = tess(env, 2, bulges, 1, false, err);
    const std::vector<Point2D> odmax = tess(dmax, 2, bulges, 1, false, err);
    const std::vector<Point2D> oden = tess(den, 2, bulges, 1, false, err);
    std::printf("CELL F03.pts.C5");
    print_poly_result("maxcoord", oenv);
    print_poly_result("dmax", odmax);
    print_poly_result("denorm", oden);
    std::printf("\n");
}

void cell_f03_pts_c6() {
    const double err = vol(0.01);
    const double b1[1] = {vol(1.0)};
    const double b0[1] = {vol(0.0)};
    Point2D one[1] = {pt(1.0, 2.0)};
    Point2D two[2] = {pt(0.0, 0.0), pt(2.0, 0.0)};
    const std::vector<Point2D> empty =
        Geometry::tessellate_polyline(std::span<const Point2D>(), std::span<const double>(), false, err);
    const std::vector<Point2D> n1 = tess(one, 1, b0, 1, false, err);
    const std::vector<Point2D> n1c = tess(one, 1, b1, 1, true, err);
    const std::vector<Point2D> n2 = tess(two, 2, b1, 1, false, err);
    std::printf("CELL F03.pts.C6");
    print_poly_result("n0", empty);
    print_poly_result("n1", n1);
    print_poly_result("n1c", n1c);
    print_poly_result("n2", n2);
    std::printf("\n");
}

void cell_f03_bulges_c1() {
    Point2D pts[2] = {pt(0.0, 0.0), pt(2.0, 0.0)};
    double bulges[1] = {qnan()};
    const double err = vol(0.01);
    std::printf("CELL F03.bulges.C1 in_n=1 nan_i0_val_in=");
    print_d_vec(bulges, 1);
    const std::vector<Point2D> out = tess(pts, 2, bulges, 1, false, err);
    print_poly_result("nan_i0_val", out);
    std::printf("\n");
}

void cell_f03_bulges_c2() {
    Point2D pts[2] = {pt(0.0, 0.0), pt(2.0, 0.0)};
    const double err = vol(0.01);
    double bp[1] = {pinf()};
    double bn[1] = {ninf()};
    std::printf("CELL F03.bulges.C2 in_n=1 pinf_i0_val_in=");
    print_d_vec(bp, 1);
    print_poly_result("pinf_i0_val", tess(pts, 2, bp, 1, false, err));
    std::printf(" ninf_i0_val_in=");
    print_d_vec(bn, 1);
    print_poly_result("ninf_i0_val", tess(pts, 2, bn, 1, false, err));
    std::printf("\n");
}

void cell_f03_bulges_c3() {
    Point2D pts[2] = {pt(0.0, 0.0), pt(2.0, 0.0)};
    const double err = vol(0.01);
    double pz[1] = {vol(0.0)};
    double nz[1] = {vol(-0.0)};
    std::printf("CELL F03.bulges.C3");
    print_poly_result("pz", tess(pts, 2, pz, 1, false, err));
    print_poly_result("nz", tess(pts, 2, nz, 1, false, err));
    std::printf("\n");
}

void cell_f03_bulges_c4() {
    Point2D pts[2] = {pt(0.0, 0.0), pt(2.0, 0.0)};
    const double err = vol(0.01);
    double nb[1] = {vol(-1.0)};
    std::printf("CELL F03.bulges.C4");
    print_poly_result("neg", tess(pts, 2, nb, 1, false, err));
    std::printf("\n");
}

void cell_f03_bulges_c5() {
    Point2D pts[2] = {pt(0.0, 0.0), pt(2.0, 0.0)};
    const double err = vol(0.01);
    double env[1] = {vol(MAX_COORDINATE)};
    double dmax[1] = {vol(std::numeric_limits<double>::max())};
    double den[1] = {vol(std::numeric_limits<double>::denorm_min())};
    std::printf("CELL F03.bulges.C5");
    print_poly_result("maxcoord", tess(pts, 2, env, 1, false, err));
    print_poly_result("dmax", tess(pts, 2, dmax, 1, false, err));
    print_poly_result("denorm", tess(pts, 2, den, 1, false, err));
    std::printf("\n");
}

void cell_f03_bulges_c6() {
    Point2D pts[2] = {pt(0.0, 0.0), pt(2.0, 0.0)};
    const double err = vol(0.01);
    const double one[1] = {vol(1.0)};
    const double two[2] = {vol(1.0), vol(0.0)};
    const std::vector<Point2D> empty_b =
        Geometry::tessellate_polyline(std::span<const Point2D>(pts, 2), std::span<const double>(), false, err);
    const std::vector<Point2D> n1 = tess(pts, 2, one, 1, false, err);
    const std::vector<Point2D> n2 = tess(pts, 2, two, 2, false, err);
    std::printf("CELL F03.bulges.C6");
    print_poly_result("n0", empty_b);
    print_poly_result("n1", n1);
    print_poly_result("n2", n2);
    std::printf("\n");
}

void cell_f03_err_c1() {
    Point2D pts[2] = {pt(0.0, 0.0), pt(2.0, 0.0)};
    const double bulges[1] = {vol(1.0)};
    std::printf("CELL F03.max_chord_error.C1 val_in=nan");
    print_poly_result("val", tess(pts, 2, bulges, 1, false, qnan()));
    std::printf("\n");
}

void cell_f03_err_c2() {
    Point2D pts[2] = {pt(0.0, 0.0), pt(2.0, 0.0)};
    const double bulges[1] = {vol(1.0)};
    std::printf("CELL F03.max_chord_error.C2 pinf_in=+inf");
    print_poly_result("pinf", tess(pts, 2, bulges, 1, false, pinf()));
    std::printf(" ninf_in=-inf");
    print_poly_result("ninf", tess(pts, 2, bulges, 1, false, ninf()));
    std::printf("\n");
}

void cell_f03_err_c3() {
    Point2D pts[2] = {pt(0.0, 0.0), pt(2.0, 0.0)};
    const double bulges[1] = {vol(1.0)};
    std::printf("CELL F03.max_chord_error.C3");
    print_poly_result("pz", tess(pts, 2, bulges, 1, false, vol(0.0)));
    print_poly_result("nz", tess(pts, 2, bulges, 1, false, vol(-0.0)));
    std::printf("\n");
}

void cell_f03_err_c4() {
    Point2D pts[2] = {pt(0.0, 0.0), pt(2.0, 0.0)};
    const double bulges[1] = {vol(1.0)};
    std::printf("CELL F03.max_chord_error.C4");
    print_poly_result("neg", tess(pts, 2, bulges, 1, false, vol(-0.01)));
    std::printf("\n");
}

void cell_f03_err_c5() {
    Point2D pts[2] = {pt(0.0, 0.0), pt(2.0, 0.0)};
    const double bulges[1] = {vol(1.0)};
    std::printf("CELL F03.max_chord_error.C5");
    print_poly_result("maxcoord", tess(pts, 2, bulges, 1, false, vol(MAX_COORDINATE)));
    print_poly_result("dmax", tess(pts, 2, bulges, 1, false, vol(std::numeric_limits<double>::max())));
    print_poly_result("denorm",
                      tess(pts, 2, bulges, 1, false, vol(std::numeric_limits<double>::denorm_min())));
    std::printf("\n");
}

void cell_f03_c8() {
    Point2D fwd[2] = {pt(0.0, 0.0), pt(2.0, 0.0)};
    Point2D rev[2] = {pt(2.0, 0.0), pt(0.0, 0.0)};
    const double bpos[1] = {vol(1.0)};
    const double bneg[1] = {vol(-1.0)};
    const double err = vol(0.01);
    std::printf("CELL F03.C8");
    print_poly_result("fwd", tess(fwd, 2, bpos, 1, false, err));
    print_poly_result("swap", tess(rev, 2, bpos, 1, false, err));
    print_poly_result("swapneg", tess(rev, 2, bneg, 1, false, err));
    std::printf("\n");
}

void cell_f03_c9() {
    Point2D pts[2] = {pt(0.0, 0.0), pt(2.0, 0.0)};
    const double bpos[1] = {vol(1.0)};
    const double bneg[1] = {vol(-1.0)};
    const double err = vol(0.01);
    std::printf("CELL F03.C9");
    print_poly_result("pos", tess(pts, 2, bpos, 1, false, err));
    print_poly_result("neg", tess(pts, 2, bneg, 1, false, err));
    std::printf("\n");
}

void cell_f03_c10() {
    Point2D pts[2] = {pt(0.0, 0.0), pt(2.0, 0.0)};
    Point2D coinc[2] = {pt(1.0, 1.0), pt(1.0, 1.0)};
    const double z[1] = {vol(0.0)};
    const double b[1] = {vol(1.0)};
    const double err = vol(0.01);
    std::printf("CELL F03.C10");
    print_poly_result("zero_bulge", tess(pts, 2, z, 1, false, err));
    print_poly_result("coinc", tess(coinc, 2, b, 1, false, err));
    print_poly_result("closed", tess(pts, 2, b, 1, true, err));
    std::printf("\n");
}

void cell_f03_c11() {
    Point2D pts[2] = {pt(0.0, 0.0), pt(2.0, 0.0)};
    const double err = vol(0.01);
    double over_nan[3] = {vol(1.0), vol(0.0), qnan()};
    double over_pinf[3] = {vol(1.0), vol(0.0), pinf()};
    double over_ninf[3] = {vol(1.0), vol(0.0), ninf()};
    std::printf("CELL F03.C11 base_n=2 over_nan_in=");
    print_d_vec(over_nan, 3);
    print_poly_result("over_nan", tess(pts, 2, over_nan, 3, false, err));
    std::printf(" over_pinf_in=");
    print_d_vec(over_pinf, 3);
    print_poly_result("over_pinf", tess(pts, 2, over_pinf, 3, false, err));
    std::printf(" over_ninf_in=");
    print_d_vec(over_ninf, 3);
    print_poly_result("over_ninf", tess(pts, 2, over_ninf, 3, false, err));
    std::printf("\n");
}

void cell_f04_p_c1(const char* cid, int which) {
    Point2D p1 = pt(0.0, 0.0);
    Point2D p2 = pt(2.0, 0.0);
    const double bulge = vol(1.0);
    std::printf("CELL %s", cid);
    for (int k = 0; k < 2; ++k) {
        Point2D a = p1;
        Point2D b = p2;
        if (which == 1) {
            if (k == 0) {
                a.x = qnan();
            } else {
                a.y = qnan();
            }
        } else {
            if (k == 0) {
                b.x = qnan();
            } else {
                b.y = qnan();
            }
        }
        const char* leaf = (k == 0) ? "x" : "y";
        std::printf(" nan_%s_in=[", leaf);
        if (which == 1) {
            print_num(a.x);
            std::printf(",");
            print_num(a.y);
        } else {
            print_num(b.x);
            std::printf(",");
            print_num(b.y);
        }
        std::printf("]");
        char prefix[16];
        std::snprintf(prefix, sizeof(prefix), "nan_%s", leaf);
        print_box_result(prefix, bounds_of(a, b, bulge));
    }
    std::printf("\n");
}

void cell_f04_p_c2(const char* cid, int which) {
    Point2D p1 = pt(0.0, 0.0);
    Point2D p2 = pt(2.0, 0.0);
    const double bulge = vol(1.0);
    const char* tags[2] = {"pinf", "ninf"};
    std::printf("CELL %s", cid);
    for (int s = 0; s < 2; ++s) {
        const double infv = (s == 0) ? pinf() : ninf();
        for (int k = 0; k < 2; ++k) {
            Point2D a = p1;
            Point2D b = p2;
            if (which == 1) {
                if (k == 0) {
                    a.x = infv;
                } else {
                    a.y = infv;
                }
            } else {
                if (k == 0) {
                    b.x = infv;
                } else {
                    b.y = infv;
                }
            }
            const char* leaf = (k == 0) ? "x" : "y";
            std::printf(" %s_%s_in=[", tags[s], leaf);
            if (which == 1) {
                print_num(a.x);
                std::printf(",");
                print_num(a.y);
            } else {
                print_num(b.x);
                std::printf(",");
                print_num(b.y);
            }
            std::printf("]");
            char prefix[16];
            std::snprintf(prefix, sizeof(prefix), "%s_%s", tags[s], leaf);
            print_box_result(prefix, bounds_of(a, b, bulge));
        }
    }
    std::printf("\n");
}

void cell_f04_p1_c3() {
    std::printf("CELL F04.p1.C3");
    print_box_result("pz", bounds_of(pt(0.0, 0.0), pt(2.0, 0.0), vol(1.0)));
    print_box_result("nz", bounds_of(pt(-0.0, -0.0), pt(2.0, 0.0), vol(1.0)));
    std::printf("\n");
}

void cell_f04_p1_c4() {
    std::printf("CELL F04.p1.C4");
    print_box_result("neg", bounds_of(pt(-2.0, -3.0), pt(0.0, -3.0), vol(1.0)));
    std::printf("\n");
}

void cell_f04_p1_c5() {
    std::printf("CELL F04.p1.C5");
    print_box_result("maxcoord", bounds_of(pt(-MAX_COORDINATE, 0.0), pt(MAX_COORDINATE, 0.0), vol(0.0)));
    print_box_result("dmax",
                     bounds_of(pt(0.0, 0.0), pt(std::numeric_limits<double>::max(), 0.0), vol(0.0)));
    print_box_result("denorm", bounds_of(pt(0.0, 0.0), pt(std::numeric_limits<double>::denorm_min(), 0.0),
                                         vol(0.0)));
    std::printf("\n");
}

void cell_f04_p2_c3() {
    std::printf("CELL F04.p2.C3");
    print_box_result("pz", bounds_of(pt(0.0, 0.0), pt(2.0, 0.0), vol(1.0)));
    print_box_result("nz", bounds_of(pt(0.0, 0.0), pt(2.0, -0.0), vol(1.0)));
    std::printf("\n");
}

void cell_f04_p2_c4() {
    std::printf("CELL F04.p2.C4");
    print_box_result("neg", bounds_of(pt(0.0, 0.0), pt(-2.0, -1.0), vol(1.0)));
    std::printf("\n");
}

void cell_f04_p2_c5() {
    std::printf("CELL F04.p2.C5");
    print_box_result("maxcoord", bounds_of(pt(0.0, 0.0), pt(MAX_COORDINATE, 0.0), vol(1.0)));
    print_box_result("dmax",
                     bounds_of(pt(0.0, 0.0), pt(std::numeric_limits<double>::max(), 0.0), vol(1.0)));
    print_box_result("denorm", bounds_of(pt(0.0, 0.0), pt(std::numeric_limits<double>::denorm_min(), 0.0),
                                         vol(1.0)));
    std::printf("\n");
}

void cell_f04_bulge_c1() {
    std::printf("CELL F04.bulge.C1 val_in=nan");
    print_box_result("val", bounds_of(pt(0.0, 0.0), pt(2.0, 0.0), qnan()));
    std::printf("\n");
}

void cell_f04_bulge_c2() {
    std::printf("CELL F04.bulge.C2 pinf_in=+inf");
    print_box_result("pinf", bounds_of(pt(0.0, 0.0), pt(2.0, 0.0), pinf()));
    std::printf(" ninf_in=-inf");
    print_box_result("ninf", bounds_of(pt(0.0, 0.0), pt(2.0, 0.0), ninf()));
    std::printf("\n");
}

void cell_f04_bulge_c3() {
    std::printf("CELL F04.bulge.C3");
    print_box_result("pz", bounds_of(pt(0.0, 0.0), pt(2.0, 0.0), vol(0.0)));
    print_box_result("nz", bounds_of(pt(0.0, 0.0), pt(2.0, 0.0), vol(-0.0)));
    std::printf("\n");
}

void cell_f04_bulge_c4() {
    std::printf("CELL F04.bulge.C4");
    print_box_result("neg", bounds_of(pt(0.0, 0.0), pt(2.0, 0.0), vol(-1.0)));
    std::printf("\n");
}

void cell_f04_bulge_c5() {
    std::printf("CELL F04.bulge.C5");
    print_box_result("maxcoord", bounds_of(pt(0.0, 0.0), pt(2.0, 0.0), vol(MAX_COORDINATE)));
    print_box_result("dmax", bounds_of(pt(0.0, 0.0), pt(2.0, 0.0), vol(std::numeric_limits<double>::max())));
    print_box_result("denorm",
                     bounds_of(pt(0.0, 0.0), pt(2.0, 0.0), vol(std::numeric_limits<double>::denorm_min())));
    std::printf("\n");
}

void cell_f04_c8() {
    std::printf("CELL F04.C8");
    print_box_result("fwd", bounds_of(pt(0.0, 0.0), pt(2.0, 0.0), vol(1.0)));
    print_box_result("swap", bounds_of(pt(2.0, 0.0), pt(0.0, 0.0), vol(1.0)));
    print_box_result("swapneg", bounds_of(pt(2.0, 0.0), pt(0.0, 0.0), vol(-1.0)));
    std::printf("\n");
}

void cell_f04_c9() {
    std::printf("CELL F04.C9");
    print_box_result("pos", bounds_of(pt(0.0, 0.0), pt(2.0, 0.0), vol(1.0)));
    print_box_result("neg", bounds_of(pt(0.0, 0.0), pt(2.0, 0.0), vol(-1.0)));
    std::printf("\n");
}

void cell_f04_c10() {
    std::printf("CELL F04.C10");
    print_box_result("zero_bulge", bounds_of(pt(0.0, 0.0), pt(2.0, 0.0), vol(0.0)));
    print_box_result("coinc", bounds_of(pt(1.0, 1.0), pt(1.0, 1.0), vol(1.0)));
    print_box_result("semi", bounds_of(pt(0.0, 0.0), pt(2.0, 0.0), vol(1.0)));
    std::printf("\n");
}

void cell_f04_c11() {
    std::printf("CELL F04.C11");
    print_box_result("env", bounds_of(pt(-MAX_COORDINATE, -MAX_COORDINATE), pt(MAX_COORDINATE, MAX_COORDINATE),
                                      vol(1.0)));
    print_box_result("tiny", bounds_of(pt(0.0, 0.0), pt(1.0e-9, 0.0), vol(1.0)));
    print_box_result("unit", bounds_of(pt(0.0, 0.0), pt(2.0, 0.0), vol(1.0)));
    std::printf("\n");
}

}  // namespace

int main() {
    cell_f03_pts_c1();
    cell_f03_pts_c2();
    cell_f03_pts_c3();
    cell_f03_pts_c4();
    cell_f03_pts_c5();
    cell_f03_pts_c6();
    cell_f03_bulges_c1();
    cell_f03_bulges_c2();
    cell_f03_bulges_c3();
    cell_f03_bulges_c4();
    cell_f03_bulges_c5();
    cell_f03_bulges_c6();
    cell_f03_err_c1();
    cell_f03_err_c2();
    cell_f03_err_c3();
    cell_f03_err_c4();
    cell_f03_err_c5();
    cell_f03_c8();
    cell_f03_c9();
    cell_f03_c10();
    cell_f03_c11();
    cell_f04_p_c1("F04.p1.C1", 1);
    cell_f04_p_c2("F04.p1.C2", 1);
    cell_f04_p1_c3();
    cell_f04_p1_c4();
    cell_f04_p1_c5();
    cell_f04_p_c1("F04.p2.C1", 2);
    cell_f04_p_c2("F04.p2.C2", 2);
    cell_f04_p2_c3();
    cell_f04_p2_c4();
    cell_f04_p2_c5();
    cell_f04_bulge_c1();
    cell_f04_bulge_c2();
    cell_f04_bulge_c3();
    cell_f04_bulge_c4();
    cell_f04_bulge_c5();
    cell_f04_c8();
    cell_f04_c9();
    cell_f04_c10();
    cell_f04_c11();
    return 0;
}
