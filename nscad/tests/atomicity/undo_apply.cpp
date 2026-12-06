// NSCAD 2D CAD Kernel - undo and redo prepare, then apply
//
// undo() and redo() now prepare a whole step (the values to
// install, the opposite step, the container nodes and the draw order
// permutations) on a simulated state before they change anything, and
// then apply it with moves only. These tests check that the two-phase
// replay gives exactly the drawing the step-by-step replay gave: steps that
// change the same line, block or layer more than once, mix removals with
// the draw order, and run through the whole journal. The allocation order
// itself is checked in tests/test_fix136_alloc_undo.cpp.
#include "test_framework.h"
#include "kernel.h"
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

using namespace nscad::kernel;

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

std::vector<uint64_t> order_of(const CadDatabase& db) {
    std::vector<uint64_t> ids;
    for (const CadEntity& e : db.entities()) ids.push_back(e.id);
    return ids;
}

// The document without its "next_id" line: undo does not give back the ids
// of the entities it removes.
std::string drawing(const CadDatabase& db) {
    std::string json = db.serialize();
    const std::size_t at = json.find("\"next_id\"");
    if (at != std::string::npos) {
        json.erase(at, json.find('\n', at) - at);
    }
    return json;
}

} // namespace

// One step moves a line twice, changes its layer, sends it and another
// line to the front and back, removes it and adds a new line: undo gives back the line exactly as it
// was, in its place; redo gives the drawing after the step, three times.
TEST_CASE(Undo_SameSegmentManyTimes_RestoresExactly) {
    CadDatabase db;
    const uint64_t w1 = db.add_line({0.0, 0.0}, {10.0, 0.0});
    const uint64_t w2 = db.add_line({10.0, 0.0}, {10.0, 8.0});
    const uint64_t w3 = db.add_line({10.0, 8.0}, {0.0, 8.0});
    CadLayer segments;
    segments.name = "EDGES";
    ASSERT_TRUE(db.add_layer(segments));
    const std::string before = drawing(db);
    const std::vector<uint64_t> order_before = order_of(db);
    ASSERT_TRUE(db.begin_transaction());
    ASSERT_TRUE(db.move_entity(w2, {1.0, 0.0}));
    CadEntity e = *db.get_entity(w2);
    e.layer = "EDGES";
    ASSERT_TRUE(db.update_entity(e));
    ASSERT_TRUE(db.move_entity(w2, {0.0, 2.0}));
    ASSERT_TRUE(db.move_to_front(w2));
    ASSERT_TRUE(db.move_to_back(w3));
    ASSERT_TRUE(db.remove_entity(w2));
    const uint64_t w4 = db.add_line({0.0, 4.0}, {10.0, 4.0});
    ASSERT_TRUE(w4 != 0);
    ASSERT_TRUE(db.commit_transaction());
    const std::string after = db.serialize();
    for (int i = 0; i < 3; ++i) {
        ASSERT_TRUE(db.undo());
        ASSERT_TRUE(drawing(db) == before);
        ASSERT_TRUE(order_of(db) == order_before);
        ASSERT_TRUE(db.get_entity(w4) == nullptr);
        ASSERT_TRUE(db.redo());
        ASSERT_TRUE(db.serialize() == after);
        ASSERT_TRUE(db.get_entity(w2) == nullptr);
    }
    ASSERT_TRUE(db.get_entity(w1) != nullptr);
    return true;
}

// One step removes the block OPEN, adds it again as "Open", then redefines
// it and adds SQUARE: undo gives back the old key spelling and content,
// redo the new ones.
TEST_CASE(Undo_SameBlockManyTimes_RestoresKeySpelling) {
    CadDatabase db;
    ASSERT_TRUE(db.add_block(block_named("OPEN", 0.9)));
    const uint64_t marker = db.add_insert("OPEN", {4.0, 0.0});
    ASSERT_TRUE(marker != 0);
    const std::string before = drawing(db);
    ASSERT_TRUE(db.begin_transaction());
    ASSERT_TRUE(db.remove_entity(marker));
    ASSERT_TRUE(db.remove_block("open"));
    ASSERT_TRUE(db.add_block(block_named("Open", 1.0)));
    ASSERT_TRUE(db.add_block(block_named("OPEN", 1.1)));
    ASSERT_TRUE(db.add_block(block_named("SQUARE", 1.2)));
    ASSERT_TRUE(db.add_insert("Open", {6.0, 0.0}) != 0);
    ASSERT_TRUE(db.commit_transaction());
    const std::string after = db.serialize();
    ASSERT_TRUE(after.find("\"Open\"") != std::string::npos);
    ASSERT_TRUE(db.undo());
    ASSERT_TRUE(drawing(db) == before);
    ASSERT_TRUE(db.has_block("OPEN"));
    ASSERT_FALSE(db.has_block("SQUARE"));
    ASSERT_TRUE(db.get_entity(marker) != nullptr);
    ASSERT_TRUE(db.redo());
    ASSERT_TRUE(db.serialize() == after);
    ASSERT_TRUE(db.get_entity(marker) == nullptr);
    return true;
}

// One step changes a layer record, adds a layer, changes the new layer and
// the old one again, and adds a linetype, a text style and a dimension
// style: undo restores every table, redo the changed ones.
TEST_CASE(Undo_LayerAndStyleTables_RestoreExactly) {
    CadDatabase db;
    CadLayer segments;
    segments.name = "EDGES";
    ASSERT_TRUE(db.add_layer(segments));
    const std::string before = drawing(db);
    ASSERT_TRUE(db.begin_transaction());
    ASSERT_TRUE(db.set_layer_visible("EDGES", false));
    CadLayer aux_layer;
    aux_layer.name = "AUXILIARY";
    ASSERT_TRUE(db.add_layer(aux_layer));
    ASSERT_TRUE(db.set_layer_frozen("AUXILIARY", true));
    ASSERT_TRUE(db.set_layer_transparency("edges", 0.5));
    ASSERT_TRUE(db.add_linetype(CadLinetype{"LT1", "x", {1.0, -1.0}, 2.0}));
    CadTextStyle ts;
    ts.name = "TS1";
    ASSERT_TRUE(db.add_text_style(ts));
    DimStyle ds;
    ds.name = "DS1";
    ASSERT_TRUE(db.add_dim_style(ds));
    ASSERT_TRUE(db.add_linetype(CadLinetype{"LT2", "y", {2.0, -1.0}, 3.0}));
    ASSERT_TRUE(db.commit_transaction());
    const std::string after = db.serialize();
    ASSERT_TRUE(db.undo());
    ASSERT_TRUE(drawing(db) == before);
    ASSERT_FALSE(db.has_layer("AUXILIARY"));
    ASSERT_FALSE(db.has_linetype("LT1"));
    ASSERT_TRUE(db.get_layer("EDGES")->visible);
    ASSERT_TRUE(db.redo());
    ASSERT_TRUE(db.serialize() == after);
    ASSERT_TRUE(db.has_dim_style("DS1"));
    return true;
}

// The whole journal (100 steps that each add a line and reorder the
// drawing) undoes to the empty drawing and redoes to the full one; the
// depth stays 100 and no step is lost. A redone step keeps the
// draw order from before the step (without its new line), so the journal
// may shrink once; a second round trip keeps it byte for byte.
TEST_CASE(UndoRedo_FullJournal_KeepsEveryStep) {
    CadDatabase db;
    const uint64_t first = db.add_line({0.0, -1.0}, {1.0, -1.0});
    while (db.undo_depth() < UndoStack::MAX_DEPTH) {
        const double y = static_cast<double>(db.size());
        ASSERT_TRUE(db.begin_transaction());
        const uint64_t id = db.add_line({0.0, y}, {1.0, y});
        ASSERT_TRUE(id != 0);
        ASSERT_TRUE(db.move_to_back(id));
        ASSERT_TRUE(db.move_to_front(first));
        ASSERT_TRUE(db.commit_transaction());
    }
    const std::string full = db.serialize();
    const std::size_t bytes = db.undo_bytes();
    for (std::size_t i = 0; i < UndoStack::MAX_DEPTH; ++i) ASSERT_TRUE(db.undo());
    ASSERT_FALSE(db.can_undo());
    ASSERT_EQ(db.size(), std::size_t{1});
    for (std::size_t i = 0; i < UndoStack::MAX_DEPTH; ++i) ASSERT_TRUE(db.redo());
    ASSERT_FALSE(db.can_redo());
    ASSERT_EQ(db.undo_depth(), UndoStack::MAX_DEPTH);
    ASSERT_TRUE(db.undo_bytes() <= bytes);
    ASSERT_TRUE(db.serialize() == full);
    const std::size_t round_bytes = db.undo_bytes();
    for (std::size_t i = 0; i < UndoStack::MAX_DEPTH; ++i) ASSERT_TRUE(db.undo());
    ASSERT_EQ(db.size(), std::size_t{1});
    for (std::size_t i = 0; i < UndoStack::MAX_DEPTH; ++i) ASSERT_TRUE(db.redo());
    ASSERT_EQ(db.undo_depth(), UndoStack::MAX_DEPTH);
    ASSERT_EQ(db.undo_bytes(), round_bytes);
    ASSERT_TRUE(db.serialize() == full);
    return true;
}
