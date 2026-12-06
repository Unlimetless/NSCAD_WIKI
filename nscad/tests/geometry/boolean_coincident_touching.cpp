// NSCAD 2D CAD Kernel - Polygon Boolean Coincident/Touching Tests
//
// Root cause: polygon_boolean() classified whole operands with two
// vertex based shortcuts before it selected the edges:
//   (1) the shortcut block "if (s_edges.size() == S.size() &&
//       c_edges.size() == C.size())", which decided between "disjoint",
//       "S inside C" and "C inside S" from the flags any_s_in_c /
//       any_c_in_s ("some vertex of S lies STRICTLY inside C"), and
//   (2) the fallback "if (loops.empty()) { // Enclosure check ... }" after
//       chain_loops(), which applied the same flags.
// For coincident or merely touching operands every vertex lies ON the
// boundary of the other operand, so neither flag can ever become true. Two
// identical squares were therefore classified as DISJOINT: the union
// reported area 8 (two squares of area 4) and the intersection reported
// area 0. The fallback additionally stored the Difference hole
// counter-clockwise, which violates the Region convention (outer boundary
// CCW, holes CW).
//
// Fix: both paths are removed. The per-edge selection that follows already
// handles every relation of the two operands correctly: every edge is
// classified by the position of its midpoint relative to the other operand
// (inside / on the boundary / outside) and the shared-boundary case is
// resolved by the direction of the matching edge of the other operand (same
// direction versus opposite direction). If the selected edges form no loop,
// the result is empty.
//
// Test geometry (all squares are counter-clockwise, area = side * side):
//     A = sq(0,0,2,2)    area 4    identical pair
//     B = sq(2,0,4,2)    area 4    shared edge with A (touching at x = 2)
//     C = sq(0,0,1,1)    area 1    disjoint from D
//     D = sq(5,5,7,7)    area 4
//     E = sq(0,0,10,10)  area 100  contains F
//     F = sq(3,3,7,7)    area 16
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

// Counter-clockwise axis aligned square between the two corners.
std::vector<Point2D> sq(double x0, double y0, double x1, double y1) {
    return {{x0, y0}, {x1, y0}, {x1, y1}, {x0, y1}};
}

} // namespace

// 1. The union of two identical squares is the square itself: one shape with
//    area 4. Before the fix the operands were classified as disjoint and the
//    union reported two shapes with area 8.
TEST_CASE(Identical_Union_Is4) {
    const std::vector<Point2D> a = sq(0.0, 0.0, 2.0, 2.0);
    const std::vector<Point2D> b = sq(0.0, 0.0, 2.0, 2.0);

    const PolyBoolResult res = polygon_boolean(a, b, PolygonBoolOp::Union);

    ASSERT_TRUE(res.error == KernelError::None);
    ASSERT_EQ(res.shapes.size(), std::size_t{1});
    ASSERT_NEAR(res.total_shape_area(), 4.0, kAreaTol);

    return true;
}

// 2. The intersection of two identical squares is the square itself: one
//    shape with area 4. Before the fix the intersection was empty.
TEST_CASE(Identical_Intersection_Is4) {
    const std::vector<Point2D> a = sq(0.0, 0.0, 2.0, 2.0);
    const std::vector<Point2D> b = sq(0.0, 0.0, 2.0, 2.0);

    const PolyBoolResult res = polygon_boolean(a, b, PolygonBoolOp::Intersection);

    ASSERT_TRUE(res.error == KernelError::None);
    ASSERT_EQ(res.shapes.size(), std::size_t{1});
    ASSERT_NEAR(res.total_shape_area(), 4.0, kAreaTol);

    return true;
}

// 3. The difference of two identical squares is empty: no shape, no area and
//    no error (the input was valid, the geometric result is empty).
TEST_CASE(Identical_Difference_IsEmpty) {
    const std::vector<Point2D> a = sq(0.0, 0.0, 2.0, 2.0);
    const std::vector<Point2D> b = sq(0.0, 0.0, 2.0, 2.0);

    const PolyBoolResult res = polygon_boolean(a, b, PolygonBoolOp::Difference);

    ASSERT_TRUE(res.error == KernelError::None);
    ASSERT_TRUE(res.shapes.empty());
    ASSERT_NEAR(res.total_shape_area(), 0.0, kAreaTol);

    return true;
}

// 4. The symmetric difference of two identical squares is empty as well.
TEST_CASE(Identical_Xor_IsEmpty) {
    const std::vector<Point2D> a = sq(0.0, 0.0, 2.0, 2.0);
    const std::vector<Point2D> b = sq(0.0, 0.0, 2.0, 2.0);

    const PolyBoolResult res = polygon_boolean(a, b, PolygonBoolOp::Xor);

    ASSERT_TRUE(res.error == KernelError::None);
    ASSERT_NEAR(res.total_shape_area(), 0.0, kAreaTol);

    return true;
}

// 5. Two squares that touch on a shared edge form a single rectangle in the
//    union: one shape with area 8. Before the fix the touching operands were
//    classified as disjoint and the union reported two shapes.
TEST_CASE(SharedSegment_Union_IsOneShape8) {
    const std::vector<Point2D> a = sq(0.0, 0.0, 2.0, 2.0);
    const std::vector<Point2D> b = sq(2.0, 0.0, 4.0, 2.0);

    const PolyBoolResult res = polygon_boolean(a, b, PolygonBoolOp::Union);

    ASSERT_TRUE(res.error == KernelError::None);
    ASSERT_EQ(res.shapes.size(), std::size_t{1});
    ASSERT_NEAR(res.total_shape_area(), 8.0, kAreaTol);

    return true;
}

// 6. Two squares that touch on a shared edge have an empty intersection: the
//    shared edge carries no area.
TEST_CASE(SharedSegment_Intersection_IsEmpty) {
    const std::vector<Point2D> a = sq(0.0, 0.0, 2.0, 2.0);
    const std::vector<Point2D> b = sq(2.0, 0.0, 4.0, 2.0);

    const PolyBoolResult res = polygon_boolean(a, b, PolygonBoolOp::Intersection);

    ASSERT_TRUE(res.error == KernelError::None);
    ASSERT_NEAR(res.total_shape_area(), 0.0, kAreaTol);

    return true;
}

// 7. The difference of two squares that touch on a shared edge is the
//    subject square itself: area 4.
TEST_CASE(SharedSegment_Difference_Is4) {
    const std::vector<Point2D> a = sq(0.0, 0.0, 2.0, 2.0);
    const std::vector<Point2D> b = sq(2.0, 0.0, 4.0, 2.0);

    const PolyBoolResult res = polygon_boolean(a, b, PolygonBoolOp::Difference);

    ASSERT_TRUE(res.error == KernelError::None);
    ASSERT_NEAR(res.total_shape_area(), 4.0, kAreaTol);

    return true;
}

// 8. Two disjoint squares stay two shapes in the union: area 1 + 4 = 5.
TEST_CASE(Disjoint_Union_TwoShapes5) {
    const std::vector<Point2D> a = sq(0.0, 0.0, 1.0, 1.0);
    const std::vector<Point2D> b = sq(5.0, 5.0, 7.0, 7.0);

    const PolyBoolResult res = polygon_boolean(a, b, PolygonBoolOp::Union);

    ASSERT_TRUE(res.error == KernelError::None);
    ASSERT_EQ(res.shapes.size(), std::size_t{2});
    ASSERT_NEAR(res.total_shape_area(), 5.0, kAreaTol);

    return true;
}

// 9. A clip square fully inside the subject becomes a clockwise hole of the
//    subject in a difference: one shape with one hole, material area
//    100 - 16 = 84. The hole must be clockwise (Region convention).
TEST_CASE(Nested_Difference_HoleClockwise) {
    const std::vector<Point2D> a = sq(0.0, 0.0, 10.0, 10.0);
    const std::vector<Point2D> b = sq(3.0, 3.0, 7.0, 7.0);

    const PolyBoolResult res = polygon_boolean(a, b, PolygonBoolOp::Difference);

    ASSERT_TRUE(res.error == KernelError::None);
    ASSERT_EQ(res.shapes.size(), std::size_t{1});
    ASSERT_EQ(res.shapes[0].holes.size(), std::size_t{1});
    ASSERT_TRUE(Geometry::signed_area(res.shapes[0].holes[0].vertices) < 0.0);
    ASSERT_NEAR(res.total_shape_area(), 84.0, kAreaTol);

    return true;
}

// 10. The union of a square with a square fully inside it is the outer
//     square: one shape with area 100.
TEST_CASE(Nested_Union_Is100) {
    const std::vector<Point2D> a = sq(0.0, 0.0, 10.0, 10.0);
    const std::vector<Point2D> b = sq(3.0, 3.0, 7.0, 7.0);

    const PolyBoolResult res = polygon_boolean(a, b, PolygonBoolOp::Union);

    ASSERT_TRUE(res.error == KernelError::None);
    ASSERT_EQ(res.shapes.size(), std::size_t{1});
    ASSERT_NEAR(res.total_shape_area(), 100.0, kAreaTol);

    return true;
}

// 11. The intersection of a square with a square fully inside it is the inner
//     square: one shape with area 16.
TEST_CASE(Nested_Intersection_Is16) {
    const std::vector<Point2D> a = sq(0.0, 0.0, 10.0, 10.0);
    const std::vector<Point2D> b = sq(3.0, 3.0, 7.0, 7.0);

    const PolyBoolResult res = polygon_boolean(a, b, PolygonBoolOp::Intersection);

    ASSERT_TRUE(res.error == KernelError::None);
    ASSERT_EQ(res.shapes.size(), std::size_t{1});
    ASSERT_NEAR(res.total_shape_area(), 16.0, kAreaTol);

    return true;
}

