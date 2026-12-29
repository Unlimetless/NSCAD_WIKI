// B1/B2 coincidence-predicate regressions.
//
// B1: one length-based coincident() for split, point_in_poly, and chain
// join; each meeting is one Point2D on both partner edges.
// B2: the end window is a length (distance to the endpoint), not the
// dimensionless GEOMETRIC_TOLERANCE parameter window that admitted
// L*eps past an edge end.
//
// R1/R2/R3 and the channel Difference must succeed at shifts 0, 1e6,
// and 9.99e7. Coincidence is decided on the stored doubles, so a gap
// that rounds to either side of GEOMETRIC_EPS after the shift changes
// the result by at most GEOMETRIC_EPS times the length involved. Each
// expected area is derived in the test from the stored gaps and is the
// exact shoelace area of the routed rings (16-ulp window).
#include "test_framework.h"
#include "kernel.h"
#include "nscad/precision.hpp"

#include <cmath>
#include <limits>
#include <utility>
#include <vector>

using namespace nscad::kernel;

namespace {

bool area_matches(double got, double exact) {
    const double scale = std::max(std::abs(got), std::abs(exact));
    const double ulp = std::nextafter(scale, std::numeric_limits<double>::infinity()) - scale;
    return std::abs(got - exact) <= ulp * 16.0;
}

void translate(std::vector<Point2D>& poly, double shift) {
    for (Point2D& v : poly) {
        v.x += shift;
        v.y += shift;
    }
}

bool expect_op(const std::vector<Point2D>& a0, const std::vector<Point2D>& b0,
               PolygonBoolOp op, double shift, std::size_t shapes, double area) {
    auto a = a0;
    auto b = b0;
    translate(a, shift);
    translate(b, shift);
    const auto result = polygon_boolean(a, b, op);
    if (result.error != KernelError::None) {
        return false;
    }
    if (result.shapes.size() != shapes) {
        return false;
    }
    return area_matches(result.total_shape_area(), area);
}

double perimeter(const std::vector<Point2D>& poly) {
    double sum = 0.0;
    for (std::size_t i = 0; i < poly.size(); ++i) {
        sum += (poly[(i + 1) % poly.size()] - poly[i]).length();
    }
    return sum;
}

// The operation succeeds, every output ring validates, and the area is
// the exact area of the stored inputs within GEOMETRIC_EPS times the sum
// of the input perimeters (vertices move by at most GEOMETRIC_EPS).
bool expect_within_eps(const std::vector<Point2D>& a0, const std::vector<Point2D>& b0,
                       PolygonBoolOp op, double shift, double exact) {
    auto a = a0;
    auto b = b0;
    translate(a, shift);
    translate(b, shift);
    const auto result = polygon_boolean(a, b, op);
    if (result.error != KernelError::None) {
        return false;
    }
    for (const auto& ring : result.polygons) {
        if (Polygon2D(ring).validate() != KernelError::None) {
            return false;
        }
    }
    const double tol = policy::GEOMETRIC_EPS * (perimeter(a0) + perimeter(b0));
    return std::abs(result.total_shape_area() - exact) <= tol;
}

} // namespace

TEST_CASE(Boolean_R1_NearEpsTie_AllOpsAtThreeOrigins) {
    // Inconsistent interior_along / point_in_poly / chain join near 1e-6
    // used to disagree: one edge split, its partner did not.
    // Stored gaps of B's bottom (-1e-6) and top (2.500001) edges to A:
    //   shift 0:    1e-6 (bottom, on A)    1.0000000000287557e-6 (top)
    //   shift 1e6:  1.0000076e-6 on both sides
    //   shift 9.99e7: 0.998e-6 on both sides
    // A gap within GEOMETRIC_EPS puts B's vertices on A's edge; a larger
    // gap is a strip of width gap over B's span 0.875. Union area is
    // 3.125 + 0.875*(sum of the gaps above GEOMETRIC_EPS). Intersection
    // and Difference never meet the strips. The Xor strip is a separate
    // loop narrower than 2*GEOMETRIC_EPS and is dropped.
    const std::vector<Point2D> A = {{0.0, 0.0}, {1.25, 0.0}, {1.25, 2.5}, {0.0, 2.5}};
    const std::vector<Point2D> B = {
        {0.1875, -1e-6}, {1.0625, -1e-6}, {1.0625, 2.500001}, {0.1875, 2.500001}
    };
    const double shifts[] = {0.0, 1e6, 9.99e7};
    const double union_area[] = {3.125000875, 3.1250017500133254, 3.125};
    for (std::size_t i = 0; i < 3; ++i) {
        const double s = shifts[i];
        ASSERT_TRUE(expect_op(A, B, PolygonBoolOp::Union, s, 1, union_area[i]));
        ASSERT_TRUE(expect_op(A, B, PolygonBoolOp::Intersection, s, 1, 2.1875));
        ASSERT_TRUE(expect_op(A, B, PolygonBoolOp::Difference, s, 2, 0.9375));
        ASSERT_TRUE(expect_op(A, B, PolygonBoolOp::Xor, s, 2, 0.9375));
    }
    return true;
}

TEST_CASE(Boolean_R2_CornerCluster_UnionAtThreeOrigins) {
    // A's top-right corner Ca = (1.5, 1.75) and B's bottom-left corner
    // Cb = (1.499999, 1.749999). The stored x and y gaps are equal:
    //   shift 0:      9.999999999177334e-7   (within GEOMETRIC_EPS)
    //   shift 1e6:    1.00000761449337e-6    (beyond GEOMETRIC_EPS)
    //   shift 9.99e7: 9.98377799987793e-7    (within GEOMETRIC_EPS)
    // |Ca - Cb| is sqrt(2) times the gap, so the corners are two nodes.
    // Within GEOMETRIC_EPS each corner lies on the other ring's edges and
    // moves to the foot on the nearest one (a tie keeps the first edge in
    // ring order): Ca to (1.5, 1.749999) on B's bottom edge, Cb to the
    // same point on A's right edge. The rings then share one vertex: two
    // shapes, A' = A with Ca at that point, B' = B with Cb at that point.
    // Beyond GEOMETRIC_EPS nothing moves and the union is the exact union
    // of the stored rectangles: one 8-vertex shape. The areas are the
    // exact shoelace values of those rings on the stored doubles (rational
    // arithmetic), rounded once:
    //   shift 0:      |A'| + |B'| = 5.6718734374999995
    //   shift 1e6:    |A| + |B| - |A n B| = 5.671874999999
    //   shift 9.99e7: |A'| + |B'| = 5.6718734400346875
    const std::vector<Point2D> A = {{0.0, 0.0}, {1.5, 0.0}, {1.5, 1.75}, {0.0, 1.75}};
    const std::vector<Point2D> B = {
        {1.499999, 1.749999}, {3.374999, 1.749999},
        {3.374999, 3.374999}, {1.499999, 3.374999}
    };
    ASSERT_TRUE(expect_op(A, B, PolygonBoolOp::Union, 0.0, 2, 5.6718734374999995));
    ASSERT_TRUE(expect_op(A, B, PolygonBoolOp::Union, 1e6, 1, 5.671874999999));
    ASSERT_TRUE(expect_op(A, B, PolygonBoolOp::Union, 9.99e7, 2, 5.6718734400346875));
    return true;
}

TEST_CASE(Boolean_R3_LongEdgeEndWindow_UnionXorAtThreeOrigins) {
    // Dimensionless t in [-eps, 1+eps] admitted a gap of L*eps past an
    // end. The length-based coincident() end window rejects it.
    const std::vector<Point2D> A = {{0.0, 0.0}, {10.0, 0.0}, {10.0, 1.0}, {0.0, 1.0}};
    const std::vector<Point2D> B = {
        {-1e-5, 0.0}, {1.0, 0.0}, {1.0, 0.5}, {-1e-5, 0.5}
    };
    const double shifts[] = {0.0, 1e6, 9.99e7};
    const double union_area[] = {
        10.000005000000002, 10.000004999979865, 10.000004999339581
    };
    const double xor_area[] = {
        9.5000049999999998, 9.5000049999798648, 9.5000049993395805
    };
    for (std::size_t i = 0; i < 3; ++i) {
        ASSERT_TRUE(expect_op(A, B, PolygonBoolOp::Union, shifts[i], 1, union_area[i]));
        ASSERT_TRUE(expect_op(A, B, PolygonBoolOp::Xor, shifts[i], 2, xor_area[i]));
    }
    return true;
}

TEST_CASE(Boolean_StripOvershoot1e6_DifferenceCloses) {
    // Case 8324 first cutter: strip top is 1.006e-6 past a step corner.
    // The stub past the corner is not a shared finite-segment boundary;
    // classifying it as "on" via the infinite-line test left the chain
    // unclosed (BooleanTopologyError).
    const std::vector<Point2D> A = {
        {0.0, 0.234375}, {2.712890625, 0.234375}, {2.712890625, 1.41015625},
        {4.267578125, 1.41015625}, {4.267578125, 0.234375}, {7.318359375, 0.234375},
        {7.318359375, 0.0}, {11.404296875, 0.0}, {11.404296875, 0.234375},
        {11.1484375, 0.234375}, {11.1484375, 1.41015625}, {11.404296875, 1.41015625},
        {11.404296875, 6.359375}, {0.0, 6.359375}
    };
    const std::vector<Point2D> B = {
        {0.0, 0.234375}, {2.712890625, 0.234375},
        {2.712890625, 1.4101572561776474}, {0.0, 1.4101572561776474}
    };
    const auto diff = polygon_boolean(A, B, PolygonBoolOp::Difference);
    ASSERT_EQ(diff.error, KernelError::None);
    ASSERT_EQ(diff.shapes.size(), std::size_t{1});
    ASSERT_TRUE(area_matches(diff.total_shape_area(), 65.490384233240718));
    const auto inter = polygon_boolean(A, B, PolygonBoolOp::Intersection);
    ASSERT_EQ(inter.error, KernelError::None);
    ASSERT_EQ(inter.shapes.size(), std::size_t{1});
    ASSERT_TRUE(area_matches(inter.total_shape_area(), 3.1897686598256882));
    return true;
}

TEST_CASE(Boolean_ChannelNeck_DifferenceAtThreeOrigins) {
    // Offset-construction channel that previously raised
    // BooleanTopologyError at 0 and 1e6 from B1/B2, not from the offset.
    // B removes the channel y in [3.218749, 3.718749] between x = 2.5625
    // and 5.46875 and leaves two lobes. Near the right end A has the
    // vertex Va = (5.1758567811865479, 3.21875) on a 45-degree edge going
    // down, and B has Vb = (5.1758567811865479, 3.218749) on a 45-degree
    // edge going up. Stored |Va - Vb|:
    //   shift 0:      1.000000000139778e-6   (beyond GEOMETRIC_EPS)
    //   shift 1e6:    1.00000761449337e-6    (beyond GEOMETRIC_EPS)
    //   shift 9.99e7: 9.98377799987793e-7    (within: one node, A's Va)
    // Beyond GEOMETRIC_EPS, Va lies |Va - Vb|/sqrt(2) from B's edge and Vb
    // the same distance from A's edge, so both move to their feet, which
    // are the same point F = Va + (0.5, -0.5)*|Va - Vb|. A's edge into Va
    // then tilts by half a gap, comes within GEOMETRIC_EPS of B's corner
    // (2.5625, 3.218749), and the left lobe keeps that corner. At 9.99e7
    // B's lower vertices lie within GEOMETRIC_EPS of A's edge y = 3.21875
    // and move onto it, and the right lobe starts at Va. The areas are the
    // exact shoelace values of the two lobes so routed (rational
    // arithmetic on the stored doubles, F as the exact foot), rounded once:
    //   shift 0:      39.38746852960078
    //   shift 1e6:    39.387468529594436
    //   shift 9.99e7: 39.387468570271416
    const std::vector<Point2D> A = {
        {2.5625, 3.7187489999999999}, {2.5625, 6.4375}, {0.0, 6.4375}, {0.0, 0.5},
        {2.0625, 0.5}, {2.0625, 2.9258567811865479}, {2.3553932188134525, 3.21875},
        {5.1758567811865479, 3.21875}, {5.46875, 2.9258567811865475}, {5.46875, 0.5},
        {10.140625, 0.5}, {10.140625, 5.9375}, {5.46875, 5.9375},
        {5.46875, 3.7187489999999999}
    };
    const std::vector<Point2D> B = {
        {2.5625, 3.2187489999999999}, {4.96875, 3.2187489999999999},
        {5.1758567811865479, 3.2187489999999999}, {5.46875, 3.511642218813452},
        {5.46875, 3.7187489999999999}, {4.96875, 3.7187489999999999},
        {2.5625, 3.7187489999999999}
    };
    ASSERT_TRUE(expect_op(A, B, PolygonBoolOp::Difference, 0.0, 2, 39.38746852960078));
    ASSERT_TRUE(expect_op(A, B, PolygonBoolOp::Difference, 1e6, 2, 39.387468529594436));
    ASSERT_TRUE(expect_op(A, B, PolygonBoolOp::Difference, 9.99e7, 2, 39.387468570271416));
    return true;
}

TEST_CASE(Boolean_PlugPastEdgeEnd_AllOpsAtThreeOrigins) {
    // A U-shaped A and a plug B in its slot. B's sides are 7.07e-7 inside
    // the slot sides and B's bottom is 1e-6 above the slot floor. A's slot
    // corner (2.484375, 0.09375) is 1.000000000001e-6 from B's corner
    // (2.484375..., 0.093751): not coincident with that vertex, so it is
    // not coincident with B's edge past that end either. The nearest point
    // of a clamped segment parameter is the stored end itself; the old
    // a + (b - a) * 1 rounded it to y = 0.09375099999999992, made the corner
    // a member of B's edge beyond its end, and every operation failed with
    // BooleanTopologyError at shift 0.
    const std::vector<Point2D> A = {
        {0.0, 0.0}, {4.859375, 0.0}, {4.859375, 1.4375}, {4.25, 1.4375},
        {4.25, 0.09375}, {2.484375, 0.09375}, {2.484375, 1.4375}, {0.0, 1.4375}};
    const std::vector<Point2D> B = {
        {2.4843757071067811, 0.093751}, {4.2499992928932189, 0.093751},
        {4.2499992928932189, 1.5}, {2.4843757071067811, 1.5}};
    // Exact areas: A = 4.859375*1.4375 - 1.765625*1.34375, B its
    // rectangle; the open sets do not overlap.
    const double area_a = 4.859375 * 1.4375 - 1.765625 * 1.34375;
    const double area_b = (4.2499992928932189 - 2.4843757071067811) * (1.5 - 0.093751);
    for (const double shift : {0.0, 1e6, 9.99e7}) {
        ASSERT_TRUE(expect_within_eps(A, B, PolygonBoolOp::Union, shift, area_a + area_b));
        ASSERT_TRUE(expect_within_eps(A, B, PolygonBoolOp::Intersection, shift, 0.0));
        ASSERT_TRUE(expect_within_eps(A, B, PolygonBoolOp::Difference, shift, area_a));
        ASSERT_TRUE(expect_within_eps(A, B, PolygonBoolOp::Xor, shift, area_a + area_b));
    }
    return true;
}

TEST_CASE(Boolean_TipFoldedByTwoNodes_AllOpsAtThreeOrigins) {
    // B's apex is 1e-6 below A's top edge, between two A vertices
    // 1.0000001e-6 apart. At shift 1e6 the stored gaps make both A
    // vertices coincident with both B edges at the apex, so B is routed
    // 8, 4, 3, 6, 4, 3, 7: the tip folds over itself (net direction 2 on
    // one segment, winding -1 inside the fold). Sides are read from
    // winding numbers (covered where the winding is not 0), so the
    // selection is one labelling of the faces and every operation closes.
    // 7db3d60 returned the Difference; the net-direction rule failed it.
    const std::vector<Point2D> A = {
        {0.0, 0.515625}, {2.015625, 0.515625}, {2.0156260000001001, 0.515625},
        {4.03125, 0.515625}, {4.03125, 0.0}, {0.0, 0.0}};
    const std::vector<Point2D> B = {
        {2.0156255000000498, 0.51562399999999997}, {3.015625, 2.515625}, {1.015625, 2.515625}};
    // Exact: A is 4.03125 x 0.515625; B has base 2 at y = 2.515625 and its
    // apex 2.000001 below; the overlap is the apex triangle below
    // y = 0.515625, about 5e-13.
    const double area_a = 4.03125 * 0.515625;
    const double area_b = 2.0 * (2.515625 - 0.51562399999999997) * 0.5;
    for (const double shift : {0.0, 1e6, 9.99e7}) {
        ASSERT_TRUE(expect_within_eps(A, B, PolygonBoolOp::Union, shift, area_a + area_b));
        ASSERT_TRUE(expect_within_eps(A, B, PolygonBoolOp::Intersection, shift, 0.0));
        ASSERT_TRUE(expect_within_eps(A, B, PolygonBoolOp::Difference, shift, area_a));
        ASSERT_TRUE(expect_within_eps(A, B, PolygonBoolOp::Xor, shift, area_a + area_b));
    }
    return true;
}
