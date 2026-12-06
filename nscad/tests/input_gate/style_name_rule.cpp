// NSCAD 2D CAD Kernel - one symbol-name rule: style names
//
// Linetype, text style and dimension style names used to refuse
// only \n, \r, \t and NUL, with no length limit. They now follow the shared
// rule in src/internal/name_checks.hpp: no C0 control character
// (0x00-0x1F), no DEL (0x7F) and at most 255 bytes. Style names get no
// punctuation rule, and UTF-8 bytes (0x80-0xFF) are allowed.
#include "test_framework.h"
#include "kernel.h"
#include <cstddef>
#include <string>
#include <vector>

using namespace nscad::kernel;

namespace {

std::vector<std::string> bad_style_names() {
    return {"DASH\x1B" "ED", "DASH\x07", "DASH\x7F", "\x1F" "DASH", "DASH\n",
            std::string("DASH\0", 5), std::string(256, 'S')};
}

CadLinetype dashed(const std::string& name) {
    CadLinetype lt;
    lt.name = name;
    lt.pattern = {1.0, -0.5};
    lt.pattern_length = 1.5;
    return lt;
}

CadTextStyle text_style(const std::string& name) {
    CadTextStyle ts;
    ts.name = name;
    return ts;
}

DimStyle dim_style(const std::string& name) {
    DimStyle ds;
    ds.name = name;
    return ds;
}

} // namespace

TEST_CASE(Linetype_ControlCharsAndLongNamesRefused) {
    for (const std::string& name : bad_style_names()) {
        CadDatabase db;
        const std::size_t before = db.linetypes().size();
        ASSERT_FALSE(db.add_linetype(dashed(name)));
        ASSERT_EQ(db.last_error(), KernelError::InvalidLinetype);
        ASSERT_EQ(db.linetypes().size(), before);
    }
    return true;
}

TEST_CASE(TextStyle_ControlCharsAndLongNamesRefused) {
    for (const std::string& name : bad_style_names()) {
        CadDatabase db;
        const std::size_t before = db.text_styles().size();
        ASSERT_FALSE(db.add_text_style(text_style(name)));
        ASSERT_EQ(db.last_error(), KernelError::InvalidTextStyle);
        ASSERT_EQ(db.text_styles().size(), before);
    }
    return true;
}

TEST_CASE(DimStyle_ControlCharsAndLongNamesRefused) {
    for (const std::string& name : bad_style_names()) {
        CadDatabase db;
        const std::size_t before = db.dim_styles().size();
        ASSERT_FALSE(db.add_dim_style(dim_style(name)));
        ASSERT_EQ(db.last_error(), KernelError::InvalidDimStyle);
        ASSERT_EQ(db.dim_styles().size(), before);
    }
    return true;
}

TEST_CASE(TextStyle_FontFamilyControlCharRefused) {
    CadDatabase db;
    CadTextStyle ts = text_style("NOTES");
    ts.font_family = "Arial\x1B";
    ASSERT_FALSE(db.add_text_style(ts));
    ASSERT_EQ(db.last_error(), KernelError::InvalidTextStyle);
    ASSERT_FALSE(db.has_text_style("NOTES"));
    return true;
}

TEST_CASE(Styles_RefusedInTransactionJournalNothing) {
    CadDatabase db;
    ASSERT_TRUE(db.begin_transaction());
    ASSERT_FALSE(db.add_linetype(dashed("DASH\x7F")));
    ASSERT_FALSE(db.add_text_style(text_style("NOTES\x07")));
    ASSERT_FALSE(db.add_dim_style(dim_style(std::string(256, 'S'))));
    ASSERT_EQ(db.transaction_delta_count(), std::size_t{0});
    ASSERT_TRUE(db.commit_transaction());
    ASSERT_FALSE(db.can_undo());
    return true;
}

TEST_CASE(Styles_LimitPunctuationAndUtf8Allowed) {
    // 255 bytes, punctuation, and "I" with a dot above (UTF-8 C4 B0).
    const std::string names[] = {std::string(255, 'S'), "DASH,1;A", "DIMS-\xC4\xB0"};
    CadDatabase db;
    for (const std::string& name : names) {
        ASSERT_TRUE(db.add_linetype(dashed(name)));
        ASSERT_TRUE(db.add_text_style(text_style(name)));
        ASSERT_TRUE(db.add_dim_style(dim_style(name)));
        ASSERT_TRUE(db.has_linetype(name));
        ASSERT_TRUE(db.has_text_style(name));
        ASSERT_TRUE(db.has_dim_style(name));
    }
    return true;
}
