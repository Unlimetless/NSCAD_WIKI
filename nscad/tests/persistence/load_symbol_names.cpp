// NSCAD 2D CAD Kernel - one symbol-name rule: blocks and loaded files
//
// Block names refused only the punctuation set
// < > / \ " : ; ? * | = ` and so accepted control characters and commas.
// They now follow the shared rule in src/internal/name_checks.hpp (no
// 0x00-0x1F, no DEL, at most 255 bytes) plus that set and the comma.
// The loader layer branch checked only for a non-empty name; a layer name
// that breaks the rule now refuses the whole file with CorruptLayer and the
// layer index. Old files are refused, never repaired.
//
// Running example: lines on layer OUTLN, a marker block MARK.
#include "test_framework.h"
#include "kernel.h"
#include "nscad/persistence.hpp"
#include <cstddef>
#include <string>
#include <vector>

using namespace nscad::kernel;

namespace {

CadBlock marker_block(const std::string& name) {
    CadBlock blk;
    blk.name = name;
    return blk;
}

// A saved plan with layer OUTLN, block MARK and three styles.
std::string saved_plan() {
    CadDatabase db;
    (void)db.add_layer(CadLayer{"OUTLN", 0xFF0000, 0.25, "CONTINUOUS", true, false});
    (void)db.add_block(marker_block("MARK"));
    CadLinetype lt;
    lt.name = "DASHX";
    (void)db.add_linetype(lt);
    CadTextStyle ts;
    ts.name = "NOTESX";
    (void)db.add_text_style(ts);
    DimStyle ds;
    ds.name = "DIMSX";
    (void)db.add_dim_style(ds);
    return serialize_database(db);
}

// `json` with the first "<from>" (quoted) replaced by "<to>" (quoted JSON text).
std::string with_name(const std::string& json, const std::string& from, const std::string& to) {
    std::string out = json;
    const std::size_t at = out.find("\"" + from + "\"");
    if (at != std::string::npos) out.replace(at, from.size() + 2, "\"" + to + "\"");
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

} // namespace

TEST_CASE(AddBlock_ControlCharsCommaAndLengthRefused) {
    const std::string bad[] = {"MA\tRK", std::string("MARK\0", 5), "MARK,1", "MA\x1BRK",
                               "MA\x07RK", "MARK\x7F", std::string(256, 'K')};
    for (const std::string& name : bad) {
        CadDatabase db;
        ASSERT_TRUE(db.begin_transaction());
        ASSERT_FALSE(db.add_block(marker_block(name)));
        ASSERT_EQ(db.last_error(), KernelError::InvalidBlockName);
        ASSERT_EQ(db.transaction_delta_count(), std::size_t{0});
        ASSERT_TRUE(db.commit_transaction());
        ASSERT_TRUE(db.blocks().empty());
    }
    return true;
}

TEST_CASE(AddBlock_LimitAndUtf8Allowed) {
    CadDatabase db;
    ASSERT_TRUE(db.add_block(marker_block(std::string(255, 'K'))));
    ASSERT_TRUE(db.add_block(marker_block("MARK-\xC4\xB0")));
    ASSERT_TRUE(db.add_block(marker_block("MARK 90")));
    ASSERT_EQ(db.blocks().size(), std::size_t{3});
    return true;
}

TEST_CASE(Load_LayerNameControlCharIsCorruptLayer) {
    const std::string json = saved_plan();
    const std::string bad[] = {"OU\\nTLN", "OU\\u0000TLN", "OU\\u001bTLN", "OU\\u007fTLN",
                               std::string(256, 'D')};
    for (const std::string& name : bad) {
        const PersistenceResult r = load_refused(with_name(json, "OUTLN", name));
        ASSERT_FALSE(r.ok);
        ASSERT_EQ(r.error, PersistenceError::CorruptLayer);
        // Layer "0" is index 0, OUTLN is index 1.
        ASSERT_TRUE(r.message.find("Layer 1") != std::string::npos);
    }
    return true;
}

TEST_CASE(Load_BlockNameCommaOrControlCharIsCorruptBlock) {
    const std::string json = saved_plan();
    const std::string bad[] = {"MARK,1", "MA\\tRK", "MA\\u001bRK"};
    for (const std::string& name : bad) {
        const PersistenceResult r = load_refused(with_name(json, "MARK", name));
        ASSERT_FALSE(r.ok);
        ASSERT_EQ(r.error, PersistenceError::CorruptBlock);
        ASSERT_TRUE(r.message != "OPEN DRAWING CHANGED");
    }
    return true;
}

TEST_CASE(Load_StyleNameControlCharRefused) {
    // Style records report CorruptStyle (they used to report
    // CorruptLayer).
    const std::string json = saved_plan();
    const std::string from[] = {"DASHX", "NOTESX", "DIMSX"};
    for (const std::string& name : from) {
        const PersistenceResult r = load_refused(with_name(json, name, name + "\\u0007"));
        ASSERT_FALSE(r.ok);
        ASSERT_EQ(r.error, PersistenceError::CorruptStyle);
        ASSERT_TRUE(r.message != "OPEN DRAWING CHANGED");
    }
    return true;
}

TEST_CASE(Load_ValidNamesRoundTrip) {
    CadDatabase db;
    ASSERT_TRUE(db.add_layer(CadLayer{"OUTLN,1", 0xFF0000, 0.25, "CONTINUOUS", true, false}));
    ASSERT_TRUE(db.add_layer(CadLayer{std::string(255, 'D'), 0xFF0000, 0.25, "CONTINUOUS", true, false}));
    ASSERT_TRUE(db.add_block(marker_block("MARK-\xC4\xB0")));
    const std::string json = serialize_database(db);
    CadDatabase loaded;
    ASSERT_TRUE(deserialize_database(loaded, json).ok);
    ASSERT_EQ(serialize_database(loaded), json);
    return true;
}
