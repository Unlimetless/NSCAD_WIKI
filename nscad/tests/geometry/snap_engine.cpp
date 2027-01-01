// NSCAD 2D CAD Kernel - SnapEngine Unit Tests
#include "test_framework.h"
#include "kernel.h"
#include <algorithm>
#include <cmath>
#include <limits>

using namespace nscad::kernel;

TEST_CASE(SnapEngine_EndpointOnLine) {
    CadEntity line;
    line.id = 1;
    line.become(EntityType::Line);
    line.start_pt() = {0.0, 0.0};
    line.end_pt() = {100.0, 0.0};

    const CadEntity* candidates[] = {&line};
    SnapEngine engine(SNAP_ENDPOINT, 5.0);

    // Cursor at (1.0, 2.0) -> distance to (0,0) is sqrt(5) ~ 2.236 <= 5.0
    Point2D cursor(1.0, 2.0);
    SnapResult res = engine.snap(cursor, candidates);

    ASSERT_TRUE(res.snapped);
    ASSERT_EQ(res.mode, SnapMode::Endpoint);
    ASSERT_EQ(res.entity_id, 1ULL);
    ASSERT_NEAR(res.point.x, 0.0, 1e-9);
    ASSERT_NEAR(res.point.y, 0.0, 1e-9);

    // Cursor far away (1.0, 10.0) -> distance > 5.0 -> no snap
    Point2D far_cursor(1.0, 10.0);
    SnapResult far_res = engine.snap(far_cursor, candidates);
    ASSERT_FALSE(far_res.snapped);
    return true;
}

TEST_CASE(SnapEngine_MidpointOnLine) {
    CadEntity line;
    line.id = 2;
    line.become(EntityType::Line);
    line.start_pt() = {0.0, 0.0};
    line.end_pt() = {100.0, 0.0};

    const CadEntity* candidates[] = {&line};
    SnapEngine engine(SNAP_MIDPOINT, 5.0);

    // Midpoint is at (50.0, 0.0). Cursor at (51.0, 1.0)
    Point2D cursor(51.0, 1.0);
    SnapResult res = engine.snap(cursor, candidates);

    ASSERT_TRUE(res.snapped);
    ASSERT_EQ(res.mode, SnapMode::Midpoint);
    ASSERT_EQ(res.entity_id, 2ULL);
    ASSERT_NEAR(res.point.x, 50.0, 1e-9);
    ASSERT_NEAR(res.point.y, 0.0, 1e-9);
    return true;
}

TEST_CASE(SnapEngine_CenterOnCircleAndArc) {
    CadEntity circle;
    circle.id = 3;
    circle.become(EntityType::Circle);
    circle.center_pt() = {25.0, 30.0};
    circle.radius() = 10.0;

    const CadEntity* candidates[] = {&circle};
    SnapEngine engine(SNAP_CENTER, 3.0);

    // Cursor at (26.0, 31.0) -> distance sqrt(2) ~ 1.414 <= 3.0
    Point2D cursor(26.0, 31.0);
    SnapResult res = engine.snap(cursor, candidates);

    ASSERT_TRUE(res.snapped);
    ASSERT_EQ(res.mode, SnapMode::Center);
    ASSERT_EQ(res.entity_id, 3ULL);
    ASSERT_NEAR(res.point.x, 25.0, 1e-9);
    ASSERT_NEAR(res.point.y, 30.0, 1e-9);
    return true;
}

TEST_CASE(SnapEngine_IntersectionTwoLines) {
    CadEntity l1;
    l1.id = 10;
    l1.become(EntityType::Line);
    l1.start_pt() = {0.0, 5.0};
    l1.end_pt() = {10.0, 5.0}; // Horizontal line y=5

    CadEntity l2;
    l2.id = 20;
    l2.become(EntityType::Line);
    l2.start_pt() = {5.0, 0.0};
    l2.end_pt() = {5.0, 10.0}; // Vertical line x=5

    // Crossing intersection is at (5.0, 5.0)
    const CadEntity* candidates[] = {&l1, &l2};
    SnapEngine engine(SNAP_INTERSECTION, 2.0);

    Point2D cursor(5.5, 5.5);
    SnapResult res = engine.snap(cursor, candidates);

    ASSERT_TRUE(res.snapped);
    ASSERT_EQ(res.mode, SnapMode::Intersection);
    ASSERT_NEAR(res.point.x, 5.0, 1e-9);
    ASSERT_NEAR(res.point.y, 5.0, 1e-9);
    return true;
}

TEST_CASE(SnapEngine_PerpendicularFoot) {
    CadEntity line;
    line.id = 5;
    line.become(EntityType::Line);
    line.start_pt() = {0.0, 0.0};
    line.end_pt() = {20.0, 0.0}; // Along X-axis

    const CadEntity* candidates[] = {&line};
    SnapEngine engine(SNAP_PERPENDICULAR, 10.0);

    // Cursor at (8.0, 6.0) -> perpendicular foot on line is (8.0, 0.0)
    Point2D cursor(8.0, 6.0);
    SnapResult res = engine.snap(cursor, candidates);

    ASSERT_TRUE(res.snapped);
    ASSERT_EQ(res.mode, SnapMode::Perpendicular);
    ASSERT_NEAR(res.point.x, 8.0, 1e-9);
    ASSERT_NEAR(res.point.y, 0.0, 1e-9);
    return true;
}

TEST_CASE(SnapEngine_DatabaseIntegrationAndModePriority) {
    CadDatabase db;
    // Line from (0,0) to (10,0). Endpoint=(0,0), Midpoint=(5,0)
    db.add_line(Point2D(0.0, 0.0), Point2D(10.0, 0.0));

    SnapEngine engine(SNAP_ALL, 4.0);

    // Cursor at (4.8, 0.5) is much closer to midpoint (5,0) than endpoint (0,0)
    Point2D cursor(4.8, 0.5);
    SnapResult res = engine.snap(cursor, db);

    ASSERT_TRUE(res.snapped);
    ASSERT_EQ(res.mode, SnapMode::Midpoint);
    ASSERT_NEAR(res.point.x, 5.0, 1e-9);
    ASSERT_NEAR(res.point.y, 0.0, 1e-9);

    // Cursor at (0.5, 0.5) is closer to endpoint (0,0)
    Point2D cursor2(0.5, 0.5);
    SnapResult res2 = engine.snap(cursor2, db);
    ASSERT_TRUE(res2.snapped);
    ASSERT_EQ(res2.mode, SnapMode::Endpoint);
    ASSERT_NEAR(res2.point.x, 0.0, 1e-9);
    ASSERT_NEAR(res2.point.y, 0.0, 1e-9);
    return true;
}

TEST_CASE(SnapEngine_PolylineEndpointOnVertex) {
    CadEntity poly;
    poly.id = 10;
    poly.become(EntityType::Polyline);
    poly.points() = {{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}};
    poly.is_closed() = false;
    const CadEntity* candidates[] = {&poly};
    SnapEngine engine(SNAP_ENDPOINT, 2.0);
    SnapResult res = engine.snap({9.5, 0.2}, candidates);
    ASSERT_TRUE(res.snapped);
    ASSERT_EQ(res.mode, SnapMode::Endpoint);
    ASSERT_NEAR(res.point.x, 10.0, 1e-9);
    ASSERT_NEAR(res.point.y, 0.0, 1e-9);
    return true;
}

TEST_CASE(SnapEngine_PolylineMidpointOnSegment) {
    CadEntity poly;
    poly.id = 11;
    poly.become(EntityType::Polyline);
    poly.points() = {{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}};
    poly.is_closed() = false;
    const CadEntity* candidates[] = {&poly};
    SnapEngine engine(SNAP_MIDPOINT, 2.0);
    SnapResult res = engine.snap({5.2, 0.3}, candidates);
    ASSERT_TRUE(res.snapped);
    ASSERT_EQ(res.mode, SnapMode::Midpoint);
    ASSERT_NEAR(res.point.x, 5.0, 1e-9);
    ASSERT_NEAR(res.point.y, 0.0, 1e-9);
    return true;
}

TEST_CASE(SnapEngine_PolylineClosedWraparound) {
    CadEntity poly;
    poly.id = 12;
    poly.become(EntityType::Polyline);
    poly.points() = {{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}};
    poly.is_closed() = true;
    const CadEntity* candidates[] = {&poly};
    SnapEngine engine(SNAP_MIDPOINT, 2.0);
    // Closing segment is from (0,10) to (0,0) -> midpoint is (0,5)
    SnapResult res = engine.snap({0.2, 5.1}, candidates);
    ASSERT_TRUE(res.snapped);
    ASSERT_EQ(res.mode, SnapMode::Midpoint);
    ASSERT_NEAR(res.point.x, 0.0, 1e-9);
    ASSERT_NEAR(res.point.y, 5.0, 1e-9);
    return true;
}

TEST_CASE(SnapEngine_ContractMatrixSupports) {
    // Line
    static_assert(snap_supports(EntityType::Line, SnapMode::Endpoint));
    static_assert(snap_supports(EntityType::Line, SnapMode::Midpoint));
    static_assert(snap_supports(EntityType::Line, SnapMode::Perpendicular));
    static_assert(snap_supports(EntityType::Line, SnapMode::Nearest));
    static_assert(!snap_supports(EntityType::Line, SnapMode::Center));
    static_assert(!snap_supports(EntityType::Line, SnapMode::None));

    // Polyline
    static_assert(snap_supports(EntityType::Polyline, SnapMode::Endpoint));
    static_assert(snap_supports(EntityType::Polyline, SnapMode::Midpoint));
    static_assert(snap_supports(EntityType::Polyline, SnapMode::Perpendicular));
    static_assert(snap_supports(EntityType::Polyline, SnapMode::Nearest));
    static_assert(!snap_supports(EntityType::Polyline, SnapMode::Center));

    // Arc
    static_assert(snap_supports(EntityType::Arc, SnapMode::Endpoint));
    static_assert(snap_supports(EntityType::Arc, SnapMode::Midpoint));
    static_assert(snap_supports(EntityType::Arc, SnapMode::Center));
    static_assert(snap_supports(EntityType::Arc, SnapMode::Nearest));
    static_assert(snap_supports(EntityType::Arc, SnapMode::Tangent));
    static_assert(!snap_supports(EntityType::Arc, SnapMode::Perpendicular));

    // Circle
    static_assert(snap_supports(EntityType::Circle, SnapMode::Center));
    static_assert(snap_supports(EntityType::Circle, SnapMode::Nearest));
    static_assert(snap_supports(EntityType::Circle, SnapMode::Tangent));
    static_assert(!snap_supports(EntityType::Circle, SnapMode::Endpoint));
    static_assert(!snap_supports(EntityType::Line, SnapMode::Tangent));
    static_assert(!snap_supports(EntityType::Circle, SnapMode::Midpoint));

    // Unsupported entities
    static_assert(snap_supports(EntityType::Ellipse, SnapMode::Endpoint));
    static_assert(snap_supports(EntityType::Ellipse, SnapMode::Midpoint));
    static_assert(snap_supports(EntityType::Ellipse, SnapMode::Center));
    static_assert(snap_supports(EntityType::Ellipse, SnapMode::Nearest));
    static_assert(snap_supports(EntityType::Ellipse, SnapMode::Grip));
    static_assert(!snap_supports(EntityType::Ellipse, SnapMode::Intersection));
    static_assert(!snap_supports(EntityType::Ellipse, SnapMode::Tangent));
    static_assert(!snap_supports(EntityType::Ellipse, SnapMode::Perpendicular));

    static_assert(!snap_supports(EntityType::Text, SnapMode::Endpoint));
    static_assert(!snap_supports(EntityType::Dimension, SnapMode::Nearest));
    static_assert(!snap_supports(EntityType::Insert, SnapMode::Center));

    // SnapEngine static member wrapper
    ASSERT_TRUE(SnapEngine::supports(EntityType::Line, SnapMode::Endpoint));
    ASSERT_FALSE(SnapEngine::supports(EntityType::Circle, SnapMode::Endpoint));
    return true;
}

TEST_CASE(SnapEngine_PolylineBulgeMidpoint) {
    CadEntity poly;
    poly.id = 50;
    poly.become(EntityType::Polyline);
    poly.points() = {{0.0, 0.0}, {2.0, 0.0}};
    // CCW semicircle from (0, 0) to (2, 0): it runs below the
    // chord, so the arc apex is (1, -1). The snap used to give (1, 1).
    poly.bulges() = {1.0};

    const CadEntity* candidates[] = {&poly};
    SnapEngine engine(SNAP_MIDPOINT, 0.5);

    // Cursor near arc apex (1.1, -1.1)
    Point2D cursor(1.1, -1.1);
    SnapResult res = engine.snap(cursor, candidates);

    ASSERT_TRUE(res.snapped);
    ASSERT_EQ(res.mode, SnapMode::Midpoint);
    ASSERT_NEAR(res.point.x, 1.0, 1e-6);
    ASSERT_NEAR(res.point.y, -1.0, 1e-6);
    return true;
}

TEST_CASE(SnapEngine_IntersectionLineCircle) {
    CadEntity line;
    line.id = 51;
    line.become(EntityType::Line);
    line.start_pt() = {0.0, 0.0};
    line.end_pt() = {10.0, 0.0};

    CadEntity circle;
    circle.id = 52;
    circle.become(EntityType::Circle);
    circle.center_pt() = {5.0, 0.0};
    circle.radius() = 3.0; // intersects line at (2, 0) and (8, 0)

    const CadEntity* candidates[] = {&line, &circle};
    SnapEngine engine(SNAP_INTERSECTION, 1.0);

    Point2D cursor(2.2, 0.1);
    SnapResult res = engine.snap(cursor, candidates);

    ASSERT_TRUE(res.snapped);
    ASSERT_EQ(res.mode, SnapMode::Intersection);
    ASSERT_NEAR(res.point.x, 2.0, 1e-6);
    ASSERT_NEAR(res.point.y, 0.0, 1e-6);
    return true;
}

TEST_CASE(SnapEngine_IntersectionCircleCircle) {
    CadEntity c1;
    c1.id = 53;
    c1.become(EntityType::Circle);
    c1.center_pt() = {0.0, 0.0};
    c1.radius() = 5.0;

    CadEntity c2;
    c2.id = 54;
    c2.become(EntityType::Circle);
    c2.center_pt() = {6.0, 0.0};
    c2.radius() = 5.0; // intersects at (3, 4) and (3, -4)

    const CadEntity* candidates[] = {&c1, &c2};
    SnapEngine engine(SNAP_INTERSECTION, 1.0);

    Point2D cursor(3.1, 4.1);
    SnapResult res = engine.snap(cursor, candidates);

    ASSERT_TRUE(res.snapped);
    ASSERT_EQ(res.mode, SnapMode::Intersection);
    ASSERT_NEAR(res.point.x, 3.0, 1e-6);
    ASSERT_NEAR(res.point.y, 4.0, 1e-6);
    return true;
}

TEST_CASE(Snap_OrthoLocksToNearerAxis) {
    const Point2D base{0.0, 0.0};
    const Point2D horizontal = snap_ortho(base, {8.0, 3.0});
    ASSERT_NEAR(horizontal.x, 8.0, 1e-9);
    ASSERT_NEAR(horizontal.y, 0.0, 1e-9);
    const Point2D vertical = snap_ortho(base, {2.0, 9.0});
    ASSERT_NEAR(vertical.x, 0.0, 1e-9);
    ASSERT_NEAR(vertical.y, 9.0, 1e-9);
    const Point2D tie = snap_ortho(base, {3.0, 3.0});
    ASSERT_NEAR(tie.x, 3.0, 1e-9);
    ASSERT_NEAR(tie.y, 0.0, 1e-9);
    return true;
}

TEST_CASE(Snap_PolarUsesCallerIncrement) {
    const double step = 15.0 * PI / 180.0;
    const double aim = 20.0 * PI / 180.0;
    const Point2D cursor{10.0 * std::cos(aim), 10.0 * std::sin(aim)};
    const Point2D locked = snap_polar({0.0, 0.0}, cursor, step);
    const double expect = 15.0 * PI / 180.0;
    ASSERT_NEAR(locked.x, 10.0 * std::cos(expect), 1e-9);
    ASSERT_NEAR(locked.y, 10.0 * std::sin(expect), 1e-9);
    ASSERT_NEAR(locked.length(), 10.0, 1e-9);
    const Point2D untouched = snap_polar({0.0, 0.0}, cursor, 0.0);
    ASSERT_NEAR(untouched.x, cursor.x, 1e-12);
    ASSERT_NEAR(untouched.y, cursor.y, 1e-12);
    return true;
}

TEST_CASE(Snap_GridUsesCallerSpacing) {
    const Point2D locked = snap_grid({1.2, -1.6}, 1.0);
    ASSERT_NEAR(locked.x, 1.0, 1e-12);
    ASSERT_NEAR(locked.y, -2.0, 1e-12);
    const Point2D shifted = snap_grid({0.6, 1.4}, 1.0, {0.5, 0.5});
    ASSERT_NEAR(shifted.x, 0.5, 1e-12);
    ASSERT_NEAR(shifted.y, 1.5, 1e-12);
    const Point2D cursor{1.2, 3.4};
    const Point2D untouched = snap_grid(cursor, 0.0);
    ASSERT_NEAR(untouched.x, cursor.x, 1e-12);
    ASSERT_NEAR(untouched.y, cursor.y, 1e-12);
    return true;
}

TEST_CASE(SnapEngine_NearestCircleNearCenterHasNoCandidate) {
    // F23-3: the cursor-to-center distance is a DISTANCE, not an angle. The
    // threshold used to be policy::ANGLE_EPS (1e-9), so a cursor 1e-9 from
    // the center produced a nearest-on-circle candidate. The threshold is
    // now policy::GEOMETRIC_EPS (1 um).
    CadEntity circle;
    circle.id = 80;
    circle.become(EntityType::Circle);
    circle.center_pt() = {0.0, 0.0};
    circle.radius() = 5.0;

    const CadEntity* candidates[] = {&circle};
    SnapEngine engine(SNAP_NEAREST, 100.0);

    // Cursor 1e-9 from the center: no nearest-on-circle candidate, and the
    // returned point must not be NaN.
    const SnapResult res = engine.snap({1.0e-9, 0.0}, candidates);
    ASSERT_FALSE(res.snapped);
    ASSERT_TRUE(std::isfinite(res.point.x));
    ASSERT_TRUE(std::isfinite(res.point.y));

    // Same rule in the band between the old ANGLE_EPS (1e-9) and the new
    // GEOMETRIC_EPS (1 um) threshold: a cursor 0.5 um from the center is
    // inside the distance tolerance, so no nearest-on-circle candidate is
    // produced either.
    const SnapResult band = engine.snap({5.0e-7, 0.0}, candidates);
    ASSERT_FALSE(band.snapped);
    ASSERT_TRUE(std::isfinite(band.point.x));
    ASSERT_TRUE(std::isfinite(band.point.y));

    // Cursor 1e-3 from the center: the point on the circle is returned.
    const SnapResult near_res = engine.snap({1.0e-3, 0.0}, candidates);
    ASSERT_TRUE(near_res.snapped);
    ASSERT_EQ(near_res.mode, SnapMode::Nearest);
    ASSERT_NEAR(near_res.point.x, 5.0, 1e-9);
    ASSERT_NEAR(near_res.point.y, 0.0, 1e-9);
    return true;
}

TEST_CASE(SnapEngine_NearestArcNearCenterHasNoCandidate) {
    // Same F23-3 rule on the arc branch of SnapEngine::snap.
    CadEntity arc;
    arc.id = 81;
    arc.become(EntityType::Arc);
    arc.center_pt() = {0.0, 0.0};
    arc.radius() = 5.0;
    arc.start_angle() = 0.0;
    arc.end_angle() = PI * 0.5;

    const CadEntity* candidates[] = {&arc};
    SnapEngine engine(SNAP_NEAREST, 100.0);

    const SnapResult res = engine.snap({1.0e-9, 0.0}, candidates);
    ASSERT_FALSE(res.snapped);
    ASSERT_TRUE(std::isfinite(res.point.x));
    ASSERT_TRUE(std::isfinite(res.point.y));

    // The band between the old ANGLE_EPS (1e-9) and the new GEOMETRIC_EPS
    // (1 um) threshold behaves the same way.
    const SnapResult band = engine.snap({5.0e-7, 0.0}, candidates);
    ASSERT_FALSE(band.snapped);
    ASSERT_TRUE(std::isfinite(band.point.x));
    ASSERT_TRUE(std::isfinite(band.point.y));

    const SnapResult near_res = engine.snap({1.0e-3, 0.0}, candidates);
    ASSERT_TRUE(near_res.snapped);
    ASSERT_EQ(near_res.mode, SnapMode::Nearest);
    ASSERT_NEAR(near_res.point.x, 5.0, 1e-9);
    ASSERT_NEAR(near_res.point.y, 0.0, 1e-9);
    return true;
}

TEST_CASE(Snap_TangentOnArcNearCenterUsesAtCenterBranch) {
    // F23-3: snap_tangent used ANGLE_EPS (1e-9) as the cursor-to-center
    // distance threshold. A cursor 1e-9 from the center must now take the
    // same branch as a cursor exactly at the center (the arc start/end
    // point pair), instead of the tangent point pair.
    CadEntity arc;
    arc.id = 82;
    arc.become(EntityType::Arc);
    arc.center_pt() = {0.0, 0.0};
    arc.radius() = 5.0;
    arc.start_angle() = 0.0;
    arc.end_angle() = PI * 0.5;

    const SnapResult at_center = snap_tangent({10.0, 0.0}, {0.0, 0.0}, arc, 100.0);
    const SnapResult near_center = snap_tangent({10.0, 0.0}, {1.0e-9, 0.0}, arc, 100.0);

    // Both must agree: same snapped flag, same mode, same point.
    ASSERT_EQ(near_center.snapped, at_center.snapped);
    ASSERT_EQ(near_center.mode, at_center.mode);
    ASSERT_NEAR(near_center.point.x, at_center.point.x, 1e-12);
    ASSERT_NEAR(near_center.point.y, at_center.point.y, 1e-12);
    ASSERT_TRUE(std::isfinite(near_center.point.x));
    ASSERT_TRUE(std::isfinite(near_center.point.y));

    // Discriminating case in the band between the old ANGLE_EPS (1e-9) and
    // the new GEOMETRIC_EPS (1 um) threshold. The cursor is off-axis, so the
    // two branches give different gaps: the old branch used
    // |cursor_d - radius|, the at-center branch uses the distance to the
    // arc start/end point. With the tolerance set between the two gaps only
    // the at-center branch can succeed.
    const double d = 5.0e-7;
    const double q = d / std::sqrt(2.0);
    const Point2D band_cursor{q, q};
    const double gap_center = std::min(band_cursor.distance_to(Point2D{5.0, 0.0}),
                                       band_cursor.distance_to(Point2D{0.0, 5.0}));
    const double gap_radius = std::abs(d - 5.0);
    ASSERT_TRUE(gap_center > gap_radius);
    const double band_tol = (gap_center + gap_radius) * 0.5;
    const SnapResult band = snap_tangent({10.0, 0.0}, band_cursor, arc, band_tol);
    ASSERT_FALSE(band.snapped);
    ASSERT_TRUE(std::isfinite(band.point.x));
    ASSERT_TRUE(std::isfinite(band.point.y));
    return true;
}

TEST_CASE(Snap_TangentFromPointOntoCircle) {
    CadEntity circle;
    circle.id = 70;
    circle.become(EntityType::Circle);
    circle.center_pt() = {0.0, 0.0};
    circle.radius() = 5.0;

    const SnapResult hit = snap_tangent({10.0, 0.0}, {0.0, 5.0}, circle, 1.0);
    ASSERT_TRUE(hit.snapped);
    ASSERT_EQ(hit.mode, SnapMode::Tangent);
    ASSERT_EQ(hit.entity_id, 70ULL);
    ASSERT_NEAR(hit.point.x, 2.5, 1e-9);
    ASSERT_NEAR(hit.point.y, 5.0 * std::sin(PI / 3.0), 1e-9);

    const SnapResult inside = snap_tangent({1.0, 0.0}, {0.0, 5.0}, circle, 1.0);
    ASSERT_FALSE(inside.snapped);
    const SnapResult far = snap_tangent({10.0, 0.0}, {100.0, 100.0}, circle, 1.0);
    ASSERT_FALSE(far.snapped);

    CadEntity arc = circle;
    arc.become(EntityType::Arc);
    arc.start_angle() = 0.0;
    arc.end_angle() = PI * 0.5;
    const SnapResult on_arc = snap_tangent({10.0, 0.0}, {0.0, 5.0}, arc, 1.0);
    ASSERT_TRUE(on_arc.snapped);
    ASSERT_NEAR(on_arc.point.y, 5.0 * std::sin(PI / 3.0), 1e-9);

    CadEntity line;
    line.become(EntityType::Line);
    ASSERT_FALSE(snap_tangent({10.0, 0.0}, {0.0, 0.0}, line, 1.0).snapped);
    return true;
}

TEST_CASE(Snap_NearestOnALineAndOnTheNearerArcEnd) {
    CadEntity line;
    line.id = 1;
    line.become(EntityType::Line);
    line.start_pt() = {0.0, 0.0};
    line.end_pt() = {10.0, 0.0};
    const CadEntity* line_only[] = {&line};
    SnapEngine nearest(SNAP_NEAREST, 2.0);
    const SnapResult on_line = nearest.snap(Point2D{5.0, 1.0}, line_only);
    ASSERT_TRUE(on_line.snapped);
    ASSERT_EQ(on_line.mode, SnapMode::Nearest);
    ASSERT_NEAR(on_line.point.x, 5.0, 1e-9);
    ASSERT_NEAR(on_line.point.y, 0.0, 1e-9);

    CadEntity arc;
    arc.id = 2;
    arc.become(EntityType::Arc);
    arc.center_pt() = {0.0, 0.0};
    arc.radius() = 10.0;
    arc.start_angle() = 0.0;
    arc.end_angle() = PI * 0.5;
    const CadEntity* arc_only[] = {&arc};
    SnapEngine wide(SNAP_NEAREST, 20.0);
    const SnapResult off = wide.snap(Point2D{-2.0, 0.0}, arc_only);
    ASSERT_TRUE(off.snapped);
    ASSERT_NEAR(off.point.x, 0.0, 1e-9);
    ASSERT_NEAR(off.point.y, 10.0, 1e-9);

    const double mid = std::cos(PI * 0.25) * 10.0;
    const SnapResult on_arc = wide.snap(Point2D{8.0, 8.0}, arc_only);
    ASSERT_TRUE(on_arc.snapped);
    ASSERT_NEAR(on_arc.point.x, mid, 1e-9);
    ASSERT_NEAR(on_arc.point.y, mid, 1e-9);

    CadEntity ellipse;
    ellipse.id = 3;
    ellipse.become(EntityType::Ellipse);
    ellipse.center_pt() = {0.0, 0.0};
    ellipse.major_axis() = {4.0, 0.0};
    const CadEntity* ellipse_only[] = {&ellipse};
    SnapEngine ends(SNAP_ENDPOINT, 5.0);
    ASSERT_FALSE(ends.snap(Point2D{4.0, 0.0}, ellipse_only).snapped);

    const SnapResult bad = ends.snap(Point2D{std::numeric_limits<double>::quiet_NaN(), 0.0}, line_only);
    ASSERT_FALSE(bad.snapped);
    ASSERT_EQ(bad.error, KernelError::InvalidCoordinates);
    return true;
}

TEST_CASE(Snap_TwoArcsMeetAtTheUpperPoint) {
    CadEntity left;
    left.id = 1;
    left.become(EntityType::Arc);
    left.center_pt() = {0.0, 0.0};
    left.radius() = 5.0;
    left.start_angle() = 0.0;
    left.end_angle() = PI;
    CadEntity right;
    right.id = 2;
    right.become(EntityType::Arc);
    right.center_pt() = {6.0, 0.0};
    right.radius() = 5.0;
    right.start_angle() = PI * 0.5;
    right.end_angle() = PI;
    const CadEntity* pair[] = {&left, &right};
    SnapEngine engine(SNAP_INTERSECTION, 1.0);
    const SnapResult hit = engine.snap(Point2D{3.2, 4.1}, pair);
    ASSERT_TRUE(hit.snapped);
    ASSERT_EQ(hit.mode, SnapMode::Intersection);
    ASSERT_NEAR(hit.point.x, 3.0, 1e-9);
    ASSERT_NEAR(hit.point.y, 4.0, 1e-9);
    return true;
}

TEST_CASE(Snap_ArcMidpointIsTheHalfAngle) {
    CadEntity arc;
    arc.id = 1;
    arc.become(EntityType::Arc);
    arc.center_pt() = {0.0, 0.0};
    arc.radius() = 10.0;
    arc.start_angle() = 0.0;
    arc.end_angle() = PI * 0.5;
    const CadEntity* only[] = {&arc};
    SnapEngine mid(SNAP_MIDPOINT, 2.0);
    const SnapResult hit = mid.snap(Point2D{7.0, 8.0}, only);
    const double at = 10.0 * std::cos(PI * 0.25);
    ASSERT_TRUE(hit.snapped);
    ASSERT_EQ(hit.mode, SnapMode::Midpoint);
    ASSERT_NEAR(hit.point.x, at, 1e-9);
    ASSERT_NEAR(hit.point.y, at, 1e-9);
    return true;
}

TEST_CASE(Snap_LineMeetsAnArcAtTheUpperPoint) {
    CadEntity line;
    line.id = 1;
    line.become(EntityType::Line);
    line.start_pt() = {0.0, 0.0};
    line.end_pt() = {0.0, 10.0};
    CadEntity arc;
    arc.id = 2;
    arc.become(EntityType::Arc);
    arc.center_pt() = {0.0, 0.0};
    arc.radius() = 5.0;
    arc.start_angle() = PI * 0.25;
    arc.end_angle() = PI * 0.75;
    SnapEngine engine(SNAP_INTERSECTION, 1.0);
    const CadEntity* line_first[] = {&line, &arc};
    const SnapResult up = engine.snap(Point2D{0.2, 5.2}, line_first);
    ASSERT_TRUE(up.snapped);
    ASSERT_EQ(up.mode, SnapMode::Intersection);
    ASSERT_NEAR(up.point.x, 0.0, 1e-9);
    ASSERT_NEAR(up.point.y, 5.0, 1e-9);
    const CadEntity* arc_first[] = {&arc, &line};
    const SnapResult swapped = engine.snap(Point2D{0.2, 5.2}, arc_first);
    ASSERT_TRUE(swapped.snapped);
    ASSERT_NEAR(swapped.point.x, 0.0, 1e-9);
    ASSERT_NEAR(swapped.point.y, 5.0, 1e-9);
    return true;
}

TEST_CASE(Snap_CircleMeetsAnArcAtTheUpperPoint) {
    CadEntity circle;
    circle.id = 1;
    circle.become(EntityType::Circle);
    circle.center_pt() = {0.0, 0.0};
    circle.radius() = 5.0;
    CadEntity arc;
    arc.id = 2;
    arc.become(EntityType::Arc);
    arc.center_pt() = {6.0, 0.0};
    arc.radius() = 5.0;
    arc.start_angle() = 0.0;
    arc.end_angle() = PI;
    SnapEngine engine(SNAP_INTERSECTION, 1.0);
    const CadEntity* circle_first[] = {&circle, &arc};
    const SnapResult up = engine.snap(Point2D{3.1, 4.2}, circle_first);
    ASSERT_TRUE(up.snapped);
    ASSERT_EQ(up.mode, SnapMode::Intersection);
    ASSERT_NEAR(up.point.x, 3.0, 1e-9);
    ASSERT_NEAR(up.point.y, 4.0, 1e-9);
    const CadEntity* arc_first[] = {&arc, &circle};
    const SnapResult swapped = engine.snap(Point2D{3.1, 4.2}, arc_first);
    ASSERT_TRUE(swapped.snapped);
    ASSERT_NEAR(swapped.point.x, 3.0, 1e-9);
    ASSERT_NEAR(swapped.point.y, 4.0, 1e-9);
    return true;
}

TEST_CASE(Snap_ArcEndpointBeatsTheNearerFoot) {
    CadEntity arc;
    arc.id = 1;
    arc.become(EntityType::Arc);
    arc.center_pt() = {0.0, 0.0};
    arc.radius() = 10.0;
    arc.start_angle() = 0.0;
    arc.end_angle() = PI * 0.5;
    const CadEntity* arc_only[] = {&arc};
    SnapEngine ends(SNAP_ENDPOINT, 1.0);
    const SnapResult start = ends.snap(Point2D{9.5, 0.2}, arc_only);
    ASSERT_TRUE(start.snapped);
    ASSERT_EQ(start.mode, SnapMode::Endpoint);
    ASSERT_NEAR(start.point.x, 10.0, 1e-9);
    ASSERT_NEAR(start.point.y, 0.0, 1e-9);
    const SnapResult finish = ends.snap(Point2D{0.2, 9.5}, arc_only);
    ASSERT_TRUE(finish.snapped);
    ASSERT_NEAR(finish.point.x, 0.0, 1e-9);
    ASSERT_NEAR(finish.point.y, 10.0, 1e-9);

    CadEntity line;
    line.id = 2;
    line.become(EntityType::Line);
    line.start_pt() = {0.0, 0.0};
    line.end_pt() = {10.0, 0.0};
    const CadEntity* line_only[] = {&line};
    SnapEngine both(SNAP_ENDPOINT | SNAP_NEAREST, 2.0);
    const SnapResult preferred = both.snap(Point2D{1.0, 0.5}, line_only);
    ASSERT_TRUE(preferred.snapped);
    ASSERT_EQ(preferred.mode, SnapMode::Endpoint);
    ASSERT_NEAR(preferred.point.x, 0.0, 1e-9);
    ASSERT_NEAR(preferred.point.y, 0.0, 1e-9);
    return true;
}

TEST_CASE(Snap_TheLowerIdIsTheFirstOfThePair) {
    CadEntity arc;
    arc.id = 1;
    arc.become(EntityType::Arc);
    arc.center_pt() = {0.0, 0.0};
    arc.radius() = 5.0;
    arc.start_angle() = PI * 0.25;
    arc.end_angle() = PI * 0.75;
    CadEntity line;
    line.id = 2;
    line.become(EntityType::Line);
    line.start_pt() = {0.0, 0.0};
    line.end_pt() = {0.0, 10.0};
    const CadEntity* pair[] = {&line, &arc};
    SnapEngine cuts(SNAP_INTERSECTION, 1.0);
    const SnapResult on_line = cuts.snap(Point2D{0.2, 5.2}, pair);
    ASSERT_TRUE(on_line.snapped);
    ASSERT_EQ(on_line.mode, SnapMode::Intersection);
    ASSERT_NEAR(on_line.point.x, 0.0, 1e-9);
    ASSERT_NEAR(on_line.point.y, 5.0, 1e-9);

    CadEntity circle;
    circle.id = 2;
    circle.become(EntityType::Circle);
    circle.center_pt() = {6.0, 0.0};
    circle.radius() = 5.0;
    arc.center_pt() = {0.0, 0.0};
    arc.radius() = 5.0;
    arc.start_angle() = 0.0;
    arc.end_angle() = PI;
    const CadEntity* rounds[] = {&arc, &circle};
    const SnapResult upper = cuts.snap(Point2D{3.1, 4.2}, rounds);
    ASSERT_TRUE(upper.snapped);
    ASSERT_NEAR(upper.point.x, 3.0, 1e-9);
    ASSERT_NEAR(upper.point.y, 4.0, 1e-9);
    return true;
}

TEST_CASE(Snap_AnArcPrecedesALineInsideBothBoxes) {
    CadEntity arc;
    arc.become(EntityType::Arc);
    arc.id = 1;
    arc.center_pt() = {0.0, 0.0};
    arc.radius() = 5.0;
    arc.start_angle() = PI * 0.25;
    arc.end_angle() = PI * 0.75;
    CadEntity line;
    line.become(EntityType::Line);
    line.id = 2;
    line.start_pt() = {0.0, 0.0};
    line.end_pt() = {0.0, 10.0};
    const CadEntity* pair[] = {&line, &arc};
    SnapEngine cuts(SNAP_INTERSECTION, 1.0);
    const SnapResult on_arc = cuts.snap(Point2D{0.0, 4.0}, pair);
    ASSERT_TRUE(on_arc.snapped);
    ASSERT_EQ(on_arc.mode, SnapMode::Intersection);
    ASSERT_EQ(on_arc.entity_id, 1ULL);
    ASSERT_NEAR(on_arc.point.x, 0.0, 1e-9);
    ASSERT_NEAR(on_arc.point.y, 5.0, 1e-9);
    return true;
}

TEST_CASE(Snap_AFartherEndBeatsANearerCircle) {
    CadEntity circle;
    circle.become(EntityType::Circle);
    circle.id = 1;
    circle.center_pt() = {0.0, 0.0};
    circle.radius() = 5.0;
    CadEntity line;
    line.become(EntityType::Line);
    line.id = 2;
    line.start_pt() = {6.0, 1.0};
    line.end_pt() = {10.0, 1.0};
    const CadEntity* pair[] = {&circle, &line};
    SnapEngine both(SNAP_ENDPOINT | SNAP_NEAREST, 2.0);
    const SnapResult end = both.snap(Point2D{5.0, 1.0}, pair);
    ASSERT_TRUE(end.snapped);
    ASSERT_EQ(end.mode, SnapMode::Endpoint);
    ASSERT_EQ(end.entity_id, 2ULL);
    ASSERT_NEAR(end.point.x, 6.0, 1e-9);
    ASSERT_NEAR(end.point.y, 1.0, 1e-9);
    return true;
}

TEST_CASE(Snap_TheSameDistanceKeepsTheHigherPriority) {
    CadEntity circle;
    circle.become(EntityType::Circle);
    circle.id = 1;
    circle.center_pt() = {0.0, 2.0};
    circle.radius() = 5.0;
    CadEntity line;
    line.become(EntityType::Line);
    line.id = 2;
    line.start_pt() = {0.0, 0.0};
    line.end_pt() = {10.0, 0.0};
    const CadEntity* pair[] = {&circle, &line};
    SnapEngine both(SNAP_CENTER | SNAP_ENDPOINT, 2.0);
    const SnapResult end = both.snap(Point2D{0.0, 1.0}, pair);
    ASSERT_TRUE(end.snapped);
    ASSERT_EQ(end.mode, SnapMode::Endpoint);
    ASSERT_EQ(end.entity_id, 2ULL);
    ASSERT_NEAR(end.point.x, 0.0, 1e-9);
    ASSERT_NEAR(end.point.y, 0.0, 1e-9);
    return true;
}

TEST_CASE(Snap_AnArcCenterIsTheCenter) {
    CadEntity arc;
    arc.become(EntityType::Arc);
    arc.id = 1;
    arc.center_pt() = {0.0, 0.0};
    arc.radius() = 10.0;
    arc.start_angle() = 0.0;
    arc.end_angle() = PI * 0.5;
    const CadEntity* only[] = {&arc};
    SnapEngine centers(SNAP_CENTER, 1.0);
    const SnapResult at = centers.snap(Point2D{0.2, 0.3}, only);
    ASSERT_TRUE(at.snapped);
    ASSERT_EQ(at.mode, SnapMode::Center);
    ASSERT_EQ(at.entity_id, 1ULL);
    ASSERT_NEAR(at.point.x, 0.0, 1e-9);
    ASSERT_NEAR(at.point.y, 0.0, 1e-9);
    return true;
}

TEST_CASE(Snap_ACollapsedLineSnapsToItsPoint) {
    CadEntity line;
    line.become(EntityType::Line);
    line.id = 1;
    line.start_pt() = {3.0, 4.0};
    line.end_pt() = {3.0, 4.0};
    const CadEntity* only[] = {&line};
    SnapEngine near(SNAP_NEAREST, 1.0);
    const SnapResult at = near.snap(Point2D{3.2, 4.1}, only);
    ASSERT_TRUE(at.snapped);
    ASSERT_EQ(at.mode, SnapMode::Nearest);
    ASSERT_NEAR(at.point.x, 3.0, 1e-9);
    ASSERT_NEAR(at.point.y, 4.0, 1e-9);
    return true;
}

TEST_CASE(Snap_ACrossingOutsideTheSegmentIsMissed) {
    CadEntity flat;
    flat.become(EntityType::Line);
    flat.id = 1;
    flat.start_pt() = {0.0, 0.0};
    flat.end_pt() = {5.0, 0.0};
    CadEntity upright;
    upright.become(EntityType::Line);
    upright.id = 2;
    upright.start_pt() = {6.0, -1.0};
    upright.end_pt() = {6.0, 1.0};
    const CadEntity* pair[] = {&flat, &upright};
    SnapEngine cuts(SNAP_INTERSECTION, 1.0);
    const SnapResult missed = cuts.snap(Point2D{6.0, 0.2}, pair);
    ASSERT_FALSE(missed.snapped);
    return true;
}

TEST_CASE(Snap_ATextLeavesTheCrossing) {
    CadEntity flat;
    flat.become(EntityType::Line);
    flat.id = 1;
    flat.start_pt() = {0.0, 0.0};
    flat.end_pt() = {10.0, 0.0};
    CadEntity upright;
    upright.become(EntityType::Line);
    upright.id = 2;
    upright.start_pt() = {5.0, -5.0};
    upright.end_pt() = {5.0, 5.0};
    CadEntity label;
    label.become(EntityType::Text);
    label.id = 3;
    label.insert_pt() = {5.0, 0.0};
    const CadEntity* trio[] = {&flat, &label, &upright};
    SnapEngine cuts(SNAP_INTERSECTION, 1.0);
    const SnapResult cross = cuts.snap(Point2D{5.1, 0.2}, trio);
    ASSERT_TRUE(cross.snapped);
    ASSERT_EQ(cross.mode, SnapMode::Intersection);
    ASSERT_NEAR(cross.point.x, 5.0, 1e-9);
    ASSERT_NEAR(cross.point.y, 0.0, 1e-9);
    return true;
}

TEST_CASE(Snap_ANonFiniteLineLeavesTheCrossing) {
    CadEntity flat;
    flat.become(EntityType::Line);
    flat.id = 1;
    flat.start_pt() = {0.0, 0.0};
    flat.end_pt() = {10.0, 0.0};
    CadEntity upright;
    upright.become(EntityType::Line);
    upright.id = 2;
    upright.start_pt() = {5.0, -5.0};
    upright.end_pt() = {5.0, 5.0};
    CadEntity broken;
    broken.become(EntityType::Line);
    broken.id = 3;
    broken.start_pt() = {0.0, 0.0};
    broken.end_pt() = {std::numeric_limits<double>::quiet_NaN(), 0.0};
    const CadEntity* trio[] = {&flat, &broken, &upright};
    SnapEngine cuts(SNAP_INTERSECTION, 1.0);
    const SnapResult cross = cuts.snap(Point2D{5.1, 0.2}, trio);
    ASSERT_TRUE(cross.snapped);
    ASSERT_EQ(cross.mode, SnapMode::Intersection);
    ASSERT_NEAR(cross.point.x, 5.0, 1e-9);
    ASSERT_NEAR(cross.point.y, 0.0, 1e-9);
    return true;
}

TEST_CASE(Snap_ADatabaseCursorPastTheNumbersIsRefused) {
    CadDatabase db;
    SnapEngine engine(SNAP_ENDPOINT, 1.0);
    const SnapResult bad = engine.snap(Point2D{std::numeric_limits<double>::quiet_NaN(), 0.0}, db);
    ASSERT_FALSE(bad.snapped);
    ASSERT_EQ(bad.error, KernelError::InvalidCoordinates);
    return true;
}

TEST_CASE(Snap_ACircleWithNoRadiusHasNoTangent) {
    CadEntity circle;
    circle.become(EntityType::Circle);
    circle.center_pt() = {0.0, 0.0};
    circle.radius() = 0.0;
    const SnapResult none = snap_tangent({10.0, 0.0}, {0.0, 5.0}, circle, 1.0);
    ASSERT_FALSE(none.snapped);
    circle.radius() = -1.0;
    const SnapResult negative = snap_tangent({10.0, 0.0}, {0.0, 5.0}, circle, 1.0);
    ASSERT_FALSE(negative.snapped);
    circle.radius() = std::numeric_limits<double>::quiet_NaN();
    const SnapResult broken = snap_tangent({10.0, 0.0}, {0.0, 5.0}, circle, 1.0);
    ASSERT_FALSE(broken.snapped);
    return true;
}

TEST_CASE(SnapTangent_RejectsInvalidTolerance) {
    CadEntity circle;
    circle.become(EntityType::Circle);
    circle.center_pt() = {0.0, 0.0};
    circle.radius() = 5.0;

    // Control: cursor on the circle snaps at tolerance == 0.0.
    ASSERT_TRUE(snap_tangent({10.0, 0.0}, {0.0, 5.0}, circle, 0.0).snapped);

    // Non-finite or negative tolerance never snaps.
    const double qnan = std::numeric_limits<double>::quiet_NaN();
    const double inf = std::numeric_limits<double>::infinity();
    ASSERT_FALSE(snap_tangent({10.0, 0.0}, {100.0, 100.0}, circle, inf).snapped);
    ASSERT_FALSE(snap_tangent({10.0, 0.0}, {0.0, 5.0}, circle, inf).snapped);
    ASSERT_FALSE(snap_tangent({10.0, 0.0}, {0.0, 5.0}, circle, -inf).snapped);
    ASSERT_FALSE(snap_tangent({10.0, 0.0}, {0.0, 5.0}, circle, qnan).snapped);
    ASSERT_FALSE(snap_tangent({10.0, 0.0}, {0.0, 5.0}, circle, -1.0).snapped);
    return true;
}

TEST_CASE(Snap_AnEqualDistanceKeepsTheHigherMode) {
    CadDatabase ends;
    const uint64_t bar = ends.add_line({0.0, 0.0}, {10.0, 0.0});
    ASSERT_TRUE(bar > 0);
    SnapEngine mid(SNAP_ENDPOINT | SNAP_MIDPOINT, 3.0);
    const SnapResult end = mid.snap(Point2D{2.5, 0.0}, ends);
    ASSERT_TRUE(end.snapped);
    ASSERT_EQ(end.mode, SnapMode::Endpoint);
    ASSERT_EQ(end.entity_id, bar);
    ASSERT_NEAR(end.point.x, 0.0, 1e-9);
    ASSERT_NEAR(end.point.y, 0.0, 1e-9);

    CadDatabase cross;
    ASSERT_TRUE(cross.add_line({0.0, 0.0}, {10.0, 0.0}) > 0);
    ASSERT_TRUE(cross.add_line({5.0, -5.0}, {5.0, 5.0}) > 0);
    const uint64_t stub = cross.add_line({5.0, 0.0}, {8.0, 0.0});
    ASSERT_TRUE(stub > 0);
    SnapEngine meet(SNAP_ENDPOINT | SNAP_INTERSECTION, 1.0);
    const SnapResult corner = meet.snap(Point2D{5.0, 0.0}, cross);
    ASSERT_TRUE(corner.snapped);
    ASSERT_EQ(corner.mode, SnapMode::Endpoint);
    ASSERT_EQ(corner.entity_id, stub);
    ASSERT_NEAR(corner.point.x, 5.0, 1e-9);
    ASSERT_NEAR(corner.point.y, 0.0, 1e-9);

    CadDatabase foot;
    ASSERT_TRUE(foot.add_line({0.0, 0.0}, {10.0, 0.0}) > 0);
    SnapEngine drop(SNAP_PERPENDICULAR | SNAP_NEAREST, 2.0);
    const SnapResult down = drop.snap(Point2D{5.0, 1.0}, foot);
    ASSERT_TRUE(down.snapped);
    ASSERT_EQ(down.mode, SnapMode::Perpendicular);
    ASSERT_NEAR(down.point.x, 5.0, 1e-9);
    ASSERT_NEAR(down.point.y, 0.0, 1e-9);
    return true;
}

TEST_CASE(Snap_TwoCrossingsKeepTheNearerOne) {
    const auto nearer = [](CadDatabase& db, const Point2D& cursor) {
        SnapEngine engine(SNAP_INTERSECTION, 1.0);
        return engine.snap(cursor, db);
    };

    CadDatabase line_first;
    ASSERT_TRUE(line_first.add_line({-10.0, 0.0}, {10.0, 0.0}) > 0);
    ASSERT_TRUE(line_first.add_circle({0.0, 0.0}, 5.0) > 0);
    const SnapResult on_line = nearer(line_first, {5.0, 0.0});
    ASSERT_TRUE(on_line.snapped);
    ASSERT_EQ(on_line.mode, SnapMode::Intersection);
    ASSERT_NEAR(on_line.point.x, 5.0, 1e-9);
    ASSERT_NEAR(on_line.point.y, 0.0, 1e-9);

    CadDatabase circle_first;
    ASSERT_TRUE(circle_first.add_circle({0.0, 0.0}, 5.0) > 0);
    ASSERT_TRUE(circle_first.add_line({-10.0, 0.0}, {10.0, 0.0}) > 0);
    const SnapResult on_circle = nearer(circle_first, {5.0, 0.0});
    ASSERT_TRUE(on_circle.snapped);
    ASSERT_EQ(on_circle.mode, SnapMode::Intersection);
    ASSERT_NEAR(on_circle.point.x, 5.0, 1e-9);
    ASSERT_NEAR(on_circle.point.y, 0.0, 1e-9);

    CadDatabase chord_first;
    ASSERT_TRUE(chord_first.add_line({6.0, -1.0}, {-1.0, 6.0}) > 0);
    ASSERT_TRUE(chord_first.add_arc({0.0, 0.0}, 5.0, 0.0, PI * 0.5) > 0);
    const SnapResult on_chord = nearer(chord_first, {5.0, 0.0});
    ASSERT_TRUE(on_chord.snapped);
    ASSERT_EQ(on_chord.mode, SnapMode::Intersection);
    ASSERT_NEAR(on_chord.point.x, 5.0, 1e-9);
    ASSERT_NEAR(on_chord.point.y, 0.0, 1e-9);

    CadDatabase arc_first;
    ASSERT_TRUE(arc_first.add_arc({0.0, 0.0}, 5.0, 0.0, PI * 0.5) > 0);
    ASSERT_TRUE(arc_first.add_line({6.0, -1.0}, {-1.0, 6.0}) > 0);
    const SnapResult on_arc = nearer(arc_first, {5.0, 0.0});
    ASSERT_TRUE(on_arc.snapped);
    ASSERT_EQ(on_arc.mode, SnapMode::Intersection);
    ASSERT_NEAR(on_arc.point.x, 5.0, 1e-9);
    ASSERT_NEAR(on_arc.point.y, 0.0, 1e-9);

    CadDatabase pair;
    ASSERT_TRUE(pair.add_circle({0.0, 0.0}, 5.0) > 0);
    ASSERT_TRUE(pair.add_circle({6.0, 0.0}, 5.0) > 0);
    const SnapResult upper = nearer(pair, {3.0, 4.0});
    ASSERT_TRUE(upper.snapped);
    ASSERT_EQ(upper.mode, SnapMode::Intersection);
    ASSERT_NEAR(upper.point.x, 3.0, 1e-9);
    ASSERT_NEAR(upper.point.y, 4.0, 1e-9);

    CadDatabase ring_first;
    ASSERT_TRUE(ring_first.add_circle({0.0, 0.0}, 5.0) > 0);
    ASSERT_TRUE(ring_first.add_arc({6.0, 0.0}, 5.0, -2.5, 2.5) > 0);
    const SnapResult on_ring = nearer(ring_first, {3.0, 4.0});
    ASSERT_TRUE(on_ring.snapped);
    ASSERT_EQ(on_ring.mode, SnapMode::Intersection);
    ASSERT_NEAR(on_ring.point.x, 3.0, 1e-9);
    ASSERT_NEAR(on_ring.point.y, 4.0, 1e-9);

    CadDatabase bow_first;
    ASSERT_TRUE(bow_first.add_arc({6.0, 0.0}, 5.0, -2.5, 2.5) > 0);
    ASSERT_TRUE(bow_first.add_circle({0.0, 0.0}, 5.0) > 0);
    const SnapResult on_bow = nearer(bow_first, {3.0, 4.0});
    ASSERT_TRUE(on_bow.snapped);
    ASSERT_EQ(on_bow.mode, SnapMode::Intersection);
    ASSERT_NEAR(on_bow.point.x, 3.0, 1e-9);
    ASSERT_NEAR(on_bow.point.y, 4.0, 1e-9);
    return true;
}

TEST_CASE(Snap_ACrossingBehindTheStartIsMissed) {
    const auto at = [](CadDatabase& db, const Point2D& cursor) {
        SnapEngine engine(SNAP_INTERSECTION, 1.0);
        return engine.snap(cursor, db);
    };

    CadDatabase line_first;
    ASSERT_TRUE(line_first.add_line({0.0, 0.0}, {10.0, 0.0}) > 0);
    ASSERT_TRUE(line_first.add_circle({0.0, 0.0}, 5.0) > 0);
    const SnapResult forward = at(line_first, {5.0, 0.0});
    ASSERT_TRUE(forward.snapped);
    ASSERT_EQ(forward.mode, SnapMode::Intersection);
    ASSERT_NEAR(forward.point.x, 5.0, 1e-9);
    ASSERT_NEAR(forward.point.y, 0.0, 1e-9);

    CadDatabase circle_first;
    ASSERT_TRUE(circle_first.add_circle({0.0, 0.0}, 5.0) > 0);
    ASSERT_TRUE(circle_first.add_line({0.0, 0.0}, {10.0, 0.0}) > 0);
    const SnapResult same = at(circle_first, {5.0, 0.0});
    ASSERT_TRUE(same.snapped);
    ASSERT_NEAR(same.point.x, 5.0, 1e-9);
    ASSERT_NEAR(same.point.y, 0.0, 1e-9);

    CadDatabase quarter;
    ASSERT_TRUE(quarter.add_line({-10.0, 0.0}, {10.0, 0.0}) > 0);
    ASSERT_TRUE(quarter.add_arc({0.0, 0.0}, 5.0, 0.0, PI * 0.5) > 0);
    const SnapResult east = at(quarter, {5.0, 0.0});
    ASSERT_TRUE(east.snapped);
    ASSERT_NEAR(east.point.x, 5.0, 1e-9);
    ASSERT_NEAR(east.point.y, 0.0, 1e-9);

    CadDatabase above;
    ASSERT_TRUE(above.add_line({0.0, 10.0}, {10.0, 10.0}) > 0);
    ASSERT_TRUE(above.add_arc({0.0, 0.0}, 5.0, 0.0, PI * 0.5) > 0);
    const SnapResult miss = at(above, {5.0, 10.0});
    ASSERT_FALSE(miss.snapped);
    return true;
}

// The cursor at (5, 7.5) is 2.5 from the arc box and 2.5 from the
// line y = 10, so the lower id is the first of the pair. Tolerance 4
// reaches both. The line still clears the circle, so it is not a crossing.
TEST_CASE(Snap_ALineClearOfTheArcIsNotACrossing) {
    const auto at = [](CadDatabase& db) {
        SnapEngine engine(SNAP_INTERSECTION, 4.0);
        return engine.snap({5.0, 7.5}, db);
    };

    CadDatabase line_first;
    ASSERT_TRUE(line_first.add_line({0.0, 10.0}, {10.0, 10.0}) > 0);
    ASSERT_TRUE(line_first.add_arc({0.0, 0.0}, 5.0, 0.0, PI * 0.5) > 0);
    ASSERT_FALSE(at(line_first).snapped);

    CadDatabase arc_first;
    ASSERT_TRUE(arc_first.add_arc({0.0, 0.0}, 5.0, 0.0, PI * 0.5) > 0);
    ASSERT_TRUE(arc_first.add_line({0.0, 10.0}, {10.0, 10.0}) > 0);
    ASSERT_FALSE(at(arc_first).snapped);
    return true;
}

// Radius 1 at x = 0 and x = 6 never meet. Two circles on one center
// do not meet either. The cursor is inside both boxes.
TEST_CASE(Snap_CirclesThatDoNotMeetAreNotACrossing) {
    CadDatabase apart;
    ASSERT_TRUE(apart.add_circle({0.0, 0.0}, 1.0) > 0);
    ASSERT_TRUE(apart.add_circle({6.0, 0.0}, 1.0) > 0);
    SnapEngine wide(SNAP_INTERSECTION, 3.0);
    ASSERT_FALSE(wide.snap({3.0, 0.0}, apart).snapped);

    CadDatabase same;
    ASSERT_TRUE(same.add_circle({0.0, 0.0}, 5.0) > 0);
    ASSERT_TRUE(same.add_circle({0.0, 0.0}, 2.0) > 0);
    SnapEngine near(SNAP_INTERSECTION, 2.0);
    ASSERT_FALSE(near.snap({1.0, 0.0}, same).snapped);

    CadDatabase arc_second;
    ASSERT_TRUE(arc_second.add_circle({0.0, 0.0}, 1.0) > 0);
    ASSERT_TRUE(arc_second.add_arc({6.0, 0.0}, 1.0, 0.0, PI) > 0);
    ASSERT_FALSE(wide.snap({3.0, 0.0}, arc_second).snapped);

    CadDatabase arc_first;
    ASSERT_TRUE(arc_first.add_arc({6.0, 0.0}, 1.0, 0.0, PI) > 0);
    ASSERT_TRUE(arc_first.add_circle({0.0, 0.0}, 1.0) > 0);
    ASSERT_FALSE(wide.snap({3.0, 0.0}, arc_first).snapped);
    return true;
}

TEST_CASE(SnapTangent_ArcUsesRadiusScaledTolerance) {
    // Small arc (r = 0.01 m, [0, PI/2]): tangent point 0.5 um (-5e-5 rad)
    // before start_angle wraps via TWO_PI - arc_angle_tol(0.01) and snaps.
    {
        CadEntity arc;
        arc.id = 901;
        arc.become(EntityType::Arc);
        arc.center_pt() = {0.0, 0.0};
        arc.radius() = 0.01;
        arc.start_angle() = 0.0;
        arc.end_angle() = PI * 0.5;
        const double th = -5e-5;
        const double phi = th - PI / 3.0;
        const Point2D from{0.02 * std::cos(phi), 0.02 * std::sin(phi)};
        const Point2D cursor{0.01 * std::cos(th), 0.01 * std::sin(th)};
        const SnapResult res = snap_tangent(from, cursor, arc, 0.005);
        ASSERT_TRUE(res.snapped);
        ASSERT_EQ(res.mode, SnapMode::Tangent);
        ASSERT_NEAR(res.point.x, cursor.x, 1e-9);
        ASSERT_NEAR(res.point.y, cursor.y, 1e-9);
    }

    // Large arc (r = 1e6 m, [0, PI/2]): tangent point 0.5 mm (5e-10 rad)
    // past end_angle exceeds arc_angle_tol(1e6) = 1e-12 rad and must NOT snap.
    {
        CadEntity arc;
        arc.id = 902;
        arc.become(EntityType::Arc);
        arc.center_pt() = {0.0, 0.0};
        arc.radius() = 1e6;
        arc.start_angle() = 0.0;
        arc.end_angle() = PI * 0.5;
        const double th = PI * 0.5 + 5e-10;
        const double phi = th + PI / 3.0;
        const Point2D from{2e6 * std::cos(phi), 2e6 * std::sin(phi)};
        const Point2D cursor{1e6 * std::cos(th), 1e6 * std::sin(th)};
        const SnapResult res = snap_tangent(from, cursor, arc, 10.0);
        ASSERT_FALSE(res.snapped);
    }
    return true;
}

TEST_CASE(Snap_FullEllipseCenterNearestAndNoEndpoint) {
    CadEntity ellipse;
    ellipse.id = 11;
    ellipse.become(EntityType::Ellipse);
    ellipse.center_pt() = {0.0, 0.0};
    ellipse.major_axis() = {4.0, 0.0};
    ellipse.axis_ratio() = 0.5;
    const CadEntity* only[] = {&ellipse};

    SnapEngine center(SNAP_CENTER, 1.0);
    const SnapResult at_center = center.snap(Point2D{0.1, 0.1}, only);
    ASSERT_TRUE(at_center.snapped);
    ASSERT_EQ(at_center.mode, SnapMode::Center);
    ASSERT_NEAR(at_center.point.x, 0.0, 1e-9);
    ASSERT_NEAR(at_center.point.y, 0.0, 1e-9);

    SnapEngine nearest(SNAP_NEAREST, 1.0);
    const SnapResult on_major = nearest.snap(Point2D{4.2, 0.0}, only);
    ASSERT_TRUE(on_major.snapped);
    ASSERT_EQ(on_major.mode, SnapMode::Nearest);
    ASSERT_NEAR(on_major.point.x, 4.0, 1e-9);
    ASSERT_NEAR(on_major.point.y, 0.0, 1e-9);

    SnapEngine ends(SNAP_ENDPOINT, 5.0);
    ASSERT_FALSE(ends.snap(Point2D{4.0, 0.0}, only).snapped);
    SnapEngine mids(SNAP_MIDPOINT, 5.0);
    ASSERT_FALSE(mids.snap(Point2D{0.0, 2.0}, only).snapped);
    return true;
}

TEST_CASE(Snap_EllipseNanCenterDoesNotSnap) {
    CadEntity ellipse;
    ellipse.id = 13;
    ellipse.become(EntityType::Ellipse);
    ellipse.center_pt() = {std::numeric_limits<double>::quiet_NaN(), 0.0};
    ellipse.major_axis() = {4.0, 0.0};
    ellipse.axis_ratio() = 0.5;
    const CadEntity* only[] = {&ellipse};
    SnapEngine center(SNAP_CENTER, 1.0);
    const SnapResult res = center.snap(Point2D{0.0, 0.0}, only);
    ASSERT_FALSE(res.snapped);
    return true;
}

TEST_CASE(Snap_PartialEllipseEndpointAndMidpoint) {
    CadEntity ellipse;
    ellipse.id = 12;
    ellipse.become(EntityType::Ellipse);
    ellipse.center_pt() = {0.0, 0.0};
    ellipse.major_axis() = {4.0, 0.0};
    ellipse.axis_ratio() = 0.5;
    ellipse.start_angle() = 0.0;
    ellipse.end_angle() = PI;
    const CadEntity* only[] = {&ellipse};

    SnapEngine ends(SNAP_ENDPOINT, 1.0);
    const SnapResult start = ends.snap(Point2D{4.1, 0.0}, only);
    ASSERT_TRUE(start.snapped);
    ASSERT_EQ(start.mode, SnapMode::Endpoint);
    ASSERT_NEAR(start.point.x, 4.0, 1e-9);
    ASSERT_NEAR(start.point.y, 0.0, 1e-9);
    const SnapResult finish = ends.snap(Point2D{-4.1, 0.0}, only);
    ASSERT_TRUE(finish.snapped);
    ASSERT_NEAR(finish.point.x, -4.0, 1e-9);
    ASSERT_NEAR(finish.point.y, 0.0, 1e-9);

    SnapEngine mid(SNAP_MIDPOINT, 1.0);
    const SnapResult half = mid.snap(Point2D{0.0, 2.1}, only);
    ASSERT_TRUE(half.snapped);
    ASSERT_EQ(half.mode, SnapMode::Midpoint);
    ASSERT_NEAR(half.point.x, 0.0, 1e-9);
    ASSERT_NEAR(half.point.y, 2.0, 1e-9);

    ellipse.start_angle() = 3.0 * PI;
    ellipse.end_angle() = 4.0 * PI;
    const SnapResult turned = mid.snap(Point2D{0.0, -2.1}, only);
    ASSERT_TRUE(turned.snapped);
    ASSERT_EQ(turned.mode, SnapMode::Midpoint);
    ASSERT_NEAR(turned.point.x, 0.0, 1e-9);
    ASSERT_NEAR(turned.point.y, -2.0, 1e-9);
    return true;
}

TEST_CASE(Snap_LineMeetsEllipseAndTwoEllipsesMeet) {
    CadEntity line;
    line.id = 1;
    line.become(EntityType::Line);
    line.start_pt() = {0.0, -4.0};
    line.end_pt() = {0.0, 4.0};
    CadEntity oval;
    oval.id = 2;
    oval.become(EntityType::Ellipse);
    oval.center_pt() = {0.0, 0.0};
    oval.major_axis() = {4.0, 0.0};
    oval.axis_ratio() = 0.5;
    SnapEngine engine(SNAP_INTERSECTION, 1.0);
    const CadEntity* line_first[] = {&line, &oval};
    const SnapResult up = engine.snap(Point2D{0.1, 2.1}, line_first);
    ASSERT_TRUE(up.snapped);
    ASSERT_EQ(up.mode, SnapMode::Intersection);
    ASSERT_NEAR(up.point.x, 0.0, 1e-9);
    ASSERT_NEAR(up.point.y, 2.0, 1e-9);

    CadEntity other;
    other.id = 3;
    other.become(EntityType::Ellipse);
    other.center_pt() = {2.0, 0.0};
    other.major_axis() = {4.0, 0.0};
    other.axis_ratio() = 0.5;
    const CadEntity* pair[] = {&oval, &other};
    const SnapResult meet = engine.snap(Point2D{1.0, 1.8}, pair);
    ASSERT_TRUE(meet.snapped);
    ASSERT_EQ(meet.mode, SnapMode::Intersection);
    ASSERT_NEAR(meet.point.x, 1.0, 1e-6);
    ASSERT_TRUE(meet.point.y > 0.0);
    return true;
}


