// Boxes of the entity kinds the other tests never measured.
#include "test_framework.h"
#include "kernel.h"
#include "nscad/precision.hpp"
#include <cmath>

using namespace nscad::kernel;

TEST_CASE(Bounds_PolylineBulgeLeavesTheChord) {
    CadEntity open;
    open.become(EntityType::Polyline);
    open.points() = {{0.0, 0.0}, {2.0, 0.0}};
    open.bulges() = {1.0};
    const Bounds2D south = open.bounds();
    ASSERT_NEAR(south.min_pt.x, 0.0, 1e-9);
    ASSERT_NEAR(south.max_pt.x, 2.0, 1e-9);
    ASSERT_NEAR(south.min_pt.y, -1.0, 1e-9);
    ASSERT_NEAR(south.max_pt.y, 0.0, 1e-9);

    open.bulges() = {-1.0};
    const Bounds2D north = open.bounds();
    ASSERT_NEAR(north.min_pt.y, 0.0, 1e-9);
    ASSERT_NEAR(north.max_pt.y, 1.0, 1e-9);

    CadEntity straight;
    straight.become(EntityType::Polyline);
    straight.points() = {{0.0, 0.0}, {2.0, 0.0}, {2.0, 3.0}};
    const Bounds2D chord = straight.bounds();
    ASSERT_NEAR(chord.max_pt.x, 2.0, 1e-9);
    ASSERT_NEAR(chord.max_pt.y, 3.0, 1e-9);

    CadEntity lone;
    lone.become(EntityType::Polyline);
    ASSERT_TRUE(lone.bounds().is_empty());
    lone.points() = {{4.0, 5.0}};
    const Bounds2D one = lone.bounds();
    ASSERT_NEAR(one.min_pt.x, 4.0, 1e-9);
    ASSERT_NEAR(one.max_pt.x, 4.0, 1e-9);
    ASSERT_NEAR(one.min_pt.y, 5.0, 1e-9);
    return true;
}

TEST_CASE(Bounds_ArcCrossingZeroIncludesTheEastPoint) {
    CadEntity arc;
    arc.become(EntityType::Arc);
    arc.center_pt() = {0.0, 0.0};
    arc.radius() = 10.0;
    arc.start_angle() = PI * 10.0 / 9.0;
    arc.end_angle() = PI / 9.0;
    const Bounds2D b = arc.bounds();
    ASSERT_NEAR(b.min_pt.x, 10.0 * std::cos(arc.start_angle()), 1e-9);
    ASSERT_NEAR(b.max_pt.x, 10.0, 1e-9);
    ASSERT_NEAR(b.min_pt.y, -10.0, 1e-9);
    ASSERT_NEAR(b.max_pt.y, 10.0 * std::sin(arc.end_angle()), 1e-9);
    return true;
}

TEST_CASE(Bounds_TextAlignmentShiftsTheBox) {
    CadEntity mid;
    mid.become(EntityType::Text);
    mid.insert_pt() = {5.0, 5.0};
    mid.text_value() = "AB";
    mid.text_height() = 2.0;
    mid.text_halign() = TextHAlign::Center;
    mid.text_valign() = TextVAlign::Middle;
    const Bounds2D centered = mid.bounds();
    ASSERT_NEAR(centered.min_pt.x, 3.8, 1e-9);
    ASSERT_NEAR(centered.max_pt.x, 6.2, 1e-9);
    ASSERT_NEAR(centered.min_pt.y, 4.0, 1e-9);
    ASSERT_NEAR(centered.max_pt.y, 6.0, 1e-9);

    CadEntity high;
    high.become(EntityType::Text);
    high.insert_pt() = {5.0, 5.0};
    high.text_value() = "AB";
    high.text_height() = 2.0;
    high.text_halign() = TextHAlign::Right;
    high.text_valign() = TextVAlign::Top;
    const Bounds2D top = high.bounds();
    ASSERT_NEAR(top.min_pt.x, 2.6, 1e-9);
    ASSERT_NEAR(top.max_pt.x, 5.0, 1e-9);
    ASSERT_NEAR(top.min_pt.y, 3.0, 1e-9);
    ASSERT_NEAR(top.max_pt.y, 5.0, 1e-9);
    return true;
}

TEST_CASE(Bounds_MTextUsesTheExplodedLines) {
    CadEntity note;
    note.become(EntityType::MText);
    note.insert_pt() = {0.0, 10.0};
    note.text_value() = "AB";
    note.text_height() = 1.0;
    note.mtext_width() = 0.0;
    note.text_valign() = TextVAlign::Top;
    const Bounds2D lines = note.bounds();
    ASSERT_NEAR(lines.min_pt.x, 0.0, 1e-9);
    ASSERT_NEAR(lines.max_pt.x, 1.2, 1e-9);
    ASSERT_NEAR(lines.min_pt.y, 9.0, 1e-9);
    ASSERT_NEAR(lines.max_pt.y, 10.0, 1e-9);

    note.text_value().clear();
    const Bounds2D blank = note.bounds();
    ASSERT_NEAR(blank.min_pt.x, 0.0, 1e-9);
    ASSERT_NEAR(blank.max_pt.x, 0.0, 1e-9);
    ASSERT_NEAR(blank.min_pt.y, 10.0, 1e-9);
    ASSERT_NEAR(blank.max_pt.y, 10.0, 1e-9);
    return true;
}

TEST_CASE(Bounds_OrdinateKneeAndACollapsedDimension) {
    CadEntity ordinate;
    ordinate.become(EntityType::Dimension);
    ordinate.dim_type() = DimensionType::Ordinate;
    ordinate.origin1() = {0.0, 0.0};
    ordinate.origin2() = {5.0, 3.0};
    ordinate.ordinate_axis() = OrdinateAxis::X;
    ordinate.text_pt() = Point2D{8.0, 8.0};
    const Bounds2D on_x = ordinate.bounds();
    ASSERT_NEAR(on_x.min_pt.x, 0.0, 1e-9);
    ASSERT_NEAR(on_x.min_pt.y, 0.0, 1e-9);
    ASSERT_NEAR(on_x.max_pt.x, 8.0, 1e-9);
    ASSERT_NEAR(on_x.max_pt.y, 8.0, 1e-9);

    ordinate.ordinate_axis() = OrdinateAxis::Y;
    ordinate.text_pt().reset();
    const Bounds2D on_y = ordinate.bounds();
    ASSERT_NEAR(on_y.min_pt.x, 0.0, 1e-9);
    ASSERT_NEAR(on_y.max_pt.x, 5.0, 1e-9);
    ASSERT_NEAR(on_y.min_pt.y, 0.0, 1e-9);
    ASSERT_NEAR(on_y.max_pt.y, 3.0, 1e-9);

    CadEntity collapsed;
    collapsed.become(EntityType::Dimension);
    collapsed.dim_p1() = {2.0, 2.0};
    collapsed.dim_p2() = {2.0, 2.0};
    collapsed.text_pt() = Point2D{6.0, 1.0};
    const Bounds2D flat = collapsed.bounds();
    ASSERT_NEAR(flat.min_pt.x, 2.0, 1e-9);
    ASSERT_NEAR(flat.max_pt.x, 6.0, 1e-9);
    ASSERT_NEAR(flat.min_pt.y, 1.0, 1e-9);
    ASSERT_NEAR(flat.max_pt.y, 2.0, 1e-9);
    return true;
}

TEST_CASE(Bounds_EllipseFullPartialAndAZeroAxis) {
    CadEntity full;
    full.become(EntityType::Ellipse);
    full.center_pt() = {0.0, 0.0};
    full.major_axis() = {3.0, 4.0};
    full.axis_ratio() = 0.5;
    const Bounds2D box = full.bounds();
    ASSERT_NEAR(box.min_pt.x, -std::sqrt(13.0), 1e-9);
    ASSERT_NEAR(box.max_pt.x, std::sqrt(13.0), 1e-9);
    ASSERT_NEAR(box.min_pt.y, -std::sqrt(18.25), 1e-9);
    ASSERT_NEAR(box.max_pt.y, std::sqrt(18.25), 1e-9);

    CadEntity half;
    half.become(EntityType::Ellipse);
    half.center_pt() = {0.0, 0.0};
    half.major_axis() = {4.0, 0.0};
    half.axis_ratio() = 0.5;
    half.start_angle() = -PI * 0.5;
    half.end_angle() = PI * 0.5;
    const Bounds2D right = half.bounds();
    ASSERT_NEAR(right.min_pt.x, 0.0, 1e-9);
    ASSERT_NEAR(right.max_pt.x, 4.0, 1e-9);
    ASSERT_NEAR(right.min_pt.y, -2.0, 1e-9);
    ASSERT_NEAR(right.max_pt.y, 2.0, 1e-9);

    CadEntity none;
    none.become(EntityType::Ellipse);
    none.center_pt() = {3.0, 4.0};
    none.major_axis() = {0.0, 0.0};
    const Bounds2D point = none.bounds();
    ASSERT_NEAR(point.min_pt.x, 3.0, 1e-9);
    ASSERT_NEAR(point.max_pt.x, 3.0, 1e-9);
    ASSERT_NEAR(point.min_pt.y, 4.0, 1e-9);
    ASSERT_NEAR(point.max_pt.y, 4.0, 1e-9);
    return true;
}

TEST_CASE(Bounds_InsertIsThePointUntilTheBlockIsKnown) {
    CadDatabase db;
    CadBlock mark;
    mark.name = "MARK";
    mark.base_point = {0.0, 0.0};
    CadEntity leaf;
    leaf.become(EntityType::Line);
    leaf.start_pt() = {0.0, 0.0};
    leaf.end_pt() = {10.0, 0.0};
    mark.entities.push_back(leaf);
    ASSERT_TRUE(db.add_block(mark));
    const uint64_t id = db.add_insert("MARK", {2.0, 3.0});
    ASSERT_TRUE(id > 0);
    const CadEntity* placed = db.get_entity(id);
    ASSERT_TRUE(placed != nullptr);
    const Bounds2D alone = placed->bounds(nullptr);
    ASSERT_NEAR(alone.min_pt.x, 2.0, 1e-9);
    ASSERT_NEAR(alone.max_pt.x, 2.0, 1e-9);
    ASSERT_NEAR(alone.min_pt.y, 3.0, 1e-9);
    const Bounds2D resolved = placed->bounds(&db);
    ASSERT_NEAR(resolved.min_pt.x, 2.0, 1e-9);
    ASSERT_NEAR(resolved.max_pt.x, 12.0, 1e-9);
    ASSERT_NEAR(resolved.min_pt.y, 3.0, 1e-9);
    ASSERT_NEAR(resolved.max_pt.y, 3.0, 1e-9);
    return true;
}

TEST_CASE(Bounds_LeaderArrowWingsAndNote) {
    CadEntity led;
    led.become(EntityType::Leader);
    led.points() = {{0.0, 0.0}, {6.0, 0.0}};
    led.leader_tips() = {{0.0, 4.0}};
    led.arrow_size() = 0.6;
    led.text_value() = "AB";
    led.text_height() = 2.0;
    const Bounds2D b = led.bounds();
    ASSERT_NEAR(b.min_pt.x, -0.1, 1e-9);
    ASSERT_NEAR(b.max_pt.x, 8.4, 1e-9);
    ASSERT_NEAR(b.min_pt.y, -2.0, 1e-9);
    ASSERT_NEAR(b.max_pt.y, 4.0, 1e-9);

    led.arrow_size() = 0.0;
    led.text_value().clear();
    led.leader_tips().clear();
    led.points() = {{1.0, 1.0}, {1.0, 1.0}};
    const Bounds2D same = led.bounds();
    ASSERT_NEAR(same.min_pt.x, 1.0, 1e-9);
    ASSERT_NEAR(same.max_pt.x, 1.0, 1e-9);
    ASSERT_NEAR(same.min_pt.y, 1.0, 1e-9);
    return true;
}

TEST_CASE(Bounds_HatchUsesABoundaryWhenTheLoopIsEmpty) {
    CadDatabase db;
    const uint64_t line = db.add_line({0.0, 0.0}, {8.0, 0.0});
    HatchKernel stored;
    PolygonWithHoles loop;
    loop.outer.vertices = {{1.0, 1.0}, {2.0, 1.0}, {2.0, 2.0}};
    stored.boundary_loops.push_back(loop);
    const uint64_t other = db.add_hatch_baked(stored);
    CadBlock mark;
    mark.name = "MARK";
    CadEntity leaf;
    leaf.become(EntityType::Line);
    leaf.start_pt() = {0.0, 0.0};
    leaf.end_pt() = {1.0, 0.0};
    mark.entities.push_back(leaf);
    ASSERT_TRUE(db.add_block(mark));
    const uint64_t placed = db.add_insert("MARK", {9.0, 9.0});
    ASSERT_TRUE(line > 0 && other > 0 && placed > 0);

    CadEntity fill;
    fill.become(EntityType::Hatch);
    fill.hatch().boundary_ids = {line, 999, other, placed};
    const Bounds2D b = fill.bounds(&db);
    ASSERT_NEAR(b.min_pt.x, 0.0, 1e-9);
    ASSERT_NEAR(b.max_pt.x, 8.0, 1e-9);
    ASSERT_NEAR(b.min_pt.y, 0.0, 1e-9);
    ASSERT_NEAR(b.max_pt.y, 0.0, 1e-9);

    CadEntity baked;
    baked.become(EntityType::Hatch);
    PolygonWithHoles tri;
    tri.outer.vertices = {{0.0, 0.0}, {5.0, 0.0}, {0.0, 5.0}};
    baked.hatch().boundary_loops.push_back(tri);
    const Bounds2D loop_box = baked.bounds(nullptr);
    ASSERT_NEAR(loop_box.max_pt.x, 5.0, 1e-9);
    ASSERT_NEAR(loop_box.max_pt.y, 5.0, 1e-9);
    return true;
}

TEST_CASE(Bounds_EllipseExactAngleEpsIsFullBox) {
    // Under the closed (<= ANGLE_EPS) rule, both span == 0 and span == ANGLE_EPS
    // resolve to the full ellipse bounding box [-2, 2] x [-1, 1].
    CadEntity e_zero;
    e_zero.become(EntityType::Ellipse);
    e_zero.center_pt() = {0.0, 0.0};
    e_zero.major_axis() = {2.0, 0.0};
    e_zero.axis_ratio() = 0.5;
    e_zero.start_angle() = 0.0;
    e_zero.end_angle() = 0.0;
    const Bounds2D b0 = e_zero.bounds();
    ASSERT_NEAR(b0.min_pt.x, -2.0, 1e-12);
    ASSERT_NEAR(b0.max_pt.x, 2.0, 1e-12);
    ASSERT_NEAR(b0.min_pt.y, -1.0, 1e-12);
    ASSERT_NEAR(b0.max_pt.y, 1.0, 1e-12);

    CadEntity e_eps = e_zero;
    e_eps.end_angle() = policy::ANGLE_EPS;
    const Bounds2D be = e_eps.bounds();
    ASSERT_NEAR(be.min_pt.x, -2.0, 1e-12);
    ASSERT_NEAR(be.max_pt.x, 2.0, 1e-12);
    ASSERT_NEAR(be.min_pt.y, -1.0, 1e-12);
    ASSERT_NEAR(be.max_pt.y, 1.0, 1e-12);
    return true;
}
