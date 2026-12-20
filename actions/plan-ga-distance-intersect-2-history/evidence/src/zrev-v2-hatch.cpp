#include "kernel.h"
#include <cmath>
#include <cstdio>

using namespace nscad::kernel;

int main() {
    const Point2D p1{0.0, 0.0};
    const Point2D p2{10.0, 0.0};
    const Point2D q1{20.0, 1.0};
    const Point2D q2{10.0, 5e-7};
    Point2D hit{7.0, 7.0};
    const bool ok = Geometry::intersect_segments(p1, p2, q1, q2, hit);
    std::printf("hatch_end_only ok=%d hit=(%.17g, %.17g)\n", ok ? 1 : 0, hit.x, hit.y);
    std::printf("hatch_end_only d_p1=%.17g d_q1=%.17g\n",
                Geometry::distance_to_segment(p1, q1, q2),
                Geometry::distance_to_segment(q1, p1, p2));
    std::printf("hatch_end_only d_p2=%.17g d_q2=%.17g\n",
                Geometry::distance_to_segment(p2, q1, q2),
                Geometry::distance_to_segment(q2, p1, p2));
    std::printf("ov_signed_zero=%d\n",
                Geometry::segments_overlap(Point2D{-0.0, 0.0}, Point2D{4.0, 0.0},
                                           Point2D{2.0, -0.0}, Point2D{3.0, 0.0}) ? 1 : 0);
    std::printf("ov_neg=%d\n",
                Geometry::segments_overlap(Point2D{-4.0, 0.0}, Point2D{0.0, 0.0},
                                           Point2D{-3.0, 0.0}, Point2D{-2.0, 0.0}) ? 1 : 0);
    return 0;
}
