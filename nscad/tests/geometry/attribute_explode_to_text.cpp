// NSCAD 2D CAD Kernel - Block Attribute Unit Tests
#include "test_framework.h"
#include "kernel.h"
#include <cmath>
#include <string>

using namespace nscad::kernel;

namespace {

// Block template with one ATTDEF "OPEN_NO" (aggregate init: tag/prompt/
// default/flags; id is assigned by add_attribute_def).
[[nodiscard]] CadBlock make_marker_block() {
    CadBlock blk;
    blk.name = "open_001";
    blk.base_point = Point2D{0.0, 0.0};
    blk.add_attribute_def({"OPEN_NO", "Open Number", "000", 0});
    return blk;
}

} // namespace

// 1. ATTDEF add/remove lifecycle on the block template
TEST_CASE(AttributeDef_AddRemove) {
    CadBlock blk;
    blk.name = "open_001";
    const uint64_t id = blk.add_attribute_def({"OPEN_NO", "Open Number", "000", 0});
    ASSERT_TRUE(id > 0);
    ASSERT_EQ(blk.attribute_def_count(), std::size_t{1});
    ASSERT_TRUE(blk.find_attribute_def("OPEN_NO").has_value());
    ASSERT_EQ(blk.find_attribute_def("OPEN_NO")->id, id);

    // Case-insensitive tag lookup (symbol-table convention).
    ASSERT_TRUE(blk.find_attribute_def("open_no").has_value());
    ASSERT_FALSE(blk.find_attribute_def("MISSING").has_value());
    ASSERT_TRUE(blk.get_attribute_def(id).has_value());
    ASSERT_FALSE(blk.get_attribute_def(id + 1).has_value());

    ASSERT_TRUE(blk.remove_attribute_def(id));
    ASSERT_EQ(blk.attribute_def_count(), std::size_t{0});
    ASSERT_FALSE(blk.find_attribute_def("OPEN_NO").has_value());
    ASSERT_FALSE(blk.remove_attribute_def(id)); // Ids are never recycled.
    return true;
}

// 2. Attribute values ride on the Insert entity and are stored verbatim
TEST_CASE(AttributeValue_SetGet) {
    CadDatabase db;
    ASSERT_TRUE(db.add_block(make_marker_block()));

    const uint64_t ins_id = db.add_insert("open_001", Point2D{5.0, 5.0});
    ASSERT_TRUE(ins_id > 0);
    ASSERT_TRUE(db.get_entity(ins_id) != nullptr);
    CadEntity ins = *db.get_entity(ins_id);   // edit a copy

    AttributeValue av;
    av.tag_def_id = 1;         // "OPEN_NO"
    av.value = "101";
    av.text_point = Point2D{1.0, 2.0};
    ins.attribute_values().push_back(av);
    ASSERT_TRUE(db.update_entity(ins));

    const CadEntity* stored = db.get_entity(ins_id);
    ASSERT_TRUE(stored != nullptr);
    ASSERT_EQ(stored->attribute_values().size(), std::size_t{1});
    ASSERT_EQ(stored->attribute_values()[0].tag_def_id, uint64_t{1});
    ASSERT_EQ(stored->attribute_values()[0].value, std::string{"101"});
    ASSERT_NEAR(stored->attribute_values()[0].text_point.x, 1.0, 1e-9);
    ASSERT_NEAR(stored->attribute_values()[0].text_point.y, 2.0, 1e-9);
    return true;
}

// 3. Explode renders the plain value (CAD/ATTRIB semantics) as a Text entity
TEST_CASE(Attribute_ExplodeToText_PreservesTagAndValue) {
    CadDatabase db;
    ASSERT_TRUE(db.add_block(make_marker_block()));

    const uint64_t ins_id = db.add_insert("open_001", Point2D{5.0, 5.0});
    ASSERT_TRUE(ins_id > 0);
    ASSERT_TRUE(db.get_entity(ins_id) != nullptr);
    CadEntity ins = *db.get_entity(ins_id);   // edit a copy
    AttributeValue av;
    av.tag_def_id = 1;         // "OPEN_NO"
    av.value = "101";
    av.text_point = Point2D{0.0, 1.0};
    ins.attribute_values().push_back(av);

    const std::vector<CadEntity> exploded = db.explode_insert(ins);
    const CadEntity* attr_text = nullptr;
    for (const auto& e : exploded) {
        if (e.type() == EntityType::Text) {
            attr_text = &e;
        }
    }
    ASSERT_TRUE(attr_text != nullptr);
    // ATTRIB semantics: rendered text is the plain value, never "TAG: value".
    ASSERT_EQ(attr_text->text_value(), std::string{"101"});
    ASSERT_NEAR(attr_text->insert_pt().x, 5.0, 1e-6);  // insert_pt + text_point
    ASSERT_NEAR(attr_text->insert_pt().y, 6.0, 1e-6);
    ASSERT_NEAR(attr_text->text_height(), 2.5, 1e-6);

    // Empty instance value falls back to the definition default ("000").
    const uint64_t ins2_id = db.add_insert("open_001", Point2D{0.0, 0.0});
    ASSERT_TRUE(db.get_entity(ins2_id) != nullptr);
    CadEntity ins2 = *db.get_entity(ins2_id);   // edit a copy
    AttributeValue av2;
    av2.tag_def_id = 1;
    av2.value = "";
    av2.text_point = Point2D{0.0, 0.0};
    ins2.attribute_values().push_back(av2);
    const std::vector<CadEntity> exploded2 = db.explode_insert(ins2);
    const CadEntity* attr_text2 = nullptr;
    for (const auto& e : exploded2) {
        if (e.type() == EntityType::Text) {
            attr_text2 = &e;
        }
    }
    ASSERT_TRUE(attr_text2 != nullptr);
    ASSERT_EQ(attr_text2->text_value(), std::string{"000"});
    return true;
}

// 4. Multiple values -> multiple text entities, each world-placed by the
//    block affine transform (scale 2.0: local (k, 0) -> world (10 + 2k, 20))
TEST_CASE(Attribute_ExplodeMultipleValues_ProducesMultipleTextEntities) {
    CadDatabase db;
    CadBlock blk;
    blk.name = "fixture_001";
    blk.add_attribute_def({"TAG_A", "Prompt A", "AAA", 0});
    blk.add_attribute_def({"TAG_B", "Prompt B", "BBB", 0});
    blk.add_attribute_def({"TAG_C", "Prompt C", "CCC", 0});
    ASSERT_TRUE(db.add_block(std::move(blk)));

    const uint64_t ins_id = db.add_insert("fixture_001", Point2D{10.0, 20.0},
                                          Point2D{2.0, 2.0}, 0.0);
    ASSERT_TRUE(ins_id > 0);
    ASSERT_TRUE(db.get_entity(ins_id) != nullptr);
    CadEntity ins = *db.get_entity(ins_id);   // edit a copy
    for (uint64_t k = 1; k <= 3; ++k) {
        AttributeValue av;
        av.tag_def_id = k;
        av.value = "V" + std::to_string(k);
        av.text_point = Point2D{static_cast<double>(k), 0.0};
        ins.attribute_values().push_back(av);
    }

    const std::vector<CadEntity> exploded = db.explode_insert(ins);
    std::size_t text_count = 0;
    for (const auto& e : exploded) {
        if (e.type() == EntityType::Text) {
            ++text_count;
        }
    }
    ASSERT_EQ(text_count, std::size_t{3});

    for (int k = 1; k <= 3; ++k) {
        const std::string want = "V" + std::to_string(k);
        const CadEntity* hit = nullptr;
        for (const auto& e : exploded) {
            if (e.type() == EntityType::Text && e.text_value() == want) {
                hit = &e;
            }
        }
        ASSERT_TRUE(hit != nullptr);
        ASSERT_NEAR(hit->insert_pt().x, 10.0 + 2.0 * k, 1e-6);
        ASSERT_NEAR(hit->insert_pt().y, 20.0, 1e-6);
        ASSERT_NEAR(hit->text_height(), 5.0, 1e-6);  // 2.5 default * scale 2.0
    }
    return true;
}

// 5. Attribute-less block explodes without any text entities (back-compat)
TEST_CASE(Attribute_EmptyBlock_NoTextEntities) {
    CadDatabase db;
    CadBlock blk;
    blk.name = "plain_001";
    CadEntity line;
    line.become(EntityType::Line);
    line.start_pt() = Point2D{0.0, 0.0};
    line.end_pt() = Point2D{1.0, 1.0};
    blk.entities.push_back(line);
    ASSERT_TRUE(db.add_block(std::move(blk)));

    const uint64_t ins_id = db.add_insert("plain_001", Point2D{0.0, 0.0});
    ASSERT_TRUE(ins_id > 0);
    const CadEntity* ins = db.get_entity(ins_id);
    ASSERT_TRUE(ins != nullptr);

    const std::vector<CadEntity> exploded = db.explode_insert(*ins);
    ASSERT_EQ(exploded.size(), std::size_t{1});  // The block's line only.
    for (const auto& e : exploded) {
        ASSERT_FALSE(e.type() == EntityType::Text);
    }
    return true;
}

// 6. Non-empty attribute value renders even when definition is missing (C2)
TEST_CASE(Attribute_ValueRendersWithoutDef) {
    CadDatabase db;
    CadBlock blk;
    blk.name = "orphan_attr_blk";
    ASSERT_TRUE(db.add_block(std::move(blk)));

    const uint64_t ins_id = db.add_insert("orphan_attr_blk", Point2D{5.0, 5.0});
    ASSERT_TRUE(ins_id > 0);
    ASSERT_TRUE(db.get_entity(ins_id) != nullptr);
    CadEntity ins = *db.get_entity(ins_id);   // edit a copy

    AttributeValue av;
    av.tag_def_id = 999; // Non-existent definition id
    av.value = "ORPHAN_VAL";
    av.text_point = Point2D{0.0, 0.0};
    ins.attribute_values().push_back(av);

    const auto exploded = db.explode_insert(ins);
    ASSERT_EQ(exploded.size(), std::size_t{1});
    ASSERT_TRUE(exploded[0].type() == EntityType::Text);
    ASSERT_EQ(exploded[0].text_value(), std::string{"ORPHAN_VAL"});
    return true;
}

// 7. Definition text metrics (height + alignment) propagate to the
//    exploded text entity through the block affine transform.
TEST_CASE(Attribute_Explode_DefMetricsPropagateToText) {
    CadDatabase db;
    CadBlock blk;
    blk.name = "corner_001";
    AttributeDef def{"CORNER_NO", "Corner Number", "0", 0};
    def.text_height = 0.20;                       // Corner symbol: 0.20 m text.
    def.text_halign = TextHAlign::Center;         // Number centered on the circle.
    def.text_valign = TextVAlign::Middle;
    blk.add_attribute_def(def);
    ASSERT_TRUE(db.add_block(std::move(blk)));

    const uint64_t ins_id = db.add_insert("corner_001", Point2D{10.0, 20.0},
                                          Point2D{2.0, 2.0}, 0.0);
    ASSERT_TRUE(ins_id > 0);
    ASSERT_TRUE(db.get_entity(ins_id) != nullptr);
    CadEntity ins = *db.get_entity(ins_id);   // edit a copy
    AttributeValue av;
    av.tag_def_id = 1;
    av.value = "42";
    av.text_point = Point2D{0.0, 0.0};   // Circle center in block-local space.
    ins.attribute_values().push_back(av);

    const std::vector<CadEntity> exploded = db.explode_insert(ins);
    ASSERT_EQ(exploded.size(), std::size_t{1});
    ASSERT_TRUE(exploded[0].type() == EntityType::Text);
    ASSERT_EQ(exploded[0].text_value(), std::string{"42"});
    // Height is def-sourced and scaled by the insert scale: 0.20 * 2.0.
    ASSERT_NEAR(exploded[0].text_height(), 0.40, 1e-6);
    ASSERT_TRUE(exploded[0].text_halign() == TextHAlign::Center);
    ASSERT_TRUE(exploded[0].text_valign() == TextVAlign::Middle);
    return true;
}

// 8. Metric fallbacks: height 0 (not given) and a missing
//    definition render with 2.5 / Left / Baseline. A negative
//    height is refused when the definition is added (the explode fallback
//    for an invalid height is covered by test_r413_attribute_explode).
TEST_CASE(Attribute_Explode_DefMetricsFallbacks) {
    CadDatabase db;
    CadBlock blk;
    blk.name = "fallback_001";
    blk.add_attribute_def({"A", "Pa", "1", 0});           // text_height 0 = not given
    AttributeDef neg{"B", "Pb", "2", 0};
    neg.text_height = -1.0;                                // Invalid -> refused.
    KernelError err = KernelError::None;
    ASSERT_EQ(blk.add_attribute_def(neg, err), uint64_t{0});
    ASSERT_TRUE(err == KernelError::InvalidAttributeDef);
    neg.text_height = 0.0;
    blk.add_attribute_def(neg);
    blk.add_attribute_def({"C", "Pc", "3", 0});
    ASSERT_TRUE(db.add_block(std::move(blk)));

    const uint64_t ins_id = db.add_insert("fallback_001", Point2D{0.0, 0.0});
    ASSERT_TRUE(ins_id > 0);
    ASSERT_TRUE(db.get_entity(ins_id) != nullptr);
    CadEntity ins = *db.get_entity(ins_id);   // edit a copy
    for (const uint64_t tag_id : {uint64_t{1}, uint64_t{2}, uint64_t{999}}) {
        AttributeValue av;
        av.tag_def_id = tag_id;   // 999 = orphan (definition missing).
        av.value = "V" + std::to_string(tag_id == 999 ? 3 : static_cast<int>(tag_id));
        ins.attribute_values().push_back(av);
    }

    const std::vector<CadEntity> exploded = db.explode_insert(ins);
    ASSERT_EQ(exploded.size(), std::size_t{3});
    for (const auto& e : exploded) {
        ASSERT_TRUE(e.type() == EntityType::Text);
        ASSERT_NEAR(e.text_height(), 2.5, 1e-6);
        ASSERT_TRUE(e.text_halign() == TextHAlign::Left);
        ASSERT_TRUE(e.text_valign() == TextVAlign::Baseline);
    }
    return true;
}
