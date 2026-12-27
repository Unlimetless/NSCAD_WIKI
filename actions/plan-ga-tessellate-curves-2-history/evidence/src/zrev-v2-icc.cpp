#include "nscad/geometry.hpp"

#include <cmath>
#include <cstdio>
#include <limits>

using nscad::kernel::Geometry;
using nscad::kernel::Point2D;
using nscad::kernel::policy::GEOMETRIC_EPS;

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
    bool ok = Geometry::intersect_circle_circle(Point2D{0.0, 0.0}, 1.0, Point2D{1.0, 0.0}, 1.0,
                                                alias, alias, n);
    std::printf("v2_icc_alias ok=%d count=%d bothx=%.17g bothy=%.17g\n",
                ok ? 1 : 0, n, alias.x, alias.y);

    Point2D a{7.0, 7.0};
    Point2D b{8.0, 8.0};
    n = 9;
    ok = Geometry::intersect_circle_circle(Point2D{0.0, 0.0}, 1.0, Point2D{1.0, 0.0}, 1.0, a, b, n);
    std::printf("v2_icc_unit ok=%d count=%d left_x=%.17g left_y=%.17g right_x=%.17g right_y=%.17g\n",
                ok ? 1 : 0, n, a.x, a.y, b.x, b.y);
    dump_pin("v2_pin_icc_i1x", a.x, 0.5, 1.0e-12);
    dump_pin("v2_pin_icc_i1y", a.y, 0.8660254037844386, 1.0e-12);
    dump_pin("v2_pin_icc_i2x", b.x, 0.5, 1.0e-12);
    dump_pin("v2_pin_icc_i2y", b.y, -0.8660254037844386, 1.0e-12);

    a = Point2D{7.0, 7.0};
    b = Point2D{8.0, 8.0};
    n = 9;
    ok = Geometry::intersect_circle_circle(Point2D{0.0, 0.0}, 2.0, Point2D{1.0, 0.0}, 2.0, a, b, n);
    std::printf("v2_icc_wide ok=%d count=%d left_x=%.17g left_y=%.17g right_x=%.17g right_y=%.17g\n",
                ok ? 1 : 0, n, a.x, a.y, b.x, b.y);

    a = Point2D{7.0, 7.0};
    b = Point2D{8.0, 8.0};
    n = 9;
    ok = Geometry::intersect_circle_circle(Point2D{0.0, 0.0}, dmax, Point2D{1.0, 0.0}, dmax, a, b, n);
    std::printf("v2_icc_dbl_max ok=%d count=%d i1x=%.17g i1y=%.17g i2x=%.17g i2y=%.17g\n",
                ok ? 1 : 0, n, a.x, a.y, b.x, b.y);

    a = Point2D{7.0, 7.0};
    b = Point2D{8.0, 8.0};
    n = 9;
    ok = Geometry::intersect_circle_circle(Point2D{qnan, 0.0}, 1.0, Point2D{1.0, 0.0}, 1.0, a, b, n);
    std::printf("v2_icc_nan_c1 ok=%d count=%d i1x=%.17g i1y=%.17g i2x=%.17g i2y=%.17g\n",
                ok ? 1 : 0, n, a.x, a.y, b.x, b.y);

    a = Point2D{7.0, 7.0};
    b = Point2D{8.0, 8.0};
    n = 9;
    ok = Geometry::intersect_circle_circle(Point2D{0.0, 0.0}, 1.0, Point2D{pinf, 0.0}, 1.0, a, b, n);
    std::printf("v2_icc_inf_c2 ok=%d count=%d i1x=%.17g i1y=%.17g i2x=%.17g i2y=%.17g\n",
                ok ? 1 : 0, n, a.x, a.y, b.x, b.y);

    const double ext[3] = {2.0 + 0.5 * GEOMETRIC_EPS, 2.0 + GEOMETRIC_EPS, 2.0 + 2.0 * GEOMETRIC_EPS};
    const char* ext_tags[3] = {"v2_icc_ext_half_eps", "v2_icc_ext_eps", "v2_icc_ext_2eps"};
    for (int k = 0; k < 3; ++k) {
        a = Point2D{7.0, 7.0};
        b = Point2D{8.0, 8.0};
        n = 9;
        ok = Geometry::intersect_circle_circle(Point2D{0.0, 0.0}, 1.0, Point2D{ext[k], 0.0}, 1.0, a, b, n);
        std::printf("%s eps=%.17g dist=%.17g ok=%d count=%d\n",
                    ext_tags[k], GEOMETRIC_EPS, ext[k], ok ? 1 : 0, n);
    }

    const double inn[3] = {4.0 - 0.5 * GEOMETRIC_EPS, 4.0 - GEOMETRIC_EPS, 4.0 - 2.0 * GEOMETRIC_EPS};
    const char* inn_tags[3] = {"v2_icc_int_half_eps", "v2_icc_int_eps", "v2_icc_int_2eps"};
    for (int k = 0; k < 3; ++k) {
        a = Point2D{7.0, 7.0};
        b = Point2D{8.0, 8.0};
        n = 9;
        ok = Geometry::intersect_circle_circle(Point2D{0.0, 0.0}, 5.0, Point2D{inn[k], 0.0}, 1.0, a, b, n);
        std::printf("%s eps=%.17g dist=%.17g ok=%d count=%d\n",
                    inn_tags[k], GEOMETRIC_EPS, inn[k], ok ? 1 : 0, n);
    }

    a = Point2D{7.0, 7.0};
    b = Point2D{8.0, 8.0};
    n = 9;
    ok = Geometry::intersect_circle_circle(Point2D{0.0, 0.0}, 1.0, Point2D{2.0 + 5.0e-7, 0.0}, 1.0, a, b, n);
    std::printf("v2_icc_straddle_below eps=%.17g dist=%.17g ok=%d count=%d\n",
                GEOMETRIC_EPS, 2.0 + 5.0e-7, ok ? 1 : 0, n);

    a = Point2D{7.0, 7.0};
    b = Point2D{8.0, 8.0};
    n = 9;
    ok = Geometry::intersect_circle_circle(Point2D{0.0, 0.0}, 1.0, Point2D{2.0 + 5.0e-5, 0.0}, 1.0, a, b, n);
    std::printf("v2_icc_straddle_above eps=%.17g dist=%.17g ok=%d count=%d\n",
                GEOMETRIC_EPS, 2.0 + 5.0e-5, ok ? 1 : 0, n);

    a = Point2D{7.0, 7.0};
    b = Point2D{8.0, 8.0};
    n = 9;
    ok = Geometry::intersect_circle_circle(Point2D{1.0e8, 1.0e8}, 1.0e8, Point2D{2.0e8, 1.0e8}, 1.0e8, a, b, n);
    std::printf("v2_icc_env ok=%d count=%d i1x=%.17g i1y=%.17g i2x=%.17g i2y=%.17g\n",
                ok ? 1 : 0, n, a.x, a.y, b.x, b.y);
    return 0;
}
