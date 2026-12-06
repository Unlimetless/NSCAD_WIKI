// NSCAD 2D CAD Kernel - attribute explode tests
//
// explode_attributes_to_text was O(values x defs)
// because the definition was resolved per value with
// block.get_attribute_def(), a linear scan that also copies the
// AttributeDef (strings included). The lookup is now done once through a
// local id -> definition index.
//
// These tests pin the observable output of the explode helper: value /
// default fallback, definition-sourced metrics, the missing-definition
// fallbacks, the first-definition-wins rule for a repeated id and the
// output order.
#include "test_framework.h"
#include "kernel.h"

#include <cstddef>
#include <cstdint>
#include <limits>
#include <string>
#include <vector>

using namespace nscad::kernel;

namespace {

// Definition with explicit metrics, so the def-sourced fields are visible.
AttributeDef make_def(const std::string& tag, const std::string& default_value,
                      double height, uint64_t id) {
    AttributeDef def{tag, tag + " prompt", default_value, 0};
    def.id = id;
    def.text_height = height;
    def.text_halign = TextHAlign::Center;
    def.text_valign = TextVAlign::Middle;
    return def;
}

} // namespace

// 1) A value with a definition renders with the definition metrics, the
//    block-local position, the default layer and the BYBLOCK color.
TEST_CASE(AttributeExplode_ValueWithDefUsesDefMetrics) {
    CadBlock block;
    block.attribute_defs.push_back(make_def("OPEN_NO", "000", 0.75, 42));

    AttributeValue value;
    value.tag_def_id = 42;
    value.value = "101";
    value.text_point = Point2D{1.5, -2.5};

    const std::vector<CadEntity> texts =
        attribute_ops::explode_attributes_to_text({value}, block);

    ASSERT_EQ(texts.size(), std::size_t{1});
    ASSERT_TRUE(texts[0].type() == EntityType::Text);
    ASSERT_EQ(texts[0].text_value(), std::string{"101"});
    ASSERT_NEAR(texts[0].text_height(), 0.75, 1e-9);
    ASSERT_TRUE(texts[0].text_halign() == TextHAlign::Center);
    ASSERT_TRUE(texts[0].text_valign() == TextVAlign::Middle);
    ASSERT_NEAR(texts[0].insert_pt().x, 1.5, 1e-9);
    ASSERT_NEAR(texts[0].insert_pt().y, -2.5, 1e-9);
    ASSERT_EQ(texts[0].layer, std::string{LAYER_DEFAULT});
    ASSERT_EQ(texts[0].color_rgb, COLOR_BYBLOCK);
    ASSERT_EQ(texts[0].id, uint64_t{0});
    return true;
}

// 2) An empty value falls back to the definition default; an empty value
//    with an empty default is skipped entirely.
TEST_CASE(AttributeExplode_EmptyValueFallsBackToDefault) {
    CadBlock block;
    block.attribute_defs.push_back(make_def("A", "AAA", 0.5, 1));
    block.attribute_defs.push_back(make_def("B", "", 0.5, 2));

    AttributeValue with_default;
    with_default.tag_def_id = 1;
    with_default.value = "";
    with_default.text_point = Point2D{1.0, 1.0};

    AttributeValue without_default;
    without_default.tag_def_id = 2;
    without_default.value = "";
    without_default.text_point = Point2D{2.0, 2.0};

    const std::vector<CadEntity> texts =
        attribute_ops::explode_attributes_to_text({with_default, without_default}, block);

    ASSERT_EQ(texts.size(), std::size_t{1});
    ASSERT_EQ(texts[0].text_value(), std::string{"AAA"});
    ASSERT_NEAR(texts[0].text_height(), 0.5, 1e-9);
    ASSERT_NEAR(texts[0].insert_pt().x, 1.0, 1e-9);
    return true;
}

// 3) A value whose definition id is unknown still renders, with the
//    2.5 / Left / Baseline fallback metrics.
TEST_CASE(AttributeExplode_UnknownDefUsesFallbackMetrics) {
    CadBlock block;
    block.attribute_defs.push_back(make_def("A", "AAA", 0.5, 1));

    AttributeValue value;
    value.tag_def_id = 999;
    value.value = "ORPHAN";
    value.text_point = Point2D{0.0, 0.0};

    const std::vector<CadEntity> texts =
        attribute_ops::explode_attributes_to_text({value}, block);

    ASSERT_EQ(texts.size(), std::size_t{1});
    ASSERT_EQ(texts[0].text_value(), std::string{"ORPHAN"});
    ASSERT_NEAR(texts[0].text_height(), ATTRIB_DEFAULT_TEXT_HEIGHT, 1e-9);
    ASSERT_TRUE(texts[0].text_halign() == TextHAlign::Left);
    ASSERT_TRUE(texts[0].text_valign() == TextVAlign::Baseline);
    return true;
}

// 4) A definition height of 0 or NaN means "not given" and falls back to
//    ATTRIB_DEFAULT_TEXT_HEIGHT.
TEST_CASE(AttributeExplode_NonPositiveOrNanHeightFallsBack) {
    CadBlock block;
    AttributeDef zero = make_def("ZERO", "Z", 0.0, 1);
    zero.text_height = 0.0;
    block.attribute_defs.push_back(zero);
    AttributeDef nan_def = make_def("NAN", "N", 1.0, 2);
    nan_def.text_height = std::numeric_limits<double>::quiet_NaN();
    block.attribute_defs.push_back(nan_def);

    AttributeValue zero_value;
    zero_value.tag_def_id = 1;
    zero_value.value = "ZV";
    AttributeValue nan_value;
    nan_value.tag_def_id = 2;
    nan_value.value = "NV";

    const std::vector<CadEntity> texts =
        attribute_ops::explode_attributes_to_text({zero_value, nan_value}, block);

    ASSERT_EQ(texts.size(), std::size_t{2});
    ASSERT_NEAR(texts[0].text_height(), ATTRIB_DEFAULT_TEXT_HEIGHT, 1e-9);
    ASSERT_NEAR(texts[1].text_height(), ATTRIB_DEFAULT_TEXT_HEIGHT, 1e-9);
    // The alignment still comes from the definition.
    ASSERT_TRUE(texts[0].text_halign() == TextHAlign::Center);
    ASSERT_TRUE(texts[1].text_valign() == TextVAlign::Middle);
    return true;
}

// 5) A duplicated definition id resolves to the FIRST definition pushed
//    directly into the public attribute_defs vector.
TEST_CASE(AttributeExplode_DuplicateDefIdUsesFirstDefinition) {
    CadBlock block;
    AttributeDef first = make_def("FIRST", "FIRST_DEFAULT", 0.25, 7);
    AttributeDef second = make_def("SECOND", "SECOND_DEFAULT", 0.75, 7);
    block.attribute_defs.push_back(first);
    block.attribute_defs.push_back(second);
    ASSERT_EQ(block.attribute_def_count(), std::size_t{2});

    AttributeValue value;
    value.tag_def_id = 7;
    value.value = "";

    const std::vector<CadEntity> texts =
        attribute_ops::explode_attributes_to_text({value}, block);

    ASSERT_EQ(texts.size(), std::size_t{1});
    ASSERT_EQ(texts[0].text_value(), std::string{"FIRST_DEFAULT"});
    ASSERT_NEAR(texts[0].text_height(), 0.25, 1e-9);
    return true;
}

// 6) The output order follows the value order, and every value resolves to
//    its own definition even with many definitions and reversed values.
TEST_CASE(AttributeExplode_PreservesOrderWithManyDefs) {
    constexpr int N = 2000;
    CadBlock block;
    std::vector<std::string> expected;
    expected.reserve(static_cast<std::size_t>(N));
    for (int i = 0; i < N; ++i) {
        AttributeDef def = make_def("TAG" + std::to_string(i),
                                    "DEF" + std::to_string(i), 0.25,
                                    static_cast<uint64_t>(i + 1));
        block.attribute_defs.push_back(def);
        expected.push_back("DEF" + std::to_string(i));
    }

    std::vector<AttributeValue> values;
    values.reserve(static_cast<std::size_t>(N));
    for (int i = N - 1; i >= 0; --i) {
        AttributeValue value;
        value.tag_def_id = static_cast<uint64_t>(i + 1);
        value.value = "";
        value.text_point = Point2D{static_cast<double>(i), 0.0};
        values.push_back(value);
    }

    const std::vector<CadEntity> texts =
        attribute_ops::explode_attributes_to_text(values, block);

    ASSERT_EQ(texts.size(), static_cast<std::size_t>(N));
    for (int i = 0; i < N; ++i) {
        const std::size_t index = static_cast<std::size_t>(N - 1 - i);
        ASSERT_EQ(texts[index].text_value(), expected[static_cast<std::size_t>(i)]);
        ASSERT_NEAR(texts[index].text_height(), 0.25, 1e-9);
        ASSERT_NEAR(texts[index].insert_pt().x, static_cast<double>(i), 1e-9);
    }
    return true;
}
