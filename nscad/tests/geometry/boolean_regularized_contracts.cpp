// Regularized boolean contracts.
// Pieces that share an edge longer than GEOMETRIC_EPS are one region, so
// xor equals union. A gap at most GEOMETRIC_EPS is on-edge (closed <=).
// A full-edge overlap of height 2*GEOMETRIC_EPS is the same class on a
// short edge and a long edge. A corner touch chains as two simple squares.
#include "test_framework.h"
#include "kernel.h"
#include "nscad/precision.hpp"
#include "geometry/concave_ortho_shapes.h"
#include "internal/polygon_boolean_internal.hpp"

using namespace nscad::kernel;
using namespace nscad::test::ortho;

namespace {

bool same_cycle(const std::vector<Point2D>& a, const std::vector<Point2D>& b) {
    if (a.size() != b.size() || a.empty()) {
        return false;
    }
    const std::size_t n = a.size();
    for (std::size_t s = 0; s < n; ++s) {
        bool match = true;
        for (std::size_t k = 0; k < n; ++k) {
            if (!a[k].exact_equal(b[(s + k) % n])) {
                match = false;
                break;
            }
        }
        if (match) {
            return true;
        }
    }
    return false;
}

bool xor_matches_union(const std::vector<Point2D>& a, const std::vector<Point2D>& b, double area) {
    const auto u = polygon_boolean(a, b, PolygonBoolOp::Union);
    const auto x = polygon_boolean(a, b, PolygonBoolOp::Xor);
    if (!expect_op(a, b, PolygonBoolOp::Xor, area, u.piece_count(), u.shapes.size(), 0)) {
        return false;
    }
    ASSERT_EQ(x.piece_count(), u.piece_count());
    ASSERT_EQ(x.polygons.size(), u.polygons.size());
    for (std::size_t i = 0; i < u.polygons.size(); ++i) {
        ASSERT_TRUE(same_cycle(u.polygons[i], x.polygons[i]));
    }
    return true;
}

} // namespace

TEST_CASE(BooleanXor_SharedEdgeEqualsUnion) {
    // Each pair shares an edge longer than GEOMETRIC_EPS, so xor is that union.
    // Areas are the shoelace sums: 20+18, 72+40, 20+6, 20+6, 72+12, 20+8, 3+3, 20+4.
    const double areas[] = {38.0, 112.0, 26.0, 26.0, 84.0, 28.0, 6.0, 24.0};
    const std::vector<Point2D> as[] = {
        l_ccw(), u_ccw(), t_ccw(), l_ccw(), u_ccw(), t_ccw(), l_tile_a(), l_ccw()
    };
    const std::vector<Point2D> bs[] = {
        rect(0.0, -3.0, 6.0, 0.0), rect(0.0, -4.0, 10.0, 0.0), rect(2.0, -3.0, 4.0, 0.0),
        rect(1.0, -2.0, 4.0, 0.0), rect(2.0, -2.0, 8.0, 0.0), rect(1.0, 6.0, 5.0, 8.0),
        l_tile_b(), rect(2.0, 2.0, 4.0, 4.0)
    };
    for (std::size_t i = 0; i < 8; ++i) {
        if (!xor_matches_union(as[i], bs[i], areas[i])) {
            return false;
        }
    }
    return true;
}

TEST_CASE(BooleanXor_BothOrdersAndRotationMatch) {
    // Reversing the operands or turning both by 90 degrees keeps the same region.
    // Area stays 20 + 18 = 38, one loop.
    const auto a = l_ccw();
    const auto b = rect(0.0, -3.0, 6.0, 0.0);
    const auto ab = polygon_boolean(a, b, PolygonBoolOp::Xor);
    const auto ba = polygon_boolean(b, a, PolygonBoolOp::Xor);
    ASSERT_EQ(ab.error, KernelError::None);
    ASSERT_EQ(ba.piece_count(), ab.piece_count());
    ASSERT_TRUE(same_cycle(ab.polygons[0], ba.polygons[0]));
    const auto rot = polygon_boolean(rot90(a), rot90(b), PolygonBoolOp::Xor);
    ASSERT_EQ(rot.piece_count(), std::size_t{1});
    ASSERT_NEAR(rot.total_shape_area(), 38.0, kAreaTol);
    ASSERT_TRUE(same_cycle(rot.polygons[0], rot90(ab.polygons[0])));
    return true;
}

TEST_CASE(BooleanXor_Translated1e6_SameArea) {
    // The same shared edge after a (1e6, 1e6) move. Relative tolerance 1e-6
    // sits above one ulp of the translated shoelace and still rejects an area off by 1.
    const auto a = translated(l_ccw(), 1.0e6, 1.0e6);
    const auto b = translated(rect(0.0, -3.0, 6.0, 0.0), 1.0e6, 1.0e6);
    const auto x = polygon_boolean(a, b, PolygonBoolOp::Xor);
    ASSERT_EQ(x.error, KernelError::None);
    ASSERT_EQ(x.piece_count(), std::size_t{1});
    ASSERT_EQ(x.shapes.size(), std::size_t{1});
    ASSERT_NEAR(x.total_shape_area(), 38.0, 1.0e-6 * 38.0);
    return true;
}

TEST_CASE(Boolean_FullEdgeOverlap2Eps_SameClassAtFourLengths) {
    // Height 2*eps on a full edge of length W. Area W*2*eps is not above
    // eps times the perimeter, so the intersection is empty at every length.
    // Union area is W*10 + W*4. The overlap cancels.
    const double e = policy::GEOMETRIC_EPS;
    const double widths[] = {1.0, 6.0, 10.0, 1000.0};
    for (double w : widths) {
        const auto a = rect(0.0, 0.0, w, 10.0);
        const auto b = rect(0.0, -4.0, w, 2.0 * e);
        if (!expect_op(a, b, PolygonBoolOp::Union, w * 14.0, 1, 1, 0)) {
            return false;
        }
        if (!expect_op(a, b, PolygonBoolOp::Intersection, 0.0, 0, 0, 0)) {
            return false;
        }
    }
    return true;
}

TEST_CASE(Boolean_GapHalfEps_OnEdgeOneRegion) {
    // Gap 0.5*eps is strictly inside the on-edge band. One union region.
    // The bridged rectangle is 4 by (6 + 0.5*eps), area 24 + 2*eps.
    const double e = policy::GEOMETRIC_EPS;
    const auto a = rect(0.0, 0.0, 4.0, 4.0);
    const auto b = rect(0.0, 4.0 + 0.5 * e, 4.0, 6.0 + 0.5 * e);
    return expect_op(a, b, PolygonBoolOp::Union, 24.0 + 2.0 * e, 1, 1, 0);
}

TEST_CASE(Boolean_GapExactlyEps_TwoPieces) {
    // Adding eps to 4.0 rounds the stored y to 4.0 + 1.000000000139778e-6,
    // which exceeds GEOMETRIC_EPS, so the gap is off-edge (exact eps at y = 0
    // is locked in Boolean_TouchExactlyEps_OneRegion). Two pieces, areas 16 + 8 = 24.
    const double e = policy::GEOMETRIC_EPS;
    const auto a = rect(0.0, 0.0, 4.0, 4.0);
    const auto b = rect(0.0, 4.0 + e, 4.0, 6.0 + e);
    return expect_op(a, b, PolygonBoolOp::Union, 24.0, 2, 2, 0);
}

TEST_CASE(Boolean_Gap2Eps_OffEdgeTwoPieces) {
    // Gap 2*eps is outside the band. Two squares, areas 16 + 8 = 24.
    const double e = policy::GEOMETRIC_EPS;
    const auto a = rect(0.0, 0.0, 4.0, 4.0);
    const auto b = rect(0.0, 4.0 + 2.0 * e, 4.0, 6.0 + 2.0 * e);
    return expect_op(a, b, PolygonBoolOp::Union, 24.0, 2, 2, 0);
}

TEST_CASE(ChainLoops_LargestTurnClosesOneSquare) {
    // At (1,1), arriving on (1,0)->(1,1), the largest turn is (1,1)->(0,1).
    // That closes the square (0,0)(1,0)(1,1)(0,1). The other square is its own loop.
    std::vector<internal::Edge> edges = {
        {{0.0, 0.0}, {1.0, 0.0}}, {{1.0, 0.0}, {1.0, 1.0}},
        {{1.0, 1.0}, {0.0, 1.0}}, {{0.0, 1.0}, {0.0, 0.0}},
        {{1.0, 1.0}, {2.0, 1.0}}, {{2.0, 1.0}, {2.0, 2.0}},
        {{2.0, 2.0}, {1.0, 2.0}}, {{1.0, 2.0}, {1.0, 1.0}}
    };
    bool closed = false;
    const auto loops = internal::chain_loops(edges, &closed);
    ASSERT_TRUE(closed);
    ASSERT_EQ(loops.size(), std::size_t{2});
    const std::vector<Point2D> first = {{0.0, 0.0}, {1.0, 0.0}, {1.0, 1.0}, {0.0, 1.0}};
    const std::vector<Point2D> second = {{1.0, 1.0}, {2.0, 1.0}, {2.0, 2.0}, {1.0, 2.0}};
    ASSERT_TRUE(same_cycle(loops[0], first));
    ASSERT_TRUE(same_cycle(loops[1], second));
    return true;
}

TEST_CASE(ChainLoops_RepeatedVertexSplitsIntoTwoLoops) {
    // The walk enters the pocket at (6,2) and returns there. The span between
    // the two visits is the 2 by 1 rectangle, area 2. The remainder is 6 by 4, area 24.
    std::vector<internal::Edge> edges = {
        {{0.0, 0.0}, {6.0, 0.0}}, {{6.0, 0.0}, {6.0, 2.0}},
        {{6.0, 2.0}, {4.0, 2.0}}, {{4.0, 2.0}, {4.0, 1.0}},
        {{4.0, 1.0}, {6.0, 1.0}}, {{6.0, 1.0}, {6.0, 2.0}},
        {{6.0, 2.0}, {6.0, 4.0}}, {{6.0, 4.0}, {0.0, 4.0}},
        {{0.0, 4.0}, {0.0, 0.0}}
    };
    bool closed = false;
    const auto loops = internal::chain_loops(edges, &closed);
    ASSERT_TRUE(closed);
    ASSERT_EQ(loops.size(), std::size_t{2});
    ASSERT_NEAR(Geometry::signed_area(loops[0]), 24.0, kAreaTol);
    ASSERT_NEAR(Geometry::signed_area(loops[1]), 2.0, kAreaTol);
    return true;
}

TEST_CASE(Boolean_RepeatedVertexAtExactGeometricEps) {
    // Two vertices separated by exact GEOMETRIC_EPS (anchored at x = 0 so
    // dx == eps and dy == 0 bit-exactly, dx*dx + dy*dy == MIN_LEN_SQ)
    // must count as repeated under the closed (<=) rule in both repeated_vertex
    // and split_repeated_vertices.
    const std::vector<Point2D> exact_eps_only = {
        {-4.0, 0.0}, {0.0, 0.0}, {0.0, 4.0},
        {4.0, 4.0}, {4.0, 8.0}, {policy::GEOMETRIC_EPS, 8.0},
        {policy::GEOMETRIC_EPS, 4.0}, {-4.0, 4.0}};
    ASSERT_TRUE(internal::repeated_vertex(exact_eps_only));
    const auto split = internal::split_repeated_vertices(exact_eps_only);
    ASSERT_EQ(split.size(), std::size_t{2});
    return true;
}
