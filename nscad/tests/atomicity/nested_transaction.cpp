// NSCAD 2D CAD Kernel - nested TransactionGuard
//
// A TransactionGuard ends only what it opened. Built while a
// transaction is open, it opens a savepoint inside it: commit() keeps its
// work in the outer transaction, rollback() or leaving the scope without
// commit() reverts only the work done since the savepoint. The guard used
// to roll back (or commit) the OUTER transaction instead: a helper with its
// own guard silently deleted the lines the caller had just drawn.
#include "test_framework.h"
#include "kernel.h"
#include <bit>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

using namespace nscad::kernel;

namespace {

// Stored doubles are the literals the test assigned. Bit equality keeps
// that exact check; -Wfloat-equal rejects comparing the values with ==.
bool same_bits(double a, double b) {
    return std::bit_cast<std::uint64_t>(a) == std::bit_cast<std::uint64_t>(b);
}

// The user draws a rectangle: four lines on layer "0".
std::vector<uint64_t> add_segments(CadDatabase& db) {
    std::vector<uint64_t> ids;
    ids.push_back(db.add_line({0.0, 0.0}, {10.0, 0.0}));
    ids.push_back(db.add_line({10.0, 0.0}, {10.0, 8.0}));
    ids.push_back(db.add_line({10.0, 8.0}, {0.0, 8.0}));
    ids.push_back(db.add_line({0.0, 8.0}, {0.0, 0.0}));
    return ids;
}

// The document without its "next_id" line: rollback and undo never reuse
// entity ids, so next_id may differ while the drawing is the same.
std::string drawing(const CadDatabase& db) {
    std::string json = db.serialize();
    const std::size_t at = json.find("\"next_id\"");
    if (at != std::string::npos) {
        json.erase(at, json.find('\n', at) - at);
    }
    return json;
}

// A helper with its own guard that does nothing and does not commit.
void idle_helper(CadDatabase& db) {
    TransactionGuard guard(db);
}

} // namespace

// The audit case: four lines, a helper opens and drops a nested guard. The
// lines stay, the outer transaction stays open and commits as one step.
TEST_CASE(NestedGuard_ScopeExit_KeepsOuterSegments) {
    CadDatabase db;
    ASSERT_TRUE(db.begin_transaction());
    const std::vector<uint64_t> segments = add_segments(db);
    const std::string drawn = drawing(db);
    const std::size_t deltas = db.transaction_delta_count();

    idle_helper(db);

    ASSERT_TRUE(db.in_transaction());
    ASSERT_EQ(db.size(), std::size_t{4});
    ASSERT_EQ(drawing(db), drawn);
    ASSERT_EQ(db.transaction_delta_count(), deltas);
    ASSERT_TRUE(db.commit_transaction());
    ASSERT_EQ(db.last_error(), KernelError::None);
    for (const uint64_t id : segments) {
        ASSERT_TRUE(db.get_entity(id) != nullptr);
    }
    ASSERT_TRUE(db.undo());
    ASSERT_EQ(db.size(), std::size_t{0});
    ASSERT_FALSE(db.can_undo());
    return true;
}

// Leaving a nested guard without commit() reverts exactly the work done
// inside it: an add, a move, an update and a remove of outer lines.
TEST_CASE(NestedGuard_ScopeExit_RevertsOnlyInnerWork) {
    CadDatabase db;
    ASSERT_TRUE(db.begin_transaction());
    const std::vector<uint64_t> segments = add_segments(db);
    const std::string drawn = drawing(db);
    const std::size_t deltas = db.transaction_delta_count();
    {
        TransactionGuard guard(db);
        ASSERT_TRUE(db.in_transaction());
        ASSERT_TRUE(db.add_line({0.0, 4.0}, {10.0, 4.0}) != 0);
        ASSERT_TRUE(db.move_entity(segments[0], {0.5, 0.25}));
        CadEntity changed = *db.get_entity(segments[1]);
        changed.end_pt() = {10.0, 9.0};
        ASSERT_TRUE(db.update_entity(changed));
        ASSERT_TRUE(db.remove_entity(segments[2]));
        ASSERT_EQ(db.size(), std::size_t{4});
    }
    ASSERT_TRUE(db.in_transaction());
    ASSERT_EQ(drawing(db), drawn);
    ASSERT_EQ(db.transaction_delta_count(), deltas);
    ASSERT_EQ(db.last_error(), KernelError::None);
    ASSERT_TRUE(db.rollback_transaction());
    ASSERT_EQ(db.size(), std::size_t{0});
    return true;
}

// commit() of a nested guard keeps its work in the outer transaction: the
// outer transaction stays open and journals everything as one undo step.
TEST_CASE(NestedGuard_Commit_MergesIntoOuter) {
    CadDatabase db;
    const std::string empty = drawing(db);
    ASSERT_TRUE(db.begin_transaction());
    add_segments(db);
    {
        TransactionGuard guard(db);
        ASSERT_TRUE(db.add_line({0.0, 4.0}, {10.0, 4.0}) != 0);
        guard.commit();
        ASSERT_TRUE(db.in_transaction());
        ASSERT_EQ(db.last_error(), KernelError::None);
    }
    ASSERT_TRUE(db.in_transaction());
    ASSERT_EQ(db.size(), std::size_t{5});
    ASSERT_TRUE(db.commit_transaction());
    const std::string done = drawing(db);
    ASSERT_TRUE(db.undo());
    ASSERT_EQ(drawing(db), empty);
    ASSERT_FALSE(db.can_undo());
    ASSERT_TRUE(db.redo());
    ASSERT_EQ(drawing(db), done);
    return true;
}

// The audit case 1b: a nested commit() used to commit the outer transaction
// early, so the later lines were not journalled and the user's cancel failed.
TEST_CASE(NestedGuard_Commit_OuterRollbackRevertsAll) {
    CadDatabase db;
    ASSERT_TRUE(db.begin_transaction());
    ASSERT_TRUE(db.add_line({0.0, 0.0}, {10.0, 0.0}) != 0);
    {
        TransactionGuard guard(db);
        ASSERT_TRUE(db.add_line({10.0, 0.0}, {10.0, 8.0}) != 0);
        guard.commit();
    }
    ASSERT_TRUE(db.in_transaction());
    ASSERT_TRUE(db.add_line({10.0, 8.0}, {0.0, 8.0}) != 0);
    ASSERT_TRUE(db.rollback_transaction());
    ASSERT_EQ(db.size(), std::size_t{0});
    ASSERT_FALSE(db.can_undo());
    return true;
}

// rollback() of a nested guard reverts its work at once; a later commit()
// and the destructor do nothing more.
TEST_CASE(NestedGuard_ExplicitRollback_ThenCommitDoesNothing) {
    CadDatabase db;
    ASSERT_TRUE(db.begin_transaction());
    add_segments(db);
    const std::string drawn = drawing(db);
    {
        TransactionGuard guard(db);
        ASSERT_TRUE(db.add_line({0.0, 4.0}, {10.0, 4.0}) != 0);
        guard.rollback();
        ASSERT_EQ(drawing(db), drawn);
        ASSERT_TRUE(db.in_transaction());
        ASSERT_TRUE(db.add_line({0.0, 5.0}, {10.0, 5.0}) != 0);
        guard.commit();
    }
    ASSERT_TRUE(db.in_transaction());
    ASSERT_EQ(db.size(), std::size_t{5});
    ASSERT_TRUE(db.commit_transaction());
    return true;
}

// Three levels: the innermost guard reverts only its own line, the middle
// guard commits into the outer transaction.
TEST_CASE(NestedGuards_ThreeLevels) {
    CadDatabase db;
    ASSERT_TRUE(db.begin_transaction());
    add_segments(db);
    uint64_t middle = 0;
    {
        TransactionGuard outer_helper(db);
        middle = db.add_line({0.0, 4.0}, {10.0, 4.0});
        ASSERT_TRUE(middle != 0);
        const std::string before_inner = drawing(db);
        {
            TransactionGuard inner_helper(db);
            ASSERT_TRUE(db.add_line({5.0, 0.0}, {5.0, 8.0}) != 0);
            ASSERT_TRUE(db.move_entity(middle, {0.0, 1.0}));
        }
        ASSERT_EQ(drawing(db), before_inner);
        outer_helper.commit();
    }
    ASSERT_TRUE(db.in_transaction());
    ASSERT_EQ(db.size(), std::size_t{5});
    ASSERT_TRUE(db.get_entity(middle) != nullptr);
    ASSERT_TRUE(db.commit_transaction());
    ASSERT_TRUE(db.undo());
    ASSERT_EQ(db.size(), std::size_t{0});
    return true;
}

// A guard never ends a transaction it did not open: here its own
// transaction was committed directly and the user began a new one.
TEST_CASE(Guard_DoesNotEndForeignTransaction) {
    CadDatabase db;
    {
        TransactionGuard guard(db);
        ASSERT_TRUE(db.add_line({0.0, 0.0}, {10.0, 0.0}) != 0);
        ASSERT_TRUE(db.commit_transaction());
        ASSERT_TRUE(db.begin_transaction());
        ASSERT_TRUE(db.add_line({0.0, 1.0}, {10.0, 1.0}) != 0);
    }
    ASSERT_TRUE(db.in_transaction());
    ASSERT_EQ(db.size(), std::size_t{2});
    ASSERT_TRUE(db.commit_transaction());
    return true;
}

// A nested guard whose outer transaction was ended by other code does
// nothing, also when a new transaction is open by then.
TEST_CASE(NestedGuard_AfterOuterEnded_DoesNothing) {
    CadDatabase db;
    ASSERT_TRUE(db.begin_transaction());
    {
        TransactionGuard guard(db);
        ASSERT_TRUE(db.add_line({0.0, 0.0}, {10.0, 0.0}) != 0);
        ASSERT_TRUE(db.commit_transaction());
        ASSERT_TRUE(db.begin_transaction());
        add_segments(db);
    }
    ASSERT_TRUE(db.in_transaction());
    ASSERT_EQ(db.size(), std::size_t{5});
    ASSERT_TRUE(db.commit_transaction());
    return true;
}

// The transaction serial survives deserialize(): a guard of the previous
// document cannot take a transaction of the loaded one for its own.
TEST_CASE(Guard_AfterDeserialize_DoesNotEndNewTransaction) {
    CadDatabase source;
    add_segments(source);
    const std::string json = source.serialize();
    CadDatabase db;
    {
        TransactionGuard guard(db);
        ASSERT_TRUE(db.commit_transaction());
        ASSERT_TRUE(db.deserialize(json));
        ASSERT_TRUE(db.begin_transaction());
        ASSERT_TRUE(db.add_line({0.0, 4.0}, {10.0, 4.0}) != 0);
    }
    ASSERT_TRUE(db.in_transaction());
    ASSERT_EQ(db.size(), std::size_t{5});
    ASSERT_TRUE(db.commit_transaction());
    return true;
}

// Direct nesting through begin_transaction() is still refused, and a nested
// guard reports no error when it opens its savepoint.
TEST_CASE(DirectNestedBegin_StillRefused) {
    CadDatabase db;
    ASSERT_TRUE(db.begin_transaction());
    ASSERT_FALSE(db.begin_transaction());
    ASSERT_EQ(db.last_error(), KernelError::NestedTransaction);
    {
        TransactionGuard guard(db);
        ASSERT_EQ(db.last_error(), KernelError::None);
        ASSERT_TRUE(db.in_transaction());
    }
    ASSERT_TRUE(db.in_transaction());
    ASSERT_TRUE(db.commit_transaction());
    return true;
}

// Record-once snapshots (layer table, style tables) are taken again inside
// a nested guard, so its rollback removes only the records it added.
TEST_CASE(NestedGuard_TableSnapshots_RevertOnlyInnerRecords) {
    CadDatabase db;
    const std::string empty = drawing(db);
    ASSERT_TRUE(db.begin_transaction());
    ASSERT_TRUE(db.add_layer(CadLayer{"OUTLN"}));
    CadLinetype outer_lt;
    outer_lt.name = "NSCAD_OUTER";
    outer_lt.pattern = {1.0, -0.5};
    outer_lt.pattern_length = 1.5;
    ASSERT_TRUE(db.add_linetype(outer_lt));
    DimStyle outer_ds;
    outer_ds.name = "OUTER";
    ASSERT_TRUE(db.add_dim_style(outer_ds));
    const std::string outer_done = drawing(db);
    {
        TransactionGuard guard(db);
        ASSERT_TRUE(db.add_layer(CadLayer{"MARK"}));
        CadLinetype inner_lt = outer_lt;
        inner_lt.name = "NSCAD_INNER";
        ASSERT_TRUE(db.add_linetype(inner_lt));
        DimStyle inner_ds;
        inner_ds.name = "INNER";
        ASSERT_TRUE(db.add_dim_style(inner_ds));
    }
    ASSERT_TRUE(db.in_transaction());
    ASSERT_EQ(drawing(db), outer_done);
    ASSERT_TRUE(db.get_layer("OUTLN") != nullptr);
    ASSERT_TRUE(db.get_layer("MARK") == nullptr);
    ASSERT_TRUE(db.get_linetype("NSCAD_INNER") == nullptr);
    ASSERT_TRUE(db.get_dim_style("INNER") == nullptr);
    ASSERT_TRUE(db.rollback_transaction());
    ASSERT_EQ(drawing(db), empty);
    return true;
}

// A block changed by the outer transaction and again inside a nested guard:
// the guard's rollback restores the outer version, the outer rollback the
// state before both. The name is still recorded afterwards, so a later
// outer change of the block is reverted as well.
TEST_CASE(NestedGuard_BlockChangedInBoth) {
    CadDatabase db;
    const std::string empty = drawing(db);
    CadBlock v1;
    v1.name = "MARK";
    CadEntity line;
    line.become(EntityType::Line);
    line.start_pt() = {0.0, 0.0};
    line.end_pt() = {1.0, 0.0};
    v1.entities.push_back(line);
    CadBlock v2 = v1;
    v2.base_point = {5.0, 5.0};
    ASSERT_TRUE(db.begin_transaction());
    ASSERT_TRUE(db.add_block(v1));
    const std::string outer_done = drawing(db);
    {
        TransactionGuard guard(db);
        ASSERT_TRUE(db.add_block(v2));
        ASSERT_TRUE(same_bits(db.get_block("MARK")->base_point.x, 5.0));
    }
    ASSERT_EQ(drawing(db), outer_done);
    ASSERT_TRUE(db.get_block("MARK") != nullptr);
    ASSERT_TRUE(db.add_block(v2));
    ASSERT_TRUE(db.rollback_transaction());
    ASSERT_EQ(drawing(db), empty);
    ASSERT_TRUE(db.get_block("MARK") == nullptr);
    return true;
}

// A block first changed inside a nested guard that is rolled back is no
// longer marked as recorded: a later outer change records it again and the
// outer rollback removes it.
TEST_CASE(NestedGuard_BlockOnlyInner_RecordedAgainLater) {
    CadDatabase db;
    const std::string empty = drawing(db);
    CadBlock blk;
    blk.name = "PROFILE";
    CadEntity line;
    line.become(EntityType::Line);
    line.start_pt() = {0.0, 0.0};
    line.end_pt() = {2.0, 0.0};
    blk.entities.push_back(line);
    ASSERT_TRUE(db.begin_transaction());
    ASSERT_TRUE(db.add_line({0.0, 0.0}, {10.0, 0.0}) != 0);
    {
        TransactionGuard guard(db);
        ASSERT_TRUE(db.add_block(blk));
    }
    ASSERT_TRUE(db.get_block("PROFILE") == nullptr);
    ASSERT_TRUE(db.add_block(blk));
    ASSERT_TRUE(db.rollback_transaction());
    ASSERT_EQ(drawing(db), empty);
    return true;
}

// The draw order snapshot is taken again inside a nested guard.
TEST_CASE(NestedGuard_DrawOrder_RevertsOnlyInnerReorder) {
    CadDatabase db;
    const std::vector<uint64_t> segments = add_segments(db);
    const std::string before = drawing(db);
    ASSERT_TRUE(db.begin_transaction());
    ASSERT_TRUE(db.move_to_front(segments[0]));
    const std::string outer_done = drawing(db);
    {
        TransactionGuard guard(db);
        ASSERT_TRUE(db.move_to_back(segments[3]));
        ASSERT_TRUE(db.move_to_front(segments[1]));
    }
    ASSERT_EQ(drawing(db), outer_done);
    ASSERT_TRUE(db.rollback_transaction());
    ASSERT_EQ(drawing(db), before);
    return true;
}

// A transaction that holds the snapshots of a committed nested guard next
// to its own undoes and redoes exactly.
TEST_CASE(NestedGuard_MergedSnapshots_UndoRedoExact) {
    CadDatabase db;
    const std::vector<uint64_t> segments = add_segments(db);
    const std::string before = drawing(db);
    ASSERT_TRUE(db.begin_transaction());
    ASSERT_TRUE(db.add_layer(CadLayer{"OUTLN"}));
    ASSERT_TRUE(db.move_to_front(segments[0]));
    {
        TransactionGuard guard(db);
        ASSERT_TRUE(db.add_layer(CadLayer{"MARK"}));
        ASSERT_TRUE(db.move_to_back(segments[2]));
        ASSERT_TRUE(db.remove_entity(segments[1]));
        guard.commit();
    }
    ASSERT_TRUE(db.add_layer(CadLayer{"PROFILE"}));
    ASSERT_TRUE(db.commit_transaction());
    const std::string after = drawing(db);
    ASSERT_TRUE(db.undo());
    ASSERT_EQ(drawing(db), before);
    ASSERT_TRUE(db.redo());
    ASSERT_EQ(drawing(db), after);
    ASSERT_TRUE(db.undo());
    ASSERT_EQ(drawing(db), before);
    return true;
}
