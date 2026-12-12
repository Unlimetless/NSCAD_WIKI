// Tests for src/polygon/PolygonSlice.cpp.
#include "test_framework.h"
#include "kernel.h"
#include "nscad/polygon_slice.hpp"
#include <limits>

using namespace nscad::kernel;

TEST_CASE(Polygon_SliceAcross) {
    // 10 x 10 square: [0, 10] x [0, 10]
    Polygon2D rect{{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}};

    // Horizontal slice at y = 4.0: cuts into two rectangles
    auto pieces = slice(rect, Point2D{0.0, 4.0}, Point2D{10.0, 4.0});
    ASSERT_EQ(pieces.size(), std::size_t{2});

    double total_sliced_area = pieces[0].area() + pieces[1].area();
    ASSERT_NEAR(total_sliced_area, 100.0, 1e-6);

    // Non-intersecting slice line outside polygon: returns 1 piece (the original)
    auto outside = slice(rect, Point2D{0.0, 20.0}, Point2D{10.0, 20.0});
    ASSERT_EQ(outside.size(), std::size_t{1});
    ASSERT_NEAR(outside[0].area(), 100.0, 1e-6);

    return true;
}

TEST_CASE(Polygon_ASliceRefusesABrokenCutter) {
    const Polygon2D square{{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}};
    const double nan = std::numeric_limits<double>::quiet_NaN();
    ASSERT_TRUE(slice(square, {nan, 0.0}, {nan, 10.0}).empty());
    ASSERT_TRUE(slice(square, {5.0, 0.0}, {5.0, 0.0}).empty());
    ASSERT_NEAR(square.area(), 100.0, 1e-9);
    return true;
}

TEST_CASE(PolygonSlice_ThinPieceBelowLinearEpsIsKept) {
    Polygon2D rect{{0.0, 0.0}, {0.4, 0.0}, {0.4, 1e-3}, {0.0, 1e-3}};
    ASSERT_EQ(rect.validate(), KernelError::None);
    const auto pieces = slice(rect, Point2D{0.0, 2e-6}, Point2D{0.4, 2e-6});
    ASSERT_EQ(pieces.size(), std::size_t{2});
    const double a0 = pieces[0].area();
    const double a1 = pieces[1].area();
    const double small = a0 < a1 ? a0 : a1;
    ASSERT_NEAR(small, 8e-7, 1e-12);
    return true;
}
