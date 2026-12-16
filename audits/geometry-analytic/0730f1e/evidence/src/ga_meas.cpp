#include "nscad/geometry.hpp"
#include "nscad/math.hpp"
#include "nscad/policy.hpp"
#include "internal/polygon_boolean_internal.hpp"
#include "internal/tolerance.hpp"

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <vector>

namespace {

using nscad::kernel::Bounds2D;
using nscad::kernel::BulgeArc;
using nscad::kernel::Geometry;
using nscad::kernel::Point2D;
using nscad::kernel::policy::ANGLE_EPS;

double vol(double v) {
    volatile double x = v;
    return x;
}

double qnan() { return vol(std::numeric_limits<double>::quiet_NaN()); }
double pinf() { return vol(std::numeric_limits<double>::infinity()); }
double ninf() { return -pinf(); }
double neg0() {
    volatile double z = 0.0;
    return -z;
}

int finite_pt(const Point2D& p) {
    return (std::isfinite(p.x) && std::isfinite(p.y)) ? 1 : 0;
}

void pd(const char* id, double v) { std::printf("%s %.17g\n", id, v); }

void pb(const char* id, int v) { std::printf("%s %d\n", id, v); }

void pp(const char* id, const Point2D& p) {
    std::printf("%s %.17g %.17g\n", id, p.x, p.y);
}

#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wpedantic"
#endif
double machin_pi() {
    __int128 scale = 1;
    for (int i = 0; i < 20; ++i) {
        scale *= static_cast<__int128>(10);
    }
    auto atan_inv = [scale](int x) -> __int128 {
        const __int128 xx = static_cast<__int128>(x);
        const __int128 x2 = xx * xx;
        __int128 term = scale / xx;
        __int128 sum = term;
        for (int n = 1; n < 64; ++n) {
            term /= x2;
            if (term == 0) {
                break;
            }
            const __int128 contrib = term / static_cast<__int128>(2 * n + 1);
            if (contrib == 0) {
                break;
            }
            if ((n & 1) != 0) {
                sum -= contrib;
            } else {
                sum += contrib;
            }
        }
        return sum;
    };
    const __int128 pi_s = atan_inv(5) * 16 - atan_inv(239) * 4;
    return static_cast<double>(pi_s) / static_cast<double>(scale);
}
#if defined(__clang__)
#pragma clang diagnostic pop
#endif

double max_step_sagitta(const std::vector<Point2D>& pts, const Point2D& c) {
    double best = 0.0;
    for (std::size_t i = 0; i + 1 < pts.size(); ++i) {
        const Point2D d = pts[i + 1] - pts[i];
        const double len = d.length();
        if (!(len > 0.0)) {
            continue;
        }
        const double dist = std::abs((pts[i] - c).cross(d)) / len;
        const double sag = c.distance_to(pts[i]) - dist;
        if (sag > best) {
            best = sag;
        }
    }
    return best;
}

double max_radial_err(const std::vector<Point2D>& pts, const Point2D& c, double r) {
    double best = 0.0;
    for (const Point2D& p : pts) {
        const double e = std::abs(c.distance_to(p) - r);
        if (e > best) {
            best = e;
        }
    }
    return best;
}

void numeric() {
    const Point2D o{0.0, 0.0};
    const Point2D a{3.0, 0.0};
    const Point2D c{3.0, 4.0};
    pd("DIST_345", Geometry::distance(o, c));
    pd("DIST_LARGE", Geometry::distance(Point2D{1e8, 1e8}, Point2D{1e8 + 3.0, 1e8 + 4.0}));
    pd("DIST_NEG", Geometry::distance(Point2D{-1.0, -1.0}, o));
    pd("DIST_SAME", Geometry::distance(a, a));
    pd("DIST_SWAP_AB", Geometry::distance(o, c));
    pd("DIST_SWAP_BA", Geometry::distance(c, o));

    const Point2D sq[4] = {{0.0, 0.0}, {1.0, 0.0}, {1.0, 1.0}, {0.0, 1.0}};
    pd("AREA_SQ", Geometry::signed_area(sq));
    const Point2D cw[4] = {{0.0, 0.0}, {0.0, 1.0}, {1.0, 1.0}, {1.0, 0.0}};
    pd("AREA_CW", Geometry::signed_area(cw));
    const Point2D tri[3] = {{0.0, 0.0}, {4.0, 0.0}, {0.0, 3.0}};
    pd("AREA_TRI", Geometry::signed_area(tri));
    const Point2D far[4] = {
        {1e8, 1e8}, {1e8 + 1.0, 1e8}, {1e8 + 1.0, 1e8 + 1.0}, {1e8, 1e8 + 1.0}};
    pd("AREA_FAR", Geometry::signed_area(far));
    const Point2D two[2] = {{0.0, 0.0}, {1.0, 0.0}};
    pd("AREA_TWO", Geometry::signed_area(two));
    const Point2D one[1] = {{1.0, 2.0}};
    pd("AREA_ONE", Geometry::signed_area(one));
    pd("AREA_EMPTY", Geometry::signed_area({}));
    const Point2D nantri[3] = {{0.0, 0.0}, {1.0, 0.0}, {0.0, qnan()}};
    pd("AREA_NAN", Geometry::signed_area(nantri));

    Point2D hit{7.25, -7.25};
    const bool cross = Geometry::intersect_lines(o, Point2D{1.0, 1.0}, Point2D{0.0, 1.0}, Point2D{1.0, 0.0}, hit);
    pb("X_CROSS_OK", cross ? 1 : 0);
    pp("X_CROSS", hit);
    const bool seg = Geometry::intersect_segments(o, Point2D{1.0, 1.0}, Point2D{0.0, 1.0}, Point2D{1.0, 0.0}, hit);
    pb("X_SEG_OK", seg ? 1 : 0);
    pp("X_SEG", hit);

    const Point2D p1{0.0, 0.0};
    const Point2D p2{1e8, 0.0};
    const Point2D p3{0.0, 1.0};
    const Point2D p4{1e8, -1.0};
    Point2D shallow{7.25, -7.25};
    pb("SHALLOW_LINES", Geometry::intersect_lines(p1, p2, p3, p4, shallow) ? 1 : 0);
    pp("SHALLOW_LINES_OUT", shallow);
    pb("SHALLOW_SEGS", Geometry::intersect_segments(p1, p2, p3, p4, shallow) ? 1 : 0);
    const Point2D q3{0.0, 10.0};
    const Point2D q4{1e8, -10.0};
    Point2D clear{7.25, -7.25};
    pb("CLEAR_LINES", Geometry::intersect_lines(p1, p2, q3, q4, clear) ? 1 : 0);
    pp("CLEAR_LINES_PT", clear);
    pb("CLEAR_SEGS", Geometry::intersect_segments(p1, p2, q3, q4, clear) ? 1 : 0);
    pp("CLEAR_SEGS_PT", clear);
    const Point2D r3{0.0, 1.0};
    const Point2D r4{1e8, 1.0};
    Point2D par{7.25, -7.25};
    pb("PAR_LINES", Geometry::intersect_lines(p1, p2, r3, r4, par) ? 1 : 0);
    pp("PAR_LINES_OUT", par);

    const Point2D e1{0.0, 0.0};
    const Point2D e2{1e8, 0.0};
    const Point2D e3{1e8 + 50.0, -1.0};
    const Point2D e4{1e8 + 50.0, 1.0};
    Point2D past{7.25, -7.25};
    const double t_long = (1e8 + 50.0) / 1e8;
    pb("PAST_LONG_HIT", Geometry::intersect_segments(e1, e2, e3, e4, past) ? 1 : 0);
    pp("PAST_LONG_PT", past);
    pd("PAST_LONG_T", t_long);
    pb("PAST_LONG_HELPER", nscad::kernel::detail::param_on_segment(t_long, 1e8) ? 1 : 0);
    pd("PAST_LONG_GAP", past.distance_to(Point2D{1e8 + 50.0, 0.0}));

    const double len_s = std::ldexp(1.0, -6);
    const double extra_s = std::ldexp(1.0, -20);
    const Point2D s2{len_s, 0.0};
    const Point2D s3{len_s + extra_s, -1.0};
    const Point2D s4{len_s + extra_s, 1.0};
    Point2D short_hit{7.25, -7.25};
    const double t_short = (len_s + extra_s) / len_s;
    pb("PAST_SHORT_HIT", Geometry::intersect_segments(e1, s2, s3, s4, short_hit) ? 1 : 0);
    pd("PAST_SHORT_T", t_short);
    pd("PAST_SHORT_EXTRA", extra_s);
    pb("PAST_SHORT_HELPER", nscad::kernel::detail::param_on_segment(t_short, len_s) ? 1 : 0);

    pb("OV_TOUCH", Geometry::segments_overlap(o, Point2D{10.0, 0.0}, Point2D{10.0, 0.0}, Point2D{20.0, 0.0}) ? 1 : 0);
    pb("OV_MID", Geometry::segments_overlap(o, Point2D{10.0, 0.0}, Point2D{4.0, 0.0}, Point2D{12.0, 0.0}) ? 1 : 0);
    pb("OV_GAP", Geometry::segments_overlap(o, Point2D{10.0, 0.0}, Point2D{12.0, 0.0}, Point2D{20.0, 0.0}) ? 1 : 0);
    pb("OV_OFF", Geometry::segments_overlap(o, Point2D{10.0, 0.0}, Point2D{0.0, 1.0}, Point2D{10.0, 1.0}) ? 1 : 0);
    pb("OV_REV", Geometry::segments_overlap(Point2D{4.0, 0.0}, Point2D{12.0, 0.0}, o, Point2D{10.0, 0.0}) ? 1 : 0);
    pb("OV_INF", Geometry::segments_overlap(o, Point2D{1.0, 0.0}, Point2D{0.2, 0.0}, Point2D{pinf(), 0.0}) ? 1 : 0);
    pb("OV_NAN", Geometry::segments_overlap(o, Point2D{1.0, 0.0}, Point2D{0.2, 0.0}, Point2D{qnan(), 0.0}) ? 1 : 0);
    pb("OV_FAR", Geometry::segments_overlap(Point2D{1e8, 1e8}, Point2D{1e8 + 10.0, 1e8},
                                            Point2D{1e8 + 5.0, 1e8}, Point2D{1e8 + 15.0, 1e8})
                   ? 1
                   : 0);

    Point2D i1{7.25, -7.25};
    Point2D i2{7.25, -7.25};
    int count = 9;
    pb("CC_UNIT", Geometry::intersect_circle_circle(o, 1.0, Point2D{1.0, 0.0}, 1.0, i1, i2, count) ? 1 : 0);
    pb("CC_UNIT_N", count);
    pp("CC_UNIT_A", i1);
    pp("CC_UNIT_B", i2);

    const double big_r = 1e8;
    const double big_d = vol(std::nextafter(2.0 * big_r, 0.0));
    pd("CC_NEAR_D", big_d);
    count = 9;
    i1 = {7.25, -7.25};
    i2 = {7.25, -7.25};
    pb("CC_NEAR", Geometry::intersect_circle_circle(o, big_r, Point2D{big_d, 0.0}, big_r, i1, i2, count) ? 1 : 0);
    pb("CC_NEAR_N", count);
    pp("CC_NEAR_A", i1);
    pp("CC_NEAR_B", i2);
    pd("CC_NEAR_H", i1.distance_to(i2) * 0.5);

    const double gap_d = 2.0 * big_r - 1.0;
    pd("CC_GAP_D", gap_d);
    count = 9;
    pb("CC_GAP", Geometry::intersect_circle_circle(o, big_r, Point2D{gap_d, 0.0}, big_r, i1, i2, count) ? 1 : 0);
    pb("CC_GAP_N", count);
    pp("CC_GAP_A", i1);
    pp("CC_GAP_B", i2);
    pd("CC_GAP_H", i1.distance_to(i2) * 0.5);

    count = 9;
    i1 = {7.25, -7.25};
    i2 = {3.5, -3.5};
    pb("LC_UNIT", Geometry::intersect_line_circle(Point2D{-2.0, 0.0}, Point2D{2.0, 0.0}, o, 1.0, i1, i2, count) ? 1 : 0);
    pb("LC_UNIT_N", count);
    pp("LC_UNIT_A", i1);
    pp("LC_UNIT_B", i2);

    const double line_y = vol(std::nextafter(big_r, 0.0));
    pd("LC_NEAR_Y", line_y);
    count = 9;
    i1 = {7.25, -7.25};
    i2 = {7.25, -7.25};
    pb("LC_NEAR", Geometry::intersect_line_circle(Point2D{-1.0, line_y}, Point2D{1.0, line_y}, o, big_r, i1, i2, count)
                   ? 1
                   : 0);
    pb("LC_NEAR_N", count);
    pp("LC_NEAR_A", i1);
    pp("LC_NEAR_B", i2);
    pd("LC_NEAR_W", i1.distance_to(i2) * 0.5);
    const double w2_ref = (big_r - line_y) * (big_r + line_y);
    pd("LC_NEAR_W2_REF", w2_ref);
    pd("LC_NEAR_W2", i1.x * i1.x);
    pd("LC_NEAR_W2_ABS", std::abs(i1.x * i1.x - w2_ref));

    BulgeArc arc;
    const Point2D b1{0.0, 0.0};
    const Point2D b2{1.0, 0.0};
    pb("BULGE_POS", Geometry::bulge_arc(b1, b2, 1.0, arc) ? 1 : 0);
    pp("BULGE_POS_C", arc.center);
    pd("BULGE_POS_R", arc.radius);
    pp("BULGE_POS_M", arc.midpoint);
    pd("BULGE_POS_S", arc.sweep);
    pd("BULGE_POS_A0", arc.start_angle);
    pb("BULGE_NEG", Geometry::bulge_arc(b1, b2, -1.0, arc) ? 1 : 0);
    pp("BULGE_NEG_C", arc.center);
    pd("BULGE_NEG_R", arc.radius);
    pp("BULGE_NEG_M", arc.midpoint);
    pd("BULGE_NEG_S", arc.sweep);
    pd("BULGE_NEG_A0", arc.start_angle);

    const Point2D f1{0.0, 0.0};
    const Point2D f2{1000.0, 0.0};
    pb("BULGE_FLAT", Geometry::bulge_arc(f1, f2, 1e-6, arc) ? 1 : 0);
    pp("BULGE_FLAT_C", arc.center);
    pd("BULGE_FLAT_R", arc.radius);
    pp("BULGE_FLAT_M", arc.midpoint);

    Point2D cen{7.25, -7.25};
    double rad = 7.25;
    double a0 = 7.25;
    double a1 = -7.25;
    pb("B2A_NEG", Geometry::bulge_to_arc(b1, b2, -1.0, cen, rad, a0, a1) ? 1 : 0);
    pp("B2A_NEG_C", cen);
    pd("B2A_NEG_R", rad);
    pd("B2A_NEG_A0", a0);
    pd("B2A_NEG_A1", a1);
    const double top = nscad::kernel::math::atan2(0.5, 0.0);
    const double bot = nscad::kernel::math::atan2(-0.5, 0.0);
    pd("ANG_TOP", top);
    pd("ANG_BOT", bot);
    pb("ON_TOP", Geometry::is_angle_on_arc(top, a0, a1) ? 1 : 0);
    pb("ON_BOT", Geometry::is_angle_on_arc(bot, a0, a1) ? 1 : 0);
    Point2D h1{7.25, -7.25};
    Point2D h2{7.25, -7.25};
    count = 9;
    pb("LARC_NEG", Geometry::intersect_line_arc(Point2D{0.5, -1.0}, Point2D{0.5, 1.0}, cen, rad, a0, a1, h1, h2, count)
                   ? 1
                   : 0);
    pb("LARC_NEG_N", count);
    pp("LARC_NEG_A", h1);
    pp("LARC_NEG_B", h2);

    pb("B2A_POS", Geometry::bulge_to_arc(b1, b2, 1.0, cen, rad, a0, a1) ? 1 : 0);
    pd("B2A_POS_A0", a0);
    pd("B2A_POS_A1", a1);
    pb("ON_TOP_POS", Geometry::is_angle_on_arc(top, a0, a1) ? 1 : 0);
    pb("ON_BOT_POS", Geometry::is_angle_on_arc(bot, a0, a1) ? 1 : 0);
    count = 9;
    pb("LARC_POS", Geometry::intersect_line_arc(Point2D{0.5, -1.0}, Point2D{0.5, 1.0}, cen, rad, a0, a1, h1, h2, count)
                   ? 1
                   : 0);
    pb("LARC_POS_N", count);
    pp("LARC_POS_A", h1);

    const double r_big = 1e8;
    const double end_small = 1e-8;
    const double past_ang = end_small + 0.5 * ANGLE_EPS;
    pb("AEP_PAST", Geometry::is_angle_on_arc(past_ang, 0.0, end_small) ? 1 : 0);
    pd("AEP_PAST_LEN", past_ang * r_big);
    pd("AEP_HELPER", nscad::kernel::detail::arc_angle_tol(r_big));
    pb("AEP_HELPER_PAST", (past_ang <= end_small + nscad::kernel::detail::arc_angle_tol(r_big)) ? 1 : 0);
    const double before = -0.5 * ANGLE_EPS;
    pb("AEP_BEFORE", Geometry::is_angle_on_arc(before, 0.0, end_small) ? 1 : 0);
    pd("AEP_BEFORE_LEN", 0.5 * ANGLE_EPS * r_big);

    pd("NORM_0", Geometry::normalize_angle(0.0));
    pd("NORM_N0", Geometry::normalize_angle(neg0()));
    pd("NORM_1", Geometry::normalize_angle(1.0));
    pd("NORM_NEG", Geometry::normalize_angle(-1.0));
    pd("NORM_1E7", Geometry::normalize_angle(1e7));
    pd("NORM_NAN", Geometry::normalize_angle(qnan()));
    pd("NORM_PINF", Geometry::normalize_angle(pinf()));
    pd("NORM_NINF", Geometry::normalize_angle(ninf()));

    const double pi_ref = machin_pi();
    pd("PI_REF", pi_ref);
    pd("AREA_SEMI", Geometry::bulge_segment_area(b1, b2, 1.0));
    pd("AREA_SEMI_REF", pi_ref / 8.0);
    pd("AREA_SEMI_ABS", std::abs(Geometry::bulge_segment_area(b1, b2, 1.0) - pi_ref / 8.0));
    pd("AREA_SEMI_NEG", Geometry::bulge_segment_area(b1, b2, -1.0));
    pd("AREA_STRAIGHT", Geometry::bulge_segment_area(b1, b2, 0.0));
    pd("LEN_SEMI", Geometry::bulge_segment_length(b1, b2, 1.0));
    pd("LEN_SEMI_REF", 0.5 * pi_ref);
    pd("ANG_UP", Geometry::angle(o, Point2D{0.0, 1.0}));
    pd("ANG_UP_REF", pi_ref * 0.5);
    pd("ANG_UP_ABS", std::abs(Geometry::angle(o, Point2D{0.0, 1.0}) - pi_ref * 0.5));
    pd("ANG_COINC", Geometry::angle(a, a));

    const std::vector<Point2D> ring{{0.0, 0.0}, {1.0, 0.0}, {1.0, 1.0}, {0.0, 1.0}};
    const std::vector<double> inset{0.1, 0.1, 0.1, 0.1};
    const std::vector<Point2D> off = Geometry::offset_polygon_variable(ring, inset);
    pb("OFF_N", static_cast<int>(off.size()));
    for (std::size_t i = 0; i < off.size(); ++i) {
        std::printf("OFF_V %zu %.17g %.17g\n", i, off[i].x, off[i].y);
    }
}

void contract() {
    const Point2D o{0.0, 0.0};
    const Point2D u{1.0, 0.0};
    const double sent = 7.25;
    Point2D out{sent, -sent};
    pb("PRES_PAR", Geometry::intersect_lines(o, u, Point2D{0.0, 1.0}, Point2D{1.0, 1.0}, out) ? 1 : 0);
    pp("PRES_PAR_OUT", out);
    out = {sent, -sent};
    pb("PRES_NAN", Geometry::intersect_lines(Point2D{qnan(), 0.0}, u, o, Point2D{0.0, 1.0}, out) ? 1 : 0);
    pp("PRES_NAN_OUT", out);
    out = {sent, -sent};
    int count = 4;
    Point2D i1{sent, -sent};
    Point2D i2{sent, sent};
    pb("PRES_CC", Geometry::intersect_circle_circle(o, -1.0, u, 1.0, i1, i2, count) ? 1 : 0);
    pb("PRES_CC_N", count);
    pp("PRES_CC_A", i1);
    pp("PRES_CC_B", i2);

    BulgeArc bare;
    bare.center = {sent, -sent};
    bare.radius = sent;
    bare.start_angle = sent;
    bare.sweep = -sent;
    bare.midpoint = {sent, sent};
    pb("PRES_BULGE", Geometry::bulge_arc(o, o, 1.0, bare) ? 1 : 0);
    pp("PRES_BULGE_C", bare.center);
    pd("PRES_BULGE_R", bare.radius);

    Point2D cen{sent, -sent};
    double rad = sent;
    double a0 = sent;
    double a1 = -sent;
    pb("PRES_B2A", Geometry::bulge_to_arc(o, u, 0.0, cen, rad, a0, a1) ? 1 : 0);
    pp("PRES_B2A_C", cen);
    pd("PRES_B2A_R", rad);
    pd("PRES_B2A_A0", a0);
    pd("PRES_B2A_A1", a1);

    pp("CLOSE_FOOT", Geometry::closest_point_on_segment(Point2D{0.5, 2.0}, o, u));
    pd("DIST_SEG", Geometry::distance_to_segment(Point2D{0.5, 2.0}, o, u));
    pp("CLOSE_END", Geometry::closest_point_on_segment(Point2D{3.0, 1.0}, o, u));
    pp("CLOSE_DEGEN", Geometry::closest_point_on_segment(Point2D{2.0, 3.0}, u, u));
    pp("CLOSE_INF", Geometry::closest_point_on_segment(Point2D{pinf(), 0.0}, o, u));
    pp("CLOSE_NAN", Geometry::closest_point_on_segment(Point2D{qnan(), 0.0}, o, u));
    pd("DIST_INF", Geometry::distance(Point2D{pinf(), 0.0}, o));
    pd("DIST_NAN", Geometry::distance(Point2D{qnan(), 0.0}, o));

    const Point2D g = Geometry::closest_point_on_segment(Point2D{0.3, 0.2}, Point2D{0.1, 0.1}, Point2D{0.1, 0.4});
    const Point2D alt = nscad::kernel::internal::closest_on_segment(Point2D{0.3, 0.2}, Point2D{0.1, 0.1}, Point2D{0.1, 0.4});
    pp("CLOSE_AXIS_G", g);
    pp("CLOSE_AXIS_B", alt);
    const Point2D gnan = Geometry::closest_point_on_segment(Point2D{qnan(), 0.2}, o, u);
    const Point2D bnan = nscad::kernel::internal::closest_on_segment(Point2D{qnan(), 0.2}, o, u);
    pb("CLOSE_NAN_G_FIN", finite_pt(gnan));
    pb("CLOSE_NAN_B_FIN", finite_pt(bnan));
    pp("CLOSE_NAN_B", bnan);

    const auto ext = Geometry::extend_segment(o, u, 1.0, 2.0);
    pp("EXT_A", ext.first);
    pp("EXT_B", ext.second);
    const auto ext_neg = Geometry::extend_segment(o, u, -0.5, 0.0);
    pp("EXT_NEG", ext_neg.first);
    const auto ext_zero = Geometry::extend_segment(u, u, 1.0, 1.0);
    pp("EXT_ZERO_A", ext_zero.first);
    pp("EXT_ZERO_B", ext_zero.second);
    const auto ext_nan = Geometry::extend_segment(o, u, qnan(), 1.0);
    pp("EXT_NAN", ext_nan.first);
    const auto ext_big = Geometry::extend_segment(o, Point2D{1e200, 1e200}, 1.0, 1.0);
    pp("EXT_BIG_A", ext_big.first);
    pp("EXT_BIG_B", ext_big.second);

    Bounds2D box(Point2D{0.0, 0.0}, Point2D{1.0, 1.0});
    const auto clip = Geometry::clip_line_to_box(Point2D{-1.0, 0.5}, Point2D{2.0, 0.5}, box);
    pb("CLIP_OK", clip.intersects ? 1 : 0);
    pp("CLIP_ENTER", clip.enter);
    pp("CLIP_EXIT", clip.exit);
    const auto miss = Geometry::clip_line_to_box(Point2D{-1.0, 5.0}, Point2D{2.0, 5.0}, box);
    pb("CLIP_MISS", miss.intersects ? 1 : 0);
    pp("CLIP_MISS_E", miss.enter);
    const auto empty = Geometry::clip_line_to_box(o, u, Bounds2D{});
    pb("CLIP_EMPTY", empty.intersects ? 1 : 0);
    const auto bad_line = Geometry::clip_line_to_box(Point2D{qnan(), 0.0}, u, box);
    pb("CLIP_NAN_LINE", bad_line.intersects ? 1 : 0);
    pp("CLIP_NAN_LINE_E", bad_line.enter);
    Bounds2D nbox;
    nbox.empty = false;
    nbox.min_pt = {0.0, 0.0};
    nbox.max_pt = {qnan(), 1.0};
    const auto bad_box = Geometry::clip_line_to_box(Point2D{-1.0, 0.5}, Point2D{2.0, 0.5}, nbox);
    pb("CLIP_NAN_BOX", bad_box.intersects ? 1 : 0);
    pp("CLIP_NAN_BOX_E", bad_box.enter);
    pp("CLIP_NAN_BOX_X", bad_box.exit);
    pb("CLIP_NAN_BOX_FIN", finite_pt(bad_box.enter) && finite_pt(bad_box.exit));

    pb("KIND_LINE", static_cast<int>(Geometry::bulge_kind(o, u, 0.0)));
    pb("KIND_ARC", static_cast<int>(Geometry::bulge_arc(o, u, 1.0, bare) ? 1 : 0));
    pb("KIND_SEMI", static_cast<int>(Geometry::bulge_kind(o, u, 1.0)));
    pb("KIND_NAN", static_cast<int>(Geometry::bulge_kind(o, u, qnan())));
    pb("KIND_FLAT", static_cast<int>(Geometry::bulge_kind(o, Point2D{1e8, 0.0}, 1e-20)));
    pp("MID_ARC", Geometry::bulge_midpoint(o, u, 1.0));
    pp("MID_LINE", Geometry::bulge_midpoint(o, u, 0.0));

    const Bounds2D ab = Geometry::arc_segment_bounds(o, u, 1.0);
    pb("BND_EMPTY", ab.is_empty() ? 1 : 0);
    pp("BND_MIN", ab.min_pt);
    pp("BND_MAX", ab.max_pt);
    const Bounds2D nbnd = Geometry::arc_segment_bounds(Point2D{qnan(), 0.0}, u, 1.0);
    pb("BND_NAN", nbnd.is_empty() ? 1 : 0);
}

void tessellation() {
    const Point2D a{0.0, 0.0};
    const Point2D b{2.0, 0.0};
    BulgeArc arc;
    const bool ok = Geometry::bulge_arc(a, b, 1.0, arc);
    pb("TESS_ARC_OK", ok ? 1 : 0);
    const std::vector<Point2D> fine = Geometry::tessellate_bulge(a, b, 1.0, 0.01);
    pb("TESS_R1_N", static_cast<int>(fine.size()));
    pd("TESS_R1_SAG", max_step_sagitta(fine, arc.center));
    pd("TESS_R1_RAD", max_radial_err(fine, arc.center, arc.radius));
    pb("TESS_R1_ENDS", (fine.front().exact_equal(a) && fine.back().exact_equal(b)) ? 1 : 0);

    const Point2D c{0.0, 0.0};
    const Point2D d{2e8, 0.0};
    BulgeArc big;
    pb("TESS_BIG_OK", Geometry::bulge_arc(c, d, 1.0, big) ? 1 : 0);
    const std::vector<Point2D> cap = Geometry::tessellate_bulge(c, d, 1.0, 0.01);
    pb("TESS_CAP_N", static_cast<int>(cap.size()));
    pd("TESS_CAP_SAG", max_step_sagitta(cap, big.center));

    const Point2D e{0.0, 0.0};
    const Point2D f{10000.0, 0.0};
    BulgeArc sh;
    pb("TESS_SH_OK", Geometry::bulge_arc(e, f, 2.5e-5, sh) ? 1 : 0);
    pd("TESS_SH_R", sh.radius);
    const std::vector<Point2D> shpts = Geometry::tessellate_bulge(e, f, 2.5e-5, 0.01);
    pb("TESS_SH_N", static_cast<int>(shpts.size()));
    pd("TESS_SH_SAG", max_step_sagitta(shpts, sh.center));

    const std::vector<Point2D> tiny = Geometry::tessellate_bulge(c, d, 1.0, 1e-9);
    pb("TESS_TINY_N", static_cast<int>(tiny.size()));
    pd("TESS_TINY_SAG", max_step_sagitta(tiny, big.center));

    const std::vector<Point2D> bad = Geometry::tessellate_bulge(a, b, qnan(), 0.01);
    pb("TESS_NAN_N", static_cast<int>(bad.size()));
    const std::vector<Point2D> negtol = Geometry::tessellate_bulge(a, b, 1.0, -0.01);
    pb("TESS_NEGTOL_N", static_cast<int>(negtol.size()));

    const std::vector<Point2D> poly{{0.0, 0.0}, {2.0, 0.0}, {2.0, 2.0}};
    const std::vector<double> bulges{1.0, 0.0};
    const std::vector<Point2D> loop = Geometry::tessellate_polyline(poly, bulges, false, 0.01);
    pb("POLY_N", static_cast<int>(loop.size()));
    pb("POLY_FRONT", loop.front().exact_equal(poly.front()) ? 1 : 0);
    const std::vector<Point2D> closed = Geometry::tessellate_polyline(poly, bulges, true, 0.01);
    pb("POLY_CLOSED_N", static_cast<int>(closed.size()));
    pb("POLY_CLOSED_DUP", (!closed.empty() && closed.front().exact_equal(closed.back())) ? 1 : 0);
}

}  // namespace

int main() {
    numeric();
    contract();
    tessellation();
    return 0;
}
