// NSCAD 2D CAD Kernel - Polygon Boolean Difference Tests
//
// Root cause: in polygon_boolean() the subject edge loop kept
// only the edges with status == -1 in the Difference branch. A subject edge
// that lies on the clip boundary (status == 0) coincides with a clip edge
// either in the SAME direction (both operands are on the same side of the
// shared edge, so the edge is not a boundary of S\C and is dropped) or in
// the OPPOSITE direction (the subject and the clip are on opposite sides of
// the shared edge, so they only touch there and the shared edge IS a
// boundary of S\C and has to be kept).
//
// The opposite case was dropped as well, so the selected edge loop could not
// close and the resulting piece was lost.
//
// Fix: in the Difference branch, a subject edge with status == 0 is kept
// when some clip edge runs in the opposite direction, that is when
// ce.p1 == e.p2 and ce.p2 == e.p1 (the same matching style the
// Intersection and Union branches use).
//
// Test geometry:
//     A = {(0,0),(4,0),(4,4),(0,4)}                  area 16
//     B = {(4,0),(6,0),(6,6),(2,6),(2,3),(4,3)}      area 18 (CCW)
//
// The edge (4,3) -> (4,0) of B runs opposite to the edge (4,0) -> (4,4) of A
// on the range y in [0,3], so the shared edge is exactly the case that was
// dropped. The overlap of A and B is the rectangle (2,3) - (4,4) with area 2,
// so:
//     A \ B = 16 - 2  = 14
//     B \ A = 18 - 2  = 16
//     A xor B      = 14 + 16 = 30
//     A U B        = 16 + 18 - 2 = 32
//     A n B        = 2
//
// The area comparisons use a tolerance of 1e-9: the shoelace sums of the
// individual rectangles are exact in IEEE 754 double arithmetic, so any
// larger deviation would indicate a genuine geometric error.
#include "test_framework.h"
#include "kernel.h"
#include "nscad/geometry.hpp"
#include "nscad/polygon_boolean.hpp"
#include <cmath>
#include <cstddef>
#include <vector>

using namespace nscad::kernel;

namespace {

// Area tolerance for the double comparisons (no exact float comparison).
constexpr double kAreaTol = 1e-9;

// Subject: the square (0,0) - (4,4). Area 16.
std::vector<Point2D> subject_square() {
    return {{0.0, 0.0}, {4.0, 0.0}, {4.0, 4.0}, {0.0, 4.0}};
}

// Clip: the L shaped polygon {(4,0),(6,0),(6,6),(2,6),(2,3),(4,3)}. Area 18.
// Its edge (4,3) -> (4,0) runs opposite to the edge (4,0) -> (4,4) of the
// subject square on the range y in [0,3].
std::vector<Point2D> clip_l_shape() {
    return {{4.0, 0.0}, {6.0, 0.0}, {6.0, 6.0}, {2.0, 6.0}, {2.0, 3.0}, {4.0, 3.0}};
}

} // namespace

// 1. The subject edge that is shared with the clip in the opposite direction
//    is a boundary of A \ B and must be kept: the material area is
//    16 - 2 = 14 instead of the piece being lost.
TEST_CASE(Difference_OppositeSharedEdge_AreaIs14) {
    const std::vector<Point2D> a = subject_square();
    const std::vector<Point2D> b = clip_l_shape();

    const PolyBoolResult res = polygon_boolean(a, b, PolygonBoolOp::Difference);

    ASSERT_TRUE(res.error == KernelError::None);
    ASSERT_NEAR(res.total_shape_area(), 14.0, kAreaTol);

    return true;
}

// 2. The reverse difference uses the same shared edge from the other side:
//    B \ A keeps the material of B outside of A, area 18 - 2 = 16.
TEST_CASE(Difference_Reverse_AreaIs16) {
    const std::vector<Point2D> a = subject_square();
    const std::vector<Point2D> b = clip_l_shape();

    const PolyBoolResult res = polygon_boolean(b, a, PolygonBoolOp::Difference);

    ASSERT_TRUE(res.error == KernelError::None);
    ASSERT_NEAR(res.total_shape_area(), 16.0, kAreaTol);

    return true;
}

// 3. The symmetric difference is the sum of the two differences:
//    (16 - 2) + (18 - 2) = 30.
TEST_CASE(Xor_OppositeSharedEdge_AreaIs30) {
    const std::vector<Point2D> a = subject_square();
    const std::vector<Point2D> b = clip_l_shape();

    const PolyBoolResult res = polygon_boolean(a, b, PolygonBoolOp::Xor);

    ASSERT_TRUE(res.error == KernelError::None);
    ASSERT_NEAR(res.total_shape_area(), 30.0, kAreaTol);

    return true;
}

// 4. Regression guard: the union is unaffected by the shared edge, the area
//    stays 16 + 18 - 2 = 32.
TEST_CASE(Union_OppositeSharedEdge_AreaIs32) {
    const std::vector<Point2D> a = subject_square();
    const std::vector<Point2D> b = clip_l_shape();

    const PolyBoolResult res = polygon_boolean(a, b, PolygonBoolOp::Union);

    ASSERT_TRUE(res.error == KernelError::None);
    ASSERT_NEAR(res.total_shape_area(), 32.0, kAreaTol);

    return true;
}

// 5. Regression guard: the intersection is unaffected by the shared edge, the
//    area stays 2 (the rectangle (2,3) - (4,4)).
TEST_CASE(Intersection_OppositeSharedEdge_AreaIs2) {
    const std::vector<Point2D> a = subject_square();
    const std::vector<Point2D> b = clip_l_shape();

    const PolyBoolResult res = polygon_boolean(a, b, PolygonBoolOp::Intersection);

    ASSERT_TRUE(res.error == KernelError::None);
    ASSERT_NEAR(res.total_shape_area(), 2.0, kAreaTol);

    return true;
}
