// NSCAD 2D CAD Kernel - the bulge of a polyline segment as an arc
//
// DXF group 42 stores a polyline segment from p1 to p2 as
// bulge = tan(sweep / 4): 0 is straight, 1 a semicircle, and a positive
// bulge runs counter-clockwise from p1 to p2, so its arc lies to the right
// of p1 to p2. Geometry::bulge_to_arc put the centre on the wrong side of
// the chord. That changes nothing for a semicircle (the centre is the chord
// midpoint), but for any other bulge the arc did not pass through p2, and
// arc_segment_bounds, tessellate_bulge and the bounds of a polyline used
// that wrong circle. For (0, 0) to (2, 0) with bulge 0.5 the centre came out
// as (1, -0.75) instead of (1, 0.75).
//
// Geometry::bulge_arc is now the one formula of the kernel. The expected
// values below are worked out by hand for the chord (0, 0) to (2, 0) and
// carried to other chords by a rotation, a uniform scale and a shift,
// which keep the bulge of a segment.
#include "test_framework.h"
#include "kernel.h"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <limits>
#include <vector>

using namespace nscad::kernel;

namespace {

// The arc of a bulge on the chord (0, 0) to (2, 0), worked out by hand:
// sagitta b, radius (1 + b b) / (2 |b|), centre y (1 - b b) / (2 b).
struct EastArc {
    double bulge;
    double center_y;
    double radius;
    double apex_y;   // the arc midpoint is (1, apex_y)
    double min_x;
    double max_x;
    double min_y;
    double max_y;
};

constexpr EastArc kArcs[] = {
    {0.5, 0.75, 1.25, -0.5, 0.0, 2.0, -0.5, 0.0},
    {-0.5, -0.75, 1.25, 0.5, 0.0, 2.0, 0.0, 0.5},
    {1.0, 0.0, 1.0, -1.0, 0.0, 2.0, -1.0, 0.0},
    {-1.0, 0.0, 1.0, 1.0, 0.0, 2.0, 0.0, 1.0},
    {2.0, -0.75, 1.25, -2.0, -0.25, 2.25, -2.0, 0.0},
    {-2.0, 0.75, 1.25, 2.0, -0.25, 2.25, 0.0, 2.0},
    {0.1, 4.95, 5.05, -0.1, 0.0, 2.0, -0.1, 0.0},
    {-0.1, -4.95, 5.05, 0.1, 0.0, 2.0, 0.0, 0.1},
    {1e-5, 49999.999995, 50000.000005, -1e-5, 0.0, 2.0, -1e-5, 0.0},
    {-1e-5, -49999.999995, 50000.000005, 1e-5, 0.0, 2.0, 0.0, 1e-5},
    {1e3, -499.9995, 500.0005, -1e3, -499.0005, 501.0005, -1e3, 0.0},
    {-1e3, 499.9995, 500.0005, 1e3, -499.0005, 501.0005, 0.0, 1e3},
};

// A rotation by quarter turns, a uniform scale and a shift. It keeps the
// bulge of a segment and maps an axis-aligned box to one.
struct Frame {
    int quarter_turns;
    double scale;
    double dx;
    double dy;

    [[nodiscard]] Point2D map(const Point2D& p) const {
        Point2D r = p;
        for (int k = 0; k < quarter_turns; ++k) r = Point2D{-r.y, r.x};
        return Point2D{r.x * scale + dx, r.y * scale + dy};
    }
    [[nodiscard]] double tol(double size) const {
        return 1e-11 * (scale * std::max(2.0, size) + std::abs(dx) + std::abs(dy));
    }
};

constexpr Frame kFrames[] = {
    {0, 1.0, 0.0, 0.0},     // east from the origin
    {1, 1.0, 5.0, -3.0},    // north
    {2, 1.0, -7.0, 2.0},    // west
    {3, 3.0, 100.0, 100.0}, // south, three times as long
    {1, 0.25, 1e5, -2e5},   // short chord far from the origin
};

[[nodiscard]] bool near_pt(const Point2D& got, const Point2D& want, double tol) {
    return std::abs(got.x - want.x) <= tol && std::abs(got.y - want.y) <= tol;
}

[[nodiscard]] Point2D on_circle(const Point2D& c, double r, double angle) {
    return Point2D{c.x + r * std::cos(angle), c.y + r * std::sin(angle)};
}

} // namespace

// Centre, radius and sweep of bulge_to_arc, and both ends of the arc
// lying on p1 and p2. The old centre was on the wrong side of the chord,
// so for every bulge other than 1 and -1 the arc missed p2.
TEST_CASE(BulgeToArc_CentreRadiusAndEndsOnEveryChord) {
    for (const Frame& f : kFrames) {
        for (const EastArc& a : kArcs) {
            const Point2D p1 = f.map({0.0, 0.0});
            const Point2D p2 = f.map({2.0, 0.0});
            Point2D c;
            double r = 0.0;
            double start = 0.0;
            double end = 0.0;
            ASSERT_TRUE(Geometry::bulge_to_arc(p1, p2, a.bulge, c, r, start, end));
            const double tol = f.tol(a.radius);
            ASSERT_TRUE(near_pt(c, f.map({1.0, a.center_y}), tol));
            ASSERT_NEAR(r, a.radius * f.scale, tol);
            ASSERT_TRUE(start >= 0.0 && start < TWO_PI && end >= 0.0 && end < TWO_PI);
            ASSERT_TRUE(near_pt(on_circle(c, r, start), p1, tol));
            ASSERT_TRUE(near_pt(on_circle(c, r, end), p2, tol));
        }
    }
    return true;
}

// The sweep is 4 atan(bulge): pi for a semicircle, and a bulge of 2 is the
// major arc of the chord whose minor arc has bulge 0.5.
TEST_CASE(BulgeArc_SweepAndMidpointAreOnTheArc) {
    const double sweep_half = 1.8545904360032244; // 4 atan(0.5)
    BulgeArc arc;
    ASSERT_TRUE(Geometry::bulge_arc({0.0, 0.0}, {2.0, 0.0}, 1.0, arc));
    ASSERT_NEAR(arc.sweep, PI, 1e-15);
    ASSERT_TRUE(Geometry::bulge_arc({0.0, 0.0}, {2.0, 0.0}, 0.5, arc));
    ASSERT_NEAR(arc.sweep, sweep_half, 1e-15);
    ASSERT_TRUE(Geometry::bulge_arc({0.0, 0.0}, {2.0, 0.0}, -2.0, arc));
    ASSERT_NEAR(arc.sweep, sweep_half - TWO_PI, 1e-14);

    for (const Frame& f : kFrames) {
        for (const EastArc& a : kArcs) {
            ASSERT_TRUE(Geometry::bulge_arc(f.map({0.0, 0.0}), f.map({2.0, 0.0}), a.bulge, arc));
            const double tol = f.tol(a.radius);
            ASSERT_TRUE(near_pt(arc.center, f.map({1.0, a.center_y}), tol));
            ASSERT_NEAR(arc.radius, a.radius * f.scale, tol);
            ASSERT_NEAR(arc.sweep, 4.0 * std::atan(a.bulge), 1e-14);
            ASSERT_TRUE(near_pt(arc.midpoint, f.map({1.0, a.apex_y}), f.tol(std::abs(a.apex_y))));
            ASSERT_TRUE(near_pt(on_circle(arc.center, arc.radius, arc.start_angle + 0.5 * arc.sweep),
                                arc.midpoint, tol));
            ASSERT_TRUE(near_pt(Geometry::bulge_midpoint(f.map({0.0, 0.0}), f.map({2.0, 0.0}), a.bulge),
                                arc.midpoint, 0.0));
        }
    }
    return true;
}

// The tight box of every arc. The old box was the box of the wrong circle.
TEST_CASE(ArcSegmentBounds_ExactBoxOnEveryChord) {
    for (const Frame& f : kFrames) {
        for (const EastArc& a : kArcs) {
            const Bounds2D b = Geometry::arc_segment_bounds(f.map({0.0, 0.0}), f.map({2.0, 0.0}), a.bulge);
            const Point2D c1 = f.map({a.min_x, a.min_y});
            const Point2D c2 = f.map({a.max_x, a.max_y});
            const double tol = f.tol(a.radius);
            ASSERT_FALSE(b.is_empty());
            ASSERT_NEAR(b.min_pt.x, std::min(c1.x, c2.x), tol);
            ASSERT_NEAR(b.min_pt.y, std::min(c1.y, c2.y), tol);
            ASSERT_NEAR(b.max_pt.x, std::max(c1.x, c2.x), tol);
            ASSERT_NEAR(b.max_pt.y, std::max(c1.y, c2.y), tol);
        }
    }
    // The semicircle box is exact: its cardinal points are not taken from
    // cos and sin, whose PI value left 1.2e-16 above the chord.
    const Bounds2D semi = Geometry::arc_segment_bounds({0.0, 0.0}, {2.0, 0.0}, 1.0);
    ASSERT_TRUE(near_pt(semi.min_pt, {0.0, -1.0}, 0.0) && near_pt(semi.max_pt, {2.0, 0.0}, 0.0));
    return true;
}

// Every tessellation starts at p1 and ends at p2 exactly, lies on the
// circle, stays on the arc side of the chord and fills the tight box up to
// the sagitta of one step. The old points left the chord on the far side.
TEST_CASE(TessellateBulge_PointsOnTheArcAndItsSide) {
    for (const Frame& f : kFrames) {
        for (const EastArc& a : kArcs) {
            const Point2D p1 = f.map({0.0, 0.0});
            const Point2D p2 = f.map({2.0, 0.0});
            const std::vector<Point2D> pts = Geometry::tessellate_bulge(p1, p2, a.bulge);
            ASSERT_TRUE(pts.size() >= 3u);
            ASSERT_TRUE(near_pt(pts.front(), p1, 0.0) && near_pt(pts.back(), p2, 0.0));
            const Point2D c = f.map({1.0, a.center_y});
            const double r = a.radius * f.scale;
            const double tol = f.tol(a.radius);
            Bounds2D box;
            for (std::size_t i = 0; i < pts.size(); ++i) {
                box.expand(pts[i]);
                ASSERT_NEAR(pts[i].distance_to(c), r, tol);
                if (i == 0 || i + 1 == pts.size()) continue;
                // Right of p1 to p2 for a positive bulge.
                const double side = (p2 - p1).cross(pts[i] - p1);
                ASSERT_TRUE(a.bulge > 0.0 ? side < 0.0 : side > 0.0);
            }
            const double step = std::abs(4.0 * std::atan(a.bulge)) / static_cast<double>(pts.size() - 1);
            const double sag = r * (1.0 - std::cos(0.5 * step)) + tol;
            const Bounds2D tight = Geometry::arc_segment_bounds(p1, p2, a.bulge);
            ASSERT_TRUE(box.min_pt.x >= tight.min_pt.x - tol && box.min_pt.x <= tight.min_pt.x + sag);
            ASSERT_TRUE(box.min_pt.y >= tight.min_pt.y - tol && box.min_pt.y <= tight.min_pt.y + sag);
            ASSERT_TRUE(box.max_pt.x <= tight.max_pt.x + tol && box.max_pt.x >= tight.max_pt.x - sag);
            ASSERT_TRUE(box.max_pt.y <= tight.max_pt.y + tol && box.max_pt.y >= tight.max_pt.y - sag);
        }
    }
    return true;
}

// Arc length r times the sweep: pi for the semicircle on a chord of 2,
// 1.25 times 4 atan(0.5) for bulge 0.5 and the chord for no bulge.
TEST_CASE(BulgeSegmentLength_ClosedForm) {
    const Point2D p1{0.0, 0.0};
    const Point2D p2{2.0, 0.0};
    ASSERT_NEAR(Geometry::bulge_segment_length(p1, p2, 1.0), PI, 1e-15);
    ASSERT_NEAR(Geometry::bulge_segment_length(p1, p2, -1.0), PI, 1e-15);
    ASSERT_NEAR(Geometry::bulge_segment_length(p1, p2, 0.5), 2.3182380450040305, 1e-15);
    ASSERT_NEAR(Geometry::bulge_segment_length(p1, p2, 2.0), 1.25 * (TWO_PI - 1.8545904360032244), 1e-14);
    // Small bulge: chord times 1 + 8/3 (h / c) squared with sagitta h. At
    // bulge 1e-6 the sagitta is 1e-6, the same-point distance: straight.
    ASSERT_NEAR(Geometry::bulge_segment_length(p1, p2, 2e-6), 2.0 + 16.0 / 3.0 * 1e-12, 1e-15);
    ASSERT_NEAR(Geometry::bulge_segment_length(p1, p2, 1e-6), 2.0, 0.0);
    ASSERT_NEAR(Geometry::bulge_segment_length(p1, p2, 0.0), 2.0, 0.0);
    ASSERT_NEAR(Geometry::bulge_segment_length({1.0, 1.0}, {4.0, 5.0}, 0.0), 5.0, 0.0);
    for (const Frame& f : kFrames) {
        for (const EastArc& a : kArcs) {
            const double len = Geometry::bulge_segment_length(f.map({0.0, 0.0}), f.map({2.0, 0.0}), a.bulge);
            ASSERT_NEAR(len, a.radius * f.scale * std::abs(4.0 * std::atan(a.bulge)), f.tol(a.radius));
        }
    }
    return true;
}

// Signed area of a closed bulged ring against the closed form: two
// semicircles on (0, 0) to (2, 0) are the unit disc, and the square of
// side 2 gains or loses the segment on its bottom edge.
TEST_CASE(BulgeRingSignedArea_ClosedForm) {
    const std::vector<Point2D> donut{{0.0, 0.0}, {2.0, 0.0}};
    ASSERT_NEAR(Geometry::bulge_ring_signed_area(donut, std::vector<double>{1.0, 1.0}), PI, 1e-15);
    ASSERT_NEAR(Geometry::bulge_ring_signed_area(donut, std::vector<double>{-1.0, -1.0}), -PI, 1e-15);

    const std::vector<Point2D> square{{0.0, 0.0}, {2.0, 0.0}, {2.0, 2.0}, {0.0, 2.0}};
    const auto area = [&](double b) {
        return Geometry::bulge_ring_signed_area(square, std::vector<double>{b, 0.0, 0.0, 0.0});
    };
    ASSERT_NEAR(area(0.0), 4.0, 0.0);
    ASSERT_NEAR(Geometry::bulge_ring_signed_area(square, {}), 4.0, 0.0);
    ASSERT_NEAR(area(1.0), 4.0 + PI / 2.0, 1e-14);
    ASSERT_NEAR(area(-1.0), 4.0 - PI / 2.0, 1e-14);
    // r = 1.25 and sin(4 atan(0.5)) = 0.96: segment 0.78125 (t - 0.96).
    ASSERT_NEAR(area(0.5), 4.0 + 0.78125 * (1.8545904360032244 - 0.96), 1e-14);
    ASSERT_NEAR(area(2.0), 4.0 + 0.78125 * (TWO_PI - 1.8545904360032244 + 0.96), 1e-14);
    // Small bulge: 2/3 chord times sagitta, times 1 + bulge squared / 5.
    // At bulge 1e-6 the sagitta is 1e-6: straight, no area.
    ASSERT_NEAR(Geometry::bulge_segment_area({0.0, 0.0}, {2.0, 0.0}, 2e-6), 8.0 / 3.0 * 1e-6 * (1.0 + 8e-13), 1e-19);
    ASSERT_NEAR(Geometry::bulge_segment_area({0.0, 0.0}, {2.0, 0.0}, -2e-6), -8.0 / 3.0 * 1e-6 * (1.0 + 8e-13), 1e-19);
    ASSERT_NEAR(Geometry::bulge_segment_area({0.0, 0.0}, {2.0, 0.0}, 1e-6), 0.0, 0.0);

    // b and 1 / b are the two arcs of one circle: their segments add up to
    // the disc.
    for (const Frame& f : kFrames) {
        for (const EastArc& a : kArcs) {
            const Point2D p1 = f.map({0.0, 0.0});
            const Point2D p2 = f.map({2.0, 0.0});
            const double r = a.radius * f.scale;
            const double sum = Geometry::bulge_segment_area(p1, p2, a.bulge) +
                               Geometry::bulge_segment_area(p1, p2, 1.0 / a.bulge);
            ASSERT_NEAR(std::abs(sum), PI * r * r, 1e-12 * PI * r * r);
            ASSERT_TRUE(a.bulge > 0.0 ? sum > 0.0 : sum < 0.0);
        }
    }
    return true;
}

// tessellate_polyline keeps every vertex in order, does not repeat the
// first point of a closed ring and leaves a straight polyline as it is.
TEST_CASE(TessellatePolyline_VerticesAndClosedRing) {
    const std::vector<Point2D> square{{0.0, 0.0}, {2.0, 0.0}, {2.0, 2.0}, {0.0, 2.0}};
    const std::vector<Point2D> none;
    const std::vector<double> no_bulge;
    ASSERT_TRUE(Geometry::tessellate_polyline(none, no_bulge, false, 1.0).empty());
    const std::vector<Point2D> one{{3.0, 4.0}};
    const std::vector<double> one_bulge{1.0};
    ASSERT_NEAR(Geometry::bulge_ring_signed_area(one, one_bulge), 0.0, 0.0);

    const std::vector<Point2D> same = Geometry::tessellate_polyline(square, {}, true);
    ASSERT_EQ(same.size(), square.size());
    for (std::size_t i = 0; i < square.size(); ++i) ASSERT_TRUE(near_pt(same[i], square[i], 0.0));

    for (const bool closed : {true, false}) {
        // Both arcs bow out of the square; the fourth bulge is missing.
        const std::vector<double> bulges{0.5, 0.0, 1.0};
        const std::vector<Point2D> ring = Geometry::tessellate_polyline(square, bulges, closed);
        ASSERT_TRUE(near_pt(ring.front(), square[0], 0.0));
        ASSERT_FALSE(closed && near_pt(ring.back(), square[0], 0.0));
        ASSERT_TRUE(closed || near_pt(ring.back(), square[3], 0.0));
        std::size_t next = 1;
        for (const Point2D& pt : ring) {
            if (next < square.size() && near_pt(pt, square[next], 0.0)) ++next;
        }
        ASSERT_EQ(next, square.size());
        if (closed) {
            // The chords of an arc cut off at most the default chord error
            // 0.01 over its length.
            const double want = Geometry::bulge_ring_signed_area(square, bulges);
            const double got = Geometry::signed_area(ring);
            const double arcs = Geometry::bulge_segment_length(square[0], square[1], 0.5) +
                                Geometry::bulge_segment_length(square[2], square[3], 1.0);
            ASSERT_TRUE(got < want && want - got <= 0.01 * arcs);
        }
    }
    return true;
}

// No arc: no bulge, a sagitta of at most 1e-6, or a zero chord. A finite
// Straight segment keeps the chord midpoint. A NaN bulge is not a finite
// chord fallback: the midpoint and the length are quiet NaN.
TEST_CASE(BulgeArc_NoArcCases) {
    BulgeArc arc;
    arc.radius = 7.0;
    ASSERT_FALSE(Geometry::bulge_arc({0.0, 0.0}, {2.0, 0.0}, 0.0, arc));
    ASSERT_FALSE(Geometry::bulge_arc({0.0, 0.0}, {2.0, 0.0}, 1e-13, arc));
    ASSERT_FALSE(Geometry::bulge_arc({1.0, 1.0}, {1.0, 1.0}, 1.0, arc));
    ASSERT_FALSE(Geometry::bulge_arc({0.0, 0.0}, {2.0, 0.0}, 1e300, arc));
    ASSERT_FALSE(Geometry::bulge_arc({0.0, 0.0}, {2.0, 0.0}, std::nan(""), arc));
    ASSERT_NEAR(arc.radius, 7.0, 0.0);
    ASSERT_TRUE(near_pt(Geometry::bulge_midpoint({0.0, 0.0}, {2.0, 4.0}, 1e-13), {1.0, 2.0}, 0.0));
    ASSERT_NEAR(Geometry::bulge_segment_area({0.0, 0.0}, {2.0, 0.0}, 0.0), 0.0, 0.0);
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const Point2D nan_mid = Geometry::bulge_midpoint({0.0, 0.0}, {2.0, 0.0}, nan);
    ASSERT_TRUE(std::isnan(nan_mid.x) && std::isnan(nan_mid.y));
    ASSERT_TRUE(std::isnan(Geometry::bulge_segment_length({0.0, 0.0}, {2.0, 0.0}, nan)));
    return true;
}

// The bounds of a polyline entity are the boxes of its arcs.
TEST_CASE(PolylineBounds_UseTheArc) {
    CadDatabase db;
    const uint64_t id = db.add_polyline({{0.0, 0.0}, {2.0, 0.0}, {2.0, 2.0}}, {0.5, 2.0, 0.0}, false);
    ASSERT_TRUE(id != 0);
    const Bounds2D b = db.get_entity(id)->bounds(&db);
    // Bottom arc down to y = -0.5. Right arc: bulge 2 on (2, 0) to (2, 2),
    // centre (2.75, 1), radius 1.25, so x reaches 4.
    ASSERT_NEAR(b.min_pt.x, 0.0, 1e-12);
    ASSERT_NEAR(b.min_pt.y, -0.5, 1e-12);
    ASSERT_NEAR(b.max_pt.x, 4.0, 1e-12);
    ASSERT_NEAR(b.max_pt.y, 2.25, 1e-12);
    return true;
}

namespace {

void select_ids(CadDatabase& db, std::initializer_list<std::uint64_t> ids) {
    SelectionSet sel;
    for (const std::uint64_t id : ids) (void)sel.add(id);
    db.set_selection(sel);
}

// The region whose bottom line is the arc of bulge 0.5 on
// (0, 0) to (2, 0): the square of side 2 and the segment below it.
const std::vector<Point2D> OUTLINE{{0.0, 0.0}, {2.0, 0.0}, {2.0, 2.0}, {0.0, 2.0}};
const std::vector<double> OUTLINE_BULGES{0.5, 0.0, 0.0, 0.0};

// The loop of a hatch rebuilt from the space moved by delta: its area is the
// space area up to the default chord error over the arc, and its box is the
// box of the space up to the same error.
[[nodiscard]] bool loop_follows_outline(const Polygon2D& loop, const Point2D& delta) {
    const double want = Geometry::bulge_ring_signed_area(OUTLINE, OUTLINE_BULGES);
    const double slack = 0.01 * Geometry::bulge_segment_length(OUTLINE[0], OUTLINE[1], 0.5);
    const double got = loop.signed_area();
    const Bounds2D b = loop.bounds();
    return got < want && want - got <= slack &&
           std::abs(b.min_pt.x - delta.x) <= 1e-12 && std::abs(b.max_pt.x - delta.x - 2.0) <= 1e-12 &&
           std::abs(b.max_pt.y - delta.y - 2.0) <= 1e-12 &&
           b.min_pt.y - delta.y >= -0.5 - 1e-12 && b.min_pt.y - delta.y <= -0.5 + 0.01;
}

} // namespace

// The Midpoint grip and the Midpoint snap of a bulged segment are the arc
// midpoint of bulge_arc, inside the bounds of the polyline. Both used to sit
// on the other side of the chord and ignored a bulge up to 1e-6.
TEST_CASE(GripAndSnapMidpoint_AreTheArcMidpoint) {
    for (const Frame& f : kFrames) {
        for (const EastArc& a : kArcs) {
            CadDatabase db;
            const Point2D p1 = f.map({0.0, 0.0});
            const Point2D p2 = f.map({2.0, 0.0});
            const uint64_t id = db.add_polyline({p1, p2}, {a.bulge, 0.0}, false);
            ASSERT_TRUE(id != 0);
            const Point2D apex = f.map({1.0, a.apex_y});
            const double tol = f.tol(std::abs(a.apex_y));

            bool found = false;
            for (const GripPoint& g : grip_points(db, id)) {
                if (g.role != GripRole::Midpoint) continue;
                found = true;
                ASSERT_TRUE(near_pt(g.position, Geometry::bulge_midpoint(p1, p2, a.bulge), 0.0));
                ASSERT_TRUE(near_pt(g.position, apex, tol));
            }
            ASSERT_TRUE(found);

            const SnapEngine engine(SNAP_MIDPOINT, 0.5 * f.scale);
            const SnapResult res = engine.snap(apex, db);
            ASSERT_TRUE(res.snapped && res.mode == SnapMode::Midpoint);
            ASSERT_TRUE(near_pt(res.point, Geometry::bulge_midpoint(p1, p2, a.bulge), 0.0));

            const Bounds2D b = db.get_entity(id)->bounds(&db);
            const Bounds2D arc = Geometry::arc_segment_bounds(p1, p2, a.bulge);
            ASSERT_TRUE(near_pt(b.min_pt, arc.min_pt, 0.0) && near_pt(b.max_pt, arc.max_pt, 0.0));
            ASSERT_TRUE(apex.x >= b.min_pt.x - tol && apex.x <= b.max_pt.x + tol);
            ASSERT_TRUE(apex.y >= b.min_pt.y - tol && apex.y <= b.max_pt.y + tol);
        }
    }
    return true;
}

// Dragging the Midpoint grip of an arc segment to where it is moves
// nothing, and dragging it by (0, 1) moves both ends by (0, 1). The drag
// used to measure from the chord midpoint, so a drag to the grip itself
// shifted the segment.
TEST_CASE(StretchMidpointGrip_MovesBySameDelta) {
    CadDatabase db;
    const uint64_t id = db.add_polyline(OUTLINE, OUTLINE_BULGES, true);
    ASSERT_TRUE(id != 0);
    GripPoint grip;
    for (const GripPoint& g : grip_points(db, id)) {
        if (g.role == GripRole::Midpoint && g.sub_index == 0) grip = g;
    }
    ASSERT_TRUE(grip.role == GripRole::Midpoint && near_pt(grip.position, {1.0, -0.5}, 1e-15));

    ASSERT_EQ(db.stretch_grip(id, grip, grip.position), StretchResult::Ok);
    const CadEntity* e = db.get_entity(id);
    for (std::size_t i = 0; i < OUTLINE.size(); ++i) ASSERT_TRUE(near_pt(e->points()[i], OUTLINE[i], 0.0));

    ASSERT_EQ(db.stretch_grip(id, grip, grip.position + Point2D{0.0, 1.0}), StretchResult::Ok);
    e = db.get_entity(id);
    ASSERT_TRUE(near_pt(e->points()[0], {0.0, 1.0}, 1e-15) && near_pt(e->points()[1], {2.0, 1.0}, 1e-15));
    ASSERT_TRUE(near_pt(e->points()[2], OUTLINE[2], 0.0) && near_pt(e->points()[3], OUTLINE[3], 0.0));
    return true;
}

// An exploded insert keeps the arc: rotated, scaled and mirrored, its
// polyline has the box of the arc mapped the same way.
TEST_CASE(ExplodeInsert_KeepsTheArc) {
    CadDatabase db;
    CadBlock block;
    block.name = "CURVE";
    CadEntity arch;
    arch.id = 1;
    arch.become(EntityType::Polyline);
    arch.points() = {{0.0, 0.0}, {2.0, 0.0}};
    arch.bulges() = {0.5, 0.0};
    block.entities.push_back(arch);
    ASSERT_TRUE(db.add_block(block));

    // A quarter turn and scale 3 at (10, 5): the box [0, 2] x [-0.5, 0]
    // becomes [10, 11.5] x [5, 11].
    const uint64_t turned = db.add_insert("CURVE", {10.0, 5.0}, {3.0, 3.0}, PI / 2.0);
    ASSERT_TRUE(turned != 0);
    std::vector<CadEntity> parts = db.explode_insert(*db.get_entity(turned));
    ASSERT_EQ(parts.size(), 1u);
    ASSERT_NEAR(parts[0].bulges()[0], 0.5, 0.0);
    Bounds2D b = parts[0].bounds(&db);
    ASSERT_NEAR(b.min_pt.x, 10.0, 1e-12);
    ASSERT_NEAR(b.max_pt.x, 11.5, 1e-12);
    ASSERT_NEAR(b.min_pt.y, 5.0, 1e-12);
    ASSERT_NEAR(b.max_pt.y, 11.0, 1e-12);
    ASSERT_TRUE(near_pt(Geometry::bulge_midpoint(parts[0].points()[0], parts[0].points()[1], parts[0].bulges()[0]),
                        {11.5, 8.0}, 1e-12));

    // Mirrored in x: the bulge changes sign and the arc stays below.
    const uint64_t mirrored = db.add_insert("CURVE", {0.0, 0.0}, {-1.0, 1.0});
    ASSERT_TRUE(mirrored != 0);
    parts = db.explode_insert(*db.get_entity(mirrored));
    ASSERT_EQ(parts.size(), 1u);
    ASSERT_NEAR(parts[0].bulges()[0], -0.5, 0.0);
    b = parts[0].bounds(&db);
    ASSERT_NEAR(b.min_pt.x, -2.0, 1e-12);
    ASSERT_NEAR(b.max_pt.x, 0.0, 1e-12);
    ASSERT_NEAR(b.min_pt.y, -0.5, 1e-12);
    ASSERT_NEAR(b.max_pt.y, 0.0, 1e-12);
    return true;
}

// A hatch copied without its space gets the loop of the space, and a space
// moved with its hatch rebuilds the loop. The loop follows the arc of the
// bottom line; it used to be the square of the chords.
TEST_CASE(HatchLoops_FollowTheArcs) {
    CadDatabase db;
    const uint64_t outline = db.add_polyline(OUTLINE, OUTLINE_BULGES, true);
    const uint64_t hatch = db.add_hatch_associative(HatchKernel{}, {outline});
    ASSERT_TRUE(outline != 0 && hatch != 0);

    select_ids(db, {hatch});
    ASSERT_EQ(db.copy_selection({0.0, 20.0}), 1u);
    const CadEntity* copy = db.get_entity(hatch + 1);
    ASSERT_TRUE(copy != nullptr && copy->type() == EntityType::Hatch);
    ASSERT_EQ(copy->hatch().boundary_loops.size(), 1u);
    ASSERT_TRUE(loop_follows_outline(copy->hatch().boundary_loops[0].outer, {0.0, 20.0}));

    select_ids(db, {outline, hatch});
    ASSERT_EQ(db.transform_selection(Transform2D::translation(5.0, 0.0)), 2u);
    const CadEntity* moved = db.get_entity(hatch);
    ASSERT_EQ(moved->hatch().boundary_loops.size(), 1u);
    ASSERT_TRUE(loop_follows_outline(moved->hatch().boundary_loops[0].outer, {5.0, 0.0}));
    return true;
}

// Invalid NaN, Inf, overflowing chord and Arc overflow return quiet NaN.
// Finite Straight and finite short-chord Degenerate keep the chord midpoint
// and the chord length, except when (p1 + p2) * 0.5 overflows.
TEST_CASE(BulgeMidpointLength_InvalidInputsReturnNaN) {
    const Point2D p1{0.0, 0.0};
    const Point2D p2{2.0, 0.0};
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double inf = std::numeric_limits<double>::infinity();
    const double ninf = -inf;
    const double dmax = std::numeric_limits<double>::max();

    const Point2D nan_mid = Geometry::bulge_midpoint(p1, p2, nan);
    ASSERT_TRUE(std::isnan(nan_mid.x) && std::isnan(nan_mid.y));
    ASSERT_TRUE(std::isnan(Geometry::bulge_segment_length(p1, p2, nan)));
    const Point2D pinf_mid = Geometry::bulge_midpoint(p1, p2, inf);
    ASSERT_TRUE(std::isnan(pinf_mid.x) && std::isnan(pinf_mid.y));
    ASSERT_TRUE(std::isnan(Geometry::bulge_segment_length(p1, p2, inf)));
    const Point2D ninf_mid = Geometry::bulge_midpoint(p1, p2, ninf);
    ASSERT_TRUE(std::isnan(ninf_mid.x) && std::isnan(ninf_mid.y));
    ASSERT_TRUE(std::isnan(Geometry::bulge_segment_length(p1, p2, ninf)));

    const Point2D nan_p1 = Geometry::bulge_midpoint(Point2D{nan, 0.0}, p2, 1.0);
    ASSERT_TRUE(std::isnan(nan_p1.x) && std::isnan(nan_p1.y));
    ASSERT_TRUE(std::isnan(Geometry::bulge_segment_length(Point2D{nan, 0.0}, p2, 1.0)));
    const Point2D inf_p1 = Geometry::bulge_midpoint(Point2D{inf, 0.0}, p2, 1.0);
    ASSERT_TRUE(std::isnan(inf_p1.x) && std::isnan(inf_p1.y));
    ASSERT_TRUE(std::isnan(Geometry::bulge_segment_length(Point2D{inf, 0.0}, p2, 1.0)));

    const Point2D west{1.0e308, 0.0};
    const Point2D east{-1.0e308, 0.0};
    const Point2D ovf_mid = Geometry::bulge_midpoint(west, east, 1.0);
    ASSERT_TRUE(std::isnan(ovf_mid.x) && std::isnan(ovf_mid.y));
    ASSERT_TRUE(std::isnan(Geometry::bulge_segment_length(west, east, 1.0)));

    const Point2D arc_ovf = Geometry::bulge_midpoint(p1, p2, 1e300);
    ASSERT_TRUE(std::isnan(arc_ovf.x) && std::isnan(arc_ovf.y));
    ASSERT_TRUE(std::isnan(Geometry::bulge_segment_length(p1, p2, 1e300)));
    const Point2D dmax_mid = Geometry::bulge_midpoint(p1, p2, dmax);
    ASSERT_TRUE(std::isnan(dmax_mid.x) && std::isnan(dmax_mid.y));
    ASSERT_TRUE(std::isnan(Geometry::bulge_segment_length(p1, p2, dmax)));
    const Point2D dmax_pt = Geometry::bulge_midpoint(p1, Point2D{dmax, 0.0}, 1.0);
    ASSERT_TRUE(std::isnan(dmax_pt.x) && std::isnan(dmax_pt.y));
    ASSERT_TRUE(std::isnan(Geometry::bulge_segment_length(p1, Point2D{dmax, 0.0}, 1.0)));

    ASSERT_TRUE(near_pt(Geometry::bulge_midpoint(p1, p2, 0.0), {1.0, 0.0}, 0.0));
    ASSERT_NEAR(Geometry::bulge_segment_length(p1, p2, 0.0), 2.0, 0.0);
    ASSERT_TRUE(Geometry::bulge_kind(Point2D{0.0, 0.0}, Point2D{1e-6, 0.0}, 3.0) == BulgeKind::Degenerate);
    ASSERT_TRUE(near_pt(Geometry::bulge_midpoint({0.0, 0.0}, {1e-6, 0.0}, 3.0), {5e-7, 0.0}, 0.0));
    ASSERT_NEAR(Geometry::bulge_segment_length({0.0, 0.0}, {1e-6, 0.0}, 3.0), 1e-6, 0.0);

    ASSERT_TRUE(near_pt(Geometry::bulge_midpoint(p1, p2, 1.0), {1.0, -1.0}, 0.0));
    ASSERT_NEAR(Geometry::bulge_segment_length(p1, p2, 1.0), PI, 1e-15);
    ASSERT_TRUE(near_pt(Geometry::bulge_midpoint({-1e8, 0.0}, {1e8, 0.0}, 1.0), {0.0, -1e8}, 0.0));
    ASSERT_NEAR(Geometry::bulge_segment_length({-1e8, 0.0}, {1e8, 0.0}, 1.0), PI * 1e8, 1e-6);

    const Point2D sum_a{1.5e308, 0.0};
    const Point2D sum_b{1.5e308, 0.0};
    ASSERT_TRUE(Geometry::bulge_kind(sum_a, sum_b, 0.0) == BulgeKind::Straight);
    const Point2D sum_mid = Geometry::bulge_midpoint(sum_a, sum_b, 0.0);
    ASSERT_TRUE(std::isnan(sum_mid.x) && std::isnan(sum_mid.y));
    ASSERT_NEAR(Geometry::bulge_segment_length(sum_a, sum_b, 0.0), 0.0, 0.0);

    const Point2D deg_sum_a{1.5e308, 0.0};
    const Point2D deg_sum_b{1.5e308, 5e-7};
    ASSERT_TRUE(Geometry::bulge_kind(deg_sum_a, deg_sum_b, 5.0) == BulgeKind::Degenerate);
    const Point2D deg_sum_mid = Geometry::bulge_midpoint(deg_sum_a, deg_sum_b, 5.0);
    ASSERT_TRUE(std::isnan(deg_sum_mid.x) && std::isnan(deg_sum_mid.y));
    ASSERT_NEAR(Geometry::bulge_segment_length(deg_sum_a, deg_sum_b, 5.0), 5e-7, 0.0);
    return true;
}

// Invalid NaN, Inf, overflowing chord and Arc overflow return quiet NaN.
// Finite Straight and finite short-chord Degenerate keep area 0.
TEST_CASE(BulgeSegmentArea_InvalidInputsReturnNaN) {
    const Point2D p1{0.0, 0.0};
    const Point2D p2{2.0, 0.0};
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double inf = std::numeric_limits<double>::infinity();
    const double ninf = -inf;
    const double dmax = std::numeric_limits<double>::max();

    ASSERT_TRUE(std::isnan(Geometry::bulge_segment_area(p1, p2, nan)));
    ASSERT_TRUE(std::isnan(Geometry::bulge_segment_area(p1, p2, inf)));
    ASSERT_TRUE(std::isnan(Geometry::bulge_segment_area(p1, p2, ninf)));
    ASSERT_TRUE(std::isnan(Geometry::bulge_segment_area(Point2D{nan, 0.0}, p2, 1.0)));
    ASSERT_TRUE(std::isnan(Geometry::bulge_segment_area(Point2D{0.0, nan}, p2, 1.0)));
    ASSERT_TRUE(std::isnan(Geometry::bulge_segment_area(p1, Point2D{nan, 0.0}, 1.0)));
    ASSERT_TRUE(std::isnan(Geometry::bulge_segment_area(p1, Point2D{2.0, nan}, 1.0)));
    ASSERT_TRUE(std::isnan(Geometry::bulge_segment_area(Point2D{inf, 0.0}, p2, 1.0)));
    ASSERT_TRUE(std::isnan(Geometry::bulge_segment_area(Point2D{ninf, 0.0}, p2, 1.0)));
    ASSERT_TRUE(std::isnan(Geometry::bulge_segment_area(p1, Point2D{2.0, inf}, 1.0)));
    ASSERT_TRUE(std::isnan(Geometry::bulge_segment_area(p1, Point2D{2.0, ninf}, 1.0)));

    ASSERT_TRUE(std::isnan(Geometry::bulge_segment_area(Point2D{dmax, 0.0}, p2, 1.0)));
    ASSERT_TRUE(std::isnan(Geometry::bulge_segment_area(p1, Point2D{dmax, 0.0}, 1.0)));
    ASSERT_TRUE(std::isnan(Geometry::bulge_segment_area(p1, p2, dmax)));
    ASSERT_TRUE(std::isnan(Geometry::bulge_segment_area(p1, p2, 1e300)));
    ASSERT_TRUE(std::isnan(Geometry::bulge_segment_area(Point2D{1.0e308, 0.0}, Point2D{-1.0e308, 0.0}, 1.0)));

    ASSERT_NEAR(Geometry::bulge_segment_area(p1, p2, 0.0), 0.0, 0.0);
    ASSERT_NEAR(Geometry::bulge_segment_area(p1, p2, 1e-6), 0.0, 0.0);
    ASSERT_NEAR(Geometry::bulge_segment_area(p1, p2, 2e-6), 8.0 / 3.0 * 1e-6 * (1.0 + 8e-13), 1e-19);
    ASSERT_TRUE(Geometry::bulge_kind(Point2D{0.0, 0.0}, Point2D{1e-6, 0.0}, 3.0) == BulgeKind::Degenerate);
    ASSERT_NEAR(Geometry::bulge_segment_area({0.0, 0.0}, {1e-6, 0.0}, 3.0), 0.0, 0.0);
    ASSERT_NEAR(Geometry::bulge_segment_area(p1, p2, 1.0), 1.5707963267948966, 1e-15);
    ASSERT_NEAR(Geometry::bulge_segment_area(p1, p2, -1.0), -1.5707963267948966, 1e-15);
    ASSERT_NEAR(Geometry::bulge_segment_area({-1e8, 0.0}, {1e8, 0.0}, 1.0), 15707963267948966.0, 1.0);
    ASSERT_NEAR(Geometry::bulge_segment_area(Point2D{1.5e308, 0.0}, Point2D{1.5e308, 0.0}, 0.0), 0.0, 0.0);
    return true;
}

// Ring scans every finite vertex and the full bulges span before n < 2.
// Invalid NaN, Inf, overflowing chord and Arc overflow return quiet NaN.
TEST_CASE(BulgeRingSignedArea_InvalidInputsReturnNaN) {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double inf = std::numeric_limits<double>::infinity();
    const double ninf = -inf;
    const double dmax = std::numeric_limits<double>::max();
    const std::vector<Point2D> donut{{0.0, 0.0}, {2.0, 0.0}};
    const std::vector<Point2D> square{{0.0, 0.0}, {2.0, 0.0}, {2.0, 2.0}, {0.0, 2.0}};

    ASSERT_TRUE(std::isnan(Geometry::bulge_ring_signed_area(donut, std::vector<double>{nan, 1.0})));
    ASSERT_TRUE(std::isnan(Geometry::bulge_ring_signed_area(donut, std::vector<double>{1.0, nan})));
    ASSERT_TRUE(std::isnan(Geometry::bulge_ring_signed_area(donut, std::vector<double>{inf, 1.0})));
    ASSERT_TRUE(std::isnan(Geometry::bulge_ring_signed_area(donut, std::vector<double>{ninf, 1.0})));
    ASSERT_TRUE(std::isnan(Geometry::bulge_ring_signed_area(donut, std::vector<double>{1.0, inf})));
    ASSERT_TRUE(std::isnan(Geometry::bulge_ring_signed_area(donut, std::vector<double>{1.0, ninf})));
    ASSERT_TRUE(std::isnan(Geometry::bulge_ring_signed_area(square, std::vector<double>{nan, 0.0, 0.0, 0.0})));

    ASSERT_TRUE(std::isnan(Geometry::bulge_ring_signed_area(std::vector<Point2D>{{nan, 4.0}}, std::vector<double>{1.0})));
    ASSERT_TRUE(std::isnan(Geometry::bulge_ring_signed_area(std::vector<Point2D>{{3.0, nan}}, std::vector<double>{1.0})));
    ASSERT_TRUE(std::isnan(Geometry::bulge_ring_signed_area(std::vector<Point2D>{{inf, 4.0}}, std::vector<double>{1.0})));
    ASSERT_TRUE(std::isnan(Geometry::signed_area(std::vector<Point2D>{{nan, 4.0}})));

    ASSERT_TRUE(std::isnan(Geometry::bulge_ring_signed_area(donut, std::vector<double>{1.0, 1.0, nan})));
    ASSERT_TRUE(std::isnan(Geometry::bulge_ring_signed_area(donut, std::vector<double>{1.0, 1.0, inf})));
    ASSERT_TRUE(std::isnan(Geometry::bulge_ring_signed_area(donut, std::vector<double>{1.0, 1.0, ninf})));
    ASSERT_TRUE(std::isnan(Geometry::bulge_ring_signed_area(square, std::vector<double>{1.0, 0.0, 0.0, 0.0, nan})));

    ASSERT_TRUE(std::isnan(Geometry::bulge_ring_signed_area(std::vector<Point2D>{{0.0, 0.0}, {dmax, 0.0}},
                                                           std::vector<double>{1.0, 1.0})));
    ASSERT_TRUE(std::isnan(Geometry::bulge_ring_signed_area(donut, std::vector<double>{dmax, 1.0})));

    ASSERT_NEAR(Geometry::bulge_ring_signed_area(donut, std::vector<double>{1.0, 1.0}), 3.1415926535897931, 1e-15);
    ASSERT_NEAR(Geometry::bulge_ring_signed_area(square, std::vector<double>{0.0, 0.0, 0.0, 0.0}), 4.0, 0.0);
    ASSERT_NEAR(Geometry::bulge_ring_signed_area(square, std::vector<double>{}), 4.0, 0.0);
    ASSERT_NEAR(Geometry::bulge_ring_signed_area(std::vector<Point2D>{{3.0, 4.0}}, std::vector<double>{1.0}), 0.0, 0.0);
    ASSERT_NEAR(Geometry::bulge_ring_signed_area(std::vector<Point2D>{}, std::vector<double>{}), 0.0, 0.0);
    ASSERT_NEAR(Geometry::bulge_ring_signed_area(donut, std::vector<double>{1.0, 1.0, 0.5}), 3.1415926535897931, 1e-15);
    ASSERT_NEAR(Geometry::bulge_ring_signed_area(std::vector<Point2D>{{-1e8, 0.0}, {1e8, 0.0}},
                                                std::vector<double>{1.0, 1.0}),
                31415926535897932.0, 1.0);
    ASSERT_NEAR(Geometry::bulge_ring_signed_area(donut, std::vector<double>{policy::MAX_COORDINATE, 1.0}),
                7853981633974485.0, 1.0);
    return true;
}
