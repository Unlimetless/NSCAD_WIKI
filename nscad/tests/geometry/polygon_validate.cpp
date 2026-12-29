// Tests for src/polygon/PolygonValidate.cpp.
#include "test_framework.h"
#include "kernel.h"
#include "nscad/precision.hpp"

using namespace nscad::kernel;

TEST_CASE(Polygon_IsSimpleDetection) {
    // Simple convex ring
    Polygon2D rect{{0.0, 0.0}, {20.0, 0.0}, {20.0, 30.0}, {0.0, 30.0}};
    ASSERT_TRUE(rect.is_simple());

    // Simple concave (L-shaped) ring
    Polygon2D l_shape{{0.0, 0.0}, {10.0, 0.0}, {10.0, 5.0}, {5.0, 5.0}, {5.0, 10.0}, {0.0, 10.0}};
    ASSERT_TRUE(l_shape.is_simple());

    // Bow-tie (self-crossing) ring
    Polygon2D bowtie{{0.0, 0.0}, {20.0, 0.0}, {0.0, 20.0}, {20.0, 20.0}};
    ASSERT_FALSE(bowtie.is_simple());

    // Degenerate rings are not simple
    Polygon2D degenerate{{0.0, 0.0}, {10.0, 0.0}};
    ASSERT_FALSE(degenerate.is_simple());

    return true;
}

TEST_CASE(Polygon_ExactGeometricEpsEdgeCountsAsZeroLength) {
    // An edge of exact length GEOMETRIC_EPS has length_sq == MIN_LEN_SQ and
    // must count as zero-length under the closed (<=) boundary rule.
    Polygon2D poly{
        {0.0, 0.0}, {policy::GEOMETRIC_EPS, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}};
    ASSERT_EQ(poly.vertex_count_without_zero_length_edges(), std::size_t{4});
    return true;
}

TEST_CASE(Database_ClosedPolylineExactEpsPointsIsDegenerate) {
    // Three closed vertices all within closed GEOMETRIC_EPS (length_sq == MIN_LEN_SQ)
    // coincide to one point and must be refused as DegeneratePolyline.
    CadDatabase db;
    const uint64_t id = db.add_polyline(
        {{0.0, 0.0}, {policy::GEOMETRIC_EPS, 0.0}, {0.0, policy::GEOMETRIC_EPS}}, true);
    ASSERT_EQ(id, std::uint64_t{0});
    ASSERT_EQ(db.last_error(), KernelError::DegeneratePolyline);
    return true;
}

TEST_CASE(Database_AddArcExactAngleEpsIsDegenerate) {
    // Arc span must be strictly greater than ANGLE_EPS; exact ANGLE_EPS is DegenerateArc.
    CadDatabase db;
    ASSERT_EQ(db.add_arc({0.0, 0.0}, 5.0, 0.0, policy::ANGLE_EPS), std::uint64_t{0});
    ASSERT_EQ(db.last_error(), KernelError::DegenerateArc);
    ASSERT_TRUE(db.add_arc({0.0, 0.0}, 5.0, 0.0, 2.0 * policy::ANGLE_EPS) > 0);
    return true;
}
