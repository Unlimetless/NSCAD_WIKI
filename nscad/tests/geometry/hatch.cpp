// NSCAD 2D CAD Kernel - the loops of an associative hatch built from its
// boundaries (nested by containment, not all
// outer loops).
#include "test_framework.h"
#include "kernel.h"
#include <cstdint>
#include <vector>

using namespace nscad::kernel;

namespace {

const std::vector<Point2D> plate{{0.0, 0.0}, {10.0, 0.0}, {10.0, 8.0}, {0.0, 8.0}};
const std::vector<Point2D> island{{4.0, 3.0}, {6.0, 3.0}, {6.0, 5.0}, {4.0, 5.0}};

std::vector<Point2D> moved(std::vector<Point2D> pts, double dx) {
    for (Point2D& p : pts) p.x += dx;
    return pts;
}

// ANSI31 at scale 0.1 over the plate with its island hole, moved by dx.
HatchKernel plate_fill(HatchRule rule, double dx) {
    HatchKernel hk;
    hk.pattern_id = "ANSI31";
    hk.flags = HATCH_NONE;
    hk.scale = 0.1;
    hk.rule = rule;
    PolygonWithHoles shape;
    shape.outer = Polygon2D(moved(plate, dx));
    const std::vector<Point2D> hole = moved(island, dx);
    shape.holes.push_back(Polygon2D(std::vector<Point2D>(hole.rbegin(), hole.rend())));
    hk.boundary_loops.push_back(shape);
    return hk;
}

// The total length of the fill lines (-1 when there is no fill).
double fill_length(const HatchKernel& hk) {
    const HatchResult res = compute_hatch_fill(hk);
    double len = 0.0;
    for (const HatchSegment& s : res.segments) len += Geometry::distance(s.p1, s.p2);
    return res.error == KernelError::None ? len : -1.0;
}

HatchKernel plate_with_hole(Polygon2D hole) {
    HatchKernel hk;
    hk.pattern_id = "SOLID";
    hk.flags = HATCH_SOLID;
    PolygonWithHoles shape;
    shape.outer = Polygon2D(plate);
    shape.holes.push_back(std::move(hole));
    hk.boundary_loops.push_back(shape);
    return hk;
}

} // namespace

// A copy made without the boundaries of a hatch that has only their ids
// gets f of them, moved: the plate counter-clockwise with the island as a
// clockwise hole (2 outer loops, the island filled, before).
TEST_CASE(HatchCopyWithoutBoundaries_KeepsHole) {
    CadDatabase db;
    const std::uint64_t r = db.add_polyline(plate, true);
    const std::uint64_t c = db.add_polyline(island, true);
    HatchKernel ids_only;
    ids_only.pattern_id = "ANSI31";
    const std::uint64_t h = db.add_hatch_associative(ids_only, {r, c});
    ASSERT_TRUE(h != 0);
    SelectionSet sel;
    (void)sel.add(h);
    db.set_selection(sel);
    ASSERT_EQ(db.copy_selection({1.0, 0.0}), 1u);
    const std::vector<PolygonWithHoles>& got = db.get_entity(h + 1)->hatch().boundary_loops;
    ASSERT_EQ(got.size(), 1u);
    ASSERT_EQ(got[0].holes.size(), 1u);
    ASSERT_TRUE(got[0].outer.is_ccw());
    ASSERT_FALSE(got[0].holes[0].is_ccw());
    ASSERT_NEAR(got[0].holes[0].area(), 4.0, 1e-9);
    ASSERT_TRUE(got[0].holes[0].contains_point({6.0, 4.0}));
    return true;
}

// transform_selection() of a hatch with all its boundaries
// under both rules and with the island drawn either way round: the
// rebuilt fill is the fill of the moved plate with its hole, 239.5326 of
// fill (252.0000 before, NonZeroWinding with a counter-clockwise island).
TEST_CASE(HatchRebuild_NestsByContainment) {
    for (const HatchRule rule : {HatchRule::EvenOdd, HatchRule::NonZeroWinding}) {
        for (const bool cw_island : {false, true}) {
            CadDatabase db;
            const std::uint64_t r = db.add_polyline(plate, true);
            const std::uint64_t c = db.add_polyline(
                cw_island ? std::vector<Point2D>(island.rbegin(), island.rend()) : island, true);
            const std::uint64_t h = db.add_hatch_associative(plate_fill(rule, 0.0), {r, c});
            ASSERT_TRUE(h != 0);
            SelectionSet sel;
            for (const std::uint64_t id : {h, r, c}) (void)sel.add(id);
            db.set_selection(sel);
            ASSERT_EQ(db.transform_selection(Transform2D::translation({1.0, 0.0})), 3u);
            const HatchKernel& got = db.get_entity(h)->hatch();
            ASSERT_EQ(got.boundary_loops.size(), 1u);
            ASSERT_EQ(got.boundary_loops[0].holes.size(), 1u);
            ASSERT_TRUE(got.boundary_loops[0].outer.is_ccw());
            ASSERT_FALSE(got.boundary_loops[0].holes[0].is_ccw());
            ASSERT_NEAR(fill_length(got), 239.5326, 5e-5);
            ASSERT_NEAR(fill_length(got), fill_length(plate_fill(rule, 1.0)), 1e-9);
        }
    }
    return true;
}

// A hole that is only a segment has no interior. A vertex past 1e8
// is outside the coordinate limit. Neither fill is drawn.
TEST_CASE(Hatch_ABrokenHoleDrawsNothing) {
    const HatchResult segment = compute_hatch_fill(
        plate_with_hole(Polygon2D({{1.0, 1.0}, {2.0, 1.0}})));
    ASSERT_EQ(segment.error, KernelError::DegeneratePolygon);
    ASSERT_TRUE(segment.segments.empty());

    const double big = policy::MAX_COORDINATE * 2.0;
    const HatchResult past = compute_hatch_fill(plate_with_hole(
        Polygon2D({{1.0, 1.0}, {2.0, 1.0}, {big, 2.0}})));
    ASSERT_EQ(past.error, KernelError::CoordinateOutOfRange);
    ASSERT_TRUE(past.segments.empty());
    return true;
}

// The square is real. The pattern name is not one of the five built-in
// names, so nothing is drawn.
TEST_CASE(Hatch_AnUnknownPatternDrawsNothing) {
    HatchKernel hk;
    hk.pattern_id = "MISSING";
    hk.flags = HATCH_NONE;
    hk.scale = 1.0;
    PolygonWithHoles shape;
    shape.outer = Polygon2D(plate);
    hk.boundary_loops.push_back(shape);
    const HatchResult res = compute_hatch_fill(hk);
    ASSERT_EQ(res.error, KernelError::UnknownPattern);
    ASSERT_TRUE(res.segments.empty());
    return true;
}

// GRID lines are 5 apart, through the origin. This square sits between
// them, so no stroke crosses it.
TEST_CASE(Hatch_ASquareBetweenGridLinesDrawsNothing) {
    HatchKernel hk;
    hk.pattern_id = "GRID";
    hk.flags = HATCH_NONE;
    hk.scale = 1.0;
    PolygonWithHoles shape;
    shape.outer = Polygon2D({{0.2, 0.5}, {0.8, 0.5}, {0.8, 1.0}, {0.2, 1.0}});
    hk.boundary_loops.push_back(shape);
    const HatchResult res = compute_hatch_fill(hk);
    ASSERT_EQ(res.error, KernelError::None);
    ASSERT_TRUE(res.segments.empty());
    return true;
}
