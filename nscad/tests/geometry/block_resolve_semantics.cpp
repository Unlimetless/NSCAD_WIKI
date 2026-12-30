// PHASE F - Block tests split by responsibility.
// This file: BLOCK-TABLE SEMANTICS (redefine propagation,
// Layer-0/BYBLOCK inheritance, nested INSERT resolution). Owns one
// responsibility: verifying that the block table behaves correctly under
// the full range of cross-reference scenarios.
#include "test_framework.h"
#include "test_helpers.h"

using namespace nscad::kernel;
using nscad_test_helpers::make_line_block;

TEST_CASE(Block_RedefinePropagation) {
    CadDatabase db;
    CadBlock blk;
    blk.name = "SYM";
    CadEntity poly;
    poly.become(EntityType::Polyline);
    poly.points() = {{0.0, 0.0}, {2.0, 0.0}, {2.0, 2.0}, {0.0, 2.0}};
    poly.is_closed() = true;
    blk.entities.push_back(poly);
    ASSERT_TRUE(db.add_block(std::move(blk)));

    ASSERT_TRUE(db.add_insert("SYM", {10.0, 10.0}) != 0);
    const Bounds2D b1 = db.bounds();
    ASSERT_NEAR(b1.width(), 2.0, 1e-9);
    ASSERT_NEAR(b1.height(), 2.0, 1e-9);

    // Redefine with a 4x4 definition: every existing reference updates.
    CadBlock bigger;
    bigger.name = "SYM";
    CadEntity poly4;
    poly4.become(EntityType::Polyline);
    poly4.points() = {{0.0, 0.0}, {4.0, 0.0}, {4.0, 4.0}, {0.0, 4.0}};
    poly4.is_closed() = true;
    bigger.entities.push_back(poly4);
    ASSERT_TRUE(db.add_block(std::move(bigger)));

    const Bounds2D b2 = db.bounds();
    ASSERT_NEAR(b2.width(), 4.0, 1e-9);
    ASSERT_NEAR(b2.height(), 4.0, 1e-9);
    return true;
}

TEST_CASE(Block_Layer0ByBlockInheritance) {
    CadDatabase db;
    db.add_layer(CadLayer{"A-SYM"});
    db.add_layer(CadLayer{"B-ANNO"});
    CadBlock blk;
    blk.name = "SYM";

    CadEntity on_zero;              // layer "0" + BYBLOCK -> inherits INSERT
    on_zero.become(EntityType::Line);
    on_zero.layer = "0";
    on_zero.color_rgb = COLOR_BYBLOCK;
    on_zero.line_weight = LINEWEIGHT_BYBLOCK;
    on_zero.line_type = "BYBLOCK";
    on_zero.start_pt() = {0.0, 0.0};
    on_zero.end_pt() = {1.0, 0.0};
    blk.entities.push_back(on_zero);

    CadEntity own_layer;            // explicit layer/color -> kept
    own_layer.become(EntityType::Line);
    own_layer.layer = "B-ANNO";
    own_layer.color_rgb = 0x123456;
    own_layer.start_pt() = {0.0, 1.0};
    own_layer.end_pt() = {1.0, 1.0};
    blk.entities.push_back(own_layer);
    ASSERT_TRUE(db.add_block(std::move(blk)));

    const uint64_t id = db.add_insert("SYM", {5.0, 5.0}, {1.0, 1.0}, 0.0,
                                      "A-SYM", 0xFF0000);
    const auto* ins_ent = db.get_entity(id);
    const auto parts = db.explode_insert(*ins_ent);

    ASSERT_EQ(parts.size(), std::size_t{2});
    // Layer "0" + BYBLOCK -> INSERT's layer/color (RFC v3.0 Section6)
    ASSERT_EQ(parts[0].layer, "A-SYM");
    ASSERT_EQ(parts[0].color_rgb, 0xFF0000);
    // Explicit layer/color -> preserved
    ASSERT_EQ(parts[1].layer, "B-ANNO");
    ASSERT_EQ(parts[1].color_rgb, 0x123456);

    // visit_insert observes the same resolved values
    int visited = 0;
    db.visit_insert(*ins_ent, [&visited](const CadEntity& e) {
        if (e.layer == "A-SYM") visited++;
    });
    ASSERT_EQ(visited, 1);
    return true;
}

TEST_CASE(Block_NestedInsertResolution) {
    CadDatabase db;
    ASSERT_TRUE(db.add_block(make_line_block("INNER")));   // line 0..10

    CadBlock outer;
    outer.name = "OUTER";
    CadEntity line;
    line.become(EntityType::Line);
    line.start_pt() = {0.0, 0.0};
    line.end_pt() = {1.0, 0.0};
    outer.entities.push_back(line);
    CadEntity ref;
    ref.become(EntityType::Insert);
    ref.block_name() = "INNER";
    ref.insert_pt() = {5.0, 0.0};
    ref.scale() = {1.0, 1.0};
    ref.rotation_rad() = 0.0;
    outer.entities.push_back(ref);
    ASSERT_TRUE(db.add_block(std::move(outer)));

    const uint64_t id = db.add_insert("OUTER", {100.0, 100.0});
    const auto parts = db.explode_insert(*db.get_entity(id));
    ASSERT_EQ(parts.size(), std::size_t{2});
    // OUTER line: (100,100) -> (101,100)
    ASSERT_TRUE(parts[0].end_pt().nearly_equals(Point2D{101.0, 100.0}));
    // INNER line at (105,100): (105,100) -> (115,100)
    ASSERT_TRUE(parts[1].start_pt().nearly_equals(Point2D{105.0, 100.0}));
    ASSERT_TRUE(parts[1].end_pt().nearly_equals(Point2D{115.0, 100.0}));

    // Nested bounds: db bounds must cover x 100..115
    const Bounds2D b = db.bounds();
    ASSERT_NEAR(b.min_pt.x, 100.0, 1e-6);
    ASSERT_NEAR(b.max_pt.x, 115.0, 1e-6);
    return true;
}

TEST_CASE(Block_PolylineMirrorNegatesBulge) {
    CadDatabase db;

    CadBlock blk;
    blk.name = "POLY_ARC";
    CadEntity poly;
    poly.become(EntityType::Polyline);
    poly.points() = {{0.0, 0.0}, {10.0, 0.0}};
    poly.bulges() = {1.0, 0.0};   // one bulge per point
    blk.entities.push_back(poly);
    ASSERT_TRUE(db.add_block(std::move(blk)));

    // Mirror transform: scale.x = -1.0 (det < 0)
    const uint64_t id = db.add_insert("POLY_ARC", {0.0, 0.0}, {-1.0, 1.0}, 0.0);
    const auto parts = db.explode_insert(*db.get_entity(id));
    ASSERT_EQ(parts.size(), std::size_t{1});
    ASSERT_EQ(parts[0].type(), EntityType::Polyline);
    ASSERT_EQ(parts[0].bulges().size(), std::size_t{2});
    ASSERT_NEAR(parts[0].bulges()[0], -1.0, 1e-9);

    return true;
}

// 8. policy::MAX_RESOLVE_DEPTH shared cap prevents stack overflow on deep inserts
TEST_CASE(Block_MaxResolveDepth_EnforcesCap) {
    CadDatabase db;
    for (std::size_t i = 0; i < 70; ++i) {
        CadBlock b;
        b.name = "CHAIN_" + std::to_string(i);
        CadEntity sub;
        if (i == 0) {
            sub.become(EntityType::Line);
            sub.start_pt() = {0.0, 0.0};
            sub.end_pt() = {1.0, 1.0};
        } else {
            sub.become(EntityType::Insert);
            sub.block_name() = "CHAIN_" + std::to_string(i - 1);
            sub.insert_pt() = {1.0, 0.0};
        }
        b.entities.push_back(sub);
        ASSERT_TRUE(db.add_block(std::move(b)));
    }

    const uint64_t top_id = db.add_insert("CHAIN_69", {0.0, 0.0});
    ASSERT_TRUE(top_id != 0);

    bool truncated = false;
    const auto parts = db.explode_insert(*db.get_entity(top_id), policy::MAX_RESOLVE_DEPTH, &truncated);
    // The 70-level chain is deeper than the cap: the cut is
    // reported and at most one line per visited level (0..64) is emitted.
    ASSERT_TRUE(truncated);
    ASSERT_TRUE(parts.size() <= 65);
    return true;
}
