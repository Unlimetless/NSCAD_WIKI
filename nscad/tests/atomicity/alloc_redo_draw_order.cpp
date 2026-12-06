// NSCAD 2D CAD Kernel - redo of the draw order, index buckets on undo
//
// Undo and redo now give the opposite journal one full draw order
// (see tests/test_fix138_redo_draw_order.cpp). It is copied while the step
// is prepared, so redo still changes nothing visible before its last
// allocation and puts the marker back where it was. The prepare phase also
// sized the entity index with a plain reserve, which may shrink the bucket
// array with libc++ (and rehash again on the next large undo); it now uses
// the grow-only detail::reserve_buckets(). The probe (tests/alloc_probe.h)
// checks the drawing and both journals at every allocation.
#include "test_framework.h"
#include "kernel.h"
#include "alloc_probe.h"
#include <cstddef>
#include <cstdint>
#include <vector>

using namespace nscad::kernel;
using namespace nscad_alloc_probe;

namespace {

std::vector<uint64_t> draw_order(const CadDatabase& db) {
    std::vector<uint64_t> ids;
    for (const CadEntity& e : db.entities()) {
        ids.push_back(e.id);
    }
    return ids;
}

// Allocations made by one undo() of a step that removed the last line.
std::size_t undo_allocations(CadDatabase& db, bool& ok) {
    std::size_t allocations = 0;
    std::size_t late = 1;
    {
        ProbeScope probe(db, 0);
        ok = db.undo();
        allocations = g_probe.allocations;
        late = g_probe.late;
    }
    ok = ok && late == 0 && db.size() == 1;
    return allocations;
}

} // namespace

// Redo of a step that sent a new MARK marker behind the OUTLN lines: every
// allocation comes before the first visible change, and the marker is back
// at the bottom of the draw order (4 1 3 2, not 1 3 2 4).
TEST_CASE(AllocOrder_RedoDrawOrder_AllocatesBeforeFirstWrite) {
    CadDatabase db;
    CadLayer outln;
    outln.name = "OUTLN";
    (void)db.add_layer(outln);
    CadBlock mark;
    mark.name = "MARK";
    CadEntity leaf;
    leaf.become(EntityType::Line);
    leaf.end_pt() = {0.0, 0.9};
    mark.entities.push_back(leaf);
    (void)db.add_block(mark);
    std::vector<uint64_t> w;
    for (int i = 0; i < 3; ++i) {
        CadEntity e;
        e.become(EntityType::Line);
        e.layer = "OUTLN";
        e.end_pt() = {10.0, 1.0 * i};
        w.push_back(db.add_entity(e));
    }
    ASSERT_TRUE(db.begin_transaction());
    ASSERT_TRUE(db.move_to_front(w[1]));
    const uint64_t marker = db.add_insert("MARK", {4.0, 0.0});
    ASSERT_TRUE(db.move_to_back(marker));
    ASSERT_TRUE(db.commit_transaction());
    const std::vector<uint64_t> committed{marker, w[0], w[2], w[1]};
    ASSERT_TRUE(db.undo());
    std::size_t allocations = 0;
    std::size_t late = 1;
    bool ok = false;
    {
        ProbeScope probe(db, marker);
        ok = db.redo();
        allocations = g_probe.allocations;
        late = g_probe.late;
    }
    ASSERT_TRUE(ok);
    ASSERT_TRUE(allocations > 0);
    ASSERT_EQ(late, std::size_t{0});
    ASSERT_TRUE(draw_order(db) == committed);
    return true;
}

// Undo of a one-line removal allocates the same in a drawing that once had
// 2000 lines (a large, now nearly empty index) as in a one-line drawing:
// the index keeps its buckets instead of shrinking them.
TEST_CASE(AllocOrder_UndoAfterLargeRemoval_KeepsIndexBuckets) {
    CadDatabase one_segment;
    ASSERT_TRUE(one_segment.add_line({0.0, 0.0}, {10.0, 0.0}) != 0);
    ASSERT_TRUE(one_segment.begin_transaction());
    ASSERT_TRUE(one_segment.remove_entity(one_segment.entities().front().id));
    ASSERT_TRUE(one_segment.commit_transaction());

    CadDatabase emptied;
    std::vector<uint64_t> ids;
    ASSERT_TRUE(emptied.begin_transaction());
    for (int i = 0; i < 2000; ++i) ids.push_back(emptied.add_line({0.0, 1.0 * i}, {10.0, 1.0 * i}));
    ASSERT_TRUE(emptied.commit_transaction());
    ASSERT_TRUE(emptied.begin_transaction());
    for (std::size_t i = 0; i + 1 < ids.size(); ++i) ASSERT_TRUE(emptied.remove_entity(ids[i]));
    ASSERT_TRUE(emptied.commit_transaction());
    ASSERT_TRUE(emptied.begin_transaction());
    ASSERT_TRUE(emptied.remove_entity(ids.back()));
    ASSERT_TRUE(emptied.commit_transaction());

    bool one_segment_ok = false;
    bool emptied_ok = false;
    const std::size_t one_segment_allocations = undo_allocations(one_segment, one_segment_ok);
    const std::size_t emptied_allocations = undo_allocations(emptied, emptied_ok);
    ASSERT_TRUE(one_segment_ok);
    ASSERT_TRUE(emptied_ok);
    ASSERT_EQ(emptied_allocations, one_segment_allocations);
    ASSERT_TRUE(emptied.undo());
    ASSERT_EQ(emptied.size(), ids.size());
    return true;
}
