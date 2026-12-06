// NSCAD 2D CAD Kernel - one symbol-name rule: layer names
//
// add_layer() checked only for an empty name, and
// load_standard_layers() refused only \n, \r, \t and NUL. Both now use the
// shared rule in src/internal/name_checks.hpp: no C0 control character
// (0x00-0x1F), no DEL (0x7F) and at most 255 bytes. Layer names get no
// punctuation rule, and UTF-8 bytes (0x80-0xFF) are allowed.
//
// Running example: the lines of a plan live on layer OUTLN.
#include "test_framework.h"
#include "kernel.h"
#include <cstddef>
#include <string>
#include <vector>

using namespace nscad::kernel;

namespace {

CadLayer segment_layer(const std::string& name) {
    return CadLayer{name, 0xFF0000, 0.25, "CONTINUOUS", true, false};
}

// Names that break the rule; each one is a single-character change of OUTLN.
std::vector<std::string> bad_layer_names() {
    return {"OU\nTLN", "OUTLN\t", std::string("OUTLN\0X", 7), "OU\x1BTLN",
            "OU\x07TLN", "OU\x7FTLN", "\x01" "OUTLN", "OUTLN\x1F", std::string(256, 'D')};
}

} // namespace

TEST_CASE(AddLayer_ControlCharsAndLongNamesRefused) {
    for (const std::string& name : bad_layer_names()) {
        CadDatabase db;
        const std::size_t before = db.layers().size();
        ASSERT_FALSE(db.add_layer(segment_layer(name)));
        ASSERT_EQ(db.last_error(), KernelError::InvalidLayerName);
        ASSERT_EQ(db.layers().size(), before);
        ASSERT_TRUE(db.get_layer(name) == nullptr);
    }
    return true;
}

TEST_CASE(AddLayer_RefusedInTransactionJournalsNothing) {
    CadDatabase db;
    ASSERT_TRUE(db.add_layer(segment_layer("OUTLN")));
    ASSERT_TRUE(db.begin_transaction());
    ASSERT_FALSE(db.add_layer(segment_layer("OU\x1BTLN")));
    ASSERT_EQ(db.transaction_delta_count(), std::size_t{0});
    ASSERT_TRUE(db.commit_transaction());
    ASSERT_EQ(db.layers().size(), std::size_t{2});
    ASSERT_EQ(db.get_layer("OUTLN")->color_rgb, 0xFF0000u);
    return true;
}

TEST_CASE(AddLayer_LengthLimitIs255) {
    CadDatabase db;
    ASSERT_TRUE(db.add_layer(segment_layer(std::string(255, 'D'))));
    ASSERT_EQ(db.last_error(), KernelError::None);
    ASSERT_FALSE(db.add_layer(segment_layer(std::string(256, 'D'))));
    ASSERT_EQ(db.last_error(), KernelError::InvalidLayerName);
    ASSERT_FALSE(db.add_layer(segment_layer("")));
    ASSERT_EQ(db.last_error(), KernelError::EmptyLayerName);
    return true;
}

TEST_CASE(AddLayer_PunctuationAndUtf8Allowed) {
    CadDatabase db;
    // "OUTLN,1", "A<B>" and "OUTLN-I" with a dotted capital I (UTF-8 C4 B0).
    const std::string names[] = {"OUTLN,1", "A<B>", "OUTLN-\xC4\xB0"};
    for (const std::string& name : names) {
        ASSERT_TRUE(db.add_layer(segment_layer(name)));
        ASSERT_TRUE(db.get_layer(name) != nullptr);
    }
    return true;
}

TEST_CASE(LoadStandardLayers_SameRuleAsAddLayer) {
    for (const std::string& name : bad_layer_names()) {
        CadDatabase db;
        ASSERT_TRUE(db.begin_transaction());
        const std::vector<CadLayer> list = {segment_layer("OUTLN"), segment_layer(name)};
        ASSERT_EQ(db.load_standard_layers(list), std::size_t{0});
        ASSERT_EQ(db.last_error(), KernelError::InvalidLayerName);
        ASSERT_EQ(db.transaction_delta_count(), std::size_t{0});
        ASSERT_TRUE(db.commit_transaction());
        ASSERT_TRUE(db.get_layer("OUTLN") == nullptr);
    }
    return true;
}
