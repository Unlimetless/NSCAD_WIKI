// NSCAD 2D CAD Kernel - layer transparency outside [0, 1] refused on load

//
// add_layer and set_layer_transparency clamp a requested
// transparency to [0, 1], so every layer the kernel holds, and so every
// layer it saves, has one in [0, 1]. The loader used the same clamp: a
// file with transparency 5 loaded as 1 and -0.5 as 0, and the next save
// wrote the repaired value as if it had been stored. A value outside
// [0, 1] now refuses the file with CorruptLayer and a message that names
// the layer and the field; 0 and 1 load exactly and the API keeps its
// clamp.
//
// Running example: layer OUTLN (layer 1) at transparency 0.5.
#include "test_framework.h"
#include "kernel.h"
#include "nscad/persistence.hpp"
#include <cstddef>
#include <string>

using namespace nscad::kernel;

namespace {

std::string quoted(const std::string& text) {
    const char q = '"';
    return q + text + q;
}

std::string plan_with(double transparency) {
    CadDatabase db;
    (void)db.add_layer(CadLayer{"OUTLN", 0xFF0000, 0.25, "CONTINUOUS", true, false});
    (void)db.set_layer_transparency("OUTLN", transparency);
    return serialize_database(db);
}

// The saved plan with the transparency of OUTLN written as text.
std::string plan_with_text(const std::string& text) {
    std::string json = plan_with(0.5);
    const std::string key = quoted("transparency") + ": ";
    const std::size_t at = json.find(key, json.find(quoted("OUTLN")));
    const std::size_t start = at + key.size();
    std::size_t end = start;
    while (end < json.size() && json[end] > ' ' && json[end] != ',') ++end;
    json.replace(start, end - start, text);
    return json;
}

bool refused(const std::string& text) {
    const std::string json = plan_with_text(text);
    CadDatabase db;
    (void)db.add_layer(CadLayer{"PROFILE", 0x00FF00, 0.25, "CONTINUOUS", true, false});
    const std::string before = serialize_database(db);
    const PersistenceResult r = deserialize_database(db, json);
    ASSERT_FALSE(r.ok);
    ASSERT_EQ(r.error, PersistenceError::CorruptLayer);
    ASSERT_EQ(r.message, std::string("Layer 1 field 'transparency': expected number in [0, 1]"));
    ASSERT_EQ(serialize_database(db), before);
    return true;
}

double loaded_transparency(const std::string& json) {
    CadDatabase db;
    if (!deserialize_database(db, json).ok) return -1.0;
    const CadLayer* outln = db.get_layer("OUTLN");
    return outln == nullptr ? -1.0 : outln->transparency;
}

} // namespace

// L10, L10b: 5 used to load as 1 and -0.5 as 0.
TEST_CASE(Load_TransparencyOutsideRangeRefused) {
    ASSERT_TRUE(refused("5.0"));
    ASSERT_TRUE(refused("-0.5"));
    ASSERT_TRUE(refused("1.0000001"));
    return true;
}

// The bounds are legal and load exactly.
TEST_CASE(Load_TransparencyBoundsLoadExactly) {
    ASSERT_NEAR(loaded_transparency(plan_with_text("0.0")), 0.0, 0.0);
    ASSERT_NEAR(loaded_transparency(plan_with_text("1.0")), 1.0, 0.0);
    return true;
}

// A saved plan loads unchanged and the API still clamps a request.
TEST_CASE(Load_SavedTransparencyRoundTripsAndApiClamps) {
    const std::string saved = plan_with(0.5);
    CadDatabase db;
    ASSERT_TRUE(deserialize_database(db, saved).ok);
    ASSERT_EQ(serialize_database(db), saved);
    ASSERT_TRUE(db.set_layer_transparency("OUTLN", 5.0));
    ASSERT_NEAR(db.get_layer("OUTLN")->transparency, 1.0, 0.0);
    ASSERT_TRUE(db.add_layer(CadLayer{"PROFILE", 0x00FF00, 0.25, "CONTINUOUS", true, false, false, true, -0.5}));
    ASSERT_NEAR(db.get_layer("PROFILE")->transparency, 0.0, 0.0);
    return true;
}
