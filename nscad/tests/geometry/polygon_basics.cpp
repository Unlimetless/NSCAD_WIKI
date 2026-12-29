#include "test_framework.h"
#include "kernel.h"
#include "nscad/precision.hpp"
#include <cmath>
#include <limits>

using namespace nscad::kernel;

TEST_CASE(Polygon_ShoelaceAreaAndPerimeter) {
    // 10x20 Rectangle (CCW)
    Polygon2D rect{{0.0, 0.0}, {10.0, 0.0}, {10.0, 20.0}, {0.0, 20.0}};

    ASSERT_TRUE(rect.is_ccw());
    ASSERT_NEAR(rect.signed_area(), 200.0, 1e-9);
    ASSERT_NEAR(rect.area(), 200.0, 1e-9);
    ASSERT_NEAR(rect.perimeter(), 60.0, 1e-9);

    Point2D c = rect.centroid();
    ASSERT_NEAR(c.x, 5.0, 1e-9);
    ASSERT_NEAR(c.y, 10.0, 1e-9);

    // L-Shaped Polygon (CCW)
    // (0,0) -> (10,0) -> (10,5) -> (5,5) -> (5,10) -> (0,10)
    // Area: 10x5 (bottom) + 5x5 (top) = 50 + 25 = 75
    Polygon2D l_poly{{0.0, 0.0}, {10.0, 0.0}, {10.0, 5.0}, {5.0, 5.0}, {5.0, 10.0}, {0.0, 10.0}};
    ASSERT_TRUE(l_poly.is_ccw());
    ASSERT_NEAR(l_poly.area(), 75.0, 1e-9);
    ASSERT_NEAR(l_poly.perimeter(), 10.0 + 5.0 + 5.0 + 5.0 + 5.0 + 10.0, 1e-9); // 40

    return true;
}

TEST_CASE(Polygon_OrientationAndEnsureCCW) {
    // Clockwise triangle (0,0) -> (0,10) -> (10,0)
    Polygon2D cw_tri{{0.0, 0.0}, {0.0, 10.0}, {10.0, 0.0}};

    ASSERT_FALSE(cw_tri.is_ccw());
    ASSERT_NEAR(cw_tri.signed_area(), -50.0, 1e-9);
    ASSERT_NEAR(cw_tri.area(), 50.0, 1e-9);

    cw_tri.ensure_ccw();
    ASSERT_TRUE(cw_tri.is_ccw());
    ASSERT_NEAR(cw_tri.signed_area(), 50.0, 1e-9);

    return true;
}

TEST_CASE(Polygon_PointInPolygonContainment) {
    Polygon2D poly{{0.0, 0.0}, {20.0, 0.0}, {20.0, 20.0}, {0.0, 20.0}};

    // Inside points
    ASSERT_TRUE(poly.contains_point(Point2D{10.0, 10.0}));
    ASSERT_TRUE(poly.contains_point(Point2D{1.0, 1.0}));
    ASSERT_TRUE(poly.contains_point(Point2D{19.0, 19.0}));

    // Outside points
    ASSERT_FALSE(poly.contains_point(Point2D{-1.0, 10.0}));
    ASSERT_FALSE(poly.contains_point(Point2D{25.0, 10.0}));
    ASSERT_FALSE(poly.contains_point(Point2D{10.0, -5.0}));
    ASSERT_FALSE(poly.contains_point(Point2D{10.0, 25.0}));

    // Boundary points
    ASSERT_TRUE(poly.contains_point(Point2D{0.0, 10.0}));
    ASSERT_TRUE(poly.contains_point(Point2D{10.0, 0.0}));
    ASSERT_TRUE(poly.contains_point(Point2D{20.0, 20.0})); // vertex

    return true;
}

TEST_CASE(Polygon_AreaAndCentroidAtLargeOffsets) {
    // 30 x 40 polygon located at 8-digit coordinates (45M, 5M).
    // Translation-invariant formulas keep full precision here (the old
    // absolute shoelace lost ~0.1 m^2 accuracy at this offset).
    Polygon2D polygon{{45'000'000.0, 5'000'000.0},
                      {45'000'030.0, 5'000'000.0},
                      {45'000'030.0, 5'000'040.0},
                      {45'000'000.0, 5'000'040.0}};
    ASSERT_NEAR(polygon.area(), 1200.0, 1e-3);
    ASSERT_TRUE(polygon.is_ccw());

    const Point2D c = polygon.centroid();
    ASSERT_NEAR(c.x, 45'000'015.0, 1e-3);
    ASSERT_NEAR(c.y, 5'000'020.0, 1e-3);

    return true;
}

TEST_CASE(Polygon_AFlatRingAveragesItsVertices) {
    Polygon2D flat{{0.0, 0.0}, {5.0, 0.0}, {10.0, 0.0}};
    ASSERT_NEAR(flat.area(), 0.0, 1e-12);
    const Point2D middle = flat.centroid();
    ASSERT_NEAR(middle.x, 5.0, 1e-9);
    ASSERT_NEAR(middle.y, 0.0, 1e-9);
    ASSERT_NEAR(flat.perimeter(), 20.0, 1e-9);

    Polygon2D square{{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}};
    const double nan = std::numeric_limits<double>::quiet_NaN();
    ASSERT_FALSE(square.contains_point({nan, 5.0}));
    ASSERT_TRUE(square.contains_point({5.0, 0.0}));
    ASSERT_FALSE(square.contains_point({20.0, 5.0}));
    return true;
}

TEST_CASE(Polygon_ThinTrapezoidKeepsOrientationAndCentroid) {
    const double h = 2e-6;
    Polygon2D trap{{0.0, 0.0}, {0.5, 0.0}, {0.5, h}, {0.25, h}};
    ASSERT_TRUE(trap.is_ccw());
    ASSERT_NEAR(trap.signed_area(), 7.5e-7, 1e-18);
    const Point2D c = trap.centroid();
    ASSERT_NEAR(c.x, 11.0 / 36.0, 1e-12);
    ASSERT_NEAR(c.y, 4.0 * h / 9.0, 1e-15);

    trap.ensure_ccw();
    ASSERT_NEAR(trap.vertices[0].x, 0.0, 0.0);
    ASSERT_NEAR(trap.vertices[0].y, 0.0, 0.0);
    ASSERT_NEAR(trap.vertices[1].x, 0.5, 0.0);

    Polygon2D cw{{0.0, 0.0}, {0.25, h}, {0.5, h}, {0.5, 0.0}};
    ASSERT_FALSE(cw.is_ccw());
    const Point2D last = cw.vertices.back();
    cw.ensure_ccw();
    ASSERT_TRUE(cw.is_ccw());
    ASSERT_NEAR(cw.vertices[0].x, last.x, 0.0);
    ASSERT_NEAR(cw.vertices[0].y, last.y, 0.0);

    Polygon2D flat{{0.0, 0.0}, {5.0, 0.0}, {10.0, 0.0}};
    flat.ensure_ccw();
    ASSERT_NEAR(flat.vertices[0].x, 0.0, 0.0);
    ASSERT_NEAR(flat.vertices[2].x, 10.0, 0.0);
    return true;
}

TEST_CASE(Polygon_EnsureCcwClosedDegenerateBandLock) {
    // Exact -MIN_LEN_SQ lies inside the closed degenerate band [-MIN_LEN_SQ, +MIN_LEN_SQ]:
    // is_ccw() is false and ensure_ccw() leaves it untouched. Just past -MIN_LEN_SQ,
    // ensure_ccw() reverses the CW triangle so is_ccw() becomes true.
    Polygon2D exact_band{{0.0, 0.0}, {0.0, 2e-6}, {1e-6, 0.0}};
    ASSERT_NEAR(exact_band.signed_area(), -policy::MIN_LEN_SQ, 0.0);
    ASSERT_FALSE(exact_band.is_ccw());
    exact_band.ensure_ccw();
    ASSERT_NEAR(exact_band.vertices[1].y, 2e-6, 0.0);
    ASSERT_FALSE(exact_band.is_ccw());

    const double h = std::nextafter(2e-6, 1.0);
    Polygon2D outside_band{{0.0, 0.0}, {0.0, h}, {1e-6, 0.0}};
    ASSERT_TRUE(outside_band.signed_area() < -policy::MIN_LEN_SQ);
    ASSERT_FALSE(outside_band.is_ccw());
    outside_band.ensure_ccw();
    ASSERT_TRUE(outside_band.is_ccw());
    return true;
}
