// NSCAD 2D CAD Kernel - one layer-record rule: loaded files
//
// The loader checked a layer's name and the uint32 range of its
// color, and clamped transparency. It now applies the add_layer() rule from
// src/internal/layer_rules.hpp to every layer record: a color sentinel, a
// line weight outside [0, 2.11] mm (BYLAYER and BYBLOCK included) or an
// empty, BYLAYER or BYBLOCK line type refuses the whole file with
// CorruptLayer, the layer index and the field name. Old files are refused,
// never repaired. An unknown line type still loads. (Transparency was
// still clamped here; refuses a value outside [0, 1], see
// tests/test_fixR4_transparency.cpp.)
//
// Running example: lines on layer OUTLN.
#include "test_framework.h"
#include "kernel.h"
#include "nscad/persistence.hpp"
#include <cstddef>
#include <string>

using namespace nscad::kernel;

namespace {

// A saved plan with layer "0" (index 0) and OUTLN (index 1).
std::string saved_plan() {
    CadDatabase db;
    (void)db.add_layer(CadLayer{"OUTLN", 0xFF0000, 0.25, "CONTINUOUS", true, false});
    (void)db.add_line({0.0, 0.0}, {5.0, 0.0}, "OUTLN");
    return serialize_database(db);
}

// `text` in double quotes, as JSON writes a string.
std::string quoted(const std::string& text) {
    return '"' + text + '"';
}

// `json` with the value of `field` in the OUTLN layer record replaced by
// `value` (JSON text). The value ends at the next comma or line end.
std::string with_outln_field(const std::string& json, const std::string& field, const std::string& value) {
    std::string out = json;
    const std::size_t rec = out.find(quoted("name") + ": " + quoted("OUTLN"));
    if (rec == std::string::npos) return out;
    const std::string key = quoted(field) + ": ";
    const std::size_t at = out.find(key, rec);
    if (at == std::string::npos) return out;
    const std::size_t start = at + key.size();
    std::size_t end = start;
    while (end < out.size() && out[end] != ',' && out[end] != '\n') ++end;
    out.replace(start, end - start, value);
    return out;
}

// Loads `json` into a database that already holds a drawing; the open
// drawing must be unchanged when the load is refused.
PersistenceResult load_refused(const std::string& json) {
    CadDatabase db;
    (void)db.add_layer(CadLayer{"OPEN", 0x00FF00, 0.25, "CONTINUOUS", true, false});
    const std::string before = serialize_database(db);
    PersistenceResult r = deserialize_database(db, json);
    if (serialize_database(db) != before) r.message = "OPEN DRAWING CHANGED";
    return r;
}

bool refused_with_field(const std::string& field, const std::string& value) {
    const PersistenceResult r = load_refused(with_outln_field(saved_plan(), field, value));
    ASSERT_FALSE(r.ok);
    ASSERT_EQ(r.error, PersistenceError::CorruptLayer);
    ASSERT_TRUE(r.message.find("Layer 1") != std::string::npos);
    ASSERT_TRUE(r.message.find(field) != std::string::npos);
    return true;
}

} // namespace

TEST_CASE(Load_LayerLineWeightOutOfRangeRefused) {
    const std::string bad[] = {"-7.0", "-1.0", "-2.0", "2.12", "1e300"};
    for (const std::string& value : bad) {
        ASSERT_TRUE(refused_with_field("line_weight", value));
    }
    return true;
}

TEST_CASE(Load_LayerColorSentinelRefused) {
    const std::string bad[] = {"4294967295", "4294967294", "16777216"};
    for (const std::string& value : bad) {
        ASSERT_TRUE(refused_with_field("color_rgb", value));
    }
    return true;
}

TEST_CASE(Load_LayerLineTypeSentinelRefused) {
    const std::string bad[] = {"", "BYLAYER", "ByBlock"};
    for (const std::string& value : bad) {
        ASSERT_TRUE(refused_with_field("line_type", quoted(value)));
    }
    return true;
}

TEST_CASE(Load_LayerUnknownLineTypeStillLoads) {
    // An unknown line type still loads; that is left to a later fix.
    // Transparency 5.0 is no longer clamped on load but refused.
    const std::string json = with_outln_field(saved_plan(), "line_type", quoted("NOSUCHLT"));
    CadDatabase db;
    ASSERT_TRUE(deserialize_database(db, json).ok);
    ASSERT_EQ(db.get_layer("OUTLN")->line_type, "NOSUCHLT");
    return true;
}

TEST_CASE(Load_LayerEdgeValuesRoundTrip) {
    CadDatabase db;
    CadLayer thin{"OUTLN-0", 0x000000, 0.0, "CONTINUOUS", true, false};
    CadLayer thick{"OUTLN-211", 0xFFFFFF, 2.11, "CONTINUOUS", true, false};
    ASSERT_TRUE(db.add_layer(thin));
    ASSERT_TRUE(db.add_layer(thick));
    const std::string json = serialize_database(db);
    CadDatabase loaded;
    ASSERT_TRUE(deserialize_database(loaded, json).ok);
    ASSERT_EQ(serialize_database(loaded), json);
    return true;
}
