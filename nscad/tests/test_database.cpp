#include "test_framework.h"
#include "kernel.h"
#include <limits>

using namespace nscad::kernel;

TEST_CASE(CadDatabase_EntityManagementAndLayers) {
    CadDatabase db;
    ASSERT_TRUE(db.empty());
    ASSERT_EQ(db.size(), std::size_t{0});

    db.add_layer(CadLayer{"L_GEOMETRY"});
    db.add_layer(CadLayer{"L_ANNOTATION"});
    db.add_layer(CadLayer{"L_DIMENSION"});

    uint64_t l1 = db.add_polyline({{0.0, 0.0}, {100.0, 0.0}, {100.0, 50.0}, {0.0, 50.0}}, true, "L_GEOMETRY");
    uint64_t t1 = db.add_text({50.0, 25.0}, "P-101", 3.5, 0.0,
                              TextHAlign::Left, TextVAlign::Baseline,
                              "L_ANNOTATION", 0x00FF00);
    uint64_t d1 = db.add_dimension({0.0, 0.0}, {100.0, 0.0}, {50.0, -5.0}, "100.00 m",
                                   DimensionType::Aligned, "L_DIMENSION", 0x0000FF);

    ASSERT_EQ(db.size(), std::size_t{3});
    ASSERT_FALSE(db.empty());
    ASSERT_EQ(l1, 1UL);
    ASSERT_EQ(t1, 2UL);
    ASSERT_EQ(d1, 3UL);

    auto polygon_ids = db.find_by_layer("L_GEOMETRY");
    ASSERT_EQ(polygon_ids.size(), std::size_t{1});
    const auto* poly_ent = db.get_entity(polygon_ids[0]);
    ASSERT_TRUE(poly_ent != nullptr);
    ASSERT_TRUE(poly_ent->is_closed());
    ASSERT_TRUE(poly_ent->type() == EntityType::Polyline);

    auto label_ids = db.find_by_layer("L_ANNOTATION");
    ASSERT_EQ(label_ids.size(), std::size_t{1});
    const auto* label_ent = db.get_entity(label_ids[0]);
    ASSERT_TRUE(label_ent != nullptr);
    ASSERT_EQ(label_ent->text_value(), "P-101");

    const auto* dim_ent = db.get_entity(d1);
    ASSERT_TRUE(dim_ent != nullptr);
    ASSERT_NEAR(dim_ent->measured_value(), 100.0, 1e-9);
    ASSERT_TRUE(db.get_entity(9999UL) == nullptr);

    Bounds2D total_bounds = db.bounds();
    ASSERT_FALSE(total_bounds.is_empty());
    ASSERT_TRUE(total_bounds.min_pt.x <= 0.0);
    ASSERT_TRUE(total_bounds.max_pt.x >= 100.0);

    db.clear();
    ASSERT_TRUE(db.empty());
    ASSERT_EQ(db.size(), std::size_t{0});

    return true;
}

TEST_CASE(CadDatabase_CircleAndArcBounds) {
    CadDatabase db;
    db.add_layer(CadLayer{"L_ANNOTATION"});
    db.add_circle({50.0, 50.0}, 20.0, "L_ANNOTATION");

    Bounds2D b = db.bounds();
    ASSERT_NEAR(b.min_pt.x, 30.0, 1e-9);
    ASSERT_NEAR(b.min_pt.y, 30.0, 1e-9);
    ASSERT_NEAR(b.max_pt.x, 70.0, 1e-9);
    ASSERT_NEAR(b.max_pt.y, 70.0, 1e-9);
    ASSERT_NEAR(b.width(), 40.0, 1e-9);
    ASSERT_NEAR(b.height(), 40.0, 1e-9);

    return true;
}

TEST_CASE(CadDatabase_CadLayerTableAndByLayerResolution) {
    CadDatabase db;
    ASSERT_EQ(db.layers().size(), std::size_t{1});
    ASSERT_EQ(db.layers()[0].name, LAYER_DEFAULT);
    ASSERT_TRUE(db.get_layer("L_NONEXISTENT") == nullptr);

    CadLayer custom_layer{"TEST_LAYER", 0xFF0000u, 0.70, "PHANTOM", true, false};
    db.add_layer(custom_layer);
    ASSERT_EQ(db.layers().size(), std::size_t{2});

    const auto* prop_layer = db.get_layer("TEST_LAYER");
    ASSERT_TRUE(prop_layer != nullptr);
    ASSERT_TRUE(std::string{prop_layer->name} == "TEST_LAYER");
    ASSERT_EQ(prop_layer->color_rgb, 0xFF0000u);
    ASSERT_NEAR(prop_layer->line_weight, 0.70, 1e-6);
    ASSERT_EQ(prop_layer->line_type, "PHANTOM");

    uint64_t poly_id = db.add_polyline({{0.0, 0.0}, {30.0, 0.0}, {30.0, 40.0}, {0.0, 40.0}}, true, "TEST_LAYER");
    const auto* poly_opt = db.get_entity(poly_id);
    ASSERT_TRUE(poly_opt != nullptr);
    ASSERT_TRUE(poly_opt->is_closed());

    ASSERT_EQ(db.resolve_color(*poly_opt), 0xFF0000u);
    ASSERT_NEAR(db.resolve_line_weight(*poly_opt), 0.70, 1e-6);
    ASSERT_EQ(db.resolve_line_type(*poly_opt), "PHANTOM");

    CadEntity custom_ent;
    custom_ent.layer = "TEST_LAYER";
    custom_ent.color_rgb = 0xFF0000;
    custom_ent.line_weight = 0.70;
    ASSERT_EQ(db.resolve_color(custom_ent), 0xFF0000);
    ASSERT_NEAR(db.resolve_line_weight(custom_ent), 0.70, 1e-6);

    return true;
}

// ============================================================================
// Validation & error reporting (exception-free policy)
// ============================================================================
TEST_CASE(Validation_RejectsInvalidGeometry) {
    CadDatabase db;

    ASSERT_EQ(db.add_circle({10.0, 10.0}, -5.0), 0UL);
    ASSERT_TRUE(db.last_error() == KernelError::InvalidRadius);
    ASSERT_EQ(db.add_circle({10.0, 10.0}, 0.0), 0UL);
    ASSERT_TRUE(db.last_error() == KernelError::InvalidRadius);

    ASSERT_EQ(db.add_line({std::nan(""), 0.0}, {10.0, 0.0}), 0UL);
    ASSERT_TRUE(db.last_error() == KernelError::InvalidCoordinates);
    ASSERT_EQ(db.add_line({0.0, 0.0}, {std::numeric_limits<double>::infinity(), 5.0}), 0UL);
    ASSERT_TRUE(db.last_error() == KernelError::InvalidCoordinates);

    ASSERT_EQ(db.add_line({0.0, 0.0}, {1.5e8, 0.0}), 0UL);
    ASSERT_TRUE(db.last_error() == KernelError::CoordinateOutOfRange);

    ASSERT_EQ(db.add_polyline({{0.0, 0.0}}, true), 0UL);
    ASSERT_TRUE(db.last_error() == KernelError::DegeneratePolyline);

    ASSERT_EQ(db.add_arc({0.0, 0.0}, 5.0, 0.0, 0.0), 0UL);
    ASSERT_TRUE(db.last_error() == KernelError::DegenerateArc);
    ASSERT_EQ(db.add_arc({0.0, 0.0}, 5.0, 0.0, TWO_PI), 0UL);
    ASSERT_TRUE(db.last_error() == KernelError::DegenerateArc);

    ASSERT_EQ(db.add_text({0.0, 0.0}, "X", 0.0), 0UL);
    ASSERT_TRUE(db.last_error() == KernelError::InvalidTextHeight);
    ASSERT_EQ(db.add_text({0.0, 0.0}, "X", -1.0), 0UL);
    ASSERT_TRUE(db.last_error() == KernelError::InvalidTextHeight);

    ASSERT_EQ(db.add_dimension({5.0, 5.0}, {5.0, 5.0}, {5.0, 8.0}), 0UL);
    ASSERT_TRUE(db.last_error() == KernelError::DegenerateDimension);

    CadLayer bad_layer;
    bad_layer.name.clear();
    db.add_layer(bad_layer);
    ASSERT_TRUE(db.last_error() == KernelError::EmptyLayerName);

    ASSERT_EQ(db.size(), std::size_t{0});
    ASSERT_TRUE(db.empty());

    ASSERT_TRUE(db.add_line({0.0, 0.0}, {10.0, 0.0}) != 0);
    ASSERT_TRUE(db.last_error() == KernelError::None);

    return true;
}

TEST_CASE(Validation_DuplicateEntityIdRejected) {
    CadDatabase db;
    ASSERT_TRUE(db.add_line({0.0, 0.0}, {10.0, 0.0}) == 1UL);

    CadEntity ent;
    ent.become(EntityType::Line);
    ent.id = 1;
    ent.start_pt() = {0.0, 0.0};
    ent.end_pt() = {5.0, 5.0};
    ASSERT_EQ(db.add_entity(std::move(ent)), 0UL);
    ASSERT_TRUE(db.last_error() == KernelError::DuplicateEntityId);
    ASSERT_EQ(db.size(), std::size_t{1});

    CadEntity ent2;
    ent2.become(EntityType::Line);
    ent2.id = 100;
    ent2.start_pt() = {0.0, 0.0};
    ent2.end_pt() = {1.0, 1.0};
    ASSERT_EQ(db.add_entity(std::move(ent2)), 100UL);

    uint64_t next = db.add_line({0.0, 0.0}, {2.0, 2.0});
    ASSERT_EQ(next, 101UL);

    return true;
}

TEST_CASE(CadDatabase_IdsNeverReusedAfterClear) {
    CadDatabase db;
    ASSERT_EQ(db.add_line({0.0, 0.0}, {1.0, 0.0}), 1UL);
    ASSERT_EQ(db.add_line({0.0, 0.0}, {2.0, 0.0}), 2UL);

    db.clear();
    ASSERT_TRUE(db.empty());
    ASSERT_EQ(db.layers().size(), std::size_t{1});

    ASSERT_EQ(db.add_line({0.0, 0.0}, {3.0, 0.0}), 3UL);
    ASSERT_TRUE(db.get_entity(1UL) == nullptr);
    ASSERT_TRUE(db.get_entity(2UL) == nullptr);
    ASSERT_TRUE(db.get_entity(3UL) != nullptr);

    return true;
}

// ============================================================================
// Bounds correctness fixes
// ============================================================================
TEST_CASE(CadEntity_ArcBoundsFullCircleDefensive) {
    // A zero-span arc must NOT collapse to a single point: bounds resolve
    // as a full circle (center +/- radius on both axes).
    CadEntity ent;
    ent.become(EntityType::Arc);
    ent.center_pt() = {50.0, 50.0};
    ent.radius() = 10.0;
    ent.start_angle() = 0.0;
    ent.end_angle() = 0.0;

    Bounds2D b = ent.bounds();
    ASSERT_NEAR(b.min_pt.x, 40.0, 1e-9);
    ASSERT_NEAR(b.min_pt.y, 40.0, 1e-9);
    ASSERT_NEAR(b.max_pt.x, 60.0, 1e-9);
    ASSERT_NEAR(b.max_pt.y, 60.0, 1e-9);

    return true;
}

TEST_CASE(CadEntity_ArcBoundsQuarterArcCardinals) {
    // 0 deg -> 90 deg arc: bounds = (0,0) to (10,10) via swept cardinals
    CadEntity ent;
    ent.become(EntityType::Arc);
    ent.center_pt() = {0.0, 0.0};
    ent.radius() = 10.0;
    ent.start_angle() = 0.0;
    ent.end_angle() = Geometry::deg_to_rad(90.0);

    Bounds2D b = ent.bounds();
    ASSERT_NEAR(b.min_pt.x, 0.0, 1e-9);
    ASSERT_NEAR(b.min_pt.y, 0.0, 1e-9);
    ASSERT_NEAR(b.max_pt.x, 10.0, 1e-9);
    ASSERT_NEAR(b.max_pt.y, 10.0, 1e-9);

    return true;
}

TEST_CASE(CadEntity_TextBoundsRotatedCorners) {
    // Rotated text: ALL 4 corners of the estimated text box must be covered.
    CadEntity ent;
    ent.become(EntityType::Text);
    ent.insert_pt() = {0.0, 0.0};
    ent.text_value() = "ABCD";   // est width = 4 * 2.0 * 0.6 = 4.8
    ent.text_height() = 2.0;
    ent.rotation_rad() = Geometry::deg_to_rad(45.0);

    const double w = 4.8;
    const double h = 2.0;
    const double c = std::cos(Geometry::deg_to_rad(45.0));
    const double s = std::sin(Geometry::deg_to_rad(45.0));
    const Point2D corner_a{0.0, 0.0};
    const Point2D corner_b{w * c, w * s};
    const Point2D corner_c{-h * s, h * c};
    const Point2D corner_d{w * c - h * s, w * s + h * c};

    Bounds2D b = ent.bounds();
    ASSERT_TRUE(b.contains(corner_a));
    ASSERT_TRUE(b.contains(corner_b));
    ASSERT_TRUE(b.contains(corner_c));
    ASSERT_TRUE(b.contains(corner_d));

    // The up-direction corner extends left of x=0 - the old 2-corner
    // version never covered this region.
    ASSERT_TRUE(b.min_pt.x <= -h * s + 1e-9);

    return true;
}

// ============================================================================
// Text alignment
// ============================================================================
TEST_CASE(TextAlignment_DefaultsToLeftBaseline) {
    CadDatabase db;
    const uint64_t id = db.add_text({0.0, 0.0}, "HELLO", 1.0);
    ASSERT_TRUE(id != 0);
    const auto* ent = db.get_entity(id);
    ASSERT_TRUE(ent != nullptr);
    ASSERT_TRUE(ent->text_halign() == TextHAlign::Left);
    ASSERT_TRUE(ent->text_valign() == TextVAlign::Baseline);
    return true;
}

TEST_CASE(TextAlignment_ExplicitCenterMiddleResolves) {
    CadDatabase db;
    const uint64_t id = db.add_text({5.0, 5.0}, "WORLD", 1.5, 0.0,
                                    TextHAlign::Center, TextVAlign::Middle);
    ASSERT_TRUE(id != 0);
    const auto* ent = db.get_entity(id);
    ASSERT_TRUE(ent != nullptr);
    ASSERT_TRUE(ent->text_halign() == TextHAlign::Center);
    ASSERT_TRUE(ent->text_valign() == TextVAlign::Middle);
    // Sanity check: text value and rotation still set correctly
    ASSERT_TRUE(ent->text_value() == "WORLD");
    ASSERT_NEAR(ent->text_height(), 1.5, 1e-9);
    return true;
}

TEST_CASE(TextAlignment_AllEnumValuesPersist) {
    CadDatabase db;
    db.add_text({0.0, 0.0}, "A", 1.0, 0.0, TextHAlign::Left,  TextVAlign::Baseline);
    db.add_text({0.0, 0.0}, "B", 1.0, 0.0, TextHAlign::Center,TextVAlign::Bottom);
    db.add_text({0.0, 0.0}, "C", 1.0, 0.0, TextHAlign::Right, TextVAlign::Middle);
    db.add_text({0.0, 0.0}, "D", 1.0, 0.0, TextHAlign::Left,  TextVAlign::Top);

    ASSERT_EQ(db.size(), std::size_t{4});
    const auto& ents = db.entities();
    ASSERT_TRUE(ents[0].text_halign() == TextHAlign::Left);
    ASSERT_TRUE(ents[0].text_valign() == TextVAlign::Baseline);
    ASSERT_TRUE(ents[1].text_halign() == TextHAlign::Center);
    ASSERT_TRUE(ents[1].text_valign() == TextVAlign::Bottom);
    ASSERT_TRUE(ents[2].text_halign() == TextHAlign::Right);
    ASSERT_TRUE(ents[2].text_valign() == TextVAlign::Middle);
    ASSERT_TRUE(ents[3].text_halign() == TextHAlign::Left);
    ASSERT_TRUE(ents[3].text_valign() == TextVAlign::Top);
    return true;
}

// ============================================================================
// Polyline solid-fill flag
// ============================================================================
TEST_CASE(PolylineFill_RequiresIsClosed) {
    // An open polyline declared as fill is a contract violation: SOLID
    // fill makes no sense on an open curve; rejected with InvalidEntityType.
    CadDatabase db;
    CadEntity open_pl;
    open_pl.become(EntityType::Polyline);
    open_pl.points() = {{0.0, 0.0}, {1.0, 0.0}};
    open_pl.is_closed() = false;
    open_pl.fill() = true;
    ASSERT_EQ(db.add_entity(std::move(open_pl)), 0UL);
    ASSERT_TRUE(db.last_error() == KernelError::InvalidEntityType);
    return true;
}

TEST_CASE(PolylineFill_ClosedAcceptsSolidFill) {
    CadDatabase db;
    CadEntity closed_pl;
    closed_pl.become(EntityType::Polyline);
    closed_pl.points() = {{0.0, 0.0}, {1.0, 0.0}, {0.5, 1.0}};
    closed_pl.is_closed() = true;
    closed_pl.fill() = true;
    ASSERT_TRUE(db.add_entity(std::move(closed_pl)) != 0);

    // Default fill (false) is the historical behavior and must still pass.
    CadEntity closed_pl_no_fill;
    closed_pl_no_fill.become(EntityType::Polyline);
    closed_pl_no_fill.points() = {{2.0, 0.0}, {3.0, 0.0}, {2.5, 1.0}};
    closed_pl_no_fill.is_closed() = true;
    closed_pl_no_fill.fill() = false;
    ASSERT_TRUE(db.add_entity(std::move(closed_pl_no_fill)) != 0);

    ASSERT_EQ(db.size(), std::size_t{2});
    return true;
}

TEST_CASE(PolylineFill_DefaultsToFalse) {
    CadDatabase db;
    const uint64_t id = db.add_polyline({{0.0, 0.0}, {1.0, 0.0}, {0.5, 1.0}}, true);
    ASSERT_TRUE(id != 0);
    const auto* ent = db.get_entity(id);
    ASSERT_TRUE(ent != nullptr);
    ASSERT_FALSE(ent->fill());  // backwards-compatible default
    return true;
}
TEST_CASE(Kernel_StartsOnlyWithZeroLayer) {
    CadDatabase db;
    // Pure generic CAD kernel invariant: blank document starts with ONLY Layer "0"
    ASSERT_EQ(db.layers().size(), std::size_t{1});
    ASSERT_EQ(db.layers()[0].name, LAYER_DEFAULT);
    ASSERT_TRUE(db.get_layer("0") != nullptr);
    ASSERT_TRUE(db.get_layer("L_NONEXISTENT_1") == nullptr);
    ASSERT_TRUE(db.get_layer("L_NONEXISTENT_2") == nullptr);
    return true;
}

TEST_CASE(CadDatabase_UpdateEntity) {
    CadDatabase db;
    const uint64_t id = db.add_line({0.0, 0.0}, {10.0, 0.0}, "0", 0xFFFFFF);
    ASSERT_TRUE(id != 0);

    const auto* original = db.get_entity(id);
    ASSERT_TRUE(original != nullptr);
    ASSERT_NEAR(original->end_pt().x, 10.0, 1e-9);

    // 1. Valid update: modify geometry and color in place
    CadEntity modified = *original;
    modified.end_pt() = {20.0, 5.0};
    modified.color_rgb = 0x00FF00;
    ASSERT_TRUE(db.update_entity(modified));

    const auto* updated = db.get_entity(id);
    ASSERT_TRUE(updated != nullptr);
    ASSERT_EQ(updated->id, id);
    ASSERT_NEAR(updated->end_pt().x, 20.0, 1e-9);
    ASSERT_NEAR(updated->end_pt().y, 5.0, 1e-9);
    ASSERT_EQ(updated->color_rgb, 0x00FF00U);

    // Bounds must reflect the updated endpoint (x max = 20, y max = 5)
    Bounds2D b = db.bounds();
    ASSERT_NEAR(b.max_pt.x, 20.0, 1e-9);
    ASSERT_NEAR(b.max_pt.y, 5.0, 1e-9);

    // 2. Invalid update: non-existent ID
    CadEntity unknown;
    unknown.id = 99999;
    unknown.become(EntityType::Line);
    unknown.start_pt() = {0.0, 0.0};
    unknown.end_pt() = {1.0, 1.0};
    ASSERT_FALSE(db.update_entity(unknown));
    ASSERT_TRUE(db.last_error() == KernelError::UnknownEntity);

    // 3. Invalid update: NaN coordinate rejected
    CadEntity bad = *updated;
    bad.end_pt().x = std::numeric_limits<double>::quiet_NaN();
    ASSERT_FALSE(db.update_entity(bad));
    ASSERT_TRUE(db.last_error() == KernelError::InvalidCoordinates);
    return true;
}

// get_entity_mut is kernel-internal now; a stored
// entity is changed through update_entity on a copy.
TEST_CASE(CadDatabase_UpdateEntityRefreshesBounds) {
    CadDatabase db;
    const uint64_t id = db.add_circle({0.0, 0.0}, 5.0);
    ASSERT_TRUE(id != 0);
    (void)db.bounds();   // Warm the bounds cache before the edit.

    CadEntity edit = *db.get_entity(id);
    edit.radius() = 12.0;
    ASSERT_TRUE(db.update_entity(edit));

    // Bounds should reflect updated radius ([-12, 12])
    Bounds2D b = db.bounds();
    ASSERT_NEAR(b.min_pt.x, -12.0, 1e-9);
    ASSERT_NEAR(b.max_pt.x, 12.0, 1e-9);

    // Non-existent ID: nullptr on read, UnknownEntity on update
    ASSERT_TRUE(db.get_entity(9999) == nullptr);
    edit.id = 9999;
    ASSERT_FALSE(db.update_entity(edit));
    ASSERT_TRUE(db.last_error() == KernelError::UnknownEntity);
    return true;
}

TEST_CASE(CadDatabase_DeterministicDrawOrderAndRemoval) {
    CadDatabase db;
    const uint64_t a = db.add_line({0.0, 0.0}, {1.0, 0.0});
    const uint64_t b = db.add_line({2.0, 0.0}, {3.0, 0.0});
    const uint64_t c = db.add_line({4.0, 0.0}, {5.0, 0.0});

    // Initial draw order must match creation order
    const auto& ents1 = db.entities();
    ASSERT_EQ(ents1.size(), std::size_t{3});
    ASSERT_EQ(ents1[0].id, a);
    ASSERT_EQ(ents1[1].id, b);
    ASSERT_EQ(ents1[2].id, c);

    // Stable deletion: removing B must preserve relative order of [A, C]
    ASSERT_TRUE(db.remove_entity(b));
    const auto& ents2 = db.entities();
    ASSERT_EQ(ents2.size(), std::size_t{2});
    ASSERT_EQ(ents2[0].id, a);
    ASSERT_EQ(ents2[1].id, c);

    // Add D: must append to back [A, C, D]
    const uint64_t d = db.add_line({6.0, 0.0}, {7.0, 0.0});
    const auto& ents3 = db.entities();
    ASSERT_EQ(ents3.size(), std::size_t{3});
    ASSERT_EQ(ents3[0].id, a);
    ASSERT_EQ(ents3[1].id, c);
    ASSERT_EQ(ents3[2].id, d);
    return true;
}

TEST_CASE(CadDatabase_MoveDrawOrder) {
    CadDatabase db;
    const uint64_t a = db.add_line({0.0, 0.0}, {1.0, 0.0});
    const uint64_t b = db.add_line({2.0, 0.0}, {3.0, 0.0});
    const uint64_t c = db.add_line({4.0, 0.0}, {5.0, 0.0});

    // 1. Move A to front: [B, C, A]
    ASSERT_TRUE(db.move_to_front(a));
    ASSERT_EQ(db.entities()[0].id, b);
    ASSERT_EQ(db.entities()[1].id, c);
    ASSERT_EQ(db.entities()[2].id, a);

    // 2. Move A to back: [A, B, C]
    ASSERT_TRUE(db.move_to_back(a));
    ASSERT_EQ(db.entities()[0].id, a);
    ASSERT_EQ(db.entities()[1].id, b);
    ASSERT_EQ(db.entities()[2].id, c);

    // 3. Move A above B: [B, A, C]
    ASSERT_TRUE(db.move_above(a, b));
    ASSERT_EQ(db.entities()[0].id, b);
    ASSERT_EQ(db.entities()[1].id, a);
    ASSERT_EQ(db.entities()[2].id, c);

    // 4. Move C below A: [B, C, A]
    ASSERT_TRUE(db.move_below(c, a));
    ASSERT_EQ(db.entities()[0].id, b);
    ASSERT_EQ(db.entities()[1].id, c);
    ASSERT_EQ(db.entities()[2].id, a);

    // Verify entity lookups still work 100% correctly by ID
    ASSERT_TRUE(db.get_entity(a) != nullptr);
    ASSERT_TRUE(db.get_entity(b) != nullptr);
    ASSERT_TRUE(db.get_entity(c) != nullptr);
    ASSERT_EQ(db.get_entity(a)->id, a);
    ASSERT_EQ(db.get_entity(b)->id, b);
    ASSERT_EQ(db.get_entity(c)->id, c);
    return true;
}

// Moving a line above itself, or above a missing line, leaves the order.
// The three lines stay (0,0)-(10,0), then (0,2)-(10,2), then (0,4)-(10,4).
TEST_CASE(CadDatabase_MoveAboveItselfAndAMissingPartner) {
    CadDatabase db;
    const uint64_t a = db.add_line({0.0, 0.0}, {10.0, 0.0});
    const uint64_t b = db.add_line({0.0, 2.0}, {10.0, 2.0});
    const uint64_t c = db.add_line({0.0, 4.0}, {10.0, 4.0});
    ASSERT_TRUE(a > 0 && b > 0 && c > 0);

    ASSERT_TRUE(db.move_above(b, b));
    ASSERT_EQ(db.last_error(), KernelError::None);
    ASSERT_TRUE(db.move_below(b, b));
    ASSERT_EQ(db.last_error(), KernelError::None);
    ASSERT_FALSE(db.move_above(b, 999));
    ASSERT_EQ(db.last_error(), KernelError::UnknownEntity);
    ASSERT_FALSE(db.move_below(999, b));
    ASSERT_EQ(db.last_error(), KernelError::UnknownEntity);

    ASSERT_EQ(db.entities()[0].id, a);
    ASSERT_EQ(db.entities()[1].id, b);
    ASSERT_EQ(db.entities()[2].id, c);
    ASSERT_NEAR(db.get_entity(b)->start_pt().y, 2.0, 0.0);
    ASSERT_NEAR(db.get_entity(b)->end_pt().x, 10.0, 0.0);
    ASSERT_EQ(db.undo_depth(), std::size_t{0});
    return true;
}

TEST_CASE(Database_LayerIndexConsistency) {
    CadDatabase db;
    db.add_layer(CadLayer{"L_GEOMETRY", 0xFF0000, 0.5, "CONTINUOUS", true, false});
    db.add_layer(CadLayer{"L_ANNOTATION", 0x00FF00, 0.25, "CONTINUOUS", true, false});

    CadEntity e1;
    e1.become(EntityType::Line);
    e1.layer = "L_GEOMETRY";
    e1.start_pt() = {0.0, 0.0};
    e1.end_pt() = {10.0, 0.0};
    const uint64_t id1 = db.add_entity(e1);

    CadEntity e2;
    e2.become(EntityType::Line);
    e2.layer = "L_GEOMETRY";
    e2.start_pt() = {10.0, 0.0};
    e2.end_pt() = {10.0, 10.0};
    const uint64_t id2 = db.add_entity(e2);

    CadEntity e3;
    e3.become(EntityType::Line);
    e3.layer = "L_ANNOTATION";
    e3.start_pt() = {0.0, 0.0};
    e3.end_pt() = {5.0, 5.0};
    const uint64_t id3 = db.add_entity(e3);

    auto geom_ids = db.find_by_layer("L_GEOMETRY");
    ASSERT_EQ(geom_ids.size(), std::size_t{2});
    ASSERT_EQ(geom_ids[0], id1);
    ASSERT_EQ(geom_ids[1], id2);

    auto annot_ids = db.find_by_layer("L_ANNOTATION");
    ASSERT_EQ(annot_ids.size(), std::size_t{1});
    ASSERT_EQ(annot_ids[0], id3);

    auto none_ids = db.find_by_layer("L_NONEXISTENT");
    ASSERT_TRUE(none_ids.empty());

    // Remove id1 and verify layer index reflects the change
    ASSERT_TRUE(db.remove_entity(id1));
    geom_ids = db.find_by_layer("L_GEOMETRY");
    ASSERT_EQ(geom_ids.size(), std::size_t{1});
    ASSERT_EQ(geom_ids[0], id2);

    // Clear database and verify empty
    db.clear();
    ASSERT_TRUE(db.find_by_layer("L_GEOMETRY").empty());
    ASSERT_TRUE(db.find_by_layer("L_ANNOTATION").empty());
    return true;
}

TEST_CASE(Database_LayerIndexO1Lookup) {
    CadDatabase db;
    constexpr int NUM_LAYERS = 10;
    constexpr int ENTITIES_PER_LAYER = 50;

    for (int l = 0; l < NUM_LAYERS; ++l) {
        const std::string layer_name = "L_" + std::to_string(l);
        db.add_layer(CadLayer{layer_name});
        for (int i = 0; i < ENTITIES_PER_LAYER; ++i) {
            CadEntity ent;
            ent.become(EntityType::Line);
            ent.layer = layer_name;
            ent.start_pt() = {static_cast<double>(i), static_cast<double>(l)};
            ent.end_pt() = {static_cast<double>(i + 1), static_cast<double>(l)};
            db.add_entity(ent);
        }
    }

    // Repeated fast lookups across all layers
    for (int iter = 0; iter < 100; ++iter) {
        const int l = iter % NUM_LAYERS;
        const std::string layer_name = "L_" + std::to_string(l);
        auto ids = db.find_by_layer(layer_name);
        ASSERT_EQ(ids.size(), static_cast<std::size_t>(ENTITIES_PER_LAYER));
    }
    return true;
}

TEST_CASE(Database_LayerIndexMutationViaMut) {
    CadDatabase db;
    db.add_layer(CadLayer{"L_ALPHA"});
    db.add_layer(CadLayer{"L_BETA"});
    CadEntity ent;
    ent.become(EntityType::Line);
    ent.layer = "L_ALPHA";
    ent.start_pt() = {0.0, 0.0};
    ent.end_pt() = {1.0, 1.0};
    const uint64_t id = db.add_entity(ent);

    ASSERT_EQ(db.find_by_layer("L_ALPHA").size(), std::size_t{1});
    ASSERT_TRUE(db.find_by_layer("L_BETA").empty());

    // Change the layer through update_entity
    CadEntity edit = *db.get_entity(id);
    edit.layer = "L_BETA";
    ASSERT_TRUE(db.update_entity(edit));

    // Verify index invalidation and rebuild reflect the new layer
    ASSERT_TRUE(db.find_by_layer("L_ALPHA").empty());
    auto beta_ids = db.find_by_layer("L_BETA");
    ASSERT_EQ(beta_ids.size(), std::size_t{1});
    ASSERT_EQ(beta_ids[0], id);
    return true;
}

// A drawing that already holds its limit refuses one more open polyline
// from (0, 0) to (10, 0). The count stays at one.
TEST_CASE(CadDatabase_AFullDrawingRefusesOneMorePolyline) {
    CadDatabase db;
    const uint64_t kept = db.add_line({0.0, 0.0}, {4.0, 0.0});
    ASSERT_TRUE(kept > 0);
    db.set_entity_limit(db.size());
    const uint64_t added = db.add_polyline({{0.0, 0.0}, {10.0, 0.0}}, false);
    ASSERT_EQ(added, 0UL);
    ASSERT_EQ(db.last_error(), KernelError::EntityLimitExceeded);
    ASSERT_EQ(db.size(), std::size_t{1});
    ASSERT_NEAR(db.get_entity(kept)->end_pt().x, 4.0, 0.0);
    return true;
}


