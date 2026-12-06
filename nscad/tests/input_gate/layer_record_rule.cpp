// NSCAD 2D CAD Kernel - one layer-record rule: add_layer and standard layers
//
// add_layer() checked the name and that line weight and
// transparency were finite; load_standard_layers() checked only the name,
// matched existing layers case-sensitively and overwrote them. It now keeps
// an existing layer and adds only missing ones. Both now use the shared rule in
// src/internal/layer_rules.hpp: a 24-bit color, a line weight in
// [0, 2.11] mm, a line type that is not empty, BYLAYER or BYBLOCK, and a
// finite transparency that is clamped to [0, 1]. A bad property is
// InvalidLayerProperty (42). An unknown line type name is still accepted.
//
// Running example: the lines of a plan live on layer OUTLN.
#include "test_framework.h"
#include "kernel.h"
#include <cstddef>
#include <cstdint>
#include <limits>
#include <string>
#include <vector>

using namespace nscad::kernel;

namespace {

CadLayer segment_layer(const std::string& name, uint32_t color = 0xFF0000) {
    return CadLayer{name, color, 0.25, "CONTINUOUS", true, false};
}

// Copies of OUTLN that each break one property rule.
std::vector<CadLayer> bad_segment_layers() {
    std::vector<CadLayer> out;
    const double weights[] = {-7.0, LINEWEIGHT_BYLAYER, LINEWEIGHT_BYBLOCK, -3.0, 2.12, 1e300,
                              std::numeric_limits<double>::quiet_NaN()};
    for (const double w : weights) {
        CadLayer l = segment_layer("OUTLN");
        l.line_weight = w;
        out.push_back(l);
    }
    const uint32_t colors[] = {COLOR_BYLAYER, COLOR_BYBLOCK, 0x01000000u};
    for (const uint32_t c : colors) out.push_back(segment_layer("OUTLN", c));
    const std::string types[] = {"", "BYLAYER", "BYBLOCK", "ByLayer", "byblock"};
    for (const std::string& t : types) {
        CadLayer l = segment_layer("OUTLN");
        l.line_type = t;
        out.push_back(l);
    }
    CadLayer l = segment_layer("OUTLN");
    l.transparency = std::numeric_limits<double>::infinity();
    out.push_back(l);
    return out;
}

std::size_t count_ci(const CadDatabase& db, const std::string& upper) {
    std::size_t n = 0;
    for (const CadLayer& l : db.layers()) {
        std::string up = l.name;
        for (char& c : up) {
            if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
        }
        if (up == upper) ++n;
    }
    return n;
}

} // namespace

TEST_CASE(AddLayer_BadPropertiesRefused) {
    for (const CadLayer& bad : bad_segment_layers()) {
        CadDatabase db;
        ASSERT_TRUE(db.begin_transaction());
        ASSERT_FALSE(db.add_layer(bad));
        ASSERT_EQ(db.last_error(), KernelError::InvalidLayerProperty);
        ASSERT_EQ(db.transaction_delta_count(), std::size_t{0});
        ASSERT_TRUE(db.commit_transaction());
        ASSERT_TRUE(db.get_layer("OUTLN") == nullptr);
    }
    return true;
}

TEST_CASE(AddLayer_RefusedUpdateKeepsLayer) {
    for (const CadLayer& bad : bad_segment_layers()) {
        CadDatabase db;
        ASSERT_TRUE(db.add_layer(segment_layer("OUTLN")));
        ASSERT_FALSE(db.add_layer(bad));
        const CadLayer* l = db.get_layer("OUTLN");
        ASSERT_TRUE(l != nullptr);
        ASSERT_EQ(l->color_rgb, 0xFF0000u);
        ASSERT_NEAR(l->line_weight, 0.25, 0.0);
        ASSERT_EQ(l->line_type, "CONTINUOUS");
    }
    return true;
}

TEST_CASE(AddLayer_EdgeValuesAccepted) {
    CadDatabase db;
    CadLayer thin = segment_layer("OUTLN-0", 0x000000);
    thin.line_weight = 0.0;
    ASSERT_TRUE(db.add_layer(thin));
    CadLayer thick = segment_layer("OUTLN-211", 0xFFFFFF);
    thick.line_weight = 2.11;
    ASSERT_TRUE(db.add_layer(thick));
    // Q8: whether the line type exists is a later reference check.
    CadLayer dashed = segment_layer("OUTLN-K");
    dashed.line_type = "BREAK";
    ASSERT_TRUE(db.add_layer(dashed));
    CadLayer glass = segment_layer("CAM");
    glass.transparency = 5.0;
    ASSERT_TRUE(db.add_layer(glass));
    ASSERT_NEAR(db.get_layer("CAM")->transparency, 1.0, 0.0);
    ASSERT_EQ(db.last_error(), KernelError::None);
    return true;
}

TEST_CASE(LoadStandardLayers_BadPropertyRefusesList) {
    for (const CadLayer& bad : bad_segment_layers()) {
        CadDatabase db;
        ASSERT_TRUE(db.begin_transaction());
        const std::vector<CadLayer> list = {segment_layer("PROFILE"), bad};
        ASSERT_EQ(db.load_standard_layers(list), std::size_t{0});
        ASSERT_EQ(db.last_error(), KernelError::InvalidLayerProperty);
        ASSERT_EQ(db.transaction_delta_count(), std::size_t{0});
        ASSERT_TRUE(db.commit_transaction());
        ASSERT_TRUE(db.get_layer("PROFILE") == nullptr);
        ASSERT_TRUE(db.get_layer("OUTLN") == nullptr);
    }
    // The first bad entry in list order decides the error code.
    CadDatabase db;
    const std::vector<CadLayer> list = {bad_segment_layers()[0], segment_layer("")};
    ASSERT_EQ(db.load_standard_layers(list), std::size_t{0});
    ASSERT_EQ(db.last_error(), KernelError::InvalidLayerProperty);
    return true;
}

TEST_CASE(LoadStandardLayers_TransparencyClampedAndSavable) {
    CadDatabase db;
    CadLayer glass = segment_layer("CAM");
    glass.transparency = 5.0;
    glass.line_type = "NOSUCHLT";
    ASSERT_EQ(db.load_standard_layers({glass}), std::size_t{1});
    ASSERT_NEAR(db.get_layer("CAM")->transparency, 1.0, 0.0);
    ASSERT_FALSE(db.serialize().empty());
    return true;
}

TEST_CASE(LoadStandardLayers_MatchesCaseInsensitively) {
    CadDatabase db;
    ASSERT_TRUE(db.add_layer(segment_layer("OUTLN", 0xFFFFFF)));
    // outln names the existing OUTLN, which is kept; only MARK is added.
    ASSERT_TRUE(db.begin_transaction());
    ASSERT_EQ(db.load_standard_layers({segment_layer("outln", 0x112233), segment_layer("MARK")}),
              std::size_t{1});
    ASSERT_EQ(db.transaction_delta_count(), std::size_t{1});
    ASSERT_TRUE(db.commit_transaction());
    ASSERT_EQ(count_ci(db, "OUTLN"), std::size_t{1});
    ASSERT_EQ(db.get_layer("outln")->name, "OUTLN");
    ASSERT_EQ(db.get_layer("outln")->color_rgb, 0xFFFFFFu);
    ASSERT_TRUE(db.undo());
    ASSERT_TRUE(db.get_layer("MARK") == nullptr);
    ASSERT_EQ(db.get_layer("OUTLN")->color_rgb, 0xFFFFFFu);
    // A list of existing layers only changes nothing and journals nothing.
    ASSERT_TRUE(db.begin_transaction());
    ASSERT_EQ(db.load_standard_layers({segment_layer("Outln", 0x445566)}), std::size_t{0});
    ASSERT_EQ(db.last_error(), KernelError::None);
    ASSERT_EQ(db.transaction_delta_count(), std::size_t{0});
    ASSERT_TRUE(db.commit_transaction());
    ASSERT_EQ(db.get_layer("OUTLN")->color_rgb, 0xFFFFFFu);
    // An entry for an existing layer is still checked: a bad one refuses
    // the whole list.
    CadLayer bad = segment_layer("outln");
    bad.line_weight = LINEWEIGHT_BYLAYER;
    ASSERT_EQ(db.load_standard_layers({segment_layer("PROFILE"), bad}), std::size_t{0});
    ASSERT_EQ(db.last_error(), KernelError::InvalidLayerProperty);
    ASSERT_TRUE(db.get_layer("PROFILE") == nullptr);
    return true;
}

TEST_CASE(LoadStandardLayers_DuplicateInListFirstWins) {
    CadDatabase db;
    const std::vector<CadLayer> list = {segment_layer("OUTLN", 0xFF0000), segment_layer("outln", 0x0000FF),
                                        segment_layer("OUTLN", 0x00FF00)};
    ASSERT_EQ(db.load_standard_layers(list), std::size_t{1});
    ASSERT_EQ(count_ci(db, "OUTLN"), std::size_t{1});
    ASSERT_EQ(db.get_layer("OUTLN")->name, "OUTLN");
    ASSERT_EQ(db.get_layer("OUTLN")->color_rgb, 0xFF0000u);
    // Loading the list again keeps the layer the first load created.
    ASSERT_EQ(db.load_standard_layers({segment_layer("outln", 0x112233), segment_layer("OUTLN", 0x445566)}),
              std::size_t{0});
    ASSERT_EQ(count_ci(db, "OUTLN"), std::size_t{1});
    ASSERT_EQ(db.get_layer("OUTLN")->color_rgb, 0xFF0000u);
    ASSERT_EQ(db.last_error(), KernelError::None);
    return true;
}
