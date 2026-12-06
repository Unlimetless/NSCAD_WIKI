// NSCAD 2D CAD Kernel - hatch loop simplicity
//
// The boundary loops of a hatch were only checked for 3 vertices
// and coordinates in range. A space fill on layer SHADED could be stored
// with a bow-tie loop (0,0) (10,10) (10,0) (0,10), directly or through
// stretch_grip, and its fill then depended on the fill rule. A loop with
// fewer than 3 distinct vertices (all vertices coincide, for example) is
// DegeneratePolygon; a loop of more than policy::MAX_SIMPLE_CHECK_VERTICES
// vertices is EntityLimitExceeded; every other outer loop and hole must be
// simple, else SelfIntersectingPolygon. A zero-length edge (a vertex
// repeated next to itself, a last vertex equal to the first) adds no point
// to the boundary: it is ignored and stored unchanged. The loop of
// an associative hatch rebuilt from a bulged boundary is the loop of its
// arcs, so an arc that crosses another edge is refused too. A closed
// polyline whose points all coincide is DegeneratePolyline. The loader
// refuses such a file with CorruptEntity (CorruptBlock for a block entity).
#include "test_framework.h"
#include "kernel.h"
#include "nscad/persistence.hpp"
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <numbers>
#include <string>
#include <vector>

using namespace nscad::kernel;

namespace {

constexpr KernelError kCrossing = KernelError::SelfIntersectingPolygon;
constexpr KernelError kFlat = KernelError::DegeneratePolygon;

const std::vector<Point2D> kOutline = {{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}};
const std::vector<Point2D> kBowTie = {{0.0, 0.0}, {10.0, 10.0}, {10.0, 0.0}, {0.0, 10.0}};

void add_fill_layer(CadDatabase& db) {
    (void)db.add_layer(CadLayer{"SHADED", 0x00FF00, 0.18, "CONTINUOUS", true, false});
}

HatchKernel fill(const std::vector<Point2D>& outer, const std::vector<std::vector<Point2D>>& holes = {}) {
    HatchKernel hk;
    PolygonWithHoles shape;
    shape.outer = Polygon2D(outer);
    for (const auto& h : holes) {
        shape.holes.push_back(Polygon2D(h));
    }
    hk.boundary_loops.push_back(shape);
    return hk;
}

// add_hatch, add_entity and add_block refuse the fill with the error and
// leave the drawing (one valid space fill) and the journal unchanged.
bool add_refused(const HatchKernel& hk, KernelError expected) {
    CadDatabase db;
    add_fill_layer(db);
    (void)db.add_hatch(fill(kOutline), "SHADED");
    const std::string before = serialize_database(db);
    const std::size_t depth = db.undo_depth();
    ASSERT_EQ(db.add_hatch(hk, "SHADED"), uint64_t{0});
    ASSERT_EQ(db.last_error(), expected);
    CadEntity ent;
    ent.become(EntityType::Hatch);
    ent.layer = "SHADED";
    ent.hatch() = hk;
    ASSERT_EQ(db.add_entity(ent), uint64_t{0});
    ASSERT_EQ(db.last_error(), expected);
    CadBlock blk;
    blk.name = "BOX";
    ent.layer = "0";
    blk.entities.push_back(ent);
    ASSERT_FALSE(db.add_block(blk));
    ASSERT_EQ(db.last_error(), expected);
    ASSERT_EQ(db.undo_depth(), depth);
    ASSERT_EQ(serialize_database(db), before);
    return true;
}

bool add_accepted(const HatchKernel& hk) {
    CadDatabase db;
    add_fill_layer(db);
    ASSERT_TRUE(db.add_hatch(hk, "SHADED") != 0);
    return true;
}

// A regular n-gon of radius 1000 around the origin.
std::vector<Point2D> ngon(std::size_t n) {
    std::vector<Point2D> pts;
    pts.reserve(n);
    for (std::size_t i = 0; i < n; ++i) {
        const double a = 2.0 * std::numbers::pi * static_cast<double>(i) / static_cast<double>(n);
        pts.push_back({1000.0 * std::cos(a), 1000.0 * std::sin(a)});
    }
    return pts;
}

std::string json_loop(const std::vector<Point2D>& pts) {
    std::string out = "[";
    for (std::size_t i = 0; i < pts.size(); ++i) {
        if (i != 0) out += ", ";
        out += "[" + std::to_string(static_cast<int>(pts[i].x)) + ".0, " +
               std::to_string(static_cast<int>(pts[i].y)) + ".0]";
    }
    return out + "]";
}

// A saved plan with the space fill on SHADED (or in block BOX).
std::string saved_plan(bool in_block) {
    CadDatabase db;
    add_fill_layer(db);
    if (in_block) {
        CadBlock blk;
        blk.name = "BOX";
        CadEntity ent;
        ent.become(EntityType::Hatch);
        ent.hatch() = fill(kOutline);
        blk.entities.push_back(ent);
        (void)db.add_block(blk);
    } else {
        (void)db.add_hatch(fill(kOutline), "SHADED");
    }
    return serialize_database(db);
}

// The JSON text with the space loop replaced.
std::string with_loop(const std::string& json, const std::vector<Point2D>& pts) {
    std::string out = json;
    const std::string outline = json_loop(kOutline);
    const std::size_t at = out.find(outline);
    if (at == std::string::npos) return out;
    out.replace(at, outline.size(), json_loop(pts));
    return out;
}

bool load_refused(const std::string& json, PersistenceError expected) {
    CadDatabase db;
    add_fill_layer(db);
    (void)db.add_hatch(fill(kOutline), "SHADED");
    const std::string before = serialize_database(db);
    const PersistenceResult r = deserialize_database(db, json);
    ASSERT_FALSE(r.ok);
    ASSERT_EQ(r.error, expected);
    ASSERT_EQ(serialize_database(db), before);
    return true;
}

}  // namespace

// G4: the bow-tie loop was stored. A hole that crosses itself, a loop that
// touches itself at a vertex, a loop that visits a vertex again later (also
// with a zero-length edge in it) and a flat loop that runs back over itself
// are not simple either.
TEST_CASE(SelfIntersectingLoopRefused) {
    ASSERT_TRUE(add_refused(fill(kBowTie), kCrossing));
    const std::vector<Point2D> big = {{-10.0, -10.0}, {20.0, -10.0}, {20.0, 20.0}, {-10.0, 20.0}};
    ASSERT_TRUE(add_refused(fill(big, {kBowTie}), kCrossing));
    // Two squares that share the vertex (10,10).
    const std::vector<Point2D> eight = {{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {20.0, 10.0},
                                        {20.0, 20.0}, {10.0, 20.0}, {10.0, 10.0}, {0.0, 10.0}};
    ASSERT_TRUE(add_refused(fill(eight), kCrossing));
    // The vertex (10,0) visited again later: the loop runs back over itself.
    const std::vector<Point2D> revisit = {{0.0, 0.0}, {10.0, 0.0}, {5.0, 5.0}, {10.0, 0.0}, {0.0, 5.0}};
    ASSERT_TRUE(add_refused(fill(revisit), kCrossing));
    ASSERT_TRUE(add_refused(fill({{0.0, 0.0}, {10.0, 0.0}, {10.0, 0.0}, {5.0, 5.0}, {10.0, 0.0}, {0.0, 5.0}}),
                            kCrossing));
    ASSERT_TRUE(add_refused(fill({{0.0, 0.0}, {5.0, 0.0}, {10.0, 0.0}}), kCrossing));
    ASSERT_TRUE(add_accepted(fill(kOutline)));
    ASSERT_TRUE(add_accepted(fill(big, {kOutline})));
    return true;
}

// A loop whose vertices all coincide or that has only 2 distinct vertices.
TEST_CASE(DegenerateLoopRefused) {
    const std::vector<Point2D> dot = {{5.0, 5.0}, {5.0, 5.0}, {5.0, 5.0}};
    ASSERT_TRUE(add_refused(fill(dot), kFlat));
    ASSERT_TRUE(add_refused(fill({{0.0, 0.0}, {10.0, 0.0}, {0.0, 0.0}}), kFlat));
    ASSERT_TRUE(add_refused(fill({{0.0, 0.0}, {10.0, 0.0}, {10.0, 1e-7}, {0.0, 0.0}}), kFlat));
    ASSERT_TRUE(add_refused(fill(kOutline, {dot}), kFlat));
    return true;
}

// A closed polyline whose points all coincide, with or without bulges, is
// a ring of zero size like 2 closed points without an arc.
TEST_CASE(ClosedPolylineAllPointsCoincideRefused) {
    const std::vector<Point2D> dot = {{5.0, 5.0}, {5.0, 5.0}, {5.0, 5.0}};
    CadDatabase db;
    add_fill_layer(db);
    const std::string before = serialize_database(db);
    for (const std::vector<double>& bulges : {std::vector<double>{}, std::vector<double>{1.0, 1.0, 1.0}}) {
        ASSERT_EQ(db.add_polyline(dot, bulges, true, "SHADED"), uint64_t{0});
        ASSERT_EQ(db.last_error(), KernelError::DegeneratePolyline);
    }
    ASSERT_EQ(db.add_polyline({{5.0, 5.0}, {5.0, 5.0 + 1e-7}, {5.0, 5.0}, {5.0, 5.0}}, true, "SHADED"), uint64_t{0});
    ASSERT_EQ(db.last_error(), KernelError::DegeneratePolyline);
    ASSERT_EQ(serialize_database(db), before);
    // An open polyline is not a closed shape; a closed triangle is kept.
    ASSERT_TRUE(db.add_polyline(dot, false, "SHADED") != 0);
    const uint64_t id = db.add_polyline({{0.0, 0.0}, {10.0, 0.0}, {0.0, 10.0}}, true, "SHADED");
    ASSERT_TRUE(id != 0);
    // Moving the corners onto one point is refused.
    const GripPoint corner{{10.0, 0.0}, GripRole::Endpoint, id, 1};
    ASSERT_EQ(db.stretch_grip(id, corner, {0.0, 0.0}), StretchResult::Ok);
    const GripPoint top{{0.0, 10.0}, GripRole::Endpoint, id, 2};
    ASSERT_EQ(db.stretch_grip(id, top, {0.0, 0.0}), StretchResult::DegenerateShape);
    ASSERT_EQ(db.last_error(), KernelError::DegeneratePolyline);
    return true;
}

// A zero-length edge adds no point to the boundary: a closing duplicate or
// a vertex repeated next to itself (within policy::MIN_LEN_SQ) is ignored
// by the check, and the loop is stored as given.
TEST_CASE(ZeroLengthEdgesIgnored) {
    const std::vector<Point2D> closed = {{0.0, 0.0}, {10.0, 0.0}, {10.0, 5.0}, {0.0, 5.0}, {0.0, 0.0}};
    const std::vector<Point2D> repeated = {{0.0, 0.0}, {10.0, 0.0}, {10.0, 0.0}, {10.0, 5.0}, {0.0, 5.0}};
    const std::vector<Point2D> near = {{0.0, 0.0}, {10.0, 0.0}, {10.0, 1e-7}, {10.0, 5.0}, {0.0, 5.0}};
    const std::vector<Point2D> big = {{-10.0, -10.0}, {20.0, -10.0}, {20.0, 20.0}, {-10.0, 20.0}, {-10.0, -10.0}};
    for (const HatchKernel& hk : {fill(closed), fill(repeated), fill(near), fill(big, {closed, repeated})}) {
        CadDatabase db;
        add_fill_layer(db);
        const uint64_t id = db.add_hatch(hk, "SHADED");
        ASSERT_TRUE(id != 0);
        const PolygonWithHoles& kept = db.get_entity(id)->hatch().boundary_loops.at(0);
        ASSERT_EQ(kept.outer.vertices.size(), hk.boundary_loops.at(0).outer.vertices.size());
        ASSERT_EQ(kept.holes.size(), hk.boundary_loops.at(0).holes.size());
        const std::string json = serialize_database(db);
        CadDatabase again;
        ASSERT_TRUE(deserialize_database(again, json).ok);
        ASSERT_EQ(serialize_database(again), json);
    }
    // Dragging a corner onto its neighbour leaves a zero-length edge: the
    // triangle that is left is kept with its 4 stored vertices.
    CadDatabase db;
    add_fill_layer(db);
    const uint64_t id = db.add_hatch(fill(kOutline), "SHADED");
    const GripPoint corner{{0.0, 10.0}, GripRole::Endpoint, id, 3};
    ASSERT_EQ(db.stretch_grip(id, corner, {0.0, 0.0}), StretchResult::Ok);
    ASSERT_EQ(db.get_entity(id)->hatch().boundary_loops.at(0).outer.vertices.size(), std::size_t{4});
    return true;
}

// Q16: a loop of more than 4096 vertices is refused before the pairwise
// check; a loop of exactly 4096 vertices is checked and kept, also with a
// closing duplicate (4097 stored vertices), as the cap counts the vertices
// without zero-length edges.
TEST_CASE(LoopOverVertexCapRefused) {
    ASSERT_EQ(policy::MAX_SIMPLE_CHECK_VERTICES, std::size_t{4096});
    ASSERT_TRUE(add_refused(fill(ngon(4097)), KernelError::EntityLimitExceeded));
    ASSERT_TRUE(add_refused(fill(ngon(8000), {kOutline}), KernelError::EntityLimitExceeded));
    ASSERT_TRUE(add_accepted(fill(ngon(4096))));
    std::vector<Point2D> closed = ngon(4096);
    closed.push_back(closed.front());
    ASSERT_TRUE(add_accepted(fill(closed)));
    return true;
}

// stretch_grip that drags a corner of the fill across the far edge is
// refused and changes nothing; a drag that keeps the loop simple works.
TEST_CASE(StretchGripMakingBowTieRefused) {
    CadDatabase db;
    add_fill_layer(db);
    const uint64_t id = db.add_hatch(fill(kOutline), "SHADED");
    ASSERT_TRUE(id != 0);
    const std::string before = serialize_database(db);
    const std::size_t depth = db.undo_depth();
    const GripPoint corner{{0.0, 10.0}, GripRole::Endpoint, id, 3};
    ASSERT_EQ(db.stretch_grip(id, corner, {15.0, 5.0}), StretchResult::InvalidResult);
    ASSERT_EQ(db.last_error(), kCrossing);
    ASSERT_EQ(serialize_database(db), before);
    ASSERT_EQ(db.undo_depth(), depth);
    ASSERT_EQ(db.stretch_grip(id, corner, {5.0, 15.0}), StretchResult::Ok);
    return true;
}

// The loop of an associative fill over a bulged boundary is the loop of
// its arcs (Geometry::tessellate_polyline). The kernel stores
// it when the fill gives no loop; the chord loop, which is not
// f of the boundary, is refused. On a 10 by 3 strip a bulge of -0.5 bows 2.5
// into it and the loop follows a move and a copy; a bulge of -0.8 bows 4,
// so the arc crosses the top edge and the fill is refused when it is made
// (it used to be made, and only the move and the copy were refused).
TEST_CASE(BulgedBoundaryLoopChecked) {
    const std::vector<Point2D> strip = {{0.0, 0.0}, {10.0, 0.0}, {10.0, 3.0}, {0.0, 3.0}};
    for (const double bulge : {-0.5, -0.8}) {
        CadDatabase db;
        add_fill_layer(db);
        const uint64_t outline = db.add_polyline(strip, {bulge, 0.0, 0.0, 0.0}, true, "SHADED");
        ASSERT_TRUE(outline != 0);
        ASSERT_EQ(db.add_hatch_associative(fill(strip), {outline}, "SHADED"), uint64_t{0});
        ASSERT_EQ(db.last_error(), (bulge < -0.6 ? kCrossing : KernelError::InvalidEntityProperty));
        HatchKernel arcs = fill(strip);
        arcs.boundary_loops.clear();
        const uint64_t id = db.add_hatch_associative(arcs, {outline}, "SHADED");
        if (bulge < -0.6) {
            ASSERT_EQ(id, uint64_t{0});
            ASSERT_EQ(db.last_error(), kCrossing);
            continue;
        }
        ASSERT_TRUE(id != 0);
        SelectionSet both;
        (void)both.add(outline);
        (void)both.add(id);
        db.set_selection(both);
        ASSERT_EQ(db.transform_selection(Transform2D::translation({1.0, 0.0})), std::size_t{2});
        const Polygon2D& loop = db.get_entity(id)->hatch().boundary_loops.at(0).outer;
        ASSERT_TRUE(loop.size() > strip.size());
        ASSERT_NEAR(loop.bounds().max_pt.y, 3.0, 1e-9);
        ASSERT_TRUE(loop.contains_point({6.0, 2.6}));
        ASSERT_FALSE(loop.contains_point({6.0, 2.4}));
        SelectionSet alone;
        (void)alone.add(id);
        db.set_selection(alone);
        ASSERT_EQ(db.copy_selection({0.0, 50.0}), std::size_t{1});
    }
    return true;
}

TEST_CASE(Load_BadLoopsRefused) {
    const std::string outline = saved_plan(false);
    const std::vector<Point2D> dot = {{5.0, 5.0}, {5.0, 5.0}, {5.0, 5.0}};
    for (const std::vector<Point2D>* bad : {&kBowTie, &dot}) {
        const std::string json = with_loop(outline, *bad);
        ASSERT_TRUE(json != outline);
        ASSERT_TRUE(load_refused(json, PersistenceError::CorruptEntity));
    }
    const std::string block = saved_plan(true);
    ASSERT_TRUE(with_loop(block, kBowTie) != block);
    ASSERT_TRUE(load_refused(with_loop(block, kBowTie), PersistenceError::CorruptBlock));
    const std::vector<Point2D> closed = {{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}, {0.0, 0.0}};
    const std::string with_duplicate = with_loop(outline, closed);
    ASSERT_TRUE(with_duplicate != outline);
    for (const std::string* json : {&outline, &block, &with_duplicate}) {
        CadDatabase db;
        ASSERT_TRUE(deserialize_database(db, *json).ok);
        ASSERT_EQ(serialize_database(db), *json);
    }
    return true;
}
