// NSCAD 2D CAD Kernel - edit-op guards and atomic stretch_grip
//
// stretch_grip() used to edit the stored entity in place:
// a drag that degenerated the shape returned DegenerateShape but left the
// degenerate entity stored, a locked layer was ignored, no undo delta was
// recorded, and a midpoint drag could store a point beyond MAX_COORDINATE
// with Ok, after which the saved document failed to load ("Entity failed
// validation"). move_entity() did not enforce its documented layer lock.
// extend_entity() called front()/back() on the points of a polyline without
// a size check.
// Contract: stretch_grip() edits a copy and commits it through
// update_entity(); on any result other than Ok the stored entity is
// unchanged. A locked layer gives LayerLocked. Inside a transaction a
// stretch is undone like move_entity(). The edit ops check the geometry they
// read (detail::edit_shape_error) and return an error code for a shape they
// cannot read.
#include "test_framework.h"
#include "kernel.h"
#include "internal/edit_guards.hpp"
#include <cmath>
#include <cstdint>
#include <limits>
#include <string>
#include <vector>

using namespace nscad::kernel;

namespace {

GripPoint grip(uint64_t id, GripRole role, uint32_t sub, const Point2D& pos) {
    GripPoint g;
    g.position = pos;
    g.role = role;
    g.entity_id = id;
    g.sub_index = sub;
    return g;
}

bool same_line(const CadEntity* e, const Point2D& s, const Point2D& t) {
    return e != nullptr && e->start_pt().distance_to(s) <= 1e-12 && e->end_pt().distance_to(t) <= 1e-12;
}

bool reloads(const CadDatabase& db) {
    CadDatabase copy;
    return deserialize_database(copy, db.serialize()).ok && copy.size() == db.size();
}

bool add_named_layer(CadDatabase& db, const std::string& name) {
    return db.add_layer(CadLayer{name});
}

} // namespace

// A drag that collapses a line returns DegenerateShape; the stored line,
// the bounds and the saved document are unchanged.
TEST_CASE(StretchGrip_DegenerateDrag_LeavesEntityUnchanged) {
    CadDatabase db;
    const uint64_t id = db.add_line({0.0, 0.0}, {10.0, 0.0});
    ASSERT_TRUE(id != 0);
    const Bounds2D before = db.bounds();

    const StretchResult r = db.stretch_grip(id, grip(id, GripRole::Endpoint, 1, {10.0, 0.0}), {0.0, 0.0});
    ASSERT_EQ(r, StretchResult::DegenerateShape);
    ASSERT_TRUE(same_line(db.get_entity(id), {0.0, 0.0}, {10.0, 0.0}));
    const Bounds2D after = db.bounds();
    ASSERT_NEAR(after.max_pt.x, before.max_pt.x, 1e-12);
    ASSERT_TRUE(reloads(db));

    // An arc end grip dragged onto the start angle collapses the sweep: the
    // copy fails validation (DegenerateArc) and the stored arc is kept.
    const uint64_t arc = db.add_arc({0.0, 20.0}, 5.0, 0.0, PI / 2.0);
    ASSERT_TRUE(arc != 0);
    const StretchResult ra = db.stretch_grip(arc, grip(arc, GripRole::Endpoint, 1, {0.0, 25.0}), {5.0, 20.0});
    ASSERT_EQ(ra, StretchResult::DegenerateShape);
    ASSERT_TRUE(db.last_error() == KernelError::DegenerateArc);
    const CadEntity* ea = db.get_entity(arc);
    ASSERT_TRUE(ea != nullptr);
    ASSERT_NEAR(ea->end_angle(), PI / 2.0, 1e-12);
    ASSERT_TRUE(reloads(db));
    return true;
}

// The A2 case: a midpoint drag that pushes an endpoint past
// MAX_COORDINATE (end.x = 1.98e8) used to return Ok and store it.
TEST_CASE(StretchGrip_PastCoordinateCap_Refused) {
    CadDatabase db;
    const uint64_t id = db.add_line({-9.9e7, 0.0}, {9.9e7, 0.0});
    ASSERT_TRUE(id != 0);
    const StretchResult r = db.stretch_grip(id, grip(id, GripRole::Midpoint, 0, {0.0, 0.0}), {9.9e7, 0.0});
    ASSERT_EQ(r, StretchResult::InvalidResult);
    ASSERT_TRUE(db.last_error() == KernelError::CoordinateOutOfRange);
    ASSERT_TRUE(same_line(db.get_entity(id), {-9.9e7, 0.0}, {9.9e7, 0.0}));
    ASSERT_TRUE(reloads(db));

    // A polyline midpoint grip behaves the same.
    const uint64_t pl = db.add_polyline({{9.0e7, 0.0}, {9.5e7, 0.0}, {9.5e7, 1.0}});
    ASSERT_TRUE(pl != 0);
    const StretchResult rp = db.stretch_grip(pl, grip(pl, GripRole::Midpoint, 0, {9.25e7, 0.0}), {9.9e7, 0.0});
    ASSERT_EQ(rp, StretchResult::InvalidResult);
    const CadEntity* ep = db.get_entity(pl);
    ASSERT_TRUE(ep != nullptr);
    ASSERT_NEAR(ep->points()[0].x, 9.0e7, 1e-12);
    ASSERT_NEAR(ep->points()[1].x, 9.5e7, 1e-12);
    ASSERT_TRUE(reloads(db));
    return true;
}

// A locked layer refuses every stretch with LayerLocked, valid or not.
TEST_CASE(StretchGrip_LockedLayer_Refused) {
    CadDatabase db;
    ASSERT_TRUE(add_named_layer(db, "L"));
    const uint64_t id = db.add_line({0.0, 0.0}, {10.0, 0.0}, "L");
    ASSERT_TRUE(id != 0);
    ASSERT_TRUE(db.set_layer_locked("L", true));

    const StretchResult r = db.stretch_grip(id, grip(id, GripRole::Endpoint, 1, {10.0, 0.0}), {20.0, 5.0});
    ASSERT_EQ(r, StretchResult::LayerLocked);
    ASSERT_TRUE(db.last_error() == KernelError::LayerLocked);
    ASSERT_TRUE(same_line(db.get_entity(id), {0.0, 0.0}, {10.0, 0.0}));

    const StretchResult rd = db.stretch_grip(id, grip(id, GripRole::Endpoint, 1, {10.0, 0.0}), {0.0, 0.0});
    ASSERT_EQ(rd, StretchResult::LayerLocked);
    ASSERT_TRUE(same_line(db.get_entity(id), {0.0, 0.0}, {10.0, 0.0}));
    ASSERT_TRUE(reloads(db));

    ASSERT_TRUE(db.set_layer_locked("L", false));
    ASSERT_EQ(db.stretch_grip(id, grip(id, GripRole::Endpoint, 1, {10.0, 0.0}), {20.0, 5.0}),
              StretchResult::Ok);
    ASSERT_TRUE(same_line(db.get_entity(id), {0.0, 0.0}, {20.0, 5.0}));
    return true;
}

// move_entity() documents "Layer must not be locked"; it is now enforced.
TEST_CASE(MoveEntity_LockedLayer_Refused) {
    CadDatabase db;
    ASSERT_TRUE(add_named_layer(db, "L"));
    const uint64_t id = db.add_line({0.0, 0.0}, {10.0, 0.0}, "L");
    ASSERT_TRUE(id != 0);
    ASSERT_TRUE(db.set_layer_locked("L", true));
    ASSERT_FALSE(db.move_entity(id, {1.0, 1.0}));
    ASSERT_TRUE(db.last_error() == KernelError::LayerLocked);
    ASSERT_TRUE(same_line(db.get_entity(id), {0.0, 0.0}, {10.0, 0.0}));

    // A transaction rollback still restores a move made before the lock.
    ASSERT_TRUE(db.set_layer_locked("L", false));
    ASSERT_TRUE(db.begin_transaction());
    ASSERT_TRUE(db.move_entity(id, {1.0, 1.0}));
    ASSERT_TRUE(db.set_layer_locked("L", true));
    ASSERT_TRUE(db.rollback_transaction());
    ASSERT_TRUE(same_line(db.get_entity(id), {0.0, 0.0}, {10.0, 0.0}));
    return true;
}

// Inside a transaction a stretch is undone and redone like a move; outside a
// transaction neither is journalled. A rollback restores the stretch.
TEST_CASE(StretchGrip_UndoLikeMoveEntity) {
    CadDatabase ds;
    CadDatabase dm;
    const uint64_t s = ds.add_line({0.0, 0.0}, {10.0, 0.0});
    const uint64_t m = dm.add_line({0.0, 0.0}, {10.0, 0.0});
    ASSERT_TRUE(s != 0 && m != 0);

    ASSERT_TRUE(ds.begin_transaction());
    ASSERT_EQ(ds.stretch_grip(s, grip(s, GripRole::Endpoint, 1, {10.0, 0.0}), {20.0, 5.0}), StretchResult::Ok);
    ASSERT_TRUE(ds.commit_transaction());
    ASSERT_TRUE(dm.begin_transaction());
    ASSERT_TRUE(dm.move_entity(m, {1.0, 1.0}));
    ASSERT_TRUE(dm.commit_transaction());
    ASSERT_TRUE(ds.can_undo());
    ASSERT_EQ(ds.can_undo(), dm.can_undo());

    ASSERT_TRUE(ds.undo());
    ASSERT_TRUE(dm.undo());
    ASSERT_TRUE(same_line(ds.get_entity(s), {0.0, 0.0}, {10.0, 0.0}));
    ASSERT_TRUE(same_line(dm.get_entity(m), {0.0, 0.0}, {10.0, 0.0}));
    // The caches follow the undo: the old end is found again.
    ASSERT_EQ(ds.query_point({10.0, 0.0}, 1e-6).size(), std::size_t{1});
    ASSERT_TRUE(ds.redo());
    ASSERT_TRUE(same_line(ds.get_entity(s), {0.0, 0.0}, {20.0, 5.0}));
    ASSERT_EQ(ds.query_point({20.0, 5.0}, 1e-6).size(), std::size_t{1});
    ASSERT_NEAR(ds.bounds().max_pt.x, 20.0, 1e-9);

    // Outside a transaction: same journalling as move_entity().
    CadDatabase os;
    CadDatabase om;
    const uint64_t s2 = os.add_line({0.0, 0.0}, {10.0, 0.0});
    const uint64_t m2 = om.add_line({0.0, 0.0}, {10.0, 0.0});
    ASSERT_EQ(os.stretch_grip(s2, grip(s2, GripRole::Endpoint, 1, {10.0, 0.0}), {20.0, 5.0}), StretchResult::Ok);
    ASSERT_TRUE(om.move_entity(m2, {1.0, 1.0}));
    ASSERT_EQ(os.can_undo(), om.can_undo());

    // A rollback restores the stretched entity.
    ASSERT_TRUE(os.begin_transaction());
    ASSERT_EQ(os.stretch_grip(s2, grip(s2, GripRole::Endpoint, 0, {0.0, 0.0}), {-5.0, -5.0}), StretchResult::Ok);
    ASSERT_TRUE(os.rollback_transaction());
    ASSERT_TRUE(same_line(os.get_entity(s2), {0.0, 0.0}, {20.0, 5.0}));
    return true;
}

// The document saved after a stretch reloads with the stretched geometry.
TEST_CASE(StretchGrip_SaveAfterStretch_Reloads) {
    CadDatabase db;
    const uint64_t pl = db.add_polyline({{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}});
    const uint64_t c = db.add_circle({50.0, 50.0}, 5.0);
    ASSERT_TRUE(pl != 0 && c != 0);
    ASSERT_EQ(db.stretch_grip(pl, grip(pl, GripRole::Endpoint, 2, {10.0, 10.0}), {15.0, 25.0}), StretchResult::Ok);
    ASSERT_EQ(db.stretch_grip(c, grip(c, GripRole::Quadrant, 0, {55.0, 50.0}), {57.0, 50.0}), StretchResult::Ok);

    CadDatabase copy;
    ASSERT_TRUE(deserialize_database(copy, db.serialize()).ok);
    const CadEntity* ep = copy.get_entity(pl);
    const CadEntity* ec = copy.get_entity(c);
    ASSERT_TRUE(ep != nullptr && ec != nullptr);
    ASSERT_NEAR(ep->points()[2].x, 15.0, 1e-12);
    ASSERT_NEAR(ep->points()[2].y, 25.0, 1e-12);
    ASSERT_NEAR(ec->radius(), 7.0, 1e-12);
    return true;
}

// The guard the edit ops run before reading geometry. These shapes cannot
// be stored through the public API (see the next test), so the guard is
// tested directly.
TEST_CASE(EditShapeError_DegenerateShapes) {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    CadEntity pl;
    pl.become(EntityType::Polyline);
    ASSERT_TRUE(detail::edit_shape_error(pl) == KernelError::DegeneratePolyline);
    pl.points() = {{1.0, 1.0}};
    ASSERT_TRUE(detail::edit_shape_error(pl) == KernelError::DegeneratePolyline);
    pl.points() = {{1.0, 1.0}, {nan, 2.0}};
    ASSERT_TRUE(detail::edit_shape_error(pl) == KernelError::InvalidCoordinates);
    pl.points() = {{1.0, 1.0}, {2.0, 2.0}};
    ASSERT_TRUE(detail::edit_shape_error(pl) == KernelError::None);

    CadEntity ln;
    ln.become(EntityType::Line);
    ln.start_pt() = {3.0, 3.0};
    ln.end_pt() = {3.0, 3.0};
    ASSERT_TRUE(detail::edit_shape_error(ln) == KernelError::DegenerateLine);
    ln.end_pt() = {nan, 3.0};
    ASSERT_TRUE(detail::edit_shape_error(ln) == KernelError::InvalidCoordinates);
    ln.end_pt() = {4.0, 3.0};
    ASSERT_TRUE(detail::edit_shape_error(ln) == KernelError::None);

    CadEntity ci;
    ci.become(EntityType::Circle);
    ci.radius() = 0.0;
    ASSERT_TRUE(detail::edit_shape_error(ci) == KernelError::InvalidRadius);
    ci.radius() = -1.0;
    ASSERT_TRUE(detail::edit_shape_error(ci) == KernelError::InvalidRadius);
    ci.radius() = nan;
    ASSERT_TRUE(detail::edit_shape_error(ci) == KernelError::InvalidRadius);
    ci.radius() = 2.0;
    ASSERT_TRUE(detail::edit_shape_error(ci) == KernelError::None);

    CadEntity ar = ci;
    ar.become(EntityType::Arc);
    ar.start_angle() = nan;
    ASSERT_TRUE(detail::edit_shape_error(ar) == KernelError::InvalidCoordinates);
    ar.start_angle() = 0.0;
    ar.end_angle() = 1.0;
    ASSERT_TRUE(detail::edit_shape_error(ar) == KernelError::None);

    CadEntity tx;
    tx.become(EntityType::Text);
    ASSERT_TRUE(detail::edit_shape_error(tx) == KernelError::None);
    return true;
}

// Unreachability: the public API cannot store a polyline with fewer than two
// points, so the edit ops only see such a shape if an invariant is broken
// inside the kernel. The edit ops on the smallest valid shapes work.
TEST_CASE(EditOps_MinimalShapes) {
    CadDatabase db;
    ASSERT_TRUE(db.add_polyline({{0.0, 0.0}}) == 0);
    ASSERT_TRUE(db.last_error() == KernelError::DegeneratePolyline);
    const uint64_t pl = db.add_polyline({{0.0, 0.0}, {4.0, 0.0}});
    ASSERT_TRUE(pl != 0);
    CadEntity cleared = *db.get_entity(pl);
    cleared.points().clear();
    ASSERT_FALSE(db.update_entity(cleared));
    ASSERT_TRUE(db.last_error() == KernelError::DegeneratePolyline);
    ASSERT_EQ(db.get_entity(pl)->points().size(), std::size_t{2});
    CadDatabase loaded;
    std::string json = db.serialize();
    ASSERT_TRUE(deserialize_database(loaded, json).ok);

    const uint64_t segment = db.add_line({10.0, -5.0}, {10.0, 5.0});
    ASSERT_TRUE(segment != 0);
    ASSERT_TRUE(db.extend_entity(pl, {segment}, {3.9, 0.0}));
    ASSERT_NEAR(db.get_entity(pl)->points().back().x, 10.0, 1e-9);
    const uint64_t cut = db.add_line({5.0, -5.0}, {5.0, 5.0});
    ASSERT_TRUE(cut != 0);
    ASSERT_TRUE(db.trim_entity(pl, {cut}, {8.0, 0.0}));
    ASSERT_NEAR(db.get_entity(pl)->points().back().x, 5.0, 1e-9);
    ASSERT_TRUE(!db.offset_entity(pl, 1.0).empty());

    const uint64_t a = db.add_line({0.0, 20.0}, {10.0, 20.0});
    const uint64_t b = db.add_line({10.0, 20.0}, {10.0, 30.0});
    ASSERT_TRUE(db.fillet_lines(a, b, 1.0) != 0);
    const uint64_t c = db.add_line({0.0, 40.0}, {10.0, 40.0});
    const uint64_t d = db.add_line({10.0, 40.0}, {10.0, 50.0});
    ASSERT_TRUE(db.chamfer_lines(c, d, 1.0, 1.0) != 0);
    ASSERT_TRUE(reloads(db));
    return true;
}

// A polyline whose picked end segment has zero length has no direction to
// extend along: DegeneratePolyline, unchanged.
TEST_CASE(Extend_ZeroLengthEndSegment) {
    CadDatabase db;
    const uint64_t pl = db.add_polyline({{0.0, 0.0}, {4.0, 0.0}, {4.0, 0.0}});
    if (pl == 0) {
        // Not storable: the case cannot arise.
        return true;
    }
    const uint64_t segment = db.add_line({10.0, -5.0}, {10.0, 5.0});
    const uint64_t ring = db.add_circle({4.0, 0.0}, 2.0);
    ASSERT_TRUE(segment != 0 && ring != 0);
    ASSERT_FALSE(db.extend_entity(pl, {segment, ring}, {4.5, 0.0}));
    ASSERT_TRUE(db.last_error() == KernelError::DegeneratePolyline);
    const CadEntity* e = db.get_entity(pl);
    ASSERT_TRUE(e != nullptr);
    ASSERT_EQ(e->points().size(), std::size_t{3});
    ASSERT_NEAR(e->points()[2].x, 4.0, 1e-12);
    return true;
}
