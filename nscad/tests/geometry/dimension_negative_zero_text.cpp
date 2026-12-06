// NSCAD 2D CAD Kernel - dimension text never shows -0
//
// format_length wrote the to_chars output verbatim, so a value that rounds
// to zero but is negative printed a sign: -0.0, -0.004 and the ordinate
// offset 0.3 - (0.1 + 0.2) = -5.55e-17 all gave "-0.00". The text denotes
// the rounded value, which is 0, so it now prints "0.00". A value that
// rounds to a non-zero magnitude keeps its sign.
#include "test_framework.h"
#include "kernel.h"
#include <string>

using namespace nscad::kernel;

TEST_CASE(FormatLength_RoundsToZero_NoSign) {
    ASSERT_EQ(Dimension::format_length(-0.0, 2, ""), "0.00");
    ASSERT_EQ(Dimension::format_length(-0.004, 2, ""), "0.00");
    ASSERT_EQ(Dimension::format_length(-5.55e-17, 2, ""), "0.00");
    ASSERT_EQ(Dimension::format_length(-0.4, 0, ""), "0");
    ASSERT_EQ(Dimension::format_length(-1e-7, 6, ""), "0.000000");
    ASSERT_EQ(Dimension::format_length(-0.0, 2, " m"), "0.00 m");
    // The suffix is not part of the number: a suffix of "-0" stays.
    ASSERT_EQ(Dimension::format_length(-0.0, 1, "-0"), "0.0-0");
    return true;
}

TEST_CASE(FormatLength_NonZeroMagnitude_KeepsSign) {
    ASSERT_EQ(Dimension::format_length(-0.005, 2, ""), "-0.01");
    ASSERT_EQ(Dimension::format_length(-0.6, 0, ""), "-1");
    ASSERT_EQ(Dimension::format_length(-1e-6, 6, ""), "-0.000001");
    ASSERT_EQ(Dimension::format_length(-10.0, 1, ""), "-10.0");
    ASSERT_EQ(Dimension::format_length(-100.004, 2, ""), "-100.00");
    ASSERT_EQ(Dimension::format_length(0.004, 2, ""), "0.00");
    return true;
}

TEST_CASE(Ordinate_RoundingOffset_PrintsZero) {
    const double datum_x = 0.1 + 0.2;
    ASSERT_TRUE(0.3 - datum_x < 0.0);
    const auto g = Dimension::calculate_ordinate({datum_x, 0.0}, {0.3, 0.0}, {0.3, 5.0}, OrdinateAxis::X);
    ASSERT_TRUE(g.error == KernelError::None);
    ASSERT_EQ(g.formatted_text, "0.00");
    ASSERT_EQ(Dimension::calculate_ordinate({1.0, 0.0}, {0.997, 0.0}, {0.997, 5.0}, OrdinateAxis::X).formatted_text,
              "0.00");
    CadDatabase db;
    const auto id = Dimension::measure_ordinate(db, {datum_x, 0.0}, {0.3, 0.0}, {0.3, 5.0}, OrdinateAxis::X);
    ASSERT_TRUE(id != 0u);
    ASSERT_EQ(db.get_entity(id)->text_override(), "0.00");
    ASSERT_EQ(Dimension::format_auto_text(DimensionType::Ordinate, 0.3 - datum_x, 2, ""), "0.00");
    ASSERT_EQ(Dimension::format_auto_text(DimensionType::Radial, -0.0, 2, ""), "R0.00");
    return true;
}
