// Reviewer post-fix probe (zrev-v1) for ga-angle-clip-offset batch 2.
// Links the Q5-patched kernel; every call goes through the public surface.
#include "kernel.h"

#include <bit>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <span>
#include <vector>

using nscad::kernel::Geometry;
using nscad::kernel::Point2D;
using nscad::kernel::Polygon2D;
using nscad::kernel::offset_edges;

namespace {

const double kNaN = std::numeric_limits<double>::quiet_NaN();
const double kInf = std::numeric_limits<double>::infinity();
const double kNInf = -kInf;
const double kDMax = std::numeric_limits<double>::max();

void show(const char* tag, double v) {
    std::printf("%s value=%.17g isnan=%d isinf=%d finite=%d\n", tag, v,
                std::isnan(v) ? 1 : 0, std::isinf(v) ? 1 : 0, std::isfinite(v) ? 1 : 0);
}

void show_bits(const char* tag, double v) {
    const std::uint64_t b = std::bit_cast<std::uint64_t>(v);
    std::printf("%s bits=0x%016llx\n", tag, static_cast<unsigned long long>(b));
}

void show_ring(const char* tag, const std::vector<Point2D>& r) {
    std::printf("%s size=%zu empty=%d\n", tag, r.size(), r.empty() ? 1 : 0);
    for (std::size_t i = 0; i < r.size(); ++i) {
        std::printf("%s v%zu=%.17g,%.17g\n", tag, i, r[i].x, r[i].y);
    }
}

}  // namespace

int main() {
    const Point2D o{0.0, 0.0};
    const Point2D px{10.0, 0.0};
    const Point2D py{0.0, 10.0};

    // ---- angle: finite contract pins (Q4 ASSERT_NEAR, tol 0.0) ----
    show("ang_axis_x", Geometry::angle(o, px));
    show("ang_axis_y", Geometry::angle(o, py));
    show("ang_coincident", Geometry::angle(Point2D{1.0, 1.0}, Point2D{1.0, 1.0}));
    show_bits("ang_axis_x", Geometry::angle(o, px));
    show_bits("ang_coincident", Geometry::angle(Point2D{1.0, 1.0}, Point2D{1.0, 1.0}));
    show("ang_neg_x", Geometry::angle(o, Point2D{-10.0, 0.0}));

    // ---- angle: non-finite gate ----
    show("ang_from_nan_x", Geometry::angle(Point2D{kNaN, 0.0}, px));
    show("ang_from_nan_y", Geometry::angle(Point2D{0.0, kNaN}, px));
    show("ang_to_nan_x", Geometry::angle(o, Point2D{kNaN, 0.0}));
    show("ang_to_nan_y", Geometry::angle(o, Point2D{0.0, kNaN}));
    show("ang_from_pinf_x", Geometry::angle(Point2D{kInf, 0.0}, o));
    show("ang_from_ninf_x", Geometry::angle(Point2D{kNInf, 0.0}, o));
    show("ang_from_pinf_y", Geometry::angle(Point2D{0.0, kInf}, o));
    show("ang_from_ninf_y", Geometry::angle(Point2D{0.0, kNInf}, o));
    show("ang_to_pinf_x", Geometry::angle(o, Point2D{kInf, 0.0}));
    show("ang_to_ninf_x", Geometry::angle(o, Point2D{kNInf, 0.0}));
    show("ang_to_pinf_y", Geometry::angle(o, Point2D{0.0, kInf}));
    show("ang_to_ninf_y", Geometry::angle(o, Point2D{0.0, kNInf}));

    // ---- angle: dbl_max / overflow and envelope ----
    std::printf("dbl_max label value=%.17g\n", kDMax);
    show("ang_dbl_max_to", Geometry::angle(o, Point2D{kDMax, 0.0}));
    show("ang_dbl_max_span", Geometry::angle(Point2D{-kDMax, 0.0}, Point2D{kDMax, 0.0}));
    show("ang_dbl_max_diag", Geometry::angle(Point2D{-kDMax, -kDMax}, Point2D{kDMax, kDMax}));
    std::printf("envelope coords 100000000 -100000000\n");
    show("ang_env", Geometry::angle(Point2D{-1e8, -1e8}, Point2D{1e8, 1e8}));

    // ---- angle: FrozenBits pins of test_math_migration_geometry ----
    const Point2D fb_from{1.0, 2.0};
    const Point2D fb_tos[4] = {{4.0, 6.0}, {-3.0, 5.0}, {-2.0, -7.0}, {5.0, -1.0}};
    for (int i = 0; i < 4; ++i) {
        char tag[32];
        std::snprintf(tag, sizeof(tag), "ang_frozen_%d", i);
        show_bits(tag, Geometry::angle(fb_from, fb_tos[i]));
    }

    // ---- angle: threshold context across 1e-6 ----
    show("THRESH angle below_eps len=1e-07", Geometry::angle(o, Point2D{1e-7, 1e-7}));
    show("THRESH angle above_eps len=1e-05", Geometry::angle(o, Point2D{1e-5, 1e-5}));

    // ---- signed_area ----
    const std::vector<Point2D> sq{{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}};
    const std::vector<Point2D> cw{{0.0, 0.0}, {0.0, 10.0}, {10.0, 10.0}, {10.0, 0.0}};
    const std::vector<Point2D> two{{0.0, 0.0}, {1.0, 0.0}};
    const std::vector<Point2D> empty;
    const std::vector<Point2D> two_nan{{0.0, 0.0}, {kNaN, 0.0}};
    const std::vector<Point2D> two_inf{{0.0, 0.0}, {kInf, 0.0}};
    const std::vector<Point2D> nan_sq{{0.0, 0.0}, {kNaN, 0.0}, {10.0, 10.0}, {0.0, 10.0}};
    const std::vector<Point2D> inf_sq{{0.0, 0.0}, {kInf, 0.0}, {10.0, 10.0}, {0.0, 10.0}};
    const std::vector<Point2D> ninf_sq{{0.0, 0.0}, {kNInf, 0.0}, {10.0, 10.0}, {0.0, 10.0}};
    const std::vector<Point2D> nan_y{{0.0, 0.0}, {10.0, kNaN}, {10.0, 10.0}, {0.0, 10.0}};
    const std::vector<Point2D> env{{-1e8, -1e8}, {1e8, -1e8}, {1e8, 1e8}, {-1e8, 1e8}};
    const std::vector<Point2D> dmax_sq{{0.0, 0.0}, {kDMax, 0.0}, {kDMax, 1.0}, {0.0, 1.0}};
    const std::vector<Point2D> tiny_lo{{0.0, 0.0}, {1e-7, 0.0}, {1e-7, 1e-7}, {0.0, 1e-7}};
    const std::vector<Point2D> tiny_hi{{0.0, 0.0}, {1e-5, 0.0}, {1e-5, 1e-5}, {0.0, 1e-5}};

    std::printf("ORACLE sa_ccw10 area=%.0f\n", Geometry::signed_area(sq));
    std::printf("ORACLE sa_cw10 area=%.0f\n", Geometry::signed_area(cw));
    std::printf("ORACLE sa_env area=%.0f\n", Geometry::signed_area(env));
    show("sa_ccw", Geometry::signed_area(sq));
    show("sa_cw", Geometry::signed_area(cw));
    show("sa_two", Geometry::signed_area(two));
    show("sa_empty", Geometry::signed_area(empty));
    show("sa_two_nan", Geometry::signed_area(two_nan));
    show("sa_two_inf", Geometry::signed_area(two_inf));
    show("sa_nan_sq", Geometry::signed_area(nan_sq));
    show("sa_inf_sq", Geometry::signed_area(inf_sq));
    show("sa_ninf_sq", Geometry::signed_area(ninf_sq));
    show("sa_nan_y", Geometry::signed_area(nan_y));
    show("sa_env", Geometry::signed_area(env));
    show("sa_dbl_max", Geometry::signed_area(dmax_sq));
    show_bits("sa_ccw", Geometry::signed_area(sq));
    show_bits("sa_two", Geometry::signed_area(two));
    show("THRESH sa below_eps ext=1e-07", Geometry::signed_area(tiny_lo));
    show("THRESH sa above_eps ext=1e-05", Geometry::signed_area(tiny_hi));

    // ---- caller branch outcomes on the Q5 tree ----
    const double a_nan = Geometry::signed_area(nan_sq);
    const double a_inf = Geometry::signed_area(inf_sq);
    const double a_fin = Geometry::signed_area(sq);
    std::printf("branch abs_gt0 nan=%d inf=%d finite=%d\n",
                std::abs(a_nan) > 0.0 ? 1 : 0, std::abs(a_inf) > 0.0 ? 1 : 0,
                std::abs(a_fin) > 0.0 ? 1 : 0);
    std::printf("branch gt0 nan=%d inf=%d finite=%d\n",
                a_nan > 0.0 ? 1 : 0, a_inf > 0.0 ? 1 : 0, a_fin > 0.0 ? 1 : 0);
    std::printf("branch lt0 nan=%d inf=%d finite=%d\n",
                a_nan < 0.0 ? 1 : 0, a_inf < 0.0 ? 1 : 0, a_fin < 0.0 ? 1 : 0);
    show("bulge_two_nan", Geometry::bulge_ring_signed_area(two_nan, std::span<const double>{}));
    show("bulge_sq", Geometry::bulge_ring_signed_area(sq, std::span<const double>{}));
    show("p2d_nan_sq", Polygon2D(nan_sq).signed_area());
    show("p2d_two_nan", Polygon2D(two_nan).signed_area());
    std::printf("arc_gate nan_angle=%d\n", Geometry::is_angle_on_arc(kNaN, 0.0, 1.0) ? 1 : 0);

    // ---- offset_polygon_variable ----
    const std::vector<double> insets{1.0, 1.0, 1.0, 1.0};
    const std::vector<double> excess_nan{1.0, 1.0, 1.0, 1.0, kNaN};
    const std::vector<double> excess_pinf{1.0, 1.0, 1.0, 1.0, kInf};
    const std::vector<double> excess_ninf{1.0, 1.0, 1.0, 1.0, kNInf};
    const std::vector<double> excess_fin{1.0, 1.0, 1.0, 1.0, 2.0};
    const std::vector<double> inspan_nan{1.0, kNaN, 1.0, 1.0};
    const std::vector<double> inspan_inf{1.0, kInf, 1.0, 1.0};
    const std::vector<double> short_in{1.0, 1.0};
    const std::vector<double> tiny_lo_in{1e-7, 1e-7, 1e-7, 1e-7};
    const std::vector<double> tiny_hi_in{1e-5, 1e-5, 1e-5, 1e-5};
    const std::vector<Point2D> env_rect{{-1e8, -1e8}, {1e8, -1e8}, {1e8, 1e8}, {-1e8, 1e8}};

    const std::vector<Point2D> off_ok = Geometry::offset_polygon_variable(sq, insets);
    const std::vector<Point2D> off_env = Geometry::offset_polygon_variable(env_rect, insets);
    std::printf("ORACLE off_sq v0_x=%.17g v0_y=%.17g\n", off_ok[0].x, off_ok[0].y);
    std::printf("ORACLE off_env v0_x=%.17g v0_y=%.17g\n", off_env[0].x, off_env[0].y);
    show_ring("off_ok", off_ok);
    show_ring("off_env", off_env);
    show_ring("off_excess_nan", Geometry::offset_polygon_variable(sq, excess_nan));
    show_ring("off_excess_pinf", Geometry::offset_polygon_variable(sq, excess_pinf));
    show_ring("off_excess_ninf", Geometry::offset_polygon_variable(sq, excess_ninf));
    show_ring("off_excess_fin", Geometry::offset_polygon_variable(sq, excess_fin));
    show_ring("off_inspan_nan", Geometry::offset_polygon_variable(sq, inspan_nan));
    show_ring("off_inspan_inf", Geometry::offset_polygon_variable(sq, inspan_inf));
    show_ring("off_short", Geometry::offset_polygon_variable(sq, short_in));
    show_ring("off_nan_vertex", Geometry::offset_polygon_variable(nan_sq, insets));
    show_ring("THRESH off below_eps inset=1e-07", Geometry::offset_polygon_variable(sq, tiny_lo_in));
    show_ring("THRESH off above_eps inset=1e-05", Geometry::offset_polygon_variable(sq, tiny_hi_in));
    show_ring("off_dbl_max_inset", Geometry::offset_polygon_variable(sq, std::vector<double>{kDMax, 1.0, 1.0, 1.0}));

    const Polygon2D twin_nan = offset_edges(Polygon2D(sq), excess_nan);
    std::printf("twin offset_edges excess_nan size=%zu empty=%d\n",
                twin_nan.vertices.size(), twin_nan.vertices.empty() ? 1 : 0);
    return 0;
}
