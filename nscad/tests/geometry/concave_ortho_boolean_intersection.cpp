// Intersection of concave orthogonal polygons.
// A shared boundary with no overlapping interior is an empty result and
// error None. Overlap areas are counted on the integer grid.
#include "test_framework.h"
#include "kernel.h"
#include "geometry/concave_ortho_shapes.h"

using namespace nscad::kernel;
using namespace nscad::test::ortho;

TEST_CASE(ConcaveOrtho_Intersection_LAndRectCrossingReflex_Area5) {
    // Rect (1,1)-(4,4) meets the L in a 3-by-1 strip plus a 1-by-2 strip: area 5.
    return expect_op(l_ccw(), rect(1.0, 1.0, 4.0, 4.0), PolygonBoolOp::Intersection, 5.0, 1, 1, 0);
}

TEST_CASE(ConcaveOrtho_Intersection_UAndRectCrossingReflex_Area7) {
    // Base strip area 3 plus arm block area 4. Intersection area 7.
    return expect_op(u_ccw(), rect(6.0, 2.0, 9.0, 5.0), PolygonBoolOp::Intersection, 7.0, 1, 1, 0);
}

TEST_CASE(ConcaveOrtho_Intersection_TAndRectCrossingReflex_Area3) {
    // Stem block area 1 plus bar block area 2. Intersection area 3.
    return expect_op(t_ccw(), rect(3.0, 3.0, 5.0, 5.0), PolygonBoolOp::Intersection, 3.0, 1, 1, 0);
}

TEST_CASE(ConcaveOrtho_Intersection_LAndRectSharedEdge_Empty) {
    // Shared bottom edge has no area. Empty, error None.
    return expect_op(l_ccw(), rect(0.0, -3.0, 6.0, 0.0), PolygonBoolOp::Intersection, 0.0, 0, 0, 0);
}

TEST_CASE(ConcaveOrtho_Intersection_UAndRectSharedEdge_Empty) {
    // Shared bottom edge has no area. Empty, error None.
    return expect_op(u_ccw(), rect(0.0, -4.0, 10.0, 0.0), PolygonBoolOp::Intersection, 0.0, 0, 0, 0);
}

TEST_CASE(ConcaveOrtho_Intersection_TAndRectSharedEdge_Empty) {
    // Shared stem bottom has no area. Empty, error None.
    return expect_op(t_ccw(), rect(2.0, -3.0, 4.0, 0.0), PolygonBoolOp::Intersection, 0.0, 0, 0, 0);
}

TEST_CASE(ConcaveOrtho_Intersection_LPartialEdge_Empty) {
    // Partial collinear overlap has no area. Empty, error None.
    return expect_op(l_ccw(), rect(1.0, -2.0, 4.0, 0.0), PolygonBoolOp::Intersection, 0.0, 0, 0, 0);
}

TEST_CASE(ConcaveOrtho_Intersection_UPartialEdge_Empty) {
    // Partial collinear overlap has no area. Empty, error None.
    return expect_op(u_ccw(), rect(2.0, -2.0, 8.0, 0.0), PolygonBoolOp::Intersection, 0.0, 0, 0, 0);
}

TEST_CASE(ConcaveOrtho_Intersection_TPartialEdge_Empty) {
    // Partial collinear overlap has no area. Empty, error None.
    return expect_op(t_ccw(), rect(1.0, 6.0, 5.0, 8.0), PolygonBoolOp::Intersection, 0.0, 0, 0, 0);
}

TEST_CASE(ConcaveOrtho_Intersection_TwoLsTileRectangle_Empty) {
    // The two Ls share boundary only. Intersection area 0, error None.
    return expect_op(l_tile_a(), l_tile_b(), PolygonBoolOp::Intersection, 0.0, 0, 0, 0);
}

TEST_CASE(ConcaveOrtho_Intersection_TAcrossUMouth_Area4) {
    // Two arm caps, each 1 by 2. Intersection area 4, two pieces.
    const auto moved = translated(t_ccw(), 2.0, 4.0);
    return expect_op(u_ccw(), moved, PolygonBoolOp::Intersection, 4.0, 2, 2, 0);
}

TEST_CASE(ConcaveOrtho_Intersection_TInUNotch_Area10) {
    // Stem in the base area 6 plus bar in the arm area 4. Two pieces.
    const auto moved = translated(t_ccw(), 3.0, 0.0);
    return expect_op(u_ccw(), moved, PolygonBoolOp::Intersection, 10.0, 2, 2, 0);
}

TEST_CASE(ConcaveOrtho_Intersection_UAndInnerRect_Area6) {
    // Inner rect (2,1)-(8,2) is entirely material. Intersection area 6.
    return expect_op(u_ccw(), rect(2.0, 1.0, 8.0, 2.0), PolygonBoolOp::Intersection, 6.0, 1, 1, 0);
}

TEST_CASE(ConcaveOrtho_Intersection_LAndBoundaryRect_Area4) {
    // Rect (1,1)-(5,2) lies in the L. Intersection area 4.
    return expect_op(l_ccw(), rect(1.0, 1.0, 5.0, 2.0), PolygonBoolOp::Intersection, 4.0, 1, 1, 0);
}

TEST_CASE(ConcaveOrtho_Intersection_TAndBoundaryRect_Area4) {
    // Rect (1,5)-(5,6) lies in the bar. Intersection area 4.
    return expect_op(t_ccw(), rect(1.0, 5.0, 5.0, 6.0), PolygonBoolOp::Intersection, 4.0, 1, 1, 0);
}

TEST_CASE(ConcaveOrtho_Intersection_LNotchSquareSharesInnerEdges_Empty) {
    // The square lies outside the L. Shared edges have no area.
    return expect_op(l_ccw(), rect(2.0, 2.0, 4.0, 4.0), PolygonBoolOp::Intersection, 0.0, 0, 0, 0);
}

TEST_CASE(ConcaveOrtho_Intersection_LSharedEdge_OrientationFamily_Empty) {
    // CW, rotated start, and collinear (3,0) stay empty with error None.
    return expect_orientation_family(l_ccw(), rect(0.0, -3.0, 6.0, 0.0), PolygonBoolOp::Intersection,
                                     0.0, 0, 0, 0, Point2D{3.0, 0.0}, 1);
}

TEST_CASE(ConcaveOrtho_Intersection_USharedEdge_OrientationFamily_Empty) {
    // CW, rotated start, and collinear (5,0) stay empty with error None.
    return expect_orientation_family(u_ccw(), rect(0.0, -4.0, 10.0, 0.0), PolygonBoolOp::Intersection,
                                     0.0, 0, 0, 0, Point2D{5.0, 0.0}, 1);
}

TEST_CASE(ConcaveOrtho_Intersection_TSharedEdge_OrientationFamily_Empty) {
    // CW, rotated start, and collinear (3,0) stay empty with error None.
    return expect_orientation_family(t_ccw(), rect(2.0, -3.0, 4.0, 0.0), PolygonBoolOp::Intersection,
                                     0.0, 0, 0, 0, Point2D{3.0, 0.0}, 1);
}

TEST_CASE(ConcaveOrtho_Intersection_CornerTouch_Empty) {
    // A single shared vertex has no area. Error stays None, and the result is empty.
    if (!expect_op(l_ccw(), rect(6.0, -2.0, 8.0, 0.0), PolygonBoolOp::Intersection, 0.0, 0, 0, 0)) {
        return false;
    }
    if (!expect_op(u_ccw(), rect(10.0, 10.0, 12.0, 12.0), PolygonBoolOp::Intersection, 0.0, 0, 0, 0)) {
        return false;
    }
    return expect_op(t_ccw(), rect(6.0, 6.0, 8.0, 8.0), PolygonBoolOp::Intersection, 0.0, 0, 0, 0);
}

TEST_CASE(ConcaveOrtho_Intersection_LReflexAndTriangle_Empty) {
    // The triangle meets the L only at (2,2). Intersection area 0, error None.
    const std::vector<Point2D> tri{{2.0, 2.0}, {4.0, 3.0}, {3.0, 4.0}};
    return expect_op(l_ccw(), tri, PolygonBoolOp::Intersection, 0.0, 0, 0, 0);
}

TEST_CASE(ConcaveOrtho_Intersection_OperandOrderAndRepeat_SameArea) {
    if (!expect_order_and_repeat(l_ccw(), rect(1.0, 1.0, 4.0, 4.0), PolygonBoolOp::Intersection)) {
        return false;
    }
    if (!expect_order_and_repeat(u_ccw(), rect(6.0, 2.0, 9.0, 5.0), PolygonBoolOp::Intersection)) {
        return false;
    }
    return expect_order_and_repeat(t_ccw(), rect(3.0, 3.0, 5.0, 5.0), PolygonBoolOp::Intersection);
}
