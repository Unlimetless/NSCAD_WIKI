// Reviewer post-fix probe for ga-tessellate-curves batch 3 (plan-v1.md).
// Pure TEST_GAP batch: Q5 edits only nscad/tests/, so the Q5 kernel equals the
// base kernel ccc7519; this driver links the live kernel library and calls the
// six scoped public functions with no local copy of any kernel body.
#include "kernel.h"
#include <cstdio>
#include <limits>
#include <vector>

using namespace nscad::kernel;

namespace {

const double kInf = std::numeric_limits<double>::infinity();
const double kNaN = std::numeric_limits<double>::quiet_NaN();
const double kDmax = std::numeric_limits<double>::max();

void print_poly(const char* tag, const std::vector<Point2D>& v) {
    const std::size_t n = v.size();
    if (n == 0) {
        std::printf("%s n=0\n", tag);
        return;
    }
    std::printf("%s n=%zu firstx=%.17g firsty=%.17g lastx=%.17g lasty=%.17g\n",
                tag, n, v.front().x, v.front().y, v.back().x, v.back().y);
}

void print_box(const char* tag, const Bounds2D& b) {
    std::printf("%s empty=%d minx=%.17g miny=%.17g maxx=%.17g maxy=%.17g\n",
                tag, b.is_empty() ? 1 : 0, b.min_pt.x, b.min_pt.y, b.max_pt.x, b.max_pt.y);
}

void print_hits(const char* tag, bool ok, const Point2D& i1, const Point2D& i2, int count) {
    std::printf("%s ok=%d count=%d i1x=%.17g i1y=%.17g i2x=%.17g i2y=%.17g\n",
                tag, ok ? 1 : 0, count, i1.x, i1.y, i2.x, i2.y);
}

} // namespace

int main() {
    const std::vector<Point2D> open_pts{{0.0, 0.0}, {2.0, 0.0}};
    const std::vector<Point2D> square_pts{{0.0, 0.0}, {2.0, 0.0}, {2.0, 2.0}, {0.0, 2.0}};

    // ---- tessellate_polyline: Q4 pin TessellatePolyline_NegativeAndInfToleranceReturnEmpty
    print_poly("poly_neg_tol", Geometry::tessellate_polyline(open_pts, std::vector<double>{1.0}, false, -1.0));
    print_poly("poly_neg_tol_small", Geometry::tessellate_polyline(open_pts, std::vector<double>{1.0}, false, -0.01));
    print_poly("poly_posinf_tol", Geometry::tessellate_polyline(open_pts, std::vector<double>{1.0}, false, kInf));
    print_poly("poly_neginf_tol", Geometry::tessellate_polyline(open_pts, std::vector<double>{1.0}, false, -kInf));
    print_poly("poly_straight", Geometry::tessellate_polyline(square_pts, std::vector<double>{}, true, 0.01));
    print_poly("poly_short_deg", Geometry::tessellate_polyline(
                                    std::vector<Point2D>{{0.0, 0.0}, {1e-6, 0.0}},
                                    std::vector<double>{3.0}, false, 0.01));
    print_poly("poly_semi", Geometry::tessellate_polyline(square_pts, std::vector<double>{1.0, 0.0, 0.0, 0.0}, true, 0.01));

    // ---- tessellate_bulge (scoped public function; no local copy)
    print_poly("tb_semi", Geometry::tessellate_bulge(Point2D{0.0, 0.0}, Point2D{2.0, 0.0}, 1.0, 0.01));
    print_poly("tb_straight", Geometry::tessellate_bulge(Point2D{0.0, 0.0}, Point2D{2.0, 0.0}, 0.0, 0.01));
    print_poly("tb_short_deg", Geometry::tessellate_bulge(Point2D{0.0, 0.0}, Point2D{1e-6, 0.0}, 3.0, 0.01));
    print_poly("tb_nan_p1", Geometry::tessellate_bulge(Point2D{kNaN, 0.0}, Point2D{2.0, 0.0}, 1.0, 0.01));
    print_poly("tb_neg_tol", Geometry::tessellate_bulge(Point2D{0.0, 0.0}, Point2D{2.0, 0.0}, 1.0, -1.0));
    print_poly("tb_inf_tol", Geometry::tessellate_bulge(Point2D{0.0, 0.0}, Point2D{2.0, 0.0}, 1.0, kInf));

    // ---- arc_segment_bounds (scoped public function; no local copy)
    print_box("box_semi", Geometry::arc_segment_bounds(Point2D{0.0, 0.0}, Point2D{2.0, 0.0}, 1.0));
    print_box("box_straight", Geometry::arc_segment_bounds(Point2D{0.0, 0.0}, Point2D{2.0, 0.0}, 0.0));
    print_box("box_nan_bulge", Geometry::arc_segment_bounds(Point2D{0.0, 0.0}, Point2D{2.0, 0.0}, kNaN));
    print_box("box_dmax_p2", Geometry::arc_segment_bounds(Point2D{0.0, 0.0}, Point2D{kDmax, 0.0}, 1.0));
    print_box("box_env", Geometry::arc_segment_bounds(Point2D{1.0e8, 0.0}, Point2D{1.0e8 + 2.0, 0.0}, 1.0));

    // ---- intersect_line_circle: Q4 pin IntersectLineCircle_InfReturnsFalse
    {
        Point2D i1{7.0, 7.0};
        Point2D i2{8.0, 8.0};
        int count = 9;
        const bool ok = Geometry::intersect_line_circle(Point2D{kInf, 0.0}, Point2D{2.0, 0.0},
                                                       Point2D{0.0, 0.0}, 1.0, i1, i2, count);
        print_hits("ilc_inf_p1", ok, i1, i2, count);
    }
    {
        Point2D i1{7.0, 7.0};
        Point2D i2{8.0, 8.0};
        int count = 9;
        const bool ok = Geometry::intersect_line_circle(Point2D{-2.0, 0.0}, Point2D{-kInf, 0.0},
                                                       Point2D{0.0, 0.0}, 1.0, i1, i2, count);
        print_hits("ilc_ninf_p2", ok, i1, i2, count);
    }
    {
        Point2D i1{7.0, 7.0};
        Point2D i2{8.0, 8.0};
        int count = 9;
        const bool ok = Geometry::intersect_line_circle(Point2D{-2.0, 0.0}, Point2D{2.0, 0.0},
                                                       Point2D{kInf, 0.0}, 1.0, i1, i2, count);
        print_hits("ilc_inf_center", ok, i1, i2, count);
    }
    {
        Point2D i1{7.0, 7.0};
        Point2D i2{8.0, 8.0};
        int count = 9;
        const bool ok = Geometry::intersect_line_circle(Point2D{-2.0, 0.0}, Point2D{2.0, 0.0},
                                                       Point2D{0.0, 0.0}, kInf, i1, i2, count);
        print_hits("ilc_inf_radius", ok, i1, i2, count);
    }
    {
        Point2D i1{7.0, 7.0};
        Point2D i2{8.0, 8.0};
        int count = 9;
        const bool ok = Geometry::intersect_line_circle(Point2D{-kDmax, 0.0}, Point2D{kDmax, 0.0},
                                                       Point2D{0.0, 0.0}, 1.0, i1, i2, count);
        print_hits("ilc_dmax_span", ok, i1, i2, count);
    }
    {
        Point2D i1{7.0, 7.0};
        Point2D i2{8.0, 8.0};
        int count = 9;
        const bool ok = Geometry::intersect_line_circle(Point2D{kNaN, 0.0}, Point2D{2.0, 0.0},
                                                       Point2D{0.0, 0.0}, 1.0, i1, i2, count);
        print_hits("ilc_nan_p1", ok, i1, i2, count);
    }
    {
        Point2D i1{7.0, 7.0};
        Point2D i2{8.0, 8.0};
        int count = 9;
        const bool ok = Geometry::intersect_line_circle(Point2D{-2.0, 0.0}, Point2D{2.0, 0.0},
                                                       Point2D{0.0, 0.0}, 1.0, i1, i2, count);
        print_hits("ilc_unit", ok, i1, i2, count);
    }
    {
        Point2D i1{7.0, 7.0};
        Point2D i2{8.0, 8.0};
        int count = 9;
        const bool ok = Geometry::intersect_line_circle(Point2D{-2.0, 1.0e8}, Point2D{2.0, 1.0e8},
                                                       Point2D{0.0, 1.0e8}, 1.0, i1, i2, count);
        print_hits("ilc_env", ok, i1, i2, count);
    }

    // ---- intersect_circle_circle: Q4 pin IntersectCircleCircle_InfAndPreserveOutputs
    {
        Point2D i1{7.0, 7.0};
        Point2D i2{8.0, 8.0};
        int count = 9;
        const bool ok = Geometry::intersect_circle_circle(Point2D{kInf, 0.0}, 1.0,
                                                         Point2D{1.0, 0.0}, 1.0, i1, i2, count);
        print_hits("icc_inf_c1", ok, i1, i2, count);
    }
    {
        Point2D i1{7.0, 7.0};
        Point2D i2{8.0, 8.0};
        int count = 9;
        const bool ok = Geometry::intersect_circle_circle(Point2D{0.0, 0.0}, 1.0,
                                                         Point2D{-kInf, 0.0}, 1.0, i1, i2, count);
        print_hits("icc_ninf_c2", ok, i1, i2, count);
    }
    {
        Point2D i1{7.0, 7.0};
        Point2D i2{8.0, 8.0};
        int count = 9;
        const bool ok = Geometry::intersect_circle_circle(Point2D{0.0, 0.0}, kInf,
                                                         Point2D{1.0, 0.0}, 1.0, i1, i2, count);
        print_hits("icc_inf_r1", ok, i1, i2, count);
    }
    {
        Point2D i1{7.0, 7.0};
        Point2D i2{8.0, 8.0};
        int count = 9;
        const bool ok = Geometry::intersect_circle_circle(Point2D{0.0, 0.0}, kDmax,
                                                         Point2D{1.0, 0.0}, kDmax, i1, i2, count);
        print_hits("icc_dmax_radii", ok, i1, i2, count);
    }
    {
        Point2D i1{7.0, 7.0};
        Point2D i2{8.0, 8.0};
        int count = 9;
        const bool ok = Geometry::intersect_circle_circle(Point2D{kNaN, 0.0}, 1.0,
                                                         Point2D{1.0, 0.0}, 1.0, i1, i2, count);
        print_hits("icc_nan_c1", ok, i1, i2, count);
    }
    {
        Point2D i1{7.0, 7.0};
        Point2D i2{8.0, 8.0};
        int count = 9;
        const bool ok = Geometry::intersect_circle_circle(Point2D{0.0, 0.0}, 1.0,
                                                         Point2D{1.0, 0.0}, 1.0, i1, i2, count);
        print_hits("icc_unit", ok, i1, i2, count);
    }
    {
        Point2D i1{7.0, 7.0};
        Point2D i2{8.0, 8.0};
        int count = 9;
        const bool ok = Geometry::intersect_circle_circle(Point2D{1.0e8, 0.0}, 1.0,
                                                         Point2D{1.0e8 + 1.0, 0.0}, 1.0, i1, i2, count);
        print_hits("icc_env", ok, i1, i2, count);
    }

    // ---- intersect_line_arc: Q4 pin IntersectLineArc_NonFiniteOverflowAndPreserve
    {
        Point2D i1{7.0, 7.0};
        Point2D i2{8.0, 8.0};
        int count = 9;
        const bool ok = Geometry::intersect_line_arc(Point2D{kNaN, -0.5}, Point2D{2.0, -0.5},
                                                    Point2D{0.0, 0.0}, 1.0, PI / 2.0, 0.0,
                                                    i1, i2, count);
        print_hits("ila_nan_p1", ok, i1, i2, count);
    }
    {
        Point2D i1{7.0, 7.0};
        Point2D i2{8.0, 8.0};
        int count = 9;
        const bool ok = Geometry::intersect_line_arc(Point2D{-2.0, -0.5}, Point2D{2.0, -0.5},
                                                    Point2D{kNaN, 0.0}, 1.0, PI / 2.0, 0.0,
                                                    i1, i2, count);
        print_hits("ila_nan_center", ok, i1, i2, count);
    }
    {
        Point2D i1{7.0, 7.0};
        Point2D i2{8.0, 8.0};
        int count = 9;
        const bool ok = Geometry::intersect_line_arc(Point2D{kInf, -0.5}, Point2D{2.0, -0.5},
                                                    Point2D{0.0, 0.0}, 1.0, PI / 2.0, 0.0,
                                                    i1, i2, count);
        print_hits("ila_inf_p1", ok, i1, i2, count);
    }
    {
        Point2D i1{7.0, 7.0};
        Point2D i2{8.0, 8.0};
        int count = 9;
        const bool ok = Geometry::intersect_line_arc(Point2D{-2.0, -0.5}, Point2D{-kInf, -0.5},
                                                    Point2D{0.0, 0.0}, 1.0, PI / 2.0, 0.0,
                                                    i1, i2, count);
        print_hits("ila_ninf_p2", ok, i1, i2, count);
    }
    {
        Point2D i1{7.0, 7.0};
        Point2D i2{8.0, 8.0};
        int count = 9;
        const bool ok = Geometry::intersect_line_arc(Point2D{-2.0, -0.5}, Point2D{2.0, -0.5},
                                                    Point2D{0.0, 0.0}, kInf, PI / 2.0, 0.0,
                                                    i1, i2, count);
        print_hits("ila_inf_radius", ok, i1, i2, count);
    }
    {
        Point2D i1{7.0, 7.0};
        Point2D i2{8.0, 8.0};
        int count = 9;
        const bool ok = Geometry::intersect_line_arc(Point2D{-kDmax, -0.5}, Point2D{kDmax, -0.5},
                                                    Point2D{0.0, 0.0}, 1.0, PI / 2.0, 0.0,
                                                    i1, i2, count);
        print_hits("ila_dmax_span", ok, i1, i2, count);
    }
    {
        Point2D i1{7.0, 7.0};
        Point2D i2{8.0, 8.0};
        int count = 9;
        const bool ok = Geometry::intersect_line_arc(Point2D{-2.0, -0.5}, Point2D{2.0, -0.5},
                                                    Point2D{0.0, 0.0}, 1e300, PI / 2.0, 0.0,
                                                    i1, i2, count);
        print_hits("ila_1e300_radius", ok, i1, i2, count);
    }
    {
        Point2D i1{7.0, 7.0};
        Point2D i2{8.0, 8.0};
        int count = 9;
        const bool ok = Geometry::intersect_line_arc(Point2D{-2.0, -0.5}, Point2D{2.0, -0.5},
                                                    Point2D{0.0, 0.0}, 1.0, PI / 2.0, 0.0,
                                                    i1, i2, count);
        print_hits("ila_unit", ok, i1, i2, count);
    }
    {
        Point2D i1{7.0, 7.0};
        Point2D i2{8.0, 8.0};
        int count = 9;
        const bool ok = Geometry::intersect_line_arc(Point2D{-2.0, 1.0e8 - 0.5}, Point2D{2.0, 1.0e8 - 0.5},
                                                    Point2D{0.0, 1.0e8}, 1.0, PI / 2.0, 0.0,
                                                    i1, i2, count);
        print_hits("ila_env", ok, i1, i2, count);
    }

    return 0;
}
