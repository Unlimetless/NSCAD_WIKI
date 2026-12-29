// NSCAD 2D CAD Kernel - line and circle hits decided by distances
// The count compared the discriminant, which scales with the
// squared segment length, with GEOMETRIC_EPS: a 2 mm line through a 1 mm
// circle gave one hit at the centre. Now the distance from the centre to
// the line decides, and two hits within GEOMETRIC_EPS are one point (D7).
#include "test_framework.h"
#include "kernel.h"
#include "nscad/precision.hpp"

using namespace nscad::kernel;

namespace {

int hits(const Point2D& p1, const Point2D& p2, double r, Point2D& i1, Point2D& i2) {
    int count = -1;
    if (!Geometry::intersect_line_circle(p1, p2, {0.0, 0.0}, r, i1, i2, count)) return -1;
    return count;
}

} // namespace

TEST_CASE(IntersectLineCircle_ShortLineThroughSmallCircle_TwoHits) {
    Point2D i1;
    Point2D i2;
    ASSERT_EQ(hits({-0.001, 0.0}, {0.001, 0.0}, 0.001, i1, i2), 2);
    ASSERT_NEAR(i1.x, -0.001, 1e-12);
    ASSERT_NEAR(i2.x, 0.001, 1e-12);
    return true;
}

TEST_CASE(IntersectLineCircle_SameLineAnyLength_SameHits) {
    for (const double len : {0.001, 1.0, 1000.0}) {
        Point2D i1;
        Point2D i2;
        ASSERT_EQ(hits({0.0, 0.6}, {len, 0.6}, 1.0, i1, i2), 2);
        ASSERT_NEAR(i1.x, -0.8, 1e-9);
        ASSERT_NEAR(i2.x, 0.8, 1e-9);
    }
    return true;
}

TEST_CASE(IntersectLineCircle_TangentWithinDist_OneHit) {
    for (const double y : {1.0 + 0.5e-6, 1.0, 1.0 - 1e-13}) {
        Point2D i1;
        Point2D i2;
        ASSERT_EQ(hits({-5.0, y}, {5.0, y}, 1.0, i1, i2), 1);
        ASSERT_NEAR(i1.x, 0.0, 1e-12);
        ASSERT_NEAR(i1.y, y, 1e-12);
    }
    Point2D i1;
    Point2D i2;
    ASSERT_EQ(hits({-5.0, 1.0 + 2e-6}, {5.0, 1.0 + 2e-6}, 1.0, i1, i2), -1);
    return true;
}

TEST_CASE(IntersectLineCircle_ExactEpsLineRejected) {
    // A line defined by two points at exact distance GEOMETRIC_EPS (a == MIN_LEN_SQ)
    // is degenerate under the closed (<=) rule and must return false with count 0.
    Point2D i1{7.0, 7.0};
    Point2D i2{8.0, 8.0};
    int count = 9;
    ASSERT_FALSE(Geometry::intersect_line_circle(
        {0.0, 0.0}, {policy::GEOMETRIC_EPS, 0.0}, {0.0, 0.0}, 1.0, i1, i2, count));
    ASSERT_EQ(count, 0);
    return true;
}
