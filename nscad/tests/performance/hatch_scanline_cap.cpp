// NSCAD 2D CAD Kernel - Hatch Scanline Cap Tests
// The per-pattern-line scanline cap (policy::MAX_HATCH_SCANLINES_PER_PATTERN_LINE
// = 10000) is a number of scanlines. The engine loop over the scanline index is
// inclusive ("for (k = k_start; k <= k_end; ++k)"), so the number of scanlines
// that actually run is k_end - k_start + 1. The old guard compared
// (k_end - k_start) against the cap, so a clipped pattern line ran up to
// MAX + 1 = 10001 scanlines, and a range of exactly MAX + 1 scanlines was
// neither clipped nor reported at all.
// The cap is now applied as a line count: the pattern line is clipped to at
// most MAX scanlines and the clipping is reported.
//
// The scanline index range is also exact now. The old range was
// k_start = floor((y_min - base_y) / spacing) and
// k_end = ceil((y_max - base_y) / spacing), which covered one scanline below
// y_min and one above y_max; those two indices could never produce geometry
// (the loop skipped them) but they were counted against the cap. The exact
// range uses the same epsilon window as the loop:
//   k_start = ceil((y_min - GEOMETRIC_EPS - base_y) / spacing)
//   k_end   = floor((y_max + GEOMETRIC_EPS - base_y) / spacing)
// so the cap counts only scanlines that can really produce geometry.
#include "test_framework.h"
#include "kernel.h"
#include "nscad/geometry.hpp"
#include "nscad/hatch.hpp"
#include "nscad/precision.hpp"
#include "nscad/limits.hpp"
#include <cmath>
#include <cstddef>

using namespace nscad::kernel;

namespace {

// A single-line patterned hatch kernel (not solid).
// ANSI31 is the builtin single line family pattern: one line family at
// 45 degrees with a 3.175 spacing at scale 1.0. The global angle is set to
// -45 degrees so that the effective line angle becomes exactly 0 degrees:
// the pattern lines are then axis aligned and horizontal, which makes the
// geometry of the test easy to reason about (one scanline = one horizontal
// line, one segment per line through the rectangle).
HatchKernel make_single_line_hatch(double scale) {
    HatchKernel hk;
    hk.pattern_id = "ANSI31";
    hk.flags = HATCH_NONE;
    hk.scale = scale;
    hk.angle_rad = -PI * 0.25;  // 45 deg pattern line rotated back to 0 deg
    hk.rule = HatchRule::EvenOdd;
    return hk;
}

// A tall thin rectangle: width 1 (x), height h (y). Counter-clockwise.
PolygonWithHoles tall_thin_rect(double h) {
    PolygonWithHoles pwh;
    pwh.outer = Polygon2D({{0.0, 0.0}, {1.0, 0.0}, {1.0, h}, {0.0, h}});
    return pwh;
}

// An axis aligned rectangle with the given bounds. Counter-clockwise.
PolygonWithHoles rect_between(double x_lo, double x_hi, double y_lo, double y_hi) {
    PolygonWithHoles pwh;
    pwh.outer = Polygon2D({{x_lo, y_lo}, {x_hi, y_lo}, {x_hi, y_hi}, {x_lo, y_hi}});
    return pwh;
}

} // namespace


// 1. A pattern line that would need far more scanlines than the cap allows
//    must emit exactly MAX scanlines (one segment per scanline through the
//    rectangle) and must report the clipping.
TEST_CASE(HatchScanlineCap_ExactlyMax) {
    // Scale 1e-4 gives a line spacing of 3.175e-4; the 10 unit tall
    // rectangle therefore needs about 10 / 3.175e-4 = 31496 scanlines, far
    // more than the 10000 scanline cap.
    const double scale = 1e-4;
    const double height = 10.0;

    HatchKernel hk = make_single_line_hatch(scale);
    hk.boundary_loops.push_back(tall_thin_rect(height));

    const HatchResult res = compute_hatch_fill(hk);

    ASSERT_TRUE(res.error == KernelError::None);
    ASSERT_TRUE(!res.is_solid);

    // The cap is a scanline count and every scanline yields exactly one
    // segment through the rectangle. The exact index range guarantees that
    // all MAX scanlines lie inside the rectangle: the first one is the bottom
    // edge line (inside the epsilon window) and the last one is still far
    // below the top edge, so the segment count is exactly the cap.
    ASSERT_EQ(res.segments.size(),
              static_cast<std::size_t>(policy::MAX_HATCH_SCANLINES_PER_PATTERN_LINE));

    // The clipping is never silent: one pattern line was clipped and the
    // result is marked as truncated.
    ASSERT_EQ(res.clipped_pattern_lines, std::size_t{1});
    ASSERT_TRUE(res.truncated);
    ASSERT_EQ(res.dropped_pattern_lines, std::size_t{0});

    return true;
}

// 2. A small rectangle is not affected by the cap: it needs only a few
//    scanlines, so nothing is clipped and the segment count is unchanged.
TEST_CASE(HatchScanlineCap_SmallUnchanged) {
    // Scale 1.0 gives a line spacing of 3.175 and the 30 unit tall
    // rectangle spans y in [0, 30].
    // The exact index range is
    //   k_start = ceil((y_min - EPS - base_y) / spacing)
    //           = ceil((0 - 1e-6 - 0) / 3.175) = ceil(-3.15e-7) = 0
    //   k_end   = floor((y_max + EPS - base_y) / spacing)
    //           = floor((30 + 1e-6 - 0) / 3.175) = floor(9.44882) = 9
    // so the scanline index runs from 0 to 9 (10 scanlines in the inclusive
    // loop). The old range gave k_start = 0 and k_end = 10; the index 10
    // (y = 31.75) is above the top edge and can never produce geometry.
    // The scanline at index 0 lies exactly on the bottom edge of the
    // rectangle: it is inside the epsilon window, the left and the right
    // edge are both crossed there, and this forms one segment spanning the
    // full width of 1. The scanlines at index 1..9 lie strictly inside the
    // rectangle and are crossed by the left and the right edge as well, one
    // segment each. Hence exactly 10 segments are emitted.
    const double scale = 1.0;
    const double height = 30.0;
    const double spacing = 3.175 * scale;  // ANSI31 line spacing at scale 1.0

    HatchKernel hk = make_single_line_hatch(scale);
    hk.boundary_loops.push_back(tall_thin_rect(height));

    const HatchResult res = compute_hatch_fill(hk);

    ASSERT_TRUE(res.error == KernelError::None);

    // Expected count recomputed from the exact index range.
    const double lo = (0.0 - policy::GEOMETRIC_EPS) / spacing;
    const double hi = (height + policy::GEOMETRIC_EPS) / spacing;
    const std::size_t expected = static_cast<std::size_t>(std::floor(hi) - std::ceil(lo)) + 1u;
    ASSERT_EQ(expected, std::size_t{10});
    ASSERT_EQ(res.segments.size(), expected);

    // No clipping, no dropping, no truncation.
    ASSERT_FALSE(res.truncated);
    ASSERT_EQ(res.clipped_pattern_lines, std::size_t{0});
    ASSERT_EQ(res.dropped_pattern_lines, std::size_t{0});

    return true;
}

// 3. The scanline index range is exact: only the scanlines that lie inside
//    the shape are generated, so the segment count can be counted by hand.
TEST_CASE(HatchScanlineCap_RangeIsExact) {
    // Scale 1.0/3.175 gives a line spacing of 1.0 (the ANSI31 spacing 3.175
    // times the scale). The rectangle spans y in [0.5, 10.5].
    const double scale = 1.0 / 3.175;
    const double spacing = 3.175 * scale;  // 1.0 up to rounding
    const double y_lo = 0.5;
    const double y_hi = 10.5;
    ASSERT_NEAR(spacing, 1.0, 1e-12);

    HatchKernel hk = make_single_line_hatch(scale);
    hk.boundary_loops.push_back(rect_between(0.0, 1.0, y_lo, y_hi));

    const HatchResult res = compute_hatch_fill(hk);

    ASSERT_TRUE(res.error == KernelError::None);

    // Hand count of the scanlines inside [y_lo - EPS, y_hi + EPS]:
    //   k = 0  -> y =  0.0  below the rectangle, outside
    //   k = 1  -> y =  1.0  inside
    //   ...
    //   k = 10 -> y = 10.0  inside
    //   k = 11 -> y = 11.0  above the rectangle, outside
    // So exactly the indices 1..10 are inside: 10 scanlines, and every one of
    // them crosses the left and the right edge of the rectangle, which yields
    // exactly one segment each.
    const std::size_t expected = 10u;
    ASSERT_EQ(res.segments.size(), expected);

    // The two out-of-range indices are not generated at all: nothing is
    // clipped, dropped or truncated.
    ASSERT_FALSE(res.truncated);
    ASSERT_EQ(res.clipped_pattern_lines, std::size_t{0});
    ASSERT_EQ(res.dropped_pattern_lines, std::size_t{0});

    return true;
}
