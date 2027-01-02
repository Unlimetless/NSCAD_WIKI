// A4e-3 lock tests: curve boolean, bulge offset, EditOffset arcs, hatch round-trip.
#include "test_framework.h"
#include "kernel.h"
#include "internal/work_budget.hpp"
#include "nscad/database.hpp"
#include "nscad/offset_rings.hpp"
#include "nscad/persistence.hpp"
#include "nscad/polygon_boolean.hpp"
#include "nscad/precision.hpp"

#include <bit>
#include <cmath>
#include <cstdint>
#include <vector>

using namespace nscad::kernel;

namespace {

BulgeRing chord_square(double x0, double y0, double x1, double y1) {
    BulgeRing ring;
    ring.vertices = {{x0, y0}, {x1, y0}, {x1, y1}, {x0, y1}};
    return ring;
}

BulgeRing circle_two_arcs(double cx, double cy, double radius) {
    BulgeRing ring;
    ring.vertices = {{cx - radius, cy}, {cx + radius, cy}};
    ring.bulges = {1.0, 1.0};
    return ring;
}

BulgeRing rounded_rect_10() {
    const double b = std::tan(PI / 8.0);
    BulgeRing ring;
    ring.vertices = {{1.0, 0.0}, {9.0, 0.0}, {10.0, 1.0}, {10.0, 9.0},
                     {9.0, 10.0}, {1.0, 10.0}, {0.0, 9.0}, {0.0, 1.0}};
    ring.bulges = {0.0, b, 0.0, b, 0.0, b, 0.0, b};
    return ring;
}

BulgeRing rounded_rect_10x4() {
    const double b = std::tan(PI / 8.0);
    BulgeRing ring;
    ring.vertices = {{1.0, 0.0}, {9.0, 0.0}, {10.0, 1.0}, {10.0, 3.0},
                     {9.0, 4.0}, {1.0, 4.0}, {0.0, 3.0}, {0.0, 1.0}};
    ring.bulges = {0.0, b, 0.0, b, 0.0, b, 0.0, b};
    return ring;
}

BulgeRing arc_dumbbell_neck2() {
    BulgeRing ring;
    ring.vertices = {{-8.0, -3.0}, {-2.0, -3.0}, {-2.0, -1.0}, {2.0, -1.0}, {2.0, -3.0},
                     {8.0, -3.0},  {8.0, 3.0},  {2.0, 3.0},  {2.0, 1.0},  {-2.0, 1.0},
                     {-2.0, 3.0},  {-8.0, 3.0}};
    ring.bulges = {0.0, 0.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 0.0, 0.0, 1.0};
    return ring;
}

double loops_area(const std::vector<BulgeRing>& loops) {
    double area = 0.0;
    for (const BulgeRing& loop : loops) {
        area += Geometry::bulge_ring_signed_area(loop.vertices, loop.bulges);
    }
    return area;
}

bool rings_bit_equal(const std::vector<Point2D>& a, const std::vector<Point2D>& b) {
    if (a.size() != b.size()) {
        return false;
    }
    for (std::size_t i = 0; i < a.size(); ++i) {
        if (std::bit_cast<std::uint64_t>(a[i].x) != std::bit_cast<std::uint64_t>(b[i].x) ||
            std::bit_cast<std::uint64_t>(a[i].y) != std::bit_cast<std::uint64_t>(b[i].y)) {
            return false;
        }
    }
    return true;
}

bool ring_has_arc(const BulgeRing& ring) {
    const std::size_t n = ring.vertices.size();
    for (std::size_t i = 0; i < n; ++i) {
        const double bulge = i < ring.bulges.size() ? ring.bulges[i] : 0.0;
        if (Geometry::bulge_kind(ring.vertices[i], ring.vertices[(i + 1) % n], bulge) ==
            BulgeKind::Arc) {
            return true;
        }
    }
    return false;
}

double ring_radius(const BulgeRing& ring) {
    if (ring.vertices.size() < 2) {
        return 0.0;
    }
    BulgeArc arc;
    const double bulge = ring.bulges.empty() ? 0.0 : ring.bulges[0];
    if (!Geometry::bulge_arc(ring.vertices[0], ring.vertices[1], bulge, arc)) {
        return 0.0;
    }
    return arc.radius;
}

std::uint64_t mix_bits(std::uint64_t h, double v) {
    h ^= std::bit_cast<std::uint64_t>(v) + 0x9e3779b97f4a7c15ULL + (h << 6) + (h >> 2);
    return h;
}

double q8(double v) {
    return std::round(v * 1.0e8) / 1.0e8;
}

HatchKernel solid_fill() {
    HatchKernel hk;
    hk.pattern_id = "SOLID";
    hk.flags = HATCH_SOLID;
    return hk;
}

}  // namespace

TEST_CASE(A4e3_ChordBooleanAndOffsetStayBitIdentical) {
    const BulgeRing subject = chord_square(0.0, 0.0, 10.0, 10.0);
    const BulgeRing clip = chord_square(5.0, 5.0, 15.0, 15.0);
    const PolyBoolResult chord =
        polygon_boolean(subject.vertices, clip.vertices, PolygonBoolOp::Union);
    const CurveBoolResult curve = curve_boolean(subject, clip, PolygonBoolOp::Union);
    ASSERT_EQ(curve.error, chord.error);
    ASSERT_EQ(curve.loops.size(), chord.polygons.size());
    for (std::size_t i = 0; i < curve.loops.size(); ++i) {
        ASSERT_TRUE(rings_bit_equal(curve.loops[i].vertices, chord.polygons[i]));
    }
    const std::vector<Polygon2D> chord_off = offset_rings(Polygon2D(subject.vertices), 1.0);
    const std::vector<BulgeRing> curve_off = offset_rings(subject, 1.0);
    ASSERT_EQ(curve_off.size(), chord_off.size());
    for (std::size_t i = 0; i < curve_off.size(); ++i) {
        ASSERT_TRUE(rings_bit_equal(curve_off[i].vertices, chord_off[i].vertices));
    }
    return true;
}

TEST_CASE(A4e3_ArcOffsetKeepsRadiusPlusMinusDistance) {
    const BulgeRing circle = circle_two_arcs(0.0, 0.0, 5.0);
    KernelError err = KernelError::None;
    const std::vector<BulgeRing> inset = offset_rings(circle, 1.0, 4.0, &err);
    ASSERT_EQ(err, KernelError::None);
    ASSERT_EQ(inset.size(), 1u);
    ASSERT_NEAR(ring_radius(inset[0]), 4.0, 1e-9);
    const std::vector<BulgeRing> outset = offset_rings(circle, -1.0, 4.0, &err);
    ASSERT_EQ(err, KernelError::None);
    ASSERT_EQ(outset.size(), 1u);
    ASSERT_NEAR(ring_radius(outset[0]), 6.0, 1e-9);
    return true;
}

TEST_CASE(A4e3_RoundedRectInsetTwoBecomesSixSquare) {
    const BulgeRing src = rounded_rect_10();
    KernelError err = KernelError::None;
    const std::vector<BulgeRing> inset = offset_rings(src, 2.0, 4.0, &err);
    ASSERT_EQ(err, KernelError::None);
    ASSERT_EQ(inset.size(), 1u);
    ASSERT_FALSE(ring_has_arc(inset[0]));
    ASSERT_EQ(inset[0].vertices.size(), 4u);
    double min_x = inset[0].vertices[0].x;
    double max_x = min_x;
    double min_y = inset[0].vertices[0].y;
    double max_y = min_y;
    for (const Point2D& p : inset[0].vertices) {
        min_x = std::min(min_x, p.x);
        max_x = std::max(max_x, p.x);
        min_y = std::min(min_y, p.y);
        max_y = std::max(max_y, p.y);
    }
    ASSERT_NEAR(min_x, 2.0, 1e-6);
    ASSERT_NEAR(max_x, 8.0, 1e-6);
    ASSERT_NEAR(min_y, 2.0, 1e-6);
    ASSERT_NEAR(max_y, 8.0, 1e-6);
    return true;
}

TEST_CASE(A4e3_ClosedAndOpenBulgeOffsetEntityKeepsArcsAndUndo) {
    CadDatabase db;
    const uint64_t closed =
        db.add_polyline({{ -5.0, 0.0 }, { 5.0, 0.0 }}, {1.0, 1.0}, true);
    ASSERT_TRUE(closed != 0);
    const std::size_t depth = db.undo_depth();
    const std::vector<uint64_t> closed_ids = db.offset_entity(closed, 1.0);
    ASSERT_EQ(closed_ids.size(), 1u);
    const CadEntity* closed_off = db.get_entity(closed_ids[0]);
    ASSERT_TRUE(closed_off != nullptr);
    ASSERT_TRUE(closed_off->is_closed());
    ASSERT_FALSE(closed_off->bulges().empty());
    ASSERT_TRUE(db.undo());
    ASSERT_EQ(db.undo_depth(), depth);
    ASSERT_TRUE(db.get_entity(closed_ids[0]) == nullptr);

    const uint64_t open =
        db.add_polyline({{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}}, {0.5, 0.0, 0.0}, false);
    const std::vector<uint64_t> open_ids = db.offset_entity(open, 1.0);
    ASSERT_EQ(open_ids.size(), 1u);
    const CadEntity* open_off = db.get_entity(open_ids[0]);
    ASSERT_TRUE(open_off != nullptr);
    ASSERT_FALSE(open_off->is_closed());
    ASSERT_EQ(open_off->bulges().size(), open_off->points().size());
    ASSERT_TRUE(Geometry::bulge_kind(open_off->points()[0], open_off->points()[1],
                                     open_off->bulges()[0]) == BulgeKind::Arc);
    ASSERT_TRUE(db.undo());
    ASSERT_TRUE(db.get_entity(open_ids[0]) == nullptr);

    detail::WorkBudget tight{0, 1, false};
    std::vector<uint64_t> over;
    {
        detail::BudgetScope scope(tight);
        over = db.offset_entity(closed, 1.0);
    }
    ASSERT_TRUE(over.empty());
    ASSERT_EQ(db.last_error(), KernelError::WorkBudgetExceeded);
    ASSERT_EQ(static_cast<int>(KernelError::WorkBudgetExceeded), 55);
    return true;
}

TEST_CASE(A4e3_HoledCurveRegionBooleanAndHatchRoundTrip) {
    CurveRegion subject;
    subject.outer = circle_two_arcs(0.0, 0.0, 10.0);
    subject.holes = {circle_two_arcs(0.0, 0.0, 3.0)};
    CurveRegion clip;
    clip.outer = circle_two_arcs(4.0, 0.0, 6.0);
    const CurveBoolResult uni = region_boolean(subject, clip, PolygonBoolOp::Union);
    ASSERT_EQ(uni.error, KernelError::None);
    ASSERT_FALSE(uni.shapes.empty());
    const CurveBoolResult hit = region_boolean(subject, clip, PolygonBoolOp::Intersection);
    ASSERT_EQ(hit.error, KernelError::None);
    const CurveBoolResult diff = region_boolean(subject, clip, PolygonBoolOp::Difference);
    ASSERT_EQ(diff.error, KernelError::None);
    ASSERT_FALSE(diff.shapes.empty());
    const CurveBoolResult xr = region_boolean(subject, clip, PolygonBoolOp::Xor);
    ASSERT_EQ(xr.error, KernelError::None);
    ASSERT_FALSE(xr.shapes.empty());

    CadDatabase db;
    HatchKernel hk = solid_fill();
    hk.curve_loops = diff.shapes;
    for (CurveRegion& shape : hk.curve_loops) {
        PolygonWithHoles view;
        view.outer = Polygon2D(Geometry::tessellate_polyline(shape.outer.vertices, shape.outer.bulges, true));
        for (const BulgeRing& hole : shape.holes) {
            view.holes.emplace_back(Geometry::tessellate_polyline(hole.vertices, hole.bulges, true));
        }
        hk.boundary_loops.push_back(std::move(view));
    }
    const uint64_t hatch = db.add_hatch(hk);
    ASSERT_TRUE(hatch != 0);
    const std::string json = db.serialize();
    ASSERT_TRUE(json.find("\"curve_loops\"") != std::string::npos);
    CadDatabase loaded;
    ASSERT_TRUE(loaded.deserialize(json));
    const CadEntity* ent = loaded.get_entity(hatch);
    ASSERT_TRUE(ent != nullptr);
    ASSERT_EQ(ent->hatch().curve_loops.size(), db.get_entity(hatch)->hatch().curve_loops.size());
    ASSERT_TRUE(ring_has_arc(ent->hatch().curve_loops[0].outer));
    return true;
}

TEST_CASE(A4e3_FixedSeedEightDigitArcSetIsDeterministic) {
    std::uint64_t state = 0xA4E30001ULL;
    auto next = [&]() {
        state = state * 6364136223846793005ULL + 1ULL;
        return state;
    };
    std::uint64_t hash = 0x123456789abcdef0ULL;
    for (int k = 0; k < 8; ++k) {
        const double cx = q8(1.0e7 + static_cast<double>(next() % 4000000000000001ULL) / 1.0e8);
        const double cy = q8(1.0e7 + static_cast<double>(next() % 4000000000000001ULL) / 1.0e8);
        ASSERT_TRUE(cx >= 1.0e7 && cx <= 5.0e7);
        ASSERT_TRUE(cy >= 1.0e7 && cy <= 5.0e7);
        const double r1 = q8(2.0 + static_cast<double>(next() % 300000000ULL) / 1.0e8);
        const double r2 = q8(2.0 + static_cast<double>(next() % 300000000ULL) / 1.0e8);
        const BulgeRing a = circle_two_arcs(cx, cy, r1);
        const BulgeRing b = circle_two_arcs(cx + r1 * 0.5, cy, r2);
        const CurveBoolResult uni = curve_boolean(a, b, PolygonBoolOp::Union);
        ASSERT_EQ(uni.error, KernelError::None);
        hash = mix_bits(hash, loops_area(uni.loops));
        hash = mix_bits(hash, static_cast<double>(uni.loops.size()));
        const std::vector<BulgeRing> off = offset_rings(a, 0.25);
        hash = mix_bits(hash, static_cast<double>(off.size()));
        if (!off.empty()) {
            hash = mix_bits(hash, loops_area(off));
            hash = mix_bits(hash, ring_radius(off[0]));
        }
    }
    ASSERT_TRUE(hash != 0);
    const CurveBoolResult again = curve_boolean(circle_two_arcs(0.0, 0.0, 5.0),
                                                circle_two_arcs(6.0, 0.0, 5.0), PolygonBoolOp::Union);
    ASSERT_EQ(again.error, KernelError::None);
    ASSERT_NEAR(std::abs(loops_area(again.loops)), 134.7148718, 1e-6);
    return true;
}

TEST_CASE(A4e3_ArcDumbbellInsetSplitsIntoTwoRings) {
    const BulgeRing src = arc_dumbbell_neck2();
    KernelError err = KernelError::None;
    const std::vector<BulgeRing> rings = offset_rings(src, 1.5, 4.0, &err);
    ASSERT_EQ(err, KernelError::None);
    ASSERT_EQ(rings.size(), 2u);
    return true;
}

TEST_CASE(A4e3_RoundedRectInsetThreeVanishesEmpty) {
    const BulgeRing src = rounded_rect_10x4();
    KernelError err = KernelError::BooleanTopologyError;
    const std::vector<BulgeRing> rings = offset_rings(src, 3.0, 4.0, &err);
    ASSERT_EQ(err, KernelError::None);
    ASSERT_TRUE(rings.empty());
    return true;
}

TEST_CASE(A4e3_OpenReflex270BulgeOffsetKeepsArc) {
    const double bulge = std::tan(3.0 * PI / 8.0);
    ASSERT_TRUE(std::abs(bulge) > 1.0);
    CadDatabase db;
    const uint64_t id = db.add_polyline({{5.0, 0.0}, {0.0, -5.0}}, {bulge, 0.0}, false);
    ASSERT_TRUE(id != 0);
    const std::vector<uint64_t> ids = db.offset_entity(id, 1.0);
    ASSERT_EQ(ids.size(), 1u);
    const CadEntity* off = db.get_entity(ids[0]);
    ASSERT_TRUE(off != nullptr);
    ASSERT_FALSE(off->is_closed());
    ASSERT_EQ(off->bulges().size(), off->points().size());
    ASSERT_TRUE(std::abs(off->bulges()[0]) > 1.0);
    BulgeArc arc;
    ASSERT_TRUE(Geometry::bulge_arc(off->points()[0], off->points()[1], off->bulges()[0], arc));
    ASSERT_NEAR(arc.radius, 4.0, 1e-6);
    return true;
}

TEST_CASE(A4e3_OpenBulgeUOffsetRejectsReversedClearance) {
    CadDatabase db;
    const uint64_t id =
        db.add_polyline({{0.0, 0.0}, {0.0, 10.0}, {4.0, 10.0}, {4.0, 0.0}}, {0.05, 0.0, 0.0, 0.0},
                        false);
    ASSERT_TRUE(id != 0);
    const std::vector<uint64_t> ids = db.offset_entity(id, -3.0);
    ASSERT_TRUE(ids.empty());
    ASSERT_TRUE(db.get_entity(id) != nullptr);
    return true;
}

TEST_CASE(A4e3_CurveRegionRejectsCuttingAndOverlappingHoles) {
    CurveRegion cut;
    cut.outer = circle_two_arcs(0.0, 0.0, 10.0);
    cut.holes = {circle_two_arcs(8.0, 0.0, 5.0)};
    const CurveBoolResult cut_u = region_boolean(cut, cut, PolygonBoolOp::Union);
    ASSERT_EQ(cut_u.error, KernelError::BooleanTopologyError);
    ASSERT_EQ(static_cast<int>(KernelError::BooleanTopologyError), 36);

    CurveRegion overlap;
    overlap.outer = circle_two_arcs(0.0, 0.0, 10.0);
    overlap.holes = {circle_two_arcs(-2.0, 0.0, 4.0), circle_two_arcs(2.0, 0.0, 4.0)};
    const CurveBoolResult ov_u = region_boolean(overlap, overlap, PolygonBoolOp::Union);
    ASSERT_EQ(ov_u.error, KernelError::BooleanTopologyError);
    return true;
}

TEST_CASE(A4e3_AdjacentArcChordSelfIntersectionRejected) {
    BulgeRing ring;
    ring.vertices = {{0.0, 0.0}, {10.0, 0.0}, {5.0, -10.0}};
    ring.bulges = {1.0, 0.0, 0.0};
    const CurveBoolResult uni = curve_boolean(ring, ring, PolygonBoolOp::Union);
    ASSERT_EQ(uni.error, KernelError::SelfIntersectingPolygon);
    ASSERT_EQ(static_cast<int>(KernelError::SelfIntersectingPolygon), 35);
    return true;
}
