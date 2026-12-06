// NSCAD 2D CAD Kernel - edit operations all or nothing inside a transaction
//
// An edit operation that changes several entities runs inside
// one scope: its own transaction when none is open, otherwise a savepoint
// inside the caller's transaction. A failure reverts exactly the work of
// the operation. Inside a caller's transaction the steps before the failing
// one used to stay: with an entity limit of 4 and three lines selected,
// copy_selection() returned 0 (EntityLimitExceeded) and left one copy.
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

// Three lines of a rectangle.
std::vector<std::uint64_t> add_segments(CadDatabase& db) {
    std::vector<std::uint64_t> ids;
    ids.push_back(db.add_line({0.0, 0.0}, {10.0, 0.0}));
    ids.push_back(db.add_line({10.0, 0.0}, {10.0, 8.0}));
    ids.push_back(db.add_line({10.0, 8.0}, {0.0, 8.0}));
    return ids;
}

} // namespace

// The user opens a transaction and draws the fourth line, then copies the
// three other lines with space for one more entity only. The copy is refused
// as a whole; the user's line and transaction stay.
TEST_CASE(CopySelection_InUserTxn_EntityLimit_RevertsOnlyTheCall) {
    CadDatabase db;
    const std::vector<std::uint64_t> w = add_segments(db);
    select_ids(db, {w[0], w[1], w[2]});
    ASSERT_TRUE(db.begin_transaction());
    ASSERT_TRUE(db.add_line({0.0, 8.0}, {0.0, 0.0}) != 0);
    db.set_entity_limit(db.size() + 1);
    const std::string before = drawing(db);
    const std::size_t deltas = db.transaction_delta_count();

    ASSERT_EQ(db.copy_selection({20.0, 0.0}), 0u);
    ASSERT_EQ(db.last_error(), KernelError::EntityLimitExceeded);
    ASSERT_EQ(db.size(), 4u);
    ASSERT_TRUE(drawing(db) == before);
    ASSERT_EQ(db.transaction_delta_count(), deltas);
    ASSERT_TRUE(db.in_transaction());
    ASSERT_EQ(db.selection().size(), 3u);

    ASSERT_TRUE(db.commit_transaction());
    ASSERT_TRUE(db.undo());
    ASSERT_EQ(db.size(), 3u);
    return true;
}

// Three vertical lines and one horizontal line, scaled by 1e-7 in x: the
// horizontal line becomes degenerate. Wherever it is in the selection, the
// transform is refused and no entity changes inside the user's transaction
// (the old code wrote the entities it reached before the degenerate one).
TEST_CASE(TransformSelection_InUserTxn_Degenerate_RevertsOnlyTheCall) {
    for (int bad = 0; bad < 4; ++bad) {
        CadDatabase db;
        SelectionSet sel;
        for (int i = 0; i < 4; ++i) {
            const double x = static_cast<double>(i);
            const std::uint64_t id = (i == bad) ? db.add_line({0.0, 20.0}, {1.0, 20.0})
                                                : db.add_line({x, 0.0}, {x, 10.0});
            (void)sel.add(id);
        }
        db.set_selection(sel);
        ASSERT_TRUE(db.begin_transaction());
        ASSERT_TRUE(db.add_line({0.0, 30.0}, {5.0, 30.0}) != 0);
        const std::string before = drawing(db);

        ASSERT_EQ(db.transform_selection(Transform2D::scaling(1e-7, 1.0)), 0u);
        ASSERT_EQ(db.last_error(), KernelError::DegenerateLine);
        ASSERT_TRUE(drawing(db) == before);
        ASSERT_EQ(db.transaction_delta_count(), 1u);
        ASSERT_TRUE(db.in_transaction());
        ASSERT_TRUE(db.rollback_transaction());
    }
    return true;
}

// Inside a nested TransactionGuard the operation opens a savepoint inside
// the guard's: a refused copy reverts only itself, the guard still owns its
// own savepoint, and the guard's work is kept or reverted as the guard says.
TEST_CASE(CopySelection_InNestedGuard_GuardStillOwnsItsScope) {
    for (const bool keep : {true, false}) {
        CadDatabase db;
        const std::vector<std::uint64_t> w = add_segments(db);
        select_ids(db, {w[0], w[1], w[2]});
        ASSERT_TRUE(db.begin_transaction());
        ASSERT_TRUE(db.add_line({0.0, 8.0}, {0.0, 0.0}) != 0);   // user's line
        const std::string outer = drawing(db);
        {
            TransactionGuard guard(db);
            ASSERT_TRUE(db.add_circle({5.0, 4.0}, 0.5) != 0);     // helper's pin
            const std::string inner = drawing(db);
            db.set_entity_limit(db.size() + 1);
            ASSERT_EQ(db.copy_selection({20.0, 0.0}), 0u);
            ASSERT_EQ(db.last_error(), KernelError::EntityLimitExceeded);
            ASSERT_TRUE(drawing(db) == inner);
            ASSERT_EQ(db.transaction_delta_count(), 2u);
            if (keep) guard.commit();
            else guard.rollback();
        }
        ASSERT_TRUE(db.in_transaction());
        ASSERT_EQ(db.size(), keep ? 5u : 4u);
        if (!keep) ASSERT_TRUE(drawing(db) == outer);
        ASSERT_TRUE(db.commit_transaction());
    }
    return true;
}

// Successful operations inside a user's transaction stay part of it: they
// commit nothing on their own, a rollback reverts them with the user's
// work, and after commit one undo step reverts them all.
TEST_CASE(Success_InUserTxn_StaysInUserTxn) {
    for (const bool roll_back : {true, false}) {
        CadDatabase db;
        const std::vector<std::uint64_t> w = add_segments(db);
        const std::uint64_t left = db.add_line({0.0, 8.0}, {0.0, 0.5});
        const std::string before = drawing(db);
        ASSERT_TRUE(db.begin_transaction());
        select_ids(db, {w[0], w[1]});
        ASSERT_EQ(db.copy_selection({0.0, 20.0}), 2u);
        ASSERT_EQ(db.transform_selection(Transform2D::translation({1.0, 0.0})), 2u);
        ASSERT_TRUE(!db.offset_entity(w[2], 0.2).empty());
        ASSERT_TRUE(db.fillet_lines(w[0], left, 0.5) != 0);
        ASSERT_EQ(db.last_error(), KernelError::None);
        ASSERT_TRUE(db.in_transaction());
        ASSERT_EQ(db.undo_depth(), 0u);
        if (roll_back) {
            ASSERT_TRUE(db.rollback_transaction());
        } else {
            ASSERT_TRUE(db.commit_transaction());
            ASSERT_EQ(db.undo_depth(), 1u);
            ASSERT_TRUE(db.undo());
        }
        ASSERT_TRUE(drawing(db) == before);
    }
    return true;
}

// Without a transaction each operation is one undo step of its own.
TEST_CASE(Success_NoTxn_OneUndoStepEach) {
    CadDatabase db;
    const std::vector<std::uint64_t> w = add_segments(db);
    const std::string before = drawing(db);
    select_ids(db, {w[0], w[1]});
    ASSERT_EQ(db.copy_selection({0.0, 20.0}), 2u);
    ASSERT_EQ(db.transform_selection(Transform2D::rotation(0.5)), 2u);
    ASSERT_TRUE(!db.offset_entity(w[2], 0.2).empty());
    ASSERT_EQ(db.undo_depth(), 3u);
    ASSERT_FALSE(db.in_transaction());
    ASSERT_TRUE(db.undo());
    ASSERT_TRUE(db.undo());
    ASSERT_TRUE(db.undo());
    ASSERT_TRUE(drawing(db) == before);
    return true;
}
