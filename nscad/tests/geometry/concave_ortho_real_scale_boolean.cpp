// Real-scale (millimetre) concave orthogonal boolean tests.
// Covers L, U, and T shapes (base, 300 mm short-edge, 600 mm narrow-neck)
// at origin and large-coordinate placements up to +/-9.999e7.
//
// Tolerance rule:
//   - coordinates: policy::GEOMETRIC_EPS (1e-6)
//   - area: source_perimeter * policy::GEOMETRIC_EPS (computed on
//     translated-back coordinates because large-coordinate shoelace loses precision)
#include "test_framework.h"
#include "kernel.h"
#include "nscad/polygon_boolean.hpp"
#include "nscad/polygon_offset.hpp"
#include "nscad/precision.hpp"
#include "geometry/concave_ortho_shapes.h"
#include <cmath>
#include <cstddef>
#include <vector>

using namespace nscad::kernel;
using namespace nscad::test::ortho;

namespace {

struct RealScaleBoolCase {
    std::vector<Point2D> (*fn)();
    double area;
    double perimeter;
    double rx0, ry0, rx1, ry1;
    double union_area;
    double inter_area;
    double diff_area;
};

constexpr double kPlacements[][2] = {
    {0.0, 0.0},
    {500000.0, 4500000.0},
    {99970000.0, 99970000.0},
    {-99990000.0, -99990000.0},
};

double translated_back_area(const PolyBoolResult& res, double dx, double dy) {
    double sum = 0.0;
    for (const auto& shape : res.shapes) {
        const Polygon2D outer(translated(shape.outer.vertices, -dx, -dy));
        sum += outer.area();
        for (const auto& hole : shape.holes) {
            const Polygon2D h(translated(hole.vertices, -dx, -dy));
            sum -= h.area();
        }
    }
    return sum;
}

bool check_rings_valid(const PolyBoolResult& res) {
    for (const auto& shape : res.shapes) {
        ASSERT_TRUE(shape.outer.size() >= std::size_t{3});
        ASSERT_TRUE(shape.outer.is_simple());
        ASSERT_TRUE(shape.outer.is_ccw());
        for (const auto& hole : shape.holes) {
            ASSERT_TRUE(hole.size() >= std::size_t{3});
            ASSERT_TRUE(hole.is_simple());
            ASSERT_FALSE(hole.is_ccw());
        }
    }
    return true;
}

bool check_bool_pair(const std::vector<Point2D>& a_origin,
                     const std::vector<Point2D>& b_origin,
                     double perimeter,
                     PolygonBoolOp op,
                     double expected_area) {
    const double area_tol = perimeter * policy::GEOMETRIC_EPS;
    const PolyBoolResult origin_res = polygon_boolean(a_origin, b_origin, op);
    ASSERT_EQ(origin_res.error, KernelError::None);
    if (!origin_res.empty()) {
        if (!check_rings_valid(origin_res)) return false;
        ASSERT_NEAR(translated_back_area(origin_res, 0.0, 0.0), expected_area, area_tol);
    }

    for (std::size_t pi = 1; pi < 4; ++pi) {
        const double dx = kPlacements[pi][0];
        const double dy = kPlacements[pi][1];
        const auto a_placed = translated(a_origin, dx, dy);
        const auto b_placed = translated(b_origin, dx, dy);
        const PolyBoolResult placed_res = polygon_boolean(a_placed, b_placed, op);
        ASSERT_EQ(placed_res.error, origin_res.error);
        ASSERT_EQ(placed_res.polygons.size(), origin_res.polygons.size());
        if (!placed_res.empty()) {
            if (!check_rings_valid(placed_res)) return false;
            // Compute area on translated-back coordinates because large-coordinate shoelace loses precision.
            ASSERT_NEAR(translated_back_area(placed_res, dx, dy), expected_area, area_tol);
        }
    }
    return true;
}

bool check_shape_boolean(const RealScaleBoolCase& c) {
    const std::vector<Point2D> a = c.fn();
    const std::vector<Point2D> r = rect(c.rx0, c.ry0, c.rx1, c.ry1);

    if (!check_bool_pair(a, r, c.perimeter, PolygonBoolOp::Union, c.union_area)) return false;
    if (!check_bool_pair(a, r, c.perimeter, PolygonBoolOp::Intersection, c.inter_area)) return false;
    if (!check_bool_pair(a, r, c.perimeter, PolygonBoolOp::Difference, c.diff_area)) return false;

    const Polygon2D off200 = offset(Polygon2D(a), 200.0);
    if (!off200.empty()) {
        const double a_off = off200.area();
        if (!check_bool_pair(a, off200.vertices, c.perimeter, PolygonBoolOp::Union, c.area)) return false;
        if (!check_bool_pair(a, off200.vertices, c.perimeter, PolygonBoolOp::Intersection, a_off)) return false;
        if (!check_bool_pair(a, off200.vertices, c.perimeter, PolygonBoolOp::Difference, c.area - a_off)) return false;
    }
    return true;
}

} // namespace

TEST_CASE(ConcaveOrtho_RealScaleBoolean_LShapes) {
    const RealScaleBoolCase cases[] = {
        {l_mm_ccw, 81000000.0, 42000.0, 4000.0, 2500.0, 8000.0, 6500.0,
         85000000.0, 12000000.0, 69000000.0},
        {l_mm_short_edge_ccw, 79740000.0, 42000.0, 4000.0, 2500.0, 8000.0, 6500.0,
         84250000.0, 11490000.0, 68250000.0},
        {l_mm_narrow_ccw, 12240000.0, 42000.0, 200.0, 200.0, 2200.0, 2200.0,
         14800000.0, 1440000.0, 10800000.0},
    };
    for (const auto& c : cases) {
        if (!check_shape_boolean(c)) return false;
    }
    return true;
}

TEST_CASE(ConcaveOrtho_RealScaleBoolean_UShapes) {
    const RealScaleBoolCase cases[] = {
        {u_mm_ccw, 120000000.0, 62000.0, 3000.0, 2000.0, 7000.0, 6000.0,
         124000000.0, 12000000.0, 108000000.0},
        {u_mm_short_edge_ccw, 120090000.0, 62000.0, 3000.0, 2000.0, 7000.0, 6000.0,
         124000000.0, 12090000.0, 108000000.0},
        {u_mm_narrow_ccw, 67200000.0, 62000.0, 200.0, 3000.0, 2200.0, 5000.0,
         68800000.0, 2400000.0, 64800000.0},
    };
    for (const auto& c : cases) {
        if (!check_shape_boolean(c)) return false;
    }
    return true;
}

TEST_CASE(ConcaveOrtho_RealScaleBoolean_TShapes) {
    const RealScaleBoolCase cases[] = {
        {t_mm_ccw, 162000000.0, 66000.0, 10000.0, 7000.0, 14000.0, 11000.0,
         166000000.0, 12000000.0, 150000000.0},
        {t_mm_short_edge_ccw, 162090000.0, 66000.0, 10000.0, 7000.0, 14000.0, 11000.0,
         166000000.0, 12090000.0, 150000000.0},
        {t_mm_narrow_ccw, 113400000.0, 66000.0, 8900.0, 7000.0, 12900.0, 11000.0,
         120600000.0, 8800000.0, 104600000.0},
    };
    for (const auto& c : cases) {
        if (!check_shape_boolean(c)) return false;
    }
    return true;
}
