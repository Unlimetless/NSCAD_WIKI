// NSCAD 2D CAD Kernel - Hatch Fill Rule Tests
// compute_hatch_fill collected the scanline crossings and always paired them
// ([x0,x1],[x2,x3]), which is the even-odd rule. HatchKernel::rule was never
// read, so a NonZeroWinding hatch was silently filled as even-odd. The engine
// now honours the rule: under NonZeroWinding a region is inside where the
// signed crossing count is not zero, which means a hole must run opposite to
// its outer loop to stay empty.
#include "test_framework.h"
#include "kernel.h"
#include "nscad/geometry.hpp"
#include "nscad/hatch.hpp"
#include <cmath>
#include <cstddef>
#include <vector>

using namespace nscad::kernel;

namespace {

// A patterned hatch kernel (not solid) with the requested fill rule.
// The GRID pattern is a builtin line pattern (0 and 90 degree families,
// 5.0 spacing at scale 1.0) and is the pattern used by the existing hatch
// tests.
HatchKernel make_hatch(HatchRule rule) {
    HatchKernel hk;
    hk.pattern_id = "GRID";
    hk.flags = HATCH_NONE;
    hk.scale = 1.0;
    hk.angle_rad = 0.0;
    hk.rule = rule;
    return hk;
}

// Counter-clockwise square, the winding of an outer boundary.
Polygon2D ccw_square(double lo, double hi) {
    return Polygon2D({{lo, lo}, {hi, lo}, {hi, hi}, {lo, hi}});
}

// Clockwise square, the winding a hole needs under the non-zero rule.
Polygon2D cw_square(double lo, double hi) {
    return Polygon2D({{lo, lo}, {lo, hi}, {hi, hi}, {hi, lo}});
}

// Total length of all emitted hatch segments.
double total_length(const HatchResult& res) {
    double sum = 0.0;
    for (const auto& seg : res.segments) {
        const double dx = seg.p2.x - seg.p1.x;
        const double dy = seg.p2.y - seg.p1.y;
        sum += std::sqrt(dx * dx + dy * dy);
    }
    return sum;
}

// True when the point lies strictly inside the open box.
bool strictly_inside(const Point2D& p, double min_x, double min_y,
                     double max_x, double max_y) {
    return p.x > min_x && p.x < max_x && p.y > min_y && p.y < max_y;
}

// True when the midpoint of at least one segment lies strictly inside the box.
bool has_midpoint_inside(const HatchResult& res, double min_x, double min_y,
                         double max_x, double max_y) {
    for (const auto& seg : res.segments) {
        const Point2D mid{(seg.p1.x + seg.p2.x) * 0.5, (seg.p1.y + seg.p2.y) * 0.5};
        if (strictly_inside(mid, min_x, min_y, max_x, max_y)) return true;
    }
    return false;
}

} // namespace


// 1. A hole with the same orientation as its outer loop. Under the even-odd
// rule the inner area is empty, under the non-zero winding rule the crossing
// count inside the inner square is 2 (not zero), so it is filled.
TEST_CASE(HatchRule_SameDirectionNested_NonZeroFillsInner) {
    HatchKernel even_hk = make_hatch(HatchRule::EvenOdd);
    PolygonWithHoles even_pwh;
    even_pwh.outer = ccw_square(0.0, 10.0);
    even_pwh.holes.push_back(ccw_square(3.0, 7.0));
    even_hk.boundary_loops.push_back(even_pwh);

    HatchKernel nonzero_hk = make_hatch(HatchRule::NonZeroWinding);
    PolygonWithHoles nonzero_pwh;
    nonzero_pwh.outer = ccw_square(0.0, 10.0);
    nonzero_pwh.holes.push_back(ccw_square(3.0, 7.0));
    nonzero_hk.boundary_loops.push_back(nonzero_pwh);

    const HatchResult even_res = compute_hatch_fill(even_hk);
    const HatchResult nonzero_res = compute_hatch_fill(nonzero_hk);

    ASSERT_TRUE(even_res.error == KernelError::None);
    ASSERT_TRUE(nonzero_res.error == KernelError::None);
    ASSERT_TRUE(!even_res.segments.empty());
    ASSERT_TRUE(!nonzero_res.segments.empty());

    // Even-odd: the inner 4x4 area carries no hatch line.
    ASSERT_FALSE(has_midpoint_inside(even_res, 3.0, 3.0, 7.0, 7.0));

    // Non-zero winding: the inner square is filled, because the hole runs
    // the same way as its outer loop and the crossing count stays 2 there.
    ASSERT_TRUE(has_midpoint_inside(nonzero_res, 3.0, 3.0, 7.0, 7.0));

    // More material is hatched under the non-zero rule.
    ASSERT_TRUE(total_length(nonzero_res) > total_length(even_res));

    return true;
}

// 2. A hole that runs opposite to its outer loop. Under the non-zero winding
// rule the crossing count inside the hole is 0, so the hole stays empty and
// the result is identical to the even-odd result.
TEST_CASE(HatchRule_OppositeHole_SameAsEvenOdd) {
    HatchKernel even_hk = make_hatch(HatchRule::EvenOdd);
    PolygonWithHoles even_pwh;
    even_pwh.outer = ccw_square(0.0, 10.0);
    even_pwh.holes.push_back(cw_square(3.0, 7.0));
    even_hk.boundary_loops.push_back(even_pwh);

    HatchKernel nonzero_hk = make_hatch(HatchRule::NonZeroWinding);
    PolygonWithHoles nonzero_pwh;
    nonzero_pwh.outer = ccw_square(0.0, 10.0);
    nonzero_pwh.holes.push_back(cw_square(3.0, 7.0));
    nonzero_hk.boundary_loops.push_back(nonzero_pwh);

    const HatchResult even_res = compute_hatch_fill(even_hk);
    const HatchResult nonzero_res = compute_hatch_fill(nonzero_hk);

    ASSERT_TRUE(even_res.error == KernelError::None);
    ASSERT_TRUE(nonzero_res.error == KernelError::None);

    ASSERT_EQ(nonzero_res.segments.size(), even_res.segments.size());
    ASSERT_NEAR(total_length(nonzero_res), total_length(even_res), 1e-6);

    // The hole stays empty under both rules.
    ASSERT_FALSE(has_midpoint_inside(even_res, 3.0, 3.0, 7.0, 7.0));
    ASSERT_FALSE(has_midpoint_inside(nonzero_res, 3.0, 3.0, 7.0, 7.0));

    return true;
}

// 3. A single loop has no nested region: both rules produce the same fill.
TEST_CASE(HatchRule_SingleLoop_Unchanged) {
    HatchKernel even_hk = make_hatch(HatchRule::EvenOdd);
    PolygonWithHoles even_pwh;
    even_pwh.outer = ccw_square(0.0, 10.0);
    even_hk.boundary_loops.push_back(even_pwh);

    HatchKernel nonzero_hk = make_hatch(HatchRule::NonZeroWinding);
    PolygonWithHoles nonzero_pwh;
    nonzero_pwh.outer = ccw_square(0.0, 10.0);
    nonzero_hk.boundary_loops.push_back(nonzero_pwh);

    const HatchResult even_res = compute_hatch_fill(even_hk);
    const HatchResult nonzero_res = compute_hatch_fill(nonzero_hk);

    ASSERT_TRUE(even_res.error == KernelError::None);
    ASSERT_TRUE(nonzero_res.error == KernelError::None);

    ASSERT_TRUE(!even_res.segments.empty());
    ASSERT_EQ(nonzero_res.segments.size(), even_res.segments.size());
    ASSERT_NEAR(total_length(nonzero_res), total_length(even_res), 1e-6);

    return true;
}
