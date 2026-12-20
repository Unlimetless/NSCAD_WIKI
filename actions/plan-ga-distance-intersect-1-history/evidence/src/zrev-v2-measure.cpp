#include "nscad/geometry.hpp"
#include "nscad/policy.hpp"
#include <cmath>
#include <cstdio>
#include <limits>

using namespace nscad::kernel;

namespace {
double load_v(double x) noexcept {
    volatile double v = x;
    return v;
}

void report_scalar(const char* tag, double val) {
    std::printf("%s %.17g fin=%d nan=%d inf=%d\n",
                tag, val,
                std::isfinite(val) ? 1 : 0,
                std::isnan(val) ? 1 : 0,
                std::isinf(val) ? 1 : 0);
}

void report_pt(const char* tag, const Point2D& p) {
    std::printf("%s x=%.17g y=%.17g xfin=%d yfin=%d xnan=%d ynan=%d\n",
                tag, p.x, p.y,
                std::isfinite(p.x) ? 1 : 0,
                std::isfinite(p.y) ? 1 : 0,
                std::isnan(p.x) ? 1 : 0,
                std::isnan(p.y) ? 1 : 0);
}
} // namespace

int main() {
    const double qnan = load_v(std::numeric_limits<double>::quiet_NaN());
    const double pinf = load_v(std::numeric_limits<double>::infinity());
    const double ninf = load_v(-std::numeric_limits<double>::infinity());
    const double dmax = load_v(std::numeric_limits<double>::max());
    const double dmin = load_v(std::numeric_limits<double>::min());
    const double dden = load_v(std::numeric_limits<double>::denorm_min());

    // Distance envelope and non-finite checks
    report_scalar("dist_3_4", Geometry::distance({0.0, 0.0}, {3.0, 4.0}));
    report_scalar("dist_swap", Geometry::distance({3.0, 4.0}, {0.0, 0.0}));
    report_scalar("dist_1e8", Geometry::distance({0.0, 0.0}, {1e8, 0.0}));
    report_scalar("dist_span", Geometry::distance({-1e8, 0.0}, {1e8, 0.0}));
    report_scalar("dist_diag", Geometry::distance({-1e8, -1e8}, {1e8, 1e8}));
    report_scalar("dist_nan_x", Geometry::distance({qnan, 0.0}, {0.0, 0.0}));
    report_scalar("dist_nan_y", Geometry::distance({0.0, qnan}, {0.0, 0.0}));
    report_scalar("dist_pinf_fin", Geometry::distance({pinf, 0.0}, {0.0, 0.0}));
    report_scalar("dist_ninf_fin", Geometry::distance({ninf, 0.0}, {0.0, 0.0}));
    report_scalar("dist_pinf_pinf", Geometry::distance({pinf, 0.0}, {pinf, 0.0}));
    report_scalar("dist_ninf_ninf", Geometry::distance({ninf, 0.0}, {ninf, 0.0}));
    report_scalar("dist_dmax", Geometry::distance({dmax, 0.0}, {0.0, 0.0}));
    report_scalar("dist_dmin", Geometry::distance({dmin, 0.0}, {0.0, 0.0}));
    report_scalar("dist_dden", Geometry::distance({dden, 0.0}, {0.0, 0.0}));

    // Point2D::length and distance_to
    report_scalar("len_3_4", Point2D{3.0, 4.0}.length());
    report_scalar("len_dmax", Point2D{dmax, 0.0}.length());
    report_scalar("len_dmin", Point2D{dmin, 0.0}.length());
    report_scalar("dto_34_12", Point2D{3.0, 4.0}.distance_to({1.0, 2.0}));
    report_scalar("dto_dmax", Point2D{dmax, 0.0}.distance_to({0.0, 0.0}));
    report_scalar("dto_dmin", Point2D{dmin, 0.0}.distance_to({0.0, 0.0}));

    // Overflow and underflow thresholds
    const double v1e154 = load_v(1e154);
    const double v1p34e154 = load_v(1.34e154);
    const double v1p35e154 = load_v(1.35e154);
    const double v1p4e154 = load_v(1.4e154);
    report_scalar("sq_dmin", dmin * dmin);
    report_scalar("sqrt_dmin", std::sqrt(dmin));
    report_scalar("sqrt_dmax", std::sqrt(dmax));
    report_scalar("sqrt_dmax_half", std::sqrt(dmax * 0.5));
    report_scalar("sq_1e154", v1e154 * v1e154);
    report_scalar("sq_1p34e154", v1p34e154 * v1p34e154);
    report_scalar("sq_1p35e154", v1p35e154 * v1p35e154);
    report_scalar("sq_1p4e154", v1p4e154 * v1p4e154);
    report_scalar("dist_1p35e154_axis", Geometry::distance({v1p35e154, 0.0}, {0.0, 0.0}));
    report_scalar("dist_1e154_diag", Geometry::distance({v1e154, v1e154}, {0.0, 0.0}));
    report_scalar("nan_le_eps", (qnan <= policy::GEOMETRIC_EPS) ? 1.0 : 0.0);
    report_scalar("nan_lt_need", (qnan < 1.0) ? 1.0 : 0.0);

    // closest_point_on_segment finite, non-finite, zero-length, scale-end
    const Point2D a{0.0, 0.0};
    const Point2D b{10.0, 0.0};
    const Point2D q{5.0, 10.0};
    report_pt("cp_interior", Geometry::closest_point_on_segment(q, a, b));
    report_pt("cp_before", Geometry::closest_point_on_segment({-1.0, 5.0}, a, b));
    report_pt("cp_after", Geometry::closest_point_on_segment({15.0, 2.0}, a, b));
    report_pt("cp_swap", Geometry::closest_point_on_segment(q, b, a));
    report_pt("cp_zero_00", Geometry::closest_point_on_segment(q, a, a));
    report_pt("cp_zero_34", Geometry::closest_point_on_segment({10.0, 10.0}, {3.0, 4.0}, {3.0, 4.0}));
    report_pt("cp_env", Geometry::closest_point_on_segment({0.0, 1.0}, {-1e8, 0.0}, {1e8, 0.0}));
    report_pt("cp_nan_ptx", Geometry::closest_point_on_segment({qnan, 0.0}, a, b));
    report_pt("cp_nan_pty", Geometry::closest_point_on_segment({0.0, qnan}, a, b));
    report_pt("cp_inf_ptx", Geometry::closest_point_on_segment({pinf, 0.0}, a, b));
    report_pt("cp_ninf_ptx", Geometry::closest_point_on_segment({ninf, 0.0}, a, b));
    report_pt("cp_inf_pty", Geometry::closest_point_on_segment({0.0, pinf}, a, b));
    report_pt("cp_ninf_pty", Geometry::closest_point_on_segment({0.0, ninf}, a, b));
    report_pt("cp_inf_ax", Geometry::closest_point_on_segment(q, {pinf, 0.0}, b));
    report_pt("cp_ninf_ax", Geometry::closest_point_on_segment(q, {ninf, 0.0}, b));
    report_pt("cp_inf_ay", Geometry::closest_point_on_segment(q, {0.0, pinf}, b));
    report_pt("cp_ninf_ay", Geometry::closest_point_on_segment(q, {0.0, ninf}, b));
    report_pt("cp_inf_bx", Geometry::closest_point_on_segment(q, a, {pinf, 0.0}));
    report_pt("cp_ninf_bx", Geometry::closest_point_on_segment(q, a, {ninf, 0.0}));
    report_pt("cp_inf_by", Geometry::closest_point_on_segment(q, a, {10.0, pinf}));
    report_pt("cp_ninf_by", Geometry::closest_point_on_segment(q, a, {10.0, ninf}));
    report_pt("cp_nan_ax", Geometry::closest_point_on_segment(q, {qnan, 0.0}, b));
    report_pt("cp_nan_ay", Geometry::closest_point_on_segment(q, {0.0, qnan}, b));
    report_pt("cp_nan_bx", Geometry::closest_point_on_segment(q, a, {qnan, 0.0}));
    report_pt("cp_nan_by", Geometry::closest_point_on_segment(q, a, {10.0, qnan}));
    report_pt("cp_nan_ptx_zseg", Geometry::closest_point_on_segment({qnan, 0.0}, a, a));
    report_pt("cp_nan_pty_zseg", Geometry::closest_point_on_segment({0.0, qnan}, a, a));
    report_pt("cp_inf_ptx_zseg", Geometry::closest_point_on_segment({pinf, 0.0}, a, a));
    report_pt("cp_ninf_ptx_zseg", Geometry::closest_point_on_segment({ninf, 0.0}, a, a));
    report_pt("cp_dmin_seg", Geometry::closest_point_on_segment({dmin, 1.0}, {0.0, 0.0}, {2.0 * dmin, 0.0}));
    report_pt("cp_dden_seg", Geometry::closest_point_on_segment({dden, 1.0}, {0.0, 0.0}, {2.0 * dden, 0.0}));

    // distance_to_segment finite, non-finite, scale-end
    report_scalar("ds_interior", Geometry::distance_to_segment(q, a, b));
    report_scalar("ds_before", Geometry::distance_to_segment({-3.0, 4.0}, {0.0, 0.0}, {4.0, 0.0}));
    report_scalar("ds_on", Geometry::distance_to_segment({5.0, 0.0}, a, b));
    report_scalar("ds_zero", Geometry::distance_to_segment({3.0, 4.0}, a, a));
    report_scalar("ds_swap", Geometry::distance_to_segment(q, b, a));
    report_scalar("ds_nan_ptx", Geometry::distance_to_segment({qnan, 0.0}, a, b));
    report_scalar("ds_nan_pty", Geometry::distance_to_segment({0.0, qnan}, a, b));
    report_scalar("ds_inf_ptx", Geometry::distance_to_segment({pinf, 0.0}, a, b));
    report_scalar("ds_inf_pty", Geometry::distance_to_segment({0.0, pinf}, a, b));
    report_scalar("ds_ninf_ptx", Geometry::distance_to_segment({ninf, 0.0}, a, b));
    report_scalar("ds_ninf_pty", Geometry::distance_to_segment({0.0, ninf}, a, b));
    report_scalar("ds_inf_ax", Geometry::distance_to_segment(q, {pinf, 0.0}, b));
    report_scalar("ds_ninf_ax", Geometry::distance_to_segment(q, {ninf, 0.0}, b));
    report_scalar("ds_inf_ay", Geometry::distance_to_segment(q, {0.0, pinf}, b));
    report_scalar("ds_ninf_ay", Geometry::distance_to_segment(q, {0.0, ninf}, b));
    report_scalar("ds_inf_bx", Geometry::distance_to_segment(q, a, {pinf, 0.0}));
    report_scalar("ds_ninf_bx", Geometry::distance_to_segment(q, a, {ninf, 0.0}));
    report_scalar("ds_inf_by", Geometry::distance_to_segment(q, a, {10.0, pinf}));
    report_scalar("ds_ninf_by", Geometry::distance_to_segment(q, a, {10.0, ninf}));
    report_scalar("ds_nan_ax", Geometry::distance_to_segment(q, {qnan, 0.0}, b));
    report_scalar("ds_nan_ay", Geometry::distance_to_segment(q, {0.0, qnan}, b));
    report_scalar("ds_nan_bx", Geometry::distance_to_segment(q, a, {qnan, 0.0}));
    report_scalar("ds_nan_by", Geometry::distance_to_segment(q, a, {10.0, qnan}));
    report_scalar("ds_dmax", Geometry::distance_to_segment({dmax, 0.0}, {0.0, 0.0}, {1.0, 0.0}));
    report_scalar("ds_dmin", Geometry::distance_to_segment({dmin, dmin}, {0.0, 0.0}, {1.0, 0.0}));
    report_scalar("ds_sqrt125", Geometry::distance({5.0, 10.0}, {0.0, 0.0}));
    return 0;
}
