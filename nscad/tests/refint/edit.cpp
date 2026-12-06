// NSCAD 2D CAD Kernel - edits of a hatch boundary, or of a hatch alone
//
// An edit that takes the loops of an associative hatch off its
// boundaries dissociates the hatch in the same step (NQ3): ids and flag
// cleared, loops kept. An edit that keeps them (a color) keeps it.
// The same for move_entity() and move_selection(); a hatch
// moved or transformed with all its boundaries stays associative.
#include "test_framework.h"
#include "kernel.h"
#include <cstdint>
#include <string>
#include <vector>

using namespace nscad::kernel;

namespace {

const std::vector<Point2D> plate{{0.0, 0.0}, {10.0, 0.0}, {10.0, 8.0}, {0.0, 8.0}};
const std::vector<Point2D> island{{4.0, 3.0}, {6.0, 3.0}, {6.0, 5.0}, {4.0, 5.0}};

struct Doc {
    CadDatabase db;
    std::uint64_t p{0};
    std::uint64_t i{0};
    std::uint64_t h{0};
};

void make(Doc& d, const std::string& layer = "0") {
    HatchKernel hk;
    hk.pattern_id = "ANSI31";
    hk.flags = HATCH_NONE;
    hk.scale = 0.1;
    d.p = d.db.add_polyline(plate, true);
    d.i = d.db.add_polyline(island, true);
    d.h = d.db.add_hatch_associative(hk, {d.p, d.i}, layer);
}

std::string state(const CadDatabase& db) {
    return db.serialize() + std::to_string(db.transaction_delta_count());
}

const HatchKernel& hatch(const Doc& d) { return d.db.get_entity(d.h)->hatch(); }

} // namespace

// A color keeps the loops; moving a plate vertex does not (the hatch keeps
// area 80, not 88). The undo of that step restores the association.
TEST_CASE(Edit_BoundaryUpdate_DissociatesHatch) {
    Doc d;
    make(d);
    ASSERT_TRUE(d.h != 0);
    CadEntity e = *d.db.get_entity(d.p);
    e.color_rgb = 0x00FF00;
    ASSERT_TRUE(d.db.update_entity(e));
    ASSERT_TRUE(hatch(d).is_associative());
    const std::string before = state(d.db);
    e.points()[1] = Point2D{12.0, 0.0};
    ASSERT_TRUE(d.db.begin_transaction());
    ASSERT_TRUE(d.db.update_entity(e));
    ASSERT_TRUE(d.db.commit_transaction());
    ASSERT_FALSE(hatch(d).is_associative());
    ASSERT_TRUE(hatch(d).boundary_ids.empty());
    ASSERT_NEAR(hatch(d).boundary_loops[0].outer.area(), 80.0, 1e-9);
    ASSERT_TRUE(d.db.undo());
    ASSERT_TRUE(state(d.db) == before);
    return true;
}

// Dissociation writes the hatch: on a locked layer the edit is refused.
TEST_CASE(Edit_BoundaryUpdate_LockedHatchLayer_Refused) {
    for (const bool in_txn : {false, true}) {
        Doc d;
        CadLayer fill;
        fill.name = "FILL";
        ASSERT_TRUE(d.db.add_layer(fill));
        make(d, "FILL");
        ASSERT_TRUE(d.db.set_layer_locked("FILL", true));
        if (in_txn) ASSERT_TRUE(d.db.begin_transaction());
        const std::string before = state(d.db);
        CadEntity e = *d.db.get_entity(d.p);
        e.points()[1] = Point2D{12.0, 0.0};
        ASSERT_FALSE(d.db.update_entity(e));
        ASSERT_EQ(d.db.last_error(), KernelError::LayerLocked);
        ASSERT_TRUE(state(d.db) == before);
    }
    return true;
}

// Scaling the plate alone dissociates; scaling all three keeps the hatch
// associative with loops of the scaled boundaries (area 4 * 76). Undo and
// redo restore each state.
TEST_CASE(Edit_TransformSelection_DissociatesUnlessRebuilt) {
    for (const bool all : {false, true}) {
        Doc d;
        make(d);
        SelectionSet sel;
        sel.add(d.p);
        if (all) {
            sel.add(d.i);
            sel.add(d.h);
        }
        d.db.set_selection(sel);
        ASSERT_EQ(d.db.transform_selection(Transform2D::scaling(2.0)), sel.size());
        ASSERT_EQ(hatch(d).is_associative(), all);
        const PolygonWithHoles& got = hatch(d).boundary_loops[0];
        ASSERT_NEAR(got.outer.area() - got.holes[0].area(), (all ? 304.0 : 76.0), 1e-9);
        const std::string after = state(d.db);
        ASSERT_TRUE(d.db.undo());
        ASSERT_TRUE(hatch(d).is_associative());
        ASSERT_TRUE(d.db.redo());
        ASSERT_TRUE(state(d.db) == after);
    }
    return true;
}

// Moving the plate alone, or the hatch alone, dissociates it; the
// plate move leaves the loops where they were, the hatch move moves them.
TEST_CASE(Edit_MoveEntity_DissociatesHatch) {
    for (const bool move_hatch : {false, true}) {
        Doc d;
        make(d);
        ASSERT_TRUE(d.db.begin_transaction());
        ASSERT_TRUE(d.db.move_entity(move_hatch ? d.h : d.p, Point2D{1.0, 0.0}));
        ASSERT_TRUE(d.db.commit_transaction());
        ASSERT_FALSE(hatch(d).is_associative());
        ASSERT_TRUE(hatch(d).boundary_ids.empty());
        ASSERT_NEAR(hatch(d).boundary_loops[0].outer.bounds().min_pt.x, (move_hatch ? 1.0 : 0.0), 1e-9);
        ASSERT_TRUE(d.db.undo());
        ASSERT_TRUE(hatch(d).is_associative());
    }
    return true;
}

// move_selection() of the hatch with all its boundaries keeps it
// associative with the moved loops; of the hatch alone, dissociates it.
TEST_CASE(Edit_MoveSelection_DissociatesUnlessRebuilt) {
    for (const bool all : {false, true}) {
        Doc d;
        make(d);
        SelectionSet sel;
        if (all) {
            sel.add(d.p);
            sel.add(d.i);
        }
        sel.add(d.h);
        d.db.set_selection(sel);
        ASSERT_EQ(d.db.move_selection(Point2D{0.0, 2.0}), sel.size());
        ASSERT_EQ(hatch(d).is_associative(), all);
        ASSERT_NEAR(hatch(d).boundary_loops[0].outer.bounds().min_pt.y, 2.0, 1e-9);
    }
    return true;
}

namespace {

bool same_ring(const std::vector<Point2D>& a, const std::vector<Point2D>& b) {
    if (a.size() != b.size()) return false;
    for (std::size_t i = 0; i < a.size(); ++i) {
        if (!a[i].exact_equal(b[i])) return false;
    }
    return true;
}

bool same_loops(const std::vector<PolygonWithHoles>& a, const std::vector<PolygonWithHoles>& b) {
    if (a.size() != b.size()) return false;
    for (std::size_t i = 0; i < a.size(); ++i) {
        if (!same_ring(a[i].outer.vertices, b[i].outer.vertices) || a[i].holes.size() != b[i].holes.size()) {
            return false;
        }
        for (std::size_t h = 0; h < a[i].holes.size(); ++h) {
            if (!same_ring(a[i].holes[h].vertices, b[i].holes[h].vertices)) return false;
        }
    }
    return true;
}

}  // namespace

// Boundaries selected without the hatch: a move or a scale drops the
// association, keeps the loops where they were, and the document loads.
// A hatch on a locked layer refuses the edit and nothing changes.
TEST_CASE(Selection_BoundariesWithoutHatch_Dissociates) {
    for (const bool scale : {false, true}) {
        Doc d;
        make(d);
        const std::vector<PolygonWithHoles> kept = hatch(d).boundary_loops;
        SelectionSet sel;
        sel.add(d.p);
        sel.add(d.i);
        d.db.set_selection(sel);
        if (scale) {
            ASSERT_EQ(d.db.transform_selection(Transform2D::scaling(2.0)), sel.size());
        } else {
            ASSERT_EQ(d.db.move_selection(Point2D{0.0, 2.0}), sel.size());
        }
        ASSERT_FALSE(hatch(d).is_associative());
        ASSERT_TRUE(hatch(d).boundary_ids.empty());
        ASSERT_TRUE(same_loops(hatch(d).boundary_loops, kept));
        CadDatabase back;
        ASSERT_TRUE(back.deserialize(d.db.serialize()));
        ASSERT_FALSE(back.get_entity(d.h)->hatch().is_associative());
        ASSERT_TRUE(back.get_entity(d.h)->hatch().boundary_ids.empty());
        ASSERT_TRUE(same_loops(back.get_entity(d.h)->hatch().boundary_loops, kept));
    }

    Doc locked;
    CadLayer fill;
    fill.name = "FILL";
    ASSERT_TRUE(locked.db.add_layer(fill));
    make(locked, "FILL");
    ASSERT_TRUE(locked.db.set_layer_locked("FILL", true));
    const std::string before = state(locked.db);
    SelectionSet sel;
    sel.add(locked.p);
    sel.add(locked.i);
    locked.db.set_selection(sel);
    ASSERT_EQ(locked.db.move_selection(Point2D{0.0, 2.0}), std::size_t{0});
    ASSERT_EQ(locked.db.last_error(), KernelError::LayerLocked);
    ASSERT_TRUE(state(locked.db) == before);
    ASSERT_TRUE(hatch(locked).is_associative());
    ASSERT_EQ(locked.db.transform_selection(Transform2D::scaling(2.0)), std::size_t{0});
    ASSERT_EQ(locked.db.last_error(), KernelError::LayerLocked);
    ASSERT_TRUE(state(locked.db) == before);
    return true;
}
