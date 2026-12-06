// NSCAD 2D CAD Kernel - undo and redo apply atomically: allocation order
//
// undo() and redo() took the step off the journal first and then
// applied its deltas one by one, copying entities, layers, tables, blocks
// and the draw order as they went. Every one of those copies came after a
// visible change (the step was already gone, then part of the drawing was
// already changed), so an allocation failure there lost the step and left
// a half-applied drawing. A step is now prepared first (every allocation,
// nothing visible changes) and then applied with moves only; it leaves the
// journal only after it is applied. The probe (tests/alloc_probe.h) checks
// the drawing, the undo depth, the redo flag and the journal size at every
// allocation: each must still be as before the call, so a failure at any
// allocation would leave the drawing and both journals unchanged, and the
// same call can simply be made again.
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

// Three lines, a marker insert and a closed polyline on a layer of their own.
Plan make_plan(CadDatabase& db) {
    Plan p;
    CadLayer segments;
    segments.name = "EDGES" + LONG;
    (void)db.add_layer(segments);
    p.segment1 = db.add_line({0.0, 0.0}, {10.0, 0.0});
    p.segment2 = db.add_line({10.0, 0.0}, {10.0, 8.0});
    p.segment3 = db.add_line({10.0, 8.0}, {0.0, 8.0});
    (void)db.add_block(marker_block("OPEN" + LONG, 0.9));
    p.marker = db.add_insert("OPEN" + LONG, {4.0, 0.0});
    const std::vector<Point2D> outline{{0.0, 0.0}, {10.0, 0.0}, {10.0, 8.0}, {0.0, 8.0}};
    p.outline = db.add_polyline(outline, true);
    return p;
}

struct Probed {
    bool done = false;
    std::size_t allocations = 0;
    std::size_t late = 0;
};

Probed probed_undo(CadDatabase& db) {
    Probed r;
    ProbeScope probe(db, 0);
    r.done = db.undo();
    r.allocations = g_probe.allocations;
    r.late = g_probe.late;
    return r;
}

Probed probed_redo(CadDatabase& db) {
    Probed r;
    ProbeScope probe(db, 0);
    r.done = db.redo();
    r.allocations = g_probe.allocations;
    r.late = g_probe.late;
    return r;
}

} // namespace

// remove_selection() of the lines and the marker is one step with a draw
// order snapshot; its undo puts them back in place and order.
TEST_CASE(AllocOrder_Undo_RemoveSelection_AllocatesBeforeFirstWrite) {
    CadDatabase db;
    const Plan p = make_plan(db);
    const std::string before = db.serialize();
    SelectionSet sel;
    (void)sel.add(p.segment1);
    (void)sel.add(p.marker);
    (void)sel.add(p.segment3);
    db.set_selection(sel);
    ASSERT_EQ(db.remove_selection(), std::size_t{3});
    const std::string after = db.serialize();
    const Probed u = probed_undo(db);
    ASSERT_TRUE(u.done);
    ASSERT_TRUE(u.allocations > 0);
    ASSERT_EQ(u.late, std::size_t{0});
    ASSERT_TRUE(db.serialize() == before);
    const Probed r = probed_redo(db);
    ASSERT_TRUE(r.done);
    ASSERT_EQ(r.late, std::size_t{0});
    ASSERT_TRUE(db.serialize() == after);
    return true;
}

namespace {

// The document without its "next_id" line: undo does not give back the ids
// of the entities it removes, so next_id differs while the drawing is the
// same.
std::string drawing(const CadDatabase& db) {
    std::string json = db.serialize();
    const std::size_t at = json.find("\"next_id\"");
    if (at != std::string::npos) {
        json.erase(at, json.find('\n', at) - at);
    }
    return json;
}

// One step with every kind of delta: the layer table, a layer record, the
// three style tables, a block, a move, an update, the draw order, a removed
// line, a removed marker and an added line.
bool commit_rich_step(CadDatabase& db, const Plan& p) {
    if (!db.begin_transaction()) return false;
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
    ok = ok && db.add_block(marker_block("SQUARE" + LONG, 1.2));
    ok = ok && db.move_entity(p.segment1, {0.0, 0.5});
    CadEntity outline = *db.get_entity(p.outline);
    outline.layer = "PARTITION" + LONG;
    ok = ok && db.update_entity(outline);
    ok = ok && db.move_to_front(p.segment2);
    ok = ok && db.remove_entity(p.segment3);
    ok = ok && db.remove_entity(p.marker);
    ok = ok && db.add_line({0.0, 4.0}, {10.0, 4.0}) != 0;
    ok = ok && db.move_entity(p.segment1, {0.0, 0.25});
    if (!ok) {
        (void)db.rollback_transaction();
        return false;
    }
    return db.commit_transaction();
}

} // namespace

// Undo, redo and undo again of the step with every kind of delta: no
// allocation after the first visible change, and each call restores the
// drawing exactly.
TEST_CASE(AllocOrder_Undo_RichStep_AllocatesBeforeFirstWrite) {
    CadDatabase db;
    const Plan p = make_plan(db);
    const std::string before = drawing(db);
    ASSERT_TRUE(commit_rich_step(db, p));
    const std::string after = db.serialize();
    ASSERT_EQ(db.undo_depth(), std::size_t{1});
    const Probed u = probed_undo(db);
    ASSERT_TRUE(u.done);
    ASSERT_TRUE(u.allocations > 0);
    ASSERT_EQ(u.late, std::size_t{0});
    ASSERT_TRUE(drawing(db) == before);
    ASSERT_EQ(db.undo_depth(), std::size_t{0});
    ASSERT_TRUE(db.can_redo());
    const Probed r = probed_redo(db);
    ASSERT_TRUE(r.done);
    ASSERT_TRUE(r.allocations > 0);
    ASSERT_EQ(r.late, std::size_t{0});
    ASSERT_TRUE(db.serialize() == after);
    ASSERT_EQ(db.undo_depth(), std::size_t{1});
    ASSERT_FALSE(db.can_redo());
    const Probed again = probed_undo(db);
    ASSERT_TRUE(again.done);
    ASSERT_EQ(again.late, std::size_t{0});
    return true;
}

// Ten steps that each move a line, add a line and a block and send a line
// to the back: every undo and every redo of the chain allocates only
// before its first visible change and restores the drawing of its step.
TEST_CASE(AllocOrder_UndoRedo_Chain_AllocatesBeforeFirstWrite) {
    CadDatabase db;
    const Plan p = make_plan(db);
    std::vector<std::string> states{drawing(db)};
    for (int i = 0; i < 10; ++i) {
        ASSERT_TRUE(db.begin_transaction());
        ASSERT_TRUE(db.move_entity(p.segment1, {0.0, 1.0}));
        ASSERT_TRUE(db.add_line({0.0, 20.0 + i}, {10.0, 20.0 + i}) != 0);
        ASSERT_TRUE(db.add_block(marker_block("B" + std::to_string(i) + LONG, 1.0)));
        ASSERT_TRUE(db.move_to_back(i % 2 == 0 ? p.segment3 : p.marker));
        ASSERT_TRUE(db.commit_transaction());
        states.push_back(drawing(db));
    }
    for (std::size_t i = 10; i > 0; --i) {
        const Probed u = probed_undo(db);
        ASSERT_TRUE(u.done);
        ASSERT_EQ(u.late, std::size_t{0});
        ASSERT_TRUE(drawing(db) == states[i - 1]);
    }
    for (std::size_t i = 1; i <= 10; ++i) {
        const Probed r = probed_redo(db);
        ASSERT_TRUE(r.done);
        ASSERT_EQ(r.late, std::size_t{0});
        ASSERT_TRUE(drawing(db) == states[i]);
    }
    ASSERT_EQ(db.undo_depth(), std::size_t{10});
    ASSERT_FALSE(db.can_redo());
    return true;
}
