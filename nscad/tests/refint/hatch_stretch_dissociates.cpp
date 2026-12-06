// NSCAD 2D CAD Kernel - stretching a vertex of an associative hatch.
// The stretched loop is no longer f of the boundaries, so the hatch is
// dissociated in the same step (NQ3), as move_entity() does. The stretch
// used to be refused (InvalidResult, InvalidEntityProperty).
#include "test_framework.h"
#include "kernel.h"
#include <bit>
#include <cstdint>
#include <vector>

using namespace nscad::kernel;

namespace {

// The stretch writes new_pos into the loop, and the boundary and the
// undone vertex stay the literals they were built with. Bit equality
// rejects a drifted coordinate; -Wfloat-equal rejects == on the values.
bool same_bits(double a, double b) {
    return std::bit_cast<std::uint64_t>(a) == std::bit_cast<std::uint64_t>(b);
}

struct Doc {
    CadDatabase db;
    uint64_t plate{0};
    uint64_t hatch{0};
};

void make(Doc& d) {
    HatchKernel hk;
    hk.pattern_id = "ANSI31";
    hk.flags = HATCH_NONE;
    hk.scale = 0.1;
    d.plate = d.db.add_polyline({{0.0, 0.0}, {10.0, 0.0}, {10.0, 8.0}, {0.0, 8.0}}, true);
    d.hatch = d.db.add_hatch_associative(hk, {d.plate}, "0");
}

GripPoint vertex(const Doc& d, uint32_t index) {
    GripPoint g;
    g.position = d.db.get_entity(d.hatch)->hatch().boundary_loops[0].outer.vertices[index];
    g.role = GripRole::Endpoint;
    g.entity_id = d.hatch;
    g.sub_index = index;
    return g;
}

} // namespace

TEST_CASE(StretchGrip_HatchVertexDissociates) {
    Doc d;
    make(d);
    ASSERT_TRUE(d.hatch != 0);
    ASSERT_EQ(d.db.stretch_grip(d.hatch, vertex(d, 1), {12.0, 0.0}), StretchResult::Ok);
    ASSERT_EQ(d.db.last_error(), KernelError::None);
    const HatchKernel& hk = d.db.get_entity(d.hatch)->hatch();
    ASSERT_FALSE(hk.is_associative());
    ASSERT_TRUE(hk.boundary_ids.empty());
    ASSERT_EQ(hk.flags & HATCH_ASSOCIATIVE, HATCH_NONE);
    ASSERT_TRUE(same_bits(hk.boundary_loops[0].outer.vertices[1].x, 12.0));
    ASSERT_TRUE(same_bits(d.db.get_entity(d.plate)->points()[1].x, 10.0));  // the boundary stays
    return true;
}

TEST_CASE(StretchGrip_HatchVertexUndoRestoresAssociation) {
    Doc d;
    make(d);
    ASSERT_TRUE(d.db.begin_transaction());
    ASSERT_EQ(d.db.stretch_grip(d.hatch, vertex(d, 2), {10.0, 9.0}), StretchResult::Ok);
    ASSERT_TRUE(d.db.commit_transaction());
    ASSERT_FALSE(d.db.get_entity(d.hatch)->hatch().is_associative());
    ASSERT_TRUE(d.db.undo());
    const HatchKernel& hk = d.db.get_entity(d.hatch)->hatch();
    ASSERT_TRUE(hk.is_associative());
    ASSERT_EQ(hk.boundary_ids, (std::vector<uint64_t>{d.plate}));
    ASSERT_TRUE(same_bits(hk.boundary_loops[0].outer.vertices[2].y, 8.0));
    return true;
}
