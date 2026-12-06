// NSCAD 2D CAD Kernel - rollback allocates nothing, clear() is all-or-nothing
//
// rollback_transaction() and the rollback of a nested
// TransactionGuard copied every entity, layer, table, block and draw order
// back out of the journal and gave each restored entity a new index entry.
// Rollback is noexcept, so a failed allocation there ended the program in
// the middle of the restore. Rollback now moves the saved values back (the
// journal entries are dropped right after) and reuses the index and block
// nodes that the removals parked, so it allocates nothing at all.
// clear() emptied the drawing first and built the default tables after
// that: a failure while creating them left an empty drawing that still had
// its undo and redo history. It now builds the tables first; the probe
// (tests/alloc_probe.h) checks the drawing and both journals at every
// allocation.
#include "test_framework.h"
#include "kernel.h"
#include "alloc_probe.h"
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

using namespace nscad::kernel;
using namespace nscad_alloc_probe;

namespace {

// Long enough that no name fits in a short string buffer.
const std::string LONG = "_NAME_LONG_ENOUGH_FOR_THE_HEAP";

struct Plan {
    uint64_t segment1 = 0;
    uint64_t segment2 = 0;
    uint64_t segment3 = 0;
    uint64_t marker = 0;
    uint64_t outline = 0;
};

CadBlock marker_block(const std::string& name, double width) {
    CadBlock marker;
    marker.name = name;
    CadEntity leaf;
    leaf.become(EntityType::Line);
    leaf.end_pt() = {0.0, width};
    marker.entities.push_back(leaf);
    return marker;
}

// Three lines, a marker insert, a square block and a closed polyline.
Plan make_plan(CadDatabase& db) {
    Plan p;
    CadLayer segments;
    segments.name = "EDGES" + LONG;
    (void)db.add_layer(segments);
    p.segment1 = db.add_line({0.0, 0.0}, {10.0, 0.0});
    p.segment2 = db.add_line({10.0, 0.0}, {10.0, 8.0});
    p.segment3 = db.add_line({10.0, 8.0}, {0.0, 8.0});
    (void)db.add_block(marker_block("OPEN" + LONG, 0.9));
    (void)db.add_block(marker_block("SQUARE" + LONG, 1.2));
    p.marker = db.add_insert("OPEN" + LONG, {4.0, 0.0});
    const std::vector<Point2D> outline{{0.0, 0.0}, {10.0, 0.0}, {10.0, 8.0}, {0.0, 8.0}};
    p.outline = db.add_polyline(outline, true);
    return p;
}

} // namespace

namespace {

// Two committed steps and one of them undone: an undo and a redo history.
void make_history(CadDatabase& db) {
    for (int i = 0; i < 2; ++i) {
        (void)db.begin_transaction();
        (void)db.add_line({0.0, 1.0 * i}, {10.0, 1.0 * i});
        CadLayer layer;
        layer.name = "L" + std::to_string(i) + LONG;
        (void)db.add_layer(layer);
        (void)db.commit_transaction();
    }
    (void)db.undo();
}

} // namespace

// clear() builds the default tables before it changes anything, then
// empties the drawing and both journals in one step.
TEST_CASE(AllocOrder_Clear_AllocatesBeforeFirstWrite) {
    CadDatabase db;
    (void)make_plan(db);
    make_history(db);
    ASSERT_EQ(db.undo_depth(), std::size_t{1});
    ASSERT_TRUE(db.can_redo());
    std::size_t allocations = 0;
    std::size_t late = 1;
    {
        ProbeScope probe(db, 0);
        ASSERT_TRUE(db.clear());
        allocations = g_probe.allocations;
        late = g_probe.late;
    }
    ASSERT_TRUE(allocations > 0);
    ASSERT_EQ(late, std::size_t{0});
    ASSERT_EQ(db.size(), std::size_t{0});
    ASSERT_EQ(db.undo_depth(), std::size_t{0});
    ASSERT_FALSE(db.can_redo());
    ASSERT_EQ(db.layers().size(), std::size_t{1});
    return true;
}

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

// Every kind of journal entry inside the open transaction: the layer
// table, a layer record, the three style tables, a new, a redefined and a
// removed block, a move, an update, the draw order, removed and added
// lines and a removed marker.
bool rich_changes(CadDatabase& db, const Plan& p) {
    CadLayer partition;
    partition.name = "PARTITION" + LONG;
    bool ok = db.add_layer(partition);
    ok = ok && db.set_layer_visible("EDGES" + LONG, false);
    CadLinetype lt;
    lt.name = "LT" + LONG;
    lt.pattern = {1.0, -0.5};
    lt.pattern_length = 1.5;
    ok = ok && db.add_linetype(lt);
    CadTextStyle ts;
    ts.name = "TS" + LONG;
    ok = ok && db.add_text_style(ts);
    DimStyle ds;
    ds.name = "DS" + LONG;
    ok = ok && db.add_dim_style(ds);
    ok = ok && db.add_block(marker_block("GRID" + LONG, 2.0));
    ok = ok && db.add_block(marker_block("SQUARE" + LONG, 1.5));
    ok = ok && db.move_entity(p.segment1, {0.0, 0.5});
    CadEntity outline = *db.get_entity(p.outline);
    outline.layer = "PARTITION" + LONG;
    ok = ok && db.update_entity(outline);
    ok = ok && db.move_to_front(p.segment2);
    ok = ok && db.remove_entity(p.segment3);
    ok = ok && db.remove_entity(p.marker);
    ok = ok && db.remove_block("OPEN" + LONG);
    ok = ok && db.add_line({0.0, 4.0}, {10.0, 4.0}) != 0;
    ok = ok && db.move_entity(p.segment1, {0.0, 0.25});
    return ok;
}

struct Probed {
    std::size_t allocations = 0;
    std::size_t late = 0;
};

Probed probed_rollback(CadDatabase& db) {
    Probed r;
    ProbeScope probe(db, 0);
    (void)db.rollback_transaction();
    r.allocations = g_probe.allocations;
    r.late = g_probe.late;
    return r;
}

} // namespace

// Rolling back the transaction with every kind of entry allocates nothing
// and gives back the drawing exactly.
TEST_CASE(AllocOrder_Rollback_RichTransaction_AllocatesNothing) {
    CadDatabase db;
    const Plan p = make_plan(db);
    const std::string before = drawing(db);
    ASSERT_TRUE(db.begin_transaction());
    ASSERT_TRUE(rich_changes(db, p));
    const Probed r = probed_rollback(db);
    ASSERT_EQ(r.allocations, std::size_t{0});
    ASSERT_FALSE(db.in_transaction());
    ASSERT_TRUE(drawing(db) == before);
    ASSERT_EQ(db.undo_depth(), std::size_t{0});
    return true;
}

// The rollback of a nested guard allocates nothing either, and the outer
// rollback after it still has every node it needs.
TEST_CASE(AllocOrder_Rollback_Savepoint_AllocatesNothing) {
    CadDatabase db;
    const Plan p = make_plan(db);
    const uint64_t pin = db.add_circle({5.0, 4.0}, 0.3);
    const std::string before = drawing(db);
    ASSERT_TRUE(db.begin_transaction());
    ASSERT_TRUE(db.remove_entity(pin));
    ASSERT_TRUE(db.remove_block("SQUARE" + LONG));
    const std::string outer = drawing(db);
    std::size_t inner_allocations = 1;
    {
        TransactionGuard guard(db);
        ASSERT_TRUE(rich_changes(db, p));
        ProbeScope probe(db, 0);
        guard.rollback();
        inner_allocations = g_probe.allocations;
    }
    ASSERT_EQ(inner_allocations, std::size_t{0});
    ASSERT_TRUE(db.in_transaction());
    ASSERT_TRUE(drawing(db) == outer);
    const Probed r = probed_rollback(db);
    ASSERT_EQ(r.allocations, std::size_t{0});
    ASSERT_TRUE(drawing(db) == before);
    return true;
}

// 200 lines; 190 of them are removed and one copy is made in the same
// transaction. The copy reserves index space for one more entry, which may
// shrink the bucket array (libc++ does). Rolling back puts the 190 lines
// back with their parked nodes; with a shrunken bucket array that is a
// rehash, which allocates.
TEST_CASE(AllocOrder_Rollback_AfterRemovalsAndCopy_AllocatesNothing) {
    CadDatabase db;
    std::vector<uint64_t> segments;
    for (int i = 0; i < 200; ++i) {
        segments.push_back(db.add_line({0.0, 1.0 * i}, {10.0, 1.0 * i}));
    }
    const std::string before = drawing(db);
    ASSERT_TRUE(db.begin_transaction());
    for (std::size_t i = 0; i < 190; ++i) {
        ASSERT_TRUE(db.remove_entity(segments[i]));
    }
    SelectionSet sel;
    (void)sel.add(segments[195]);
    db.set_selection(sel);
    ASSERT_EQ(db.copy_selection({20.0, 0.0}), std::size_t{1});
    db.clear_selection();
    const Probed r = probed_rollback(db);
    ASSERT_EQ(r.allocations, std::size_t{0});
    ASSERT_TRUE(drawing(db) == before);
    for (uint64_t id : segments) {
        ASSERT_TRUE(db.get_entity(id) != nullptr);
    }
    return true;
}

// A block removed, added again under another spelling and removed once
// more, and a second block only removed: the rollback brings both back
// with their first spelling and allocates nothing.
TEST_CASE(AllocOrder_Rollback_RemovedBlocks_AllocatesNothing) {
    CadDatabase db;
    (void)db.add_block(marker_block("Edge" + LONG, 0.9));
    (void)db.add_block(marker_block("Grid" + LONG, 2.0));
    const std::string before = drawing(db);
    ASSERT_TRUE(db.begin_transaction());
    ASSERT_TRUE(db.remove_block("EDGE" + LONG));
    ASSERT_TRUE(db.add_block(marker_block("EDGE" + LONG, 1.1)));
    ASSERT_TRUE(db.remove_block("edge" + LONG));
    ASSERT_TRUE(db.remove_block("grid" + LONG));
    const Probed r = probed_rollback(db);
    ASSERT_EQ(r.allocations, std::size_t{0});
    ASSERT_TRUE(drawing(db) == before);
    ASSERT_TRUE(db.blocks().begin()->first == "Edge" + LONG);
    return true;
}
