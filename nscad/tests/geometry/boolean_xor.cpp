// NSCAD 2D CAD Kernel - Polygon Boolean Xor Shape Tests
//
// polygon_boolean() with PolygonBoolOp::Xor is computed as
// (A \ B) U (B \ A). The symmetric difference is the union of two regions
// with disjoint interiors, so the shapes of the two differences can simply
// be concatenated: the resulting shape list describes the symmetric
// difference exactly.
//
// Before the fix, only the boundary loops (PolyBoolResult::polygons) of the
// two differences were collected, while PolyBoolResult::shapes stayed empty.
// The visible effect was that PolyBoolResult::total_shape_area() reported 0
// for a Xor even when the boundary loops described a non-empty region, so a
// caller measuring the resulting material saw all of the symmetric
// difference disappear.
//
// Test geometry: two overlapping squares
//     A = (0,0) - (10,10)   area 100
//     B = (5,5) - (15,15)   area 100
// The overlap is the square (5,5) - (10,10) with area 25, so the symmetric
// difference has area 100 + 100 - 2 * 25 = 150.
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

// Square A of the overlapping pair: (0,0) - (10,10), area 100.
std::vector<Point2D> square_a() {
    return {{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}};
}

// Square B of the overlapping pair: (5,5) - (15,15), area 100.
std::vector<Point2D> square_b() {
    return {{5.0, 5.0}, {15.0, 5.0}, {15.0, 15.0}, {5.0, 15.0}};
}

// Small square far away from square_a: (5,5) - (7,7), area 4.
std::vector<Point2D> small_square() {
    return {{5.0, 5.0}, {7.0, 5.0}, {7.0, 7.0}, {5.0, 7.0}};
}

// Unit square at the origin: (0,0) - (1,1), area 1.
std::vector<Point2D> unit_square() {
    return {{0.0, 0.0}, {1.0, 0.0}, {1.0, 1.0}, {0.0, 1.0}};
}

} // namespace

// 1. Two overlapping squares: the symmetric difference keeps the material
//    of both squares outside the overlap, so the total shape area is
//    100 + 100 - 2 * 25 = 150.
TEST_CASE(Xor_OverlappingSquares_ShapeArea) {
    const std::vector<Point2D> a = square_a();
    const std::vector<Point2D> b = square_b();

    const PolyBoolResult res = polygon_boolean(a, b, PolygonBoolOp::Xor);

    ASSERT_TRUE(res.error == KernelError::None);
    ASSERT_NEAR(res.total_shape_area(), 150.0, kAreaTol);

    return true;
}

// 2. Two disjoint squares: the symmetric difference is both squares, so
//    the shape list holds one shape per operand and the total area is
//    1 + 4 = 5.
TEST_CASE(Xor_DisjointSquares_ShapeArea) {
    const std::vector<Point2D> a = unit_square();
    const std::vector<Point2D> b = small_square();

    const PolyBoolResult res = polygon_boolean(a, b, PolygonBoolOp::Xor);

    ASSERT_TRUE(res.error == KernelError::None);
    ASSERT_EQ(res.shapes.size(), std::size_t{2});
    ASSERT_NEAR(res.total_shape_area(), 5.0, kAreaTol);

    return true;
}

// 3. Cross-check against the set identity
//    A xor B = (A union B) - (A intersect B):
//    the Xor shape area equals the Union shape area minus the
//    Intersection shape area.
TEST_CASE(Xor_EqualsUnionMinusIntersection) {
    const std::vector<Point2D> a = square_a();
    const std::vector<Point2D> b = square_b();

    const PolyBoolResult xor_res = polygon_boolean(a, b, PolygonBoolOp::Xor);
    const PolyBoolResult union_res = polygon_boolean(a, b, PolygonBoolOp::Union);
    const PolyBoolResult inter_res = polygon_boolean(a, b, PolygonBoolOp::Intersection);

    ASSERT_TRUE(xor_res.error == KernelError::None);
    ASSERT_TRUE(union_res.error == KernelError::None);
    ASSERT_TRUE(inter_res.error == KernelError::None);

    ASSERT_NEAR(xor_res.total_shape_area(),
                union_res.total_shape_area() - inter_res.total_shape_area(),
                kAreaTol);

    return true;
}
