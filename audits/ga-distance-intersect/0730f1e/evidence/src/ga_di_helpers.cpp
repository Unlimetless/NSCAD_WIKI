// Probe: unit functions vs internal helpers for ga-distance-intersect.
#include "nscad/geometry.hpp"
#include "nscad/policy.hpp"
#include "internal/polygon_boolean_internal.hpp"
#include "internal/tolerance.hpp"

#include <cmath>
#include <cstdio>
#include <limits>

using nscad::kernel::Geometry;
using nscad::kernel::Point2D;
using nscad::kernel::detail::param_on_segment;
using nscad::kernel::internal::closest_on_segment;
using nscad::kernel::policy::GEOMETRIC_EPS;

static volatile double g_sink = 0.0;

static double vol(double x) {
    g_sink = x;
    return g_sink;
}

int main() {
    const double nan = std::numeric_limits<double>::quiet_NaN();

    // Long segment: 5 mm past the start is t = -5e-7.
    // intersect_segments uses a dimensionless GEOMETRIC_EPS window on t.
    // param_on_segment scales the same-point distance by length.
    {
        const Point2D p1{vol(0.0), vol(0.0)};
        const Point2D p2{vol(10000.0), vol(0.0)};
        const Point2D p3{vol(-0.005), vol(-1.0)};
        const Point2D p4{vol(-0.005), vol(1.0)};
        Point2D hit{vol(9.0), vol(9.0)};
        const bool iseg = Geometry::intersect_segments(p1, p2, p3, p4, hit);
        const double t = vol(-0.005) / vol(10000.0);
        const bool pos = param_on_segment(t, vol(10000.0));
        const bool inline_win = (t >= -GEOMETRIC_EPS) && (t <= 1.0 + GEOMETRIC_EPS);
        std::printf("long_iseg %d pos %d inline %d t %.17g hitx %.17g hity %.17g\n",
                    iseg ? 1 : 0, pos ? 1 : 0, inline_win ? 1 : 0, t, hit.x, hit.y);
    }

    // Same 5 mm past the start of a 1 m segment: t = -0.005, both reject.
    {
        const Point2D p1{vol(0.0), vol(0.0)};
        const Point2D p2{vol(1.0), vol(0.0)};
        const Point2D p3{vol(-0.005), vol(-1.0)};
        const Point2D p4{vol(-0.005), vol(1.0)};
        Point2D hit{vol(9.0), vol(9.0)};
        const bool iseg = Geometry::intersect_segments(p1, p2, p3, p4, hit);
        const double t = vol(-0.005) / vol(1.0);
        const bool pos = param_on_segment(t, vol(1.0));
        std::printf("short_iseg %d pos %d t %.17g\n", iseg ? 1 : 0, pos ? 1 : 0, t);
    }

    // 0.5 um past the start of a 1 m segment: t = -5e-7, both accept.
    {
        const Point2D p1{vol(0.0), vol(0.0)};
        const Point2D p2{vol(1.0), vol(0.0)};
        const Point2D p3{vol(-5.0e-7), vol(-1.0)};
        const Point2D p4{vol(-5.0e-7), vol(1.0)};
        Point2D hit{vol(9.0), vol(9.0)};
        const bool iseg = Geometry::intersect_segments(p1, p2, p3, p4, hit);
        const double t = vol(-5.0e-7) / vol(1.0);
        const bool pos = param_on_segment(t, vol(1.0));
        std::printf("um_iseg %d pos %d t %.17g hitx %.17g\n",
                    iseg ? 1 : 0, pos ? 1 : 0, t, hit.x);
    }

    // segments_overlap on a 10000 m line with 5 mm axial gap past the end.
    {
        const bool ov = Geometry::segments_overlap(
            Point2D{vol(0.0), vol(0.0)}, Point2D{vol(10000.0), vol(0.0)},
            Point2D{vol(10000.005), vol(0.0)}, Point2D{vol(10001.0), vol(0.0)});
        const double t_end = vol(10000.005) / vol(10000.0);
        const bool pos = param_on_segment(t_end, vol(10000.0));
        std::printf("long_overlap %d pos_end %d t %.17g\n", ov ? 1 : 0, pos ? 1 : 0, t_end);
    }

    // NaN query point: Geometry closest vs internal closest_on_segment.
    {
        const Point2D p{vol(nan), vol(0.0)};
        const Point2D a{vol(0.0), vol(0.0)};
        const Point2D b{vol(1.0), vol(0.0)};
        const Point2D g = Geometry::closest_point_on_segment(p, a, b);
        const Point2D h = closest_on_segment(p, a, b);
        std::printf("closest_nan geom_fin %d %d helper_fin %d %d helper_x %.17g\n",
                    std::isfinite(g.x) ? 1 : 0, std::isfinite(g.y) ? 1 : 0,
                    std::isfinite(h.x) ? 1 : 0, std::isfinite(h.y) ? 1 : 0, h.x);
    }

    // Horizontal segment: helper writes stored y; Geometry uses a + v * t.
    {
        const Point2D p{vol(1.0), vol(2.0)};
        const Point2D a{vol(0.0), vol(0.0)};
        const Point2D b{vol(4.0), vol(0.0)};
        const Point2D g = Geometry::closest_point_on_segment(p, a, b);
        const Point2D h = closest_on_segment(p, a, b);
        std::printf("closest_h geom %.17g %.17g helper %.17g %.17g\n", g.x, g.y, h.x, h.y);
    }

    // Finite gate: siblings intersect_lines / intersect_segments vs others.
    {
        const Point2D n{vol(nan), vol(0.0)};
        const Point2D z{vol(0.0), vol(0.0)};
        const Point2D o{vol(1.0), vol(0.0)};
        Point2D hit{vol(3.0), vol(3.0)};
        const bool lines = Geometry::intersect_lines(n, o, z, o, hit);
        const bool segs = Geometry::intersect_segments(n, o, z, o, hit);
        const bool ov = Geometry::segments_overlap(n, o, z, o);
        const double d = Geometry::distance(n, z);
        const Point2D c = Geometry::closest_point_on_segment(n, z, o);
        const double ds = Geometry::distance_to_segment(n, z, o);
        std::printf("nan_gate lines %d segs %d overlap %d dist_fin %d closest_fin %d dseg_fin %d\n",
                    lines ? 1 : 0, segs ? 1 : 0, ov ? 1 : 0,
                    std::isfinite(d) ? 1 : 0, std::isfinite(c.x) ? 1 : 0,
                    std::isfinite(ds) ? 1 : 0);
    }

    return 0;
}
