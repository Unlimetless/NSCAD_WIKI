// Near-tolerance boolean of concave orthogonal polygons.
//
// A gap or overlap of 0.5 * GEOMETRIC_EPS is touching: one union region,
// empty intersection, and the subject difference keeps its area. The union
// area may include an unresolved sliver, so the comparison allows
// contact_length * GEOMETRIC_EPS, which is larger than that sliver and far
// smaller than a wrong region (the smallest area step in these cases is 1).
//
// A gap of 2 * GEOMETRIC_EPS is a real separation: two union pieces, areas
// add, intersection empty.
//
// Translated copies use a relative tolerance of 1e-6. The shifts (1e6, 1e6)
// and (-5e6, 3e6) are integer and inside MAX_COORDINATE, and those integers
// are exactly representable (the significand of 5e6 = 5 * 10^6 fits in 53
// bits). Shoelace products of the translated vertices are exact integers
// before they cancel back to the polygon extent. 1e-6 relative sits well
// above one ulp of a 2.5e13 product after that cancellation, and it still
// rejects an area that is off by 1.
#include "test_framework.h"
#include "kernel.h"
#include "nscad/precision.hpp"
#include "geometry/concave_ortho_shapes.h"

using namespace nscad::kernel;
using namespace nscad::test::ortho;

namespace {

constexpr double kRel = 1e-6;

bool union_near(const std::vector<Point2D>& subject, const std::vector<Point2D>& clip,
                double area, double tol, std::size_t shapes) {
    const PolyBoolResult result = polygon_boolean(subject, clip, PolygonBoolOp::Union);
    ASSERT_EQ(result.error, KernelError::None);
    ASSERT_EQ(result.shapes.size(), shapes);
    ASSERT_EQ(hole_count(result), std::size_t{0});
    ASSERT_NEAR(result.total_shape_area(), area, tol);
    return true;
}

} // namespace

TEST_CASE(ConcaveOrtho_Near_LGapHalfEps_UnionOneRegion) {
    // Partial bottom edge, gap 0.5*eps, contact length 4. Touching union area 28.
    const double e = policy::GEOMETRIC_EPS;
    const auto clip = rect(1.0, -2.0 - 0.5 * e, 5.0, -0.5 * e);
    return union_near(l_ccw(), clip, 28.0, 4.0 * e, 1);
}

TEST_CASE(ConcaveOrtho_Near_LGapHalfEps_IntersectionEmpty) {
    // The same gap is not an overlap. Empty intersection, error None.
    const double e = policy::GEOMETRIC_EPS;
    const auto clip = rect(1.0, -2.0 - 0.5 * e, 5.0, -0.5 * e);
    return expect_op(l_ccw(), clip, PolygonBoolOp::Intersection, 0.0, 0, 0, 0);
}

TEST_CASE(ConcaveOrtho_Near_LGapHalfEps_DifferenceKeepsSubject) {
    // Touching difference leaves the L, area 20.
    const double e = policy::GEOMETRIC_EPS;
    const auto clip = rect(1.0, -2.0 - 0.5 * e, 5.0, -0.5 * e);
    const PolyBoolResult result = polygon_boolean(l_ccw(), clip, PolygonBoolOp::Difference);
    ASSERT_EQ(result.error, KernelError::None);
    ASSERT_EQ(result.shapes.size(), std::size_t{1});
    ASSERT_NEAR(result.total_shape_area(), 20.0, kAreaTol);
    return true;
}

TEST_CASE(ConcaveOrtho_Near_LGap2Eps_TwoPieces) {
    // Gap 2*eps is separate. Union area 20 + 8 = 28, two pieces, empty intersection.
    const double e = policy::GEOMETRIC_EPS;
    const auto clip = rect(1.0, -2.0 - 2.0 * e, 5.0, -2.0 * e);
    if (!union_near(l_ccw(), clip, 28.0, kAreaTol, 2)) {
        return false;
    }
    return expect_op(l_ccw(), clip, PolygonBoolOp::Intersection, 0.0, 0, 0, 0);
}

TEST_CASE(ConcaveOrtho_Near_UGapHalfEps_UnionOneRegion) {
    // Full bottom edge, gap 0.5*eps, contact length 10. Touching union area 112.
    const double e = policy::GEOMETRIC_EPS;
    const auto clip = translated(rect(0.0, -4.0, 10.0, 0.0), 0.0, -0.5 * e);
    return union_near(u_ccw(), clip, 112.0, 10.0 * e, 1);
}

TEST_CASE(ConcaveOrtho_Near_UGap2Eps_TwoPieces) {
    // Gap 2*eps. Union area 72 + 40 = 112, two pieces.
    const double e = policy::GEOMETRIC_EPS;
    const auto clip = translated(rect(0.0, -4.0, 10.0, 0.0), 0.0, -2.0 * e);
    return union_near(u_ccw(), clip, 112.0, kAreaTol, 2);
}

TEST_CASE(ConcaveOrtho_Near_TGapHalfEps_UnionOneRegion) {
    // Stem bottom, gap 0.5*eps, contact length 2. Touching union area 26.
    const double e = policy::GEOMETRIC_EPS;
    const auto clip = translated(rect(2.0, -3.0, 4.0, 0.0), 0.0, -0.5 * e);
    return union_near(t_ccw(), clip, 26.0, 2.0 * e, 1);
}

TEST_CASE(ConcaveOrtho_Near_TGap2Eps_TwoPieces) {
    // Gap 2*eps. Union area 20 + 6 = 26, two pieces.
    const double e = policy::GEOMETRIC_EPS;
    const auto clip = translated(rect(2.0, -3.0, 4.0, 0.0), 0.0, -2.0 * e);
    return union_near(t_ccw(), clip, 26.0, kAreaTol, 2);
}

TEST_CASE(ConcaveOrtho_Near_LOverlapHalfEps_BehavesAsTouching) {
    // Overlap height 0.5*eps on x=1..5. Treated as touching: intersection empty,
    // union area 24 within contact_length * eps.
    const double e = policy::GEOMETRIC_EPS;
    const auto clip = rect(1.0, -1.0, 5.0, 0.5 * e);
    if (!expect_op(l_ccw(), clip, PolygonBoolOp::Intersection, 0.0, 0, 0, 0)) {
        return false;
    }
    return union_near(l_ccw(), clip, 24.0, 4.0 * e, 1);
}

TEST_CASE(ConcaveOrtho_Near_LOverlap2Eps_UnionArea24) {
    // Overlap height 2*eps, width 4, is inside the L, so the union area is
    // 20 + 4 = 24. One region.
    const double e = policy::GEOMETRIC_EPS;
    const auto clip = rect(1.0, -1.0, 5.0, 2.0 * e);
    return union_near(l_ccw(), clip, 24.0, kAreaTol, 1);
}

TEST_CASE(ConcaveOrtho_Near_Translated1e6_LAndUAndT) {
    // Same local areas after a (1e6, 1e6) move. Relative tolerance 1e-6.
    const auto shift = Point2D{1.0e6, 1.0e6};
    const auto l = translated(l_ccw(), shift.x, shift.y);
    const auto l_clip = translated(rect(1.0, 1.0, 4.0, 4.0), shift.x, shift.y);
    const auto l_res = polygon_boolean(l, l_clip, PolygonBoolOp::Intersection);
    ASSERT_EQ(l_res.error, KernelError::None);
    ASSERT_NEAR(l_res.total_shape_area(), 5.0, kRel * 5.0);

    const auto u = translated(u_ccw(), shift.x, shift.y);
    const auto u_clip = translated(rect(0.0, -4.0, 10.0, 0.0), shift.x, shift.y);
    const auto u_res = polygon_boolean(u, u_clip, PolygonBoolOp::Union);
    ASSERT_EQ(u_res.error, KernelError::None);
    ASSERT_NEAR(u_res.total_shape_area(), 112.0, kRel * 112.0);

    const auto t = translated(t_ccw(), shift.x, shift.y);
    const auto t_clip = translated(rect(2.0, -3.0, 4.0, 0.0), shift.x, shift.y);
    const auto t_res = polygon_boolean(t, t_clip, PolygonBoolOp::Union);
    ASSERT_EQ(t_res.error, KernelError::None);
    ASSERT_NEAR(t_res.total_shape_area(), 26.0, kRel * 26.0);
    return true;
}

TEST_CASE(ConcaveOrtho_Near_Translated5e6_LAndUAndT) {
    // Same local areas after (-5e6, 3e6). Relative tolerance 1e-6.
    const double dx = -5.0e6;
    const double dy = 3.0e6;
    const auto l_res = polygon_boolean(translated(l_ccw(), dx, dy),
                                       translated(rect(1.0, 1.0, 4.0, 4.0), dx, dy),
                                       PolygonBoolOp::Intersection);
    ASSERT_EQ(l_res.error, KernelError::None);
    ASSERT_NEAR(l_res.total_shape_area(), 5.0, kRel * 5.0);

    const auto u_res = polygon_boolean(translated(u_ccw(), dx, dy),
                                       translated(rect(0.0, -4.0, 10.0, 0.0), dx, dy),
                                       PolygonBoolOp::Union);
    ASSERT_EQ(u_res.error, KernelError::None);
    ASSERT_NEAR(u_res.total_shape_area(), 112.0, kRel * 112.0);

    const auto moved_t = translated(translated(t_ccw(), 2.0, 4.0), dx, dy);
    const auto hole = polygon_boolean(translated(u_ccw(), dx, dy), moved_t, PolygonBoolOp::Union);
    ASSERT_EQ(hole.error, KernelError::None);
    ASSERT_EQ(hole_count(hole), std::size_t{1});
    ASSERT_NEAR(hole.total_shape_area(), 88.0, kRel * 88.0);
    return true;
}
