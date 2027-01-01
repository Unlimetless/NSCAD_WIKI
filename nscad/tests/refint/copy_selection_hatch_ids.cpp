// NSCAD 2D CAD Kernel - copy_selection: hatches and ids of the copies
//
// A copied hatch lost its association even when its boundaries
// were copied with it, and a hatch that had only boundary ids (no loops of
// its own) had no geometry left once the ids were cleared, so copying it
// refused the whole selection with InvalidCoordinates. Now a hatch copied
// with all its boundaries follows the copied boundaries (as AutoCAD COPY
// does), and one copied without them gets the loops of its boundaries.
#include "test_framework.h"
#include "kernel.h"
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <string>
#include <vector>

using namespace nscad::kernel;

namespace {

void select_ids(CadDatabase& db, std::initializer_list<std::uint64_t> ids) {
    SelectionSet sel;
    for (const std::uint64_t id : ids) (void)sel.add(id);
    db.set_selection(sel);
}

const std::vector<Point2D> OUTLINE{{0.0, 0.0}, {10.0, 0.0}, {10.0, 8.0}, {0.0, 8.0}};

// A space outline and its fixture hatch, associative to the outline. With
// `baked` the hatch also carries its own loop; otherwise it has only the id.
// The kernel then stores the loop of the outline.
struct Fixture {
    std::uint64_t outline = 0;
    std::uint64_t hatch = 0;
};

Fixture add_fixture(CadDatabase& db, bool baked) {
    Fixture f;
    f.outline = db.add_polyline(OUTLINE, true);
    HatchKernel hk;
    if (baked) {
        PolygonWithHoles shape;
        shape.outer = Polygon2D(OUTLINE);
        hk.boundary_loops.push_back(shape);
    }
    f.hatch = db.add_hatch_associative(hk, {f.outline});
    return f;
}

bool same_points(const std::vector<Point2D>& got, const std::vector<Point2D>& want, const Point2D& d) {
    if (got.size() != want.size()) return false;
    for (std::size_t i = 0; i < got.size(); ++i) {
        if (!got[i].nearly_equals({want[i].x + d.x, want[i].y + d.y}, 1e-12)) return false;
    }
    return true;
}

} // namespace

// The space and its id-only fixture hatch are copied to the next fixture. The
// old code refused the copy (0, InvalidCoordinates). Now the hatch copy is
// associative to the space copy and takes its extent from it.
TEST_CASE(CopySelection_OutlineAndIdOnlyHatch_FollowsCopiedOutline) {
    CadDatabase db;
    const Fixture f = add_fixture(db, false);
    ASSERT_TRUE(f.outline != 0 && f.hatch != 0);
    select_ids(db, {f.hatch, f.outline});

    ASSERT_EQ(db.copy_selection({0.0, 20.0}), 2u);
    ASSERT_EQ(db.last_error(), KernelError::None);
    ASSERT_EQ(db.size(), 4u);
    // Copies get the next ids in selection order: the hatch first.
    const CadEntity* hatch = db.get_entity(f.hatch + 1);
    const CadEntity* outline = db.get_entity(f.hatch + 2);
    ASSERT_TRUE(hatch != nullptr && outline != nullptr);
    ASSERT_TRUE(hatch->type() == EntityType::Hatch && outline->type() == EntityType::Polyline);
    ASSERT_TRUE(hatch->hatch().is_associative());
    ASSERT_EQ(hatch->hatch().boundary_ids.size(), 1u);
    ASSERT_EQ(hatch->hatch().boundary_ids[0], outline->id);
    // The loop the kernel stored, moved with the copy.
    ASSERT_EQ(hatch->hatch().boundary_loops.size(), 1u);
    const Bounds2D b = db.entity_bounds(*hatch);
    ASSERT_TRUE(!b.is_empty() && b.min_pt.nearly_equals({0.0, 20.0}) && b.max_pt.nearly_equals({10.0, 28.0}));
    // The original hatch still follows the original space.
    ASSERT_EQ(db.get_entity(f.hatch)->hatch().boundary_ids[0], f.outline);

    ASSERT_TRUE(db.undo());
    ASSERT_EQ(db.size(), 2u);
    ASSERT_TRUE(db.get_entity(f.hatch + 1) == nullptr && db.get_entity(f.hatch + 2) == nullptr);
    ASSERT_TRUE(db.get_entity(f.hatch)->hatch().boundary_ids[0] == f.outline);
    return true;
}

// A baked associative hatch copied with its space stays associative (it used
// to lose the association), so transforming the copied space and hatch
// rebuilds the hatch from the copied space.
TEST_CASE(CopySelection_BakedHatchAndOutline_StaysAssociative) {
    CadDatabase db;
    const Fixture f = add_fixture(db, true);
    select_ids(db, {f.outline, f.hatch});
    ASSERT_EQ(db.copy_selection({30.0, 0.0}), 2u);
    const std::uint64_t outline = f.hatch + 1;
    const std::uint64_t hatch = f.hatch + 2;
    const CadEntity* h = db.get_entity(hatch);
    ASSERT_TRUE(h != nullptr && h->hatch().is_associative());
    ASSERT_EQ(h->hatch().boundary_ids[0], outline);
    ASSERT_EQ(h->hatch().boundary_loops.size(), 1u);
    ASSERT_TRUE(same_points(h->hatch().boundary_loops[0].outer.vertices, OUTLINE, {30.0, 0.0}));

    select_ids(db, {outline, hatch});
    ASSERT_EQ(db.transform_selection(Transform2D::rotation(0.5, {30.0, 0.0})), 2u);
    ASSERT_TRUE(same_points(db.get_entity(hatch)->hatch().boundary_loops[0].outer.vertices,
                            db.get_entity(outline)->points(), {0.0, 0.0}));
    ASSERT_TRUE(db.get_entity(f.hatch)->hatch().boundary_ids[0] == f.outline);
    return true;
}

// An id-only hatch copied without its space gets the loop of the space, moved
// with the copy, and is no longer associative. The old code refused it.
TEST_CASE(CopySelection_IdOnlyHatchAlone_GetsLoopsOfItsBoundary) {
    for (const bool in_txn : {false, true}) {
        CadDatabase db;
        const Fixture f = add_fixture(db, false);
        if (in_txn) ASSERT_TRUE(db.begin_transaction());
        select_ids(db, {f.hatch});
        ASSERT_EQ(db.copy_selection({0.0, -20.0}), 1u);
        const CadEntity* h = db.get_entity(f.hatch + 1);
        ASSERT_TRUE(h != nullptr && h->type() == EntityType::Hatch);
        ASSERT_FALSE(h->hatch().is_associative());
        ASSERT_TRUE(h->hatch().boundary_ids.empty());
        ASSERT_EQ(h->hatch().boundary_loops.size(), 1u);
        ASSERT_TRUE(same_points(h->hatch().boundary_loops[0].outer.vertices, OUTLINE, {0.0, -20.0}));
        ASSERT_TRUE(db.get_entity(f.hatch)->hatch().is_associative());
        if (in_txn) ASSERT_TRUE(db.commit_transaction());
        ASSERT_EQ(db.undo_depth(), 1u);
    }
    return true;
}

// The id-only hatch-alone no-loop copy-selection test is removed:
// it made a hatch whose boundary is a circle, which is now refused when the
// hatch is made (tests/refint/hatch.cpp), so the copy it tested cannot arise.

// Lines, a marker insert and a space are copied in one step: the copies get
// consecutive ids in selection order and one undo step removes them all.
TEST_CASE(CopySelection_IdsInSelectionOrder_OneUndoStep) {
    CadDatabase db;
    CadBlock marker;
    marker.name = "OPEN";
    CadEntity leaf;
    leaf.become(EntityType::Line);
    leaf.end_pt() = {0.0, 0.9};
    marker.entities.push_back(leaf);
    ASSERT_TRUE(db.add_block(std::move(marker)));
    const std::uint64_t segment = db.add_line({0.0, 0.0}, {10.0, 0.0});
    const std::uint64_t insert = db.add_insert("OPEN", {4.0, 0.0});
    const std::uint64_t outline = db.add_polyline(OUTLINE, true);
    select_ids(db, {outline, insert, segment});
    ASSERT_EQ(db.copy_selection({0.0, 50.0}), 3u);
    ASSERT_TRUE(db.get_entity(outline + 1)->type() == EntityType::Polyline);
    ASSERT_TRUE(db.get_entity(outline + 2)->type() == EntityType::Insert);
    ASSERT_TRUE(db.get_entity(outline + 3)->type() == EntityType::Line);
    ASSERT_EQ(db.undo_depth(), 1u);
    ASSERT_TRUE(db.undo());
    ASSERT_EQ(db.size(), 3u);
    ASSERT_TRUE(db.get_entity(outline + 1) == nullptr && db.get_entity(outline + 3) == nullptr);
    ASSERT_EQ(db.add_line({0.0, 1.0}, {1.0, 1.0}), outline + 4);
    return true;
}
