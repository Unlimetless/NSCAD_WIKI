#include "nscad/geometry.hpp"

#include <cmath>
#include <cstdio>
#include <limits>

using nscad::kernel::Geometry;
using nscad::kernel::Point2D;

int main() {
    const double dmax = std::numeric_limits<double>::max();
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const Point2D p1{-2.0, -0.5};
    const Point2D p2{2.0, -0.5};
    const Point2D c{0.0, 0.0};
    const double start = nscad::kernel::PI / 2.0;
    const double end = 0.0;

    {
        Point2D i1{7.0, 7.0};
        Point2D i2{8.0, 8.0};
        int count = 9;
        const bool ok = Geometry::intersect_line_arc(p1, p2, c, 1.0, start, end, i1, i2, count);
        std::printf("ila_two ok=%d count=%d i1x=%.17g i1y=%.17g i2x=%.17g i2y=%.17g\n",
                    ok ? 1 : 0, count, i1.x, i1.y, i2.x, i2.y);
    }
    {
        Point2D both{7.0, 7.0};
        int count = 9;
        const bool ok = Geometry::intersect_line_arc(p1, p2, c, 1.0, start, end, both, both, count);
        std::printf("ila_alias ok=%d count=%d bothx=%.17g bothy=%.17g\n",
                    ok ? 1 : 0, count, both.x, both.y);
    }
    {
        Point2D i1{7.0, 7.0};
        Point2D i2{8.0, 8.0};
        int count = 9;
        const bool ok = Geometry::intersect_line_arc(Point2D{-dmax, 0.0}, Point2D{dmax, 0.0},
                                                     c, 1.0, 0.0, nscad::kernel::TWO_PI, i1, i2, count);
        std::printf("ila_dmax ok=%d count=%d i1x=%.17g i1y=%.17g i2x=%.17g i2y=%.17g i1nan=%d\n",
                    ok ? 1 : 0, count, i1.x, i1.y, i2.x, i2.y,
                    (std::isnan(i1.x) || std::isnan(i1.y)) ? 1 : 0);
    }
    {
        Point2D i1{7.0, 7.0};
        Point2D i2{8.0, 8.0};
        int count = 9;
        const bool ok = Geometry::intersect_line_arc(Point2D{nan, 0.0}, p2, c, 1.0, start, end, i1, i2, count);
        std::printf("ila_nan ok=%d count=%d i1x=%.17g i1y=%.17g i2x=%.17g i2y=%.17g\n",
                    ok ? 1 : 0, count, i1.x, i1.y, i2.x, i2.y);
    }
    {
        Point2D i1{7.0, 7.0};
        Point2D i2{8.0, 8.0};
        int count = 9;
        const bool ok = Geometry::intersect_line_arc(Point2D{-1.0e8, 0.0}, Point2D{1.0e8, 0.0},
                                                     Point2D{0.0, 0.0}, 1.0, 0.0,
                                                     nscad::kernel::TWO_PI, i1, i2, count);
        std::printf("ila_env ok=%d count=%d i1x=%.17g i1y=%.17g i2x=%.17g i2y=%.17g\n",
                    ok ? 1 : 0, count, i1.x, i1.y, i2.x, i2.y);
    }
    return 0;
}
