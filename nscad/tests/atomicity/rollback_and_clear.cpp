// NSCAD 2D CAD Kernel - rollback by moves and parked nodes, clear()
//
// Rollback now moves the saved values back out of the journal,
// gives removed entities and blocks back the nodes their removal parked and
// restores the draw order by swapping entities in place. These tests check
// that it still restores exactly what the transaction or the nested guard
// changed: the drawing, the draw order, the entity index, the original
// block spelling and the tables, also when a guard is rolled back before
// the outer transaction commits or rolls back. clear() now builds the
// default tables first and then empties the drawing, the tables and the
// undo/redo history together. The allocation order itself is checked in
// tests/test_fix137_alloc_rollback.cpp.
#include "test_framework.h"
#include "kernel.h"
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

using namespace nscad::kernel;

namespace {

// The document without its "next_id" line: rollback does not give back the
// ids of the entities it removes.
std::string drawing(const CadDatabase& db) {
    std::string json = db.serialize();
    const std::size_t at = json.find("\"next_id\"");
    if (at != std::string::npos) {
        json.erase(at, json.find('\n', at) - at);
    }
    return json;
}

std::vector<uint64_t> draw_order(const CadDatabase& db) {
    std::vector<uint64_t> ids;
    for (const CadEntity& e : db.entities()) {
        ids.push_back(e.id);
    }
    return ids;
}

// Every entity is found through the index at its own slot.
bool index_consistent(const CadDatabase& db) {
    for (const CadEntity& e : db.entities()) {
        if (db.get_entity(e.id) != &e) {
            return false;
        }
    }
    return true;
}

std::vector<uint64_t> add_segments(CadDatabase& db, int count) {
    std::vector<uint64_t> ids;
    for (int i = 0; i < count; ++i) {
        ids.push_back(db.add_line({0.0, 1.0 * i}, {10.0, 1.0 * i}));
    }
    return ids;
}

} // namespace

// Removals, a new line, moves and two draw order changes in one
// transaction: the rollback gives back the lines in their old order, and
// the index finds each of them at its slot.
TEST_CASE(Rollback_RestoresDrawOrderAndIndex) {
    CadDatabase db;
    const std::vector<uint64_t> w = add_segments(db, 6);
    const std::string before = drawing(db);
    const std::vector<uint64_t> order = draw_order(db);
    ASSERT_TRUE(db.begin_transaction());
    ASSERT_TRUE(db.move_to_front(w[1]));
    ASSERT_TRUE(db.remove_entity(w[3]));
    ASSERT_TRUE(db.add_line({0.0, 9.0}, {10.0, 9.0}) != 0);
    ASSERT_TRUE(db.move_entity(w[0], {1.0, 1.0}));
    ASSERT_TRUE(db.move_to_back(w[5]));
    ASSERT_TRUE(db.remove_entity(w[0]));
    ASSERT_TRUE(db.rollback_transaction());
    ASSERT_TRUE(drawing(db) == before);
    ASSERT_TRUE(draw_order(db) == order);
    ASSERT_TRUE(index_consistent(db));
    return true;
}

// A guard rolled back inside the transaction, then a commit: only the
// work outside the guard is in the step, and undo and redo replay it.
TEST_CASE(Savepoint_RollbackThenCommit_UndoRedo) {
    CadDatabase db;
    const std::vector<uint64_t> w = add_segments(db, 5);
    const std::string before = drawing(db);
    ASSERT_TRUE(db.begin_transaction());
    ASSERT_TRUE(db.remove_entity(w[0]));
    {
        TransactionGuard guard(db);
        ASSERT_TRUE(db.remove_entity(w[1]));
        ASSERT_TRUE(db.remove_entity(w[2]));
        ASSERT_TRUE(db.move_to_front(w[4]));
        guard.rollback();
    }
    ASSERT_TRUE(db.get_entity(w[1]) != nullptr);
    ASSERT_TRUE(db.get_entity(w[2]) != nullptr);
    ASSERT_TRUE(db.remove_entity(w[3]));
    ASSERT_TRUE(db.commit_transaction());
    const std::string after = drawing(db);
    ASSERT_EQ(db.size(), std::size_t{3});
    ASSERT_TRUE(index_consistent(db));
    ASSERT_TRUE(db.undo());
    ASSERT_TRUE(drawing(db) == before);
    ASSERT_TRUE(index_consistent(db));
    ASSERT_TRUE(db.redo());
    ASSERT_TRUE(drawing(db) == after);
    return true;
}

// A guard rolled back, more removals, then the outer rollback: each
// rollback finds the nodes its own removals parked.
TEST_CASE(Savepoint_RollbackThenOuterRollback) {
    CadDatabase db;
    const std::vector<uint64_t> w = add_segments(db, 5);
    const std::string before = drawing(db);
    const std::vector<uint64_t> order = draw_order(db);
    ASSERT_TRUE(db.begin_transaction());
    ASSERT_TRUE(db.remove_entity(w[0]));
    {
        TransactionGuard guard(db);
        ASSERT_TRUE(db.remove_entity(w[1]));
        ASSERT_TRUE(db.add_line({0.0, 7.0}, {10.0, 7.0}) != 0);
        ASSERT_TRUE(db.move_to_back(w[2]));
        guard.rollback();
    }
    ASSERT_TRUE(db.remove_entity(w[4]));
    ASSERT_TRUE(db.remove_entity(w[1]));
    ASSERT_TRUE(db.rollback_transaction());
    ASSERT_TRUE(drawing(db) == before);
    ASSERT_TRUE(draw_order(db) == order);
    ASSERT_TRUE(index_consistent(db));
    ASSERT_EQ(db.undo_depth(), std::size_t{0});
    return true;
}

// 300 lines, 250 removed, one copied and two added in one transaction:
// the rollback brings all 300 back, and the next transaction works on a
// correct index.
TEST_CASE(Rollback_ManyRemovals_IndexConsistent) {
    CadDatabase db;
    const std::vector<uint64_t> w = add_segments(db, 300);
    const std::string before = drawing(db);
    ASSERT_TRUE(db.begin_transaction());
    for (std::size_t i = 0; i < 250; ++i) {
        ASSERT_TRUE(db.remove_entity(w[i]));
    }
    SelectionSet sel;
    (void)sel.add(w[260]);
    db.set_selection(sel);
    ASSERT_EQ(db.copy_selection({20.0, 0.0}), std::size_t{1});
    db.clear_selection();
    ASSERT_TRUE(db.add_line({0.0, -1.0}, {10.0, -1.0}) != 0);
    ASSERT_TRUE(db.add_line({0.0, -2.0}, {10.0, -2.0}) != 0);
    ASSERT_TRUE(db.rollback_transaction());
    ASSERT_TRUE(drawing(db) == before);
    ASSERT_TRUE(index_consistent(db));
    ASSERT_TRUE(db.begin_transaction());
    ASSERT_TRUE(db.remove_entity(w[10]));
    ASSERT_TRUE(db.commit_transaction());
    ASSERT_EQ(db.size(), std::size_t{299});
    ASSERT_TRUE(index_consistent(db));
    return true;
}

namespace {

CadBlock block_named(const std::string& name, double width) {
    CadBlock block;
    block.name = name;
    CadEntity leaf;
    leaf.become(EntityType::Line);
    leaf.end_pt() = {0.0, width};
    block.entities.push_back(leaf);
    return block;
}

double leaf_length(const CadDatabase& db, const std::string& name) {
    const CadBlock* block = db.get_block(name);
    return block == nullptr ? -1.0 : block->entities.front().end_pt().y;
}

} // namespace

// A block removed, added again under another spelling with new content,
// another one redefined and a third one added: the rollback gives back the
// first spelling and content of each and drops the new one.
TEST_CASE(Rollback_Blocks_KeepSpellingAndContent) {
    CadDatabase db;
    ASSERT_TRUE(db.add_block(block_named("Open", 0.9)));
    ASSERT_TRUE(db.add_block(block_named("Square", 1.2)));
    const std::string before = drawing(db);
    ASSERT_TRUE(db.begin_transaction());
    ASSERT_TRUE(db.remove_block("OPEN"));
    ASSERT_TRUE(db.add_block(block_named("OPEN", 1.1)));
    ASSERT_TRUE(db.add_block(block_named("SQUARE", 1.5)));
    ASSERT_TRUE(db.add_block(block_named("Grid", 2.0)));
    ASSERT_TRUE(db.rollback_transaction());
    ASSERT_TRUE(drawing(db) == before);
    ASSERT_TRUE(db.blocks().begin()->first == "Open");
    ASSERT_NEAR(leaf_length(db, "open"), 0.9, 1e-12);
    ASSERT_NEAR(leaf_length(db, "square"), 1.2, 1e-12);
    ASSERT_FALSE(db.has_block("Grid"));
    return true;
}

// A block removed inside a guard that is rolled back, then removed again
// and committed: undo brings it back and redo removes it again.
TEST_CASE(Savepoint_RemovedBlock_ThenCommit) {
    CadDatabase db;
    ASSERT_TRUE(db.add_block(block_named("Open", 0.9)));
    ASSERT_TRUE(db.begin_transaction());
    {
        TransactionGuard guard(db);
        ASSERT_TRUE(db.remove_block("OPEN"));
        guard.rollback();
    }
    ASSERT_NEAR(leaf_length(db, "Open"), 0.9, 1e-12);
    ASSERT_TRUE(db.remove_block("Open"));
    ASSERT_TRUE(db.commit_transaction());
    ASSERT_FALSE(db.has_block("Open"));
    ASSERT_TRUE(db.undo());
    ASSERT_TRUE(db.blocks().begin()->first == "Open");
    ASSERT_TRUE(db.redo());
    ASSERT_FALSE(db.has_block("Open"));
    return true;
}

// A hidden layer, a new layer and a new linetype are rolled back.
TEST_CASE(Rollback_LayerAndTablesRestored) {
    CadDatabase db;
    CadLayer segments;
    segments.name = "EDGES";
    ASSERT_TRUE(db.add_layer(segments));
    const std::string before = drawing(db);
    ASSERT_TRUE(db.begin_transaction());
    ASSERT_TRUE(db.set_layer_visible("edges", false));
    CadLayer markers;
    markers.name = "OPENS";
    ASSERT_TRUE(db.add_layer(markers));
    CadLinetype lt;
    lt.name = "FENCE";
    lt.pattern = {1.0, -0.5};
    lt.pattern_length = 1.5;
    ASSERT_TRUE(db.add_linetype(lt));
    ASSERT_TRUE(db.rollback_transaction());
    ASSERT_TRUE(drawing(db) == before);
    ASSERT_TRUE(db.get_layer("EDGES")->visible);
    ASSERT_TRUE(db.get_layer("OPENS") == nullptr);
    ASSERT_FALSE(db.has_linetype("FENCE"));
    return true;
}

// clear() empties the drawing, the blocks, the tables and both journals;
// a new step after it can be undone and redone, and ids are not reused.
TEST_CASE(Clear_EmptiesDrawingTablesAndHistory) {
    CadDatabase db;
    const std::vector<uint64_t> w = add_segments(db, 3);
    ASSERT_TRUE(db.add_block(block_named("Open", 0.9)));
    for (int i = 0; i < 2; ++i) {
        ASSERT_TRUE(db.begin_transaction());
        CadLayer layer;
        layer.name = "L" + std::to_string(i);
        ASSERT_TRUE(db.add_layer(layer));
        ASSERT_TRUE(db.commit_transaction());
    }
    ASSERT_TRUE(db.undo());
    ASSERT_TRUE(db.clear());
    ASSERT_EQ(db.size(), std::size_t{0});
    ASSERT_EQ(db.undo_depth(), std::size_t{0});
    ASSERT_FALSE(db.can_redo());
    ASSERT_FALSE(db.undo());
    ASSERT_FALSE(db.redo());
    ASSERT_TRUE(db.blocks().empty());
    ASSERT_EQ(db.layers().size(), std::size_t{1});
    ASSERT_TRUE(db.has_linetype("DASHED"));
    ASSERT_TRUE(drawing(db) == drawing(CadDatabase{}));
    ASSERT_TRUE(db.begin_transaction());
    const uint64_t id = db.add_line({0.0, 0.0}, {1.0, 0.0});
    ASSERT_TRUE(db.commit_transaction());
    ASSERT_TRUE(id > w.back());
    ASSERT_TRUE(db.undo());
    ASSERT_EQ(db.size(), std::size_t{0});
    ASSERT_TRUE(db.redo());
    ASSERT_EQ(db.size(), std::size_t{1});
    return true;
}
