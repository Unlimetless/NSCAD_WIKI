// Probe of Geometry::distance, closest_point_on_segment, distance_to_segment,
// Point2D::length and Point2D::distance_to at nscad 0730f1e.
// Inf and NaN inputs are loaded from volatile (LES-POLICY-008).
#include "nscad/geometry.hpp"
#include "nscad/policy.hpp"

#include <cmath>
#include <cstdio>
#include <limits>

using nscad::kernel::Geometry;
using nscad::kernel::Point2D;

namespace {

volatile double g_nan = std::numeric_limits<double>::quiet_NaN();
volatile double g_inf = std::numeric_limits<double>::infinity();
volatile double g_ninf = -std::numeric_limits<double>::infinity();
volatile double g_dmax = std::numeric_limits<double>::max();
volatile double g_dmin = std::numeric_limits<double>::min();
volatile double g_denorm = std::numeric_limits<double>::denorm_min();

void print_d(const char* tag, double v) {
    std::printf("%s %.17g finite=%d nan=%d inf=%d\n", tag, v,
                std::isfinite(v) ? 1 : 0, std::isnan(v) ? 1 : 0,
                std::isinf(v) ? 1 : 0);
}

void print_p(const char* tag, const Point2D& p) {
    std::printf("%s x=%.17g y=%.17g xnan=%d ynan=%d xfin=%d yfin=%d\n", tag, p.x,
                p.y, std::isnan(p.x) ? 1 : 0, std::isnan(p.y) ? 1 : 0,
                std::isfinite(p.x) ? 1 : 0, std::isfinite(p.y) ? 1 : 0);
}

}  // namespace

int main() {
    const double nan = g_nan;
    const double inf = g_inf;
    const double ninf = g_ninf;
    const double dmax = g_dmax;
    const double dmin = g_dmin;
    const double denorm = g_denorm;

    print_d("dist_3_4", Geometry::distance(Point2D{0.0, 0.0}, Point2D{3.0, 4.0}));
    print_d("dist_swap", Geometry::distance(Point2D{3.0, 4.0}, Point2D{0.0, 0.0}));
    print_d("dist_1e8", Geometry::distance(Point2D{0.0, 0.0}, Point2D{1e8, 0.0}));
    print_d("dist_span", Geometry::distance(Point2D{-1e8, 0.0}, Point2D{1e8, 0.0}));
    print_d("dist_diag", Geometry::distance(Point2D{-1e8, -1e8}, Point2D{1e8, 1e8}));
    print_d("dist_signed0", Geometry::distance(Point2D{0.0, -0.0}, Point2D{-0.0, 0.0}));
    print_d("dist_nan", Geometry::distance(Point2D{nan, 0.0}, Point2D{1.0, 0.0}));
    print_d("dist_nan_y", Geometry::distance(Point2D{0.0, nan}, Point2D{1.0, 0.0}));
    print_d("dist_inf", Geometry::distance(Point2D{inf, 0.0}, Point2D{0.0, 0.0}));
    print_d("dist_ninf", Geometry::distance(Point2D{ninf, 0.0}, Point2D{0.0, 0.0}));
    print_d("dist_pinf_pinf", Geometry::distance(Point2D{inf, 0.0}, Point2D{inf, 0.0}));
    print_d("dist_ninf_ninf", Geometry::distance(Point2D{ninf, 0.0}, Point2D{ninf, 0.0}));
    print_d("dist_dmax", Geometry::distance(Point2D{dmax, 0.0}, Point2D{0.0, 0.0}));
    print_d("dist_dmin", Geometry::distance(Point2D{dmin, 0.0}, Point2D{0.0, 0.0}));
    print_d("dist_denorm", Geometry::distance(Point2D{denorm, 0.0}, Point2D{0.0, 0.0}));
    print_d("len_3_4", Point2D{3.0, 4.0}.length());
    print_d("len_dmax", Point2D{dmax, 0.0}.length());
    print_d("len_dmin", Point2D{dmin, 0.0}.length());
    print_d("dto_3_4", Point2D{0.0, 0.0}.distance_to(Point2D{3.0, 4.0}));
    print_d("dto_34_12", Point2D{3.0, 4.0}.distance_to(Point2D{1.0, 2.0}));
    print_d("dto_dmax", Point2D{dmax, 0.0}.distance_to(Point2D{0.0, 0.0}));
    print_d("dto_dmin", Point2D{dmin, 0.0}.distance_to(Point2D{0.0, 0.0}));
    print_d("sq_dmin", dmin * dmin);
    print_d("sq_1e154", 1.0e154 * 1.0e154);
    print_d("sq_1p4e154", 1.4e154 * 1.4e154);
    print_d("sqrt_dmin", std::sqrt(dmin));
    print_d("max_coord", nscad::kernel::policy::MAX_COORDINATE);
    print_d("geom_eps", nscad::kernel::policy::GEOMETRIC_EPS);
    print_d("nan_le_eps", (nan <= nscad::kernel::policy::GEOMETRIC_EPS) ? 1.0 : 0.0);
    print_d("nan_lt_need", (nan < 1.0) ? 1.0 : 0.0);

    const Point2D q{5.0, 10.0};
    const Point2D a{0.0, 0.0};
    const Point2D b{10.0, 0.0};
    print_p("cp_interior", Geometry::closest_point_on_segment(q, a, b));
    print_p("cp_before", Geometry::closest_point_on_segment(Point2D{-1.0, 5.0}, a, b));
    print_p("cp_after", Geometry::closest_point_on_segment(Point2D{12.0, 5.0}, a, b));
    print_p("cp_zero", Geometry::closest_point_on_segment(Point2D{9.0, 9.0}, a, a));
    print_p("cp_zero_34", Geometry::closest_point_on_segment(Point2D{10.0, 10.0},
                                                             Point2D{3.0, 4.0},
                                                             Point2D{3.0, 4.0}));
    print_p("cp_swap", Geometry::closest_point_on_segment(q, b, a));
    print_p("cp_nan_pt", Geometry::closest_point_on_segment(Point2D{nan, 0.0}, a, b));
    print_p("cp_nan_pty", Geometry::closest_point_on_segment(Point2D{0.0, nan}, a, b));
    print_p("cp_inf_ptx", Geometry::closest_point_on_segment(Point2D{inf, 0.0}, a, b));
    print_p("cp_ninf_ptx", Geometry::closest_point_on_segment(Point2D{ninf, 0.0}, a, b));
    print_p("cp_inf_pty", Geometry::closest_point_on_segment(Point2D{0.0, inf}, a, b));
    print_p("cp_ninf_pty", Geometry::closest_point_on_segment(Point2D{0.0, ninf}, a, b));
    print_p("cp_inf_ax", Geometry::closest_point_on_segment(q, Point2D{inf, 0.0}, b));
    print_p("cp_ninf_ax", Geometry::closest_point_on_segment(q, Point2D{ninf, 0.0}, b));
    print_p("cp_inf_ay", Geometry::closest_point_on_segment(q, Point2D{0.0, inf}, b));
    print_p("cp_ninf_ay", Geometry::closest_point_on_segment(q, Point2D{0.0, ninf}, b));
    print_p("cp_inf_bx", Geometry::closest_point_on_segment(q, a, Point2D{inf, 0.0}));
    print_p("cp_ninf_bx", Geometry::closest_point_on_segment(q, a, Point2D{ninf, 0.0}));
    print_p("cp_inf_by", Geometry::closest_point_on_segment(q, a, Point2D{10.0, inf}));
    print_p("cp_ninf_by", Geometry::closest_point_on_segment(q, a, Point2D{10.0, ninf}));
    print_p("cp_nan_a", Geometry::closest_point_on_segment(q, Point2D{nan, 0.0}, b));
    print_p("cp_nan_ay", Geometry::closest_point_on_segment(q, Point2D{0.0, nan}, b));
    print_p("cp_nan_b", Geometry::closest_point_on_segment(q, a, Point2D{nan, 0.0}));
    print_p("cp_nan_by", Geometry::closest_point_on_segment(q, a, Point2D{10.0, nan}));
    print_p("cp_nan_pt_zeroseg",
            Geometry::closest_point_on_segment(Point2D{nan, 0.0}, a, a));
    print_p("cp_nan_pty_zeroseg",
            Geometry::closest_point_on_segment(Point2D{0.0, nan}, a, a));
    print_p("cp_inf_pt_zeroseg",
            Geometry::closest_point_on_segment(Point2D{inf, 0.0}, a, a));
    print_p("cp_ninf_pt_zeroseg",
            Geometry::closest_point_on_segment(Point2D{ninf, 0.0}, a, a));

    const Point2D tiny_b{2.0 * dmin, 0.0};
    print_p("cp_dmin_seg", Geometry::closest_point_on_segment(Point2D{dmin, 1.0}, a, tiny_b));
    const Point2D den_b{2.0 * denorm, 0.0};
    print_p("cp_denorm_seg", Geometry::closest_point_on_segment(Point2D{denorm, 1.0}, a, den_b));
    print_p("cp_env", Geometry::closest_point_on_segment(Point2D{0.0, 1.0},
                                                         Point2D{-1e8, 0.0}, Point2D{1e8, 0.0}));

    print_d("ds_interior", Geometry::distance_to_segment(q, a, b));
    print_d("ds_before", Geometry::distance_to_segment(Point2D{-3.0, 4.0}, a, Point2D{4.0, 0.0}));
    print_d("ds_on", Geometry::distance_to_segment(Point2D{2.0, 0.0}, a, Point2D{4.0, 0.0}));
    print_d("ds_zero", Geometry::distance_to_segment(Point2D{3.0, 4.0}, a, a));
    print_d("ds_swap", Geometry::distance_to_segment(q, b, a));
    print_d("ds_nan_pt", Geometry::distance_to_segment(Point2D{nan, 0.0}, a, b));
    print_d("ds_nan_pty", Geometry::distance_to_segment(Point2D{0.0, nan}, a, b));
    print_d("ds_inf_ptx", Geometry::distance_to_segment(Point2D{inf, 0.0}, a, b));
    print_d("ds_inf_pty", Geometry::distance_to_segment(Point2D{0.0, inf}, a, b));
    print_d("ds_ninf_ptx", Geometry::distance_to_segment(Point2D{ninf, 0.0}, a, b));
    print_d("ds_ninf_pty", Geometry::distance_to_segment(Point2D{0.0, ninf}, a, b));
    print_d("ds_inf_ax", Geometry::distance_to_segment(q, Point2D{inf, 0.0}, b));
    print_d("ds_ninf_ax", Geometry::distance_to_segment(q, Point2D{ninf, 0.0}, b));
    print_d("ds_inf_ay", Geometry::distance_to_segment(q, Point2D{0.0, inf}, b));
    print_d("ds_ninf_ay", Geometry::distance_to_segment(q, Point2D{0.0, ninf}, b));
    print_d("ds_inf_bx", Geometry::distance_to_segment(q, a, Point2D{inf, 0.0}));
    print_d("ds_ninf_bx", Geometry::distance_to_segment(q, a, Point2D{ninf, 0.0}));
    print_d("ds_inf_by", Geometry::distance_to_segment(q, a, Point2D{10.0, inf}));
    print_d("ds_ninf_by", Geometry::distance_to_segment(q, a, Point2D{10.0, ninf}));
    print_d("ds_nan_a", Geometry::distance_to_segment(q, Point2D{nan, 0.0}, b));
    print_d("ds_nan_ay", Geometry::distance_to_segment(q, Point2D{0.0, nan}, b));
    print_d("ds_nan_b", Geometry::distance_to_segment(q, a, Point2D{nan, 0.0}));
    print_d("ds_nan_by", Geometry::distance_to_segment(q, a, Point2D{10.0, nan}));
    print_d("ds_dmax", Geometry::distance_to_segment(Point2D{dmax, 0.0}, a, Point2D{1.0, 0.0}));
    print_d("ds_dmin", Geometry::distance_to_segment(Point2D{dmin, dmin}, a, Point2D{1.0, 0.0}));
    print_d("sqrt125", std::sqrt(125.0));
    return 0;
}
