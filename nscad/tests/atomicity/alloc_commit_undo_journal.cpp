// NSCAD 2D CAD Kernel - commit and the undo journal: allocation order
//
// The undo and redo journals were std::deque objects. A deque
// allocates its block map at the first push and a new block whenever the
// back of the journal crosses a block boundary (with libstdc++ at depth 16,
// 32, ...; with libc++ every 128 pushes as the trimmed journal moves on).
// commit_transaction() ended the transaction and cleared the redo journal
// before that push, so an allocation failure there would lose the redo
// history and the committed transaction. The journals are now rings of
// fixed size allocated when the database is built: a commit allocates
// nothing at any depth. The tests count every allocation while the probe
// (tests/alloc_probe.h) is armed, so they need no observable state.
#include "test_framework.h"
#include "kernel.h"
#include "alloc_probe.h"
#include <cstddef>
#include <cstdint>
#include <optional>
#include <utility>
#include <vector>

using namespace nscad::kernel;
using namespace nscad_alloc_probe;

namespace {

constexpr std::size_t NO_FAILURE = static_cast<std::size_t>(-1);

// One committed move of the line per step, 260 steps (past the depth limit
// of 100 and two and a half times around the ring). Every tenth step first
// undoes the last one, so that commit also has a redo history to clear.
// Returns the first undo depth (before the commit) at which the commit
// allocated, or NO_FAILURE.
std::size_t first_allocating_commit(CadDatabase& db, uint64_t segment) {
    for (std::size_t step = 0; step < 260; ++step) {
        if (step % 10 == 9 && !db.undo()) return step;
        if (!db.begin_transaction() || !db.move_entity(segment, {0.0, 1.0})) return step;
        const std::size_t depth = db.undo_depth();
        bool committed = false;
        std::size_t allocations = 0;
        {
            ProbeScope probe(db, segment);
            committed = db.commit_transaction();
            allocations = g_probe.allocations;
        }
        if (!committed || allocations != 0) return depth;
    }
    return NO_FAILURE;
}

CadTransaction one_move(uint64_t id) {
    CadTransaction tx;
    InverseDelta d{};
    d.op = DeltaOp::Move;
    d.entity_id = id;
    d.delta = {1.0, 0.0};
    tx.deltas.push_back(d);
    return tx;
}

} // namespace

// A line moved 260 times, one commit each: no commit allocates, at any
// depth and with or without a redo history to clear.
TEST_CASE(AllocOrder_Commit_AllocatesNothing_AtAnyDepth) {
    CadDatabase db;
    const uint64_t segment = db.add_line({0.0, 0.0}, {10.0, 0.0});
    ASSERT_TRUE(segment != 0);
    ASSERT_EQ(first_allocating_commit(db, segment), NO_FAILURE);
    ASSERT_EQ(db.undo_depth(), UndoStack::MAX_DEPTH);
    ASSERT_FALSE(db.can_redo());
    // The 100 retained steps undo; the line moved 260 - 26 = 234 times.
    for (std::size_t i = 0; i < UndoStack::MAX_DEPTH; ++i) {
        ASSERT_TRUE(db.undo());
    }
    ASSERT_FALSE(db.can_undo());
    ASSERT_NEAR(db.get_entity(segment)->start_pt().y, 134.0, 1e-9);
    return true;
}

// The journal itself: pushes beyond the depth limit, pops and the redo
// path allocate nothing once the stack is built.
TEST_CASE(AllocOrder_UndoStack_PushPop_AllocatesNothing) {
    UndoStack stack;
    std::vector<CadTransaction> txs;
    for (uint64_t k = 0; k < 330; ++k) txs.push_back(one_move(k + 1));
    CadDatabase witness;
    std::size_t allocations = 0;
    std::size_t depth = 0;
    bool redo_ok = true;
    {
        ProbeScope probe(witness, 0);
        for (std::size_t k = 0; k < 300; ++k) {
            redo_ok = stack.push(std::move(txs[k])) && redo_ok;
        }
        for (std::size_t k = 0; k < 30; ++k) {
            std::optional<CadTransaction> tx = stack.pop_undo();
            redo_ok = tx.has_value() && stack.push_redo(std::move(txs[300 + k])) && redo_ok;
        }
        for (std::size_t k = 0; k < 10; ++k) {
            std::optional<CadTransaction> tx = stack.pop_redo();
            redo_ok = tx.has_value() && stack.push_undo(std::move(*tx)) && redo_ok;
        }
        depth = stack.depth();
        allocations = g_probe.allocations;
    }
    ASSERT_TRUE(redo_ok);
    ASSERT_EQ(allocations, std::size_t{0});
    ASSERT_EQ(depth, std::size_t{80});
    ASSERT_TRUE(stack.can_redo());
    // The newest undo entry is the last one moved back from the redo side.
    ASSERT_EQ(stack.peek_undo()->deltas[0].entity_id, uint64_t{321});
    ASSERT_EQ(stack.peek_redo()->deltas[0].entity_id, uint64_t{320});
    return true;
}
