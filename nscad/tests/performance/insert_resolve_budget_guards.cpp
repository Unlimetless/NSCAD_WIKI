// PHASE C - Security regression tests (audit T1, T2, T3, T4, T9, S-7, T10).
// Every test in this file pins a defect that was empirically demonstrated
// against the pre-fix library (see
// docs/archive/CAD_KERNEL_AUDIT_REPORT_v0.3.0.md Section5).
#include "test_framework.h"
#include "test_helpers.h"
#include "kernel.h"
#include <cmath>

using namespace nscad::kernel;
using nscad_test_helpers::add_bomb_blocks;

TEST_CASE(Security_ResolveBudgetBlocksExponentialBlowup) {
    CadDatabase db;
    ASSERT_TRUE(add_bomb_blocks(db, "S", 10));
    const uint64_t id = db.add_insert("S", {0.0, 0.0});
    ASSERT_TRUE(id != 0);

    // Before the fix this walked ~1.1e16 nodes (hang / OOM - audit T1).
    bool truncated = false;
    const auto parts = db.explode_insert(*db.get_entity(id), 16, &truncated);
    ASSERT_TRUE(truncated);
    ASSERT_TRUE(parts.size() <= policy::DEFAULT_RESOLVE_BUDGET);
    ASSERT_TRUE(parts.size() > 100000);           // it really did explode that far
    ASSERT_TRUE(db.last_error() == KernelError::ResolveBudgetExceeded);
    return true;
}

TEST_CASE(Security_ExplodeDepthClampedNoStackOverflow) {
    CadDatabase db;
    // A 70-level chain, as a cycle (audit T2) is now refused.
    ASSERT_TRUE(add_bomb_blocks(db, "A", 1, 70));
    const uint64_t id = db.add_insert("A", {0.0, 0.0});
    ASSERT_TRUE(id != 0);

    // Before the fix: SIGSEGV, exit 139 (stack overflow - audit T2). The
    // depth is now clamped to policy::MAX_EXPLODE_DEPTH (64): the depths 0..64
    // give exactly 65 resolved lines.
    // The chain is cut at the depth cap, so geometry is
    // dropped and the result must be reported as truncated.
    bool truncated = false;
    const auto parts = db.explode_insert(*db.get_entity(id), 1000000, &truncated);
    ASSERT_TRUE(truncated);
    ASSERT_EQ(parts.size(), std::size_t{65});
    return true;
}

TEST_CASE(Security_EntityIdOverflowRejected) {
    CadDatabase db;
    CadEntity e;
    e.become(EntityType::Line);
    e.id = UINT64_MAX;                            // audit T3: wrapped next_id_ to 0
    e.start_pt() = {0.0, 0.0};
    e.end_pt() = {1.0, 1.0};
    ASSERT_EQ(db.add_entity(std::move(e)), 0UL);
    ASSERT_TRUE(db.last_error() == KernelError::InvalidEntityId);
    ASSERT_EQ(db.size(), std::size_t{0});

    // The id counter is NOT corrupted: the next entity gets a normal id.
    const uint64_t nid = db.add_line({0.0, 0.0}, {2.0, 2.0});
    ASSERT_EQ(nid, 1UL);
    return true;
}

TEST_CASE(Security_BlockBasePointValidated) {
    CadDatabase db;
    CadBlock nan_base;
    nan_base.name = "NB";
    nan_base.base_point = {std::nan(""), 0.0};    // audit T9: poisoned every insert
    ASSERT_FALSE(db.add_block(std::move(nan_base)));
    ASSERT_TRUE(db.last_error() == KernelError::InvalidCoordinates);

    CadBlock far_base;
    far_base.name = "NB2";
    far_base.base_point = {1.5e8, 0.0};           // outside the coordinate envelope
    ASSERT_FALSE(db.add_block(std::move(far_base)));
    ASSERT_TRUE(db.last_error() == KernelError::CoordinateOutOfRange);
    return true;
}

TEST_CASE(Security_BoundsBudgetShared) {
    CadDatabase db;
    ASSERT_TRUE(add_bomb_blocks(db, "S", 10));
    ASSERT_TRUE(db.add_insert("S", {0.0, 0.0}) != 0);

    // db.bounds() shares ONE budget across the whole walk (audit T10) -
    // before the fix a single tiny insert already cost 2^17 expansions.
    const Bounds2D b = db.bounds();
    ASSERT_TRUE(db.bounds_truncated());
    ASSERT_FALSE(b.is_empty());                   // insertion point fallback included
    ASSERT_TRUE(b.contains(Point2D{0.0, 0.0}));
    return true;
}

TEST_CASE(Security_VisitInsertBudgetAndGuards) {
    CadDatabase db;
    ASSERT_TRUE(add_bomb_blocks(db, "S", 10));
    const uint64_t id = db.add_insert("S", {0.0, 0.0});
    const auto* ins = db.get_entity(id);

    int count = 0;
    bool truncated = false;
    db.visit_insert(*ins, [&count](const CadEntity&) { ++count; }, 0, &truncated);
    ASSERT_TRUE(truncated);
    ASSERT_TRUE(count > 100000);
    ASSERT_TRUE(static_cast<size_t>(count) <= db.resolve_budget());
    ASSERT_TRUE(db.last_error() == KernelError::ResolveBudgetExceeded);

    // Empty visitor and non-Insert input are rejected explicitly (S-7/T12).
    CadDatabase::EntityVisitor empty;
    db.visit_insert(*ins, empty);
    ASSERT_TRUE(db.last_error() == KernelError::InvalidCallback);

    const uint64_t lid = db.add_line({0.0, 0.0}, {1.0, 1.0});
    db.visit_insert(*db.get_entity(lid), [](const CadEntity&) {});
    ASSERT_TRUE(db.last_error() == KernelError::InvalidEntityType);
    return true;
}

TEST_CASE(Security_ResolveBudgetConfigurable) {
    CadDatabase db;
    ASSERT_TRUE(add_bomb_blocks(db, "S", 2));
    const uint64_t id = db.add_insert("S", {0.0, 0.0});

    db.set_resolve_budget(50);
    ASSERT_EQ(db.resolve_budget(), std::size_t{50});
    bool truncated = false;
    const auto parts = db.explode_insert(*db.get_entity(id), 16, &truncated);
    ASSERT_TRUE(truncated);
    ASSERT_TRUE(parts.size() <= 50);

    db.set_resolve_budget(0);                     // clamped to at least 1
    ASSERT_EQ(db.resolve_budget(), std::size_t{1});
    db.set_resolve_budget(policy::DEFAULT_RESOLVE_BUDGET);
    return true;
}
