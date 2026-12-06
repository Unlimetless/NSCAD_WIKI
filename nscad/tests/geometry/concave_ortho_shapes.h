// Shared orthogonal concave polygons and boolean checks.
//
// Include test_framework.h before this header. Areas below are shoelace
// results of integer coordinates, exact in IEEE 754 double.
// Positive polygon offset distance insets: see concave_ortho_offset.cpp.
//
// L (CCW) (0,0) (6,0) (6,2) (2,2) (2,6) (0,6), area 20, perimeter 24.
// U (CCW) (0,0) (10,0) (10,10) (7,10) (7,3) (3,3) (3,10) (0,10),
//     area 72, perimeter 54.
// T (CCW) (2,0) (4,0) (4,4) (6,4) (6,6) (0,6) (0,4) (2,4),
//     area 20, perimeter 24.
// For each shape, convex corners minus reflex corners is 4, so a miter
// offset by d (miter factor sqrt(2), under the default limit 4) has area
// A + P*d + 4*d*d outward and A - P*d + 4*d*d inward.
#ifndef NSCAD_TEST_CONCAVE_ORTHO_SHAPES_H
#define NSCAD_TEST_CONCAVE_ORTHO_SHAPES_H

#include "nscad/polygon_boolean.hpp"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace nscad::test::ortho {

inline constexpr double kAreaTol = 1e-9;

inline std::vector<nscad::kernel::Point2D> l_ccw() {
    using nscad::kernel::Point2D;
    return {{0.0, 0.0}, {6.0, 0.0}, {6.0, 2.0}, {2.0, 2.0}, {2.0, 6.0}, {0.0, 6.0}};
}

inline std::vector<nscad::kernel::Point2D> u_ccw() {
    using nscad::kernel::Point2D;
    return {{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {7.0, 10.0},
            {7.0, 3.0}, {3.0, 3.0}, {3.0, 10.0}, {0.0, 10.0}};
}

inline std::vector<nscad::kernel::Point2D> t_ccw() {
    using nscad::kernel::Point2D;
    return {{2.0, 0.0}, {4.0, 0.0}, {4.0, 4.0}, {6.0, 4.0},
            {6.0, 6.0}, {0.0, 6.0}, {0.0, 4.0}, {2.0, 4.0}};
}

// CCW axis-aligned rectangle. x0 < x1 and y0 < y1.
inline std::vector<nscad::kernel::Point2D> rect(double x0, double y0, double x1, double y1) {
    return {{x0, y0}, {x1, y0}, {x1, y1}, {x0, y1}};
}

// Two CCW Ls whose interiors are disjoint and whose union is the 3 by 2
// rectangle (0,0)-(3,2), area 6. Each L has area 3.
inline std::vector<nscad::kernel::Point2D> l_tile_a() {
    return {{0.0, 0.0}, {2.0, 0.0}, {2.0, 1.0}, {1.0, 1.0}, {1.0, 2.0}, {0.0, 2.0}};
}
inline std::vector<nscad::kernel::Point2D> l_tile_b() {
    return {{2.0, 0.0}, {3.0, 0.0}, {3.0, 2.0}, {1.0, 2.0}, {1.0, 1.0}, {2.0, 1.0}};
}

inline std::vector<nscad::kernel::Point2D> reversed(std::vector<nscad::kernel::Point2D> p) {
    std::reverse(p.begin(), p.end());
    return p;
}

inline std::vector<nscad::kernel::Point2D> rotated_start(std::vector<nscad::kernel::Point2D> p, std::size_t k) {
    if (!p.empty()) {
        std::rotate(p.begin(), p.begin() + static_cast<std::ptrdiff_t>(k % p.size()), p.end());
    }
    return p;
}

inline std::vector<nscad::kernel::Point2D> insert_vertex(std::vector<nscad::kernel::Point2D> p,
                                                         std::size_t index,
                                                         nscad::kernel::Point2D v) {
    p.insert(p.begin() + static_cast<std::ptrdiff_t>(index), v);
    return p;
}

inline std::vector<nscad::kernel::Point2D> translated(std::vector<nscad::kernel::Point2D> p, double dx, double dy) {
    for (auto& v : p) {
        v.x += dx;
        v.y += dy;
    }
    return p;
}

// Quarter turn about the origin. Integer coordinates stay integer and CCW stays CCW.
inline std::vector<nscad::kernel::Point2D> rot90(std::vector<nscad::kernel::Point2D> p) {
    for (auto& v : p) {
        const double x = v.x;
        v.x = -v.y;
        v.y = x;
    }
    return p;
}

// Reflection through the y axis, then reversed so a CCW ring stays CCW.
inline std::vector<nscad::kernel::Point2D> mirror_x_ccw(std::vector<nscad::kernel::Point2D> p) {
    for (auto& v : p) {
        v.x = -v.x;
    }
    std::reverse(p.begin(), p.end());
    return p;
}

inline bool coord_is(double value, double candidate) {
    using nscad::kernel::Point2D;
    return Point2D{value, 0.0}.exact_equal(Point2D{candidate, 0.0});
}

inline bool has_coord(double value, const std::vector<nscad::kernel::Point2D>& a,
                      const std::vector<nscad::kernel::Point2D>& b, bool use_x) {
    for (const auto& p : a) {
        if (coord_is(value, use_x ? p.x : p.y)) {
            return true;
        }
    }
    for (const auto& p : b) {
        if (coord_is(value, use_x ? p.x : p.y)) {
            return true;
        }
    }
    return false;
}

inline std::size_t hole_count(const nscad::kernel::PolyBoolResult& result) {
    std::size_t n = 0;
    for (const auto& shape : result.shapes) {
        n += shape.holes.size();
    }
    return n;
}

// Bit-identical polygon loops: raw double coordinates, no tolerance.
inline bool polygons_identical(const nscad::kernel::PolyBoolResult& a,
                               const nscad::kernel::PolyBoolResult& b) {
    if (a.polygons.size() != b.polygons.size()) {
        return false;
    }
    for (std::size_t i = 0; i < a.polygons.size(); ++i) {
        if (a.polygons[i].size() != b.polygons[i].size()) {
            return false;
        }
        for (std::size_t k = 0; k < a.polygons[i].size(); ++k) {
            if (!a.polygons[i][k].exact_equal(b.polygons[i][k])) {
                return false;
            }
        }
    }
    return true;
}

// error None, area, loop count, shape count, hole count.
// Every output loop is simple, has at least 3 vertices and a non-zero area.
// Every output coordinate is an input x or an input y (orthogonal crossings
// land on that set). Outer loops are CCW and holes are CW, outers before holes.
inline bool expect_op(const std::vector<nscad::kernel::Point2D>& subject,
                      const std::vector<nscad::kernel::Point2D>& clip,
                      nscad::kernel::PolygonBoolOp op,
                      double area,
                      std::size_t loops,
                      std::size_t shapes,
                      std::size_t holes) {
    using nscad::kernel::Geometry;
    using nscad::kernel::KernelError;
    using nscad::kernel::Polygon2D;
    const auto result = nscad::kernel::polygon_boolean(subject, clip, op);
    ASSERT_EQ(result.error, KernelError::None);
    ASSERT_NEAR(result.total_shape_area(), area, kAreaTol);
    ASSERT_EQ(result.piece_count(), loops);
    ASSERT_EQ(result.shapes.size(), shapes);
    ASSERT_EQ(hole_count(result), holes);

    bool seen_hole = false;
    std::size_t cw_loops = 0;
    for (const auto& loop : result.polygons) {
        ASSERT_TRUE(loop.size() >= 3);
        const double signed_area = Geometry::signed_area(loop);
        ASSERT_TRUE(std::abs(signed_area) > 0.0);
        ASSERT_TRUE(Polygon2D(loop).is_simple_ignoring_zero_length_edges());
        if (signed_area < 0.0) {
            seen_hole = true;
            ++cw_loops;
        } else {
            ASSERT_TRUE(!seen_hole);
        }
        for (const auto& v : loop) {
            ASSERT_TRUE(has_coord(v.x, subject, clip, true));
            ASSERT_TRUE(has_coord(v.y, subject, clip, false));
        }
    }
    ASSERT_EQ(cw_loops, holes);
    for (const auto& shape : result.shapes) {
        ASSERT_TRUE(Geometry::signed_area(shape.outer.vertices) > 0.0);
        for (const auto& hole : shape.holes) {
            ASSERT_TRUE(Geometry::signed_area(hole.vertices) < 0.0);
        }
    }
    return true;
}

// Area and error only. Each returned loop is still checked for simplicity,
// size, area and the orthogonal coordinate rule. Loop count is not asserted.
inline bool expect_area(const std::vector<nscad::kernel::Point2D>& subject,
                        const std::vector<nscad::kernel::Point2D>& clip,
                        nscad::kernel::PolygonBoolOp op,
                        double area) {
    using nscad::kernel::Geometry;
    using nscad::kernel::KernelError;
    using nscad::kernel::Polygon2D;
    const auto result = nscad::kernel::polygon_boolean(subject, clip, op);
    ASSERT_EQ(result.error, KernelError::None);
    ASSERT_NEAR(result.total_shape_area(), area, kAreaTol);
    for (const auto& loop : result.polygons) {
        ASSERT_TRUE(loop.size() >= 3);
        ASSERT_TRUE(std::abs(Geometry::signed_area(loop)) > 0.0);
        ASSERT_TRUE(Polygon2D(loop).is_simple_ignoring_zero_length_edges());
        for (const auto& v : loop) {
            ASSERT_TRUE(has_coord(v.x, subject, clip, true));
            ASSERT_TRUE(has_coord(v.y, subject, clip, false));
        }
    }
    return true;
}

// CW rings, a rotated start vertex, and one extra collinear vertex on the
// subject's first edge. Counts and area match the CCW base.
inline bool expect_orientation_family(const std::vector<nscad::kernel::Point2D>& subject,
                                      const std::vector<nscad::kernel::Point2D>& clip,
                                      nscad::kernel::PolygonBoolOp op,
                                      double area,
                                      std::size_t loops,
                                      std::size_t shapes,
                                      std::size_t holes,
                                      nscad::kernel::Point2D collinear_at,
                                      std::size_t collinear_index) {
    if (!expect_op(reversed(subject), reversed(clip), op, area, loops, shapes, holes)) {
        return false;
    }
    if (!expect_op(rotated_start(subject, 2), clip, op, area, loops, shapes, holes)) {
        return false;
    }
    if (!expect_op(insert_vertex(subject, collinear_index, collinear_at), clip, op, area, loops, shapes, holes)) {
        return false;
    }
    return true;
}

// Same three variants as expect_orientation_family, checking area and error
// only. Used when the loop count is part of the contract but the current
// result still returns a different count.
inline bool expect_orientation_area(const std::vector<nscad::kernel::Point2D>& subject,
                                    const std::vector<nscad::kernel::Point2D>& clip,
                                    nscad::kernel::PolygonBoolOp op,
                                    double area,
                                    nscad::kernel::Point2D collinear_at,
                                    std::size_t collinear_index) {
    if (!expect_area(reversed(subject), reversed(clip), op, area)) {
        return false;
    }
    if (!expect_area(rotated_start(subject, 2), clip, op, area)) {
        return false;
    }
    if (!expect_area(insert_vertex(subject, collinear_index, collinear_at), clip, op, area)) {
        return false;
    }
    return true;
}

// Union, intersection and xor areas do not depend on operand order.
// A second call returns bit-identical polygon coordinates.
inline bool expect_order_and_repeat(const std::vector<nscad::kernel::Point2D>& subject,
                                    const std::vector<nscad::kernel::Point2D>& clip,
                                    nscad::kernel::PolygonBoolOp op) {
    const auto first = nscad::kernel::polygon_boolean(subject, clip, op);
    const auto second = nscad::kernel::polygon_boolean(subject, clip, op);
    ASSERT_TRUE(polygons_identical(first, second));
    ASSERT_EQ(first.error, second.error);
    if (op != nscad::kernel::PolygonBoolOp::Difference) {
        const auto swapped = nscad::kernel::polygon_boolean(clip, subject, op);
        ASSERT_EQ(first.error, swapped.error);
        ASSERT_NEAR(first.total_shape_area(), swapped.total_shape_area(), kAreaTol);
    }
    return true;
}

// Millimetre-scale orthogonal L, U, and T shapes (CCW, integer coordinates).
//
// L base (CCW): (0,0) (12000,0) (12000,4500) (6000,4500) (6000,9000) (0,9000),
//     area 81000000, perimeter 42000.
inline std::vector<nscad::kernel::Point2D> l_mm_ccw() {
    return {{0.0, 0.0}, {12000.0, 0.0}, {12000.0, 4500.0},
            {6000.0, 4500.0}, {6000.0, 9000.0}, {0.0, 9000.0}};
}
// L short-edge (CCW): 300 mm step at (6000,4500)-(6000,4800)-(5700,4800),
//     area 79740000, perimeter 42000.
inline std::vector<nscad::kernel::Point2D> l_mm_short_edge_ccw() {
    return {{0.0, 0.0}, {12000.0, 0.0}, {12000.0, 4500.0}, {6000.0, 4500.0},
            {6000.0, 4800.0}, {5700.0, 4800.0}, {5700.0, 9000.0}, {0.0, 9000.0}};
}
// L narrow-neck (CCW): 600 mm wide leg,
//     area 12240000, perimeter 42000.
inline std::vector<nscad::kernel::Point2D> l_mm_narrow_ccw() {
    return {{0.0, 0.0}, {12000.0, 0.0}, {12000.0, 600.0},
            {600.0, 600.0}, {600.0, 9000.0}, {0.0, 9000.0}};
}

// U base (CCW): (0,0) (15000,0) (15000,10000) (10000,10000) (10000,4000) (5000,4000) (5000,10000) (0,10000),
//     area 120000000, perimeter 62000.
inline std::vector<nscad::kernel::Point2D> u_mm_ccw() {
    return {{0.0, 0.0}, {15000.0, 0.0}, {15000.0, 10000.0}, {10000.0, 10000.0},
            {10000.0, 4000.0}, {5000.0, 4000.0}, {5000.0, 10000.0}, {0.0, 10000.0}};
}
// U short-edge (CCW): 300 mm step on slot floor at (5300,4000)-(5300,4300)-(5000,4300),
//     area 120090000, perimeter 62000.
inline std::vector<nscad::kernel::Point2D> u_mm_short_edge_ccw() {
    return {{0.0, 0.0}, {15000.0, 0.0}, {15000.0, 10000.0}, {10000.0, 10000.0},
            {10000.0, 4000.0}, {5300.0, 4000.0}, {5300.0, 4300.0}, {5000.0, 4300.0},
            {5000.0, 10000.0}, {0.0, 10000.0}};
}
// U narrow-neck (CCW): 600 mm wide arms,
//     area 67200000, perimeter 62000.
inline std::vector<nscad::kernel::Point2D> u_mm_narrow_ccw() {
    return {{0.0, 0.0}, {15000.0, 0.0}, {15000.0, 10000.0}, {14400.0, 10000.0},
            {14400.0, 4000.0}, {600.0, 4000.0}, {600.0, 10000.0}, {0.0, 10000.0}};
}

// T base (CCW): (6000,0) (12000,0) (12000,9000) (18000,9000) (18000,15000) (0,15000) (0,9000) (6000,9000),
//     area 162000000, perimeter 66000.
inline std::vector<nscad::kernel::Point2D> t_mm_ccw() {
    return {{6000.0, 0.0}, {12000.0, 0.0}, {12000.0, 9000.0}, {18000.0, 9000.0},
            {18000.0, 15000.0}, {0.0, 15000.0}, {0.0, 9000.0}, {6000.0, 9000.0}};
}
// T short-edge (CCW): 300 mm step at (12000,8700)-(12300,8700)-(12300,9000),
//     area 162090000, perimeter 66000.
inline std::vector<nscad::kernel::Point2D> t_mm_short_edge_ccw() {
    return {{6000.0, 0.0}, {12000.0, 0.0}, {12000.0, 8700.0}, {12300.0, 8700.0},
            {12300.0, 9000.0}, {18000.0, 9000.0}, {18000.0, 15000.0}, {0.0, 15000.0},
            {0.0, 9000.0}, {6000.0, 9000.0}};
}
// T narrow-neck (CCW): 600 mm wide stem,
//     area 113400000, perimeter 66000.
inline std::vector<nscad::kernel::Point2D> t_mm_narrow_ccw() {
    return {{8700.0, 0.0}, {9300.0, 0.0}, {9300.0, 9000.0}, {18000.0, 9000.0},
            {18000.0, 15000.0}, {0.0, 15000.0}, {0.0, 9000.0}, {8700.0, 9000.0}};
}

} // namespace nscad::test::ortho

#endif
