// NSCAD 2D CAD Kernel - Polygon Degenerate Area Tests
//
// Root cause: Polygon2D::validate() compared an AREA (length^2)
// against policy::GEOMETRIC_EPS (a length). The units did not match, so every
// polygon with an area of 1e-6 or less was rejected as DegeneratePolygon,
// including perfectly valid small shapes such as a 1e-3 x 1e-3 square.
//
// Current rule: a ring is degenerate when its width is at most
// 2*GEOMETRIC_EPS plus one ulp of its largest absolute coordinate.
// Width is the minimum, over the edges, of the maximum perpendicular
// distance from that edge's line to a vertex. A translation does not
// change the decision.
//
// Test geometry:
//     square side s        area s^2,   perimeter 4s
//     thin sliver 1e-8     area 1e-8,  perimeter ~2
//     collinear triple     area 0,     perimeter 4
#include "test_framework.h"
#include "kernel.h"
#include "nscad/geometry.hpp"
#include <vector>

using namespace nscad::kernel;

namespace {

// Counter-clockwise axis aligned square between the two corners.
std::vector<Point2D> sq(double x0, double y0, double x1, double y1) {
    return {{x0, y0}, {x1, y0}, {x1, y1}, {x0, y1}};
}

} // namespace

// A 1e-3 x 1e-3 square has area 1e-6, which the old unit-mismatched check
// rejected. Its side is far above the width cut, so it stays.
TEST_CASE(Degenerate_SmallSquare1e3_Valid) {
    const Polygon2D p(sq(0.0, 0.0, 1e-3, 1e-3));
    ASSERT_EQ(p.validate(), KernelError::None);
    return true;
}

// A 1e-5 x 1e-5 square has a side of 10*GEOMETRIC_EPS, above the width cut.
TEST_CASE(Degenerate_SmallSquare1e5_Valid) {
    const Polygon2D p(sq(0.0, 0.0, 1e-5, 1e-5));
    ASSERT_EQ(p.validate(), KernelError::None);
    return true;
}

// A sliver 1e-8 thick over a length of 1: area 1e-8, perimeter ~2, so the
// threshold is ~2e-6. The area is below it: the shape is degenerate.
// Note: the two middle vertices are only 1e-8 apart, so this polygon is
// actually rejected one step earlier, by the distinct-vertex count, and not
// by the width cut.
TEST_CASE(Degenerate_ThinSliver_Rejected) {
    const Polygon2D p({Point2D{0.0, 0.0}, Point2D{1.0, 0.0},
                       Point2D{1.0, 1e-8}, Point2D{0.0, 1e-8}});
    ASSERT_EQ(p.validate(), KernelError::DegeneratePolygon);
    return true;
}

// Three collinear points enclose no area at all.
// Note: the last two vertices are only 1 apart along the edge but the closing
// edge back to the first vertex is 2 long, so all three vertices survive the
// distinct-vertex count and the width is 0.
TEST_CASE(Degenerate_Collinear_Rejected) {
    const Polygon2D p({Point2D{0.0, 0.0}, Point2D{1.0, 0.0}, Point2D{2.0, 0.0}});
    ASSERT_EQ(p.validate(), KernelError::DegeneratePolygon);
    return true;
}

// A long sliver over a length of 100 with a height of 1e-7. The vertices
// stay distinct, and the height is below the width cut.
TEST_CASE(Degenerate_LongSliver_Rejected) {
    const Polygon2D p({Point2D{0.0, 0.0}, Point2D{100.0, 0.0}, Point2D{50.0, 1e-7}});
    ASSERT_EQ(p.validate(), KernelError::DegeneratePolygon);
    return true;
}

// A triangle with base 1e-3 and height 1e-3. The vertices stay distinct
// and the height is above the width cut.
TEST_CASE(Degenerate_SmallThinTriangle_Valid) {
    const Polygon2D p({Point2D{0.0, 0.0}, Point2D{1e-3, 0.0}, Point2D{5e-4, 1e-3}});
    ASSERT_EQ(p.validate(), KernelError::None);
    return true;
}

// The reference case: a unit square is valid.
TEST_CASE(Degenerate_UnitSquare_Valid) {
    const Polygon2D p(sq(0.0, 0.0, 1.0, 1.0));
    ASSERT_EQ(p.validate(), KernelError::None);
    return true;
}

namespace {

bool placed(std::vector<Point2D> pts, double dx, double dy, KernelError expect) {
    for (Point2D& p : pts) {
        p.x += dx;
        p.y += dy;
    }
    ASSERT_EQ(Polygon2D(pts).validate(), expect);
    return true;
}

} // namespace

// Height 2*GEOMETRIC_EPS is thin at the origin, at (1e6, 1e6) and at the
// envelope corner. Height 3*GEOMETRIC_EPS stays. A square of side
// 2*GEOMETRIC_EPS is thin. Squares of side 3*GEOMETRIC_EPS and
// 4*GEOMETRIC_EPS stay. One clockwise copy of the thin strip stays thin.
TEST_CASE(Degenerate_WidthCut_SameAtEveryPlacement) {
    const double e = policy::GEOMETRIC_EPS;
    const double h2 = 2.0 * e;
    const double h3 = 3.0 * e;
    const double s4 = 4.0 * e;
    const std::vector<Point2D> strip2 = sq(0.0, 0.0, 6.0, h2);
    const std::vector<Point2D> strip3 = sq(0.0, 0.0, 6.0, h3);
    const std::vector<Point2D> square2 = sq(0.0, 0.0, h2, h2);
    const std::vector<Point2D> square3 = sq(0.0, 0.0, h3, h3);
    const std::vector<Point2D> square4 = sq(0.0, 0.0, s4, s4);
    const std::vector<Point2D> strip2_cw = {{0.0, h2}, {6.0, h2}, {6.0, 0.0}, {0.0, 0.0}};
    const double far = policy::MAX_COORDINATE;
    const double ox[] = {0.0, 1.0e6};
    for (double o : ox) {
        if (!placed(strip2, o, o, KernelError::DegeneratePolygon)) {
            return false;
        }
        if (!placed(strip3, o, o, KernelError::None)) {
            return false;
        }
        if (!placed(square2, o, o, KernelError::DegeneratePolygon)) {
            return false;
        }
        if (!placed(square3, o, o, KernelError::None)) {
            return false;
        }
        if (!placed(square4, o, o, KernelError::None)) {
            return false;
        }
    }
    if (!placed(strip2, far - 6.0, far - h2, KernelError::DegeneratePolygon)) {
        return false;
    }
    if (!placed(strip3, far - 6.0, far - h3, KernelError::None)) {
        return false;
    }
    if (!placed(square2, far - h2, far - h2, KernelError::DegeneratePolygon)) {
        return false;
    }
    if (!placed(square3, far - h3, far - h3, KernelError::None)) {
        return false;
    }
    if (!placed(square4, far - s4, far - s4, KernelError::None)) {
        return false;
    }
    return placed(strip2_cw, 1.0e6, 1.0e6, KernelError::DegeneratePolygon);
}
