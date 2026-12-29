// NSCAD 2D CAD Kernel - associative hatch boundary references
//
// Every boundary id of a hatch names a live entity. An id with
// no owner gets one later: a fill made with a free id followed the
// unrelated square that later took that id. Such an id is UnknownEntity
// and nothing is written. add_hatch and add_hatch_associative
// apply the same rule.
// Removing a boundary dissociates its hatches in the same step.
#include "test_framework.h"
#include "kernel.h"
#include "internal/refint.hpp"
#include "nscad/precision.hpp"
#include <cstddef>
#include <cstdint>
#include <limits>
#include <string>
#include <vector>

using namespace nscad::kernel;

namespace {

std::uint64_t add_outline(CadDatabase& db) {
    return db.add_polyline({{0.0, 0.0}, {10.0, 0.0}, {10.0, 8.0}, {0.0, 8.0}}, true);
}

// The document (next id included), the open journal and the undo history.
std::string state(const CadDatabase& db) {
    return db.serialize() + "|" + std::to_string(db.transaction_delta_count()) + "|" +
           std::to_string(db.undo_depth());
}

} // namespace

// add_entity() and update_entity(), in a transaction and outside one.
TEST_CASE(Hatch_AddOrUpdateWithMissingBoundaryId_Refused) {
    for (const bool in_txn : {false, true}) {
        CadDatabase db;
        const std::uint64_t outline = add_outline(db);
        const std::uint64_t hatch = db.add_hatch_associative(HatchKernel{}, {outline});
        ASSERT_TRUE(hatch != 0);
        if (in_txn) ASSERT_TRUE(db.begin_transaction());
        const std::string before = state(db);
        CadEntity next = *db.get_entity(hatch);
        next.hatch().boundary_ids = {outline, 999999};
        ASSERT_FALSE(db.update_entity(next));
        ASSERT_EQ(db.last_error(), KernelError::UnknownEntity);
        next.id = 0;
        ASSERT_EQ(db.add_entity(next), 0u);
        ASSERT_EQ(db.last_error(), KernelError::UnknownEntity);
        // add_entity() checks before the id is given, so the hatch cannot
        // name the id it would get.
        next.hatch().boundary_ids = {hatch + 1};
        ASSERT_EQ(db.add_entity(next), 0u);
        ASSERT_EQ(db.last_error(), KernelError::UnknownEntity);
        ASSERT_TRUE(state(db) == before);
    }
    return true;
}

// The hatch is selected before its boundary, so the copy of the boundary
// is made after the copy of the hatch; the copy still follows it.
TEST_CASE(Hatch_CopySelection_HatchBeforeItsBoundary) {
    CadDatabase db;
    const std::uint64_t outline = add_outline(db);
    const std::uint64_t hatch = db.add_hatch_associative(HatchKernel{}, {outline});
    SelectionSet sel;
    (void)sel.add(hatch);
    (void)sel.add(outline);
    db.set_selection(sel);
    ASSERT_EQ(db.copy_selection({20.0, 0.0}), 2u);
    const CadEntity* copy = db.get_entity(hatch + 1);
    ASSERT_TRUE(copy != nullptr && copy->type() == EntityType::Hatch);
    ASSERT_EQ(copy->hatch().boundary_ids.size(), 1u);
    ASSERT_EQ(copy->hatch().boundary_ids[0], hatch + 2);
    ASSERT_TRUE(db.get_entity(hatch + 2)->type() == EntityType::Polyline);
    return true;
}

namespace {

// add_hatch_associative(ids) is refused with err and writes
// nothing, in a transaction and outside one.
bool refused(CadDatabase& db, const std::vector<std::uint64_t>& ids, KernelError err = KernelError::UnknownEntity) {
    for (const bool in_txn : {false, true}) {
        if (in_txn && !db.begin_transaction()) return false;
        const std::string before = state(db);
        if (db.add_hatch_associative(HatchKernel{}, ids) != 0) return false;
        if (db.last_error() != err || state(db) != before) return false;
        if (in_txn && !db.commit_transaction()) return false;
    }
    return true;
}

} // namespace

// Replaces the self-reference hatch-cycle terminate test and
// the mutual-reference hatch-cycle terminate test, which named free ids (the
// own id of the hatch is the free id 2 here). The old code accepted it,
// and the 1 x 1 square that later got id 2 became the fill boundary.
TEST_CASE(Hatch_AddWithMissingBoundaryId_Refused) {
    CadDatabase db;
    ASSERT_EQ(add_outline(db), 1u);
    ASSERT_TRUE(refused(db, {2}));
    ASSERT_TRUE(refused(db, {1, 2}));
    HatchKernel hk;
    hk.boundary_ids = {2};
    ASSERT_EQ(db.add_hatch(hk), 0u);
    ASSERT_EQ(db.last_error(), KernelError::UnknownEntity);
    ASSERT_EQ(db.add_polyline({{100.0, 100.0}, {101.0, 100.0}, {101.0, 101.0}, {100.0, 101.0}}, true), 2u);
    ASSERT_EQ(db.size(), 2u);
    return true;
}

// A line, an open polyline, a circle, an insert, the hatch itself,
// or a repeated id does not bound a region. Replaces the line, insert
// and circle boundary tests removed from earlier hatch-cycle tests.
TEST_CASE(Hatch_BoundaryThatIsNoClosedPolyline_Refused) {
    CadDatabase db;
    const std::uint64_t outline = add_outline(db);
    const std::uint64_t line = db.add_line({0.0, 0.0}, {10.0, 0.0});
    const std::uint64_t open = db.add_polyline({{0.0, 0.0}, {10.0, 0.0}, {10.0, 8.0}}, false);
    const std::uint64_t circle = db.add_circle({5.0, 4.0}, 1.0);
    CadBlock blk;
    blk.name = "B";
    blk.entities.push_back(*db.get_entity(line));
    ASSERT_TRUE(db.add_block(blk));
    const std::uint64_t ins = db.add_insert("B");
    const std::uint64_t hatch = db.add_hatch_associative(HatchKernel{}, {outline});
    ASSERT_TRUE(line != 0 && open != 0 && circle != 0 && ins != 0 && hatch != 0);
    for (const std::uint64_t bad : {line, open, circle, ins, hatch}) {
        ASSERT_TRUE(refused(db, {outline, bad}, KernelError::InvalidEntityProperty));
    }
    ASSERT_TRUE(refused(db, {outline, outline}, KernelError::InvalidEntityProperty));
    // update_entity() and add_entity(); a stored hatch cannot name itself.
    CadEntity next = *db.get_entity(hatch);
    next.hatch().boundary_ids = {outline, hatch};
    ASSERT_FALSE(db.update_entity(next));
    ASSERT_EQ(db.last_error(), KernelError::InvalidEntityProperty);
    next.id = 0;
    next.hatch().boundary_ids = {line};
    ASSERT_EQ(db.add_entity(next), 0u);
    ASSERT_EQ(db.last_error(), KernelError::InvalidEntityProperty);
    ASSERT_EQ(db.size(), 6u);
    return true;
}

// Removing the outline left the fill naming a dead id, so the
// saved file no longer loaded and the next entity to take the id
// would become the boundary. The fill is dissociated in the same undo step
// and keeps the outline loop; undo brings back both, redo removes again.
TEST_CASE(Hatch_RemoveBoundary_DissociatesInOneStep) {
    const std::vector<Point2D> square{{0.0, 0.0}, {10.0, 0.0}, {10.0, 8.0}, {0.0, 8.0}};
    for (const bool baked : {true, false}) {
        CadDatabase db;
        const std::uint64_t outline = add_outline(db);
        HatchKernel hk;
        if (baked) {
            PolygonWithHoles shape;
            shape.outer = Polygon2D(square);
            hk.boundary_loops.push_back(shape);
        }
        const std::uint64_t hatch = db.add_hatch_associative(hk, {outline});
        ASSERT_TRUE(hatch != 0);
        const std::string before = db.serialize();
        SelectionSet sel;
        (void)sel.add(outline);
        db.set_selection(sel);
        ASSERT_EQ(db.remove_selection(), 1u);
        const CadEntity* h = db.get_entity(hatch);
        ASSERT_TRUE(h != nullptr && db.get_entity(outline) == nullptr);
        ASSERT_TRUE(h->hatch().boundary_ids.empty());
        ASSERT_EQ(h->hatch().flags & HATCH_ASSOCIATIVE, 0u);
        ASSERT_EQ(h->hatch().boundary_loops.size(), 1u);
        const std::vector<Point2D>& got = h->hatch().boundary_loops[0].outer.vertices;
        ASSERT_EQ(got.size(), square.size());
        for (std::size_t i = 0; i < got.size(); ++i) {
            ASSERT_TRUE(got[i].nearly_equals(square[i], 1e-12));
        }
        CadDatabase reloaded;
        ASSERT_TRUE(reloaded.deserialize(db.serialize()));
        ASSERT_EQ(db.undo_depth(), 1u);
        ASSERT_TRUE(db.undo());
        ASSERT_TRUE(db.serialize() == before);
        ASSERT_TRUE(db.redo());
        ASSERT_TRUE(db.get_entity(outline) == nullptr);
        ASSERT_TRUE(db.get_entity(hatch)->hatch().boundary_ids.empty());
    }
    // Outside a transaction remove_entity() dissociates as well.
    CadDatabase db;
    const std::uint64_t outline = add_outline(db);
    const std::uint64_t hatch = db.add_hatch_associative(HatchKernel{}, {outline});
    ASSERT_TRUE(db.remove_entity(outline));
    ASSERT_TRUE(db.get_entity(hatch)->hatch().boundary_ids.empty());
    ASSERT_EQ(db.get_entity(hatch)->hatch().boundary_loops.size(), 1u);
    return true;
}

namespace {

// Same ring, start vertex free. Orientation is the caller's.
bool same_cycle(const std::vector<Point2D>& got, const std::vector<Point2D>& want) {
    if (got.size() != want.size() || got.empty()) {
        return false;
    }
    const std::size_t n = want.size();
    for (std::size_t shift = 0; shift < n; ++shift) {
        std::size_t i = 0;
        while (i < n) {
            std::size_t j = i + shift;
            if (j >= n) {
                j -= n;
            }
            if (!got[i].nearly_equals(want[j], policy::GEOMETRIC_EPS)) {
                break;
            }
            ++i;
        }
        if (i == n) {
            return true;
        }
    }
    return false;
}

bool arc_boundary_loop(const std::vector<double>& bulges) {
    const std::vector<Point2D> pts{{0.0, 0.0}, {2.0, 0.0}};
    CadDatabase db;
    const std::uint64_t outline = db.add_polyline(pts, bulges, true);
    if (outline == 0) {
        return false;
    }
    const std::uint64_t hatch = db.add_hatch_associative(HatchKernel{}, {outline});
    if (hatch == 0) {
        return false;
    }
    const CadEntity* stored = db.get_entity(hatch);
    if (stored == nullptr || stored->hatch().boundary_loops.size() != 1) {
        return false;
    }
    const std::vector<Point2D>& got = stored->hatch().boundary_loops[0].outer.vertices;
    Polygon2D want(Geometry::tessellate_polyline(pts, bulges, true));
    want.ensure_ccw();
    return got.size() > 2 && same_cycle(got, want.vertices);
}

} // namespace

// Two semicircles on (0,0) to (2,0) are the unit disc. The stored
// loop is that arc's tessellation. Its polygon area is the chord
// polygon, so it is not required to equal pi.
TEST_CASE(Hatch_ClosedTwoPointArc_IsABoundary) {
    const std::vector<Point2D> pts{{0.0, 0.0}, {2.0, 0.0}};
    const std::vector<double> bulges{1.0, 1.0};
    ASSERT_NEAR(Geometry::bulge_ring_signed_area(pts, bulges), PI, 1e-15);
    ASSERT_TRUE(arc_boundary_loop(bulges));
    ASSERT_TRUE(arc_boundary_loop({1.0, 0.0}));
    return true;
}

// A straight closed pair is not a polyline, and it is not a boundary
// when handed to the hatch check directly.
TEST_CASE(Hatch_ClosedTwoPointStraight_IsNotABoundary) {
    CadDatabase db;
    ASSERT_EQ(db.add_polyline({{0.0, 0.0}, {2.0, 0.0}}, true), 0u);
    ASSERT_EQ(db.last_error(), KernelError::DegeneratePolyline);
    CadEntity straight;
    straight.become(EntityType::Polyline);
    straight.is_closed() = true;
    straight.points() = {{0.0, 0.0}, {2.0, 0.0}};
    ASSERT_EQ(db.add_entity(straight), 0u);
    ASSERT_EQ(db.last_error(), KernelError::DegeneratePolyline);
    CadEntity hatch;
    hatch.become(EntityType::Hatch);
    hatch.hatch().boundary_ids = {1};
    const KernelError err = detail::boundary_ids_error(hatch, [&](std::uint64_t) { return &straight; });
    ASSERT_EQ(err, KernelError::InvalidEntityProperty);
    return true;
}

// Dissociation writes the hatch, so a hatch on a locked layer
// refuses the removal of its boundary (LayerLocked), as update_entity()
// would, and nothing is written.
TEST_CASE(Hatch_RemoveBoundary_LockedHatchLayer_Refused) {
    CadDatabase db;
    CadLayer fill;
    fill.name = "FILL";
    ASSERT_TRUE(db.add_layer(fill));
    const std::uint64_t outline = add_outline(db);
    ASSERT_TRUE(db.add_hatch_associative(HatchKernel{}, {outline}, "FILL") != 0);
    ASSERT_TRUE(db.set_layer_locked("FILL", true));
    for (const bool in_txn : {false, true}) {
        if (in_txn) ASSERT_TRUE(db.begin_transaction());
        const std::string before = state(db);
        ASSERT_FALSE(db.remove_entity(outline));
        ASSERT_EQ(db.last_error(), KernelError::LayerLocked);
        ASSERT_TRUE(state(db) == before);
        if (in_txn) ASSERT_TRUE(db.commit_transaction());
    }
    return true;
}

TEST_CASE(Hatch_AScaleBelowZeroLeavesTheFill) {
    CadDatabase db;
    HatchKernel hk;
    PolygonWithHoles loop;
    loop.outer.vertices = {{0.0, 0.0}, {4.0, 0.0}, {4.0, 3.0}};
    hk.boundary_loops.push_back(loop);
    const uint64_t id = db.add_hatch_baked(hk);
    ASSERT_TRUE(id > 0);

    CadEntity bad = *db.get_entity(id);
    bad.hatch().scale = -1.0;
    ASSERT_FALSE(db.update_entity(bad));
    ASSERT_EQ(db.last_error(), KernelError::InvalidCoordinates);
    ASSERT_NEAR(db.get_entity(id)->hatch().scale, 1.0, 1e-9);

    bad = *db.get_entity(id);
    bad.hatch().angle_rad = std::numeric_limits<double>::quiet_NaN();
    ASSERT_FALSE(db.update_entity(bad));
    ASSERT_EQ(db.last_error(), KernelError::InvalidCoordinates);
    ASSERT_NEAR(db.get_entity(id)->hatch().angle_rad, 0.0, 1e-9);

    bad = *db.get_entity(id);
    bad.hatch().pattern_id.clear();
    ASSERT_FALSE(db.update_entity(bad));
    ASSERT_EQ(db.last_error(), KernelError::InvalidCoordinates);
    ASSERT_EQ(db.get_entity(id)->hatch().pattern_id, std::string{"SOLID"});
    return true;
}
