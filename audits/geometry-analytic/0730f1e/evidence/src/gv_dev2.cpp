#include "nscad/geometry.hpp"
#include "nscad/policy.hpp"

#include <cmath>
#include <cstdio>
#include <vector>

namespace {
void measure(const char* tag, const nscad::kernel::Point2D& p1, const nscad::kernel::Point2D& p2,
             double bulge, double err) {
    using nscad::kernel::BulgeArc;
    using nscad::kernel::Geometry;
    using nscad::kernel::Point2D;
    BulgeArc arc;
    if (!Geometry::bulge_arc(p1, p2, bulge, arc)) {
        std::printf("%s NOARC\n", tag);
        return;
    }
    const std::vector<Point2D> pts = Geometry::tessellate_bulge(p1, p2, bulge, err);
    double max_dev = 0.0;
    for (std::size_t i = 0; i + 1 < pts.size(); ++i) {
        const double q = 0.5 * (pts[i + 1] - pts[i]).length();
        const double inside = arc.radius * arc.radius - q * q;
        const double dev = inside > 0.0 ? arc.radius - std::sqrt(inside) : arc.radius;
        if (dev > max_dev) max_dev = dev;
    }
    std::printf("%s %d %.17g %.17g %.17g\n", tag, static_cast<int>(pts.size()), max_dev, arc.radius,
                std::abs(arc.sweep));
}
}  // namespace

int main() {
    using nscad::kernel::Point2D;
    // Short large-radius arc: chord 2500, sagitta 0.01953125, radius about 4e7.
    measure("DEV2_SHORT", Point2D{0.0, 0.0}, Point2D{2500.0, 0.0}, 1.5625e-05, 0.01);
    // Same arc with a tiny requested error, where 1 - err/r rounds to 1.
    measure("DEV2_SHORT_TINY", Point2D{0.0, 0.0}, Point2D{2500.0, 0.0}, 1.5625e-05, 1e-9);
    // Quarter arc at R = 1e8 with the default error.
    measure("DEV2_QUARTER", Point2D{0.0, 0.0}, Point2D{141421356.0, 0.0}, 0.41421356237309515, 0.01);
    return 0;
}
