// the dimension style field contract has ONE source of
// truth (DimStyle::validate), every calculate* helper reports an invalid
// style as InvalidDimStyle, and a rejected dim style is a corrupt record.
#include "test_framework.h"
#include "kernel.h"
#include <cmath>
#include <limits>
#include <string>

using namespace nscad::kernel;

namespace {
const double NaN = std::numeric_limits<double>::quiet_NaN();
const double Inf = std::numeric_limits<double>::infinity();
} // namespace

// ----- DimStyle::validate ----------------------------------------------------

TEST_CASE(DefaultDimStyle_Valid) {
    const DimStyle style;
    ASSERT_TRUE(style.validate() == KernelError::None);
    return true;
}

TEST_CASE(TextHeightOutOfRange_InvalidDimStyle) {
    DimStyle style;
    style.text_height = 0.0;
    ASSERT_TRUE(style.validate() == KernelError::InvalidDimStyle);

    style.text_height = -1.0;
    ASSERT_TRUE(style.validate() == KernelError::InvalidDimStyle);

    style.text_height = NaN;
    ASSERT_TRUE(style.validate() == KernelError::InvalidDimStyle);

    return true;
}

TEST_CASE(TextGapNegative_InvalidDimStyle) {
    DimStyle style;
    style.text_gap = -0.1;
    ASSERT_TRUE(style.validate() == KernelError::InvalidDimStyle);
    return true;
}

TEST_CASE(TickSizeInfinite_InvalidDimStyle) {
    DimStyle style;
    style.tick_size = Inf;
    ASSERT_TRUE(style.validate() == KernelError::InvalidDimStyle);
    return true;
}

TEST_CASE(TierSpacingZero_Valid) {
    DimStyle style;
    style.tier_spacing = 0.0;
    ASSERT_TRUE(style.validate() == KernelError::None);
    return true;
}

// ----- Dimension calculate* helpers ------------------------------------------

TEST_CASE(CalculateNaNTextGap_InvalidDimStyle) {
    DimStyle style;
    style.text_gap = NaN;
    const auto g = Dimension::calculate(Point2D{0.0, 0.0}, Point2D{10.0, 0.0}, 2.0, style);
    ASSERT_TRUE(g.error == KernelError::InvalidDimStyle);
    return true;
}

TEST_CASE(CalculateDefaultStyle_NoError) {
    const DimStyle style;
    const auto g = Dimension::calculate(Point2D{0.0, 0.0}, Point2D{10.0, 0.0}, 2.0, style);
    ASSERT_TRUE(g.error == KernelError::None);
    return true;
}

TEST_CASE(RadialNaNTextHeight_InvalidDimStyle) {
    DimStyle style;
    style.text_height = NaN;
    const auto g = Dimension::calculate_radial(Point2D{0.0, 0.0}, Point2D{5.0, 0.0}, style);
    ASSERT_TRUE(g.error == KernelError::InvalidDimStyle);
    return true;
}

TEST_CASE(OrdinateNaNTextHeight_InvalidDimStyle) {
    DimStyle style;
    style.text_height = NaN;
    const auto g = Dimension::calculate_ordinate(Point2D{0.0, 0.0}, Point2D{5.0, 0.0},
                                                 Point2D{5.0, 3.0}, OrdinateAxis::X, style);
    ASSERT_TRUE(g.error == KernelError::InvalidDimStyle);
    return true;
}

// ----- Dimension::explode ----------------------------------------------------

TEST_CASE(ExplodeInvalidStyle_Empty) {
    CadEntity dim;
    dim.become(EntityType::Dimension);
    dim.dim_p1() = {10.0, 10.0};
    dim.dim_p2() = {20.0, 10.0};
    dim.origin1() = {10.0, 10.0};
    dim.origin2() = {20.0, 10.0};
    dim.dim_type() = DimensionType::Aligned;

    DimStyle style;
    style.text_gap = NaN;
    ASSERT_TRUE(Dimension::explode(dim, style).empty());

    return true;
}

// ----- CadDatabase::add_dim_style --------------------------------------------

TEST_CASE(AddDimStyleNaNTickSize_Rejected) {
    CadDatabase db;
    DimStyle style;
    style.name = "BAD";
    style.tick_size = NaN;
    ASSERT_FALSE(db.add_dim_style(style));
    ASSERT_FALSE(db.has_dim_style("BAD"));
    return true;
}

// ----- Persistence ------------------------------------------------------------

TEST_CASE(LoadInvalidDimStyleField_CorruptStyle) {
    CadDatabase db;
    DimStyle style;
    style.name = "CUSTOM";
    style.text_height = 2.5;
    ASSERT_TRUE(db.add_dim_style(style));

    const std::string doc = serialize_database(db);
    const std::string from = "\"text_height\": 2.5";
    const std::string to = "\"text_height\": -1";
    const std::size_t pos = doc.find(from);
    ASSERT_TRUE(pos != std::string::npos);

    std::string corrupt = doc;
    corrupt.replace(pos, from.size(), to);

    CadDatabase loaded;
    const auto res = deserialize_database(loaded, corrupt);
    ASSERT_FALSE(res.ok);
    ASSERT_TRUE(res.error == PersistenceError::CorruptStyle);

    return true;
}

// ----- Error string -----------------------------------------------------------

TEST_CASE(InvalidDimStyle_ToStringKnown) {
    const std::string text = to_string(KernelError::InvalidDimStyle);
    ASSERT_TRUE(text != std::string("Unknown"));
    return true;
}
