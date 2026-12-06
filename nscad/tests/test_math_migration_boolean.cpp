// NSCAD 2D CAD Kernel - Math Migration Boolean Tests
#include "test_framework.h"
#include "nscad/polygon_boolean.hpp"
#include "internal/polygon_boolean_internal.hpp"

#include <bit>
#include <cstdint>
#include <vector>

namespace {

using namespace nscad::kernel;

std::uint64_t bits_of(double v) {
    return std::bit_cast<std::uint64_t>(v);
}

} // namespace

// Reaches PolygonBoolean.cpp turn_angle() (math::atan2) via polygon_boolean().
// Two polygons touch at shared vertex (41234577.0, 4567900.0), giving that
// vertex 2 incoming and 2 outgoing boundary edges; trace_cycles() calls
// turn_angle() to select the largest CCW turn angle keeping the face on the left.
TEST_CASE(MathMigrationBoolean_TouchVertexUnionFrozenBits) {
    const std::vector<Point2D> subject = {
        {41234567.0, 4567890.0},
        {41234577.0, 4567890.0},
        {41234577.0, 4567900.0},
        {41234567.0, 4567900.0},
    };
    const std::vector<Point2D> clip = {
        {41234577.0, 4567900.0},
        {41234590.0, 4567903.0},
        {41234585.0, 4567915.0},
        {41234574.0, 4567911.0},
    };
    const PolyBoolResult res = polygon_boolean(subject, clip, PolygonBoolOp::Union);
    ASSERT_EQ(res.error, KernelError::None);
    ASSERT_EQ(res.polygons.size(), std::size_t{2});

    ASSERT_EQ(res.polygons[0].size(), std::size_t{4});
    ASSERT_EQ(bits_of(res.polygons[0][0].x), UINT64_C(0x4183a98438000000));
    ASSERT_EQ(bits_of(res.polygons[0][0].y), UINT64_C(0x41516cd480000000));
    ASSERT_EQ(bits_of(res.polygons[0][1].x), UINT64_C(0x4183a98488000000));
    ASSERT_EQ(bits_of(res.polygons[0][1].y), UINT64_C(0x41516cd480000000));
    ASSERT_EQ(bits_of(res.polygons[0][2].x), UINT64_C(0x4183a98488000000));
    ASSERT_EQ(bits_of(res.polygons[0][2].y), UINT64_C(0x41516cd700000000));
    ASSERT_EQ(bits_of(res.polygons[0][3].x), UINT64_C(0x4183a98438000000));
    ASSERT_EQ(bits_of(res.polygons[0][3].y), UINT64_C(0x41516cd700000000));

    ASSERT_EQ(res.polygons[1].size(), std::size_t{4});
    ASSERT_EQ(bits_of(res.polygons[1][0].x), UINT64_C(0x4183a98470000000));
    ASSERT_EQ(bits_of(res.polygons[1][0].y), UINT64_C(0x41516cd9c0000000));
    ASSERT_EQ(bits_of(res.polygons[1][1].x), UINT64_C(0x4183a98488000000));
    ASSERT_EQ(bits_of(res.polygons[1][1].y), UINT64_C(0x41516cd700000000));
    ASSERT_EQ(bits_of(res.polygons[1][2].x), UINT64_C(0x4183a984f0000000));
    ASSERT_EQ(bits_of(res.polygons[1][2].y), UINT64_C(0x41516cd7c0000000));
    ASSERT_EQ(bits_of(res.polygons[1][3].x), UINT64_C(0x4183a984c8000000));
    ASSERT_EQ(bits_of(res.polygons[1][3].y), UINT64_C(0x41516cdac0000000));
    return true;
}

// Reaches PolygonBoolean.cpp turn_angle() (math::atan2) via polygon_boolean().
// An L-shaped subject subtracted by a slanted clip creates a notched boundary
// with non-axis-aligned crossing vertices traced through turn_angle().
TEST_CASE(MathMigrationBoolean_SlantedNotchDifferenceFrozenBits) {
    const std::vector<Point2D> subject = {
        {41234567.0, 4567890.0},
        {41234597.0, 4567890.0},
        {41234597.0, 4567902.0},
        {41234580.0, 4567902.0},
        {41234580.0, 4567920.0},
        {41234567.0, 4567920.0},
    };
    const std::vector<Point2D> clip = {
        {41234575.0, 4567895.0},
        {41234590.0, 4567898.0},
        {41234584.0, 4567912.0},
        {41234573.0, 4567907.0},
    };
    const PolyBoolResult res = polygon_boolean(subject, clip, PolygonBoolOp::Difference);
    ASSERT_EQ(res.error, KernelError::None);
    ASSERT_EQ(res.polygons.size(), std::size_t{1});
    ASSERT_EQ(res.polygons[0].size(), std::size_t{10});

    ASSERT_EQ(bits_of(res.polygons[0][0].x), UINT64_C(0x4183a98438000000));
    ASSERT_EQ(bits_of(res.polygons[0][0].y), UINT64_C(0x41516cd480000000));
    ASSERT_EQ(bits_of(res.polygons[0][1].x), UINT64_C(0x4183a98528000000));
    ASSERT_EQ(bits_of(res.polygons[0][1].y), UINT64_C(0x41516cd480000000));
    ASSERT_EQ(bits_of(res.polygons[0][2].x), UINT64_C(0x4183a98528000000));
    ASSERT_EQ(bits_of(res.polygons[0][2].y), UINT64_C(0x41516cd780000000));
    ASSERT_EQ(bits_of(res.polygons[0][3].x), UINT64_C(0x4183a984e2492492));
    ASSERT_EQ(bits_of(res.polygons[0][3].y), UINT64_C(0x41516cd780000000));
    ASSERT_EQ(bits_of(res.polygons[0][4].x), UINT64_C(0x4183a984f0000000));
    ASSERT_EQ(bits_of(res.polygons[0][4].y), UINT64_C(0x41516cd680000000));
    ASSERT_EQ(bits_of(res.polygons[0][5].x), UINT64_C(0x4183a98478000000));
    ASSERT_EQ(bits_of(res.polygons[0][5].y), UINT64_C(0x41516cd5c0000000));
    ASSERT_EQ(bits_of(res.polygons[0][6].x), UINT64_C(0x4183a98468000000));
    ASSERT_EQ(bits_of(res.polygons[0][6].y), UINT64_C(0x41516cd8c0000000));
    ASSERT_EQ(bits_of(res.polygons[0][7].x), UINT64_C(0x4183a984a0000000));
    ASSERT_EQ(bits_of(res.polygons[0][7].y), UINT64_C(0x41516cd98ba2e8ba));
    ASSERT_EQ(bits_of(res.polygons[0][8].x), UINT64_C(0x4183a984a0000000));
    ASSERT_EQ(bits_of(res.polygons[0][8].y), UINT64_C(0x41516cdc00000000));
    ASSERT_EQ(bits_of(res.polygons[0][9].x), UINT64_C(0x4183a98438000000));
    ASSERT_EQ(bits_of(res.polygons[0][9].y), UINT64_C(0x41516cdc00000000));
    return true;
}

// Reaches polygon_boolean_internal.hpp chain_loops() (math::atan2).
// polygon_boolean() traces loops on node identities and does not call
// chain_loops(); calling internal::chain_loops() directly with two quads
// touching at (41234577.0, 4567900.0) exercises the turn-angle selection at
// the shared vertex and splits the figure-8 into two closed loops.
TEST_CASE(MathMigrationBoolean_ChainLoopsTouchVertexFrozenBits) {
    std::vector<internal::Edge> edges = {
        {{41234567.0, 4567890.0}, {41234577.0, 4567890.0}},
        {{41234577.0, 4567890.0}, {41234577.0, 4567900.0}},
        {{41234577.0, 4567900.0}, {41234567.0, 4567900.0}},
        {{41234567.0, 4567900.0}, {41234567.0, 4567890.0}},
        {{41234577.0, 4567900.0}, {41234590.0, 4567903.0}},
        {{41234590.0, 4567903.0}, {41234585.0, 4567915.0}},
        {{41234585.0, 4567915.0}, {41234574.0, 4567911.0}},
        {{41234574.0, 4567911.0}, {41234577.0, 4567900.0}},
    };
    bool all_closed = false;
    const auto loops = internal::chain_loops(edges, &all_closed);
    ASSERT_TRUE(all_closed);
    ASSERT_EQ(loops.size(), std::size_t{2});

    ASSERT_EQ(loops[0].size(), std::size_t{4});
    ASSERT_EQ(bits_of(loops[0][0].x), UINT64_C(0x4183a98438000000));
    ASSERT_EQ(bits_of(loops[0][0].y), UINT64_C(0x41516cd480000000));
    ASSERT_EQ(bits_of(loops[0][1].x), UINT64_C(0x4183a98488000000));
    ASSERT_EQ(bits_of(loops[0][1].y), UINT64_C(0x41516cd480000000));
    ASSERT_EQ(bits_of(loops[0][2].x), UINT64_C(0x4183a98488000000));
    ASSERT_EQ(bits_of(loops[0][2].y), UINT64_C(0x41516cd700000000));
    ASSERT_EQ(bits_of(loops[0][3].x), UINT64_C(0x4183a98438000000));
    ASSERT_EQ(bits_of(loops[0][3].y), UINT64_C(0x41516cd700000000));

    ASSERT_EQ(loops[1].size(), std::size_t{4});
    ASSERT_EQ(bits_of(loops[1][0].x), UINT64_C(0x4183a98488000000));
    ASSERT_EQ(bits_of(loops[1][0].y), UINT64_C(0x41516cd700000000));
    ASSERT_EQ(bits_of(loops[1][1].x), UINT64_C(0x4183a984f0000000));
    ASSERT_EQ(bits_of(loops[1][1].y), UINT64_C(0x41516cd7c0000000));
    ASSERT_EQ(bits_of(loops[1][2].x), UINT64_C(0x4183a984c8000000));
    ASSERT_EQ(bits_of(loops[1][2].y), UINT64_C(0x41516cdac0000000));
    ASSERT_EQ(bits_of(loops[1][3].x), UINT64_C(0x4183a98470000000));
    ASSERT_EQ(bits_of(loops[1][3].y), UINT64_C(0x41516cd9c0000000));
    return true;
}
