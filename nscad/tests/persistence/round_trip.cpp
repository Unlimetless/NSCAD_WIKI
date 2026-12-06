// NSCAD 2D CAD Kernel - Persistence & Serialization Unit Tests (FAZ 4.4)
#include "test_framework.h"
#include "kernel.h"
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

using namespace nscad::kernel;

// 1. Empty database round-trip
TEST_CASE(Persistence_RoundTrip_EmptyDB) {
    CadDatabase db1;
    const std::string json = db1.serialize();
    ASSERT_FALSE(json.empty());

    CadDatabase db2;
    ASSERT_TRUE(db2.deserialize(json));
    ASSERT_EQ(db2.size(), std::size_t{0});
    ASSERT_TRUE(db2.has_layer("0"));

    return true;
}

// 2. Single line round-trip with layer and color
TEST_CASE(Persistence_RoundTrip_SingleLine) {
    CadDatabase db1;
    db1.add_layer(CadLayer{"OUTLINE", 0xFF0000, 0.5, "CONTINUOUS", true, false, false, true, 0.0});
    const uint64_t id = db1.add_line({10.5, 20.25}, {100.0, 200.5}, "OUTLINE", 0xFF0000);
    ASSERT_TRUE(id > 0);

    const std::string json = db1.serialize();
    ASSERT_FALSE(json.empty());

    CadDatabase db2;
    ASSERT_TRUE(db2.deserialize(json));
    ASSERT_EQ(db2.size(), std::size_t{1});

    const CadEntity* ent = db2.get_entity(id);
    ASSERT_TRUE(ent != nullptr);
    ASSERT_EQ(ent->type(), EntityType::Line);
    ASSERT_EQ(ent->layer, "OUTLINE");
    ASSERT_EQ(ent->color_rgb, 0xFF0000u);
    ASSERT_NEAR(ent->start_pt().x, 10.5, 1e-6);
    ASSERT_NEAR(ent->start_pt().y, 20.25, 1e-6);
    ASSERT_NEAR(ent->end_pt().x, 100.0, 1e-6);
    ASSERT_NEAR(ent->end_pt().y, 200.5, 1e-6);

    return true;
}

// 3. Polyline with bulges and fill flag round-trip
TEST_CASE(Persistence_RoundTrip_PolylineWithBulges) {
    CadDatabase db1;
    const std::vector<Point2D> pts{{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}};
    const std::vector<double> bulges{0.5, 0.0, -0.5, 0.0};
    const uint64_t id = db1.add_polyline(pts, bulges, true);
    ASSERT_TRUE(id > 0);

    CadEntity e = *db1.get_entity(id);
    e.fill() = true;
    ASSERT_TRUE(db1.update_entity(e));

    const std::string json = db1.serialize();

    CadDatabase db2;
    ASSERT_TRUE(db2.deserialize(json));
    const CadEntity* ent2 = db2.get_entity(id);
    ASSERT_TRUE(ent2 != nullptr);
    ASSERT_EQ(ent2->type(), EntityType::Polyline);
    ASSERT_TRUE(ent2->is_closed());
    ASSERT_TRUE(ent2->fill());
    ASSERT_EQ(ent2->points().size(), std::size_t{4});
    ASSERT_EQ(ent2->bulges().size(), std::size_t{4});
    ASSERT_NEAR(ent2->bulges()[0], 0.5, 1e-6);
    ASSERT_NEAR(ent2->bulges()[2], -0.5, 1e-6);

    return true;
}

// 4. Hatch baked geometry round-trip
TEST_CASE(Persistence_RoundTrip_Hatch_Baked) {
    CadDatabase db1;
    HatchKernel hk;
    hk.pattern_id = "ANSI31";
    hk.angle_rad = 0.785398;
    hk.scale = 2.0;

    PolygonWithHoles loop;
    loop.outer.vertices = {{0.0, 0.0}, {50.0, 0.0}, {50.0, 50.0}, {0.0, 50.0}};
    Polygon2D hole;
    hole.vertices = {{10.0, 10.0}, {20.0, 10.0}, {20.0, 20.0}, {10.0, 20.0}};
    loop.holes.push_back(std::move(hole));
    hk.boundary_loops.push_back(std::move(loop));

    const uint64_t hid = db1.add_hatch_baked(std::move(hk));
    ASSERT_TRUE(hid > 0);

    const std::string json = db1.serialize();

    CadDatabase db2;
    ASSERT_TRUE(db2.deserialize(json));
    const CadEntity* ent2 = db2.get_entity(hid);
    ASSERT_TRUE(ent2 != nullptr);
    ASSERT_EQ(ent2->type(), EntityType::Hatch);
    ASSERT_EQ(ent2->hatch().pattern_id, "ANSI31");
    ASSERT_NEAR(ent2->hatch().angle_rad, 0.785398, 1e-5);
    ASSERT_NEAR(ent2->hatch().scale, 2.0, 1e-5);
    ASSERT_EQ(ent2->hatch().boundary_loops.size(), std::size_t{1});
    ASSERT_EQ(ent2->hatch().boundary_loops[0].outer.vertices.size(), std::size_t{4});
    ASSERT_EQ(ent2->hatch().boundary_loops[0].holes.size(), std::size_t{1});
    ASSERT_EQ(ent2->hatch().boundary_loops[0].holes[0].vertices.size(), std::size_t{4});

    return true;
}

// 5. Comprehensive round-trip with all entity types and blocks
TEST_CASE(Persistence_RoundTrip_AllEntitiesAndBlocks) {
    CadDatabase db1;

    // Line
    const uint64_t id_line = db1.add_line({0.0, 0.0}, {10.0, 10.0});
    // Circle
    const uint64_t id_circle = db1.add_circle({20.0, 20.0}, 5.0);
    // Arc
    const uint64_t id_arc = db1.add_arc({30.0, 30.0}, 8.0, 0.0, 1.57);
    // Ellipse
    const uint64_t id_ellipse = db1.add_ellipse({40.0, 40.0}, {6.0, 0.0}, 0.5);
    // Text
    const uint64_t id_text = db1.add_text({50.0, 50.0}, "SAMPLE TEXT", 3.5, 0.2);
    // Dimension
    const uint64_t id_dim = db1.add_dimension({0.0, 0.0}, {100.0, 0.0}, {50.0, 10.0}, "100.00 m");

    // Block definition with an inner entity
    CadBlock blk;
    blk.name = "MY_BLOCK";
    blk.base_point = {5.0, 5.0};
    blk.description = "Test block description";
    CadEntity b_line;
    b_line.id = 1;
    b_line.become(EntityType::Line);
    b_line.start_pt() = {0.0, 0.0};
    b_line.end_pt() = {10.0, 0.0};
    blk.entities.push_back(b_line);
    ASSERT_TRUE(db1.add_block(std::move(blk)));

    // Insert
    const uint64_t id_ins = db1.add_insert("MY_BLOCK", {100.0, 100.0}, {2.0, 2.0}, 0.5);
    ASSERT_TRUE(id_ins > 0);

    const std::string json = db1.serialize();

    CadDatabase db2;
    ASSERT_TRUE(db2.deserialize(json));
    ASSERT_EQ(db2.size(), db1.size());

    // Verify all entity presences and types
    ASSERT_TRUE(db2.get_entity(id_line) != nullptr);
    ASSERT_EQ(db2.get_entity(id_line)->type(), EntityType::Line);

    ASSERT_TRUE(db2.get_entity(id_circle) != nullptr);
    ASSERT_EQ(db2.get_entity(id_circle)->type(), EntityType::Circle);

    ASSERT_TRUE(db2.get_entity(id_arc) != nullptr);
    ASSERT_EQ(db2.get_entity(id_arc)->type(), EntityType::Arc);

    ASSERT_TRUE(db2.get_entity(id_ellipse) != nullptr);
    ASSERT_EQ(db2.get_entity(id_ellipse)->type(), EntityType::Ellipse);

    ASSERT_TRUE(db2.get_entity(id_text) != nullptr);
    ASSERT_EQ(db2.get_entity(id_text)->type(), EntityType::Text);
    ASSERT_EQ(db2.get_entity(id_text)->text_value(), "SAMPLE TEXT");

    ASSERT_TRUE(db2.get_entity(id_dim) != nullptr);
    ASSERT_EQ(db2.get_entity(id_dim)->type(), EntityType::Dimension);

    ASSERT_TRUE(db2.get_entity(id_ins) != nullptr);
    ASSERT_EQ(db2.get_entity(id_ins)->type(), EntityType::Insert);
    ASSERT_EQ(db2.get_entity(id_ins)->block_name(), "MY_BLOCK");

    // Verify block definition
    ASSERT_TRUE(db2.has_block("MY_BLOCK"));
    const auto* blk2 = db2.get_block("MY_BLOCK");
    ASSERT_TRUE(blk2 != nullptr);
    ASSERT_EQ(blk2->entities.size(), std::size_t{1});
    ASSERT_NEAR(blk2->base_point.x, 5.0, 1e-6);
    ASSERT_EQ(blk2->description, "Test block description");

    return true;
}

// 6. Malformed JSON returns error gracefully without throwing
TEST_CASE(Persistence_LoadMalformed_ReturnsError) {
    CadDatabase db;

    // Bad syntax
    const std::string bad_syntax = "{ \"format\": \"nscad\", \"version\": ";
    auto res1 = deserialize_database(db, bad_syntax);
    ASSERT_FALSE(res1.ok);
    ASSERT_EQ(res1.error, PersistenceError::InvalidJson);

    // Wrong format header
    const std::string wrong_format = "{ \"format\": \"other\", \"version\": \"0.6.0\" }";
    auto res2 = deserialize_database(db, wrong_format);
    ASSERT_FALSE(res2.ok);
    ASSERT_EQ(res2.error, PersistenceError::InvalidJson);

    // Missing version
    const std::string missing_ver = "{ \"format\": \"nscad\" }";
    auto res3 = deserialize_database(db, missing_ver);
    ASSERT_FALSE(res3.ok);
    ASSERT_EQ(res3.error, PersistenceError::VersionMismatch);

    return true;
}

// 7. ID stability after load
TEST_CASE(Persistence_IDStability_AfterLoad) {
    CadDatabase db1;
    const uint64_t id1 = db1.add_line({0.0, 0.0}, {1.0, 1.0});
    const uint64_t id2 = db1.add_line({2.0, 2.0}, {3.0, 3.0});
    const uint64_t id3 = db1.add_line({4.0, 4.0}, {5.0, 5.0});

    const std::string json = db1.serialize();

    CadDatabase db2;
    ASSERT_TRUE(db2.deserialize(json));

    ASSERT_TRUE(db2.get_entity(id1) != nullptr);
    ASSERT_TRUE(db2.get_entity(id2) != nullptr);
    ASSERT_TRUE(db2.get_entity(id3) != nullptr);

    // Next ID must be > highest existing ID
    const uint64_t next_id = db2.add_line({10.0, 10.0}, {11.0, 11.0});
    ASSERT_TRUE(next_id > id3);
    ASSERT_EQ(db2.size(), std::size_t{4});

    return true;
}

// 8. Layer state preservation (visible, locked, frozen, plottable, transparency)
TEST_CASE(Persistence_LayerState_Preserved) {
    CadDatabase db1;
    CadLayer lyr;
    lyr.name = "HIDDEN_FROZEN";
    lyr.color_rgb = 0x112233;
    lyr.line_weight = 0.7;
    lyr.line_type = "DASHED";
    lyr.visible = false;
    lyr.locked = true;
    lyr.frozen = true;
    lyr.plottable = false;
    lyr.transparency = 0.65;
    db1.add_layer(lyr);

    const std::string json = db1.serialize();

    CadDatabase db2;
    ASSERT_TRUE(db2.deserialize(json));

    const CadLayer* l2 = db2.get_layer("HIDDEN_FROZEN");
    ASSERT_TRUE(l2 != nullptr);
    ASSERT_EQ(l2->name, "HIDDEN_FROZEN");
    ASSERT_EQ(l2->color_rgb, 0x112233u);
    ASSERT_NEAR(l2->line_weight, 0.7, 1e-6);
    ASSERT_EQ(l2->line_type, "DASHED");
    ASSERT_FALSE(l2->visible);
    ASSERT_TRUE(l2->locked);
    ASSERT_TRUE(l2->frozen);
    ASSERT_FALSE(l2->plottable);
    ASSERT_NEAR(l2->transparency, 0.65, 1e-4);

    return true;
}

// 9. File I/O save and load round-trip
TEST_CASE(Persistence_FileIO_SaveAndLoad) {
    CadDatabase db1;
    db1.add_line({12.0, 34.0}, {56.0, 78.0});
    db1.add_circle({100.0, 100.0}, 25.0);

    const std::string test_file = "test_temp_database.nscad";
    auto save_res = save_database(db1, test_file);
    ASSERT_TRUE(save_res.ok);

    CadDatabase db2;
    auto load_res = load_database(db2, test_file);
    ASSERT_TRUE(load_res.ok);
    ASSERT_EQ(db2.size(), std::size_t{2});

    // Cleanup temp file
    std::remove(test_file.c_str());

    // Non-existent file error handling
    auto fail_res = load_database(db2, "non_existent_file_xyz_123.nscad");
    ASSERT_FALSE(fail_res.ok);
    ASSERT_EQ(fail_res.error, PersistenceError::FileNotFound);

    return true;
}

// Block attributes survive a full in-memory save/load round trip,
// including the ATTDEF id-counter repair (post-load adds never collide).
TEST_CASE(Persistence_RoundTrip_BlockAttributes_Preserved) {
    CadDatabase db;
    CadBlock blk;
    blk.name = "open_001";
    const uint64_t def_id = blk.add_attribute_def({"OPEN_NO", "Open Number", "000", 0});
    ASSERT_TRUE(def_id > 0);
    ASSERT_TRUE(db.add_block(std::move(blk)));

    const uint64_t ins_id = db.add_insert("open_001", Point2D{5.0, 5.0});
    ASSERT_TRUE(ins_id > 0);
    CadEntity ins = *db.get_entity(ins_id);
    AttributeValue av;
    av.tag_def_id = def_id;
    av.value = "101";
    av.text_point = Point2D{7.5, 7.0};
    ins.attribute_values().push_back(av);
    ASSERT_TRUE(db.update_entity(ins));

    const std::string json = db.serialize();
    ASSERT_TRUE(json.find("attributeDefs") != std::string::npos);
    ASSERT_TRUE(json.find("attributeValues") != std::string::npos);
    CadDatabase db2;
    ASSERT_TRUE(db2.deserialize(json));

    const CadBlock* blk2 = db2.get_block("open_001");
    ASSERT_TRUE(blk2 != nullptr);
    ASSERT_EQ(blk2->attribute_def_count(), std::size_t{1});
    const std::optional<AttributeDef> def2 = blk2->find_attribute_def("OPEN_NO");
    ASSERT_TRUE(def2.has_value());
    ASSERT_EQ(def2->id, def_id);
    ASSERT_EQ(def2->prompt, std::string{"Open Number"});
    ASSERT_EQ(def2->default_value, std::string{"000"});
    ASSERT_EQ(def2->flags, uint32_t{0});

    const CadEntity* ins2 = db2.get_entity(ins_id);
    ASSERT_TRUE(ins2 != nullptr);
    ASSERT_EQ(ins2->attribute_values().size(), std::size_t{1});
    ASSERT_EQ(ins2->attribute_values()[0].tag_def_id, def_id);
    ASSERT_EQ(ins2->attribute_values()[0].value, std::string{"101"});
    ASSERT_NEAR(ins2->attribute_values()[0].text_point.x, 7.5, 1e-9);
    ASSERT_NEAR(ins2->attribute_values()[0].text_point.y, 7.0, 1e-9);
    // Counter repair: a def added AFTER a load must receive a fresh id.
    CadBlock copy = *blk2;   // Blocks are value types.
    const uint64_t new_id = copy.add_attribute_def({"NEW_TAG", "New", "NNN", 0});
    ASSERT_TRUE(new_id > def_id);
    return true;
}

// ATTDEF text metrics (height/halign/valign) survive a round trip,
// and legacy files without the keys deserialize to 0/Left/Baseline.
TEST_CASE(Persistence_RoundTrip_AttributeDefTextMetrics) {
    CadDatabase db;
    CadBlock blk;
    blk.name = "metrics_001";
    AttributeDef def{"CORNER_NO", "Corner Number", "0", 0};
    def.text_height = 0.20;
    def.text_halign = TextHAlign::Center;
    def.text_valign = TextVAlign::Middle;
    const uint64_t def_id = blk.add_attribute_def(def);
    ASSERT_TRUE(def_id > 0);
    ASSERT_TRUE(db.add_block(std::move(blk)));

    const std::string json = db.serialize();
    ASSERT_TRUE(json.find("\"height\": 0.2") != std::string::npos);
    ASSERT_TRUE(json.find("\"halign\": 1") != std::string::npos);
    ASSERT_TRUE(json.find("\"valign\": 2") != std::string::npos);

    CadDatabase db2;
    ASSERT_TRUE(db2.deserialize(json));
    const CadBlock* blk2 = db2.get_block("metrics_001");
    ASSERT_TRUE(blk2 != nullptr);
    const std::optional<AttributeDef> def2 = blk2->find_attribute_def("CORNER_NO");
    ASSERT_TRUE(def2.has_value());
    ASSERT_EQ(def2->id, def_id);
    ASSERT_NEAR(def2->text_height, 0.20, 1e-9);
    ASSERT_TRUE(def2->text_halign == TextHAlign::Center);
    ASSERT_TRUE(def2->text_valign == TextVAlign::Middle);

    // A current-version block with no height/halign/valign deserializes
    // those to 0 / Left / Baseline. The high-water is still required.
    const std::string legacy =
        "{\n"
        "  \"format\": \"nscad\",\n"
        "  \"version\": \"" + std::string(NSCAD_FORMAT_VERSION) + "\",\n"
        "  \"next_id\": 1,\n"
        "  \"layers\": [{\"name\": \"0\", \"color_rgb\": 16777215}],\n"
        "  \"blocks\": [\n"
        "    {\n"
        "      \"name\": \"legacy_001\",\n"
        "      \"description\": \"\",\n"
        "      \"base_point\": [0.0, 0.0],\n"
        "      \"entities\": [],\n"
        "      \"attributeDefs\": [\n"
        "        {\"id\": 1, \"tag\": \"OLD\", \"prompt\": \"P\", \"default_value\": \"D\", \"flags\": 0}\n"
        "      ],\n"
        "      \"next_attribute_def_id\": 2,\n"
        "      \"fields\": []\n"
        "    }\n"
        "  ],\n"
        "  \"entities\": []\n"
        "}\n";
    CadDatabase db3;
    const auto res = deserialize_database(db3, legacy);
    ASSERT_TRUE(res.ok);
    const CadBlock* blk3 = db3.get_block("legacy_001");
    ASSERT_TRUE(blk3 != nullptr);
    const std::optional<AttributeDef> def3 = blk3->find_attribute_def("OLD");
    ASSERT_TRUE(def3.has_value());
    ASSERT_NEAR(def3->text_height, 0.0, 1e-9);
    ASSERT_TRUE(def3->text_halign == TextHAlign::Left);
    ASSERT_TRUE(def3->text_valign == TextVAlign::Baseline);
    return true;
}

TEST_CASE(Persistence_DimensionStyleHeightAndRotation) {
    CadDatabase db1;
    DimStyle style;
    style.name = "MTRS";
    style.unit_suffix = " m";
    style.text_height = 0.40;
    const uint64_t id = Dimension::measure_segment(db1, {0.0, 0.0}, {20.0, 0.0}, 1.5, style);
    ASSERT_TRUE(id > 0);
    CadEntity src = *db1.get_entity(id);
    src.has_custom_text_rotation() = true;
    src.rotation_rad() = 0.40;
    ASSERT_TRUE(db1.update_entity(src));

    const std::string json = db1.serialize();
    CadDatabase db2;
    ASSERT_TRUE(db2.deserialize(json));
    const auto* ent = db2.get_entity(id);
    ASSERT_TRUE(ent != nullptr);
    ASSERT_EQ(ent->dim_style_name(), "MTRS");
    ASSERT_NEAR(ent->text_height(), 0.40, 1e-9);
    ASSERT_NEAR(ent->rotation_rad(), 0.40, 1e-9);
    ASSERT_TRUE(ent->has_custom_text_rotation());
    ASSERT_TRUE(db2.has_dim_style("MTRS"));
    ASSERT_EQ(db2.get_dim_style("MTRS")->unit_suffix, " m");

    std::string bare = json;
    const auto style_pos = bare.find("\"MTRS\"");
    ASSERT_TRUE(style_pos != std::string::npos);
    const auto suffix_key = bare.find("\"unit_suffix\"", style_pos);
    ASSERT_TRUE(suffix_key != std::string::npos);
    const auto suffix_comma = bare.rfind(',', suffix_key);
    // The unit_suffix entry is the last key of the dim style object, so it
    // is erased from the preceding comma up to the end of its line.
    const auto suffix_end = bare.find('\n', suffix_key);
    ASSERT_TRUE(suffix_comma != std::string::npos && suffix_end != std::string::npos);
    bare.erase(suffix_comma, suffix_end - suffix_comma);
    CadDatabase db4;
    ASSERT_TRUE(db4.deserialize(bare));
    const DimStyle* bare_style = db4.get_dim_style("MTRS");
    ASSERT_TRUE(bare_style != nullptr);
    ASSERT_EQ(bare_style->unit_suffix, "");

    std::string legacy = json;
    const auto style_name = legacy.find("\"dim_style_name\"");
    ASSERT_TRUE(style_name != std::string::npos);
    const auto key = legacy.find("\"text_height\"", style_name);
    ASSERT_TRUE(key != std::string::npos);
    const auto comma = legacy.rfind(',', key);
    ASSERT_TRUE(comma != std::string::npos);
    auto end = legacy.find(',', key);
    if (end == std::string::npos) end = legacy.find('\n', key);
    legacy.erase(comma, end - comma);

    CadDatabase db3;
    ASSERT_TRUE(db3.deserialize(legacy));
    const auto* old = db3.get_entity(id);
    ASSERT_TRUE(old != nullptr);
    ASSERT_NEAR(old->text_height(), 0.0, 1e-12);
    bool saw_text = false;
    for (const auto& part : Dimension::explode(*old)) {
        if (part.type() == EntityType::Text) {
            saw_text = true;
            ASSERT_NEAR(part.text_height(), 0.60, 1e-9);
        }
    }
    ASSERT_TRUE(saw_text);
    return true;
}

namespace {

bool same_pt(const Point2D& a, const Point2D& b) {
    return a.exact_equal(b);
}

bool same_num(double a, double b) {
    return std::abs(a - b) <= 0.0;
}

bool same_pts(const std::vector<Point2D>& a, const std::vector<Point2D>& b) {
    if (a.size() != b.size()) return false;
    for (std::size_t i = 0; i < a.size(); ++i) {
        if (!same_pt(a[i], b[i])) return false;
    }
    return true;
}

}  // namespace

// Formatted text and a leader, including a second arrow tip, survive
// save and load with every field intact.
TEST_CASE(Persistence_RoundTrip_MTextAndLeader) {
    CadDatabase db;
    const uint64_t text = db.add_mtext({1.5, 2.5}, "WIDTH", 2.5, 12.0, 0.3, TextHAlign::Right,
                                       TextVAlign::Middle, "0", 0x112233u);
    const uint64_t leader = db.add_leader({{0.0, 0.0}, {5.0, 5.0}, {8.0, 5.0}}, {{1.0, 4.0}},
                                          "NOTE", 0.35, 1.25, "0", 0x445566u);
    ASSERT_TRUE(text != 0 && leader != 0);
    const CadEntity src_text = *db.get_entity(text);
    const CadEntity src_leader = *db.get_entity(leader);

    CadDatabase back;
    ASSERT_TRUE(back.deserialize(db.serialize()));
    ASSERT_EQ(back.size(), std::size_t{2});
    const CadEntity* got_text = back.get_entity(text);
    const CadEntity* got_leader = back.get_entity(leader);
    ASSERT_TRUE(got_text != nullptr && got_leader != nullptr);

    ASSERT_EQ(got_text->id, src_text.id);
    ASSERT_EQ(got_text->type(), EntityType::MText);
    ASSERT_EQ(got_text->layer, src_text.layer);
    ASSERT_EQ(got_text->color_rgb, src_text.color_rgb);
    ASSERT_TRUE(same_num(got_text->line_weight, src_text.line_weight));
    ASSERT_EQ(got_text->line_type, src_text.line_type);
    ASSERT_TRUE(same_pt(got_text->insert_pt(), src_text.insert_pt()));
    ASSERT_EQ(got_text->text_value(), src_text.text_value());
    ASSERT_TRUE(same_num(got_text->text_height(), src_text.text_height()));
    ASSERT_TRUE(same_num(got_text->mtext_width(), src_text.mtext_width()));
    ASSERT_TRUE(same_num(got_text->rotation_rad(), src_text.rotation_rad()));
    ASSERT_EQ(got_text->text_halign(), TextHAlign::Right);
    ASSERT_EQ(got_text->text_valign(), TextVAlign::Middle);

    ASSERT_EQ(got_leader->id, src_leader.id);
    ASSERT_EQ(got_leader->type(), EntityType::Leader);
    ASSERT_EQ(got_leader->layer, src_leader.layer);
    ASSERT_EQ(got_leader->color_rgb, src_leader.color_rgb);
    ASSERT_TRUE(same_num(got_leader->line_weight, src_leader.line_weight));
    ASSERT_EQ(got_leader->line_type, src_leader.line_type);
    ASSERT_EQ(got_leader->text_value(), src_leader.text_value());
    ASSERT_TRUE(same_num(got_leader->text_height(), src_leader.text_height()));
    ASSERT_TRUE(same_num(got_leader->arrow_size(), src_leader.arrow_size()));
    ASSERT_TRUE(same_pts(got_leader->points(), src_leader.points()));
    ASSERT_TRUE(same_pts(got_leader->leader_tips(), src_leader.leader_tips()));
    ASSERT_TRUE(back.serialize() == db.serialize());
    return true;
}
