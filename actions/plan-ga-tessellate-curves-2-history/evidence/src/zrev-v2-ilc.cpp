#include "nscad/geometry.hpp"

#include <cmath>
#include <cstdio>
#include <limits>

using nscad::kernel::Geometry;
using nscad::kernel::Point2D;
using nscad::kernel::policy::GEOMETRIC_EPS;

namespace {
void dump_hits(const char* tag, bool ok, const Point2D& a, const Point2D& b, int n) {
    std::printf("%s ok=%d count=%d i1x=%.17g i1y=%.17g i2x=%.17g i2y=%.17g\n",
                tag, ok ? 1 : 0, n, a.x, a.y, b.x, b.y);
}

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

    Point2D a{7.0, 7.0};
    Point2D b{8.0, 8.0};
    int n = 9;
    bool ok = Geometry::intersect_line_circle(Point2D{-dmax, 0.0}, Point2D{dmax, 0.0},
                                              Point2D{0.0, 0.0}, 1.0, a, b, n);
    dump_hits("v2_ilc_dbl_max", ok, a, b, n);

    a = Point2D{7.0, 7.0};
    b = Point2D{8.0, 8.0};
    n = 9;
    ok = Geometry::intersect_line_circle(Point2D{qnan, 0.0}, Point2D{2.0, 0.0},
                                         Point2D{0.0, 0.0}, 1.0, a, b, n);
    dump_hits("v2_ilc_nan_p1", ok, a, b, n);

    a = Point2D{7.0, 7.0};
    b = Point2D{8.0, 8.0};
    n = 9;
    ok = Geometry::intersect_line_circle(Point2D{-2.0, 0.0}, Point2D{2.0, 0.0},
                                         Point2D{pinf, 0.0}, 1.0, a, b, n);
    dump_hits("v2_ilc_inf_center", ok, a, b, n);

    Point2D alias{7.0, 7.0};
    n = 9;
    ok = Geometry::intersect_line_circle(Point2D{-2.0, 0.0}, Point2D{2.0, 0.0},
                                         Point2D{0.0, 0.0}, 1.0, alias, alias, n);
    std::printf("v2_ilc_alias ok=%d count=%d bothx=%.17g bothy=%.17g\n",
                ok ? 1 : 0, n, alias.x, alias.y);

    a = Point2D{7.0, 7.0};
    b = Point2D{8.0, 8.0};
    n = 9;
    ok = Geometry::intersect_line_circle(Point2D{-2.0, 0.0}, Point2D{2.0, 0.0},
                                         Point2D{0.0, 0.0}, 1.0, a, b, n);
    dump_hits("v2_ilc_unit", ok, a, b, n);
    dump_pin("v2_pin_ilc_i1x", a.x, -1.0, 0.0);
    dump_pin("v2_pin_ilc_i1y", a.y, 0.0, 0.0);
    dump_pin("v2_pin_ilc_i2x", b.x, 1.0, 0.0);
    dump_pin("v2_pin_ilc_i2y", b.y, 0.0, 0.0);

    const double y_half = 1.0 + 0.5 * GEOMETRIC_EPS;
    const double y_eps = 1.0 + GEOMETRIC_EPS;
    const double y_2eps = 1.0 + 2.0 * GEOMETRIC_EPS;
    const double y_below = 1.0 + 5.0e-7;
    const double y_above = 1.0 + 5.0e-5;
    const double ys[5] = {y_below, y_half, y_eps, y_2eps, y_above};
    const char* tags[5] = {"v2_ilc_straddle_below", "v2_ilc_reach_half_eps",
                           "v2_ilc_reach_eps", "v2_ilc_reach_2eps", "v2_ilc_straddle_above"};
    for (int k = 0; k < 5; ++k) {
        a = Point2D{7.0, 7.0};
        b = Point2D{8.0, 8.0};
        n = 9;
        ok = Geometry::intersect_line_circle(Point2D{-5.0, ys[k]}, Point2D{5.0, ys[k]},
                                             Point2D{0.0, 0.0}, 1.0, a, b, n);
        std::printf("%s eps=%.17g y=%.17g ok=%d count=%d\n",
                    tags[k], GEOMETRIC_EPS, ys[k], ok ? 1 : 0, n);
    }

    a = Point2D{7.0, 7.0};
    b = Point2D{8.0, 8.0};
    n = 9;
    ok = Geometry::intersect_line_circle(Point2D{1.0e8 - 2.0, 0.0}, Point2D{1.0e8 + 2.0, 0.0},
                                         Point2D{1.0e8, 0.0}, 1.0, a, b, n);
    dump_hits("v2_ilc_env_pos", ok, a, b, n);

    a = Point2D{7.0, 7.0};
    b = Point2D{8.0, 8.0};
    n = 9;
    ok = Geometry::intersect_line_circle(Point2D{-1.0e8 - 2.0, 0.0}, Point2D{-1.0e8 + 2.0, 0.0},
                                         Point2D{-1.0e8, 0.0}, 1.0, a, b, n);
    dump_hits("v2_ilc_env_neg", ok, a, b, n);
    return 0;
}
