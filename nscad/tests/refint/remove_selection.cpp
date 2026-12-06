// NSCAD 2D CAD Kernel - remove_selection() and the hatches of its boundaries
// A bulk edit scans only the hatches that name a boundary, not
// every entity for each removed one. The result is the same: the hatch of
// a removed boundary is dissociated, any other hatch keeps its boundary.
#include "test_framework.h"
#include "kernel.h"
#include <cstdint>
#include <string>
#include <vector>

using namespace nscad::kernel;

namespace {

struct Doc {
    CadDatabase db;
    uint64_t segment{0};
    uint64_t plate_a{0};
    uint64_t plate_b{0};
    uint64_t hatch_a{0};
    uint64_t hatch_b{0};
};

uint64_t plate(CadDatabase& db, double x) {
    return db.add_polyline({{x, 0.0}, {x + 4.0, 0.0}, {x + 4.0, 3.0}, {x, 3.0}}, true);
}

void make(Doc& d, const std::string& layer = "0") {
    HatchKernel hk;
    hk.pattern_id = "ANSI31";
    hk.flags = HATCH_NONE;
    hk.scale = 0.1;
    d.segment = d.db.add_line({0.0, -1.0}, {20.0, -1.0});
    d.plate_a = plate(d.db, 0.0);
    d.plate_b = plate(d.db, 10.0);
    d.hatch_a = d.db.add_hatch_associative(hk, {d.plate_a}, layer);
    d.hatch_b = d.db.add_hatch_associative(hk, {d.plate_b}, layer);
    SelectionSet sel;
    sel.add(d.segment);
    sel.add(d.plate_a);
    d.db.set_selection(sel);
}

} // namespace

TEST_CASE(RemoveSelection_DissociatesHatchOfRemovedBoundary) {
    Doc d;
    make(d);
    ASSERT_TRUE(d.hatch_b != 0);
    ASSERT_TRUE(d.db.begin_transaction());
    ASSERT_EQ(d.db.remove_selection(), static_cast<std::size_t>(2));
    ASSERT_TRUE(d.db.commit_transaction());
    const HatchKernel& a = d.db.get_entity(d.hatch_a)->hatch();
    ASSERT_FALSE(a.is_associative());
    ASSERT_EQ(a.boundary_loops.size(), static_cast<std::size_t>(1));
    ASSERT_TRUE(d.db.get_entity(d.hatch_b)->hatch().is_associative());
    ASSERT_TRUE(d.db.undo());
    ASSERT_EQ(d.db.get_entity(d.hatch_a)->hatch().boundary_ids, (std::vector<uint64_t>{d.plate_a}));
    return true;
}

TEST_CASE(RemoveSelection_LockedHatchLayer_Refused) {
    Doc d;
    CadLayer fill;
    fill.name = "FILL";
    ASSERT_TRUE(d.db.add_layer(fill));
    make(d, "FILL");
    ASSERT_TRUE(d.db.set_layer_locked("FILL", true));
    const std::string before = d.db.serialize();
    ASSERT_EQ(d.db.remove_selection(), static_cast<std::size_t>(0));
    ASSERT_EQ(d.db.last_error(), KernelError::LayerLocked);
    ASSERT_TRUE(d.db.serialize() == before);
    ASSERT_EQ(d.db.selection().size(), static_cast<std::size_t>(2));
    return true;
}

TEST_CASE(RemoveSelection_UndoRestoresEntityOrder) {
    CadDatabase db;
    const uint64_t first = db.add_line({0.0, 0.0}, {1.0, 0.0});
    const uint64_t middle = db.add_line({0.0, 1.0}, {1.0, 1.0});
    const uint64_t third = db.add_line({0.0, 2.0}, {1.0, 2.0});
    SelectionSet sel;
    ASSERT_TRUE(sel.add(first));
    ASSERT_TRUE(sel.add(third));
    ASSERT_TRUE(db.set_selection(sel));
    ASSERT_EQ(db.remove_selection(), static_cast<std::size_t>(2));
    ASSERT_EQ(db.entities().size(), static_cast<std::size_t>(1));
    ASSERT_EQ(db.entities()[0].id, middle);
    ASSERT_TRUE(db.selection().empty());
    ASSERT_TRUE(db.undo());
    ASSERT_EQ(db.entities().size(), static_cast<std::size_t>(3));
    ASSERT_EQ(db.entities()[0].id, first);
    ASSERT_EQ(db.entities()[1].id, middle);
    ASSERT_EQ(db.entities()[2].id, third);
    ASSERT_TRUE(db.redo());
    ASSERT_EQ(db.entities().size(), static_cast<std::size_t>(1));
    ASSERT_EQ(db.entities()[0].id, middle);
    return true;
}
