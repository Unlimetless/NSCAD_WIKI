// Independent verifier probe 2: scale ends and non-finite arguments of the unit functions.
#include "nscad/geometry.hpp"
#include <cstdio>
#include <limits>

using nscad::kernel::Geometry;
using nscad::kernel::Point2D;

namespace {
void val(const char* tag, double v) { std::printf("%s val=%.17g\n", tag, v); }
void pt(const char* tag, const Point2D& p) { std::printf("%s pt=(%.17g,%.17g)\n", tag, p.x, p.y); }
void line(const char* tag, bool ok, const Point2D& p) {
    std::printf("%s ok=%d out=(%.17g,%.17g)\n", tag, ok ? 1 : 0, p.x, p.y);
}
} // namespace

int main() {
    const double nan_v = std::numeric_limits<double>::quiet_NaN();
    const double inf_v = std::numeric_limits<double>::infinity();
    const double ninf_v = -inf_v;
    const double dmax = std::numeric_limits<double>::max();
    const double dmin = std::numeric_limits<double>::min();
    const double denorm = std::numeric_limits<double>::denorm_min();

    // F02 distance at the scale ends
    val("F02 dmax_origin", Geometry::distance(Point2D{dmax, 0.0}, Point2D{0.0, 0.0}));
    val("F02 origin_dmax", Geometry::distance(Point2D{0.0, 0.0}, Point2D{dmax, 0.0}));
    val("F02 dmin_origin", Geometry::distance(Point2D{dmin, 0.0}, Point2D{0.0, 0.0}));
    val("F02 denorm_origin", Geometry::distance(Point2D{denorm, 0.0}, Point2D{0.0, 0.0}));
    val("F02 maxc_origin", Geometry::distance(Point2D{1.0e8, 0.0}, Point2D{0.0, 0.0}));

    // F03 closest_point_on_segment at the scale ends and with non-finite input
    pt("F03 maxc_pt", Geometry::closest_point_on_segment(Point2D{1.0e8, 3.0}, Point2D{0.0, 0.0}, Point2D{4.0, 0.0}));
    pt("F03 tiny_seg", Geometry::closest_point_on_segment(Point2D{dmin, 1.0}, Point2D{0.0, 0.0}, Point2D{2.0 * dmin, 0.0}));
    pt("F03 denorm_seg", Geometry::closest_point_on_segment(Point2D{denorm, 1.0}, Point2D{0.0, 0.0}, Point2D{2.0 * denorm, 0.0}));
    pt("F03 inf_pt_x", Geometry::closest_point_on_segment(Point2D{inf_v, 0.0}, Point2D{0.0, 0.0}, Point2D{10.0, 0.0}));
    pt("F03 ninf_pt_x", Geometry::closest_point_on_segment(Point2D{ninf_v, 0.0}, Point2D{0.0, 0.0}, Point2D{10.0, 0.0}));
    pt("F03 inf_pt_y", Geometry::closest_point_on_segment(Point2D{0.0, inf_v}, Point2D{0.0, 0.0}, Point2D{10.0, 0.0}));
    pt("F03 nan_pt_x", Geometry::closest_point_on_segment(Point2D{nan_v, 0.0}, Point2D{0.0, 0.0}, Point2D{10.0, 0.0}));
    pt("F03 inf_seg_a", Geometry::closest_point_on_segment(Point2D{0.0, 0.0}, Point2D{inf_v, 0.0}, Point2D{10.0, 0.0}));
    pt("F03 inf_seg_b", Geometry::closest_point_on_segment(Point2D{0.0, 0.0}, Point2D{0.0, 0.0}, Point2D{inf_v, 0.0}));

    // F04 distance_to_segment at the scale ends and with non-finite input
    val("F04 dmax_pt", Geometry::distance_to_segment(Point2D{dmax, 0.0}, Point2D{0.0, 0.0}, Point2D{1.0, 0.0}));
    val("F04 dmin_pt", Geometry::distance_to_segment(Point2D{dmin, 0.0}, Point2D{0.0, 0.0}, Point2D{1.0, 0.0}));
    val("F04 inf_pt", Geometry::distance_to_segment(Point2D{inf_v, 0.0}, Point2D{0.0, 0.0}, Point2D{10.0, 0.0}));
    val("F04 inf_seg_a", Geometry::distance_to_segment(Point2D{0.0, 0.0}, Point2D{inf_v, 0.0}, Point2D{10.0, 0.0}));
    val("F04 tiny_seg", Geometry::distance_to_segment(Point2D{dmin, 1.0}, Point2D{0.0, 0.0}, Point2D{2.0 * dmin, 0.0}));

    // F05/F06 at the scale ends
    {
        Point2D o{7.0, 6.0};
        const bool k = Geometry::intersect_lines(Point2D{dmax, 0.0}, Point2D{-dmax, 0.0}, Point2D{0.0, dmax}, Point2D{0.0, -dmax}, o);
        line("F05 opp_dmax", k, o);
        Point2D o2{7.0, 6.0};
        const bool k2 = Geometry::intersect_segments(Point2D{dmax, 0.0}, Point2D{-dmax, 0.0}, Point2D{0.0, dmax}, Point2D{0.0, -dmax}, o2);
        line("F06 opp_dmax", k2, o2);
        Point2D o3{7.0, 6.0};
        const bool k3 = Geometry::intersect_lines(Point2D{-1.0e8, -1.0e8}, Point2D{1.0e8, 1.0e8}, Point2D{-1.0e8, 1.0e8}, Point2D{1.0e8, -1.0e8}, o3);
        line("F05 envelope", k3, o3);
        Point2D o4{7.0, 6.0};
        const bool k4 = Geometry::intersect_segments(Point2D{-1.0e8, -1.0e8}, Point2D{1.0e8, 1.0e8}, Point2D{-1.0e8, 1.0e8}, Point2D{1.0e8, -1.0e8}, o4);
        line("F06 envelope", k4, o4);
        Point2D o5{7.0, 6.0};
        const bool k5 = Geometry::intersect_lines(Point2D{0.0, 0.0}, Point2D{1.0, 0.0}, Point2D{2.0, 0.0}, Point2D{2.0, dmax}, o5);
        line("F05 dmax_p4", k5, o5);
    }
    return 0;
}
