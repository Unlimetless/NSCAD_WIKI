// Probe driver for ga-bulge-arc batch 2. Calls the real kernel functions.
#include "nscad/geometry.hpp"
#include "nscad/policy.hpp"

#include <cmath>
#include <iomanip>
#include <iostream>
#include <limits>
#include <span>
#include <vector>

using nscad::kernel::BulgeArc;
using nscad::kernel::BulgeKind;
using nscad::kernel::Geometry;
using nscad::kernel::Point2D;

namespace {

const double kNaN = std::numeric_limits<double>::quiet_NaN();
const double kInf = std::numeric_limits<double>::infinity();
const double kNInf = -kInf;
const double kDMax = std::numeric_limits<double>::max();

void print_d(const char* name, double v) {
    std::cout << name << "=" << std::setprecision(17) << v
              << " nan=" << (std::isnan(v) ? 1 : 0)
              << " inf=" << (std::isinf(v) ? 1 : 0)
              << " finite=" << (std::isfinite(v) ? 1 : 0) << "\n";
}

int kind_code(BulgeKind k) {
    if (k == BulgeKind::Straight) {
        return 0;
    }
    if (k == BulgeKind::Arc) {
        return 1;
    }
    return 2;
}

void print_seg(const char* tag, const Point2D& p1, const Point2D& p2, double bulge) {
    const double area = Geometry::bulge_segment_area(p1, p2, bulge);
    const double len = Geometry::bulge_segment_length(p1, p2, bulge);
    const Point2D mid = Geometry::bulge_midpoint(p1, p2, bulge);
    const BulgeKind kind = Geometry::bulge_kind(p1, p2, bulge);
    BulgeArc arc;
    const bool ok = Geometry::bulge_arc(p1, p2, bulge, arc);
    std::cout << tag << " kind=" << kind_code(kind) << " arc_ok=" << (ok ? 1 : 0) << "\n";
    print_d("  area", area);
    print_d("  length", len);
    print_d("  mid_x", mid.x);
    print_d("  mid_y", mid.y);
}

void print_ring(const char* tag, std::span<const Point2D> pts, std::span<const double> bulges) {
    const double area = Geometry::bulge_ring_signed_area(pts, bulges);
    const double shoelace = Geometry::signed_area(pts);
    std::cout << tag << " n=" << pts.size() << " nb=" << bulges.size() << "\n";
    print_d("  ring", area);
    print_d("  signed_area", shoelace);
}

}  // namespace

int main() {
    const Point2D o{0.0, 0.0};
    const Point2D p2{2.0, 0.0};
    const Point2D p2y{2.0, 4.0};

    std::cout << "=== finite keep ===\n";
    print_seg("straight0", o, p2, 0.0);
    print_seg("straight_1e6", o, p2, 1e-6);
    print_seg("straight_m1e6", o, p2, -1e-6);
    print_seg("arc_2e6", o, p2, 2e-6);
    print_seg("arc_m2e6", o, p2, -2e-6);
    print_seg("semi", o, p2, 1.0);
    print_seg("semi_neg", o, p2, -1.0);
    print_seg("tiny_1e13", o, p2y, 1e-13);
    print_seg("degen_short", Point2D{0.0, 0.0}, Point2D{1e-6, 0.0}, 3.0);
    print_seg("env_semi", Point2D{-1e8, 0.0}, Point2D{1e8, 0.0}, 1.0);
    print_seg("maxcoord_semi", Point2D{0.0, 0.0}, Point2D{nscad::kernel::policy::MAX_COORDINATE, 0.0}, 1.0);
    print_seg("sum_overflow_mid_straight", Point2D{1.5e308, 0.0}, Point2D{1.5e308, 0.0}, 0.0);
    print_seg("sum_overflow_mid_degen", Point2D{1.5e308, 0.0}, Point2D{1.5e308, 5e-7}, 5.0);

    std::cout << "=== nan inf points and bulge ===\n";
    print_seg("nan_p1x", Point2D{kNaN, 0.0}, p2, 1.0);
    print_seg("nan_p1y", Point2D{0.0, kNaN}, p2, 1.0);
    print_seg("nan_p2x", o, Point2D{kNaN, 0.0}, 1.0);
    print_seg("nan_p2y", o, Point2D{2.0, kNaN}, 1.0);
    print_seg("inf_p1x", Point2D{kInf, 0.0}, p2, 1.0);
    print_seg("ninf_p1x", Point2D{kNInf, 0.0}, p2, 1.0);
    print_seg("inf_p2y", o, Point2D{2.0, kInf}, 1.0);
    print_seg("ninf_p2y", o, Point2D{2.0, kNInf}, 1.0);
    print_seg("nan_bulge", o, p2, kNaN);
    print_seg("inf_bulge", o, p2, kInf);
    print_seg("ninf_bulge", o, p2, kNInf);

    std::cout << "=== overflow ===\n";
    print_seg("dmax_p1x", Point2D{kDMax, 0.0}, p2, 1.0);
    print_seg("dmax_p2x", o, Point2D{kDMax, 0.0}, 1.0);
    print_seg("dmax_bulge", o, p2, kDMax);
    print_seg("bulge_1e300", o, p2, 1e300);
    print_seg("chord_overflow", Point2D{1.0e308, 0.0}, Point2D{-1.0e308, 0.0}, 1.0);

    const std::vector<Point2D> donut{{0.0, 0.0}, {2.0, 0.0}};
    const std::vector<double> donut_b{1.0, 1.0};
    const std::vector<double> donut_nan0{kNaN, 1.0};
    const std::vector<double> donut_nan1{1.0, kNaN};
    const std::vector<double> donut_pinf0{kInf, 1.0};
    const std::vector<double> donut_ninf0{kNInf, 1.0};
    const std::vector<double> donut_pinf1{1.0, kInf};
    const std::vector<double> donut_ninf1{1.0, kNInf};
    const std::vector<double> donut_dmax0{kDMax, 1.0};
    const std::vector<double> donut_maxc0{nscad::kernel::policy::MAX_COORDINATE, 1.0};
    const std::vector<double> excess_nan{1.0, 1.0, kNaN};
    const std::vector<double> excess_pinf{1.0, 1.0, kInf};
    const std::vector<double> excess_ninf{1.0, 1.0, kNInf};
    const std::vector<double> excess_finite{1.0, 1.0, 0.5};

    const std::vector<Point2D> square{{0.0, 0.0}, {2.0, 0.0}, {2.0, 2.0}, {0.0, 2.0}};
    const std::vector<double> square_zero{0.0, 0.0, 0.0, 0.0};
    const std::vector<double> square_nan0{kNaN, 0.0, 0.0, 0.0};
    const std::vector<double> square_semi{1.0, 0.0, 0.0, 0.0};
    const std::vector<double> square_excess_nan{1.0, 0.0, 0.0, 0.0, kNaN};
    const std::vector<double> empty_b;

    const std::vector<Point2D> one_finite{{3.0, 4.0}};
    const std::vector<Point2D> one_nan{{kNaN, 4.0}};
    const std::vector<Point2D> one_nan_y{{3.0, kNaN}};
    const std::vector<Point2D> one_inf{{kInf, 4.0}};
    const std::vector<double> one_b{1.0};
    const std::vector<Point2D> empty_pts;
    const std::vector<Point2D> two_nan{{kNaN, 0.0}, {2.0, 0.0}};
    const std::vector<Point2D> two_dmax{{0.0, 0.0}, {kDMax, 0.0}};
    const std::vector<Point2D> two_maxc{{0.0, 0.0}, {nscad::kernel::policy::MAX_COORDINATE, 0.0}};
    const std::vector<Point2D> env_two{{-1e8, 0.0}, {1e8, 0.0}};
    const std::vector<Point2D> square_nan_pt{{kNaN, 0.0}, {2.0, 0.0}, {2.0, 2.0}, {0.0, 2.0}};

    std::cout << "=== rings ===\n";
    print_ring("donut_11", donut, donut_b);
    print_ring("donut_nan0", donut, donut_nan0);
    print_ring("donut_nan1", donut, donut_nan1);
    print_ring("donut_pinf0", donut, donut_pinf0);
    print_ring("donut_ninf0", donut, donut_ninf0);
    print_ring("donut_pinf1", donut, donut_pinf1);
    print_ring("donut_ninf1", donut, donut_ninf1);
    print_ring("donut_dmax0", donut, donut_dmax0);
    print_ring("donut_maxc0", donut, donut_maxc0);
    print_ring("donut_excess_nan", donut, excess_nan);
    print_ring("donut_excess_pinf", donut, excess_pinf);
    print_ring("donut_excess_ninf", donut, excess_ninf);
    print_ring("donut_excess_finite", donut, excess_finite);
    print_ring("square_zero", square, square_zero);
    print_ring("square_empty_b", square, empty_b);
    print_ring("square_nan0", square, square_nan0);
    print_ring("square_semi", square, square_semi);
    print_ring("square_excess_nan", square, square_excess_nan);
    print_ring("one_finite", one_finite, one_b);
    print_ring("one_nan_x", one_nan, one_b);
    print_ring("one_nan_y", one_nan_y, one_b);
    print_ring("one_inf", one_inf, one_b);
    print_ring("empty_pts", empty_pts, empty_b);
    print_ring("two_nan_pt", two_nan, donut_b);
    print_ring("two_dmax", two_dmax, donut_b);
    print_ring("two_maxc", two_maxc, donut_b);
    print_ring("env_two", env_two, donut_b);
    print_ring("square_nan_pt", square_nan_pt, square_zero);

    std::cout << "=== threshold straddle ===\n";
    print_seg("below_eps_1e6", o, p2, 1e-6);
    print_seg("above_eps_2e6", o, p2, 2e-6);
    print_d("geom_eps", nscad::kernel::policy::GEOMETRIC_EPS);
    print_d("max_coord", nscad::kernel::policy::MAX_COORDINATE);
    return 0;
}
