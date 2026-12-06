// NSCAD 2D CAD Kernel - strict field types on load, tables and attributes
//
// The loader read a field of the wrong JSON type as its default. A
// layer OUTLN saved with "locked": "yes" loaded unlocked and "visible": "no"
// loaded visible, a dim style text height "x" became 0.60 and an ATTDEF
// height "x" became 0, the legal "not given". A present field of another
// JSON type, null included, now refuses the whole file with the table's
// code (CorruptLayer, CorruptStyle, CorruptBlock, CorruptEntity) and a
// message that names the table, the record index and the field. An absent
// field still loads with its documented default, so legacy files keep
// loading.
//
// Running example: lines on layer OUTLN, a marker block MARK with ATTDEF NO
// and a MARK insert on OUTLN with the value NO = 12.
#include "test_framework.h"
#include "kernel.h"
#include "nscad/persistence.hpp"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

using namespace nscad::kernel;

namespace {

constexpr PersistenceError kLayer = PersistenceError::CorruptLayer;
constexpr PersistenceError kStyle = PersistenceError::CorruptStyle;
constexpr PersistenceError kBlock = PersistenceError::CorruptBlock;
constexpr PersistenceError kEntity = PersistenceError::CorruptEntity;

std::string quoted(const std::string& text) {
    const char q = '"';
    return q + text + q;
}

// OUTLN (layer 1), linetype BREAK, block MARK (block 0) with ATTDEF NO and
// a MARK insert on OUTLN with NO = 12.
std::string build_plan() {
    CadDatabase db;
    CadLayer outln{"OUTLN", 0xFF0000, 0.25, "CONTINUOUS", true, false};
    outln.transparency = 0.5;
    (void)db.add_layer(outln);
    CadLinetype dashed;
    dashed.name = "BREAK";
    dashed.pattern = {0.5, -0.25};
    (void)db.add_linetype(dashed);
    CadBlock mark;
    mark.name = "MARK";
    CadEntity leaf;
    leaf.become(EntityType::Line);
    leaf.start_pt() = {0.0, 0.0};
    leaf.end_pt() = {0.9, 0.0};
    mark.entities.push_back(leaf);
    AttributeDef no{"NO", "", "", 0};
    no.text_height = 2.0;
    (void)mark.add_attribute_def(no);
    (void)db.add_block(mark);
    CadEntity marker;
    marker.become(EntityType::Insert);
    marker.layer = "OUTLN";
    marker.block_name() = "MARK";
    marker.insert_pt() = {10.0, 0.0};
    AttributeValue value;
    value.tag_def_id = 1;
    value.value = "12";
    marker.attribute_values().push_back(value);
    (void)db.add_entity(marker);
    return serialize_database(db);
}

const std::string& saved_plan() {
    static const std::string plan = build_plan();
    return plan;
}

// The JSON text with the value of the first key field after anchor replaced
// (the new value is JSON text). The value ends at the next comma or at the
// line end. Returns the text unchanged when anchor or field is not found.
std::string with_field(const std::string& json, const std::string& anchor,
                       const std::string& field, const std::string& value) {
    std::string out = json;
    const std::size_t from = out.find(anchor);
    if (from == std::string::npos) return out;
    const std::string key = quoted(field) + ": ";
    const std::size_t at = out.find(key, from);
    if (at == std::string::npos) return out;
    const std::size_t start = at + key.size();
    std::size_t end = start;
    while (end < out.size() && out[end] != ',' && out[end] >= ' ') ++end;
    out.replace(start, end - start, value);
    return out;
}

struct Case {
    const char* id;          // probe id of the audit
    std::string anchor;      // text before the record
    const char* field;
    std::string value;       // JSON text
    PersistenceError error;
    const char* message;     // exact message, or nullptr to check the code only
};

// The file is refused with the code and the message, and the open drawing
// is unchanged.
bool refused(const Case& c) {
    const std::string json = with_field(saved_plan(), c.anchor, c.field, c.value);
    ASSERT_TRUE(json != saved_plan());
    CadDatabase db;
    (void)db.add_layer(CadLayer{"OUTLN", 0xFF0000, 0.25, "CONTINUOUS", true, false});
    const std::string before = serialize_database(db);
    const PersistenceResult r = deserialize_database(db, json);
    ASSERT_FALSE(r.ok);
    ASSERT_EQ(r.error, c.error);
    if (c.message != nullptr) {
        ASSERT_EQ(r.message, std::string(c.message));
    }
    ASSERT_EQ(serialize_database(db), before);
    return true;
}

bool all_refused(const std::vector<Case>& cases) {
    for (const Case& c : cases) {
        if (!refused(c)) {
            std::cerr << "  case " << c.id << " field " << c.field << std::endl;
            return false;
        }
    }
    return true;
}

std::string name_is(const char* name) {
    return quoted("name") + ": " + quoted(name);
}

} // namespace

TEST_CASE(Load_WrongTypedTableFieldRefused) {
    const std::string outln = name_is("OUTLN");
    const std::string dims = quoted("dim_styles");
    const std::string texts = quoted("text_styles");
    const std::vector<Case> cases = {
        {"L13", outln, "line_weight", quoted("x"), kLayer,
         "Layer 1 field 'line_weight': expected number"},
        {"L13b", outln, "locked", quoted("yes"), kLayer,
         "Layer 1 field 'locked': expected boolean"},
        {"L13c", outln, "line_type", "5", kLayer,
         "Layer 1 field 'line_type': expected string"},
        {"N26", outln, "visible", quoted("no"), kLayer,
         "Layer 1 field 'visible': expected boolean"},
        {"N27", outln, "transparency", "null", kLayer,
         "Layer 1 field 'transparency': expected number"},
        {"N36", name_is("CONTINUOUS"), "description", "5", kStyle,
         "Linetype 0 field 'description': expected string"},
        {"N19b", texts, "width_factor", quoted("x"), kStyle,
         "Text style 0 field 'width_factor': expected number"},
        {"N19c", texts, "font_family", "5", kStyle,
         "Text style 0 field 'font_family': expected string"},
        {"N19", dims, "text_height", quoted("x"), kStyle,
         "Dim style 0 field 'text_height': expected number"},
        // Older files carry a dim style "layer"; it goes after unit_suffix.
        {"N35", dims, "unit_suffix", quoted("") + ", " + quoted("layer") + ": 5", kStyle,
         "Dim style 0 field 'layer': expected string"},
    };
    ASSERT_TRUE(all_refused(cases));
    return true;
}

TEST_CASE(Load_WrongTypedBlockFieldRefused) {
    const std::string blocks = quoted("blocks");
    const std::string defs = quoted("attributeDefs");
    const std::vector<Case> cases = {
        {"L20b", blocks, "description", "5", kBlock,
         "Block 0 field 'description': expected string"},
        // A non-string attribute-def "tag" (for example 5) is now refused here, at
        // the read, instead of as an empty tag.
        {"N4", defs, "tag", "5", kBlock,
         "Block 0 attribute definition 0 field 'tag': expected string"},
        {"L21e", defs, "prompt", "5", kBlock,
         "Block 0 attribute definition 0 field 'prompt': expected string"},
        {"N5", defs, "default_value", "5", kBlock,
         "Block 0 attribute definition 0 field 'default_value': expected string"},
        {"N3", defs, "height", quoted("x"), kBlock,
         "Block 0 attribute definition 0 field 'height': expected number"},
    };
    ASSERT_TRUE(all_refused(cases));
    return true;
}

TEST_CASE(Load_WrongTypedAttributeValueRefused) {
    const std::string values = quoted("attributeValues");
    const std::vector<Case> cases = {
        {"L4c", values, "value", "5", kEntity,
         "Entity 0 attribute value 0 field 'value': expected string"},
        {"N42", values, "value", "null", kEntity,
         "Entity 0 attribute value 0 field 'value': expected string"},
    };
    ASSERT_TRUE(all_refused(cases));
    return true;
}

TEST_CASE(Load_AbsentFieldsKeepDefaults) {
    // A file of an older writer: only the keys without a default, plus the
    // older spellings height and arrow_size of two style fields.
    std::string json = std::string("{'format': 'nscad', 'version': '") + NSCAD_FORMAT_VERSION + "',"
        " 'layers': [{'name': 'OUTLN'}],"
        " 'linetypes': [{'name': 'BREAK', 'pattern': [0.5, -0.25]}],"
        " 'text_styles': [{'name': 'STANDARD', 'height': 2.5}],"
        " 'dim_styles': [{'name': 'STANDARD', 'arrow_size': 0.3}],"
        " 'blocks': [{'name': 'MARK', 'entities': [{'type': 'Line',"
        " 'start_pt': [0.0, 0.0], 'end_pt': [0.9, 0.0], 'fields': []}],"
        " 'attributeDefs': [{'id': 1, 'tag': 'NO'}], 'next_attribute_def_id': 2, 'fields': []}],"
        " 'entities': [{'id': 1, 'type': 'Insert', 'layer': 'OUTLN', 'block_name': 'MARK',"
        " 'insert': [10.0, 0.0], 'attributeValues': [{'tagDefId': 1}], 'fields': []}]}";
    std::replace(json.begin(), json.end(), char{39}, char{34});
    CadDatabase db;
    const PersistenceResult r = deserialize_database(db, json);
    ASSERT_TRUE(r.ok);
    const CadLayer* outln = db.get_layer("OUTLN");
    ASSERT_TRUE(outln != nullptr);
    ASSERT_EQ(outln->color_rgb, uint32_t{0xFFFFFF});
    ASSERT_NEAR(outln->line_weight, 0.25, 1e-12);
    ASSERT_EQ(outln->line_type, std::string("CONTINUOUS"));
    ASSERT_TRUE(outln->visible);
    ASSERT_FALSE(outln->locked);
    ASSERT_FALSE(outln->frozen);
    ASSERT_TRUE(outln->plottable);
    ASSERT_NEAR(outln->transparency, 0.0, 1e-12);
    const CadLinetype* dashed = db.get_linetype("BREAK");
    ASSERT_TRUE(dashed != nullptr);
    ASSERT_TRUE(dashed->description.empty());
    const CadTextStyle* text = db.get_text_style("STANDARD");
    ASSERT_TRUE(text != nullptr);
    ASSERT_EQ(text->font_family, std::string("Arial"));
    ASSERT_NEAR(text->fixed_height, 2.5, 1e-12);
    ASSERT_NEAR(text->width_factor, 1.0, 1e-12);
    ASSERT_NEAR(text->oblique_angle_rad, 0.0, 1e-12);
    ASSERT_FALSE(text->is_vertical || text->is_backwards || text->is_upside_down);
    const DimStyle* dim = db.get_dim_style("STANDARD");
    ASSERT_TRUE(dim != nullptr);
    ASSERT_NEAR(dim->text_height, 0.60, 1e-12);
    ASSERT_NEAR(dim->text_gap, 0.15, 1e-12);
    ASSERT_NEAR(dim->extension_offset, 0.10, 1e-12);
    ASSERT_NEAR(dim->extension_overshoot, 0.25, 1e-12);
    ASSERT_NEAR(dim->tick_size, 0.3, 1e-12);
    ASSERT_NEAR(dim->tier_spacing, 1.50, 1e-12);
    ASSERT_TRUE(dim->unit_suffix.empty());
    const CadBlock* mark = db.get_block("MARK");
    ASSERT_TRUE(mark != nullptr);
    ASSERT_TRUE(mark->description.empty());
    ASSERT_EQ(mark->attribute_defs.size(), std::size_t{1});
    ASSERT_TRUE(mark->attribute_defs[0].prompt.empty());
    ASSERT_TRUE(mark->attribute_defs[0].default_value.empty());
    ASSERT_NEAR(mark->attribute_defs[0].text_height, 0.0, 1e-12);
    const CadEntity* marker = db.get_entity(1);
    ASSERT_TRUE(marker != nullptr);
    ASSERT_EQ(marker->attribute_values().size(), std::size_t{1});
    ASSERT_TRUE(marker->attribute_values()[0].value.empty());
    return true;
}

TEST_CASE(Load_SavedPlanRoundTrips) {
    CadDatabase db;
    const PersistenceResult r = deserialize_database(db, saved_plan());
    ASSERT_TRUE(r.ok);
    ASSERT_EQ(serialize_database(db), saved_plan());
    const CadLayer* outln = db.get_layer("OUTLN");
    ASSERT_TRUE(outln != nullptr);
    ASSERT_NEAR(outln->transparency, 0.5, 1e-12);
    return true;
}
