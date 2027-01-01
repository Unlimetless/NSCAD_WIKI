// NSCAD 2D CAD Kernel - L2 circle/arc/ellipse intersections.
// Snap and trim still exclude ellipse; those locks stay in
// tests/geometry/snap_engine.cpp and tests/edit/edit_trim.cpp.
#include "test_framework.h"
#include "kernel.h"
#include "nscad/precision.hpp"

#include <cmath>
#include <limits>

using namespace nscad::kernel;

namespace {

const Point2D kCenter{0.0, 0.0};
const Point2D kMajor{4.0, 0.0};
constexpr double kRatio = 0.5;

[[nodiscard]] bool on_ellipse(const Point2D& p, const Point2D& center, const Point2D& major,
                              double ratio) {
    const double a = major.length();
    const Point2D u_hat = major / a;
    const Point2D v_hat{-u_hat.y, u_hat.x};
    const Point2D rel = p - center;
    const double alpha = rel.dot(u_hat) / a;
    const double beta = rel.dot(v_hat) / (a * ratio);
    return std::fabs(alpha * alpha + beta * beta - 1.0) <= 1e-8;
}

[[nodiscard]] bool on_circle(const Point2D& p, const Point2D& center, double radius) {
    return std::fabs(p.distance_to(center) - radius) <= 1e-6;
}

} // namespace

TEST_CASE(EllipseHit_CircleEllipseTwoAndFour) {
    Point2D hits[4];
    int count = -1;
    ASSERT_TRUE(Geometry::intersect_circle_ellipse({0.0, 0.0}, 3.0, kCenter, kMajor, kRatio, 0.0,
                                                   0.0, hits, count));
    ASSERT_EQ(count, 4);
    for (int i = 0; i < count; ++i) {
        ASSERT_TRUE(on_circle(hits[i], kCenter, 3.0));
        ASSERT_TRUE(on_ellipse(hits[i], kCenter, kMajor, kRatio));
    }

    ASSERT_TRUE(Geometry::intersect_circle_ellipse({6.0, 0.0}, 3.0, kCenter, kMajor, kRatio, 0.0,
                                                   0.0, hits, count));
    ASSERT_EQ(count, 2);
    ASSERT_TRUE(on_circle(hits[0], {6.0, 0.0}, 3.0));
    ASSERT_TRUE(on_ellipse(hits[0], kCenter, kMajor, kRatio));
    return true;
}

TEST_CASE(EllipseHit_CircleEllipseTangentAndMiss) {
    Point2D hits[4] = {{7.0, 7.0}, {8.0, 8.0}, {9.0, 9.0}, {10.0, 10.0}};
    int count = 9;
    ASSERT_TRUE(Geometry::intersect_circle_ellipse({6.0, 0.0}, 2.0, kCenter, kMajor, kRatio, 0.0,
                                                   0.0, hits, count));
    ASSERT_EQ(count, 1);
    ASSERT_NEAR(hits[0].x, 4.0, 1e-6);
    ASSERT_NEAR(hits[0].y, 0.0, 1e-6);

    hits[0] = {7.0, 7.0};
    count = 9;
    ASSERT_TRUE(Geometry::intersect_circle_ellipse({6.0, 0.0}, 2.0 - 0.5e-6, kCenter, kMajor,
                                                   kRatio, 0.0, 0.0, hits, count));
    ASSERT_EQ(count, 1);

    hits[0] = {7.0, 7.0};
    count = 9;
    ASSERT_FALSE(Geometry::intersect_circle_ellipse({6.0, 0.0}, 2.0 - 2.0e-6, kCenter, kMajor,
                                                    kRatio, 0.0, 0.0, hits, count));
    ASSERT_EQ(count, 0);
    ASSERT_NEAR(hits[0].x, 7.0, 0.0);
    return true;
}

TEST_CASE(EllipseHit_CircleLeftVertexPole) {
    Point2D hits[4];
    int count = -1;
    ASSERT_TRUE(Geometry::intersect_circle_ellipse({-6.0, 0.0}, 2.0, kCenter, kMajor, kRatio, 0.0,
                                                   0.0, hits, count));
    ASSERT_EQ(count, 1);
    ASSERT_NEAR(hits[0].x, -4.0, 1e-6);
    ASSERT_NEAR(hits[0].y, 0.0, 1e-6);
    return true;
}

TEST_CASE(EllipseHit_ArcEllipseFiltersAndZeroRadius) {
    Point2D hits[4];
    int count = -1;
    ASSERT_TRUE(Geometry::intersect_arc_ellipse({0.0, 0.0}, 3.0, 0.0, 0.5 * PI, kCenter, kMajor,
                                                kRatio, 0.0, 0.0, hits, count));
    ASSERT_EQ(count, 1);
    ASSERT_TRUE(hits[0].x > 0.0);
    ASSERT_TRUE(hits[0].y > 0.0);

    const double nan = std::numeric_limits<double>::quiet_NaN();
    hits[0] = {7.0, 7.0};
    count = 9;
    ASSERT_FALSE(Geometry::intersect_arc_ellipse({4.0, 0.0}, 0.0, nan, PI, kCenter, kMajor, kRatio,
                                                 0.0, 0.0, hits, count));
    ASSERT_EQ(count, 0);
    ASSERT_NEAR(hits[0].x, 7.0, 0.0);

    ASSERT_TRUE(Geometry::intersect_arc_ellipse({4.0, 0.0}, 0.0, 0.5 * PI, PI, kCenter, kMajor,
                                                kRatio, 0.0, 0.0, hits, count));
    ASSERT_EQ(count, 1);
    ASSERT_NEAR(hits[0].x, 4.0, 1e-6);
    return true;
}

TEST_CASE(EllipseHit_EllipseEllipseFourAndSame) {
    Point2D hits[4] = {{7.0, 7.0}, {8.0, 8.0}, {9.0, 9.0}, {10.0, 10.0}};
    int count = 9;
    ASSERT_TRUE(Geometry::intersect_ellipse_ellipse(kCenter, kMajor, kRatio, 0.0, 0.0, kCenter,
                                                    {0.0, 4.0}, kRatio, 0.0, 0.0, hits, count));
    ASSERT_EQ(count, 4);
    for (int i = 0; i < count; ++i) {
        ASSERT_TRUE(on_ellipse(hits[i], kCenter, kMajor, kRatio));
        ASSERT_TRUE(on_ellipse(hits[i], kCenter, {0.0, 4.0}, kRatio));
    }

    hits[0] = {7.0, 7.0};
    count = 9;
    ASSERT_FALSE(Geometry::intersect_ellipse_ellipse(kCenter, kMajor, kRatio, 0.0, 0.0, kCenter,
                                                     kMajor, kRatio, 0.0, 0.0, hits, count));
    ASSERT_EQ(count, 0);
    ASSERT_NEAR(hits[0].x, 7.0, 0.0);

    hits[0] = {7.0, 7.0};
    count = 9;
    ASSERT_FALSE(Geometry::intersect_ellipse_ellipse(kCenter, kMajor, kRatio, 0.0, 0.0, kCenter,
                                                     {-4.0, 0.0}, kRatio, 0.0, 0.0, hits, count));
    ASSERT_EQ(count, 0);
    ASSERT_NEAR(hits[0].x, 7.0, 0.0);
    return true;
}

TEST_CASE(EllipseHit_CoincidentCircleAndRotatedPartial) {
    Point2D hits[4];
    int count = -1;
    ASSERT_FALSE(Geometry::intersect_circle_ellipse(kCenter, 4.0, kCenter, kMajor, 1.0, 0.0, 0.0,
                                                    hits, count));
    ASSERT_EQ(count, 0);

    ASSERT_TRUE(Geometry::intersect_circle_ellipse({5.0, 5.0}, 3.0, kCenter, {3.0, 4.0}, 0.5, 0.0,
                                                   PI, hits, count));
    ASSERT_TRUE(count >= 1);
    for (int i = 0; i < count; ++i) {
        ASSERT_TRUE(on_circle(hits[i], {5.0, 5.0}, 3.0));
        ASSERT_TRUE(on_ellipse(hits[i], kCenter, {3.0, 4.0}, 0.5));
    }
    return true;
}

TEST_CASE(EllipseHit_LargeEllipseAndRejects) {
    Point2D hits[4] = {{7.0, 7.0}, {8.0, 8.0}, {9.0, 9.0}, {10.0, 10.0}};
    int count = 9;
    ASSERT_TRUE(Geometry::intersect_circle_ellipse({0.0, 0.0}, 6.0e6, kCenter, {1.0e7, 0.0}, 0.5,
                                                   0.0, 0.0, hits, count));
    ASSERT_EQ(count, 4);
    for (int i = 0; i < count; ++i) {
        ASSERT_TRUE(on_circle(hits[i], kCenter, 6.0e6));
        ASSERT_TRUE(on_ellipse(hits[i], kCenter, {1.0e7, 0.0}, 0.5));
    }

    const double nan = std::numeric_limits<double>::quiet_NaN();
    hits[0] = {7.0, 7.0};
    count = 9;
    ASSERT_FALSE(Geometry::intersect_circle_ellipse({nan, 0.0}, 3.0, kCenter, kMajor, kRatio, 0.0,
                                                    0.0, hits, count));
    ASSERT_EQ(count, 0);
    ASSERT_NEAR(hits[0].x, 7.0, 0.0);

    count = 9;
    ASSERT_FALSE(Geometry::intersect_circle_ellipse(kCenter, -1.0, kCenter, kMajor, kRatio, 0.0,
                                                    0.0, hits, count));
    ASSERT_EQ(count, 0);

    count = 9;
    ASSERT_FALSE(Geometry::intersect_ellipse_ellipse(kCenter, kMajor, 5.0, 0.0, 0.0, kCenter,
                                                     {0.0, 4.0}, kRatio, 0.0, 0.0, hits, count));
    ASSERT_EQ(count, 0);
    ASSERT_NEAR(hits[0].x, 7.0, 0.0);
    return true;
}

TEST_CASE(EllipseHit_CoincidentPartialOverlapAndEndpoints) {
    Point2D hits[4] = {{7.0, 7.0}, {8.0, 8.0}, {9.0, 9.0}, {10.0, 10.0}};
    int count = 9;
    ASSERT_FALSE(Geometry::intersect_ellipse_ellipse(kCenter, kMajor, kRatio, 0.0, PI, kCenter,
                                                     kMajor, kRatio, 0.75 * PI, 1.75 * PI, hits,
                                                     count));
    ASSERT_EQ(count, 0);
    ASSERT_NEAR(hits[0].x, 7.0, 0.0);

    ASSERT_TRUE(Geometry::intersect_ellipse_ellipse(kCenter, kMajor, kRatio, 0.0, PI, kCenter, kMajor,
                                                    kRatio, PI, TWO_PI, hits, count));
    ASSERT_EQ(count, 2);
    ASSERT_TRUE(on_ellipse(hits[0], kCenter, kMajor, kRatio));
    ASSERT_TRUE(on_ellipse(hits[1], kCenter, kMajor, kRatio));
    return true;
}

TEST_CASE(EllipseHit_CoincidentCirclePartialAndArcEndpoints) {
    Point2D hits[4] = {{7.0, 7.0}, {8.0, 8.0}, {9.0, 9.0}, {10.0, 10.0}};
    int count = 9;
    ASSERT_FALSE(Geometry::intersect_circle_ellipse(kCenter, 4.0 + 0.5e-6, kCenter, kMajor, 1.0, 0.0,
                                                    PI, hits, count));
    ASSERT_EQ(count, 0);
    ASSERT_NEAR(hits[0].x, 7.0, 0.0);

    ASSERT_FALSE(Geometry::intersect_arc_ellipse(kCenter, 4.0, 0.0, PI, kCenter, kMajor, 1.0, 0.0, PI,
                                                 hits, count));
    ASSERT_EQ(count, 0);

    ASSERT_TRUE(Geometry::intersect_arc_ellipse(kCenter, 4.0, 0.0, PI, kCenter, kMajor, 1.0, PI,
                                                TWO_PI, hits, count));
    ASSERT_EQ(count, 2);
    ASSERT_TRUE(on_circle(hits[0], kCenter, 4.0));
    ASSERT_TRUE(on_circle(hits[1], kCenter, 4.0));
    return true;
}

TEST_CASE(EllipseHit_ArcKeepsNearTangentWhenCircleHitsAreOffArc) {
    Point2D hits[4];
    int count = -1;
    ASSERT_TRUE(Geometry::intersect_arc_ellipse({0.0, -1.0}, 3.0 - 0.5e-6, 0.25 * PI, 0.75 * PI,
                                                kCenter, kMajor, kRatio, 0.0, 0.0, hits, count));
    ASSERT_EQ(count, 1);
    ASSERT_NEAR(hits[0].x, 0.0, 1e-6);
    ASSERT_NEAR(hits[0].y, 2.0, 1e-6);
    return true;
}

TEST_CASE(EllipseHit_NearlyEqualRatioIsCoincident) {
    Point2D hits[4] = {{7.0, 7.0}, {8.0, 8.0}, {9.0, 9.0}, {10.0, 10.0}};
    int count = 9;
    ASSERT_FALSE(Geometry::intersect_ellipse_ellipse(kCenter, kMajor, kRatio, 0.0, 0.0, kCenter,
                                                     kMajor, kRatio + 1e-10, 0.0, 0.0, hits, count));
    ASSERT_EQ(count, 0);
    ASSERT_NEAR(hits[0].x, 7.0, 0.0);
    return true;
}

TEST_CASE(EllipseHit_InputAliasStillSucceeds) {
    Point2D hits[4] = {{0.0, 0.0}, {3.0, 0.0}, {0.0, 0.0}, {0.0, 0.0}};
    int count = -1;
    ASSERT_TRUE(Geometry::intersect_circle_ellipse(hits[0], 3.0, hits[0], {4.0, 0.0}, 0.5, 0.0, 0.0,
                                                   hits, count));
    ASSERT_EQ(count, 4);
    return true;
}
