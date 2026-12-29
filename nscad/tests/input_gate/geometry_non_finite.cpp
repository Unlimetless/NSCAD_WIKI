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

TEST_CASE(IntersectLines_PreserveOutputOnFailure) {
    Point2D hit{7.0, 7.0};
    ASSERT_FALSE(Geometry::intersect_lines(Point2D{1e308, 0.0}, Point2D{1.7e308, 1e308},
                                          Point2D{0.0, 0.0}, Point2D{0.0, 0.0}, hit));
    ASSERT_NEAR(hit.x, 7.0, 0.0);
    ASSERT_NEAR(hit.y, 7.0, 0.0);
    hit = Point2D{7.0, 7.0};
    ASSERT_FALSE(Geometry::intersect_lines(Point2D{1e308, 0.0}, Point2D{1e308, 1.0},
                                          Point2D{0.0, 0.0}, Point2D{1.0, 2.0}, hit));
    ASSERT_NEAR(hit.x, 7.0, 0.0);
    ASSERT_NEAR(hit.y, 7.0, 0.0);
    hit = Point2D{7.0, 7.0};
    ASSERT_FALSE(Geometry::intersect_segments(Point2D{1e308, 0.0}, Point2D{1.7e308, 1e308},
                                             Point2D{0.0, 0.0}, Point2D{0.0, 0.0}, hit));
    ASSERT_NEAR(hit.x, 7.0, 0.0);
    ASSERT_NEAR(hit.y, 7.0, 0.0);
    hit = Point2D{7.0, 7.0};
    ASSERT_TRUE(Geometry::intersect_lines(Point2D{0.0, 0.0}, Point2D{2.0, 2.0},
                                         Point2D{0.0, 2.0}, Point2D{2.0, 0.0}, hit));
    ASSERT_NEAR(hit.x, 1.0, 1e-9);
    ASSERT_NEAR(hit.y, 1.0, 1e-9);
    return true;
}

TEST_CASE(SegmentsOverlap_NonFiniteReturnsFalse) {
    const Point2D a1{0.0, 0.0};
    const Point2D a2{4.0, 0.0};
    const Point2D b1{2.0, 0.0};
    const Point2D b2{3.0, 0.0};
    const double ninf = -Inf;
    ASSERT_TRUE(Geometry::segments_overlap(a1, a2, b1, b2));
    ASSERT_FALSE(Geometry::segments_overlap(Point2D{NaN, 0.0}, a2, b1, b2));
    ASSERT_FALSE(Geometry::segments_overlap(Point2D{0.0, NaN}, a2, b1, b2));
    ASSERT_FALSE(Geometry::segments_overlap(a1, Point2D{NaN, 0.0}, b1, b2));
    ASSERT_FALSE(Geometry::segments_overlap(a1, Point2D{4.0, NaN}, b1, b2));
    ASSERT_FALSE(Geometry::segments_overlap(a1, a2, Point2D{NaN, 0.0}, b2));
    ASSERT_FALSE(Geometry::segments_overlap(a1, a2, Point2D{2.0, NaN}, b2));
    ASSERT_FALSE(Geometry::segments_overlap(a1, a2, b1, Point2D{NaN, 0.0}));
    ASSERT_FALSE(Geometry::segments_overlap(a1, a2, b1, Point2D{3.0, NaN}));
    ASSERT_FALSE(Geometry::segments_overlap(Point2D{Inf, 0.0}, a2, b1, b2));
    ASSERT_FALSE(Geometry::segments_overlap(Point2D{ninf, 0.0}, a2, b1, b2));
    ASSERT_FALSE(Geometry::segments_overlap(a1, Point2D{Inf, 0.0}, b1, b2));
    ASSERT_FALSE(Geometry::segments_overlap(a1, Point2D{ninf, 0.0}, b1, b2));
    ASSERT_FALSE(Geometry::segments_overlap(a1, a2, Point2D{Inf, 0.0}, b2));
    ASSERT_FALSE(Geometry::segments_overlap(a1, a2, Point2D{ninf, 0.0}, b2));
    ASSERT_FALSE(Geometry::segments_overlap(a1, a2, b1, Point2D{Inf, 0.0}));
    ASSERT_FALSE(Geometry::segments_overlap(a1, a2, b1, Point2D{ninf, 0.0}));
    ASSERT_FALSE(Geometry::segments_overlap(Point2D{0.0, Inf}, a2, b1, b2));
    ASSERT_FALSE(Geometry::segments_overlap(a1, Point2D{4.0, Inf}, b1, b2));
    ASSERT_FALSE(Geometry::segments_overlap(a1, a2, Point2D{2.0, Inf}, b2));
    ASSERT_FALSE(Geometry::segments_overlap(a1, a2, b1, Point2D{3.0, Inf}));
    return true;
}

TEST_CASE(SegmentsOverlap_DmaxIntermediateRejected) {
    const double dmax = std::numeric_limits<double>::max();
    ASSERT_FALSE(Geometry::segments_overlap(Point2D{-1.0, 0.0}, Point2D{dmax, 0.0},
                                            Point2D{0.0, 0.0}, Point2D{0.5, 0.0}));
    ASSERT_FALSE(Geometry::segments_overlap(Point2D{-dmax, 0.0}, Point2D{dmax, 0.0},
                                            Point2D{-1.0, 0.0}, Point2D{1.0, 0.0}));
    ASSERT_TRUE(Geometry::segments_overlap(Point2D{-policy::MAX_COORDINATE, 0.0}, Point2D{policy::MAX_COORDINATE, 0.0},
                                           Point2D{-1.0, 0.0}, Point2D{1.0, 0.0}));
    return true;
}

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

TEST_CASE(ClosestPoint_NonFiniteReturnsNaN) {
    const Point2D a{0.0, 0.0};
    const Point2D b{10.0, 0.0};
    const Point2D q{5.0, 10.0};
    const double ninf = -Inf;

    const Point2D finite = Geometry::closest_point_on_segment(q, a, b);
    ASSERT_NEAR(finite.x, 5.0, 1e-9);
    ASSERT_NEAR(finite.y, 0.0, 1e-9);

    const Point2D nan_ptx = Geometry::closest_point_on_segment(Point2D{NaN, 0.0}, a, b);
    ASSERT_TRUE(std::isnan(nan_ptx.x) && std::isnan(nan_ptx.y));
    const Point2D nan_pty = Geometry::closest_point_on_segment(Point2D{0.0, NaN}, a, b);
    ASSERT_TRUE(std::isnan(nan_pty.x) && std::isnan(nan_pty.y));

    const Point2D inf_ptx = Geometry::closest_point_on_segment(Point2D{Inf, 0.0}, a, b);
    ASSERT_TRUE(std::isnan(inf_ptx.x) && std::isnan(inf_ptx.y));
    const Point2D ninf_ptx = Geometry::closest_point_on_segment(Point2D{ninf, 0.0}, a, b);
    ASSERT_TRUE(std::isnan(ninf_ptx.x) && std::isnan(ninf_ptx.y));
    const Point2D inf_pty = Geometry::closest_point_on_segment(Point2D{0.0, Inf}, a, b);
    ASSERT_TRUE(std::isnan(inf_pty.x) && std::isnan(inf_pty.y));
    const Point2D ninf_pty = Geometry::closest_point_on_segment(Point2D{0.0, ninf}, a, b);
    ASSERT_TRUE(std::isnan(ninf_pty.x) && std::isnan(ninf_pty.y));

    const Point2D inf_ax = Geometry::closest_point_on_segment(q, Point2D{Inf, 0.0}, b);
    ASSERT_TRUE(std::isnan(inf_ax.x) && std::isnan(inf_ax.y));
    const Point2D ninf_ax = Geometry::closest_point_on_segment(q, Point2D{ninf, 0.0}, b);
    ASSERT_TRUE(std::isnan(ninf_ax.x) && std::isnan(ninf_ax.y));
    const Point2D inf_ay = Geometry::closest_point_on_segment(q, Point2D{0.0, Inf}, b);
    ASSERT_TRUE(std::isnan(inf_ay.x) && std::isnan(inf_ay.y));
    const Point2D ninf_ay = Geometry::closest_point_on_segment(q, Point2D{0.0, ninf}, b);
    ASSERT_TRUE(std::isnan(ninf_ay.x) && std::isnan(ninf_ay.y));

    const Point2D inf_bx = Geometry::closest_point_on_segment(q, a, Point2D{Inf, 0.0});
    ASSERT_TRUE(std::isnan(inf_bx.x) && std::isnan(inf_bx.y));
    const Point2D ninf_bx = Geometry::closest_point_on_segment(q, a, Point2D{ninf, 0.0});
    ASSERT_TRUE(std::isnan(ninf_bx.x) && std::isnan(ninf_bx.y));
    const Point2D inf_by = Geometry::closest_point_on_segment(q, a, Point2D{10.0, Inf});
    ASSERT_TRUE(std::isnan(inf_by.x) && std::isnan(inf_by.y));
    const Point2D ninf_by = Geometry::closest_point_on_segment(q, a, Point2D{10.0, ninf});
    ASSERT_TRUE(std::isnan(ninf_by.x) && std::isnan(ninf_by.y));

    const Point2D nan_ax = Geometry::closest_point_on_segment(q, Point2D{NaN, 0.0}, b);
    ASSERT_TRUE(std::isnan(nan_ax.x) && std::isnan(nan_ax.y));
    const Point2D nan_ay = Geometry::closest_point_on_segment(q, Point2D{0.0, NaN}, b);
    ASSERT_TRUE(std::isnan(nan_ay.x) && std::isnan(nan_ay.y));
    const Point2D nan_bx = Geometry::closest_point_on_segment(q, a, Point2D{NaN, 0.0});
    ASSERT_TRUE(std::isnan(nan_bx.x) && std::isnan(nan_bx.y));
    const Point2D nan_by = Geometry::closest_point_on_segment(q, a, Point2D{10.0, NaN});
    ASSERT_TRUE(std::isnan(nan_by.x) && std::isnan(nan_by.y));

    const Point2D nan_zero = Geometry::closest_point_on_segment(Point2D{NaN, 0.0}, a, a);
    ASSERT_TRUE(std::isnan(nan_zero.x) && std::isnan(nan_zero.y));
    const Point2D inf_zero = Geometry::closest_point_on_segment(Point2D{Inf, 0.0}, a, a);
    ASSERT_TRUE(std::isnan(inf_zero.x) && std::isnan(inf_zero.y));
    return true;
}

TEST_CASE(DistanceToSegment_NonFiniteReturnsNaN) {
    const Point2D a{0.0, 0.0};
    const Point2D b{10.0, 0.0};
    const Point2D q{5.0, 10.0};
    const double ninf = -Inf;

    ASSERT_NEAR(Geometry::distance_to_segment(q, a, b), 10.0, 1e-9);

    ASSERT_TRUE(std::isnan(Geometry::distance_to_segment(Point2D{NaN, 0.0}, a, b)));
    ASSERT_TRUE(std::isnan(Geometry::distance_to_segment(Point2D{0.0, NaN}, a, b)));
    ASSERT_TRUE(std::isnan(Geometry::distance_to_segment(Point2D{Inf, 0.0}, a, b)));
    ASSERT_TRUE(std::isnan(Geometry::distance_to_segment(Point2D{ninf, 0.0}, a, b)));
    ASSERT_TRUE(std::isnan(Geometry::distance_to_segment(Point2D{0.0, Inf}, a, b)));
    ASSERT_TRUE(std::isnan(Geometry::distance_to_segment(Point2D{0.0, ninf}, a, b)));

    ASSERT_TRUE(std::isnan(Geometry::distance_to_segment(q, Point2D{NaN, 0.0}, b)));
    ASSERT_TRUE(std::isnan(Geometry::distance_to_segment(q, Point2D{0.0, NaN}, b)));
    ASSERT_TRUE(std::isnan(Geometry::distance_to_segment(q, Point2D{Inf, 0.0}, b)));
    ASSERT_TRUE(std::isnan(Geometry::distance_to_segment(q, Point2D{ninf, 0.0}, b)));
    ASSERT_TRUE(std::isnan(Geometry::distance_to_segment(q, Point2D{0.0, Inf}, b)));
    ASSERT_TRUE(std::isnan(Geometry::distance_to_segment(q, Point2D{0.0, ninf}, b)));

    ASSERT_TRUE(std::isnan(Geometry::distance_to_segment(q, a, Point2D{NaN, 0.0})));
    ASSERT_TRUE(std::isnan(Geometry::distance_to_segment(q, a, Point2D{10.0, NaN})));
    ASSERT_TRUE(std::isnan(Geometry::distance_to_segment(q, a, Point2D{Inf, 0.0})));
    ASSERT_TRUE(std::isnan(Geometry::distance_to_segment(q, a, Point2D{ninf, 0.0})));
    ASSERT_TRUE(std::isnan(Geometry::distance_to_segment(q, a, Point2D{10.0, Inf})));
    ASSERT_TRUE(std::isnan(Geometry::distance_to_segment(q, a, Point2D{10.0, ninf})));
    return true;
}

TEST_CASE(ClipLine_NaNBoxRejected) {
    Bounds2D box(Point2D{0.0, 0.0}, Point2D{10.0, 10.0});
    box.empty = false;
    box.min_pt.x = NaN;
    const Geometry::ClipLineResult res =
        Geometry::clip_line_to_box(Point2D{-1.0, 5.0}, Point2D{11.0, 5.0}, box);
    ASSERT_FALSE(res.intersects);
    return true;
}

TEST_CASE(ClipLine_DblMaxSpanRejected) {
    const double dmax = std::numeric_limits<double>::max();
    const Bounds2D box(Point2D{-1.0, -1.0}, Point2D{1.0, 1.0});
    const Geometry::ClipLineResult res =
        Geometry::clip_line_to_box(Point2D{-dmax, 0.0}, Point2D{dmax, 0.0}, box);
    ASSERT_FALSE(res.intersects);
    return true;
}

TEST_CASE(ExtendSegment_OverflowNaN) {
    const double dmax = std::numeric_limits<double>::max();
    const auto ext = Geometry::extend_segment(Point2D{0.0, 0.0}, Point2D{dmax, 0.0}, 1.0, 1.0);
    ASSERT_TRUE(std::isnan(ext.first.x) && std::isnan(ext.first.y));
    ASSERT_TRUE(std::isnan(ext.second.x) && std::isnan(ext.second.y));
    return true;
}

TEST_CASE(Angle_NonFiniteReturnsNaN) {
    const Point2D origin{0.0, 0.0};
    const Point2D axis{10.0, 0.0};
    ASSERT_NEAR(Geometry::angle(origin, axis), 0.0, 0.0);
    ASSERT_NEAR(Geometry::angle(Point2D{1.0, 1.0}, Point2D{1.0, 1.0}), 0.0, 0.0);

    ASSERT_TRUE(std::isnan(Geometry::angle(Point2D{NaN, 0.0}, axis)));
    ASSERT_TRUE(std::isnan(Geometry::angle(Point2D{0.0, NaN}, axis)));
    ASSERT_TRUE(std::isnan(Geometry::angle(origin, Point2D{NaN, 0.0})));
    ASSERT_TRUE(std::isnan(Geometry::angle(origin, Point2D{0.0, NaN})));

    ASSERT_TRUE(std::isnan(Geometry::angle(Point2D{Inf, 0.0}, origin)));
    ASSERT_TRUE(std::isnan(Geometry::angle(Point2D{-Inf, 0.0}, origin)));
    ASSERT_TRUE(std::isnan(Geometry::angle(Point2D{0.0, Inf}, origin)));
    ASSERT_TRUE(std::isnan(Geometry::angle(Point2D{0.0, -Inf}, origin)));
    ASSERT_TRUE(std::isnan(Geometry::angle(origin, Point2D{Inf, 0.0})));
    ASSERT_TRUE(std::isnan(Geometry::angle(origin, Point2D{-Inf, 0.0})));
    ASSERT_TRUE(std::isnan(Geometry::angle(origin, Point2D{0.0, Inf})));
    ASSERT_TRUE(std::isnan(Geometry::angle(origin, Point2D{0.0, -Inf})));
    return true;
}

TEST_CASE(SignedArea_NonFiniteReturnsNaN) {
    const std::vector<Point2D> square{{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}};
    ASSERT_NEAR(Geometry::signed_area(square), 100.0, 0.0);

    const std::vector<Point2D> two{{0.0, 0.0}, {1.0, 0.0}};
    ASSERT_NEAR(Geometry::signed_area(two), 0.0, 0.0);

    const std::vector<Point2D> two_nan{{0.0, 0.0}, {NaN, 0.0}};
    ASSERT_TRUE(std::isnan(Geometry::signed_area(two_nan)));
    const std::vector<Point2D> two_inf{{0.0, 0.0}, {Inf, 0.0}};
    ASSERT_TRUE(std::isnan(Geometry::signed_area(two_inf)));

    const std::vector<Point2D> nan_sq{{0.0, 0.0}, {NaN, 0.0}, {10.0, 10.0}, {0.0, 10.0}};
    ASSERT_TRUE(std::isnan(Geometry::signed_area(nan_sq)));
    const std::vector<Point2D> inf_sq{{0.0, 0.0}, {Inf, 0.0}, {10.0, 10.0}, {0.0, 10.0}};
    ASSERT_TRUE(std::isnan(Geometry::signed_area(inf_sq)));
    const std::vector<Point2D> ninf_sq{{0.0, 0.0}, {-Inf, 0.0}, {10.0, 10.0}, {0.0, 10.0}};
    ASSERT_TRUE(std::isnan(Geometry::signed_area(ninf_sq)));
    const std::vector<Point2D> nan_y{{0.0, 0.0}, {10.0, NaN}, {10.0, 10.0}, {0.0, 10.0}};
    ASSERT_TRUE(std::isnan(Geometry::signed_area(nan_y)));
    return true;
}

TEST_CASE(OffsetPolygonVariable_ExcessNaNRejected) {
    const std::vector<Point2D> rect{{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}};
    const std::vector<double> insets{1.0, 1.0, 1.0, 1.0};
    const std::vector<Point2D> ok = Geometry::offset_polygon_variable(rect, insets);
    ASSERT_EQ(ok.size(), static_cast<std::size_t>(4));

    const std::vector<double> excess_nan{1.0, 1.0, 1.0, 1.0, NaN};
    ASSERT_TRUE(Geometry::offset_polygon_variable(rect, excess_nan).empty());
    return true;
}

TEST_CASE(OffsetPolygonVariable_ExcessInfRejected) {
    const std::vector<Point2D> rect{{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}};
    const std::vector<double> excess_pinf{1.0, 1.0, 1.0, 1.0, Inf};
    const std::vector<double> excess_ninf{1.0, 1.0, 1.0, 1.0, -Inf};
    ASSERT_TRUE(Geometry::offset_polygon_variable(rect, excess_pinf).empty());
    ASSERT_TRUE(Geometry::offset_polygon_variable(rect, excess_ninf).empty());
    return true;
}

// Invalid bulge, overflowing chord and Arc overflow return an empty box.
// Finite Straight and finite short-chord Degenerate keep the chord box.
TEST_CASE(ArcSegmentBounds_InvalidAndOverflowReturnEmpty) {
    const Point2D p1{0.0, 0.0};
    const Point2D p2{2.0, 0.0};
    const double ninf = -Inf;
    const double dmax = std::numeric_limits<double>::max();

    ASSERT_TRUE(Geometry::arc_segment_bounds(p1, p2, NaN).is_empty());
    ASSERT_TRUE(Geometry::arc_segment_bounds(p1, p2, Inf).is_empty());
    ASSERT_TRUE(Geometry::arc_segment_bounds(p1, p2, ninf).is_empty());
    ASSERT_TRUE(Geometry::arc_segment_bounds(Point2D{Inf, 0.0}, p2, 1.0).is_empty());
    ASSERT_TRUE(Geometry::arc_segment_bounds(p1, Point2D{ninf, 0.0}, 1.0).is_empty());
    ASSERT_TRUE(Geometry::arc_segment_bounds(p1, Point2D{dmax, 0.0}, 1.0).is_empty());
    ASSERT_TRUE(Geometry::arc_segment_bounds(p1, p2, 1e300).is_empty());
    ASSERT_TRUE(Geometry::arc_segment_bounds(Point2D{1.0e308, 0.0}, Point2D{-1.0e308, 0.0}, 1.0).is_empty());

    const Bounds2D straight = Geometry::arc_segment_bounds(p1, p2, 0.0);
    ASSERT_FALSE(straight.is_empty());
    ASSERT_NEAR(straight.min_pt.x, 0.0, 0.0);
    ASSERT_NEAR(straight.max_pt.x, 2.0, 0.0);
    ASSERT_NEAR(straight.min_pt.y, 0.0, 0.0);
    ASSERT_NEAR(straight.max_pt.y, 0.0, 0.0);

    const Bounds2D short_deg = Geometry::arc_segment_bounds(Point2D{0.0, 0.0}, Point2D{1e-6, 0.0}, 3.0);
    ASSERT_FALSE(short_deg.is_empty());
    ASSERT_NEAR(short_deg.min_pt.x, 0.0, 0.0);
    ASSERT_NEAR(short_deg.max_pt.x, 1e-6, 0.0);
    ASSERT_NEAR(short_deg.min_pt.y, 0.0, 0.0);
    ASSERT_NEAR(short_deg.max_pt.y, 0.0, 0.0);

    const Bounds2D semi = Geometry::arc_segment_bounds(p1, p2, 1.0);
    ASSERT_FALSE(semi.is_empty());
    ASSERT_NEAR(semi.min_pt.x, 0.0, 0.0);
    ASSERT_NEAR(semi.min_pt.y, -1.0, 0.0);
    ASSERT_NEAR(semi.max_pt.x, 2.0, 0.0);
    ASSERT_NEAR(semi.max_pt.y, 0.0, 0.0);
    return true;
}

// Failure leaves out_i1 and out_i2 unchanged and sets out_count to 0.
// Aliased out-parameters fail closed. The GEOMETRIC_EPS reach window stays.
TEST_CASE(IntersectLineCircle_PreserveOutputsAliasAndReach) {
    const double dmax = std::numeric_limits<double>::max();
    Point2D i1{7.0, 7.0};
    Point2D i2{8.0, 8.0};
    int count = 9;
    ASSERT_FALSE(Geometry::intersect_line_circle(Point2D{-dmax, 0.0}, Point2D{dmax, 0.0},
                                                 Point2D{0.0, 0.0}, 1.0, i1, i2, count));
    ASSERT_EQ(count, 0);
    ASSERT_TRUE(i1.exact_equal(Point2D{7.0, 7.0}));
    ASSERT_TRUE(i2.exact_equal(Point2D{8.0, 8.0}));

    i1 = Point2D{7.0, 7.0};
    i2 = Point2D{8.0, 8.0};
    count = 9;
    ASSERT_FALSE(Geometry::intersect_line_circle(Point2D{NaN, 0.0}, Point2D{2.0, 0.0},
                                                 Point2D{0.0, 0.0}, 1.0, i1, i2, count));
    ASSERT_EQ(count, 0);
    ASSERT_TRUE(i1.exact_equal(Point2D{7.0, 7.0}));
    ASSERT_TRUE(i2.exact_equal(Point2D{8.0, 8.0}));

    Point2D both{7.0, 7.0};
    count = 9;
    ASSERT_FALSE(Geometry::intersect_line_circle(Point2D{-2.0, 0.0}, Point2D{2.0, 0.0},
                                                 Point2D{0.0, 0.0}, 1.0, both, both, count));
    ASSERT_EQ(count, 0);
    ASSERT_TRUE(both.exact_equal(Point2D{7.0, 7.0}));

    i1 = Point2D{7.0, 7.0};
    i2 = Point2D{8.0, 8.0};
    count = 9;
    ASSERT_TRUE(Geometry::intersect_line_circle(Point2D{-2.0, 0.0}, Point2D{2.0, 0.0},
                                                Point2D{0.0, 0.0}, 1.0, i1, i2, count));
    ASSERT_EQ(count, 2);
    ASSERT_NEAR(i1.x, -1.0, 0.0);
    ASSERT_NEAR(i1.y, 0.0, 0.0);
    ASSERT_NEAR(i2.x, 1.0, 0.0);
    ASSERT_NEAR(i2.y, 0.0, 0.0);

    const double eps = policy::GEOMETRIC_EPS;
    ASSERT_TRUE(Geometry::intersect_line_circle(Point2D{-5.0, 1.0 + 0.5 * eps}, Point2D{5.0, 1.0 + 0.5 * eps},
                                                Point2D{0.0, 0.0}, 1.0, i1, i2, count));
    ASSERT_EQ(count, 1);
    ASSERT_TRUE(Geometry::intersect_line_circle(Point2D{-5.0, 1.0 + eps}, Point2D{5.0, 1.0 + eps},
                                                Point2D{0.0, 0.0}, 1.0, i1, i2, count));
    ASSERT_EQ(count, 1);
    ASSERT_FALSE(Geometry::intersect_line_circle(Point2D{-5.0, 1.0 + 2.0 * eps}, Point2D{5.0, 1.0 + 2.0 * eps},
                                                 Point2D{0.0, 0.0}, 1.0, i1, i2, count));
    ASSERT_EQ(count, 0);
    return true;
}

TEST_CASE(IntersectCircleCircle_AliasRejected) {
    Point2D both{7.0, 7.0};
    int count = 9;
    ASSERT_FALSE(Geometry::intersect_circle_circle(Point2D{0.0, 0.0}, 1.0, Point2D{1.0, 0.0}, 1.0,
                                                   both, both, count));
    ASSERT_EQ(count, 0);
    ASSERT_TRUE(both.exact_equal(Point2D{7.0, 7.0}));

    Point2D i1{7.0, 7.0};
    Point2D i2{8.0, 8.0};
    count = 9;
    ASSERT_TRUE(Geometry::intersect_circle_circle(Point2D{0.0, 0.0}, 1.0, Point2D{1.0, 0.0}, 1.0,
                                                  i1, i2, count));
    ASSERT_EQ(count, 2);
    ASSERT_NEAR(i1.x, 0.5, 1e-12);
    ASSERT_NEAR(i1.y, 0.8660254037844386, 1e-12);
    ASSERT_NEAR(i2.x, 0.5, 1e-12);
    ASSERT_NEAR(i2.y, -0.8660254037844386, 1e-12);

    const double eps = policy::GEOMETRIC_EPS;
    ASSERT_TRUE(Geometry::intersect_circle_circle(Point2D{0.0, 0.0}, 1.0, Point2D{2.0 + 0.5 * eps, 0.0}, 1.0,
                                                  i1, i2, count));
    ASSERT_EQ(count, 1);
    ASSERT_TRUE(Geometry::intersect_circle_circle(Point2D{0.0, 0.0}, 1.0, Point2D{2.0 + eps, 0.0}, 1.0,
                                                  i1, i2, count));
    ASSERT_EQ(count, 1);
    ASSERT_FALSE(Geometry::intersect_circle_circle(Point2D{0.0, 0.0}, 1.0, Point2D{2.0 + 2.0 * eps, 0.0}, 1.0,
                                                   i1, i2, count));
    ASSERT_EQ(count, 0);
    ASSERT_TRUE(Geometry::intersect_circle_circle(Point2D{0.0, 0.0}, 5.0, Point2D{4.0 - 0.5 * eps, 0.0}, 1.0,
                                                  i1, i2, count));
    ASSERT_EQ(count, 1);
    ASSERT_TRUE(Geometry::intersect_circle_circle(Point2D{0.0, 0.0}, 5.0, Point2D{4.0 - eps, 0.0}, 1.0,
                                                  i1, i2, count));
    ASSERT_EQ(count, 1);
    ASSERT_FALSE(Geometry::intersect_circle_circle(Point2D{0.0, 0.0}, 5.0, Point2D{4.0 - 2.0 * eps, 0.0}, 1.0,
                                                   i1, i2, count));
    ASSERT_EQ(count, 0);
    return true;
}

TEST_CASE(IntersectLineArc_AliasRejected) {
    Point2D both{7.0, 7.0};
    int count = 9;
    ASSERT_FALSE(Geometry::intersect_line_arc(Point2D{-2.0, -0.5}, Point2D{2.0, -0.5},
                                              Point2D{0.0, 0.0}, 1.0, PI / 2.0, 0.0,
                                              both, both, count));
    ASSERT_EQ(count, 0);
    ASSERT_TRUE(both.exact_equal(Point2D{7.0, 7.0}));

    Point2D i1{7.0, 7.0};
    Point2D i2{8.0, 8.0};
    count = 9;
    ASSERT_TRUE(Geometry::intersect_line_arc(Point2D{-2.0, -0.5}, Point2D{2.0, -0.5},
                                             Point2D{0.0, 0.0}, 1.0, PI / 2.0, 0.0,
                                             i1, i2, count));
    ASSERT_EQ(count, 2);
    ASSERT_NEAR(i1.x, -0.8660254037844386, 1e-12);
    ASSERT_NEAR(i1.y, -0.5, 1e-12);
    ASSERT_NEAR(i2.x, 0.8660254037844386, 1e-12);
    ASSERT_NEAR(i2.y, -0.5, 1e-12);
    return true;
}

// Inf and -Inf inputs return false and leave the seeded out-parameters.
TEST_CASE(IntersectLineCircle_InfReturnsFalse) {
    const double ninf = -Inf;
    Point2D i1{7.0, 7.0};
    Point2D i2{8.0, 8.0};
    int count = 9;
    ASSERT_FALSE(Geometry::intersect_line_circle(Point2D{Inf, 0.0}, Point2D{2.0, 0.0},
                                                 Point2D{0.0, 0.0}, 1.0, i1, i2, count));
    ASSERT_EQ(count, 0);
    ASSERT_TRUE(i1.exact_equal(Point2D{7.0, 7.0}));
    ASSERT_TRUE(i2.exact_equal(Point2D{8.0, 8.0}));

    i1 = Point2D{7.0, 7.0};
    i2 = Point2D{8.0, 8.0};
    count = 9;
    ASSERT_FALSE(Geometry::intersect_line_circle(Point2D{-2.0, 0.0}, Point2D{ninf, 0.0},
                                                 Point2D{0.0, 0.0}, 1.0, i1, i2, count));
    ASSERT_EQ(count, 0);
    ASSERT_TRUE(i1.exact_equal(Point2D{7.0, 7.0}));
    ASSERT_TRUE(i2.exact_equal(Point2D{8.0, 8.0}));

    i1 = Point2D{7.0, 7.0};
    i2 = Point2D{8.0, 8.0};
    count = 9;
    ASSERT_FALSE(Geometry::intersect_line_circle(Point2D{-2.0, 0.0}, Point2D{2.0, 0.0},
                                                 Point2D{Inf, 0.0}, 1.0, i1, i2, count));
    ASSERT_EQ(count, 0);
    ASSERT_TRUE(i1.exact_equal(Point2D{7.0, 7.0}));
    ASSERT_TRUE(i2.exact_equal(Point2D{8.0, 8.0}));

    i1 = Point2D{7.0, 7.0};
    i2 = Point2D{8.0, 8.0};
    count = 9;
    ASSERT_FALSE(Geometry::intersect_line_circle(Point2D{-2.0, 0.0}, Point2D{2.0, 0.0},
                                                 Point2D{0.0, 0.0}, Inf, i1, i2, count));
    ASSERT_EQ(count, 0);
    ASSERT_TRUE(i1.exact_equal(Point2D{7.0, 7.0}));
    ASSERT_TRUE(i2.exact_equal(Point2D{8.0, 8.0}));

    i1 = Point2D{7.0, 7.0};
    i2 = Point2D{8.0, 8.0};
    count = 9;
    ASSERT_TRUE(Geometry::intersect_line_circle(Point2D{-2.0, 0.0}, Point2D{2.0, 0.0},
                                                Point2D{0.0, 0.0}, 1.0, i1, i2, count));
    ASSERT_EQ(count, 2);
    ASSERT_NEAR(i1.x, -1.0, 0.0);
    ASSERT_NEAR(i1.y, 0.0, 0.0);
    ASSERT_NEAR(i2.x, 1.0, 0.0);
    ASSERT_NEAR(i2.y, 0.0, 0.0);
    return true;
}

// Inf inputs, DBL_MAX overflow and NaN leave the seeded out-parameters.
TEST_CASE(IntersectCircleCircle_InfAndPreserveOutputs) {
    const double dmax = std::numeric_limits<double>::max();
    const double ninf = -Inf;
    Point2D i1{7.0, 7.0};
    Point2D i2{8.0, 8.0};
    int count = 9;
    ASSERT_FALSE(Geometry::intersect_circle_circle(Point2D{Inf, 0.0}, 1.0,
                                                   Point2D{1.0, 0.0}, 1.0, i1, i2, count));
    ASSERT_EQ(count, 0);
    ASSERT_TRUE(i1.exact_equal(Point2D{7.0, 7.0}));
    ASSERT_TRUE(i2.exact_equal(Point2D{8.0, 8.0}));

    i1 = Point2D{7.0, 7.0};
    i2 = Point2D{8.0, 8.0};
    count = 9;
    ASSERT_FALSE(Geometry::intersect_circle_circle(Point2D{0.0, 0.0}, 1.0,
                                                   Point2D{ninf, 0.0}, 1.0, i1, i2, count));
    ASSERT_EQ(count, 0);
    ASSERT_TRUE(i1.exact_equal(Point2D{7.0, 7.0}));
    ASSERT_TRUE(i2.exact_equal(Point2D{8.0, 8.0}));

    i1 = Point2D{7.0, 7.0};
    i2 = Point2D{8.0, 8.0};
    count = 9;
    ASSERT_FALSE(Geometry::intersect_circle_circle(Point2D{0.0, 0.0}, Inf,
                                                   Point2D{1.0, 0.0}, 1.0, i1, i2, count));
    ASSERT_EQ(count, 0);
    ASSERT_TRUE(i1.exact_equal(Point2D{7.0, 7.0}));
    ASSERT_TRUE(i2.exact_equal(Point2D{8.0, 8.0}));

    i1 = Point2D{7.0, 7.0};
    i2 = Point2D{8.0, 8.0};
    count = 9;
    ASSERT_FALSE(Geometry::intersect_circle_circle(Point2D{0.0, 0.0}, dmax,
                                                   Point2D{1.0, 0.0}, dmax, i1, i2, count));
    ASSERT_EQ(count, 0);
    ASSERT_TRUE(i1.exact_equal(Point2D{7.0, 7.0}));
    ASSERT_TRUE(i2.exact_equal(Point2D{8.0, 8.0}));

    i1 = Point2D{7.0, 7.0};
    i2 = Point2D{8.0, 8.0};
    count = 9;
    ASSERT_FALSE(Geometry::intersect_circle_circle(Point2D{NaN, 0.0}, 1.0,
                                                   Point2D{1.0, 0.0}, 1.0, i1, i2, count));
    ASSERT_EQ(count, 0);
    ASSERT_TRUE(i1.exact_equal(Point2D{7.0, 7.0}));
    ASSERT_TRUE(i2.exact_equal(Point2D{8.0, 8.0}));

    i1 = Point2D{7.0, 7.0};
    i2 = Point2D{8.0, 8.0};
    count = 9;
    ASSERT_TRUE(Geometry::intersect_circle_circle(Point2D{0.0, 0.0}, 1.0,
                                                  Point2D{1.0, 0.0}, 1.0, i1, i2, count));
    ASSERT_EQ(count, 2);
    ASSERT_NEAR(i1.x, 0.5, 1e-12);
    ASSERT_NEAR(i1.y, 0.8660254037844386, 1e-12);
    ASSERT_NEAR(i2.x, 0.5, 1e-12);
    ASSERT_NEAR(i2.y, -0.8660254037844386, 1e-12);
    return true;
}

// NaN, Inf, DBL_MAX and 1e300 inputs return false and leave the seeds.
TEST_CASE(IntersectLineArc_NonFiniteOverflowAndPreserve) {
    const double ninf = -Inf;
    const double dmax = std::numeric_limits<double>::max();
    Point2D i1{7.0, 7.0};
    Point2D i2{8.0, 8.0};
    int count = 9;
    ASSERT_FALSE(Geometry::intersect_line_arc(Point2D{NaN, -0.5}, Point2D{2.0, -0.5},
                                              Point2D{0.0, 0.0}, 1.0, PI / 2.0, 0.0,
                                              i1, i2, count));
    ASSERT_EQ(count, 0);
    ASSERT_TRUE(i1.exact_equal(Point2D{7.0, 7.0}));
    ASSERT_TRUE(i2.exact_equal(Point2D{8.0, 8.0}));

    i1 = Point2D{7.0, 7.0};
    i2 = Point2D{8.0, 8.0};
    count = 9;
    ASSERT_FALSE(Geometry::intersect_line_arc(Point2D{-2.0, -0.5}, Point2D{2.0, -0.5},
                                              Point2D{NaN, 0.0}, 1.0, PI / 2.0, 0.0,
                                              i1, i2, count));
    ASSERT_EQ(count, 0);
    ASSERT_TRUE(i1.exact_equal(Point2D{7.0, 7.0}));
    ASSERT_TRUE(i2.exact_equal(Point2D{8.0, 8.0}));

    i1 = Point2D{7.0, 7.0};
    i2 = Point2D{8.0, 8.0};
    count = 9;
    ASSERT_FALSE(Geometry::intersect_line_arc(Point2D{Inf, -0.5}, Point2D{2.0, -0.5},
                                              Point2D{0.0, 0.0}, 1.0, PI / 2.0, 0.0,
                                              i1, i2, count));
    ASSERT_EQ(count, 0);
    ASSERT_TRUE(i1.exact_equal(Point2D{7.0, 7.0}));
    ASSERT_TRUE(i2.exact_equal(Point2D{8.0, 8.0}));

    i1 = Point2D{7.0, 7.0};
    i2 = Point2D{8.0, 8.0};
    count = 9;
    ASSERT_FALSE(Geometry::intersect_line_arc(Point2D{-2.0, -0.5}, Point2D{ninf, -0.5},
                                              Point2D{0.0, 0.0}, 1.0, PI / 2.0, 0.0,
                                              i1, i2, count));
    ASSERT_EQ(count, 0);
    ASSERT_TRUE(i1.exact_equal(Point2D{7.0, 7.0}));
    ASSERT_TRUE(i2.exact_equal(Point2D{8.0, 8.0}));

    i1 = Point2D{7.0, 7.0};
    i2 = Point2D{8.0, 8.0};
    count = 9;
    ASSERT_FALSE(Geometry::intersect_line_arc(Point2D{-2.0, -0.5}, Point2D{2.0, -0.5},
                                              Point2D{0.0, 0.0}, Inf, PI / 2.0, 0.0,
                                              i1, i2, count));
    ASSERT_EQ(count, 0);
    ASSERT_TRUE(i1.exact_equal(Point2D{7.0, 7.0}));
    ASSERT_TRUE(i2.exact_equal(Point2D{8.0, 8.0}));

    i1 = Point2D{7.0, 7.0};
    i2 = Point2D{8.0, 8.0};
    count = 9;
    ASSERT_FALSE(Geometry::intersect_line_arc(Point2D{-dmax, -0.5}, Point2D{dmax, -0.5},
                                              Point2D{0.0, 0.0}, 1.0, PI / 2.0, 0.0,
                                              i1, i2, count));
    ASSERT_EQ(count, 0);
    ASSERT_TRUE(i1.exact_equal(Point2D{7.0, 7.0}));
    ASSERT_TRUE(i2.exact_equal(Point2D{8.0, 8.0}));

    i1 = Point2D{7.0, 7.0};
    i2 = Point2D{8.0, 8.0};
    count = 9;
    ASSERT_FALSE(Geometry::intersect_line_arc(Point2D{-2.0, -0.5}, Point2D{2.0, -0.5},
                                              Point2D{0.0, 0.0}, 1e300, PI / 2.0, 0.0,
                                              i1, i2, count));
    ASSERT_EQ(count, 0);
    ASSERT_TRUE(i1.exact_equal(Point2D{7.0, 7.0}));
    ASSERT_TRUE(i2.exact_equal(Point2D{8.0, 8.0}));

    i1 = Point2D{7.0, 7.0};
    i2 = Point2D{8.0, 8.0};
    count = 9;
    ASSERT_TRUE(Geometry::intersect_line_arc(Point2D{-2.0, -0.5}, Point2D{2.0, -0.5},
                                             Point2D{0.0, 0.0}, 1.0, PI / 2.0, 0.0,
                                             i1, i2, count));
    ASSERT_EQ(count, 2);
    ASSERT_NEAR(i1.x, -0.8660254037844386, 1e-12);
    ASSERT_NEAR(i1.y, -0.5, 1e-12);
    ASSERT_NEAR(i2.x, 0.8660254037844386, 1e-12);
    ASSERT_NEAR(i2.y, -0.5, 1e-12);
    return true;
}
