// Difference of concave orthogonal polygons, both operand orders.
// Subject minus an outside touch keeps the subject area. An inner
// rectangle cuts a hole; a rectangle that meets the boundary cuts a notch.
#include "test_framework.h"
#include "kernel.h"
#include "geometry/concave_ortho_shapes.h"

using namespace nscad::kernel;
using namespace nscad::test::ortho;

TEST_CASE(ConcaveOrtho_Difference_LMinusRectCrossingReflex_Area15) {
    // 20 - overlap 5 = 15. One region, the bite is not enclosed.
    return expect_op(l_ccw(), rect(1.0, 1.0, 4.0, 4.0), PolygonBoolOp::Difference, 15.0, 1, 1, 0);
}

TEST_CASE(ConcaveOrtho_Difference_RectMinusLCrossingReflex_Area4) {
    // Rect 9 - overlap 5 = 4, the square in the notch.
    return expect_op(rect(1.0, 1.0, 4.0, 4.0), l_ccw(), PolygonBoolOp::Difference, 4.0, 1, 1, 0);
}

TEST_CASE(ConcaveOrtho_Difference_UMinusRectCrossingReflex_Area65) {
    // 72 - overlap 7 = 65.
    return expect_op(u_ccw(), rect(6.0, 2.0, 9.0, 5.0), PolygonBoolOp::Difference, 65.0, 1, 1, 0);
}

TEST_CASE(ConcaveOrtho_Difference_RectMinusUCrossingReflex_Area2) {
    // Rect 9 - overlap 7 = 2, the part in the notch.
    return expect_op(rect(6.0, 2.0, 9.0, 5.0), u_ccw(), PolygonBoolOp::Difference, 2.0, 1, 1, 0);
}

TEST_CASE(ConcaveOrtho_Difference_TMinusRectCrossingReflex_Area17) {
    // 20 - overlap 3 = 17.
    return expect_op(t_ccw(), rect(3.0, 3.0, 5.0, 5.0), PolygonBoolOp::Difference, 17.0, 1, 1, 0);
}

TEST_CASE(ConcaveOrtho_Difference_RectMinusTCrossingReflex_Area1) {
    // Rect 4 - overlap 3 = 1.
    return expect_op(rect(3.0, 3.0, 5.0, 5.0), t_ccw(), PolygonBoolOp::Difference, 1.0, 1, 1, 0);
}

TEST_CASE(ConcaveOrtho_Difference_LMinusRectSharedEdge_Area20) {
    // Outside touch removes nothing. Subject area 20.
    return expect_op(l_ccw(), rect(0.0, -3.0, 6.0, 0.0), PolygonBoolOp::Difference, 20.0, 1, 1, 0);
}

TEST_CASE(ConcaveOrtho_Difference_RectMinusLSharedEdge_Area18) {
    // 6 by 3 rectangle, area 18, unchanged.
    return expect_op(rect(0.0, -3.0, 6.0, 0.0), l_ccw(), PolygonBoolOp::Difference, 18.0, 1, 1, 0);
}

TEST_CASE(ConcaveOrtho_Difference_UMinusRectSharedEdge_Area72) {
    // Outside touch. Subject area 72.
    return expect_op(u_ccw(), rect(0.0, -4.0, 10.0, 0.0), PolygonBoolOp::Difference, 72.0, 1, 1, 0);
}

TEST_CASE(ConcaveOrtho_Difference_RectMinusUSharedEdge_Area40) {
    // 10 by 4 rectangle, area 40, unchanged.
    return expect_op(rect(0.0, -4.0, 10.0, 0.0), u_ccw(), PolygonBoolOp::Difference, 40.0, 1, 1, 0);
}

TEST_CASE(ConcaveOrtho_Difference_TMinusRectSharedEdge_Area20) {
    // Outside touch. Subject area 20.
    return expect_op(t_ccw(), rect(2.0, -3.0, 4.0, 0.0), PolygonBoolOp::Difference, 20.0, 1, 1, 0);
}

TEST_CASE(ConcaveOrtho_Difference_RectMinusTSharedEdge_Area6) {
    // 2 by 3 rectangle, area 6, unchanged.
    return expect_op(rect(2.0, -3.0, 4.0, 0.0), t_ccw(), PolygonBoolOp::Difference, 6.0, 1, 1, 0);
}

TEST_CASE(ConcaveOrtho_Difference_LMinusRectPartialEdge_Area20) {
    // Partial outside touch. Subject area 20.
    return expect_op(l_ccw(), rect(1.0, -2.0, 4.0, 0.0), PolygonBoolOp::Difference, 20.0, 1, 1, 0);
}

TEST_CASE(ConcaveOrtho_Difference_RectMinusLPartialEdge_Area6) {
    // 3 by 2 rectangle, area 6, unchanged.
    return expect_op(rect(1.0, -2.0, 4.0, 0.0), l_ccw(), PolygonBoolOp::Difference, 6.0, 1, 1, 0);
}

TEST_CASE(ConcaveOrtho_Difference_UMinusRectPartialEdge_Area72) {
    // Partial outside touch. Subject area 72.
    return expect_op(u_ccw(), rect(2.0, -2.0, 8.0, 0.0), PolygonBoolOp::Difference, 72.0, 1, 1, 0);
}

TEST_CASE(ConcaveOrtho_Difference_RectMinusUPartialEdge_Area12) {
    // 6 by 2 rectangle, area 12, unchanged.
    return expect_op(rect(2.0, -2.0, 8.0, 0.0), u_ccw(), PolygonBoolOp::Difference, 12.0, 1, 1, 0);
}

TEST_CASE(ConcaveOrtho_Difference_TMinusRectPartialEdge_Area20) {
    // Partial outside touch. Subject area 20.
    return expect_op(t_ccw(), rect(1.0, 6.0, 5.0, 8.0), PolygonBoolOp::Difference, 20.0, 1, 1, 0);
}

TEST_CASE(ConcaveOrtho_Difference_RectMinusTPartialEdge_Area8) {
    // 4 by 2 rectangle, area 8, unchanged.
    return expect_op(rect(1.0, 6.0, 5.0, 8.0), t_ccw(), PolygonBoolOp::Difference, 8.0, 1, 1, 0);
}

TEST_CASE(ConcaveOrtho_Difference_LTileMinusOther_Area3) {
    // No interior overlap. Each difference keeps its L, area 3.
    return expect_op(l_tile_a(), l_tile_b(), PolygonBoolOp::Difference, 3.0, 1, 1, 0);
}

TEST_CASE(ConcaveOrtho_Difference_OtherLTileMinusFirst_Area3) {
    // The other operand order. Area 3.
    return expect_op(l_tile_b(), l_tile_a(), PolygonBoolOp::Difference, 3.0, 1, 1, 0);
}

TEST_CASE(ConcaveOrtho_Difference_UMinusTAcrossMouth_Area68) {
    // 72 - overlap 4 = 68. The caps meet the notch, so the cut is a notch.
    const auto moved = translated(t_ccw(), 2.0, 4.0);
    return expect_op(u_ccw(), moved, PolygonBoolOp::Difference, 68.0, 1, 1, 0);
}

TEST_CASE(ConcaveOrtho_Difference_TAcrossMouthMinusU_Area16) {
    // T 20 - overlap 4 = 16. Stem plus the bar span across the notch.
    const auto moved = translated(t_ccw(), 2.0, 4.0);
    return expect_op(moved, u_ccw(), PolygonBoolOp::Difference, 16.0, 1, 1, 0);
}

TEST_CASE(ConcaveOrtho_Difference_UMinusTInNotch_Area62TwoPieces) {
    // 72 - overlap 10 = 62. The stem slot splits the base, so two pieces.
    const auto moved = translated(t_ccw(), 3.0, 0.0);
    return expect_op(u_ccw(), moved, PolygonBoolOp::Difference, 62.0, 2, 2, 0);
}

TEST_CASE(ConcaveOrtho_Difference_TInNotchMinusU_Area10) {
    // T 20 - overlap 10 = 10. One piece in the notch.
    const auto moved = translated(t_ccw(), 3.0, 0.0);
    return expect_op(moved, u_ccw(), PolygonBoolOp::Difference, 10.0, 1, 1, 0);
}

TEST_CASE(ConcaveOrtho_Difference_UMinusInnerRect_Area66OneHole) {
    // Inner rect area 6. 72 - 6 = 66. One outer and one CW hole.
    return expect_op(u_ccw(), rect(2.0, 1.0, 8.0, 2.0), PolygonBoolOp::Difference, 66.0, 2, 1, 1);
}

TEST_CASE(ConcaveOrtho_Difference_InnerRectMinusU_Empty) {
    // The rectangle is covered by the U. Difference is empty, error None.
    return expect_op(rect(2.0, 1.0, 8.0, 2.0), u_ccw(), PolygonBoolOp::Difference, 0.0, 0, 0, 0);
}

TEST_CASE(ConcaveOrtho_Difference_LMinusBoundaryRect_Area16Notch) {
    // Rect meets the inner edge, so the cut is a notch, not a hole. Area 16.
    return expect_op(l_ccw(), rect(1.0, 1.0, 5.0, 2.0), PolygonBoolOp::Difference, 16.0, 1, 1, 0);
}

TEST_CASE(ConcaveOrtho_Difference_BoundaryRectMinusL_Empty) {
    // The rectangle is covered by the L. Empty, error None.
    return expect_op(rect(1.0, 1.0, 5.0, 2.0), l_ccw(), PolygonBoolOp::Difference, 0.0, 0, 0, 0);
}

TEST_CASE(ConcaveOrtho_Difference_TMinusBoundaryRect_Area16Notch) {
    // Rect meets the top edge. Notch, area 16, no hole.
    return expect_op(t_ccw(), rect(1.0, 5.0, 5.0, 6.0), PolygonBoolOp::Difference, 16.0, 1, 1, 0);
}

TEST_CASE(ConcaveOrtho_Difference_BoundaryRectMinusT_Empty) {
    // The rectangle is covered by the T. Empty, error None.
    return expect_op(rect(1.0, 5.0, 5.0, 6.0), t_ccw(), PolygonBoolOp::Difference, 0.0, 0, 0, 0);
}

TEST_CASE(ConcaveOrtho_Difference_LMinusNotchSquare_Area20) {
    // The square is outside. Subject area stays 20.
    return expect_op(l_ccw(), rect(2.0, 2.0, 4.0, 4.0), PolygonBoolOp::Difference, 20.0, 1, 1, 0);
}

TEST_CASE(ConcaveOrtho_Difference_NotchSquareMinusL_Area4) {
    // Square area 4, unchanged.
    return expect_op(rect(2.0, 2.0, 4.0, 4.0), l_ccw(), PolygonBoolOp::Difference, 4.0, 1, 1, 0);
}

TEST_CASE(ConcaveOrtho_Difference_LSharedEdge_OrientationFamily_Area20) {
    // CW, rotated start, and collinear (3,0) keep the subject area 20.
    return expect_orientation_family(l_ccw(), rect(0.0, -3.0, 6.0, 0.0), PolygonBoolOp::Difference,
                                     20.0, 1, 1, 0, Point2D{3.0, 0.0}, 1);
}

TEST_CASE(ConcaveOrtho_Difference_USharedEdge_OrientationFamily_Area72) {
    // CW, rotated start, and collinear (5,0) keep the subject area 72.
    return expect_orientation_family(u_ccw(), rect(0.0, -4.0, 10.0, 0.0), PolygonBoolOp::Difference,
                                     72.0, 1, 1, 0, Point2D{5.0, 0.0}, 1);
}

TEST_CASE(ConcaveOrtho_Difference_TSharedEdge_OrientationFamily_Area20) {
    // CW, rotated start, and collinear (3,0) keep the subject area 20.
    return expect_orientation_family(t_ccw(), rect(2.0, -3.0, 4.0, 0.0), PolygonBoolOp::Difference,
                                     20.0, 1, 1, 0, Point2D{3.0, 0.0}, 1);
}

TEST_CASE(ConcaveOrtho_Difference_CornerTouch_SubjectUnchanged) {
    // A single shared vertex removes no area. Each result is the subject, one shape.
    if (!expect_op(l_ccw(), rect(6.0, -2.0, 8.0, 0.0), PolygonBoolOp::Difference, 20.0, 1, 1, 0)) {
        return false;
    }
    if (!expect_op(rect(6.0, -2.0, 8.0, 0.0), l_ccw(), PolygonBoolOp::Difference, 4.0, 1, 1, 0)) {
        return false;
    }
    if (!expect_op(u_ccw(), rect(10.0, 10.0, 12.0, 12.0), PolygonBoolOp::Difference, 72.0, 1, 1, 0)) {
        return false;
    }
    return expect_op(t_ccw(), rect(6.0, 6.0, 8.0, 8.0), PolygonBoolOp::Difference, 20.0, 1, 1, 0);
}

TEST_CASE(ConcaveOrtho_Difference_LReflexAndTriangle_SubjectUnchanged) {
    // The triangle meets the L only at (2,2), so the L is unchanged. Area 20, one shape.
    const std::vector<Point2D> tri{{2.0, 2.0}, {4.0, 3.0}, {3.0, 4.0}};
    return expect_op(l_ccw(), tri, PolygonBoolOp::Difference, 20.0, 1, 1, 0);
}

TEST_CASE(ConcaveOrtho_Difference_Repeat_BitIdenticalPolygons) {
    // Difference is not symmetric. A second call matches the first loop coordinates.
    if (!expect_order_and_repeat(l_ccw(), rect(1.0, 1.0, 4.0, 4.0), PolygonBoolOp::Difference)) {
        return false;
    }
    if (!expect_order_and_repeat(u_ccw(), rect(6.0, 2.0, 9.0, 5.0), PolygonBoolOp::Difference)) {
        return false;
    }
    return expect_order_and_repeat(t_ccw(), rect(3.0, 3.0, 5.0, 5.0), PolygonBoolOp::Difference);
}
