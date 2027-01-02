// A4e-2 lock tests: Line+Arc arrangement split, hits, ray, budget, chord identity.
#include "test_framework.h"
#include "internal/arrangement.hpp"
#include "internal/work_budget.hpp"
#include "nscad/geometry.hpp"
#include "nscad/precision.hpp"

#include <cmath>
#include <cstdint>
#include <vector>

using namespace nscad::kernel;
namespace arrangement = nscad::kernel::arrangement;

namespace {

BulgeRing chord_square() {
    BulgeRing ring;
    ring.vertices = {{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}};
    return ring;
}

BulgeRing circle_two_arcs(double cx, double cy, double radius) {
    BulgeRing ring;
    ring.vertices = {{cx - radius, cy}, {cx + radius, cy}};
    ring.bulges = {1.0, 1.0};
    return ring;
}

bool ring_has_point(const BulgeRing& ring, const Point2D& p) {
    for (const Point2D& q : ring.vertices) {
        if (q.nearly_equals(p, policy::GEOMETRIC_EPS)) {
            return true;
        }
    }
    return false;
}

int ring_index_of(const BulgeRing& ring, const Point2D& p) {
    for (std::size_t i = 0; i < ring.vertices.size(); ++i) {
        if (ring.vertices[i].nearly_equals(p, policy::GEOMETRIC_EPS)) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

int curve_ray_hits(const BulgeRing& split, const Point2D& origin) {
    int hits = 0;
    const std::size_t n = split.vertices.size();
    for (std::size_t i = 0; i < n; ++i) {
        if (arrangement::ray_crosses_curve(origin, split.vertices[i],
                                           split.vertices[(i + 1) % n], split.bulges[i])) {
            ++hits;
        }
    }
    return hits;
}

std::size_t undirected_edge_count(const arrangement::CurveGraph& g, const Point2D& a,
                                 const Point2D& b) {
    std::size_t count = 0;
    for (const auto& e : g.edges) {
        const Point2D& p = g.nodes[e.first];
        const Point2D& q = g.nodes[e.second];
        if ((p.nearly_equals(a) && q.nearly_equals(b)) ||
            (p.nearly_equals(b) && q.nearly_equals(a))) {
            ++count;
        }
    }
    return count;
}

}  // namespace

TEST_CASE(A4e2_StraightBuildMatchesChordGraph) {
    const BulgeRing square = chord_square();
    arrangement::Policy policy;
    policy.kind = arrangement::Kind::Region;
    const arrangement::Graph chord =
        arrangement::build({square.vertices}, policy);
    const arrangement::CurveGraph curves = arrangement::build_curves({square}, policy);
    ASSERT_EQ(curves.error, KernelError::None);
    ASSERT_EQ(chord.error, KernelError::None);
    ASSERT_EQ(curves.nodes.size(), chord.nodes.size());
    for (std::size_t i = 0; i < chord.nodes.size(); ++i) {
        ASSERT_TRUE(curves.nodes[i].exact_equal(chord.nodes[i]));
    }
    ASSERT_EQ(curves.edges.size(), chord.edges.size());
    for (std::size_t i = 0; i < chord.edges.size(); ++i) {
        ASSERT_EQ(curves.edges[i].first, chord.edges[i].first);
        ASSERT_EQ(curves.edges[i].second, chord.edges[i].second);
        ASSERT_TRUE(curves.bulges[i] < policy::GEOMETRIC_EPS &&
                    curves.bulges[i] > -policy::GEOMETRIC_EPS);
    }
    ASSERT_EQ(curves.arranged.size(), chord.arranged.size());
    ASSERT_EQ(curves.arranged[0].vertices.size(), chord.arranged[0].size());
    for (std::size_t i = 0; i < chord.arranged[0].size(); ++i) {
        ASSERT_TRUE(curves.arranged[0].vertices[i].exact_equal(chord.arranged[0][i]));
    }
    return true;
}

TEST_CASE(A4e2_MonotoneSplitPutsAxisExtremaOnCircle) {
    const BulgeRing circle = circle_two_arcs(0.0, 0.0, 5.0);
    BulgeRing split;
    ASSERT_TRUE(arrangement::split_ring_xy_monotone(circle, split));
    ASSERT_TRUE(split.vertices.size() >= 4);
    ASSERT_TRUE(ring_has_point(split, Point2D{0.0, -5.0}));
    ASSERT_TRUE(ring_has_point(split, Point2D{0.0, 5.0}));
    ASSERT_TRUE(ring_has_point(split, Point2D{-5.0, 0.0}));
    ASSERT_TRUE(ring_has_point(split, Point2D{5.0, 0.0}));
    return true;
}

TEST_CASE(A4e2_MonotoneArcAabbIsEndpointBox) {
    const BulgeRing circle = circle_two_arcs(0.0, 0.0, 5.0);
    BulgeRing split;
    ASSERT_TRUE(arrangement::split_ring_xy_monotone(circle, split));
    const std::size_t n = split.vertices.size();
    ASSERT_TRUE(n >= 4);
    for (std::size_t i = 0; i < n; ++i) {
        const Point2D& a = split.vertices[i];
        const Point2D& b = split.vertices[(i + 1) % n];
        const Bounds2D box = arrangement::monotone_arc_bounds(a, b, split.bulges[i]);
        ASSERT_FALSE(box.is_empty());
        const double min_x = std::min(a.x, b.x);
        const double max_x = std::max(a.x, b.x);
        const double min_y = std::min(a.y, b.y);
        const double max_y = std::max(a.y, b.y);
        ASSERT_TRUE(std::abs(box.min_pt.x - min_x) <= policy::GEOMETRIC_EPS);
        ASSERT_TRUE(std::abs(box.max_pt.x - max_x) <= policy::GEOMETRIC_EPS);
        ASSERT_TRUE(std::abs(box.min_pt.y - min_y) <= policy::GEOMETRIC_EPS);
        ASSERT_TRUE(std::abs(box.max_pt.y - max_y) <= policy::GEOMETRIC_EPS);
    }
    return true;
}

TEST_CASE(A4e2_CircleCircleIntersectionNodes) {
    const BulgeRing a = circle_two_arcs(0.0, 0.0, 5.0);
    const BulgeRing b = circle_two_arcs(6.0, 0.0, 5.0);
    arrangement::Policy policy;
    policy.kind = arrangement::Kind::Region;
    const arrangement::CurveGraph g = arrangement::build_curves({a, b}, policy);
    ASSERT_EQ(g.error, KernelError::None);
    ASSERT_EQ(g.arranged.size(), 2u);
    Point2D h1{};
    Point2D h2{};
    int n = 0;
    ASSERT_TRUE(Geometry::intersect_circle_circle({0.0, 0.0}, 5.0, {6.0, 0.0}, 5.0, h1, h2, n));
    ASSERT_EQ(n, 2);
    ASSERT_TRUE(ring_has_point(g.arranged[0], h1));
    ASSERT_TRUE(ring_has_point(g.arranged[0], h2));
    ASSERT_TRUE(ring_has_point(g.arranged[1], h1));
    ASSERT_TRUE(ring_has_point(g.arranged[1], h2));
    return true;
}

TEST_CASE(A4e2_SquareCircleKeepsBottomChordOrder) {
    const BulgeRing square = chord_square();
    const BulgeRing circle = circle_two_arcs(5.0, 0.0, 3.0);
    arrangement::Policy policy;
    policy.kind = arrangement::Kind::Region;
    const arrangement::CurveGraph g = arrangement::build_curves({square, circle}, policy);
    ASSERT_EQ(g.error, KernelError::None);
    ASSERT_EQ(g.arranged.size(), 2u);
    const int i0 = ring_index_of(g.arranged[0], Point2D{0.0, 0.0});
    const int i2 = ring_index_of(g.arranged[0], Point2D{2.0, 0.0});
    const int i8 = ring_index_of(g.arranged[0], Point2D{8.0, 0.0});
    const int i10 = ring_index_of(g.arranged[0], Point2D{10.0, 0.0});
    ASSERT_TRUE(i0 >= 0 && i2 >= 0 && i8 >= 0 && i10 >= 0);
    const int n = static_cast<int>(g.arranged[0].vertices.size());
    ASSERT_EQ((i2 - i0 + n) % n, 1);
    ASSERT_EQ((i8 - i2 + n) % n, 1);
    ASSERT_EQ((i10 - i8 + n) % n, 1);
    return true;
}

TEST_CASE(A4e2_OffsetCirclesKeepBothHitsIncludingSweepPastOneRadian) {
    const BulgeRing a = circle_two_arcs(0.0, 0.0, 5.0);
    const BulgeRing b = circle_two_arcs(4.0, 0.0, 5.0);
    arrangement::Policy policy;
    policy.kind = arrangement::Kind::Region;
    const arrangement::CurveGraph g = arrangement::build_curves({a, b}, policy);
    ASSERT_EQ(g.error, KernelError::None);
    Point2D h1{};
    Point2D h2{};
    int n = 0;
    ASSERT_TRUE(Geometry::intersect_circle_circle({0.0, 0.0}, 5.0, {4.0, 0.0}, 5.0, h1, h2, n));
    ASSERT_EQ(n, 2);
    ASSERT_TRUE(ring_has_point(g.arranged[0], h1) && ring_has_point(g.arranged[0], h2));
    ASSERT_TRUE(ring_has_point(g.arranged[1], h1) && ring_has_point(g.arranged[1], h2));
    return true;
}

TEST_CASE(A4e2_TangentCurvatureOrdersSharedHeading) {
    const Point2D from{0.0, 0.0};
    const Point2D chord_to{10.0, 0.0};
    const Point2D arc_to{5.0, 5.0};
    const double quarter = std::tan(PI / 8.0);
    const double chord_h = arrangement::curve_edge_heading(from, chord_to, 0.0);
    const double arc_h = arrangement::curve_edge_heading(from, arc_to, quarter);
    ASSERT_TRUE(std::abs(chord_h - arc_h) <= 1e-6);
    const double chord_k = arrangement::curve_edge_curvature(from, chord_to, 0.0);
    const double arc_k = arrangement::curve_edge_curvature(from, arc_to, quarter);
    ASSERT_TRUE(chord_k > -policy::GEOMETRIC_EPS && chord_k < policy::GEOMETRIC_EPS);
    ASSERT_TRUE(arc_k > 0.0);
    return true;
}

TEST_CASE(A4e2_RayCrossesArcOnceAtExtremum) {
    BulgeRing split;
    ASSERT_TRUE(arrangement::split_ring_xy_monotone(circle_two_arcs(0.0, 0.0, 5.0), split));
    ASSERT_EQ(curve_ray_hits(split, Point2D{0.0, 0.0}), 1);
    ASSERT_EQ(curve_ray_hits(split, Point2D{-6.0, -5.0}), 2);
    ASSERT_EQ(curve_ray_hits(split, Point2D{-6.0, 5.0}), 0);
    ASSERT_TRUE(arrangement::winding_on_curve_ray(Point2D{0.0, 0.0}, split) != 0);
    ASSERT_EQ(arrangement::winding_on_curve_ray(Point2D{-6.0, -5.0}, split), 0);
    ASSERT_EQ(arrangement::winding_on_curve_ray(Point2D{-6.0, 5.0}, split), 0);
    return true;
}

TEST_CASE(A4e2_CoincidentArcOverlapKeepsClosedRing) {
    const BulgeRing a = circle_two_arcs(0.0, 0.0, 5.0);
    const BulgeRing b = circle_two_arcs(0.0, 0.0, 5.0);
    arrangement::Policy policy;
    policy.kind = arrangement::Kind::Region;
    const arrangement::CurveGraph g = arrangement::build_curves({a, b}, policy);
    ASSERT_EQ(g.error, KernelError::None);
    ASSERT_EQ(g.arranged.size(), 2u);
    ASSERT_TRUE(g.arranged[0].vertices.size() >= 2);
    ASSERT_TRUE(g.arranged[1].vertices.size() >= 2);
    ASSERT_FALSE(g.edges.empty());
    return true;
}

TEST_CASE(A4e2_SharedReversedChordIsOneEdge) {
    BulgeRing a;
    a.vertices = {{0.0, 0.0}, {10.0, 0.0}, {10.0, 4.0}, {0.0, 4.0}};
    BulgeRing b;
    b.vertices = {{10.0, 0.0}, {0.0, 0.0}, {0.0, -4.0}, {10.0, -4.0}};
    arrangement::Policy policy;
    policy.kind = arrangement::Kind::Region;
    const arrangement::CurveGraph g = arrangement::build_curves({a, b}, policy);
    ASSERT_EQ(g.error, KernelError::None);
    ASSERT_EQ(undirected_edge_count(g, Point2D{0.0, 0.0}, Point2D{10.0, 0.0}), 1u);
    return true;
}

TEST_CASE(A4e2_AdjacentArcChordSelfIntersectionSplits) {
    BulgeRing ring;
    ring.vertices = {{0.0, 0.0}, {10.0, 0.0}, {5.0, -10.0}};
    ring.bulges = {1.0, 0.0, 0.0};
    arrangement::Policy policy;
    policy.kind = arrangement::Kind::Region;
    const arrangement::CurveGraph g = arrangement::build_curves({ring}, policy);
    ASSERT_EQ(g.error, KernelError::None);
    ASSERT_TRUE(g.nodes.size() > 4);
    bool found = false;
    for (const Point2D& p : g.nodes) {
        if (p.nearly_equals(Point2D{8.0, -4.0}, policy::GEOMETRIC_EPS)) {
            found = true;
        }
    }
    ASSERT_TRUE(found);
    return true;
}

TEST_CASE(A4e2_TangentCirclesOneHit) {
    Point2D h1{};
    Point2D h2{};
    const int n = arrangement::curve_pair_hits({-5.0, 0.0}, {5.0, 0.0}, 1.0, {5.0, 0.0},
                                               {15.0, 0.0}, 1.0, h1, h2);
    ASSERT_EQ(n, 1);
    ASSERT_TRUE(h1.nearly_equals(Point2D{5.0, 0.0}));
    return true;
}

TEST_CASE(A4e2_ArcIntersectionBudgetOverflowIs55) {
    const BulgeRing a = circle_two_arcs(0.0, 0.0, 5.0);
    const BulgeRing b = circle_two_arcs(6.0, 0.0, 5.0);
    arrangement::Policy policy;
    policy.kind = arrangement::Kind::Region;
    detail::WorkBudget tight{0, 8, false};
    arrangement::CurveGraph over;
    {
        detail::BudgetScope scope(tight);
        over = arrangement::build_curves({a, b}, policy);
    }
    ASSERT_EQ(over.error, KernelError::WorkBudgetExceeded);
    ASSERT_EQ(static_cast<std::uint8_t>(over.error), 55);
    ASSERT_TRUE(over.arranged.empty());
    ASSERT_TRUE(over.nodes.empty());
    return true;
}

TEST_CASE(A4e2_EightDigitArcIntersection) {
    const double cx = 12345678.0;
    const BulgeRing a = circle_two_arcs(cx, 0.0, 5.0);
    const BulgeRing b = circle_two_arcs(cx + 6.0, 0.0, 5.0);
    arrangement::Policy policy;
    policy.kind = arrangement::Kind::Region;
    const arrangement::CurveGraph g = arrangement::build_curves({a, b}, policy);
    ASSERT_EQ(g.error, KernelError::None);
    Point2D h1{};
    Point2D h2{};
    int n = 0;
    ASSERT_TRUE(Geometry::intersect_circle_circle({cx, 0.0}, 5.0, {cx + 6.0, 0.0}, 5.0, h1, h2, n));
    ASSERT_EQ(n, 2);
    ASSERT_TRUE(ring_has_point(g.arranged[0], h1) && ring_has_point(g.arranged[0], h2));
    return true;
}

TEST_CASE(A4e2_ArcBoxOutsideEnvelopeRejected) {
    BulgeRing ring;
    ring.vertices = {{1.0e8, 0.0}, {1.0e8, 10.0}};
    ring.bulges = {1.0, 1.0};
    arrangement::Policy policy;
    policy.kind = arrangement::Kind::Region;
    const arrangement::CurveGraph g = arrangement::build_curves({ring}, policy);
    ASSERT_EQ(g.error, KernelError::CoordinateOutOfRange);
    return true;
}

TEST_CASE(A4e2_BulgeZeroSquareDoesNotSplit) {
    BulgeRing square = chord_square();
    square.bulges = {0.0, 0.0, 0.0, 0.0};
    arrangement::Policy policy;
    policy.kind = arrangement::Kind::Region;
    const arrangement::CurveGraph g = arrangement::build_curves({square}, policy);
    ASSERT_EQ(g.error, KernelError::None);
    ASSERT_EQ(g.arranged.size(), 1u);
    ASSERT_EQ(g.arranged[0].vertices.size(), 4u);
    return true;
}

TEST_CASE(A4e2_TwoCircleUnionAndIntersectionTrace) {
    const BulgeRing a = circle_two_arcs(0.0, 0.0, 5.0);
    const BulgeRing b = circle_two_arcs(6.0, 0.0, 5.0);
    const arrangement::CurveBoolResult uni =
        arrangement::curve_boolean_arranged(a, b, PolygonBoolOp::Union);
    ASSERT_EQ(uni.error, KernelError::None);
    ASSERT_FALSE(uni.loops.empty());
    const arrangement::CurveBoolResult hit =
        arrangement::curve_boolean_arranged(a, b, PolygonBoolOp::Intersection);
    ASSERT_EQ(hit.error, KernelError::None);
    ASSERT_FALSE(hit.loops.empty());
    bool union_has_arc = false;
    for (const BulgeRing& loop : uni.loops) {
        for (const double bulge : loop.bulges) {
            if (bulge > policy::GEOMETRIC_EPS || bulge < -policy::GEOMETRIC_EPS) {
                union_has_arc = true;
            }
        }
    }
    ASSERT_TRUE(union_has_arc);
    return true;
}

TEST_CASE(A4e2_ThinCrescentDifferenceKeepsPositiveArea) {
    const BulgeRing a = circle_two_arcs(0.0, 0.0, 5.0);
    const BulgeRing b = circle_two_arcs(3.0e-6, 0.0, 5.0);
    const arrangement::CurveBoolResult diff =
        arrangement::curve_boolean_arranged(a, b, PolygonBoolOp::Difference);
    ASSERT_EQ(diff.error, KernelError::None);
    ASSERT_FALSE(diff.loops.empty());
    double area = 0.0;
    for (const BulgeRing& loop : diff.loops) {
        area += Geometry::bulge_ring_signed_area(loop.vertices, loop.bulges);
    }
    ASSERT_TRUE(area > 1.0e-5);
    ASSERT_TRUE(area < 5.0e-5);
    return true;
}

TEST_CASE(A4e2_ExternalTangentCirclesUnionKeepsTwoLoops) {
    const BulgeRing a = circle_two_arcs(0.0, 0.0, 5.0);
    const BulgeRing b = circle_two_arcs(10.0, 0.0, 5.0);
    const arrangement::CurveBoolResult uni =
        arrangement::curve_boolean_arranged(a, b, PolygonBoolOp::Union);
    ASSERT_EQ(uni.error, KernelError::None);
    ASSERT_EQ(uni.loops.size(), 2u);
    return true;
}

TEST_CASE(A4e2_InternalTangentCirclesDifferenceKeepsTwoLoops) {
    const BulgeRing outer = circle_two_arcs(0.0, 0.0, 10.0);
    const BulgeRing inner = circle_two_arcs(5.0, 0.0, 5.0);
    const arrangement::CurveBoolResult diff =
        arrangement::curve_boolean_arranged(outer, inner, PolygonBoolOp::Difference);
    ASSERT_EQ(diff.error, KernelError::None);
    ASSERT_EQ(diff.loops.size(), 2u);
    return true;
}
