// NSCAD 2D CAD Kernel - is_simple tolerance tests
//
// Polygon2D::is_simple uses a true Euclidean distance tolerance of
// GEOMETRIC_EPS between non-adjacent edges and a fold-back test between
// adjacent edges. Geometry::intersect_segments uses the same physical
// GEOMETRIC_EPS window through detail::param_on_segment.
#include "test_framework.h"
#include "kernel.h"
#include "nscad/precision.hpp"

#include <vector>

using namespace nscad::kernel;

// 1) Edge 3 runs parallel to edge 1 at 0.5 units and crosses the
//    extension of edge 0 just past its end. The real gap is 0.5, far above
//    GEOMETRIC_EPS: the ring is simple.
TEST_CASE(IsSimple_HalfUnitGapAtLongEdgeEndIsSimple) {
    const Polygon2D p(std::vector<Point2D>{
        {0.0, 0.0}, {1e6, 0.0}, {1e6, 100.0},
        {1e6 + 0.5, 100.0}, {1e6 + 0.5, -100.0}, {0.0, -100.0}});
    ASSERT_TRUE(p.validate() == KernelError::None);
    ASSERT_TRUE(p.is_simple());
    return true;
}

// 2) Vertex (5, 5e-7) lies 0.5 um from the interior of edge 0, which is
//    within GEOMETRIC_EPS (1 um): the ring touches itself and is not
//    simple. (Old code: true, because both short edges scale the
//    parametric tolerance below 0.5 um.)
TEST_CASE(IsSimple_SubMicronGapToShortEdgeIsNotSimple) {
    const Polygon2D p(std::vector<Point2D>{
        {0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {5.0, 10.0},
        {5.0, 0.1}, {5.0, 5e-7}, {4.9, 0.1}, {0.0, 10.0}});
    ASSERT_TRUE(p.validate() == KernelError::None);
    ASSERT_FALSE(p.is_simple());
    return true;
}

// 3) Same shape with the spike tip 2 um above edge 0: the gap exceeds
//    GEOMETRIC_EPS, so the ring is simple.
TEST_CASE(IsSimple_TwoMicronGapToShortEdgeIsSimple) {
    const Polygon2D p(std::vector<Point2D>{
        {0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {5.0, 10.0},
        {5.0, 0.1}, {5.0, 2e-6}, {4.9, 0.1}, {0.0, 10.0}});
    ASSERT_TRUE(p.validate() == KernelError::None);
    ASSERT_TRUE(p.is_simple());
    return true;
}

// 4) A spike that folds back along itself (adjacent collinear edges
//    pointing in opposite directions) is not simple.
TEST_CASE(IsSimple_AdjacentFoldBackIsNotSimple) {
    const Polygon2D p(std::vector<Point2D>{
        {0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {5.0, 10.0},
        {5.0, 15.0}, {5.0, 10.5}, {0.0, 10.0}});
    ASSERT_TRUE(p.validate() == KernelError::None);
    ASSERT_FALSE(p.is_simple());
    return true;
}

// 5) Basic shapes: triangle and rectangle are simple, a bowtie is not.
TEST_CASE(IsSimple_BasicShapes) {
    const Polygon2D tri(std::vector<Point2D>{{0.0, 0.0}, {4.0, 0.0}, {0.0, 3.0}});
    const Polygon2D rect(std::vector<Point2D>{
        {0.0, 0.0}, {4.0, 0.0}, {4.0, 3.0}, {0.0, 3.0}});
    const Polygon2D bowtie(std::vector<Point2D>{
        {0.0, 0.0}, {4.0, 4.0}, {4.0, 0.0}, {0.0, 4.0}});
    ASSERT_TRUE(tri.is_simple());
    ASSERT_TRUE(rect.is_simple());
    ASSERT_FALSE(bowtie.is_simple());
    return true;
}

// 6) A vertex touching a non-adjacent edge exactly (T-junction) is not
//    simple, at a large coordinate magnitude as well.
TEST_CASE(IsSimple_VertexOnNonAdjacentEdgeIsNotSimple) {
    const double o = 5e6;
    const Polygon2D p(std::vector<Point2D>{
        {o, o}, {o + 10.0, o}, {o + 10.0, o + 10.0},
        {o + 5.0, o}, {o, o + 10.0}});
    ASSERT_TRUE(p.validate() == KernelError::None);
    ASSERT_FALSE(p.is_simple());
    return true;
}

// 7) Neck sweep repro (shape 106, kind 2: a channel rotated by a random
//    angle). Edges 6 and 10 lie on one line (the bottom edge of the
//    channel, split by the channel opening) and are about 1.95 apart.
//    The four orientation signs of two collinear segments are rounding
//    noise and here split both ways, which used to report a proper
//    crossing. A crossing also needs the meeting point of the two lines
//    within GEOMETRIC_EPS of both segments; for these two it is not, so
//    the ring is simple (the endpoint distances decide).
TEST_CASE(IsSimple_CollinearDisjointEdgesDoNotCross) {
    const std::vector<Point2D> shape = {
        {0.0, 0.0},
        {-6.0971101034092934, 3.625815418551297},
        {-7.103393677720887, 1.9336659184861626},
        {-7.8957493960053542, 2.4048621953463534},
        {-6.8894658216937605, 4.0970116954114877},
        {-13.671493579891322, 8.1301323702317632},
        {-17.209458845129703, 2.1807496041297427},
        {-10.42743108693214, -1.8523710706905325},
        {-9.4291328679381188, -0.17364960955340636},
        {-8.6367771496536516, -0.64484588641359697},
        {-9.6350753686476729, -2.323567347550723},
        {-3.53796526523838, -5.94938276610202}};
    const Polygon2D p(shape);
    ASSERT_TRUE(p.validate() == KernelError::None);
    ASSERT_TRUE(p.is_simple());
    ASSERT_TRUE(p.is_simple_ignoring_zero_length_edges());
    return true;
}

// Parallel non-adjacent edges 0.5*GEOMETRIC_EPS apart, with another edge
// between them, touch under the closed distance rule.
TEST_CASE(IsSimple_HalfEpsParallelEdgesAreNotSimple) {
    const double gap = 0.5 * policy::GEOMETRIC_EPS;
    const Polygon2D p(std::vector<Point2D>{
        {0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {6.0, 10.0}, {6.0, gap},
        {4.0, gap}, {4.0, 10.0}, {0.0, 10.0}});
    ASSERT_TRUE(p.validate() == KernelError::None);
    ASSERT_FALSE(p.is_simple());
    return true;
}
