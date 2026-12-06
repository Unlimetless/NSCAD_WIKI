// NSCAD 2D CAD Kernel - keys the writer never writes refused on load
//
// The loader used to ignore a key it did not read, so a typo such
// as "lokced" for "locked" loaded the layer unlocked and the next save
// dropped the key: the value was lost in silence. A key is now refused
// unless the writer writes it for that kind of object or it is an older
// spelling the loader still reads. The message names the record and the
// key, and the open drawing is unchanged.
//
// Running example: layer OUTLN (layer 1), linetype BREAK (linetype 6,
// after the six built-ins), text style HEADER (text style 1), dim style
// METRIC (dim style 1) and a marker block MARK (block 0) with the marker
// number attribute NO. The plan also holds one entity of
// every type, entities 0 to 10: polyline with bulges, arc, circle,
// ellipse, text, the marker MARK with marker number 12, an aligned and an
// ordinate dimension, mtext, a leader with an extra tip and a fixture
// hatch with a square hole.
#include "test_framework.h"
#include "kernel.h"
#include "nscad/persistence.hpp"
#include <cstddef>
#include <iostream>
#include <string>
#include <vector>

using namespace nscad::kernel;

namespace {

std::string quoted(const std::string& text) {
    const char q = '"';
    return q + text + q;
}

std::string build_plan() {
    CadDatabase db;
    (void)db.add_layer(CadLayer{"OUTLN", 0xFF0000, 0.25, "CONTINUOUS", true, false});
    CadLinetype dashed;
    dashed.name = "BREAK";
    dashed.pattern = {0.5, -0.25};
    (void)db.add_linetype(dashed);
    CadTextStyle header_style;
    header_style.name = "HEADER";
    (void)db.add_text_style(header_style);
    DimStyle metric_style;
    metric_style.name = "METRIC";
    (void)db.add_dim_style(metric_style);
    CadBlock mark;
    mark.name = "MARK";
    CadEntity leaf;
    leaf.become(EntityType::Line);
    leaf.start_pt() = {0.0, 0.0};
    leaf.end_pt() = {0.9, 0.0};
    mark.entities.push_back(leaf);
    AttributeDef number{"NO", "", "", 0};
    number.text_height = 2.0;
    (void)mark.add_attribute_def(number);
    (void)db.add_block(mark);
    (void)db.add_polyline({{0.0, 0.0}, {5.0, 0.0}, {5.0, 5.0}}, std::vector<double>{0.0, 0.5, 0.0}, false,
                          "OUTLN");
    (void)db.add_arc({0.0, 0.0}, 2.0, 0.0, 1.5, "OUTLN");
    (void)db.add_circle({3.0, 3.0}, 1.0, "OUTLN");
    (void)db.add_ellipse({6.0, 6.0}, {2.0, 0.0}, 0.5);
    (void)db.add_text({1.0, 8.0}, "LABEL", 0.5);
    CadEntity marker;
    marker.become(EntityType::Insert);
    marker.layer = "OUTLN";
    marker.block_name() = "MARK";
    marker.insert_pt() = {10.0, 0.0};
    AttributeValue value;
    value.tag_def_id = 1;
    value.value = "12";
    value.text_point = {10.5, 0.5};
    marker.attribute_values().push_back(value);
    (void)db.add_entity(marker);
    (void)db.add_dimension({0.0, 0.0}, {5.0, 0.0}, {2.5, 1.0}, "", DimensionType::Aligned, "OUTLN");
    (void)Dimension::measure_ordinate(db, {0.0, 0.0}, {5.0, 3.0}, {8.0, 6.0}, OrdinateAxis::X);
    (void)db.add_mtext({1.0, 12.0}, "NOT", 0.5, 4.0);
    (void)db.add_leader({{0.0, 30.0}, {5.0, 35.0}}, {{0.0, 32.0}}, "OK");
    HatchKernel fixture;
    PolygonWithHoles area;
    area.outer.vertices = {{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}};
    Polygon2D square_hole;
    square_hole.vertices = {{2.0, 2.0}, {4.0, 2.0}, {4.0, 4.0}, {2.0, 4.0}};
    area.holes.push_back(square_hole);
    fixture.boundary_loops.push_back(area);
    (void)db.add_hatch_baked(fixture, "OUTLN");
    return serialize_database(db);
}

const std::string& saved_plan() {
    static const std::string plan = build_plan();
    return plan;
}

// The saved plan with "key": value inserted right after the first
// occurrence of anchor (a complete "key": value pair of the plan), or
// right before it when before is set.
std::string with_key(const std::string& anchor, const std::string& key, const std::string& value = "1",
                     bool before = false) {
    std::string json = saved_plan();
    const std::size_t at = json.find(anchor);
    if (at == std::string::npos) return json;
    if (before) {
        json.insert(at, quoted(key) + ": " + value + ", ");
    } else {
        json.insert(at + anchor.size(), ", " + quoted(key) + ": " + value);
    }
    return json;
}

std::string pair(const std::string& key, const std::string& text) {
    return quoted(key) + ": " + quoted(text);
}

struct Case {
    const char* id;
    std::string anchor;
    const char* key;          // the inserted key
    PersistenceError error;
    std::string message;      // exact message
    bool before{false};       // insert before anchor
};

// The file is refused with the code and the message, and the open drawing
// is unchanged.
bool refused(const Case& c) {
    const std::string json = with_key(c.anchor, c.key, "1", c.before);
    ASSERT_TRUE(json != saved_plan());
    CadDatabase db;
    (void)db.add_layer(CadLayer{"PROFILE", 0x00FF00, 0.25, "CONTINUOUS", true, false});
    const std::string before = serialize_database(db);
    const PersistenceResult r = deserialize_database(db, json);
    ASSERT_FALSE(r.ok);
    ASSERT_EQ(r.error, c.error);
    ASSERT_EQ(r.message, c.message);
    ASSERT_EQ(serialize_database(db), before);
    return true;
}

bool all_refused(const std::vector<Case>& cases) {
    for (const Case& c : cases) {
        if (!refused(c)) {
            std::cerr << "  case " << c.id << std::endl;
            return false;
        }
    }
    return true;
}

constexpr PersistenceError kLayer = PersistenceError::CorruptLayer;
constexpr PersistenceError kStyle = PersistenceError::CorruptStyle;
constexpr PersistenceError kBlock = PersistenceError::CorruptBlock;
constexpr PersistenceError kEntity = PersistenceError::CorruptEntity;

} // namespace

// A key of another object ("layer" belongs to dim styles and entities) is
// unknown at the top level too.
TEST_CASE(Load_UnknownDocumentKeyRefused) {
    ASSERT_TRUE(all_refused({
        {"document", pair("format", "nscad"), "layer", PersistenceError::InvalidJson,
         "Document has an unknown key 'layer'"},
    }));
    return true;
}

// Each table record and the block record refuse a key outside their own
// list; a key of another record kind is refused as well.
TEST_CASE(Load_UnknownTableKeyRefused) {
    ASSERT_TRUE(all_refused({
        {"layer typo", pair("name", "OUTLN"), "lokced", kLayer, "Layer 1 has an unknown key 'lokced'"},
        {"linetype typo", pair("name", "BREAK"), "patern", kStyle, "Linetype 6 has an unknown key 'patern'"},
        {"dim key in text style", pair("name", "HEADER"), "text_height", kStyle,
         "Text style 1 has an unknown key 'text_height'"},
        {"text key in dim style", pair("name", "METRIC"), "height", kStyle,
         "Dim style 1 has an unknown key 'height'"},
        {"block typo", pair("name", "MARK"), "base", kBlock, "Block 0 has an unknown key 'base'"},
    }));
    return true;
}

// Every entity type refuses a typo and a key of another type; the line
// inside block MARK is refused as a block entity.
TEST_CASE(Load_UnknownEntityKeyRefused) {
    ASSERT_TRUE(all_refused({
        {"arc key on a line", pair("type", "Line"), "radius", kBlock, "Block 0 entity 0 has an unknown key 'radius'"},
        {"polyline", pair("type", "Polyline"), "bulge", kEntity, "Entity 0 has an unknown key 'bulge'"},
        {"arc", pair("type", "Arc"), "start", kEntity, "Entity 1 has an unknown key 'start'"},
        {"circle", pair("type", "Circle"), "points", kEntity, "Entity 2 has an unknown key 'points'"},
        {"ellipse", pair("type", "Ellipse"), "ratio", kEntity, "Entity 3 has an unknown key 'ratio'"},
        {"text", pair("type", "Text"), "width", kEntity, "Entity 4 has an unknown key 'width'"},
        {"insert", pair("type", "Insert"), "block", kEntity, "Entity 5 has an unknown key 'block'"},
        {"dimension", pair("type", "Dimension"), "dim_style", kEntity, "Entity 6 has an unknown key 'dim_style'"},
        {"mtext", pair("type", "MText"), "tips", kEntity, "Entity 8 has an unknown key 'tips'"},
        {"leader", pair("type", "Leader"), "tip", kEntity, "Entity 9 has an unknown key 'tip'"},
        {"hatch", pair("type", "Hatch"), "pattern", kEntity, "Entity 10 has an unknown key 'pattern'"},
    }));
    return true;
}

// Attribute definitions, attribute values and hatch loops refuse a key
// outside their own list.
TEST_CASE(Load_UnknownNestedKeyRefused) {
    ASSERT_TRUE(all_refused({
        {"attribute definition", pair("tag", "NO"), "promt", kBlock,
         "Block 0 attribute definition 0 has an unknown key 'promt'"},
        {"attribute value", pair("value", "12"), "text_point", kEntity,
         "Entity 5 attribute value 0 has an unknown key 'text_point'"},
        {"hatch loop", quoted("outer"), "hole", kEntity, "Entity 10 boundary loop 0 has an unknown key 'hole'", true},
    }));
    return true;
}

// The older spellings the loader still reads keep loading.
TEST_CASE(Load_LegacyKeysStillLoad) {
    for (const char* key : {"pattern_angle", "pattern_scale"}) {
        CadDatabase db;
        ASSERT_TRUE(deserialize_database(db, with_key(pair("type", "Hatch"), key, "0.5")).ok);
    }
    for (const char* key : {"height", "oblique_angle"}) {
        CadDatabase db;
        ASSERT_TRUE(deserialize_database(db, with_key(pair("name", "HEADER"), key, "0.5")).ok);
    }
    for (const char* key : {"extension_line_offset", "extension_line_extend", "arrow_size"}) {
        CadDatabase db;
        ASSERT_TRUE(deserialize_database(db, with_key(pair("name", "METRIC"), key, "0.5")).ok);
    }
    return true;
}

// Every key the writer writes is accepted: the saved plan round-trips.
// It holds the optional keys too: bulges, text_pt, the
// ordinate keys, tips and attributeValues.
TEST_CASE(Load_SavedKeysAccepted) {
    for (const char* key : {"bulges", "text_pt", "ordinate_axis", "ordinate_datum", "tips", "attributeValues"}) {
        ASSERT_TRUE(saved_plan().find(quoted(key)) != std::string::npos);
    }
    CadDatabase db;
    ASSERT_TRUE(deserialize_database(db, saved_plan()).ok);
    ASSERT_EQ(serialize_database(db), saved_plan());
    ASSERT_EQ(db.entities().size(), std::size_t{11});
    return true;
}
