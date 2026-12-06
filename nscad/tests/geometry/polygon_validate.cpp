// Tests for src/polygon/PolygonValidate.cpp.
#include "test_framework.h"
#include "kernel.h"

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
