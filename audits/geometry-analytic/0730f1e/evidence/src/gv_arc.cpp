#include "nscad/geometry.hpp"
#include "nscad/policy.hpp"
#include "internal/tolerance.hpp"

#include <cmath>
#include <cstdio>
#include <limits>

int main() {
    using nscad::kernel::Geometry;
    using nscad::kernel::PI;
    using nscad::kernel::Point2D;
    using nscad::kernel::policy::ANGLE_EPS;
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double inf = std::numeric_limits<double>::infinity();

    // F4: fixed ANGLE_EPS wedge past the arc end and before the arc start.
    {
        const double arc_end = 1e-8;
        const double past = arc_end + 0.5 * ANGLE_EPS;
        const bool on_past = Geometry::is_angle_on_arc(past, 0.0, arc_end);
        std::printf("F4_PASTEND %d %.17g %.17g %.17g\n", on_past ? 1 : 0, past - arc_end,
                    (past - arc_end) * 1e8, nscad::kernel::detail::arc_angle_tol(1e8));
        const double before = -0.5 * ANGLE_EPS;
        const bool on_before = Geometry::is_angle_on_arc(before, 0.0, arc_end);
        std::printf("F4_WRAP %d %.17g %.17g\n", on_before ? 1 : 0, before, (0.0 - before) * 1e8);
        const bool on_two = Geometry::is_angle_on_arc(arc_end + 2.0 * ANGLE_EPS, 0.0, arc_end);
        std::printf("F4_TWOEPS %d\n", on_two ? 1 : 0);
    }

    // F5: negative bulge (clockwise arc) through bulge_to_arc + is_angle_on_arc.
    {
        Point2D c{7.25, -7.25};
        double r = 7.25, s = 7.25, e = 7.25;
        const bool ok = Geometry::bulge_to_arc(Point2D{0.0, 0.0}, Point2D{1.0, 0.0}, -1.0, c, r, s, e);
        std::printf("F5_NEG %d %.17g %.17g %.17g %.17g %.17g\n", ok ? 1 : 0, c.x, c.y, r, s, e);
        const Point2D mid = Geometry::bulge_midpoint(Point2D{0.0, 0.0}, Point2D{1.0, 0.0}, -1.0);
        std::printf("F5_NEG_MID %.17g %.17g\n", mid.x, mid.y);
        const bool top = Geometry::is_angle_on_arc(0.5 * PI, s, e);
        const bool bot = Geometry::is_angle_on_arc(1.5 * PI, s, e);
        std::printf("F5_NEG_ON %d %d\n", top ? 1 : 0, bot ? 1 : 0);
        Point2D i1{7.25, -7.25}, i2{7.25, -7.25};
        int count = 99;
        const bool ok2 = Geometry::intersect_line_arc(Point2D{0.5, -1.0}, Point2D{0.5, 1.0}, c, r, s, e, i1, i2, count);
        std::printf("F5_NEG_LA %d %d %.17g %.17g %.17g %.17g\n", ok2 ? 1 : 0, count, i1.x, i1.y, i2.x, i2.y);
    }
    // F5: positive bulge for comparison.
    {
        Point2D c{7.25, -7.25};
        double r = 7.25, s = 7.25, e = 7.25;
        const bool ok = Geometry::bulge_to_arc(Point2D{0.0, 0.0}, Point2D{1.0, 0.0}, 1.0, c, r, s, e);
        std::printf("F5_POS %d %.17g %.17g %.17g %.17g %.17g\n", ok ? 1 : 0, c.x, c.y, r, s, e);
        const Point2D mid = Geometry::bulge_midpoint(Point2D{0.0, 0.0}, Point2D{1.0, 0.0}, 1.0);
        std::printf("F5_POS_MID %.17g %.17g\n", mid.x, mid.y);
    }
    // F5: quarter circle with a negative bulge.
    {
        const double b = -(std::sqrt(2.0) - 1.0);
        Point2D c{7.25, -7.25};
        double r = 7.25, s = 7.25, e = 7.25;
        const bool ok = Geometry::bulge_to_arc(Point2D{0.0, 0.0}, Point2D{1.0, 0.0}, b, c, r, s, e);
        std::printf("F5_QUARTER %d %.17g %.17g %.17g %.17g %.17g\n", ok ? 1 : 0, c.x, c.y, r, s, e);
        const Point2D mid = Geometry::bulge_midpoint(Point2D{0.0, 0.0}, Point2D{1.0, 0.0}, b);
        std::printf("F5_QUARTER_MID %.17g %.17g\n", mid.x, mid.y);
        const double mid_angle = std::atan2(mid.y - c.y, mid.x - c.x);
        const bool on = Geometry::is_angle_on_arc(mid_angle, s, e);
        std::printf("F5_QUARTER_ON %d %.17g\n", on ? 1 : 0, mid_angle);
    }

    // F6: normalize_angle.
    std::printf("F6_1E7 %.17g\n", Geometry::normalize_angle(1e7));
    std::printf("F6_ZERO %.17g\n", Geometry::normalize_angle(0.0));
    std::printf("F6_NEGZERO %.17g\n", Geometry::normalize_angle(-0.0));
    std::printf("F6_ONE %.17g\n", Geometry::normalize_angle(1.0));
    std::printf("F6_NEGONE %.17g\n", Geometry::normalize_angle(-1.0));
    std::printf("F6_NAN %.17g\n", Geometry::normalize_angle(nan));
    std::printf("F6_INF %.17g\n", Geometry::normalize_angle(inf));
    std::printf("F6_NEGINF %.17g\n", Geometry::normalize_angle(-inf));
    return 0;
}
