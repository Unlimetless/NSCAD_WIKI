// Follow-up sibling measurements for ga-distance-intersect.
#include "nscad/geometry.hpp"
#include "nscad/policy.hpp"
#include "internal/polygon_boolean_internal.hpp"

#include <cmath>
#include <cstdio>
#include <limits>

using nscad::kernel::Geometry;
using nscad::kernel::Point2D;
using nscad::kernel::internal::closest_on_segment;
using nscad::kernel::policy::PARALLEL_REL_TOL;

static double vol(double x) {
    volatile double v = x;
    return v;
}
static Point2D P(double x, double y) { return Point2D{vol(x), vol(y)}; }
static double qnan() { return std::numeric_limits<double>::quiet_NaN(); }
static double pinf() { return std::numeric_limits<double>::infinity(); }

int main() {
    const Point2D nanx{vol(qnan()), vol(0.0)};
    const Point2D nany{vol(0.0), vol(qnan())};
    const Point2D infp{vol(pinf()), vol(0.0)};

    // Near-parallel: print the line hit so the segment miss is visible.
    {
        const Point2D d1a = P(0, 0);
        const Point2D d1b = P(1, 0);
        const double ang = PARALLEL_REL_TOL;
        const Point2D d2a = P(0, 1);
        const Point2D d2b = P(1, 1.0 + ang);
        Point2D o5{vol(7.0), vol(6.0)};
        Point2D o6{vol(7.0), vol(6.0)};
        const bool l_near = Geometry::intersect_lines(d1a, d1b, d2a, d2b, o5);
        const bool s_near = Geometry::intersect_segments(d1a, d1b, d2a, d2b, o6);
        std::printf("F05_near_parallel ok=%d x=%.17g y=%.17g\n", l_near ? 1 : 0, o5.x, o5.y);
        std::printf("F06_near_parallel ok=%d out_x=%.17g out_y=%.17g\n", s_near ? 1 : 0, o6.x, o6.y);
        const bool ov_near = Geometry::segments_overlap(d1a, d1b, d2a, d2b);
        std::printf("F07_near_parallel %d\n", ov_near ? 1 : 0);
    }

    // Tiny segment interior foot.
    {
        const Point2D a = P(0, 0);
        const Point2D b = P(1e-7, 0);
        const Point2D q = P(5e-8, 1);
        const Point2D g = Geometry::closest_point_on_segment(q, a, b);
        const Point2D h = closest_on_segment(q, a, b);
        std::printf("F03_tiny_interior x=%.17g y=%.17g\n", g.x, g.y);
        std::printf("F03_helper_tiny_interior x=%.17g y=%.17g\n", h.x, h.y);
        std::printf("F04_tiny_interior %.17g\n", Geometry::distance_to_segment(q, a, b));
    }

    // Length below GEOMETRIC_EPS: F06 vs F07 vs F03.
    {
        Point2D o6{vol(7.0), vol(6.0)};
        const bool s_short = Geometry::intersect_segments(P(0, 0), P(5e-7, 0), P(2.5e-7, -1), P(2.5e-7, 1), o6);
        std::printf("F06_len_below_eps ok=%d x=%.17g y=%.17g\n", s_short ? 1 : 0, o6.x, o6.y);
        const bool ov_short = Geometry::segments_overlap(P(0, 0), P(5e-7, 0), P(0, 0), P(1, 0));
        std::printf("F07_len_below_eps %d\n", ov_short ? 1 : 0);
        const Point2D c = Geometry::closest_point_on_segment(P(2.5e-7, 1), P(0, 0), P(5e-7, 0));
        std::printf("F03_len_below_eps x=%.17g y=%.17g\n", c.x, c.y);
        Point2D o5{vol(7.0), vol(6.0)};
        const bool l_short = Geometry::intersect_lines(P(0, 0), P(5e-7, 0), P(2.5e-7, -1), P(2.5e-7, 1), o5);
        std::printf("F05_len_below_eps ok=%d x=%.17g y=%.17g\n", l_short ? 1 : 0, o5.x, o5.y);
    }

    // F07 NaN/Inf on each endpoint; F05/F06 already reject any non-finite endpoint.
    {
        std::printf("F07_nan_p1 %d\n", Geometry::segments_overlap(nanx, P(4, 0), P(2, 0), P(6, 0)) ? 1 : 0);
        std::printf("F07_nan_p2 %d\n", Geometry::segments_overlap(P(0, 0), nanx, P(2, 0), P(6, 0)) ? 1 : 0);
        std::printf("F07_nan_p3 %d\n", Geometry::segments_overlap(P(0, 0), P(4, 0), nanx, P(6, 0)) ? 1 : 0);
        std::printf("F07_nan_p4 %d\n", Geometry::segments_overlap(P(0, 0), P(4, 0), P(2, 0), nanx) ? 1 : 0);
        std::printf("F07_nany_p1 %d\n", Geometry::segments_overlap(nany, P(4, 0), P(2, 0), P(6, 0)) ? 1 : 0);
        std::printf("F07_inf_p1 %d\n", Geometry::segments_overlap(infp, P(4, 0), P(2, 0), P(6, 0)) ? 1 : 0);
        std::printf("F07_inf_p2 %d\n", Geometry::segments_overlap(P(0, 0), infp, P(2, 0), P(6, 0)) ? 1 : 0);
        std::printf("F07_inf_p3 %d\n", Geometry::segments_overlap(P(0, 0), P(4, 0), infp, P(6, 0)) ? 1 : 0);
        std::printf("F07_inf_p4 %d\n", Geometry::segments_overlap(P(0, 0), P(4, 0), P(2, 0), infp) ? 1 : 0);
    }

    // Distance family NaN on the second point.
    {
        std::printf("F02_nan_b %.17g finite=%d\n", Geometry::distance(P(0, 0), nanx),
                    std::isfinite(Geometry::distance(P(0, 0), nanx)) ? 1 : 0);
        const Point2D c = Geometry::closest_point_on_segment(P(1, 1), P(0, 0), nanx);
        std::printf("F03_nan_seg_b x=%.17g y=%.17g\n", c.x, c.y);
        std::printf("F04_nan_seg_b %.17g finite=%d\n", Geometry::distance_to_segment(P(1, 1), P(0, 0), nanx),
                    std::isfinite(Geometry::distance_to_segment(P(1, 1), P(0, 0), nanx)) ? 1 : 0);
    }

    // F06 clamp vs true miss on 1 m and 1e6 m.
    {
        Point2D o6{vol(7.0), vol(6.0)};
        const bool a = Geometry::intersect_segments(P(0, 0), P(1, 0), P(-5e-7, -1), P(-5e-7, 1), o6);
        std::printf("F06_clamp_1m ok=%d x=%.17g y=%.17g\n", a ? 1 : 0, o6.x, o6.y);
        o6 = Point2D{vol(7.0), vol(6.0)};
        const bool b = Geometry::intersect_segments(P(0, 0), P(1e6, 0), P(-0.5, -1), P(-0.5, 1), o6);
        std::printf("F06_clamp_1e6_half_m ok=%d x=%.17g y=%.17g\n", b ? 1 : 0, o6.x, o6.y);
        o6 = Point2D{vol(7.0), vol(6.0)};
        const bool c = Geometry::intersect_segments(P(0, 0), P(1e6, 0), P(-5e-7, -1), P(-5e-7, 1), o6);
        std::printf("F06_clamp_1e6_half_um ok=%d x=%.17g y=%.17g\n", c ? 1 : 0, o6.x, o6.y);
        const bool ov = Geometry::segments_overlap(P(0, 0), P(1e6, 0), P(-0.5, 0), P(0.5, 0));
        std::printf("F07_half_m_before_start %d\n", ov ? 1 : 0);
        const bool ov2 = Geometry::segments_overlap(P(0, 0), P(1e6, 0), P(-5e-7, 0), P(0.5, 0));
        std::printf("F07_half_um_before_start %d\n", ov2 ? 1 : 0);
    }

    return 0;
}
