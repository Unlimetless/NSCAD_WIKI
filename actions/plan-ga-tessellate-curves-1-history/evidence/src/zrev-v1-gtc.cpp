#include "nscad/geometry.hpp"
#include "nscad/policy.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <limits>
#include <vector>

using namespace nscad::kernel;

namespace {

void emit_pts(const char* tag, const std::vector<Point2D>& pts) {
    const bool is_empty = pts.empty();
    std::printf("%s n=%zu empty=%s", tag, pts.size(), is_empty ? "true" : "false");
    if (!is_empty) {
        std::printf(" first_x=%.17g first_y=%.17g last_x=%.17g last_y=%.17g",
                    pts.front().x, pts.front().y, pts.back().x, pts.back().y);
        bool all_finite = true;
        for (const Point2D& p : pts) {
            if (!std::isfinite(p.x) || !std::isfinite(p.y)) all_finite = false;
        }
        std::printf(" finite=%s", all_finite ? "true" : "false");
    }
    std::printf("\n");
}

void emit_exact(const char* tag, const std::vector<Point2D>& pts, const Point2D& want_first,
                const Point2D& want_last) {
    const bool front_ok = !pts.empty() && pts.front().exact_equal(want_first);
    const bool back_ok = !pts.empty() && pts.back().exact_equal(want_last);
    std::printf("%s n=%zu front_exact=%s back_exact=%s\n", tag, pts.size(),
                front_ok ? "true" : "false", back_ok ? "true" : "false");
}

void emit_cc(const char* tag, bool ok, const Point2D& i1, const Point2D& i2, int count) {
    std::printf("%s ok=%s count=%d i1x=%.17g i1y=%.17g i2x=%.17g i2y=%.17g\n", tag,
                ok ? "true" : "false", count, i1.x, i1.y, i2.x, i2.y);
}

void emit_arc(const char* tag, const Point2D& p1, const Point2D& p2, double bulge) {
    BulgeArc arc;
    const bool ok = Geometry::bulge_arc(p1, p2, bulge, arc);
    std::printf("%s ok=%s radius=%.17g arc_mid_x=%.17g arc_mid_y=%.17g\n", tag,
                ok ? "true" : "false", arc.radius, arc.midpoint.x, arc.midpoint.y);
}

} // namespace

int main() {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double inf = std::numeric_limits<double>::infinity();
    const double dmax = std::numeric_limits<double>::max();

    std::printf("rv_policy geometric_eps=%.17g chord_error=%.17g max_coord=%.17g dbl_max=%.17g\n",
                policy::GEOMETRIC_EPS, policy::TESSELLATION_CHORD_ERROR, policy::MAX_COORDINATE, dmax);

    // ---------------- tessellate_bulge (rewritten test contract) ----------------
    const Point2D a{0.0, 0.0};
    const Point2D b{10.0, 0.0};

    emit_pts("rv_tb_nan_bulge", Geometry::tessellate_bulge(a, b, nan, 0.01));
    emit_pts("rv_tb_pinf_bulge", Geometry::tessellate_bulge(a, b, inf, 0.01));
    emit_pts("rv_tb_ninf_bulge", Geometry::tessellate_bulge(a, b, -inf, 0.01));
    emit_pts("rv_tb_tol_zero", Geometry::tessellate_bulge(a, b, 1.0, 0.0));
    emit_pts("rv_tb_tol_negative", Geometry::tessellate_bulge(a, b, 1.0, -1.0));
    emit_pts("rv_tb_tol_nan_value", Geometry::tessellate_bulge(a, b, 1.0, nan));
    emit_pts("rv_tb_tol_pinf_value", Geometry::tessellate_bulge(a, b, 1.0, inf));
    emit_pts("rv_tb_tol_ninf_value", Geometry::tessellate_bulge(a, b, 1.0, -inf));
    emit_pts("rv_tb_bulge_1e300", Geometry::tessellate_bulge(a, b, 1e300, 0.01));
    emit_pts("rv_tb_bulge_dbl_max", Geometry::tessellate_bulge(a, b, dmax, 0.01));
    emit_pts("rv_tb_nan_p1x_case", Geometry::tessellate_bulge(Point2D{nan, 0.0}, b, 1.0, 0.01));
    emit_pts("rv_tb_nan_p1y_case", Geometry::tessellate_bulge(Point2D{0.0, nan}, b, 1.0, 0.01));
    emit_pts("rv_tb_nan_p2x_case", Geometry::tessellate_bulge(a, Point2D{nan, 0.0}, 1.0, 0.01));
    emit_pts("rv_tb_nan_p2y_case", Geometry::tessellate_bulge(a, Point2D{10.0, nan}, 1.0, 0.01));
    emit_pts("rv_tb_pinf_p1x_case", Geometry::tessellate_bulge(Point2D{inf, 0.0}, b, 1.0, 0.01));
    emit_pts("rv_tb_ninf_p1x_case", Geometry::tessellate_bulge(Point2D{-inf, 0.0}, b, 1.0, 0.01));
    emit_pts("rv_tb_pinf_p2y_case", Geometry::tessellate_bulge(a, Point2D{10.0, inf}, 1.0, 0.01));
    emit_pts("rv_tb_ninf_p2y_case", Geometry::tessellate_bulge(a, Point2D{10.0, -inf}, 1.0, 0.01));
    emit_pts("rv_tb_dbl_max_p2x_case", Geometry::tessellate_bulge(a, Point2D{dmax, 0.0}, 1.0, 0.01));

    const auto straight = Geometry::tessellate_bulge(a, b, 0.0, 0.01);
    emit_pts("rv_tb_straight", straight);
    emit_exact("rv_tb_straight_exact", straight, a, b);
    const Point2D sd1{0.0, 0.0};
    const Point2D sd2{1e-6, 0.0};
    const auto short_deg = Geometry::tessellate_bulge(sd1, sd2, 3.0, 0.01);
    emit_pts("rv_tb_short_degenerate", short_deg);
    emit_exact("rv_tb_short_degenerate_exact", short_deg, sd1, sd2);
    const auto arc_semi = Geometry::tessellate_bulge(a, b, 1.0, 0.01);
    emit_pts("rv_tb_arc_semicircle", arc_semi);
    emit_exact("rv_tb_arc_semicircle_exact", arc_semi, a, b);

    // plan Q2 pins
    emit_pts("rv_tb_sagitta_at_eps", Geometry::tessellate_bulge(Point2D{0.0, 0.0}, Point2D{2.0, 0.0}, 1e-6, 0.01));
    emit_pts("rv_tb_sagitta_above_eps", Geometry::tessellate_bulge(Point2D{0.0, 0.0}, Point2D{2.0, 0.0}, 2e-6, 0.01));
    emit_pts("rv_tb_chord_below_eps", Geometry::tessellate_bulge(Point2D{0.0, 0.0}, Point2D{1e-7, 0.0}, 3.0, 0.01));
    emit_pts("rv_tb_chord_above_eps", Geometry::tessellate_bulge(Point2D{0.0, 0.0}, Point2D{1e-5, 0.0}, 3.0, 0.01));
    emit_pts("rv_tb_unit_semicircle", Geometry::tessellate_bulge(Point2D{0.0, 0.0}, Point2D{2.0, 0.0}, 1.0, 0.01));
    emit_pts("rv_tb_bulge_1e15_chord_1", Geometry::tessellate_bulge(Point2D{0.0, 0.0}, Point2D{1.0, 0.0}, 1e15, 1e-9));
    emit_pts("rv_tb_envelope_semicircle",
             Geometry::tessellate_bulge(Point2D{-100000000.0, 0.0}, Point2D{100000000.0, 0.0}, 1.0, 0.01));
    emit_pts("rv_tb_same_point_dbl_max",
             Geometry::tessellate_bulge(Point2D{1.5e308, 0.0}, Point2D{1.5e308, 0.0}, 0.0, 0.01));
    emit_pts("rv_tb_opposite_1e308",
             Geometry::tessellate_bulge(Point2D{-1.5e308, 0.0}, Point2D{1.5e308, 0.0}, 1.0, 0.01));

    // bulge_arc measurements for the oracle (unchanged helper, consumed by tessellate_bulge)
    emit_arc("rv_arc_unit_semicircle", Point2D{0.0, 0.0}, Point2D{2.0, 0.0}, 1.0);
    emit_arc("rv_arc_envelope_semicircle", Point2D{-100000000.0, 0.0}, Point2D{100000000.0, 0.0}, 1.0);

    // ---------------- tessellate_polyline (appended test contract) ----------------
    const std::vector<Point2D> open{{0.0, 0.0}, {2.0, 0.0}};
    const std::vector<Point2D> square{{0.0, 0.0}, {2.0, 0.0}, {2.0, 2.0}, {0.0, 2.0}};

    emit_pts("rv_tp_nan_p0_case",
             Geometry::tessellate_polyline(std::vector<Point2D>{{nan, 0.0}, {2.0, 0.0}}, std::vector<double>{1.0}, false, 0.01));
    emit_pts("rv_tp_nan_p1_case",
             Geometry::tessellate_polyline(std::vector<Point2D>{{0.0, 0.0}, {nan, 0.0}}, std::vector<double>{1.0}, false, 0.01));
    emit_pts("rv_tp_pinf_p0_case",
             Geometry::tessellate_polyline(std::vector<Point2D>{{inf, 0.0}, {2.0, 0.0}}, std::vector<double>{1.0}, false, 0.01));
    emit_pts("rv_tp_ninf_p0_case",
             Geometry::tessellate_polyline(std::vector<Point2D>{{-inf, 0.0}, {2.0, 0.0}}, std::vector<double>{1.0}, false, 0.01));
    emit_pts("rv_tp_nan_bulge", Geometry::tessellate_polyline(open, std::vector<double>{nan}, false, 0.01));
    emit_pts("rv_tp_pinf_bulge", Geometry::tessellate_polyline(open, std::vector<double>{inf}, false, 0.01));
    emit_pts("rv_tp_ninf_bulge", Geometry::tessellate_polyline(open, std::vector<double>{-inf}, false, 0.01));
    emit_pts("rv_tp_excess_nan_bulge", Geometry::tessellate_polyline(open, std::vector<double>{1.0, 0.0, nan}, false, 0.01));
    emit_pts("rv_tp_excess_pinf_bulge", Geometry::tessellate_polyline(open, std::vector<double>{1.0, 0.0, inf}, false, 0.01));
    emit_pts("rv_tp_excess_ninf_bulge", Geometry::tessellate_polyline(open, std::vector<double>{1.0, 0.0, -inf}, false, 0.01));
    emit_pts("rv_tp_square_excess_nan_bulge",
             Geometry::tessellate_polyline(square, std::vector<double>{1.0, 0.0, 0.0, 0.0, nan}, true, 0.01));
    emit_pts("rv_tp_tol_zero", Geometry::tessellate_polyline(open, std::vector<double>{1.0}, false, 0.0));
    emit_pts("rv_tp_tol_nan_value", Geometry::tessellate_polyline(open, std::vector<double>{1.0}, false, nan));
    emit_pts("rv_tp_one_point_nan_case",
             Geometry::tessellate_polyline(std::vector<Point2D>{{nan, 4.0}}, std::vector<double>{}, false, 1.0));
    emit_pts("rv_tp_dbl_max_p2_case",
             Geometry::tessellate_polyline(std::vector<Point2D>{{0.0, 0.0}, {dmax, 0.0}}, std::vector<double>{1.0}, false, 0.01));
    emit_pts("rv_tp_bulge_1e300", Geometry::tessellate_polyline(open, std::vector<double>{1e300}, false, 0.01));

    emit_pts("rv_tp_straight_square", Geometry::tessellate_polyline(square, std::vector<double>{}, true, 0.01));
    emit_pts("rv_tp_short_degenerate",
             Geometry::tessellate_polyline(std::vector<Point2D>{{0.0, 0.0}, {1e-6, 0.0}}, std::vector<double>{3.0}, false, 0.01));
    emit_pts("rv_tp_square_semicircle",
             Geometry::tessellate_polyline(square, std::vector<double>{1.0, 0.0, 0.0, 0.0}, true, 0.01));
    emit_pts("rv_tp_one_point_finite",
             Geometry::tessellate_polyline(std::vector<Point2D>{{3.0, 4.0}}, std::vector<double>{}, false, 1.0));
    emit_pts("rv_tp_empty_span", Geometry::tessellate_polyline(std::vector<Point2D>{}, std::vector<double>{}, false, 1.0));
    emit_pts("rv_tp_envelope",
             Geometry::tessellate_polyline(std::vector<Point2D>{{-100000000.0, 0.0}, {100000000.0, 0.0}},
                                           std::vector<double>{1.0}, false, 0.01));

    // ---------------- intersect_circle_circle (appended test contract) ----------------
    {
        Point2D i1{7.0, 7.0};
        Point2D i2{8.0, 8.0};
        int count = 9;
        const bool ok = Geometry::intersect_circle_circle(Point2D{0.0, 0.0}, dmax, Point2D{1.0, 0.0}, dmax, i1, i2, count);
        std::printf("rv_cc_dbl_max_radii r1=%.17g r2=%.17g ", dmax, dmax);
        emit_cc("rv_cc_dbl_max_radii_result", ok, i1, i2, count);
    }
    {
        Point2D i1{7.0, 7.0};
        Point2D i2{8.0, 8.0};
        int count = 9;
        const bool ok = Geometry::intersect_circle_circle(Point2D{nan, 0.0}, 1.0, Point2D{1.0, 0.0}, 1.0, i1, i2, count);
        emit_cc("rv_cc_nan_center", ok, i1, i2, count);
    }
    {
        Point2D i1{7.0, 7.0};
        Point2D i2{8.0, 8.0};
        int count = 9;
        const bool ok = Geometry::intersect_circle_circle(Point2D{inf, 0.0}, 1.0, Point2D{1.0, 0.0}, 1.0, i1, i2, count);
        emit_cc("rv_cc_pinf_center", ok, i1, i2, count);
    }
    {
        Point2D i1{0.0, 0.0};
        Point2D i2{0.0, 0.0};
        int count = 0;
        const bool ok = Geometry::intersect_circle_circle(Point2D{0.0, 0.0}, 1.0, Point2D{1.0, 0.0}, 1.0, i1, i2, count);
        std::printf("rv_cc_pair left_x=%.17g left_y=%.17g right_x=%.17g right_y=%.17g\n", i1.x, i1.y, i2.x, i2.y);
        emit_cc("rv_cc_two_hits", ok, i1, i2, count);
    }
    {
        Point2D i1{7.0, 7.0};
        Point2D i2{8.0, 8.0};
        int count = 9;
        const bool ok = Geometry::intersect_circle_circle(Point2D{0.0, 0.0}, 1.0, Point2D{2.0, 0.0}, 1.0, i1, i2, count);
        emit_cc("rv_cc_touch_one_hit", ok, i1, i2, count);
    }
    {
        Point2D i1{7.0, 7.0};
        Point2D i2{8.0, 8.0};
        int count = 9;
        const bool ok = Geometry::intersect_circle_circle(Point2D{0.0, 0.0}, 1.0, Point2D{4.0, 0.0}, 1.0, i1, i2, count);
        emit_cc("rv_cc_miss_preserved", ok, i1, i2, count);
    }
    {
        Point2D i1{7.0, 7.0};
        Point2D i2{8.0, 8.0};
        int count = 9;
        const bool ok = Geometry::intersect_circle_circle(Point2D{-100000000.0, 0.0}, 100000000.0,
                                                         Point2D{100000000.0, 0.0}, 100000000.0, i1, i2, count);
        std::printf("rv_cc_envelope_touch left_x=%.17g left_y=%.17g\n", i1.x, i1.y);
        emit_cc("rv_cc_envelope_touch_result", ok, i1, i2, count);
    }
    // GEOMETRIC_EPS threshold straddle: half hit distance h and centre distance
    {
        const Point2D c1{0.0, 0.0};
        const Point2D c2_below{2.0 - 1e-13, 0.0};
        const double dist = (c2_below - c1).length();
        const double aa = (1.0 * 1.0 - 1.0 * 1.0 + dist * dist) / (2.0 * dist);
        const double hh = std::sqrt(std::max(0.0, 1.0 * 1.0 - aa * aa));
        Point2D i1{7.0, 7.0};
        Point2D i2{8.0, 8.0};
        int count = 9;
        const bool ok = Geometry::intersect_circle_circle(c1, 1.0, c2_below, 1.0, i1, i2, count);
        std::printf("rv_cc_straddle_below h=%.17g two_h=%.17g eps=%.17g\n", hh, 2.0 * hh, policy::GEOMETRIC_EPS);
        emit_cc("rv_cc_straddle_below_result", ok, i1, i2, count);
    }
    {
        const Point2D c1{0.0, 0.0};
        const Point2D c2_above{2.0 - 1e-11, 0.0};
        const double dist = (c2_above - c1).length();
        const double aa = (1.0 * 1.0 - 1.0 * 1.0 + dist * dist) / (2.0 * dist);
        const double hh = std::sqrt(std::max(0.0, 1.0 * 1.0 - aa * aa));
        Point2D i1{7.0, 7.0};
        Point2D i2{8.0, 8.0};
        int count = 9;
        const bool ok = Geometry::intersect_circle_circle(c1, 1.0, c2_above, 1.0, i1, i2, count);
        std::printf("rv_cc_straddle_above h=%.17g two_h=%.17g eps=%.17g\n", hh, 2.0 * hh, policy::GEOMETRIC_EPS);
        emit_cc("rv_cc_straddle_above_result", ok, i1, i2, count);
    }
    {
        Point2D i1{7.0, 7.0};
        Point2D i2{8.0, 8.0};
        int count = 9;
        const bool ok = Geometry::intersect_circle_circle(Point2D{0.0, 0.0}, 1.0, Point2D{5e-7, 0.0}, 1.0, i1, i2, count);
        std::printf("rv_cc_dist_below_eps len=%.17g eps=%.17g\n", 5e-7, policy::GEOMETRIC_EPS);
        emit_cc("rv_cc_dist_below_eps_result", ok, i1, i2, count);
    }
    {
        Point2D i1{7.0, 7.0};
        Point2D i2{8.0, 8.0};
        int count = 9;
        const bool ok = Geometry::intersect_circle_circle(Point2D{0.0, 0.0}, 1.0, Point2D{2e-6, 0.0}, 1.0, i1, i2, count);
        std::printf("rv_cc_dist_above_eps len=%.17g eps=%.17g\n", 2e-6, policy::GEOMETRIC_EPS);
        emit_cc("rv_cc_dist_above_eps_result", ok, i1, i2, count);
    }

    return 0;
}
