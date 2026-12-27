#include "nscad/geometry.hpp"
#include "nscad/policy.hpp"
#include "internal/tolerance.hpp"

#include <cmath>
#include <cstdio>
#include <limits>

using nscad::kernel::Bounds2D;
using nscad::kernel::Geometry;
using nscad::kernel::Point2D;
using nscad::kernel::detail::length_reaches;
using nscad::kernel::policy::GEOMETRIC_EPS;

namespace {

void print_box(const char* tag, const Bounds2D& b) {
    std::printf("%s empty=%d minx=%.17g miny=%.17g maxx=%.17g maxy=%.17g\n",
                tag, b.is_empty() ? 1 : 0, b.min_pt.x, b.min_pt.y, b.max_pt.x, b.max_pt.y);
}

void print_hit(const char* tag, bool ok, int count, const Point2D& i1, const Point2D& i2) {
    std::printf("%s ok=%d count=%d i1x=%.17g i1y=%.17g i2x=%.17g i2y=%.17g i1nan=%d i2nan=%d\n",
                tag, ok ? 1 : 0, count, i1.x, i1.y, i2.x, i2.y,
                (std::isnan(i1.x) || std::isnan(i1.y)) ? 1 : 0,
                (std::isnan(i2.x) || std::isnan(i2.y)) ? 1 : 0);
}

}  // namespace

int main() {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double inf = std::numeric_limits<double>::infinity();
    const double ninf = -inf;
    const double dmax = std::numeric_limits<double>::max();
    const Point2D p1{0.0, 0.0};
    const Point2D p2{2.0, 0.0};

    print_box("box_semi", Geometry::arc_segment_bounds(p1, p2, 1.0));
    print_box("box_nan_bulge", Geometry::arc_segment_bounds(p1, p2, nan));
    print_box("box_pinf_bulge", Geometry::arc_segment_bounds(p1, p2, inf));
    print_box("box_ninf_bulge", Geometry::arc_segment_bounds(p1, p2, ninf));
    print_box("box_nan_p1", Geometry::arc_segment_bounds(Point2D{nan, 0.0}, p2, 1.0));
    print_box("box_inf_p1", Geometry::arc_segment_bounds(Point2D{inf, 0.0}, p2, 1.0));
    print_box("box_ninf_p2", Geometry::arc_segment_bounds(p1, Point2D{ninf, 0.0}, 1.0));
    print_box("box_dmax_p2", Geometry::arc_segment_bounds(p1, Point2D{dmax, 0.0}, 1.0));
    print_box("box_1e300_bulge", Geometry::arc_segment_bounds(p1, p2, 1e300));
    print_box("box_straight", Geometry::arc_segment_bounds(p1, p2, 0.0));
    print_box("box_sagitta_eps", Geometry::arc_segment_bounds(p1, p2, 1e-6));
    print_box("box_sagitta_2eps", Geometry::arc_segment_bounds(p1, p2, 2e-6));
    print_box("box_short_deg", Geometry::arc_segment_bounds(Point2D{0.0, 0.0}, Point2D{1e-6, 0.0}, 3.0));
    print_box("box_env_pos", Geometry::arc_segment_bounds(Point2D{1e8, 0.0}, Point2D{1e8 + 2.0, 0.0}, 1.0));
    print_box("box_env_neg", Geometry::arc_segment_bounds(Point2D{-1e8, 0.0}, Point2D{-1e8 + 2.0, 0.0}, 1.0));
    print_box("box_overflow_chord", Geometry::arc_segment_bounds(Point2D{1.0e308, 0.0}, Point2D{-1.0e308, 0.0}, 1.0));

    {
        Point2D i1{7.0, 7.0};
        Point2D i2{8.0, 8.0};
        int count = 9;
        const bool ok = Geometry::intersect_line_circle(Point2D{-dmax, 0.0}, Point2D{dmax, 0.0},
                                                        Point2D{0.0, 0.0}, 1.0, i1, i2, count);
        print_hit("ilc_dmax", ok, count, i1, i2);
    }
    {
        Point2D i1{7.0, 7.0};
        Point2D i2{8.0, 8.0};
        int count = 9;
        const bool ok = Geometry::intersect_line_circle(Point2D{nan, 0.0}, Point2D{2.0, 0.0},
                                                        Point2D{0.0, 0.0}, 1.0, i1, i2, count);
        print_hit("ilc_nan_p1", ok, count, i1, i2);
    }
    {
        Point2D i1{7.0, 7.0};
        Point2D i2{8.0, 8.0};
        int count = 9;
        const bool ok = Geometry::intersect_line_circle(Point2D{-2.0, 0.0}, Point2D{2.0, 0.0},
                                                        Point2D{nan, 0.0}, 1.0, i1, i2, count);
        print_hit("ilc_nan_c", ok, count, i1, i2);
    }
    {
        Point2D i1{7.0, 7.0};
        Point2D i2{8.0, 8.0};
        int count = 9;
        const bool ok = Geometry::intersect_line_circle(Point2D{inf, 0.0}, Point2D{2.0, 0.0},
                                                        Point2D{0.0, 0.0}, 1.0, i1, i2, count);
        print_hit("ilc_inf_p1", ok, count, i1, i2);
    }
    {
        Point2D i1{7.0, 7.0};
        Point2D i2{8.0, 8.0};
        int count = 9;
        const bool ok = Geometry::intersect_line_circle(Point2D{-2.0, 0.0}, Point2D{2.0, 0.0},
                                                        Point2D{0.0, 0.0}, 1.0, i1, i2, count);
        print_hit("ilc_unit", ok, count, i1, i2);
    }
    {
        Point2D both{7.0, 7.0};
        int count = 9;
        const bool ok = Geometry::intersect_line_circle(Point2D{-2.0, 0.0}, Point2D{2.0, 0.0},
                                                        Point2D{0.0, 0.0}, 1.0, both, both, count);
        std::printf("ilc_alias ok=%d count=%d bothx=%.17g bothy=%.17g\n",
                    ok ? 1 : 0, count, both.x, both.y);
    }
    {
        Point2D i1{7.0, 7.0};
        Point2D i2{8.0, 8.0};
        int count = 9;
        const bool ok = Geometry::intersect_line_circle(Point2D{-1.0e8, 0.0}, Point2D{1.0e8, 0.0},
                                                        Point2D{0.0, 0.0}, 1.0, i1, i2, count);
        print_hit("ilc_env", ok, count, i1, i2);
    }

    const double miss_half = 1.0 + 0.5 * GEOMETRIC_EPS;
    const double miss_eps = 1.0 + GEOMETRIC_EPS;
    const double miss_2eps = 1.0 + 2.0 * GEOMETRIC_EPS;
    {
        Point2D i1{7.0, 7.0};
        Point2D i2{8.0, 8.0};
        int count = 9;
        const bool ok = Geometry::intersect_line_circle(Point2D{-5.0, miss_half}, Point2D{5.0, miss_half},
                                                        Point2D{0.0, 0.0}, 1.0, i1, i2, count);
        std::printf("ilc_reach_half eps_val=%.17g miss=%.17g ok=%d count=%d i1y=%.17g\n",
                    GEOMETRIC_EPS, miss_half, ok ? 1 : 0, count, i1.y);
    }
    {
        Point2D i1{7.0, 7.0};
        Point2D i2{8.0, 8.0};
        int count = 9;
        const bool ok = Geometry::intersect_line_circle(Point2D{-5.0, miss_eps}, Point2D{5.0, miss_eps},
                                                        Point2D{0.0, 0.0}, 1.0, i1, i2, count);
        std::printf("ilc_reach_eps eps_val=%.17g miss=%.17g ok=%d count=%d i1y=%.17g\n",
                    GEOMETRIC_EPS, miss_eps, ok ? 1 : 0, count, i1.y);
    }
    {
        Point2D i1{7.0, 7.0};
        Point2D i2{8.0, 8.0};
        int count = 9;
        const bool ok = Geometry::intersect_line_circle(Point2D{-5.0, miss_2eps}, Point2D{5.0, miss_2eps},
                                                        Point2D{0.0, 0.0}, 1.0, i1, i2, count);
        std::printf("ilc_reach_2eps eps_val=%.17g miss=%.17g ok=%d count=%d\n",
                    GEOMETRIC_EPS, miss_2eps, ok ? 1 : 0, count);
    }
    std::printf("len_reach_half far=%.17g need=%.17g ok=%d\n",
                1.0, miss_half, length_reaches(1.0, miss_half) ? 1 : 0);
    std::printf("len_reach_eps far=%.17g need=%.17g ok=%d\n",
                1.0, miss_eps, length_reaches(1.0, miss_eps) ? 1 : 0);
    std::printf("len_reach_2eps far=%.17g need=%.17g ok=%d\n",
                1.0, miss_2eps, length_reaches(1.0, miss_2eps) ? 1 : 0);

    {
        Point2D i1{7.0, 7.0};
        Point2D i2{8.0, 8.0};
        int count = 9;
        const bool ok = Geometry::intersect_circle_circle(Point2D{0.0, 0.0}, 1.0, Point2D{1.0, 0.0}, 1.0,
                                                          i1, i2, count);
        print_hit("icc_unit", ok, count, i1, i2);
    }
    {
        Point2D both{7.0, 7.0};
        int count = 9;
        const bool ok = Geometry::intersect_circle_circle(Point2D{0.0, 0.0}, 1.0, Point2D{1.0, 0.0}, 1.0,
                                                          both, both, count);
        std::printf("icc_alias ok=%d count=%d bothx=%.17g bothy=%.17g\n",
                    ok ? 1 : 0, count, both.x, both.y);
    }
    {
        Point2D i1{7.0, 7.0};
        Point2D i2{8.0, 8.0};
        int count = 9;
        const bool ok = Geometry::intersect_circle_circle(Point2D{0.0, 0.0}, dmax, Point2D{1.0, 0.0}, dmax,
                                                          i1, i2, count);
        print_hit("icc_dmax", ok, count, i1, i2);
    }
    {
        const double dist_half = 2.0 + 0.5 * GEOMETRIC_EPS;
        const double dist_eps = 2.0 + GEOMETRIC_EPS;
        const double dist_2eps = 2.0 + 2.0 * GEOMETRIC_EPS;
        Point2D i1{};
        Point2D i2{};
        int count = 0;
        const bool ok_half = Geometry::intersect_circle_circle(Point2D{0.0, 0.0}, 1.0, Point2D{dist_half, 0.0}, 1.0,
                                                               i1, i2, count);
        std::printf("icc_ext_half eps_val=%.17g dist=%.17g ok=%d count=%d\n",
                    GEOMETRIC_EPS, dist_half, ok_half ? 1 : 0, count);
        const bool ok_eps = Geometry::intersect_circle_circle(Point2D{0.0, 0.0}, 1.0, Point2D{dist_eps, 0.0}, 1.0,
                                                              i1, i2, count);
        std::printf("icc_ext_eps eps_val=%.17g dist=%.17g ok=%d count=%d\n",
                    GEOMETRIC_EPS, dist_eps, ok_eps ? 1 : 0, count);
        const bool ok_2 = Geometry::intersect_circle_circle(Point2D{0.0, 0.0}, 1.0, Point2D{dist_2eps, 0.0}, 1.0,
                                                            i1, i2, count);
        std::printf("icc_ext_2eps eps_val=%.17g dist=%.17g ok=%d count=%d\n",
                    GEOMETRIC_EPS, dist_2eps, ok_2 ? 1 : 0, count);
        const double in_half = 4.0 - 0.5 * GEOMETRIC_EPS;
        const double in_eps = 4.0 - GEOMETRIC_EPS;
        const double in_2eps = 4.0 - 2.0 * GEOMETRIC_EPS;
        const bool in_ok_half = Geometry::intersect_circle_circle(Point2D{0.0, 0.0}, 5.0, Point2D{in_half, 0.0}, 1.0,
                                                                  i1, i2, count);
        std::printf("icc_int_half eps_val=%.17g dist=%.17g ok=%d count=%d\n",
                    GEOMETRIC_EPS, in_half, in_ok_half ? 1 : 0, count);
        const bool in_ok_eps = Geometry::intersect_circle_circle(Point2D{0.0, 0.0}, 5.0, Point2D{in_eps, 0.0}, 1.0,
                                                                 i1, i2, count);
        std::printf("icc_int_eps eps_val=%.17g dist=%.17g ok=%d count=%d\n",
                    GEOMETRIC_EPS, in_eps, in_ok_eps ? 1 : 0, count);
        const bool in_ok_2 = Geometry::intersect_circle_circle(Point2D{0.0, 0.0}, 5.0, Point2D{in_2eps, 0.0}, 1.0,
                                                               i1, i2, count);
        std::printf("icc_int_2eps eps_val=%.17g dist=%.17g ok=%d count=%d\n",
                    GEOMETRIC_EPS, in_2eps, in_ok_2 ? 1 : 0, count);
    }

    {
        Point2D i1{7.0, 7.0};
        Point2D i2{8.0, 8.0};
        int count = 9;
        const bool ok = Geometry::intersect_line_arc(Point2D{-2.0, -0.5}, Point2D{2.0, -0.5},
                                                     Point2D{0.0, 0.0}, 1.0, 0.0,
                                                     nscad::kernel::PI, i1, i2, count);
        print_hit("ila_unit", ok, count, i1, i2);
    }
    {
        Point2D both{7.0, 7.0};
        int count = 9;
        const bool ok = Geometry::intersect_line_arc(Point2D{-2.0, -0.5}, Point2D{2.0, -0.5},
                                                     Point2D{0.0, 0.0}, 1.0, 0.0,
                                                     nscad::kernel::PI, both, both, count);
        std::printf("ila_alias ok=%d count=%d bothx=%.17g bothy=%.17g\n",
                    ok ? 1 : 0, count, both.x, both.y);
    }
    {
        Point2D i1{7.0, 7.0};
        Point2D i2{8.0, 8.0};
        int count = 9;
        const bool ok = Geometry::intersect_line_arc(Point2D{-dmax, 0.0}, Point2D{dmax, 0.0},
                                                     Point2D{0.0, 0.0}, 1.0, 0.0,
                                                     nscad::kernel::TWO_PI, i1, i2, count);
        print_hit("ila_dmax", ok, count, i1, i2);
    }
    {
        Point2D i1{7.0, 7.0};
        Point2D i2{8.0, 8.0};
        int count = 9;
        const bool ok = Geometry::intersect_line_circle(Point2D{-5.0, 1.0 + 5e-7}, Point2D{5.0, 1.0 + 5e-7},
                                                        Point2D{0.0, 0.0}, 1.0, i1, i2, count);
        std::printf("ilc_straddle_below eps_val=%.17g y=%.17g ok=%d count=%d\n",
                    GEOMETRIC_EPS, 1.0 + 5e-7, ok ? 1 : 0, count);
        const bool ok_above = Geometry::intersect_line_circle(Point2D{-5.0, 1.0 + 5e-5}, Point2D{5.0, 1.0 + 5e-5},
                                                             Point2D{0.0, 0.0}, 1.0, i1, i2, count);
        std::printf("ilc_straddle_above eps_val=%.17g y=%.17g ok=%d count=%d\n",
                    GEOMETRIC_EPS, 1.0 + 5e-5, ok_above ? 1 : 0, count);
    }
    return 0;
}
