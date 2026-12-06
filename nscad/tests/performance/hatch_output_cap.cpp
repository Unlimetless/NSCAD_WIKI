// NSCAD 2D CAD Kernel - whole-hatch output and work cap tests
//
// the hatch engine capped scanlines per pattern line
// (10000) but not the whole fill. Every scanline tests every boundary edge
// and emits one segment per inside interval, so a comb shaped boundary
// could produce millions of segments, and a many-vertex boundary could cost
// hundreds of millions of edge tests, without any report. Two whole-hatch
// caps now exist (policy::MAX_HATCH_SEGMENTS, policy::MAX_HATCH_EDGE_TESTS).
// Hitting either stops the fill, keeps what was emitted, and sets
// output_capped and truncated.
#include "test_framework.h"
#include "kernel.h"
#include "nscad/geometry.hpp"
#include "nscad/hatch.hpp"
#include "nscad/policy.hpp"

#include <cmath>
#include <cstddef>
#include <vector>

using namespace nscad::kernel;

namespace {

// ANSI31 (one line family, 45 deg, spacing 3.175 * scale) rotated back to
// horizontal scanlines.
HatchKernel horizontal_hatch(double scale) {
    HatchKernel hk;
    hk.pattern_id = "ANSI31";
    hk.flags = HATCH_NONE;
    hk.scale = scale;
    hk.angle_rad = -PI * 0.25;
    hk.rule = HatchRule::EvenOdd;
    return hk;
}

// Comb: a base strip y in [-1, 0] and `teeth` teeth of width 1 and height h
// at x in [2i, 2i + 1]. Counter-clockwise. Each scanline above y = 0
// crosses every tooth, so it emits `teeth` segments.
Polygon2D comb(std::size_t teeth, double h) {
    std::vector<Point2D> v;
    const double right = 2.0 * static_cast<double>(teeth) - 1.0;
    v.push_back({0.0, -1.0});
    v.push_back({right, -1.0});
    for (std::size_t j = teeth; j-- > 0;) {
        const double x0 = 2.0 * static_cast<double>(j);
        v.push_back({x0 + 1.0, h});
        v.push_back({x0, h});
        if (j > 0) {
            v.push_back({x0, 0.0});
            v.push_back({x0 - 1.0, 0.0});
        }
    }
    return Polygon2D(v);
}

Polygon2D circle(std::size_t n, double r) {
    std::vector<Point2D> v;
    v.reserve(n);
    for (std::size_t i = 0; i < n; ++i) {
        const double a = 6.283185307179586 * static_cast<double>(i) / static_cast<double>(n);
        v.push_back({r * std::cos(a), r * std::sin(a)});
    }
    return Polygon2D(v);
}

} // namespace

// 1) Comb with 150 teeth and about 9000 scanlines (below the per-line
//    scanline cap) asks for about 1.35M segments: the fill must stop at
//    MAX_HATCH_SEGMENTS and report it. (Old code: 1.35M segments,
//    truncated == false.)
TEST_CASE(HatchOutputCap_SegmentCapIsReported) {
    HatchKernel hk = horizontal_hatch(0.01);   // spacing 0.03175
    PolygonWithHoles pwh;
    pwh.outer = comb(150, 284.0);              // ~8976 scanlines
    hk.boundary_loops.push_back(pwh);

    const HatchResult res = compute_hatch_fill(hk);
    ASSERT_TRUE(res.error == KernelError::None);
    ASSERT_EQ(res.clipped_pattern_lines, std::size_t{0});
    ASSERT_TRUE(res.output_capped);
    ASSERT_TRUE(res.truncated);
    ASSERT_EQ(res.segments.size(), policy::MAX_HATCH_SEGMENTS);
    return true;
}

// 2) A 15000-vertex circle with about 9000 scanlines needs about 1.35e8
//    edge tests: the fill must stop at MAX_HATCH_EDGE_TESTS and report it.
//    (Old code: all scanlines ran, truncated == false.)
TEST_CASE(HatchOutputCap_WorkCapIsReported) {
    HatchKernel hk = horizontal_hatch(0.0007);  // spacing 0.0022225
    PolygonWithHoles pwh;
    pwh.outer = circle(15000, 10.0);             // ~8999 scanlines
    hk.boundary_loops.push_back(pwh);

    const HatchResult res = compute_hatch_fill(hk);
    ASSERT_TRUE(res.error == KernelError::None);
    ASSERT_EQ(res.clipped_pattern_lines, std::size_t{0});
    ASSERT_TRUE(res.output_capped);
    ASSERT_TRUE(res.truncated);
    // floor(1e8 / 15000) = 6666 scanlines ran, one segment each.
    ASSERT_EQ(res.segments.size(), std::size_t{6666});
    return true;
}

// 3) A normal space hatch (6 x 4 space, ANSI31 at scale 1) is not affected.
TEST_CASE(HatchOutputCap_OutlineUnaffected) {
    HatchKernel hk = horizontal_hatch(1.0);
    PolygonWithHoles pwh;
    pwh.outer = Polygon2D({{0.0, 0.0}, {6.0, 0.0}, {6.0, 4.0}, {0.0, 4.0}});
    hk.boundary_loops.push_back(pwh);

    const HatchResult res = compute_hatch_fill(hk);
    ASSERT_TRUE(res.error == KernelError::None);
    ASSERT_FALSE(res.output_capped);
    ASSERT_FALSE(res.truncated);
    ASSERT_EQ(res.segments.size(), std::size_t{2});   // scanlines y = 0 and y = 3.175
    return true;
}
