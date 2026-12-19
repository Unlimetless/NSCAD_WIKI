// Follow-up: intersect_segments t window versus GEOMETRIC_EPS on a 10 m segment.
#include "kernel.h"

#include <cstdio>
#include <vector>

using nscad::kernel::Geometry;
using nscad::kernel::Point2D;

namespace {
volatile double g_sink = 0.0;
double vol(double x) {
    g_sink = x;
    return g_sink;
}
}  // namespace

int main() {
    Point2D hit{vol(7.0), vol(7.0)};
    const double x_in = vol(10.0 + 9.0e-6);
    const bool in_ok = Geometry::intersect_segments(Point2D{vol(0.0), vol(0.0)}, Point2D{vol(10.0), vol(0.0)},
                                                    Point2D{x_in, vol(-1.0)}, Point2D{x_in, vol(1.0)}, hit);
    std::printf("t_window_x_10_plus_9e-6 ok %d hit %.17g %.17g\n", in_ok ? 1 : 0, hit.x, hit.y);

    hit = Point2D{vol(7.0), vol(7.0)};
    const double x_out = vol(10.0 + 2.0e-5);
    const bool out_ok = Geometry::intersect_segments(Point2D{vol(0.0), vol(0.0)}, Point2D{vol(10.0), vol(0.0)},
                                                     Point2D{x_out, vol(-1.0)}, Point2D{x_out, vol(1.0)}, hit);
    std::printf("t_window_x_10_plus_2e-5 ok %d hit %.17g %.17g\n", out_ok ? 1 : 0, hit.x, hit.y);

    const std::vector<Point2D> ring{{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}};
    const std::vector<double> bulges{0.41421356237309503, 0.41421356237309503, 0.41421356237309503,
                                     0.41421356237309503};
    const auto one = Geometry::tessellate_bulge(ring[0], ring[1], bulges[0], 0.01);
    const auto closed = Geometry::tessellate_polyline(ring, bulges, true, 0.01);
    std::printf("closed_ring_one_arc_count %zu closed_polyline_count %zu\n", one.size(), closed.size());
    return 0;
}
