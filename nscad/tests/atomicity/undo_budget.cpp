// NSCAD 2D CAD Kernel - undo/redo byte budget tests
//
// The undo history was bounded only by its step count
// (100), so a few large steps (for example removing many entities) could
// keep gigabytes. Each journal now also has a byte budget
// (policy::MAX_UNDO_BYTES, estimated by estimate_bytes): the oldest steps
// are dropped until the history fits. A single step larger than the whole
// budget is applied but not journalled; the history it would invalidate is
// cleared and CadDatabase::history_dropped() reports it.
#include "test_framework.h"
#include "kernel.h"
#include "nscad/policy.hpp"
#include "nscad/transaction.hpp"

#include <cstddef>
#include <cstdint>
#include <vector>

using namespace nscad::kernel;

namespace {

std::vector<Point2D> zigzag(std::size_t n) {
    std::vector<Point2D> pts;
    pts.reserve(n);
    for (std::size_t i = 0; i < n; ++i) {
        pts.push_back({static_cast<double>(i), (i % 2U == 0U) ? 0.0 : 1.0});
    }
    return pts;
}

// Mutations are journalled only inside a transaction: each helper runs one
// committed step.
uint64_t tx_add_line(CadDatabase& db, Point2D a, Point2D b) {
    if (!db.begin_transaction()) return 0;
    const uint64_t id = db.add_line(a, b);
    db.commit_transaction();
    return id;
}

uint64_t tx_add_polyline(CadDatabase& db, std::size_t n) {
    if (!db.begin_transaction()) return 0;
    const uint64_t id = db.add_polyline(zigzag(n));
    db.commit_transaction();
    return id;
}

bool tx_remove(CadDatabase& db, uint64_t id) {
    if (!db.begin_transaction()) return false;
    const bool ok = db.remove_entity(id);
    db.commit_transaction();
    return ok;
}

} // namespace

// 1) The estimate counts owned heap content: a removed 1000-vertex
//    polyline costs at least its 1000 points.
TEST_CASE(UndoBudget_EstimateCountsVertices) {
    CadTransaction tx;
    InverseDelta d;
    d.op = DeltaOp::Remove;
    CadEntity e;
    e.become(EntityType::Polyline);
    e.points() = zigzag(1000);
    d.pre_entity = e;
    tx.deltas.push_back(d);
    ASSERT_TRUE(estimate_bytes(tx) >= std::size_t{1000} * sizeof(Point2D));
    return true;
}

// 2) A step larger than the whole budget is applied, not journalled, and
//    the older undo history is cleared and reported.
TEST_CASE(UndoBudget_OversizeCommitClearsHistory) {
    CadDatabase db;
    db.set_undo_byte_budget(8192);
    const uint64_t line = tx_add_line(db, {0.0, 0.0}, {1.0, 0.0});
    const uint64_t pl = tx_add_polyline(db, 1000);
    ASSERT_TRUE(line != 0 && pl != 0);
    ASSERT_TRUE(db.can_undo());
    ASSERT_FALSE(db.history_dropped());

    const bool removed = tx_remove(db, pl);   // journal needs ~16 KB > 8 KB
    ASSERT_TRUE(removed);
    ASSERT_TRUE(db.get_entity(pl) == nullptr);
    ASSERT_TRUE(db.history_dropped());
    ASSERT_FALSE(db.can_undo());
    ASSERT_EQ(db.undo_bytes(), std::size_t{0});
    ASSERT_TRUE(db.get_entity(line) != nullptr);

    // The next small step is journalled again and clears the report.
    ASSERT_TRUE(tx_add_line(db, {0.0, 1.0}, {1.0, 1.0}) != 0);
    ASSERT_FALSE(db.history_dropped());
    ASSERT_TRUE(db.can_undo());
    return true;
}

// 3) Within the budget the oldest steps are dropped first; the newest steps
//    stay undoable and the journal never exceeds the budget.
TEST_CASE(UndoBudget_OldestStepsDropped) {
    CadDatabase db;
    db.set_undo_byte_budget(40000);
    std::vector<uint64_t> ids;
    for (int i = 0; i < 20; ++i) {
        const uint64_t id = tx_add_polyline(db, 300);   // ~5 KB per remove
        ASSERT_TRUE(id != 0);
        ids.push_back(id);
    }
    for (const uint64_t id : ids) {
        const bool removed = tx_remove(db, id);
        ASSERT_TRUE(removed);
        ASSERT_FALSE(db.history_dropped());
        ASSERT_TRUE(db.undo_bytes() <= std::size_t{40000});
    }
    const std::size_t depth = db.undo_depth();
    ASSERT_TRUE(depth > 0 && depth < std::size_t{40});
    // Undo restores the newest removals, last first.
    ASSERT_TRUE(db.undo());
    ASSERT_TRUE(db.get_entity(ids[19]) != nullptr);
    ASSERT_TRUE(db.undo());
    ASSERT_TRUE(db.get_entity(ids[18]) != nullptr);
    return true;
}

// 4) Undo of a cheap Add step builds a redo step that carries the whole
//    entity; when that redo step exceeds the budget it is not journalled,
//    and the report says so.
TEST_CASE(UndoBudget_OversizeRedoIsReported) {
    CadDatabase db;
    db.set_undo_byte_budget(8192);
    const uint64_t pl = tx_add_polyline(db, 1000);
    ASSERT_TRUE(pl != 0);
    ASSERT_TRUE(db.can_undo());
    ASSERT_TRUE(db.undo());
    ASSERT_TRUE(db.get_entity(pl) == nullptr);
    ASSERT_TRUE(db.history_dropped());
    ASSERT_FALSE(db.can_redo());
    return true;
}

// 5) Normal drawing work is unaffected by the default budget.
TEST_CASE(UndoBudget_DefaultBudgetUnaffected) {
    CadDatabase db;
    for (int i = 0; i < 10; ++i) {
        ASSERT_TRUE(tx_add_line(db, {0.0, static_cast<double>(i)}, {5.0, static_cast<double>(i)}) != 0);
    }
    ASSERT_EQ(db.undo_depth(), std::size_t{10});
    ASSERT_FALSE(db.history_dropped());
    ASSERT_TRUE(db.undo_bytes() > 0);
    ASSERT_TRUE(db.undo_bytes() <= policy::MAX_UNDO_BYTES);
    return true;
}
