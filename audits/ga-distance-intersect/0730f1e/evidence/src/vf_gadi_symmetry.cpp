// Independent verifier probe 5: argument-order symmetry, handedness and aliasing.
#include "nscad/geometry.hpp"
#include <cstdio>

using nscad::kernel::Geometry;
using nscad::kernel::Point2D;

namespace {
void flag(const char* tag, bool b) { std::printf("%s flag=%d\n", tag, b ? 1 : 0); }
void line(const char* tag, bool ok, const Point2D& p) {
    std::printf("%s ok=%d out=(%.17g,%.17g)\n", tag, ok ? 1 : 0, p.x, p.y);
}
} // namespace

int main() {
    // C8: a 100 m segment and a 1 m segment offset by 5e-8 m, in both argument orders
    flag("S c8_forward_100", Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{100.0, 0.0},
                                                    Point2D{0.0, 0.0}, Point2D{1.0, 5.0e-8}));
    flag("S c8_swapped_100", Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{1.0, 5.0e-8},
                                                     Point2D{0.0, 0.0}, Point2D{100.0, 0.0}));
    // the same shape at 1e6 m
    flag("S c8_forward_1e6", Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{1.0e6, 0.0},
                                                    Point2D{0.0, 0.0}, Point2D{1.0, 5.0e-8}));
    flag("S c8_swapped_1e6", Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{1.0, 5.0e-8},
                                                     Point2D{0.0, 0.0}, Point2D{1.0e6, 0.0}));
    // the same shape at 2 m, where the perpendicular offset stays inside the tolerance
    flag("S c8_forward_2", Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{2.0, 0.0},
                                                  Point2D{0.0, 0.0}, Point2D{1.0, 5.0e-8}));
    flag("S c8_swapped_2", Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{1.0, 5.0e-8},
                                                   Point2D{0.0, 0.0}, Point2D{2.0, 0.0}));

    // C9: mirror handedness of segments_overlap and intersect_segments
    flag("S c9_overlap_up", Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{4.0, 0.0},
                                                    Point2D{2.0, 1.0e-7}, Point2D{6.0, 1.0e-7}));
    flag("S c9_overlap_down", Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{4.0, 0.0},
                                                      Point2D{2.0, -1.0e-7}, Point2D{6.0, -1.0e-7}));
    {
        Point2D o1{7.0, 7.0};
        const bool k1 = Geometry::intersect_segments(Point2D{0.0, 0.0}, Point2D{2.0, 2.0},
                                                    Point2D{0.0, 2.0}, Point2D{2.0, 0.0}, o1);
        line("S c9_cross_up", k1, o1);
        Point2D o2{7.0, 7.0};
        const bool k2 = Geometry::intersect_segments(Point2D{0.0, 0.0}, Point2D{2.0, -2.0},
                                                    Point2D{0.0, -2.0}, Point2D{2.0, 0.0}, o2);
        line("S c9_cross_down", k2, o2);
    }

    // C13: the output parameter aliases an input point
    {
        Point2D p1{0.0, 0.0};
        const bool k1 = Geometry::intersect_lines(p1, Point2D{2.0, 2.0}, Point2D{0.0, 2.0}, Point2D{2.0, 0.0}, p1);
        line("S c13_lines_alias_p1", k1, p1);
        Point2D p3{0.0, 2.0};
        const bool k2 = Geometry::intersect_lines(Point2D{0.0, 0.0}, Point2D{2.0, 2.0}, p3, Point2D{2.0, 0.0}, p3);
        line("S c13_lines_alias_p3", k2, p3);
        Point2D q1{0.0, 0.0};
        const bool k3 = Geometry::intersect_segments(q1, Point2D{2.0, 2.0}, Point2D{0.0, 2.0}, Point2D{2.0, 0.0}, q1);
        line("S c13_segs_alias_p1", k3, q1);
        Point2D q4{2.0, 0.0};
        const bool k4 = Geometry::intersect_segments(Point2D{0.0, 0.0}, Point2D{2.0, 2.0}, Point2D{0.0, 2.0}, q4, q4);
        line("S c13_segs_alias_p4", k4, q4);
    }
    return 0;
}
