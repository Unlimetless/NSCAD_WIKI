// the Dimension calculate* helpers must report WHY they
// failed through a KernelError field, and non-finite or out-of-envelope
// input must not leak NaN into the results.
#include "test_framework.h"
#include "kernel.h"
#include <cmath>
#include <limits>

using namespace nscad::kernel;

namespace {
const double NaN = std::numeric_limits<double>::quiet_NaN();
const double Inf = std::numeric_limits<double>::infinity();
} // namespace

// ----- Dimension::calculate (start, end, offset) ------------------------------

TEST_CASE(CalculateNaNStart_InvalidCoordinates) {
    const auto g = Dimension::calculate(Point2D{NaN, 0.0}, Point2D{10.0, 0.0}, 2.0);
    ASSERT_TRUE(g.error == KernelError::InvalidCoordinates);
    return true;
}

TEST_CASE(CalculateInfiniteOffset_InvalidCoordinates) {
    const auto g = Dimension::calculate(Point2D{0.0, 0.0}, Point2D{10.0, 0.0}, Inf);
    ASSERT_TRUE(g.error == KernelError::InvalidCoordinates);
    return true;
}

TEST_CASE(CalculateOutOfEnvelopeX_CoordinateOutOfRange) {
    const double big = policy::MAX_COORDINATE * 2.0;
    const auto g = Dimension::calculate(Point2D{0.0, 0.0}, Point2D{big, 0.0}, 2.0);
    ASSERT_TRUE(g.error == KernelError::CoordinateOutOfRange);
    return true;
}

TEST_CASE(CalculateCoincidentPoints_DegenerateDimension) {
    const auto g = Dimension::calculate(Point2D{3.0, 4.0}, Point2D{3.0, 4.0}, 2.0);
    ASSERT_TRUE(g.error == KernelError::DegenerateDimension);
    return true;
}

TEST_CASE(CalculateThroughAPoint_LengthAndAZeroSpan) {
    const auto placed = Dimension::calculate(Point2D{0.0, 0.0}, Point2D{10.0, 0.0}, Point2D{5.0, 2.0});
    ASSERT_TRUE(placed.error == KernelError::None);
    ASSERT_NEAR(placed.measured_length, 10.0, 1e-9);

    const auto flat = Dimension::calculate(Point2D{3.0, 4.0}, Point2D{3.0, 4.0}, Point2D{3.0, 6.0});
    ASSERT_TRUE(flat.error == KernelError::DegenerateDimension);

    DimStyle style;
    style.text_height = 0.0;
    const auto broken = Dimension::calculate(Point2D{0.0, 0.0}, Point2D{10.0, 0.0}, Point2D{5.0, 2.0}, style);
    ASSERT_TRUE(broken.error == KernelError::InvalidDimStyle);
    return true;
}

TEST_CASE(CalculateValidInput_NoError) {
    const auto g = Dimension::calculate(Point2D{0.0, 0.0}, Point2D{10.0, 0.0}, 2.0);
    ASSERT_TRUE(g.error == KernelError::None);
    ASSERT_NEAR(g.measured_length, 10.0, 1e-9);
    return true;
}

// ----- Dimension::calculate_radial --------------------------------------------

TEST_CASE(RadialCenterOnArc_DegenerateDimension) {
    const auto g = Dimension::calculate_radial(Point2D{1.0, 1.0}, Point2D{1.0, 1.0});
    ASSERT_TRUE(g.error == KernelError::DegenerateDimension);
    return true;
}

TEST_CASE(RadialNaNCenter_InvalidCoordinates) {
    const auto g = Dimension::calculate_radial(Point2D{NaN, 0.0}, Point2D{5.0, 0.0});
    ASSERT_TRUE(g.error == KernelError::InvalidCoordinates);
    return true;
}

// ----- Dimension::calculate_diameter ------------------------------------------

TEST_CASE(DiameterCoincidentPoints_DegenerateDimension) {
    const auto g = Dimension::calculate_diameter(Point2D{2.0, 2.0}, Point2D{2.0, 2.0});
    ASSERT_TRUE(g.error == KernelError::DegenerateDimension);
    return true;
}

TEST_CASE(DiameterPastTheLimit_CoordinateOutOfRange) {
    const double big = policy::MAX_COORDINATE * 2.0;
    const auto g = Dimension::calculate_diameter(Point2D{0.0, 0.0}, Point2D{big, 0.0});
    ASSERT_TRUE(g.error == KernelError::CoordinateOutOfRange);

    DimStyle style;
    style.text_height = 0.0;
    const auto broken = Dimension::calculate_diameter(Point2D{-5.0, 0.0}, Point2D{5.0, 0.0}, style);
    ASSERT_TRUE(broken.error == KernelError::InvalidDimStyle);

    const auto angle = Dimension::calculate_angular(Point2D{0.0, 0.0}, Point2D{10.0, 0.0},
                                                    Point2D{0.0, 10.0}, 5.0, style);
    ASSERT_TRUE(angle.error == KernelError::InvalidDimStyle);
    return true;
}

// ----- Dimension::calculate_angular -------------------------------------------

TEST_CASE(AngularWitnessOnApex_DegenerateDimension) {
    const auto g = Dimension::calculate_angular(Point2D{0.0, 0.0}, Point2D{0.0, 0.0},
                                                Point2D{10.0, 0.0}, 5.0);
    ASSERT_TRUE(g.error == KernelError::DegenerateDimension);
    return true;
}

TEST_CASE(AngularZeroRadius_DegenerateDimension) {
    const auto g = Dimension::calculate_angular(Point2D{0.0, 0.0}, Point2D{10.0, 0.0},
                                                Point2D{0.0, 10.0}, 0.0);
    ASSERT_TRUE(g.error == KernelError::DegenerateDimension);
    return true;
}

TEST_CASE(AngularNaNApex_InvalidCoordinates) {
    const auto g = Dimension::calculate_angular(Point2D{NaN, 0.0}, Point2D{10.0, 0.0},
                                                Point2D{0.0, 10.0}, 5.0);
    ASSERT_TRUE(g.error == KernelError::InvalidCoordinates);
    return true;
}

// ----- Dimension::calculate_ordinate ------------------------------------------

TEST_CASE(OrdinateNaNFeature_InvalidCoordinates) {
    const auto g = Dimension::calculate_ordinate(Point2D{0.0, 0.0}, Point2D{NaN, 0.0},
                                                 Point2D{5.0, 3.0}, OrdinateAxis::X);
    ASSERT_TRUE(g.error == KernelError::InvalidCoordinates);
    return true;
}

TEST_CASE(OrdinateValidInput_NoError) {
    const auto g = Dimension::calculate_ordinate(Point2D{0.0, 0.0}, Point2D{5.0, 0.0},
                                                 Point2D{5.0, 3.0}, OrdinateAxis::X);
    ASSERT_TRUE(g.error == KernelError::None);
    ASSERT_NEAR(g.measured_length, 5.0, 1e-9);
    return true;
}
