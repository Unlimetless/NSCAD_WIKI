// NSCAD 2D CAD Kernel - nothing dropped, truncated or zeroed on load,
// points, sections and table records
//
// The loader repaired what it could not read and reported
// success: a point ["x", 7] became (0, 7) and [1, 2, 3] became (1, 2), a
// section of another type ("entities": {}) was ignored, a table record
// that was not an object or had an empty name was skipped, a block base
// point "x" became the origin, block entities "x" an empty block and a
// linetype pattern [0.5, "x"] was cut to [0.5]. The next save then wrote
// the damaged drawing. Each of these now refuses the whole file with the
// table's code and a message that names the record and the field. An
// absent section, record field or block field still loads with its
// default, and an empty array stays legal.
//
// Running example: layer OUTLN (layer 1), dashed linetype BREAK
// (linetype 6, after the six built-ins), a marker block MARK (block 0) with base point (0.5, 0) and
// a space label LABEL on OUTLN (entity 0).
#include "test_framework.h"
#include "kernel.h"
#include "nscad/persistence.hpp"
#include <cstddef>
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

std::string build_plan() {
    CadDatabase db;
    (void)db.add_layer(CadLayer{"OUTLN", 0xFF0000, 0.25, "CONTINUOUS", true, false});
    CadLinetype dashed;
    dashed.name = "BREAK";
    dashed.pattern = {0.5, -0.25};
    (void)db.add_linetype(dashed);
    CadBlock mark;
    mark.name = "MARK";
    mark.base_point = {0.5, 0.0};
    CadEntity leaf;
    leaf.become(EntityType::Line);
    leaf.start_pt() = {0.0, 0.0};
    leaf.end_pt() = {0.9, 0.0};
    mark.entities.push_back(leaf);
    (void)db.add_block(mark);
    (void)db.add_text({0.0, 0.0}, "LABEL", 2.5, 0.0, TextHAlign::Left, TextVAlign::Baseline, "OUTLN");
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

std::string name_is(const char* name) {
    return quoted("name") + ": " + quoted(name);
}

std::string invalid(const char* table, std::size_t index, KernelError err) {
    return std::string(table) + " " + std::to_string(index) + " is invalid: " + to_string(err);
}

// The root key of a section (two spaces of indent), not a block's key.
std::string section(const char* key) {
    return std::string(1, char{10}) + "  " + quoted(key);
}

} // namespace

TEST_CASE(Load_BadPointRefused) {
    const std::string text = quoted("type") + ": " + quoted("Text");
    const std::string blocks = quoted("blocks");
    const std::vector<Case> cases = {
        {"L11", text, "insert", "[" + quoted("x") + ", 7.0]", kEntity,
         "Entity 0 field 'insert': expected point"},
        {"N17", text, "insert", "[1.0, 2.0, 3.0]", kEntity,
         "Entity 0 field 'insert': expected point"},
        {"L20", blocks, "base_point", quoted("x"), kBlock,
         "Block 0 field 'base_point': expected point"},
    };
    ASSERT_TRUE(all_refused(cases));
    return true;
}

TEST_CASE(Load_BadSectionRefused) {
    const std::vector<Case> cases = {
        {"L35", section("layers"), "layers", "{}", kLayer,
         "Section 'layers': expected array"},
        {"N37b", section("linetypes"), "linetypes", quoted("x"), kStyle,
         "Section 'linetypes': expected array"},
        {"N37", section("text_styles"), "text_styles", "{}", kStyle,
         "Section 'text_styles': expected array"},
        {"null", section("dim_styles"), "dim_styles", "null", kStyle,
         "Section 'dim_styles': expected array"},
        {"L36c", section("blocks"), "blocks", quoted("x"), kBlock,
         "Section 'blocks': expected array"},
        {"L36", section("entities"), "entities", "{" + quoted("x") + ": 1}", kEntity,
         "Section 'entities': expected array"},
    };
    ASSERT_TRUE(all_refused(cases));
    return true;
}

TEST_CASE(Load_BadTableRecordRefused) {
    const std::string first_layer = quoted("layers") + ": [";
    const std::string first_linetype = quoted("linetypes") + ": [";
    const std::string first_dim_style = quoted("dim_styles") + ": [";
    const std::vector<Case> cases = {
        {"L30", name_is("OUTLN"), "name", quoted(""), kLayer,
         "Layer 1 has an invalid name"},
        {"L31", first_layer, nullptr, first_layer + "42, ", kLayer,
         "Layer 0 is not an object"},
        {"L32", name_is("BREAK"), "name", quoted(""), kStyle,
         invalid("Linetype", 6, KernelError::InvalidLinetype)},
        {"N20", first_linetype, nullptr, first_linetype + "42, ", kStyle,
         "Linetype 0 is not an object"},
        {"L32b", quoted("text_styles"), "name", quoted(""), kStyle,
         invalid("Text style", 0, KernelError::InvalidTextStyle)},
        {"L32c", first_dim_style, nullptr, first_dim_style + "42, ", kStyle,
         "Dim style 0 is not an object"},
        {"block", quoted("blocks") + ": [", nullptr, quoted("blocks") + ": [42, ", kBlock,
         "Block 0 is not an object"},
    };
    ASSERT_TRUE(all_refused(cases));
    return true;
}

TEST_CASE(Load_BadBlockOrPatternRefused) {
    const std::string blocks = quoted("blocks");
    const std::string dashed = name_is("BREAK");
    const std::vector<Case> cases = {
        {"N22", blocks, "entities", quoted("x"), kBlock,
         "Block 0 field 'entities': expected array"},
        {"L40", dashed, "pattern", "[0.5, " + quoted("x") + "]", kStyle,
         "Linetype 6 field 'pattern': expected array of numbers"},
        {"L40b", dashed, "pattern", quoted("x"), kStyle,
         "Linetype 6 field 'pattern': expected array of numbers"},
    };
    ASSERT_TRUE(all_refused(cases));
    return true;
}

TEST_CASE(Load_AbsentOrEmptySectionsAndFieldsStillLoad) {
    const std::string fresh = serialize_database(CadDatabase{});
    const std::string head = std::string("{") + quoted("format") + ": " + quoted("nscad") + ", " +
                             quoted("version") + ": " + quoted(NSCAD_FORMAT_VERSION);
    // No section at all: the tables of a new document.
    {
        CadDatabase db;
        ASSERT_TRUE(deserialize_database(db, head + "}").ok);
        ASSERT_EQ(serialize_database(db), fresh);
    }
    // Every section an empty array: the same tables.
    {
        std::string json = head;
        for (const char* key : {"layers", "linetypes", "text_styles", "dim_styles", "blocks", "entities"}) {
            json += ", " + quoted(key) + ": []";
        }
        CadDatabase db;
        ASSERT_TRUE(deserialize_database(db, json + "}").ok);
        ASSERT_EQ(serialize_database(db), fresh);
    }
    // A block without base point or entities and a linetype without a
    // pattern keep their defaults.
    {
        const std::string json = head + ", " + quoted("linetypes") + ": [{" + name_is("BREAK") + "}], " +
                                 quoted("blocks") + ": [{" + name_is("MARK") + ", " + quoted("next_attribute_def_id") +
                                 ": 1, " + quoted("fields") + ": []}]}";
        CadDatabase db;
        ASSERT_TRUE(deserialize_database(db, json).ok);
        const CadLinetype* dashed = db.get_linetype("BREAK");
        ASSERT_TRUE(dashed != nullptr);
        ASSERT_TRUE(dashed->pattern.empty());
        const CadBlock* mark = db.get_block("MARK");
        ASSERT_TRUE(mark != nullptr);
        ASSERT_NEAR(mark->base_point.x, 0.0, 1e-12);
        ASSERT_NEAR(mark->base_point.y, 0.0, 1e-12);
        ASSERT_TRUE(mark->entities.empty());
    }
    return true;
}

TEST_CASE(Load_SavedTablePlanRoundTrips) {
    CadDatabase db;
    ASSERT_TRUE(deserialize_database(db, saved_plan()).ok);
    ASSERT_EQ(serialize_database(db), saved_plan());
    const CadBlock* mark = db.get_block("MARK");
    ASSERT_TRUE(mark != nullptr);
    ASSERT_NEAR(mark->base_point.x, 0.5, 1e-12);
    return true;
}
