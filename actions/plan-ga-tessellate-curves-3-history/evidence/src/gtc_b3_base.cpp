#include "nscad/geometry.hpp"
#include "nscad/policy.hpp"

#include <cmath>
#include <cstdio>
#include <limits>
#include <vector>

using nscad::kernel::Bounds2D;
using nscad::kernel::Geometry;
using nscad::kernel::Point2D;

namespace {

void print_pts(const char* tag, const std::vector<Point2D>& pts) {
    std::printf("%s n=%zu", tag, pts.size());
    if (!pts.empty()) {
        std::printf(" p0x=%.17g p0y=%.17g pnx=%.17g pny=%.17g",
                    pts.front().x, pts.front().y, pts.back().x, pts.back().y);
    }
    std::printf("\n");
}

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
    const std::vector<Point2D> open{{0.0, 0.0}, {2.0, 0.0}};
    const std::vector<Point2D> square{{0.0, 0.0}, {2.0, 0.0}, {2.0, 2.0}, {0.0, 2.0}};
    const std::vector<double> one_arc{1.0};
    const Point2D a{0.0, 0.0};
    const Point2D b{2.0, 0.0};

    print_pts("poly_neg_tol", Geometry::tessellate_polyline(open, one_arc, false, -1.0));
    print_pts("poly_neg_small", Geometry::tessellate_polyline(open, one_arc, false, -0.01));
    print_pts("poly_pinf_tol", Geometry::tessellate_polyline(open, one_arc, false, inf));
    print_pts("poly_ninf_tol", Geometry::tessellate_polyline(open, one_arc, false, ninf));
    print_pts("poly_zero_tol", Geometry::tessellate_polyline(open, one_arc, false, 0.0));
    print_pts("poly_nan_tol", Geometry::tessellate_polyline(open, one_arc, false, nan));
    print_pts("poly_nan_vertex", Geometry::tessellate_polyline(
        std::vector<Point2D>{{nan, 0.0}, {2.0, 0.0}}, one_arc, false, 0.01));
    print_pts("poly_nan_bulge", Geometry::tessellate_polyline(open, std::vector<double>{nan}, false, 0.01));
    print_pts("poly_excess_nan", Geometry::tessellate_polyline(
        open, std::vector<double>{1.0, 0.0, nan}, false, 0.01));
    print_pts("poly_dmax", Geometry::tessellate_polyline(
        std::vector<Point2D>{{0.0, 0.0}, {dmax, 0.0}}, one_arc, false, 0.01));
    print_pts("poly_1e300", Geometry::tessellate_polyline(open, std::vector<double>{1e300}, false, 0.01));
    print_pts("poly_straight", Geometry::tessellate_polyline(square, std::vector<double>{}, true, 0.01));
    print_pts("poly_short_deg", Geometry::tessellate_polyline(
        std::vector<Point2D>{{0.0, 0.0}, {1e-6, 0.0}}, std::vector<double>{3.0}, false, 0.01));
    print_pts("poly_semi", Geometry::tessellate_polyline(
        square, std::vector<double>{1.0, 0.0, 0.0, 0.0}, true, 0.01));
    print_pts("poly_env", Geometry::tessellate_polyline(
        std::vector<Point2D>{{1e8, 0.0}, {1e8 + 2.0, 0.0}}, one_arc, false, 0.01));

    print_pts("tb_straight", Geometry::tessellate_bulge(a, b, 0.0, 0.01));
    print_pts("tb_short_deg", Geometry::tessellate_bulge(Point2D{0.0, 0.0}, Point2D{1e-6, 0.0}, 3.0, 0.01));
    print_pts("tb_semi", Geometry::tessellate_bulge(a, b, 1.0, 0.01));
    print_pts("tb_nan_p1", Geometry::tessellate_bulge(Point2D{nan, 0.0}, b, 1.0, 0.01));
    print_pts("tb_neg_tol", Geometry::tessellate_bulge(a, b, 1.0, -1.0));
    print_pts("tb_inf_tol", Geometry::tessellate_bulge(a, b, 1.0, inf));

    print_box("box_nan_bulge", Geometry::arc_segment_bounds(a, b, nan));
    print_box("box_dmax_p2", Geometry::arc_segment_bounds(a, Point2D{dmax, 0.0}, 1.0));
    print_box("box_straight", Geometry::arc_segment_bounds(a, b, 0.0));
    print_box("box_short_deg", Geometry::arc_segment_bounds(Point2D{0.0, 0.0}, Point2D{1e-6, 0.0}, 3.0));
    print_box("box_semi", Geometry::arc_segment_bounds(a, b, 1.0));
    print_box("box_env", Geometry::arc_segment_bounds(Point2D{1e8, 0.0}, Point2D{1e8 + 2.0, 0.0}, 1.0));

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
        const bool ok = Geometry::intersect_line_circle(Point2D{-2.0, 0.0}, Point2D{ninf, 0.0},
                                                        Point2D{0.0, 0.0}, 1.0, i1, i2, count);
        print_hit("ilc_ninf_p2", ok, count, i1, i2);
    }
    {
        Point2D i1{7.0, 7.0};
        Point2D i2{8.0, 8.0};
        int count = 9;
        const bool ok = Geometry::intersect_line_circle(Point2D{-2.0, 0.0}, Point2D{2.0, 0.0},
                                                        Point2D{inf, 0.0}, 1.0, i1, i2, count);
        print_hit("ilc_inf_c", ok, count, i1, i2);
    }
    {
        Point2D i1{7.0, 7.0};
        Point2D i2{8.0, 8.0};
        int count = 9;
        const bool ok = Geometry::intersect_line_circle(Point2D{-2.0, 0.0}, Point2D{2.0, 0.0},
                                                        Point2D{0.0, 0.0}, inf, i1, i2, count);
        print_hit("ilc_inf_r", ok, count, i1, i2);
    }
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
        const bool ok = Geometry::intersect_line_circle(Point2D{-2.0, 1e8}, Point2D{2.0, 1e8},
                                                        Point2D{0.0, 1e8}, 1.0, i1, i2, count);
        print_hit("ilc_env", ok, count, i1, i2);
    }

    {
        Point2D i1{7.0, 7.0};
        Point2D i2{8.0, 8.0};
        int count = 9;
        const bool ok = Geometry::intersect_circle_circle(Point2D{inf, 0.0}, 1.0,
                                                          Point2D{1.0, 0.0}, 1.0, i1, i2, count);
        print_hit("icc_inf_c1", ok, count, i1, i2);
    }
    {
        Point2D i1{7.0, 7.0};
        Point2D i2{8.0, 8.0};
        int count = 9;
        const bool ok = Geometry::intersect_circle_circle(Point2D{0.0, 0.0}, 1.0,
                                                          Point2D{ninf, 0.0}, 1.0, i1, i2, count);
        print_hit("icc_ninf_c2", ok, count, i1, i2);
    }
    {
        Point2D i1{7.0, 7.0};
        Point2D i2{8.0, 8.0};
        int count = 9;
        const bool ok = Geometry::intersect_circle_circle(Point2D{0.0, 0.0}, inf,
                                                          Point2D{1.0, 0.0}, 1.0, i1, i2, count);
        print_hit("icc_inf_r1", ok, count, i1, i2);
    }
    {
        Point2D i1{7.0, 7.0};
        Point2D i2{8.0, 8.0};
        int count = 9;
        const bool ok = Geometry::intersect_circle_circle(Point2D{0.0, 0.0}, dmax,
                                                          Point2D{1.0, 0.0}, dmax, i1, i2, count);
        print_hit("icc_dmax", ok, count, i1, i2);
    }
    {
        Point2D i1{7.0, 7.0};
        Point2D i2{8.0, 8.0};
        int count = 9;
        const bool ok = Geometry::intersect_circle_circle(Point2D{nan, 0.0}, 1.0,
                                                          Point2D{1.0, 0.0}, 1.0, i1, i2, count);
        print_hit("icc_nan_c1", ok, count, i1, i2);
    }
    {
        Point2D i1{7.0, 7.0};
        Point2D i2{8.0, 8.0};
        int count = 9;
        const bool ok = Geometry::intersect_circle_circle(Point2D{0.0, 0.0}, 1.0,
                                                          Point2D{1.0, 0.0}, 1.0, i1, i2, count);
        print_hit("icc_unit", ok, count, i1, i2);
    }
    {
        Point2D both{7.0, 7.0};
        int count = 9;
        const bool ok = Geometry::intersect_circle_circle(Point2D{0.0, 0.0}, 1.0,
                                                          Point2D{1.0, 0.0}, 1.0, both, both, count);
        std::printf("icc_alias ok=%d count=%d bothx=%.17g bothy=%.17g\n",
                    ok ? 1 : 0, count, both.x, both.y);
    }
    {
        Point2D i1{7.0, 7.0};
        Point2D i2{8.0, 8.0};
        int count = 9;
        const bool ok = Geometry::intersect_circle_circle(Point2D{1e8, 0.0}, 1.0,
                                                          Point2D{1e8 + 1.0, 0.0}, 1.0, i1, i2, count);
        print_hit("icc_env", ok, count, i1, i2);
    }

    {
        Point2D i1{7.0, 7.0};
        Point2D i2{8.0, 8.0};
        int count = 9;
        const bool ok = Geometry::intersect_line_arc(Point2D{nan, -0.5}, Point2D{2.0, -0.5},
                                                     Point2D{0.0, 0.0}, 1.0, nscad::kernel::PI / 2.0, 0.0,
                                                     i1, i2, count);
        print_hit("ila_nan_p1", ok, count, i1, i2);
    }
    {
        Point2D i1{7.0, 7.0};
        Point2D i2{8.0, 8.0};
        int count = 9;
        const bool ok = Geometry::intersect_line_arc(Point2D{-2.0, -0.5}, Point2D{2.0, -0.5},
                                                     Point2D{nan, 0.0}, 1.0, nscad::kernel::PI / 2.0, 0.0,
                                                     i1, i2, count);
        print_hit("ila_nan_c", ok, count, i1, i2);
    }
    {
        Point2D i1{7.0, 7.0};
        Point2D i2{8.0, 8.0};
        int count = 9;
        const bool ok = Geometry::intersect_line_arc(Point2D{inf, -0.5}, Point2D{2.0, -0.5},
                                                     Point2D{0.0, 0.0}, 1.0, nscad::kernel::PI / 2.0, 0.0,
                                                     i1, i2, count);
        print_hit("ila_inf_p1", ok, count, i1, i2);
    }
    {
        Point2D i1{7.0, 7.0};
        Point2D i2{8.0, 8.0};
        int count = 9;
        const bool ok = Geometry::intersect_line_arc(Point2D{-2.0, -0.5}, Point2D{ninf, -0.5},
                                                     Point2D{0.0, 0.0}, 1.0, nscad::kernel::PI / 2.0, 0.0,
                                                     i1, i2, count);
        print_hit("ila_ninf_p2", ok, count, i1, i2);
    }
    {
        Point2D i1{7.0, 7.0};
        Point2D i2{8.0, 8.0};
        int count = 9;
        const bool ok = Geometry::intersect_line_arc(Point2D{-2.0, -0.5}, Point2D{2.0, -0.5},
                                                     Point2D{0.0, 0.0}, inf, nscad::kernel::PI / 2.0, 0.0,
                                                     i1, i2, count);
        print_hit("ila_inf_r", ok, count, i1, i2);
    }
    {
        Point2D i1{7.0, 7.0};
        Point2D i2{8.0, 8.0};
        int count = 9;
        const bool ok = Geometry::intersect_line_arc(Point2D{-dmax, -0.5}, Point2D{dmax, -0.5},
                                                     Point2D{0.0, 0.0}, 1.0, nscad::kernel::PI / 2.0, 0.0,
                                                     i1, i2, count);
        print_hit("ila_dmax", ok, count, i1, i2);
    }
    {
        Point2D i1{7.0, 7.0};
        Point2D i2{8.0, 8.0};
        int count = 9;
        const bool ok = Geometry::intersect_line_arc(Point2D{-2.0, -0.5}, Point2D{2.0, -0.5},
                                                     Point2D{0.0, 0.0}, 1e300, nscad::kernel::PI / 2.0, 0.0,
                                                     i1, i2, count);
        print_hit("ila_1e300_r", ok, count, i1, i2);
    }
    {
        Point2D i1{7.0, 7.0};
        Point2D i2{8.0, 8.0};
        int count = 9;
        const bool ok = Geometry::intersect_line_arc(Point2D{-2.0, -0.5}, Point2D{2.0, -0.5},
                                                     Point2D{0.0, 0.0}, 1.0, nscad::kernel::PI / 2.0, 0.0,
                                                     i1, i2, count);
        print_hit("ila_unit", ok, count, i1, i2);
    }
    {
        Point2D both{7.0, 7.0};
        int count = 9;
        const bool ok = Geometry::intersect_line_arc(Point2D{-2.0, -0.5}, Point2D{2.0, -0.5},
                                                     Point2D{0.0, 0.0}, 1.0, nscad::kernel::PI / 2.0, 0.0,
                                                     both, both, count);
        std::printf("ila_alias ok=%d count=%d bothx=%.17g bothy=%.17g\n",
                    ok ? 1 : 0, count, both.x, both.y);
    }
    {
        Point2D i1{7.0, 7.0};
        Point2D i2{8.0, 8.0};
        int count = 9;
        const bool ok = Geometry::intersect_line_arc(Point2D{-2.0, 1e8 - 0.5}, Point2D{2.0, 1e8 - 0.5},
                                                     Point2D{0.0, 1e8}, 1.0, nscad::kernel::PI / 2.0, 0.0,
                                                     i1, i2, count);
        print_hit("ila_env", ok, count, i1, i2);
    }
    {
        Point2D i1{7.0, 7.0};
        Point2D i2{8.0, 8.0};
        int count = 9;
        const bool ok = Geometry::intersect_line_arc(Point2D{-2.0, -0.5}, Point2D{2.0, -0.5},
                                                     Point2D{0.0, 0.0}, 1.0, nan, 0.0,
                                                     i1, i2, count);
        print_hit("ila_nan_start", ok, count, i1, i2);
    }

    return 0;
}
