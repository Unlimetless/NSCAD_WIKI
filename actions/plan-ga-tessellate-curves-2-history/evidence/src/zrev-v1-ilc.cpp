#include "nscad/geometry.hpp"

#include <cstdio>
#include <limits>

using nscad::kernel::Geometry;
using nscad::kernel::Point2D;

namespace {
void print_hits(const char* label, bool ok, const Point2D& i1, const Point2D& i2, int count) {
    std::printf("%s ok=%d count=%d i1x=%.17g i1y=%.17g i2x=%.17g i2y=%.17g\n",
                label, ok ? 1 : 0, count, i1.x, i1.y, i2.x, i2.y);
}
} // namespace

int main() {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double inf = std::numeric_limits<double>::infinity();
    const double dmax = std::numeric_limits<double>::max();
    const double eps = 1.0e-6;

    // Q4 pin: IntersectLineCircle_PreserveOutputsAliasAndReach (post-fix tree).
    Point2D i1{7.0, 7.0};
    Point2D i2{8.0, 8.0};
    int count = 9;
    bool ok = Geometry::intersect_line_circle(Point2D{-dmax, 0.0}, Point2D{dmax, 0.0},
                                              Point2D{0.0, 0.0}, 1.0, i1, i2, count);
    print_hits("ilc_dbl_max_overflow", ok, i1, i2, count);

    i1 = Point2D{7.0, 7.0};
    i2 = Point2D{8.0, 8.0};
    count = 9;
    ok = Geometry::intersect_line_circle(Point2D{nan, 0.0}, Point2D{2.0, 0.0},
                                         Point2D{0.0, 0.0}, 1.0, i1, i2, count);
    print_hits("ilc_nan_p1", ok, i1, i2, count);

    i1 = Point2D{7.0, 7.0};
    i2 = Point2D{8.0, 8.0};
    count = 9;
    ok = Geometry::intersect_line_circle(Point2D{-2.0, 0.0}, Point2D{2.0, 0.0},
                                         Point2D{inf, 0.0}, 1.0, i1, i2, count);
    print_hits("ilc_inf_center", ok, i1, i2, count);

    Point2D both{7.0, 7.0};
    count = 9;
    ok = Geometry::intersect_line_circle(Point2D{-2.0, 0.0}, Point2D{2.0, 0.0},
                                         Point2D{0.0, 0.0}, 1.0, both, both, count);
    std::printf("ilc_alias ok=%d count=%d bothx=%.17g bothy=%.17g\n", ok ? 1 : 0, count, both.x, both.y);

    i1 = Point2D{7.0, 7.0};
    i2 = Point2D{8.0, 8.0};
    count = 9;
    ok = Geometry::intersect_line_circle(Point2D{-2.0, 0.0}, Point2D{2.0, 0.0},
                                         Point2D{0.0, 0.0}, 1.0, i1, i2, count);
    print_hits("ilc_unit_pair", ok, i1, i2, count);

    // Threshold context: GEOMETRIC_EPS reach window and one-point window.
    const double miss_below = 1.0e-7;
    const double miss_half_eps = 1.0 + 0.5 * eps;
    const double miss_eps = 1.0 + eps;
    const double miss_2eps = 1.0 + 2.0 * eps;
    const double miss_above = 1.0 + 1.0e-5;
    const double misses[5] = {miss_below, miss_half_eps, miss_eps, miss_2eps, miss_above};
    const char* labels[5] = {"ilc_reach_below", "ilc_reach_half_eps", "ilc_reach_eps",
                             "ilc_reach_2eps", "ilc_reach_above"};
    for (int k = 0; k < 5; ++k) {
        i1 = Point2D{7.0, 7.0};
        i2 = Point2D{8.0, 8.0};
        count = 9;
        ok = Geometry::intersect_line_circle(Point2D{-5.0, misses[k]}, Point2D{5.0, misses[k]},
                                             Point2D{0.0, 0.0}, 1.0, i1, i2, count);
        std::printf("%s eps=%.17g miss=%.17g ok=%d count=%d\n", labels[k], eps, misses[k], ok ? 1 : 0, count);
    }

    // One-point window (2w <= eps) and the step beside it (2w in (eps, 1e-4]).
    i1 = Point2D{7.0, 7.0};
    i2 = Point2D{8.0, 8.0};
    count = 9;
    ok = Geometry::intersect_line_circle(Point2D{-1.0, 1.0e-6 - 1.0e-13}, Point2D{1.0, 1.0e-6 - 1.0e-13},
                                         Point2D{0.0, 0.0}, 1.0e-6, i1, i2, count);
    std::printf("ilc_onepoint_short ok=%d count=%d i1x=%.17g i1y=%.17g\n", ok ? 1 : 0, count, i1.x, i1.y);

    i1 = Point2D{7.0, 7.0};
    i2 = Point2D{8.0, 8.0};
    count = 9;
    ok = Geometry::intersect_line_circle(Point2D{-1.0, 1.0e-4 - 1.0e-8}, Point2D{1.0, 1.0e-4 - 1.0e-8},
                                         Point2D{0.0, 0.0}, 1.0e-4, i1, i2, count);
    std::printf("ilc_twopoint_ext ok=%d count=%d i1x=%.17g i2x=%.17g\n", ok ? 1 : 0, count, i1.x, i2.x);

    // CAD envelope +-1e8 as printed numeric values.
    i1 = Point2D{7.0, 7.0};
    i2 = Point2D{8.0, 8.0};
    count = 9;
    ok = Geometry::intersect_line_circle(Point2D{1.0e8 - 2.0, 0.0}, Point2D{1.0e8 + 2.0, 0.0},
                                         Point2D{1.0e8, 0.0}, 1.0, i1, i2, count);
    print_hits("ilc_env", ok, i1, i2, count);

    i1 = Point2D{7.0, 7.0};
    i2 = Point2D{8.0, 8.0};
    count = 9;
    ok = Geometry::intersect_line_circle(Point2D{-1.0e8 - 2.0, 0.0}, Point2D{-1.0e8 + 2.0, 0.0},
                                         Point2D{-1.0e8, 0.0}, 1.0, i1, i2, count);
    print_hits("ilc_env_neg", ok, i1, i2, count);
    return 0;
}
