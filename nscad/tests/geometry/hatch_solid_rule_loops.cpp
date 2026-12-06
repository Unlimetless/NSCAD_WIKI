// NSCAD 2D CAD Kernel - Solid Hatch Fill Rule And Boundary Loops
//
// These are REGRESSION TESTS for
//
// What fixes: compute_hatch_fill returned only is_solid = true for a
// SOLID fill. HatchResult carried neither the fill rule (EvenOdd /
// NonZeroWinding) nor the validated boundary loops, so a renderer could not
// know which region to paint. Nested or overlapping loops are filled
// differently under the two rules, so the missing information was a real
// ambiguity, not a cosmetic one.
//
// Without every test below FAILS: HatchResult has no rule member
// and no fill_loops member, so the result of compute_hatch_fill says nothing
// about the region to paint.
//
// Test geometry:
//     HatchSolid_EvenOdd_RuleAndLoops: a 10x10 outer square (CCW) with a
//         4x4 hole; the fill must report the EvenOdd rule and both loops.
//     HatchSolid_NonZero_RulePreserved: the same input with the
//         NonZeroWinding rule; the rule must survive unchanged.
//     HatchSolid_TwoShapes_LoopOrder: two disjoint outer squares; the two
//         loops must be reported in input order.
//     HatchSolid_InvalidBoundary_NoLoops: an outer loop with only two
//         vertices; the input must be rejected and no loops reported.
#include "test_framework.h"
#include "kernel.h"
#include "nscad/hatch.hpp"
#include <cmath>
#include <cstddef>
#include <vector>

using namespace nscad::kernel;

namespace {

// Counter-clockwise axis aligned square.
std::vector<Point2D> sq(double x0, double y0, double x1, double y1) {
    return {{x0, y0}, {x1, y0}, {x1, y1}, {x0, y1}};
}

// Absolute coordinate tolerance for the unit scale shapes used here.
constexpr double kPosTol = 1e-12;

// True when both polygons have the same vertex count and the same
// coordinates (in the same order) within the coordinate tolerance.
bool same_loop(const Polygon2D& a, const Polygon2D& b) {
    if (a.size() != b.size()) {
        return false;
    }
    for (std::size_t i = 0; i < a.size(); ++i) {
        if (std::abs(a[i].x - b[i].x) > kPosTol ||
            std::abs(a[i].y - b[i].y) > kPosTol) {
            return false;
        }
    }
    return true;
}

} // namespace

TEST_CASE(HatchSolid_EvenOdd_RuleAndLoops) {
    const std::vector<Point2D> outer_v = sq(0.0, 0.0, 10.0, 10.0);
    const std::vector<Point2D> hole_v = sq(3.0, 3.0, 7.0, 7.0);

    HatchKernel hk;
    hk.pattern_id = "SOLID";
    hk.rule = HatchRule::EvenOdd;
    hk.flags = HATCH_SOLID;
    hk.boundary_loops.push_back(PolygonWithHoles{Polygon2D(outer_v),
                                                 {Polygon2D(hole_v)}});

    const HatchResult res = compute_hatch_fill(hk);

    ASSERT_TRUE(res.error == KernelError::None);
    ASSERT_TRUE(res.is_solid);
    ASSERT_TRUE(res.rule == HatchRule::EvenOdd);
    ASSERT_EQ(res.fill_loops.size(), std::size_t{2});
    ASSERT_TRUE(same_loop(res.fill_loops[0], Polygon2D(outer_v)));
    ASSERT_TRUE(same_loop(res.fill_loops[1], Polygon2D(hole_v)));
    return true;
}

TEST_CASE(HatchSolid_NonZero_RulePreserved) {
    const std::vector<Point2D> outer_v = sq(0.0, 0.0, 10.0, 10.0);
    const std::vector<Point2D> hole_v = sq(3.0, 3.0, 7.0, 7.0);

    HatchKernel hk;
    hk.pattern_id = "SOLID";
    hk.rule = HatchRule::NonZeroWinding;
    hk.flags = HATCH_SOLID;
    hk.boundary_loops.push_back(PolygonWithHoles{Polygon2D(outer_v),
                                                 {Polygon2D(hole_v)}});

    const HatchResult res = compute_hatch_fill(hk);

    ASSERT_TRUE(res.error == KernelError::None);
    ASSERT_TRUE(res.is_solid);
    ASSERT_TRUE(res.rule == HatchRule::NonZeroWinding);
    ASSERT_EQ(res.fill_loops.size(), std::size_t{2});
    return true;
}

TEST_CASE(HatchSolid_TwoShapes_LoopOrder) {
    const std::vector<Point2D> first_v = sq(0.0, 0.0, 4.0, 4.0);
    const std::vector<Point2D> second_v = sq(10.0, 10.0, 14.0, 14.0);

    HatchKernel hk;
    hk.pattern_id = "SOLID";
    hk.rule = HatchRule::EvenOdd;
    hk.flags = HATCH_SOLID;
    hk.boundary_loops.push_back(PolygonWithHoles{Polygon2D(first_v), {}});
    hk.boundary_loops.push_back(PolygonWithHoles{Polygon2D(second_v), {}});

    const HatchResult res = compute_hatch_fill(hk);

    ASSERT_TRUE(res.error == KernelError::None);
    ASSERT_TRUE(res.is_solid);
    ASSERT_EQ(res.fill_loops.size(), std::size_t{2});
    ASSERT_TRUE(same_loop(res.fill_loops[0], Polygon2D(first_v)));
    ASSERT_TRUE(same_loop(res.fill_loops[1], Polygon2D(second_v)));
    return true;
}

TEST_CASE(HatchSolid_InvalidBoundary_NoLoops) {
    // An outer loop with only two vertices can never be a valid polygon.
    const std::vector<Point2D> broken_v = {{0.0, 0.0}, {10.0, 10.0}};

    HatchKernel hk;
    hk.pattern_id = "SOLID";
    hk.rule = HatchRule::EvenOdd;
    hk.flags = HATCH_SOLID;
    hk.boundary_loops.push_back(PolygonWithHoles{Polygon2D(broken_v), {}});

    const HatchResult res = compute_hatch_fill(hk);

    ASSERT_TRUE(res.error != KernelError::None);
    ASSERT_FALSE(res.is_solid);
    ASSERT_TRUE(res.fill_loops.empty());
    return true;
}
