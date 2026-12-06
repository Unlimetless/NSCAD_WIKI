// NSCAD 2D CAD Kernel - Polygon Boolean Hole Tests
//
// Root cause: chain_loops() normalized every traced loop to
// counter-clockwise orientation. That normalization destroyed the only
// orientation signal the boolean algorithm had: the edge selection keeps
// every selected edge on the side where the resulting material lies, so an
// outer boundary is traced counter-clockwise and a hole is traced clockwise.
// After the normalization every loop had a positive signed area, every loop
// landed in the outer class, and each hole became an extra solid shape whose
// area was added instead of subtracted.
//
// The visible effect was that a union with an enclosed hole reported the hole
// area as material: the total area was larger than the true union area and
// the result carried several solid shapes instead of one shape with a hole.
//
// chain_loops() now keeps the loop exactly as it was traced, so the sign of
// the signed area classifies a loop as an outer boundary (positive) or as a
// hole (negative), and the hole is attached to the smallest outer loop that
// contains it.
//
// Test geometry for the union case:
//     A = U shape {(0,0),(10,0),(10,10),(7,10),(7,3),(3,3),(3,10),(0,10)}
//         area 72
//     B = bar {(-1,8),(11,8),(11,12),(-1,12)}
//         area 48
// The overlap of A and B is the two legs of the U above y = 8, with area 12,
// so the union has area 72 + 48 - 12 = 108. The bar closes the mouth of the
// U between y = 8 and y = 10, so the union has exactly one hole: the
// rectangle (3,3) - (7,8) with area 20.
//
// The area comparisons use a tolerance of 1e-9: the shoelace sums of the
// individual rectangles are exact in IEEE 754 double arithmetic, so any
// larger deviation would indicate a genuine geometric error.
#include "test_framework.h"
#include "kernel.h"
#include "nscad/geometry.hpp"
#include "nscad/polygon_boolean.hpp"
#include "internal/polygon_boolean_internal.hpp"
#include <cmath>
#include <cstddef>
#include <vector>

using namespace nscad::kernel;

namespace {

// Area tolerance for the double comparisons (no exact float comparison).
constexpr double kAreaTol = 1e-9;

// U shape: the outer boundary (0,0) - (10,10) with a notch cut out of the
// top between x = 3 and x = 7, down to y = 3. Area 72.
std::vector<Point2D> u_shape() {
    return {{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {7.0, 10.0},
            {7.0, 3.0},  {3.0, 3.0},  {3.0, 10.0}, {0.0, 10.0}};
}

// Bar across the top of the U shape: (-1,8) - (11,12). Area 48.
std::vector<Point2D> bar() {
    return {{-1.0, 8.0}, {11.0, 8.0}, {11.0, 12.0}, {-1.0, 12.0}};
}

} // namespace

// 1. The union of the U shape and the bar closes the notch: the result is a
//    single shape with exactly one hole, and the material area is 108
//    (72 + 48 - 12) instead of the hole being counted as solid material.
TEST_CASE(Union_ClosesHole_AreaAndHole) {
    const std::vector<Point2D> a = u_shape();
    const std::vector<Point2D> b = bar();

    const PolyBoolResult res = polygon_boolean(a, b, PolygonBoolOp::Union);

    ASSERT_TRUE(res.error == KernelError::None);
    ASSERT_EQ(res.shapes.size(), std::size_t{1});
    ASSERT_EQ(res.shapes[0].holes.size(), std::size_t{1});

    // The hole is subtracted from the outer boundary, not added to it.
    ASSERT_NEAR(res.total_shape_area(), 108.0, kAreaTol);
    ASSERT_NEAR(res.shapes[0].holes[0].area(), 20.0, kAreaTol);

    return true;
}

// 2. The winding convention of the result: the outer boundary is
//    counter-clockwise and the hole is clockwise. This is the orientation
//    that chain_loops() used to destroy by normalizing every loop to CCW.
TEST_CASE(Union_HoleIsClockwise) {
    const std::vector<Point2D> a = u_shape();
    const std::vector<Point2D> b = bar();

    const PolyBoolResult res = polygon_boolean(a, b, PolygonBoolOp::Union);

    ASSERT_TRUE(res.error == KernelError::None);
    ASSERT_EQ(res.shapes.size(), std::size_t{1});
    ASSERT_EQ(res.shapes[0].holes.size(), std::size_t{1});

    const double hole_area = Geometry::signed_area(res.shapes[0].holes[0].vertices);
    const double outer_area = Geometry::signed_area(res.shapes[0].outer.vertices);

    ASSERT_TRUE(hole_area < 0.0);
    ASSERT_TRUE(outer_area > 0.0);

    return true;
}

// 3. The boundary loop list holds every outer boundary first, followed by
//    every hole boundary: one counter-clockwise outer loop and one clockwise
//    hole loop.
TEST_CASE(Union_PolygonsIncludeHoleLoop) {
    const std::vector<Point2D> a = u_shape();
    const std::vector<Point2D> b = bar();

    const PolyBoolResult res = polygon_boolean(a, b, PolygonBoolOp::Union);

    ASSERT_TRUE(res.error == KernelError::None);
    ASSERT_EQ(res.polygons.size(), std::size_t{2});

    ASSERT_TRUE(Geometry::signed_area(res.polygons[0]) > 0.0);
    ASSERT_TRUE(Geometry::signed_area(res.polygons[1]) < 0.0);

    return true;
}

// 4. chain_loops() keeps the traced orientation: a clockwise square stays
//    clockwise instead of being normalized to counter-clockwise.
TEST_CASE(ChainLoops_KeepsClockwiseLoop) {
    std::vector<internal::Edge> edges;
    edges.push_back(internal::Edge{Point2D{0.0, 0.0},  Point2D{0.0, 10.0}});
    edges.push_back(internal::Edge{Point2D{0.0, 10.0}, Point2D{10.0, 10.0}});
    edges.push_back(internal::Edge{Point2D{10.0, 10.0}, Point2D{10.0, 0.0}});
    edges.push_back(internal::Edge{Point2D{10.0, 0.0}, Point2D{0.0, 0.0}});

    const std::vector<std::vector<Point2D>> loops = internal::chain_loops(edges);

    ASSERT_EQ(loops.size(), std::size_t{1});
    ASSERT_NEAR(Geometry::signed_area(loops[0]), -100.0, kAreaTol);

    return true;
}

// 5. A clip polygon fully inside the subject becomes a clockwise hole of the
//    subject in a difference: one shape with one hole, material area
//    100 - 16 = 84, and two boundary loops.
TEST_CASE(Difference_EnclosedHoleIsClockwise) {
    const std::vector<Point2D> subject = {
        {0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}};
    const std::vector<Point2D> clip = {
        {3.0, 3.0}, {7.0, 3.0}, {7.0, 7.0}, {3.0, 7.0}};

    const PolyBoolResult res = polygon_boolean(subject, clip, PolygonBoolOp::Difference);

    ASSERT_TRUE(res.error == KernelError::None);
    ASSERT_EQ(res.shapes.size(), std::size_t{1});
    ASSERT_EQ(res.shapes[0].holes.size(), std::size_t{1});
    ASSERT_TRUE(Geometry::signed_area(res.shapes[0].holes[0].vertices) < 0.0);

    ASSERT_NEAR(res.total_shape_area(), 84.0, kAreaTol);
    ASSERT_EQ(res.polygons.size(), std::size_t{2});

    return true;
}
