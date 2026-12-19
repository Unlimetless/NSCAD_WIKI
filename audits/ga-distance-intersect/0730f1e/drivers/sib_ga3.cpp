// F07 p4 non-finite fail-open versus F05/F06 finite_pt reject.
#include "nscad/geometry.hpp"

#include <cmath>
#include <cstdio>
#include <limits>

using nscad::kernel::Geometry;
using nscad::kernel::Point2D;

static double vol(double x) {
    volatile double v = x;
    return v;
}
static Point2D P(double x, double y) { return Point2D{vol(x), vol(y)}; }
static double qnan() { return std::numeric_limits<double>::quiet_NaN(); }
static double pinf() { return std::numeric_limits<double>::infinity(); }
static double ninf() { return -std::numeric_limits<double>::infinity(); }

int main() {
    const Point2D nanx{vol(qnan()), vol(0.0)};
    const Point2D nany{vol(6.0), vol(qnan())};
    const Point2D infx{vol(pinf()), vol(0.0)};
    const Point2D ninfx{vol(ninf()), vol(0.0)};

    Point2D o5{vol(7.0), vol(6.0)};
    Point2D o6{vol(7.0), vol(6.0)};
    const bool l_nan = Geometry::intersect_lines(P(0, 0), P(4, 0), P(2, 0), nanx, o5);
    const bool s_nan = Geometry::intersect_segments(P(0, 0), P(4, 0), P(2, 0), nanx, o6);
    std::printf("F05_nan_p4 ok=%d out_x=%.17g out_y=%.17g\n", l_nan ? 1 : 0, o5.x, o5.y);
    std::printf("F06_nan_p4 ok=%d out_x=%.17g out_y=%.17g\n", s_nan ? 1 : 0, o6.x, o6.y);
    std::printf("F07_nan_p4_overlap %d\n",
                Geometry::segments_overlap(P(0, 0), P(4, 0), P(2, 0), nanx) ? 1 : 0);
    std::printf("F07_nan_p4_disjoint %d\n",
                Geometry::segments_overlap(P(0, 0), P(1, 0), P(3, 0), nanx) ? 1 : 0);
    std::printf("F07_nany_p4 %d\n",
                Geometry::segments_overlap(P(0, 0), P(4, 0), P(2, 0), nany) ? 1 : 0);
    std::printf("F07_inf_p4_overlap %d\n",
                Geometry::segments_overlap(P(0, 0), P(4, 0), P(2, 0), infx) ? 1 : 0);
    std::printf("F07_ninf_p4 %d\n",
                Geometry::segments_overlap(P(0, 0), P(4, 0), P(2, 0), ninfx) ? 1 : 0);

    o5 = Point2D{vol(7.0), vol(6.0)};
    o6 = Point2D{vol(7.0), vol(6.0)};
    const bool l_inf = Geometry::intersect_lines(P(0, 0), P(4, 0), P(2, 0), infx, o5);
    const bool s_inf = Geometry::intersect_segments(P(0, 0), P(4, 0), P(2, 0), infx, o6);
    std::printf("F05_inf_p4 ok=%d out_x=%.17g out_y=%.17g\n", l_inf ? 1 : 0, o5.x, o5.y);
    std::printf("F06_inf_p4 ok=%d out_x=%.17g out_y=%.17g\n", s_inf ? 1 : 0, o6.x, o6.y);

    std::printf("F07_finite_overlap %d\n",
                Geometry::segments_overlap(P(0, 0), P(4, 0), P(2, 0), P(6, 0)) ? 1 : 0);
    std::printf("F07_finite_disjoint %d\n",
                Geometry::segments_overlap(P(0, 0), P(1, 0), P(3, 0), P(4, 0)) ? 1 : 0);
    return 0;
}
