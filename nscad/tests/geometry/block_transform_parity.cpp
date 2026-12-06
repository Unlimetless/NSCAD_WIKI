// PHASE F - Block transform tests split by responsibility.
// This file: BASIC transform parity (rotation, scale, mirror, bounds).
// Owns one responsibility: verifying that the affine math produces the
// expected world-space coordinates for simple rotation/scale transforms.
//
// Related test files (split from test_block_transform.cpp):
//   - test_transform_shapes.cpp - shape-specific transforms (circle->ellipse)
//   - test_block_semantics.cpp   - block-table semantics (cycle, redefine, ...)
//   - test_block_api.cpp         - block API (validation, explode ids)
#include "test_framework.h"
#include "kernel.h"

using namespace nscad::kernel;

// Helper: a block with one line (0,0)->(10,0), base (0,0)
static CadBlock make_line_block(const std::string& name) {
    CadBlock blk;
    blk.name = name;
    blk.base_point = {0.0, 0.0};
    CadEntity line;
    line.become(EntityType::Line);
    line.start_pt() = {0.0, 0.0};
    line.end_pt() = {10.0, 0.0};
    blk.entities.push_back(line);
    return blk;
}

TEST_CASE(Block_TransformParityRotations) {
    CadDatabase db;
    ASSERT_TRUE(db.add_block(make_line_block("TP")));

    const Point2D ins{100.0, 100.0};
    struct Case { double rad; Point2D expected; };
    const double half_diag = 10.0 * std::sqrt(0.5);
    const Case cases[] = {
        {0.0,                        Point2D{110.0, 100.0}},
        {Geometry::deg_to_rad(90.0), Point2D{100.0, 110.0}},
        {Geometry::deg_to_rad(180.0), Point2D{90.0, 100.0}},
        {Geometry::deg_to_rad(270.0), Point2D{100.0, 90.0}},
        {Geometry::deg_to_rad(45.0), Point2D{100.0 + half_diag, 100.0 + half_diag}},
    };
    for (const auto& c : cases) {
        const uint64_t id = db.add_insert("TP", ins, {1.0, 1.0}, c.rad);
        ASSERT_TRUE(id != 0);
        const auto* ent = db.get_entity(id);
        ASSERT_TRUE(ent != nullptr);
        const auto parts = db.explode_insert(*ent);
        ASSERT_EQ(parts.size(), std::size_t{1});
        ASSERT_TRUE(parts[0].start_pt().nearly_equals(ins));
        ASSERT_TRUE(parts[0].end_pt().nearly_equals(c.expected));
    }
    return true;
}

TEST_CASE(Block_TransformParityScaleMirrorAndBase) {
    CadDatabase db;
    ASSERT_TRUE(db.add_block(make_line_block("TP2")));
    const Point2D ins{100.0, 100.0};

    // Non-uniform scale (2, 1)
    uint64_t id = db.add_insert("TP2", ins, {2.0, 1.0}, 0.0);
    auto parts = db.explode_insert(*db.get_entity(id));
    ASSERT_TRUE(parts[0].end_pt().nearly_equals(Point2D{120.0, 100.0}));

    // Mirror scale (-1, 1)
    id = db.add_insert("TP2", ins, {-1.0, 1.0}, 0.0);
    parts = db.explode_insert(*db.get_entity(id));
    ASSERT_TRUE(parts[0].end_pt().nearly_equals(Point2D{90.0, 100.0}));

    // Base point offset: base (5,0), local line (5,0)->(15,0)
    CadBlock blk = make_line_block("BASE");
    blk.base_point = {5.0, 0.0};
    blk.entities[0].start_pt() = {5.0, 0.0};
    blk.entities[0].end_pt() = {15.0, 0.0};
    ASSERT_TRUE(db.add_block(std::move(blk)));
    id = db.add_insert("BASE", ins, {1.0, 1.0}, 0.0);
    parts = db.explode_insert(*db.get_entity(id));
    ASSERT_TRUE(parts[0].start_pt().nearly_equals(ins));
    ASSERT_TRUE(parts[0].end_pt().nearly_equals(Point2D{110.0, 100.0}));
    return true;
}

TEST_CASE(Block_BoundsEquivalence) {
    CadDatabase db;
    CadBlock blk;
    blk.name = "RECT";
    CadEntity poly;
    poly.become(EntityType::Polyline);
    poly.points() = {{0.0, 0.0}, {4.0, 0.0}, {4.0, 3.0}, {0.0, 3.0}};
    poly.is_closed() = true;
    blk.entities.push_back(poly);
    ASSERT_TRUE(db.add_block(std::move(blk)));

    const uint64_t id = db.add_insert("RECT", {50.0, 50.0}, {1.0, 1.0},
                                      Geometry::deg_to_rad(90.0));
    const auto* ins_ent = db.get_entity(id);

    // INSERT bounds via the corner-transform rule (RFC v3.0 Section4.2)
    const Bounds2D ib = ins_ent->bounds(&db);

    // Exploded AABB (ground truth)
    Bounds2D eb;
    for (const auto& resolved : db.explode_insert(*ins_ent)) {
        eb.expand(resolved.bounds(nullptr));
    }

    // RFC v3.0 Section10.2: must match within 1e-6 m (the um contract)
    ASSERT_NEAR(ib.min_pt.x, eb.min_pt.x, 1e-6);
    ASSERT_NEAR(ib.min_pt.y, eb.min_pt.y, 1e-6);
    ASSERT_NEAR(ib.max_pt.x, eb.max_pt.x, 1e-6);
    ASSERT_NEAR(ib.max_pt.y, eb.max_pt.y, 1e-6);
    return true;
}

