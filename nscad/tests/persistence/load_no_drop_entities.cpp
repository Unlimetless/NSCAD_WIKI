// NSCAD 2D CAD Kernel - nothing dropped, truncated or zeroed on load,
// entity and attribute containers
//
// The entity loader repaired what it could not read and reported
// success: polyline bulges [0, "x", 0] or "x" lost arcs, an insert scale
// "x" or [2, 2, 9] became (1, 1), a bad dimension text point was dropped,
// a hatch outer loop that could not be read loaded empty and a bad hole
// was dropped, attribute definitions or values of another type than an
// array were ignored, and an attribute value that was not an object, had
// a bad tagDefId or a bad textPoint was skipped or zeroed. The next save
// then wrote the damaged drawing. Each of these now refuses the whole file
// with a message that names the record, the nested item and the field. An
// absent field still loads with its default, and an empty array stays
// legal.
//
// Running example: a marker block MARK (block 0) with the marker number
// attribute NO, and on layer OUTLN a polyline with one arc
// (entity 0), a marker insert at scale (2, 2) numbered 12 (entity 1), a
// line dimension with its text placed by hand (entity 2) and a fixture
// hatch with a square hole (entity 3).
#include "test_framework.h"
#include "kernel.h"
#include "nscad/persistence.hpp"
#include "nscad/hatch.hpp"
#include <cstddef>
#include <iostream>
#include <optional>
#include <string>
#include <vector>

using namespace nscad::kernel;

namespace {

constexpr PersistenceError kBlock = PersistenceError::CorruptBlock;
constexpr PersistenceError kEntity = PersistenceError::CorruptEntity;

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
    AttributeDef number{"NO", "", "", 0};
    number.text_height = 2.0;
    (void)mark.add_attribute_def(number);
    (void)db.add_block(mark);
    (void)db.add_polyline({{0.0, 0.0}, {5.0, 0.0}, {5.0, 5.0}}, std::vector<double>{0.0, 0.5, 0.0}, false,
                          "OUTLN");
    CadEntity marker;
    marker.become(EntityType::Insert);
    marker.layer = "OUTLN";
    marker.block_name() = "MARK";
    marker.insert_pt() = {10.0, 0.0};
    marker.scale() = {2.0, 2.0};
    AttributeValue value;
    value.tag_def_id = 1;
    value.value = "12";
    value.text_point = {10.5, 0.5};
    marker.attribute_values().push_back(value);
    (void)db.add_entity(marker);
    (void)db.add_dimension({0.0, 0.0}, {5.0, 0.0}, {2.5, 1.0}, "", DimensionType::Aligned, "OUTLN");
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

// The JSON text with the value of the first key field after anchor
// replaced by value (JSON text). An array or object value ends at its
// matching bracket, any other value at the next comma or the line end.
// Without a field, anchor itself is replaced by value. Returns the text
// unchanged when anchor or field is not found.
std::string edited(const std::string& json, const std::string& anchor,
                   const char* field, const std::string& value) {
    std::string out = json;
    const std::size_t from = out.find(anchor);
    if (from == std::string::npos) return out;
    if (field == nullptr) {
        out.replace(from, anchor.size(), value);
        return out;
    }
    const std::string key = quoted(field) + ": ";
    const std::size_t at = out.find(key, from);
    if (at == std::string::npos) return out;
    const std::size_t start = at + key.size();
    std::size_t end = start;
    if (start < out.size() && (out[start] == '[' || out[start] == '{')) {
        int depth = 0;
        do {
            if (out[end] == '[' || out[end] == '{') ++depth;
            if (out[end] == ']' || out[end] == '}') --depth;
            ++end;
        } while (end < out.size() && depth > 0);
    } else {
        while (end < out.size() && out[end] != ',' && out[end] >= ' ') ++end;
    }
    out.replace(start, end - start, value);
    return out;
}

struct Case {
    const char* id;          // probe id of the audit
    std::string anchor;      // text before the record, or the text to replace
    const char* field;       // nullptr: replace anchor itself
    std::string value;       // JSON text
    PersistenceError error;
    std::string message;     // exact message
};

// The file is refused with the code and the message, and the open drawing
// is unchanged.
bool refused(const Case& c) {
    const std::string json = edited(saved_plan(), c.anchor, c.field, c.value);
    ASSERT_TRUE(json != saved_plan());
    CadDatabase db;
    (void)db.add_layer(CadLayer{"OUTLN", 0xFF0000, 0.25, "CONTINUOUS", true, false});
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

// Hand-written JSON: single quotes stand for double quotes.
std::string json_of(std::string text) {
    for (char& c : text) {
        if (c == char{39}) c = char{34};
    }
    return text;
}

std::string entity(std::size_t index, const std::string& rest) {
    return "Entity " + std::to_string(index) + " " + rest;
}

const std::string kPolyline = quoted("Polyline");
const std::string kInsert = quoted("Insert");
const std::string kDimension = quoted("Dimension");
const std::string kHatch = quoted("Hatch");
const std::string kMark = quoted("MARK");
const std::string kX = quoted("x");

} // namespace

// L2, L2b, L2c, N18: bulges of another type or with a bad element used to
// leave fewer bulges or none, so the line arc became a straight segment.
TEST_CASE(Load_BadBulgesRefused) {
    const std::string msg = entity(0, "field 'bulges': expected array of numbers");
    ASSERT_TRUE(all_refused({
        {"L2", kPolyline, "bulges", "[0.0, " + kX + ", 0.0]", kEntity, msg},
        {"L2b", kPolyline, "bulges", "[" + kX + ", 0.5, 0.0]", kEntity, msg},
        {"L2c", kPolyline, "bulges", kX, kEntity, msg},
        {"N18", kPolyline, "bulges", "null", kEntity, msg},
    }));
    return true;
}

// L3, L7, N39: a bad dimension text point used to be dropped (the text
// moved to its automatic place) and a bad insert scale became (1, 1).
TEST_CASE(Load_BadScaleOrTextPointRefused) {
    ASSERT_TRUE(all_refused({
        {"L3", kDimension, "text_pt", kX, kEntity, entity(2, "field 'text_pt': expected point")},
        {"L7", kInsert, "scale", kX, kEntity, entity(1, "field 'scale': expected point")},
        {"N39", kInsert, "scale", "[2.0, 2.0, 9.0]", kEntity, entity(1, "field 'scale': expected point")},
    }));
    return true;
}

// N25, N45, L19, L19b, L19c: a hatch boundary that could not be read used
// to load empty or lose the square hole, which changed the filled area.
TEST_CASE(Load_BadHatchLoopRefused) {
    const std::string loop = entity(3, "boundary loop 0 ");
    const std::string outer = loop + "field 'outer': expected array of points";
    const std::string holes = loop + "field 'holes': expected array of point arrays";
    ASSERT_TRUE(all_refused({
        {"N25", kHatch, "boundary_loops", kX, kEntity, entity(3, "field 'boundary_loops': expected array")},
        {"loop not an object", kHatch, "boundary_loops", "[42]", kEntity, loop + "is not an object"},
        {"N45", kHatch, "outer", "null", kEntity, outer},
        {"L19c", kHatch, "outer", "[[0.0, 0.0], [10.0, " + kX + "], [10.0, 10.0], [0.0, 10.0]]", kEntity, outer},
        {"N45 holes", kHatch, "holes", kX, kEntity, loop + "field 'holes': expected array"},
        {"L19b", kHatch, "holes", "[" + kX + "]", kEntity, holes},
        {"L19", kHatch, "holes", "[[[2.0, 2.0], [4.0, " + kX + "], [4.0, 4.0], [2.0, 4.0]]]", kEntity, holes},
    }));
    return true;
}

// N23, N24, L4a, L4b, L4d: attribute containers of another type were
// ignored and a bad attribute value was skipped or zeroed, so the marker
// lost its number or showed it at the origin.
TEST_CASE(Load_BadAttributeContainerRefused) {
    const std::string value = entity(1, "attribute value 0 ");
    ASSERT_TRUE(all_refused({
        {"N23", kMark, "attributeDefs", kX, kBlock, "Block 0 field 'attributeDefs': expected array"},
        {"definition not an object", kMark, "attributeDefs", "[42]", kBlock,
         "Block 0 attribute definition 0 is not an object"},
        {"definition flags", kMark, "flags", "-1", kBlock,
         "Block 0 attribute definition 0 field 'flags': expected integer in 0..4294967295"},
        {"N24", kInsert, "attributeValues", kX, kEntity, entity(1, "field 'attributeValues': expected array")},
        {"L4d", kInsert, "attributeValues", "[42]", kEntity, value + "is not an object"},
        {"L4b", kInsert, "tagDefId", "-1", kEntity, value + "field 'tagDefId': expected unsigned integer"},
        {"L4a", kInsert, "textPoint", kX, kEntity, value + "field 'textPoint': expected point"},
    }));
    return true;
}

// Absent fields keep their defaults and empty arrays stay legal. (A hatch
// still needs boundary_ids; that rule is older and unchanged.)
TEST_CASE(Load_AbsentOrEmptyEntityFieldsStillLoad) {
    {
        const std::string json = json_of(
            "{'format': 'nscad', 'version': '" + std::string(NSCAD_FORMAT_VERSION) + "', " +
            "'blocks': [{'name': 'MARK', 'attributeDefs': [{'id': 1, 'tag': 'NO', 'height': 2.0}], "
            "'next_attribute_def_id': 2, 'fields': []}], " +
            "'entities': [" +
            "{'id': 1, 'type': 'Polyline', 'points': [[0.0, 0.0], [5.0, 0.0]], 'fields': []}, " +
            "{'id': 2, 'type': 'Insert', 'block_name': 'MARK', 'insert': [10.0, 0.0], " +
            "'attributeValues': [{'tagDefId': 1, 'value': '12'}], 'fields': []}, " +
            "{'id': 3, 'type': 'Dimension', 'origin1': [0.0, 0.0], 'origin2': [5.0, 0.0], " +
            "'dim_p1': [0.0, 0.0], 'dim_p2': [5.0, 0.0], 'measured_value': 5.0, 'fields': []}, " +
            "{'id': 4, 'type': 'Hatch', 'pattern_id': 'SOLID', 'boundary_ids': [], " +
            "'boundary_loops': [{'outer': [[0.0, 0.0], [10.0, 0.0], [10.0, 10.0], [0.0, 10.0]]}], 'fields': []}]}");
        CadDatabase db;
        const PersistenceResult r = deserialize_database(db, json);
        if (!r.ok) std::cerr << "  " << r.message << std::endl;
        ASSERT_TRUE(r.ok);
        const CadEntity* segment = db.get_entity(1);
        const CadEntity* marker = db.get_entity(2);
        const CadEntity* dim = db.get_entity(3);
        const CadEntity* fixture = db.get_entity(4);
        ASSERT_TRUE(segment != nullptr && marker != nullptr && dim != nullptr && fixture != nullptr);
        ASSERT_TRUE(segment->bulges().empty());
        ASSERT_NEAR(marker->scale().x, 1.0, 1e-12);
        ASSERT_NEAR(marker->scale().y, 1.0, 1e-12);
        ASSERT_EQ(marker->attribute_values().size(), std::size_t{1});
        ASSERT_NEAR(marker->attribute_values()[0].text_point.x, 0.0, 1e-12);
        ASSERT_NEAR(marker->attribute_values()[0].text_point.y, 0.0, 1e-12);
        ASSERT_FALSE(dim->text_pt().has_value());
        ASSERT_EQ(fixture->hatch().boundary_loops.size(), std::size_t{1});
        ASSERT_TRUE(fixture->hatch().boundary_loops[0].holes.empty());
    }
    {
        std::string json = edited(saved_plan(), kPolyline, "bulges", "[]");
        json = edited(json, kInsert, "attributeValues", "[]");
        json = edited(json, kHatch, "holes", "[]");
        CadDatabase db;
        ASSERT_TRUE(deserialize_database(db, json).ok);
        const CadEntity* segment = db.get_entity(1);
        const CadEntity* marker = db.get_entity(2);
        const CadEntity* fixture = db.get_entity(4);
        ASSERT_TRUE(segment != nullptr && marker != nullptr && fixture != nullptr);
        ASSERT_TRUE(segment->bulges().empty());
        ASSERT_TRUE(marker->attribute_values().empty());
        ASSERT_TRUE(fixture->hatch().boundary_loops[0].holes.empty());
    }
    return true;
}

TEST_CASE(Load_SavedEntityPlanWithContainersRoundTrips) {
    CadDatabase db;
    ASSERT_TRUE(deserialize_database(db, saved_plan()).ok);
    ASSERT_EQ(serialize_database(db), saved_plan());
    const CadEntity* marker = db.get_entity(2);
    ASSERT_TRUE(marker != nullptr);
    ASSERT_NEAR(marker->scale().x, 2.0, 1e-12);
    ASSERT_EQ(marker->attribute_values().size(), std::size_t{1});
    ASSERT_NEAR(marker->attribute_values()[0].text_point.x, 10.5, 1e-12);
    return true;
}
