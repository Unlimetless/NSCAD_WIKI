#include "nscad/geometry.hpp"
#include "nscad/policy.hpp"
#include <cmath>
#include <cstdio>
#include <limits>

using namespace nscad::kernel;

namespace {

void print_d(const char* tag, double v) {
    std::printf("%s %.17g finite=%d nan=%d inf=%d\n",
                tag, v,
                std::isfinite(v) ? 1 : 0,
                std::isnan(v) ? 1 : 0,
                std::isinf(v) ? 1 : 0);
}

void print_p(const char* tag, const Point2D& p) {
    std::printf("%s x=%.17g y=%.17g xfin=%d yfin=%d xnan=%d ynan=%d\n",
                tag, p.x, p.y,
                std::isfinite(p.x) ? 1 : 0,
                std::isfinite(p.y) ? 1 : 0,
                std::isnan(p.x) ? 1 : 0,
                std::isnan(p.y) ? 1 : 0);
}

} // namespace

int main() {
    volatile double v_zero = 0.0;
    volatile double v_one = 1.0;
    volatile double v_two = 2.0;
    volatile double v_three = 3.0;
    volatile double v_four = 4.0;
    volatile double v_five = 5.0;
    volatile double v_ten = 10.0;
    volatile double v_maxc = policy::MAX_COORDINATE;
    volatile double v_dmax = std::numeric_limits<double>::max();
    volatile double v_dmin = std::numeric_limits<double>::min();
    volatile double v_denorm = std::numeric_limits<double>::denorm_min();
    volatile double v_nan = std::numeric_limits<double>::quiet_NaN();
    volatile double v_pinf = std::numeric_limits<double>::infinity();
    volatile double v_ninf = -std::numeric_limits<double>::infinity();

    const double zero = v_zero;
    const double one = v_one;
    const double two = v_two;
    const double three = v_three;
    const double four = v_four;
    const double five = v_five;
    const double ten = v_ten;
    const double maxc = v_maxc;
    const double dmax = v_dmax;
    const double dmin = v_dmin;
    const double denorm = v_denorm;
    const double nan = v_nan;
    const double pinf = v_pinf;
    const double ninf = v_ninf;

    // 1. Geometry::distance, Point2D::length, Point2D::distance_to
    print_d("dist_3_4", Geometry::distance({zero, zero}, {three, four}));
    print_d("dist_swap", Geometry::distance({three, four}, {zero, zero}));
    print_d("dist_1e8", Geometry::distance({zero, zero}, {maxc, zero}));
    print_d("dist_span", Geometry::distance({-maxc, zero}, {maxc, zero}));
    print_d("dist_diag", Geometry::distance({-maxc, -maxc}, {maxc, maxc}));
    print_d("dist_nan_a", Geometry::distance({nan, zero}, {zero, zero}));
    print_d("dist_nan_b", Geometry::distance({zero, zero}, {zero, nan}));
    print_d("dist_pinf_0", Geometry::distance({pinf, zero}, {zero, zero}));
    print_d("dist_ninf_0", Geometry::distance({ninf, zero}, {zero, zero}));
    print_d("dist_pinf_pinf", Geometry::distance({pinf, zero}, {pinf, zero}));
    print_d("dist_ninf_ninf", Geometry::distance({ninf, zero}, {ninf, zero}));
    print_d("dist_dmax", Geometry::distance({dmax, zero}, {zero, zero}));
    print_d("dist_dmin", Geometry::distance({dmin, zero}, {zero, zero}));
    print_d("dist_denorm", Geometry::distance({denorm, zero}, {zero, zero}));

    print_d("len_3_4", Point2D{three, four}.length());
    print_d("len_dmax", Point2D{dmax, zero}.length());
    print_d("len_dmin", Point2D{dmin, zero}.length());
    print_d("dto_0_34", Point2D{zero, zero}.distance_to({three, four}));
    print_d("dto_34_12", Point2D{three, four}.distance_to({one, two}));
    print_d("dto_dmax", Point2D{dmax, zero}.distance_to({zero, zero}));
    print_d("dto_dmin", Point2D{dmin, zero}.distance_to({zero, zero}));

    // 2. Geometry::closest_point_on_segment
    const Point2D a{zero, zero};
    const Point2D b{ten, zero};
    const Point2D q{five, ten};
    print_p("cp_interior", Geometry::closest_point_on_segment(q, a, b));
    print_p("cp_before", Geometry::closest_point_on_segment({-one, five}, a, b));
    print_p("cp_after", Geometry::closest_point_on_segment({15.0, five}, a, b));
    print_p("cp_swap", Geometry::closest_point_on_segment(q, b, a));
    print_p("cp_zero_0", Geometry::closest_point_on_segment(q, a, a));
    print_p("cp_zero_34", Geometry::closest_point_on_segment({ten, ten}, {three, four}, {three, four}));
    print_p("cp_env", Geometry::closest_point_on_segment({zero, one}, {-maxc, zero}, {maxc, zero}));

    print_p("cp_dmin_seg", Geometry::closest_point_on_segment({dmin, one}, a, {two * dmin, zero}));
    print_p("cp_denorm_seg", Geometry::closest_point_on_segment({denorm, one}, a, {two * denorm, zero}));

    print_p("cp_nan_ptx", Geometry::closest_point_on_segment({nan, zero}, a, b));
    print_p("cp_nan_pty", Geometry::closest_point_on_segment({zero, nan}, a, b));
    print_p("cp_nan_pt_zeroseg", Geometry::closest_point_on_segment({nan, zero}, a, a));
    print_p("cp_pinf_ptx", Geometry::closest_point_on_segment({pinf, zero}, a, b));
    print_p("cp_ninf_ptx", Geometry::closest_point_on_segment({ninf, zero}, a, b));
    print_p("cp_pinf_pty", Geometry::closest_point_on_segment({zero, pinf}, a, b));
    print_p("cp_ninf_pty", Geometry::closest_point_on_segment({zero, ninf}, a, b));

    print_p("cp_nan_ax", Geometry::closest_point_on_segment(q, {nan, zero}, b));
    print_p("cp_nan_ay", Geometry::closest_point_on_segment(q, {zero, nan}, b));
    print_p("cp_pinf_ax", Geometry::closest_point_on_segment(q, {pinf, zero}, b));
    print_p("cp_ninf_ax", Geometry::closest_point_on_segment(q, {ninf, zero}, b));
    print_p("cp_pinf_ay", Geometry::closest_point_on_segment(q, {zero, pinf}, b));
    print_p("cp_ninf_ay", Geometry::closest_point_on_segment(q, {zero, ninf}, b));

    print_p("cp_nan_bx", Geometry::closest_point_on_segment(q, a, {nan, zero}));
    print_p("cp_nan_by", Geometry::closest_point_on_segment(q, a, {ten, nan}));
    print_p("cp_pinf_bx", Geometry::closest_point_on_segment(q, a, {pinf, zero}));
    print_p("cp_ninf_bx", Geometry::closest_point_on_segment(q, a, {ninf, zero}));
    print_p("cp_pinf_by", Geometry::closest_point_on_segment(q, a, {ten, pinf}));
    print_p("cp_ninf_by", Geometry::closest_point_on_segment(q, a, {ten, ninf}));

    // 3. Geometry::distance_to_segment
    print_d("ds_interior", Geometry::distance_to_segment(q, a, b));
    print_d("ds_before", Geometry::distance_to_segment({-three, four}, a, {four, zero}));
    print_d("ds_on", Geometry::distance_to_segment({five, zero}, a, b));
    print_d("ds_zero", Geometry::distance_to_segment({three, four}, a, a));
    print_d("ds_swap", Geometry::distance_to_segment(q, b, a));

    print_d("ds_nan_ptx", Geometry::distance_to_segment({nan, zero}, a, b));
    print_d("ds_nan_pty", Geometry::distance_to_segment({zero, nan}, a, b));
    print_d("ds_pinf_ptx", Geometry::distance_to_segment({pinf, zero}, a, b));
    print_d("ds_ninf_ptx", Geometry::distance_to_segment({ninf, zero}, a, b));
    print_d("ds_pinf_pty", Geometry::distance_to_segment({zero, pinf}, a, b));
    print_d("ds_ninf_pty", Geometry::distance_to_segment({zero, ninf}, a, b));

    print_d("ds_nan_ax", Geometry::distance_to_segment(q, {nan, zero}, b));
    print_d("ds_nan_ay", Geometry::distance_to_segment(q, {zero, nan}, b));
    print_d("ds_pinf_ax", Geometry::distance_to_segment(q, {pinf, zero}, b));
    print_d("ds_ninf_ax", Geometry::distance_to_segment(q, {ninf, zero}, b));
    print_d("ds_pinf_ay", Geometry::distance_to_segment(q, {zero, pinf}, b));
    print_d("ds_ninf_ay", Geometry::distance_to_segment(q, {zero, ninf}, b));

    print_d("ds_nan_bx", Geometry::distance_to_segment(q, a, {nan, zero}));
    print_d("ds_nan_by", Geometry::distance_to_segment(q, a, {ten, nan}));
    print_d("ds_pinf_bx", Geometry::distance_to_segment(q, a, {pinf, zero}));
    print_d("ds_ninf_bx", Geometry::distance_to_segment(q, a, {ninf, zero}));
    print_d("ds_pinf_by", Geometry::distance_to_segment(q, a, {ten, pinf}));
    print_d("ds_ninf_by", Geometry::distance_to_segment(q, a, {ten, ninf}));

    print_d("ds_dmax", Geometry::distance_to_segment({dmax, zero}, a, {one, zero}));
    print_d("ds_dmin", Geometry::distance_to_segment({dmin, dmin}, a, {one, zero}));
    print_d("ds_sqrt125", Geometry::distance(q, b));
    return 0;
}
