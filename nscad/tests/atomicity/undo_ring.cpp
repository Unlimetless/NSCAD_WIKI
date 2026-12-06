// NSCAD 2D CAD Kernel - undo journal rings: depth, wrap, budget, copies
//
// The undo and redo journals are rings of MAX_DEPTH + 1 slots
// instead of std::deque objects (see tests/test_fix135_alloc_undo.cpp for
// the allocation order). These tests pin the history behaviour across the
// depths where a deque grew (16, 32) and around the ring (101 and more):
// the order of undo and redo, the front trim, the byte budget, and moved
// and cleared databases and stacks.
#include "test_framework.h"
#include "kernel.h"
#include <cstddef>
#include <cstdint>
#include <optional>
#include <utility>

using namespace nscad::kernel;

namespace {

// One committed step: the line moves up by 1.
bool step(CadDatabase& db, uint64_t segment) {
    return db.begin_transaction() && db.move_entity(segment, {0.0, 1.0}) && db.commit_transaction();
}

double segment_y(const CadDatabase& db, uint64_t segment) {
    return db.get_entity(segment)->start_pt().y;
}

} // namespace

// After 16, 32, 101 and 250 steps: the depth is capped at 100, all kept
// steps undo in order and redo all the way back.
TEST_CASE(UndoRing_DepthSequences_UndoAndRedoInOrder) {
    for (const std::size_t n : {std::size_t{16}, std::size_t{32}, std::size_t{101}, std::size_t{250}}) {
        CadDatabase db;
        const uint64_t segment = db.add_line({0.0, 0.0}, {10.0, 0.0});
        for (std::size_t i = 0; i < n; ++i) ASSERT_TRUE(step(db, segment));
        const std::size_t kept = n < UndoStack::MAX_DEPTH ? n : UndoStack::MAX_DEPTH;
        ASSERT_EQ(db.undo_depth(), kept);
        for (std::size_t i = 0; i < kept; ++i) {
            ASSERT_TRUE(db.undo());
            ASSERT_NEAR(segment_y(db, segment), static_cast<double>(n - i - 1), 1e-9);
        }
        ASSERT_FALSE(db.undo());
        for (std::size_t i = 0; i < kept; ++i) ASSERT_TRUE(db.redo());
        ASSERT_FALSE(db.redo());
        ASSERT_NEAR(segment_y(db, segment), static_cast<double>(n), 1e-9);
        ASSERT_EQ(db.undo_depth(), kept);
    }
    return true;
}

// The redo history survives undo and redo across the wrap of the ring, and
// a new commit clears it.
TEST_CASE(UndoRing_RedoAcrossWrap_NewCommitClearsIt) {
    CadDatabase db;
    const uint64_t segment = db.add_line({0.0, 0.0}, {10.0, 0.0});
    for (int i = 0; i < 150; ++i) ASSERT_TRUE(step(db, segment));
    for (int i = 0; i < 60; ++i) ASSERT_TRUE(db.undo());
    for (int i = 0; i < 25; ++i) ASSERT_TRUE(db.redo());
    ASSERT_NEAR(segment_y(db, segment), 115.0, 1e-9);
    ASSERT_EQ(db.undo_depth(), std::size_t{65});
    ASSERT_TRUE(db.can_redo());
    for (int i = 0; i < 120; ++i) ASSERT_TRUE(step(db, segment));   // wraps the ring again
    ASSERT_FALSE(db.can_redo());
    ASSERT_EQ(db.undo_depth(), UndoStack::MAX_DEPTH);
    ASSERT_NEAR(segment_y(db, segment), 235.0, 1e-9);
    for (int i = 0; i < 100; ++i) ASSERT_TRUE(db.undo());
    ASSERT_NEAR(segment_y(db, segment), 135.0, 1e-9);
    return true;
}

// The byte budget trims the oldest steps of the ring; a step larger than
// the whole budget clears the history (history_dropped), as before.
TEST_CASE(UndoRing_ByteBudget_TrimsOldest) {
    CadDatabase db;
    const uint64_t segment = db.add_line({0.0, 0.0}, {10.0, 0.0});
    ASSERT_TRUE(step(db, segment));
    const std::size_t one = db.undo_bytes();
    ASSERT_TRUE(one > 0);
    db.set_undo_byte_budget(one * 7);
    for (int i = 0; i < 40; ++i) ASSERT_TRUE(step(db, segment));
    ASSERT_EQ(db.undo_depth(), std::size_t{7});
    ASSERT_TRUE(db.undo_bytes() <= one * 7);
    for (int i = 0; i < 7; ++i) ASSERT_TRUE(db.undo());
    ASSERT_FALSE(db.can_undo());
    ASSERT_NEAR(segment_y(db, segment), 34.0, 1e-9);

    db.set_undo_byte_budget(one - 1);
    ASSERT_TRUE(step(db, segment));
    ASSERT_TRUE(db.history_dropped());
    ASSERT_EQ(db.undo_depth(), std::size_t{0});
    ASSERT_NEAR(segment_y(db, segment), 35.0, 1e-9);
    return true;
}

// A moved database keeps the history; clear() empties it and the rings
// work again afterwards.
TEST_CASE(UndoRing_MovedDatabaseKeepsHistoryClearEmptiesIt) {
    CadDatabase db;
    const uint64_t segment = db.add_line({0.0, 0.0}, {10.0, 0.0});
    for (int i = 0; i < 120; ++i) ASSERT_TRUE(step(db, segment));
    CadDatabase moved = std::move(db);
    ASSERT_EQ(moved.undo_depth(), UndoStack::MAX_DEPTH);
    ASSERT_TRUE(moved.undo());
    ASSERT_TRUE(step(moved, segment));
    ASSERT_NEAR(segment_y(moved, segment), 120.0, 1e-9);

    moved.clear();
    ASSERT_FALSE(moved.can_undo());
    ASSERT_FALSE(moved.can_redo());
    const uint64_t again = moved.add_line({0.0, 0.0}, {5.0, 0.0});
    for (int i = 0; i < 105; ++i) ASSERT_TRUE(step(moved, again));
    ASSERT_EQ(moved.undo_depth(), UndoStack::MAX_DEPTH);
    return true;
}

namespace {

// A journal entry for UndoStack itself: one move of entity id.
CadTransaction one_move(uint64_t id) {
    CadTransaction tx;
    InverseDelta d{};
    d.op = DeltaOp::Move;
    d.entity_id = id;
    tx.deltas.push_back(d);
    return tx;
}

} // namespace

// A moved-from stack is empty and journals again at its next push; the
// moved-to stack keeps the entries in order.
TEST_CASE(UndoStack_MovedFrom_IsEmptyAndUsable) {
    UndoStack a;
    for (uint64_t k = 1; k <= 120; ++k) ASSERT_TRUE(a.push(one_move(k)));
    UndoStack b = std::move(a);
    ASSERT_EQ(b.depth(), UndoStack::MAX_DEPTH);
    ASSERT_EQ(b.peek_undo()->deltas[0].entity_id, uint64_t{120});
    ASSERT_EQ(a.depth(), std::size_t{0});
    ASSERT_FALSE(a.can_undo());
    ASSERT_TRUE(a.pop_undo() == std::nullopt);
    ASSERT_EQ(a.bytes(), std::size_t{0});
    for (uint64_t k = 1; k <= 103; ++k) ASSERT_TRUE(a.push(one_move(k)));
    ASSERT_EQ(a.depth(), UndoStack::MAX_DEPTH);
    ASSERT_EQ(a.peek_undo()->deltas[0].entity_id, uint64_t{103});
    UndoStack c;
    c = std::move(b);
    for (uint64_t k = 120; k > 20; --k) {
        std::optional<CadTransaction> tx = c.pop_undo();
        ASSERT_TRUE(tx.has_value() && tx->deltas[0].entity_id == k);
    }
    ASSERT_FALSE(c.can_undo());
    ASSERT_EQ(c.bytes(), std::size_t{0});
    return true;
}
