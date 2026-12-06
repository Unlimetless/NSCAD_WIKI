// NSCAD 2D CAD Kernel - selection edits are one all-or-nothing step
//
// move_selection() and remove_selection() did not journal
// anything outside a transaction, so undo() could not bring back a moved or
// deleted line. move_selection() also skipped an entity that move_entity()
// refused and reported success for the others. Every selection edit is now
// checked as a whole before the first write and runs as one step: its own
// transaction, or a savepoint inside the caller's transaction.
#include "test_framework.h"
#include "kernel.h"
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <string>
#include <vector>

using namespace nscad::kernel;

namespace {

// The document without its "next_id" line: ids of rolled back inserts are
// never reused, so next_id may differ while the drawing is the same.
std::string drawing(const CadDatabase& db) {
    std::string json = db.serialize();
    const std::size_t at = json.find("\"next_id\"");
    if (at != std::string::npos) {
        json.erase(at, json.find('\n', at) - at);
    }
    return json;
}

void select_ids(CadDatabase& db, std::initializer_list<std::uint64_t> ids) {
    SelectionSet sel;
    for (const std::uint64_t id : ids) (void)sel.add(id);
    db.set_selection(sel);
}

// A rectangular outline: four lines, and a OPEN block inserted in the bottom line.
struct Outline {
    std::vector<std::uint64_t> segments;
    std::uint64_t marker = 0;
};

Outline add_outline(CadDatabase& db) {
    Outline r;
    r.segments.push_back(db.add_line({0.0, 0.0}, {10.0, 0.0}));
    r.segments.push_back(db.add_line({10.0, 0.0}, {10.0, 8.0}));
    r.segments.push_back(db.add_line({10.0, 8.0}, {0.0, 8.0}));
    r.segments.push_back(db.add_line({0.0, 8.0}, {0.0, 0.0}));
    CadBlock marker;
    marker.name = "OPEN";
    CadEntity leaf;
    leaf.become(EntityType::Line);
    leaf.start_pt() = {0.0, 0.0};
    leaf.end_pt() = {0.0, 0.9};
    marker.entities.push_back(leaf);
    if (db.add_block(std::move(marker))) r.marker = db.add_insert("OPEN", {4.0, 0.0});
    return r;
}

} // namespace

// Deleting a line and the marker without a transaction is one undo step:
// undo() brings both back in their old draw order, redo() deletes them again.
TEST_CASE(RemoveSelection_NoTxn_OneUndoStep) {
    CadDatabase db;
    const Outline r = add_outline(db);
    ASSERT_TRUE(r.marker != 0);
    const std::string before = drawing(db);
    select_ids(db, {r.segments[1], r.marker});

    ASSERT_EQ(db.remove_selection(), 2u);
    ASSERT_EQ(db.size(), 3u);
    ASSERT_FALSE(db.in_transaction());
    ASSERT_EQ(db.undo_depth(), 1u);
    const std::string removed = drawing(db);

    ASSERT_TRUE(db.undo());
    ASSERT_TRUE(drawing(db) == before);
    ASSERT_TRUE(db.redo());
    ASSERT_TRUE(drawing(db) == removed);
    return true;
}

// Moving the outline without a transaction is one undo step, reverted exactly.
TEST_CASE(MoveSelection_NoTxn_OneUndoStep) {
    CadDatabase db;
    const Outline r = add_outline(db);
    const std::string before = drawing(db);
    select_ids(db, {r.segments[0], r.segments[1], r.segments[2], r.segments[3], r.marker});

    ASSERT_EQ(db.move_selection({0.1, 1e6}), 5u);
    ASSERT_EQ(db.undo_depth(), 1u);
    const std::string moved = drawing(db);
    ASSERT_TRUE(db.undo());
    ASSERT_TRUE(drawing(db) == before);
    ASSERT_TRUE(db.redo());
    ASSERT_TRUE(drawing(db) == moved);
    return true;
}

// A 1e-6 long line at x = 0.5 is valid, but moved by 8e6 both ends round to
// nearly the same x and the line is degenerate. The old move skipped it,
// moved the other line and returned 1 with last_error None. Now nothing moves.
TEST_CASE(MoveSelection_DegenerateAfterRounding_RefusesAll) {
    double x0 = 0.0;
    bool found = false;
    const double len = 1.0000001e-6;
    for (int k = 0; k < 100000 && !found; ++k) {
        const double xa = 0.502 + static_cast<double>(k) * 1e-7;
        const double d0 = (xa + len) - xa;
        const double d1 = ((xa + len) + 8e6) - (xa + 8e6);
        if (d0 * d0 >= 1.0000001e-12 && d1 * d1 < 1e-12) {
            x0 = xa;
            found = true;
        }
    }
    ASSERT_TRUE(found);
    for (const bool in_txn : {false, true}) {
        CadDatabase db;
        const std::uint64_t segment = db.add_line({0.0, 0.0}, {10.0, 0.0});
        const std::uint64_t tick = db.add_line({x0, 5.0}, {x0 + len, 5.0});
        ASSERT_TRUE(tick != 0);
        select_ids(db, {segment, tick});
        if (in_txn) ASSERT_TRUE(db.begin_transaction());
        const std::string before = drawing(db);

        ASSERT_EQ(db.move_selection({8e6, 0.0}), 0u);
        ASSERT_EQ(db.last_error(), KernelError::DegenerateLine);
        ASSERT_TRUE(drawing(db) == before);
        ASSERT_EQ(db.transaction_delta_count(), 0u);
        ASSERT_EQ(db.undo_depth(), 0u);
        ASSERT_EQ(db.selection().size(), 2u);
    }
    return true;
}

// Inside a user's transaction both calls stay part of it: nothing is
// committed on its own and a rollback restores the outline.
TEST_CASE(MoveRemove_InUserTxn_StayInUserTxn) {
    CadDatabase db;
    const Outline r = add_outline(db);
    const std::string before = drawing(db);
    ASSERT_TRUE(db.begin_transaction());
    select_ids(db, {r.segments[0], r.marker});
    ASSERT_EQ(db.move_selection({0.0, -1.0}), 2u);
    ASSERT_EQ(db.remove_selection(), 2u);
    ASSERT_TRUE(db.in_transaction());
    ASSERT_EQ(db.undo_depth(), 0u);
    ASSERT_TRUE(db.rollback_transaction());
    ASSERT_TRUE(drawing(db) == before);
    return true;
}

// An empty selection or a refused call adds no undo step and keeps the
// redo history.
TEST_CASE(MoveRemove_EmptyOrRefused_NoUndoStep) {
    CadDatabase db;
    CadLayer locked;
    locked.name = "LCK";
    ASSERT_TRUE(db.add_layer(locked));
    const Outline r = add_outline(db);
    const std::uint64_t fixed = db.add_line({0.0, -2.0}, {10.0, -2.0}, "LCK");
    ASSERT_TRUE(db.set_layer_locked("LCK", true));
    select_ids(db, {r.segments[0]});
    ASSERT_EQ(db.move_selection({1.0, 0.0}), 1u);
    ASSERT_TRUE(db.undo());
    ASSERT_TRUE(db.can_redo());

    db.clear_selection();
    ASSERT_EQ(db.move_selection({1.0, 0.0}), 0u);
    ASSERT_EQ(db.remove_selection(), 0u);
    select_ids(db, {r.segments[1], fixed});
    ASSERT_EQ(db.move_selection({1.0, 0.0}), 0u);
    ASSERT_EQ(db.last_error(), KernelError::LayerLocked);
    ASSERT_EQ(db.remove_selection(), 0u);
    ASSERT_EQ(db.last_error(), KernelError::LayerLocked);
    ASSERT_EQ(db.undo_depth(), 0u);
    ASSERT_TRUE(db.can_redo());
    return true;
}

namespace {

std::uint64_t next_id_of(const CadDatabase& db) {
    const std::string doc = db.serialize();
    const std::string key = "\"next_id\": ";
    const std::size_t at = doc.find(key);
    if (at == std::string::npos) return 0;
    std::uint64_t value = 0;
    for (std::size_t i = at + key.size(); i < doc.size() && doc[i] >= '0' && doc[i] <= '9'; ++i) {
        value = value * 10 + static_cast<std::uint64_t>(doc[i] - '0');
    }
    return value;
}

} // namespace

// Every copy is checked (the entity limit counts all copies) before the
// first write, so a refused copy of the outline uses up no entity id. The old
// code inserted copies until the limit and rolled them back: the next line
// drawn got id 8 instead of 6.
TEST_CASE(CopySelection_Refused_UsesNoEntityId) {
    for (const bool in_txn : {false, true}) {
        CadDatabase db;
        const Outline r = add_outline(db);
        select_ids(db, {r.segments[0], r.segments[1], r.segments[2]});
        db.set_entity_limit(db.size() + 2);
        if (in_txn) ASSERT_TRUE(db.begin_transaction());
        const std::uint64_t next = next_id_of(db);
        const std::string before = drawing(db);

        ASSERT_EQ(db.copy_selection({20.0, 0.0}), 0u);
        ASSERT_EQ(db.last_error(), KernelError::EntityLimitExceeded);
        ASSERT_TRUE(drawing(db) == before);
        ASSERT_EQ(next_id_of(db), next);
        ASSERT_EQ(db.transaction_delta_count(), 0u);
        ASSERT_EQ(db.undo_depth(), 0u);
    }
    return true;
}

// A line and its dimension fail the same transform for different reasons;
// the error reported is the one of the first in selection order. The old
// code checked in the iteration order of an unordered_map, so both
// selection orders reported the same error.
TEST_CASE(TransformSelection_FirstErrorInSelectionOrder) {
    for (const bool segment_first : {true, false}) {
        CadDatabase db;
        const std::uint64_t segment = db.add_line({0.0, 20.0}, {1.0, 20.0});
        const std::uint64_t dim = db.add_dimension({0.0, 20.0}, {1.0, 20.0}, {0.5, 21.0});
        ASSERT_TRUE(segment != 0 && dim != 0);
        if (segment_first) select_ids(db, {segment, dim});
        else select_ids(db, {dim, segment});
        const std::string before = drawing(db);

        ASSERT_EQ(db.transform_selection(Transform2D::scaling(1e-7, 1.0)), 0u);
        const KernelError expected =
            segment_first ? KernelError::DegenerateLine : KernelError::DegenerateDimension;
        ASSERT_EQ(db.last_error(), expected);
        ASSERT_TRUE(drawing(db) == before);
        ASSERT_EQ(db.undo_depth(), 0u);
    }
    return true;
}
