// NSCAD 2D CAD Kernel - Polygon Boolean Tolerance Tests
//
// The chain_loops chaining used two different tolerances: the
// edge matching used a 1e-4 snap distance while the loop closure used
// policy::AREA_EPS (1e-5, an area tolerance misused as a distance
// tolerance). A chain could therefore match an edge that it could never
// close, and the resulting loop was silently discarded. Both distances now
// use policy::GEOMETRIC_EPS (1e-6).
//
// These tests verify that the boolean operations stay exact on operands
// whose size varies over three orders of magnitude: the same overlapping
// square pair is evaluated at s = 1e-3, 1e-2 and 1. The absolute tolerance
// is scaled with the squared side length, because the shoelace sum of a
// rectangle grows with the squared size of its coordinates.
//
// Test geometry (counter-clockwise squares):
//     A = [0, s]    x [0, s]        area s^2
//     B = [0.5s, 1.5s] x [0.5s, 1.5s]  area s^2
//     intersection area = 0.25 s^2
//     union area        = 1.75 s^2
//     difference area   = 0.75 s^2
//     xor area          = 1.50 s^2
#include "test_framework.h"
#include "kernel.h"
#include "nscad/geometry.hpp"
#include "nscad/polygon_boolean.hpp"
#include <cmath>
#include <cstddef>
#include <vector>

using namespace nscad::kernel;

namespace {

// Counter-clockwise axis aligned square between the two corners.
std::vector<Point2D> sq(double x0, double y0, double x1, double y1) {
    return {{x0, y0}, {x1, y0}, {x1, y1}, {x0, y1}};
}

// Area tolerance for a given scale: relative to the squared side length.
double area_tol(double s) {
    return 1e-12 * s * s + 1e-18;
}

} // namespace

TEST_CASE(Bool_Tolerance_Scale_1e_3) {
    const double s = 1e-3;
    const std::vector<Point2D> a = sq(0.0, 0.0, s, s);
    const std::vector<Point2D> b = sq(0.5 * s, 0.5 * s, 1.5 * s, 1.5 * s);
    const double tol = area_tol(s);

    const PolyBoolResult u = polygon_boolean(a, b, PolygonBoolOp::Union);
    ASSERT_TRUE(u.error == KernelError::None);
    ASSERT_NEAR(u.total_shape_area(), 1.75 * s * s, tol);

    const PolyBoolResult i = polygon_boolean(a, b, PolygonBoolOp::Intersection);
    ASSERT_TRUE(i.error == KernelError::None);
    ASSERT_NEAR(i.total_shape_area(), 0.25 * s * s, tol);

    const PolyBoolResult d = polygon_boolean(a, b, PolygonBoolOp::Difference);
    ASSERT_TRUE(d.error == KernelError::None);
    ASSERT_NEAR(d.total_shape_area(), 0.75 * s * s, tol);

    const PolyBoolResult x = polygon_boolean(a, b, PolygonBoolOp::Xor);
    ASSERT_TRUE(x.error == KernelError::None);
    ASSERT_NEAR(x.total_shape_area(), 1.5 * s * s, tol);

    return true;
}

TEST_CASE(Bool_Tolerance_Scale_1e_2) {
    const double s = 1e-2;
    const std::vector<Point2D> a = sq(0.0, 0.0, s, s);
    const std::vector<Point2D> b = sq(0.5 * s, 0.5 * s, 1.5 * s, 1.5 * s);
    const double tol = area_tol(s);

    const PolyBoolResult u = polygon_boolean(a, b, PolygonBoolOp::Union);
    ASSERT_TRUE(u.error == KernelError::None);
    ASSERT_NEAR(u.total_shape_area(), 1.75 * s * s, tol);

    const PolyBoolResult i = polygon_boolean(a, b, PolygonBoolOp::Intersection);
    ASSERT_TRUE(i.error == KernelError::None);
    ASSERT_NEAR(i.total_shape_area(), 0.25 * s * s, tol);

    const PolyBoolResult d = polygon_boolean(a, b, PolygonBoolOp::Difference);
    ASSERT_TRUE(d.error == KernelError::None);
    ASSERT_NEAR(d.total_shape_area(), 0.75 * s * s, tol);

    const PolyBoolResult x = polygon_boolean(a, b, PolygonBoolOp::Xor);
    ASSERT_TRUE(x.error == KernelError::None);
    ASSERT_NEAR(x.total_shape_area(), 1.5 * s * s, tol);

    return true;
}

TEST_CASE(Bool_Tolerance_Scale_1) {
    const double s = 1.0;
    const std::vector<Point2D> a = sq(0.0, 0.0, s, s);
    const std::vector<Point2D> b = sq(0.5 * s, 0.5 * s, 1.5 * s, 1.5 * s);
    const double tol = area_tol(s);

    const PolyBoolResult u = polygon_boolean(a, b, PolygonBoolOp::Union);
    ASSERT_TRUE(u.error == KernelError::None);
    ASSERT_NEAR(u.total_shape_area(), 1.75 * s * s, tol);

    const PolyBoolResult i = polygon_boolean(a, b, PolygonBoolOp::Intersection);
    ASSERT_TRUE(i.error == KernelError::None);
    ASSERT_NEAR(i.total_shape_area(), 0.25 * s * s, tol);

    const PolyBoolResult d = polygon_boolean(a, b, PolygonBoolOp::Difference);
    ASSERT_TRUE(d.error == KernelError::None);
    ASSERT_NEAR(d.total_shape_area(), 0.75 * s * s, tol);

    const PolyBoolResult x = polygon_boolean(a, b, PolygonBoolOp::Xor);
    ASSERT_TRUE(x.error == KernelError::None);
    ASSERT_NEAR(x.total_shape_area(), 1.5 * s * s, tol);

    return true;
}
