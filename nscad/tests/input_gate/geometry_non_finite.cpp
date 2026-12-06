// non-finite inputs must not produce "success" results.
#include "test_framework.h"
#include "kernel.h"
#include <cmath>
#include <limits>

using namespace nscad::kernel;

namespace {
const double NaN = std::numeric_limits<double>::quiet_NaN();
const double Inf = std::numeric_limits<double>::infinity();
} // namespace

TEST_CASE(IntersectLines) {
    Point2D hit;
    ASSERT_FALSE(Geometry::intersect_lines(Point2D{NaN, 0.0}, Point2D{2.0, 2.0},
                                           Point2D{0.0, 2.0}, Point2D{2.0, 0.0}, hit));
    ASSERT_FALSE(Geometry::intersect_lines(Point2D{0.0, 0.0}, Point2D{2.0, 2.0},
                                           Point2D{0.0, 2.0}, Point2D{Inf, 0.0}, hit));
    ASSERT_TRUE(Geometry::intersect_lines(Point2D{0.0, 0.0}, Point2D{2.0, 2.0},
                                          Point2D{0.0, 2.0}, Point2D{2.0, 0.0}, hit));
    ASSERT_NEAR(hit.x, 1.0, 1e-9);
    ASSERT_NEAR(hit.y, 1.0, 1e-9);
    return true;
}

TEST_CASE(IntersectSegments) {
    Point2D hit;
    ASSERT_FALSE(Geometry::intersect_segments(Point2D{NaN, 0.0}, Point2D{2.0, 2.0},
                                             Point2D{0.0, 2.0}, Point2D{2.0, 0.0}, hit));
    ASSERT_TRUE(Geometry::intersect_segments(Point2D{0.0, 0.0}, Point2D{2.0, 2.0},
                                             Point2D{0.0, 2.0}, Point2D{2.0, 0.0}, hit));
    ASSERT_NEAR(hit.x, 1.0, 1e-9);
    ASSERT_NEAR(hit.y, 1.0, 1e-9);
    return true;
}

TEST_CASE(IntersectSegments_TheOtherPoints) {
    Point2D hit{7.0, 7.0};
    ASSERT_FALSE(Geometry::intersect_segments(Point2D{0.0, 0.0}, Point2D{NaN, 0.0},
                                             Point2D{0.0, 1.0}, Point2D{1.0, 1.0}, hit));
    ASSERT_NEAR(hit.x, 7.0, 0.0);
    ASSERT_FALSE(Geometry::intersect_segments(Point2D{0.0, 0.0}, Point2D{1.0, 0.0},
                                             Point2D{NaN, 1.0}, Point2D{1.0, 1.0}, hit));
    ASSERT_FALSE(Geometry::intersect_segments(Point2D{0.0, 0.0}, Point2D{1.0, 0.0},
                                             Point2D{0.0, 1.0}, Point2D{1.0, NaN}, hit));
    ASSERT_NEAR(hit.y, 7.0, 0.0);
    return true;
}

TEST_CASE(IntersectLineCircle) {
    Point2D i1, i2;
    int count = 0;
    ASSERT_FALSE(Geometry::intersect_line_circle(Point2D{-2.0, 0.0}, Point2D{2.0, 0.0},
                                                 Point2D{NaN, 0.0}, 1.0, i1, i2, count));
    ASSERT_EQ(count, 0);
    ASSERT_TRUE(Geometry::intersect_line_circle(Point2D{-2.0, 0.0}, Point2D{2.0, 0.0},
                                                Point2D{0.0, 0.0}, 1.0, i1, i2, count));
    ASSERT_EQ(count, 2);
    return true;
}

TEST_CASE(IntersectCircleCircle) {
    Point2D i1, i2;
    int count = 0;
    ASSERT_FALSE(Geometry::intersect_circle_circle(Point2D{NaN, 0.0}, 1.0,
                                                   Point2D{1.0, 0.0}, 1.0, i1, i2, count));
    ASSERT_EQ(count, 0);
    ASSERT_TRUE(Geometry::intersect_circle_circle(Point2D{0.0, 0.0}, 1.0,
                                                  Point2D{1.0, 0.0}, 1.0, i1, i2, count));
    ASSERT_EQ(count, 2);
    return true;
}

TEST_CASE(BulgeToArc) {
    Point2D center;
    double radius = 0.0, start_ang = 0.0, end_ang = 0.0;
    ASSERT_FALSE(Geometry::bulge_to_arc(Point2D{NaN, 0.0}, Point2D{1.0, 0.0}, 1.0,
                                        center, radius, start_ang, end_ang));
    ASSERT_FALSE(Geometry::bulge_to_arc(Point2D{0.0, 0.0}, Point2D{1.0, 0.0}, 1e300,
                                        center, radius, start_ang, end_ang));
    ASSERT_TRUE(Geometry::bulge_to_arc(Point2D{0.0, 0.0}, Point2D{1.0, 0.0}, 1.0,
                                       center, radius, start_ang, end_ang));
    ASSERT_NEAR(radius, 0.5, 1e-9);
    return true;
}

TEST_CASE(ArcSegmentBounds) {
    const Bounds2D b = Geometry::arc_segment_bounds(Point2D{NaN, 0.0}, Point2D{1.0, 0.0}, 1.0);
    ASSERT_TRUE(b.is_empty());
    return true;
}

TEST_CASE(ClipLine) {
    const Bounds2D box(Point2D{0.0, 0.0}, Point2D{10.0, 10.0});
    Geometry::ClipLineResult res = Geometry::clip_line_to_box(Point2D{NaN, 5.0},
                                                               Point2D{5.0, 5.0}, box);
    ASSERT_FALSE(res.intersects);
    res = Geometry::clip_line_to_box(Point2D{-5.0, 5.0}, Point2D{15.0, 5.0}, box);
    ASSERT_TRUE(res.intersects);
    return true;
}

TEST_CASE(OffsetPolygonVariable) {
    const std::vector<double> insets{1.0, 1.0, 1.0, 1.0};
    const std::vector<Point2D> bad_poly{Point2D{0.0, 0.0}, Point2D{NaN, 0.0},
                                        Point2D{10.0, 0.0}, Point2D{10.0, 10.0}};
    const std::vector<Point2D> res_bad = Geometry::offset_polygon_variable(bad_poly, insets);
    ASSERT_TRUE(res_bad.empty());

    const std::vector<Point2D> poly{Point2D{0.0, 0.0}, Point2D{10.0, 0.0},
                                     Point2D{10.0, 10.0}, Point2D{0.0, 10.0}};
    const std::vector<Point2D> res = Geometry::offset_polygon_variable(poly, insets);
    ASSERT_EQ(res.size(), static_cast<std::size_t>(4));
    for (const Point2D& v : res) {
        ASSERT_TRUE(std::isfinite(v.x) && std::isfinite(v.y));
    }
    return true;
}

TEST_CASE(BoundsIgnoresNaN) {
    Bounds2D b;
    b.expand(Point2D{NaN, 0.0});
    ASSERT_TRUE(b.is_empty());
    b.expand(Point2D{1.0, 2.0});
    b.expand(Point2D{Inf, 0.0});
    ASSERT_FALSE(b.is_empty());
    ASSERT_NEAR(b.min_pt.x, 1.0, 0.0);
    ASSERT_NEAR(b.min_pt.y, 2.0, 0.0);
    ASSERT_NEAR(b.max_pt.x, 1.0, 0.0);
    ASSERT_NEAR(b.max_pt.y, 2.0, 0.0);
    return true;
}
