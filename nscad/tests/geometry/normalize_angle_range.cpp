// Geometry::normalize_angle must map every input into
// the half-open range [0, 2*pi). A tiny negative input rounds up to exactly
// TWO_PI after the addition, which is outside the range; the result is
// folded back to 0.0.
#include "test_framework.h"
#include "kernel.h"
#include <cmath>
#include <limits>

using namespace nscad::kernel;

namespace {
inline bool in_range(double r) {
    return r >= 0.0 && r < TWO_PI;
}
} // namespace

// ----- normalize_angle --------------------------------------------------------

TEST_CASE(NormalizeAngle_TinyNegative) {
    const double r = Geometry::normalize_angle(-1e-17);
    ASSERT_TRUE(in_range(r));
    ASSERT_TRUE(r <= 0.0);  // with in_range: exactly zero (no float ==, -Wfloat-equal)

    return true;
}

TEST_CASE(NormalizeAngle_MinusTwoPi) {
    const double r = Geometry::normalize_angle(-TWO_PI);
    ASSERT_TRUE(in_range(r));
    ASSERT_NEAR(r, 2.4492935982947064e-16, 0.0);

    return true;
}

TEST_CASE(NormalizeAngle_TwoPi) {
    const double r = Geometry::normalize_angle(TWO_PI);
    ASSERT_TRUE(in_range(r));
    ASSERT_NEAR(r, 0.0, 1e-12);

    return true;
}

TEST_CASE(NormalizeAngle_FourPi) {
    const double r = Geometry::normalize_angle(2.0 * TWO_PI);
    ASSERT_TRUE(in_range(r));
    ASSERT_NEAR(r, 0.0, 1e-12);

    return true;
}

TEST_CASE(NormalizeAngle_MinusPi) {
    const double r = Geometry::normalize_angle(-PI);
    ASSERT_TRUE(in_range(r));
    ASSERT_NEAR(r, PI, 1e-12);

    return true;
}

TEST_CASE(NormalizeAngle_Infinity_IsNaN) {
    ASSERT_TRUE(std::isnan(Geometry::normalize_angle(std::numeric_limits<double>::infinity())));

    return true;
}

// ----- angle ------------------------------------------------------------------

TEST_CASE(Angle_CoincidentPoints_Zero) {
    const double a = Geometry::angle({1.0, 1.0}, {1.0, 1.0});
    ASSERT_TRUE(a >= 0.0 && a <= 0.0);  // exactly zero without float ==

    return true;
}

TEST_CASE(NormalizeAngle_Large1e7) {
    const double r = Geometry::normalize_angle(1e7);
    ASSERT_TRUE(in_range(r));
    ASSERT_NEAR(r, 2.707543636322236, 0.0);

    return true;
}
