// NSCAD 2D CAD Kernel - NUL in table names
//
// The control-character check for table names passed its set to
// find_first_of() as a C string literal with an embedded NUL. The literal
// ends at that NUL, so the set held only \n, \r and \t, and a name with a
// NUL byte was accepted. One shared helper (src/internal/name_checks.hpp)
// now builds the set with an explicit length and is used by every caller.
//
// Each refusal test checks the return value, last_error(), the table size
// and, inside a transaction, that no delta was journalled.
#include "test_framework.h"
#include "kernel.h"
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

using namespace nscad::kernel;

namespace {

// "BAD" NUL "NAME": 8 bytes, the NUL is part of the string.
std::string nul_name() {
    return std::string("BAD\0NAME", 8);
}

} // namespace

TEST_CASE(LinetypeNameWithNulRefused) {
    CadDatabase db;
    const std::size_t before = db.linetypes().size();
    CadLinetype lt;
    lt.name = nul_name();
    lt.pattern = {1.0, -1.0};
    ASSERT_EQ(lt.name.size(), std::size_t{8});
    ASSERT_FALSE(db.add_linetype(lt));
    ASSERT_EQ(db.last_error(), KernelError::InvalidLinetype);
    ASSERT_EQ(db.linetypes().size(), before);
    ASSERT_FALSE(db.has_linetype(nul_name()));
    return true;
}

TEST_CASE(TextStyleNameWithNulRefused) {
    CadDatabase db;
    const std::size_t before = db.text_styles().size();
    CadTextStyle ts;
    ts.name = nul_name();
    ASSERT_FALSE(db.add_text_style(ts));
    ASSERT_EQ(db.last_error(), KernelError::InvalidTextStyle);
    ASSERT_EQ(db.text_styles().size(), before);
    ASSERT_FALSE(db.has_text_style(nul_name()));
    return true;
}

TEST_CASE(TextStyleFontFamilyWithNulRefused) {
    CadDatabase db;
    const std::size_t before = db.text_styles().size();
    CadTextStyle ts;
    ts.name = "FIX129_FONT";
    ts.font_family = nul_name();
    ASSERT_FALSE(db.add_text_style(ts));
    ASSERT_EQ(db.last_error(), KernelError::InvalidTextStyle);
    ASSERT_EQ(db.text_styles().size(), before);
    ASSERT_FALSE(db.has_text_style("FIX129_FONT"));
    return true;
}

TEST_CASE(DimStyleNameWithNulRefused) {
    CadDatabase db;
    const std::size_t before = db.dim_styles().size();
    DimStyle ds;
    ds.name = nul_name();
    ASSERT_FALSE(db.add_dim_style(ds));
    ASSERT_EQ(db.last_error(), KernelError::InvalidDimStyle);
    ASSERT_EQ(db.dim_styles().size(), before);
    ASSERT_FALSE(db.has_dim_style(nul_name()));
    return true;
}

TEST_CASE(StyleNamesWithNulInTransactionLeaveNoDelta) {
    CadDatabase db;
    ASSERT_TRUE(db.begin_transaction());
    CadLinetype lt;
    lt.name = nul_name();
    CadTextStyle ts;
    ts.name = nul_name();
    DimStyle ds;
    ds.name = nul_name();
    ASSERT_FALSE(db.add_linetype(lt));
    ASSERT_FALSE(db.add_text_style(ts));
    ASSERT_FALSE(db.add_dim_style(ds));
    ASSERT_EQ(db.transaction_delta_count(), std::size_t{0});
    ASSERT_TRUE(db.commit_transaction());
    ASSERT_FALSE(db.can_undo());
    return true;
}

TEST_CASE(StyleNamesOtherControlCharsStillRefused) {
    CadDatabase db;
    const char* const bad[] = {"BAD\nNAME", "BAD\rNAME", "BAD\tNAME"};
    for (const char* name : bad) {
        CadLinetype lt;
        lt.name = name;
        ASSERT_FALSE(db.add_linetype(lt));
        CadTextStyle ts;
        ts.name = name;
        ASSERT_FALSE(db.add_text_style(ts));
        DimStyle ds;
        ds.name = name;
        ASSERT_FALSE(db.add_dim_style(ds));
    }
    // A plain name is still accepted by all three tables.
    CadLinetype lt;
    lt.name = "FIX129_OK";
    ASSERT_TRUE(db.add_linetype(lt));
    CadTextStyle ts;
    ts.name = "FIX129_OK";
    ASSERT_TRUE(db.add_text_style(ts));
    DimStyle ds;
    ds.name = "FIX129_OK";
    ASSERT_TRUE(db.add_dim_style(ds));
    ASSERT_EQ(db.last_error(), KernelError::None);
    return true;
}

// ----- load_standard_layers -----

namespace {

// Layer table equality on the fields the tests change.
bool same_layers(const std::vector<CadLayer>& a, const std::vector<CadLayer>& b) {
    if (a.size() != b.size()) return false;
    for (std::size_t i = 0; i < a.size(); ++i) {
        if (a[i].name != b[i].name || a[i].color_rgb != b[i].color_rgb ||
            a[i].line_type != b[i].line_type) {
            return false;
        }
    }
    return true;
}

CadLayer layer(const std::string& name, uint32_t color) {
    return CadLayer{name, color, 0.25, "CONTINUOUS", true, false};
}

} // namespace

TEST_CASE(LoadStandardLayers_NulNameRefused) {
    CadDatabase db;
    ASSERT_TRUE(db.add_layer(layer("C-PROP", 0xFF0000)));
    const std::vector<CadLayer> before = db.layers();
    ASSERT_EQ(db.load_standard_layers({layer(nul_name(), 0x00FF00)}), std::size_t{0});
    ASSERT_EQ(db.last_error(), KernelError::InvalidLayerName);
    ASSERT_TRUE(same_layers(db.layers(), before));
    ASSERT_TRUE(db.get_layer(nul_name()) == nullptr);
    ASSERT_TRUE(db.get_layer("BAD") == nullptr);
    return true;
}

TEST_CASE(LoadStandardLayers_RefusedInTransactionLeavesNoDelta) {
    CadDatabase db;
    const std::vector<CadLayer> before = db.layers();
    ASSERT_TRUE(db.begin_transaction());
    ASSERT_EQ(db.load_standard_layers({layer("A-OK", 0x00FF00), layer(nul_name(), 0x0000FF)}),
              std::size_t{0});
    ASSERT_EQ(db.last_error(), KernelError::InvalidLayerName);
    ASSERT_EQ(db.transaction_delta_count(), std::size_t{0});
    ASSERT_TRUE(same_layers(db.layers(), before));
    ASSERT_TRUE(db.commit_transaction());
    ASSERT_FALSE(db.can_undo());
    return true;
}

TEST_CASE(LoadStandardLayers_MixedListAddsNothing) {
    const std::string bad[] = {"", "BAD\nNAME", "BAD\rNAME", "BAD\tNAME", nul_name()};
    for (const std::string& name : bad) {
        const KernelError expected =
            name.empty() ? KernelError::EmptyLayerName : KernelError::InvalidLayerName;
        CadDatabase db;
        ASSERT_TRUE(db.add_layer(layer("C-PROP", 0xFF0000)));
        const std::vector<CadLayer> before = db.layers();
        // Valid entries first (one new, one update); the bad entry is last,
        // so a loop that wrote before it checked would already have changed
        // the table.
        const std::vector<CadLayer> list = {
            layer("A-NEW", 0x00FF00), layer("C-PROP", 0x0000FF), layer(name, 0xFFFFFF)};
        ASSERT_EQ(db.load_standard_layers(list), std::size_t{0});
        ASSERT_EQ(db.last_error(), expected);
        ASSERT_TRUE(same_layers(db.layers(), before));
        ASSERT_TRUE(db.get_layer("A-NEW") == nullptr);
        ASSERT_EQ(db.get_layer("C-PROP")->color_rgb, 0xFF0000u);
    }
    return true;
}

TEST_CASE(LoadStandardLayers_ValidListWorksAndIsIdempotent) {
    CadDatabase db;
    // A refused call first: the next valid call resets last_error().
    ASSERT_EQ(db.load_standard_layers({layer(nul_name(), 0x0000FF)}), std::size_t{0});
    ASSERT_EQ(db.last_error(), KernelError::InvalidLayerName);
    const std::vector<CadLayer> list = {layer("A-NEW", 0x00FF00), layer("B-NEW", 0x0000FF)};
    ASSERT_TRUE(db.begin_transaction());
    ASSERT_EQ(db.load_standard_layers(list), std::size_t{2});
    ASSERT_EQ(db.last_error(), KernelError::None);
    ASSERT_EQ(db.transaction_delta_count(), std::size_t{1});
    ASSERT_TRUE(db.commit_transaction());
    const std::vector<CadLayer> after_first = db.layers();
    ASSERT_EQ(after_first.size(), std::size_t{3});
    ASSERT_EQ(db.load_standard_layers(list), std::size_t{0});
    ASSERT_EQ(db.last_error(), KernelError::None);
    ASSERT_TRUE(same_layers(db.layers(), after_first));
    // The committed load is undoable and restores the default table.
    ASSERT_TRUE(db.undo());
    ASSERT_EQ(db.layers().size(), std::size_t{1});
    return true;
}

TEST_CASE(LoadStandardLayers_FirstBadEntryDecidesErrorCode) {
    CadDatabase db;
    ASSERT_EQ(db.load_standard_layers({layer("BAD\nNAME", 0xFF0000), layer("", 0x00FF00)}),
              std::size_t{0});
    ASSERT_EQ(db.last_error(), KernelError::InvalidLayerName);
    ASSERT_EQ(db.load_standard_layers({layer("", 0x00FF00), layer("BAD\nNAME", 0xFF0000)}),
              std::size_t{0});
    ASSERT_EQ(db.last_error(), KernelError::EmptyLayerName);
    ASSERT_EQ(db.layers().size(), std::size_t{1});
    return true;
}

TEST_CASE(InvalidLayerName_ErrorCodeAppended) {
    ASSERT_EQ(static_cast<int>(KernelError::InvalidLayerName), 41);
    const std::string msg = to_string(KernelError::InvalidLayerName);
    ASSERT_TRUE(msg.rfind("InvalidLayerName", 0) == 0);
    return true;
}
