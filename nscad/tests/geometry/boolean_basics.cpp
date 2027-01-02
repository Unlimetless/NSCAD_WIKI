#include "test_framework.h"
#include "kernel.h"
#include "internal/work_budget.hpp"
#include <cmath>
#include <limits>
#include <vector>

using namespace nscad::kernel;

namespace {

double total_area(const PolyBoolResult& res) noexcept {
    double sum = 0.0;
    for (const auto& poly : res.polygons) {
        sum += Polygon2D(poly).area();
    }
    return sum;
}

} // namespace

TEST_CASE(PolygonBoolean_DisjointUnion) {
    // Two disjoint 10x10 squares: [0, 10] and [20, 30]
    std::vector<Point2D> a = {{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}};
    std::vector<Point2D> b = {{20.0, 0.0}, {30.0, 0.0}, {30.0, 10.0}, {20.0, 10.0}};

    const auto res = polygon_boolean(a, b, PolygonBoolOp::Union);
    ASSERT_EQ(res.piece_count(), std::size_t{2});
    ASSERT_NEAR(total_area(res), 200.0, 1e-6);
    return true;
}

TEST_CASE(PolygonBoolean_DisjointIntersection) {
    std::vector<Point2D> a = {{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}};
    std::vector<Point2D> b = {{20.0, 0.0}, {30.0, 0.0}, {30.0, 10.0}, {20.0, 10.0}};

    const auto res = polygon_boolean(a, b, PolygonBoolOp::Intersection);
    ASSERT_TRUE(res.empty());
    return true;
}

TEST_CASE(PolygonBoolean_DisjointDifference) {
    std::vector<Point2D> a = {{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}};
    std::vector<Point2D> b = {{20.0, 0.0}, {30.0, 0.0}, {30.0, 10.0}, {20.0, 10.0}};

    const auto res = polygon_boolean(a, b, PolygonBoolOp::Difference);
    ASSERT_EQ(res.piece_count(), std::size_t{1});
    ASSERT_NEAR(total_area(res), 100.0, 1e-6);
    return true;
}

TEST_CASE(PolygonBoolean_OverlappingUnion) {
    // Square A: [0, 10] x [0, 10] (area 100)
    // Square B: [5, 15] x [0, 10] (area 100)
    // Overlap: [5, 10] x [0, 10] (area 50)
    // Union: [0, 15] x [0, 10] (area 150)
    std::vector<Point2D> a = {{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}};
    std::vector<Point2D> b = {{5.0, 0.0}, {15.0, 0.0}, {15.0, 10.0}, {5.0, 10.0}};

    const auto res = polygon_boolean(a, b, PolygonBoolOp::Union);
    ASSERT_FALSE(res.empty());
    ASSERT_NEAR(total_area(res), 150.0, 1e-5);
    return true;
}

TEST_CASE(PolygonBoolean_OverlappingIntersection) {
    std::vector<Point2D> a = {{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}};
    std::vector<Point2D> b = {{5.0, 0.0}, {15.0, 0.0}, {15.0, 10.0}, {5.0, 10.0}};

    const auto res = polygon_boolean(a, b, PolygonBoolOp::Intersection);
    ASSERT_FALSE(res.empty());
    ASSERT_EQ(res.piece_count(), std::size_t{1});
    ASSERT_NEAR(total_area(res), 50.0, 1e-5);
    return true;
}

TEST_CASE(PolygonBoolean_OverlappingDifference) {
    std::vector<Point2D> a = {{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}};
    std::vector<Point2D> b = {{5.0, 0.0}, {15.0, 0.0}, {15.0, 10.0}, {5.0, 10.0}};

    const auto res = polygon_boolean(a, b, PolygonBoolOp::Difference);
    ASSERT_FALSE(res.empty());
    ASSERT_EQ(res.piece_count(), std::size_t{1});
    ASSERT_NEAR(total_area(res), 50.0, 1e-5);
    return true;
}

TEST_CASE(PolygonBoolean_OverlappingXor) {
    std::vector<Point2D> a = {{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}};
    std::vector<Point2D> b = {{5.0, 0.0}, {15.0, 0.0}, {15.0, 10.0}, {5.0, 10.0}};

    const auto res = polygon_boolean(a, b, PolygonBoolOp::Xor);
    ASSERT_FALSE(res.empty());
    // (A \ B) = 50 + (B \ A) = 50 -> 100 total
    ASSERT_NEAR(total_area(res), 100.0, 1e-5);
    return true;
}

TEST_CASE(PolygonBoolean_EnclosedIntersection) {
    // Outer: [0, 20] x [0, 20] (area 400)
    // Inner: [5, 15] x [5, 15] (area 100)
    std::vector<Point2D> outer = {{0.0, 0.0}, {20.0, 0.0}, {20.0, 20.0}, {0.0, 20.0}};
    std::vector<Point2D> inner = {{5.0, 5.0}, {15.0, 5.0}, {15.0, 15.0}, {5.0, 15.0}};

    const auto res = polygon_boolean(outer, inner, PolygonBoolOp::Intersection);
    ASSERT_EQ(res.piece_count(), std::size_t{1});
    ASSERT_NEAR(total_area(res), 100.0, 1e-6);
    return true;
}

TEST_CASE(PolygonBoolean_EnclosedDifferenceEmpty) {
    // Subject is completely inside Clip: inner \ outer = empty
    std::vector<Point2D> outer = {{0.0, 0.0}, {20.0, 0.0}, {20.0, 20.0}, {0.0, 20.0}};
    std::vector<Point2D> inner = {{5.0, 5.0}, {15.0, 5.0}, {15.0, 15.0}, {5.0, 15.0}};

    const auto res = polygon_boolean(inner, outer, PolygonBoolOp::Difference);
    ASSERT_TRUE(res.empty());
    return true;
}

TEST_CASE(PolygonBoolean_DegenerateSubjectReturnsEmpty) {
    std::vector<Point2D> line = {{0.0, 0.0}, {10.0, 0.0}};
    std::vector<Point2D> rect = {{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}};

    ASSERT_TRUE(polygon_boolean(line, rect, PolygonBoolOp::Union).empty());
    ASSERT_TRUE(polygon_boolean(line, rect, PolygonBoolOp::Intersection).empty());
    return true;
}

TEST_CASE(PolygonBoolean_DegenerateClipReturnsEmpty) {
    std::vector<Point2D> rect = {{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}};
    std::vector<Point2D> pt = {{5.0, 5.0}};

    ASSERT_TRUE(polygon_boolean(rect, pt, PolygonBoolOp::Union).empty());
    return true;
}

TEST_CASE(PolygonBoolean_NonFiniteCoordinatesRejected) {
    std::vector<Point2D> rect = {{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}};
    std::vector<Point2D> nan_poly = {
        {0.0, 0.0},
        {10.0, std::numeric_limits<double>::quiet_NaN()},
        {10.0, 10.0}
    };

    ASSERT_TRUE(polygon_boolean(rect, nan_poly, PolygonBoolOp::Union).empty());
    ASSERT_TRUE(polygon_boolean(nan_poly, rect, PolygonBoolOp::Intersection).empty());
    return true;
}

TEST_CASE(PolygonBoolean_CollinearFlatPolygonRejected) {
    std::vector<Point2D> flat = {{0.0, 0.0}, {5.0, 0.0}, {10.0, 0.0}};
    std::vector<Point2D> rect = {{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}};

    ASSERT_TRUE(polygon_boolean(flat, rect, PolygonBoolOp::Union).empty());
    return true;
}

TEST_CASE(PolygonBoolean_SelfIntersectingInputRejected) {
    // Bow-tie polygon
    std::vector<Point2D> bowtie = {{0.0, 0.0}, {10.0, 0.0}, {0.0, 10.0}, {10.0, 10.0}};
    std::vector<Point2D> rect = {{2.0, 2.0}, {8.0, 2.0}, {8.0, 8.0}, {2.0, 8.0}};

    ASSERT_TRUE(polygon_boolean(bowtie, rect, PolygonBoolOp::Intersection).empty());
    ASSERT_TRUE(polygon_boolean(rect, bowtie, PolygonBoolOp::Union).empty());
    return true;
}

TEST_CASE(PolygonBoolean_DifferenceRetainsHole) {
    // Outer: [0, 20] x [0, 20] (area 400)
    // Inner: [5, 15] x [5, 15] (area 100)
    std::vector<Point2D> outer = {{0.0, 0.0}, {20.0, 0.0}, {20.0, 20.0}, {0.0, 20.0}};
    std::vector<Point2D> inner = {{5.0, 5.0}, {15.0, 5.0}, {15.0, 15.0}, {5.0, 15.0}};

    const auto res = polygon_boolean(outer, inner, PolygonBoolOp::Difference);
    ASSERT_TRUE(res.has_holes());
    ASSERT_EQ(res.shapes.size(), std::size_t{1});
    ASSERT_EQ(res.shapes[0].holes.size(), std::size_t{1});
    ASSERT_NEAR(res.total_shape_area(), 300.0, 1e-6);
    return true;
}

TEST_CASE(PolygonBoolean_DifferenceNearbySubjectVerticesKeepsArea) {
    // Two subject vertices 5e-7 apart cluster. Difference must keep the
    // subject representative, so the 5 x 1 result stays area 5 with the
    // corner at (5, 0). A vertex-indexed regroup flag returns a shifted
    // corner and area 4.99999875.
    std::vector<Point2D> subject = {
        {0.0, 0.0}, {5.0 - 5.0e-7, 0.0}, {5.0, 0.0}, {5.0, 1.0}, {0.0, 1.0}};
    std::vector<Point2D> clip = {
        {5.0 + 9.0e-7, 5.0e-7}, {6.0, -0.5}, {6.0, 1.5}, {5.0 + 9.0e-7, 0.5}};

    const auto res = polygon_boolean(subject, clip, PolygonBoolOp::Difference);
    ASSERT_EQ(res.error, KernelError::None);
    ASSERT_EQ(res.shapes.size(), std::size_t{1});
    ASSERT_EQ(res.shapes[0].outer.size(), std::size_t{4});
    ASSERT_TRUE(res.shapes[0].outer[0].exact_equal(Point2D{0.0, 0.0}));
    ASSERT_TRUE(res.shapes[0].outer[1].exact_equal(Point2D{5.0, 0.0}));
    ASSERT_TRUE(res.shapes[0].outer[2].exact_equal(Point2D{5.0, 1.0}));
    ASSERT_TRUE(res.shapes[0].outer[3].exact_equal(Point2D{0.0, 1.0}));
    ASSERT_TRUE((Point2D{res.total_shape_area(), 0.0}.exact_equal(Point2D{5.0, 0.0})));
    return true;
}

TEST_CASE(PolygonBoolean_DifferenceTightBudgetIsWorkBudgetExceeded) {
    std::vector<Point2D> outer = {{0.0, 0.0}, {20.0, 0.0}, {20.0, 20.0}, {0.0, 20.0}};
    std::vector<Point2D> inner = {{5.0, 5.0}, {15.0, 5.0}, {15.0, 15.0}, {5.0, 15.0}};

    detail::WorkBudget tight{0, 96, false};
    PolyBoolResult over;
    {
        detail::BudgetScope scope(tight);
        over = polygon_boolean(outer, inner, PolygonBoolOp::Difference);
    }
    ASSERT_TRUE(over.empty());
    ASSERT_EQ(over.error, KernelError::WorkBudgetExceeded);
    ASSERT_EQ(tight.used, std::size_t{96});
    ASSERT_TRUE(tight.exceeded);
    return true;
}

TEST_CASE(PolygonBoolean_FifteenThousandGonUnionSucceeds) {
    constexpr std::size_t n = 15000;
    std::vector<Point2D> verts;
    verts.reserve(n);
    for (std::size_t i = 0; i < n; ++i) {
        const double t = (2.0 * PI * static_cast<double>(i)) / static_cast<double>(n);
        verts.push_back(Point2D{10.0 * std::cos(t), 10.0 * std::sin(t)});
    }
    std::vector<Point2D> shifted = verts;
    for (Point2D& p : shifted) {
        p.x += 1.0;
    }
    const PolyBoolResult united = polygon_boolean(verts, shifted, PolygonBoolOp::Union);
    ASSERT_EQ(united.error, KernelError::None);
    ASSERT_TRUE(!united.empty());
    return true;
}
