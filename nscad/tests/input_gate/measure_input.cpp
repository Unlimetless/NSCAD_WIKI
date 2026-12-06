// NSCAD 2D CAD Kernel - every measure input takes the shared input check
//
// measure_points(p1, p2, q) is calculate(p1, p2, q) plus an insert, so both
// must refuse the same inputs with the same code. measure_points never
// checked q, so a witness past the envelope was accepted, and +-1e308 points
// gave InvalidCoordinates (an overflow to NaN) where the coordinates are
// finite and CoordinateOutOfRange is the true reason. measure_stacked_tiers
// checked its intermediate points for finiteness only, so (1e300, 0) was
// dropped without a word. Now both use check_dim_input: InvalidCoordinates
// for a non-finite value anywhere, then CoordinateOutOfRange, nothing
// written.
#include "test_framework.h"
#include "kernel.h"
#include <cstddef>
#include <initializer_list>
#include <limits>
#include <string>
#include <vector>

using namespace nscad::kernel;

namespace {

constexpr double kInf = std::numeric_limits<double>::infinity();
constexpr double kNaN = std::numeric_limits<double>::quiet_NaN();

struct PointsCase {
    Point2D p1, p2, q;
    KernelError expected;
};

// measure_points refuses exactly as calculate does, inside a transaction
// and with nothing written.
bool points_refused(const PointsCase& c) {
    ASSERT_TRUE(Dimension::calculate(c.p1, c.p2, c.q).error == c.expected);
    CadDatabase db;
    ASSERT_TRUE(db.begin_transaction());
    const std::string doc = db.serialize();
    ASSERT_EQ(Dimension::measure_points(db, c.p1, c.p2, c.q), 0u);
    ASSERT_EQ(db.last_error(), c.expected);
    ASSERT_EQ(db.transaction_delta_count(), 0u);
    ASSERT_TRUE(db.serialize() == doc);
    return true;
}

bool stacked_refused(const Point2D& start, std::vector<Point2D> mids, KernelError expected) {
    CadDatabase db;
    ASSERT_TRUE(db.begin_transaction());
    const std::string doc = db.serialize();
    ASSERT_TRUE(Dimension::measure_stacked_tiers(db, start, {10.0, 0.0}, mids, 1.0).empty());
    ASSERT_EQ(db.last_error(), expected);
    ASSERT_EQ(db.transaction_delta_count(), 0u);
    ASSERT_TRUE(db.serialize() == doc);
    return true;
}

} // namespace

TEST_CASE(MeasurePoints_WitnessOutsideEnvelope_Refused) {
    ASSERT_TRUE(points_refused({{0.0, 0.0}, {10.0, 0.0}, {2e8, 1.0}, KernelError::CoordinateOutOfRange}));
    ASSERT_TRUE(points_refused({{0.0, 0.0}, {10.0, 0.0}, {-5e8, 1.0}, KernelError::CoordinateOutOfRange}));
    return true;
}

TEST_CASE(MeasurePoints_HugeFinite_IsOutOfRange) {
    ASSERT_TRUE(points_refused({{1e308, 0.0}, {-1e308, 0.0}, {0.0, 1.0}, KernelError::CoordinateOutOfRange}));
    return true;
}

// A non-finite value is reported before an out-of-envelope one, as in
// calculate; a non-finite witness point stays InvalidCoordinates.
TEST_CASE(MeasurePoints_NonFiniteFirst) {
    ASSERT_TRUE(points_refused({{0.0, 0.0}, {10.0, 0.0}, {kInf, 1.0}, KernelError::InvalidCoordinates}));
    ASSERT_TRUE(points_refused({{2e8, 0.0}, {10.0, 0.0}, {kNaN, 1.0}, KernelError::InvalidCoordinates}));
    return true;
}

TEST_CASE(MeasurePoints_InsideEnvelope_Accepted) {
    CadDatabase db;
    const auto id = Dimension::measure_points(db, {-1e7, 0.0}, {1e7, 0.0}, {0.0, 1e7});
    ASSERT_TRUE(id != 0);
    ASSERT_NEAR(db.get_entity(id)->measured_value(), 2e7, 1e-6);
    return true;
}

TEST_CASE(StackedTiers_IntermediateOutsideEnvelope_Refused) {
    ASSERT_TRUE(stacked_refused({0.0, 0.0}, {{1e300, 0.0}}, KernelError::CoordinateOutOfRange));
    ASSERT_TRUE(stacked_refused({0.0, 0.0}, {{5.0, 0.0}, {0.0, -2e8}}, KernelError::CoordinateOutOfRange));
    return true;
}

// The whole input is one list: a non-finite intermediate is reported even
// when start is outside the envelope.
TEST_CASE(StackedTiers_NonFiniteFirst) {
    ASSERT_TRUE(stacked_refused({2e8, 0.0}, {{kNaN, 0.0}}, KernelError::InvalidCoordinates));
    ASSERT_TRUE(stacked_refused({0.0, 0.0}, {{5.0, kInf}}, KernelError::InvalidCoordinates));
    return true;
}
