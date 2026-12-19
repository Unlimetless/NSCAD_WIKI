// Independent verifier probe 12: sibling-pass sub-claims of the unit functions.
#include "nscad/geometry.hpp"
#include <cstdio>
#include <limits>

using nscad::kernel::Geometry;
using nscad::kernel::Point2D;

namespace {
void flag(const char* tag, bool b) { std::printf("%s flag=%d\n", tag, b ? 1 : 0); }
void val(const char* tag, double v) { std::printf("%s val=%.17g\n", tag, v); }
void pt(const char* tag, const Point2D& p) { std::printf("%s pt=(%.17g,%.17g)\n", tag, p.x, p.y); }
void both(const char* tag, bool l, const Point2D& lo, bool s, const Point2D& so) {
    std::printf("%s lines_ok=%d lines_out=(%.17g,%.17g) segs_ok=%d segs_out=(%.17g,%.17g)\n",
                tag, l ? 1 : 0, lo.x, lo.y, s ? 1 : 0, so.x, so.y);
}
} // namespace

int main() {
    const double nan_v = std::numeric_limits<double>::quiet_NaN();
    const double inf_v = std::numeric_limits<double>::infinity();
    const Point2D a1{0.0, 0.0};
    const Point2D a2{2.0, 2.0};
    const Point2D b1{0.0, 2.0};
    const Point2D b2{2.0, 0.0};

    // F01/F05/F06: non-finite p1 on both siblings, finite crossing
    {
        Point2D o1{9.0, 8.0};
        Point2D o2{9.0, 8.0};
        const bool l = Geometry::intersect_lines(Point2D{nan_v, 0.0}, a2, b1, b2, o1);
        const bool s = Geometry::intersect_segments(Point2D{nan_v, 0.0}, a2, b1, b2, o2);
        both("B nan_p1", l, o1, s, o2);
        Point2D o3{9.0, 8.0};
        Point2D o4{9.0, 8.0};
        const bool l2 = Geometry::intersect_lines(Point2D{inf_v, 0.0}, a2, b1, b2, o3);
        const bool s2 = Geometry::intersect_segments(Point2D{inf_v, 0.0}, a2, b1, b2, o4);
        both("B inf_p1", l2, o3, s2, o4);
        Point2D o5{9.0, 8.0};
        Point2D o6{9.0, 8.0};
        const bool l3 = Geometry::intersect_lines(a1, a2, b1, b2, o5);
        const bool s3 = Geometry::intersect_segments(a1, a2, b1, b2, o6);
        both("B finite", l3, o5, s3, o6);
        Point2D o7{9.0, 8.0};
        Point2D o8{9.0, 8.0};
        const bool l4 = Geometry::intersect_lines(b1, b2, a1, a2, o7);
        const bool s4 = Geometry::intersect_segments(b1, b2, a1, a2, o8);
        both("B swapped", l4, o7, s4, o8);
        Point2D o9{9.0, 8.0};
        Point2D o10{9.0, 8.0};
        const bool l5 = Geometry::intersect_lines(a2, a1, b2, b1, o9);
        const bool s5 = Geometry::intersect_segments(a2, a1, b2, b1, o10);
        both("B reversed", l5, o9, s5, o10);
    }

    // F02 siblings
    val("B dist_34", Geometry::distance(Point2D{0.0, 0.0}, Point2D{3.0, 4.0}));
    val("B dist_to_34", Point2D{0.0, 0.0}.distance_to(Point2D{3.0, 4.0}));
    val("B dist_swap", Geometry::distance(Point2D{3.0, 4.0}, Point2D{0.0, 0.0}));
    val("B dist_span", Geometry::distance(Point2D{1.0e8, 0.0}, Point2D{-1.0e8, 0.0}));

    // F03 siblings
    pt("B zero_len", Geometry::closest_point_on_segment(Point2D{5.0, 5.0}, Point2D{1.0, 1.0}, Point2D{1.0, 1.0}));
    pt("B vertical", Geometry::closest_point_on_segment(Point2D{3.0, 4.0}, Point2D{0.0, 0.0}, Point2D{0.0, 10.0}));
    pt("B swapped_ends", Geometry::closest_point_on_segment(Point2D{4.0, 5.0}, Point2D{10.0, 0.0}, Point2D{0.0, 0.0}));

    // F04 siblings
    val("B dts_mid", Geometry::distance_to_segment(Point2D{2.0, 3.0}, Point2D{0.0, 0.0}, Point2D{4.0, 0.0}));
    val("B dts_closest", Geometry::distance(Point2D{2.0, 3.0},
                                         Geometry::closest_point_on_segment(Point2D{2.0, 3.0}, Point2D{0.0, 0.0}, Point2D{4.0, 0.0})));
    val("B dts_on_seg", Geometry::distance_to_segment(Point2D{2.0, 0.0}, Point2D{0.0, 0.0}, Point2D{4.0, 0.0}));
    val("B dts_zero_len", Geometry::distance_to_segment(Point2D{3.0, 4.0}, Point2D{0.0, 0.0}, Point2D{0.0, 0.0}));

    // F05/F06 near-parallel pair at the relative tolerance
    {
        Point2D o1{7.0, 6.0};
        Point2D o2{7.0, 6.0};
        const bool l = Geometry::intersect_lines(Point2D{0.0, 0.0}, Point2D{1.0, 0.0},
                                                Point2D{0.0, 1.0}, Point2D{1.0, 1.0 + 1.0e-7}, o1);
        const bool s = Geometry::intersect_segments(Point2D{0.0, 0.0}, Point2D{1.0, 0.0},
                                                   Point2D{0.0, 1.0}, Point2D{1.0, 1.0 + 1.0e-7}, o2);
        both("B near_parallel", l, o1, s, o2);
    }

    // F07 siblings on a 10 m pair
    flag("B ov_gap_1m", Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{10.0, 0.0}, Point2D{11.0, 0.0}, Point2D{20.0, 0.0}));
    flag("B ov_offset_1m", Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{10.0, 0.0}, Point2D{2.0, 1.0}, Point2D{6.0, 1.0}));
    flag("B ov_crossing", Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{10.0, 0.0}, Point2D{5.0, -1.0}, Point2D{5.0, 1.0}));
    flag("B ov_overlap", Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{10.0, 0.0}, Point2D{5.0, 0.0}, Point2D{15.0, 0.0}));
    flag("B ov_overlap_swapped", Geometry::segments_overlap(Point2D{5.0, 0.0}, Point2D{15.0, 0.0}, Point2D{0.0, 0.0}, Point2D{10.0, 0.0}));
    flag("B ov_overlap_reversed", Geometry::segments_overlap(Point2D{10.0, 0.0}, Point2D{0.0, 0.0}, Point2D{15.0, 0.0}, Point2D{5.0, 0.0}));
    flag("B ov_offset_2um", Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{10.0, 0.0}, Point2D{2.0, 2.0e-6}, Point2D{6.0, 2.0e-6}));
    flag("B ov_offset_0p5um", Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{10.0, 0.0}, Point2D{2.0, 5.0e-7}, Point2D{6.0, 5.0e-7}));
    return 0;
}
