#include "nscad/geometry.hpp"
#include "nscad/policy.hpp"

#include <cmath>
#include <cstdio>
#include <limits>
#include <vector>

namespace {
void row(const char* tag, const std::vector<nscad::kernel::Point2D>& pts) {
    double maxy = 0.0;
    for (const nscad::kernel::Point2D& p : pts) {
        const double ay = std::abs(p.y);
        if (ay > maxy) maxy = ay;
    }
    const double fx = pts.empty() ? 0.0 : pts.front().x;
    const double fy = pts.empty() ? 0.0 : pts.front().y;
    const double bx = pts.empty() ? 0.0 : pts.back().x;
    const double by = pts.empty() ? 0.0 : pts.back().y;
    std::printf("%s %d %.17g %.17g %.17g %.17g %.17g\n", tag, static_cast<int>(pts.size()), maxy, fx, fy, bx, by);
}
}  // namespace

int main() {
    using nscad::kernel::Geometry;
    using nscad::kernel::Point2D;
    const double nan = std::numeric_limits<double>::quiet_NaN();

    const Point2D a{0.0, 0.0};
    const Point2D far{2e8, 0.0};
    const Point2D unit{1.0, 0.0};

    row("TESS_COLLAPSE", Geometry::tessellate_bulge(a, far, 1.0, 1e-9));
    row("TESS_CAP", Geometry::tessellate_bulge(a, far, 1.0, 0.01));
    row("TESS_UNIT_TINY", Geometry::tessellate_bulge(a, unit, 1.0, 1e-9));
    row("TESS_UNIT_DEFAULT", Geometry::tessellate_bulge(a, unit, 1.0));
    row("TESS_SHORT_ARC", Geometry::tessellate_bulge(a, Point2D{2500.0, 0.0}, 1.5625e-05, 0.01));
    row("TESS_ERR_ZERO", Geometry::tessellate_bulge(a, unit, 1.0, 0.0));
    row("TESS_ERR_NEG", Geometry::tessellate_bulge(a, unit, 1.0, -0.01));
    row("TESS_ERR_NAN", Geometry::tessellate_bulge(a, unit, 1.0, nan));
    row("TESS_BULGE_NAN", Geometry::tessellate_bulge(a, unit, nan, 0.01));

    const std::vector<Point2D> pts{a, far};
    const std::vector<double> bulges{1.0};
    row("POLY_COLLAPSE", Geometry::tessellate_polyline(pts, bulges, false, 1e-9));
    const std::vector<Point2D> ring{a, unit};
    const std::vector<double> ring_bulges{1.0};
    row("POLY_CLOSED", Geometry::tessellate_polyline(ring, ring_bulges, true, 0.01));
    row("POLY_OPEN", Geometry::tessellate_polyline(ring, ring_bulges, false, 0.01));
    return 0;
}
