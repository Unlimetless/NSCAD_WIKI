// Polygon2D / Region input validation. An invalid polygon
// or region must have documented safe results and a reported reason.
#include "test_framework.h"
#include "kernel.h"
#include "nscad/polygon_offset.hpp"
#include "nscad/polygon_slice.hpp"
#include <cmath>
#include <limits>

using namespace nscad::kernel;

namespace {
const double NaN = std::numeric_limits<double>::quiet_NaN();
} // namespace

TEST_CASE(ValidateOk) {
    const Polygon2D sq{{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}};
    ASSERT_TRUE(sq.validate() == KernelError::None);
    return true;
}

TEST_CASE(ValidateNaN) {
    const Polygon2D bad{{0.0, 0.0}, {NaN, 0.0}, {10.0, 10.0}, {0.0, 10.0}};
    ASSERT_TRUE(bad.validate() == KernelError::InvalidCoordinates);
    ASSERT_FALSE(bad.contains_point(Point2D{5.0, 5.0}));
    ASSERT_FALSE(bad.is_simple());
    ASSERT_NEAR(bad.area(), 0.0, 0.0);
    const Point2D c = bad.centroid();
    ASSERT_NEAR(c.x, 0.0, 0.0);
    ASSERT_NEAR(c.y, 0.0, 0.0);
    return true;
}

TEST_CASE(ValidateRange) {
    const Polygon2D bad{{0.0, 0.0}, {2e8, 0.0}, {2e8, 10.0}, {0.0, 10.0}};
    ASSERT_TRUE(bad.validate() == KernelError::CoordinateOutOfRange);
    ASSERT_FALSE(bad.contains_point(Point2D{5.0, 5.0}));
    return true;
}

TEST_CASE(ValidateTwoPoints) {
    const Polygon2D bad{{0.0, 0.0}, {1.0, 0.0}};
    ASSERT_TRUE(bad.validate() == KernelError::DegeneratePolygon);
    const Point2D c = bad.centroid();
    ASSERT_NEAR(c.x, 0.0, 0.0);
    ASSERT_NEAR(c.y, 0.0, 0.0);
    ASSERT_NEAR(bad.area(), 0.0, 0.0);
    return true;
}

TEST_CASE(ValidateDuplicates) {
    const Polygon2D bad{{0.0, 0.0}, {0.0, 0.0}, {1.0, 0.0}, {1.0, 0.0}};
    ASSERT_TRUE(bad.validate() == KernelError::DegeneratePolygon);
    return true;
}

TEST_CASE(ValidateCollinear) {
    const Polygon2D bad{{0.0, 0.0}, {1.0, 0.0}, {2.0, 0.0}};
    ASSERT_TRUE(bad.validate() == KernelError::DegeneratePolygon);
    ASSERT_FALSE(bad.contains_point(Point2D{1.0, 0.0}));
    return true;
}

TEST_CASE(OffsetInvalidEmpty) {
    const Polygon2D bad{{0.0, 0.0}, {NaN, 0.0}, {10.0, 10.0}, {0.0, 10.0}};
    ASSERT_TRUE(offset(bad, 1.0).empty());

    const Polygon2D sq{{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}};
    ASSERT_EQ(offset(sq, 1.0).size(), std::size_t{4});
    return true;
}

TEST_CASE(SliceBadCutter) {
    const Polygon2D sq{{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}};

    ASSERT_TRUE(slice(sq, Point2D{NaN, 0.0}, Point2D{5.0, 5.0}).empty());
    ASSERT_TRUE(slice(sq, Point2D{5.0, 5.0}, Point2D{5.0, 5.0}).empty());

    const auto pieces = slice(sq, Point2D{5.0, -1.0}, Point2D{5.0, 11.0});
    ASSERT_EQ(pieces.size(), std::size_t{2});
    return true;
}

TEST_CASE(RegionInvalid) {
    const Polygon2D nan_poly{{0.0, 0.0}, {NaN, 0.0}, {10.0, 10.0}, {0.0, 10.0}};
    Region bad{nan_poly, {}};
    ASSERT_TRUE(validate(bad) == KernelError::InvalidCoordinates);
    ASSERT_FALSE(is_point_inside(bad, Point2D{5.0, 5.0}));
    ASSERT_NEAR(signed_area(bad), 0.0, 0.0);
    ASSERT_TRUE(decompose_into_simple_regions(bad).empty());

    const Polygon2D sq{{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}};
    Region ok{sq, {}};
    ASSERT_TRUE(validate(ok) == KernelError::None);
    ASSERT_TRUE(is_point_inside(ok, Point2D{5.0, 5.0}));
    ASSERT_EQ(decompose_into_simple_regions(ok).size(), std::size_t{1});
    return true;
}

TEST_CASE(RegionBadHole) {
    const Polygon2D sq{{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}};
    const Polygon2D two_point_hole{{3.0, 3.0}, {4.0, 4.0}};
    Region bad{sq, {two_point_hole}};
    ASSERT_TRUE(validate(bad) == KernelError::DegeneratePolygon);
    return true;
}
