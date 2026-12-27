#include "nscad/geometry.hpp"

#include <cstdio>
#include <limits>

using nscad::kernel::Geometry;
using nscad::kernel::Point2D;

int main() {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double inf = std::numeric_limits<double>::infinity();
    const double dmax = std::numeric_limits<double>::max();
    const double eps = 1.0e-6;

    // Q4 pin: IntersectCircleCircle_AliasRejected (post-fix tree).
    Point2D both{7.0, 7.0};
    int count = 9;
    bool ok = Geometry::intersect_circle_circle(Point2D{0.0, 0.0}, 1.0, Point2D{1.0, 0.0}, 1.0,
                                                both, both, count);
    std::printf("icc_alias ok=%d count=%d bothx=%.17g bothy=%.17g\n", ok ? 1 : 0, count, both.x, both.y);

    Point2D i1{7.0, 7.0};
    Point2D i2{8.0, 8.0};
    count = 9;
    ok = Geometry::intersect_circle_circle(Point2D{0.0, 0.0}, 1.0, Point2D{1.0, 0.0}, 1.0, i1, i2, count);
    std::printf("icc_unit_pair ok=%d count=%d left_x=%.17g left_y=%.17g right_x=%.17g right_y=%.17g\n",
                ok ? 1 : 0, count, i1.x, i1.y, i2.x, i2.y);

    i1 = Point2D{7.0, 7.0};
    i2 = Point2D{8.0, 8.0};
    count = 9;
    ok = Geometry::intersect_circle_circle(Point2D{0.0, 0.0}, 2.0, Point2D{1.0, 0.0}, 2.0, i1, i2, count);
    std::printf("icc_wide_pair ok=%d count=%d left_x=%.17g left_y=%.17g right_x=%.17g right_y=%.17g\n",
                ok ? 1 : 0, count, i1.x, i1.y, i2.x, i2.y);

    i1 = Point2D{7.0, 7.0};
    i2 = Point2D{8.0, 8.0};
    count = 9;
    ok = Geometry::intersect_circle_circle(Point2D{0.0, 0.0}, dmax, Point2D{1.0, 0.0}, dmax, i1, i2, count);
    std::printf("icc_dbl_max_radii ok=%d count=%d i1x=%.17g i1y=%.17g i2x=%.17g i2y=%.17g\n",
                ok ? 1 : 0, count, i1.x, i1.y, i2.x, i2.y);

    i1 = Point2D{7.0, 7.0};
    i2 = Point2D{8.0, 8.0};
    count = 9;
    ok = Geometry::intersect_circle_circle(Point2D{nan, 0.0}, 1.0, Point2D{1.0, 0.0}, 1.0, i1, i2, count);
    std::printf("icc_nan_c1 ok=%d count=%d i1x=%.17g i1y=%.17g i2x=%.17g i2y=%.17g\n",
                ok ? 1 : 0, count, i1.x, i1.y, i2.x, i2.y);

    i1 = Point2D{7.0, 7.0};
    i2 = Point2D{8.0, 8.0};
    count = 9;
    ok = Geometry::intersect_circle_circle(Point2D{0.0, 0.0}, 1.0, Point2D{inf, 0.0}, 1.0, i1, i2, count);
    std::printf("icc_inf_c2 ok=%d count=%d i1x=%.17g i1y=%.17g i2x=%.17g i2y=%.17g\n",
                ok ? 1 : 0, count, i1.x, i1.y, i2.x, i2.y);

    // Threshold context: external and internal GEOMETRIC_EPS reach windows.
    const double ext[3] = {2.0 + 0.5 * eps, 2.0 + eps, 2.0 + 2.0 * eps};
    const char* ext_labels[3] = {"icc_ext_half_eps", "icc_ext_eps", "icc_ext_2eps"};
    for (int k = 0; k < 3; ++k) {
        i1 = Point2D{7.0, 7.0};
        i2 = Point2D{8.0, 8.0};
        count = 9;
        ok = Geometry::intersect_circle_circle(Point2D{0.0, 0.0}, 1.0, Point2D{ext[k], 0.0}, 1.0, i1, i2, count);
        std::printf("%s eps=%.17g dist=%.17g ok=%d count=%d\n", ext_labels[k], eps, ext[k], ok ? 1 : 0, count);
    }

    const double inner[3] = {4.0 - 0.5 * eps, 4.0 - eps, 4.0 - 2.0 * eps};
    const char* int_labels[3] = {"icc_int_half_eps", "icc_int_eps", "icc_int_2eps"};
    for (int k = 0; k < 3; ++k) {
        i1 = Point2D{7.0, 7.0};
        i2 = Point2D{8.0, 8.0};
        count = 9;
        ok = Geometry::intersect_circle_circle(Point2D{0.0, 0.0}, 5.0, Point2D{inner[k], 0.0}, 1.0, i1, i2, count);
        std::printf("%s eps=%.17g dist=%.17g ok=%d count=%d\n", int_labels[k], eps, inner[k], ok ? 1 : 0, count);
    }

    // One-point window (2h <= eps) and the step beside it (2h in (eps, 1e-4]).
    i1 = Point2D{7.0, 7.0};
    i2 = Point2D{8.0, 8.0};
    count = 9;
    ok = Geometry::intersect_circle_circle(Point2D{0.0, 0.0}, 1.0e-6, Point2D{2.0e-6 - 1.0e-13, 0.0}, 1.0e-6,
                                           i1, i2, count);
    std::printf("icc_tangent_short ok=%d count=%d i1x=%.17g i1y=%.17g\n", ok ? 1 : 0, count, i1.x, i1.y);

    i1 = Point2D{7.0, 7.0};
    i2 = Point2D{8.0, 8.0};
    count = 9;
    ok = Geometry::intersect_circle_circle(Point2D{0.0, 0.0}, 1.0e-6, Point2D{1.0e-6 - 1.0e-13, 0.0}, 1.0e-6,
                                           i1, i2, count);
    std::printf("icc_pair_ext ok=%d count=%d i1y=%.17g i2y=%.17g\n", ok ? 1 : 0, count, i1.y, i2.y);

    // CAD envelope +-1e8 as printed numeric values.
    i1 = Point2D{7.0, 7.0};
    i2 = Point2D{8.0, 8.0};
    count = 9;
    ok = Geometry::intersect_circle_circle(Point2D{1.0e8, 1.0e8}, 1.0e8, Point2D{2.0e8, 1.0e8}, 1.0e8, i1, i2, count);
    std::printf("icc_env ok=%d count=%d i1x=%.17g i1y=%.17g i2x=%.17g i2y=%.17g\n",
                ok ? 1 : 0, count, i1.x, i1.y, i2.x, i2.y);
    return 0;
}
