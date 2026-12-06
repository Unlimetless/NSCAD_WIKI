// Union of concave orthogonal polygons.
// Expected areas are inclusion-exclusion on integer shoelace areas.
// Loop quality (simple, non-zero, CCW outer, coordinates from the inputs)
// is checked for every result.
#include "test_framework.h"
#include "kernel.h"
#include "geometry/concave_ortho_shapes.h"

using namespace nscad::kernel;
using namespace nscad::test::ortho;

TEST_CASE(ConcaveOrtho_Union_LAndRectCrossingReflex_Area24) {
    // L 20 + rect (1,1)-(4,4) area 9 - overlap 5 = 24. One region.
    return expect_op(l_ccw(), rect(1.0, 1.0, 4.0, 4.0), PolygonBoolOp::Union, 24.0, 1, 1, 0);
}

TEST_CASE(ConcaveOrtho_Union_UAndRectCrossingReflex_Area74) {
    // U 72 + rect (6,2)-(9,5) area 9 - overlap 7 = 74. One region.
    return expect_op(u_ccw(), rect(6.0, 2.0, 9.0, 5.0), PolygonBoolOp::Union, 74.0, 1, 1, 0);
}

TEST_CASE(ConcaveOrtho_Union_TAndRectCrossingReflex_Area21) {
    // T 20 + rect (3,3)-(5,5) area 4 - overlap 3 = 21. One region.
    return expect_op(t_ccw(), rect(3.0, 3.0, 5.0, 5.0), PolygonBoolOp::Union, 21.0, 1, 1, 0);
}

TEST_CASE(ConcaveOrtho_Union_LAndRectSharedEdge_Area38) {
    // Full bottom edge, exteriors disjoint: 20 + 18 = 38. One region.
    return expect_op(l_ccw(), rect(0.0, -3.0, 6.0, 0.0), PolygonBoolOp::Union, 38.0, 1, 1, 0);
}

TEST_CASE(ConcaveOrtho_Union_UAndRectSharedEdge_Area112) {
    // Full bottom edge: 72 + 40 = 112. One region.
    return expect_op(u_ccw(), rect(0.0, -4.0, 10.0, 0.0), PolygonBoolOp::Union, 112.0, 1, 1, 0);
}

TEST_CASE(ConcaveOrtho_Union_TAndRectSharedEdge_Area26) {
    // Full stem bottom: 20 + 6 = 26. One region.
    return expect_op(t_ccw(), rect(2.0, -3.0, 4.0, 0.0), PolygonBoolOp::Union, 26.0, 1, 1, 0);
}

TEST_CASE(ConcaveOrtho_Union_LPartialEdge_Area26) {
    // Bottom overlap x=1..4 only. Rect area 6. Union 20 + 6 = 26. One region.
    return expect_op(l_ccw(), rect(1.0, -2.0, 4.0, 0.0), PolygonBoolOp::Union, 26.0, 1, 1, 0);
}

TEST_CASE(ConcaveOrtho_Union_UPartialEdge_Area84) {
    // Bottom overlap x=2..8. Rect area 12. Union 72 + 12 = 84. One region.
    return expect_op(u_ccw(), rect(2.0, -2.0, 8.0, 0.0), PolygonBoolOp::Union, 84.0, 1, 1, 0);
}

TEST_CASE(ConcaveOrtho_Union_TPartialEdge_Area28) {
    // Top overlap x=1..5. Rect area 8. Union 20 + 8 = 28. One region.
    return expect_op(t_ccw(), rect(1.0, 6.0, 5.0, 8.0), PolygonBoolOp::Union, 28.0, 1, 1, 0);
}

TEST_CASE(ConcaveOrtho_Union_TwoLsTileRectangle_Area6) {
    // Each L has area 3 and the shared boundary has no area. Union area 6.
    return expect_op(l_tile_a(), l_tile_b(), PolygonBoolOp::Union, 6.0, 1, 1, 0);
}

TEST_CASE(ConcaveOrtho_Union_TAcrossUMouth_Area88OneHole) {
    // T moved by (2,4). Overlap is two 1-by-2 arm caps, area 4.
    // Union 72 + 20 - 4 = 88. The bar seals the mouth; the void around
    // the stem has area 12, so one hole.
    const auto moved = translated(t_ccw(), 2.0, 4.0);
    return expect_op(u_ccw(), moved, PolygonBoolOp::Union, 88.0, 2, 1, 1);
}

TEST_CASE(ConcaveOrtho_Union_TInUNotch_Area82OneHole) {
    // T moved by (3,0). Overlap is stem-in-base 6 plus bar-in-arm 4.
    // Union 72 + 20 - 10 = 82. Pocket (3,3)-(5,4) area 2 is one hole.
    const auto moved = translated(t_ccw(), 3.0, 0.0);
    return expect_op(u_ccw(), moved, PolygonBoolOp::Union, 82.0, 2, 1, 1);
}

TEST_CASE(ConcaveOrtho_Union_UContainsInnerRect_Area72) {
    // Rect (2,1)-(8,2) area 6 lies in the base. Union stays the U, area 72.
    return expect_op(u_ccw(), rect(2.0, 1.0, 8.0, 2.0), PolygonBoolOp::Union, 72.0, 1, 1, 0);
}

TEST_CASE(ConcaveOrtho_Union_LContainsBoundaryRect_Area20) {
    // Rect (1,1)-(5,2) area 4 lies in the L and meets the inner edge. Union area 20.
    return expect_op(l_ccw(), rect(1.0, 1.0, 5.0, 2.0), PolygonBoolOp::Union, 20.0, 1, 1, 0);
}

TEST_CASE(ConcaveOrtho_Union_TContainsBoundaryRect_Area20) {
    // Rect (1,5)-(5,6) area 4 lies in the bar and meets the top edge. Union area 20.
    return expect_op(t_ccw(), rect(1.0, 5.0, 5.0, 6.0), PolygonBoolOp::Union, 20.0, 1, 1, 0);
}

TEST_CASE(ConcaveOrtho_Union_LNotchSquareSharesInnerEdges_Area24) {
    // Square (2,2)-(4,4) shares both inner edges from the reflex. Union 20 + 4 = 24.
    return expect_op(l_ccw(), rect(2.0, 2.0, 4.0, 4.0), PolygonBoolOp::Union, 24.0, 1, 1, 0);
}

TEST_CASE(ConcaveOrtho_Union_LSharedEdge_OrientationFamily_Area38) {
    // CW, rotated start, and collinear (3,0) keep area 38 and one loop.
    return expect_orientation_family(l_ccw(), rect(0.0, -3.0, 6.0, 0.0), PolygonBoolOp::Union,
                                     38.0, 1, 1, 0, Point2D{3.0, 0.0}, 1);
}

TEST_CASE(ConcaveOrtho_Union_USharedEdge_OrientationFamily_Area112) {
    // CW, rotated start, and collinear (5,0) keep area 112 and one loop.
    return expect_orientation_family(u_ccw(), rect(0.0, -4.0, 10.0, 0.0), PolygonBoolOp::Union,
                                     112.0, 1, 1, 0, Point2D{5.0, 0.0}, 1);
}

TEST_CASE(ConcaveOrtho_Union_TSharedEdge_OrientationFamily_Area26) {
    // CW, rotated start, and collinear (3,0) keep area 26 and one loop.
    return expect_orientation_family(t_ccw(), rect(2.0, -3.0, 4.0, 0.0), PolygonBoolOp::Union,
                                     26.0, 1, 1, 0, Point2D{3.0, 0.0}, 1);
}

TEST_CASE(ConcaveOrtho_Union_LSharedEdge_Rot90AndMirror_Area38) {
    // Quarter turn and an x-mirror preserve the touching-union area 38.
    const auto turned_l = rot90(l_ccw());
    const auto turned_r = rot90(rect(0.0, -3.0, 6.0, 0.0));
    if (!expect_op(turned_l, turned_r, PolygonBoolOp::Union, 38.0, 1, 1, 0)) {
        return false;
    }
    return expect_op(mirror_x_ccw(l_ccw()), mirror_x_ccw(rect(0.0, -3.0, 6.0, 0.0)),
                     PolygonBoolOp::Union, 38.0, 1, 1, 0);
}

TEST_CASE(ConcaveOrtho_Union_CornerTouch_AreaSum) {
    // One shared vertex. The shapes stay separate. Areas 20+4, 72+4, 20+4.
    if (!expect_op(l_ccw(), rect(6.0, -2.0, 8.0, 0.0), PolygonBoolOp::Union, 24.0, 2, 2, 0)) {
        return false;
    }
    if (!expect_op(u_ccw(), rect(10.0, 10.0, 12.0, 12.0), PolygonBoolOp::Union, 76.0, 2, 2, 0)) {
        return false;
    }
    return expect_op(t_ccw(), rect(6.0, 6.0, 8.0, 8.0), PolygonBoolOp::Union, 24.0, 2, 2, 0);
}

TEST_CASE(ConcaveOrtho_Union_LReflexAndTriangle_TwoShapes) {
    // Triangle (2,2) (4,3) (3,4) has area 1.5 and meets the L only at (2,2).
    // 20 + 1.5 = 21.5. A single point stays two shapes.
    const std::vector<Point2D> tri{{2.0, 2.0}, {4.0, 3.0}, {3.0, 4.0}};
    return expect_op(l_ccw(), tri, PolygonBoolOp::Union, 21.5, 2, 2, 0);
}

TEST_CASE(ConcaveOrtho_Union_OperandOrderAndRepeat_SameArea) {
    // Crossing-reflex pairs. Order does not change the union area; a repeat matches coordinates.
    if (!expect_order_and_repeat(l_ccw(), rect(1.0, 1.0, 4.0, 4.0), PolygonBoolOp::Union)) {
        return false;
    }
    if (!expect_order_and_repeat(u_ccw(), rect(6.0, 2.0, 9.0, 5.0), PolygonBoolOp::Union)) {
        return false;
    }
    return expect_order_and_repeat(t_ccw(), rect(3.0, 3.0, 5.0, 5.0), PolygonBoolOp::Union);
}
