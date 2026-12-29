// Real-scale (millimetre) concave orthogonal offset and offset_rings tests.
// Covers L, U, and T shapes (base, 300 mm short-edge, 600 mm narrow-neck)
// at origin and large-coordinate placements up to +/-9.999e7.
//
// Tolerance rule:
//   - coordinates and clearance distances: policy::GEOMETRIC_EPS (1e-6)
//   - area: source_perimeter * policy::GEOMETRIC_EPS (computed on
//     translated-back coordinates because large-coordinate shoelace loses precision)
#include "test_framework.h"
#include "kernel.h"
#include "nscad/offset_rings.hpp"
#include "nscad/polygon_offset.hpp"
#include "nscad/precision.hpp"
#include "geometry/concave_ortho_shapes.h"
#include <cmath>
#include <cstddef>
#include <vector>

using namespace nscad::kernel;
using namespace nscad::test::ortho;

namespace {

struct RealScaleShape {
    const char* name;
    std::vector<Point2D> (*fn)();
    double area;
    double perimeter;
    bool formula_valid;
};

constexpr double kPlacements[][2] = {
    {0.0, 0.0},
    {500000.0, 4500000.0},
    {99970000.0, 99970000.0},
    {-99990000.0, -99990000.0},
};

constexpr double kDistances[] = {100.0, 200.0, 250.0, 300.0, -100.0, -200.0, -250.0, -300.0};

bool ring_clearance_ok(const Polygon2D& ring, const Polygon2D& src, double d) {
    const double need = std::abs(d) - policy::GEOMETRIC_EPS;
    const std::size_t sn = src.size();
    for (const Point2D& v : ring.vertices) {
        for (std::size_t j = 0; j < sn; ++j) {
            const double dist = Geometry::distance_to_segment(v, src[j], src[(j + 1) % sn]);
            ASSERT_TRUE(dist >= need);
        }
    }
    return true;
}

bool ring_valid_and_clear(const Polygon2D& ring, const Polygon2D& src, double d, double dx, double dy) {
    ASSERT_TRUE(ring.size() >= std::size_t{3});
    ASSERT_TRUE(ring.is_simple());
    ASSERT_EQ(ring.is_ccw(), src.is_ccw());
    // Compute area on translated-back coordinates because large-coordinate shoelace loses precision.
    const Polygon2D local(translated(ring.vertices, -dx, -dy));
    ASSERT_TRUE(local.area() > 0.0);
    return ring_clearance_ok(ring, src, d);
}

bool check_shape_offset(const RealScaleShape& s) {
    const std::vector<Point2D> base_pts = s.fn();
    const Polygon2D base_poly(base_pts);

    for (double d : kDistances) {
        const Polygon2D origin_one = offset(base_poly, d);
        if (!origin_one.empty()) {
            if (!ring_valid_and_clear(origin_one, base_poly, d, 0.0, 0.0)) {
                return false;
            }
            if (s.formula_valid) {
                const double expected = (d > 0.0)
                    ? (s.area - s.perimeter * d + 4.0 * d * d)
                    : (s.area + s.perimeter * std::abs(d) + 4.0 * d * d);
                ASSERT_NEAR(origin_one.area(), expected, s.perimeter * policy::GEOMETRIC_EPS);
            }
        }

        const std::vector<Polygon2D> origin_rings = offset_rings(base_poly, d);
        if (!origin_one.empty()) {
            ASSERT_EQ(origin_rings.size(), std::size_t{1});
            ASSERT_EQ(origin_rings[0].size(), origin_one.size());
            for (std::size_t i = 0; i < origin_one.size(); ++i) {
                ASSERT_TRUE(origin_rings[0][i].exact_equal(origin_one[i]));
            }
        } else {
            for (const Polygon2D& r : origin_rings) {
                if (!ring_valid_and_clear(r, base_poly, d, 0.0, 0.0)) {
                    return false;
                }
            }
        }

        for (std::size_t pi = 1; pi < 4; ++pi) {
            const double dx = kPlacements[pi][0];
            const double dy = kPlacements[pi][1];
            const Polygon2D placed(translated(base_pts, dx, dy));

            const Polygon2D placed_one = offset(placed, d);
            ASSERT_EQ(placed_one.empty(), origin_one.empty());
            if (!placed_one.empty()) {
                if (!ring_valid_and_clear(placed_one, placed, d, dx, dy)) {
                    return false;
                }
                ASSERT_EQ(placed_one.size(), origin_one.size());
                for (std::size_t i = 0; i < origin_one.size(); ++i) {
                    const Point2D back{placed_one[i].x - dx, placed_one[i].y - dy};
                    ASSERT_TRUE(back.nearly_equals(origin_one[i], policy::GEOMETRIC_EPS));
                }
            }

            const std::vector<Polygon2D> placed_rings = offset_rings(placed, d);
            if (!placed_one.empty()) {
                ASSERT_EQ(placed_rings.size(), std::size_t{1});
                ASSERT_EQ(placed_rings[0].size(), placed_one.size());
                for (std::size_t i = 0; i < placed_one.size(); ++i) {
                    ASSERT_TRUE(placed_rings[0][i].exact_equal(placed_one[i]));
                }
            } else {
                for (const Polygon2D& r : placed_rings) {
                    if (!ring_valid_and_clear(r, placed, d, dx, dy)) {
                        return false;
                    }
                }
            }
        }
    }
    return true;
}

} // namespace

TEST_CASE(ConcaveOrtho_RealScaleOffset_LShapes) {
    const RealScaleShape shapes[] = {
        {"L_base", l_mm_ccw, 81000000.0, 42000.0, true},
        {"L_short_edge", l_mm_short_edge_ccw, 79740000.0, 42000.0, false},
        {"L_narrow", l_mm_narrow_ccw, 12240000.0, 42000.0, false},
    };
    for (const auto& s : shapes) {
        if (!check_shape_offset(s)) return false;
    }
    return true;
}

TEST_CASE(ConcaveOrtho_RealScaleOffset_UShapes) {
    const RealScaleShape shapes[] = {
        {"U_base", u_mm_ccw, 120000000.0, 62000.0, true},
        {"U_short_edge", u_mm_short_edge_ccw, 120090000.0, 62000.0, false},
        {"U_narrow", u_mm_narrow_ccw, 67200000.0, 62000.0, false},
    };
    for (const auto& s : shapes) {
        if (!check_shape_offset(s)) return false;
    }
    return true;
}

TEST_CASE(ConcaveOrtho_RealScaleOffset_TShapes) {
    const RealScaleShape shapes[] = {
        {"T_base", t_mm_ccw, 162000000.0, 66000.0, true},
        {"T_short_edge", t_mm_short_edge_ccw, 162090000.0, 66000.0, false},
        {"T_narrow", t_mm_narrow_ccw, 113400000.0, 66000.0, false},
    };
    for (const auto& s : shapes) {
        if (!check_shape_offset(s)) return false;
    }
    return true;
}
