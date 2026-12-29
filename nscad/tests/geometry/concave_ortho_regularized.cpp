// Regularized boolean results for concave orthogonal polygons.
// These cases are part of the default test suite.
//
// A full-edge overlap of height 2*GEOMETRIC_EPS builds a rectangle whose
// area is not above GEOMETRIC_EPS times its perimeter. That loop is
// degenerate, so the intersection is empty and error is None. The union
// is still the inclusion-exclusion area. A full-edge overlap of height
// 3*GEOMETRIC_EPS stays a rectangle.
//
// Xor of pieces that share an edge of positive length is one region, the
// same region as the union. A partial overlap leaves the two xor pieces
// meeting only at corners, so that xor stays two shapes.
#include "test_framework.h"
#include "kernel.h"
#include "nscad/precision.hpp"
#include "geometry/concave_ortho_shapes.h"

using namespace nscad::kernel;
using namespace nscad::test::ortho;

TEST_CASE(ConcaveOrtho_Intersection_LOverlap2Eps_SubToleranceSliver_Empty) {
    // Width 4, height 2*eps. Area 8*eps is not above eps times the
    // perimeter 2*(4+2*eps), so the loop is dropped and the result is empty.
    const double e = policy::GEOMETRIC_EPS;
    return expect_op(l_ccw(), rect(1.0, -1.0, 5.0, 2.0 * e), PolygonBoolOp::Intersection,
                     0.0, 0, 0, 0);
}

TEST_CASE(ConcaveOrtho_Difference_LMinusOverlap2Eps_Area20Minus8Eps) {
    // The overlap meets the boundary, so it is a notch. Area 20 - 8*eps. One piece.
    const double e = policy::GEOMETRIC_EPS;
    return expect_op(l_ccw(), rect(1.0, -1.0, 5.0, 2.0 * e), PolygonBoolOp::Difference,
                     20.0 - 8.0 * e, 1, 1, 0);
}

TEST_CASE(ConcaveOrtho_Xor_LOverlap2Eps_Area24Minus8Eps) {
    // (20 - 8*eps) + 4 = 24 - 8*eps. The overlap separates the pieces, so
    // they meet only at corners and stay two shapes.
    const double e = policy::GEOMETRIC_EPS;
    return expect_op(l_ccw(), rect(1.0, -1.0, 5.0, 2.0 * e), PolygonBoolOp::Xor,
                     24.0 - 8.0 * e, 2, 2, 0);
}

TEST_CASE(ConcaveOrtho_Union_LFullEdgeOverlap2Eps_Area38Minus12Eps) {
    // Full bottom edge shifted up by 2*eps. Overlap area 6*2*eps = 12*eps.
    // Union 20 + 18 - 12*eps. One region.
    const double e = policy::GEOMETRIC_EPS;
    const auto clip = translated(rect(0.0, -3.0, 6.0, 0.0), 0.0, 2.0 * e);
    return expect_op(l_ccw(), clip, PolygonBoolOp::Union, 38.0 - 12.0 * e, 1, 1, 0);
}

TEST_CASE(ConcaveOrtho_Intersection_LFullEdgeOverlap2Eps_SubToleranceSliver_Empty) {
    // Width 6, height 2*eps. Area 12*eps is not above eps times the
    // perimeter 2*(6+2*eps), so the loop is dropped and the result is empty.
    const double e = policy::GEOMETRIC_EPS;
    const auto clip = translated(rect(0.0, -3.0, 6.0, 0.0), 0.0, 2.0 * e);
    return expect_op(l_ccw(), clip, PolygonBoolOp::Intersection, 0.0, 0, 0, 0);
}

TEST_CASE(ConcaveOrtho_Union_UFullEdgeOverlap2Eps_Area112Minus20Eps) {
    // Full bottom edge shifted up by 2*eps. Overlap 10*2*eps = 20*eps.
    // Union 72 + 40 - 20*eps. One region.
    const double e = policy::GEOMETRIC_EPS;
    const auto clip = translated(rect(0.0, -4.0, 10.0, 0.0), 0.0, 2.0 * e);
    return expect_op(u_ccw(), clip, PolygonBoolOp::Union, 112.0 - 20.0 * e, 1, 1, 0);
}

TEST_CASE(ConcaveOrtho_Intersection_UFullEdgeOverlap2Eps_SubToleranceSliver_Empty) {
    // Width 10, height 2*eps. Area 20*eps is not above eps times the
    // perimeter 2*(10+2*eps), so the loop is dropped and the result is empty.
    const double e = policy::GEOMETRIC_EPS;
    const auto clip = translated(rect(0.0, -4.0, 10.0, 0.0), 0.0, 2.0 * e);
    return expect_op(u_ccw(), clip, PolygonBoolOp::Intersection, 0.0, 0, 0, 0);
}

TEST_CASE(ConcaveOrtho_Union_TFullEdgeOverlap2Eps_Area26Minus4Eps) {
    // Stem bottom shifted up by 2*eps. Overlap 2*2*eps = 4*eps.
    // Union 20 + 6 - 4*eps. One region.
    const double e = policy::GEOMETRIC_EPS;
    const auto clip = translated(rect(2.0, -3.0, 4.0, 0.0), 0.0, 2.0 * e);
    return expect_op(t_ccw(), clip, PolygonBoolOp::Union, 26.0 - 4.0 * e, 1, 1, 0);
}

TEST_CASE(ConcaveOrtho_Intersection_TFullEdgeOverlap2Eps_SubToleranceSliver_Empty) {
    // Width 2, height 2*eps. Area 4*eps is not above eps times the
    // perimeter 2*(2+2*eps), so the loop is dropped and the result is empty.
    const double e = policy::GEOMETRIC_EPS;
    const auto clip = translated(rect(2.0, -3.0, 4.0, 0.0), 0.0, 2.0 * e);
    return expect_op(t_ccw(), clip, PolygonBoolOp::Intersection, 0.0, 0, 0, 0);
}

TEST_CASE(ConcaveOrtho_Intersection_LFullEdgeOverlap3Eps_ReturnsRectangle) {
    // Width 6, height 3*eps. Area 18*eps. The perimeter is 2*(6+3*eps),
    // and 18*eps is above eps times that perimeter, so the rectangle stays.
    const double e = policy::GEOMETRIC_EPS;
    const auto clip = translated(rect(0.0, -3.0, 6.0, 0.0), 0.0, 3.0 * e);
    return expect_op(l_ccw(), clip, PolygonBoolOp::Intersection, 18.0 * e, 1, 1, 0);
}

TEST_CASE(ConcaveOrtho_Xor_LAndRectSharedEdge_OneRegion) {
    // 20 + 18 = 38. The shared edge is one region, the same as the union.
    return expect_op(l_ccw(), rect(0.0, -3.0, 6.0, 0.0), PolygonBoolOp::Xor, 38.0, 1, 1, 0);
}

TEST_CASE(ConcaveOrtho_Xor_UAndRectSharedEdge_OneRegion) {
    // 72 + 40 = 112. One region.
    return expect_op(u_ccw(), rect(0.0, -4.0, 10.0, 0.0), PolygonBoolOp::Xor, 112.0, 1, 1, 0);
}

TEST_CASE(ConcaveOrtho_Xor_TAndRectSharedEdge_OneRegion) {
    // 20 + 6 = 26. One region.
    return expect_op(t_ccw(), rect(2.0, -3.0, 4.0, 0.0), PolygonBoolOp::Xor, 26.0, 1, 1, 0);
}

TEST_CASE(ConcaveOrtho_Xor_LPartialEdge_OneRegion) {
    // 20 + 6 = 26. One region.
    return expect_op(l_ccw(), rect(1.0, -2.0, 4.0, 0.0), PolygonBoolOp::Xor, 26.0, 1, 1, 0);
}

TEST_CASE(ConcaveOrtho_Xor_UPartialEdge_OneRegion) {
    // 72 + 12 = 84. One region.
    return expect_op(u_ccw(), rect(2.0, -2.0, 8.0, 0.0), PolygonBoolOp::Xor, 84.0, 1, 1, 0);
}

TEST_CASE(ConcaveOrtho_Xor_TPartialEdge_OneRegion) {
    // 20 + 8 = 28. One region.
    return expect_op(t_ccw(), rect(1.0, 6.0, 5.0, 8.0), PolygonBoolOp::Xor, 28.0, 1, 1, 0);
}

TEST_CASE(ConcaveOrtho_Xor_TwoLsTileRectangle_OneRegion) {
    // The shared edge is the rectangle of area 6. One region.
    return expect_op(l_tile_a(), l_tile_b(), PolygonBoolOp::Xor, 6.0, 1, 1, 0);
}

TEST_CASE(ConcaveOrtho_Xor_LNotchSquareSharesInnerEdges_OneRegion) {
    // Both inner edges are shared. Area 20 + 4 = 24. One region.
    return expect_op(l_ccw(), rect(2.0, 2.0, 4.0, 4.0), PolygonBoolOp::Xor, 24.0, 1, 1, 0);
}

TEST_CASE(ConcaveOrtho_Xor_TInUNotch_OneRegionWithTwoHoles) {
    // Intersection area 10, so the xor area is 72. The pieces share edges
    // and become one region. Two holes: the pocket (3,3)-(5,4), area 2, and
    // the bar inside the right arm, [7,9]x[4,6], area 4. That rectangle is
    // in both shapes, so it is not in the xor. The arm closes three sides
    // and the bar in the notch closes the fourth. Each hole meets the
    // outside at one corner, (5,3) and (7,6). The outer loop has area 78.
    // Three loops, one shape, two holes.
    const auto moved = translated(t_ccw(), 3.0, 0.0);
    return expect_op(u_ccw(), moved, PolygonBoolOp::Xor, 72.0, 3, 1, 2);
}

TEST_CASE(ConcaveOrtho_Xor_LSharedEdge_OrientationFamily_OneRegion) {
    // CW, rotated start, and collinear (3,0). Area 38, one region.
    return expect_orientation_family(l_ccw(), rect(0.0, -3.0, 6.0, 0.0), PolygonBoolOp::Xor,
                                     38.0, 1, 1, 0, Point2D{3.0, 0.0}, 1);
}

TEST_CASE(ConcaveOrtho_Xor_USharedEdge_OrientationFamily_OneRegion) {
    // CW, rotated start, and collinear (5,0). Area 112, one region.
    return expect_orientation_family(u_ccw(), rect(0.0, -4.0, 10.0, 0.0), PolygonBoolOp::Xor,
                                     112.0, 1, 1, 0, Point2D{5.0, 0.0}, 1);
}

TEST_CASE(ConcaveOrtho_Xor_TSharedEdge_OrientationFamily_OneRegion) {
    // CW, rotated start, and collinear (3,0). Area 26, one region.
    return expect_orientation_family(t_ccw(), rect(2.0, -3.0, 4.0, 0.0), PolygonBoolOp::Xor,
                                     26.0, 1, 1, 0, Point2D{3.0, 0.0}, 1);
}
