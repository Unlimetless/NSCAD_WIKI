// Sibling comparison probe for ga-distance-intersect.
// Command: python3 scripts/run_probe.py --driver this --evidence-dir ... --name sib_ga
#include "nscad/geometry.hpp"
#include "nscad/policy.hpp"
#include "internal/polygon_boolean_internal.hpp"

#include <cmath>
#include <cstdio>
#include <limits>

using nscad::kernel::Geometry;
using nscad::kernel::Point2D;
using nscad::kernel::internal::closest_on_segment;
using nscad::kernel::policy::GEOMETRIC_EPS;
using nscad::kernel::policy::MIN_LEN_SQ;
using nscad::kernel::policy::PARALLEL_REL_TOL;

static double vol(double x) {
    volatile double v = x;
    return v;
}

static Point2D P(double x, double y) { return Point2D{vol(x), vol(y)}; }

static double qnan() { return std::numeric_limits<double>::quiet_NaN(); }
static double pinf() { return std::numeric_limits<double>::infinity(); }
static double ninf() { return -std::numeric_limits<double>::infinity(); }

static int fin_pt(Point2D p) {
    return (std::isfinite(p.x) && std::isfinite(p.y)) ? 1 : 0;
}

static void line(const char* tag, double v) {
    std::printf("%s %.17g finite=%d\n", tag, v, std::isfinite(v) ? 1 : 0);
}

static void pt(const char* tag, Point2D p) {
    std::printf("%s x=%.17g y=%.17g finite=%d\n", tag, p.x, p.y, fin_pt(p));
}

int main() {
    const Point2D nanp{vol(qnan()), vol(0.0)};
    const Point2D infp{vol(pinf()), vol(0.0)};
    const Point2D ninfp{vol(ninf()), vol(0.0)};
    const Point2D z{vol(0.0), vol(0.0)};
    const Point2D nz{vol(-0.0), vol(-0.0)};

    // --- F01 observed through intersect siblings (finite_pt is file-local) ---
    {
        Point2D out{vol(9.0), vol(8.0)};
        const bool ok_nan = Geometry::intersect_lines(nanp, P(1, 0), P(0, 1), P(1, 1), out);
        std::printf("F01_via_lines_nan ok=%d out_x=%.17g out_y=%.17g\n", ok_nan ? 1 : 0, out.x, out.y);
        out = Point2D{vol(9.0), vol(8.0)};
        const bool ok_inf = Geometry::intersect_lines(infp, P(1, 0), P(0, 1), P(1, 1), out);
        std::printf("F01_via_lines_inf ok=%d out_x=%.17g out_y=%.17g\n", ok_inf ? 1 : 0, out.x, out.y);
        out = Point2D{vol(9.0), vol(8.0)};
        const bool ok_ninf = Geometry::intersect_segments(ninfp, P(1, 0), P(0, -1), P(0, 1), out);
        std::printf("F01_via_segs_ninf ok=%d out_x=%.17g out_y=%.17g\n", ok_ninf ? 1 : 0, out.x, out.y);
        out = Point2D{vol(9.0), vol(8.0)};
        const bool ok_fin = Geometry::intersect_lines(P(0, 0), P(2, 0), P(1, -1), P(1, 1), out);
        std::printf("F01_via_lines_finite ok=%d out_x=%.17g out_y=%.17g\n", ok_fin ? 1 : 0, out.x, out.y);
        out = Point2D{vol(9.0), vol(8.0)};
        const bool ok_sz = Geometry::intersect_segments(nanp, P(1, 0), P(0, -1), P(0, 1), out);
        std::printf("F01_via_segs_nan ok=%d out_x=%.17g out_y=%.17g\n", ok_sz ? 1 : 0, out.x, out.y);
    }

    // --- F02 distance vs Point2D::distance_to vs distance_to_segment ---
    {
        const Point2D a = P(0, 0);
        const Point2D b = P(3, 4);
        line("F02_distance_3_4", Geometry::distance(a, b));
        line("F02_distance_to_3_4", a.distance_to(b));
        line("F02_distance_swap", Geometry::distance(b, a));
        line("F02_distance_nan", Geometry::distance(nanp, b));
        line("F02_distance_inf", Geometry::distance(infp, b));
        line("F02_distance_signed0", Geometry::distance(z, nz));
        line("F02_distance_neg", Geometry::distance(P(-3, -4), P(0, 0)));
        line("F02_distance_1e8", Geometry::distance(P(1e8, 0), P(-1e8, 0)));
        line("F04_on_point_equals_distance", Geometry::distance_to_segment(P(3, 4), P(3, 4), P(3, 4)));
    }

    // --- F03 closest vs internal::closest_on_segment ---
    {
        const Point2D a = P(0, 0);
        const Point2D b = P(10, 0);
        pt("F03_mid", Geometry::closest_point_on_segment(P(4, 3), a, b));
        pt("F03_helper_mid", closest_on_segment(P(4, 3), a, b));
        pt("F03_before", Geometry::closest_point_on_segment(P(-2, 1), a, b));
        pt("F03_helper_before", closest_on_segment(P(-2, 1), a, b));
        pt("F03_after", Geometry::closest_point_on_segment(P(12, -1), a, b));
        pt("F03_helper_after", closest_on_segment(P(12, -1), a, b));
        pt("F03_swap_ends", Geometry::closest_point_on_segment(P(4, 3), b, a));
        pt("F03_zero_len", Geometry::closest_point_on_segment(P(5, 5), P(1, 1), P(1, 1)));
        pt("F03_helper_zero_len", closest_on_segment(P(5, 5), P(1, 1), P(1, 1)));
        pt("F03_nan_pt", Geometry::closest_point_on_segment(nanp, a, b));
        pt("F03_helper_nan_pt", closest_on_segment(nanp, a, b));
        pt("F03_nan_seg", Geometry::closest_point_on_segment(P(1, 1), nanp, b));
        pt("F03_helper_nan_seg", closest_on_segment(P(1, 1), nanp, b));
        pt("F03_inf_seg", Geometry::closest_point_on_segment(P(1, 1), infp, b));
        pt("F03_helper_inf_seg", closest_on_segment(P(1, 1), infp, b));
        // length 1e-7 m: below GEOMETRIC_EPS, above 0; MIN_LEN_SQ = 1e-12 so len_sq = 1e-14
        const Point2D tiny_b = P(1e-7, 0);
        pt("F03_tiny_seg", Geometry::closest_point_on_segment(P(0, 1), z, tiny_b));
        pt("F03_helper_tiny_seg", closest_on_segment(P(0, 1), z, tiny_b));
        line("F03_tiny_len_sq", tiny_b.x * tiny_b.x);
        line("F03_MIN_LEN_SQ", MIN_LEN_SQ);
        line("F03_GEOMETRIC_EPS", GEOMETRIC_EPS);
        pt("F03_signed0_seg", Geometry::closest_point_on_segment(P(1, 1), z, nz));
        pt("F03_helper_signed0_seg", closest_on_segment(P(1, 1), z, nz));
        pt("F03_vert_axis", Geometry::closest_point_on_segment(P(3, 4), P(0, 0), P(0, 10)));
        pt("F03_helper_vert_axis", closest_on_segment(P(3, 4), P(0, 0), P(0, 10)));
    }

    // --- F04 distance_to_segment vs distance(pt, closest) ---
    {
        const Point2D a = P(0, 0);
        const Point2D b = P(10, 0);
        const Point2D q = P(4, 3);
        const Point2D c = Geometry::closest_point_on_segment(q, a, b);
        line("F04_dist_seg", Geometry::distance_to_segment(q, a, b));
        line("F04_dist_of_closest", Geometry::distance(q, c));
        line("F04_swap_ends", Geometry::distance_to_segment(q, b, a));
        line("F04_nan_pt", Geometry::distance_to_segment(nanp, a, b));
        line("F04_nan_seg", Geometry::distance_to_segment(q, nanp, b));
        line("F04_inf_pt", Geometry::distance_to_segment(infp, a, b));
        line("F04_zero_len", Geometry::distance_to_segment(P(3, 4), P(0, 0), P(0, 0)));
        line("F04_on_seg", Geometry::distance_to_segment(P(4, 0), a, b));
    }

    // --- F05 vs F06: finite, parallel, crossing, output on failure ---
    {
        Point2D o5{vol(7.0), vol(6.0)};
        Point2D o6{vol(7.0), vol(6.0)};
        const bool l_cross = Geometry::intersect_lines(P(0, 0), P(2, 0), P(1, -1), P(1, 1), o5);
        const bool s_cross = Geometry::intersect_segments(P(0, 0), P(2, 0), P(1, -1), P(1, 1), o6);
        std::printf("F05_cross ok=%d x=%.17g y=%.17g\n", l_cross ? 1 : 0, o5.x, o5.y);
        std::printf("F06_cross ok=%d x=%.17g y=%.17g\n", s_cross ? 1 : 0, o6.x, o6.y);

        o5 = Point2D{vol(7.0), vol(6.0)};
        o6 = Point2D{vol(7.0), vol(6.0)};
        const bool l_par = Geometry::intersect_lines(P(0, 0), P(2, 0), P(0, 1), P(2, 1), o5);
        const bool s_par = Geometry::intersect_segments(P(0, 0), P(2, 0), P(0, 1), P(2, 1), o6);
        std::printf("F05_parallel ok=%d out_x=%.17g out_y=%.17g\n", l_par ? 1 : 0, o5.x, o5.y);
        std::printf("F06_parallel ok=%d out_x=%.17g out_y=%.17g\n", s_par ? 1 : 0, o6.x, o6.y);

        o5 = Point2D{vol(7.0), vol(6.0)};
        o6 = Point2D{vol(7.0), vol(6.0)};
        const bool l_out = Geometry::intersect_lines(P(0, 0), P(1, 0), P(2, -1), P(2, 1), o5);
        const bool s_out = Geometry::intersect_segments(P(0, 0), P(1, 0), P(2, -1), P(2, 1), o6);
        std::printf("F05_extend ok=%d x=%.17g y=%.17g\n", l_out ? 1 : 0, o5.x, o5.y);
        std::printf("F06_outside ok=%d out_x=%.17g out_y=%.17g\n", s_out ? 1 : 0, o6.x, o6.y);

        o5 = Point2D{vol(7.0), vol(6.0)};
        const bool l_nan = Geometry::intersect_lines(nanp, P(2, 0), P(1, -1), P(1, 1), o5);
        std::printf("F05_nan ok=%d out_x=%.17g out_y=%.17g\n", l_nan ? 1 : 0, o5.x, o5.y);
        o6 = Point2D{vol(7.0), vol(6.0)};
        const bool s_nan = Geometry::intersect_segments(nanp, P(2, 0), P(1, -1), P(1, 1), o6);
        std::printf("F06_nan ok=%d out_x=%.17g out_y=%.17g\n", s_nan ? 1 : 0, o6.x, o6.y);

        o5 = Point2D{vol(7.0), vol(6.0)};
        const bool l_inf = Geometry::intersect_lines(infp, P(2, 0), P(1, -1), P(1, 1), o5);
        std::printf("F05_inf ok=%d out_x=%.17g out_y=%.17g\n", l_inf ? 1 : 0, o5.x, o5.y);
        o6 = Point2D{vol(7.0), vol(6.0)};
        const bool s_inf = Geometry::intersect_segments(infp, P(2, 0), P(1, -1), P(1, 1), o6);
        std::printf("F06_inf ok=%d out_x=%.17g out_y=%.17g\n", s_inf ? 1 : 0, o6.x, o6.y);

        // swap line order
        o5 = Point2D{vol(7.0), vol(6.0)};
        o6 = Point2D{vol(7.0), vol(6.0)};
        const bool l_swap = Geometry::intersect_lines(P(1, -1), P(1, 1), P(0, 0), P(2, 0), o5);
        const bool s_swap = Geometry::intersect_segments(P(1, -1), P(1, 1), P(0, 0), P(2, 0), o6);
        std::printf("F05_swap ok=%d x=%.17g y=%.17g\n", l_swap ? 1 : 0, o5.x, o5.y);
        std::printf("F06_swap ok=%d x=%.17g y=%.17g\n", s_swap ? 1 : 0, o6.x, o6.y);

        // reverse first segment direction
        o6 = Point2D{vol(7.0), vol(6.0)};
        const bool s_rev = Geometry::intersect_segments(P(2, 0), P(0, 0), P(1, -1), P(1, 1), o6);
        std::printf("F06_rev ok=%d x=%.17g y=%.17g\n", s_rev ? 1 : 0, o6.x, o6.y);

        // shared endpoint
        o6 = Point2D{vol(7.0), vol(6.0)};
        const bool s_end = Geometry::intersect_segments(P(0, 0), P(1, 0), P(1, 0), P(1, 1), o6);
        std::printf("F06_shared_end ok=%d x=%.17g y=%.17g\n", s_end ? 1 : 0, o6.x, o6.y);

        // zero-length first segment
        o5 = Point2D{vol(7.0), vol(6.0)};
        o6 = Point2D{vol(7.0), vol(6.0)};
        const bool l_z = Geometry::intersect_lines(P(0, 0), P(0, 0), P(1, -1), P(1, 1), o5);
        const bool s_z = Geometry::intersect_segments(P(0, 0), P(0, 0), P(1, -1), P(1, 1), o6);
        std::printf("F05_zero_len ok=%d out_x=%.17g out_y=%.17g\n", l_z ? 1 : 0, o5.x, o5.y);
        std::printf("F06_zero_len ok=%d out_x=%.17g out_y=%.17g\n", s_z ? 1 : 0, o6.x, o6.y);

        // t slack: unit segment, hit at t = -5e-7 (0.5 um before start)
        o6 = Point2D{vol(7.0), vol(6.0)};
        const bool s_slack_short = Geometry::intersect_segments(P(0, 0), P(1, 0), P(-5e-7, -1), P(-5e-7, 1), o6);
        std::printf("F06_t_slack_1m ok=%d x=%.17g y=%.17g t_implied=%.17g\n",
                    s_slack_short ? 1 : 0, o6.x, o6.y, o6.x);

        // same 0.5 m miss on a 1e6 m segment: t = -5e-7, |t|*len = 0.5 m
        o6 = Point2D{vol(7.0), vol(6.0)};
        const bool s_slack_long = Geometry::intersect_segments(P(0, 0), P(1e6, 0), P(-0.5, -1), P(-0.5, 1), o6);
        std::printf("F06_t_slack_1e6 ok=%d x=%.17g y=%.17g\n", s_slack_long ? 1 : 0, o6.x, o6.y);

        // 0.5 um miss on 1e6 m segment: t = -5e-13
        o6 = Point2D{vol(7.0), vol(6.0)};
        const bool s_um_long = Geometry::intersect_segments(P(0, 0), P(1e6, 0), P(-5e-7, -1), P(-5e-7, 1), o6);
        std::printf("F06_um_miss_1e6 ok=%d x=%.17g y=%.17g\n", s_um_long ? 1 : 0, o6.x, o6.y);

        // nearly parallel: det just above / at relative tol
        const Point2D d1a = P(0, 0);
        const Point2D d1b = P(1, 0);
        const double ang = PARALLEL_REL_TOL;  // small angle ~ 1e-7 rad
        const Point2D d2a = P(0, 1);
        const Point2D d2b = P(1, 1.0 + ang);
        o5 = Point2D{vol(7.0), vol(6.0)};
        o6 = Point2D{vol(7.0), vol(6.0)};
        const bool l_near = Geometry::intersect_lines(d1a, d1b, d2a, d2b, o5);
        const bool s_near = Geometry::intersect_segments(d1a, d1b, d2a, d2b, o6);
        const Point2D v1 = d1b - d1a;
        const Point2D v2 = d2b - d2a;
        const double det = v1.cross(v2);
        const double thresh = PARALLEL_REL_TOL * v1.length() * v2.length();
        std::printf("F05_near_parallel ok=%d det=%.17g thresh=%.17g\n", l_near ? 1 : 0, det, thresh);
        std::printf("F06_near_parallel ok=%d det=%.17g thresh=%.17g\n", s_near ? 1 : 0, det, thresh);

        // overflow-scale coordinates
        o5 = Point2D{vol(7.0), vol(6.0)};
        const bool l_big = Geometry::intersect_lines(P(-1e8, -1e8), P(1e8, 1e8), P(-1e8, 1e8), P(1e8, -1e8), o5);
        std::printf("F05_envelope_cross ok=%d x=%.17g y=%.17g finite=%d\n",
                    l_big ? 1 : 0, o5.x, o5.y, fin_pt(o5));
        o6 = Point2D{vol(7.0), vol(6.0)};
        const bool s_big = Geometry::intersect_segments(P(-1e8, -1e8), P(1e8, 1e8), P(-1e8, 1e8), P(1e8, -1e8), o6);
        std::printf("F06_envelope_cross ok=%d x=%.17g y=%.17g finite=%d\n",
                    s_big ? 1 : 0, o6.x, o6.y, fin_pt(o6));
    }

    // --- F07 vs F05/F06: overlap, finite, degenerate, parallel ---
    {
        const bool ov_yes = Geometry::segments_overlap(P(0, 0), P(4, 0), P(2, 0), P(6, 0));
        const bool ov_touch = Geometry::segments_overlap(P(0, 0), P(2, 0), P(2, 0), P(4, 0));
        const bool ov_gap = Geometry::segments_overlap(P(0, 0), P(2, 0), P(3, 0), P(5, 0));
        const bool ov_par = Geometry::segments_overlap(P(0, 0), P(4, 0), P(0, 1), P(4, 1));
        const bool ov_cross = Geometry::segments_overlap(P(0, 0), P(2, 0), P(1, -1), P(1, 1));
        const bool ov_zero = Geometry::segments_overlap(P(0, 0), P(0, 0), P(0, 0), P(1, 0));
        const bool ov_short = Geometry::segments_overlap(P(0, 0), P(5e-7, 0), P(0, 0), P(1, 0));
        const bool ov_nan = Geometry::segments_overlap(nanp, P(4, 0), P(2, 0), P(6, 0));
        const bool ov_inf = Geometry::segments_overlap(infp, P(4, 0), P(2, 0), P(6, 0));
        const bool ov_swap = Geometry::segments_overlap(P(2, 0), P(6, 0), P(0, 0), P(4, 0));
        const bool ov_rev = Geometry::segments_overlap(P(4, 0), P(0, 0), P(6, 0), P(2, 0));
        const bool ov_off = Geometry::segments_overlap(P(0, 0), P(4, 0), P(2, 2e-6), P(6, 2e-6));
        const bool ov_on = Geometry::segments_overlap(P(0, 0), P(4, 0), P(2, 5e-7), P(6, 5e-7));
        std::printf("F07_overlap %d\n", ov_yes ? 1 : 0);
        std::printf("F07_touch %d\n", ov_touch ? 1 : 0);
        std::printf("F07_gap %d\n", ov_gap ? 1 : 0);
        std::printf("F07_parallel_offset %d\n", ov_par ? 1 : 0);
        std::printf("F07_crossing %d\n", ov_cross ? 1 : 0);
        std::printf("F07_zero_len %d\n", ov_zero ? 1 : 0);
        std::printf("F07_len_below_eps %d\n", ov_short ? 1 : 0);
        std::printf("F07_nan %d\n", ov_nan ? 1 : 0);
        std::printf("F07_inf %d\n", ov_inf ? 1 : 0);
        std::printf("F07_swap %d\n", ov_swap ? 1 : 0);
        std::printf("F07_rev %d\n", ov_rev ? 1 : 0);
        std::printf("F07_offset_2um %d\n", ov_off ? 1 : 0);
        std::printf("F07_offset_0p5um %d\n", ov_on ? 1 : 0);

        Point2D o6{vol(7.0), vol(6.0)};
        const bool s_col = Geometry::intersect_segments(P(0, 0), P(4, 0), P(2, 0), P(6, 0), o6);
        std::printf("F06_collinear_overlap ok=%d out_x=%.17g out_y=%.17g\n", s_col ? 1 : 0, o6.x, o6.y);
        Point2D o5{vol(7.0), vol(6.0)};
        const bool l_col = Geometry::intersect_lines(P(0, 0), P(4, 0), P(2, 0), P(6, 0), o5);
        std::printf("F05_collinear_overlap ok=%d out_x=%.17g out_y=%.17g\n", l_col ? 1 : 0, o5.x, o5.y);

        // F07 does not reject NaN; F05/F06 do
        std::printf("F07_vs_F06_nan overlap=%d segs_ok=%d\n", ov_nan ? 1 : 0, 0);

        // long-segment overlap slack: 0.5 m gap on 1e6 m vs GEOMETRIC_EPS/len
        const bool ov_long_gap = Geometry::segments_overlap(P(0, 0), P(1e6, 0), P(1e6 + 0.5, 0), P(1e6 + 2, 0));
        const bool ov_long_um = Geometry::segments_overlap(P(0, 0), P(1e6, 0), P(1e6 + 5e-7, 0), P(1e6 + 2, 0));
        std::printf("F07_long_gap_0p5m %d\n", ov_long_gap ? 1 : 0);
        std::printf("F07_long_gap_0p5um %d\n", ov_long_um ? 1 : 0);

        Point2D o6b{vol(7.0), vol(6.0)};
        const bool s_nan2 = Geometry::intersect_segments(nanp, P(4, 0), P(2, 0), P(6, 0), o6b);
        std::printf("F06_nan_collinear ok=%d\n", s_nan2 ? 1 : 0);
        const bool l_nan2 = Geometry::intersect_lines(nanp, P(4, 0), P(2, 0), P(6, 0), o5);
        std::printf("F05_nan_collinear ok=%d\n", l_nan2 ? 1 : 0);
    }

    // distance family does not use finite_pt
    {
        line("F02_no_finite_gate_nan", Geometry::distance(nanp, P(1, 0)));
        pt("F03_no_finite_gate_nan", Geometry::closest_point_on_segment(nanp, P(0, 0), P(1, 0)));
        line("F04_no_finite_gate_nan", Geometry::distance_to_segment(nanp, P(0, 0), P(1, 0)));
    }

    return 0;
}
