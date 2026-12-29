// Tests for src/polygon/PolygonSlice.cpp.
#include "test_framework.h"
#include "kernel.h"
#include "nscad/polygon_slice.hpp"
#include <cmath>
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

TEST_CASE(PolygonSlice_ThinPieceAtWidthCutIsDropped) {
    // A 2*GEOMETRIC_EPS wide strip lies on the closed thin-loop width cut
    // (Polygon2D::validate rejects it as DegeneratePolygon) and must be dropped.
    // A 3*GEOMETRIC_EPS wide strip stays above the cut and yields two valid pieces.
    Polygon2D rect{{0.0, 0.0}, {0.4, 0.0}, {0.4, 1e-3}, {0.0, 1e-3}};
    ASSERT_EQ(rect.validate(), KernelError::None);

    const auto dropped = slice(rect, Point2D{0.0, 2e-6}, Point2D{0.4, 2e-6});
    ASSERT_EQ(dropped.size(), std::size_t{1});
    ASSERT_EQ(dropped[0].validate(), KernelError::None);

    const auto kept = slice(rect, Point2D{0.0, 3e-6}, Point2D{0.4, 3e-6});
    ASSERT_EQ(kept.size(), std::size_t{2});
    ASSERT_EQ(kept[0].validate(), KernelError::None);
    ASSERT_EQ(kept[1].validate(), KernelError::None);
    const double a0 = kept[0].area();
    const double a1 = kept[1].area();
    const double small = a0 < a1 ? a0 : a1;
    ASSERT_NEAR(small, 1.2e-6, 1e-12);
    return true;
}

TEST_CASE(PolygonSlice_LargeCoordinateEnvelope1e8) {
    // 10 x 10 square anchored near MAX_COORDINATE (1e8): verifies that
    // DENOM_EPS (1e-15) behaves cleanly as a divide-by-zero floor across
    // horizontal, near-edge, diagonal, and shallow-angle cutters at 1e8.
    const double B = policy::MAX_COORDINATE - 10.0;
    const Polygon2D rect{{B, B}, {B + 10.0, B}, {B + 10.0, B + 10.0}, {B, B + 10.0}};
    ASSERT_EQ(rect.validate(), KernelError::None);

    auto check_split = [&](const Point2D& a, const Point2D& b, std::size_t expected_count) {
        const auto pieces = slice(rect, a, b);
        if (pieces.size() != expected_count) return false;
        double sum = 0.0;
        for (const auto& p : pieces) {
            if (p.validate() != KernelError::None) return false;
            for (const auto& v : p.vertices) {
                if (!std::isfinite(v.x) || !std::isfinite(v.y)) return false;
            }
            sum += p.area();
        }
        return std::isfinite(sum) && std::abs(sum - 100.0) <= 1e-4;
    };

    ASSERT_TRUE(check_split({B, B + 5.0}, {B + 10.0, B + 5.0}, 2));
    ASSERT_TRUE(check_split({B, B + 1e-6}, {B + 10.0, B + 1e-6}, 1));
    ASSERT_TRUE(check_split({B, B + 2e-6}, {B + 10.0, B + 2e-6}, 1));
    ASSERT_TRUE(check_split({B, B + 3e-6}, {B + 10.0, B + 3e-6}, 2));
    ASSERT_TRUE(check_split({B, B}, {B + 10.0, B + 10.0}, 2));
    ASSERT_TRUE(check_split({B, B + 5.0}, {B + 10.0, B + 5.0 + 1e-7}, 2));
    ASSERT_TRUE(check_split({B, B + 5.0}, {B + 10.0, B + 5.0 + 1e-8}, 2));
    ASSERT_TRUE(check_split({B, B + 2e-6}, {B + 10.0, B + 4e-6}, 2));
    return true;
}

TEST_CASE(PolygonSlice_DenomEpsFallbackAndBandStraddleStayInBounds) {
    // Exercises both DENOM_EPS branches (c_in && !n_in and !c_in && n_in) on
    // edges that straddle the -GEOMETRIC_EPS half-plane boundary:
    //   delta = 5e-16 <= DENOM_EPS (1e-15): hits the DENOM_EPS fallback (t=0.5).
    //   delta = 2e-15 >  DENOM_EPS (1e-15): exercises the clamp so dc/denom
    //     (~+/-5e8) cannot extrapolate a vertex outside the polygon bounds.
    auto check_l_shape = [](const Polygon2D& poly, const Point2D& p1, const Point2D& p2,
                            double min_x, double max_x, double min_y, double max_y) {
        if (poly.validate() != KernelError::None) return false;
        const auto pieces = slice(poly, p1, p2);
        if (pieces.size() != 2) return false;
        double sum = 0.0;
        for (const auto& p : pieces) {
            for (const auto& v : p.vertices) {
                if (!std::isfinite(v.x) || !std::isfinite(v.y)) return false;
                if (v.x < min_x - 1e-5 || v.x > max_x + 1e-5) return false;
                if (v.y < min_y - 1e-5 || v.y > max_y + 1e-5) return false;
            }
            sum += p.area();
        }
        return std::isfinite(sum) && std::abs(sum - 150.0) <= 1e-3;
    };

    for (const double delta : {5e-16, 2e-15}) {
        // !c_in && n_in on edge v2 -> v3
        const Polygon2D left_l{{0.0, -10.0}, {10.0, -10.0},
                               {10.0, -policy::GEOMETRIC_EPS - delta},
                               {5.0, -policy::GEOMETRIC_EPS},
                               {5.0, 10.0}, {0.0, 10.0}};
        ASSERT_TRUE(check_l_shape(left_l, {0.0, 0.0}, {10.0, 0.0}, 0.0, 10.0, -10.0, 10.0));

        // c_in && !n_in on edge v4 -> v5
        const Polygon2D right_l{{0.0, -10.0}, {10.0, -10.0}, {10.0, 10.0}, {5.0, 10.0},
                                {5.0, -policy::GEOMETRIC_EPS},
                                {0.0, -policy::GEOMETRIC_EPS - delta}};
        ASSERT_TRUE(check_l_shape(right_l, {0.0, 0.0}, {10.0, 0.0}, 0.0, 10.0, -10.0, 10.0));
    }

    // Same band-straddle at MAX_COORDINATE (~1e8) where the nextafter pair
    // spans 2 ULP (~2.98e-8 > DENOM_EPS) and previously extrapolated t = -33
    // (165 m along the 5 m edge, 160 m outside the polygon box).
    const double B = policy::MAX_COORDINATE - 20.0;
    const double y_cut = B + 10.0;
    const double y_in = std::nextafter(y_cut - policy::GEOMETRIC_EPS, y_cut);
    const double y_out = std::nextafter(y_cut - policy::GEOMETRIC_EPS, 0.0);
    const Polygon2D far_left_l{{B, B}, {B + 10.0, B}, {B + 10.0, y_out},
                               {B + 5.0, y_in}, {B + 5.0, B + 20.0}, {B, B + 20.0}};
    ASSERT_TRUE(check_l_shape(far_left_l, {B, y_cut}, {B + 10.0, y_cut},
                              B, B + 10.0, B, B + 20.0));
    const Polygon2D far_right_l{{B, B}, {B + 10.0, B}, {B + 10.0, B + 20.0},
                                {B + 5.0, B + 20.0}, {B + 5.0, y_in}, {B, y_out}};
    ASSERT_TRUE(check_l_shape(far_right_l, {B, y_cut}, {B + 10.0, y_cut},
                              B, B + 10.0, B, B + 20.0));
    return true;
}
