#include "nscad/geometry.hpp"

#include <cstdio>
#include <limits>

using nscad::kernel::Geometry;
using nscad::kernel::Point2D;

int main() {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double inf = std::numeric_limits<double>::infinity();
    const double dmax = std::numeric_limits<double>::max();
    const double pi = 3.14159265358979323846;

    // Q4 pin: IntersectLineArc_AliasRejected (post-fix tree).
    Point2D both{7.0, 7.0};
    int count = 9;
    bool ok = Geometry::intersect_line_arc(Point2D{-2.0, -0.5}, Point2D{2.0, -0.5},
                                           Point2D{0.0, 0.0}, 1.0, pi / 2.0, 0.0, both, both, count);
    std::printf("ila_alias ok=%d count=%d bothx=%.17g bothy=%.17g\n", ok ? 1 : 0, count, both.x, both.y);

    Point2D i1{7.0, 7.0};
    Point2D i2{8.0, 8.0};
    count = 9;
    ok = Geometry::intersect_line_arc(Point2D{-2.0, -0.5}, Point2D{2.0, -0.5},
                                      Point2D{0.0, 0.0}, 1.0, pi / 2.0, 0.0, i1, i2, count);
    std::printf("ila_two ok=%d count=%d i1x=%.17g i1y=%.17g i2x=%.17g i2y=%.17g\n",
                ok ? 1 : 0, count, i1.x, i1.y, i2.x, i2.y);

    i1 = Point2D{7.0, 7.0};
    i2 = Point2D{8.0, 8.0};
    count = 9;
    ok = Geometry::intersect_line_arc(Point2D{-dmax, 0.0}, Point2D{dmax, 0.0},
                                      Point2D{0.0, 0.0}, 1.0, pi / 2.0, 0.0, i1, i2, count);
    std::printf("ila_dbl_max ok=%d count=%d i1x=%.17g i1y=%.17g i2x=%.17g i2y=%.17g\n",
                ok ? 1 : 0, count, i1.x, i1.y, i2.x, i2.y);

    i1 = Point2D{7.0, 7.0};
    i2 = Point2D{8.0, 8.0};
    count = 9;
    ok = Geometry::intersect_line_arc(Point2D{nan, -0.5}, Point2D{2.0, -0.5},
                                      Point2D{0.0, 0.0}, 1.0, pi / 2.0, 0.0, i1, i2, count);
    std::printf("ila_nan_p1 ok=%d count=%d i1x=%.17g i1y=%.17g i2x=%.17g i2y=%.17g\n",
                ok ? 1 : 0, count, i1.x, i1.y, i2.x, i2.y);

    i1 = Point2D{7.0, 7.0};
    i2 = Point2D{8.0, 8.0};
    count = 9;
    ok = Geometry::intersect_line_arc(Point2D{-2.0, -0.5}, Point2D{2.0, -0.5},
                                      Point2D{inf, 0.0}, 1.0, pi / 2.0, 0.0, i1, i2, count);
    std::printf("ila_inf_center ok=%d count=%d i1x=%.17g i1y=%.17g i2x=%.17g i2y=%.17g\n",
                ok ? 1 : 0, count, i1.x, i1.y, i2.x, i2.y);

    // CAD envelope +-1e8 as printed numeric values.
    i1 = Point2D{7.0, 7.0};
    i2 = Point2D{8.0, 8.0};
    count = 9;
    ok = Geometry::intersect_line_arc(Point2D{1.0e8 - 2.0, 1.0e8 - 0.5}, Point2D{1.0e8 + 2.0, 1.0e8 - 0.5},
                                      Point2D{1.0e8, 1.0e8}, 1.0, pi / 2.0, 0.0, i1, i2, count);
    std::printf("ila_env ok=%d count=%d i1x=%.17g i1y=%.17g i2x=%.17g i2y=%.17g\n",
                ok ? 1 : 0, count, i1.x, i1.y, i2.x, i2.y);
    return 0;
}
