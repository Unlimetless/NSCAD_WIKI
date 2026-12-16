#include "nscad/geometry.hpp"

#include <cstdio>
#include <vector>

int main() {
    using nscad::kernel::Geometry;
    using nscad::kernel::Point2D;
    const Point2D a{0.0, 0.0};
    const Point2D b{2e8, 0.0};
    const std::vector<Point2D> pts{a, b};
    const std::vector<double> bulges{1.0};
    const std::vector<Point2D> loop = Geometry::tessellate_polyline(pts, bulges, false, 1e-9);
    std::printf("POLY_TINY_N %d\n", static_cast<int>(loop.size()));
    const int front = !loop.empty() && loop.front().exact_equal(a) ? 1 : 0;
    const int back = !loop.empty() && loop.back().exact_equal(b) ? 1 : 0;
    std::printf("POLY_TINY_ENDS %d %d\n", front, back);
    return 0;
}
