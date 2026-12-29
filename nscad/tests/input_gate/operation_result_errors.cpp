// boolean, hatch and simplify must report WHY a result is
// empty, through a KernelError field on the result struct.
#include "test_framework.h"
#include "kernel.h"
#include <cmath>
#include <limits>
#include <vector>

using namespace nscad::kernel;

namespace {
const double NaN = std::numeric_limits<double>::quiet_NaN();
} // namespace

// ----- polygon_boolean ---------------------------------------------------------

TEST_CASE(BooleanNaNVertex_InvalidCoordinates) {
    const std::vector<Point2D> bad{{0.0, 0.0}, {NaN, 0.0}, {10.0, 10.0}, {0.0, 10.0}};
    const std::vector<Point2D> sq{{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}};

    const auto res = polygon_boolean(bad, sq, PolygonBoolOp::Union);
    ASSERT_TRUE(res.empty());
    ASSERT_TRUE(res.error == KernelError::InvalidCoordinates);
    return true;
}

TEST_CASE(BooleanTwoVertexSubject_DegeneratePolygon) {
    const std::vector<Point2D> two{{0.0, 0.0}, {1.0, 0.0}};
    const std::vector<Point2D> sq{{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}};

    const auto res = polygon_boolean(two, sq, PolygonBoolOp::Union);
    ASSERT_TRUE(res.empty());
    ASSERT_TRUE(res.error == KernelError::DegeneratePolygon);
    return true;
}

TEST_CASE(BooleanCollinearSubject_DegeneratePolygon) {
    const std::vector<Point2D> collinear{{0.0, 0.0}, {1.0, 0.0}, {2.0, 0.0}};
    const std::vector<Point2D> sq{{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}};

    const auto res = polygon_boolean(collinear, sq, PolygonBoolOp::Union);
    ASSERT_TRUE(res.empty());
    ASSERT_TRUE(res.error == KernelError::DegeneratePolygon);
    return true;
}

TEST_CASE(BooleanOutOfRangeVertex_CoordinateOutOfRange) {
    const double big = policy::MAX_COORDINATE * 2.0;
    const std::vector<Point2D> bad{{0.0, 0.0}, {big, 0.0}, {big, 10.0}, {0.0, 10.0}};
    const std::vector<Point2D> sq{{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}};

    const auto res = polygon_boolean(bad, sq, PolygonBoolOp::Union);
    ASSERT_TRUE(res.empty());
    ASSERT_TRUE(res.error == KernelError::CoordinateOutOfRange);
    return true;
}

TEST_CASE(BooleanDisjointSquares_EmptyButNoError) {
    const std::vector<Point2D> a{{0.0, 0.0}, {1.0, 0.0}, {1.0, 1.0}, {0.0, 1.0}};
    const std::vector<Point2D> b{{5.0, 0.0}, {6.0, 0.0}, {6.0, 1.0}, {5.0, 1.0}};

    const auto res = polygon_boolean(a, b, PolygonBoolOp::Intersection);
    ASSERT_TRUE(res.empty());
    ASSERT_TRUE(res.error == KernelError::None);
    return true;
}


// ----- compute_hatch_fill ------------------------------------------------------

TEST_CASE(HatchNaNBoundary_InvalidCoordinates) {
    HatchKernel hk;
    hk.pattern_id = "ANSI31";
    hk.flags = HATCH_NONE;

    PolygonWithHoles pwh;
    pwh.outer = Polygon2D({{0.0, 0.0}, {NaN, 0.0}, {10.0, 10.0}, {0.0, 10.0}});
    hk.boundary_loops.push_back(pwh);

    const auto res = compute_hatch_fill(hk);
    ASSERT_TRUE(res.segments.empty());
    ASSERT_TRUE(res.error == KernelError::InvalidCoordinates);
    return true;
}

TEST_CASE(HatchNoBoundary_DegeneratePolygon) {
    HatchKernel hk;
    hk.pattern_id = "ANSI31";
    hk.flags = HATCH_NONE;

    const auto res = compute_hatch_fill(hk);
    ASSERT_TRUE(res.segments.empty());
    ASSERT_TRUE(res.error == KernelError::DegeneratePolygon);
    return true;
}

TEST_CASE(HatchUnknownPattern_UnknownPattern) {
    HatchKernel hk;
    hk.pattern_id = "NO_SUCH_PATTERN";
    hk.flags = HATCH_NONE;

    PolygonWithHoles pwh;
    pwh.outer = Polygon2D({{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}});
    hk.boundary_loops.push_back(pwh);

    const auto res = compute_hatch_fill(hk);
    ASSERT_TRUE(res.segments.empty());
    ASSERT_FALSE(res.is_solid);
    ASSERT_TRUE(res.error == KernelError::UnknownPattern);
    return true;
}

TEST_CASE(HatchValidSolid_NoError) {
    HatchKernel hk;
    hk.pattern_id = "SOLID";
    hk.flags = HATCH_SOLID;

    PolygonWithHoles pwh;
    pwh.outer = Polygon2D({{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}});
    hk.boundary_loops.push_back(pwh);

    const auto res = compute_hatch_fill(hk);
    ASSERT_TRUE(res.is_solid);
    ASSERT_TRUE(res.error == KernelError::None);
    return true;
}

TEST_CASE(HatchSmallPositiveScale_ValidNotInvalidHatchScale) {
    // Matches DatabaseValidation (scale > 0): positive finite scales in
    // (0, GEOMETRIC_EPS] are valid hatch scales, not InvalidHatchScale
    // (individual pattern lines whose effective spacing <= GEOMETRIC_EPS are
    // skipped cleanly).
    PolygonWithHoles pwh;
    pwh.outer = Polygon2D({{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}});

    for (const double s : {5e-7, 1e-6}) {
        HatchKernel hk;
        hk.pattern_id = "ANSI31";
        hk.flags = HATCH_NONE;
        hk.scale = s;
        hk.boundary_loops.push_back(pwh);
        const auto res = compute_hatch_fill(hk);
        ASSERT_TRUE(res.error == KernelError::None);
    }

    HatchKernel zero_hk;
    zero_hk.pattern_id = "ANSI31";
    zero_hk.flags = HATCH_NONE;
    zero_hk.scale = 0.0;
    zero_hk.boundary_loops.push_back(pwh);
    ASSERT_TRUE(compute_hatch_fill(zero_hk).error == KernelError::InvalidHatchScale);
    return true;
}

// ----- simplify_dp / simplify_dp_closed ----------------------------------------

TEST_CASE(SimplifyNegativeEpsilon_InvalidTolerance) {
    const std::vector<Point2D> pts{{0.0, 0.0}, {5.0, 1.0}, {10.0, 0.0}};

    const auto res = simplify_dp(pts, -1.0);
    ASSERT_TRUE(res.points.empty());
    ASSERT_TRUE(res.error == KernelError::InvalidTolerance);

    const auto ring = simplify_dp_closed(pts, -1.0);
    ASSERT_TRUE(ring.points.empty());
    ASSERT_TRUE(ring.error == KernelError::InvalidTolerance);
    return true;
}

TEST_CASE(SimplifyNaNEpsilon_InvalidTolerance) {
    const std::vector<Point2D> pts{{0.0, 0.0}, {5.0, 1.0}, {10.0, 0.0}};

    const auto res = simplify_dp(pts, NaN);
    ASSERT_TRUE(res.points.empty());
    ASSERT_TRUE(res.error == KernelError::InvalidTolerance);

    const auto ring = simplify_dp_closed(pts, NaN);
    ASSERT_TRUE(ring.points.empty());
    ASSERT_TRUE(ring.error == KernelError::InvalidTolerance);
    return true;
}

TEST_CASE(SimplifyNaNPoint_InvalidCoordinates) {
    const std::vector<Point2D> pts{{0.0, 0.0}, {NaN, 1.0}, {10.0, 0.0}};

    const auto res = simplify_dp(pts, 0.5);
    ASSERT_TRUE(res.points.empty());
    ASSERT_TRUE(res.error == KernelError::InvalidCoordinates);

    const auto ring = simplify_dp_closed(pts, 0.5);
    ASSERT_TRUE(ring.points.empty());
    ASSERT_TRUE(ring.error == KernelError::InvalidCoordinates);
    return true;
}
