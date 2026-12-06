// NSCAD 2D CAD Kernel - copy_selection prepare-then-commit: allocation order
//
// copy_selection() inserted its copies one by one with
// add_entity(): each insert prepared itself, but the second copy allocated
// (an id_index_ node, space in entities_ or the journal) after the first
// copy was already visible, so a failed allocation there left the first
// copies in place and next_id moved. All copies are now inserted as one
// batch whose allocations all happen before the first copy is visible.
// The probe (tests/alloc_probe.h) counts allocations made after the first
// visible change of the document or the journal.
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

struct Plan {
    std::vector<uint64_t> selected;
};

// Three lines, a marker insert, a closed polyline and its associative fixture hatch (the
// copy of the hatch is remapped to the copy of the polyline), then lines until
// the entity storage is full, so the copies must grow it.
Plan make_plan(CadDatabase& db) {
    Plan p;
    p.selected.push_back(db.add_line({0.0, 0.0}, {10.0, 0.0}));
    p.selected.push_back(db.add_line({10.0, 0.0}, {10.0, 8.0}));
    p.selected.push_back(db.add_line({10.0, 8.0}, {0.0, 8.0}));
    CadBlock marker;
    marker.name = "OPEN_BLOCK_NAME_LONG_ENOUGH_FOR_THE_HEAP";
    CadEntity leaf;
    leaf.become(EntityType::Line);
    leaf.end_pt() = {0.0, 0.9};
    marker.entities.push_back(leaf);
    (void)db.add_block(marker);
    p.selected.push_back(db.add_insert(marker.name, {4.0, 0.0}));
    const std::vector<Point2D> outline{{0.0, 0.0}, {10.0, 0.0}, {10.0, 8.0}, {0.0, 8.0}};
    const uint64_t outline_id = db.add_polyline(outline, true);
    p.selected.push_back(outline_id);
    HatchKernel fixture;
    PolygonWithHoles shape;
    shape.outer = Polygon2D(outline);
    fixture.boundary_loops.push_back(shape);
    p.selected.push_back(db.add_hatch_associative(fixture, {outline_id}));
    double y = 100.0;
    while (db.entities().size() != db.entities().capacity()) {
        (void)db.add_line({0.0, y}, {1.0, y});
        y += 1.0;
    }
    return p;
}

void select_all(CadDatabase& db, const Plan& p) {
    SelectionSet sel;
    for (const uint64_t id : p.selected) (void)sel.add(id);
    db.set_selection(sel);
}

// The document without its "next_id" line: ids of rolled back inserts are
// never reused, so next_id differs after a rollback while the drawing is
// the same.
std::string drawing(const CadDatabase& db) {
    std::string json = db.serialize();
    const std::size_t at = json.find("\"next_id\"");
    if (at != std::string::npos) {
        json.erase(at, json.find('\n', at) - at);
    }
    return json;
}

std::size_t copy_late(CadDatabase& db, std::size_t& copied) {
    ProbeScope probe(db, 0);
    copied = db.copy_selection({0.0, 50.0});
    return g_probe.late;
}

} // namespace

// Inside a user's transaction that already holds a delta: no allocation
// after the first copy is visible, and the rollback restores the document.
TEST_CASE(AllocOrder_CopySelection_InTxn_AllocatesBeforeFirstWrite) {
    CadDatabase db;
    const Plan p = make_plan(db);
    for (const uint64_t id : p.selected) ASSERT_TRUE(id != 0);
    const std::string before = drawing(db);
    const std::size_t count = db.size();
    ASSERT_TRUE(db.begin_transaction());
    ASSERT_TRUE(db.move_entity(p.selected[0], {0.0, 0.5}));
    select_all(db, p);
    std::size_t copied = 0;
    const std::size_t late = copy_late(db, copied);
    ASSERT_EQ(copied, p.selected.size());
    ASSERT_EQ(late, std::size_t{0});
    ASSERT_EQ(db.size(), count + p.selected.size());
    ASSERT_EQ(db.transaction_delta_count(), 1 + p.selected.size());
    ASSERT_TRUE(db.rollback_transaction());
    ASSERT_EQ(db.size(), count);
    ASSERT_TRUE(drawing(db) == before);
    return true;
}

// Without a transaction the copy opens its own and commits it as the first
// step of the undo history: that journal push allocates nothing
// either, so the copy makes no allocation once the first copy is visible.
TEST_CASE(AllocOrder_CopySelection_NoTxn_AllocatesBeforeFirstWrite) {
    CadDatabase db;
    const Plan p = make_plan(db);
    ASSERT_EQ(db.undo_depth(), std::size_t{0});
    const std::string before = drawing(db);
    select_all(db, p);
    std::size_t copied = 0;
    const std::size_t late = copy_late(db, copied);
    ASSERT_EQ(copied, p.selected.size());
    ASSERT_EQ(late, std::size_t{0});
    ASSERT_FALSE(db.in_transaction());
    ASSERT_EQ(db.undo_depth(), std::size_t{1});
    ASSERT_TRUE(db.undo());
    ASSERT_TRUE(drawing(db) == before);
    return true;
}
