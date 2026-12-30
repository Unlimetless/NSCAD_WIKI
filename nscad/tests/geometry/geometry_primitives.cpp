#include "test_framework.h"
#include "kernel.h"
#include <bit>
#include <cmath>
#include <cstdint>
#include <limits>

using namespace nscad::kernel;

TEST_CASE(Point_ArithmeticAndVectorOps) {
    Point2D p1{3.0, 4.0};
    Point2D p2{1.0, 2.0};

    Point2D sum = p1 + p2;
    ASSERT_NEAR(sum.x, 4.0, 1e-9);
    ASSERT_NEAR(sum.y, 6.0, 1e-9);

    Point2D diff = p1 - p2;
    ASSERT_NEAR(diff.x, 2.0, 1e-9);
    ASSERT_NEAR(diff.y, 2.0, 1e-9);

    Point2D scaled = p1 * 2.0;
    ASSERT_NEAR(scaled.x, 6.0, 1e-9);
    ASSERT_NEAR(scaled.y, 8.0, 1e-9);

    ASSERT_NEAR(p1.dot(p2), 3.0 * 1.0 + 4.0 * 2.0, 1e-9); // 11
    ASSERT_NEAR(p1.cross(p2), 3.0 * 2.0 - 4.0 * 1.0, 1e-9); // 2
    ASSERT_NEAR(p1.length(), 5.0, 1e-9);
    ASSERT_NEAR(p1.length_sq(), 25.0, 1e-9);

    Point2D norm = p1.normalized();
    ASSERT_NEAR(norm.length(), 1.0, 1e-9);
    ASSERT_NEAR(norm.x, 0.6, 1e-9);
    ASSERT_NEAR(norm.y, 0.8, 1e-9);

    Point2D perp = p1.perpendicular();
    ASSERT_NEAR(p1.dot(perp), 0.0, 1e-9);

    ASSERT_NEAR(p1.distance_to(p2), std::sqrt(4.0 + 4.0), 1e-9);
    return true;
}

TEST_CASE(Bounds_ExpansionAndContainment) {
    Bounds2D b;
    ASSERT_TRUE(b.is_empty());

    b.expand(Point2D{10.0, 20.0});
    ASSERT_FALSE(b.is_empty());
    ASSERT_NEAR(b.min_pt.x, 10.0, 1e-9);
    ASSERT_NEAR(b.max_pt.x, 10.0, 1e-9);

    b.expand(Point2D{30.0, 50.0});
    ASSERT_NEAR(b.width(), 20.0, 1e-9);
    ASSERT_NEAR(b.height(), 30.0, 1e-9);
    ASSERT_NEAR(b.area(), 600.0, 1e-9);

    Point2D c = b.center();
    ASSERT_NEAR(c.x, 20.0, 1e-9);
    ASSERT_NEAR(c.y, 35.0, 1e-9);

    ASSERT_TRUE(b.contains(Point2D{15.0, 25.0}));
    ASSERT_TRUE(b.contains(Point2D{10.0, 20.0})); // edge
    ASSERT_FALSE(b.contains(Point2D{5.0, 25.0}));

    Bounds2D b2(Point2D{15.0, 25.0}, Point2D{25.0, 40.0});
    ASSERT_TRUE(b.contains(b2));

    Bounds2D b3(Point2D{25.0, 40.0}, Point2D{35.0, 60.0});
    ASSERT_TRUE(b.intersects(b3));

    Bounds2D b4(Point2D{100.0, 100.0}, Point2D{200.0, 200.0});
    ASSERT_FALSE(b.intersects(b4));
    return true;
}

TEST_CASE(Geometry_SegmentAndLineIntersections) {
    // Intersecting perpendicular segments
    Point2D a1{0.0, 5.0}, a2{10.0, 5.0};
    Point2D b1{5.0, 0.0}, b2{5.0, 10.0};
    Point2D isect;

    ASSERT_TRUE(Geometry::intersect_segments(a1, a2, b1, b2, isect));
    ASSERT_NEAR(isect.x, 5.0, 1e-9);
    ASSERT_NEAR(isect.y, 5.0, 1e-9);

    // Non-intersecting segments (lines intersect outside segment bounds)
    Point2D c1{0.0, 0.0}, c2{2.0, 2.0};
    Point2D d1{0.0, 10.0}, d2{2.0, 8.0};
    ASSERT_FALSE(Geometry::intersect_segments(c1, c2, d1, d2, isect));

    // Lines do intersect
    ASSERT_TRUE(Geometry::intersect_lines(c1, c2, d1, d2, isect));
    ASSERT_NEAR(isect.x, 5.0, 1e-9);
    ASSERT_NEAR(isect.y, 5.0, 1e-9);

    // Parallel lines
    Point2D p1{0.0, 0.0}, p2{10.0, 0.0};
    Point2D p3{0.0, 5.0}, p4{10.0, 5.0};
    ASSERT_FALSE(Geometry::intersect_lines(p1, p2, p3, p4, isect));

    // Closest point on segment
    Point2D q{5.0, 10.0};
    Point2D seg_a{0.0, 0.0}, seg_b{10.0, 0.0};
    Point2D closest = Geometry::closest_point_on_segment(q, seg_a, seg_b);
    ASSERT_NEAR(closest.x, 5.0, 1e-9);
    ASSERT_NEAR(closest.y, 0.0, 1e-9);
    ASSERT_NEAR(Geometry::distance_to_segment(q, seg_a, seg_b), 10.0, 1e-9);

    return true;
}

TEST_CASE(Point_ExactAndNearEquality) {
    Point2D a{1.0, 2.0};
    Point2D b{1.0, 2.0};
    Point2D c{1.0 + 1e-9, 2.0 + 1e-9};

    // exact_equal is EXACT bit-level comparison; nearly_equals is tolerance-aware
    ASSERT_TRUE(a.exact_equal(b));
    ASSERT_FALSE(a.exact_equal(c));

    // nearly_equals uses the 1 um geometric tolerance by default
    ASSERT_TRUE(a.nearly_equals(c));
    ASSERT_FALSE(a.nearly_equals(Point2D{1.0 + 1e-3, 2.0}));   // 1 mm apart
    ASSERT_TRUE(a.nearly_equals(Point2D{1.0 + 5e-7, 2.0}, 1e-6));
    ASSERT_FALSE(a.nearly_equals(Point2D{1.0 + 5e-7, 2.0}, 1e-7));

    // Zero-division guard: no silent inf/NaN
    Point2D z = a / 0.0;
    ASSERT_TRUE(z.exact_equal(Point2D(0.0, 0.0)));

    return true;
}

TEST_CASE(Geometry_AngleConversions) {
    ASSERT_NEAR(Geometry::deg_to_rad(180.0), PI, 1e-12);
    ASSERT_NEAR(Geometry::rad_to_deg(PI), 180.0, 1e-9);
    ASSERT_NEAR(Geometry::normalize_angle(-PI * 0.5), 1.5 * PI, 1e-12);
    ASSERT_NEAR(Geometry::normalize_angle(2.5 * PI), 0.5 * PI, 1e-12);
    ASSERT_NEAR(Geometry::normalize_angle(0.0), 0.0, 1e-12);
    const double ang_x = Geometry::angle(Point2D{0.0, 0.0}, Point2D{10.0, 0.0});
    const double ang_y = Geometry::angle(Point2D{0.0, 0.0}, Point2D{0.0, 10.0});
    ASSERT_NEAR(ang_x, 0.0, 1e-12);
    ASSERT_NEAR(ang_y, PI * 0.5, 1e-12);
    return true;
}

TEST_CASE(Geometry_CollinearOverlapDetection) {
    // Collinear and overlapping
    ASSERT_TRUE(Geometry::segments_overlap({0.0, 0.0}, {10.0, 0.0}, {5.0, 0.0}, {15.0, 0.0}));
    // Collinear but disjoint
    ASSERT_FALSE(Geometry::segments_overlap({0.0, 0.0}, {10.0, 0.0}, {12.0, 0.0}, {20.0, 0.0}));
    // Parallel but NOT collinear
    ASSERT_FALSE(Geometry::segments_overlap({0.0, 0.0}, {10.0, 0.0}, {0.0, 5.0}, {10.0, 5.0}));
    // Touching at a single endpoint counts as overlapping
    ASSERT_TRUE(Geometry::segments_overlap({0.0, 0.0}, {10.0, 0.0}, {10.0, 0.0}, {20.0, 0.0}));
    return true;
}

// A corner shares a point and is not an overlap. A point has no length.
TEST_CASE(Geometry_ACornerAndAPointAreNotAnOverlap) {
    ASSERT_FALSE(Geometry::segments_overlap({0.0, 0.0}, {10.0, 0.0}, {0.0, 0.0}, {0.0, 10.0}));
    ASSERT_FALSE(Geometry::segments_overlap({0.0, 0.0}, {0.0, 0.0}, {0.0, 0.0}, {10.0, 0.0}));
    return true;
}

TEST_CASE(Geometry_ParallelDetectionAtLargeCoordinates) {
    // Nearly-parallel lines at 8-digit grid coordinates: the RELATIVE
    // parallelism test must report "parallel" (the old absolute-epsilon
    // test fabricated a far-away, unstable intersection here).
    const Point2D a1{45'000'000.0, 5'000'000.0};
    const Point2D a2{45'000'100.0, 5'000'000.0};
    const Point2D b1{45'000'000.0, 5'000'050.0};
    const Point2D b2{45'000'100.0, 5'000'050.000001};   // ~1e-9 rad slope
    Point2D hit;
    ASSERT_FALSE(Geometry::intersect_lines(a1, a2, b1, b2, hit));

    // Clearly crossing lines still intersect precisely at 1 um tolerance
    const Point2D c1{45'000'000.0, 5'000'000.0};
    const Point2D c2{45'000'100.0, 5'000'000.0};
    const Point2D d1{45'000'050.0, 4'999'950.0};
    const Point2D d2{45'000'050.0, 5'000'050.0};
    ASSERT_TRUE(Geometry::intersect_lines(c1, c2, d1, d2, hit));
    ASSERT_NEAR(hit.x, 45'000'050.0, policy::GEOMETRIC_EPS);
    ASSERT_NEAR(hit.y, 5'000'000.0, policy::GEOMETRIC_EPS);
    return true;
}

TEST_CASE(IntersectSegments_LengthScaledWindow) {
    Point2D hit{7.0, 7.0};
    ASSERT_FALSE(Geometry::intersect_segments(Point2D{0.0, 0.0}, Point2D{1e6, 0.0},
                                             Point2D{-0.5, -1.0}, Point2D{-0.5, 1.0}, hit));
    ASSERT_NEAR(hit.x, 7.0, 0.0);
    ASSERT_NEAR(hit.y, 7.0, 0.0);
    ASSERT_FALSE(Geometry::intersect_segments(Point2D{0.0, 0.0}, Point2D{1e6, 0.0},
                                             Point2D{1000000.5, -1.0}, Point2D{1000000.5, 1.0}, hit));
    ASSERT_NEAR(hit.x, 7.0, 0.0);
    ASSERT_FALSE(Geometry::intersect_segments(Point2D{-policy::MAX_COORDINATE, 0.0}, Point2D{policy::MAX_COORDINATE, 0.0},
                                             Point2D{policy::MAX_COORDINATE + 0.5, -1.0},
                                             Point2D{policy::MAX_COORDINATE + 0.5, 1.0}, hit));
    ASSERT_FALSE(Geometry::intersect_segments(Point2D{0.0, 0.0}, Point2D{10000.0, 0.0},
                                             Point2D{-0.005, -1.0}, Point2D{-0.005, 1.0}, hit));
    ASSERT_TRUE(Geometry::intersect_segments(Point2D{0.0, 0.0}, Point2D{0.1, 0.0},
                                            Point2D{0.1 + 5e-7, -1.0}, Point2D{0.1 + 5e-7, 1.0}, hit));
    ASSERT_NEAR(hit.x, 0.1, 1e-9);
    ASSERT_NEAR(hit.y, 0.0, 1e-9);
    ASSERT_TRUE(Geometry::intersect_segments(Point2D{0.0, 0.0}, Point2D{1.0, 0.0},
                                            Point2D{-5e-7, -1.0}, Point2D{-5e-7, 1.0}, hit));
    ASSERT_NEAR(hit.x, 0.0, 1e-9);
    ASSERT_NEAR(hit.y, 0.0, 1e-9);
    ASSERT_TRUE(Geometry::intersect_segments(Point2D{0.0, 5.0}, Point2D{10.0, 5.0},
                                            Point2D{5.0, 0.0}, Point2D{5.0, 10.0}, hit));
    ASSERT_NEAR(hit.x, 5.0, 1e-9);
    ASSERT_NEAR(hit.y, 5.0, 1e-9);
    return true;
}

TEST_CASE(IntersectSegments_ShallowLongSegmentCrossingClosesDeadZone) {
    // At sin(theta) = 5e-8 on a 100 m segment, segments_overlap is false
    // (5 um > GEOMETRIC_EPS) and intersect_lines stays false (5e-8 <= PARALLEL_REL_TOL),
    // while intersect_segments uses segment_parallel_tol(100, 1) = 1e-8 and finds (0, 0).
    Point2D hit{7.0, 7.0};
    ASSERT_FALSE(Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{100.0, 0.0},
                                            Point2D{0.0, 0.0}, Point2D{1.0, 5e-8}));
    ASSERT_FALSE(Geometry::intersect_lines(Point2D{0.0, 0.0}, Point2D{100.0, 0.0},
                                           Point2D{0.0, 0.0}, Point2D{1.0, 5e-8}, hit));
    ASSERT_TRUE(Geometry::intersect_segments(Point2D{0.0, 0.0}, Point2D{100.0, 0.0},
                                             Point2D{0.0, 0.0}, Point2D{1.0, 5e-8}, hit));
    ASSERT_NEAR(hit.x, 0.0, 1e-9);
    ASSERT_NEAR(hit.y, 0.0, 1e-9);

    // 1000 km segment crossed at midpoint with sin(theta) = 5e-8.
    ASSERT_TRUE(Geometry::intersect_segments(Point2D{0.0, 0.0}, Point2D{1e6, 0.0},
                                             Point2D{5e5 - 0.5, -2.5e-8},
                                             Point2D{5e5 + 0.5, 2.5e-8}, hit));
    ASSERT_NEAR(hit.x, 5e5, 1e-6);
    ASSERT_NEAR(hit.y, 0.0, 1e-9);
    return true;
}

TEST_CASE(SegmentsOverlap_SwapSymmetric) {
    ASSERT_FALSE(Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{100.0, 0.0},
                                            Point2D{0.0, 0.0}, Point2D{1.0, 5e-8}));
    ASSERT_FALSE(Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{1.0, 5e-8},
                                            Point2D{0.0, 0.0}, Point2D{100.0, 0.0}));
    ASSERT_FALSE(Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{1e6, 0.0},
                                            Point2D{0.0, 0.0}, Point2D{1.0, 5e-8}));
    ASSERT_FALSE(Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{1.0, 5e-8},
                                            Point2D{0.0, 0.0}, Point2D{1e6, 0.0}));
    ASSERT_TRUE(Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{10.0, 0.0},
                                           Point2D{5.0, 0.0}, Point2D{15.0, 0.0}));
    ASSERT_TRUE(Geometry::segments_overlap(Point2D{5.0, 0.0}, Point2D{15.0, 0.0},
                                           Point2D{0.0, 0.0}, Point2D{10.0, 0.0}));
    ASSERT_TRUE(Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{10.0, 0.0},
                                           Point2D{10.0, 0.0}, Point2D{20.0, 0.0}));
    ASSERT_FALSE(Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{10.0, 0.0},
                                            Point2D{12.0, 0.0}, Point2D{20.0, 0.0}));
    return true;
}

TEST_CASE(Geometry_ClosestPointOnDegenerateSegment) {
    // Zero-length segment: closest point is the segment itself
    const Point2D a{3.0, 4.0};
    const Point2D q{10.0, 10.0};
    const Point2D closest = Geometry::closest_point_on_segment(q, a, a);
    ASSERT_TRUE(closest.exact_equal(a));
    return true;
}

// ============================================================================
// Unary negation + commutative scalar multiplication
// ============================================================================
TEST_CASE(Point2D_UnaryNegationReturnsFlipped) {
    const Point2D p{3.0, 4.0};
    const Point2D neg = -p;
    ASSERT_NEAR(neg.x, -3.0, 1e-12);
    ASSERT_NEAR(neg.y, -4.0, 1e-12);
    // Double negation restores original.
    ASSERT_NEAR((-neg).x, 3.0, 1e-12);
    ASSERT_NEAR((-neg).y, 4.0, 1e-12);
    return true;
}

TEST_CASE(Point2D_ScalarMultCommutative) {
    const Point2D p{3.0, 4.0};
    const Point2D scaled_left  = 2.0 * p;   // commutative (s, p) order
    const Point2D scaled_right = p * 2.0;
    ASSERT_TRUE(scaled_left.exact_equal(scaled_right));
    // exact_equal: exact scalar identity without -Wfloat-equal.
    ASSERT_TRUE(scaled_left.exact_equal(Point2D{6.0, 8.0}));
    // Scale by zero collapses to origin.
    const Point2D zero_scale = 0.0 * p;
    ASSERT_NEAR(zero_scale.x, 0.0, 1e-12);
    // fpclassify zero check: gcc -Wfloat-equal-compliant.
    ASSERT_TRUE(std::fpclassify(zero_scale.y) == FP_ZERO);
    return true;
}

// ============================================================================
// clip_line_to_box & Polygon2D Vector Constructor
// ============================================================================
TEST_CASE(Geometry_ClipLineToBox_CrossingBothEdges) {
    const Bounds2D box(Point2D(2.0, 2.0), Point2D(8.0, 8.0));
    const Point2D p1(0.0, 5.0);
    const Point2D p2(10.0, 5.0);

    const auto res = Geometry::clip_line_to_box(p1, p2, box);
    ASSERT_TRUE(res.intersects);
    ASSERT_NEAR(res.enter.x, 2.0, 1e-9);
    ASSERT_NEAR(res.enter.y, 5.0, 1e-9);
    ASSERT_NEAR(res.exit.x, 8.0, 1e-9);
    ASSERT_NEAR(res.exit.y, 5.0, 1e-9);
    return true;
}

TEST_CASE(Geometry_ClipLineToBox_FullyInside) {
    const Bounds2D box(Point2D(0.0, 0.0), Point2D(10.0, 10.0));
    const Point2D p1(3.0, 4.0);
    const Point2D p2(6.0, 7.0);

    const auto res = Geometry::clip_line_to_box(p1, p2, box);
    ASSERT_TRUE(res.intersects);
    ASSERT_NEAR(res.enter.x, 3.0, 1e-9);
    ASSERT_NEAR(res.enter.y, 4.0, 1e-9);
    ASSERT_NEAR(res.exit.x, 6.0, 1e-9);
    ASSERT_NEAR(res.exit.y, 7.0, 1e-9);
    return true;
}

TEST_CASE(Geometry_ClipLineToBox_FullyOutside) {
    const Bounds2D box(Point2D(2.0, 2.0), Point2D(8.0, 8.0));
    const Point2D p1(0.0, 0.0);
    const Point2D p2(10.0, 0.0);

    const auto res = Geometry::clip_line_to_box(p1, p2, box);
    ASSERT_FALSE(res.intersects);
    return true;
}

TEST_CASE(Geometry_ClipLineToBox_DiagonalCrossing) {
    const Bounds2D box(Point2D(2.0, 2.0), Point2D(8.0, 8.0));
    const Point2D p1(0.0, 0.0);
    const Point2D p2(10.0, 10.0);

    const auto res = Geometry::clip_line_to_box(p1, p2, box);
    ASSERT_TRUE(res.intersects);
    ASSERT_NEAR(res.enter.x, 2.0, 1e-9);
    ASSERT_NEAR(res.enter.y, 2.0, 1e-9);
    ASSERT_NEAR(res.exit.x, 8.0, 1e-9);
    ASSERT_NEAR(res.exit.y, 8.0, 1e-9);
    return true;
}

TEST_CASE(Geometry_ClipLineToBox_EmptyBoxOrSinglePoint) {
    const Bounds2D empty_box;
    const Point2D p1(1.0, 1.0);
    const Point2D p2(5.0, 5.0);

    const auto res_empty = Geometry::clip_line_to_box(p1, p2, empty_box);
    ASSERT_FALSE(res_empty.intersects);

    const Bounds2D box(Point2D(0.0, 0.0), Point2D(4.0, 4.0));
    const Point2D pt_inside(2.0, 2.0);
    const auto res_pt = Geometry::clip_line_to_box(pt_inside, pt_inside, box);
    ASSERT_TRUE(res_pt.intersects);
    ASSERT_NEAR(res_pt.enter.x, 2.0, 1e-9);
    ASSERT_NEAR(res_pt.exit.x, 2.0, 1e-9);
    return true;
}

TEST_CASE(Polygon2D_VectorConstructor) {
    std::vector<Point2D> pts = {{0.0, 0.0}, {4.0, 0.0}, {4.0, 3.0}, {0.0, 3.0}};
    Polygon2D poly(pts);
    ASSERT_EQ(poly.size(), 4);
    ASSERT_NEAR(poly.area(), 12.0, 1e-9);
    ASSERT_NEAR(poly.perimeter(), 14.0, 1e-9);
    return true;
}

TEST_CASE(Geometry_ExtendSegment) {
    const Point2D p1(10.0, 5.0);
    const Point2D p2(20.0, 5.0);

    // Extend by 2.0 at start (towards left) and 3.0 at end (towards right)
    const auto ext = Geometry::extend_segment(p1, p2, 2.0, 3.0);
    ASSERT_NEAR(ext.first.x, 8.0, 1e-9);
    ASSERT_NEAR(ext.first.y, 5.0, 1e-9);
    ASSERT_NEAR(ext.second.x, 23.0, 1e-9);
    ASSERT_NEAR(ext.second.y, 5.0, 1e-9);

    // Degenerate segment preserves endpoints
    const auto deg = Geometry::extend_segment(p1, p1, 2.0, 3.0);
    ASSERT_TRUE(deg.first.exact_equal(p1));
    ASSERT_TRUE(deg.second.exact_equal(p1));
    return true;
}

TEST_CASE(Geometry_OffsetPolygonVariable_Uniform) {
    const std::vector<Point2D> rect = {{0.0, 0.0}, {20.0, 0.0}, {20.0, 30.0}, {0.0, 30.0}};
    const double insets[4] = {2.0, 2.0, 2.0, 2.0};
    const auto res = Geometry::offset_polygon_variable(rect, insets);

    ASSERT_EQ(res.size(), std::size_t{4});
    ASSERT_NEAR(res[0].x, 2.0, 1e-6);
    ASSERT_NEAR(res[0].y, 2.0, 1e-6);
    ASSERT_NEAR(res[1].x, 18.0, 1e-6);
    ASSERT_NEAR(res[1].y, 2.0, 1e-6);
    ASSERT_NEAR(res[2].x, 18.0, 1e-6);
    ASSERT_NEAR(res[2].y, 28.0, 1e-6);
    ASSERT_NEAR(res[3].x, 2.0, 1e-6);
    ASSERT_NEAR(res[3].y, 28.0, 1e-6);

    const Polygon2D poly(res);
    ASSERT_NEAR(poly.area(), 416.0, 1e-6);
    return true;
}

TEST_CASE(Geometry_OffsetPolygonVariable_ConvexQuadrilateral) {
    // Non-rectangular convex quadrilateral with variable edge insets:
    // Vertices at world coordinates:
    const std::vector<Point2D> polygon = {
        {27859.95, 30494.03},
        {27883.22, 30501.34},
        {27870.94, 30540.45},
        {27847.67, 30533.15}
    };
    // Edge insets: edge 0: 5.0, edge 1: 3.0, edge 2: 8.82, edge 3: 3.0
    const double insets[4] = {5.0, 3.0, 8.82, 3.0};
    const auto inset_poly = Geometry::offset_polygon_variable(polygon, insets);

    ASSERT_EQ(inset_poly.size(), std::size_t{4});

    // Verify computed offset intersection vertices
    ASSERT_NEAR(inset_poly[0].x, 27861.31, 0.05);
    ASSERT_NEAR(inset_poly[0].y, 30499.70, 0.05);
    ASSERT_NEAR(inset_poly[1].x, 27878.86, 0.05);
    ASSERT_NEAR(inset_poly[1].y, 30505.21, 0.05);
    ASSERT_NEAR(inset_poly[2].x, 27870.71, 0.05);
    ASSERT_NEAR(inset_poly[2].y, 30531.14, 0.05);
    ASSERT_NEAR(inset_poly[3].x, 27853.17, 0.05);
    ASSERT_NEAR(inset_poly[3].y, 30525.63, 0.05);

    // Inset polygon area should match expected analytical area (~499.84 m^2)
    const Polygon2D interior(inset_poly);
    ASSERT_NEAR(interior.area(), 499.84, 0.5);
    return true;
}

TEST_CASE(Geometry_OffsetPolygonVariable_Concave) {
    // L-shaped polygon (CCW)
    const std::vector<Point2D> l_shape = {
        {0.0, 0.0}, {10.0, 0.0}, {10.0, 5.0}, {5.0, 5.0}, {5.0, 10.0}, {0.0, 10.0}
    };
    const double insets[6] = {1.0, 1.0, 1.0, 1.0, 1.0, 1.0};
    const auto res = Geometry::offset_polygon_variable(l_shape, insets);
    ASSERT_EQ(res.size(), std::size_t{6});

    // Exact geometric coordinate checks for all offset vertices:
    // Convex corners shifted inward by 1.0:
    ASSERT_NEAR(res[0].x, 1.0, 1e-9);
    ASSERT_NEAR(res[0].y, 1.0, 1e-9);
    ASSERT_NEAR(res[1].x, 9.0, 1e-9);
    ASSERT_NEAR(res[1].y, 1.0, 1e-9);
    ASSERT_NEAR(res[2].x, 9.0, 1e-9);
    ASSERT_NEAR(res[2].y, 4.0, 1e-9);
    // Crucial: Reflex / concave corner (5, 5) shifted correctly to (4, 4):
    ASSERT_NEAR(res[3].x, 4.0, 1e-9);
    ASSERT_NEAR(res[3].y, 4.0, 1e-9);
    ASSERT_NEAR(res[4].x, 4.0, 1e-9);
    ASSERT_NEAR(res[4].y, 9.0, 1e-9);
    ASSERT_NEAR(res[5].x, 1.0, 1e-9);
    ASSERT_NEAR(res[5].y, 9.0, 1e-9);

    // Verify geometric invariant: offset polygon area is exactly 39.0 (64 - 25)
    ASSERT_NEAR(Polygon2D(res).area(), 39.0, 1e-9);
    return true;
}

TEST_CASE(Geometry_OffsetPolygonVariable_MismatchedSizes) {
    const std::vector<Point2D> rect = {{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}};
    const double insets[2] = {1.0, 1.0}; // fewer than 4 insets
    const auto res = Geometry::offset_polygon_variable(rect, insets);
    ASSERT_TRUE(res.empty());
    return true;
}

TEST_CASE(Geometry_OffsetPolygonVariable_EmptyOrDegenerate) {
    const std::vector<Point2D> degen = {{0.0, 0.0}, {10.0, 0.0}};
    const double insets[2] = {1.0, 1.0};
    ASSERT_TRUE(Geometry::offset_polygon_variable(degen, insets).empty());

    const std::vector<Point2D> rect = {{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}};
    const double nan_insets[4] = {1.0, std::numeric_limits<double>::quiet_NaN(), 1.0, 1.0};
    ASSERT_TRUE(Geometry::offset_polygon_variable(rect, nan_insets).empty());
    return true;
}

TEST_CASE(Geometry_OffsetPolygonVariable_OverInsetCollapseReturnsEmpty) {
    // 10 x 10 square: uniform inset of 6.0 exceeds half-width (5.0), causing edge collapse
    const std::vector<Point2D> rect = {{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}};
    const double excessive_insets[4] = {6.0, 6.0, 6.0, 6.0};
    const auto res = Geometry::offset_polygon_variable(rect, excessive_insets);
    ASSERT_TRUE(res.empty());
    return true;
}

TEST_CASE(Geometry_OffsetPolygonVariable_AsymmetricCrossingReturnsEmpty) {
    // 10 x 10 square: inset of 15.0 on one edge crosses the opposite boundary
    const std::vector<Point2D> rect = {{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}};
    const double crossing_insets[4] = {1.0, 1.0, 15.0, 1.0};
    const auto res = Geometry::offset_polygon_variable(rect, crossing_insets);
    ASSERT_TRUE(res.empty());
    return true;
}

TEST_CASE(Geometry_OffsetPolygonVariable_ZeroAreaCollapseReturnsEmpty) {
    // 10 x 10 square: exact inset of 5.0 reduces interior area to zero
    const std::vector<Point2D> rect = {{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}};
    const double zero_area_insets[4] = {5.0, 5.0, 5.0, 5.0};
    const auto res = Geometry::offset_polygon_variable(rect, zero_area_insets);
    ASSERT_TRUE(res.empty());
    return true;
}

// ---------------------------------------------------------------------------
// Contract tests for the controlled float -> integer
// conversion helpers in nscad/checked_cast.hpp.
// ---------------------------------------------------------------------------

TEST_CASE(Policy_CheckedFloatToInt_RejectsNonFiniteValues) {
    std::int64_t i64 = 12345;
    std::size_t sz = 6789;

    // NaN
    ASSERT_FALSE(policy::checked_floor_to_int64(std::numeric_limits<double>::quiet_NaN(), i64));
    ASSERT_FALSE(policy::checked_ceil_to_int64(std::numeric_limits<double>::quiet_NaN(), i64));
    ASSERT_FALSE(policy::checked_floor_to_size(std::numeric_limits<double>::quiet_NaN(), sz));
    ASSERT_FALSE(policy::checked_ceil_to_size(std::numeric_limits<double>::quiet_NaN(), sz));

    // +Inf
    ASSERT_FALSE(policy::checked_floor_to_int64(std::numeric_limits<double>::infinity(), i64));
    ASSERT_FALSE(policy::checked_ceil_to_int64(std::numeric_limits<double>::infinity(), i64));
    ASSERT_FALSE(policy::checked_floor_to_size(std::numeric_limits<double>::infinity(), sz));
    ASSERT_FALSE(policy::checked_ceil_to_size(std::numeric_limits<double>::infinity(), sz));

    // -Inf
    ASSERT_FALSE(policy::checked_floor_to_int64(-std::numeric_limits<double>::infinity(), i64));
    ASSERT_FALSE(policy::checked_ceil_to_int64(-std::numeric_limits<double>::infinity(), i64));
    ASSERT_FALSE(policy::checked_floor_to_size(-std::numeric_limits<double>::infinity(), sz));
    ASSERT_FALSE(policy::checked_ceil_to_size(-std::numeric_limits<double>::infinity(), sz));

    // A failed conversion must not touch the output parameter.
    ASSERT_EQ(i64, static_cast<std::int64_t>(12345));
    ASSERT_EQ(sz, static_cast<std::size_t>(6789));
    return true;
}

TEST_CASE(Policy_CheckedFloatToInt_RejectsValuesBeyondSafeRange) {
    std::int64_t i64 = 999;
    std::size_t sz = 999;

    // 1e300 is finite but far outside the exactly representable integer range.
    ASSERT_FALSE(policy::checked_floor_to_int64(1e300, i64));
    ASSERT_FALSE(policy::checked_ceil_to_int64(1e300, i64));
    ASSERT_FALSE(policy::checked_floor_to_size(1e300, sz));
    ASSERT_FALSE(policy::checked_ceil_to_size(1e300, sz));
    ASSERT_FALSE(policy::checked_floor_to_int64(-1e300, i64));
    ASSERT_FALSE(policy::checked_ceil_to_int64(-1e300, i64));

    ASSERT_EQ(i64, static_cast<std::int64_t>(999));
    ASSERT_EQ(sz, static_cast<std::size_t>(999));
    return true;
}

TEST_CASE(Policy_CheckedFloatToInt_SafeRangeBoundaryIsInclusive) {
    std::int64_t i64 = 0;
    std::size_t sz = 0;

    // Exactly 2^53 is accepted (it is exactly representable).
    ASSERT_TRUE(policy::checked_floor_to_int64(policy::MAX_SAFE_INTEGRAL, i64));
    ASSERT_EQ(i64, static_cast<std::int64_t>(9007199254740992LL));
    ASSERT_TRUE(policy::checked_ceil_to_int64(policy::MAX_SAFE_INTEGRAL, i64));
    ASSERT_EQ(i64, static_cast<std::int64_t>(9007199254740992LL));

    // One ULP above 2^53 is rejected.
    const double above = std::nextafter(policy::MAX_SAFE_INTEGRAL, 1e300);
    ASSERT_FALSE(policy::checked_floor_to_int64(above, i64));
    ASSERT_FALSE(policy::checked_ceil_to_int64(above, i64));

    // Negative boundary.
    ASSERT_TRUE(policy::checked_floor_to_int64(-policy::MAX_SAFE_INTEGRAL, i64));
    ASSERT_EQ(i64, static_cast<std::int64_t>(-9007199254740992LL));
    ASSERT_FALSE(policy::checked_floor_to_int64(-above, i64));
    ASSERT_FALSE(policy::checked_ceil_to_int64(-above, i64));

    // The size variants are bounded by
    // MAX_SIZE_FROM_DOUBLE (2^53 on 64-bit, SIZE_MAX on 32-bit), not by
    // MAX_SAFE_INTEGRAL. The bound itself is accepted on every platform; the
    // platform specific cases are in tests/test_r420_size_conversion.cpp.
    const double size_bound = policy::MAX_SIZE_FROM_DOUBLE;
    ASSERT_TRUE(policy::checked_floor_to_size(size_bound, sz));
    ASSERT_EQ(static_cast<std::uint64_t>(sz), static_cast<std::uint64_t>(size_bound));
    ASSERT_TRUE(policy::checked_ceil_to_size(size_bound, sz));
    ASSERT_EQ(static_cast<std::uint64_t>(sz), static_cast<std::uint64_t>(size_bound));
    ASSERT_FALSE(policy::checked_ceil_to_size(std::nextafter(size_bound, 1e300), sz));
    ASSERT_FALSE(policy::checked_floor_to_size(above, sz));
    ASSERT_FALSE(policy::checked_ceil_to_size(above, sz));
    return true;
}

TEST_CASE(Policy_CheckedFloatToInt_SizeVariantsRejectNegativeValues) {
    std::size_t sz = 4242;

    ASSERT_FALSE(policy::checked_floor_to_size(-1.0, sz));
    ASSERT_FALSE(policy::checked_ceil_to_size(-1.0, sz));
    ASSERT_FALSE(policy::checked_floor_to_size(-0.5, sz));
    ASSERT_FALSE(policy::checked_ceil_to_size(-0.5, sz));
    ASSERT_FALSE(policy::checked_floor_to_size(-1e-300, sz));
    ASSERT_FALSE(policy::checked_ceil_to_size(-1e-300, sz));
    ASSERT_FALSE(policy::checked_floor_to_size(-policy::MAX_SAFE_INTEGRAL, sz));

    // The output is untouched on failure.
    ASSERT_EQ(sz, static_cast<std::size_t>(4242));

    // Both +0.0 and -0.0 are accepted as 0 for the size variants.
    ASSERT_TRUE(policy::checked_floor_to_size(0.0, sz));
    ASSERT_EQ(sz, static_cast<std::size_t>(0));
    ASSERT_TRUE(policy::checked_ceil_to_size(0.0, sz));
    ASSERT_EQ(sz, static_cast<std::size_t>(0));
    sz = 4242;
    ASSERT_TRUE(policy::checked_floor_to_size(-0.0, sz));
    ASSERT_EQ(sz, static_cast<std::size_t>(0));
    sz = 4242;
    ASSERT_TRUE(policy::checked_ceil_to_size(-0.0, sz));
    ASSERT_EQ(sz, static_cast<std::size_t>(0));
    return true;
}

TEST_CASE(Policy_CheckedFloatToInt_NormalValuesRoundCorrectly) {
    std::int64_t i64 = 0;
    std::size_t sz = 0;

    // floor vs ceil distinction on positive fractions
    ASSERT_TRUE(policy::checked_floor_to_int64(2.5, i64));
    ASSERT_EQ(i64, static_cast<std::int64_t>(2));
    ASSERT_TRUE(policy::checked_ceil_to_int64(2.5, i64));
    ASSERT_EQ(i64, static_cast<std::int64_t>(3));

    // floor vs ceil distinction on negative fractions
    ASSERT_TRUE(policy::checked_floor_to_int64(-2.5, i64));
    ASSERT_EQ(i64, static_cast<std::int64_t>(-3));
    ASSERT_TRUE(policy::checked_ceil_to_int64(-2.5, i64));
    ASSERT_EQ(i64, static_cast<std::int64_t>(-2));

    // Integral values are unchanged by both directions.
    ASSERT_TRUE(policy::checked_floor_to_int64(7.0, i64));
    ASSERT_EQ(i64, static_cast<std::int64_t>(7));
    ASSERT_TRUE(policy::checked_ceil_to_int64(7.0, i64));
    ASSERT_EQ(i64, static_cast<std::int64_t>(7));

    // Size variants mirror the int64 behaviour for non-negative values.
    ASSERT_TRUE(policy::checked_floor_to_size(2.5, sz));
    ASSERT_EQ(sz, static_cast<std::size_t>(2));
    ASSERT_TRUE(policy::checked_ceil_to_size(2.5, sz));
    ASSERT_EQ(sz, static_cast<std::size_t>(3));
    ASSERT_TRUE(policy::checked_floor_to_size(10.0, sz));
    ASSERT_EQ(sz, static_cast<std::size_t>(10));
    ASSERT_TRUE(policy::checked_ceil_to_size(10.0, sz));
    ASSERT_EQ(sz, static_cast<std::size_t>(10));
    return true;
}

TEST_CASE(Policy_IsZero_ContractAndBoundaries) {
    // Signed zeros are accepted under default tolerance (GEOMETRIC_EPS = 1e-6).
    ASSERT_TRUE(policy::is_zero(0.0));
    ASSERT_TRUE(policy::is_zero(-0.0));

    // Inclusive boundary at +/- GEOMETRIC_EPS; one ULP past fails.
    ASSERT_TRUE(policy::is_zero(policy::GEOMETRIC_EPS));
    ASSERT_TRUE(policy::is_zero(-policy::GEOMETRIC_EPS));
    const double past_default = std::nextafter(policy::GEOMETRIC_EPS, 2.0);
    ASSERT_FALSE(policy::is_zero(past_default));
    ASSERT_FALSE(policy::is_zero(-past_default));

    // Custom tolerances: exact zero, signed zero, negative tolerance, explicit epsilon.
    ASSERT_TRUE(policy::is_zero(0.0, 0.0));
    ASSERT_TRUE(policy::is_zero(-0.0, 0.0));
    ASSERT_FALSE(policy::is_zero(std::numeric_limits<double>::denorm_min(), 0.0));
    ASSERT_TRUE(policy::is_zero(0.0, -0.0));
    ASSERT_FALSE(policy::is_zero(0.0, -1.0));
    ASSERT_TRUE(policy::is_zero(1e-3, 1e-3));
    ASSERT_FALSE(policy::is_zero(std::nextafter(1e-3, 2.0), 1e-3));

    // Non-finite values and NaN epsilon return false.
    const double qnan = std::numeric_limits<double>::quiet_NaN();
    const double inf  = std::numeric_limits<double>::infinity();
    ASSERT_FALSE(policy::is_zero(qnan));
    ASSERT_FALSE(policy::is_zero(inf));
    ASSERT_FALSE(policy::is_zero(-inf));
    ASSERT_FALSE(policy::is_zero(0.0, qnan));
    return true;
}

TEST_CASE(Policy_NearlyEqual_ContractAndBoundaries) {
    // Signed zeros and identical values match under default tolerance.
    ASSERT_TRUE(policy::nearly_equal(0.0, 0.0));
    ASSERT_TRUE(policy::nearly_equal(0.0, -0.0));
    ASSERT_TRUE(policy::nearly_equal(-0.0, 0.0));
    ASSERT_TRUE(policy::nearly_equal(42.5, 42.5));

    // Inclusive boundary at default GEOMETRIC_EPS (1e-6); one ULP past fails.
    ASSERT_TRUE(policy::nearly_equal(0.0, policy::GEOMETRIC_EPS));
    ASSERT_TRUE(policy::nearly_equal(0.0, -policy::GEOMETRIC_EPS));
    const double past_default = std::nextafter(policy::GEOMETRIC_EPS, 2.0);
    ASSERT_FALSE(policy::nearly_equal(0.0, past_default));
    ASSERT_FALSE(policy::nearly_equal(0.0, -past_default));

    // Custom tolerances: exact equality (eps = 0), negative eps, explicit eps.
    ASSERT_TRUE(policy::nearly_equal(1.0, 1.0, 0.0));
    ASSERT_TRUE(policy::nearly_equal(0.0, -0.0, 0.0));
    ASSERT_FALSE(policy::nearly_equal(1.0, std::nextafter(1.0, 2.0), 0.0));
    ASSERT_FALSE(policy::nearly_equal(1.0, 1.0, -1e-6));
    ASSERT_TRUE(policy::nearly_equal(10.0, 10.0 + 1e-3, 1e-3));
    ASSERT_FALSE(policy::nearly_equal(10.0, std::nextafter(10.0 + 1e-3, 11.0), 1e-3));

    // Non-finite inputs (including same-sign infinities where Inf - Inf = NaN)
    // and NaN epsilon always return false.
    const double qnan = std::numeric_limits<double>::quiet_NaN();
    const double inf  = std::numeric_limits<double>::infinity();
    ASSERT_FALSE(policy::nearly_equal(qnan, 0.0));
    ASSERT_FALSE(policy::nearly_equal(0.0, qnan));
    ASSERT_FALSE(policy::nearly_equal(qnan, qnan));
    ASSERT_FALSE(policy::nearly_equal(inf, inf));
    ASSERT_FALSE(policy::nearly_equal(-inf, -inf));
    ASSERT_FALSE(policy::nearly_equal(inf, -inf));
    ASSERT_FALSE(policy::nearly_equal(inf, 0.0));
    ASSERT_FALSE(policy::nearly_equal(1.0, 1.0, qnan));
    return true;
}

TEST_CASE(Policy_ScalarPredicates_RejectNonFiniteEps) {
    const double inf = std::numeric_limits<double>::infinity();
    ASSERT_FALSE(policy::is_zero(0.0, inf));
    ASSERT_FALSE(policy::is_zero(inf, inf));
    ASSERT_FALSE(policy::is_zero(-inf, inf));
    ASSERT_FALSE(policy::is_zero(1e100, inf));
    ASSERT_FALSE(policy::is_zero(0.0, -inf));

    ASSERT_FALSE(policy::nearly_equal(0.0, 0.0, inf));
    ASSERT_FALSE(policy::nearly_equal(1.0, 1e100, inf));
    ASSERT_FALSE(policy::nearly_equal(0.0, 0.0, -inf));
    return true;
}

TEST_CASE(Policy_PrecisionAndLimitContracts) {
    auto bits = [](double v) { return std::bit_cast<std::uint64_t>(v); };

    // Exact bit-level values and derivations for all 13 precision.hpp constants.
    ASSERT_EQ(bits(policy::MAX_COORDINATE), bits(1e8));
    ASSERT_EQ(bits(policy::GEOMETRIC_EPS), bits(1e-6));
    ASSERT_EQ(bits(policy::ANGLE_EPS), bits(1e-9));
    ASSERT_EQ(bits(policy::ANGLE_ABS), bits(policy::GEOMETRIC_EPS / policy::MAX_COORDINATE));
    ASSERT_EQ(bits(policy::PARALLEL_REL_TOL), bits(1e-7));
    ASSERT_EQ(bits(policy::REL_TOL), bits(1e-7));
    ASSERT_EQ(bits(policy::SCALE_EPS), bits(1e-6));
    ASSERT_EQ(bits(policy::CLEARANCE_SLACK), bits(1e-9));
    ASSERT_EQ(bits(policy::MIN_LEN_SQ), bits(policy::GEOMETRIC_EPS * policy::GEOMETRIC_EPS));
    ASSERT_EQ(bits(policy::MIN_LEN_SQ), bits(1e-12));
    ASSERT_EQ(bits(policy::DET_EPS), bits(1e-12));
    ASSERT_EQ(bits(policy::DENOM_EPS), bits(1e-15));
    ASSERT_EQ(bits(policy::UNDERFLOW_EPS), bits(1e-300));
    ASSERT_EQ(bits(policy::TESSELLATION_CHORD_ERROR), bits(0.01));

    // Same-unit bounds and numeric-range invariants.
    ASSERT_TRUE(policy::GEOMETRIC_EPS > policy::MAX_COORDINATE * std::numeric_limits<double>::epsilon());
    ASSERT_TRUE(policy::DENOM_EPS > 0.0 && policy::DENOM_EPS < policy::GEOMETRIC_EPS);
    ASSERT_TRUE(policy::UNDERFLOW_EPS >= std::numeric_limits<double>::min() &&
                policy::UNDERFLOW_EPS < 1.0);

    // Behavioral locks for PARALLEL_REL_TOL (intersect_lines / segments_overlap)
    // and MIN_LEN_SQ (is_zero squared threshold).
    Point2D hit{};
    ASSERT_FALSE(Geometry::intersect_lines({0.0, 0.0}, {1.0, 0.0},
                                           {0.0, 0.0}, {1.0, 0.5 * policy::PARALLEL_REL_TOL}, hit));
    ASSERT_TRUE(Geometry::intersect_lines({0.0, 0.0}, {1.0, 0.0},
                                          {0.0, 0.0}, {1.0, 2.0 * policy::PARALLEL_REL_TOL}, hit));
    ASSERT_TRUE(policy::is_zero(policy::MIN_LEN_SQ, policy::MIN_LEN_SQ));
    ASSERT_FALSE(policy::is_zero(std::nextafter(policy::MIN_LEN_SQ, 1.0), policy::MIN_LEN_SQ));

    // Resolve limits relocated into limits.hpp and wired into ResolveBudget.
    ASSERT_EQ(policy::MAX_EXPLODE_DEPTH, std::size_t{64});
    ASSERT_EQ(policy::MAX_RESOLVE_DEPTH, policy::MAX_EXPLODE_DEPTH);
    ASSERT_EQ(policy::DEFAULT_RESOLVE_BUDGET, std::size_t{1'000'000});
    const ResolveBudget budget{};
    ASSERT_EQ(budget.remaining, policy::DEFAULT_RESOLVE_BUDGET);
    ASSERT_FALSE(budget.overflow);
    return true;
}

// A zero vector (0, 0) has no direction. Its unit vector is (0, 0).
TEST_CASE(Point_AZeroVectorHasNoDirection) {
    const Point2D zero{0.0, 0.0};
    const Point2D unit = zero.normalized();
    ASSERT_NEAR(zero.length(), 0.0, 0.0);
    ASSERT_NEAR(unit.x, 0.0, 0.0);
    ASSERT_NEAR(unit.y, 0.0, 0.0);
    return true;
}

TEST_CASE(Point_NormalizedAtGeometricEpsIsZero) {
    const Point2D on{policy::GEOMETRIC_EPS, 0.0};
    const Point2D unit = on.normalized();
    ASSERT_NEAR(unit.x, 0.0, 0.0);
    ASSERT_NEAR(unit.y, 0.0, 0.0);

    const Point2D above{std::nextafter(policy::GEOMETRIC_EPS, 1.0), 0.0};
    const Point2D dir = above.normalized();
    ASSERT_NEAR(dir.x, 1.0, 1e-12);
    ASSERT_NEAR(dir.y, 0.0, 1e-12);
    return true;
}

// An empty box does not contain (0, 0). Expanding the box of the
// line (0, 0)-(10, 0) by an empty box leaves a box 10 long and 0 tall.
TEST_CASE(Bounds_AnEmptyBoxHoldsNothing) {
    const Bounds2D empty;
    ASSERT_TRUE(empty.is_empty());
    ASSERT_FALSE(empty.contains(Point2D{0.0, 0.0}));
    ASSERT_FALSE(empty.contains(Bounds2D{}));

    Bounds2D line_box{Point2D{0.0, 0.0}, Point2D{10.0, 0.0}};
    line_box.expand(empty);
    ASSERT_FALSE(line_box.is_empty());
    ASSERT_NEAR(line_box.min_pt.x, 0.0, 0.0);
    ASSERT_NEAR(line_box.min_pt.y, 0.0, 0.0);
    ASSERT_NEAR(line_box.max_pt.x, 10.0, 0.0);
    ASSERT_NEAR(line_box.max_pt.y, 0.0, 0.0);
    ASSERT_NEAR(line_box.width(), 10.0, 0.0);
    ASSERT_NEAR(line_box.height(), 0.0, 0.0);
    ASSERT_FALSE(line_box.contains(empty));
    return true;
}

static std::uint64_t double_bits(double v) {
    return std::bit_cast<std::uint64_t>(v);
}

static bool same_point_bits(const Point2D& a, const Point2D& b) {
    return double_bits(a.x) == double_bits(b.x) && double_bits(a.y) == double_bits(b.y);
}

static double load_volatile(double s) {
    volatile double sink = s;
    return sink;
}

static bool positive_zero_point(const Point2D& p) {
    return std::fpclassify(p.x) == FP_ZERO && !std::signbit(p.x) &&
           std::fpclassify(p.y) == FP_ZERO && !std::signbit(p.y);
}

static bool zero_divisor_is_positive_zero(const Point2D& p, double s) {
    const double div = load_volatile(s);
    const Point2D quot = p / div;
    Point2D acc = p;
    acc /= div;
    return positive_zero_point(quot) && positive_zero_point(acc) && same_point_bits(quot, acc);
}

static bool siblings_match_ieee(const Point2D& p, double s) {
    const double div = load_volatile(s);
    const Point2D raw{p.x / div, p.y / div};
    const Point2D quot = p / div;
    Point2D acc = p;
    acc /= div;
    return same_point_bits(quot, acc) && same_point_bits(quot, raw);
}

// ACT-GEOMETRY-016. Zero divisors are {+0,+0}. NaN and Inf follow IEEE.
// exact_equal treats -0 as +0 and NaN as unequal, so bits are compared.
TEST_CASE(Point_DivideZeroSentinelAndIeeeSiblings) {
    const Point2D src{-3.0, 4.0};
    const Point2D zero{0.0, 0.0};
    volatile double pos_zero = 0.0;
    volatile double neg_zero = -0.0;
    volatile double qnan = std::numeric_limits<double>::quiet_NaN();
    volatile double snan = std::numeric_limits<double>::signaling_NaN();
    volatile double pos_inf = std::numeric_limits<double>::infinity();
    volatile double neg_inf = -std::numeric_limits<double>::infinity();

    ASSERT_TRUE(zero_divisor_is_positive_zero(src, pos_zero));
    ASSERT_TRUE(zero_divisor_is_positive_zero(src, neg_zero));
    ASSERT_TRUE(zero_divisor_is_positive_zero(zero, pos_zero));
    ASSERT_TRUE(zero_divisor_is_positive_zero(zero, neg_zero));

    ASSERT_TRUE(siblings_match_ieee(src, qnan));
    ASSERT_TRUE(siblings_match_ieee(src, snan));
    {
        const double div = load_volatile(qnan);
        const Point2D quot = src / div;
        ASSERT_TRUE(std::isnan(quot.x) && std::isnan(quot.y));
    }
    {
        const double div = load_volatile(snan);
        const Point2D quot = src / div;
        ASSERT_TRUE(std::isnan(quot.x) && std::isnan(quot.y));
    }

    ASSERT_TRUE(siblings_match_ieee(src, pos_inf));
    {
        const double div = load_volatile(pos_inf);
        const Point2D quot = src / div;
        ASSERT_TRUE(std::fpclassify(quot.x) == FP_ZERO && std::signbit(quot.x));
        ASSERT_TRUE(std::fpclassify(quot.y) == FP_ZERO && !std::signbit(quot.y));
    }
    ASSERT_TRUE(siblings_match_ieee(src, neg_inf));
    {
        const double div = load_volatile(neg_inf);
        const Point2D quot = src / div;
        ASSERT_TRUE(std::fpclassify(quot.x) == FP_ZERO && !std::signbit(quot.x));
        ASSERT_TRUE(std::fpclassify(quot.y) == FP_ZERO && std::signbit(quot.y));
    }

    volatile double inf_x = pos_inf;
    const Point2D inf_src{inf_x, -4.0};
    ASSERT_TRUE(siblings_match_ieee(inf_src, pos_inf));
    {
        const double div = load_volatile(pos_inf);
        const Point2D quot = inf_src / div;
        ASSERT_TRUE(std::isnan(quot.x));
        ASSERT_TRUE(std::fpclassify(quot.y) == FP_ZERO && std::signbit(quot.y));
    }
    ASSERT_TRUE(siblings_match_ieee(inf_src, qnan));
    {
        const double div = load_volatile(qnan);
        const Point2D quot = inf_src / div;
        ASSERT_TRUE(std::isnan(quot.x) && std::isnan(quot.y));
    }

    const Point2D half_quot = src / 2.0;
    Point2D half = src;
    half /= 2.0;
    ASSERT_TRUE(same_point_bits(half_quot, half));
    ASSERT_NEAR(half_quot.x, -1.5, 0.0);
    ASSERT_NEAR(half_quot.y, 2.0, 0.0);

    volatile double big = std::numeric_limits<double>::max();
    ASSERT_TRUE(siblings_match_ieee(src, big));
    {
        const double div = load_volatile(big);
        const Point2D at_max = src / div;
        ASSERT_TRUE(std::isfinite(at_max.x) && std::isfinite(at_max.y));
        ASSERT_TRUE(at_max.x < 0.0);
        ASSERT_TRUE(at_max.y > 0.0);
    }
    return true;
}

// ACT-GEOMETRY-017. +Inf tolerance on finite points is the guard probe.
TEST_CASE(Point_NearlyEqualsRejectsNonFinite) {
    const Point2D origin{0.0, 0.0};
    const Point2D far{1e8, -1e8};
    volatile double nan = std::numeric_limits<double>::quiet_NaN();
    volatile double pos_inf = std::numeric_limits<double>::infinity();
    volatile double neg_inf = -std::numeric_limits<double>::infinity();
    ASSERT_FALSE(origin.nearly_equals(far, pos_inf));
    ASSERT_FALSE(origin.nearly_equals(far, neg_inf));
    ASSERT_FALSE(origin.nearly_equals(far, nan));
    ASSERT_FALSE(origin.nearly_equals(origin, nan));
    ASSERT_FALSE(origin.nearly_equals(origin, -1.0));

    const Point2D inf_pt{pos_inf, -4.0};
    ASSERT_FALSE(inf_pt.nearly_equals(inf_pt));
    ASSERT_FALSE(inf_pt.nearly_equals(inf_pt, pos_inf));
    ASSERT_FALSE(inf_pt.nearly_equals(origin));

    ASSERT_TRUE(origin.nearly_equals(Point2D{1e-6, -1e-6}, 1e-6));
    const double past = std::nextafter(1e-6, 2.0);
    ASSERT_FALSE(origin.nearly_equals(Point2D{past, 0.0}, 1e-6));
    return true;
}

// ACT-GEOMETRY-015. 2^512 collapses; the last finite binade must not.
TEST_CASE(Point_NormalizedNonFiniteLengthIsNaN) {
    volatile double overflow = 0x1p+512;
    volatile double neg_overflow = -0x1p+512;
    volatile double finite_huge = 0x1.fffffffffffffp+511;
    const Point2D axis{overflow, 0.0};
    const Point2D axis_u = axis.normalized();
    ASSERT_TRUE(std::isnan(axis_u.x) && std::isnan(axis_u.y));
    const Point2D neg_axis{neg_overflow, 0.0};
    const Point2D neg_u = neg_axis.normalized();
    ASSERT_TRUE(std::isnan(neg_u.x) && std::isnan(neg_u.y));
    const Point2D both{overflow, neg_overflow};
    const Point2D both_u = both.normalized();
    ASSERT_TRUE(std::isnan(both_u.x) && std::isnan(both_u.y));

    volatile double pos_inf = std::numeric_limits<double>::infinity();
    const Point2D inf_axis{pos_inf, 0.0};
    const Point2D inf_u = inf_axis.normalized();
    ASSERT_TRUE(std::isnan(inf_u.x) && std::isnan(inf_u.y));

    const Point2D still{finite_huge, 0.0};
    const Point2D still_u = still.normalized();
    ASSERT_TRUE(std::isfinite(still_u.x) && std::isfinite(still_u.y));
    ASSERT_TRUE(still_u.x > 0.5);
    ASSERT_TRUE(std::fpclassify(still_u.y) == FP_ZERO);

    const Point2D env{policy::MAX_COORDINATE, -policy::MAX_COORDINATE};
    const Point2D env_u = env.normalized();
    ASSERT_TRUE(std::isfinite(env_u.x) && std::isfinite(env_u.y));
    ASSERT_NEAR(env_u.length(), 1.0, 1e-9);
    return true;
}