// NSCAD 2D CAD Kernel - the selection holds only live ids
// Invariant S: set_selection refuses a dead id (UnknownEntity);
// remove_entity, undo, redo and rollback drop the ids they remove. The
// selection is not journaled, so redo does not select again.
#include "test_framework.h"
#include "kernel.h"
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <string>

using namespace nscad::kernel;

namespace {

SelectionSet set_of(std::initializer_list<std::uint64_t> ids) {
    SelectionSet sel;
    for (const std::uint64_t id : ids) (void)sel.add(id);
    return sel;
}

} // namespace

// Replaces the two UnknownEntity remove_selection tests: a dead id
// can no longer enter the selection, so the refusal moved to set_selection.
TEST_CASE(SetSelection_RefusesDeadId) {
    for (const bool in_txn : {false, true}) {
        CadDatabase db;
        const std::uint64_t a = db.add_line({0.0, 0.0}, {10.0, 0.0});
        const std::uint64_t b = db.add_line({0.0, 1.0}, {10.0, 1.0});
        ASSERT_TRUE(db.set_selection(set_of({a})));
        if (in_txn) ASSERT_TRUE(db.begin_transaction());
        const std::string doc = db.serialize();
        ASSERT_FALSE(db.set_selection(set_of({a, b + 100, b})));
        ASSERT_EQ(db.last_error(), KernelError::UnknownEntity);
        ASSERT_EQ(db.selection().size(), std::size_t{1});
        ASSERT_TRUE(db.selection().contains(a));
        ASSERT_TRUE(db.serialize() == doc);
        if (in_txn) ASSERT_TRUE(db.commit_transaction());
        ASSERT_TRUE(db.set_selection(set_of({a, b})));
        ASSERT_EQ(db.last_error(), KernelError::None);
    }
    return true;
}

TEST_CASE(Selection_RemoveEntityDropsId) {
    CadDatabase db;
    const std::uint64_t a = db.add_line({0.0, 0.0}, {10.0, 0.0});
    const std::uint64_t b = db.add_line({0.0, 1.0}, {10.0, 1.0});
    ASSERT_TRUE(db.set_selection(set_of({a, b})));
    ASSERT_TRUE(db.remove_entity(a));
    ASSERT_EQ(db.selection().size(), std::size_t{1});
    ASSERT_TRUE(db.selection().contains(b));
    ASSERT_EQ(db.move_selection({1.0, 0.0}), std::size_t{1});
    return true;
}

TEST_CASE(Selection_UndoRedoDropDeadIds) {
    CadDatabase db;
    const std::uint64_t keep = db.add_line({0.0, 0.0}, {10.0, 0.0});
    ASSERT_TRUE(db.begin_transaction());
    const std::uint64_t dead = db.add_line({0.0, 1.0}, {10.0, 1.0});
    ASSERT_TRUE(db.commit_transaction());
    ASSERT_TRUE(db.set_selection(set_of({dead, keep})));
    ASSERT_TRUE(db.undo());
    ASSERT_EQ(db.selection().size(), std::size_t{1});
    ASSERT_TRUE(db.selection().contains(keep));
    ASSERT_TRUE(db.redo());
    ASSERT_TRUE(db.get_entity(dead) != nullptr);
    ASSERT_FALSE(db.selection().contains(dead));
    ASSERT_TRUE(db.set_selection(set_of({keep, dead})));
    ASSERT_EQ(db.remove_selection(), std::size_t{2});
    ASSERT_TRUE(db.undo());
    ASSERT_TRUE(db.selection().empty());
    ASSERT_TRUE(db.undo());
    ASSERT_TRUE(db.get_entity(dead) == nullptr);
    ASSERT_TRUE(db.selection().empty());
    return true;
}

TEST_CASE(Selection_UndoThenRemoveSelection_RemovesLiveRest) {
    CadDatabase db;
    const std::uint64_t keep = db.add_line({0.0, 0.0}, {10.0, 0.0});
    ASSERT_TRUE(db.begin_transaction());
    const std::uint64_t dead = db.add_line({0.0, 1.0}, {10.0, 1.0});
    ASSERT_TRUE(db.commit_transaction());
    ASSERT_TRUE(db.set_selection(set_of({keep, dead})));
    ASSERT_TRUE(db.undo());
    ASSERT_EQ(db.remove_selection(), std::size_t{1});
    ASSERT_TRUE(db.get_entity(keep) == nullptr);
    ASSERT_TRUE(db.selection().empty());
    return true;
}

TEST_CASE(Selection_RollbackDropsDeadIds) {
    CadDatabase db;
    const std::uint64_t keep = db.add_line({0.0, 0.0}, {10.0, 0.0});
    ASSERT_TRUE(db.begin_transaction());
    const std::uint64_t dead = db.add_line({0.0, 1.0}, {10.0, 1.0});
    ASSERT_TRUE(db.set_selection(set_of({keep, dead})));
    ASSERT_TRUE(db.rollback_transaction());
    ASSERT_EQ(db.selection().size(), std::size_t{1});
    ASSERT_TRUE(db.selection().contains(keep));
    ASSERT_EQ(db.selection().ids().size(), std::size_t{1});
    return true;
}

// A removal that fails half way (the second id names a hatch on a locked
// layer) reverts the first one and keeps the whole selection.
TEST_CASE(RemoveSelection_FailureKeepsSelection) {
    CadDatabase db;
    CadLayer fill;
    fill.name = "FILL";
    ASSERT_TRUE(db.add_layer(fill));
    const std::uint64_t first = db.add_line({0.0, 20.0}, {10.0, 20.0});
    const std::uint64_t outline = db.add_polyline({{0.0, 0.0}, {4.0, 0.0}, {4.0, 3.0}}, true);
    ASSERT_TRUE(db.add_hatch_associative(HatchKernel{}, {outline}, "FILL") != 0);
    ASSERT_TRUE(db.set_layer_locked("FILL", true));
    ASSERT_TRUE(db.set_selection(set_of({first, outline})));
    const std::string doc = db.serialize();
    ASSERT_EQ(db.remove_selection(), std::size_t{0});
    ASSERT_EQ(db.last_error(), KernelError::LayerLocked);
    ASSERT_TRUE(db.serialize() == doc);
    ASSERT_EQ(db.selection().size(), std::size_t{2});
    ASSERT_TRUE(db.selection().contains(first) && db.selection().contains(outline));
    return true;
}
