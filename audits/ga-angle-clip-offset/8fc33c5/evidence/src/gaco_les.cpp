// Lessons-pass probe for ga-angle-clip-offset unit functions.
#include "nscad/geometry.hpp"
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
using nscad::kernel::TWO_PI;
using nscad::kernel::detail::reduce_large_angle;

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

static void put_pt(const Point2D& p) {
    put(p.x);
    std::fputc(',', stdout);
    put(p.y);
}

int main() {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double pinf = std::numeric_limits<double>::infinity();
    const double ninf = -pinf;

    // F03 normalize_angle: fmod TWO_PI pattern (LES-MATH-001 / LES-MATH-009)
    const double n0 = Geometry::normalize_angle(vd(0.0));
    const double nneg0 = Geometry::normalize_angle(vd(-0.0));
    const double ntwopi = Geometry::normalize_angle(vd(TWO_PI));
    const double n1e7 = Geometry::normalize_angle(vd(1.0e7));
    const double nnan = Geometry::normalize_angle(vd(nan));
    const double npinf = Geometry::normalize_angle(vd(pinf));
    const double nninf = Geometry::normalize_angle(vd(ninf));
    const double r1e7 = reduce_large_angle(vd(1.0e7));
    double r1e7_02 = r1e7;
    if (r1e7_02 < 0.0) {
        r1e7_02 += TWO_PI;
    }
    std::fputs("F03 n0=", stdout);
    put(n0);
    std::fputs(" nneg0=", stdout);
    put(nneg0);
    std::fputs(" ntwopi=", stdout);
    put(ntwopi);
    std::fputs(" n1e7=", stdout);
    put(n1e7);
    std::fputs(" nnan=", stdout);
    put(nnan);
    std::fputs(" npinf=", stdout);
    put(npinf);
    std::fputs(" nninf=", stdout);
    put(nninf);
    std::fputs(" r1e7=", stdout);
    put(r1e7);
    std::fputs(" r1e7_02=", stdout);
    put(r1e7_02);
    std::fputc('\n', stdout);

    // F02 angle: atan2, not sin/cos (LES-MATH-002)
    const double a_east = Geometry::angle(vp(0.0, 0.0), vp(10.0, 0.0));
    const double a_nan = Geometry::angle(vp(nan, 0.0), vp(10.0, 0.0));
    const double a_coin = Geometry::angle(vp(1.0, 1.0), vp(1.0, 1.0));
    std::fputs("F02 east=", stdout);
    put(a_east);
    std::fputs(" nan_from=", stdout);
    put(a_nan);
    std::fputs(" coin=", stdout);
    put(a_coin);
    std::fputc('\n', stdout);

    // F01 signed_area
    const Point2D tri[3] = {vp(0.0, 0.0), vp(4.0, 0.0), vp(0.0, 3.0)};
    const Point2D tri_nan[3] = {vp(0.0, 0.0), vp(nan, 0.0), vp(0.0, 3.0)};
    const double sa = Geometry::signed_area(std::span<const Point2D>(tri, 3));
    const double sa_nan = Geometry::signed_area(std::span<const Point2D>(tri_nan, 3));
    const double sa_two = Geometry::signed_area(std::span<const Point2D>(tri, 2));
    std::fputs("F01 tri=", stdout);
    put(sa);
    std::fputs(" nan=", stdout);
    put(sa_nan);
    std::fputs(" two=", stdout);
    put(sa_two);
    std::fputc('\n', stdout);

    // F04 clip_line_to_box
    const Bounds2D box(vp(0.0, 0.0), vp(10.0, 10.0));
    const Geometry::ClipLineResult clip_ok =
        Geometry::clip_line_to_box(vp(-1.0, 5.0), vp(11.0, 5.0), box);
    const Geometry::ClipLineResult clip_sw =
        Geometry::clip_line_to_box(vp(11.0, 5.0), vp(-1.0, 5.0), box);
    const Geometry::ClipLineResult clip_nanp =
        Geometry::clip_line_to_box(vp(nan, 5.0), vp(5.0, 5.0), box);
    Bounds2D nanbox = box;
    nanbox.min_pt.x = vd(nan);
    const Geometry::ClipLineResult clip_nanbox =
        Geometry::clip_line_to_box(vp(-1.0, 5.0), vp(11.0, 5.0), nanbox);
    std::fputs("F04 ok_hit=", stdout);
    std::printf("%d", clip_ok.intersects ? 1 : 0);
    std::fputs(" ok_en=", stdout);
    put_pt(clip_ok.enter);
    std::fputs(" ok_ex=", stdout);
    put_pt(clip_ok.exit);
    std::fputs(" sw_hit=", stdout);
    std::printf("%d", clip_sw.intersects ? 1 : 0);
    std::fputs(" sw_en=", stdout);
    put_pt(clip_sw.enter);
    std::fputs(" sw_ex=", stdout);
    put_pt(clip_sw.exit);
    std::fputs(" nanp_hit=", stdout);
    std::printf("%d", clip_nanp.intersects ? 1 : 0);
    std::fputs(" nanp_en=", stdout);
    put_pt(clip_nanp.enter);
    std::fputs(" nanbox_hit=", stdout);
    std::printf("%d", clip_nanbox.intersects ? 1 : 0);
    std::fputs(" nanbox_en=", stdout);
    put_pt(clip_nanbox.enter);
    std::fputc('\n', stdout);

    // F05 extend_segment
    const auto ext_ok = Geometry::extend_segment(vp(0.0, 0.0), vp(10.0, 0.0), vd(1.0), vd(1.0));
    const auto ext_nan = Geometry::extend_segment(vp(nan, 0.0), vp(10.0, 0.0), vd(1.0), vd(1.0));
    const auto ext_inf = Geometry::extend_segment(vp(pinf, 0.0), vp(10.0, 0.0), vd(1.0), vd(1.0));
    const auto ext_zero = Geometry::extend_segment(vp(2.0, 3.0), vp(2.0, 3.0), vd(1.0), vd(1.0));
    std::fputs("F05 ok0=", stdout);
    put_pt(ext_ok.first);
    std::fputs(" ok1=", stdout);
    put_pt(ext_ok.second);
    std::fputs(" nan0=", stdout);
    put_pt(ext_nan.first);
    std::fputs(" inf0=", stdout);
    put_pt(ext_inf.first);
    std::fputs(" inf1=", stdout);
    put_pt(ext_inf.second);
    std::fputs(" zero0=", stdout);
    put_pt(ext_zero.first);
    std::fputc('\n', stdout);

    // F06 offset_polygon_variable
    const std::vector<Point2D> sq = {vp(0.0, 0.0), vp(10.0, 0.0), vp(10.0, 10.0), vp(0.0, 10.0)};
    const std::vector<double> ins = {vd(1.0), vd(1.0), vd(1.0), vd(1.0)};
    const std::vector<Point2D> sq_nan = {vp(0.0, 0.0), vp(nan, 0.0), vp(10.0, 10.0), vp(0.0, 10.0)};
    const auto off_ok = Geometry::offset_polygon_variable(sq, ins);
    const auto off_nan = Geometry::offset_polygon_variable(sq_nan, ins);
    std::fputs("F06 ok_n=", stdout);
    std::printf("%zu", off_ok.size());
    std::fputs(" ok0=", stdout);
    if (off_ok.empty()) {
        std::fputs("na,na", stdout);
    } else {
        put_pt(off_ok[0]);
    }
    std::fputs(" nan_n=", stdout);
    std::printf("%zu", off_nan.size());
    std::fputc('\n', stdout);

    return 0;
}
