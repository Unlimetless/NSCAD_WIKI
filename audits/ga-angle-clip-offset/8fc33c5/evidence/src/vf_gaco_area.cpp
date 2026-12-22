// Verifier probe: F01 signed_area (independent of the internal audit drivers).
#include "nscad/geometry.hpp"

#include <cmath>
#include <cstdio>
#include <limits>
#include <span>
#include <vector>

using nscad::kernel::Geometry;
using nscad::kernel::Point2D;
using nscad::kernel::Polygon2D;

namespace {

constexpr double kMax = std::numeric_limits<double>::max();
constexpr double kMin = std::numeric_limits<double>::min();
const double kNaN = std::numeric_limits<double>::quiet_NaN();
const double kInf = std::numeric_limits<double>::infinity();

void show(const char* tag, const std::vector<Point2D>& pts) {
    const double g = Geometry::signed_area(std::span<const Point2D>(pts.data(), pts.size()));
    const Polygon2D poly(pts);
    const double p = poly.signed_area();
    std::printf("%s geo=%.17g poly=%.17g\n", tag, g, p);
}

} // namespace

int main() {
    show("ccw_side2", {{0.0, 0.0}, {2.0, 0.0}, {2.0, 2.0}, {0.0, 2.0}});
    show("cw_side2", {{0.0, 0.0}, {0.0, 2.0}, {2.0, 2.0}, {2.0, 0.0}});
    show("tri_5_12", {{0.0, 0.0}, {5.0, 0.0}, {0.0, 12.0}});
    show("env_square", {{0.0, 0.0}, {1.0e8, 0.0}, {1.0e8, 1.0e8}, {0.0, 1.0e8}});
    show("dmin_tri", {{0.0, 0.0}, {kMin, 0.0}, {0.0, kMin}});
    show("dmax_tri", {{0.0, 0.0}, {kMax, 0.0}, {0.0, kMax}});
    show("nan_vertex", {{0.0, 0.0}, {1.0, 0.0}, {1.0, kNaN}, {0.0, 1.0}});
    show("inf_vertex", {{0.0, 0.0}, {1.0, 0.0}, {1.0, kInf}, {0.0, 1.0}});
    show("n0", {});
    show("n1", {{3.0, 4.0}});
    show("n2", {{0.0, 0.0}, {1.0, 1.0}});
    show("n3_collinear", {{0.0, 0.0}, {1.0, 0.0}, {2.0, 0.0}});
    show("neg_zero_ring", {{-0.0, -0.0}, {2.0, -0.0}, {2.0, 2.0}});
    show("thin_rect", {{0.0, 0.0}, {1.0, 0.0}, {1.0, 1.5e-6}, {0.0, 1.5e-6}});
    return 0;
}
