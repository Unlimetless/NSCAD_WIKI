#include "nscad/geometry.hpp"

#include <cstdio>
#include <limits>

using nscad::kernel::Bounds2D;
using nscad::kernel::Geometry;
using nscad::kernel::Point2D;

namespace {
void print_box(const char* label, const Bounds2D& b) {
    std::printf("%s empty=%d minx=%.17g miny=%.17g maxx=%.17g maxy=%.17g\n",
                label, b.is_empty() ? 1 : 0, b.min_pt.x, b.min_pt.y, b.max_pt.x, b.max_pt.y);
}
} // namespace

int main() {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double inf = std::numeric_limits<double>::infinity();
    const double ninf = -inf;
    const double dmax = std::numeric_limits<double>::max();
    const Point2D p1{0.0, 0.0};
    const Point2D p2{2.0, 0.0};

    // Q4 pin: ArcSegmentBounds_InvalidAndOverflowReturnEmpty (post-fix tree).
    print_box("box_nan_bulge", Geometry::arc_segment_bounds(p1, p2, nan));
    print_box("box_pinf_bulge", Geometry::arc_segment_bounds(p1, p2, inf));
    print_box("box_ninf_bulge", Geometry::arc_segment_bounds(p1, p2, ninf));
    print_box("box_inf_p1", Geometry::arc_segment_bounds(Point2D{inf, 0.0}, p2, 1.0));
    print_box("box_ninf_p2", Geometry::arc_segment_bounds(p1, Point2D{ninf, 0.0}, 1.0));
    print_box("box_dbl_max_p2", Geometry::arc_segment_bounds(p1, Point2D{dmax, 0.0}, 1.0));
    print_box("box_huge_bulge_1e300", Geometry::arc_segment_bounds(p1, p2, 1.0e300));
    print_box("box_overflow_chord", Geometry::arc_segment_bounds(Point2D{1.0e308, 0.0}, Point2D{-1.0e308, 0.0}, 1.0));
    print_box("box_straight", Geometry::arc_segment_bounds(p1, p2, 0.0));
    print_box("box_short_deg_len", Geometry::arc_segment_bounds(Point2D{0.0, 0.0}, Point2D{1.0e-6, 0.0}, 3.0));
    print_box("box_semicircle", Geometry::arc_segment_bounds(p1, p2, 1.0));

    // Threshold context around the 1e-6 sagitta / chord boundary.
    print_box("box_sagitta_eps", Geometry::arc_segment_bounds(p1, p2, 1.0e-6));
    print_box("box_sagitta_above_eps", Geometry::arc_segment_bounds(p1, p2, 2.0e-6));
    print_box("box_deg_len_ext", Geometry::arc_segment_bounds(Point2D{0.0, 0.0}, Point2D{1.0e-4, 0.0}, 3.0));

    // CAD envelope +-1e8 as printed numeric values.
    print_box("box_env_pos", Geometry::arc_segment_bounds(Point2D{1.0e8, 0.0}, Point2D{1.0e8 + 2.0, 0.0}, 1.0));
    print_box("box_env_neg", Geometry::arc_segment_bounds(Point2D{-1.0e8, 0.0}, Point2D{-1.0e8 + 2.0, 0.0}, 1.0));
    return 0;
}
