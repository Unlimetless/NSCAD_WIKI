// NSCAD 2D CAD Kernel - Grip Editing Unit Tests (FAZ 4.5)
#include "test_framework.h"
#include "kernel.h"
#include "nscad/precision.hpp"
#include <cmath>

using namespace nscad::kernel;

// 1. Line grip points: start (Endpoint, 0), mid (Midpoint, 0), end (Endpoint, 1)
TEST_CASE(Line_GripPoints_ThreePoints) {
    CadEntity line;
    line.id = 42;
    line.become(EntityType::Line);
    line.start_pt() = {10.0, 20.0};
    line.end_pt() = {30.0, 40.0};

    const auto grips = grip_points(line);
    ASSERT_EQ(grips.size(), std::size_t{3});

    // Start grip
    ASSERT_EQ(grips[0].role, GripRole::Endpoint);
    ASSERT_EQ(grips[0].entity_id, uint64_t{42});
    ASSERT_EQ(grips[0].sub_index, uint32_t{0});
    ASSERT_NEAR(grips[0].position.x, 10.0, 1e-6);
    ASSERT_NEAR(grips[0].position.y, 20.0, 1e-6);

    // Midpoint grip
    ASSERT_EQ(grips[1].role, GripRole::Midpoint);
    ASSERT_EQ(grips[1].entity_id, uint64_t{42});
    ASSERT_EQ(grips[1].sub_index, uint32_t{0});
    ASSERT_NEAR(grips[1].position.x, 20.0, 1e-6);
    ASSERT_NEAR(grips[1].position.y, 30.0, 1e-6);

    // End grip
    ASSERT_EQ(grips[2].role, GripRole::Endpoint);
    ASSERT_EQ(grips[2].entity_id, uint64_t{42});
    ASSERT_EQ(grips[2].sub_index, uint32_t{1});
    ASSERT_NEAR(grips[2].position.x, 30.0, 1e-6);
    ASSERT_NEAR(grips[2].position.y, 40.0, 1e-6);

    return true;
}

// 2. Polyline stretch endpoint: moving one vertex leaves all other vertices unchanged
TEST_CASE(Polyline_StretchEndpoint_OtherVerticesFixed) {
    CadDatabase db;
    const std::vector<Point2D> pts = {
        {0.0, 0.0},
        {10.0, 0.0},
        {10.0, 10.0},
        {0.0, 10.0}
    };
    const uint64_t id = db.add_polyline(pts, false);
    ASSERT_TRUE(id > 0);

    const auto grips = grip_points(db, id);
    // 4 vertices (Endpoints) + 3 open edges (Midpoints) = 7 grips
    ASSERT_EQ(grips.size(), std::size_t{7});

    // Find vertex 2 grip (position {10.0, 10.0})
    bool found_v2 = false;
    GripPoint v2_grip;
    for (const auto& g : grips) {
        if (g.role == GripRole::Endpoint && g.sub_index == 2) {
            v2_grip = g;
            found_v2 = true;
            break;
        }
    }
    ASSERT_TRUE(found_v2);

    // Stretch vertex 2 to {15.0, 25.0}
    const Point2D new_pos{15.0, 25.0};
    const StretchResult res = db.stretch_grip(id, v2_grip, new_pos);
    ASSERT_EQ(res, StretchResult::Ok);

    // Verify entity in database
    const CadEntity* updated = db.get_entity(id);
    ASSERT_TRUE(updated != nullptr);
    ASSERT_EQ(updated->points().size(), std::size_t{4});

    // Vertex 0, 1, 3 remain strictly identical
    ASSERT_NEAR(updated->points()[0].x, 0.0, 1e-6);
    ASSERT_NEAR(updated->points()[0].y, 0.0, 1e-6);
    ASSERT_NEAR(updated->points()[1].x, 10.0, 1e-6);
    ASSERT_NEAR(updated->points()[1].y, 0.0, 1e-6);
    ASSERT_NEAR(updated->points()[3].x, 0.0, 1e-6);
    ASSERT_NEAR(updated->points()[3].y, 10.0, 1e-6);

    // Vertex 2 is updated to new position
    ASSERT_NEAR(updated->points()[2].x, 15.0, 1e-6);
    ASSERT_NEAR(updated->points()[2].y, 25.0, 1e-6);

    return true;
}

// 3. Circle stretch quadrant: dragging quadrant changes radius, center remains fixed
TEST_CASE(Circle_StretchQuadrant_RadiusChanges) {
    CadDatabase db;
    const Point2D center{10.0, 20.0};
    const double initial_radius = 5.0;
    const uint64_t id = db.add_circle(center, initial_radius);
    ASSERT_TRUE(id > 0);

    const auto grips = grip_points(db, id);
    // 1 center + 4 quadrants = 5 grips
    ASSERT_EQ(grips.size(), std::size_t{5});

    // Find East quadrant grip ({15.0, 20.0})
    bool found_east = false;
    GripPoint east_grip;
    for (const auto& g : grips) {
        if (g.role == GripRole::Quadrant && g.sub_index == 0) {
            east_grip = g;
            found_east = true;
            break;
        }
    }
    ASSERT_TRUE(found_east);
    ASSERT_NEAR(east_grip.position.x, 15.0, 1e-6);
    ASSERT_NEAR(east_grip.position.y, 20.0, 1e-6);

    // Stretch East quadrant to {17.0, 20.0} -> radius should become 7.0
    const Point2D new_pos{17.0, 20.0};
    const StretchResult res = db.stretch_grip(id, east_grip, new_pos);
    ASSERT_EQ(res, StretchResult::Ok);

    const CadEntity* updated = db.get_entity(id);
    ASSERT_TRUE(updated != nullptr);
    // Center must remain fixed at {10.0, 20.0}
    ASSERT_NEAR(updated->center_pt().x, 10.0, 1e-6);
    ASSERT_NEAR(updated->center_pt().y, 20.0, 1e-6);
    // Radius must expand to exactly 7.0
    ASSERT_NEAR(updated->radius(), 7.0, 1e-6);

    // Degenerate stretch test: stretching quadrant to center fails with DegenerateShape
    const StretchResult degen_res = db.stretch_grip(id, east_grip, center);
    ASSERT_EQ(degen_res, StretchResult::DegenerateShape);

    return true;
}

// 4. Move entity across large UTM 8-digit coordinates preserving sub-micrometer precision
TEST_CASE(MoveEntity_AllEntities_TC8digit) {
    CadDatabase db;
    // Base UTM coordinates (Zone 36N style: easting ~500,000, northing ~4,500,000)
    const Point2D base{500000.0, 4500000.0};
    const Point2D delta{10.0, -5.0};

    // Add Line
    const uint64_t line_id = db.add_line(base, base + Point2D{100.0, 50.0});
    ASSERT_TRUE(line_id > 0);

    // Add Circle
    const uint64_t circ_id = db.add_circle(base + Point2D{200.0, 200.0}, 25.0);
    ASSERT_TRUE(circ_id > 0);

    // Add Polyline
    const std::vector<Point2D> poly_pts = {base, base + Point2D{50.0, 0.0}, base + Point2D{50.0, 50.0}};
    const uint64_t poly_id = db.add_polyline(poly_pts, true);
    ASSERT_TRUE(poly_id > 0);

    // Add Text
    const uint64_t text_id = db.add_text(base, "REFERENCE_POINT_A", 2.5);
    ASSERT_TRUE(text_id > 0);

    // Move all entities by delta
    ASSERT_TRUE(db.move_entity(line_id, delta));
    ASSERT_TRUE(db.move_entity(circ_id, delta));
    ASSERT_TRUE(db.move_entity(poly_id, delta));
    ASSERT_TRUE(db.move_entity(text_id, delta));

    // Verify Line coordinates
    const auto* l = db.get_entity(line_id);
    ASSERT_NEAR(l->start_pt().x, 500010.0, 1e-6);
    ASSERT_NEAR(l->start_pt().y, 4499995.0, 1e-6);
    ASSERT_NEAR(l->end_pt().x, 500110.0, 1e-6);
    ASSERT_NEAR(l->end_pt().y, 4500045.0, 1e-6);

    // Verify Circle coordinates
    const auto* c = db.get_entity(circ_id);
    ASSERT_NEAR(c->center_pt().x, 500210.0, 1e-6);
    ASSERT_NEAR(c->center_pt().y, 4500195.0, 1e-6);
    ASSERT_NEAR(c->radius(), 25.0, 1e-6);

    // Verify Polyline coordinates
    const auto* p = db.get_entity(poly_id);
    ASSERT_NEAR(p->points()[0].x, 500010.0, 1e-6);
    ASSERT_NEAR(p->points()[0].y, 4499995.0, 1e-6);
    ASSERT_NEAR(p->points()[1].x, 500060.0, 1e-6);
    ASSERT_NEAR(p->points()[1].y, 4499995.0, 1e-6);

    // Verify Text coordinates
    const auto* t = db.get_entity(text_id);
    ASSERT_NEAR(t->insert_pt().x, 500010.0, 1e-6);
    ASSERT_NEAR(t->insert_pt().y, 4499995.0, 1e-6);

    // Test SnapEngine with SnapMode::Grip
    SnapEngine snapper(SNAP_GRIP, 5.0);
    const Point2D cursor{500011.0, 4499994.0}; // 1.414 m from moved start point
    const auto snap_res = snapper.snap(cursor, db);
    ASSERT_TRUE(snap_res.snapped);
    ASSERT_EQ(snap_res.mode, SnapMode::Grip);
    ASSERT_NEAR(snap_res.point.x, 500010.0, 1e-6);
    ASSERT_NEAR(snap_res.point.y, 4499995.0, 1e-6);

    return true;
}

TEST_CASE(Arc_GripPoints_AndStretch) {
    CadDatabase db;
    const uint64_t id = db.add_arc({0.0, 0.0}, 10.0, 0.0, PI * 0.5);
    ASSERT_TRUE(id > 0);
    const auto grips = grip_points(db, id);
    ASSERT_EQ(grips.size(), std::size_t{4});
    ASSERT_EQ(grips[0].role, GripRole::Center);
    ASSERT_NEAR(grips[1].position.x, 10.0, 1e-6);
    ASSERT_NEAR(grips[1].position.y, 0.0, 1e-6);
    const double mid = std::cos(PI * 0.25) * 10.0;
    ASSERT_NEAR(grips[2].position.x, mid, 1e-6);
    ASSERT_NEAR(grips[2].position.y, mid, 1e-6);
    ASSERT_NEAR(grips[3].position.x, 0.0, 1e-6);
    ASSERT_NEAR(grips[3].position.y, 10.0, 1e-6);

    ASSERT_EQ(db.stretch_grip(id, grips[0], {2.0, 3.0}), StretchResult::Ok);
    const CadEntity* moved = db.get_entity(id);
    ASSERT_TRUE(moved != nullptr);
    ASSERT_NEAR(moved->center_pt().x, 2.0, 1e-6);
    ASSERT_NEAR(moved->center_pt().y, 3.0, 1e-6);
    ASSERT_NEAR(moved->radius(), 10.0, 1e-6);

    const auto again = grip_points(db, id);
    ASSERT_EQ(db.stretch_grip(id, again[2], {2.0 + 14.0, 3.0}), StretchResult::Ok);
    ASSERT_NEAR(db.get_entity(id)->radius(), 14.0, 1e-6);
    return true;
}

TEST_CASE(Ellipse_GripPoints_MajorAndMinor) {
    CadDatabase db;
    const uint64_t id = db.add_ellipse({0.0, 0.0}, {4.0, 0.0}, 0.5);
    ASSERT_TRUE(id > 0);
    const auto grips = grip_points(db, id);
    ASSERT_EQ(grips.size(), std::size_t{5});
    ASSERT_NEAR(grips[1].position.x, 4.0, 1e-6);
    ASSERT_NEAR(grips[1].position.y, 0.0, 1e-6);
    ASSERT_NEAR(grips[2].position.x, -4.0, 1e-6);
    ASSERT_NEAR(grips[3].position.x, 0.0, 1e-6);
    ASSERT_NEAR(grips[3].position.y, 2.0, 1e-6);
    ASSERT_NEAR(grips[4].position.y, -2.0, 1e-6);

    ASSERT_EQ(db.stretch_grip(id, grips[1], {6.0, 0.0}), StretchResult::Ok);
    const CadEntity* grown = db.get_entity(id);
    ASSERT_TRUE(grown != nullptr);
    ASSERT_NEAR(grown->major_axis().x, 6.0, 1e-6);
    ASSERT_NEAR(grown->major_axis().y, 0.0, 1e-6);
    ASSERT_NEAR(grown->axis_ratio(), 0.5, 1e-6);
    return true;
}

TEST_CASE(TextAndInsert_GripIsTheInsertionPoint) {
    CadDatabase db;
    const uint64_t text_id = db.add_text({3.0, 4.0}, "A", 1.0);
    ASSERT_TRUE(text_id > 0);
    const auto text_grips = grip_points(db, text_id);
    ASSERT_EQ(text_grips.size(), std::size_t{1});
    ASSERT_EQ(text_grips[0].role, GripRole::TextInsertion);
    ASSERT_EQ(db.stretch_grip(text_id, text_grips[0], {8.0, 9.0}), StretchResult::Ok);
    ASSERT_NEAR(db.get_entity(text_id)->insert_pt().x, 8.0, 1e-6);
    ASSERT_NEAR(db.get_entity(text_id)->insert_pt().y, 9.0, 1e-6);

    CadBlock mark;
    mark.name = "MARK";
    CadEntity leaf;
    leaf.become(EntityType::Line);
    leaf.start_pt() = {0.0, 0.0};
    leaf.end_pt() = {1.0, 0.0};
    mark.entities.push_back(leaf);
    ASSERT_TRUE(db.add_block(mark));
    const uint64_t insert_id = db.add_insert("MARK", {1.0, 2.0});
    ASSERT_TRUE(insert_id > 0);
    const auto insert_grips = grip_points(db, insert_id);
    ASSERT_EQ(insert_grips.size(), std::size_t{1});
    ASSERT_EQ(insert_grips[0].role, GripRole::InsertOrigin);
    ASSERT_EQ(db.stretch_grip(insert_id, insert_grips[0], {5.0, 6.0}), StretchResult::Ok);
    ASSERT_NEAR(db.get_entity(insert_id)->insert_pt().x, 5.0, 1e-6);
    ASSERT_NEAR(db.get_entity(insert_id)->insert_pt().y, 6.0, 1e-6);
    return true;
}

TEST_CASE(Dimension_TextGrip_UsesTheStoredPoint) {
    CadDatabase db;
    const uint64_t id = db.add_dimension({0.0, 0.0}, {10.0, 0.0}, {5.0, 2.0});
    ASSERT_TRUE(id > 0);
    const auto grips = grip_points(db, id);
    ASSERT_EQ(grips.size(), std::size_t{5});
    ASSERT_EQ(grips[4].role, GripRole::TextInsertion);
    ASSERT_NEAR(grips[4].position.x, 5.0, 1e-6);
    ASSERT_NEAR(grips[4].position.y, 2.0, 1e-6);
    ASSERT_EQ(db.stretch_grip(id, grips[4], {5.0, 4.0}), StretchResult::Ok);
    ASSERT_TRUE(db.get_entity(id)->text_pt().has_value());
    ASSERT_NEAR(db.get_entity(id)->text_pt()->y, 4.0, 1e-6);
    return true;
}

TEST_CASE(Leader_StretchMovesTheNamedTip) {
    CadDatabase db;
    const uint64_t id = db.add_leader({{0.0, 0.0}, {4.0, 0.0}}, {{4.0, 2.0}}, "n");
    ASSERT_TRUE(id > 0);
    const auto grips = grip_points(db, id);
    ASSERT_EQ(grips.size(), std::size_t{3});
    ASSERT_EQ(db.stretch_grip(id, grips[2], {4.0, 5.0}), StretchResult::Ok);
    const CadEntity* led = db.get_entity(id);
    ASSERT_TRUE(led != nullptr);
    ASSERT_EQ(led->leader_tips().size(), std::size_t{1});
    ASSERT_NEAR(led->leader_tips()[0].y, 5.0, 1e-6);
    ASSERT_NEAR(led->points()[0].x, 0.0, 1e-6);
    return true;
}

TEST_CASE(Hatch_GripListsTheOuterVertices) {
    CadDatabase db;
    HatchKernel hk;
    PolygonWithHoles loop;
    loop.outer.vertices = {{0.0, 0.0}, {5.0, 0.0}, {5.0, 5.0}};
    hk.boundary_loops.push_back(loop);
    const uint64_t id = db.add_hatch_baked(hk);
    ASSERT_TRUE(id > 0);
    const auto grips = grip_points(db, id);
    ASSERT_EQ(grips.size(), std::size_t{3});
    ASSERT_NEAR(grips[2].position.x, 5.0, 1e-6);
    ASSERT_NEAR(grips[2].position.y, 5.0, 1e-6);
    ASSERT_EQ(db.stretch_grip(id, grips[0], {1.0, 1.0}), StretchResult::Ok);
    const CadEntity* hat = db.get_entity(id);
    ASSERT_TRUE(hat != nullptr);
    ASSERT_NEAR(hat->hatch().boundary_loops[0].outer.vertices[0].x, 1.0, 1e-6);
    ASSERT_NEAR(hat->hatch().boundary_loops[0].outer.vertices[0].y, 1.0, 1e-6);
    return true;
}

TEST_CASE(Polyline_EmptyHasNoGrips_BulgeMidpointIsNotTheChord) {
    CadEntity empty;
    empty.become(EntityType::Polyline);
    ASSERT_TRUE(grip_points(empty).empty());

    CadEntity bent;
    bent.become(EntityType::Polyline);
    bent.points() = {{0.0, 0.0}, {2.0, 0.0}};
    bent.bulges() = {1.0};
    const auto grips = grip_points(bent);
    ASSERT_EQ(grips.size(), std::size_t{3});
    const Point2D mid = Geometry::bulge_midpoint({0.0, 0.0}, {2.0, 0.0}, 1.0);
    ASSERT_NEAR(grips[2].position.x, mid.x, 1e-9);
    ASSERT_NEAR(grips[2].position.y, mid.y, 1e-9);
    ASSERT_TRUE(std::abs(grips[2].position.y) > 0.5);
    return true;
}

TEST_CASE(Grip_LineMidpointDragKeepsTheLength) {
    CadDatabase db;
    const uint64_t id = db.add_line({0.0, 0.0}, {10.0, 0.0});
    ASSERT_TRUE(id > 0);
    const auto grips = grip_points(db, id);
    const GripPoint* mid = nullptr;
    for (const GripPoint& g : grips) {
        if (g.role == GripRole::Midpoint) mid = &g;
    }
    ASSERT_TRUE(mid != nullptr);
    ASSERT_EQ(db.stretch_grip(id, *mid, {5.0, 4.0}), StretchResult::Ok);
    const CadEntity* line = db.get_entity(id);
    ASSERT_TRUE(line != nullptr);
    ASSERT_NEAR(line->start_pt().x, 0.0, 1e-9);
    ASSERT_NEAR(line->start_pt().y, 4.0, 1e-9);
    ASSERT_NEAR(line->end_pt().x, 10.0, 1e-9);
    ASSERT_NEAR(line->end_pt().y, 4.0, 1e-9);

    const auto again = grip_points(db, id);
    GripPoint start{};
    bool have_start = false;
    for (const GripPoint& g : again) {
        if (g.role == GripRole::Endpoint && g.sub_index == 0) {
            start = g;
            have_start = true;
        }
    }
    ASSERT_TRUE(have_start);
    const Point2D other_end = db.get_entity(id)->end_pt();
    ASSERT_EQ(db.stretch_grip(id, start, other_end), StretchResult::DegenerateShape);
    ASSERT_NEAR(db.get_entity(id)->start_pt().y, 4.0, 1e-9);
    ASSERT_NEAR(db.get_entity(id)->end_pt().x, 10.0, 1e-9);
    return true;
}

TEST_CASE(Grip_ArcEndAndEllipseMinorChangeTheNamedMeasure) {
    CadDatabase db;
    const uint64_t arc = db.add_arc({0.0, 0.0}, 10.0, 0.0, PI * 0.5);
    ASSERT_TRUE(arc > 0);
    const auto arc_grips = grip_points(db, arc);
    const GripPoint* end = nullptr;
    for (const GripPoint& g : arc_grips) {
        if (g.role == GripRole::Endpoint && g.sub_index == 1) end = &g;
    }
    ASSERT_TRUE(end != nullptr);
    ASSERT_EQ(db.stretch_grip(arc, *end, {-10.0, 0.0}), StretchResult::Ok);
    ASSERT_NEAR(db.get_entity(arc)->end_angle(), PI, 1e-9);
    ASSERT_NEAR(db.get_entity(arc)->start_angle(), 0.0, 1e-9);
    ASSERT_NEAR(db.get_entity(arc)->radius(), 10.0, 1e-9);

    const uint64_t ellipse = db.add_ellipse({0.0, 0.0}, {4.0, 0.0}, 0.5);
    ASSERT_TRUE(ellipse > 0);
    const auto ellipse_grips = grip_points(db, ellipse);
    const GripPoint* minor = nullptr;
    for (const GripPoint& g : ellipse_grips) {
        if (g.role == GripRole::Quadrant && g.sub_index == 2) minor = &g;
    }
    ASSERT_TRUE(minor != nullptr);
    ASSERT_EQ(db.stretch_grip(ellipse, *minor, {0.0, 3.0}), StretchResult::Ok);
    ASSERT_NEAR(db.get_entity(ellipse)->axis_ratio(), 0.75, 1e-9);
    ASSERT_NEAR(db.get_entity(ellipse)->major_axis().x, 4.0, 1e-9);
    ASSERT_EQ(db.stretch_grip(ellipse, *minor, {0.0, 6.0}), StretchResult::Ok);
    ASSERT_NEAR(db.get_entity(ellipse)->axis_ratio(), 1.0, 1e-9);
    return true;
}

TEST_CASE(Grip_StretchRefusesABadRoleAndAPointPastTheLimit) {
    CadDatabase db;
    const uint64_t id = db.add_line({0.0, 0.0}, {10.0, 0.0});
    ASSERT_TRUE(id > 0);
    GripPoint center;
    center.role = GripRole::Center;
    center.entity_id = id;
    ASSERT_EQ(db.stretch_grip(id, center, {1.0, 1.0}), StretchResult::InvalidGrip);
    ASSERT_NEAR(db.get_entity(id)->end_pt().x, 10.0, 1e-9);

    const auto grips = grip_points(db, id);
    ASSERT_EQ(db.stretch_grip(id, grips[0], {policy::MAX_COORDINATE + 1.0, 0.0}),
              StretchResult::InvalidGrip);
    ASSERT_NEAR(db.get_entity(id)->start_pt().x, 0.0, 1e-9);

    ASSERT_TRUE(db.set_layer_locked("0", true));
    ASSERT_EQ(db.stretch_grip(id, grips[0], {1.0, 0.0}), StretchResult::LayerLocked);
    ASSERT_NEAR(db.get_entity(id)->start_pt().x, 0.0, 1e-9);
    return true;
}

namespace {

GripPoint grip_copy(const std::vector<GripPoint>& grips, GripRole role, uint32_t sub) {
    for (const GripPoint& g : grips) {
        if (g.role == role && g.sub_index == sub) return g;
    }
    return GripPoint{};
}

} // namespace

TEST_CASE(Grip_CircleCenterMovesTheCircle) {
    CadDatabase db;
    const uint64_t id = db.add_circle({0.0, 0.0}, 5.0);
    ASSERT_TRUE(id > 0);
    const auto grips = grip_points(db, id);
    const GripPoint center = grip_copy(grips, GripRole::Center, 0);
    ASSERT_EQ(center.role, GripRole::Center);
    ASSERT_EQ(db.stretch_grip(id, center, {3.0, 4.0}), StretchResult::Ok);
    const CadEntity* circle = db.get_entity(id);
    ASSERT_TRUE(circle != nullptr);
    ASSERT_NEAR(circle->center_pt().x, 3.0, 1e-9);
    ASSERT_NEAR(circle->center_pt().y, 4.0, 1e-9);
    ASSERT_NEAR(circle->radius(), 5.0, 1e-9);
    return true;
}

TEST_CASE(Grip_ArcCenterStartAndMidpointSetTheArc) {
    CadDatabase db;
    const uint64_t id = db.add_arc({0.0, 0.0}, 10.0, 0.0, PI * 0.5);
    ASSERT_TRUE(id > 0);
    const GripPoint center = grip_copy(grip_points(db, id), GripRole::Center, 0);
    ASSERT_EQ(center.role, GripRole::Center);
    ASSERT_EQ(db.stretch_grip(id, center, {3.0, 1.0}), StretchResult::Ok);
    ASSERT_NEAR(db.get_entity(id)->center_pt().x, 3.0, 1e-9);
    ASSERT_NEAR(db.get_entity(id)->radius(), 10.0, 1e-9);
    ASSERT_NEAR(db.get_entity(id)->start_angle(), 0.0, 1e-9);

    const double c30 = std::cos(PI / 6.0);
    const double s30 = std::sin(PI / 6.0);
    const GripPoint start = grip_copy(grip_points(db, id), GripRole::Endpoint, 0);
    ASSERT_EQ(start.role, GripRole::Endpoint);
    ASSERT_EQ(db.stretch_grip(id, start, {3.0 + 10.0 * c30, 1.0 + 10.0 * s30}), StretchResult::Ok);
    ASSERT_NEAR(db.get_entity(id)->start_angle(), PI / 6.0, 1e-9);
    ASSERT_NEAR(db.get_entity(id)->end_angle(), PI * 0.5, 1e-9);
    ASSERT_NEAR(db.get_entity(id)->radius(), 10.0, 1e-9);

    const GripPoint mid = grip_copy(grip_points(db, id), GripRole::Midpoint, 0);
    ASSERT_EQ(mid.role, GripRole::Midpoint);
    ASSERT_EQ(db.stretch_grip(id, mid, {9.0, 1.0}), StretchResult::Ok);
    ASSERT_NEAR(db.get_entity(id)->radius(), 6.0, 1e-9);
    ASSERT_NEAR(db.get_entity(id)->start_angle(), PI / 6.0, 1e-9);
    ASSERT_NEAR(db.get_entity(id)->center_pt().y, 1.0, 1e-9);

    ASSERT_EQ(db.stretch_grip(id, mid, {3.0, 1.0}), StretchResult::DegenerateShape);
    ASSERT_NEAR(db.get_entity(id)->radius(), 6.0, 1e-9);
    ASSERT_NEAR(db.get_entity(id)->start_angle(), PI / 6.0, 1e-9);
    return true;
}

TEST_CASE(Grip_EllipseCenterAndMajorSetTheAxes) {
    CadDatabase db;
    const uint64_t id = db.add_ellipse({0.0, 0.0}, {4.0, 0.0}, 0.5);
    ASSERT_TRUE(id > 0);
    const GripPoint center = grip_copy(grip_points(db, id), GripRole::Center, 0);
    ASSERT_EQ(center.role, GripRole::Center);
    ASSERT_EQ(db.stretch_grip(id, center, {1.0, 2.0}), StretchResult::Ok);
    ASSERT_NEAR(db.get_entity(id)->center_pt().x, 1.0, 1e-9);
    ASSERT_NEAR(db.get_entity(id)->center_pt().y, 2.0, 1e-9);
    ASSERT_NEAR(db.get_entity(id)->major_axis().x, 4.0, 1e-9);
    ASSERT_NEAR(db.get_entity(id)->axis_ratio(), 0.5, 1e-9);

    const GripPoint major = grip_copy(grip_points(db, id), GripRole::Quadrant, 0);
    ASSERT_EQ(major.role, GripRole::Quadrant);
    ASSERT_EQ(db.stretch_grip(id, major, {1.0, 5.0}), StretchResult::Ok);
    ASSERT_NEAR(db.get_entity(id)->major_axis().x, 0.0, 1e-9);
    ASSERT_NEAR(db.get_entity(id)->major_axis().y, 3.0, 1e-9);
    ASSERT_NEAR(db.get_entity(id)->axis_ratio(), 0.5, 1e-9);
    ASSERT_NEAR(db.get_entity(id)->center_pt().x, 1.0, 1e-9);

    ASSERT_EQ(db.stretch_grip(id, major, {1.0, 2.0}), StretchResult::DegenerateShape);
    ASSERT_NEAR(db.get_entity(id)->major_axis().y, 3.0, 1e-9);
    ASSERT_NEAR(db.get_entity(id)->axis_ratio(), 0.5, 1e-9);
    return true;
}

TEST_CASE(Grip_DimensionAnchorSetsTheMeasuredLength) {
    CadDatabase db;
    const uint64_t id = db.add_dimension({0.0, 0.0}, {10.0, 0.0}, {5.0, 2.0});
    ASSERT_TRUE(id > 0);
    CadEntity stored = *db.get_entity(id);
    stored.text_is_auto() = true;
    stored.dim_precision() = 0;
    ASSERT_TRUE(db.update_entity(stored));

    const GripPoint far = grip_copy(grip_points(db, id), GripRole::DimensionAnchor, 1);
    ASSERT_EQ(far.role, GripRole::DimensionAnchor);
    ASSERT_EQ(db.stretch_grip(id, far, {6.0, 0.0}), StretchResult::Ok);
    const CadEntity* dim = db.get_entity(id);
    ASSERT_TRUE(dim != nullptr);
    ASSERT_NEAR(dim->origin1().x, 0.0, 1e-9);
    ASSERT_NEAR(dim->origin2().x, 6.0, 1e-9);
    ASSERT_NEAR(dim->origin2().y, 0.0, 1e-9);
    ASSERT_NEAR(dim->dim_p2().x, 6.0, 1e-9);
    ASSERT_NEAR(dim->measured_value(), 6.0, 1e-9);
    ASSERT_EQ(dim->text_override(), std::string{"6"});
    ASSERT_NEAR(dim->text_pt()->y, 2.0, 1e-9);

    ASSERT_EQ(db.stretch_grip(id, far, {0.0, 0.0}), StretchResult::DegenerateShape);
    ASSERT_NEAR(db.get_entity(id)->measured_value(), 6.0, 1e-9);
    ASSERT_NEAR(db.get_entity(id)->origin2().x, 6.0, 1e-9);
    return true;
}

TEST_CASE(Grip_OrdinateAnchorSetsTheFeatureAndTheText) {
    CadDatabase db;
    const uint64_t id = db.add_dimension({0.0, 0.0}, {10.0, 0.0}, {5.0, 2.0}, "", DimensionType::Ordinate);
    ASSERT_TRUE(id > 0);
    const GripPoint feature = grip_copy(grip_points(db, id), GripRole::DimensionAnchor, 0);
    ASSERT_EQ(feature.role, GripRole::DimensionAnchor);
    ASSERT_EQ(db.stretch_grip(id, feature, {2.0, 5.0}), StretchResult::Ok);
    const CadEntity* dim = db.get_entity(id);
    ASSERT_TRUE(dim != nullptr);
    ASSERT_NEAR(dim->origin1().x, 2.0, 1e-9);
    ASSERT_NEAR(dim->origin1().y, 5.0, 1e-9);
    ASSERT_NEAR(dim->dim_p1().y, 5.0, 1e-9);
    ASSERT_NEAR(dim->origin2().x, 10.0, 1e-9);
    ASSERT_NEAR(dim->measured_value(), 5.0, 1e-9);
    ASSERT_NEAR(dim->text_pt()->x, 5.0, 1e-9);

    const GripPoint leader = grip_copy(grip_points(db, id), GripRole::DimensionAnchor, 1);
    ASSERT_EQ(db.stretch_grip(id, leader, {3.0, 7.0}), StretchResult::Ok);
    const CadEntity* moved = db.get_entity(id);
    ASSERT_TRUE(moved != nullptr);
    ASSERT_NEAR(moved->origin2().x, 3.0, 1e-9);
    ASSERT_NEAR(moved->origin2().y, 7.0, 1e-9);
    ASSERT_NEAR(moved->dim_p2().y, 7.0, 1e-9);
    ASSERT_NEAR(moved->text_pt()->x, 3.0, 1e-9);
    ASSERT_NEAR(moved->text_pt()->y, 7.0, 1e-9);
    ASSERT_NEAR(moved->measured_value(), 5.0, 1e-9);
    ASSERT_NEAR(moved->origin1().y, 5.0, 1e-9);
    return true;
}

TEST_CASE(Grip_AMissingEntityAndAPastVertexStayPut) {
    CadDatabase db;
    GripPoint anywhere;
    anywhere.role = GripRole::Endpoint;
    anywhere.sub_index = 0;
    ASSERT_EQ(db.stretch_grip(99, anywhere, {1.0, 0.0}), StretchResult::NoEntity);
    ASSERT_EQ(db.last_error(), KernelError::UnknownEntity);
    ASSERT_TRUE(grip_points(db, 99).empty());

    const uint64_t poly = db.add_polyline({{0.0, 0.0}, {4.0, 0.0}, {4.0, 3.0}});
    ASSERT_TRUE(poly > 0);
    GripPoint past;
    past.role = GripRole::Endpoint;
    past.entity_id = poly;
    past.sub_index = 5;
    ASSERT_EQ(db.stretch_grip(poly, past, {1.0, 1.0}), StretchResult::InvalidGrip);
    ASSERT_NEAR(db.get_entity(poly)->points()[0].x, 0.0, 1e-9);
    ASSERT_NEAR(db.get_entity(poly)->points()[2].y, 3.0, 1e-9);

    const uint64_t circle = db.add_circle({0.0, 0.0}, 5.0);
    ASSERT_TRUE(circle > 0);
    GripPoint letter;
    letter.role = GripRole::TextInsertion;
    letter.entity_id = circle;
    ASSERT_EQ(db.stretch_grip(circle, letter, {1.0, 1.0}), StretchResult::InvalidGrip);
    ASSERT_NEAR(db.get_entity(circle)->center_pt().x, 0.0, 1e-9);
    ASSERT_NEAR(db.get_entity(circle)->radius(), 5.0, 1e-9);
    return true;
}

TEST_CASE(Grip_ABadIndexLeavesTheLineTheArcAndTheLeader) {
    CadDatabase db;
    const uint64_t line = db.add_line({0.0, 0.0}, {10.0, 0.0});
    ASSERT_TRUE(line > 0);
    GripPoint end;
    end.role = GripRole::Endpoint;
    end.entity_id = line;
    end.sub_index = 2;
    ASSERT_EQ(db.stretch_grip(line, end, {3.0, 1.0}), StretchResult::InvalidGrip);
    ASSERT_NEAR(db.get_entity(line)->end_pt().x, 10.0, 1e-9);

    const uint64_t arc = db.add_arc({0.0, 0.0}, 10.0, 0.0, PI * 0.5);
    ASSERT_TRUE(arc > 0);
    GripPoint arc_end = end;
    arc_end.entity_id = arc;
    ASSERT_EQ(db.stretch_grip(arc, arc_end, {0.0, 10.0}), StretchResult::InvalidGrip);
    ASSERT_NEAR(db.get_entity(arc)->start_angle(), 0.0, 1e-9);
    ASSERT_NEAR(db.get_entity(arc)->end_angle(), PI * 0.5, 1e-9);
    ASSERT_NEAR(db.get_entity(arc)->radius(), 10.0, 1e-9);

    const uint64_t poly = db.add_polyline({{0.0, 0.0}, {4.0, 0.0}, {4.0, 3.0}});
    ASSERT_TRUE(poly > 0);
    GripPoint mid;
    mid.role = GripRole::Midpoint;
    mid.entity_id = poly;
    mid.sub_index = 5;
    ASSERT_EQ(db.stretch_grip(poly, mid, {1.0, 1.0}), StretchResult::InvalidGrip);
    ASSERT_NEAR(db.get_entity(poly)->points()[2].y, 3.0, 1e-9);

    const uint64_t dim = db.add_dimension({0.0, 0.0}, {10.0, 0.0}, {5.0, 2.0});
    ASSERT_TRUE(dim > 0);
    GripPoint anchor;
    anchor.role = GripRole::DimensionAnchor;
    anchor.entity_id = dim;
    anchor.sub_index = 2;
    ASSERT_EQ(db.stretch_grip(dim, anchor, {6.0, 0.0}), StretchResult::InvalidGrip);
    ASSERT_NEAR(db.get_entity(dim)->origin2().x, 10.0, 1e-9);
    ASSERT_NEAR(db.get_entity(dim)->text_pt()->x, 5.0, 1e-9);

    const uint64_t led = db.add_leader({{0.0, 0.0}, {4.0, 0.0}}, {{4.0, 2.0}}, "n");
    ASSERT_TRUE(led > 0);
    GripPoint tip;
    tip.role = GripRole::Endpoint;
    tip.entity_id = led;
    tip.sub_index = 3;
    ASSERT_EQ(db.stretch_grip(led, tip, {1.0, 1.0}), StretchResult::InvalidGrip);
    ASSERT_NEAR(db.get_entity(led)->points()[1].x, 4.0, 1e-9);
    ASSERT_NEAR(db.get_entity(led)->leader_tips()[0].y, 2.0, 1e-9);

    HatchKernel hk;
    PolygonWithHoles loop;
    loop.outer.vertices = {{0.0, 0.0}, {3.0, 0.0}, {0.0, 3.0}};
    hk.boundary_loops.push_back(loop);
    const uint64_t fill = db.add_hatch_baked(hk);
    ASSERT_TRUE(fill > 0);
    GripPoint vertex;
    vertex.role = GripRole::Endpoint;
    vertex.entity_id = fill;
    vertex.sub_index = 5;
    ASSERT_EQ(db.stretch_grip(fill, vertex, {1.0, 1.0}), StretchResult::InvalidGrip);
    ASSERT_NEAR(db.get_entity(fill)->hatch().boundary_loops[0].outer.vertices[2].y, 3.0, 1e-9);
    return true;
}

TEST_CASE(Grip_AnArcMidpointOnTheCenterStaysAndTheOtherMinorSetsTheRatio) {
    CadDatabase db;
    const uint64_t arc = db.add_arc({0.0, 0.0}, 10.0, 0.0, PI * 0.5);
    ASSERT_TRUE(arc > 0);
    const GripPoint mid = grip_copy(grip_points(db, arc), GripRole::Midpoint, 0);
    ASSERT_EQ(mid.role, GripRole::Midpoint);
    ASSERT_EQ(db.stretch_grip(arc, mid, {0.0, 0.0}), StretchResult::DegenerateShape);
    ASSERT_NEAR(db.get_entity(arc)->radius(), 10.0, 1e-9);
    ASSERT_NEAR(db.get_entity(arc)->start_angle(), 0.0, 1e-9);
    ASSERT_NEAR(db.get_entity(arc)->end_angle(), PI * 0.5, 1e-9);

    // Dragging an Arc Endpoint onto the center hits Grip.cpp's degenerate-radius
    // guard and leaves the stored arc untouched; non-finite new_pos is rejected
    // upfront at the stretch_grip entry gate with InvalidGrip.
    const GripPoint start_ep = grip_copy(grip_points(db, arc), GripRole::Endpoint, 0);
    ASSERT_EQ(start_ep.role, GripRole::Endpoint);
    ASSERT_EQ(db.stretch_grip(arc, start_ep, {0.0, 0.0}), StretchResult::DegenerateShape);
    ASSERT_NEAR(db.get_entity(arc)->radius(), 10.0, 1e-9);
    ASSERT_NEAR(db.get_entity(arc)->start_angle(), 0.0, 1e-9);
    ASSERT_NEAR(db.get_entity(arc)->end_angle(), PI * 0.5, 1e-9);

    const double qnan = std::numeric_limits<double>::quiet_NaN();
    ASSERT_EQ(db.stretch_grip(arc, start_ep, {qnan, 0.0}), StretchResult::InvalidGrip);
    ASSERT_NEAR(db.get_entity(arc)->radius(), 10.0, 1e-9);

    const uint64_t ellipse = db.add_ellipse({0.0, 0.0}, {4.0, 0.0}, 0.5);
    ASSERT_TRUE(ellipse > 0);
    const GripPoint minor = grip_copy(grip_points(db, ellipse), GripRole::Quadrant, 3);
    ASSERT_EQ(minor.role, GripRole::Quadrant);
    ASSERT_EQ(minor.sub_index, 3u);
    ASSERT_EQ(db.stretch_grip(ellipse, minor, {0.0, -1.0}), StretchResult::Ok);
    ASSERT_NEAR(db.get_entity(ellipse)->axis_ratio(), 0.25, 1e-9);
    ASSERT_NEAR(db.get_entity(ellipse)->major_axis().x, 4.0, 1e-9);
    ASSERT_EQ(db.stretch_grip(ellipse, minor, {0.0, 0.0}), StretchResult::DegenerateShape);
    ASSERT_NEAR(db.get_entity(ellipse)->axis_ratio(), 0.25, 1e-9);
    return true;
}

TEST_CASE(Grip_ARoleTheEntityDoesNotHaveLeavesIt) {
    const auto wrong = [](GripRole role, uint32_t sub) {
        GripPoint grip;
        grip.role = role;
        grip.sub_index = sub;
        return grip;
    };
    CadDatabase db;
    const uint64_t chain = db.add_polyline({{0.0, 0.0}, {10.0, 0.0}, {10.0, 5.0}});
    ASSERT_TRUE(chain > 0);
    ASSERT_EQ(db.stretch_grip(chain, wrong(GripRole::Center, 0), {1.0, 1.0}), StretchResult::InvalidGrip);
    ASSERT_EQ(db.get_entity(chain)->points().size(), std::size_t{3});
    ASSERT_NEAR(db.get_entity(chain)->points()[2].y, 5.0, 1e-9);

    const uint64_t arc = db.add_arc({0.0, 0.0}, 10.0, 0.0, PI * 0.5);
    ASSERT_TRUE(arc > 0);
    ASSERT_EQ(db.stretch_grip(arc, wrong(GripRole::Quadrant, 0), {6.0, 0.0}), StretchResult::InvalidGrip);
    ASSERT_NEAR(db.get_entity(arc)->radius(), 10.0, 1e-9);
    ASSERT_NEAR(db.get_entity(arc)->end_angle(), PI * 0.5, 1e-9);

    const uint64_t ellipse = db.add_ellipse({0.0, 0.0}, {4.0, 0.0}, 0.5);
    ASSERT_TRUE(ellipse > 0);
    ASSERT_EQ(db.stretch_grip(ellipse, wrong(GripRole::Endpoint, 0), {1.0, 1.0}), StretchResult::InvalidGrip);
    ASSERT_EQ(db.stretch_grip(ellipse, wrong(GripRole::Quadrant, 4), {1.0, 1.0}), StretchResult::InvalidGrip);
    ASSERT_NEAR(db.get_entity(ellipse)->major_axis().x, 4.0, 1e-9);
    ASSERT_NEAR(db.get_entity(ellipse)->axis_ratio(), 0.5, 1e-9);

    const uint64_t letter = db.add_text({3.0, 4.0}, "A", 1.0);
    ASSERT_TRUE(letter > 0);
    ASSERT_EQ(db.stretch_grip(letter, wrong(GripRole::Endpoint, 0), {1.0, 1.0}), StretchResult::InvalidGrip);
    ASSERT_NEAR(db.get_entity(letter)->insert_pt().x, 3.0, 1e-9);
    ASSERT_NEAR(db.get_entity(letter)->insert_pt().y, 4.0, 1e-9);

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
    ASSERT_EQ(db.stretch_grip(placed, wrong(GripRole::Endpoint, 0), {9.0, 9.0}), StretchResult::InvalidGrip);
    ASSERT_NEAR(db.get_entity(placed)->insert_pt().x, 2.0, 1e-9);
    ASSERT_NEAR(db.get_entity(placed)->insert_pt().y, 3.0, 1e-9);

    const uint64_t dim = db.add_dimension({0.0, 0.0}, {10.0, 0.0}, {5.0, 2.0});
    ASSERT_TRUE(dim > 0);
    ASSERT_EQ(db.stretch_grip(dim, wrong(GripRole::Midpoint, 0), {1.0, 1.0}), StretchResult::InvalidGrip);
    ASSERT_NEAR(db.get_entity(dim)->origin1().x, 0.0, 1e-9);
    ASSERT_NEAR(db.get_entity(dim)->origin2().x, 10.0, 1e-9);

    const uint64_t led = db.add_leader({{0.0, 0.0}, {4.0, 0.0}}, {{4.0, 2.0}}, "n");
    ASSERT_TRUE(led > 0);
    ASSERT_EQ(db.stretch_grip(led, wrong(GripRole::Endpoint, 0), {1.0, 1.0}), StretchResult::Ok);
    ASSERT_NEAR(db.get_entity(led)->points()[0].x, 1.0, 1e-9);
    ASSERT_NEAR(db.get_entity(led)->points()[0].y, 1.0, 1e-9);
    ASSERT_NEAR(db.get_entity(led)->points()[1].x, 4.0, 1e-9);
    ASSERT_NEAR(db.get_entity(led)->leader_tips()[0].y, 2.0, 1e-9);

    HatchKernel hk;
    PolygonWithHoles loop;
    loop.outer.vertices = {{0.0, 0.0}, {3.0, 0.0}, {0.0, 3.0}};
    hk.boundary_loops.push_back(loop);
    const uint64_t fill = db.add_hatch_baked(hk);
    ASSERT_TRUE(fill > 0);
    ASSERT_EQ(db.stretch_grip(fill, wrong(GripRole::Center, 0), {1.0, 1.0}), StretchResult::InvalidGrip);
    ASSERT_NEAR(db.get_entity(fill)->hatch().boundary_loops[0].outer.vertices[2].y, 3.0, 1e-9);
    return true;
}

TEST_CASE(Grip_EllipseMinorRatioBelowGeometricEpsNotClampedUp) {
    // Major axis length 4.0, minor grip dragged to distance 2e-6 (> GEOMETRIC_EPS):
    // ratio = 2e-6 / 4.0 = 5e-7 must be stored directly rather than clamped up to 1e-6.
    CadDatabase db;
    const uint64_t ellipse = db.add_ellipse({0.0, 0.0}, {4.0, 0.0}, 0.5);
    ASSERT_TRUE(ellipse > 0);
    const GripPoint minor = grip_copy(grip_points(db, ellipse), GripRole::Quadrant, 2);
    ASSERT_EQ(minor.role, GripRole::Quadrant);
    ASSERT_EQ(db.stretch_grip(ellipse, minor, {0.0, 2e-6}), StretchResult::Ok);
    ASSERT_NEAR(db.get_entity(ellipse)->axis_ratio(), 5e-7, 1e-12);
    return true;
}
