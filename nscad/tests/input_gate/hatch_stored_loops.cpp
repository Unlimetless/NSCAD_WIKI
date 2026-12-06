// NSCAD 2D CAD Kernel - the loops an associative hatch is stored with
//
// A hatch with boundary ids and no loops of its own is stored
// with f of its boundaries, so it draws its
// region; it drew nothing. Boundaries with no such loops (crossing ones,
// or a bulged one that crosses itself) are refused when it is made.
// Loops given with the ids must be f of them: one region, one
// source. A hole with no boundary id has nothing to follow.
// The pattern names a table entry; an unknown one is refused.
#include "test_framework.h"
#include "kernel.h"
#include <cstdint>
#include <string>
#include <vector>

using namespace nscad::kernel;

namespace {

const std::vector<Point2D> plate{{0.0, 0.0}, {10.0, 0.0}, {10.0, 8.0}, {0.0, 8.0}};
const std::vector<Point2D> island{{4.0, 3.0}, {6.0, 3.0}, {6.0, 5.0}, {4.0, 5.0}};

HatchKernel no_loops() {
    HatchKernel hk;
    hk.pattern_id = "ANSI31";
    hk.flags = HATCH_NONE;
    hk.scale = 0.1;
    return hk;
}

} // namespace

// add_hatch_associative() and add_entity() store the plate with its hole.
TEST_CASE(Gate_HatchWithoutLoops_GetsLoopsOfBoundaries) {
    CadDatabase db;
    const std::uint64_t p = db.add_polyline(plate, true);
    const std::uint64_t i = db.add_polyline(island, true);
    const std::uint64_t h = db.add_hatch_associative(no_loops(), {p, i});
    ASSERT_TRUE(h != 0);
    CadEntity again = *db.get_entity(h);
    again.id = 0;
    again.hatch().boundary_loops.clear();
    const std::uint64_t h2 = db.add_entity(again);
    ASSERT_TRUE(h2 != 0);
    for (const std::uint64_t id : {h, h2}) {
        const std::vector<PolygonWithHoles>& got = db.get_entity(id)->hatch().boundary_loops;
        ASSERT_EQ(got.size(), 1u);
        ASSERT_EQ(got[0].holes.size(), 1u);
        ASSERT_NEAR(got[0].outer.area(), 80.0, 1e-9);
        ASSERT_NEAR(got[0].holes[0].area(), 4.0, 1e-9);
        ASSERT_TRUE(compute_hatch_fill(db.get_entity(id)->hatch()).segments.size() > 0u);
    }
    return true;
}

// A second plate over half of the first: the two outlines cross.
TEST_CASE(Gate_HatchOverCrossingBoundaries_Refused) {
    for (const bool in_txn : {false, true}) {
        CadDatabase db;
        const std::uint64_t p = db.add_polyline(plate, true);
        const std::uint64_t q = db.add_polyline({{5.0, 4.0}, {15.0, 4.0}, {15.0, 12.0}, {5.0, 12.0}}, true);
        if (in_txn) ASSERT_TRUE(db.begin_transaction());
        const std::string before = db.serialize() + std::to_string(db.transaction_delta_count());
        ASSERT_EQ(db.add_hatch_associative(no_loops(), {p, q}), 0u);
        ASSERT_EQ(db.last_error(), KernelError::SelfIntersectingPolygon);
        ASSERT_TRUE(db.serialize() + std::to_string(db.transaction_delta_count()) == before);
    }
    return true;
}

// The plate with an island hole baked in: refused with ids {plate} (the
// hole has no boundary), accepted with ids {plate, island} even with the
// hole turned the other way and the plate starting at another vertex.
// An update that moves the loops off the boundaries is refused.
TEST_CASE(Gate_LoopsNotOfBoundaries_Refused) {
    for (const bool in_txn : {false, true}) {
        CadDatabase db;
        const std::uint64_t p = db.add_polyline(plate, true);
        const std::uint64_t i = db.add_polyline(island, true);
        HatchKernel baked = no_loops();
        PolygonWithHoles shape;
        shape.outer = Polygon2D({plate[2], plate[3], plate[0], plate[1]});
        shape.holes.push_back(Polygon2D(island));
        baked.boundary_loops.push_back(shape);
        if (in_txn) ASSERT_TRUE(db.begin_transaction());
        const std::string before = db.serialize() + std::to_string(db.transaction_delta_count());
        ASSERT_EQ(db.add_hatch_associative(baked, {p}), 0u);
        ASSERT_EQ(db.last_error(), KernelError::InvalidEntityProperty);
        ASSERT_TRUE(db.serialize() + std::to_string(db.transaction_delta_count()) == before);
        const std::uint64_t h = db.add_hatch_associative(baked, {p, i});
        ASSERT_TRUE(h != 0);
        ASSERT_FALSE(db.get_entity(h)->hatch().boundary_loops[0].holes[0].is_ccw());
        const std::string kept = db.serialize() + std::to_string(db.transaction_delta_count());
        CadEntity next = *db.get_entity(h);
        next.hatch().boundary_loops[0].holes[0] = Polygon2D({{5.0, 3.0}, {7.0, 3.0}, {7.0, 5.0}, {5.0, 5.0}});
        ASSERT_FALSE(db.update_entity(next));
        ASSERT_EQ(db.last_error(), KernelError::InvalidEntityProperty);
        ASSERT_TRUE(db.serialize() + std::to_string(db.transaction_delta_count()) == kept);
        next.hatch().boundary_loops.clear();
        ASSERT_TRUE(db.update_entity(next));
        ASSERT_EQ(db.get_entity(h)->hatch().boundary_loops.size(), 1u);
    }
    return true;
}

// The 5 built-ins and a case variant are accepted; an unknown name
// is refused by add_hatch(), add_entity(), update_entity() and add_block(),
// even with the solid flag, and nothing changes.
TEST_CASE(Gate_UnknownPattern_Refused) {
    for (const bool in_txn : {false, true}) {
        CadDatabase db;
        HatchKernel hk = no_loops();
        hk.boundary_loops.push_back(PolygonWithHoles{Polygon2D{plate}, {}});
        std::uint64_t h = 0;
        for (const char* name : {"SOLID", "ANSI31", "ANSI32", "ANSI37", "GRID", "ansi31"}) {
            hk.pattern_id = name;
            h = db.add_hatch(hk);
            ASSERT_TRUE(h != 0);
        }
        if (in_txn) ASSERT_TRUE(db.begin_transaction());
        const std::string before = db.serialize() + std::to_string(db.transaction_delta_count());
        hk.pattern_id = "NO_SUCH_PATTERN";
        hk.flags = HATCH_SOLID;
        ASSERT_EQ(db.add_hatch(hk), 0u);
        ASSERT_EQ(db.last_error(), KernelError::UnknownPattern);
        CadEntity e = *db.get_entity(h);
        e.hatch().pattern_id = hk.pattern_id;
        ASSERT_FALSE(db.update_entity(e));
        ASSERT_EQ(db.last_error(), KernelError::UnknownPattern);
        e.id = 0;
        ASSERT_EQ(db.add_entity(e), 0u);
        ASSERT_EQ(db.last_error(), KernelError::UnknownPattern);
        CadBlock blk;
        blk.name = "PLATE_FILL";
        blk.entities.push_back(e);
        ASSERT_FALSE(db.add_block(blk));
        ASSERT_EQ(db.last_error(), KernelError::UnknownPattern);
        ASSERT_TRUE(db.serialize() + std::to_string(db.transaction_delta_count()) == before);
    }
    return true;
}
