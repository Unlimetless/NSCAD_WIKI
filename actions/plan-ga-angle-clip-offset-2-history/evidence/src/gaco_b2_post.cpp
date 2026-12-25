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

void print_d(const char* name, double v) {
    std::printf("%s=%.17g nan=%d inf=%d finite=%d\n", name, v,
                std::isnan(v) ? 1 : 0, std::isinf(v) ? 1 : 0,
                std::isfinite(v) ? 1 : 0);
}

void print_bits(const char* name, double v) {
    const std::uint64_t bits = std::bit_cast<std::uint64_t>(v);
    std::printf("%s_bits=0x%016llx\n", name, static_cast<unsigned long long>(bits));
}

void print_off(const char* name, const std::vector<Point2D>& r) {
    std::printf("%s_n=%zu empty=%d\n", name, r.size(), r.empty() ? 1 : 0);
    if (!r.empty()) {
        std::printf("%s_v0=%.17g,%.17g\n", name, r[0].x, r[0].y);
        if (r.size() > 1) {
            std::printf("%s_v1=%.17g,%.17g\n", name, r[1].x, r[1].y);
        }
    }
}

}  // namespace

int main() {
    const Point2D o{0.0, 0.0};
    const Point2D px{10.0, 0.0};
    const Point2D py{0.0, 10.0};

    print_d("ang_x", Geometry::angle(o, px));
    print_d("ang_y", Geometry::angle(o, py));
    print_d("ang_coin", Geometry::angle(Point2D{1.0, 1.0}, Point2D{1.0, 1.0}));
    print_d("ang_from_nanx", Geometry::angle(Point2D{kNaN, 0.0}, px));
    print_d("ang_from_nany", Geometry::angle(Point2D{0.0, kNaN}, px));
    print_d("ang_from_pinfx", Geometry::angle(Point2D{kInf, 0.0}, o));
    print_d("ang_from_ninfx", Geometry::angle(Point2D{kNInf, 0.0}, o));
    print_d("ang_from_pinfy", Geometry::angle(Point2D{0.0, kInf}, o));
    print_d("ang_from_ninfy", Geometry::angle(Point2D{0.0, kNInf}, o));
    print_d("ang_to_nanx", Geometry::angle(o, Point2D{kNaN, 0.0}));
    print_d("ang_to_nany", Geometry::angle(o, Point2D{0.0, kNaN}));
    print_d("ang_to_pinfx", Geometry::angle(o, Point2D{kInf, 0.0}));
    print_d("ang_to_ninfx", Geometry::angle(o, Point2D{kNInf, 0.0}));
    print_d("ang_to_pinfy", Geometry::angle(o, Point2D{0.0, kInf}));
    print_d("ang_to_ninfy", Geometry::angle(o, Point2D{0.0, kNInf}));
    print_d("ang_dmax", Geometry::angle(o, Point2D{kDMax, 0.0}));
    print_d("ang_env", Geometry::angle(Point2D{-1e8, -1e8}, Point2D{1e8, 1e8}));
    print_d("ang_neg", Geometry::angle(o, Point2D{-10.0, 0.0}));
    print_d("ang_szero", Geometry::angle(Point2D{-0.0, -0.0}, Point2D{0.0, 0.0}));

    const Point2D from{1.0, 2.0};
    const Point2D tos[4] = {{4.0, 6.0}, {-3.0, 5.0}, {-2.0, -7.0}, {5.0, -1.0}};
    print_bits("ang_fb0", Geometry::angle(from, tos[0]));
    print_bits("ang_fb1", Geometry::angle(from, tos[1]));
    print_bits("ang_fb2", Geometry::angle(from, tos[2]));
    print_bits("ang_fb3", Geometry::angle(from, tos[3]));

    const std::vector<Point2D> sq{{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}};
    const std::vector<Point2D> cw{{0.0, 0.0}, {0.0, 10.0}, {10.0, 10.0}, {10.0, 0.0}};
    const std::vector<Point2D> two{{0.0, 0.0}, {1.0, 0.0}};
    const std::vector<Point2D> two_nan{{0.0, 0.0}, {kNaN, 0.0}};
    const std::vector<Point2D> two_inf{{0.0, 0.0}, {kInf, 0.0}};
    const std::vector<Point2D> nan_sq{{0.0, 0.0}, {kNaN, 0.0}, {10.0, 10.0}, {0.0, 10.0}};
    const std::vector<Point2D> inf_sq{{0.0, 0.0}, {kInf, 0.0}, {10.0, 10.0}, {0.0, 10.0}};
    const std::vector<Point2D> ninf_sq{{0.0, 0.0}, {kNInf, 0.0}, {10.0, 10.0}, {0.0, 10.0}};
    const std::vector<Point2D> nan_y{{0.0, 0.0}, {10.0, kNaN}, {10.0, 10.0}, {0.0, 10.0}};
    const std::vector<Point2D> env{{ -1e8, -1e8}, {1e8, -1e8}, {1e8, 1e8}, {-1e8, 1e8}};
    const std::vector<Point2D> dmax_sq{{0.0, 0.0}, {kDMax, 0.0}, {kDMax, 1.0}, {0.0, 1.0}};
    const std::vector<Point2D> empty;

    print_d("sa_sq", Geometry::signed_area(sq));
    print_d("sa_cw", Geometry::signed_area(cw));
    print_d("sa_two", Geometry::signed_area(two));
    print_d("sa_empty", Geometry::signed_area(empty));
    print_d("sa_two_nan", Geometry::signed_area(two_nan));
    print_d("sa_two_inf", Geometry::signed_area(two_inf));
    print_d("sa_nan", Geometry::signed_area(nan_sq));
    print_d("sa_inf", Geometry::signed_area(inf_sq));
    print_d("sa_ninf", Geometry::signed_area(ninf_sq));
    print_d("sa_nan_y", Geometry::signed_area(nan_y));
    print_d("sa_env", Geometry::signed_area(env));
    print_d("sa_dmax", Geometry::signed_area(dmax_sq));
    print_d("p2d_nan", Polygon2D(nan_sq).signed_area());
    print_d("p2d_two_nan", Polygon2D(two_nan).signed_area());

    const double sa_nan = Geometry::signed_area(nan_sq);
    std::printf("caller_abs_gt0=%d caller_gt0=%d caller_lt0=%d\n",
                std::abs(sa_nan) > 0.0 ? 1 : 0, sa_nan > 0.0 ? 1 : 0,
                sa_nan < 0.0 ? 1 : 0);
    const double sa_sq = Geometry::signed_area(sq);
    std::printf("finite_abs_gt0=%d finite_gt0=%d finite_lt0=%d\n",
                std::abs(sa_sq) > 0.0 ? 1 : 0, sa_sq > 0.0 ? 1 : 0,
                sa_sq < 0.0 ? 1 : 0);

    print_d("bulge_sq", Geometry::bulge_ring_signed_area(sq, std::span<const double>{}));
    print_d("bulge_two_nan", Geometry::bulge_ring_signed_area(two_nan, std::span<const double>{}));
    print_d("bulge_nan", Geometry::bulge_ring_signed_area(nan_sq, std::span<const double>{}));

    const std::vector<double> insets{1.0, 1.0, 1.0, 1.0};
    const std::vector<double> excess_nan{1.0, 1.0, 1.0, 1.0, kNaN};
    const std::vector<double> excess_pinf{1.0, 1.0, 1.0, 1.0, kInf};
    const std::vector<double> excess_ninf{1.0, 1.0, 1.0, 1.0, kNInf};
    const std::vector<double> excess_fin{1.0, 1.0, 1.0, 1.0, 2.0};
    const std::vector<double> inspan_nan{1.0, kNaN, 1.0, 1.0};
    const std::vector<double> inspan_inf{1.0, kInf, 1.0, 1.0};
    const std::vector<double> short_in{1.0, 1.0};
    const std::vector<double> env_in{1.0, 1.0, 1.0, 1.0};
    const std::vector<Point2D> env_rect{{-1e8, -1e8}, {1e8, -1e8}, {1e8, 1e8}, {-1e8, 1e8}};

    print_off("off_ok", Geometry::offset_polygon_variable(sq, insets));
    print_off("off_excess_nan", Geometry::offset_polygon_variable(sq, excess_nan));
    print_off("off_excess_pinf", Geometry::offset_polygon_variable(sq, excess_pinf));
    print_off("off_excess_ninf", Geometry::offset_polygon_variable(sq, excess_ninf));
    print_off("off_excess_fin", Geometry::offset_polygon_variable(sq, excess_fin));
    print_off("off_inspan_nan", Geometry::offset_polygon_variable(sq, inspan_nan));
    print_off("off_inspan_inf", Geometry::offset_polygon_variable(sq, inspan_inf));
    print_off("off_short", Geometry::offset_polygon_variable(sq, short_in));
    print_off("off_env", Geometry::offset_polygon_variable(env_rect, env_in));

    const Polygon2D oe_nan = offset_edges(Polygon2D(sq), excess_nan);
    const Polygon2D oe_ok = offset_edges(Polygon2D(sq), insets);
    std::printf("oe_ok_n=%zu oe_excess_nan_n=%zu oe_excess_nan_empty=%d\n",
                oe_ok.vertices.size(), oe_nan.vertices.size(),
                oe_nan.vertices.empty() ? 1 : 0);

    std::printf("arc_nan=%d\n",
                Geometry::is_angle_on_arc(kNaN, 0.0, 1.0) ? 1 : 0);
    return 0;
}
