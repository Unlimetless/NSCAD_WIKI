#include "test_framework.h"
#include "kernel.h"
#include <cmath>
#include <limits>

using namespace nscad::kernel;

TEST_CASE(LinetypeTable_DefaultLinetypesExist) {
    CadDatabase db;
    ASSERT_TRUE(db.has_linetype("CONTINUOUS"));
    ASSERT_TRUE(db.has_linetype("DASHED"));
    ASSERT_TRUE(db.has_linetype("HIDDEN"));
    ASSERT_TRUE(db.has_linetype("CENTER"));
    ASSERT_TRUE(db.has_linetype("PHANTOM"));
    ASSERT_TRUE(db.has_linetype("DOT"));

    const auto* cont = db.get_linetype("CONTINUOUS");
    ASSERT_TRUE(cont != nullptr);
    ASSERT_TRUE(cont->pattern.empty());

    const auto* dashed = db.get_linetype("DASHED");
    ASSERT_TRUE(dashed != nullptr);
    ASSERT_EQ(dashed->pattern.size(), std::size_t{2});
    ASSERT_NEAR(dashed->pattern[0], 12.7, 1e-6);
    ASSERT_NEAR(dashed->pattern[1], -6.35, 1e-6);

    return true;
}

TEST_CASE(LinetypeTable_CaseInsensitiveLookup) {
    CadDatabase db;
    ASSERT_TRUE(db.has_linetype("continuous"));
    ASSERT_TRUE(db.has_linetype("Dashed"));
    ASSERT_TRUE(db.has_linetype("hIdDeN"));

    const auto* l = db.get_linetype("center");
    ASSERT_TRUE(l != nullptr);
    ASSERT_EQ(l->name, "CENTER");

    return true;
}

TEST_CASE(LinetypeTable_AddCustomLinetype) {
    CadDatabase db;
    CadLinetype custom;
    custom.name = "DIVIDE";
    custom.description = "Divide ____ . . ____";
    custom.pattern = {12.7, -3.175, 0.0, -3.175, 0.0, -3.175};

    ASSERT_TRUE(db.add_linetype(custom));
    ASSERT_TRUE(db.has_linetype("DIVIDE"));

    const auto* l = db.get_linetype("divide");
    ASSERT_TRUE(l != nullptr);
    ASSERT_EQ(l->name, "DIVIDE");
    ASSERT_EQ(l->pattern.size(), std::size_t{6});

    return true;
}

TEST_CASE(LinetypeTable_PatternLengthAutoComputed) {
    CadDatabase db;
    CadLinetype custom;
    custom.name = "TEST_AUTO_LEN";
    custom.pattern = {10.0, -5.0, 2.0, -3.0};
    custom.pattern_length = 0.0;

    ASSERT_TRUE(db.add_linetype(custom));
    const auto* l = db.get_linetype("TEST_AUTO_LEN");
    ASSERT_TRUE(l != nullptr);
    ASSERT_NEAR(l->pattern_length, 20.0, 1e-6);

    return true;
}

TEST_CASE(LinetypeTable_RejectsEmptyAndControlChars) {
    CadDatabase db;
    CadLinetype empty_name;
    empty_name.name = "";
    ASSERT_FALSE(db.add_linetype(empty_name));

    CadLinetype newline_name;
    newline_name.name = "LINE\nTYPE";
    ASSERT_FALSE(db.add_linetype(newline_name));

    return true;
}

TEST_CASE(LinetypeTable_RejectsNonFinitePattern) {
    CadDatabase db;
    CadLinetype nan_pattern;
    nan_pattern.name = "NAN_LINE";
    nan_pattern.pattern = {10.0, std::numeric_limits<double>::quiet_NaN()};
    ASSERT_FALSE(db.add_linetype(nan_pattern));

    return true;
}

TEST_CASE(TextStyleTable_DefaultStandardExists) {
    CadDatabase db;
    ASSERT_TRUE(db.has_text_style("STANDARD"));
    ASSERT_TRUE(db.has_text_style("standard"));

    const auto* s = db.get_text_style("STANDARD");
    ASSERT_TRUE(s != nullptr);
    ASSERT_EQ(s->name, "STANDARD");
    ASSERT_EQ(s->font_family, "Arial");
    ASSERT_NEAR(s->fixed_height, 0.0, 1e-9);
    ASSERT_NEAR(s->width_factor, 1.0, 1e-9);

    return true;
}

TEST_CASE(TextStyleTable_AddCustomTextStyle) {
    CadDatabase db;
    CadTextStyle title_style;
    title_style.name = "TITLE";
    title_style.font_family = "Inter";
    title_style.fixed_height = 3.5;
    title_style.width_factor = 0.9;
    title_style.oblique_angle_rad = 0.2618; // ~15 deg

    ASSERT_TRUE(db.add_text_style(title_style));
    ASSERT_TRUE(db.has_text_style("TITLE"));
    ASSERT_TRUE(db.has_text_style("title"));

    const auto* s = db.get_text_style("title");
    ASSERT_TRUE(s != nullptr);
    ASSERT_EQ(s->font_family, "Inter");
    ASSERT_NEAR(s->fixed_height, 3.5, 1e-6);
    ASSERT_NEAR(s->width_factor, 0.9, 1e-6);

    return true;
}

TEST_CASE(TextStyleTable_CaseInsensitiveLookup) {
    CadDatabase db;
    ASSERT_TRUE(db.has_text_style("StAnDaRd"));
    const auto* s = db.get_text_style("StAnDaRd");
    ASSERT_TRUE(s != nullptr);
    ASSERT_EQ(s->name, "STANDARD");
    return true;
}

TEST_CASE(TextStyleTable_RejectsInvalidMetrics) {
    CadDatabase db;
    CadTextStyle bad;
    bad.name = "BAD_HEIGHT";
    bad.fixed_height = -1.0;
    ASSERT_FALSE(db.add_text_style(bad));

    bad.fixed_height = 0.0;
    bad.name = "BAD_WIDTH";
    bad.width_factor = 0.0; // must be > 0
    ASSERT_FALSE(db.add_text_style(bad));

    bad.width_factor = -0.5;
    ASSERT_FALSE(db.add_text_style(bad));

    bad.width_factor = 1.0;
    bad.name = "BAD_OBLIQUE";
    bad.oblique_angle_rad = std::numeric_limits<double>::quiet_NaN();
    ASSERT_FALSE(db.add_text_style(bad));

    return true;
}

TEST_CASE(DimStyleTable_DefaultStandardExists) {
    CadDatabase db;
    ASSERT_TRUE(db.has_dim_style("STANDARD"));
    ASSERT_TRUE(db.has_dim_style("standard"));

    const auto* d = db.get_dim_style("STANDARD");
    ASSERT_TRUE(d != nullptr);
    ASSERT_EQ(d->name, "STANDARD");
    ASSERT_NEAR(d->text_height, 0.60, 1e-6);
    ASSERT_NEAR(d->tick_size, 0.20, 1e-6);
    ASSERT_EQ(d->precision, 2);

    return true;
}

TEST_CASE(DimStyleTable_AddAndRetrieveCustom) {
    CadDatabase db;
    DimStyle custom;
    custom.name = "METRIC_MILLIMETER";
    custom.text_height = 2.5;
    custom.tick_size = 1.25;
    custom.extension_offset = 1.0;
    custom.extension_overshoot = 1.5;
    custom.unit_suffix = " mm";
    custom.precision = 0;

    ASSERT_TRUE(db.add_dim_style(custom));
    ASSERT_TRUE(db.has_dim_style("metric_millimeter"));

    const auto* d = db.get_dim_style("METRIC_MILLIMETER");
    ASSERT_TRUE(d != nullptr);
    ASSERT_EQ(d->name, "METRIC_MILLIMETER");
    ASSERT_NEAR(d->text_height, 2.5, 1e-6);
    ASSERT_EQ(d->unit_suffix, " mm");
    ASSERT_EQ(d->precision, 0);

    // Verify clear() resets back to defaults
    db.clear();
    ASSERT_FALSE(db.has_dim_style("METRIC_MILLIMETER"));
    ASSERT_TRUE(db.has_dim_style("STANDARD"));

    return true;
}

// A pattern length of -1 is refused. DASHED stays 12.7 and -6.35.
// Naming DASHED again replaces that entry, and the table stays six long.
// Naming STANDARD again replaces its width. The name stays STANDARD.
TEST_CASE(StyleTable_ANegativeLengthIsRefusedAndTheSameNameReplaces) {
    CadDatabase db;
    ASSERT_EQ(db.linetypes().size(), std::size_t{6});
    ASSERT_EQ(db.text_styles().size(), std::size_t{1});

    CadLinetype negative;
    negative.name = "GAP";
    negative.pattern = {1.0, -1.0};
    negative.pattern_length = -1.0;
    ASSERT_FALSE(db.add_linetype(negative));
    ASSERT_EQ(db.last_error(), KernelError::InvalidLinetype);
    ASSERT_FALSE(db.has_linetype("GAP"));
    ASSERT_EQ(db.linetypes().size(), std::size_t{6});
    const CadLinetype* dashed = db.get_linetype("DASHED");
    ASSERT_TRUE(dashed != nullptr);
    ASSERT_EQ(dashed->pattern.size(), std::size_t{2});
    ASSERT_NEAR(dashed->pattern[0], 12.7, 0.0);
    ASSERT_NEAR(dashed->pattern[1], -6.35, 0.0);
    ASSERT_NEAR(dashed->pattern_length, 19.05, 0.0);

    CadLinetype again;
    again.name = "DASHED";
    again.pattern = {4.0, -2.0};
    again.pattern_length = 6.0;
    ASSERT_TRUE(db.add_linetype(again));
    ASSERT_EQ(db.linetypes().size(), std::size_t{6});
    dashed = db.get_linetype("DASHED");
    ASSERT_TRUE(dashed != nullptr);
    ASSERT_EQ(dashed->name, "DASHED");
    ASSERT_EQ(dashed->pattern.size(), std::size_t{2});
    ASSERT_NEAR(dashed->pattern[0], 4.0, 0.0);
    ASSERT_NEAR(dashed->pattern[1], -2.0, 0.0);
    ASSERT_NEAR(dashed->pattern_length, 6.0, 0.0);
    const CadLinetype* solid = db.get_linetype("CONTINUOUS");
    ASSERT_TRUE(solid != nullptr);
    ASSERT_TRUE(solid->pattern.empty());

    CadTextStyle title;
    title.name = "STANDARD";
    title.width_factor = 2.0;
    ASSERT_TRUE(db.add_text_style(title));
    ASSERT_EQ(db.text_styles().size(), std::size_t{1});
    const CadTextStyle* standard = db.get_text_style("STANDARD");
    ASSERT_TRUE(standard != nullptr);
    ASSERT_EQ(standard->name, "STANDARD");
    ASSERT_NEAR(standard->width_factor, 2.0, 0.0);
    ASSERT_NEAR(standard->fixed_height, 0.0, 0.0);
    return true;
}
