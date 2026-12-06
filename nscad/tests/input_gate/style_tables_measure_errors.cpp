// the style tables and the measure_* helpers
// share one error contract, and a measure_* call never touches the database
// unless the dimension can actually be built.
#include "test_framework.h"
#include "kernel.h"
#include <limits>
#include <string>

using namespace nscad::kernel;

namespace {
const double NaN = std::numeric_limits<double>::quiet_NaN();
} // namespace

// ----- Style table error contract ---------------------------------------------

TEST_CASE(AddTextStyleZeroWidthFactor_InvalidTextStyle) {
    CadDatabase db;

    CadTextStyle bad;
    bad.name = "BAD_WIDTH";
    bad.width_factor = 0.0;
    ASSERT_FALSE(db.add_text_style(bad));
    ASSERT_TRUE(db.last_error() == KernelError::InvalidTextStyle);
    ASSERT_FALSE(db.has_text_style("BAD_WIDTH"));

    CadTextStyle good;
    good.name = "GOOD_WIDTH";
    good.width_factor = 0.8;
    ASSERT_TRUE(db.add_text_style(good));
    ASSERT_TRUE(db.last_error() == KernelError::None);
    ASSERT_TRUE(db.has_text_style("GOOD_WIDTH"));

    return true;
}

TEST_CASE(AddLinetypeEmptyName_InvalidLinetype) {
    CadDatabase db;

    CadLinetype bad;
    bad.name = "";
    bad.pattern = {1.0, -1.0};
    ASSERT_FALSE(db.add_linetype(bad));
    ASSERT_TRUE(db.last_error() == KernelError::InvalidLinetype);

    return true;
}

TEST_CASE(AddDimStyleNaNTickSize_InvalidDimStyle) {
    CadDatabase db;

    DimStyle bad;
    bad.name = "BAD_TICK";
    bad.tick_size = NaN;
    ASSERT_FALSE(db.add_dim_style(bad));
    ASSERT_TRUE(db.last_error() == KernelError::InvalidDimStyle);
    ASSERT_FALSE(db.has_dim_style("BAD_TICK"));

    return true;
}

// ----- Persistence ------------------------------------------------------------

TEST_CASE(LoadTextStyleZeroWidthFactor_CorruptStyle) {
    CadDatabase db;
    CadTextStyle custom;
    custom.name = "CUSTOM";
    custom.width_factor = 0.8;
    ASSERT_TRUE(db.add_text_style(custom));

    const std::string doc = serialize_database(db);
    const std::string from = "\"width_factor\": 0.8";
    const std::string to = "\"width_factor\": 0";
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

// ----- measure_* never touches the database on a rejected input ---------------

TEST_CASE(MeasureSegmentInvalidStyle_NoDatabaseChange) {
    CadDatabase db;
    const std::size_t before = db.size();

    DimStyle style;
    style.name = "NAN_HEIGHT";
    style.text_height = NaN;

    const uint64_t id = Dimension::measure_segment(db, {0.0, 0.0}, {10.0, 0.0}, 2.0, style);
    ASSERT_EQ(id, std::uint64_t{0});
    ASSERT_TRUE(db.last_error() == KernelError::InvalidDimStyle);
    ASSERT_EQ(db.size(), before);
    ASSERT_FALSE(db.has_dim_style("NAN_HEIGHT"));

    return true;
}

TEST_CASE(MeasureSegmentNaNStart_InvalidCoordinates) {
    CadDatabase db;
    const std::size_t before = db.size();

    DimStyle style;
    style.name = "NOT_ADDED";

    const uint64_t id = Dimension::measure_segment(db, {NaN, 0.0}, {10.0, 0.0}, 2.0, style);
    ASSERT_EQ(id, std::uint64_t{0});
    ASSERT_TRUE(db.last_error() == KernelError::InvalidCoordinates);
    ASSERT_EQ(db.size(), before);
    ASSERT_FALSE(db.has_dim_style("NOT_ADDED"));

    return true;
}

TEST_CASE(MeasureSegmentDegenerate_DegenerateDimension) {
    CadDatabase db;
    const std::size_t before = db.size();

    const uint64_t id = Dimension::measure_segment(db, {5.0, 5.0}, {5.0, 5.0}, 2.0);
    ASSERT_EQ(id, std::uint64_t{0});
    ASSERT_TRUE(db.last_error() == KernelError::DegenerateDimension);
    ASSERT_EQ(db.size(), before);

    return true;
}

TEST_CASE(MeasureDiameterInvalidStyle_InvalidDimStyle) {
    CadDatabase db;
    const std::size_t before = db.size();

    DimStyle style;
    style.name = "BAD_DIA";
    style.text_height = NaN;

    const uint64_t id = Dimension::measure_diameter(db, {-5.0, 0.0}, {5.0, 0.0}, style);
    ASSERT_EQ(id, std::uint64_t{0});
    ASSERT_TRUE(db.last_error() == KernelError::InvalidDimStyle);
    ASSERT_EQ(db.size(), before);
    ASSERT_FALSE(db.has_dim_style("BAD_DIA"));

    return true;
}

TEST_CASE(MeasureOrdinateInvalidStyle_InvalidDimStyle) {
    CadDatabase db;
    const std::size_t before = db.size();

    DimStyle style;
    style.name = "BAD_ORD";
    style.text_height = NaN;

    const uint64_t id = Dimension::measure_ordinate(db, {100.0, 200.0}, {130.0, 250.0},
                                                    {150.0, 280.0}, OrdinateAxis::X, style);
    ASSERT_EQ(id, std::uint64_t{0});
    ASSERT_TRUE(db.last_error() == KernelError::InvalidDimStyle);
    ASSERT_EQ(db.size(), before);
    ASSERT_FALSE(db.has_dim_style("BAD_ORD"));

    return true;
}

TEST_CASE(MeasureSegmentValid_Succeeds) {
    CadDatabase db;

    const uint64_t id = Dimension::measure_segment(db, {0.0, 0.0}, {10.0, 0.0}, 2.0);
    ASSERT_TRUE(id != 0);
    ASSERT_TRUE(db.last_error() == KernelError::None);
    ASSERT_EQ(db.size(), std::size_t{1});

    return true;
}

// ----- Error strings -----------------------------------------------------------

TEST_CASE(InvalidStyleErrors_ToStringKnown) {
    ASSERT_TRUE(to_string(KernelError::InvalidTextStyle) != std::string("Unknown"));
    ASSERT_TRUE(to_string(KernelError::InvalidLinetype) != std::string("Unknown"));
    return true;
}
