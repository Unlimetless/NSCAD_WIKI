// Caller-impact probe: reach finite_pt through every CALLER of ga-distance-intersect.
#include "nscad/geometry.hpp"
#include "nscad/policy.hpp"

#include <cmath>
#include <cstdio>
#include <limits>
#include <span>
#include <vector>

using nscad::kernel::Bounds2D;
using nscad::kernel::BulgeArc;
using nscad::kernel::BulgeKind;
using nscad::kernel::Geometry;
using nscad::kernel::Point2D;
using nscad::kernel::policy::MAX_COORDINATE;

static volatile double g_sink = 0.0;

static double vol(double x) {
    g_sink = x;
    return g_sink;
}

static Point2D vp(double x, double y) {
    return Point2D{vol(x), vol(y)};
}

static void print_d(const char* key, double v) {
    if (std::isnan(v)) {
        std::printf(" %s=nan", key);
    } else if (std::isinf(v)) {
        std::printf(" %s=%sinf", key, std::signbit(v) ? "-" : "+");
    } else {
        std::printf(" %s=%a", key, v);
    }
}

static int kind_i(BulgeKind k) {
    return static_cast<int>(k);
}

int main() {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double pinf = std::numeric_limits<double>::infinity();
    const double ninf = -pinf;
    const double dmax = std::numeric_limits<double>::max();
    const double pz = vol(0.0);
    const double nz = vol(-0.0);

    const Bounds2D box{vp(0.0, 0.0), vp(1.0, 1.0)};

    // Finite baselines through each caller.
    {
        const auto clip = Geometry::clip_line_to_box(vp(-1.0, 0.5), vp(2.0, 0.5), box);
        std::printf("clip_finite hit=%d", clip.intersects ? 1 : 0);
        print_d("ex", clip.enter.x);
        print_d("ey", clip.enter.y);
        print_d("xx", clip.exit.x);
        print_d("xy", clip.exit.y);
        std::printf("\n");
    }
    {
        const BulgeKind k = Geometry::bulge_kind(vp(0.0, 0.0), vp(2.0, 0.0), vol(1.0));
        std::printf("bulge_kind_finite kind=%d\n", kind_i(k));
    }
    {
        BulgeArc out{};
        out.radius = vol(9.0);
        const bool ok = Geometry::bulge_arc(vp(0.0, 0.0), vp(2.0, 0.0), vol(1.0), out);
        std::printf("bulge_arc_finite ok=%d", ok ? 1 : 0);
        print_d("r", out.radius);
        print_d("cx", out.center.x);
        print_d("cy", out.center.y);
        print_d("mx", out.midpoint.x);
        print_d("my", out.midpoint.y);
        std::printf("\n");
    }
    {
        const Bounds2D b = Geometry::arc_segment_bounds(vp(0.0, 0.0), vp(2.0, 0.0), vol(1.0));
        std::printf("arc_bounds_finite empty=%d", b.empty ? 1 : 0);
        print_d("minx", b.min_pt.x);
        print_d("miny", b.min_pt.y);
        print_d("maxx", b.max_pt.x);
        print_d("maxy", b.max_pt.y);
        std::printf("\n");
    }
    {
        const std::vector<Point2D> poly{vp(0.0, 0.0), vp(4.0, 0.0), vp(4.0, 3.0), vp(0.0, 3.0)};
        const double insets[4] = {vol(0.0), vol(0.0), vol(0.0), vol(0.0)};
        const auto out = Geometry::offset_polygon_variable(poly, std::span<const double>(insets, 4));
        std::printf("offset_finite n=%zu", out.size());
        if (!out.empty()) {
            print_d("x0", out[0].x);
            print_d("y0", out[0].y);
        }
        std::printf("\n");
    }
    {
        Point2D i1{vol(9.0), vol(9.0)};
        Point2D i2{vol(8.0), vol(8.0)};
        int count = 7;
        const bool ok = Geometry::intersect_line_circle(vp(-2.0, 0.0), vp(2.0, 0.0), vp(0.0, 0.0),
                                                       vol(1.0), i1, i2, count);
        std::printf("line_circle_finite ok=%d count=%d", ok ? 1 : 0, count);
        print_d("i1x", i1.x);
        print_d("i1y", i1.y);
        print_d("i2x", i2.x);
        print_d("i2y", i2.y);
        std::printf("\n");
    }
    {
        Point2D i1{vol(9.0), vol(9.0)};
        Point2D i2{vol(8.0), vol(8.0)};
        int count = 7;
        const bool ok = Geometry::intersect_circle_circle(vp(0.0, 0.0), vol(1.0), vp(1.0, 0.0),
                                                         vol(1.0), i1, i2, count);
        std::printf("circle_circle_finite ok=%d count=%d", ok ? 1 : 0, count);
        print_d("i1x", i1.x);
        print_d("i1y", i1.y);
        print_d("i2x", i2.x);
        print_d("i2y", i2.y);
        std::printf("\n");
    }

    // F01.p.C1 NaN through each caller.
    {
        const auto clip = Geometry::clip_line_to_box(vp(nan, 0.5), vp(2.0, 0.5), box);
        const BulgeKind bk = Geometry::bulge_kind(vp(nan, 0.0), vp(2.0, 0.0), vol(1.0));
        BulgeArc ba{};
        ba.radius = vol(9.0);
        const bool ba_ok = Geometry::bulge_arc(vp(nan, 0.0), vp(2.0, 0.0), vol(1.0), ba);
        const Bounds2D ab = Geometry::arc_segment_bounds(vp(nan, 0.0), vp(2.0, 0.0), vol(1.0));
        const std::vector<Point2D> poly{vp(nan, 0.0), vp(4.0, 0.0), vp(4.0, 3.0), vp(0.0, 3.0)};
        const double insets[4] = {vol(0.0), vol(0.0), vol(0.0), vol(0.0)};
        const auto off = Geometry::offset_polygon_variable(poly, std::span<const double>(insets, 4));
        Point2D i1{vol(9.0), vol(9.0)};
        Point2D i2{vol(8.0), vol(8.0)};
        int lc_count = 7;
        const bool lc = Geometry::intersect_line_circle(vp(nan, 0.0), vp(2.0, 0.0), vp(0.0, 0.0),
                                                       vol(1.0), i1, i2, lc_count);
        Point2D j1{vol(9.0), vol(9.0)};
        Point2D j2{vol(8.0), vol(8.0)};
        int cc_count = 7;
        const bool cc = Geometry::intersect_circle_circle(vp(nan, 0.0), vol(1.0), vp(1.0, 0.0),
                                                         vol(1.0), j1, j2, cc_count);
        std::printf("CELL F01.p.C1 clip=%d bulge_kind=%d bulge_arc=%d bulge_arc_r=%a arc_empty=%d offset_n=%zu line_circle=%d line_count=%d circle_circle=%d circle_count=%d\n",
                    clip.intersects ? 1 : 0, kind_i(bk), ba_ok ? 1 : 0, ba.radius, ab.empty ? 1 : 0,
                    off.size(), lc ? 1 : 0, lc_count, cc ? 1 : 0, cc_count);
    }

    // F01.p.C2 Inf through each caller.
    {
        const auto clip_p = Geometry::clip_line_to_box(vp(pinf, 0.5), vp(2.0, 0.5), box);
        const auto clip_n = Geometry::clip_line_to_box(vp(ninf, 0.5), vp(2.0, 0.5), box);
        const BulgeKind bk_p = Geometry::bulge_kind(vp(pinf, 0.0), vp(2.0, 0.0), vol(1.0));
        const BulgeKind bk_n = Geometry::bulge_kind(vp(ninf, 0.0), vp(2.0, 0.0), vol(1.0));
        BulgeArc ba{};
        ba.radius = vol(9.0);
        const bool ba_ok = Geometry::bulge_arc(vp(pinf, 0.0), vp(2.0, 0.0), vol(1.0), ba);
        const Bounds2D ab = Geometry::arc_segment_bounds(vp(pinf, 0.0), vp(2.0, 0.0), vol(1.0));
        const std::vector<Point2D> poly{vp(pinf, 0.0), vp(4.0, 0.0), vp(4.0, 3.0), vp(0.0, 3.0)};
        const double insets[4] = {vol(0.0), vol(0.0), vol(0.0), vol(0.0)};
        const auto off = Geometry::offset_polygon_variable(poly, std::span<const double>(insets, 4));
        Point2D i1{vol(9.0), vol(9.0)};
        Point2D i2{vol(8.0), vol(8.0)};
        int lc_count = 7;
        const bool lc = Geometry::intersect_line_circle(vp(pinf, 0.0), vp(2.0, 0.0), vp(0.0, 0.0),
                                                       vol(1.0), i1, i2, lc_count);
        Point2D j1{vol(9.0), vol(9.0)};
        Point2D j2{vol(8.0), vol(8.0)};
        int cc_count = 7;
        const bool cc = Geometry::intersect_circle_circle(vp(pinf, 0.0), vol(1.0), vp(1.0, 0.0),
                                                         vol(1.0), j1, j2, cc_count);
        std::printf("CELL F01.p.C2 clip_p=%d clip_n=%d bulge_kind_p=%d bulge_kind_n=%d bulge_arc=%d bulge_arc_r=%a arc_empty=%d offset_n=%zu line_circle=%d line_count=%d circle_circle=%d circle_count=%d\n",
                    clip_p.intersects ? 1 : 0, clip_n.intersects ? 1 : 0, kind_i(bk_p), kind_i(bk_n),
                    ba_ok ? 1 : 0, ba.radius, ab.empty ? 1 : 0, off.size(), lc ? 1 : 0, lc_count,
                    cc ? 1 : 0, cc_count);
    }

    // F01.p.C3 signed zeros through each caller.
    {
        const auto clip = Geometry::clip_line_to_box(vp(pz, nz), vp(1.0, 0.5), box);
        const BulgeKind bk = Geometry::bulge_kind(vp(pz, nz), vp(2.0, 0.0), vol(1.0));
        BulgeArc ba{};
        const bool ba_ok = Geometry::bulge_arc(vp(pz, nz), vp(2.0, 0.0), vol(1.0), ba);
        const Bounds2D ab = Geometry::arc_segment_bounds(vp(pz, nz), vp(2.0, 0.0), vol(1.0));
        const std::vector<Point2D> poly{vp(pz, nz), vp(4.0, 0.0), vp(4.0, 3.0), vp(0.0, 3.0)};
        const double insets[4] = {vol(0.0), vol(0.0), vol(0.0), vol(0.0)};
        const auto off = Geometry::offset_polygon_variable(poly, std::span<const double>(insets, 4));
        Point2D i1{vol(9.0), vol(9.0)};
        Point2D i2{vol(8.0), vol(8.0)};
        int lc_count = 7;
        const bool lc = Geometry::intersect_line_circle(vp(-2.0, pz), vp(2.0, nz), vp(pz, nz),
                                                       vol(1.0), i1, i2, lc_count);
        Point2D j1{vol(9.0), vol(9.0)};
        Point2D j2{vol(8.0), vol(8.0)};
        int cc_count = 7;
        const bool cc = Geometry::intersect_circle_circle(vp(pz, nz), vol(1.0), vp(1.0, 0.0),
                                                         vol(1.0), j1, j2, cc_count);
        std::printf("CELL F01.p.C3 clip=%d bulge_kind=%d bulge_arc=%d arc_empty=%d offset_n=%zu line_circle=%d line_count=%d circle_circle=%d circle_count=%d\n",
                    clip.intersects ? 1 : 0, kind_i(bk), ba_ok ? 1 : 0, ab.empty ? 1 : 0, off.size(),
                    lc ? 1 : 0, lc_count, cc ? 1 : 0, cc_count);
    }

    // F01.p.C4 negative coordinates through each caller.
    {
        const Bounds2D nbox{vp(-4.0, -4.0), vp(-1.0, -1.0)};
        const auto clip = Geometry::clip_line_to_box(vp(-5.0, -2.0), vp(0.0, -2.0), nbox);
        const BulgeKind bk = Geometry::bulge_kind(vp(-4.0, -3.0), vp(-2.0, -3.0), vol(1.0));
        BulgeArc ba{};
        const bool ba_ok = Geometry::bulge_arc(vp(-4.0, -3.0), vp(-2.0, -3.0), vol(1.0), ba);
        const Bounds2D ab = Geometry::arc_segment_bounds(vp(-4.0, -3.0), vp(-2.0, -3.0), vol(1.0));
        const std::vector<Point2D> poly{vp(-4.0, -3.0), vp(0.0, -3.0), vp(0.0, 0.0), vp(-4.0, 0.0)};
        const double insets[4] = {vol(0.0), vol(0.0), vol(0.0), vol(0.0)};
        const auto off = Geometry::offset_polygon_variable(poly, std::span<const double>(insets, 4));
        Point2D i1{vol(9.0), vol(9.0)};
        Point2D i2{vol(8.0), vol(8.0)};
        int lc_count = 7;
        const bool lc = Geometry::intersect_line_circle(vp(-4.0, -3.0), vp(0.0, -3.0), vp(-2.0, -3.0),
                                                       vol(1.0), i1, i2, lc_count);
        Point2D j1{vol(9.0), vol(9.0)};
        Point2D j2{vol(8.0), vol(8.0)};
        int cc_count = 7;
        const bool cc = Geometry::intersect_circle_circle(vp(-2.0, -3.0), vol(1.0), vp(-1.0, -3.0),
                                                         vol(1.0), j1, j2, cc_count);
        std::printf("CELL F01.p.C4 clip=%d bulge_kind=%d bulge_arc=%d arc_empty=%d offset_n=%zu line_circle=%d line_count=%d circle_circle=%d circle_count=%d\n",
                    clip.intersects ? 1 : 0, kind_i(bk), ba_ok ? 1 : 0, ab.empty ? 1 : 0, off.size(),
                    lc ? 1 : 0, lc_count, cc ? 1 : 0, cc_count);
        std::printf("neg_clip");
        print_d("ex", clip.enter.x);
        print_d("ey", clip.enter.y);
        print_d("xx", clip.exit.x);
        print_d("xy", clip.exit.y);
        std::printf("\n");
    }

    // F01.p.C5 scale ends: MAX_COORDINATE and DBL_MAX through each caller.
    {
        const Bounds2D ebox{vp(-MAX_COORDINATE, -1.0), vp(MAX_COORDINATE, 1.0)};
        const auto clip_env = Geometry::clip_line_to_box(vp(-MAX_COORDINATE, 0.0), vp(MAX_COORDINATE, 0.0), ebox);
        const auto clip_dmax = Geometry::clip_line_to_box(vp(dmax, 0.0), vp(0.0, 0.0), box);
        const BulgeKind bk_env = Geometry::bulge_kind(vp(0.0, 0.0), vp(MAX_COORDINATE, 0.0), vol(1.0));
        const BulgeKind bk_dmax = Geometry::bulge_kind(vp(0.0, 0.0), vp(dmax, 0.0), vol(1.0));
        BulgeArc ba_env{};
        const bool ba_env_ok = Geometry::bulge_arc(vp(0.0, 0.0), vp(MAX_COORDINATE, 0.0), vol(1.0), ba_env);
        BulgeArc ba_dmax{};
        ba_dmax.radius = vol(9.0);
        const bool ba_dmax_ok = Geometry::bulge_arc(vp(0.0, 0.0), vp(dmax, 0.0), vol(1.0), ba_dmax);
        const Bounds2D ab_env = Geometry::arc_segment_bounds(vp(0.0, 0.0), vp(MAX_COORDINATE, 0.0), vol(1.0));
        const Bounds2D ab_dmax = Geometry::arc_segment_bounds(vp(0.0, 0.0), vp(dmax, 0.0), vol(1.0));
        const std::vector<Point2D> poly_env{vp(0.0, 0.0), vp(MAX_COORDINATE, 0.0),
                                            vp(MAX_COORDINATE, MAX_COORDINATE), vp(0.0, MAX_COORDINATE)};
        const double insets[4] = {vol(0.0), vol(0.0), vol(0.0), vol(0.0)};
        const auto off_env = Geometry::offset_polygon_variable(poly_env, std::span<const double>(insets, 4));
        const std::vector<Point2D> poly_dmax{vp(0.0, 0.0), vp(dmax, 0.0), vp(dmax, 1.0), vp(0.0, 1.0)};
        const auto off_dmax = Geometry::offset_polygon_variable(poly_dmax, std::span<const double>(insets, 4));
        Point2D i1{vol(9.0), vol(9.0)};
        Point2D i2{vol(8.0), vol(8.0)};
        int lc_count = 7;
        const bool lc_env = Geometry::intersect_line_circle(vp(-MAX_COORDINATE, 0.0), vp(MAX_COORDINATE, 0.0),
                                                           vp(0.0, 0.0), vol(1.0), i1, i2, lc_count);
        Point2D k1{vol(9.0), vol(9.0)};
        Point2D k2{vol(8.0), vol(8.0)};
        int lc_dmax_count = 7;
        const bool lc_dmax = Geometry::intersect_line_circle(vp(dmax, 0.0), vp(0.0, 0.0), vp(0.0, 0.0),
                                                            vol(1.0), k1, k2, lc_dmax_count);
        Point2D j1{vol(9.0), vol(9.0)};
        Point2D j2{vol(8.0), vol(8.0)};
        int cc_count = 7;
        const bool cc_env = Geometry::intersect_circle_circle(vp(0.0, 0.0), vol(1.0), vp(1.0, 0.0),
                                                             vol(1.0), j1, j2, cc_count);
        Point2D m1{vol(9.0), vol(9.0)};
        Point2D m2{vol(8.0), vol(8.0)};
        int cc_dmax_count = 7;
        const bool cc_dmax = Geometry::intersect_circle_circle(vp(dmax, 0.0), vol(1.0), vp(0.0, 0.0),
                                                              vol(1.0), m1, m2, cc_dmax_count);
        const double dist_dmax = Geometry::distance(vp(dmax, 0.0), vp(0.0, 0.0));
        std::printf("CELL F01.p.C5 clip_env=%d clip_dmax=%d bulge_kind_env=%d bulge_kind_dmax=%d bulge_arc_env=%d bulge_arc_dmax=%d bulge_arc_dmax_r=%a arc_env_empty=%d arc_dmax_empty=%d offset_env_n=%zu offset_dmax_n=%zu line_circle_env=%d line_env_count=%d line_circle_dmax=%d line_dmax_count=%d circle_circle_env=%d circle_env_count=%d circle_circle_dmax=%d circle_dmax_count=%d dist_dmax=",
                    clip_env.intersects ? 1 : 0, clip_dmax.intersects ? 1 : 0, kind_i(bk_env),
                    kind_i(bk_dmax), ba_env_ok ? 1 : 0, ba_dmax_ok ? 1 : 0, ba_dmax.radius,
                    ab_env.empty ? 1 : 0, ab_dmax.empty ? 1 : 0, off_env.size(), off_dmax.size(),
                    lc_env ? 1 : 0, lc_count, lc_dmax ? 1 : 0, lc_dmax_count, cc_env ? 1 : 0, cc_count,
                    cc_dmax ? 1 : 0, cc_dmax_count);
        if (std::isnan(dist_dmax)) {
            std::printf("nan\n");
        } else if (std::isinf(dist_dmax)) {
            std::printf("%sinf\n", std::signbit(dist_dmax) ? "-" : "+");
        } else {
            std::printf("%a\n", dist_dmax);
        }
        std::printf("scale_clip_env");
        print_d("ex", clip_env.enter.x);
        print_d("xx", clip_env.exit.x);
        std::printf("\n");
        std::printf("scale_bulge_env");
        print_d("r", ba_env.radius);
        std::printf("\n");
    }

    // Inf endpoint that is SILENT_DROP on closest_point_on_segment, observed only through callers.
    {
        const auto clip = Geometry::clip_line_to_box(vp(pinf, 0.0), vp(1.0, 0.0), box);
        const BulgeKind bk = Geometry::bulge_kind(vp(0.0, 0.0), vp(pinf, 0.0), vol(1.0));
        const Bounds2D ab = Geometry::arc_segment_bounds(vp(0.0, 0.0), vp(pinf, 0.0), vol(0.0));
        std::printf("inf_endpoint clip=%d bulge_kind=%d arc_empty=%d\n",
                    clip.intersects ? 1 : 0, kind_i(bk), ab.empty ? 1 : 0);
    }

    return 0;
}
