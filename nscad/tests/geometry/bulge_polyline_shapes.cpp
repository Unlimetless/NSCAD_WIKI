#include "test_framework.h"
#include "kernel.h"
#include <cmath>

using namespace nscad::kernel;

TEST_CASE(Bulge_GeometryBulgeToArcSemicircleCCW) {
    Point2D p1{0.0, 0.0};
    Point2D p2{10.0, 0.0};
    double bulge = 1.0; // 180 deg CCW semicircle

    Point2D center;
    double radius = 0.0, start_ang = 0.0, end_ang = 0.0;
    bool ok = Geometry::bulge_to_arc(p1, p2, bulge, center, radius, start_ang, end_ang);

    ASSERT_TRUE(ok);
    ASSERT_NEAR(center.x, 5.0, 1e-9);
    ASSERT_NEAR(center.y, 0.0, 1e-9);
    ASSERT_NEAR(radius, 5.0, 1e-9);
    ASSERT_NEAR(start_ang, PI, 1e-6);
    ASSERT_NEAR(end_ang, 0.0, 1e-6);

    return true;
}

TEST_CASE(Bulge_GeometryBulgeToArcSemicircleCW) {
    Point2D p1{0.0, 0.0};
    Point2D p2{10.0, 0.0};
    double bulge = -1.0; // 180 deg CW semicircle

    Point2D center;
    double radius = 0.0, start_ang = 0.0, end_ang = 0.0;
    bool ok = Geometry::bulge_to_arc(p1, p2, bulge, center, radius, start_ang, end_ang);

    ASSERT_TRUE(ok);
    ASSERT_NEAR(center.x, 5.0, 1e-9);
    ASSERT_NEAR(center.y, 0.0, 1e-9);
    ASSERT_NEAR(radius, 5.0, 1e-9);

    return true;
}

TEST_CASE(Bulge_ArcSegmentBounds_ExtremaTightBox) {
    Point2D p1{0.0, 0.0};
    Point2D p2{10.0, 0.0};
    double bulge = 1.0; // CCW semicircle (per geometry.hpp:144 contract): bows South to y = -5.0

    Bounds2D b = Geometry::arc_segment_bounds(p1, p2, bulge);
    ASSERT_NEAR(b.min_pt.x, 0.0, 1e-6);
    ASSERT_NEAR(b.max_pt.x, 10.0, 1e-6);
    ASSERT_NEAR(b.min_pt.y, -5.0, 1e-6);
    ASSERT_NEAR(b.max_pt.y, 0.0, 1e-6);

    return true;
}

TEST_CASE(Bulge_ArcSegmentBounds_SouthernExtrema) {
    Point2D p1{0.0, 0.0};
    Point2D p2{10.0, 0.0};
    double bulge = -1.0; // CW semicircle (per geometry.hpp:144 contract): bows North to y = +5.0

    Bounds2D b = Geometry::arc_segment_bounds(p1, p2, bulge);
    ASSERT_NEAR(b.min_pt.x, 0.0, 1e-6);
    ASSERT_NEAR(b.max_pt.x, 10.0, 1e-6);
    ASSERT_NEAR(b.min_pt.y, 0.0, 1e-6);
    ASSERT_NEAR(b.max_pt.y, 5.0, 1e-6);

    return true;
}

TEST_CASE(Bulge_ArcSegmentBounds_ZeroBulgeIsChordBox) {
    Point2D p1{2.0, 3.0};
    Point2D p2{8.0, 7.0};

    Bounds2D b = Geometry::arc_segment_bounds(p1, p2, 0.0);
    ASSERT_NEAR(b.min_pt.x, 2.0, 1e-9);
    ASSERT_NEAR(b.min_pt.y, 3.0, 1e-9);
    ASSERT_NEAR(b.max_pt.x, 8.0, 1e-9);
    ASSERT_NEAR(b.max_pt.y, 7.0, 1e-9);

    return true;
}

TEST_CASE(Bulge_TessellateBulge_PointsLieOnArc) {
    Point2D p1{0.0, 0.0};
    Point2D p2{10.0, 0.0};
    double bulge = 1.0;

    auto pts = Geometry::tessellate_bulge(p1, p2, bulge, 0.01);
    ASSERT_TRUE(pts.size() >= 3);
    ASSERT_TRUE(pts.front().nearly_equals(p1, 1e-6));
    ASSERT_TRUE(pts.back().nearly_equals(p2, 1e-6));

    Point2D center{5.0, 0.0};
    double expected_radius = 5.0;

    for (const auto& pt : pts) {
        double d = pt.distance_to(center);
        ASSERT_NEAR(d, expected_radius, 1e-4);
        ASSERT_TRUE(pt.y <= 1e-6); // Southern semicircle (CCW per geometry.hpp:144)
    }

    return true;
}

TEST_CASE(Bulge_DatabaseAddPolylineWithBulges) {
    CadDatabase db;
    // Add slot shape / rounded rectangle via Vertex2D
    std::vector<Vertex2D> vertices = {
        {{0.0, 0.0}, 0.0},
        {{10.0, 0.0}, 1.0}, // Semicircle end-cap
        {{10.0, 10.0}, 0.0},
        {{0.0, 10.0}, 1.0}  // Semicircle end-cap
    };

    uint64_t id = db.add_polyline_vertices(vertices, true);
    ASSERT_TRUE(id != 0);

    const auto* ent = db.get_entity(id);
    ASSERT_TRUE(ent != nullptr);
    ASSERT_EQ(ent->points().size(), std::size_t{4});
    ASSERT_EQ(ent->bulges().size(), std::size_t{4});
    ASSERT_NEAR(ent->bulges()[1], 1.0, 1e-9);
    ASSERT_NEAR(ent->bulges()[3], 1.0, 1e-9);

    return true;
}

TEST_CASE(Bulge_DatabasePolylineBoundsExpandsWithArcApex) {
    CadDatabase db;
    // Straight line from (0,0) to (10,0) has vertex bounds [0..10, 0..0].
    // With bulge 1.0 (CCW per geometry.hpp:144), arc bows South to y = -5.0.
    // The entity bounds must expand to y = -5.0!
    std::vector<Point2D> pts = {{0.0, 0.0}, {10.0, 0.0}};
    std::vector<double> bulges = {1.0, 0.0};   // one bulge per point

    uint64_t id = db.add_polyline(pts, bulges, false);
    ASSERT_TRUE(id != 0);

    Bounds2D b = db.get_entity(id)->bounds();
    ASSERT_NEAR(b.min_pt.x, 0.0, 1e-6);
    ASSERT_NEAR(b.max_pt.x, 10.0, 1e-6);
    ASSERT_NEAR(b.min_pt.y, -5.0, 1e-6);
    ASSERT_NEAR(b.max_pt.y, 0.0, 1e-6);

    // Also verify database total bounds reflects the arc apex
    Bounds2D db_b = db.bounds();
    ASSERT_NEAR(db_b.min_pt.y, -5.0, 1e-6);

    return true;
}

// [round1-bug-hunt regression] Locks the documented CCW-positive / CW-negative
// bulge convention (geometry.hpp:144, DXF specification). The tessellated
// arc midpoint for (p1=(0,0), p2=(10,0), bulge=+1.0) must be SOUTHERN (y<0);
// for bulge=-1.0 it must be NORTHERN (y>0). Catches the sign-inversion bug
// in Geometry::bulge_to_arc / tessellate_bulge / arc_segment_bounds where
// the sweep was computed as -4*atan(b) instead of +4*atan(b).
TEST_CASE(Bulge_TessellateBulgeMidpointMatchesDocumentedConvention) {
    // Case A: positive bulge (= CCW per geometry.hpp:144)
    {
        const auto pts = Geometry::tessellate_bulge({0.0, 0.0}, {10.0, 0.0}, 1.0, 0.001);
        ASSERT_TRUE(pts.size() >= 3);
        const double mid_y = pts[pts.size() / 2].y;
        ASSERT_TRUE(mid_y < 0.0);
    }
    // Case B: negative bulge (= CW per geometry.hpp:144)
    {
        const auto pts = Geometry::tessellate_bulge({0.0, 0.0}, {10.0, 0.0}, -1.0, 0.001);
        ASSERT_TRUE(pts.size() >= 3);
        const double mid_y = pts[pts.size() / 2].y;
        ASSERT_TRUE(mid_y > 0.0);
    }
    return true;
}

// Regression test: tiny bulge near cardinal angle must not explode AABB.
// Its sagitta is 5e-11, so the segment is straight and the box is exactly
// the chord box (Geometry::bulge_kind).
TEST_CASE(Bulge_TinyBulgeBoundsDoesNotExplode) {
    const Point2D p1{0.0, 0.0};
    const Point2D p2{10.0, 0.0};
    const double tiny_bulge = 1e-11;

    const Bounds2D b = Geometry::arc_segment_bounds(p1, p2, tiny_bulge);
    ASSERT_FALSE(b.is_empty());
    ASSERT_NEAR(b.min_pt.x, 0.0, 0.0);
    ASSERT_NEAR(b.max_pt.x, 10.0, 0.0);
    ASSERT_NEAR(b.min_pt.y, 0.0, 0.0);
    ASSERT_NEAR(b.max_pt.y, 0.0, 0.0);

    const Bounds2D b_neg = Geometry::arc_segment_bounds(p1, p2, -tiny_bulge);
    ASSERT_FALSE(b_neg.is_empty());
    ASSERT_NEAR(b_neg.min_pt.x, 0.0, 0.0);
    ASSERT_NEAR(b_neg.max_pt.x, 10.0, 0.0);
    ASSERT_NEAR(b_neg.min_pt.y, 0.0, 0.0);
    ASSERT_NEAR(b_neg.max_pt.y, 0.0, 0.0);

    return true;
}

// A degenerate bulge input has no usable arc, so the
// tessellation must return exactly the two endpoints (the straight chord)
// and never a polyline. Degenerate means: a non-finite bulge (NaN, +Inf,
// -Inf), an invalid chord error tolerance (0, negative, NaN, non-finite),
// or a finite but absurd bulge whose derived arc parameters overflow to
// NaN/Inf (for example 1e300). Every returned point must be finite and
// equal to one of the two endpoints.
TEST_CASE(Bulge_TessellateBulgeDegenerateInputReturnsTwoPoints) {
    const Point2D p1{0.0, 0.0};
    const Point2D p2{10.0, 0.0};
    const double inf = std::numeric_limits<double>::infinity();
    const double nan = std::numeric_limits<double>::quiet_NaN();

    // A non-finite bulge carries no arc information.
    const double non_finite_bulges[3] = {nan, inf, -inf};
    for (const double bulge : non_finite_bulges) {
        const auto pts = Geometry::tessellate_bulge(p1, p2, bulge, 0.01);
        ASSERT_EQ(pts.size(), std::size_t{2});
        ASSERT_TRUE(pts[0].exact_equal(p1));
        ASSERT_TRUE(pts[1].exact_equal(p2));
        for (const auto& pt : pts) {
            ASSERT_TRUE(std::isfinite(pt.x));
            ASSERT_TRUE(std::isfinite(pt.y));
        }
    }

    // An invalid chord error tolerance carries no tessellation request.
    const double bad_tolerances[5] = {0.0, -1.0, nan, inf, -inf};
    for (const double tolerance : bad_tolerances) {
        const auto pts = Geometry::tessellate_bulge(p1, p2, 1.0, tolerance);
        ASSERT_EQ(pts.size(), std::size_t{2});
        ASSERT_TRUE(pts[0].exact_equal(p1));
        ASSERT_TRUE(pts[1].exact_equal(p2));
        for (const auto& pt : pts) {
            ASSERT_TRUE(std::isfinite(pt.x));
            ASSERT_TRUE(std::isfinite(pt.y));
        }
    }

    // A finite but absurd bulge overflows the derived arc parameters to
    // NaN/Inf. It must degrade to the two-point chord, not to undefined
    // values and not to a 257-point straight polyline.
    const auto absurd_pts = Geometry::tessellate_bulge(p1, p2, 1e300, 0.01);
    ASSERT_EQ(absurd_pts.size(), std::size_t{2});
    ASSERT_TRUE(absurd_pts[0].exact_equal(p1));
    ASSERT_TRUE(absurd_pts[1].exact_equal(p2));
    for (const auto& pt : absurd_pts) {
        ASSERT_TRUE(std::isfinite(pt.x));
        ASSERT_TRUE(std::isfinite(pt.y));
    }

    return true;
}
