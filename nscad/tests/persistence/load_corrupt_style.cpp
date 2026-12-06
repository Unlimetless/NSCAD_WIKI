// NSCAD 2D CAD Kernel - style records refused on load report CorruptStyle
//
// A refused linetype, text style or dim style record used to fail
// the load with CorruptLayer and a message without the record, so a user
// looked for a bad layer. It now fails with CorruptStyle, the table name,
// the record index and the add_* error text.
//
// Running example: linetype DASHX, text style NOTESX, dim style DIMSX.
#include "test_framework.h"
#include "kernel.h"
#include "nscad/persistence.hpp"
#include <cstddef>
#include <string>
#include <vector>

using namespace nscad::kernel;

namespace {

std::string quoted(const std::string& s) {
    const char q = '"';
    return q + s + q;
}

template <typename Style>
std::size_t index_of(const std::vector<Style>& table, const std::string& name) {
    std::size_t i = 0;
    while (i < table.size() && table[i].name != name) ++i;
    return i;
}

struct Plan {
    std::string json;
    std::size_t linetype = 0;
    std::size_t text_style = 0;
    std::size_t dim_style = 0;
};

Plan saved_plan() {
    CadDatabase db;
    CadLinetype lt;
    lt.name = "DASHX";
    (void)db.add_linetype(lt);
    CadTextStyle ts;
    ts.name = "NOTESX";
    ts.width_factor = 0.8;
    (void)db.add_text_style(ts);
    DimStyle ds;
    ds.name = "DIMSX";
    ds.text_height = 2.5;
    ds.precision = 3;
    (void)db.add_dim_style(ds);
    return Plan{serialize_database(db), index_of(db.linetypes(), "DASHX"),
                index_of(db.text_styles(), "NOTESX"), index_of(db.dim_styles(), "DIMSX")};
}

// `json` with the first `from` replaced by `to`.
std::string replaced(const std::string& json, const std::string& from, const std::string& to) {
    std::string out = json;
    const std::size_t at = out.find(from);
    if (at != std::string::npos) out.replace(at, from.size(), to);
    return out;
}

// Loads `json` over an open drawing and checks that the load is refused
// with CorruptStyle and exactly `message`, and that the drawing is unchanged.
bool refused_as(const std::string& json, const std::string& message) {
    CadDatabase db;
    (void)db.add_layer(CadLayer{"OUTLN", 0xFF0000, 0.25, "CONTINUOUS", true, false});
    const std::string before = serialize_database(db);
    const PersistenceResult r = deserialize_database(db, json);
    return !r.ok && r.error == PersistenceError::CorruptStyle && r.message == message &&
           serialize_database(db) == before;
}

std::string record(const char* table, std::size_t index, KernelError err) {
    return std::string(table) + " " + std::to_string(index) + " is invalid: " + to_string(err);
}

} // namespace

TEST_CASE(Load_StyleNameNulIsCorruptStyle) {
    // A JSON NUL escape: one backslash followed by u0000.
    const std::string nul = std::string(1, '\\') + "u0000";
    const Plan plan = saved_plan();
    ASSERT_TRUE(refused_as(replaced(plan.json, quoted("DASHX"), quoted("DA" + nul + "SHX")),
                           record("Linetype", plan.linetype, KernelError::InvalidLinetype)));
    ASSERT_TRUE(refused_as(replaced(plan.json, quoted("NOTESX"), quoted("NO" + nul + "TESX")),
                           record("Text style", plan.text_style, KernelError::InvalidTextStyle)));
    ASSERT_TRUE(refused_as(replaced(plan.json, quoted("DIMSX"), quoted("DI" + nul + "MSX")),
                           record("Dim style", plan.dim_style, KernelError::InvalidDimStyle)));
    return true;
}

TEST_CASE(Load_StyleFieldIsCorruptStyle) {
    const Plan plan = saved_plan();
    const std::string width = quoted("width_factor") + ": 0.8";
    ASSERT_TRUE(refused_as(replaced(plan.json, width, quoted("width_factor") + ": 0"),
                           record("Text style", plan.text_style, KernelError::InvalidTextStyle)));
    const std::string height = quoted("text_height") + ": 2.5";
    ASSERT_TRUE(refused_as(replaced(plan.json, height, quoted("text_height") + ": -1"),
                           record("Dim style", plan.dim_style, KernelError::InvalidDimStyle)));
    const std::string precision = quoted("precision") + ": 3";
    ASSERT_TRUE(refused_as(replaced(plan.json, precision, quoted("precision") + ": 256"),
                           "Dim style " + std::to_string(plan.dim_style) +
                               " has an invalid precision (not a uint8 value)"));
    return true;
}

TEST_CASE(CorruptStyle_CodeFollowsNonFiniteValueAndTextIsExact) {
    ASSERT_EQ(static_cast<int>(PersistenceError::CorruptStyle),
              static_cast<int>(PersistenceError::NonFiniteValue) + 1);
    ASSERT_EQ(std::string(to_string(PersistenceError::CorruptStyle)), "CorruptStyle");
    return true;
}

TEST_CASE(Load_ValidStylesRoundTrip) {
    // Control: the saved plan loads and keeps the three styles.
    CadDatabase db;
    const PersistenceResult r = deserialize_database(db, saved_plan().json);
    ASSERT_TRUE(r.ok);
    ASSERT_TRUE(db.has_linetype("DASHX"));
    ASSERT_TRUE(db.has_text_style("NOTESX"));
    ASSERT_TRUE(db.has_dim_style("DIMSX"));
    return true;
}
