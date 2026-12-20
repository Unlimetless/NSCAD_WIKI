// Probe of ga-distance-intersect batch 2 functions at the current nscad commit.
#include "nscad/geometry.hpp"
#include "nscad/policy.hpp"
#include "internal/tolerance.hpp"

#include <bit>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <limits>

using nscad::kernel::Geometry;
using nscad::kernel::Point2D;
using nscad::kernel::detail::param_on_segment;
using nscad::kernel::policy::GEOMETRIC_EPS;
using nscad::kernel::policy::MAX_COORDINATE;

namespace {

volatile double g_nan = std::numeric_limits<double>::quiet_NaN();
volatile double g_inf = std::numeric_limits<double>::infinity();
volatile double g_ninf = -std::numeric_limits<double>::infinity();
volatile double g_dmax = std::numeric_limits<double>::max();

double nan_v() { return g_nan; }
double inf_v() { return g_inf; }
double ninf_v() { return g_ninf; }
double dmax_v() { return g_dmax; }

void print_pt(const char* tag, bool ok, const Point2D& hit, const Point2D& before) {
    const int preserved =
        (std::bit_cast<std::uint64_t>(hit.x) == std::bit_cast<std::uint64_t>(before.x) &&
         std::bit_cast<std::uint64_t>(hit.y) == std::bit_cast<std::uint64_t>(before.y))
            ? 1
            : 0;
    std::printf("%s ok=%d hit=(%.17g,%.17g) preserved=%d finite=%d\n",
                tag, ok ? 1 : 0, hit.x, hit.y, preserved,
                (std::isfinite(hit.x) && std::isfinite(hit.y)) ? 1 : 0);
}

void print_bool(const char* tag, bool v) {
    std::printf("%s %d\n", tag, v ? 1 : 0);
}

}  // namespace

int main() {
    const Point2D seed{7.0, 7.0};

    // --- ACT-GEOMETRY-024: output preservation and NaN parallel bypass ---
    {
        Point2D hit = seed;
        const bool ok = Geometry::intersect_lines(
            Point2D{1e308, 0.0}, Point2D{1.7e308, 1e308},
            Point2D{0.0, 0.0}, Point2D{0.0, 0.0}, hit);
        print_pt("il_nan_bypass", ok, hit, seed);
    }
    {
        Point2D hit = seed;
        const bool ok = Geometry::intersect_lines(
            Point2D{1e308, 0.0}, Point2D{1e308, 1.0},
            Point2D{0.0, 0.0}, Point2D{1.0, 2.0}, hit);
        print_pt("il_overflow_write", ok, hit, seed);
    }
    {
        Point2D hit = seed;
        const bool ok = Geometry::intersect_lines(
            Point2D{nan_v(), 0.0}, Point2D{2.0, 2.0},
            Point2D{0.0, 2.0}, Point2D{2.0, 0.0}, hit);
        print_pt("il_nan_p1", ok, hit, seed);
    }
    {
        Point2D hit = seed;
        const bool ok = Geometry::intersect_lines(
            Point2D{0.0, 0.0}, Point2D{10.0, 0.0},
            Point2D{0.0, 5.0}, Point2D{10.0, 5.0}, hit);
        print_pt("il_parallel", ok, hit, seed);
    }
    {
        Point2D hit = seed;
        const bool ok = Geometry::intersect_segments(
            Point2D{1e308, 0.0}, Point2D{1.7e308, 1e308},
            Point2D{0.0, 0.0}, Point2D{0.0, 0.0}, hit);
        print_pt("is_nan_bypass", ok, hit, seed);
    }
    {
        Point2D hit{0.0, 0.0};
        const bool ok = Geometry::intersect_lines(
            Point2D{0.0, 0.0}, Point2D{2.0, 2.0},
            Point2D{0.0, 2.0}, Point2D{2.0, 0.0}, hit);
        print_pt("il_diag", ok, hit, Point2D{0.0, 0.0});
        Point2D alias = Point2D{0.0, 0.0};
        const bool ok_alias = Geometry::intersect_lines(alias, Point2D{2.0, 2.0},
                                                       Point2D{0.0, 2.0}, Point2D{2.0, 0.0}, alias);
        print_pt("il_alias_p1", ok_alias, alias, Point2D{0.0, 0.0});
    }

    // --- ACT-GEOMETRY-025: DBL_MAX intermediate overflow vs envelope ---
    {
        Point2D hit = seed;
        const bool ok = Geometry::intersect_lines(
            Point2D{-dmax_v(), 0.0}, Point2D{dmax_v(), 0.0},
            Point2D{0.0, -1.0}, Point2D{0.0, 1.0}, hit);
        print_pt("il_dmax_cross", ok, hit, seed);
    }
    {
        Point2D hit = seed;
        const bool ok = Geometry::intersect_segments(
            Point2D{-dmax_v(), 0.0}, Point2D{dmax_v(), 0.0},
            Point2D{0.0, -1.0}, Point2D{0.0, 1.0}, hit);
        print_pt("is_dmax_cross", ok, hit, seed);
    }
    {
        Point2D hit = seed;
        const bool ok = Geometry::intersect_lines(
            Point2D{-MAX_COORDINATE, 0.0}, Point2D{MAX_COORDINATE, 0.0},
            Point2D{0.0, -MAX_COORDINATE}, Point2D{0.0, MAX_COORDINATE}, hit);
        print_pt("il_env_cross", ok, hit, seed);
    }
    {
        Point2D hit = seed;
        const bool ok = Geometry::intersect_segments(
            Point2D{-MAX_COORDINATE, 0.0}, Point2D{MAX_COORDINATE, 0.0},
            Point2D{0.0, -1.0}, Point2D{0.0, 1.0}, hit);
        print_pt("is_env_cross", ok, hit, seed);
    }
    {
        Point2D hit = seed;
        const bool ok = Geometry::intersect_segments(
            Point2D{-1.0, 0.0}, Point2D{dmax_v(), 0.0},
            Point2D{0.0, -1.0}, Point2D{0.0, 1.0}, hit);
        print_pt("is_dmax_p2", ok, hit, seed);
    }

    // --- ACT-GEOMETRY-026: dimensionless window ---
    {
        Point2D hit = seed;
        const bool ok = Geometry::intersect_segments(
            Point2D{0.0, 0.0}, Point2D{1e6, 0.0},
            Point2D{-0.5, -1.0}, Point2D{-0.5, 1.0}, hit);
        print_pt("is_1e6_miss_start", ok, hit, seed);
        const double t = -0.5 / 1e6;
        std::printf("param_1e6_miss_start t=%.17g on=%d\n", t, param_on_segment(t, 1e6) ? 1 : 0);
    }
    {
        Point2D hit = seed;
        const bool ok = Geometry::intersect_segments(
            Point2D{0.0, 0.0}, Point2D{1e6, 0.0},
            Point2D{1000000.5, -1.0}, Point2D{1000000.5, 1.0}, hit);
        print_pt("is_1e6_miss_end", ok, hit, seed);
    }
    {
        Point2D hit = seed;
        const bool ok = Geometry::intersect_segments(
            Point2D{0.0, 0.0}, Point2D{0.1, 0.0},
            Point2D{0.1 + 5e-7, -1.0}, Point2D{0.1 + 5e-7, 1.0}, hit);
        print_pt("is_0p1_half_um", ok, hit, seed);
        const double t = (0.1 + 5e-7) / 0.1;
        std::printf("param_0p1_half_um t=%.17g on=%d\n", t, param_on_segment(t, 0.1) ? 1 : 0);
    }
    {
        Point2D hit = seed;
        const bool ok = Geometry::intersect_segments(
            Point2D{-MAX_COORDINATE, 0.0}, Point2D{MAX_COORDINATE, 0.0},
            Point2D{MAX_COORDINATE + 0.5, -1.0}, Point2D{MAX_COORDINATE + 0.5, 1.0}, hit);
        print_pt("is_1e8_miss_end", ok, hit, seed);
    }
    {
        Point2D hit = seed;
        const bool ok = Geometry::intersect_segments(
            Point2D{0.0, 0.0}, Point2D{10000.0, 0.0},
            Point2D{-0.005, -1.0}, Point2D{-0.005, 1.0}, hit);
        print_pt("is_10km_5mm", ok, hit, seed);
    }
    {
        Point2D hit = seed;
        const bool ok = Geometry::intersect_segments(
            Point2D{0.0, 0.0}, Point2D{1.0, 0.0},
            Point2D{-5e-7, -1.0}, Point2D{-5e-7, 1.0}, hit);
        print_pt("is_1m_half_um", ok, hit, seed);
    }
    {
        Point2D hit{0.0, 0.0};
        const bool ok = Geometry::intersect_segments(
            Point2D{0.0, 5.0}, Point2D{10.0, 5.0},
            Point2D{5.0, 0.0}, Point2D{5.0, 10.0}, hit);
        print_pt("is_unit_cross", ok, hit, Point2D{0.0, 0.0});
    }
    {
        Point2D hit = seed;
        const bool ok = Geometry::intersect_segments(
            Point2D{0.0, 0.0}, Point2D{2.0, 0.0},
            Point2D{2.0, 0.0}, Point2D{2.0, 2.0}, hit);
        print_pt("is_endpoint_touch", ok, hit, seed);
    }
    {
        Point2D hit = seed;
        const bool ok = Geometry::intersect_segments(
            Point2D{0.0, 0.0}, Point2D{10.0, 0.0},
            Point2D{5.0, 0.0}, Point2D{5.0, 5.0}, hit);
        print_pt("is_t_junction", ok, hit, seed);
    }

    // --- ACT-GEOMETRY-027: zero-length and short-segment split ---
    {
        Point2D hit = seed;
        const bool ok = Geometry::intersect_segments(
            Point2D{1.0, 1.0}, Point2D{1.0, 1.0},
            Point2D{0.0, 0.0}, Point2D{2.0, 2.0}, hit);
        print_pt("is_zero_on_seg", ok, hit, seed);
    }
    {
        Point2D hit = seed;
        const bool ok = Geometry::intersect_segments(
            Point2D{2.0, 0.0}, Point2D{2.0, 0.0},
            Point2D{0.0, 0.0}, Point2D{4.0, 0.0}, hit);
        print_pt("is_zero_on_horiz", ok, hit, seed);
    }
    {
        Point2D hit = seed;
        const bool ok = Geometry::intersect_segments(
            Point2D{4.0, 0.0}, Point2D{4.0, 0.0},
            Point2D{0.0, 0.0}, Point2D{4.0, 0.0}, hit);
        print_pt("is_zero_at_end", ok, hit, seed);
    }
    {
        Point2D hit{0.0, 0.0};
        const bool ok = Geometry::intersect_segments(
            Point2D{0.0, 0.0}, Point2D{5e-7, 0.0},
            Point2D{2.5e-7, -1.0}, Point2D{2.5e-7, 1.0}, hit);
        print_pt("is_short_5e7_cross", ok, hit, Point2D{0.0, 0.0});
    }
    print_bool("ov_short_5e7", Geometry::segments_overlap(
        Point2D{0.0, 0.0}, Point2D{5e-7, 0.0},
        Point2D{0.0, 0.0}, Point2D{5e-7, 0.0}));
    {
        Point2D hit = seed;
        const bool ok = Geometry::intersect_segments(
            Point2D{0.0, 0.0}, Point2D{10.0, 0.0},
            Point2D{2.0, 0.0}, Point2D{8.0, 0.0}, hit);
        print_pt("is_collinear_overlap", ok, hit, seed);
    }
    print_bool("ov_collinear_overlap", Geometry::segments_overlap(
        Point2D{0.0, 0.0}, Point2D{10.0, 0.0},
        Point2D{2.0, 0.0}, Point2D{8.0, 0.0}));

    // --- ACT-GEOMETRY-028: non-finite segments_overlap ---
    const Point2D a1{0.0, 0.0};
    const Point2D a2{4.0, 0.0};
    const Point2D b1{2.0, 0.0};
    const Point2D b2{3.0, 0.0};
    print_bool("ov_finite", Geometry::segments_overlap(a1, a2, b1, b2));
    print_bool("ov_nan_p1x", Geometry::segments_overlap(Point2D{nan_v(), 0.0}, a2, b1, b2));
    print_bool("ov_nan_p1y", Geometry::segments_overlap(Point2D{0.0, nan_v()}, a2, b1, b2));
    print_bool("ov_nan_p2x", Geometry::segments_overlap(a1, Point2D{nan_v(), 0.0}, b1, b2));
    print_bool("ov_nan_p2y", Geometry::segments_overlap(a1, Point2D{4.0, nan_v()}, b1, b2));
    print_bool("ov_nan_p3x", Geometry::segments_overlap(a1, a2, Point2D{nan_v(), 0.0}, b2));
    print_bool("ov_nan_p3y", Geometry::segments_overlap(a1, a2, Point2D{2.0, nan_v()}, b2));
    print_bool("ov_nan_p4x", Geometry::segments_overlap(a1, a2, b1, Point2D{nan_v(), 0.0}));
    print_bool("ov_nan_p4y", Geometry::segments_overlap(a1, a2, b1, Point2D{3.0, nan_v()}));
    print_bool("ov_inf_p1x", Geometry::segments_overlap(Point2D{inf_v(), 0.0}, a2, b1, b2));
    print_bool("ov_ninf_p1x", Geometry::segments_overlap(Point2D{ninf_v(), 0.0}, a2, b1, b2));
    print_bool("ov_inf_p2x", Geometry::segments_overlap(a1, Point2D{inf_v(), 0.0}, b1, b2));
    print_bool("ov_ninf_p2x", Geometry::segments_overlap(a1, Point2D{ninf_v(), 0.0}, b1, b2));
    print_bool("ov_inf_p3x", Geometry::segments_overlap(a1, a2, Point2D{inf_v(), 0.0}, b2));
    print_bool("ov_ninf_p3x", Geometry::segments_overlap(a1, a2, Point2D{ninf_v(), 0.0}, b2));
    print_bool("ov_inf_p4x", Geometry::segments_overlap(a1, a2, b1, Point2D{inf_v(), 0.0}));
    print_bool("ov_ninf_p4x", Geometry::segments_overlap(a1, a2, b1, Point2D{ninf_v(), 0.0}));
    print_bool("ov_inf_p3y", Geometry::segments_overlap(a1, a2, Point2D{2.0, inf_v()}, b2));
    print_bool("ov_inf_p4y", Geometry::segments_overlap(a1, a2, b1, Point2D{3.0, inf_v()}));
    print_bool("ov_ninf_p1y", Geometry::segments_overlap(Point2D{0.0, ninf_v()}, a2, b1, b2));
    print_bool("ov_ninf_p2y", Geometry::segments_overlap(a1, Point2D{4.0, ninf_v()}, b1, b2));
    print_bool("ov_ninf_p3y", Geometry::segments_overlap(a1, a2, Point2D{2.0, ninf_v()}, b2));
    print_bool("ov_ninf_p4y", Geometry::segments_overlap(a1, a2, b1, Point2D{3.0, ninf_v()}));

    // --- ACT-GEOMETRY-029: swap symmetry ---
    print_bool("ov_100_1_ab", Geometry::segments_overlap(
        Point2D{0.0, 0.0}, Point2D{100.0, 0.0},
        Point2D{0.0, 0.0}, Point2D{1.0, 5e-8}));
    print_bool("ov_100_1_ba", Geometry::segments_overlap(
        Point2D{0.0, 0.0}, Point2D{1.0, 5e-8},
        Point2D{0.0, 0.0}, Point2D{100.0, 0.0}));
    print_bool("ov_1e6_1_ab", Geometry::segments_overlap(
        Point2D{0.0, 0.0}, Point2D{1e6, 0.0},
        Point2D{0.0, 0.0}, Point2D{1.0, 5e-8}));
    print_bool("ov_1e6_1_ba", Geometry::segments_overlap(
        Point2D{0.0, 0.0}, Point2D{1.0, 5e-8},
        Point2D{0.0, 0.0}, Point2D{1e6, 0.0}));
    print_bool("ov_10m_near_ab", Geometry::segments_overlap(
        Point2D{0.0, 0.0}, Point2D{10.0, 0.0},
        Point2D{0.0, 5e-7}, Point2D{10.0, 5e-7 + 1e-8}));
    print_bool("ov_10m_near_ba", Geometry::segments_overlap(
        Point2D{0.0, 5e-7}, Point2D{10.0, 5e-7 + 1e-8},
        Point2D{0.0, 0.0}, Point2D{10.0, 0.0}));
    print_bool("ov_touch", Geometry::segments_overlap(
        Point2D{0.0, 0.0}, Point2D{10.0, 0.0},
        Point2D{10.0, 0.0}, Point2D{20.0, 0.0}));
    print_bool("ov_touch_rev", Geometry::segments_overlap(
        Point2D{10.0, 0.0}, Point2D{20.0, 0.0},
        Point2D{0.0, 0.0}, Point2D{10.0, 0.0}));
    print_bool("ov_disjoint", Geometry::segments_overlap(
        Point2D{0.0, 0.0}, Point2D{10.0, 0.0},
        Point2D{12.0, 0.0}, Point2D{20.0, 0.0}));
    print_bool("ov_parallel_sep", Geometry::segments_overlap(
        Point2D{0.0, 0.0}, Point2D{10.0, 0.0},
        Point2D{0.0, 5.0}, Point2D{10.0, 5.0}));
    print_bool("ov_corner", Geometry::segments_overlap(
        Point2D{0.0, 0.0}, Point2D{10.0, 0.0},
        Point2D{0.0, 0.0}, Point2D{0.0, 10.0}));
    print_bool("ov_gap_5mm_10km", Geometry::segments_overlap(
        Point2D{0.0, 0.0}, Point2D{10000.0, 0.0},
        Point2D{10000.005, 0.0}, Point2D{20000.0, 0.0}));
    print_bool("ov_gap_half_um_10km", Geometry::segments_overlap(
        Point2D{0.0, 0.0}, Point2D{10000.0, 0.0},
        Point2D{10000.0 + 5e-7, 0.0}, Point2D{20000.0, 0.0}));

    // --- ACT-GEOMETRY-030: DBL_MAX overlap intermediates ---
    print_bool("ov_opp_dmax", Geometry::segments_overlap(
        Point2D{-dmax_v(), 0.0}, Point2D{dmax_v(), 0.0},
        Point2D{-1.0, 0.0}, Point2D{1.0, 0.0}));
    print_bool("ov_dmax_far", Geometry::segments_overlap(
        Point2D{-1.0, 0.0}, Point2D{dmax_v(), 0.0},
        Point2D{0.5 * dmax_v(), 0.0}, Point2D{0.5 * dmax_v() + 1.0, 0.0}));
    print_bool("ov_dmax_end", Geometry::segments_overlap(
        Point2D{-1.0, 0.0}, Point2D{dmax_v(), 0.0},
        Point2D{0.0, 0.0}, Point2D{0.5, 0.0}));
    print_bool("ov_env_span", Geometry::segments_overlap(
        Point2D{-MAX_COORDINATE, 0.0}, Point2D{MAX_COORDINATE, 0.0},
        Point2D{-1.0, 0.0}, Point2D{1.0, 0.0}));
    print_bool("ov_signed_zero", Geometry::segments_overlap(
        Point2D{-0.0, 0.0}, Point2D{4.0, -0.0},
        Point2D{1.0, 0.0}, Point2D{3.0, 0.0}));
    print_bool("ov_neg", Geometry::segments_overlap(
        Point2D{-4.0, -1.0}, Point2D{-1.0, -1.0},
        Point2D{-3.0, -1.0}, Point2D{-2.0, -1.0}));

    // --- rings_meet fallback: start endpoints p1 and q1 only ---
    {
        const Point2D p1{0.0, 0.0};
        const Point2D p2{1e6, 0.0};
        const Point2D q1{-0.5, -1.0};
        const Point2D q2{-0.5, 1.0};
        Point2D hit = seed;
        const bool ok = Geometry::intersect_segments(p1, p2, q1, q2, hit);
        print_pt("hatch_0p5_cross", ok, hit, seed);
        std::printf("hatch_0p5_d_p1=%.17g hatch_0p5_d_q1=%.17g\n",
                    Geometry::distance_to_segment(p1, q1, q2),
                    Geometry::distance_to_segment(q1, p1, p2));
        std::printf("hatch_0p5_d_p2=%.17g hatch_0p5_d_q2=%.17g\n",
                    Geometry::distance_to_segment(p2, q1, q2),
                    Geometry::distance_to_segment(q2, p1, p2));
    }
    {
        // Only the end endpoint of the second edge is within GEOMETRIC_EPS
        // of the first edge. rings_meet tests q1, not q2.
        const Point2D p1{0.0, 0.0};
        const Point2D p2{10.0, 0.0};
        const Point2D q1{20.0, 1.0};
        const Point2D q2{10.0, 5e-7};
        Point2D hit = seed;
        const bool ok = Geometry::intersect_segments(p1, p2, q1, q2, hit);
        print_pt("hatch_end_only_cross", ok, hit, seed);
        std::printf("hatch_end_only_d_p1=%.17g hatch_end_only_d_q1=%.17g\n",
                    Geometry::distance_to_segment(p1, q1, q2),
                    Geometry::distance_to_segment(q1, p1, p2));
        std::printf("hatch_end_only_d_p2=%.17g hatch_end_only_d_q2=%.17g\n",
                    Geometry::distance_to_segment(p2, q1, q2),
                    Geometry::distance_to_segment(q2, p1, p2));
    }

    std::printf("GEOMETRIC_EPS=%.17g MAX_COORDINATE=%.17g\n", GEOMETRIC_EPS, MAX_COORDINATE);
    return 0;
}
