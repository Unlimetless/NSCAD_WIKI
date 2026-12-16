#include "nscad/geometry.hpp"
#include "nscad/policy.hpp"

#include <cmath>
#include <cstdio>
#include <vector>

namespace {
// Largest distance between the true circle of radius R centred at C and the
// chords of the returned polyline: for a chord of half length q on a circle of
// radius R that distance is R - sqrt(R*R - q*q).
void measure(const char* tag, const std::vector<nscad::kernel::Point2D>& pts,
             const nscad::kernel::Point2D& c, double radius) {
    double max_dev = 0.0;
    double max_rad = 0.0;
    for (std::size_t i = 0; i + 1 < pts.size(); ++i) {
        const nscad::kernel::Point2D d = pts[i + 1] - pts[i];
        const double q = 0.5 * d.length();
        const double inside = radius * radius - q * q;
        const double dev = inside > 0.0 ? radius - std::sqrt(inside) : radius;
        if (dev > max_dev) max_dev = dev;
    }
    for (const nscad::kernel::Point2D& p : pts) {
        const double rad = std::abs((p - c).length() - radius);
        if (rad > max_rad) max_rad = rad;
    }
    std::printf("%s %d %.17g %.17g\n", tag, static_cast<int>(pts.size()), max_dev, max_rad);
}
}  // namespace

int main() {
    using nscad::kernel::Geometry;
    using nscad::kernel::Point2D;

    // Semicircle on chord (0,0)-(2e8,0): centre (1e8, 0), radius 1e8, exact.
    const Point2D big_c{1e8, 0.0};
    const Point2D a{0.0, 0.0};
    const Point2D far{2e8, 0.0};
    measure("DEV_COLLAPSE", Geometry::tessellate_bulge(a, far, 1.0, 1e-9), big_c, 1e8);
    measure("DEV_CAP", Geometry::tessellate_bulge(a, far, 1.0, 0.01), big_c, 1e8);
    measure("DEV_BIG_DEFAULT", Geometry::tessellate_bulge(a, far, 1.0), big_c, 1e8);

    // Unit semicircle on chord (0,0)-(1,0): centre (0.5, 0), radius 0.5, exact.
    const Point2D unit_c{0.5, 0.0};
    const Point2D unit{1.0, 0.0};
    measure("DEV_UNIT_TINY", Geometry::tessellate_bulge(a, unit, 1.0, 1e-9), unit_c, 0.5);
    measure("DEV_UNIT_DEFAULT", Geometry::tessellate_bulge(a, unit, 1.0), unit_c, 0.5);

    const std::vector<Point2D> pts{a, far};
    const std::vector<double> bulges{1.0};
    measure("DEV_POLY_COLLAPSE", Geometry::tessellate_polyline(pts, bulges, false, 1e-9), big_c, 1e8);
    return 0;
}
