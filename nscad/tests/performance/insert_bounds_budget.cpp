// NSCAD 2D CAD Kernel - INSERT bounds budget tests
// CadDatabase::expand_block_corners() charged the resolve budget once per
// BLOCK VISIT and then walked every sub-entity of that block for free. The
// real work is visits x entities, so a large block inserted many times was
// not bounded by the budget at all.
//
// Additionally the depth guard returned silently, so a too deep block chain
// dropped its geometry without flagging budget.overflow: the caller's
// containment fallback (adding the insert point) and the bounds_overflow_
// flag never triggered.
//
// Fix: the budget is charged once per SUB-ENTITY (same rule as
// resolve_walk) and depth overflow sets budget.overflow.
#include "test_framework.h"
#include "kernel.h"
#include "nscad/geometry.hpp"
#include <cmath>
#include <cstddef>
#include <string>
#include <utility>

using namespace nscad::kernel;

namespace {

// A straight LINE entity (never degenerate: start and end differ).
CadEntity make_line(const Point2D& start, const Point2D& end) {
    CadEntity e;
    e.become(EntityType::Line);
    e.start_pt() = start;
    e.end_pt() = end;
    return e;
}

// An INSERT sub-entity referencing a block by name. The referenced block
// must already exist when the block holding it is added.
CadEntity make_insert(const std::string& block_name, const Point2D& at) {
    CadEntity e;
    e.become(EntityType::Insert);
    e.block_name() = block_name;
    e.insert_pt() = at;
    e.scale() = Point2D{1.0, 1.0};
    return e;
}

// True when the box matches the expected axis aligned rectangle.
// Never compares doubles with ==; GEOMETRIC_EPS is the tolerance.
bool box_is(const Bounds2D& box, double min_x, double min_y, double max_x, double max_y) {
    if (box.is_empty()) return false;
    if (std::abs(box.min_pt.x - min_x) > policy::GEOMETRIC_EPS) return false;
    if (std::abs(box.min_pt.y - min_y) > policy::GEOMETRIC_EPS) return false;
    if (std::abs(box.max_pt.x - max_x) > policy::GEOMETRIC_EPS) return false;
    if (std::abs(box.max_pt.y - max_y) > policy::GEOMETRIC_EPS) return false;
    return true;
}

// True when every corner of the box is finite.
bool box_is_finite(const Bounds2D& box) {
    if (box.is_empty()) return false;
    return std::isfinite(box.min_pt.x) && std::isfinite(box.min_pt.y) &&
           std::isfinite(box.max_pt.x) && std::isfinite(box.max_pt.y);
}

} // namespace

// 1. A block with many sub-entities must charge the budget per sub-entity.
// Block "BIG" holds 50 lines (i,0)-(i,1) for i = 0..49 and is inserted once
// at (0,0) with set_resolve_budget(10).
//
// BEFORE the fix the whole block cost exactly ONE budget unit (one block
// visit), so the 50 sub-entities were walked for free and no overflow was
// reported. AFTER the fix every sub-entity costs one unit, the budget runs
// out inside the block and the overflow is flagged (bounds_truncated()).
// The containment fallback then adds the insert point (0,0) to the box, so
// the box stays finite and contains the insert point.
TEST_CASE(BoundsBudget_LargeBlock_ChargesPerEntity) {
    CadDatabase db;
    db.set_resolve_budget(10);

    CadBlock big;
    big.name = "BIG";
    for (int i = 0; i < 50; ++i) {
        const double x = static_cast<double>(i);
        big.entities.push_back(make_line({x, 0.0}, {x, 1.0}));
    }
    ASSERT_TRUE(db.add_block(std::move(big)));

    const uint64_t insert_id = db.add_insert("BIG", {0.0, 0.0});
    ASSERT_TRUE(insert_id != 0);

    const Bounds2D box = db.bounds();
    ASSERT_TRUE(!box.is_empty());
    ASSERT_TRUE(box_is_finite(box));
    // The containment fallback keeps the insert point inside the box.
    ASSERT_TRUE(box.contains(Point2D{0.0, 0.0}));
    // The budget ran out while walking the sub-entities of the block.
    ASSERT_TRUE(db.bounds_truncated());
    return true;
}

// 2. The ordinary small case is unchanged: three lines in one block,
// default budget, no overflow and the exact expected box.
TEST_CASE(BoundsBudget_SmallBlock_Unchanged) {
    CadDatabase db;

    CadBlock s;
    s.name = "S";
    s.entities.push_back(make_line({0.0, 0.0}, {2.0, 0.0}));
    s.entities.push_back(make_line({2.0, 0.0}, {2.0, 3.0}));
    s.entities.push_back(make_line({0.0, 0.0}, {0.0, 3.0}));
    ASSERT_TRUE(db.add_block(std::move(s)));

    const uint64_t insert_id = db.add_insert("S", {10.0, 5.0});
    ASSERT_TRUE(insert_id != 0);

    const Bounds2D box = db.bounds();
    ASSERT_TRUE(!box.is_empty());
    ASSERT_TRUE(box_is(box, 10.0, 5.0, 12.0, 8.0));
    ASSERT_FALSE(db.bounds_truncated());
    return true;
}

// 3. A block chain deeper than policy::MAX_RESOLVE_DEPTH must be reported.
// The chain L0 -> L1 -> ... -> L(policy::MAX_RESOLVE_DEPTH + 5) inserts the next
// block at (1,0); the deepest block holds one line. L0 is inserted at (0,0).
//
// The depth guard used to return silently, so the overflow was invisible.
// Now it sets budget.overflow, the containment fallback adds the insert
// point and the overflow flag is set. The box stays finite and contains the
// insert point.
TEST_CASE(BoundsBudget_DepthOverflow_Flagged) {
    const std::size_t depth_cap = policy::MAX_RESOLVE_DEPTH;
    const std::size_t chain_len = depth_cap + 6;  // strictly deeper than the cap

    CadDatabase db;
    // Innermost first: a forward reference is UnknownBlock.
    for (std::size_t i = chain_len; i-- > 0;) {
        CadBlock blk;
        blk.name = "L" + std::to_string(i);
        if (i + 1 < chain_len) {
            blk.entities.push_back(make_insert("L" + std::to_string(i + 1), {1.0, 0.0}));
        } else {
            blk.entities.push_back(make_line({0.0, 0.0}, {1.0, 0.0}));
        }
        ASSERT_TRUE(db.add_block(std::move(blk)));
    }

    const uint64_t insert_id = db.add_insert("L0", {0.0, 0.0});
    ASSERT_TRUE(insert_id != 0);

    const Bounds2D box = db.bounds();
    ASSERT_TRUE(!box.is_empty());
    ASSERT_TRUE(box_is_finite(box));
    ASSERT_TRUE(box.contains(Point2D{0.0, 0.0}));
    ASSERT_TRUE(db.bounds_truncated());
    return true;
}
