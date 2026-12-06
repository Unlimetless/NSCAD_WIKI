#include "test_framework.h"
#include "kernel.h"
#include <cmath>

using namespace nscad::kernel;

namespace {
constexpr double kDeg = 3.14159265358979323846 / 180.0;
}

// Arcs always run CCW from start_angle to end_angle.
TEST_CASE(ArcAngleOrder_QuarterArcCCW) {
    ASSERT_TRUE(Geometry::is_angle_on_arc(45.0 * kDeg, 0.0, 90.0 * kDeg));
    ASSERT_TRUE(!Geometry::is_angle_on_arc(180.0 * kDeg, 0.0, 90.0 * kDeg));
    return true;
}

// Swapped angles give the complementary 270 degree arc.
TEST_CASE(ArcAngleOrder_SwappedGivesComplement) {
    ASSERT_TRUE(Geometry::is_angle_on_arc(180.0 * kDeg, 90.0 * kDeg, 0.0));
    ASSERT_TRUE(!Geometry::is_angle_on_arc(45.0 * kDeg, 90.0 * kDeg, 0.0));
    return true;
}

// An arc may wrap through angle 0.
TEST_CASE(ArcAngleOrder_WrapThroughZero) {
    ASSERT_TRUE(Geometry::is_angle_on_arc(0.0, 350.0 * kDeg, 10.0 * kDeg));
    ASSERT_TRUE(!Geometry::is_angle_on_arc(180.0 * kDeg, 350.0 * kDeg, 10.0 * kDeg));
    return true;
}

// Endpoints are included.
TEST_CASE(ArcAngleOrder_EndpointsIncluded) {
    ASSERT_TRUE(Geometry::is_angle_on_arc(0.0, 0.0, 90.0 * kDeg));
    ASSERT_TRUE(Geometry::is_angle_on_arc(90.0 * kDeg, 0.0, 90.0 * kDeg));
    return true;
}

// Line y = -0.5 hits the unit circle at 210 and 330 degrees.
TEST_CASE(ArcAngleOrder_LineArcIntersectionFollowsOrder) {
    const Point2D p1{-2.0, -0.5};
    const Point2D p2{2.0, -0.5};
    const Point2D c{0.0, 0.0};
    Point2D i1{};
    Point2D i2{};
    int n = -1;
    (void)Geometry::intersect_line_arc(p1, p2, c, 1.0, 0.0, 90.0 * kDeg, i1, i2, n);
    ASSERT_TRUE(n == 0);
    n = -1;
    ASSERT_TRUE(Geometry::intersect_line_arc(p1, p2, c, 1.0, 90.0 * kDeg, 0.0, i1, i2, n));
    ASSERT_TRUE(n == 2);
    return true;
}

// The line y = 5 touches the circle of radius 5 at (0, 5), which is
// on the upper semicircle, so there is one hit. The line y = 10
// clears the circle, so there is none.
TEST_CASE(ArcAngleOrder_ATangentIsOneHitAndAClearLineIsNone) {
    const Point2D center{0.0, 0.0};
    Point2D i1{};
    Point2D i2{};
    int count = 7;
    ASSERT_TRUE(Geometry::intersect_line_arc({-10.0, 5.0}, {10.0, 5.0}, center, 5.0, 0.0, PI, i1, i2, count));
    ASSERT_EQ(count, 1);
    ASSERT_NEAR(i1.x, 0.0, 1e-9);
    ASSERT_NEAR(i1.y, 5.0, 1e-9);

    count = 7;
    ASSERT_FALSE(Geometry::intersect_line_arc({-10.0, 10.0}, {10.0, 10.0}, center, 5.0, 0.0, PI, i1, i2, count));
    ASSERT_EQ(count, 0);
    return true;
}
