// Probe-matrix batch 3: tessellate_bulge (F05) and is_angle_on_arc (F06).
#include "nscad/geometry.hpp"
#include "nscad/policy.hpp"

#include <cmath>
#include <cstdio>
#include <limits>
#include <vector>

using nscad::kernel::Geometry;
using nscad::kernel::Point2D;
using nscad::kernel::policy::ANGLE_EPS;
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

void print_bool_result(const char* prefix, bool v) {
    const int hit = v ? 1 : 0;
    const int empty = v ? 0 : 1;
    std::printf(" %s_hit=%d %s_empty=%d %s_out=%d", prefix, hit, prefix, empty, prefix, hit);
}

void print_xy_vec(double x, double y) {
    std::printf("[");
    print_num(x);
    std::printf(",");
    print_num(y);
    std::printf("]");
}

std::vector<Point2D> tess(Point2D a, Point2D b, double bulge, double err) {
    return Geometry::tessellate_bulge(a, b, bulge, err);
}

bool on_arc(double angle, double start, double end) {
    return Geometry::is_angle_on_arc(angle, start, end);
}

void cell_f05_p1_c1() {
    const Point2D p2 = pt(2.0, 0.0);
    const double bulge = vol(1.0);
    const double err = vol(0.01);
    std::printf("CELL F05.p1.C1");
    {
        const Point2D p1 = pt(qnan(), 0.0);
        std::printf(" nan_x_in=");
        print_xy_vec(p1.x, p1.y);
        print_poly_result("nan_x", tess(p1, p2, bulge, err));
    }
    {
        const Point2D p1 = pt(0.0, qnan());
        std::printf(" nan_y_in=");
        print_xy_vec(p1.x, p1.y);
        print_poly_result("nan_y", tess(p1, p2, bulge, err));
    }
    std::printf("\n");
}

void cell_f05_p1_c2() {
    const Point2D p2 = pt(2.0, 0.0);
    const double bulge = vol(1.0);
    const double err = vol(0.01);
    std::printf("CELL F05.p1.C2");
    {
        const Point2D p1 = pt(pinf(), 0.0);
        std::printf(" pinf_x_in=");
        print_xy_vec(p1.x, p1.y);
        print_poly_result("pinf_x", tess(p1, p2, bulge, err));
    }
    {
        const Point2D p1 = pt(0.0, pinf());
        std::printf(" pinf_y_in=");
        print_xy_vec(p1.x, p1.y);
        print_poly_result("pinf_y", tess(p1, p2, bulge, err));
    }
    {
        const Point2D p1 = pt(ninf(), 0.0);
        std::printf(" ninf_x_in=");
        print_xy_vec(p1.x, p1.y);
        print_poly_result("ninf_x", tess(p1, p2, bulge, err));
    }
    {
        const Point2D p1 = pt(0.0, ninf());
        std::printf(" ninf_y_in=");
        print_xy_vec(p1.x, p1.y);
        print_poly_result("ninf_y", tess(p1, p2, bulge, err));
    }
    std::printf("\n");
}

void cell_f05_p2_c1() {
    const Point2D p1 = pt(0.0, 0.0);
    const double bulge = vol(1.0);
    const double err = vol(0.01);
    std::printf("CELL F05.p2.C1");
    {
        const Point2D p2 = pt(qnan(), 0.0);
        std::printf(" nan_x_in=");
        print_xy_vec(p2.x, p2.y);
        print_poly_result("nan_x", tess(p1, p2, bulge, err));
    }
    {
        const Point2D p2 = pt(2.0, qnan());
        std::printf(" nan_y_in=");
        print_xy_vec(p2.x, p2.y);
        print_poly_result("nan_y", tess(p1, p2, bulge, err));
    }
    std::printf("\n");
}

void cell_f05_p2_c2() {
    const Point2D p1 = pt(0.0, 0.0);
    const double bulge = vol(1.0);
    const double err = vol(0.01);
    std::printf("CELL F05.p2.C2");
    {
        const Point2D p2 = pt(pinf(), 0.0);
        std::printf(" pinf_x_in=");
        print_xy_vec(p2.x, p2.y);
        print_poly_result("pinf_x", tess(p1, p2, bulge, err));
    }
    {
        const Point2D p2 = pt(2.0, pinf());
        std::printf(" pinf_y_in=");
        print_xy_vec(p2.x, p2.y);
        print_poly_result("pinf_y", tess(p1, p2, bulge, err));
    }
    {
        const Point2D p2 = pt(ninf(), 0.0);
        std::printf(" ninf_x_in=");
        print_xy_vec(p2.x, p2.y);
        print_poly_result("ninf_x", tess(p1, p2, bulge, err));
    }
    {
        const Point2D p2 = pt(2.0, ninf());
        std::printf(" ninf_y_in=");
        print_xy_vec(p2.x, p2.y);
        print_poly_result("ninf_y", tess(p1, p2, bulge, err));
    }
    std::printf("\n");
}

void cell_f05_bulge_c1() {
    std::printf("CELL F05.bulge.C1 val_in=nan");
    print_poly_result("val", tess(pt(0.0, 0.0), pt(2.0, 0.0), qnan(), vol(0.01)));
    std::printf("\n");
}

void cell_f05_bulge_c2() {
    std::printf("CELL F05.bulge.C2 pinf_in=+inf");
    print_poly_result("pinf", tess(pt(0.0, 0.0), pt(2.0, 0.0), pinf(), vol(0.01)));
    std::printf(" ninf_in=-inf");
    print_poly_result("ninf", tess(pt(0.0, 0.0), pt(2.0, 0.0), ninf(), vol(0.01)));
    std::printf("\n");
}

void cell_f05_err_c1() {
    std::printf("CELL F05.max_chord_error.C1 val_in=nan");
    print_poly_result("val", tess(pt(0.0, 0.0), pt(2.0, 0.0), vol(1.0), qnan()));
    std::printf("\n");
}

void cell_f05_err_c2() {
    std::printf("CELL F05.max_chord_error.C2 pinf_in=+inf");
    print_poly_result("pinf", tess(pt(0.0, 0.0), pt(2.0, 0.0), vol(1.0), pinf()));
    std::printf(" ninf_in=-inf");
    print_poly_result("ninf", tess(pt(0.0, 0.0), pt(2.0, 0.0), vol(1.0), ninf()));
    std::printf("\n");
}

void cell_f05_p1_c3() {
    std::printf("CELL F05.p1.C3");
    print_poly_result("pz", tess(pt(0.0, 0.0), pt(2.0, 0.0), vol(1.0), vol(0.01)));
    print_poly_result("nz", tess(pt(-0.0, -0.0), pt(2.0, 0.0), vol(1.0), vol(0.01)));
    std::printf("\n");
}

void cell_f05_p1_c4() {
    std::printf("CELL F05.p1.C4");
    print_poly_result("neg", tess(pt(-2.0, -3.0), pt(0.0, -3.0), vol(1.0), vol(0.01)));
    std::printf("\n");
}

void cell_f05_p1_c5() {
    std::printf("CELL F05.p1.C5");
    print_poly_result("maxcoord", tess(pt(-MAX_COORDINATE, 0.0), pt(MAX_COORDINATE, 0.0), vol(1.0), vol(0.01)));
    print_poly_result("dmax", tess(pt(dmax(), 0.0), pt(2.0, 0.0), vol(1.0), vol(0.01)));
    print_poly_result("denorm", tess(pt(denorm(), 0.0), pt(2.0, 0.0), vol(1.0), vol(0.01)));
    std::printf("\n");
}

void cell_f05_p2_c3() {
    std::printf("CELL F05.p2.C3");
    print_poly_result("pz", tess(pt(0.0, 0.0), pt(2.0, 0.0), vol(1.0), vol(0.01)));
    print_poly_result("nz", tess(pt(0.0, 0.0), pt(-0.0, -0.0), vol(1.0), vol(0.01)));
    std::printf("\n");
}

void cell_f05_p2_c4() {
    std::printf("CELL F05.p2.C4");
    print_poly_result("neg", tess(pt(0.0, -3.0), pt(-2.0, -3.0), vol(1.0), vol(0.01)));
    std::printf("\n");
}

void cell_f05_p2_c5() {
    std::printf("CELL F05.p2.C5");
    print_poly_result("maxcoord", tess(pt(0.0, 0.0), pt(MAX_COORDINATE, 0.0), vol(1.0), vol(0.01)));
    print_poly_result("dmax", tess(pt(0.0, 0.0), pt(dmax(), 0.0), vol(1.0), vol(0.01)));
    print_poly_result("denorm", tess(pt(0.0, 0.0), pt(denorm(), 0.0), vol(1.0), vol(0.01)));
    std::printf("\n");
}

void cell_f05_bulge_c3() {
    std::printf("CELL F05.bulge.C3");
    print_poly_result("pz", tess(pt(0.0, 0.0), pt(2.0, 0.0), vol(0.0), vol(0.01)));
    print_poly_result("nz", tess(pt(0.0, 0.0), pt(2.0, 0.0), vol(-0.0), vol(0.01)));
    std::printf("\n");
}

void cell_f05_bulge_c4() {
    std::printf("CELL F05.bulge.C4");
    print_poly_result("neg", tess(pt(0.0, 0.0), pt(2.0, 0.0), vol(-1.0), vol(0.01)));
    std::printf("\n");
}

void cell_f05_bulge_c5() {
    std::printf("CELL F05.bulge.C5");
    print_poly_result("maxcoord", tess(pt(0.0, 0.0), pt(2.0, 0.0), vol(MAX_COORDINATE), vol(0.01)));
    print_poly_result("dmax", tess(pt(0.0, 0.0), pt(2.0, 0.0), vol(dmax()), vol(0.01)));
    print_poly_result("denorm", tess(pt(0.0, 0.0), pt(2.0, 0.0), vol(denorm()), vol(0.01)));
    std::printf("\n");
}

void cell_f05_err_c3() {
    std::printf("CELL F05.max_chord_error.C3");
    print_poly_result("pz", tess(pt(0.0, 0.0), pt(2.0, 0.0), vol(1.0), vol(0.0)));
    print_poly_result("nz", tess(pt(0.0, 0.0), pt(2.0, 0.0), vol(1.0), vol(-0.0)));
    std::printf("\n");
}

void cell_f05_err_c4() {
    std::printf("CELL F05.max_chord_error.C4");
    print_poly_result("neg", tess(pt(0.0, 0.0), pt(2.0, 0.0), vol(1.0), vol(-0.01)));
    std::printf("\n");
}

void cell_f05_err_c5() {
    std::printf("CELL F05.max_chord_error.C5");
    print_poly_result("maxcoord", tess(pt(0.0, 0.0), pt(2.0, 0.0), vol(1.0), vol(MAX_COORDINATE)));
    print_poly_result("dmax", tess(pt(0.0, 0.0), pt(2.0, 0.0), vol(1.0), vol(dmax())));
    print_poly_result("denorm", tess(pt(0.0, 0.0), pt(2.0, 0.0), vol(1.0), vol(denorm())));
    std::printf("\n");
}

void cell_f05_c8() {
    std::printf("CELL F05.C8");
    print_poly_result("fwd", tess(pt(0.0, 0.0), pt(2.0, 0.0), vol(1.0), vol(0.01)));
    print_poly_result("swap", tess(pt(2.0, 0.0), pt(0.0, 0.0), vol(1.0), vol(0.01)));
    print_poly_result("swapneg", tess(pt(2.0, 0.0), pt(0.0, 0.0), vol(-1.0), vol(0.01)));
    std::printf("\n");
}

void cell_f05_c9() {
    std::printf("CELL F05.C9");
    print_poly_result("pos", tess(pt(0.0, 0.0), pt(2.0, 0.0), vol(1.0), vol(0.01)));
    print_poly_result("neg", tess(pt(0.0, 0.0), pt(2.0, 0.0), vol(-1.0), vol(0.01)));
    std::printf("\n");
}

void cell_f05_c10() {
    std::printf("CELL F05.C10");
    print_poly_result("zero_bulge", tess(pt(0.0, 0.0), pt(2.0, 0.0), vol(0.0), vol(0.01)));
    print_poly_result("coinc", tess(pt(1.0, 1.0), pt(1.0, 1.0), vol(1.0), vol(0.01)));
    print_poly_result("tiny", tess(pt(0.0, 0.0), pt(2.0, 0.0), vol(1e-8), vol(0.01)));
    std::printf("\n");
}

void cell_f05_c11() {
    std::printf("CELL F05.C11");
    print_poly_result("short_chord", tess(pt(0.0, 0.0), pt(1e-7, 0.0), vol(1.0), vol(0.01)));
    print_poly_result("long_chord", tess(pt(0.0, 0.0), pt(1e6, 0.0), vol(1.0), vol(0.01)));
    print_poly_result("err_gt_r", tess(pt(0.0, 0.0), pt(2.0, 0.0), vol(1.0), vol(10.0)));
    std::printf("\n");
}

void cell_f06_angle_c1() {
    std::printf("CELL F06.angle.C1 val_in=nan");
    print_bool_result("val", on_arc(qnan(), vol(0.0), vol(1.5707963267948966)));
    std::printf("\n");
}

void cell_f06_angle_c2() {
    std::printf("CELL F06.angle.C2 pinf_in=+inf");
    print_bool_result("pinf", on_arc(pinf(), vol(0.0), vol(1.5707963267948966)));
    std::printf(" ninf_in=-inf");
    print_bool_result("ninf", on_arc(ninf(), vol(0.0), vol(1.5707963267948966)));
    std::printf("\n");
}

void cell_f06_start_c1() {
    std::printf("CELL F06.start_angle.C1 val_in=nan");
    print_bool_result("val", on_arc(vol(0.5), qnan(), vol(1.5707963267948966)));
    std::printf("\n");
}

void cell_f06_start_c2() {
    std::printf("CELL F06.start_angle.C2 pinf_in=+inf");
    print_bool_result("pinf", on_arc(vol(0.5), pinf(), vol(1.5707963267948966)));
    std::printf(" ninf_in=-inf");
    print_bool_result("ninf", on_arc(vol(0.5), ninf(), vol(1.5707963267948966)));
    std::printf("\n");
}

void cell_f06_end_c1() {
    std::printf("CELL F06.end_angle.C1 val_in=nan");
    print_bool_result("val", on_arc(vol(0.5), vol(0.0), qnan()));
    std::printf("\n");
}

void cell_f06_end_c2() {
    std::printf("CELL F06.end_angle.C2 pinf_in=+inf");
    print_bool_result("pinf", on_arc(vol(0.5), vol(0.0), pinf()));
    std::printf(" ninf_in=-inf");
    print_bool_result("ninf", on_arc(vol(0.5), vol(0.0), ninf()));
    std::printf("\n");
}

void cell_f06_angle_c3() {
    std::printf("CELL F06.angle.C3");
    print_bool_result("pz", on_arc(vol(0.0), vol(0.0), vol(1.5707963267948966)));
    print_bool_result("nz", on_arc(vol(-0.0), vol(0.0), vol(1.5707963267948966)));
    std::printf("\n");
}

void cell_f06_angle_c4() {
    std::printf("CELL F06.angle.C4");
    print_bool_result("neg", on_arc(vol(-0.5), vol(-1.0), vol(0.5)));
    std::printf("\n");
}

void cell_f06_angle_c5() {
    std::printf("CELL F06.angle.C5");
    print_bool_result("maxcoord", on_arc(vol(MAX_COORDINATE), vol(0.0), vol(1.5707963267948966)));
    print_bool_result("dmax", on_arc(vol(dmax()), vol(0.0), vol(1.5707963267948966)));
    print_bool_result("denorm", on_arc(vol(denorm()), vol(0.0), vol(1.5707963267948966)));
    std::printf("\n");
}

void cell_f06_start_c3() {
    std::printf("CELL F06.start_angle.C3");
    print_bool_result("pz", on_arc(vol(0.5), vol(0.0), vol(1.5707963267948966)));
    print_bool_result("nz", on_arc(vol(0.5), vol(-0.0), vol(1.5707963267948966)));
    std::printf("\n");
}

void cell_f06_start_c4() {
    std::printf("CELL F06.start_angle.C4");
    print_bool_result("neg", on_arc(vol(0.0), vol(-0.5), vol(0.5)));
    std::printf("\n");
}

void cell_f06_start_c5() {
    std::printf("CELL F06.start_angle.C5");
    print_bool_result("maxcoord", on_arc(vol(0.5), vol(MAX_COORDINATE), vol(1.5707963267948966)));
    print_bool_result("dmax", on_arc(vol(0.5), vol(dmax()), vol(1.5707963267948966)));
    print_bool_result("denorm", on_arc(vol(0.5), vol(denorm()), vol(1.5707963267948966)));
    std::printf("\n");
}

void cell_f06_end_c3() {
    std::printf("CELL F06.end_angle.C3");
    print_bool_result("pz", on_arc(vol(0.5), vol(0.0), vol(1.5707963267948966)));
    print_bool_result("nz", on_arc(vol(0.0), vol(0.0), vol(-0.0)));
    std::printf("\n");
}

void cell_f06_end_c4() {
    std::printf("CELL F06.end_angle.C4");
    print_bool_result("neg", on_arc(vol(-0.25), vol(-1.0), vol(-0.1)));
    std::printf("\n");
}

void cell_f06_end_c5() {
    std::printf("CELL F06.end_angle.C5");
    print_bool_result("maxcoord", on_arc(vol(0.5), vol(0.0), vol(MAX_COORDINATE)));
    print_bool_result("dmax", on_arc(vol(0.5), vol(0.0), vol(dmax())));
    print_bool_result("denorm", on_arc(vol(0.5), vol(0.0), vol(denorm())));
    std::printf("\n");
}

void cell_f06_c8() {
    std::printf("CELL F06.C8");
    print_bool_result("fwd_in", on_arc(vol(0.7853981633974483), vol(0.0), vol(1.5707963267948966)));
    print_bool_result("swap_in", on_arc(vol(0.7853981633974483), vol(1.5707963267948966), vol(0.0)));
    print_bool_result("fwd_out", on_arc(vol(3.141592653589793), vol(0.0), vol(1.5707963267948966)));
    print_bool_result("swap_out", on_arc(vol(3.141592653589793), vol(1.5707963267948966), vol(0.0)));
    std::printf("\n");
}

void cell_f06_c9() {
    std::printf("CELL F06.C9");
    print_bool_result("pos", on_arc(vol(0.5), vol(0.0), vol(1.0)));
    print_bool_result("neg", on_arc(vol(-0.5), vol(-1.0), vol(0.0)));
    std::printf("\n");
}

void cell_f06_c10() {
    const double eps = vol(ANGLE_EPS);
    const double below = vol(0.5 * ANGLE_EPS);
    const double above = vol(1.5 * ANGLE_EPS);
    const double end = vol(1.5707963267948966);
    std::printf("CELL F06.C10 eps_val=");
    print_num(eps);
    std::printf(" below_eps_in=");
    print_num(below);
    print_bool_result("below_eps", on_arc(vol(end + below), vol(0.0), end));
    std::printf(" above_eps_in=");
    print_num(above);
    print_bool_result("above_eps", on_arc(vol(end + above), vol(0.0), end));
    print_bool_result("full_circle", on_arc(vol(3.0), vol(0.0), vol(0.0)));
    print_bool_result("start_eq_end_on", on_arc(vol(0.0), vol(1.0), vol(1.0)));
    std::printf("\n");
}

void cell_f06_c11() {
    std::printf("CELL F06.C11");
    print_bool_result("inside", on_arc(vol(0.5), vol(0.0), vol(1.0)));
    print_bool_result("before", on_arc(vol(-0.1), vol(0.0), vol(1.0)));
    print_bool_result("after", on_arc(vol(1.1), vol(0.0), vol(1.0)));
    print_bool_result("wrap", on_arc(vol(0.0), vol(6.0), vol(0.2)));
    std::printf("\n");
}

}  // namespace

int main() {
    cell_f05_p1_c1();
    cell_f05_p1_c2();
    cell_f05_p1_c3();
    cell_f05_p1_c4();
    cell_f05_p1_c5();
    cell_f05_p2_c1();
    cell_f05_p2_c2();
    cell_f05_p2_c3();
    cell_f05_p2_c4();
    cell_f05_p2_c5();
    cell_f05_bulge_c1();
    cell_f05_bulge_c2();
    cell_f05_bulge_c3();
    cell_f05_bulge_c4();
    cell_f05_bulge_c5();
    cell_f05_err_c1();
    cell_f05_err_c2();
    cell_f05_err_c3();
    cell_f05_err_c4();
    cell_f05_err_c5();
    cell_f05_c8();
    cell_f05_c9();
    cell_f05_c10();
    cell_f05_c11();
    cell_f06_angle_c1();
    cell_f06_angle_c2();
    cell_f06_angle_c3();
    cell_f06_angle_c4();
    cell_f06_angle_c5();
    cell_f06_start_c1();
    cell_f06_start_c2();
    cell_f06_start_c3();
    cell_f06_start_c4();
    cell_f06_start_c5();
    cell_f06_end_c1();
    cell_f06_end_c2();
    cell_f06_end_c3();
    cell_f06_end_c4();
    cell_f06_end_c5();
    cell_f06_c8();
    cell_f06_c9();
    cell_f06_c10();
    cell_f06_c11();
    return 0;
}
