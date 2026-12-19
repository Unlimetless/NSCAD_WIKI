// Independent verifier probe 10: tiny and envelope segment arguments of closest_point_on_segment
// and distance_to_segment (class 5 scale ends on seg_a and seg_b).
#include "nscad/geometry.hpp"
#include <cstdio>
#include <limits>

using nscad::kernel::Geometry;
using nscad::kernel::Point2D;

namespace {
void pt(const char* tag, const Point2D& p) { std::printf("%s pt=(%.17g,%.17g)\n", tag, p.x, p.y); }
void val(const char* tag, double v) { std::printf("%s val=%.17g\n", tag, v); }
} // namespace

int main() {
    const double dmin = std::numeric_limits<double>::min();
    const double denorm = std::numeric_limits<double>::denorm_min();
    const double dmax = std::numeric_limits<double>::max();
    const double maxc = 1.0e8;

    // F03.seg_a.C5 inputs of the probe matrix
    pt("T c5_maxc_seg_a", Geometry::closest_point_on_segment(Point2D{0.0, 1.0}, Point2D{-maxc, 0.0}, Point2D{maxc, 0.0}));
    pt("T c5_dmin_seg_a", Geometry::closest_point_on_segment(Point2D{0.0, 1.0}, Point2D{dmin, 0.0}, Point2D{1.0, 0.0}));
    pt("T c5_tiny_seg_a", Geometry::closest_point_on_segment(Point2D{dmin, 1.0}, Point2D{2.0 * dmin, 0.0}, Point2D{0.0, 0.0}));
    pt("T c5_tiny_seg_b", Geometry::closest_point_on_segment(Point2D{dmin, 1.0}, Point2D{0.0, 0.0}, Point2D{2.0 * dmin, 0.0}));
    pt("T c5_denorm_seg_a", Geometry::closest_point_on_segment(Point2D{denorm, 1.0}, Point2D{2.0 * denorm, 0.0}, Point2D{0.0, 0.0}));

    // F04.seg_a.C5 and F04.seg_b.C5 inputs of the probe matrix
    val("T d4_maxc", Geometry::distance_to_segment(Point2D{0.0, 1.0}, Point2D{-maxc, 0.0}, Point2D{maxc, 0.0}));
    val("T d4_dmax_seg_a", Geometry::distance_to_segment(Point2D{0.0, 1.0}, Point2D{dmax, 0.0}, Point2D{0.0, 0.0}));
    val("T d4_dmin_seg_a", Geometry::distance_to_segment(Point2D{0.0, 1.0}, Point2D{dmin, 0.0}, Point2D{1.0, 0.0}));
    val("T d4_dmax_seg_b", Geometry::distance_to_segment(Point2D{0.0, 1.0}, Point2D{0.0, 0.0}, Point2D{dmax, 0.0}));
    val("T d4_dmin_seg_b", Geometry::distance_to_segment(Point2D{0.0, 1.0}, Point2D{0.0, 0.0}, Point2D{dmin, 0.0}));
    return 0;
}
