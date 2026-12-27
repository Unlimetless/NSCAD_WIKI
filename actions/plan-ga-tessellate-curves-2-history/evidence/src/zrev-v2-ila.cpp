#include "nscad/geometry.hpp"

#include <cmath>
#include <cstdio>
#include <limits>

using nscad::kernel::Geometry;
using nscad::kernel::PI;
using nscad::kernel::Point2D;

namespace {
void dump_pin(const char* tag, double measured, double expected, double tol) {
    const double diff = std::abs(measured - expected);
    std::printf("%s measured=%.17g expected=%.17g abs=%.17g tol=%.17g within=%d\n",
                tag, measured, expected, diff, tol, diff <= tol ? 1 : 0);
}
} // namespace

int main() {
    const double qnan = std::numeric_limits<double>::quiet_NaN();
    const double pinf = std::numeric_limits<double>::infinity();
    const double dmax = std::numeric_limits<double>::max();

    Point2D alias{7.0, 7.0};
    int n = 9;
    bool ok = Geometry::intersect_line_arc(Point2D{-2.0, -0.5}, Point2D{2.0, -0.5},
                                           Point2D{0.0, 0.0}, 1.0, PI / 2.0, 0.0, alias, alias, n);
    std::printf("v2_ila_alias ok=%d count=%d bothx=%.17g bothy=%.17g\n",
                ok ? 1 : 0, n, alias.x, alias.y);

    Point2D a{7.0, 7.0};
    Point2D b{8.0, 8.0};
    n = 9;
    ok = Geometry::intersect_line_arc(Point2D{-2.0, -0.5}, Point2D{2.0, -0.5},
                                      Point2D{0.0, 0.0}, 1.0, PI / 2.0, 0.0, a, b, n);
    std::printf("v2_ila_two ok=%d count=%d i1x=%.17g i1y=%.17g i2x=%.17g i2y=%.17g\n",
                ok ? 1 : 0, n, a.x, a.y, b.x, b.y);
    dump_pin("v2_pin_ila_i1x", a.x, -0.8660254037844386, 1.0e-12);
    dump_pin("v2_pin_ila_i1y", a.y, -0.5, 1.0e-12);
    dump_pin("v2_pin_ila_i2x", b.x, 0.8660254037844386, 1.0e-12);
    dump_pin("v2_pin_ila_i2y", b.y, -0.5, 1.0e-12);

    a = Point2D{7.0, 7.0};
    b = Point2D{8.0, 8.0};
    n = 9;
    ok = Geometry::intersect_line_arc(Point2D{-dmax, 0.0}, Point2D{dmax, 0.0},
                                      Point2D{0.0, 0.0}, 1.0, PI / 2.0, 0.0, a, b, n);
    std::printf("v2_ila_dbl_max ok=%d count=%d i1x=%.17g i1y=%.17g i2x=%.17g i2y=%.17g\n",
                ok ? 1 : 0, n, a.x, a.y, b.x, b.y);

    a = Point2D{7.0, 7.0};
    b = Point2D{8.0, 8.0};
    n = 9;
    ok = Geometry::intersect_line_arc(Point2D{qnan, -0.5}, Point2D{2.0, -0.5},
                                      Point2D{0.0, 0.0}, 1.0, PI / 2.0, 0.0, a, b, n);
    std::printf("v2_ila_nan_p1 ok=%d count=%d i1x=%.17g i1y=%.17g i2x=%.17g i2y=%.17g\n",
                ok ? 1 : 0, n, a.x, a.y, b.x, b.y);

    a = Point2D{7.0, 7.0};
    b = Point2D{8.0, 8.0};
    n = 9;
    ok = Geometry::intersect_line_arc(Point2D{-2.0, -0.5}, Point2D{2.0, -0.5},
                                      Point2D{pinf, 0.0}, 1.0, PI / 2.0, 0.0, a, b, n);
    std::printf("v2_ila_inf_center ok=%d count=%d i1x=%.17g i1y=%.17g i2x=%.17g i2y=%.17g\n",
                ok ? 1 : 0, n, a.x, a.y, b.x, b.y);

    a = Point2D{7.0, 7.0};
    b = Point2D{8.0, 8.0};
    n = 9;
    ok = Geometry::intersect_line_arc(Point2D{1.0e8 - 2.0, 1.0e8 - 0.5},
                                      Point2D{1.0e8 + 2.0, 1.0e8 - 0.5},
                                      Point2D{1.0e8, 1.0e8}, 1.0, PI / 2.0, 0.0, a, b, n);
    std::printf("v2_ila_env ok=%d count=%d i1x=%.17g i1y=%.17g i2x=%.17g i2y=%.17g\n",
                ok ? 1 : 0, n, a.x, a.y, b.x, b.y);

    a = Point2D{7.0, 7.0};
    b = Point2D{8.0, 8.0};
    n = 9;
    ok = Geometry::intersect_line_arc(Point2D{-1.0e8 - 2.0, -1.0e8 - 0.5},
                                      Point2D{-1.0e8 + 2.0, -1.0e8 - 0.5},
                                      Point2D{-1.0e8, -1.0e8}, 1.0, PI / 2.0, 0.0, a, b, n);
    std::printf("v2_ila_env_neg ok=%d count=%d i1x=%.17g i1y=%.17g i2x=%.17g i2y=%.17g\n",
                ok ? 1 : 0, n, a.x, a.y, b.x, b.y);
    return 0;
}
