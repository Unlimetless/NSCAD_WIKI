// NSCAD 2D CAD Kernel - Block Cycle Tests
// CadDatabase::block_bounds() resolves exactly ONE level: the nested
// block's own entities, its INSERTs counted as their insert point. No
// recursive call, so a block cycle is safe. CadBlock::local_bounds() is
// document-free: nested INSERT counts as its insert point. Exact deep
// bounds come from CadDatabase::bounds(), which uses the shared resolve
// budget.
// A cycle has infinite content, so the two cycle tests are
// deleted; tests/refint/block.cpp tests its refusal (BlockCycle).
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

} // namespace

// 1. The ordinary (non-cyclic) one level case is unchanged:
// C = line (0,0)-(1,1); P = insert of "C" at (4,4)
// P one level = C's line transformed by T(4,4) -> (4,4)-(5,5)
TEST_CASE(BlockLocalBounds_OneLevel_Unchanged) {
    CadDatabase db;

    CadBlock c;
    c.name = "C";
    c.entities.push_back(make_line({0.0, 0.0}, {1.0, 1.0}));
    ASSERT_TRUE(db.add_block(std::move(c)));

    CadBlock p;
    p.name = "P";
    p.entities.push_back(make_insert("C", {4.0, 4.0}));
    ASSERT_TRUE(db.add_block(std::move(p)));

    const CadBlock* block_p = db.get_block("P");
    ASSERT_TRUE(block_p != nullptr);
    const Bounds2D box = db.block_bounds("P");
    ASSERT_TRUE(!box.is_empty());
    ASSERT_TRUE(box_is(box, 4.0, 4.0, 5.0, 5.0));
    return true;
}

// MID holds the line (0, 0)-(5, 0) and an insert of LEAF at (3, 4).
// LEAF's line is 100 long and is not counted. OUTER places MID at (1, 2),
// so the box runs from (1, 2) to (6, 6). An insert of a missing block
// at (2, 3) is only that point.
TEST_CASE(BlockLocalBounds_ANestedInsertIsOnlyItsPoint) {
    CadDatabase db;

    CadBlock leaf;
    leaf.name = "LEAF";
    leaf.entities.push_back(make_line({0.0, 0.0}, {100.0, 0.0}));
    ASSERT_TRUE(db.add_block(std::move(leaf)));

    CadBlock mid;
    mid.name = "MID";
    mid.entities.push_back(make_line({0.0, 0.0}, {5.0, 0.0}));
    mid.entities.push_back(make_insert("LEAF", {3.0, 4.0}));
    ASSERT_TRUE(db.add_block(std::move(mid)));

    CadBlock outer;
    outer.name = "OUTER";
    outer.entities.push_back(make_insert("MID", {1.0, 2.0}));
    ASSERT_TRUE(db.add_block(std::move(outer)));

    const CadBlock* placed = db.get_block("OUTER");
    ASSERT_TRUE(placed != nullptr);
    ASSERT_TRUE(box_is(db.block_bounds("OUTER"), 1.0, 2.0, 6.0, 6.0));

    CadBlock lost;
    lost.entities.push_back(make_insert("GONE", {2.0, 3.0}));
    ASSERT_TRUE(box_is(lost.local_bounds(), 2.0, 3.0, 2.0, 3.0));
    return true;
}
