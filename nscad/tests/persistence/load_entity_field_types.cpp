// NSCAD 2D CAD Kernel - strict field types on load, entity records
//
// The loader read an entity field of the wrong JSON type as its
// default: a text height "large" became 1.0, a closed "yes" an open
// polyline, a layer 5 or null layer "0" and a hatch pattern 5 SOLID. A
// present field of another JSON type, null included, now refuses the whole
// file with CorruptEntity (CorruptBlock inside a block) and a message that
// names the entity index and the field, for example
// "Entity 0 field 'height': expected number". An absent field still loads
// with its documented default, so legacy files keep loading.
//
// Running example: one plan on layer OUTLN with a space label, lines, a
// marker insert, a dimension, a hatch, a note, a leader, an arc, an ellipse
// and a filled space outline (entities 0 to 9 in that order).
#include "test_framework.h"
#include "kernel.h"
#include "nscad/persistence.hpp"
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

using namespace nscad::kernel;

namespace {

constexpr PersistenceError kEntity = PersistenceError::CorruptEntity;
constexpr PersistenceError kBlock = PersistenceError::CorruptBlock;

std::string quoted(const std::string& text) {
    const char q = '"';
    return q + text + q;
}

std::string build_plan() {
    CadDatabase db;
    (void)db.add_layer(CadLayer{"OUTLN", 0xFF0000, 0.25, "CONTINUOUS", true, false});
    CadBlock mark;
    mark.name = "MARK";
    CadEntity leaf;
    leaf.become(EntityType::Line);
    leaf.start_pt() = {0.0, 0.0};
    leaf.end_pt() = {0.9, 0.0};
    mark.entities.push_back(leaf);
    (void)db.add_block(mark);
    (void)db.add_text({0.0, 0.0}, "LABEL", 2.5, 0.0, TextHAlign::Left, TextVAlign::Baseline, "OUTLN");
    (void)db.add_polyline({{0.0, 0.0}, {5.0, 0.0}, {5.0, 5.0}}, false, "OUTLN");
    CadEntity marker;
    marker.become(EntityType::Insert);
    marker.layer = "OUTLN";
    marker.block_name() = "MARK";
    marker.insert_pt() = {10.0, 0.0};
    (void)db.add_entity(marker);
    (void)db.add_dimension({0.0, 0.0}, {5.0, 0.0}, {2.5, 1.0}, "", DimensionType::Aligned, "OUTLN");
    HatchKernel hk;
    PolygonWithHoles fixture;
    fixture.outer.vertices = {{0.0, 0.0}, {4.0, 0.0}, {4.0, 4.0}, {0.0, 4.0}};
    hk.boundary_loops.push_back(fixture);
    (void)db.add_hatch_baked(hk, "OUTLN");
    (void)db.add_mtext({0.0, 20.0}, "NOT", 1.0, 10.0, 0.0, TextHAlign::Left, TextVAlign::Top, "OUTLN");
    (void)db.add_leader({{0.0, 30.0}, {5.0, 35.0}}, "OK", 0.3, 0.7, "OUTLN");
    (void)db.add_arc({20.0, 0.0}, 3.0, 0.0, 1.5, "OUTLN");
    (void)db.add_ellipse({30.0, 0.0}, {4.0, 0.0}, 0.5, 0.0, 0.0, "OUTLN");
    CadEntity outline;
    outline.become(EntityType::Polyline);
    outline.layer = "OUTLN";
    outline.is_closed() = true;
    outline.fill() = true;
    outline.points() = {{40.0, 0.0}, {44.0, 0.0}, {44.0, 3.0}, {40.0, 3.0}};
    (void)db.add_entity(outline);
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
    const char* message;     // exact message
    const char* field2;      // optional second field of the same record, or nullptr
    std::string value2;
};

// The file is refused with the code and the message, and the open drawing
// is unchanged.
bool refused(const Case& c) {
    std::string json = with_field(saved_plan(), c.anchor, c.field, c.value);
    ASSERT_TRUE(json != saved_plan());
    if (c.field2 != nullptr) {
        const std::string first = json;
        json = with_field(first, c.anchor, c.field2, c.value2);
        ASSERT_TRUE(json != first);
    }
    CadDatabase db;
    (void)db.add_layer(CadLayer{"OUTLN", 0xFF0000, 0.25, "CONTINUOUS", true, false});
    const std::string before = serialize_database(db);
    const PersistenceResult r = deserialize_database(db, json);
    ASSERT_FALSE(r.ok);
    ASSERT_EQ(r.error, c.error);
    ASSERT_EQ(r.message, std::string(c.message));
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

std::string type_is(const char* type) {
    return quoted("type") + ": " + quoted(type);
}

} // namespace

TEST_CASE(Load_WrongTypedEntityFieldRefused) {
    const std::string text = type_is("Text");
    const std::string poly = type_is("Polyline");
    const std::string insert = type_is("Insert");
    const std::string dim = type_is("Dimension");
    const std::string hatch = type_is("Hatch");
    const std::string mtext = type_is("MText");
    const std::string leader = type_is("Leader");
    const std::string arc = type_is("Arc");
    const std::string ellipse = type_is("Ellipse");
    const std::string outline = quoted("fill") + ": true";
    const std::vector<Case> cases = {
        {"L1", text, "height", quoted("large"), kEntity,
         "Entity 0 field 'height': expected number", nullptr, ""},
        {"L12", text, "layer", "5", kEntity,
         "Entity 0 field 'layer': expected string", nullptr, ""},
        {"L12b", text, "line_weight", quoted("x"), kEntity,
         "Entity 0 field 'line_weight': expected number", nullptr, ""},
        {"L12c", text, "line_type", "5", kEntity,
         "Entity 0 field 'line_type': expected string", nullptr, ""},
        {"N30", text, "layer", "null", kEntity,
         "Entity 0 field 'layer': expected string", nullptr, ""},
        {"N31", text, "line_weight", "null", kEntity,
         "Entity 0 field 'line_weight': expected number", nullptr, ""},
        {"N1", text, "text", "5", kEntity,
         "Entity 0 field 'text': expected string", nullptr, ""},
        {"N13", text, "rotation", quoted("x"), kEntity,
         "Entity 0 field 'rotation': expected number", nullptr, ""},
        {"L14", poly, "closed", quoted("yes"), kEntity,
         "Entity 1 field 'closed': expected boolean", nullptr, ""},
        {"N44", insert, "block_name", "5", kEntity,
         "Entity 2 field 'block_name': expected string", nullptr, ""},
        {"N34", insert, "rotation", quoted("x"), kEntity,
         "Entity 2 field 'rotation': expected number", nullptr, ""},
        {"L17", dim, "measured_value", quoted("x"), kEntity,
         "Entity 3 field 'measured_value': expected number", nullptr, ""},
        {"N14", dim, "text_height", quoted("x"), kEntity,
         "Entity 3 field 'text_height': expected number", nullptr, ""},
        {"N15", dim, "rotation_rad", quoted("x"), kEntity,
         "Entity 3 field 'rotation_rad': expected number", nullptr, ""},
        {"N28", dim, "has_custom_rotation", quoted("yes"), kEntity,
         "Entity 3 field 'has_custom_rotation': expected boolean", nullptr, ""},
        {"N40", dim, "text_override", "5", kEntity,
         "Entity 3 field 'text_override': expected string", nullptr, ""},
        {"N41", dim, "dim_style_name", "5", kEntity,
         "Entity 3 field 'dim_style_name': expected string", nullptr, ""},
        {"L18", hatch, "pattern_id", "5", kEntity,
         "Entity 4 field 'pattern_id': expected string", nullptr, ""},
        {"L18b", hatch, "scale", quoted("x"), kEntity,
         "Entity 4 field 'scale': expected number", nullptr, ""},
        {"N16", hatch, "angle_rad", quoted("x"), kEntity,
         "Entity 4 field 'angle_rad': expected number", nullptr, ""},
        // Two bad fields: the message names the first one read.
        {"L15", mtext, "height", quoted("x"), kEntity,
         "Entity 5 field 'height': expected number", "width", quoted("y")},
        {"N2", mtext, "text", "5", kEntity,
         "Entity 5 field 'text': expected string", nullptr, ""},
        {"L16", leader, "arrow_size", quoted("x"), kEntity,
         "Entity 6 field 'height': expected number", "height", quoted("y")},
        {"N43", leader, "text", "5", kEntity,
         "Entity 6 field 'text': expected string", nullptr, ""},
        {"N10", arc, "start_angle", quoted("x"), kEntity,
         "Entity 7 field 'start_angle': expected number", nullptr, ""},
        {"N11", arc, "radius", quoted("x"), kEntity,
         "Entity 7 field 'radius': expected number", nullptr, ""},
        {"N12", ellipse, "axis_ratio", quoted("x"), kEntity,
         "Entity 8 field 'axis_ratio': expected number", nullptr, ""},
        {"N9", outline, "fill", quoted("yes"), kEntity,
         "Entity 9 field 'fill': expected boolean", nullptr, ""},
    };
    ASSERT_TRUE(all_refused(cases));
    return true;
}

// Fields that were already range checked now name themselves too, and a
// block entity names its block.
TEST_CASE(Load_EntityMessageNamesField) {
    const std::string text = type_is("Text");
    const std::string dim = type_is("Dimension");
    const std::vector<Case> cases = {
        {"color", text, "color_rgb", quoted("x"), kEntity,
         "Entity 0 field 'color_rgb': expected integer in 0..4294967295", nullptr, ""},
        {"halign", text, "halign", quoted("x"), kEntity,
         "Entity 0 field 'halign': expected integer in 0..255", nullptr, ""},
        {"precision", dim, "precision", "300", kEntity,
         "Entity 3 field 'precision': expected integer in 0..255", nullptr, ""},
        {"type", text, "type", quoted("Mark"), kEntity,
         "Entity 0 field 'type': expected entity type name", nullptr, ""},
        {"block", quoted("blocks"), "line_weight", quoted("x"), kBlock,
         "Block 0 entity 0 field 'line_weight': expected number", nullptr, ""},
    };
    ASSERT_TRUE(all_refused(cases));
    return true;
}

TEST_CASE(Load_AbsentEntityFieldsKeepDefaults) {
    // A file of an older writer: only the keys without a default (and a
    // text, which an empty label would fail validation without), plus the
    // older hatch spellings pattern_angle and pattern_scale.
    std::string json = std::string("{'format': 'nscad', 'version': '") + NSCAD_FORMAT_VERSION + "',"
        " 'entities': ["
        "{'id': 1, 'type': 'Text', 'insert': [0.0, 0.0], 'text': 'LABEL', 'fields': []},"
        "{'id': 2, 'type': 'MText', 'insert': [0.0, 20.0], 'text': 'NOT', 'fields': []},"
        "{'id': 3, 'type': 'Leader', 'points': [[0.0, 30.0], [5.0, 35.0]], 'fields': []},"
        "{'id': 4, 'type': 'Polyline', 'points': [[0.0, 0.0], [5.0, 0.0], [5.0, 5.0]], 'fields': []},"
        "{'id': 5, 'type': 'Dimension', 'origin1': [0.0, 0.0], 'origin2': [5.0, 0.0],"
        " 'dim_p1': [0.0, 0.0], 'dim_p2': [5.0, 0.0], 'fields': []},"
        "{'id': 6, 'type': 'Hatch', 'pattern_angle': 0.5, 'pattern_scale': 2.0,"
        " 'boundary_ids': [],"
        " 'boundary_loops': [{'outer': [[0.0, 0.0], [4.0, 0.0], [4.0, 4.0], [0.0, 4.0]]}], 'fields': []}]}";
    std::replace(json.begin(), json.end(), char{39}, char{34});
    CadDatabase db;
    const PersistenceResult r = deserialize_database(db, json);
    ASSERT_TRUE(r.ok);
    const CadEntity* label = db.get_entity(1);
    ASSERT_TRUE(label != nullptr);
    ASSERT_EQ(label->layer, std::string("0"));
    ASSERT_EQ(label->color_rgb, COLOR_BYLAYER);
    ASSERT_NEAR(label->line_weight, LINEWEIGHT_BYLAYER, 1e-12);
    ASSERT_EQ(label->line_type, std::string("BYLAYER"));
    ASSERT_NEAR(label->text_height(), 1.0, 1e-12);
    ASSERT_NEAR(label->rotation_rad(), 0.0, 1e-12);
    const CadEntity* note = db.get_entity(2);
    ASSERT_TRUE(note != nullptr);
    ASSERT_NEAR(note->text_height(), 0.60, 1e-12);
    ASSERT_NEAR(note->mtext_width(), 0.0, 1e-12);
    const CadEntity* arrow = db.get_entity(3);
    ASSERT_TRUE(arrow != nullptr);
    ASSERT_NEAR(arrow->text_height(), 0.60, 1e-12);
    ASSERT_NEAR(arrow->arrow_size(), 0.20, 1e-12);
    const CadEntity* segment = db.get_entity(4);
    ASSERT_TRUE(segment != nullptr);
    ASSERT_FALSE(segment->is_closed());
    ASSERT_FALSE(segment->fill());
    const CadEntity* dim = db.get_entity(5);
    ASSERT_TRUE(dim != nullptr);
    ASSERT_FALSE(dim->has_custom_text_rotation());
    ASSERT_TRUE(dim->text_override().empty());
    ASSERT_TRUE(dim->dim_style_name().empty());
    ASSERT_NEAR(dim->text_height(), 0.0, 1e-12);
    const CadEntity* fixture = db.get_entity(6);
    ASSERT_TRUE(fixture != nullptr);
    ASSERT_EQ(fixture->hatch().pattern_id, std::string("SOLID"));
    ASSERT_NEAR(fixture->hatch().angle_rad, 0.5, 1e-12);
    ASSERT_NEAR(fixture->hatch().scale, 2.0, 1e-12);
    return true;
}

TEST_CASE(Load_SavedEntityPlanRoundTrips) {
    CadDatabase db;
    const PersistenceResult r = deserialize_database(db, saved_plan());
    ASSERT_TRUE(r.ok);
    ASSERT_TRUE(db.get_entity(10) != nullptr);
    ASSERT_EQ(serialize_database(db), saved_plan());
    return true;
}
