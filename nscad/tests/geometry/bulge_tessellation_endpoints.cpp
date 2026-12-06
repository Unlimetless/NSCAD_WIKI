// NSCAD 2D CAD Kernel - Bulge Tessellation Endpoint Contract Tests
// Geometry::tessellate_bulge must return the caller's exact vertices as the
// first and last points, so consecutive polyline segments join without a gap.
#include "test_framework.h"
#include "kernel.h"
#include "nscad/geometry.hpp"
#include "nscad/policy.hpp"
#include <cmath>

using namespace nscad::kernel;

namespace {

// Exact double comparison that does not trigger -Werror=float-equal.
bool same(double a, double b) { return !(a < b) && !(b < a); }

} // namespace

// 1. A positive bulge keeps the caller's endpoints exactly.
TEST_CASE(TessellateBulge_ExactEndpoints_PositiveBulge) {
    const Point2D p1{0.1, 0.7};
    const Point2D p2{3.3, -2.9};

    const std::vector<Point2D> pts = Geometry::tessellate_bulge(p1, p2, 0.37, 0.001);

    ASSERT_TRUE(pts.size() > 2);
    ASSERT_TRUE(same(pts.front().x, p1.x));
    ASSERT_TRUE(same(pts.front().y, p1.y));
    ASSERT_TRUE(same(pts.back().x, p2.x));
    ASSERT_TRUE(same(pts.back().y, p2.y));

    return true;
}

// 2. A negative bulge keeps the caller's endpoints exactly as well.
TEST_CASE(TessellateBulge_ExactEndpoints_NegativeBulge) {
    const Point2D p1{0.1, 0.7};
    const Point2D p2{3.3, -2.9};

    const std::vector<Point2D> pts = Geometry::tessellate_bulge(p1, p2, -1.7, 0.001);

    ASSERT_TRUE(pts.size() > 2);
    ASSERT_TRUE(same(pts.front().x, p1.x));
    ASSERT_TRUE(same(pts.front().y, p1.y));
    ASSERT_TRUE(same(pts.back().x, p2.x));
    ASSERT_TRUE(same(pts.back().y, p2.y));

    return true;
}

// 3. Large coordinates keep the caller's endpoints exactly.
TEST_CASE(TessellateBulge_ExactEndpoints_LargeCoords) {
    const Point2D p1{1234567.891, 7654321.123};
    const Point2D p2{1234570.017, 7654318.456};

    const std::vector<Point2D> pts = Geometry::tessellate_bulge(p1, p2, 0.83, 0.0001);

    ASSERT_TRUE(pts.size() > 2);
    ASSERT_TRUE(same(pts.front().x, p1.x));
    ASSERT_TRUE(same(pts.front().y, p1.y));
    ASSERT_TRUE(same(pts.back().x, p2.x));
    ASSERT_TRUE(same(pts.back().y, p2.y));

    return true;
}

// 4. The interior points still lie on the arc circle: only the two endpoints
// are pinned to the caller's vertices.
TEST_CASE(TessellateBulge_InteriorOnCircle) {
    const Point2D p1{0.1, 0.7};
    const Point2D p2{3.3, -2.9};

    const std::vector<Point2D> pts = Geometry::tessellate_bulge(p1, p2, 0.37, 0.001);
    ASSERT_TRUE(pts.size() > 2);

    Point2D center;
    double radius = 0.0, start_ang = 0.0, end_ang = 0.0;
    ASSERT_TRUE(Geometry::bulge_to_arc(p1, p2, 0.37, center, radius, start_ang, end_ang));

    for (std::size_t i = 1; i + 1 < pts.size(); ++i) {
        const double dx = pts[i].x - center.x;
        const double dy = pts[i].y - center.y;
        const double dist = std::sqrt(dx * dx + dy * dy);
        ASSERT_NEAR(dist, radius, 1e-9);
    }

    return true;
}
