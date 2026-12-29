// Inclusive coordinate envelope +/-1e8.
//
// A coordinate is in range when |x| and |y| are at most 1e8. The next
// representable value past either side is CoordinateOutOfRange. Values
// immediately past the previous +/-1e7 limit are in range. A square of side
// 10 has area 100, and a dimension of that side at precision 6 reads
// 10.000000. Boundary squares sit wholly inside the envelope.
#include "test_framework.h"
#include "kernel.h"
#include <cmath>
#include <cstdint>
#include <limits>
#include <string>

using namespace nscad::kernel;

namespace {

constexpr double kSide = 10.0;
constexpr double kNew = 1e8;
constexpr double kOld = 1e7;
const double kInf = std::numeric_limits<double>::infinity();

DimStyle side_style() {
    DimStyle style;
    style.name.clear();
    style.precision = static_cast<std::uint8_t>(6);
    style.tick_size = 0.0;
    style.extension_offset = 0.0;
    style.extension_overshoot = 0.0;
    return style;
}

// Axis-aligned square of side 10 with its minimum corner at (x0, y0).
// The dimension of the bottom edge is offset upward by 1, which stays
// inside the square, so no generated dimension point leaves the envelope.
bool square_of_side_10(double x0, double y0) {
    const Polygon2D poly{{x0, y0},
                         {x0 + kSide, y0},
                         {x0 + kSide, y0 + kSide},
                         {x0, y0 + kSide}};
    ASSERT_TRUE(poly.validate() == KernelError::None);
    ASSERT_NEAR(poly.area(), 100.0, 0.0);

    const DimStyle style = side_style();
    const Point2D a{x0, y0};
    const Point2D b{x0 + kSide, y0};
    const DimensionGeometry g = Dimension::calculate(a, b, 1.0, style);
    ASSERT_TRUE(g.error == KernelError::None);
    ASSERT_NEAR(g.measured_length, kSide, 0.0);
    ASSERT_EQ(g.formatted_text, std::string("10.000000"));

    CadDatabase db;
    const uint64_t dim = Dimension::measure_segment(db, a, b, 1.0, style);
    ASSERT_TRUE(dim != 0u);
    const CadEntity* ent = db.get_entity(dim);
    ASSERT_TRUE(ent != nullptr);
    ASSERT_EQ(ent->text_override(), std::string("10.000000"));
    ASSERT_NEAR(ent->measured_value(), kSide, 0.0);

    const uint64_t id = db.add_polyline(
        {{x0, y0}, {x0 + kSide, y0}, {x0 + kSide, y0 + kSide}, {x0, y0 + kSide}}, true);
    ASSERT_TRUE(id != 0u);
    ASSERT_EQ(db.last_error(), KernelError::None);
    return true;
}

bool endpoint_accepted(double x, double y) {
    CadDatabase db;
    const uint64_t id = db.add_line({0.0, 0.0}, {x, y});
    ASSERT_TRUE(id != 0u);
    ASSERT_EQ(db.last_error(), KernelError::None);
    const CadEntity* ent = db.get_entity(id);
    ASSERT_TRUE(ent != nullptr);
    ASSERT_NEAR(ent->end_pt().x, x, 0.0);
    ASSERT_NEAR(ent->end_pt().y, y, 0.0);
    return true;
}

} // namespace

// One ULP at 1e8 is 2^-26. This is a property of IEEE doubles, independent
// of the policy value.
TEST_CASE(Envelope_UlpAt1e8) {
    const double ulp = std::nextafter(kNew, kInf) - kNew;
    ASSERT_NEAR(ulp, 1.4901161193847656e-8, 0.0);
    ASSERT_NEAR(ulp, std::ldexp(1.0, -26), 0.0);
    return true;
}

TEST_CASE(Envelope_MaxCoordinateIs1e8) {
    ASSERT_NEAR(policy::MAX_COORDINATE, kNew, 0.0);
    ASSERT_NEAR(policy::MAX_COORDINATE, kNew, 0.0);
    return true;
}

// The floor stays GEOMETRIC_EPS / MAX_COORDINATE, which is 1e-14 at 1e8.
TEST_CASE(Envelope_AngleAbsFollowsEnvelope) {
    ASSERT_NEAR(policy::ANGLE_ABS, policy::GEOMETRIC_EPS / policy::MAX_COORDINATE, 0.0);
    ASSERT_NEAR(policy::ANGLE_ABS, 1e-14, 0.0);
    return true;
}

TEST_CASE(Envelope_ErrorTextStates1e8) {
    const std::string msg = to_string(KernelError::CoordinateOutOfRange);
    ASSERT_TRUE(msg.find("1e8") != std::string::npos);
    ASSERT_TRUE(msg.find("1e7") == std::string::npos);
    return true;
}

// Ordinary squares that were inside +/-1e7 stay side 10, area 100, text
// 10.000000. The second square uses the old inclusive boundary.
TEST_CASE(Envelope_OrdinaryOldSquaresUnchanged) {
    ASSERT_TRUE(square_of_side_10(0.0, 0.0));
    ASSERT_TRUE(square_of_side_10(kOld - kSide, 0.0));
    ASSERT_TRUE(square_of_side_10(0.0, kOld - kSide));
    ASSERT_TRUE(square_of_side_10(-kOld, 0.0));
    ASSERT_TRUE(square_of_side_10(0.0, -kOld));
    return true;
}

// The first double past +/-1e7, on each axis and sign, is now in range.
// Integer squares that extend 10 past that old limit have area 100.
TEST_CASE(Envelope_JustPastOldLimitAccepted) {
    const double past_pos = std::nextafter(kOld, kInf);
    const double past_neg = std::nextafter(-kOld, -kInf);
    ASSERT_TRUE(endpoint_accepted(past_pos, 0.0));
    ASSERT_TRUE(endpoint_accepted(past_neg, 0.0));
    ASSERT_TRUE(endpoint_accepted(0.0, past_pos));
    ASSERT_TRUE(endpoint_accepted(0.0, past_neg));
    ASSERT_TRUE(square_of_side_10(kOld, 0.0));
    ASSERT_TRUE(square_of_side_10(-kOld - kSide, 0.0));
    ASSERT_TRUE(square_of_side_10(0.0, kOld));
    ASSERT_TRUE(square_of_side_10(0.0, -kOld - kSide));
    return true;
}

// +/-1e8 itself is accepted, on both axes, both signs, and at the corner.
TEST_CASE(Envelope_ExactLimitAccepted) {
    ASSERT_TRUE(endpoint_accepted(kNew, 0.0));
    ASSERT_TRUE(endpoint_accepted(-kNew, 0.0));
    ASSERT_TRUE(endpoint_accepted(0.0, kNew));
    ASSERT_TRUE(endpoint_accepted(0.0, -kNew));
    ASSERT_TRUE(endpoint_accepted(kNew, kNew));
    ASSERT_TRUE(endpoint_accepted(-kNew, -kNew));
    return true;
}

// Squares of side 10 lying on each boundary, wholly inside.
// +x: x in [1e8 - 10, 1e8], y in [0, 10], and the three mirrors.
TEST_CASE(Envelope_BoundarySquaresInside) {
    ASSERT_TRUE(square_of_side_10(kNew - kSide, 0.0));
    ASSERT_TRUE(square_of_side_10(-kNew, 0.0));
    ASSERT_TRUE(square_of_side_10(0.0, kNew - kSide));
    ASSERT_TRUE(square_of_side_10(0.0, -kNew));
    return true;
}

// The next double past +/-1e8 is CoordinateOutOfRange on each axis and sign.
// A refused add leaves the document unchanged (add returns 0).
TEST_CASE(Envelope_NextAfterLimitRejectedPreservesDocument) {
    const double past_pos = std::nextafter(kNew, kInf);
    const double past_neg = std::nextafter(-kNew, -kInf);
    const Point2D bad[] = {{past_pos, 0.0}, {past_neg, 0.0}, {0.0, past_pos}, {0.0, past_neg},
                           {past_pos, past_pos}, {kNew, past_pos}};
    for (const Point2D& p : bad) {
        CadDatabase db;
        const uint64_t keep = db.add_line({0.0, 0.0}, {kSide, 0.0});
        ASSERT_TRUE(keep != 0u);
        const std::string before = db.serialize();
        ASSERT_EQ(db.add_line({0.0, 0.0}, p), 0u);
        ASSERT_EQ(db.last_error(), KernelError::CoordinateOutOfRange);
        ASSERT_EQ(db.serialize(), before);
        ASSERT_EQ(db.size(), std::size_t{1});
        const Polygon2D poly{{0.0, 0.0}, p, {p.x, p.y + kSide}, {0.0, kSide}};
        ASSERT_TRUE(poly.validate() == KernelError::CoordinateOutOfRange);
    }
    return true;
}

// move_entity copies first and writes only a valid result. A delta that
// lands past 1e8 leaves the stored line where it was.
TEST_CASE(Envelope_FailedMovePreservesLine) {
    CadDatabase db;
    const uint64_t id = db.add_line({0.0, 0.0}, {kSide, 0.0});
    ASSERT_TRUE(id != 0u);
    const std::string before = db.serialize();
    const double past = std::nextafter(kNew, kInf);
    ASSERT_FALSE(db.move_entity(id, {past, 0.0}));
    ASSERT_EQ(db.last_error(), KernelError::CoordinateOutOfRange);
    ASSERT_EQ(db.serialize(), before);
    const CadEntity* ent = db.get_entity(id);
    ASSERT_TRUE(ent != nullptr);
    ASSERT_NEAR(ent->start_pt().x, 0.0, 0.0);
    ASSERT_NEAR(ent->end_pt().x, kSide, 0.0);
    ASSERT_NEAR(ent->end_pt().y, 0.0, 0.0);
    return true;
}

// measure_segment writes nothing when a witness is past the envelope.
TEST_CASE(Envelope_FailedMeasurePreservesDocument) {
    CadDatabase db;
    const uint64_t id = db.add_line({0.0, 0.0}, {kSide, 0.0});
    ASSERT_TRUE(id != 0u);
    const std::string before = db.serialize();
    const double past = std::nextafter(kNew, kInf);
    ASSERT_EQ(Dimension::measure_segment(db, {0.0, 0.0}, {past, 0.0}, 1.0, side_style()), 0u);
    ASSERT_EQ(db.last_error(), KernelError::CoordinateOutOfRange);
    ASSERT_EQ(db.serialize(), before);
    ASSERT_EQ(db.size(), std::size_t{1});
    return true;
}
