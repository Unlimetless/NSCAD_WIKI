// NSCAD 2D CAD Kernel - Block Insert Transform Contract Tests
// Transform2D::from_block_insert builds the world transform of a block
// reference: the block base point must land exactly on the insert point,
// scale is applied before rotation, and a negative scale component mirrors.
#include "test_framework.h"
#include "kernel.h"
#include "nscad/precision.hpp"
#include <cmath>

using namespace nscad::kernel;

namespace {

// Builds an INSERT entity payload with the given placement.
CadEntity make_insert(const Point2D& insert_pt, const Point2D& scale, double rotation_rad) {
    CadEntity ins;
    ins.become(EntityType::Insert);
    ins.insert_pt() = insert_pt;
    ins.scale() = scale;
    ins.rotation_rad() = rotation_rad;
    return ins;
}

// Builds a block with the given base point.
CadBlock make_block(const Point2D& base_point) {
    CadBlock blk;
    blk.name = "BLK";
    blk.base_point = base_point;
    return blk;
}

} // namespace

// 1. The block base point is mapped onto the insert point, whatever the
// scale and rotation are.
TEST_CASE(BlockInsert_BasePointMapsToInsertPoint) {
    const CadEntity ins = make_insert({10.0, 20.0}, {2.0, 3.0}, 0.7);
    const CadBlock blk = make_block({2.0, 3.0});

    const Transform2D t = Transform2D::from_block_insert(ins, blk);
    const Point2D p = t.transform(blk.base_point);

    ASSERT_NEAR(p.x, 10.0, policy::GEOMETRIC_EPS);
    ASSERT_NEAR(p.y, 20.0, policy::GEOMETRIC_EPS);

    return true;
}

// 2. A 90 degree rotation about the block base point: a block-local point
// offset from the base point is rotated and then placed at the insert point.
TEST_CASE(BlockInsert_Rotate90) {
    const CadEntity ins = make_insert({5.0, 5.0}, {1.0, 1.0}, std::acos(-1.0) / 2.0);
    const CadBlock blk = make_block({0.0, 0.0});

    const Transform2D t = Transform2D::from_block_insert(ins, blk);
    const Point2D p = t.transform({1.0, 0.0});

    ASSERT_NEAR(p.x, 5.0, policy::GEOMETRIC_EPS);
    ASSERT_NEAR(p.y, 6.0, policy::GEOMETRIC_EPS);

    return true;
}

// 3. A negative scale component mirrors the block about the corresponding
// axis and produces a negative determinant.
TEST_CASE(BlockInsert_NegativeScaleMirrors) {
    const CadEntity ins = make_insert({0.0, 0.0}, {-1.0, 1.0}, 0.0);
    const CadBlock blk = make_block({0.0, 0.0});

    const Transform2D t = Transform2D::from_block_insert(ins, blk);
    const Point2D p = t.transform({3.0, 4.0});

    ASSERT_NEAR(p.x, -3.0, policy::GEOMETRIC_EPS);
    ASSERT_NEAR(p.y, 4.0, policy::GEOMETRIC_EPS);
    ASSERT_TRUE(t.determinant() < 0.0);

    return true;
}

// 4. Scale is applied before rotation: the block-local point (2,0) is
// scaled by (2,1) to (2,0) and then rotated by 90 degrees to (0,2).
TEST_CASE(BlockInsert_ScaleThenRotateOrder) {
    const CadEntity ins = make_insert({0.0, 0.0}, {2.0, 1.0}, std::acos(-1.0) / 2.0);
    const CadBlock blk = make_block({1.0, 0.0});

    const Transform2D t = Transform2D::from_block_insert(ins, blk);
    const Point2D p = t.transform({2.0, 0.0});

    ASSERT_NEAR(p.x, 0.0, policy::GEOMETRIC_EPS);
    ASSERT_NEAR(p.y, 2.0, policy::GEOMETRIC_EPS);

    return true;
}

// 5. Nested inserts compose: the inner transform is applied first, the
// outer transform second.
TEST_CASE(BlockInsert_NestedComposes) {
    const CadEntity outer_ins = make_insert({10.0, 0.0}, {2.0, 2.0}, 0.0);
    const CadBlock outer_blk = make_block({0.0, 0.0});
    const CadEntity inner_ins = make_insert({1.0, 1.0}, {1.0, 1.0}, 0.0);
    const CadBlock inner_blk = make_block({0.0, 0.0});

    const Transform2D outer = Transform2D::from_block_insert(outer_ins, outer_blk);
    const Transform2D inner = Transform2D::from_block_insert(inner_ins, inner_blk);
    const Transform2D composed = outer * inner;

    const Point2D p = composed.transform({1.0, 0.0});

    ASSERT_NEAR(p.x, 14.0, policy::GEOMETRIC_EPS);
    ASSERT_NEAR(p.y, 2.0, policy::GEOMETRIC_EPS);

    return true;
}
