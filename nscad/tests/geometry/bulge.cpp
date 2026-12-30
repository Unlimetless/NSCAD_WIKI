// NSCAD 2D CAD Kernel - when a bulged polyline segment is an arc. One rule,
// Geometry::bulge_kind, decides it from the sagitta |bulge| * chord / 2
// against the 1 um same-point distance; every bulge consumer
// asks it, so the bounds, the tessellation, the length, the area and the
// stored bulges of one segment agree.
#include "test_framework.h"
#include "kernel.h"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <vector>

using namespace nscad::kernel;

// A sagitta of exactly 1e-6 is the same-point distance: the segment is its
// chord in every consumer.
TEST_CASE(Bulge_SagittaAtDistIsStraight) {
    const Point2D p1{0.0, 0.0};
    const Point2D p2{2.0, 0.0};
    ASSERT_TRUE(Geometry::bulge_kind(p1, p2, 1e-6) == BulgeKind::Straight);
    ASSERT_TRUE(Geometry::bulge_kind(p1, p2, -1e-6) == BulgeKind::Straight);
    BulgeArc arc;
    ASSERT_FALSE(Geometry::bulge_arc(p1, p2, 1e-6, arc));
    ASSERT_NEAR(Geometry::bulge_segment_length(p1, p2, 1e-6), 2.0, 0.0);
    ASSERT_NEAR(Geometry::bulge_segment_area(p1, p2, -1e-6), 0.0, 0.0);
    ASSERT_EQ(Geometry::tessellate_bulge(p1, p2, 1e-6, 1e-9).size(), std::size_t{2});
    const Point2D mid = Geometry::bulge_midpoint(p1, p2, 1e-6);
    ASSERT_TRUE(mid.exact_equal(Point2D{1.0, 0.0}));
    const Bounds2D b = Geometry::arc_segment_bounds(p1, p2, 1e-6);
    ASSERT_NEAR(b.min_pt.x, 0.0, 0.0);
    ASSERT_NEAR(b.max_pt.x, 2.0, 0.0);
    ASSERT_NEAR(b.min_pt.y, 0.0, 0.0);
    ASSERT_NEAR(b.max_pt.y, 0.0, 0.0);
    return true;
}

// A sagitta of 2e-6 is an arc in every consumer.
TEST_CASE(Bulge_SagittaAboveDistIsArc) {
    const Point2D p1{0.0, 0.0};
    const Point2D p2{2.0, 0.0};
    ASSERT_TRUE(Geometry::bulge_kind(p1, p2, 2e-6) == BulgeKind::Arc);
    BulgeArc arc;
    ASSERT_TRUE(Geometry::bulge_arc(p1, p2, 2e-6, arc));
    ASSERT_NEAR(arc.midpoint.y, -2e-6, 1e-15);
    ASSERT_NEAR(Geometry::bulge_segment_length(p1, p2, 2e-6), 2.0 + 16.0 / 3.0 * 1e-12, 1e-15);
    ASSERT_NEAR(Geometry::bulge_segment_area(p1, p2, 2e-6), 8.0 / 3.0 * 1e-6 * (1.0 + 8e-13), 1e-19);
    const double chord_error = 1e-9;
    const std::vector<Point2D> pts = Geometry::tessellate_bulge(p1, p2, 2e-6, chord_error);
    ASSERT_TRUE(pts.size() >= 3);
    ASSERT_TRUE(pts.size() <= 257);
    double min_y = pts[0].y;
    for (const Point2D& p : pts) {
        if (p.y < min_y) {
            min_y = p.y;
        }
    }
    // Deepest sample, not pts[1]. With 45 steps the apex is between samples.
    ASSERT_TRUE(min_y >= -2e-6 - 1e-18);
    ASSERT_TRUE(min_y <= -2e-6 + chord_error);
    const double steps = static_cast<double>(pts.size() - 1);
    const double s = std::sin(std::abs(arc.sweep) / (4.0 * steps));
    const double step_sagitta = 2.0 * arc.radius * s * s;
    ASSERT_TRUE(step_sagitta <= chord_error);
    const Bounds2D b = Geometry::arc_segment_bounds(p1, p2, 2e-6);
    ASSERT_NEAR(b.min_pt.y, -2e-6, 1e-18);
    return true;
}

// A bulge far below any fixed bulge threshold is an arc on a long chord:
// 5e-13 on a chord of 2e7 has a sagitta of 5 um.
TEST_CASE(Bulge_LongChordSmallBulgeIsArc) {
    const Point2D p1{-1e7, 0.0};
    const Point2D p2{1e7, 0.0};
    ASSERT_TRUE(Geometry::bulge_kind(p1, p2, 5e-13) == BulgeKind::Arc);
    BulgeArc arc;
    ASSERT_TRUE(Geometry::bulge_arc(p1, p2, 5e-13, arc));
    ASSERT_NEAR(arc.midpoint.x, 0.0, 1e-9);
    ASSERT_NEAR(arc.midpoint.y, -5e-6, 1e-12);
    ASSERT_NEAR(Geometry::bulge_segment_length(p1, p2, 5e-13), 2e7, 1e-8);
    ASSERT_NEAR(Geometry::bulge_segment_area(p1, p2, 5e-13), 200.0 / 3.0, 1e-10);
    return true;
}

// Bulge 1e-12 on a chord of 2 (sagitta 1e-12) is straight in the
// tessellation and the entity bounds, and both add calls store it as given.
TEST_CASE(Bulge_EveryCheckAgrees) {
    const std::vector<Point2D> pts{{0.0, 0.0}, {2.0, 0.0}, {2.0, 2.0}};
    const std::vector<double> bgs{1e-12, 0.0, 0.0};
    ASSERT_TRUE(Geometry::bulge_kind(pts[0], pts[1], 1e-12) == BulgeKind::Straight);
    ASSERT_EQ(Geometry::tessellate_polyline(pts, bgs, false, 1e-9).size(), std::size_t{3});
    CadDatabase db;
    const uint64_t a = db.add_polyline(pts, bgs, false);
    ASSERT_TRUE(a != 0);
    const Bounds2D b = db.get_entity(a)->bounds(&db);
    ASSERT_NEAR(b.min_pt.y, 0.0, 0.0);
    ASSERT_NEAR(b.max_pt.x, 2.0, 0.0);
    std::vector<Vertex2D> vs;
    for (std::size_t i = 0; i < pts.size(); ++i) vs.push_back(Vertex2D{pts[i], bgs[i]});
    const uint64_t v = db.add_polyline_vertices(vs, false);
    ASSERT_TRUE(v != 0);
    ASSERT_EQ(db.get_entity(v)->bulges().size(), std::size_t{3});
    ASSERT_NEAR(db.get_entity(v)->bulges()[0], 1e-12, 0.0);
    return true;
}

// Vertices whose bulges are all zero (either sign) store no bulge list.
TEST_CASE(Bulge_AllZeroVerticesStoreNoBulges) {
    CadDatabase db;
    const std::vector<Vertex2D> vs{Vertex2D{{0.0, 0.0}, 0.0}, Vertex2D{{2.0, 0.0}, -0.0},
                                   Vertex2D{{2.0, 2.0}, 0.0}};
    const uint64_t id = db.add_polyline_vertices(vs, false);
    ASSERT_TRUE(id != 0);
    ASSERT_TRUE(db.get_entity(id)->bulges().empty());
    return true;
}

// Bounds and points of a flat arc come from the chord frame: on a
// chord of 2e7 with bulge 1e-9 (sagitta 0.01, radius 5e15) a point taken
// from the centre was off by about u r, near 0.5.
TEST_CASE(FlatArc_BoundsContainApexOnLongChord) {
    const Point2D p1{-1e7, 0.0};
    const Point2D p2{1e7, 0.0};
    const Bounds2D b = Geometry::arc_segment_bounds(p1, p2, 1e-9);
    ASSERT_NEAR(b.min_pt.y, -0.01, 1e-12);
    ASSERT_NEAR(b.max_pt.y, 0.0, 0.0);
    ASSERT_NEAR(b.min_pt.x, -1e7, 0.0);
    ASSERT_NEAR(b.max_pt.x, 1e7, 0.0);
    const Bounds2D up = Geometry::arc_segment_bounds(p1, p2, -1e-9);
    ASSERT_NEAR(up.max_pt.y, 0.01, 1e-12);
    ASSERT_NEAR(up.min_pt.y, 0.0, 0.0);
    return true;
}

// Every tessellated point lies on the arc: its depth below the chord is
// s - x x / (r + sqrt(r r - x x)) at the offset x from the chord midpoint.
TEST_CASE(FlatArc_TessellatedPointsOnArc) {
    struct Case {
        double c;
        double bulge;
        double tol;
    };
    for (const Case& k : {Case{2e7, 1e-9, 1e-3}, Case{2.0, 2e-6, 1e-9}, Case{2.0, 0.5, 1e-6}}) {
        const Point2D p1{-0.5 * k.c, 0.0};
        const Point2D p2{0.5 * k.c, 0.0};
        const double s = 0.5 * k.bulge * k.c;
        const double r = k.c * (1.0 + k.bulge * k.bulge) / (4.0 * k.bulge);
        const std::vector<Point2D> pts = Geometry::tessellate_bulge(p1, p2, k.bulge, k.tol);
        ASSERT_TRUE(pts.size() >= 3);
        for (const Point2D& p : pts) {
            const double depth = s - p.x * p.x / (r + std::sqrt(r * r - p.x * p.x));
            ASSERT_NEAR(p.y, -depth, 1e-12 * std::max(1.0, k.c * 1e-6));
        }
    }
    return true;
}

// The box of an arc turned by quarter turns is the turned box: the extreme
// directions follow the chord frame, also where an endpoint is extreme.
TEST_CASE(FlatArc_BoundsFollowQuarterTurns) {
    struct Case {
        double bulge;
        Bounds2D box;
    };
    const Case cases[] = {{1.0, Bounds2D{{0.0, -1.0}, {2.0, 0.0}}},
                          {2.0, Bounds2D{{-0.25, -2.0}, {2.25, 0.0}}},
                          {-0.5, Bounds2D{{0.0, 0.0}, {2.0, 0.5}}}};
    for (const Case& k : cases) {
        Point2D a{0.0, 0.0};
        Point2D e{2.0, 0.0};
        Bounds2D want = k.box;
        for (int q = 0; q < 4; ++q) {
            const Bounds2D got = Geometry::arc_segment_bounds(a, e, k.bulge);
            ASSERT_NEAR(got.min_pt.x, want.min_pt.x, 1e-12);
            ASSERT_NEAR(got.min_pt.y, want.min_pt.y, 1e-12);
            ASSERT_NEAR(got.max_pt.x, want.max_pt.x, 1e-12);
            ASSERT_NEAR(got.max_pt.y, want.max_pt.y, 1e-12);
            a = Point2D{-a.y, a.x};
            e = Point2D{-e.y, e.x};
            want = Bounds2D{{-want.max_pt.y, want.min_pt.x}, {-want.min_pt.y, want.max_pt.x}};
        }
    }
    return true;
}

// The coordinate envelope check of a polyline uses the true box: on a
// chord of 1.8e7 just under the top of the range, an arc rising 0.004 stays
// inside and one rising 0.01 leaves it.
TEST_CASE(FlatArc_EnvelopeCheckUsesTrueBox) {
    const double y = policy::MAX_COORDINATE - 0.005;
    const std::vector<Point2D> pts{{-9e6, y}, {9e6, y}};
    CadDatabase db;
    ASSERT_TRUE(db.add_polyline(pts, {-2.0 * 0.004 / 1.8e7, 0.0}, false) != 0);
    ASSERT_EQ(db.add_polyline(pts, {-2.0 * 0.01 / 1.8e7, 0.0}, false), uint64_t{0});
    ASSERT_EQ(db.last_error(), KernelError::CoordinateOutOfRange);
    return true;
}

// bulge_segment_area switches from the series to t - sin t at
// t = 0.01. Both sides agree with the series (exact to double precision
// there) within the direct form's loss, 6 u / t^2, about 6.7e-12.
TEST_CASE(Bulge_SegmentAreaContinuousAtSeriesSwitch) {
    const Point2D p1{-1.0, 0.0};
    const Point2D p2{1.0, 0.0};
    for (const double t : {0.01 * (1.0 - 1e-12), 0.01 * (1.0 + 1e-12)}) {
        const double b = std::tan(t / 4.0);
        const double sweep = 4.0 * std::atan(b);
        const double r = 1.0 / std::sin(sweep / 2.0);
        const double t2 = sweep * sweep;
        const double series = sweep * t2 / 6.0 * (1.0 - t2 / 20.0 * (1.0 - t2 / 42.0 * (1.0 - t2 / 72.0)));
        const double expect = 0.5 * r * r * series;
        const double area = Geometry::bulge_segment_area(p1, p2, b);
        ASSERT_NEAR(area / expect, 1.0, 1e-11);
    }
    return true;
}

// The default chord error is the named policy value.
TEST_CASE(Bulge_TessellationDefaultIsPolicyChordError) {
    ASSERT_NEAR(policy::TESSELLATION_CHORD_ERROR, 0.01, 0.0);
    const Point2D p1{0.0, 0.0};
    const Point2D p2{10.0, 0.0};
    const auto dflt = Geometry::tessellate_bulge(p1, p2, 0.5);
    const auto named = Geometry::tessellate_bulge(p1, p2, 0.5, policy::TESSELLATION_CHORD_ERROR);
    ASSERT_EQ(dflt.size(), named.size());
    for (std::size_t i = 0; i < dflt.size(); ++i) {
        ASSERT_NEAR(dflt[i].x, named[i].x, 0.0);
        ASSERT_NEAR(dflt[i].y, named[i].y, 0.0);
    }
    const auto coarse = Geometry::tessellate_bulge(p1, p2, 0.5, 0.1);
    ASSERT_TRUE(coarse.size() < dflt.size());
    return true;
}

// Below the 256-step cap, tessellation sagitta stays within the chord error.
// At the cap (quarter circle, R = 1e8 m) the documented cap applies.
// Sagitta uses 2*R*sin(delta/4)^2 so a large radius does not cancel.
TEST_CASE(TessellateBulge_ChordErrorHoldsBelowStepCap) {
    const double chord_error = policy::TESSELLATION_CHORD_ERROR;
    auto sagitta = [](double radius, double sweep, std::size_t steps) {
        const double s = std::sin(sweep / (4.0 * static_cast<double>(steps)));
        return 2.0 * radius * s * s;
    };

    {
        const double radius = 1000.0;
        const double sweep = PI / 2.0;
        const double half = radius / std::sqrt(2.0);
        const Point2D p1{-half, 0.0};
        const Point2D p2{half, 0.0};
        const double bulge = std::tan(sweep / 4.0);
        Point2D center;
        double got_r = 0.0, a0 = 0.0, a1 = 0.0;
        ASSERT_TRUE(Geometry::bulge_to_arc(p1, p2, bulge, center, got_r, a0, a1));
        ASSERT_NEAR(got_r, radius, 1e-6);
        const auto pts = Geometry::tessellate_bulge(p1, p2, bulge, chord_error);
        ASSERT_TRUE(pts.size() >= 3);
        ASSERT_TRUE(pts.size() <= 256);
        ASSERT_TRUE(sagitta(got_r, sweep, pts.size() - 1) <= chord_error + 1e-9);
    }

    {
        const double radius = 1e8;
        const double sweep = 0.005;
        const double half = radius * std::sin(sweep / 2.0);
        const Point2D p1{-half, 0.0};
        const Point2D p2{half, 0.0};
        const double bulge = std::tan(sweep / 4.0);
        Point2D center;
        double got_r = 0.0, a0 = 0.0, a1 = 0.0;
        ASSERT_TRUE(Geometry::bulge_to_arc(p1, p2, bulge, center, got_r, a0, a1));
        ASSERT_NEAR(got_r, radius, 1.0);
        const auto pts = Geometry::tessellate_bulge(p1, p2, bulge, chord_error);
        ASSERT_TRUE(pts.size() >= 3);
        ASSERT_TRUE(pts.size() <= 256);
        ASSERT_TRUE(sagitta(got_r, sweep, pts.size() - 1) <= chord_error + 1e-9);
    }

    {
        const double radius = 1e8;
        const double sweep = PI / 2.0;
        const double half = radius / std::sqrt(2.0);
        const Point2D p1{-half, 0.0};
        const Point2D p2{half, 0.0};
        const double bulge = std::tan(sweep / 4.0);
        const auto pts = Geometry::tessellate_bulge(p1, p2, bulge, chord_error);
        ASSERT_EQ(pts.size(), std::size_t{257});
    }
    return true;
}

TEST_CASE(TessellateBulge_LargeRadiusAvoidsCancellation) {
    // Chord 1e8 m, bulge 2e-7 => R ~ 1.25e14 m, sweep ~ 8e-7 rad.
    // With max_chord_error = 0.01 m, 1 - e/R suffers cancellation in double
    // (old acos gave 27 steps / size 28, sagitta ~ 0.0137 m > 0.01 m);
    // the half-angle asin(sqrt(0.5 * (e / R))) gives 32 steps (size 33) and
    // sagitta ~ 0.00977 m <= 0.01 m.
    // With max_chord_error = 1e-300, underflow hits the 256-step cap (size 257)
    // rather than falling back to coarse PI/16 (size 3).
    const Point2D p1{-5e7, 0.0};
    const Point2D p2{ 5e7, 0.0};
    const double bulge = 2e-7;
    const double chord_error = policy::TESSELLATION_CHORD_ERROR;

    Point2D center;
    double radius = 0.0, a0 = 0.0, a1 = 0.0;
    ASSERT_TRUE(Geometry::bulge_to_arc(p1, p2, bulge, center, radius, a0, a1));
    const double sweep = 4.0 * std::atan(bulge);

    const auto pts = Geometry::tessellate_bulge(p1, p2, bulge, chord_error);
    ASSERT_EQ(pts.size(), std::size_t{33});
    const double s = std::sin(sweep / (4.0 * static_cast<double>(pts.size() - 1)));
    const double sagitta = 2.0 * radius * s * s;
    ASSERT_TRUE(sagitta <= chord_error);

    const auto capped = Geometry::tessellate_bulge(p1, p2, bulge, 1e-300);
    ASSERT_EQ(capped.size(), std::size_t{257});
    return true;
}

TEST_CASE(Bulge_OneVertexAndABrokenBulgeAreRefused) {
    CadDatabase db;
    ASSERT_EQ(db.add_polyline_vertices({Vertex2D{{1.0, 2.0}, 0.0}}, false), std::uint64_t{0});
    ASSERT_EQ(db.last_error(), KernelError::DegeneratePolyline);
    const double nan = std::numeric_limits<double>::quiet_NaN();
    ASSERT_EQ(db.add_polyline_vertices({Vertex2D{{0.0, 0.0}, nan}, Vertex2D{{10.0, 0.0}, 0.0}}, false),
              std::uint64_t{0});
    ASSERT_EQ(db.last_error(), KernelError::InvalidCoordinates);
    ASSERT_EQ(db.size(), std::size_t{0});

    const uint64_t id = db.add_polyline_vertices(
        {Vertex2D{{0.0, 0.0}, 0.0}, Vertex2D{{10.0, 0.0}, 0.0}}, false);
    ASSERT_TRUE(id > 0);
    ASSERT_EQ(db.get_entity(id)->points().size(), std::size_t{2});
    ASSERT_NEAR(db.get_entity(id)->points()[1].x, 10.0, 1e-9);
    ASSERT_NEAR(db.get_entity(id)->points()[1].y, 0.0, 1e-9);
    return true;
}

// A chord from (1e308, 0) to (-1e308, 0) overflows. It is not an arc.
TEST_CASE(Bulge_AChordThatOverflowsIsNotAnArc) {
    const Point2D west{1.0e308, 0.0};
    const Point2D east{-1.0e308, 0.0};
    ASSERT_EQ(Geometry::bulge_kind(west, east, 1.0), BulgeKind::Degenerate);
    ASSERT_EQ(Geometry::bulge_kind(Point2D{0.0, 0.0}, Point2D{10.0, 0.0}, 1.0), BulgeKind::Arc);
    return true;
}

// is_arc_bulge is true only when bulge_kind is Arc. A NaN bulge is not an
// arc, and the midpoint of that input is quiet NaN.
TEST_CASE(Bulge_IsArcBulgeMatchesKind) {
    const Point2D p1{0.0, 0.0};
    const Point2D p2{2.0, 0.0};
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double inf = std::numeric_limits<double>::infinity();

    ASSERT_FALSE(Geometry::is_arc_bulge(p1, p2, 0.0));
    ASSERT_TRUE(Geometry::bulge_kind(p1, p2, 0.0) == BulgeKind::Straight);
    ASSERT_FALSE(Geometry::is_arc_bulge(p1, p2, 1e-6));
    ASSERT_TRUE(Geometry::bulge_kind(p1, p2, 1e-6) == BulgeKind::Straight);
    ASSERT_TRUE(Geometry::is_arc_bulge(p1, p2, 1.0));
    ASSERT_TRUE(Geometry::bulge_kind(p1, p2, 1.0) == BulgeKind::Arc);
    ASSERT_TRUE(Geometry::is_arc_bulge(p1, p2, -1.0));
    ASSERT_TRUE(Geometry::is_arc_bulge(p1, p2, 2e-6));

    ASSERT_FALSE(Geometry::is_arc_bulge(Point2D{0.0, 0.0}, Point2D{1e-6, 0.0}, 3.0));
    ASSERT_TRUE(Geometry::bulge_kind(Point2D{0.0, 0.0}, Point2D{1e-6, 0.0}, 3.0) == BulgeKind::Degenerate);
    ASSERT_FALSE(Geometry::is_arc_bulge(Point2D{1.0e308, 0.0}, Point2D{-1.0e308, 0.0}, 1.0));
    ASSERT_TRUE(Geometry::bulge_kind(Point2D{1.0e308, 0.0}, Point2D{-1.0e308, 0.0}, 1.0) == BulgeKind::Degenerate);

    ASSERT_FALSE(Geometry::is_arc_bulge(p1, p2, nan));
    ASSERT_TRUE(Geometry::bulge_kind(p1, p2, nan) == BulgeKind::Degenerate);
    ASSERT_FALSE(Geometry::is_arc_bulge(p1, p2, inf));
    ASSERT_FALSE(Geometry::is_arc_bulge(p1, p2, -inf));
    ASSERT_FALSE(Geometry::is_arc_bulge(Point2D{nan, 0.0}, p2, 1.0));
    ASSERT_FALSE(Geometry::is_arc_bulge(p1, Point2D{2.0, inf}, 1.0));

    const Point2D nan_mid = Geometry::bulge_midpoint(p1, p2, nan);
    ASSERT_TRUE(std::isnan(nan_mid.x) && std::isnan(nan_mid.y));
    ASSERT_TRUE(std::isnan(Geometry::bulge_segment_length(p1, p2, nan)));
    return true;
}
