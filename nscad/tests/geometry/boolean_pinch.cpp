// NSCAD 2D CAD Kernel - Polygon Boolean Pinch Tests
//
// These are REGRESSION TESTS. They pin down the correct behaviour of the
// pinch-vertex case in the polygon boolean operations: when two result loops
// touch each other at a single vertex, the result must consist of two
// separate simple loops, never one figure-eight loop.
//
// Root cause of the original defect: chain_loops
// (src/internal/polygon_boolean_internal.hpp) picked the first / nearest
// unused edge that started within policy::GEOMETRIC_EPS of the current chain
// point. At a pinch vertex, where two result loops touch, that joined the two
// loops into one figure-eight loop, so the result was not simple.
//
// Current status: the present chain_loops already produces the expected
// results for all three test geometries below, so these tests pass and they
// guard that behaviour against regressions.
//
// Open item: the general rule that decides which edge to take at a pinch
// vertex is order dependent (it depends on the order in which the edges
// happen to be produced). The general, order independent choice is scheduled
// for the exact overlay in a later review. Until then these tests pin the behaviour that
// is known to be correct.
//
// Test geometry:
//     Pinch_Union_TwoSquaresAtCorner: A = [0,1]^2, B = [1,2]^2 (one shared
//         corner at (1,1)); the union is two separate squares.
//     Pinch_Xor_TwoSquaresAtCorner: same A and B; the xor is two separate
//         squares.
//     Pinch_Difference_TwoNotches: A = [0,2]^2, B = diamond
//         {(0,1),(1,0),(2,1),(1,2)} whose corners touch A's edge midpoints;
//         the difference is the four corner triangles of A.
#include "test_framework.h"
#include "kernel.h"
#include "nscad/geometry.hpp"
#include "nscad/polygon_boolean.hpp"
#include <cmath>
#include <cstddef>
#include <vector>

using namespace nscad::kernel;

namespace {

// Counter-clockwise axis aligned square.
std::vector<Point2D> sq(double x0, double y0, double x1, double y1) {
    return {{x0, y0}, {x1, y0}, {x1, y1}, {x0, y1}};
}

// Absolute area tolerance for the unit scale shapes used here.
constexpr double kAreaTol = 1e-12;

} // namespace

TEST_CASE(Pinch_Union_TwoSquaresAtCorner) {
    const std::vector<Point2D> a = sq(0.0, 0.0, 1.0, 1.0);
    const std::vector<Point2D> b = sq(1.0, 1.0, 2.0, 2.0);

    const PolyBoolResult u = polygon_boolean(a, b, PolygonBoolOp::Union);
    ASSERT_TRUE(u.error == KernelError::None);
    ASSERT_EQ(u.shapes.size(), std::size_t{2});
    for (const auto& s : u.shapes) {
        ASSERT_NEAR(s.outer.area(), 1.0, kAreaTol);
        ASSERT_TRUE(Polygon2D(s.outer.vertices).is_simple());
    }

    return true;
}

TEST_CASE(Pinch_Xor_TwoSquaresAtCorner) {
    const std::vector<Point2D> a = sq(0.0, 0.0, 1.0, 1.0);
    const std::vector<Point2D> b = sq(1.0, 1.0, 2.0, 2.0);

    const PolyBoolResult x = polygon_boolean(a, b, PolygonBoolOp::Xor);
    ASSERT_TRUE(x.error == KernelError::None);
    ASSERT_EQ(x.shapes.size(), std::size_t{2});
    ASSERT_NEAR(x.total_shape_area(), 2.0, kAreaTol);
    for (const auto& s : x.shapes) {
        ASSERT_TRUE(Polygon2D(s.outer.vertices).is_simple());
    }

    return true;
}

TEST_CASE(Pinch_Difference_TwoNotches) {
    const std::vector<Point2D> a = sq(0.0, 0.0, 2.0, 2.0);
    const std::vector<Point2D> b = {{0.0, 1.0}, {1.0, 0.0}, {2.0, 1.0}, {1.0, 2.0}};

    const PolyBoolResult d = polygon_boolean(a, b, PolygonBoolOp::Difference);
    ASSERT_TRUE(d.error == KernelError::None);
    ASSERT_NEAR(d.total_shape_area(), 2.0, kAreaTol);
    for (const auto& s : d.shapes) {
        ASSERT_TRUE(Polygon2D(s.outer.vertices).is_simple());
    }

    return true;
}
