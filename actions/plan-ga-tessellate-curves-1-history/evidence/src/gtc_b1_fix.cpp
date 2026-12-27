#include "nscad/geometry.hpp"
#include "nscad/policy.hpp"

#include <cmath>
#include <cstdio>
#include <limits>
#include <vector>

using namespace nscad::kernel;

static void dump_pts(const char* tag, const std::vector<Point2D>& pts) {
    std::printf("%s n=%zu", tag, pts.size());
    if (!pts.empty()) {
        std::printf(" p0x=%.17g p0y=%.17g pnx=%.17g pny=%.17g",
                    pts.front().x, pts.front().y, pts.back().x, pts.back().y);
        int finite = 1;
        for (const Point2D& p : pts) {
            if (!std::isfinite(p.x) || !std::isfinite(p.y)) finite = 0;
        }
        std::printf(" finite=%d", finite);
    }
    std::printf("\n");
}

int main() {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double inf = std::numeric_limits<double>::infinity();
    const double ninf = -inf;
    const double dmax = std::numeric_limits<double>::max();
    const Point2D p1{0.0, 0.0};
    const Point2D p2{2.0, 0.0};

    dump_pts("tb_nan_p1x", Geometry::tessellate_bulge(Point2D{nan, 0.0}, p2, 1.0, 0.01));
    dump_pts("tb_nan_p1y", Geometry::tessellate_bulge(Point2D{0.0, nan}, p2, 1.0, 0.01));
    dump_pts("tb_nan_p2x", Geometry::tessellate_bulge(p1, Point2D{nan, 0.0}, 1.0, 0.01));
    dump_pts("tb_nan_p2y", Geometry::tessellate_bulge(p1, Point2D{2.0, nan}, 1.0, 0.01));
    dump_pts("tb_pinf_p1x", Geometry::tessellate_bulge(Point2D{inf, 0.0}, p2, 1.0, 0.01));
    dump_pts("tb_ninf_p1x", Geometry::tessellate_bulge(Point2D{ninf, 0.0}, p2, 1.0, 0.01));
    dump_pts("tb_pinf_p2y", Geometry::tessellate_bulge(p1, Point2D{2.0, inf}, 1.0, 0.01));
    dump_pts("tb_ninf_p2y", Geometry::tessellate_bulge(p1, Point2D{2.0, ninf}, 1.0, 0.01));
    dump_pts("tb_nan_b", Geometry::tessellate_bulge(p1, p2, nan, 0.01));
    dump_pts("tb_pinf_b", Geometry::tessellate_bulge(p1, p2, inf, 0.01));
    dump_pts("tb_ninf_b", Geometry::tessellate_bulge(p1, p2, ninf, 0.01));
    dump_pts("tb_tol0", Geometry::tessellate_bulge(p1, p2, 1.0, 0.0));
    dump_pts("tb_tolneg", Geometry::tessellate_bulge(p1, p2, 1.0, -1.0));
    dump_pts("tb_tolnan", Geometry::tessellate_bulge(p1, p2, 1.0, nan));
    dump_pts("tb_tolinf", Geometry::tessellate_bulge(p1, p2, 1.0, inf));
    dump_pts("tb_tolninf", Geometry::tessellate_bulge(p1, p2, 1.0, ninf));
    dump_pts("tb_1e300", Geometry::tessellate_bulge(p1, p2, 1e300, 0.01));
    dump_pts("tb_dmax_b", Geometry::tessellate_bulge(p1, p2, dmax, 0.01));
    dump_pts("tb_dmax_p2", Geometry::tessellate_bulge(p1, Point2D{dmax, 0.0}, 1.0, 0.01));
    dump_pts("tb_straight", Geometry::tessellate_bulge(p1, p2, 0.0, 0.01));
    dump_pts("tb_sagitta_eps", Geometry::tessellate_bulge(p1, p2, 1e-6, 1e-9));
    dump_pts("tb_sagitta_above", Geometry::tessellate_bulge(p1, p2, 2e-6, 1e-9));
    dump_pts("tb_short_deg", Geometry::tessellate_bulge(Point2D{0.0, 0.0}, Point2D{1e-6, 0.0}, 3.0, 0.01));
    dump_pts("tb_below_eps", Geometry::tessellate_bulge(Point2D{0.0, 0.0}, Point2D{1e-7, 0.0}, 3.0, 0.01));
    dump_pts("tb_above_eps", Geometry::tessellate_bulge(Point2D{0.0, 0.0}, Point2D{1e-5, 0.0}, 3.0, 0.01));
    dump_pts("tb_arc", Geometry::tessellate_bulge(p1, p2, 1.0, 0.01));
    dump_pts("tb_1e15_c1", Geometry::tessellate_bulge(Point2D{0.0, 0.0}, Point2D{1.0, 0.0}, 1e15, 1.0));
    dump_pts("tb_env", Geometry::tessellate_bulge(Point2D{-1e8, 0.0}, Point2D{1e8, 0.0}, 1.0, 0.01));
    dump_pts("tb_same_dmax", Geometry::tessellate_bulge(Point2D{1.5e308, 0.0}, Point2D{1.5e308, 0.0}, 0.0, 0.01));
    dump_pts("tb_opp_1e308", Geometry::tessellate_bulge(Point2D{1.0e308, 0.0}, Point2D{-1.0e308, 0.0}, 1.0, 0.01));

    BulgeArc arc;
    const bool arc_ok = Geometry::bulge_arc(p1, p2, 1.0, arc);
    std::printf("arc_semi ok=%d mid_x=%.17g mid_y=%.17g radius=%.17g\n",
                arc_ok ? 1 : 0, arc.midpoint.x, arc.midpoint.y, arc.radius);
    const bool env_ok = Geometry::bulge_arc(Point2D{-1e8, 0.0}, Point2D{1e8, 0.0}, 1.0, arc);
    std::printf("arc_env ok=%d mid_x=%.17g mid_y=%.17g radius=%.17g\n",
                env_ok ? 1 : 0, arc.midpoint.x, arc.midpoint.y, arc.radius);

    const std::vector<Point2D> open_nan0{{nan, 0.0}, {2.0, 0.0}};
    const std::vector<Point2D> open_nan1{{0.0, 0.0}, {nan, 0.0}};
    const std::vector<Point2D> open_inf{{inf, 0.0}, {2.0, 0.0}};
    const std::vector<Point2D> open_ninf{{ninf, 0.0}, {2.0, 0.0}};
    const std::vector<Point2D> finite_open{{0.0, 0.0}, {2.0, 0.0}};
    const std::vector<double> b1{1.0};
    dump_pts("tp_nan_p0", Geometry::tessellate_polyline(open_nan0, b1, false, 0.01));
    dump_pts("tp_nan_p1", Geometry::tessellate_polyline(open_nan1, b1, false, 0.01));
    dump_pts("tp_pinf_p0", Geometry::tessellate_polyline(open_inf, b1, false, 0.01));
    dump_pts("tp_ninf_p0", Geometry::tessellate_polyline(open_ninf, b1, false, 0.01));
    dump_pts("tp_nan_b", Geometry::tessellate_polyline(finite_open, std::vector<double>{nan}, false, 0.01));
    dump_pts("tp_pinf_b", Geometry::tessellate_polyline(finite_open, std::vector<double>{inf}, false, 0.01));
    dump_pts("tp_ninf_b", Geometry::tessellate_polyline(finite_open, std::vector<double>{ninf}, false, 0.01));
    dump_pts("tp_excess_nan", Geometry::tessellate_polyline(finite_open, std::vector<double>{1.0, 0.0, nan}, false, 0.01));
    dump_pts("tp_excess_pinf", Geometry::tessellate_polyline(finite_open, std::vector<double>{1.0, 0.0, inf}, false, 0.01));
    dump_pts("tp_excess_ninf", Geometry::tessellate_polyline(finite_open, std::vector<double>{1.0, 0.0, ninf}, false, 0.01));
    const std::vector<Point2D> square{{0.0, 0.0}, {2.0, 0.0}, {2.0, 2.0}, {0.0, 2.0}};
    dump_pts("tp_sq_semi", Geometry::tessellate_polyline(square, std::vector<double>{1.0, 0.0, 0.0, 0.0}, true, 0.01));
    dump_pts("tp_sq_excess_nan", Geometry::tessellate_polyline(square, std::vector<double>{1.0, 0.0, 0.0, 0.0, nan}, true, 0.01));
    dump_pts("tp_sq_excess_pinf", Geometry::tessellate_polyline(square, std::vector<double>{1.0, 0.0, 0.0, 0.0, inf}, true, 0.01));
    dump_pts("tp_sq_excess_ninf", Geometry::tessellate_polyline(square, std::vector<double>{1.0, 0.0, 0.0, 0.0, ninf}, true, 0.01));
    dump_pts("tp_straight", Geometry::tessellate_polyline(square, std::vector<double>{}, true, 0.01));
    dump_pts("tp_short_deg", Geometry::tessellate_polyline(
        std::vector<Point2D>{{0.0, 0.0}, {1e-6, 0.0}}, std::vector<double>{3.0}, false, 0.01));
    dump_pts("tp_tol0", Geometry::tessellate_polyline(finite_open, b1, false, 0.0));
    dump_pts("tp_tolnan", Geometry::tessellate_polyline(finite_open, b1, false, nan));
    dump_pts("tp_empty", Geometry::tessellate_polyline(std::vector<Point2D>{}, std::vector<double>{}, false, 1.0));
    dump_pts("tp_one", Geometry::tessellate_polyline(std::vector<Point2D>{{3.0, 4.0}}, std::vector<double>{}, false, 1.0));
    dump_pts("tp_one_nan", Geometry::tessellate_polyline(std::vector<Point2D>{{nan, 4.0}}, std::vector<double>{}, false, 1.0));
    dump_pts("tp_dmax", Geometry::tessellate_polyline(
        std::vector<Point2D>{{0.0, 0.0}, {dmax, 0.0}}, std::vector<double>{1.0}, false, 0.01));
    dump_pts("tp_1e300", Geometry::tessellate_polyline(finite_open, std::vector<double>{1e300}, false, 0.01));
    dump_pts("tp_env", Geometry::tessellate_polyline(
        std::vector<Point2D>{{-1e8, 0.0}, {1e8, 0.0}}, std::vector<double>{1.0}, false, 0.01));
    dump_pts("tp_missing_bulge", Geometry::tessellate_polyline(square, std::vector<double>{0.5, 0.0, 1.0}, true, 0.01));

    Point2D i1{7.0, 7.0};
    Point2D i2{8.0, 8.0};
    int count = 9;
    const bool ok_ov = Geometry::intersect_circle_circle(
        Point2D{0.0, 0.0}, dmax, Point2D{1.0, 0.0}, dmax, i1, i2, count);
    std::printf("cc_dmax ok=%d count=%d i1x=%.17g i1y=%.17g i2x=%.17g i2y=%.17g\n",
                ok_ov ? 1 : 0, count, i1.x, i1.y, i2.x, i2.y);

    i1 = Point2D{7.0, 7.0};
    i2 = Point2D{8.0, 8.0};
    count = 9;
    const bool ok_nan = Geometry::intersect_circle_circle(
        Point2D{nan, 0.0}, 1.0, Point2D{1.0, 0.0}, 1.0, i1, i2, count);
    std::printf("cc_nan_c1 ok=%d count=%d i1x=%.17g i1y=%.17g i2x=%.17g i2y=%.17g\n",
                ok_nan ? 1 : 0, count, i1.x, i1.y, i2.x, i2.y);

    i1 = Point2D{7.0, 7.0};
    i2 = Point2D{8.0, 8.0};
    count = 9;
    const bool ok_inf = Geometry::intersect_circle_circle(
        Point2D{inf, 0.0}, 1.0, Point2D{1.0, 0.0}, 1.0, i1, i2, count);
    std::printf("cc_inf_c1 ok=%d count=%d i1x=%.17g i1y=%.17g i2x=%.17g i2y=%.17g\n",
                ok_inf ? 1 : 0, count, i1.x, i1.y, i2.x, i2.y);

    i1 = Point2D{7.0, 7.0};
    i2 = Point2D{8.0, 8.0};
    count = 9;
    const bool ok_two = Geometry::intersect_circle_circle(
        Point2D{0.0, 0.0}, 1.0, Point2D{1.0, 0.0}, 1.0, i1, i2, count);
    std::printf("cc_two ok=%d count=%d i1x=%.17g i1y=%.17g i2x=%.17g i2y=%.17g\n",
                ok_two ? 1 : 0, count, i1.x, i1.y, i2.x, i2.y);

    i1 = Point2D{7.0, 7.0};
    i2 = Point2D{8.0, 8.0};
    count = 9;
    const bool ok_one = Geometry::intersect_circle_circle(
        Point2D{0.0, 0.0}, 1.0, Point2D{2.0, 0.0}, 1.0, i1, i2, count);
    std::printf("cc_one ok=%d count=%d i1x=%.17g i1y=%.17g i2x=%.17g i2y=%.17g\n",
                ok_one ? 1 : 0, count, i1.x, i1.y, i2.x, i2.y);

    i1 = Point2D{7.0, 7.0};
    i2 = Point2D{8.0, 8.0};
    count = 9;
    const bool ok_miss = Geometry::intersect_circle_circle(
        Point2D{0.0, 0.0}, 1.0, Point2D{4.0, 0.0}, 1.0, i1, i2, count);
    std::printf("cc_miss ok=%d count=%d i1x=%.17g i1y=%.17g i2x=%.17g i2y=%.17g\n",
                ok_miss ? 1 : 0, count, i1.x, i1.y, i2.x, i2.y);

    i1 = Point2D{7.0, 7.0};
    i2 = Point2D{8.0, 8.0};
    count = 9;
    const bool ok_env = Geometry::intersect_circle_circle(
        Point2D{-1e8, 0.0}, 1e8, Point2D{1e8, 0.0}, 1e8, i1, i2, count);
    std::printf("cc_env ok=%d count=%d i1x=%.17g i1y=%.17g i2x=%.17g i2y=%.17g\n",
                ok_env ? 1 : 0, count, i1.x, i1.y, i2.x, i2.y);

    std::printf("kind_1e300=%d kind_short=%d kind_straight=%d kind_eps=%d kind_above=%d\n",
                static_cast<int>(Geometry::bulge_kind(p1, p2, 1e300)),
                static_cast<int>(Geometry::bulge_kind(Point2D{0.0, 0.0}, Point2D{1e-6, 0.0}, 3.0)),
                static_cast<int>(Geometry::bulge_kind(p1, p2, 0.0)),
                static_cast<int>(Geometry::bulge_kind(p1, p2, 1e-6)),
                static_cast<int>(Geometry::bulge_kind(p1, p2, 2e-6)));
    return 0;
}
