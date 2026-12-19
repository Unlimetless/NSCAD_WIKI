// Independent verifier probe 4: non-finite arguments, output preservation on failure,
// and argument-order symmetry of the unit functions.
#include "nscad/geometry.hpp"
#include <cstdio>
#include <limits>

using nscad::kernel::Geometry;
using nscad::kernel::Point2D;

namespace {
void flag(const char* tag, bool b) { std::printf("%s flag=%d\n", tag, b ? 1 : 0); }
void line(const char* tag, bool ok, const Point2D& p) {
    std::printf("%s ok=%d out=(%.17g,%.17g)\n", tag, ok ? 1 : 0, p.x, p.y);
}
} // namespace

int main() {
    const double nan_v = std::numeric_limits<double>::quiet_NaN();
    const double inf_v = std::numeric_limits<double>::infinity();
    const double ninf_v = -inf_v;

    // segments_overlap, overlapping pair {0,0}-{4,0} with {2,0}-p4
    flag("N ov_p4_nan_x", Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{4.0, 0.0}, Point2D{2.0, 0.0}, Point2D{nan_v, 0.0}));
    flag("N ov_p4_nan_y", Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{4.0, 0.0}, Point2D{2.0, 0.0}, Point2D{0.0, nan_v}));
    flag("N ov_p4_inf_x", Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{4.0, 0.0}, Point2D{2.0, 0.0}, Point2D{inf_v, 0.0}));
    flag("N ov_p4_ninf_x", Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{4.0, 0.0}, Point2D{2.0, 0.0}, Point2D{ninf_v, 0.0}));
    flag("N ov_p4_inf_y0", Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{4.0, 0.0}, Point2D{2.0, 0.0}, Point2D{0.0, inf_v}));
    flag("N ov_p4_ninf_y0", Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{4.0, 0.0}, Point2D{2.0, 0.0}, Point2D{0.0, ninf_v}));
    flag("N ov_p4_inf_y3", Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{4.0, 0.0}, Point2D{2.0, 0.0}, Point2D{3.0, inf_v}));
    flag("N ov_p4_ninf_y3", Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{4.0, 0.0}, Point2D{2.0, 0.0}, Point2D{3.0, ninf_v}));
    // disjoint pair {0,0}-{1,0} with {3,0}-p4
    flag("N dis_p4_nan_x", Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{1.0, 0.0}, Point2D{3.0, 0.0}, Point2D{nan_v, 0.0}));
    flag("N dis_p4_inf_x", Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{1.0, 0.0}, Point2D{3.0, 0.0}, Point2D{inf_v, 0.0}));
    // non-finite on p1, p2, p3 of the overlapping pair
    flag("N ov_p1_nan_x", Geometry::segments_overlap(Point2D{nan_v, 0.0}, Point2D{4.0, 0.0}, Point2D{2.0, 0.0}, Point2D{6.0, 0.0}));
    flag("N ov_p1_inf_x", Geometry::segments_overlap(Point2D{inf_v, 0.0}, Point2D{4.0, 0.0}, Point2D{2.0, 0.0}, Point2D{6.0, 0.0}));
    flag("N ov_p2_nan_x", Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{nan_v, 0.0}, Point2D{2.0, 0.0}, Point2D{6.0, 0.0}));
    flag("N ov_p2_inf_x", Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{inf_v, 0.0}, Point2D{2.0, 0.0}, Point2D{6.0, 0.0}));
    flag("N ov_p3_nan_x", Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{4.0, 0.0}, Point2D{nan_v, 0.0}, Point2D{6.0, 0.0}));
    flag("N ov_p3_inf_x", Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{4.0, 0.0}, Point2D{inf_v, 0.0}, Point2D{6.0, 0.0}));
    flag("N ov_p3_inf_y", Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{4.0, 0.0}, Point2D{2.0, inf_v}, Point2D{6.0, 0.0}));

    // intersect_lines and intersect_segments reject a non-finite p4 and keep the output
    {
        Point2D o1{7.0, 7.0};
        const bool k1 = Geometry::intersect_lines(Point2D{0.0, 0.0}, Point2D{2.0, 2.0}, Point2D{0.0, 2.0}, Point2D{nan_v, 0.0}, o1);
        line("N lines_p4_nan", k1, o1);
        Point2D o2{7.0, 7.0};
        const bool k2 = Geometry::intersect_segments(Point2D{0.0, 0.0}, Point2D{2.0, 2.0}, Point2D{0.0, 2.0}, Point2D{nan_v, 0.0}, o2);
        line("N segs_p4_nan", k2, o2);
        Point2D o3{7.0, 7.0};
        const bool k3 = Geometry::intersect_lines(Point2D{0.0, 0.0}, Point2D{2.0, 2.0}, Point2D{0.0, 2.0}, Point2D{inf_v, 0.0}, o3);
        line("N lines_p4_inf", k3, o3);
        Point2D o4{7.0, 7.0};
        const bool k4 = Geometry::intersect_segments(Point2D{0.0, 0.0}, Point2D{2.0, 2.0}, Point2D{0.0, 2.0}, Point2D{inf_v, 0.0}, o4);
        line("N segs_p4_inf", k4, o4);
    }

    // output preservation on the overflow path: a zero-length second line and an
    // overflowing first line give a NaN parameter
    {
        Point2D o1{7.0, 7.0};
        const bool k1 = Geometry::intersect_lines(Point2D{1.0e308, 0.0}, Point2D{1.7e308, 1.0e308},
                                                 Point2D{0.0, 0.0}, Point2D{0.0, 0.0}, o1);
        line("N lines_overflow_out", k1, o1);
        Point2D o2{7.0, 7.0};
        const bool k2 = Geometry::intersect_segments(Point2D{1.0e308, 0.0}, Point2D{1.7e308, 1.0e308},
                                                    Point2D{0.0, 0.0}, Point2D{0.0, 0.0}, o2);
        line("N segs_overflow_out", k2, o2);
        Point2D o3{7.0, 7.0};
        const bool k3 = Geometry::intersect_lines(Point2D{0.0, 0.0}, Point2D{1.0, 0.0},
                                                 Point2D{0.0, 0.0}, Point2D{0.0, 0.0}, o3);
        line("N lines_zero_second", k3, o3);
        Point2D o4{7.0, 7.0};
        const bool k4 = Geometry::intersect_segments(Point2D{0.0, 0.0}, Point2D{1.0, 0.0},
                                                    Point2D{0.0, 0.0}, Point2D{0.0, 0.0}, o4);
        line("N segs_zero_second", k4, o4);
    }

    // degenerate and endpoint cases of intersect_segments
    {
        Point2D o1{7.0, 7.0};
        const bool k1 = Geometry::intersect_segments(Point2D{0.0, 0.0}, Point2D{4.0, 0.0},
                                                    Point2D{4.0, 0.0}, Point2D{4.0, 1.0}, o1);
        line("N segs_endpoint_touch", k1, o1);
        Point2D o2{7.0, 7.0};
        const bool k2 = Geometry::intersect_segments(Point2D{0.0, 0.0}, Point2D{4.0, 0.0},
                                                    Point2D{2.0, 2.0}, Point2D{2.0, 2.0}, o2);
        line("N segs_zero_second_seg", k2, o2);
        Point2D o3{7.0, 7.0};
        const bool k3 = Geometry::intersect_segments(Point2D{0.0, 0.0}, Point2D{0.0, 0.0},
                                                    Point2D{2.0, -1.0}, Point2D{2.0, 1.0}, o3);
        line("N segs_zero_first_seg", k3, o3);
    }

    // argument-order symmetry of segments_overlap on a near-collinear pair
    flag("N sym_forward", Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{1.0e6, 0.0},
                                                    Point2D{500000.0, 1.0e-7}, Point2D{500001.0, 1.0e-7}));
    flag("N sym_swapped", Geometry::segments_overlap(Point2D{500000.0, 1.0e-7}, Point2D{500001.0, 1.0e-7},
                                                    Point2D{0.0, 0.0}, Point2D{1.0e6, 0.0}));
    flag("N sym_forward_rev", Geometry::segments_overlap(Point2D{1.0e6, 0.0}, Point2D{0.0, 0.0},
                                                       Point2D{500001.0, 1.0e-7}, Point2D{500000.0, 1.0e-7}));
    flag("N sym_swapped_rev", Geometry::segments_overlap(Point2D{500001.0, 1.0e-7}, Point2D{500000.0, 1.0e-7},
                                                       Point2D{1.0e6, 0.0}, Point2D{0.0, 0.0}));
    flag("N sym_finite_forward", Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{4.0, 0.0},
                                                           Point2D{2.0, 0.0}, Point2D{6.0, 0.0}));
    flag("N sym_finite_swapped", Geometry::segments_overlap(Point2D{2.0, 0.0}, Point2D{6.0, 0.0},
                                                           Point2D{0.0, 0.0}, Point2D{4.0, 0.0}));
    return 0;
}
