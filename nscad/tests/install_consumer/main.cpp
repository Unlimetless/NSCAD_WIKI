// Install-package smoke consumer. One tiny call per public surface:
// 1) header-only public geometry (<nscad/geometry.hpp>, Point2D::length),
// 2) an out-of-line library symbol (Point2D::nearly_equals), and
// 3) a library algorithm (<nscad/polygon_boolean.hpp>, disjoint union) so the
//    installed static archive is actually linked, not just found.
// Wrong result -> nonzero exit; CI treats any failure as job failure.
#include <nscad/geometry.hpp>
#include <nscad/polygon_boolean.hpp>
#include <cmath>
#include <span>
#include <vector>

int main() {
    using nscad::kernel::Point2D;

    // 1) Header-only public geometry: 3-4-5 triangle.
    const Point2D p{3.0, 4.0};
    if (std::abs(p.length() - 5.0) > 1e-12) { return 1; }

    // 2) Out-of-line library symbol: tolerance-aware equality.
    if (!p.nearly_equals(Point2D{3.0, 4.0})) { return 1; }
    if (p.nearly_equals(Point2D{3.5, 4.5})) { return 1; }

    // 3) Library algorithm: disjoint 10x10 squares union -> 2 pieces, 200 area.
    const std::vector<Point2D> a = {{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}};
    const std::vector<Point2D> b = {{20.0, 0.0}, {30.0, 0.0}, {30.0, 10.0}, {20.0, 10.0}};
    const auto u = nscad::kernel::polygon_boolean(
        std::span<const Point2D>{a}, std::span<const Point2D>{b},
        nscad::kernel::PolygonBoolOp::Union);
    if (u.piece_count() != 2u) { return 1; }
    double area = 0.0;
    for (const auto& poly : u.polygons) {
        area += std::abs(nscad::kernel::Geometry::signed_area(poly));
    }
    if (std::abs(area - 200.0) > 1e-6) { return 1; }

    return 0;
}
