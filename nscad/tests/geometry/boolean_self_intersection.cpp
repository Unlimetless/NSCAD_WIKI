// NSCAD 2D CAD Kernel - Polygon Boolean Self-Intersection Tests
//
// polygon_boolean() rejects a polygon whose boundary crosses
// itself (bow-tie input). The rejection is reported through
// PolyBoolResult::error with KernelError::SelfIntersectingPolygon, and the
// result carries no polygons and no shapes.
//
// The error channel is what makes the rejection distinguishable from a valid
// but geometrically empty result (two disjoint squares intersected), which
// keeps error == KernelError::None.
//
// Test polygon: an ASYMMETRIC bow-tie
//     (0,0) -> (10,10) -> (10,0) -> (0,4)
// The edge (0,0)-(10,10) and the edge (10,0)-(0,4) cross at (20/7, 20/7):
// the first edge lies on y = x, the second one on y = 4 - 0.4x, and
// x = 4 - 0.4x gives x = 20/7. The signed area is -30 (shoelace sum -60),
// so the polygon has a non-zero area and therefore passes validate_span
// (Polygon2D::validate rejects a zero-area polygon as DegeneratePolygon
// before the self-intersection guard is ever reached).
//
// Note: a SYMMETRIC bow-tie (for example (0,0), (10,10), (10,0), (0,10))
// has a signed area of zero, so it is rejected earlier as
// KernelError::DegeneratePolygon and never reaches the self-intersection
// guard. The asymmetric bow-tie above is used precisely to reach the guard.
#include "test_framework.h"
#include "kernel.h"
#include "nscad/geometry.hpp"
#include "nscad/polygon_boolean.hpp"
#include <cstdint>
#include <string_view>
#include <vector>

using namespace nscad::kernel;

namespace {

// Asymmetric bow-tie with a non-zero signed area (-30). Edges
// (0,0)-(10,10) and (10,0)-(0,4) cross at (20/7, 20/7).
std::vector<Point2D> asymmetric_bowtie() {
    return {{0.0, 0.0}, {10.0, 10.0}, {10.0, 0.0}, {0.0, 4.0}};
}

// A plain rectangle that overlaps the bow-tie.
std::vector<Point2D> overlapping_rect() {
    return {{2.0, 2.0}, {8.0, 2.0}, {8.0, 8.0}, {2.0, 8.0}};
}

// The four boolean operations.
const PolygonBoolOp k_ops[] = {
    PolygonBoolOp::Union,
    PolygonBoolOp::Intersection,
    PolygonBoolOp::Difference,
    PolygonBoolOp::Xor,
};

} // namespace

// 1. A self-intersecting subject is rejected for every operation: the
//    result is empty and the error is SelfIntersectingPolygon.
TEST_CASE(BooleanSelfIntersection_SubjectRejectedWithError) {
    const std::vector<Point2D> subject = asymmetric_bowtie();
    const std::vector<Point2D> clip = overlapping_rect();

    for (const PolygonBoolOp op : k_ops) {
        const PolyBoolResult res = polygon_boolean(subject, clip, op);
        ASSERT_TRUE(res.empty());
        ASSERT_TRUE(res.error == KernelError::SelfIntersectingPolygon);
    }

    return true;
}

// 2. A self-intersecting clip is rejected for every operation as well. The
//    error code is the same as for a self-intersecting subject: the reason
//    channel does not tell the caller which operand caused the rejection.
TEST_CASE(BooleanSelfIntersection_ClipRejectedWithError) {
    const std::vector<Point2D> subject = overlapping_rect();
    const std::vector<Point2D> clip = asymmetric_bowtie();

    for (const PolygonBoolOp op : k_ops) {
        const PolyBoolResult res = polygon_boolean(subject, clip, op);
        ASSERT_TRUE(res.empty());
        ASSERT_TRUE(res.error == KernelError::SelfIntersectingPolygon);
    }

    return true;
}

// 3. A valid but geometrically empty result keeps error == None, so the
//    empty result of two disjoint squares is distinguishable from a
//    rejected input.
TEST_CASE(BooleanSelfIntersection_ValidEmptyResultHasNoError) {
    const std::vector<Point2D> a = {{0.0, 0.0}, {1.0, 0.0}, {1.0, 1.0}, {0.0, 1.0}};
    const std::vector<Point2D> b = {{5.0, 5.0}, {6.0, 5.0}, {6.0, 6.0}, {5.0, 6.0}};

    const PolyBoolResult res = polygon_boolean(a, b, PolygonBoolOp::Intersection);

    ASSERT_TRUE(res.empty());
    ASSERT_TRUE(res.error == KernelError::None);

    return true;
}

// 4. The error code value and its text are part of the public contract.
TEST_CASE(BooleanSelfIntersection_ErrorCodeValueAndTextAreStable) {
    ASSERT_EQ(static_cast<std::uint8_t>(KernelError::SelfIntersectingPolygon),
              std::uint8_t{35});
    ASSERT_TRUE(std::string_view(to_string(KernelError::SelfIntersectingPolygon)) ==
                std::string_view("SelfIntersectingPolygon (polygon boundary crosses itself)"));

    return true;
}
