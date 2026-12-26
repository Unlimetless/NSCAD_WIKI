// Independent closed-form circular-segment areas for ga-bulge-arc F07/F08.
// Uses the DXF definition bulge = 2 sagitta / chord and the sagitta form
// of a circular segment, not the kernel (theta - sin theta) path.
#include "nscad/geometry.hpp"

#include <cmath>
#include <cstdio>
#include <span>
#include <vector>

using nscad::kernel::Geometry;
using nscad::kernel::Point2D;

namespace {

volatile double g_sink = 0.0;

double vol(double x) {
    volatile double v = x;
    return v;
}

Point2D pt(double x, double y) { return Point2D{vol(x), vol(y)}; }

double chord_len(Point2D p1, Point2D p2) {
    const double dx = p2.x - p1.x;
    const double dy = p2.y - p1.y;
    return std::sqrt(dx * dx + dy * dy);
}

// Signed circular-segment area from sagitta. Positive bulge keeps the sign.
double closed_segment_area(Point2D p1, Point2D p2, double bulge) {
    const double c = chord_len(p1, p2);
    if (!(c > 0.0) || (!(bulge > 0.0) && !(bulge < 0.0))) {
        return 0.0;
    }
    const double h = 0.5 * std::fabs(bulge) * c;
    const double r = ((0.5 * c) * (0.5 * c) + h * h) / (2.0 * h);
    double area = 0.0;
    if (h <= r) {
        const double d = r - h;
        area = r * r * std::acos(d / r) - d * std::sqrt(std::fmax(0.0, 2.0 * r * h - h * h));
    } else {
        const double d = h - r;
        area = r * r * (std::acos(-1.0) - std::acos(d / r)) + d * std::sqrt(std::fmax(0.0, 2.0 * r * h - h * h));
    }
    return bulge > 0.0 ? area : -area;
}

void dump_area(const char* id, Point2D p1, Point2D p2, double bulge) {
    const double kernel = Geometry::bulge_segment_area(p1, p2, bulge);
    const double closed = closed_segment_area(p1, p2, bulge);
    const double abs_diff = std::fabs(kernel - closed);
    std::printf("AREA %s kernel=%.17g closed=%.17g abs=%.17g\n", id, kernel, closed, abs_diff);
    g_sink = g_sink + kernel + closed;
}

}  // namespace

int main() {
    dump_area("unit_semi", pt(0.0, 0.0), pt(2.0, 0.0), vol(1.0));
    dump_area("half", pt(0.0, 0.0), pt(2.0, 0.0), vol(0.5));
    dump_area("neg_semi", pt(0.0, 0.0), pt(2.0, 0.0), vol(-1.0));
    dump_area("neg_pts", pt(-3.0, -4.0), pt(0.0, 0.0), vol(1.0));
    dump_area("envelope", pt(-1.0e8, 0.0), pt(1.0e8, 0.0), vol(1.0));
    dump_area("straight0", pt(0.0, 0.0), pt(2.0, 0.0), vol(0.0));
    dump_area("quarter", pt(0.0, 0.0), pt(2.0, 0.0), vol(0.41421356237309503));
    dump_area("above_eps", pt(0.0, 0.0), pt(2.0, 0.0), vol(2.0e-6));

    const std::vector<Point2D> square{pt(0.0, 0.0), pt(2.0, 0.0), pt(2.0, 2.0), pt(0.0, 2.0)};
    const std::vector<double> bulges_semi{vol(1.0), vol(0.0), vol(0.0), vol(0.0)};
    const double ring = Geometry::bulge_ring_signed_area(std::span<const Point2D>(square),
                                                         std::span<const double>(bulges_semi));
    const double closed_ring = 4.0 + closed_segment_area(square[0], square[1], 1.0);
    std::printf("RING square_semi kernel=%.17g closed=%.17g abs=%.17g\n", ring, closed_ring,
                std::fabs(ring - closed_ring));
    std::printf("SINK %.17g\n", g_sink);
    return 0;
}
