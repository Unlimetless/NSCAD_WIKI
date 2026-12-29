// NSCAD 2D CAD Kernel - Selection Set Unit Tests (FAZ 4.2)
#include "test_framework.h"
#include "kernel.h"
#include "nscad/precision.hpp"
#include <cmath>
#include <limits>

using namespace nscad::kernel;

// 1. Add, remove, toggle determinism and duplicate rejection
TEST_CASE(Selection_AddRemoveToggle_Determinism) {
    SelectionSet sel;
    ASSERT_TRUE(sel.empty());
    ASSERT_EQ(sel.size(), std::size_t{0});

    ASSERT_TRUE(sel.add(10));
    ASSERT_FALSE(sel.add(10)); // Duplicate rejected
    ASSERT_FALSE(sel.add(0));  // 0 ID rejected
    ASSERT_TRUE(sel.add(20));

    ASSERT_EQ(sel.size(), std::size_t{2});
    ASSERT_TRUE(sel.contains(10));
    ASSERT_TRUE(sel.contains(20));
    ASSERT_FALSE(sel.contains(30));

    sel.toggle(20); // Present -> removed
    ASSERT_FALSE(sel.contains(20));
    ASSERT_EQ(sel.size(), std::size_t{1});

    sel.toggle(30); // Absent -> added
    ASSERT_TRUE(sel.contains(30));
    ASSERT_EQ(sel.size(), std::size_t{2});

    ASSERT_TRUE(sel.remove(10));
    ASSERT_FALSE(sel.remove(10)); // Already removed
    ASSERT_EQ(sel.size(), std::size_t{1});

    sel.clear();
    ASSERT_TRUE(sel.empty());

    return true;
}

// 2. Selection queries respect locked and frozen layer states
TEST_CASE(Selection_Filter_RespectsLockedAndFrozen) {
    CadDatabase db;

    CadLayer lyr1; lyr1.name = "NORMAL";
    CadLayer lyr2; lyr2.name = "FROZEN_LYR";
    CadLayer lyr3; lyr3.name = "LOCKED_LYR";

    db.add_layer(lyr1);
    db.add_layer(lyr2);
    db.add_layer(lyr3);

    const uint64_t id1 = db.add_line({0.0, 0.0}, {10.0, 0.0}, "NORMAL");
    const uint64_t id2 = db.add_line({0.0, 5.0}, {10.0, 5.0}, "FROZEN_LYR");
    const uint64_t id3 = db.add_line({0.0, 10.0}, {10.0, 10.0}, "LOCKED_LYR");

    ASSERT_TRUE(db.set_layer_frozen("FROZEN_LYR", true));
    ASSERT_TRUE(db.set_layer_locked("LOCKED_LYR", true));

    ASSERT_TRUE(id1 > 0 && id2 > 0 && id3 > 0);

    SelectionSet sel;

    // 2a. Select all with selectable_only = true (default)
    sel.select_all(db, true);
    ASSERT_EQ(sel.size(), std::size_t{1});
    ASSERT_TRUE(sel.contains(id1));
    ASSERT_FALSE(sel.contains(id2));
    ASSERT_FALSE(sel.contains(id3));

    // 2b. Select all with selectable_only = false
    sel.select_all(db, false);
    ASSERT_EQ(sel.size(), std::size_t{3});
    ASSERT_TRUE(sel.contains(id1));
    ASSERT_TRUE(sel.contains(id2));
    ASSERT_TRUE(sel.contains(id3));

    // 2c. Select by layer with selectable filter
    sel.select_by_layer(db, "FROZEN_LYR", true);
    ASSERT_TRUE(sel.empty());

    sel.select_by_layer(db, "FROZEN_LYR", false);
    ASSERT_EQ(sel.size(), std::size_t{1});
    ASSERT_TRUE(sel.contains(id2));

    return true;
}

// 3. Bulk move translates all selected entities
TEST_CASE(Selection_BulkMove_TransformsAll) {
    CadDatabase db;

    const uint64_t id1 = db.add_line({0.0, 0.0}, {10.0, 0.0});
    const uint64_t id2 = db.add_line({5.0, 5.0}, {15.0, 5.0});

    SelectionSet sel;
    sel.add(id1);
    sel.add(id2);
    db.set_selection(sel);

    const std::size_t moved = db.move_selection({10.0, 20.0});
    ASSERT_EQ(moved, std::size_t{2});

    const auto* ent1 = db.get_entity(id1);
    ASSERT_TRUE(ent1 != nullptr);
    ASSERT_NEAR(ent1->start_pt().x, 10.0, 1e-6);
    ASSERT_NEAR(ent1->start_pt().y, 20.0, 1e-6);
    ASSERT_NEAR(ent1->end_pt().x, 20.0, 1e-6);
    ASSERT_NEAR(ent1->end_pt().y, 20.0, 1e-6);

    const auto* ent2 = db.get_entity(id2);
    ASSERT_TRUE(ent2 != nullptr);
    ASSERT_NEAR(ent2->start_pt().x, 15.0, 1e-6);
    ASSERT_NEAR(ent2->start_pt().y, 25.0, 1e-6);
    ASSERT_NEAR(ent2->end_pt().x, 25.0, 1e-6);
    ASSERT_NEAR(ent2->end_pt().y, 25.0, 1e-6);

    return true;
}

// 4. Bulk remove erases selected entities from database
TEST_CASE(Selection_BulkRemove_ErasesAll) {
    CadDatabase db;

    const uint64_t id1 = db.add_circle({0.0, 0.0}, 5.0);
    const uint64_t id2 = db.add_circle({10.0, 10.0}, 5.0);
    const uint64_t id3 = db.add_circle({20.0, 20.0}, 5.0);

    SelectionSet sel;
    sel.add(id1);
    sel.add(id2);
    db.set_selection(sel);

    const std::size_t removed = db.remove_selection();
    ASSERT_EQ(removed, std::size_t{2});
    ASSERT_TRUE(db.selection().empty());

    ASSERT_TRUE(db.get_entity(id1) == nullptr);
    ASSERT_TRUE(db.get_entity(id2) == nullptr);
    ASSERT_TRUE(db.get_entity(id3) != nullptr);

    return true;
}

// 5. Selection grips aggregate grip points from all selected entities
TEST_CASE(Selection_Grips_AggregatesAll) {
    CadDatabase db;

    const uint64_t id_line = db.add_line({0.0, 0.0}, {10.0, 0.0});
    const uint64_t id_circle = db.add_circle({20.0, 20.0}, 5.0);

    SelectionSet sel;
    sel.add(id_line);
    sel.add(id_circle);
    db.set_selection(sel);

    const auto grips = db.selection_grips();
    // Line produces 3 grips (start, mid, end); Circle produces 5 grips (center + 4 quadrants)
    ASSERT_EQ(grips.size(), std::size_t{8});

    return true;
}

// 6. Cumulative bounds of all entities in selection set
TEST_CASE(Selection_CumulativeBounds) {
    CadDatabase db;

    const uint64_t id1 = db.add_line({0.0, 0.0}, {10.0, 10.0});
    const uint64_t id2 = db.add_line({20.0, 30.0}, {40.0, 50.0});

    SelectionSet sel;
    sel.add(id1);
    sel.add(id2);

    const Bounds2D b = sel.bounds(db);
    ASSERT_FALSE(b.is_empty());
    ASSERT_NEAR(b.min_pt.x, 0.0, 1e-6);
    ASSERT_NEAR(b.min_pt.y, 0.0, 1e-6);
    ASSERT_NEAR(b.max_pt.x, 40.0, 1e-6);
    ASSERT_NEAR(b.max_pt.y, 50.0, 1e-6);

    return true;
}

// 7. Atomic move aborts and rolls back completely if any coordinate overflows MAX_COORDINATE
TEST_CASE(Selection_AtomicMove_RollsBackOnOverflow) {
    CadDatabase db;

    // Entity 1 is close to the coordinate boundary
    const uint64_t id1 = db.add_line({1e7, 1e7}, {2e7, 2e7});
    // Entity 2 is near the origin
    const uint64_t id2 = db.add_line({0.0, 0.0}, {10.0, 10.0});

    SelectionSet sel;
    sel.add(id1);
    sel.add(id2);
    db.set_selection(sel);

    // Delta of 9.5e7 will push Entity 1 to > 1e8 (exceeding MAX_COORDINATE)
    const std::size_t moved = db.move_selection({9.5e7, 0.0});
    ASSERT_EQ(moved, std::size_t{0});

    // Verify Entity 2 remains untouched (atomic semantics)
    const auto* ent2 = db.get_entity(id2);
    ASSERT_TRUE(ent2 != nullptr);
    ASSERT_NEAR(ent2->start_pt().x, 0.0, 1e-6);
    ASSERT_NEAR(ent2->start_pt().y, 0.0, 1e-6);
    ASSERT_NEAR(ent2->end_pt().x, 10.0, 1e-6);
    ASSERT_NEAR(ent2->end_pt().y, 10.0, 1e-6);

    return true;
}

TEST_CASE(Selection_TransformRotateSquare_UndoRestores) {
    CadDatabase db;
    const uint64_t id = db.add_polyline(
        {{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}}, true);
    ASSERT_TRUE(id != 0);
    SelectionSet sel;
    sel.add(id);
    db.set_selection(sel);

    const std::size_t n = db.transform_selection(Transform2D::rotation(PI * 0.5, {0.0, 0.0}));
    ASSERT_EQ(n, std::size_t{1});
    const CadEntity* turned = db.get_entity(id);
    ASSERT_TRUE(turned != nullptr);
    ASSERT_NEAR(turned->points()[1].x, 0.0, 1e-6);
    ASSERT_NEAR(turned->points()[1].y, 10.0, 1e-6);
    ASSERT_NEAR(turned->points()[2].x, -10.0, 1e-6);
    ASSERT_NEAR(turned->points()[2].y, 10.0, 1e-6);

    ASSERT_TRUE(db.undo());
    const CadEntity* back = db.get_entity(id);
    ASSERT_TRUE(back != nullptr);
    ASSERT_NEAR(back->points()[1].x, 10.0, 1e-6);
    ASSERT_NEAR(back->points()[1].y, 0.0, 1e-6);
    return true;
}

TEST_CASE(Selection_CopyLeavesSourceAndAssignsNewId) {
    CadDatabase db;
    const uint64_t id = db.add_line({0.0, 0.0}, {1.0, 0.0});
    SelectionSet sel;
    sel.add(id);
    db.set_selection(sel);

    const std::size_t n = db.copy_selection({5.0, 0.0});
    ASSERT_EQ(n, std::size_t{1});
    ASSERT_EQ(db.size(), std::size_t{2});
    const CadEntity* source = db.get_entity(id);
    ASSERT_TRUE(source != nullptr);
    ASSERT_NEAR(source->end_pt().x, 1.0, 1e-6);

    const CadEntity* copy = nullptr;
    for (const auto& e : db.entities()) {
        if (e.id != id) copy = &e;
    }
    ASSERT_TRUE(copy != nullptr);
    ASSERT_TRUE(copy->id != id);
    ASSERT_NEAR(copy->start_pt().x, 5.0, 1e-6);
    ASSERT_NEAR(copy->end_pt().x, 6.0, 1e-6);

    ASSERT_TRUE(db.undo());
    ASSERT_EQ(db.size(), std::size_t{1});
    ASSERT_TRUE(db.get_entity(id) != nullptr);
    return true;
}

TEST_CASE(Selection_TransformInsertKeepsBlock) {
    CadDatabase db;
    CadBlock blk;
    blk.name = "MARK";
    CadEntity line;
    line.become(EntityType::Line);
    line.start_pt() = {0.0, 0.0};
    line.end_pt() = {1.0, 0.0};
    blk.entities.push_back(line);
    ASSERT_TRUE(db.add_block(std::move(blk)));
    const uint64_t id = db.add_insert("MARK", {2.0, 0.0});
    ASSERT_TRUE(id != 0);

    SelectionSet sel;
    sel.add(id);
    db.set_selection(sel);
    ASSERT_EQ(db.transform_selection(Transform2D::rotation(PI * 0.5, {0.0, 0.0})), std::size_t{1});
    ASSERT_EQ(db.size(), std::size_t{1});
    const CadEntity* ins = db.get_entity(id);
    ASSERT_TRUE(ins != nullptr);
    ASSERT_TRUE(ins->type() == EntityType::Insert);
    ASSERT_EQ(ins->block_name(), std::string{"MARK"});
    ASSERT_NEAR(ins->insert_pt().x, 0.0, 1e-6);
    ASSERT_NEAR(ins->insert_pt().y, 2.0, 1e-6);
    ASSERT_NEAR(ins->rotation_rad(), PI * 0.5, 1e-6);
    ASSERT_NEAR(ins->scale().x, 1.0, 1e-6);
    ASSERT_NEAR(ins->scale().y, 1.0, 1e-6);
    return true;
}

TEST_CASE(Selection_TransformDimensionRebuildsAutoText) {
    CadDatabase db;
    const uint64_t id = Dimension::measure_segment(db, {0.0, 0.0}, {10.0, 0.0}, 2.0);
    ASSERT_TRUE(id != 0);
    SelectionSet sel;
    sel.add(id);
    db.set_selection(sel);
    ASSERT_EQ(db.transform_selection(Transform2D::rotation(PI * 0.5, {0.0, 0.0})), std::size_t{1});
    const CadEntity* dim = db.get_entity(id);
    ASSERT_TRUE(dim != nullptr);
    ASSERT_EQ(dim->text_override(), std::string{"10.00"});
    ASSERT_NEAR(dim->rotation_rad(), PI * 0.5, 1e-6);
    ASSERT_NEAR(dim->origin2().x, 0.0, 1e-6);
    ASSERT_NEAR(dim->origin2().y, 10.0, 1e-6);

    CadEntity edit = *db.get_entity(id);
    edit.has_custom_text_rotation() = true;
    edit.rotation_rad() = 0.3;
    ASSERT_TRUE(db.update_entity(edit));
    db.set_selection(sel);
    ASSERT_EQ(db.transform_selection(Transform2D::rotation(PI * 0.5, {0.0, 0.0})), std::size_t{1});
    const CadEntity* kept = db.get_entity(id);
    ASSERT_TRUE(kept != nullptr);
    ASSERT_NEAR(kept->rotation_rad(), 0.3, 1e-6);
    return true;
}

TEST_CASE(Selection_AssociativeHatchRebuildsWhenBoundarySelected) {
    CadDatabase db;
    const uint64_t pl = db.add_polyline(
        {{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}}, true);
    HatchKernel hk;
    hk.pattern_id = "SOLID";
    hk.flags = HATCH_SOLID;
    PolygonWithHoles shape;
    shape.outer = Polygon2D({{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}});
    hk.boundary_loops.push_back(shape);
    const uint64_t hid = db.add_hatch_associative(hk, {pl});
    ASSERT_TRUE(hid != 0);

    SelectionSet both;
    both.add(pl);
    both.add(hid);
    db.set_selection(both);
    ASSERT_EQ(db.transform_selection(Transform2D::translation({5.0, 0.0})), std::size_t{2});
    const CadEntity* line = db.get_entity(pl);
    const CadEntity* hatch = db.get_entity(hid);
    ASSERT_TRUE(line != nullptr && hatch != nullptr);
    ASSERT_NEAR(line->points()[0].x, 5.0, 1e-6);
    ASSERT_NEAR(hatch->hatch().boundary_loops[0].outer.vertices[0].x, 5.0, 1e-6);
    ASSERT_TRUE(hatch->hatch().is_associative());

    CadDatabase alone;
    const uint64_t pl2 = alone.add_polyline(
        {{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}}, true);
    HatchKernel hk2 = hk;
    const uint64_t hid2 = alone.add_hatch_associative(hk2, {pl2});
    SelectionSet only;
    only.add(hid2);
    alone.set_selection(only);
    ASSERT_EQ(alone.transform_selection(Transform2D::translation({5.0, 0.0})), std::size_t{1});
    ASSERT_NEAR(alone.get_entity(pl2)->points()[0].x, 0.0, 1e-6);
    ASSERT_NEAR(alone.get_entity(hid2)->hatch().boundary_loops[0].outer.vertices[0].x, 5.0, 1e-6);
    ASSERT_FALSE(alone.get_entity(hid2)->hatch().is_associative());
    return true;
}

TEST_CASE(Selection_MoveShiftsEveryKindByTheSameDelta) {
    CadDatabase db;
    const uint64_t line = db.add_line({0.0, 0.0}, {2.0, 0.0});
    const uint64_t poly = db.add_polyline({{0.0, 1.0}, {2.0, 1.0}});
    const uint64_t arc = db.add_arc({0.0, 3.0}, 1.0, 0.0, PI * 0.5);
    const uint64_t circle = db.add_circle({0.0, 5.0}, 1.0);
    const uint64_t ellipse = db.add_ellipse({0.0, 7.0}, {2.0, 0.0}, 0.5);
    const uint64_t text = db.add_text({0.0, 9.0}, "A", 1.0);
    const uint64_t note = db.add_mtext({0.0, 11.0}, "B", 1.0, 0.0);
    CadBlock mark;
    mark.name = "MARK";
    CadEntity leaf;
    leaf.become(EntityType::Line);
    leaf.start_pt() = {0.0, 0.0};
    leaf.end_pt() = {1.0, 0.0};
    mark.entities.push_back(leaf);
    ASSERT_TRUE(db.add_block(mark));
    const uint64_t placed = db.add_insert("MARK", {0.0, 13.0});
    const uint64_t dim = db.add_dimension({0.0, 15.0}, {4.0, 15.0}, {2.0, 16.0});
    const uint64_t led = db.add_leader({{0.0, 18.0}, {4.0, 18.0}}, {{2.0, 20.0}}, "n");
    HatchKernel hk;
    PolygonWithHoles loop;
    loop.outer.vertices = {{0.0, 22.0}, {3.0, 22.0}, {0.0, 25.0}};
    Polygon2D hole;
    hole.vertices = {{1.0, 23.0}, {2.0, 23.0}, {1.0, 24.0}};
    loop.holes.push_back(hole);
    hk.boundary_loops.push_back(loop);
    const uint64_t fill = db.add_hatch_baked(hk);
    ASSERT_TRUE(line > 0 && poly > 0 && arc > 0 && circle > 0 && ellipse > 0);
    ASSERT_TRUE(text > 0 && note > 0 && placed > 0 && dim > 0 && led > 0 && fill > 0);

    SelectionSet sel;
    for (uint64_t id : {line, poly, arc, circle, ellipse, text, note, placed, dim, led, fill}) {
        sel.add(id);
    }
    ASSERT_TRUE(db.set_selection(sel));
    ASSERT_EQ(db.move_selection({3.0, 4.0}), std::size_t{11});

    ASSERT_NEAR(db.get_entity(line)->start_pt().x, 3.0, 1e-9);
    ASSERT_NEAR(db.get_entity(line)->start_pt().y, 4.0, 1e-9);
    ASSERT_NEAR(db.get_entity(poly)->points()[1].x, 5.0, 1e-9);
    ASSERT_NEAR(db.get_entity(poly)->points()[1].y, 5.0, 1e-9);
    ASSERT_NEAR(db.get_entity(arc)->center_pt().x, 3.0, 1e-9);
    ASSERT_NEAR(db.get_entity(arc)->center_pt().y, 7.0, 1e-9);
    ASSERT_NEAR(db.get_entity(arc)->start_angle(), 0.0, 1e-12);
    ASSERT_NEAR(db.get_entity(circle)->center_pt().y, 9.0, 1e-9);
    ASSERT_NEAR(db.get_entity(ellipse)->center_pt().x, 3.0, 1e-9);
    ASSERT_NEAR(db.get_entity(ellipse)->major_axis().x, 2.0, 1e-9);
    ASSERT_NEAR(db.get_entity(text)->insert_pt().x, 3.0, 1e-9);
    ASSERT_NEAR(db.get_entity(note)->insert_pt().y, 15.0, 1e-9);
    ASSERT_NEAR(db.get_entity(placed)->insert_pt().y, 17.0, 1e-9);
    ASSERT_NEAR(db.get_entity(dim)->dim_p1().x, 3.0, 1e-9);
    ASSERT_NEAR(db.get_entity(dim)->text_pt()->x, 5.0, 1e-9);
    ASSERT_NEAR(db.get_entity(dim)->text_pt()->y, 20.0, 1e-9);
    ASSERT_NEAR(db.get_entity(led)->points()[0].y, 22.0, 1e-9);
    ASSERT_NEAR(db.get_entity(led)->leader_tips()[0].x, 5.0, 1e-9);
    ASSERT_NEAR(db.get_entity(led)->leader_tips()[0].y, 24.0, 1e-9);
    ASSERT_NEAR(db.get_entity(fill)->hatch().boundary_loops[0].outer.vertices[0].x, 3.0, 1e-9);
    ASSERT_NEAR(db.get_entity(fill)->hatch().boundary_loops[0].outer.vertices[0].y, 26.0, 1e-9);
    ASSERT_NEAR(db.get_entity(fill)->hatch().boundary_loops[0].holes[0].vertices[0].x, 4.0, 1e-9);
    ASSERT_NEAR(db.get_entity(fill)->hatch().boundary_loops[0].holes[0].vertices[0].y, 27.0, 1e-9);
    return true;
}

TEST_CASE(Selection_MoveRefusesAPointPastTheCoordinateLimit) {
    const double lim = policy::MAX_COORDINATE;
    CadDatabase db;
    const uint64_t circle = db.add_circle({lim, 0.0}, 1.0);
    const uint64_t stay = db.add_line({0.0, 0.0}, {1.0, 0.0});
    ASSERT_TRUE(circle > 0 && stay > 0);
    SelectionSet sel;
    sel.add(circle);
    sel.add(stay);
    ASSERT_TRUE(db.set_selection(sel));
    ASSERT_EQ(db.move_selection({1.0, 0.0}), std::size_t{0});
    ASSERT_EQ(db.last_error(), KernelError::CoordinateOutOfRange);
    ASSERT_NEAR(db.get_entity(circle)->center_pt().x, lim, 1e-6);
    ASSERT_NEAR(db.get_entity(stay)->end_pt().x, 1.0, 1e-9);

    CadDatabase polys;
    const uint64_t poly = polys.add_polyline({{0.0, 0.0}, {lim, 0.0}});
    ASSERT_TRUE(poly > 0);
    SelectionSet one;
    one.add(poly);
    ASSERT_TRUE(polys.set_selection(one));
    ASSERT_EQ(polys.move_selection({1.0, 0.0}), std::size_t{0});
    ASSERT_NEAR(polys.get_entity(poly)->points()[0].x, 0.0, 1e-9);

    CadDatabase leaders;
    const uint64_t led = leaders.add_leader({{0.0, 0.0}, {4.0, 0.0}}, {{lim, 0.0}}, "n");
    ASSERT_TRUE(led > 0);
    SelectionSet tips;
    tips.add(led);
    ASSERT_TRUE(leaders.set_selection(tips));
    ASSERT_EQ(leaders.move_selection({1.0, 0.0}), std::size_t{0});
    ASSERT_NEAR(leaders.get_entity(led)->points()[0].x, 0.0, 1e-9);

    CadDatabase dims;
    const uint64_t dim = dims.add_dimension({0.0, 0.0}, {4.0, 0.0}, {lim, 0.0});
    ASSERT_TRUE(dim > 0);
    SelectionSet measures;
    measures.add(dim);
    ASSERT_TRUE(dims.set_selection(measures));
    ASSERT_EQ(dims.move_selection({1.0, 0.0}), std::size_t{0});
    ASSERT_NEAR(dims.get_entity(dim)->dim_p1().x, 0.0, 1e-9);

    CadDatabase fills;
    HatchKernel hk;
    PolygonWithHoles loop;
    loop.outer.vertices = {{0.0, 0.0}, {lim, 0.0}, {0.0, 1.0}};
    hk.boundary_loops.push_back(loop);
    const uint64_t fill = fills.add_hatch_baked(hk);
    ASSERT_TRUE(fill > 0);
    SelectionSet hatches;
    hatches.add(fill);
    ASSERT_TRUE(fills.set_selection(hatches));
    ASSERT_EQ(fills.move_selection({1.0, 0.0}), std::size_t{0});
    ASSERT_NEAR(fills.get_entity(fill)->hatch().boundary_loops[0].outer.vertices[0].y, 0.0, 1e-9);
    return true;
}

TEST_CASE(Selection_WindowKeepsAWhollyInsideLine) {
    CadDatabase db;
    CadLayer frozen;
    frozen.name = "FROZEN_LYR";
    ASSERT_TRUE(db.add_layer(frozen));
    ASSERT_TRUE(db.set_layer_frozen("FROZEN_LYR", true));
    const uint64_t inside = db.add_line({0.0, 0.0}, {10.0, 0.0});
    const uint64_t poking = db.add_line({0.0, 5.0}, {20.0, 5.0});
    const uint64_t hidden = db.add_line({1.0, 0.5}, {2.0, 0.5}, "FROZEN_LYR");
    ASSERT_TRUE(inside > 0 && poking > 0 && hidden > 0);

    SelectionSet sel;
    const Bounds2D window({-1.0, -1.0}, {12.0, 2.0});
    sel.select_window(db, window, true);
    ASSERT_TRUE(sel.contains(inside));
    ASSERT_FALSE(sel.contains(poking));
    ASSERT_FALSE(sel.contains(hidden));

    sel.select_window(db, window, false);
    ASSERT_TRUE(sel.contains(hidden));

    const Bounds2D slice({2.0, -1.0}, {8.0, 1.0});
    sel.select_crossing(db, slice, true);
    ASSERT_TRUE(sel.contains(inside));
    ASSERT_FALSE(sel.contains(poking));

    sel.select_window(db, Bounds2D{}, true);
    ASSERT_TRUE(sel.empty());

    sel.add(inside);
    ASSERT_TRUE(db.set_selection(sel));
    ASSERT_EQ(db.move_selection({std::numeric_limits<double>::quiet_NaN(), 0.0}), std::size_t{0});
    ASSERT_EQ(db.last_error(), KernelError::InvalidCoordinates);
    ASSERT_NEAR(db.get_entity(inside)->end_pt().x, 10.0, 1e-9);

    db.clear_selection();
    ASSERT_EQ(db.move_selection({1.0, 0.0}), std::size_t{0});
    SelectionSet missing;
    missing.add(50);
    ASSERT_FALSE(db.set_selection(missing));
    ASSERT_EQ(db.last_error(), KernelError::UnknownEntity);

    ASSERT_TRUE(db.set_selection(sel));
    ASSERT_EQ(db.transform_selection(Transform2D::scaling(0.0, 1.0)), std::size_t{0});
    ASSERT_EQ(db.last_error(), KernelError::SingularTransform);
    ASSERT_NEAR(db.get_entity(inside)->end_pt().x, 10.0, 1e-9);
    ASSERT_EQ(db.transform_selection(Transform2D::translation(
                  std::numeric_limits<double>::quiet_NaN(), 0.0)),
              std::size_t{0});
    ASSERT_EQ(db.last_error(), KernelError::InvalidCoordinates);
    ASSERT_NEAR(db.get_entity(inside)->end_pt().x, 10.0, 1e-9);
    return true;
}

TEST_CASE(Selection_CopyRewritesARefToTheCopy) {
    CadDatabase db;
    const uint64_t source = db.add_line({0.0, 0.0}, {1.0, 0.0});
    const uint64_t named = db.add_line({0.0, 1.0}, {1.0, 1.0});
    ASSERT_TRUE(source > 0 && named > 0);
    CadEntity marked = *db.get_entity(named);
    SemanticField to;
    to.key = "to";
    to.value.kind = SemanticKind::Ref;
    to.value.ref = source;
    SemanticField bag;
    bag.key = "bag";
    bag.value.kind = SemanticKind::List;
    SemanticValue untouched;
    untouched.kind = SemanticKind::Ref;
    untouched.ref = 0;
    bag.value.items.push_back(untouched);
    marked.fields.push_back(to);
    marked.fields.push_back(bag);
    ASSERT_TRUE(db.update_entity(marked));

    SelectionSet sel;
    sel.add(source);
    sel.add(named);
    ASSERT_TRUE(db.set_selection(sel));
    ASSERT_EQ(db.copy_selection({10.0, 0.0}), std::size_t{2});
    ASSERT_EQ(db.get_entity(named)->fields[0].value.ref, source);

    const CadEntity* copied_source = nullptr;
    const CadEntity* copied_named = nullptr;
    for (const CadEntity& ent : db.entities()) {
        if (ent.type() != EntityType::Line) continue;
        if (ent.start_pt().nearly_equals({10.0, 0.0}, 1e-9)) copied_source = &ent;
        if (ent.start_pt().nearly_equals({10.0, 1.0}, 1e-9)) copied_named = &ent;
    }
    ASSERT_TRUE(copied_source != nullptr && copied_named != nullptr);
    ASSERT_EQ(copied_named->fields[0].value.ref, copied_source->id);
    ASSERT_EQ(copied_named->fields[1].value.items[0].ref, std::uint64_t{0});
    return true;
}

TEST_CASE(Selection_ScaleRefusesAnEllipseAndALeaderPastTheLimit) {
    CadDatabase db;
    const uint64_t ellipse = db.add_ellipse({0.0, 0.0}, {4.0, 0.0}, 0.5);
    ASSERT_TRUE(ellipse > 0);
    SelectionSet one;
    one.add(ellipse);
    ASSERT_TRUE(db.set_selection(one));
    ASSERT_EQ(db.transform_selection(Transform2D::scaling(2.0)), std::size_t{1});
    ASSERT_NEAR(db.get_entity(ellipse)->major_axis().x, 8.0, 1e-6);
    ASSERT_NEAR(db.get_entity(ellipse)->major_axis().y, 0.0, 1e-6);
    ASSERT_NEAR(db.get_entity(ellipse)->axis_ratio(), 0.5, 1e-6);
    ASSERT_NEAR(db.get_entity(ellipse)->center_pt().x, 0.0, 1e-9);

    ASSERT_EQ(db.transform_selection(Transform2D::scaling(policy::MAX_COORDINATE / 4.0)), std::size_t{0});
    ASSERT_EQ(db.last_error(), KernelError::CoordinateOutOfRange);
    ASSERT_NEAR(db.get_entity(ellipse)->major_axis().x, 8.0, 1e-6);
    ASSERT_NEAR(db.get_entity(ellipse)->axis_ratio(), 0.5, 1e-6);

    CadDatabase notes;
    const uint64_t leader = notes.add_leader({{0.0, 0.0}, {4.0, 0.0}}, {{4.0, 2.0}}, "n");
    ASSERT_TRUE(leader > 0);
    SelectionSet tip;
    tip.add(leader);
    ASSERT_TRUE(notes.set_selection(tip));
    ASSERT_EQ(notes.transform_selection(Transform2D::scaling(policy::MAX_COORDINATE / 2.0)), std::size_t{0});
    ASSERT_EQ(notes.last_error(), KernelError::CoordinateOutOfRange);
    ASSERT_NEAR(notes.get_entity(leader)->points()[1].x, 4.0, 1e-9);
    ASSERT_NEAR(notes.get_entity(leader)->leader_tips()[0].y, 2.0, 1e-9);
    return true;
}

TEST_CASE(Selection_ScaleRefusesALeaderTipPastTheLimit) {
    CadDatabase db;
    const uint64_t leader = db.add_leader({{0.0, 0.0}, {1.0, 0.0}}, {{4.0, 2.0}}, "n");
    ASSERT_TRUE(leader > 0);
    SelectionSet tip;
    tip.add(leader);
    ASSERT_TRUE(db.set_selection(tip));
    ASSERT_EQ(db.transform_selection(Transform2D::scaling(policy::MAX_COORDINATE / 2.0)), std::size_t{0});
    ASSERT_EQ(db.last_error(), KernelError::CoordinateOutOfRange);
    ASSERT_NEAR(db.get_entity(leader)->points()[1].x, 1.0, 1e-9);
    ASSERT_NEAR(db.get_entity(leader)->leader_tips()[0].x, 4.0, 1e-9);
    ASSERT_NEAR(db.get_entity(leader)->leader_tips()[0].y, 2.0, 1e-9);
    return true;
}

TEST_CASE(Selection_CopyShiftsALeaderWithItsTip) {
    CadDatabase db;
    const uint64_t led = db.add_leader({{0.0, 0.0}, {4.0, 0.0}}, {{4.0, 2.0}}, "n");
    ASSERT_TRUE(led > 0);
    SelectionSet one;
    one.add(led);
    ASSERT_TRUE(db.set_selection(one));
    ASSERT_EQ(db.copy_selection({3.0, 4.0}), std::size_t{1});

    const CadEntity* source = db.get_entity(led);
    ASSERT_TRUE(source != nullptr);
    ASSERT_NEAR(source->points()[0].x, 0.0, 1e-9);
    ASSERT_NEAR(source->points()[1].x, 4.0, 1e-9);
    ASSERT_NEAR(source->leader_tips()[0].x, 4.0, 1e-9);
    ASSERT_NEAR(source->leader_tips()[0].y, 2.0, 1e-9);

    const CadEntity* copy = nullptr;
    for (const CadEntity& ent : db.entities()) {
        if (ent.id != led) copy = &ent;
    }
    ASSERT_TRUE(copy != nullptr);
    ASSERT_EQ(copy->points().size(), std::size_t{2});
    ASSERT_NEAR(copy->points()[0].x, 3.0, 1e-9);
    ASSERT_NEAR(copy->points()[0].y, 4.0, 1e-9);
    ASSERT_NEAR(copy->points()[1].x, 7.0, 1e-9);
    ASSERT_NEAR(copy->points()[1].y, 4.0, 1e-9);
    ASSERT_EQ(copy->leader_tips().size(), std::size_t{1});
    ASSERT_NEAR(copy->leader_tips()[0].x, 7.0, 1e-9);
    ASSERT_NEAR(copy->leader_tips()[0].y, 6.0, 1e-9);
    return true;
}

TEST_CASE(Selection_AShiftLeavesADimensionWhenTheTextPassesTheLimit) {
    CadDatabase db;
    const uint64_t dim = db.add_dimension({0.0, 0.0}, {1.0, 0.0}, {4.0, 2.0});
    ASSERT_TRUE(dim > 0);
    SelectionSet one;
    one.add(dim);
    ASSERT_TRUE(db.set_selection(one));
    ASSERT_EQ(db.transform_selection(Transform2D::translation(
                  {policy::MAX_COORDINATE - 1.0, 0.0})),
              std::size_t{0});
    ASSERT_EQ(db.last_error(), KernelError::CoordinateOutOfRange);
    const CadEntity* stored = db.get_entity(dim);
    ASSERT_TRUE(stored != nullptr);
    ASSERT_NEAR(stored->origin1().x, 0.0, 1e-9);
    ASSERT_NEAR(stored->origin2().x, 1.0, 1e-9);
    ASSERT_TRUE(stored->text_pt().has_value());
    ASSERT_NEAR(stored->text_pt()->x, 4.0, 1e-9);
    ASSERT_NEAR(stored->text_pt()->y, 2.0, 1e-9);
    return true;
}

TEST_CASE(Selection_AShearLeavesTheInsert) {
    CadDatabase db;
    CadBlock mark;
    mark.name = "MARK";
    CadEntity leaf;
    leaf.become(EntityType::Line);
    leaf.start_pt() = {0.0, 0.0};
    leaf.end_pt() = {1.0, 0.0};
    mark.entities.push_back(leaf);
    ASSERT_TRUE(db.add_block(mark));
    const uint64_t placed = db.add_insert("MARK", {2.0, 3.0});
    ASSERT_TRUE(placed > 0);
    SelectionSet one;
    one.add(placed);
    ASSERT_TRUE(db.set_selection(one));
    const Transform2D shear(1.0, 0.5, 0.0, 0.0, 1.0, 0.0);
    ASSERT_EQ(db.transform_selection(shear), std::size_t{0});
    ASSERT_EQ(db.last_error(), KernelError::InsertShear);
    ASSERT_NEAR(db.get_entity(placed)->insert_pt().x, 2.0, 1e-9);
    ASSERT_NEAR(db.get_entity(placed)->insert_pt().y, 3.0, 1e-9);
    return true;
}

TEST_CASE(Selection_AFlatScaleLeavesTheInsert) {
    CadDatabase db;
    CadBlock mark;
    mark.name = "MARK";
    CadEntity leaf;
    leaf.become(EntityType::Line);
    leaf.start_pt() = {0.0, 0.0};
    leaf.end_pt() = {1.0, 0.0};
    mark.entities.push_back(leaf);
    ASSERT_TRUE(db.add_block(mark));
    const uint64_t placed = db.add_insert("MARK", {2.0, 3.0});
    ASSERT_TRUE(placed > 0);
    SelectionSet one;
    one.add(placed);
    ASSERT_TRUE(db.set_selection(one));
    ASSERT_EQ(db.transform_selection(Transform2D::scaling(0.0, 1.0)), std::size_t{0});
    ASSERT_EQ(db.last_error(), KernelError::SingularTransform);
    const double huge = std::numeric_limits<double>::max();
    const Transform2D spun =
        Transform2D::rotation(PI * 0.25) *
        Transform2D::scaling(huge, huge);
    ASSERT_EQ(db.transform_selection(spun), std::size_t{0});
    ASSERT_EQ(db.last_error(), KernelError::SingularTransform);
    ASSERT_NEAR(db.get_entity(placed)->insert_pt().x, 2.0, 1e-9);
    ASSERT_NEAR(db.get_entity(placed)->insert_pt().y, 3.0, 1e-9);
    return true;
}

TEST_CASE(Selection_UniformScale1e6Applies) {
    CadDatabase db;
    const uint64_t id = db.add_line({0.0, 0.0}, {1.0, 0.0});
    ASSERT_TRUE(id > 0);
    SelectionSet one;
    one.add(id);
    ASSERT_TRUE(db.set_selection(one));
    ASSERT_EQ(db.transform_selection(Transform2D::scaling(1e6)), std::size_t{1});
    ASSERT_EQ(db.last_error(), KernelError::None);
    ASSERT_NEAR(db.get_entity(id)->end_pt().x, 1e6, 1e-6);
    ASSERT_NEAR(db.get_entity(id)->end_pt().y, 0.0, 1e-6);
    return true;
}

TEST_CASE(Selection_OverflowScaleIsSingular) {
    CadDatabase db;
    const uint64_t id = db.add_line({0.0, 0.0}, {1.0, 0.0});
    ASSERT_TRUE(id > 0);
    SelectionSet one;
    one.add(id);
    ASSERT_TRUE(db.set_selection(one));
    volatile double big = 1e200;
    ASSERT_EQ(db.transform_selection(Transform2D::scaling(big)), std::size_t{0});
    ASSERT_EQ(db.last_error(), KernelError::SingularTransform);
    ASSERT_NEAR(db.get_entity(id)->end_pt().x, 1.0, 1e-9);
    return true;
}

TEST_CASE(Selection_TinyNonUniformScaleDoesNotKeepCircle) {
    // A 2:1 non-uniform scale (5e-7, 2.5e-7) on a unit circle is NOT uniform:
    // it must take the ellipse path, where the 5e-7 major axis is rejected as
    // degenerate rather than silently keeping a circle of radius 5e-7.
    CadDatabase db;
    const uint64_t cid = db.add_circle({0.0, 0.0}, 1.0);
    ASSERT_TRUE(cid > 0);
    SelectionSet one;
    one.add(cid);
    ASSERT_TRUE(db.set_selection(one));
    ASSERT_EQ(db.transform_selection(Transform2D::scaling(5e-7, 2.5e-7)), std::size_t{0});
    ASSERT_EQ(db.last_error(), KernelError::DegenerateEllipse);
    ASSERT_EQ(db.get_entity(cid)->type(), EntityType::Circle);
    ASSERT_NEAR(db.get_entity(cid)->radius(), 1.0, 1e-12);
    return true;
}

TEST_CASE(Selection_TinyScaleUpdatesAssociativeHatchScale) {
    // Selecting an associative hatch together with its 1e6 x 1e6 boundary and
    // scaling by 5e-7 shrinks the boundary to a valid 0.5 x 0.5 square and
    // must scale hatch.scale from 1.0 to 5e-7 instead of skipping <= 1e-6.
    CadDatabase db;
    const uint64_t poly = db.add_polyline(
        {{0.0, 0.0}, {1e6, 0.0}, {1e6, 1e6}, {0.0, 1e6}}, true);
    ASSERT_TRUE(poly > 0);
    HatchKernel hk;
    hk.pattern_id = "ANSI31";
    hk.scale = 1.0;
    hk.angle_rad = 0.0;
    const uint64_t hat = db.add_hatch_associative(hk, {poly});
    ASSERT_TRUE(hat > 0);

    SelectionSet sel;
    sel.add(poly);
    sel.add(hat);
    ASSERT_TRUE(db.set_selection(sel));
    ASSERT_EQ(db.transform_selection(Transform2D::scaling(5e-7)), std::size_t{2});
    ASSERT_EQ(db.last_error(), KernelError::None);
    ASSERT_NEAR(db.get_entity(hat)->hatch().scale, 5e-7, 1e-12);
    return true;
}
