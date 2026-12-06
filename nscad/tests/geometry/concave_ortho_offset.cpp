// Area-formula regressions for concave orthogonal offsets.
// L, U and T stay on the uncollapsed area formula. One extra collinear
// vertex and one per-edge reflex move stay with this group.
//
// Positive offset insets a CCW ring, so an outward distance is
// negative. While no edge collapses, the area is A + P*d + 4*d*d outward
// and A - P*d + 4*d*d inward.
#include "test_framework.h"
#include "kernel.h"
#include "nscad/polygon_offset.hpp"
#include "nscad/policy.hpp"
#include "geometry/concave_ortho_shapes.h"

using namespace nscad::kernel;
using namespace nscad::test::ortho;

namespace {

bool expect_offset(const std::vector<Point2D>& pts, double distance, double area) {
    const Polygon2D in(pts);
    const Polygon2D out = offset(in, distance);
    ASSERT_FALSE(out.empty());
    ASSERT_EQ(out.size(), pts.size());
    ASSERT_TRUE(out.is_simple());
    ASSERT_EQ(out.is_ccw(), in.is_ccw());
    ASSERT_NEAR(out.area(), area, kAreaTol);
    return true;
}

bool expect_miter(const std::vector<Point2D>& pts, double distance,
                  const Point2D* ring, std::size_t n, double area) {
    const Polygon2D in(pts);
    const Polygon2D out = offset(in, distance);
    ASSERT_FALSE(out.empty());
    ASSERT_EQ(out.size(), n);
    ASSERT_TRUE(out.is_simple());
    ASSERT_EQ(out.is_ccw(), in.is_ccw());
    ASSERT_NEAR(out.area(), area, 0.0);
    for (std::size_t i = 0; i < n; ++i) {
        ASSERT_TRUE(out[i].nearly_equals(ring[i], 0.0));
    }
    return true;
}

} // namespace

TEST_CASE(ConcaveOrtho_Offset_LInwardAndOutward_AreaFormula) {
    // P = 24, A = 20. Inward 0.25: 20 - 6 + 0.25 = 14.25. Inward 0.5: 20 - 12 + 1 = 9.
    // Outward 0.5: 20 + 12 + 1 = 33. Outward 1: 20 + 24 + 4 = 48.
    if (!expect_offset(l_ccw(), 0.25, 14.25)) {
        return false;
    }
    if (!expect_offset(l_ccw(), 0.5, 9.0)) {
        return false;
    }
    if (!expect_offset(l_ccw(), -0.5, 33.0)) {
        return false;
    }
    if (!expect_offset(l_ccw(), -1.0, 48.0)) {
        return false;
    }
    if (!expect_offset(reversed(l_ccw()), 0.5, 9.0)) {
        return false;
    }
    return expect_offset(reversed(l_ccw()), -1.0, 48.0);
}

TEST_CASE(ConcaveOrtho_Offset_UInwardAndOutward_AreaFormula) {
    // P = 54, A = 72. Inward 0.5: 72 - 27 + 1 = 46. Inward 1: 72 - 54 + 4 = 22.
    // Outward 0.5: 72 + 27 + 1 = 100. Outward 1: 72 + 54 + 4 = 130.
    if (!expect_offset(u_ccw(), 0.5, 46.0)) {
        return false;
    }
    if (!expect_offset(u_ccw(), 1.0, 22.0)) {
        return false;
    }
    if (!expect_offset(u_ccw(), -0.5, 100.0)) {
        return false;
    }
    if (!expect_offset(u_ccw(), -1.0, 130.0)) {
        return false;
    }
    if (!expect_offset(reversed(u_ccw()), 0.5, 46.0)) {
        return false;
    }
    return expect_offset(reversed(u_ccw()), -1.0, 130.0);
}

TEST_CASE(ConcaveOrtho_Offset_TInwardAndOutward_AreaFormula) {
    // P = 24, A = 20. Same distances as the L. Inward 0.25 is 14.25, inward 0.5 is 9.
    // Outward 0.25: 20 + 6 + 0.25 = 26.25. Outward 0.5 is 33.
    if (!expect_offset(t_ccw(), 0.25, 14.25)) {
        return false;
    }
    if (!expect_offset(t_ccw(), 0.5, 9.0)) {
        return false;
    }
    if (!expect_offset(t_ccw(), -0.25, 26.25)) {
        return false;
    }
    if (!expect_offset(t_ccw(), -0.5, 33.0)) {
        return false;
    }
    if (!expect_offset(reversed(t_ccw()), 0.25, 14.25)) {
        return false;
    }
    return expect_offset(reversed(t_ccw()), -0.5, 33.0);
}

TEST_CASE(ConcaveOrtho_Offset_LCollinearVertex_KeepsCountAndArea) {
    // An extra vertex (3,0) on the bottom edge. Inward 0.5 still has area 9
    // and one vertex per input vertex.
    const auto with_mid = insert_vertex(l_ccw(), 1, Point2D{3.0, 0.0});
    return expect_offset(with_mid, 0.5, 9.0);
}

TEST_CASE(ConcaveOrtho_OffsetEdges_LReflexMovesAlongBothEdges) {
    // Edge distances, CCW from (0,0): 0, 0, 0.5, 0.25, 0, 0.
    // The reflex (2,2) is the join of the 0.5 edge and the 0.25 edge, so it
    // moves to (2 - 0.25, 2 - 0.5) = (1.75, 1.5).
    // Area: 6 * 1.5 + 1.75 * 4.5 = 9 + 7.875 = 16.875.
    const double distances[6] = {0.0, 0.0, 0.5, 0.25, 0.0, 0.0};
    const Polygon2D out = offset_edges(Polygon2D(l_ccw()), distances);
    ASSERT_EQ(out.size(), std::size_t{6});
    ASSERT_TRUE(out.is_simple());
    ASSERT_TRUE(out.is_ccw());
    ASSERT_NEAR(out.area(), 16.875, kAreaTol);
    const Point2D expect[6] = {
        {0.0, 0.0}, {6.0, 0.0}, {6.0, 1.5}, {1.75, 1.5}, {1.75, 6.0}, {0.0, 6.0}};
    for (std::size_t i = 0; i < 6; ++i) {
        ASSERT_NEAR(out[i].x, expect[i].x, kAreaTol);
        ASSERT_NEAR(out[i].y, expect[i].y, kAreaTol);
    }
    const std::vector<Point2D> variable = Geometry::offset_polygon_variable(l_ccw(), distances);
    ASSERT_EQ(variable.size(), std::size_t{6});
    for (std::size_t i = 0; i < 6; ++i) {
        ASSERT_TRUE(variable[i].exact_equal(out[i]));
    }
    return true;
}

TEST_CASE(ConcaveOrtho_Offset_LAndTInward_MiterRing) {
    // d = 3/4 is dyadic. Area 20 - 24*(3/4) + 4*(3/4)*(3/4) = 4.25.
    // L joins, starting at the inset of (0,0):
    // (d,d), (6-d,d), (6-d,2-d), (2-d,2-d), (2-d,6-d), (d,6-d).
    // T joins, starting at the inset of (2,0). The bar underside moves
    // up, to y = 4+d, because that edge's inward side is the bar.
    const Point2D l_ccw_ring[6] = {
        {0.75, 0.75}, {5.25, 0.75}, {5.25, 1.25}, {1.25, 1.25}, {1.25, 5.25}, {0.75, 5.25}};
    const Point2D l_cw_ring[6] = {
        {0.75, 5.25}, {1.25, 5.25}, {1.25, 1.25}, {5.25, 1.25}, {5.25, 0.75}, {0.75, 0.75}};
    const Point2D t_ccw_ring[8] = {
        {2.75, 0.75}, {3.25, 0.75}, {3.25, 4.75}, {5.25, 4.75},
        {5.25, 5.25}, {0.75, 5.25}, {0.75, 4.75}, {2.75, 4.75}};
    const Point2D t_cw_ring[8] = {
        {2.75, 4.75}, {0.75, 4.75}, {0.75, 5.25}, {5.25, 5.25},
        {5.25, 4.75}, {3.25, 4.75}, {3.25, 0.75}, {2.75, 0.75}};
    if (!expect_miter(l_ccw(), 0.75, l_ccw_ring, 6, 4.25)) {
        return false;
    }
    if (!expect_miter(reversed(l_ccw()), 0.75, l_cw_ring, 6, 4.25)) {
        return false;
    }
    if (!expect_miter(t_ccw(), 0.75, t_ccw_ring, 8, 4.25)) {
        return false;
    }
    return expect_miter(reversed(t_ccw()), 0.75, t_cw_ring, 8, 4.25);
}

TEST_CASE(ConcaveOrtho_Offset_LAndTInward_MiterCollapse) {
    // At d = 1 the shifted edges meet and the miter ring has no area.
    // At d = 1.5 the edges have crossed. Both stay empty. No error code.
    const double distances[2] = {1.0, 1.5};
    for (double distance : distances) {
        const Polygon2D l_out = offset(Polygon2D(l_ccw()), distance);
        const Polygon2D t_out = offset(Polygon2D(t_ccw()), distance);
        ASSERT_TRUE(l_out.empty());
        ASSERT_TRUE(t_out.empty());
        ASSERT_EQ(l_out.size(), std::size_t{0});
        ASSERT_EQ(t_out.size(), std::size_t{0});
    }
    return true;
}
