#include "nscad/geometry.hpp"
#include "nscad/policy.hpp"
#include "internal/tolerance.hpp"

#include <cmath>
#include <cstdio>
#include <limits>
#include <vector>

using nscad::kernel::Bounds2D;
using nscad::kernel::Geometry;
using nscad::kernel::Point2D;
using nscad::kernel::detail::arc_angle_tol;
using nscad::kernel::detail::length_reaches;
using nscad::kernel::policy::ANGLE_EPS;
using nscad::kernel::policy::GEOMETRIC_EPS;

namespace {

volatile double g_sink = 0.0;

double vol(double x) {
    g_sink = x;
    return g_sink;
}

void print_lc(const char* tag, double y) {
    Point2D i1{7.0, 7.0};
    Point2D i2{8.0, 8.0};
    int count = 0;
    const bool ok = Geometry::intersect_line_circle(Point2D{-2.0, y}, Point2D{2.0, y},
                                                    Point2D{0.0, 0.0}, 1.0, i1, i2, count);
    const double h = std::abs(y);
    std::printf("%s ok=%d count=%d h=%.17g lr=%d i1x=%.17g i1y=%.17g i2x=%.17g i2y=%.17g\n",
                tag, ok ? 1 : 0, count, h, length_reaches(1.0, h) ? 1 : 0, i1.x, i1.y, i2.x, i2.y);
}

void print_cc_ext(const char* tag, double dist) {
    Point2D i1{7.0, 7.0};
    Point2D i2{8.0, 8.0};
    int count = 0;
    const bool ok = Geometry::intersect_circle_circle(Point2D{0.0, 0.0}, 1.0, Point2D{dist, 0.0},
                                                      1.0, i1, i2, count);
    std::printf("%s ok=%d count=%d dist=%.17g lr=%d i1x=%.17g i1y=%.17g\n",
                tag, ok ? 1 : 0, count, dist, length_reaches(2.0, dist) ? 1 : 0, i1.x, i1.y);
}

void print_cc_int(const char* tag, double dist) {
    Point2D i1{7.0, 7.0};
    Point2D i2{8.0, 8.0};
    int count = 0;
    const bool ok = Geometry::intersect_circle_circle(Point2D{0.0, 0.0}, 2.0, Point2D{dist, 0.0},
                                                      1.0, i1, i2, count);
    std::printf("%s ok=%d count=%d dist=%.17g lr=%d i1x=%.17g i1y=%.17g\n",
                tag, ok ? 1 : 0, count, dist, length_reaches(dist, 1.0) ? 1 : 0, i1.x, i1.y);
}

}  // namespace

int main() {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double eps = GEOMETRIC_EPS;
    const double aeps = ANGLE_EPS;

    std::printf("lr_eq=%d lr_half=%d lr_two=%d lr_nan_need=%d lr_nan_far=%d\n",
                length_reaches(vol(1.0), vol(1.0 + eps)) ? 1 : 0,
                length_reaches(vol(1.0), vol(1.0 + 0.5 * eps)) ? 1 : 0,
                length_reaches(vol(1.0), vol(1.0 + 2.0 * eps)) ? 1 : 0,
                length_reaches(vol(1.0), vol(nan)) ? 1 : 0,
                length_reaches(vol(nan), vol(1.0)) ? 1 : 0);

    print_lc("lc_touch", vol(1.0));
    print_lc("lc_half", vol(1.0 + 0.5 * eps));
    print_lc("lc_eps", vol(1.0 + eps));
    print_lc("lc_two", vol(1.0 + 2.0 * eps));

    print_cc_ext("cc_touch", vol(2.0));
    print_cc_ext("cc_half", vol(2.0 + 0.5 * eps));
    print_cc_ext("cc_eps", vol(2.0 + eps));
    print_cc_ext("cc_two", vol(2.0 + 2.0 * eps));

    print_cc_int("cci_touch", vol(1.0));
    print_cc_int("cci_half", vol(1.0 - 0.5 * eps));
    print_cc_int("cci_eps", vol(1.0 - eps));
    print_cc_int("cci_two", vol(1.0 - 2.0 * eps));

    std::printf("aat_r1=%.17g aeps=%.17g aat_r1e8=%.17g aat_nan=%d\n",
                arc_angle_tol(vol(1.0)), aeps, arc_angle_tol(vol(1.0e8)),
                std::isnan(arc_angle_tol(vol(nan))) ? 1 : 0);
    std::printf("ang_end=%d ang_half_aeps=%d ang_two_aeps=%d ang_half_aat=%d ang_nan=%d\n",
                Geometry::is_angle_on_arc(vol(1.0), vol(0.0), vol(1.0)) ? 1 : 0,
                Geometry::is_angle_on_arc(vol(1.0 + 0.5 * aeps), vol(0.0), vol(1.0)) ? 1 : 0,
                Geometry::is_angle_on_arc(vol(1.0 + 2.0 * aeps), vol(0.0), vol(1.0)) ? 1 : 0,
                Geometry::is_angle_on_arc(vol(1.0 + 0.5 * arc_angle_tol(1.0)), vol(0.0), vol(1.0))
                    ? 1
                    : 0,
                Geometry::is_angle_on_arc(vol(nan), vol(0.0), vol(1.0)) ? 1 : 0);

    const std::vector<Point2D> sq{{0.0, 0.0}, {2.0, 0.0}, {2.0, 2.0}, {0.0, 2.0}};
    const std::vector<double> one_arc{1.0, 0.0, 0.0, 0.0};
    const std::vector<Point2D> sq_nan{{nan, 0.0}, {2.0, 0.0}, {2.0, 2.0}, {0.0, 2.0}};
    const std::vector<double> excess_nan{1.0, 0.0, 0.0, 0.0, nan};
    const std::vector<Point2D> tp_ok =
        Geometry::tessellate_polyline(sq, one_arc, true, 0.01);
    const std::vector<Point2D> tp_nan =
        Geometry::tessellate_polyline(sq_nan, one_arc, true, 0.01);
    const std::vector<Point2D> tp_ex =
        Geometry::tessellate_polyline(sq, excess_nan, true, 0.01);
    std::printf("tp_ok_n=%zu tp_nan_n=%zu tp_nan0x=%.17g tp_ex_n=%zu\n",
                tp_ok.size(), tp_nan.size(),
                tp_nan.empty() ? 0.0 : tp_nan.front().x, tp_ex.size());

    const Bounds2D box_ok = Geometry::arc_segment_bounds(Point2D{0.0, 0.0}, Point2D{2.0, 0.0}, 1.0);
    const Bounds2D box_nanb =
        Geometry::arc_segment_bounds(Point2D{0.0, 0.0}, Point2D{2.0, 0.0}, nan);
    const Bounds2D box_nanp =
        Geometry::arc_segment_bounds(Point2D{nan, 0.0}, Point2D{2.0, 0.0}, 1.0);
    std::printf("box_ok empty=%d miny=%.17g box_nanb empty=%d miny=%.17g maxy=%.17g box_nanp empty=%d\n",
                box_ok.is_empty() ? 1 : 0, box_ok.min_pt.y,
                box_nanb.is_empty() ? 1 : 0, box_nanb.min_pt.y, box_nanb.max_pt.y,
                box_nanp.is_empty() ? 1 : 0);

    const std::vector<Point2D> tb_nan =
        Geometry::tessellate_bulge(Point2D{0.0, 0.0}, Point2D{2.0, 0.0}, nan, 0.01);
    std::printf("tb_nan_n=%zu tb_nan0x=%.17g tb_nan1x=%.17g\n",
                tb_nan.size(), tb_nan.front().x, tb_nan.back().x);

    Point2D a1{7.0, 7.0};
    Point2D a2{8.0, 8.0};
    int ac = 0;
    const bool aok = Geometry::intersect_line_arc(Point2D{-2.0, 0.0}, Point2D{2.0, 0.0},
                                                  Point2D{0.0, 0.0}, 1.0, 0.0, 1.5707963267948966,
                                                  a1, a2, ac);
    std::printf("la_right ok=%d count=%d a1x=%.17g a1y=%.17g\n",
                aok ? 1 : 0, ac, a1.x, a1.y);

    return 0;
}
