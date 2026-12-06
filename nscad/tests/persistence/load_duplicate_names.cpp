// NSCAD 2D CAD Kernel - duplicate names in a file refused on load
//
// Names are looked up without ASCII case, and the API keeps one
// record per name (every add_* call replaces the record of an equal name).
// A file could still hold two: two OUTLN layers (or OUTLN and outln)
// loaded as two records and get_layer returned whichever came first, a
// second BREAK linetype or STANDARD text style silently replaced the
// first, and a block mark after MARK replaced it and lost its attribute
// definitions. Such a file now refuses with CorruptLayer, CorruptStyle or
// CorruptBlock and a message that names both records; the open drawing
// is unchanged.
//
// Running example: layer OUTLN (layer 1), linetype BREAK (linetype 6,
// after the six built-ins), text style HEADER (text style 1, after
// STANDARD), dim style METRIC (dim style 1) and a marker block MARK
// (block 0) with the marker number attribute NO.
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
    return serialize_database(db);
}

const std::string& saved_plan() {
    static const std::string plan = build_plan();
    return plan;
}

// The saved plan with a record {"name": name} appended to section.
std::string with_record(const std::string& section, const std::string& name) {
    std::string json = saved_plan();
    std::size_t at = json.find(quoted(section) + ": [");
    if (at == std::string::npos) return json;
    at = json.find('[', at);
    int depth = 0;
    std::size_t end = at;
    do {
        if (json[end] == '[' || json[end] == '{') ++depth;
        if (json[end] == ']' || json[end] == '}') --depth;
        ++end;
    } while (end < json.size() && depth > 0);
    json.insert(end - 1, ", {" + quoted("name") + ": " + quoted(name) + "}");
    return json;
}

struct Case {
    const char* id;          // probe id of the audit
    const char* section;
    const char* name;        // name of the appended record
    PersistenceError error;
    std::string message;     // exact message
};

// The file is refused with the code and the message, and the open drawing
// is unchanged.
bool refused(const Case& c) {
    const std::string json = with_record(c.section, c.name);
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

} // namespace

// L50, L51 and two "0" layers: both records used to load.
TEST_CASE(Load_DuplicateLayerRefused) {
    ASSERT_TRUE(all_refused({
        {"L50", "layers", "OUTLN", kLayer, "Layer 2 field 'name': same name as Layer 1"},
        {"L51", "layers", "outln", kLayer, "Layer 2 field 'name': same name as Layer 1"},
        {"two 0 layers", "layers", "0", kLayer, "Layer 2 field 'name': same name as Layer 0"},
    }));
    return true;
}

// L53, L54 and a dim style: the later record used to replace the earlier.
TEST_CASE(Load_DuplicateStyleRefused) {
    ASSERT_TRUE(all_refused({
        {"L53", "linetypes", "BREAK", kStyle, "Linetype 7 field 'name': same name as Linetype 6"},
        {"built-in linetype", "linetypes", "dashed", kStyle, "Linetype 7 field 'name': same name as Linetype 1"},
        {"L54", "text_styles", "standard", kStyle, "Text style 2 field 'name': same name as Text style 0"},
        {"dim style", "dim_styles", "Metric", kStyle, "Dim style 2 field 'name': same name as Dim style 1"},
    }));
    return true;
}

// L52 and an exact repeat: the later block used to replace MARK and its
// attribute definition NO was lost.
TEST_CASE(Load_DuplicateBlockRefused) {
    ASSERT_TRUE(all_refused({
        {"L52", "blocks", "mark", kBlock, "Block 1 field 'name': same name as Block 0"},
        {"exact MARK", "blocks", "MARK", kBlock, "Block 1 field 'name': same name as Block 0"},
    }));
    return true;
}

// Distinct names still load, and the saved plan round-trips.
TEST_CASE(Load_DistinctNamesStillLoad) {
    {
        CadDatabase db;
        ASSERT_TRUE(deserialize_database(db, with_record("layers", "OUTLN-2")).ok);
        ASSERT_TRUE(db.get_layer("OUTLN") != nullptr);
        ASSERT_TRUE(db.get_layer("OUTLN-2") != nullptr);
    }
    {
        CadDatabase db;
        ASSERT_TRUE(deserialize_database(db, saved_plan()).ok);
        ASSERT_EQ(serialize_database(db), saved_plan());
        const CadBlock* mark = db.get_block("MARK");
        ASSERT_TRUE(mark != nullptr);
        ASSERT_EQ(mark->attribute_defs.size(), std::size_t{1});
    }
    return true;
}
