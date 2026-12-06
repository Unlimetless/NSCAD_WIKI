#include <random>
#include <algorithm>
// NSCAD Kernel - Characterization tests for polygon boolean operations
// Documents current baseline behaviors (collinear degenerate,
// NaN coordinates, 1000-vertex stars) from h_d1.
// Contract tightening and new boolean algorithm in an earlier review phase.

#include "test_framework.h"
#include "kernel.h"
#include <vector>
#include <cmath>

using namespace nscad::kernel;
using namespace nscad::test;

static double calc_poly_area(const PolyBoolResult& r) {
    double a = 0.0;
    for (const auto& p : r.polygons) {
        a += std::abs(Geometry::signed_area(p));
    }
    return a;
}

// IdenticalSquares and SharedSegment were removed because they
// pinned wrong results. Tests asserting the correct results for coincident
// and touching operands are added with the fix of the coincident/touching
// classification.

TEST_CASE(PolyBool_Char_CollinearDegenerate) {
    std::vector<Point2D> colin = {{0.0, 0.0}, {1.0, 0.0}, {2.0, 0.0}};
    std::vector<Point2D> sq = {{0.0, 0.0}, {2.0, 0.0}, {2.0, 2.0}, {0.0, 2.0}};

    // Degenerate collinear input: baseline produces 0 pieces
    auto u = polygon_boolean(colin, sq, PolygonBoolOp::Union);
    ASSERT_EQ(u.piece_count(), 0u);
    return true;
}

TEST_CASE(PolyBool_Char_NaNInput) {
    std::vector<Point2D> nanpoly = {{0.0, 0.0}, {2.0, 0.0}, {2.0, std::nan("")}, {0.0, 2.0}};
    std::vector<Point2D> sq = {{0.0, 0.0}, {2.0, 0.0}, {2.0, 2.0}, {0.0, 2.0}};

    // NaN input: baseline produces empty result with no error channel
    auto u = polygon_boolean(nanpoly, sq, PolygonBoolOp::Union);
    ASSERT_TRUE(u.empty());
    return true;
}

TEST_CASE(PolyBool_Char_Stars1000) {
    // using nscad::kernel::PI
    std::vector<Point2D> A;
    std::vector<Point2D> B;
    A.reserve(1000);
    B.reserve(1000);

    for (int i = 0; i < 500; ++i) {
        double a1 = (2.0 * PI * static_cast<double>(i)) / 500.0;
        A.push_back({10.0 * std::cos(a1), 10.0 * std::sin(a1)});
        A.push_back({8.0 * std::cos(a1 + 0.006283), 8.0 * std::sin(a1 + 0.006283)});

        double b1 = a1 + PI / 500.0;
        B.push_back({10.0 * std::cos(b1), 10.0 * std::sin(b1)});
        B.push_back({8.0 * std::cos(b1 + 0.006283), 8.0 * std::sin(b1 + 0.006283)});
    }

    auto u = polygon_boolean(A, B, PolygonBoolOp::Union);
    ASSERT_EQ(u.piece_count(), 1u);
    ASSERT_NEAR(calc_poly_area(u), 279.25, 0.5);

    auto i = polygon_boolean(A, B, PolygonBoolOp::Intersection);
    ASSERT_EQ(i.piece_count(), 1u);
    ASSERT_NEAR(calc_poly_area(i), 223.40, 0.5);
    return true;
}

// The test case PolyBool_Char_InvariantFuzzBaseline was removed:
// it pinned a violation percent band (Union ~2.4%, Difference ~0.5%,
// XOR ~3.4%) as the expected behavior. A violation band is not a contract;
// the fuzz harness now reports the topology failures through
// KernelError::BooleanTopologyError instead of accepting silent losses.

