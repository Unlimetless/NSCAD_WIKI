// Sibling comparison probe for ga-angle-clip-offset.
#include "nscad/geometry.hpp"
#include "nscad/polygon_offset.hpp"
#include "nscad/policy.hpp"
#include "internal/angle_reduce.hpp"

#include <cmath>
#include <cstdio>
#include <limits>
#include <span>
#include <vector>

using nscad::kernel::Bounds2D;
using nscad::kernel::Geometry;
using nscad::kernel::Point2D;
using nscad::kernel::Polygon2D;
using nscad::kernel::detail::reduce_large_angle;
using nscad::kernel::offset_edges;
using nscad::kernel::PI;
using nscad::kernel::TWO_PI;
using nscad::kernel::policy::MAX_COORDINATE;

static volatile double g_sink = 0.0;

static double vd(double x) {
    volatile double v = x;
    return v;
}

static Point2D vp(double x, double y) {
    return Point2D{vd(x), vd(y)};
}

static void put(double x) {
    if (std::isnan(x)) {
        std::fputs("nan", stdout);
    } else if (std::isinf(x)) {
        std::fputs(x > 0.0 ? "+inf" : "-inf", stdout);
    } else if (x == 0.0 && std::signbit(x)) {
        std::fputs("-0", stdout);
    } else {
        std::printf("%.17g", x);
    }
}

static void kv(const char* key, double x) {
    std::printf(" %s=", key);
    put(x);
}

static void kvi(const char* key, int x) {
    std::printf(" %s=%d", key, x);
}

static void kvz(const char* key, std::size_t x) {
    std::printf(" %s=%zu", key, x);
}

int main() {
    const double nan = vd(std::numeric_limits<double>::quiet_NaN());
    const double pinf = vd(std::numeric_limits<double>::infinity());
    const double ninf = vd(-std::numeric_limits<double>::infinity());
    const double dmax = vd(std::numeric_limits<double>::max());

    const std::vector<Point2D> tri{vp(0.0, 0.0), vp(4.0, 0.0), vp(0.0, 3.0)};
    const std::vector<Point2D> two{vp(0.0, 0.0), vp(4.0, 0.0)};
    const std::vector<Point2D> nan_tri{vp(nan, 0.0), vp(4.0, 0.0), vp(0.0, 3.0)};
    const std::vector<Point2D> inf_tri{vp(pinf, 0.0), vp(4.0, 0.0), vp(0.0, 3.0)};
    const std::vector<double> zbulge{vd(0.0), vd(0.0), vd(0.0)};
    const std::vector<double> zbulge2{vd(0.0), vd(1.0)};

    const double g_tri = Geometry::signed_area(tri);
    const double p_tri = Polygon2D(tri).signed_area();
    const double r_tri = Geometry::bulge_ring_signed_area(tri, zbulge);
    const double g_two = Geometry::signed_area(two);
    const double p_two = Polygon2D(two).signed_area();
    const double r_two = Geometry::bulge_ring_signed_area(two, zbulge2);
    const double g_nan = Geometry::signed_area(nan_tri);
    const double p_nan = Polygon2D(nan_tri).signed_area();
    const double r_nan = Geometry::bulge_ring_signed_area(nan_tri, zbulge);
    const double g_inf = Geometry::signed_area(inf_tri);
    const double p_inf = Polygon2D(inf_tri).signed_area();
    g_sink = g_tri + p_tri + r_tri + g_two + p_two + r_two + g_nan + p_nan + r_nan + g_inf + p_inf;
    std::fputs("F01", stdout);
    kv("tri_g", g_tri);
    kv("tri_p", p_tri);
    kv("tri_ring", r_tri);
    kv("two_g", g_two);
    kv("two_p", p_two);
    kv("two_ring", r_two);
    kv("nan_g", g_nan);
    kv("nan_p", p_nan);
    kv("nan_ring", r_nan);
    kv("inf_g", g_inf);
    kv("inf_p", p_inf);
    std::fputc('\n', stdout);

    const double a_east = Geometry::angle(vp(0.0, 0.0), vp(1.0, 0.0));
    const double n_east = Geometry::normalize_angle(a_east);
    const double a_south = Geometry::angle(vp(0.0, 0.0), vp(0.0, -1.0));
    const double n_south = Geometry::normalize_angle(a_south);
    const double a_coin = Geometry::angle(vp(2.0, 3.0), vp(2.0, 3.0));
    const double a_nan = Geometry::angle(vp(nan, 0.0), vp(1.0, 0.0));
    const double n_nan = Geometry::normalize_angle(nan);
    const double a_pinf = Geometry::angle(vp(pinf, 0.0), vp(0.0, 0.0));
    const double n_pinf = Geometry::normalize_angle(pinf);
    const double a_ninf = Geometry::angle(vp(ninf, 0.0), vp(0.0, 0.0));
    g_sink = a_east + n_east + a_south + n_south + a_coin + a_nan + n_nan + a_pinf + n_pinf + a_ninf;
    std::fputs("F02", stdout);
    kv("east_a", a_east);
    kv("east_n", n_east);
    kv("south_a", a_south);
    kv("south_n", n_south);
    kv("coin", a_coin);
    kv("nan_a", a_nan);
    kv("nan_n", n_nan);
    kv("pinf_a", a_pinf);
    kv("pinf_n", n_pinf);
    kv("ninf_a", a_ninf);
    std::fputc('\n', stdout);

    const double n_zero = Geometry::normalize_angle(vd(0.0));
    const double n_neg0 = Geometry::normalize_angle(vd(-0.0));
    const double n_twopi = Geometry::normalize_angle(vd(TWO_PI));
    const double n_large = Geometry::normalize_angle(vd(1.0e7));
    const double r_large = reduce_large_angle(vd(1.0e7));
    double r_large_02 = r_large;
    if (r_large_02 < 0.0) {
        r_large_02 += TWO_PI;
    }
    const double n_nan2 = Geometry::normalize_angle(nan);
    const double n_inf2 = Geometry::normalize_angle(pinf);
    const double r_nan2 = reduce_large_angle(nan);
    const double r_inf2 = reduce_large_angle(pinf);
    const bool on_arc_nan = Geometry::is_angle_on_arc(nan, vd(0.0), vd(PI));
    const bool on_arc_ok = Geometry::is_angle_on_arc(vd(0.5), vd(0.0), vd(PI));
    g_sink = n_zero + n_neg0 + n_twopi + n_large + r_large + r_large_02 + n_nan2 + n_inf2 + r_nan2 + r_inf2;
    std::fputs("F03", stdout);
    kv("zero", n_zero);
    kv("neg0", n_neg0);
    kv("twopi", n_twopi);
    kv("large_n", n_large);
    kv("large_r", r_large);
    kv("large_r02", r_large_02);
    kv("nan_n", n_nan2);
    kv("inf_n", n_inf2);
    kv("nan_r", r_nan2);
    kv("inf_r", r_inf2);
    kvi("arc_nan", on_arc_nan ? 1 : 0);
    kvi("arc_ok", on_arc_ok ? 1 : 0);
    std::fputc('\n', stdout);

    Bounds2D box;
    box.min_pt = vp(0.0, 0.0);
    box.max_pt = vp(10.0, 10.0);
    box.empty = false;
    Bounds2D nan_box = box;
    nan_box.min_pt.x = nan;
    Bounds2D inf_box = box;
    inf_box.min_pt.x = ninf;
    Bounds2D empty_box;
    const auto clip_ok = Geometry::clip_line_to_box(vp(-1.0, 5.0), vp(11.0, 5.0), box);
    const auto clip_nan_box = Geometry::clip_line_to_box(vp(-1.0, 5.0), vp(11.0, 5.0), nan_box);
    const auto clip_inf_box = Geometry::clip_line_to_box(vp(-1.0, 5.0), vp(11.0, 5.0), inf_box);
    const auto clip_nan_p = Geometry::clip_line_to_box(vp(nan, 5.0), vp(11.0, 5.0), box);
    const auto clip_empty = Geometry::clip_line_to_box(vp(-1.0, 5.0), vp(11.0, 5.0), empty_box);
    const auto clip_dmax = Geometry::clip_line_to_box(vp(-dmax, 0.0), vp(dmax, 0.0),
                                                      Bounds2D{vp(-1.0, -1.0), vp(1.0, 1.0)});
    const bool box_contains_nan = nan_box.contains(vp(5.0, 5.0));
    const bool box_intersects_nan = nan_box.intersects(box);
    const bool box_contains_inf = inf_box.contains(vp(5.0, 5.0));
    const bool box_intersects_inf = inf_box.intersects(box);
    Point2D hit{vd(9.0), vd(9.0)};
    const bool seg_nan = Geometry::intersect_segments(vp(nan, 5.0), vp(11.0, 5.0),
                                                     vp(0.0, 0.0), vp(0.0, 10.0), hit);
    const double hit_x_after_nan = hit.x;
    const bool seg_ok = Geometry::intersect_segments(vp(-1.0, 5.0), vp(11.0, 5.0),
                                                    vp(0.0, 0.0), vp(0.0, 10.0), hit);
    g_sink = clip_ok.enter.x + clip_nan_box.enter.x + clip_inf_box.enter.x + clip_dmax.enter.x + hit.x;
    std::fputs("F04", stdout);
    kvi("ok_hit", clip_ok.intersects ? 1 : 0);
    kv("ok_ex", clip_ok.enter.x);
    kvi("nanbox_hit", clip_nan_box.intersects ? 1 : 0);
    kv("nanbox_ex", clip_nan_box.enter.x);
    kvi("infbox_hit", clip_inf_box.intersects ? 1 : 0);
    kv("infbox_ex", clip_inf_box.enter.x);
    kvi("nanp_hit", clip_nan_p.intersects ? 1 : 0);
    kvi("empty_hit", clip_empty.intersects ? 1 : 0);
    kvi("dmax_hit", clip_dmax.intersects ? 1 : 0);
    kv("dmax_ex", clip_dmax.enter.x);
    kvi("contains_nan", box_contains_nan ? 1 : 0);
    kvi("intersects_nan", box_intersects_nan ? 1 : 0);
    kvi("contains_inf", box_contains_inf ? 1 : 0);
    kvi("intersects_inf", box_intersects_inf ? 1 : 0);
    kvi("seg_nan", seg_nan ? 1 : 0);
    kv("seg_nan_hitx", hit_x_after_nan);
    kvi("seg_ok", seg_ok ? 1 : 0);
    std::fputc('\n', stdout);

    const auto ext_ok = Geometry::extend_segment(vp(0.0, 0.0), vp(10.0, 0.0), vd(1.0), vd(1.0));
    const auto ext_nan = Geometry::extend_segment(vp(nan, 0.0), vp(10.0, 0.0), vd(1.0), vd(1.0));
    const auto ext_zero = Geometry::extend_segment(vp(2.0, 3.0), vp(2.0, 3.0), vd(1.0), vd(1.0));
    const auto ext_short = Geometry::extend_segment(vp(0.0, 0.0), vp(5.0e-7, 0.0), vd(1.0), vd(1.0));
    const auto ext_above = Geometry::extend_segment(vp(0.0, 0.0), vp(1.5e-6, 0.0), vd(1.0), vd(1.0));
    const auto ext_dmax = Geometry::extend_segment(vp(0.0, 0.0), vp(dmax, 0.0), vd(1.0), vd(1.0));
    const Point2D cl_nan = Geometry::closest_point_on_segment(vp(nan, 0.0), vp(0.0, 0.0), vp(10.0, 0.0));
    const Point2D cl_zero = Geometry::closest_point_on_segment(vp(2.0, 4.0), vp(2.0, 3.0), vp(2.0, 3.0));
    const Point2D cl_short = Geometry::closest_point_on_segment(vp(0.0, 1.0), vp(0.0, 0.0), vp(5.0e-7, 0.0));
    const Point2D nrm_dmax = vp(dmax, 0.0).normalized();
    const Point2D nrm_short = vp(5.0e-7, 0.0).normalized();
    const double len_dmax = vp(dmax, 0.0).length();
    g_sink = ext_ok.first.x + ext_nan.first.x + cl_nan.x + nrm_dmax.x;
    std::fputs("F05", stdout);
    kv("ok0x", ext_ok.first.x);
    kv("ok1x", ext_ok.second.x);
    kv("nan0x", ext_nan.first.x);
    kv("nan0y", ext_nan.first.y);
    kv("zero0x", ext_zero.first.x);
    kv("zero0y", ext_zero.first.y);
    kv("short0x", ext_short.first.x);
    kv("short1x", ext_short.second.x);
    kv("above0x", ext_above.first.x);
    kv("above1x", ext_above.second.x);
    kv("dmax0x", ext_dmax.first.x);
    kv("dmax1x", ext_dmax.second.x);
    kv("cl_nanx", cl_nan.x);
    kv("cl_zerox", cl_zero.x);
    kv("cl_shortx", cl_short.x);
    kv("nrm_dmaxx", nrm_dmax.x);
    kv("nrm_shortx", nrm_short.x);
    kv("len_dmax", len_dmax);
    std::fputc('\n', stdout);

    const std::vector<Point2D> sq{vp(0.0, 0.0), vp(10.0, 0.0), vp(10.0, 10.0), vp(0.0, 10.0)};
    const std::vector<double> in1{vd(1.0), vd(1.0), vd(1.0), vd(1.0)};
    const std::vector<double> in_nan{vd(nan), vd(1.0), vd(1.0), vd(1.0)};
    const std::vector<double> in_ex{vd(1.0), vd(1.0), vd(1.0), vd(1.0), vd(nan)};
    const std::vector<Point2D> nan_sq{vp(nan, 0.0), vp(10.0, 0.0), vp(10.0, 10.0), vp(0.0, 10.0)};
    const std::vector<Point2D> two_sq{vp(0.0, 0.0), vp(10.0, 0.0)};
    const std::vector<double> in2{vd(1.0), vd(1.0)};
    const double env = vd(2.0 * MAX_COORDINATE);
    const std::vector<Point2D> far_sq{vp(0.0, 0.0), vp(env, 0.0), vp(env, env), vp(0.0, env)};
    const std::vector<Point2D> bow{vp(0.0, 0.0), vp(10.0, 10.0), vp(10.0, 0.0), vp(0.0, 10.0)};
    const auto ov_ok = Geometry::offset_polygon_variable(sq, in1);
    const auto oe_ok = offset_edges(Polygon2D(sq), in1);
    const auto ov_nan_in = Geometry::offset_polygon_variable(sq, in_nan);
    const auto oe_nan_in = offset_edges(Polygon2D(sq), in_nan);
    const auto ov_ex = Geometry::offset_polygon_variable(sq, in_ex);
    const auto oe_ex = offset_edges(Polygon2D(sq), in_ex);
    const auto ov_nan_v = Geometry::offset_polygon_variable(nan_sq, in1);
    const auto oe_nan_v = offset_edges(Polygon2D(nan_sq), in1);
    const auto ov_two = Geometry::offset_polygon_variable(two_sq, in2);
    const auto oe_two = offset_edges(Polygon2D(two_sq), in2);
    const auto ov_far = Geometry::offset_polygon_variable(far_sq, in1);
    const auto oe_far = offset_edges(Polygon2D(far_sq), in1);
    const auto ov_bow = Geometry::offset_polygon_variable(bow, in1);
    const auto oe_bow = offset_edges(Polygon2D(bow), in1);
    g_sink = static_cast<double>(ov_ok.size() + oe_ok.vertices.size());
    std::fputs("F06", stdout);
    kvz("ok_ov", ov_ok.size());
    kvz("ok_oe", oe_ok.vertices.size());
    if (!ov_ok.empty()) {
        kv("ok_ov0x", ov_ok[0].x);
    }
    if (!oe_ok.vertices.empty()) {
        kv("ok_oe0x", oe_ok.vertices[0].x);
    }
    kvz("nanin_ov", ov_nan_in.size());
    kvz("nanin_oe", oe_nan_in.vertices.size());
    kvz("ex_ov", ov_ex.size());
    kvz("ex_oe", oe_ex.vertices.size());
    kvz("nanv_ov", ov_nan_v.size());
    kvz("nanv_oe", oe_nan_v.vertices.size());
    kvz("two_ov", ov_two.size());
    kvz("two_oe", oe_two.vertices.size());
    kvz("far_ov", ov_far.size());
    kvz("far_oe", oe_far.vertices.size());
    kvz("bow_ov", ov_bow.size());
    kvz("bow_oe", oe_bow.vertices.size());
    std::fputc('\n', stdout);
    std::fputs("F06b", stdout);
    if (!ov_far.empty()) {
        kv("far_ov0x", ov_far[0].x);
        kv("far_ov0y", ov_far[0].y);
    } else {
        std::fputs(" far_ov0x=na far_ov0y=na", stdout);
    }
    if (!ov_bow.empty()) {
        kv("bow_ov0x", ov_bow[0].x);
        kv("bow_ov0y", ov_bow[0].y);
        kvz("bow_n", ov_bow.size());
    } else {
        std::fputs(" bow_ov0x=na bow_ov0y=na bow_n=0", stdout);
    }
    std::fputc('\n', stdout);
    return 0;
}
