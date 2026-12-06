// NSCAD 2D CAD Kernel - Douglas-Peucker LOD Unit Tests
#include "test_framework.h"
#include "kernel.h"
#include <cmath>
#include <cstdint>
#include <vector>

using namespace nscad::kernel;

namespace {

// Deterministic LCG noise in [-1.0, +1.0): no <random> dependency, the
// generated input is reproducible across runs and sanitizer builds.
[[nodiscard]] double lcg_noise(uint32_t& state) noexcept {
    state = state * 1664525u + 1013904223u;
    return static_cast<double>(state >> 9) / 4194304.0 - 1.0;
}

} // namespace

// 1. Collinear interior vertices reduce to the two endpoints
TEST_CASE(Simplify_CollinearPoints_ReducesToEndpoints) {
    std::vector<Point2D> line;
    for (int i = 0; i <= 10; ++i) {
        line.push_back(Point2D{static_cast<double>(i), 2.0 * static_cast<double>(i)});
    }
    const std::vector<Point2D> out = simplify_dp(line, 1e-6).points;
    ASSERT_EQ(out.size(), std::size_t{2});
    ASSERT_NEAR(out[0].x, 0.0, 1e-9);
    ASSERT_NEAR(out[0].y, 0.0, 1e-9);
    ASSERT_NEAR(out[1].x, 10.0, 1e-9);
    ASSERT_NEAR(out[1].y, 20.0, 1e-9);
    return true;
}

// 2. Corners above epsilon survive; wiggles below epsilon are dropped
TEST_CASE(Simplify_CornersAboveEpsilon_Preserved) {
    // (a) Sub-epsilon bump: a 0.1 plateau against epsilon 0.5 -> endpoints.
    const std::vector<Point2D> bump = {
        {0.0, 0.0}, {1.0, 0.1}, {2.0, 0.1}, {3.0, 0.1},
        {4.0, 0.0}, {5.0, 0.0}, {6.0, 0.0},
    };
    const std::vector<Point2D> flat = simplify_dp(bump, 0.5).points;
    ASSERT_EQ(flat.size(), std::size_t{2});
    ASSERT_NEAR(flat[0].x, 0.0, 1e-9);
    ASSERT_NEAR(flat[1].x, 6.0, 1e-9);

    // (b) Spike above epsilon: the deviation-2 corner survives while the
    // on-flank sub-epsilon wiggle (5, 0.05) is dropped (5 -> 4 vertices).
    const std::vector<Point2D> spike = {
        {0.0, 0.0}, {2.0, 2.0}, {4.0, 0.0}, {5.0, 0.05}, {6.0, 0.0},
    };
    const std::vector<Point2D> kept = simplify_dp(spike, 0.5).points;
    ASSERT_EQ(kept.size(), std::size_t{4});
    ASSERT_NEAR(kept[1].x, 2.0, 1e-9);
    ASSERT_NEAR(kept[1].y, 2.0, 1e-9);
    ASSERT_NEAR(kept[3].x, 6.0, 1e-9);

    // (c) Closed ring: the 8-vertex square reduces to exactly its four
    // corners, in ring order (edge midpoints lie on the post-split chords).
    const std::vector<Point2D> square = {
        {0.0, 0.0}, {1.0, 0.0}, {2.0, 0.0}, {2.0, 1.0},
        {2.0, 2.0}, {1.0, 2.0}, {0.0, 2.0}, {0.0, 1.0},
    };
    const std::vector<Point2D> ring = simplify_dp_closed(square, 0.5).points;
    ASSERT_EQ(ring.size(), std::size_t{4});
    ASSERT_NEAR(ring[0].x, 0.0, 1e-9);
    ASSERT_NEAR(ring[0].y, 0.0, 1e-9);
    ASSERT_NEAR(ring[1].x, 2.0, 1e-9);
    ASSERT_NEAR(ring[1].y, 0.0, 1e-9);
    ASSERT_NEAR(ring[2].x, 2.0, 1e-9);
    ASSERT_NEAR(ring[2].y, 2.0, 1e-9);
    ASSERT_NEAR(ring[3].x, 0.0, 1e-9);
    ASSERT_NEAR(ring[3].y, 2.0, 1e-9);
    return true;
}

// 3. Empty input -> empty output (plus single-vertex passthrough)
TEST_CASE(Simplify_EmptyInput_EmptyOutput) {
    std::vector<Point2D> empty;
    ASSERT_EQ(simplify_dp(empty, 1.0).points.size(), std::size_t{0});
    ASSERT_EQ(simplify_dp_closed(empty, 1.0).points.size(), std::size_t{0});

    const std::vector<Point2D> single{Point2D{3.0, 4.0}};
    ASSERT_EQ(simplify_dp(single, 1.0).points.size(), std::size_t{1});
    ASSERT_EQ(simplify_dp_closed(single, 1.0).points.size(), std::size_t{1});
    return true;
}

// 4. Two points pass through unchanged
TEST_CASE(Simplify_TwoPoints_NoChange) {
    const std::vector<Point2D> two{Point2D{-1.0, 2.0}, Point2D{5.0, 7.0}};
    const std::vector<Point2D> out = simplify_dp(two, 0.0).points;
    ASSERT_EQ(out.size(), std::size_t{2});
    ASSERT_NEAR(out[0].x, -1.0, 1e-12);
    ASSERT_NEAR(out[0].y, 2.0, 1e-12);
    ASSERT_NEAR(out[1].x, 5.0, 1e-12);
    ASSERT_NEAR(out[1].y, 7.0, 1e-12);
    return true;
}

// 5. A 10k-vertex ring is reduced and keeps a non-collapsed shape
TEST_CASE(Simplify_10kVertices_Correctness) {
    constexpr std::size_t N = 10000;
    std::vector<Point2D> pts;
    pts.reserve(N);
    uint32_t state = 12345u;
    for (std::size_t i = 0; i < N; ++i) {
        const double angle = (TWO_PI * static_cast<double>(i)) / static_cast<double>(N);
        const double r = 100.0 + 0.05 * lcg_noise(state);
        pts.push_back(Point2D{r * std::cos(angle), r * std::sin(angle)});
    }

    const std::vector<Point2D> out = simplify_dp(pts, 0.5).points;
    ASSERT_TRUE(out.size() >= 3);        // shape survives (not collapsed)
    ASSERT_TRUE(out.size() < 2000);      // LOD actually reduces the count
    return true;
}

// 6. Collinear back-spike: the chord runs from the first vertex (0,0) to
// the last vertex (10,0); the middle vertex (20,0) lies BEYOND the chord
// end. The infinite line through the chord contains it (line distance 0),
// but the true segment distance is 10, so epsilon 0 keeps all three
// vertices.
TEST_CASE(Simplify_CollinearSpike_KeepsAllThreeAtZeroEpsilon) {
    const std::vector<Point2D> spike = {
        {0.0, 0.0}, {20.0, 0.0}, {10.0, 0.0},
    };
    const auto res = simplify_dp(spike, 0.0);
    ASSERT_TRUE(res.error == KernelError::None);
    ASSERT_EQ(res.points.size(), std::size_t{3});
    ASSERT_NEAR(res.points[0].x, 0.0, 1e-12);
    ASSERT_NEAR(res.points[0].y, 0.0, 1e-12);
    ASSERT_NEAR(res.points[1].x, 20.0, 1e-12);
    ASSERT_NEAR(res.points[1].y, 0.0, 1e-12);
    ASSERT_NEAR(res.points[2].x, 10.0, 1e-12);
    ASSERT_NEAR(res.points[2].y, 0.0, 1e-12);
    return true;
}

// 7. A vertex that lies beyond the chord end measures to that endpoint,
// not to the infinite line through the chord. The chord is (0,0)-(10,0)
// and the vertex is (30,3): its perpendicular distance to the line through
// the chord is 3 (it would be dropped at epsilon 10), but its true segment
// distance is sqrt(20^2 + 3^2) = 20.22 (it is retained at epsilon 10).
TEST_CASE(Simplify_BeyondChordEnd_UsesEndpointDistance) {
    const std::vector<Point2D> pts = {
        {0.0, 0.0}, {30.0, 3.0}, {10.0, 0.0},
    };
    const auto res = simplify_dp(pts, 10.0);
    ASSERT_TRUE(res.error == KernelError::None);
    ASSERT_EQ(res.points.size(), std::size_t{3});
    ASSERT_NEAR(res.points[0].x, 0.0, 1e-12);
    ASSERT_NEAR(res.points[1].x, 30.0, 1e-12);
    ASSERT_NEAR(res.points[1].y, 3.0, 1e-12);
    ASSERT_NEAR(res.points[2].x, 10.0, 1e-12);
    return true;
}

// 8. A closed ring that simplifies below three vertices is not a polygon:
// it is reported as DegeneratePolygon with an empty point list.
// The unit square at epsilon 1 collapses to two anchors (both diagonals
// measure sqrt(2)/2 = 0.707 < 1), so the merged ring has 2 vertices.
TEST_CASE(Simplify_ClosedSquareBelowThreeVertices_DegeneratePolygon) {
    const std::vector<Point2D> square = {
        {0.0, 0.0}, {1.0, 0.0}, {1.0, 1.0}, {0.0, 1.0},
    };
    const auto res = simplify_dp_closed(square, 1.0);
    ASSERT_TRUE(res.error == KernelError::DegeneratePolygon);
    ASSERT_TRUE(res.points.empty());
    return true;
}

// The chord (0, 0)-(0, 0) has no length. The point (0, 5) is 5 away
// from that point. A tolerance of 1 keeps it. A tolerance of 6 drops it.
TEST_CASE(Simplify_AZeroChordMeasuresToThePoint) {
    const std::vector<Point2D> spike = {{0.0, 0.0}, {0.0, 5.0}, {0.0, 0.0}};
    const auto kept = simplify_dp(spike, 1.0);
    ASSERT_EQ(kept.error, KernelError::None);
    ASSERT_EQ(kept.points.size(), std::size_t{3});
    ASSERT_NEAR(kept.points[1].y, 5.0, 0.0);

    const auto dropped = simplify_dp(spike, 6.0);
    ASSERT_EQ(dropped.error, KernelError::None);
    ASSERT_EQ(dropped.points.size(), std::size_t{2});
    ASSERT_NEAR(dropped.points[0].x, 0.0, 0.0);
    ASSERT_NEAR(dropped.points[0].y, 0.0, 0.0);
    ASSERT_NEAR(dropped.points[1].x, 0.0, 0.0);
    ASSERT_NEAR(dropped.points[1].y, 0.0, 0.0);
    return true;
}
