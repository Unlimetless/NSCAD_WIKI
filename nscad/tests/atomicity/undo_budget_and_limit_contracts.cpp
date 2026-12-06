// Undo budget, entity limit and a moved-from undo stack.
// Journal estimates are sizeof-based, so they differ between 64-bit and
// 32-bit targets; the budget tests measure the step on the running
// platform instead of assuming a byte count. The undo entry of an add
// holds only the id, not the points, so the point count does not change
// it. Redo of one removed entity needs one free slot, so a limit equal to
// the live count refuses it and leaves the redo entry. The use after move
// is the point of the stack test.
#include "test_framework.h"
#include "kernel.h"
#include <cstddef>
#include <cstdint>
#include <vector>

using namespace nscad::kernel;

namespace {

CadTransaction empty_tx() {
    return CadTransaction{};
}

uint64_t add_polyline_65(CadDatabase& db) {
    std::vector<Point2D> pts;
    pts.reserve(65);
    for (int i = 0; i < 65; ++i) {
        pts.push_back({static_cast<double>(i), 0.0});
    }
    return db.add_polyline(std::move(pts), false);
}

TEST_CASE(UndoBudget_OpenTransactionOverBudget_HistoryDropped) {
    // Measure the undo entry of the step on this platform, then commit
    // the same step under a budget one byte below it: the step is
    // applied and not journalled. At exactly the measured size it fits.
    CadDatabase probe;
    ASSERT_TRUE(probe.begin_transaction());
    ASSERT_TRUE(add_polyline_65(probe) != 0);
    ASSERT_TRUE(probe.commit_transaction());
    ASSERT_FALSE(probe.history_dropped());
    ASSERT_EQ(probe.undo_depth(), std::size_t{1});
    const std::size_t one = probe.undo_bytes();
    ASSERT_TRUE(one > 0);

    CadDatabase fits;
    fits.set_undo_byte_budget(one);
    ASSERT_TRUE(fits.begin_transaction());
    ASSERT_TRUE(add_polyline_65(fits) != 0);
    ASSERT_TRUE(fits.commit_transaction());
    ASSERT_FALSE(fits.history_dropped());
    ASSERT_EQ(fits.undo_depth(), std::size_t{1});

    CadDatabase db;
    db.set_undo_byte_budget(one - 1);
    ASSERT_TRUE(db.begin_transaction());
    const uint64_t id = add_polyline_65(db);
    ASSERT_TRUE(id != 0);
    ASSERT_TRUE(db.commit_transaction());
    ASSERT_TRUE(db.history_dropped());
    ASSERT_EQ(db.undo_depth(), std::size_t{0});
    ASSERT_TRUE(db.get_entity(id) != nullptr);
    ASSERT_EQ(db.size(), std::size_t{1});
    return true;
}

TEST_CASE(EntityLimit_RedoAtLimit_RefusedRedoKept) {
    // After one undo the live count is 1. A limit of 1 leaves no slot
    // for the redo add.
    CadDatabase db;
    ASSERT_TRUE(db.begin_transaction());
    const uint64_t first = db.add_line({0.0, 0.0}, {1.0, 0.0});
    ASSERT_TRUE(db.commit_transaction());
    ASSERT_TRUE(db.begin_transaction());
    const uint64_t second = db.add_line({0.0, 1.0}, {1.0, 1.0});
    ASSERT_TRUE(db.commit_transaction());
    ASSERT_TRUE(first != 0 && second != 0);
    ASSERT_EQ(db.size(), std::size_t{2});
    ASSERT_TRUE(db.undo());
    ASSERT_EQ(db.size(), std::size_t{1});
    ASSERT_TRUE(db.can_redo());
    db.set_entity_limit(db.size());
    ASSERT_FALSE(db.redo());
    ASSERT_EQ(db.last_error(), KernelError::EntityLimitExceeded);
    ASSERT_EQ(db.size(), std::size_t{1});
    ASSERT_TRUE(db.can_redo());
    ASSERT_TRUE(db.get_entity(first) != nullptr);
    ASSERT_TRUE(db.get_entity(second) == nullptr);
    return true;
}

TEST_CASE(UndoStack_MovedFrom_AcceptsNextPush) {
    // The use after move is the point of the test. Each empty transaction
    // estimates at sizeof(CadTransaction), far below 1024 on any target.
    UndoStack a(1024);
    const CadTransaction first = empty_tx();
    const std::size_t first_bytes = estimate_bytes(first);
    ASSERT_TRUE(a.push(first));
    UndoStack b(std::move(a));
    const CadTransaction second = empty_tx();
    const std::size_t second_bytes = estimate_bytes(second);
    ASSERT_TRUE(a.push(second));
    ASSERT_EQ(a.depth(), std::size_t{1});
    ASSERT_EQ(a.bytes(), second_bytes);
    ASSERT_EQ(b.depth(), std::size_t{1});
    ASSERT_EQ(b.bytes(), first_bytes);
    ASSERT_TRUE(b.peek_undo() != nullptr);
    ASSERT_TRUE(b.peek_undo()->deltas.empty());
    return true;
}

} // namespace
