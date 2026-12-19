// Independent verifier probe 11: segments_overlap class-2 and class-5 inputs on the audit base
// pair (0,0)-(4,0) with (2,0)-(3,0), the opposite DBL_MAX pair, and zero-length segments
// lying on another segment in intersect_segments.
#include "nscad/geometry.hpp"
#include <cstdio>
#include <limits>

using nscad::kernel::Geometry;
using nscad::kernel::Point2D;

namespace {
void flag(const char* tag, bool b) { std::printf("%s flag=%d\n", tag, b ? 1 : 0); }
void seg(const char* tag, bool ok, const Point2D& p) {
    std::printf("%s ok=%d out=(%.17g,%.17g)\n", tag, ok ? 1 : 0, p.x, p.y);
}
} // namespace

int main() {
    const double inf_v = std::numeric_limits<double>::infinity();
    const double ninf_v = -inf_v;
    const double dmax = std::numeric_limits<double>::max();
    const double dmin = std::numeric_limits<double>::min();
    const double denorm = std::numeric_limits<double>::denorm_min();
    const double maxc = 1.0e8;
    const Point2D o{0.0, 0.0};
    const Point2D a4{4.0, 0.0};
    const Point2D b2{2.0, 0.0};
    const Point2D b3{3.0, 0.0};

    // p1 class 2
    flag("V p1_pinf_x", Geometry::segments_overlap(Point2D{inf_v, 0.0}, a4, b2, b3));
    flag("V p1_ninf_x", Geometry::segments_overlap(Point2D{ninf_v, 0.0}, a4, b2, b3));
    flag("V p1_pinf_y", Geometry::segments_overlap(Point2D{0.0, inf_v}, a4, b2, b3));
    flag("V p1_ninf_y", Geometry::segments_overlap(Point2D{0.0, ninf_v}, a4, b2, b3));
    // p2 class 2
    flag("V p2_pinf_x", Geometry::segments_overlap(o, Point2D{inf_v, 0.0}, b2, b3));
    flag("V p2_ninf_x", Geometry::segments_overlap(o, Point2D{ninf_v, 0.0}, b2, b3));
    flag("V p2_pinf_y", Geometry::segments_overlap(o, Point2D{4.0, inf_v}, b2, b3));
    flag("V p2_ninf_y", Geometry::segments_overlap(o, Point2D{4.0, ninf_v}, b2, b3));
    // p3 class 2
    flag("V p3_pinf_x", Geometry::segments_overlap(o, a4, Point2D{inf_v, 0.0}, b3));
    flag("V p3_ninf_x", Geometry::segments_overlap(o, a4, Point2D{ninf_v, 0.0}, b3));
    flag("V p3_pinf_y", Geometry::segments_overlap(o, a4, Point2D{2.0, inf_v}, b3));
    flag("V p3_ninf_y", Geometry::segments_overlap(o, a4, Point2D{2.0, ninf_v}, b3));

    // p1 class 5
    flag("V p1_maxc", Geometry::segments_overlap(Point2D{-maxc, 0.0}, Point2D{maxc, 0.0}, Point2D{-1.0, 0.0}, Point2D{1.0, 0.0}));
    flag("V p1_unit", Geometry::segments_overlap(Point2D{-1.0, 0.0}, Point2D{1.0, 0.0}, Point2D{0.0, 0.0}, Point2D{0.5, 0.0}));
    flag("V p1_dmax_var", Geometry::segments_overlap(Point2D{dmax, 0.0}, Point2D{dmax, 1.0}, Point2D{dmax, 0.25}, Point2D{dmax, 0.75}));
    flag("V p1_dmin", Geometry::segments_overlap(Point2D{dmin, 0.0}, Point2D{1.0, 0.0}, Point2D{0.25, 0.0}, Point2D{0.75, 0.0}));
    flag("V p1_denorm", Geometry::segments_overlap(Point2D{denorm, 0.0}, Point2D{1.0, 0.0}, Point2D{0.25, 0.0}, Point2D{0.75, 0.0}));
    // p2 class 5
    flag("V p2_maxc", Geometry::segments_overlap(Point2D{-maxc, 0.0}, Point2D{maxc, 0.0}, Point2D{-1.0, 0.0}, Point2D{1.0, 0.0}));
    flag("V p2_dmax_var", Geometry::segments_overlap(Point2D{-1.0, 0.0}, Point2D{dmax, 0.0}, Point2D{0.0, 0.0}, Point2D{0.5, 0.0}));
    flag("V p2_dmin", Geometry::segments_overlap(o, Point2D{dmin, 0.0}, Point2D{0.0, 0.0}, Point2D{1.0, 0.0}));
    flag("V p2_denorm", Geometry::segments_overlap(o, Point2D{denorm, 0.0}, Point2D{0.0, 0.0}, Point2D{1.0, 0.0}));
    // p3 class 5
    flag("V p3_maxc", Geometry::segments_overlap(Point2D{-maxc, 0.0}, Point2D{maxc, 0.0}, Point2D{-1.0, 0.0}, Point2D{1.0, 0.0}));
    flag("V p3_dmax_var", Geometry::segments_overlap(Point2D{-1.0, 0.0}, Point2D{1.0, 0.0}, Point2D{dmax, 0.0}, Point2D{0.5, 0.0}));
    flag("V p3_dmin", Geometry::segments_overlap(o, Point2D{1.0, 0.0}, Point2D{dmin, 0.0}, Point2D{0.75, 0.0}));
    flag("V p3_denorm", Geometry::segments_overlap(o, Point2D{1.0, 0.0}, Point2D{denorm, 0.0}, Point2D{0.75, 0.0}));

    // opposite DBL_MAX pair
    flag("V opp_dmax", Geometry::segments_overlap(Point2D{dmax, 0.0}, Point2D{-dmax, 0.0}, Point2D{0.0, dmax}, Point2D{0.0, -dmax}));

    // zero-length segments lying on another segment
    {
        Point2D o1{7.0, 7.0};
        const bool k1 = Geometry::intersect_segments(Point2D{0.0, 0.0}, Point2D{4.0, 0.0}, Point2D{2.0, 0.0}, Point2D{2.0, 0.0}, o1);
        seg("V zero_on_seg_second", k1, o1);
        Point2D o2{7.0, 7.0};
        const bool k2 = Geometry::intersect_segments(Point2D{2.0, 0.0}, Point2D{2.0, 0.0}, Point2D{0.0, 0.0}, Point2D{4.0, 0.0}, o2);
        seg("V zero_on_seg_first", k2, o2);
        Point2D o3{7.0, 7.0};
        const bool k3 = Geometry::intersect_segments(Point2D{0.0, 0.0}, Point2D{4.0, 0.0}, Point2D{4.0, 0.0}, Point2D{4.0, 0.0}, o3);
        seg("V zero_at_end", k3, o3);
        Point2D o4{7.0, 7.0};
        const bool k4 = Geometry::intersect_segments(Point2D{0.0, 0.0}, Point2D{4.0, 0.0}, Point2D{2.0, -1.0}, Point2D{2.0, 0.0}, o4);
        seg("V t_junction", k4, o4);
    }
    return 0;
}
