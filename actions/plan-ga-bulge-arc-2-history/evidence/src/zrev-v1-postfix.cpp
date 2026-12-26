// Independent reviewer probe: ga-bulge-arc batch 2 Q5-tree post-fix.
// Calls Geometry::bulge_segment_area and Geometry::bulge_ring_signed_area
// on the --plan patched kernel. No local copy of either function.
#include "nscad/geometry.hpp"
#include "nscad/policy.hpp"

#include <cmath>
#include <cstdint>
#include <cstring>
#include <iomanip>
#include <iostream>
#include <limits>
#include <vector>

using nscad::kernel::BulgeArc;
using nscad::kernel::BulgeKind;
using nscad::kernel::Geometry;
using nscad::kernel::Point2D;

namespace {

const double kQuietNan = std::numeric_limits<double>::quiet_NaN();
const double kPosInf = std::numeric_limits<double>::infinity();
const double kNegInf = -kPosInf;
const double kDblMax = std::numeric_limits<double>::max();

std::uint64_t bits_of(double v) {
    std::uint64_t bits = 0;
    std::memcpy(&bits, &v, sizeof(bits));
    return bits;
}

void emit_val(const char* tag, double v) {
    std::cout << tag << " val=" << std::setprecision(17) << v
              << " nan=" << (std::isnan(v) ? 1 : 0)
              << " inf=" << (std::isinf(v) ? 1 : 0)
              << " finite=" << (std::isfinite(v) ? 1 : 0)
              << " bits=0x" << std::hex << bits_of(v) << std::dec << "\n";
}

void emit_area(const char* tag, const Point2D& p1, const Point2D& p2, double bulge) {
    const double area = Geometry::bulge_segment_area(p1, p2, bulge);
    emit_val(tag, area);
}

void emit_ring(const char* tag, const std::vector<Point2D>& pts,
               const std::vector<double>& bulges) {
    const double area = Geometry::bulge_ring_signed_area(pts, bulges);
    emit_val(tag, area);
}

}  // namespace

int main() {
    const Point2D origin{0.0, 0.0};
    const Point2D east2{2.0, 0.0};
    const std::vector<Point2D> donut{{0.0, 0.0}, {2.0, 0.0}};
    const std::vector<Point2D> square{{0.0, 0.0}, {2.0, 0.0}, {2.0, 2.0}, {0.0, 2.0}};

    std::cout << "=== TEST_CASE BulgeSegmentArea_InvalidInputsReturnNaN ===\n";
    emit_area("seg_nan_bulge", origin, east2, kQuietNan);
    emit_area("seg_pinf_bulge", origin, east2, kPosInf);
    emit_area("seg_ninf_bulge", origin, east2, kNegInf);
    emit_area("seg_nan_p1x", Point2D{kQuietNan, 0.0}, east2, 1.0);
    emit_area("seg_nan_p1y", Point2D{0.0, kQuietNan}, east2, 1.0);
    emit_area("seg_nan_p2x", origin, Point2D{kQuietNan, 0.0}, 1.0);
    emit_area("seg_nan_p2y", origin, Point2D{2.0, kQuietNan}, 1.0);
    emit_area("seg_pinf_p1x", Point2D{kPosInf, 0.0}, east2, 1.0);
    emit_area("seg_ninf_p1x", Point2D{kNegInf, 0.0}, east2, 1.0);
    emit_area("seg_pinf_p2y", origin, Point2D{2.0, kPosInf}, 1.0);
    emit_area("seg_ninf_p2y", origin, Point2D{2.0, kNegInf}, 1.0);
    emit_area("seg_dblmax_p1x", Point2D{kDblMax, 0.0}, east2, 1.0);
    emit_area("seg_dblmax_p2x", origin, Point2D{kDblMax, 0.0}, 1.0);
    emit_area("seg_dblmax_bulge", origin, east2, kDblMax);
    emit_area("seg_1e300_bulge", origin, east2, 1e300);
    emit_area("seg_chord_overflow", Point2D{1.0e308, 0.0}, Point2D{-1.0e308, 0.0}, 1.0);
    emit_area("seg_straight0", origin, east2, 0.0);
    emit_area("seg_straight_1e6", origin, east2, 1e-6);
    emit_area("seg_arc_2e6", origin, east2, 2e-6);
    std::cout << "kind_degen_short="
              << (Geometry::bulge_kind(origin, Point2D{1e-6, 0.0}, 3.0) == BulgeKind::Degenerate
                      ? 1
                      : 0)
              << "\n";
    emit_area("seg_degen_short", origin, Point2D{1e-6, 0.0}, 3.0);
    emit_area("seg_semi", origin, east2, 1.0);
    emit_area("seg_semi_neg", origin, east2, -1.0);
    emit_area("seg_env_semi", Point2D{-1e8, 0.0}, Point2D{1e8, 0.0}, 1.0);
    emit_area("seg_env_semi_negx", Point2D{1e8, 0.0}, Point2D{-1e8, 0.0}, 1.0);
    emit_area("seg_sum_overflow_straight", Point2D{1.5e308, 0.0}, Point2D{1.5e308, 0.0}, 0.0);

    std::cout << "=== TEST_CASE BulgeRingSignedArea_InvalidInputsReturnNaN ===\n";
    emit_ring("ring_nan0", donut, std::vector<double>{kQuietNan, 1.0});
    emit_ring("ring_nan1", donut, std::vector<double>{1.0, kQuietNan});
    emit_ring("ring_pinf0", donut, std::vector<double>{kPosInf, 1.0});
    emit_ring("ring_ninf0", donut, std::vector<double>{kNegInf, 1.0});
    emit_ring("ring_pinf1", donut, std::vector<double>{1.0, kPosInf});
    emit_ring("ring_ninf1", donut, std::vector<double>{1.0, kNegInf});
    emit_ring("ring_square_nan0", square, std::vector<double>{kQuietNan, 0.0, 0.0, 0.0});
    emit_ring("ring_one_nan_x", std::vector<Point2D>{{kQuietNan, 4.0}}, std::vector<double>{1.0});
    emit_ring("ring_one_nan_y", std::vector<Point2D>{{3.0, kQuietNan}}, std::vector<double>{1.0});
    emit_ring("ring_one_pinf_x", std::vector<Point2D>{{kPosInf, 4.0}}, std::vector<double>{1.0});
    emit_val("signed_area_one_nan_x", Geometry::signed_area(std::vector<Point2D>{{kQuietNan, 4.0}}));
    emit_ring("ring_excess_nan", donut, std::vector<double>{1.0, 1.0, kQuietNan});
    emit_ring("ring_excess_pinf", donut, std::vector<double>{1.0, 1.0, kPosInf});
    emit_ring("ring_excess_ninf", donut, std::vector<double>{1.0, 1.0, kNegInf});
    emit_ring("ring_square_excess_nan", square,
              std::vector<double>{1.0, 0.0, 0.0, 0.0, kQuietNan});
    emit_ring("ring_two_dmax", std::vector<Point2D>{{0.0, 0.0}, {kDblMax, 0.0}},
              std::vector<double>{1.0, 1.0});
    emit_ring("ring_dmax_bulge", donut, std::vector<double>{kDblMax, 1.0});
    emit_ring("ring_donut_11", donut, std::vector<double>{1.0, 1.0});
    emit_ring("ring_square_zero", square, std::vector<double>{0.0, 0.0, 0.0, 0.0});
    emit_ring("ring_square_empty", square, std::vector<double>{});
    emit_ring("ring_one_finite", std::vector<Point2D>{{3.0, 4.0}}, std::vector<double>{1.0});
    emit_ring("ring_empty", std::vector<Point2D>{}, std::vector<double>{});
    emit_ring("ring_excess_finite", donut, std::vector<double>{1.0, 1.0, 0.5});
    emit_ring("ring_env_two", std::vector<Point2D>{{-1e8, 0.0}, {1e8, 0.0}},
              std::vector<double>{1.0, 1.0});
    emit_ring("ring_maxc_bulge", donut,
              std::vector<double>{nscad::kernel::policy::MAX_COORDINATE, 1.0});
    emit_ring("ring_two_maxc",
              std::vector<Point2D>{{0.0, 0.0}, {nscad::kernel::policy::MAX_COORDINATE, 0.0}},
              std::vector<double>{1.0, 1.0});
    emit_ring("ring_square_semi", square, std::vector<double>{1.0, 0.0, 0.0, 0.0});

    std::cout << "=== envelope cad 1e8 ===\n";
    emit_val("cad_plus_1e8", 1e8);
    emit_val("cad_minus_1e8", -1e8);
    emit_area("seg_plus_1e8_chord", origin, Point2D{1e8, 0.0}, 1.0);
    emit_area("seg_minus_1e8_chord", origin, Point2D{-1e8, 0.0}, 1.0);

    std::cout << "=== dbl_max overflow ===\n";
    emit_val("dbl_max", kDblMax);
    emit_area("overflow_dblmax_area", origin, east2, kDblMax);

    std::cout << "=== nan inf returns ===\n";
    emit_area("nan_area", origin, east2, kQuietNan);
    emit_area("inf_area", origin, east2, kPosInf);
    emit_ring("nan_ring", donut, std::vector<double>{kQuietNan, 1.0});
    emit_ring("inf_ring", donut, std::vector<double>{kPosInf, 1.0});

    std::cout << "=== threshold straddle 1e-6 ===\n";
    const double below = std::nextafter(1e-6, 0.0);
    const double above = std::nextafter(1e-6, 1.0);
    emit_val("eps_geometric", nscad::kernel::policy::GEOMETRIC_EPS);
    emit_area("below_eps_nextafter", origin, east2, below);
    emit_area("at_eps_1e6", origin, east2, 1e-6);
    emit_area("above_eps_nextafter", origin, east2, above);
    emit_area("above_eps_2e6", origin, east2, 2e-6);
    emit_area("straddle_short_1e4", origin, east2, 1e-4);
    std::cout << "kind_below="
              << static_cast<int>(Geometry::bulge_kind(origin, east2, below)) << "\n";
    std::cout << "kind_at="
              << static_cast<int>(Geometry::bulge_kind(origin, east2, 1e-6)) << "\n";
    std::cout << "kind_above="
              << static_cast<int>(Geometry::bulge_kind(origin, east2, above)) << "\n";
    std::cout << "zero_straight_area_is_zero="
              << ((bits_of(Geometry::bulge_segment_area(origin, east2, 0.0)) == bits_of(0.0))
                      ? 1
                      : 0)
              << "\n";
    std::cout << "square_area_is_four="
              << ((bits_of(Geometry::bulge_ring_signed_area(
                       square, std::vector<double>{0.0, 0.0, 0.0, 0.0})) == bits_of(4.0))
                      ? 1
                      : 0)
              << "\n";

    std::cout << "=== bulge_arc oracle anchors ===\n";
    BulgeArc arc;
    const bool semi_ok = Geometry::bulge_arc(origin, east2, 1.0, arc);
    std::cout << "semi_arc_ok=" << (semi_ok ? 1 : 0) << "\n";
    emit_val("semi_mid_x", arc.midpoint.x);
    emit_val("semi_mid_y", arc.midpoint.y);
    emit_val("semi_radius", arc.radius);
    emit_val("semi_sweep", arc.sweep);
    BulgeArc env;
    const bool env_ok = Geometry::bulge_arc(Point2D{-1e8, 0.0}, Point2D{1e8, 0.0}, 1.0, env);
    std::cout << "env_arc_ok=" << (env_ok ? 1 : 0) << "\n";
    emit_val("env_mid_x", env.midpoint.x);
    emit_val("env_mid_y", env.midpoint.y);
    emit_val("env_radius", env.radius);
    emit_val("square_signed_area", Geometry::signed_area(square));
    emit_area("seg_long_5e13", Point2D{-1e7, 0.0}, Point2D{1e7, 0.0}, 5e-13);
    emit_area("seg_neg_2e6", origin, east2, -2e-6);
    emit_area("seg_straight_m1e6", origin, east2, -1e-6);
    return 0;
}
