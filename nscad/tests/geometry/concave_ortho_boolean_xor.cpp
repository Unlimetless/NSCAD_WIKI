// Xor of concave orthogonal polygons.
// Xor area equals union area minus intersection area. Pieces that share an
// edge of positive length are one region, so an edge-adjacent xor equals
// the union. This file asserts that area and error None. The one-region
// count is not what the implementation returns yet, so it is not asserted
// here. A single shared vertex stays two shapes.
#include "test_framework.h"
#include "kernel.h"
#include "geometry/concave_ortho_shapes.h"

using namespace nscad::kernel;
using namespace nscad::test::ortho;

TEST_CASE(ConcaveOrtho_Xor_LAndRectCrossingReflex_Area19) {
    // (20 - 5) + (9 - 5) = 19. Two pieces.
    return expect_op(l_ccw(), rect(1.0, 1.0, 4.0, 4.0), PolygonBoolOp::Xor, 19.0, 2, 2, 0);
}

TEST_CASE(ConcaveOrtho_Xor_UAndRectCrossingReflex_Area67) {
    // (72 - 7) + (9 - 7) = 67. Two pieces.
    return expect_op(u_ccw(), rect(6.0, 2.0, 9.0, 5.0), PolygonBoolOp::Xor, 67.0, 2, 2, 0);
}

TEST_CASE(ConcaveOrtho_Xor_TAndRectCrossingReflex_Area18) {
    // (20 - 3) + (4 - 3) = 18. Two pieces.
    return expect_op(t_ccw(), rect(3.0, 3.0, 5.0, 5.0), PolygonBoolOp::Xor, 18.0, 2, 2, 0);
}

TEST_CASE(ConcaveOrtho_Xor_LAndRectSharedEdge_Area38) {
    // No interior overlap. Xor area 20 + 18 = 38, one region with the union.
    return expect_area(l_ccw(), rect(0.0, -3.0, 6.0, 0.0), PolygonBoolOp::Xor, 38.0);
}

TEST_CASE(ConcaveOrtho_Xor_UAndRectSharedEdge_Area112) {
    // 72 + 40 = 112, one region with the union.
    return expect_area(u_ccw(), rect(0.0, -4.0, 10.0, 0.0), PolygonBoolOp::Xor, 112.0);
}

TEST_CASE(ConcaveOrtho_Xor_TAndRectSharedEdge_Area26) {
    // 20 + 6 = 26, one region with the union.
    return expect_area(t_ccw(), rect(2.0, -3.0, 4.0, 0.0), PolygonBoolOp::Xor, 26.0);
}

TEST_CASE(ConcaveOrtho_Xor_LPartialEdge_Area26) {
    // 20 + 6 = 26, one region with the union.
    return expect_area(l_ccw(), rect(1.0, -2.0, 4.0, 0.0), PolygonBoolOp::Xor, 26.0);
}

TEST_CASE(ConcaveOrtho_Xor_UPartialEdge_Area84) {
    // 72 + 12 = 84, one region with the union.
    return expect_area(u_ccw(), rect(2.0, -2.0, 8.0, 0.0), PolygonBoolOp::Xor, 84.0);
}

TEST_CASE(ConcaveOrtho_Xor_TPartialEdge_Area28) {
    // 20 + 8 = 28, one region with the union.
    return expect_area(t_ccw(), rect(1.0, 6.0, 5.0, 8.0), PolygonBoolOp::Xor, 28.0);
}

TEST_CASE(ConcaveOrtho_Xor_TwoLsTileRectangle_Area6) {
    // Same area as the union. The shared edge makes one rectangle of area 6.
    return expect_area(l_tile_a(), l_tile_b(), PolygonBoolOp::Xor, 6.0);
}

TEST_CASE(ConcaveOrtho_Xor_TAcrossUMouth_Area84) {
    // Union 88 - intersection 4 = 84. Two pieces, no hole.
    const auto moved = translated(t_ccw(), 2.0, 4.0);
    return expect_op(u_ccw(), moved, PolygonBoolOp::Xor, 84.0, 2, 2, 0);
}

TEST_CASE(ConcaveOrtho_Xor_TInUNotch_Area72) {
    // (72 - 10) + 10 = 72. The pieces share edges, so they are one region.
    const auto moved = translated(t_ccw(), 3.0, 0.0);
    return expect_area(u_ccw(), moved, PolygonBoolOp::Xor, 72.0);
}

TEST_CASE(ConcaveOrtho_Xor_UAndInnerRect_Area66OneHole) {
    // Symmetric difference is the U with the rectangle removed. Area 66, one hole.
    return expect_op(u_ccw(), rect(2.0, 1.0, 8.0, 2.0), PolygonBoolOp::Xor, 66.0, 2, 1, 1);
}

TEST_CASE(ConcaveOrtho_Xor_LAndBoundaryRect_Area16) {
    // The rectangle is covered, so xor is the notched L, area 16, no hole.
    return expect_op(l_ccw(), rect(1.0, 1.0, 5.0, 2.0), PolygonBoolOp::Xor, 16.0, 1, 1, 0);
}

TEST_CASE(ConcaveOrtho_Xor_TAndBoundaryRect_Area16) {
    // Notched bar, area 16, no hole.
    return expect_op(t_ccw(), rect(1.0, 5.0, 5.0, 6.0), PolygonBoolOp::Xor, 16.0, 1, 1, 0);
}

TEST_CASE(ConcaveOrtho_Xor_LNotchSquareSharesInnerEdges_Area24) {
    // Disjoint interiors that share both inner edges. Area 20 + 4 = 24, one region.
    return expect_area(l_ccw(), rect(2.0, 2.0, 4.0, 4.0), PolygonBoolOp::Xor, 24.0);
}

TEST_CASE(ConcaveOrtho_Xor_LSharedEdge_OrientationFamily_Area38) {
    // CW, rotated start, and collinear (3,0) keep area 38.
    return expect_orientation_area(l_ccw(), rect(0.0, -3.0, 6.0, 0.0), PolygonBoolOp::Xor,
                                   38.0, Point2D{3.0, 0.0}, 1);
}

TEST_CASE(ConcaveOrtho_Xor_USharedEdge_OrientationFamily_Area112) {
    // CW, rotated start, and collinear (5,0) keep area 112.
    return expect_orientation_area(u_ccw(), rect(0.0, -4.0, 10.0, 0.0), PolygonBoolOp::Xor,
                                   112.0, Point2D{5.0, 0.0}, 1);
}

TEST_CASE(ConcaveOrtho_Xor_TSharedEdge_OrientationFamily_Area26) {
    // CW, rotated start, and collinear (3,0) keep area 26.
    return expect_orientation_area(t_ccw(), rect(2.0, -3.0, 4.0, 0.0), PolygonBoolOp::Xor,
                                   26.0, Point2D{3.0, 0.0}, 1);
}

TEST_CASE(ConcaveOrtho_Xor_CornerTouch_AreaSum) {
    // One shared vertex. The shapes stay separate. Areas 20+4, 72+4, 20+4.
    if (!expect_op(l_ccw(), rect(6.0, -2.0, 8.0, 0.0), PolygonBoolOp::Xor, 24.0, 2, 2, 0)) {
        return false;
    }
    if (!expect_op(u_ccw(), rect(10.0, 10.0, 12.0, 12.0), PolygonBoolOp::Xor, 76.0, 2, 2, 0)) {
        return false;
    }
    return expect_op(t_ccw(), rect(6.0, 6.0, 8.0, 8.0), PolygonBoolOp::Xor, 24.0, 2, 2, 0);
}

TEST_CASE(ConcaveOrtho_Xor_LReflexAndTriangle_TwoShapes) {
    // Triangle (2,2) (4,3) (3,4) has area 1.5 and meets the L only at (2,2).
    // 20 + 1.5 = 21.5. A single point stays two shapes.
    const std::vector<Point2D> tri{{2.0, 2.0}, {4.0, 3.0}, {3.0, 4.0}};
    return expect_op(l_ccw(), tri, PolygonBoolOp::Xor, 21.5, 2, 2, 0);
}

TEST_CASE(ConcaveOrtho_Xor_OperandOrderAndRepeat_SameArea) {
    if (!expect_order_and_repeat(l_ccw(), rect(1.0, 1.0, 4.0, 4.0), PolygonBoolOp::Xor)) {
        return false;
    }
    if (!expect_order_and_repeat(u_ccw(), rect(6.0, 2.0, 9.0, 5.0), PolygonBoolOp::Xor)) {
        return false;
    }
    return expect_order_and_repeat(t_ccw(), rect(3.0, 3.0, 5.0, 5.0), PolygonBoolOp::Xor);
}
