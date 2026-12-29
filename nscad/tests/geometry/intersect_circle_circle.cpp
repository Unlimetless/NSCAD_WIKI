// NSCAD 2D CAD Kernel - circle and circle hits decided by distances
// The squared half chord was compared with GEOMETRIC_EPS, so two
// hits up to 2 mm apart were reported as one point. Now they are one point
// only when they are within GEOMETRIC_EPS of each other (D7).
#include "test_framework.h"
#include "kernel.h"
#include "nscad/precision.hpp"
#include <limits>

using namespace nscad::kernel;

TEST_CASE(IntersectCircleCircle_HitsApart_TwoHits) {
    Point2D i1;
    Point2D i2;
    int count = 0;
    ASSERT_TRUE(Geometry::intersect_circle_circle({0.0, 0.0}, 1.0, {1.9999995, 0.0}, 1.0, i1, i2, count));
    ASSERT_EQ(count, 2);
    ASSERT_TRUE(i1.distance_to(i2) > 1e-3);
    return true;
}

TEST_CASE(IntersectCircleCircle_Touching_OneHit) {
    Point2D i1;
    Point2D i2;
    int count = 0;
    ASSERT_TRUE(Geometry::intersect_circle_circle({0.0, 0.0}, 1.0, {2.0, 0.0}, 1.0, i1, i2, count));
    ASSERT_EQ(count, 1);
    ASSERT_NEAR(i1.x, 1.0, 1e-12);
    ASSERT_NEAR(i1.y, 0.0, 1e-12);
    return true;
}

TEST_CASE(IntersectCircleCircle_OneInsideTheOtherHasNoHit) {
    Point2D i1;
    Point2D i2;
    int count = 7;
    ASSERT_FALSE(Geometry::intersect_circle_circle({0.0, 0.0}, 5.0, {1.0, 0.0}, 1.0, i1, i2, count));
    ASSERT_EQ(count, 0);

    count = 7;
    ASSERT_FALSE(Geometry::intersect_circle_circle({0.0, 0.0}, -1.0, {3.0, 0.0}, 1.0, i1, i2, count));
    ASSERT_EQ(count, 0);

    const double nan = std::numeric_limits<double>::quiet_NaN();
    count = 7;
    ASSERT_FALSE(Geometry::intersect_circle_circle({0.0, 0.0}, 1.0, {3.0, 0.0}, -1.0, i1, i2, count));
    ASSERT_EQ(count, 0);
    count = 7;
    ASSERT_FALSE(Geometry::intersect_circle_circle({0.0, 0.0}, nan, {3.0, 0.0}, 1.0, i1, i2, count));
    ASSERT_EQ(count, 0);
    count = 7;
    ASSERT_FALSE(Geometry::intersect_circle_circle({0.0, 0.0}, 1.0, {3.0, 0.0}, nan, i1, i2, count));
    ASSERT_EQ(count, 0);
    return true;
}

// Radius 1 at x = 0 and x = 4 are 4 apart, farther than 1 + 1.
// The same center is not two hit points either.
TEST_CASE(IntersectCircleCircle_ApartOrTheSameCenterHasNoHit) {
    Point2D i1;
    Point2D i2;
    int count = 7;
    ASSERT_FALSE(Geometry::intersect_circle_circle({0.0, 0.0}, 1.0, {4.0, 0.0}, 1.0, i1, i2, count));
    ASSERT_EQ(count, 0);

    count = 7;
    ASSERT_FALSE(Geometry::intersect_circle_circle({0.0, 0.0}, 5.0, {0.0, 0.0}, 3.0, i1, i2, count));
    ASSERT_EQ(count, 0);
    return true;
}

// Failure leaves out_i1 and out_i2 unchanged and sets out_count to 0.
TEST_CASE(IntersectCircleCircle_PreserveOutputsOnFailure) {
    const double dmax = std::numeric_limits<double>::max();
    const double nan = std::numeric_limits<double>::quiet_NaN();
    Point2D i1{7.0, 7.0};
    Point2D i2{8.0, 8.0};
    int count = 9;
    ASSERT_FALSE(Geometry::intersect_circle_circle({0.0, 0.0}, dmax, {1.0, 0.0}, dmax, i1, i2, count));
    ASSERT_EQ(count, 0);
    ASSERT_TRUE(i1.exact_equal(Point2D{7.0, 7.0}));
    ASSERT_TRUE(i2.exact_equal(Point2D{8.0, 8.0}));

    i1 = Point2D{7.0, 7.0};
    i2 = Point2D{8.0, 8.0};
    count = 9;
    ASSERT_FALSE(Geometry::intersect_circle_circle({nan, 0.0}, 1.0, {1.0, 0.0}, 1.0, i1, i2, count));
    ASSERT_EQ(count, 0);
    ASSERT_TRUE(i1.exact_equal(Point2D{7.0, 7.0}));
    ASSERT_TRUE(i2.exact_equal(Point2D{8.0, 8.0}));

    i1 = Point2D{7.0, 7.0};
    i2 = Point2D{8.0, 8.0};
    count = 9;
    ASSERT_TRUE(Geometry::intersect_circle_circle({0.0, 0.0}, 1.0, {1.0, 0.0}, 1.0, i1, i2, count));
    ASSERT_EQ(count, 2);
    ASSERT_NEAR(i1.x, 0.5, 1e-12);
    ASSERT_NEAR(i1.y, 0.8660254037844386, 1e-12);
    ASSERT_NEAR(i2.x, 0.5, 1e-12);
    ASSERT_NEAR(i2.y, -0.8660254037844386, 1e-12);
    return true;
}

TEST_CASE(IntersectCircleCircle_ExactEpsCenterSeparationRejected) {
    // Centers separated by exact GEOMETRIC_EPS are coincident under the closed
    // (<=) rule and must return false with count 0.
    Point2D i1{7.0, 7.0};
    Point2D i2{8.0, 8.0};
    int count = 9;
    ASSERT_FALSE(Geometry::intersect_circle_circle(
        {0.0, 0.0}, 1.0, {policy::GEOMETRIC_EPS, 0.0}, 1.0, i1, i2, count));
    ASSERT_EQ(count, 0);
    return true;
}
