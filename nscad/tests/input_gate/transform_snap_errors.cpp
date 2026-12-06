// transform and snap must report WHY they failed through a
// KernelError field, and non-finite input must not leak NaN into results.
#include "test_framework.h"
#include "kernel.h"
#include <cmath>
#include <limits>
#include <span>

using namespace nscad::kernel;

namespace {
const double NaN = std::numeric_limits<double>::quiet_NaN();
const double Inf = std::numeric_limits<double>::infinity();
} // namespace

// ----- Transform2D::validate ----------------------------------------------------

TEST_CASE(TransformIdentityValidate_None) {
    ASSERT_TRUE(Transform2D::identity().validate() == KernelError::None);
    return true;
}

TEST_CASE(TransformTranslationNaN_InvalidCoordinates) {
    ASSERT_TRUE(Transform2D::translation(NaN, 0.0).validate() == KernelError::InvalidCoordinates);
    return true;
}

TEST_CASE(TransformRotationInfinity_InvalidCoordinates) {
    ASSERT_TRUE(Transform2D::rotation(Inf).validate() == KernelError::InvalidCoordinates);
    return true;
}

TEST_CASE(TransformZeroScaling_SingularTransform) {
    ASSERT_TRUE(Transform2D::scaling(0.0, 1.0).validate() == KernelError::SingularTransform);
    return true;
}

TEST_CASE(TransformMirrorValidate_None) {
    ASSERT_TRUE(Transform2D::mirror(Point2D{0.0, 0.0}, Point2D{1.0, 0.0}).validate() == KernelError::None);
    return true;
}

// ----- SnapEngine ---------------------------------------------------------------

TEST_CASE(SnapNaNCursor_InvalidCoordinates) {
    SnapEngine e;
    const auto res = e.snap(Point2D{NaN, 0.0}, std::span<const CadEntity* const>{});
    ASSERT_FALSE(res.snapped);
    ASSERT_TRUE(res.error == KernelError::InvalidCoordinates);
    return true;
}

TEST_CASE(SnapEngineNaNTolerance_Zero) {
    const SnapEngine e(SNAP_ALL, NaN);
    ASSERT_TRUE(std::fpclassify(e.tolerance()) == FP_ZERO);
    return true;
}

TEST_CASE(SnapOrthoNaNCursor_CursorUnchanged) {
    const Point2D out = snap_ortho(Point2D{0.0, 0.0}, Point2D{NaN, 1.0});
    ASSERT_TRUE(std::isnan(out.x));
    return true;
}

TEST_CASE(SnapPolarNaNIncrement_CursorUnchanged) {
    const Point2D out = snap_polar(Point2D{0.0, 0.0}, Point2D{3.0, 4.0}, NaN);
    ASSERT_NEAR(out.x, 3.0, 1e-12);
    ASSERT_NEAR(out.y, 4.0, 1e-12);
    return true;
}

TEST_CASE(SnapGridInfiniteSpacing_CursorUnchanged) {
    const Point2D out = snap_grid(Point2D{1.2, 3.4}, Inf);
    ASSERT_NEAR(out.x, 1.2, 1e-12);
    ASSERT_NEAR(out.y, 3.4, 1e-12);
    return true;
}
