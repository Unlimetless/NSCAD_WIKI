// NSCAD 2D CAD Kernel - Multi-step Undo/Redo Unit Tests
#include "test_framework.h"
#include "kernel.h"
#include <cmath>

using namespace nscad::kernel;

// 1. push -> undo -> redo keeps all three states consistent (delta symmetry)
TEST_CASE(UndoStack_PushUndoRedo_TriState) {
    CadDatabase db;
    ASSERT_FALSE(db.can_undo());
    ASSERT_FALSE(db.can_redo());

    // Base state: one committed line at the origin.
    const uint64_t id = db.add_line({0.0, 0.0}, {10.0, 0.0});
    ASSERT_TRUE(id > 0);

    // Transaction: add a circle and move the line.
    ASSERT_TRUE(db.begin_transaction());
    const uint64_t circle_id = db.add_circle({5.0, 5.0}, 2.0);
    ASSERT_TRUE(circle_id > 0);
    ASSERT_TRUE(db.move_entity(id, {1.0, 2.0}));
    ASSERT_TRUE(db.commit_transaction());

    ASSERT_TRUE(db.can_undo());
    ASSERT_FALSE(db.can_redo());
    ASSERT_EQ(db.undo_depth(), std::size_t{1});

    // State A: post-commit (circle exists, line moved).
    const auto* ent_a = db.get_entity(id);
    ASSERT_TRUE(ent_a != nullptr);
    ASSERT_NEAR(ent_a->start_pt().x, 1.0, 1e-6);
    ASSERT_NEAR(ent_a->start_pt().y, 2.0, 1e-6);
    ASSERT_TRUE(db.get_entity(circle_id) != nullptr);

    // State B: undo (line back at origin, circle gone).
    ASSERT_TRUE(db.undo());
    ASSERT_FALSE(db.can_undo());
    ASSERT_TRUE(db.can_redo());
    ASSERT_EQ(db.undo_depth(), std::size_t{0});
    const auto* ent_b = db.get_entity(id);
    ASSERT_TRUE(ent_b != nullptr);
    ASSERT_NEAR(ent_b->start_pt().x, 0.0, 1e-6);
    ASSERT_NEAR(ent_b->start_pt().y, 0.0, 1e-6);
    ASSERT_TRUE(db.get_entity(circle_id) == nullptr);

    // State C: redo (identical to State A - delta symmetry).
    ASSERT_TRUE(db.redo());
    ASSERT_TRUE(db.can_undo());
    ASSERT_FALSE(db.can_redo());
    const auto* ent_c = db.get_entity(id);
    ASSERT_TRUE(ent_c != nullptr);
    ASSERT_NEAR(ent_c->start_pt().x, 1.0, 1e-6);
    ASSERT_NEAR(ent_c->start_pt().y, 2.0, 1e-6);
    ASSERT_TRUE(db.get_entity(circle_id) != nullptr);

    // Undo again returns to State B (three-state round trip).
    ASSERT_TRUE(db.undo());
    const auto* ent_d = db.get_entity(id);
    ASSERT_TRUE(ent_d != nullptr);
    ASSERT_NEAR(ent_d->start_pt().x, 0.0, 1e-6);
    ASSERT_NEAR(ent_d->start_pt().y, 0.0, 1e-6);
    ASSERT_TRUE(db.get_entity(circle_id) == nullptr);

    return true;
}

// 2. Principle 1: a new commit clears the redo journal
TEST_CASE(UndoStack_NewCommitClearsRedo) {
    CadDatabase db;
    const uint64_t id = db.add_line({0.0, 0.0}, {10.0, 0.0});
    ASSERT_TRUE(id > 0);

    ASSERT_TRUE(db.begin_transaction());
    ASSERT_TRUE(db.move_entity(id, {1.0, 0.0}));
    ASSERT_TRUE(db.commit_transaction());

    ASSERT_TRUE(db.undo());
    ASSERT_TRUE(db.can_redo());

    // New commit invalidates the redo journal (Principle 1).
    ASSERT_TRUE(db.begin_transaction());
    ASSERT_TRUE(db.move_entity(id, {0.0, 5.0}));
    ASSERT_TRUE(db.commit_transaction());
    ASSERT_FALSE(db.can_redo());

    // The stale redo entry must NOT resurrect the first move.
    ASSERT_FALSE(db.redo());
    const auto* ent = db.get_entity(id);
    ASSERT_TRUE(ent != nullptr);
    ASSERT_NEAR(ent->start_pt().x, 0.0, 1e-6);
    ASSERT_NEAR(ent->start_pt().y, 5.0, 1e-6);

    return true;
}

// 3. MAX_DEPTH ring buffer: 101st push discards the oldest entry
TEST_CASE(UndoStack_MaxDepthTrimsFront) {
    CadDatabase db;
    const uint64_t id = db.add_line({0.0, 0.0}, {10.0, 0.0});
    ASSERT_TRUE(id > 0);
    ASSERT_EQ(UndoStack::MAX_DEPTH, std::size_t{100});

    for (int i = 0; i < 101; ++i) {
        ASSERT_TRUE(db.begin_transaction());
        ASSERT_TRUE(db.move_entity(id, {1.0, 0.0}));
        ASSERT_TRUE(db.commit_transaction());
    }
    ASSERT_EQ(db.undo_depth(), std::size_t{100});

    // Rewind the full retained journal: 100 inverse moves.
    for (int i = 0; i < 100; ++i) {
        ASSERT_TRUE(db.undo());
    }
    ASSERT_FALSE(db.can_undo());

    // The oldest (trimmed) commit is unrecoverable: 101 forward moves minus
    // 100 retained inverse moves leaves the line one unit past pristine.
    const auto* ent = db.get_entity(id);
    ASSERT_TRUE(ent != nullptr);
    ASSERT_NEAR(ent->start_pt().x, 1.0, 1e-6);
    ASSERT_NEAR(ent->start_pt().y, 0.0, 1e-6);

    return true;
}

// 4. Redo is the inverse-of-inverse: add -> undo (gone) -> redo (restored, same id)
TEST_CASE(UndoStack_AddRemove_RedoIsInverseOp) {
    CadDatabase db;
    ASSERT_TRUE(db.begin_transaction());
    const uint64_t id = db.add_line({0.0, 0.0}, {10.0, 0.0});
    ASSERT_TRUE(id > 0);
    ASSERT_TRUE(db.commit_transaction());
    ASSERT_EQ(db.size(), std::size_t{1});

    // Undo of Add is Remove: the entity disappears.
    ASSERT_TRUE(db.undo());
    ASSERT_EQ(db.size(), std::size_t{0});
    ASSERT_TRUE(db.get_entity(id) == nullptr);
    ASSERT_TRUE(db.can_redo());

    // Redo re-applies the forward effect: entity returns with its exact id.
    ASSERT_TRUE(db.redo());
    ASSERT_EQ(db.size(), std::size_t{1});
    const auto* ent = db.get_entity(id);
    ASSERT_TRUE(ent != nullptr);
    ASSERT_EQ(ent->id, id);
    ASSERT_EQ(ent->type(), EntityType::Line);
    ASSERT_NEAR(ent->end_pt().x, 10.0, 1e-6);
    ASSERT_NEAR(ent->end_pt().y, 0.0, 1e-6);

    return true;
}

// 5. Move redo inverts the delta: (0,0) -> commit move(1,0) -> undo -> redo
TEST_CASE(UndoStack_MoveRedoInvertsDelta) {
    CadDatabase db;
    const uint64_t id = db.add_line({0.0, 0.0}, {10.0, 0.0});
    ASSERT_TRUE(id > 0);

    ASSERT_TRUE(db.begin_transaction());
    ASSERT_TRUE(db.move_entity(id, {1.0, 0.0})); // forward delta (+1, 0)
    ASSERT_TRUE(db.commit_transaction());

    const auto* moved = db.get_entity(id);
    ASSERT_TRUE(moved != nullptr);
    ASSERT_NEAR(moved->start_pt().x, 1.0, 1e-6);
    ASSERT_NEAR(moved->start_pt().y, 0.0, 1e-6);

    // Undo applies the inverse (-1, 0); the redo journal stores Move(-1, 0).
    ASSERT_TRUE(db.undo());
    const auto* undone = db.get_entity(id);
    ASSERT_TRUE(undone != nullptr);
    ASSERT_NEAR(undone->start_pt().x, 0.0, 1e-6);
    ASSERT_NEAR(undone->start_pt().y, 0.0, 1e-6);

    // Redo inverts the stored inverse back to (+1, 0).
    ASSERT_TRUE(db.redo());
    const auto* redone = db.get_entity(id);
    ASSERT_TRUE(redone != nullptr);
    ASSERT_NEAR(redone->start_pt().x, 1.0, 1e-6);
    ASSERT_NEAR(redone->start_pt().y, 0.0, 1e-6);

    return true;
}

// 6. Any new commit clears redo stack (M14)
TEST_CASE(UndoStack_ClearRedoOnNewMutation) {
    CadDatabase db;
    ASSERT_TRUE(db.begin_transaction());
    const uint64_t id1 = db.add_line({0.0, 0.0}, {10.0, 0.0});
    ASSERT_TRUE(id1 > 0);
    ASSERT_TRUE(db.commit_transaction());

    ASSERT_TRUE(db.undo());
    ASSERT_TRUE(db.can_redo());

    // New transaction committed while redo is available
    ASSERT_TRUE(db.begin_transaction());
    const uint64_t id2 = db.add_circle({5.0, 5.0}, 2.0);
    ASSERT_TRUE(id2 > 0);
    ASSERT_TRUE(db.commit_transaction());

    // Redo must now be cleared
    ASSERT_FALSE(db.can_redo());
    ASSERT_FALSE(db.redo());
    return true;
}

// 7. Vanished target: if an entity targeted by a delta vanished outside the
// transaction's own history, undo() must not report success. It
// used to revert what it could, consume the transaction and report
// TransactionPartiallyReverted; now it is refused before any change, with
// the specific error, and the transaction stays in the undo journal.
TEST_CASE(UndoStack_VanishedTarget_RefusesUnchanged) {
    CadDatabase db;

    ASSERT_TRUE(db.begin_transaction());
    const uint64_t id1 = db.add_line({0.0, 0.0}, {10.0, 0.0});
    const uint64_t id2 = db.add_circle({5.0, 5.0}, 2.0);
    ASSERT_TRUE(id1 > 0 && id2 > 0);
    ASSERT_TRUE(db.commit_transaction());
    ASSERT_EQ(db.size(), std::size_t{2});

    // Bypass undo history: remove id2 directly, outside any transaction.
    // The committed transaction's Add(id2) delta can no longer be inverted.
    ASSERT_TRUE(db.remove_entity(id2));
    ASSERT_EQ(db.size(), std::size_t{1});

    ASSERT_FALSE(db.undo());
    ASSERT_EQ(db.last_error(), KernelError::UnknownEntity);
    ASSERT_TRUE(db.get_entity(id1) != nullptr);
    ASSERT_EQ(db.size(), std::size_t{1});
    ASSERT_EQ(db.undo_depth(), std::size_t{1});
    ASSERT_FALSE(db.can_redo());

    return true;
}
