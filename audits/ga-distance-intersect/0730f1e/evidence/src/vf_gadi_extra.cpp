// Independent verifier probe 7: remaining numeric claims of the oracle-math and siblings passes.
#include "nscad/geometry.hpp"
#include <cstdio>

using nscad::kernel::Geometry;
using nscad::kernel::Point2D;

namespace {
void val(const char* tag, double v) { std::printf("%s val=%.17g\n", tag, v); }
void pt(const char* tag, const Point2D& p) { std::printf("%s pt=(%.17g,%.17g)\n", tag, p.x, p.y); }
} // namespace

int main() {
    val("X diagonal", Geometry::distance(Point2D{0.0, 0.0}, Point2D{2.0, 2.0}));
    val("X foot", Geometry::distance(Point2D{2.0, 3.0}, Point2D{2.0, 0.0}));
    pt("X tiny_1e7", Geometry::closest_point_on_segment(Point2D{5.0e-8, 1.0}, Point2D{0.0, 0.0}, Point2D{1.0e-7, 0.0}));
    pt("X tiny_1e7_mid", Geometry::closest_point_on_segment(Point2D{5.0e-8, 1.0}, Point2D{0.0, 0.0}, Point2D{2.0e-7, 0.0}));
    val("X tiny_1e7_dist", Geometry::distance_to_segment(Point2D{5.0e-8, 1.0}, Point2D{0.0, 0.0}, Point2D{1.0e-7, 0.0}));
    return 0;
}
