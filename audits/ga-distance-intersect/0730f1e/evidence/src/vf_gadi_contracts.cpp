// Independent verifier probe 1: finite-input contracts of the ga-distance-intersect unit.
// Written by the verifier; not derived from any internal auditor driver.
#include "nscad/geometry.hpp"
#include <cstdio>
#include <limits>

using nscad::kernel::Geometry;
using nscad::kernel::Point2D;

namespace {
void line(const char* tag, bool ok, const Point2D& p) {
    std::printf("%s ok=%d out=(%.17g,%.17g)\n", tag, ok ? 1 : 0, p.x, p.y);
}
void val(const char* tag, double v) { std::printf("%s val=%.17g\n", tag, v); }
void pt(const char* tag, const Point2D& p) { std::printf("%s pt=(%.17g,%.17g)\n", tag, p.x, p.y); }
void flag(const char* tag, bool b) { std::printf("%s flag=%d\n", tag, b ? 1 : 0); }
} // namespace

int main() {
    const double nan_v = std::numeric_limits<double>::quiet_NaN();
    const double inf_v = std::numeric_limits<double>::infinity();

    // F01 finite_pt observed through intersect_lines
    {
        Point2D o1{9.0, 8.0};
        const bool k1 = Geometry::intersect_lines(Point2D{nan_v, 0.0}, Point2D{2.0, 2.0}, Point2D{0.0, 2.0}, Point2D{2.0, 0.0}, o1);
        line("F01 nan_p1", k1, o1);
        Point2D o2{9.0, 8.0};
        const bool k2 = Geometry::intersect_lines(Point2D{0.0, 0.0}, Point2D{2.0, 2.0}, Point2D{inf_v, 2.0}, Point2D{2.0, 0.0}, o2);
        line("F01 inf_p3", k2, o2);
        Point2D o3{9.0, 8.0};
        const bool k3 = Geometry::intersect_lines(Point2D{0.0, 0.0}, Point2D{2.0, 2.0}, Point2D{0.0, 2.0}, Point2D{2.0, 0.0}, o3);
        line("F01 finite", k3, o3);
    }

    // F02 distance
    val("F02 d34", Geometry::distance(Point2D{0.0, 0.0}, Point2D{3.0, 4.0}));
    val("F02 dshift", Geometry::distance(Point2D{1.5, -2.5}, Point2D{4.5, 1.5}));
    val("F02 dbig", Geometry::distance(Point2D{0.0, 0.0}, Point2D{1.0e8, 0.0}));
    val("F02 dswap", Geometry::distance(Point2D{3.0, 4.0}, Point2D{0.0, 0.0}));
    val("F02 dnan", Geometry::distance(Point2D{nan_v, 0.0}, Point2D{0.0, 0.0}));
    val("F02 dinf", Geometry::distance(Point2D{inf_v, 0.0}, Point2D{0.0, 0.0}));

    // F03 closest_point_on_segment
    pt("F03 mid", Geometry::closest_point_on_segment(Point2D{2.0, 3.0}, Point2D{0.0, 0.0}, Point2D{4.0, 0.0}));
    pt("F03 before", Geometry::closest_point_on_segment(Point2D{-1.0, 5.0}, Point2D{0.0, 0.0}, Point2D{4.0, 0.0}));
    pt("F03 after", Geometry::closest_point_on_segment(Point2D{5.0, 1.0}, Point2D{0.0, 0.0}, Point2D{4.0, 0.0}));
    pt("F03 degenerate", Geometry::closest_point_on_segment(Point2D{9.0, 9.0}, Point2D{0.0, 0.0}, Point2D{0.0, 0.0}));

    // F04 distance_to_segment
    val("F04 mid", Geometry::distance_to_segment(Point2D{2.0, 3.0}, Point2D{0.0, 0.0}, Point2D{4.0, 0.0}));
    val("F04 before", Geometry::distance_to_segment(Point2D{-3.0, 4.0}, Point2D{0.0, 0.0}, Point2D{4.0, 0.0}));
    val("F04 degenerate", Geometry::distance_to_segment(Point2D{3.0, 4.0}, Point2D{0.0, 0.0}, Point2D{0.0, 0.0}));

    // F05 intersect_lines
    {
        Point2D o{7.0, 6.0};
        const bool k = Geometry::intersect_lines(Point2D{0.0, 0.0}, Point2D{2.0, 2.0}, Point2D{0.0, 2.0}, Point2D{2.0, 0.0}, o);
        line("F05 diag", k, o);
        Point2D o2{7.0, 6.0};
        const bool k2 = Geometry::intersect_lines(Point2D{0.0, 0.0}, Point2D{1.0, 0.0}, Point2D{2.0, -1.0}, Point2D{2.0, 1.0}, o2);
        line("F05 extension", k2, o2);
        Point2D o3{7.0, 6.0};
        const bool k3 = Geometry::intersect_lines(Point2D{0.0, 0.0}, Point2D{1.0, 0.0}, Point2D{0.0, 1.0}, Point2D{1.0, 1.0}, o3);
        line("F05 parallel", k3, o3);
    }

    // F06 intersect_segments
    {
        Point2D o{7.0, 6.0};
        const bool k = Geometry::intersect_segments(Point2D{0.0, 0.0}, Point2D{2.0, 2.0}, Point2D{0.0, 2.0}, Point2D{2.0, 0.0}, o);
        line("F06 diag", k, o);
        Point2D o2{7.0, 6.0};
        const bool k2 = Geometry::intersect_segments(Point2D{0.0, 0.0}, Point2D{1.0, 0.0}, Point2D{2.0, -1.0}, Point2D{2.0, 1.0}, o2);
        line("F06 outside", k2, o2);
        Point2D o3{7.0, 6.0};
        const bool k3 = Geometry::intersect_segments(Point2D{0.0, 0.0}, Point2D{1.0, 0.0}, Point2D{2.0, 0.0}, Point2D{3.0, 0.0}, o3);
        line("F06 collinear_disjoint", k3, o3);
    }

    // F07 segments_overlap
    flag("F07 overlap", Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{4.0, 0.0}, Point2D{2.0, 0.0}, Point2D{6.0, 0.0}));
    flag("F07 disjoint", Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{1.0, 0.0}, Point2D{2.0, 0.0}, Point2D{3.0, 0.0}));
    flag("F07 touch", Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{4.0, 0.0}, Point2D{4.0, 0.0}, Point2D{6.0, 0.0}));
    return 0;
}
