// NSCAD 2D CAD Kernel - trim span. A stored arc whose ends lie
// outside one turn still cuts on the forward sweep. A cutter counts
// only on its own span: a segment that misses, or an arc whose
// sweep does not contain the hit, is no cut. A trim removes the
// stretch between the hits on either side of the pick.
#include "test_framework.h"
#include "kernel.h"
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

using namespace nscad::kernel;

namespace {

const CadEntity* other_of(const CadDatabase& db, uint64_t id, EntityType type) {
    const CadEntity* found = nullptr;
    for (const CadEntity& e : db.entities()) {
        if (e.id == id || e.type() != type) continue;
        found = &e;
    }
    return found;
}

// An added entity keeps its id after undo: next_id is not rewound.
std::string drop_next_id(std::string doc) {
    const std::string key = "\"next_id\": ";
    const std::size_t at = doc.find(key);
    if (at == std::string::npos) return doc;
    const std::size_t comma = doc.find(',', at);
    if (comma == std::string::npos) return doc;
    doc.erase(at, comma - at + 1);
    return doc;
}

bool refused(CadDatabase& db, uint64_t id, const std::vector<uint64_t>& cuts, const Point2D& pick) {
    const std::string before = db.serialize();
    const std::size_t depth = db.undo_depth();
    if (db.trim_entity(id, cuts, pick)) return false;
    if (db.last_error() != KernelError::NoIntersection) return false;
    if (db.undo_depth() != depth) return false;
    return db.serialize() == before;
}

bool one_undo(CadDatabase& db, const std::string& before, const std::string& after) {
    const std::size_t depth = db.undo_depth();
    if (depth == 0 || !db.undo()) return false;
    if (db.undo_depth() + 1 != depth) return false;
    if (drop_next_id(db.serialize()) != drop_next_id(before)) return false;
    if (!db.redo()) return false;
    if (db.undo_depth() != depth) return false;
    return db.serialize() == after;
}

} // namespace

// Stored start 4*pi and end pi/2 is a quarter turn. A radial cutter
// at pi/4, pick past it, shortens the end to that direction.
TEST_CASE(TrimArc_StoredAnglePastOneTurnCuts) {
    CadDatabase db;
    const double start = 4.0 * PI;
    const uint64_t arc = db.add_arc({0.0, 0.0}, 1.0, start, PI * 0.5);
    ASSERT_TRUE(arc != 0);
    const double a = PI * 0.25;
    const uint64_t cut = db.add_line({0.0, 0.0}, {2.0 * std::cos(a), 2.0 * std::sin(a)});
    ASSERT_TRUE(cut != 0);
    const double pick = PI / 3.0;
    ASSERT_TRUE(db.trim_entity(arc, {cut}, {std::cos(pick), std::sin(pick)}));
    const CadEntity* e = db.get_entity(arc);
    ASSERT_TRUE(e != nullptr);
    ASSERT_NEAR(e->start_angle(), start, 0.0);
    ASSERT_NEAR(e->end_angle(), start + a, 1e-12);
    ASSERT_NEAR(Geometry::normalize_angle(e->end_angle()), a, 1e-12);
    return true;
}

// A polyline cutter crosses the arc. The arc shortens to that hit.
TEST_CASE(TrimArc_PolylineCutterCuts) {
    CadDatabase db;
    const uint64_t arc = db.add_arc({0.0, 0.0}, 1.0, 0.0, PI * 0.5);
    const uint64_t cut = db.add_polyline({{-1.0, 0.5}, {2.0, 0.5}, {2.0, 2.0}}, false);
    ASSERT_TRUE(arc != 0 && cut != 0);
    const double pick = PI / 3.0;
    ASSERT_TRUE(db.trim_entity(arc, {cut}, {std::cos(pick), std::sin(pick)}));
    const CadEntity* e = db.get_entity(arc);
    ASSERT_TRUE(e != nullptr);
    ASSERT_NEAR(e->start_angle(), 0.0, 0.0);
    ASSERT_NEAR(std::sin(e->end_angle()), 0.5, 1e-12);
    ASSERT_TRUE(std::cos(e->end_angle()) > 0.0);
    return true;
}

// The infinite line y = 0.5 crosses the quarter arc. The segment
// itself sits at x = 2..3 and misses it.
TEST_CASE(TrimArc_LineShortOfArcIsNoIntersection) {
    CadDatabase db;
    const uint64_t arc = db.add_arc({0.0, 0.0}, 1.0, 0.0, PI * 0.5);
    const uint64_t cut = db.add_line({2.0, 0.5}, {3.0, 0.5});
    ASSERT_TRUE(arc != 0 && cut != 0);
    const std::string before = db.serialize();
    const double pick = PI / 6.0;
    ASSERT_FALSE(db.trim_entity(arc, {cut}, {std::cos(pick), std::sin(pick)}));
    ASSERT_EQ(db.last_error(), KernelError::NoIntersection);
    ASSERT_EQ(db.serialize(), before);
    return true;
}

// Two unit circles meet at angle pi/3 on the target. From the cutter
// centre that direction is 2*pi/3, outside the cutter sweep [0, pi/2].
TEST_CASE(TrimArc_ArcCutterOffItsSpanIsNoIntersection) {
    CadDatabase db;
    const uint64_t arc = db.add_arc({0.0, 0.0}, 1.0, 0.0, PI * 0.5);
    const uint64_t cut = db.add_arc({1.0, 0.0}, 1.0, 0.0, PI * 0.5);
    ASSERT_TRUE(arc != 0 && cut != 0);
    const std::string before = db.serialize();
    const double pick = PI / 6.0;
    ASSERT_FALSE(db.trim_entity(arc, {cut}, {std::cos(pick), std::sin(pick)}));
    ASSERT_EQ(db.last_error(), KernelError::NoIntersection);
    ASSERT_EQ(db.serialize(), before);
    return true;
}

// The same meeting point lies on a cutter sweep [pi/2, pi].
TEST_CASE(TrimArc_ArcCutterOnItsSpanCuts) {
    CadDatabase db;
    const uint64_t arc = db.add_arc({0.0, 0.0}, 1.0, 0.0, PI * 0.5);
    const uint64_t cut = db.add_arc({1.0, 0.0}, 1.0, PI * 0.5, PI);
    ASSERT_TRUE(arc != 0 && cut != 0);
    const double pick = PI / 6.0;
    ASSERT_TRUE(db.trim_entity(arc, {cut}, {std::cos(pick), std::sin(pick)}));
    const CadEntity* e = db.get_entity(arc);
    ASSERT_TRUE(e != nullptr);
    ASSERT_NEAR(e->start_angle(), PI / 3.0, 1e-12);
    ASSERT_NEAR(e->end_angle(), PI * 0.5, 1e-12);
    return true;
}

// Closed square, cutter y = 2, pick (4, 1). The pick lies on the
// stretch that wraps the seam, so that whole stretch goes and one
// open chain remains: (4,2)-(4,4)-(0,4)-(0,2).
TEST_CASE(TrimPolyline_ClosedSquareTwoHitsOpensOneChain) {
    CadDatabase db;
    const uint64_t pl = db.add_polyline(
        {{0.0, 0.0}, {4.0, 0.0}, {4.0, 4.0}, {0.0, 4.0}}, true);
    ASSERT_TRUE(pl != 0);
    CadEntity filled = *db.get_entity(pl);
    filled.fill() = true;
    ASSERT_TRUE(db.update_entity(filled));
    const uint64_t cut = db.add_line({-1.0, 2.0}, {5.0, 2.0});
    ASSERT_TRUE(cut != 0);
    const std::string before = db.serialize();
    ASSERT_TRUE(db.trim_entity(pl, {cut}, {4.0, 1.0}));
    const CadEntity* e = db.get_entity(pl);
    ASSERT_TRUE(e != nullptr);
    ASSERT_FALSE(e->is_closed());
    ASSERT_FALSE(e->fill());
    ASSERT_EQ(e->points().size(), std::size_t{4});
    ASSERT_EQ(db.entities().size(), std::size_t{2});
    ASSERT_TRUE(other_of(db, pl, EntityType::Polyline) == nullptr);
    ASSERT_NEAR(e->points()[0].x, 4.0, 0.0);
    ASSERT_NEAR(e->points()[0].y, 2.0, 0.0);
    ASSERT_NEAR(e->points()[1].x, 4.0, 0.0);
    ASSERT_NEAR(e->points()[1].y, 4.0, 0.0);
    ASSERT_NEAR(e->points()[2].x, 0.0, 0.0);
    ASSERT_NEAR(e->points()[2].y, 4.0, 0.0);
    ASSERT_NEAR(e->points()[3].x, 0.0, 0.0);
    ASSERT_NEAR(e->points()[3].y, 2.0, 0.0);
    const std::string after = db.serialize();
    ASSERT_TRUE(one_undo(db, before, after));
    return true;
}

// One cutter crosses both edges of an open L. The corner between
// the two hits is removed. The original id keeps the part after
// the pick; the part before it is a second polyline.
TEST_CASE(TrimPolyline_OpenChainCutAcrossTwoEdges) {
    CadDatabase db;
    const uint64_t pl = db.add_polyline({{0.0, 0.0}, {4.0, 0.0}, {4.0, 4.0}}, false);
    const uint64_t cut = db.add_line({1.0, -1.0}, {5.0, 3.0});
    ASSERT_TRUE(pl != 0 && cut != 0);
    const std::string before = db.serialize();
    ASSERT_TRUE(db.trim_entity(pl, {cut}, {3.0, 0.0}));
    const CadEntity* kept = db.get_entity(pl);
    const CadEntity* rest = other_of(db, pl, EntityType::Polyline);
    ASSERT_TRUE(kept != nullptr && rest != nullptr);
    ASSERT_EQ(db.entities().size(), std::size_t{3});
    ASSERT_EQ(kept->points().size(), std::size_t{2});
    ASSERT_NEAR(kept->points()[0].x, 4.0, 0.0);
    ASSERT_NEAR(kept->points()[0].y, 2.0, 0.0);
    ASSERT_NEAR(kept->points()[1].x, 4.0, 0.0);
    ASSERT_NEAR(kept->points()[1].y, 4.0, 0.0);
    ASSERT_EQ(rest->points().size(), std::size_t{2});
    ASSERT_NEAR(rest->points()[0].x, 0.0, 0.0);
    ASSERT_NEAR(rest->points()[0].y, 0.0, 0.0);
    ASSERT_NEAR(rest->points()[1].x, 2.0, 0.0);
    ASSERT_NEAR(rest->points()[1].y, 0.0, 0.0);
    const std::string after = db.serialize();
    ASSERT_TRUE(one_undo(db, before, after));
    return true;
}

// A middle pick on an open chain, between two hits, leaves both
// outer pieces. Points are the hit points, not a shortened neighbour.
TEST_CASE(TrimPolyline_MiddlePickSplitsExactPoints) {
    CadDatabase db;
    const uint64_t pl = db.add_polyline({{0.0, 0.0}, {10.0, 0.0}}, false);
    const uint64_t c1 = db.add_line({3.0, -1.0}, {3.0, 1.0});
    const uint64_t c2 = db.add_line({7.0, -1.0}, {7.0, 1.0});
    ASSERT_TRUE(pl != 0 && c1 != 0 && c2 != 0);
    const std::string before = db.serialize();
    ASSERT_TRUE(db.trim_entity(pl, {c1, c2}, {5.0, 0.0}));
    const CadEntity* kept = db.get_entity(pl);
    const CadEntity* rest = other_of(db, pl, EntityType::Polyline);
    ASSERT_TRUE(kept != nullptr && rest != nullptr);
    ASSERT_EQ(kept->points().size(), std::size_t{2});
    ASSERT_NEAR(kept->points()[0].x, 7.0, 1e-12);
    ASSERT_NEAR(kept->points()[0].y, 0.0, 0.0);
    ASSERT_NEAR(kept->points()[1].x, 10.0, 0.0);
    ASSERT_NEAR(kept->points()[1].y, 0.0, 0.0);
    ASSERT_EQ(rest->points().size(), std::size_t{2});
    ASSERT_NEAR(rest->points()[0].x, 0.0, 0.0);
    ASSERT_NEAR(rest->points()[0].y, 0.0, 0.0);
    ASSERT_NEAR(rest->points()[1].x, 3.0, 1e-12);
    ASSERT_NEAR(rest->points()[1].y, 0.0, 0.0);
    const std::string after = db.serialize();
    ASSERT_TRUE(one_undo(db, before, after));
    return true;
}

// Bulge 1 on (0,0)-(2,0) is the lower semicircle. A cutter at x = 1
// hits (1,-1). The pick is on the later half, so the kept arc is the
// quarter from (0,0) to (1,-1) and its bulge is tan of that sweep / 4.
TEST_CASE(TrimPolyline_BulgeEdgeCut) {
    CadDatabase db;
    const uint64_t pl = db.add_polyline({{0.0, 0.0}, {2.0, 0.0}}, {1.0, 0.0}, false);
    const uint64_t cut = db.add_line({1.0, -2.0}, {1.0, 1.0});
    ASSERT_TRUE(pl != 0 && cut != 0);
    const double ang = PI + PI * 0.75;
    const Point2D pick{1.0 + std::cos(ang), std::sin(ang)};
    const std::string before = db.serialize();
    ASSERT_TRUE(db.trim_entity(pl, {cut}, pick));
    const CadEntity* e = db.get_entity(pl);
    ASSERT_TRUE(e != nullptr);
    ASSERT_TRUE(other_of(db, pl, EntityType::Polyline) == nullptr);
    ASSERT_EQ(e->points().size(), std::size_t{2});
    ASSERT_EQ(e->bulges().size(), std::size_t{2});
    ASSERT_NEAR(e->points()[0].x, 0.0, 0.0);
    ASSERT_NEAR(e->points()[0].y, 0.0, 0.0);
    ASSERT_NEAR(e->points()[1].x, 1.0, 1e-12);
    ASSERT_NEAR(e->points()[1].y, -1.0, 1e-12);
    ASSERT_NEAR(e->bulges()[0], std::tan(PI * 0.125), 1e-12);
    ASSERT_NEAR(e->bulges()[1], 0.0, 0.0);
    const std::string after = db.serialize();
    ASSERT_TRUE(one_undo(db, before, after));
    return true;
}

// The same semicircle with a negative bulge runs the other way,
// through (1, 1). The kept quarter takes the negative bulge.
TEST_CASE(TrimPolyline_ClockwiseBulgeEdgeCut) {
    CadDatabase db;
    const uint64_t pl = db.add_polyline({{0.0, 0.0}, {2.0, 0.0}}, {-1.0, 0.0}, false);
    const uint64_t cut = db.add_line({1.0, -1.0}, {1.0, 2.0});
    ASSERT_TRUE(pl != 0 && cut != 0);
    const double ang = PI * 0.25;
    const Point2D pick{1.0 + std::cos(ang), std::sin(ang)};
    const std::string before = db.serialize();
    ASSERT_TRUE(db.trim_entity(pl, {cut}, pick));
    const CadEntity* e = db.get_entity(pl);
    ASSERT_TRUE(e != nullptr);
    ASSERT_TRUE(other_of(db, pl, EntityType::Polyline) == nullptr);
    ASSERT_EQ(e->points().size(), std::size_t{2});
    ASSERT_EQ(e->bulges().size(), std::size_t{2});
    ASSERT_NEAR(e->points()[0].x, 0.0, 0.0);
    ASSERT_NEAR(e->points()[0].y, 0.0, 0.0);
    ASSERT_NEAR(e->points()[1].x, 1.0, 1e-12);
    ASSERT_NEAR(e->points()[1].y, 1.0, 1e-12);
    ASSERT_NEAR(e->bulges()[0], -std::tan(PI * 0.125), 1e-12);
    ASSERT_NEAR(e->bulges()[1], 0.0, 0.0);
    const std::string after = db.serialize();
    ASSERT_TRUE(one_undo(db, before, after));
    return true;
}

// A closed chain with a single hit is not trimmed.
TEST_CASE(TrimPolyline_ClosedOneHitIsNoIntersection) {
    CadDatabase db;
    const uint64_t pl = db.add_polyline(
        {{0.0, 0.0}, {4.0, 0.0}, {4.0, 4.0}, {0.0, 4.0}}, true);
    const uint64_t cut = db.add_line({2.0, -1.0}, {2.0, 1.0});
    ASSERT_TRUE(pl != 0 && cut != 0);
    const std::string before = db.serialize();
    const std::size_t depth = db.undo_depth();
    ASSERT_FALSE(db.trim_entity(pl, {cut}, {2.0, 0.0}));
    ASSERT_EQ(db.last_error(), KernelError::NoIntersection);
    ASSERT_EQ(db.serialize(), before);
    ASSERT_EQ(db.undo_depth(), depth);
    const CadEntity* e = db.get_entity(pl);
    ASSERT_TRUE(e != nullptr && e->is_closed());
    ASSERT_EQ(e->points().size(), std::size_t{4});
    return true;
}

// A cutter through the corner hits both edges at that vertex. The
// two hits are one, and the chain keeps the stored corner.
TEST_CASE(TrimPolyline_HitAtVertex) {
    CadDatabase db;
    const uint64_t pl = db.add_polyline({{0.0, 0.0}, {4.0, 0.0}, {4.0, 4.0}}, false);
    const uint64_t cut = db.add_line({3.0, -1.0}, {5.0, 1.0});
    ASSERT_TRUE(pl != 0 && cut != 0);
    const std::string before = db.serialize();
    ASSERT_TRUE(db.trim_entity(pl, {cut}, {4.0, 2.0}));
    const CadEntity* e = db.get_entity(pl);
    ASSERT_TRUE(e != nullptr);
    ASSERT_TRUE(other_of(db, pl, EntityType::Polyline) == nullptr);
    ASSERT_EQ(db.entities().size(), std::size_t{2});
    ASSERT_EQ(e->points().size(), std::size_t{2});
    ASSERT_NEAR(e->points()[0].x, 0.0, 0.0);
    ASSERT_NEAR(e->points()[0].y, 0.0, 0.0);
    ASSERT_NEAR(e->points()[1].x, 4.0, 0.0);
    ASSERT_NEAR(e->points()[1].y, 0.0, 0.0);
    const std::string after = db.serialize();
    ASSERT_TRUE(one_undo(db, before, after));
    return true;
}

// Two hits on a line, pick between them: two lines. The original id
// is the piece after the pick.
TEST_CASE(TrimLine_MiddlePickSplitsTwoLines) {
    CadDatabase db;
    const uint64_t ln = db.add_line({0.0, 0.0}, {10.0, 0.0});
    const uint64_t c1 = db.add_line({3.0, -1.0}, {3.0, 1.0});
    const uint64_t c2 = db.add_line({7.0, -1.0}, {7.0, 1.0});
    ASSERT_TRUE(ln != 0 && c1 != 0 && c2 != 0);
    const std::string before = db.serialize();
    ASSERT_TRUE(db.trim_entity(ln, {c1, c2}, {5.0, 0.0}));
    const CadEntity* kept = db.get_entity(ln);
    ASSERT_TRUE(kept != nullptr);
    ASSERT_EQ(kept->type(), EntityType::Line);
    ASSERT_NEAR(kept->start_pt().x, 7.0, 1e-12);
    ASSERT_NEAR(kept->start_pt().y, 0.0, 0.0);
    ASSERT_NEAR(kept->end_pt().x, 10.0, 0.0);
    ASSERT_NEAR(kept->end_pt().y, 0.0, 0.0);
    const CadEntity* rest = nullptr;
    for (const CadEntity& e : db.entities()) {
        if (e.id == ln || e.id == c1 || e.id == c2) continue;
        rest = &e;
    }
    ASSERT_TRUE(rest != nullptr);
    ASSERT_EQ(rest->type(), EntityType::Line);
    ASSERT_NEAR(rest->start_pt().x, 0.0, 0.0);
    ASSERT_NEAR(rest->start_pt().y, 0.0, 0.0);
    ASSERT_NEAR(rest->end_pt().x, 3.0, 1e-12);
    ASSERT_NEAR(rest->end_pt().y, 0.0, 0.0);
    ASSERT_EQ(db.entities().size(), std::size_t{4});
    const std::string after = db.serialize();
    ASSERT_TRUE(one_undo(db, before, after));
    return true;
}

// Two hits on a circle. The picked semicircle goes; the other remains
// as one arc. The x axis hits (1,0) and (-1,0); a pick at (0,1) leaves
// the lower semicircle, start pi, sweep pi.
TEST_CASE(TrimCircle_TwoHitsBecomesArc) {
    CadDatabase db;
    const uint64_t cir = db.add_circle({0.0, 0.0}, 1.0);
    const uint64_t cut = db.add_line({-2.0, 0.0}, {2.0, 0.0});
    ASSERT_TRUE(cir != 0 && cut != 0);
    const std::string before = db.serialize();
    ASSERT_TRUE(db.trim_entity(cir, {cut}, {0.0, 1.0}));
    const CadEntity* e = db.get_entity(cir);
    ASSERT_TRUE(e != nullptr);
    ASSERT_EQ(e->type(), EntityType::Arc);
    ASSERT_EQ(db.entities().size(), std::size_t{2});
    ASSERT_NEAR(e->center_pt().x, 0.0, 0.0);
    ASSERT_NEAR(e->center_pt().y, 0.0, 0.0);
    ASSERT_NEAR(e->radius(), 1.0, 0.0);
    ASSERT_NEAR(e->start_angle(), PI, 1e-12);
    ASSERT_NEAR(e->end_angle(), TWO_PI, 1e-12);
    const std::string after = db.serialize();
    ASSERT_TRUE(one_undo(db, before, after));
    return true;
}

// A tangent meets a circle once. One hit does not open it.
TEST_CASE(TrimCircle_OneHitIsNoIntersection) {
    CadDatabase db;
    const uint64_t cir = db.add_circle({0.0, 0.0}, 1.0);
    const uint64_t cut = db.add_line({1.0, -1.0}, {1.0, 1.0});
    ASSERT_TRUE(cir != 0 && cut != 0);
    const std::string before = db.serialize();
    const std::size_t depth = db.undo_depth();
    ASSERT_FALSE(db.trim_entity(cir, {cut}, {0.0, 1.0}));
    ASSERT_EQ(db.last_error(), KernelError::NoIntersection);
    ASSERT_EQ(db.serialize(), before);
    ASSERT_EQ(db.undo_depth(), depth);
    ASSERT_EQ(db.get_entity(cir)->type(), EntityType::Circle);
    return true;
}

// Two hits on an arc, pick between them: two arcs. The original id
// keeps the part after the pick.
TEST_CASE(TrimArc_MiddlePickSplitsTwoArcs) {
    CadDatabase db;
    const uint64_t arc = db.add_arc({0.0, 0.0}, 1.0, 0.0, PI);
    const double a0 = PI / 6.0;
    const double a1 = PI * 0.5;
    const uint64_t c0 = db.add_line({0.0, 0.0}, {2.0 * std::cos(a0), 2.0 * std::sin(a0)});
    const uint64_t c1 = db.add_line({0.0, 0.0}, {2.0 * std::cos(a1), 2.0 * std::sin(a1)});
    ASSERT_TRUE(arc != 0 && c0 != 0 && c1 != 0);
    const double pick = PI / 3.0;
    const std::string before = db.serialize();
    ASSERT_TRUE(db.trim_entity(arc, {c0, c1}, {std::cos(pick), std::sin(pick)}));
    const CadEntity* kept = db.get_entity(arc);
    const CadEntity* rest = other_of(db, arc, EntityType::Arc);
    ASSERT_TRUE(kept != nullptr && rest != nullptr);
    ASSERT_NEAR(kept->start_angle(), a1, 1e-12);
    ASSERT_NEAR(kept->end_angle(), PI, 1e-12);
    ASSERT_NEAR(rest->start_angle(), 0.0, 0.0);
    ASSERT_NEAR(rest->end_angle(), a0, 1e-12);
    const std::string after = db.serialize();
    ASSERT_TRUE(one_undo(db, before, after));
    return true;
}

// A pick on a hit, or 0.5 um along the curve from one, names no side.
// 2 um past that hit still removes only the stretch that contains the pick.
TEST_CASE(TrimLine_PickOnHitIsAmbiguous) {
    CadDatabase db;
    const uint64_t ln = db.add_line({0.0, 0.0}, {10.0, 0.0});
    const uint64_t c1 = db.add_line({3.0, -1.0}, {3.0, 1.0});
    const uint64_t c2 = db.add_line({7.0, -1.0}, {7.0, 1.0});
    ASSERT_TRUE(ln != 0 && c1 != 0 && c2 != 0);
    const std::vector<uint64_t> cuts{c1, c2};
    ASSERT_TRUE(refused(db, ln, cuts, {3.0, 0.0}));
    ASSERT_TRUE(refused(db, ln, cuts, {3.0 + 0.5e-6, 0.0}));
    const std::string before = db.serialize();
    ASSERT_TRUE(db.trim_entity(ln, cuts, {3.0 + 2e-6, 0.0}));
    const CadEntity* kept = db.get_entity(ln);
    ASSERT_TRUE(kept != nullptr);
    ASSERT_NEAR(kept->start_pt().x, 7.0, 1e-12);
    ASSERT_NEAR(kept->end_pt().x, 10.0, 0.0);
    const CadEntity* rest = nullptr;
    for (const CadEntity& e : db.entities()) {
        if (e.id == ln || e.id == c1 || e.id == c2) continue;
        rest = &e;
    }
    ASSERT_TRUE(rest != nullptr);
    ASSERT_NEAR(rest->start_pt().x, 0.0, 0.0);
    ASSERT_NEAR(rest->end_pt().x, 3.0, 1e-12);
    const std::string after = db.serialize();
    ASSERT_TRUE(one_undo(db, before, after));
    return true;
}

TEST_CASE(TrimArc_PickOnHitIsAmbiguous) {
    CadDatabase db;
    const uint64_t arc = db.add_arc({0.0, 0.0}, 1.0, 0.0, PI);
    const double a0 = PI / 6.0;
    const double a1 = PI * 0.5;
    const uint64_t c0 = db.add_line({0.0, 0.0}, {2.0 * std::cos(a0), 2.0 * std::sin(a0)});
    const uint64_t c1 = db.add_line({0.0, 0.0}, {2.0 * std::cos(a1), 2.0 * std::sin(a1)});
    ASSERT_TRUE(arc != 0 && c0 != 0 && c1 != 0);
    const std::vector<uint64_t> cuts{c0, c1};
    ASSERT_TRUE(refused(db, arc, cuts, {std::cos(a1), std::sin(a1)}));
    ASSERT_TRUE(refused(db, arc, cuts, {std::cos(a1 - 0.5e-6), std::sin(a1 - 0.5e-6)}));
    const std::string before = db.serialize();
    const double side = a1 - 2e-6;
    ASSERT_TRUE(db.trim_entity(arc, cuts, {std::cos(side), std::sin(side)}));
    const CadEntity* kept = db.get_entity(arc);
    const CadEntity* rest = other_of(db, arc, EntityType::Arc);
    ASSERT_TRUE(kept != nullptr && rest != nullptr);
    ASSERT_NEAR(kept->start_angle(), a1, 1e-12);
    ASSERT_NEAR(kept->end_angle(), PI, 1e-12);
    ASSERT_NEAR(rest->start_angle(), 0.0, 0.0);
    ASSERT_NEAR(rest->end_angle(), a0, 1e-12);
    const std::string after = db.serialize();
    ASSERT_TRUE(one_undo(db, before, after));
    return true;
}

TEST_CASE(TrimCircle_PickOnHitIsAmbiguous) {
    CadDatabase db;
    const uint64_t cir = db.add_circle({0.0, 0.0}, 1.0);
    const uint64_t cx = db.add_line({-2.0, 0.0}, {2.0, 0.0});
    const uint64_t cy = db.add_line({0.0, 0.0}, {0.0, 2.0});
    ASSERT_TRUE(cir != 0 && cx != 0 && cy != 0);
    const std::vector<uint64_t> cuts{cx, cy};
    const double top = PI * 0.5;
    ASSERT_TRUE(refused(db, cir, cuts, {std::cos(top), std::sin(top)}));
    ASSERT_TRUE(refused(db, cir, cuts, {std::cos(top + 0.5e-6), std::sin(top + 0.5e-6)}));
    const std::string before = db.serialize();
    const double side = top + 2e-6;
    ASSERT_TRUE(db.trim_entity(cir, cuts, {std::cos(side), std::sin(side)}));
    const CadEntity* e = db.get_entity(cir);
    ASSERT_TRUE(e != nullptr);
    ASSERT_EQ(e->type(), EntityType::Arc);
    ASSERT_EQ(db.entities().size(), std::size_t{3});
    ASSERT_NEAR(e->start_angle(), PI, 1e-12);
    ASSERT_NEAR(e->end_angle() - e->start_angle(), PI * 1.5, 1e-12);
    const std::string after = db.serialize();
    ASSERT_TRUE(one_undo(db, before, after));
    return true;
}

TEST_CASE(TrimPolyline_OpenPickOnHitIsAmbiguous) {
    CadDatabase db;
    const uint64_t pl = db.add_polyline({{0.0, 0.0}, {10.0, 0.0}}, false);
    const uint64_t c1 = db.add_line({3.0, -1.0}, {3.0, 1.0});
    const uint64_t c2 = db.add_line({7.0, -1.0}, {7.0, 1.0});
    ASSERT_TRUE(pl != 0 && c1 != 0 && c2 != 0);
    const std::vector<uint64_t> cuts{c1, c2};
    ASSERT_TRUE(refused(db, pl, cuts, {3.0, 0.0}));
    ASSERT_TRUE(refused(db, pl, cuts, {3.0 + 0.5e-6, 0.0}));
    const std::string before = db.serialize();
    ASSERT_TRUE(db.trim_entity(pl, cuts, {3.0 + 2e-6, 0.0}));
    const CadEntity* kept = db.get_entity(pl);
    const CadEntity* rest = other_of(db, pl, EntityType::Polyline);
    ASSERT_TRUE(kept != nullptr && rest != nullptr);
    ASSERT_EQ(kept->points().size(), std::size_t{2});
    ASSERT_NEAR(kept->points()[0].x, 7.0, 1e-12);
    ASSERT_NEAR(kept->points()[1].x, 10.0, 0.0);
    ASSERT_EQ(rest->points().size(), std::size_t{2});
    ASSERT_NEAR(rest->points()[0].x, 0.0, 0.0);
    ASSERT_NEAR(rest->points()[1].x, 3.0, 1e-12);
    const std::string after = db.serialize();
    ASSERT_TRUE(one_undo(db, before, after));
    return true;
}

TEST_CASE(TrimPolyline_ClosedPickOnHitIsAmbiguous) {
    CadDatabase db;
    const uint64_t pl = db.add_polyline(
        {{0.0, 0.0}, {4.0, 0.0}, {4.0, 4.0}, {0.0, 4.0}}, true);
    const uint64_t c1 = db.add_line({-1.0, 1.0}, {5.0, 1.0});
    const uint64_t c3 = db.add_line({-1.0, 3.0}, {5.0, 3.0});
    ASSERT_TRUE(pl != 0 && c1 != 0 && c3 != 0);
    const std::vector<uint64_t> cuts{c1, c3};
    ASSERT_TRUE(refused(db, pl, cuts, {4.0, 1.0}));
    ASSERT_TRUE(refused(db, pl, cuts, {4.0, 1.0 + 0.5e-6}));
    const std::string before = db.serialize();
    ASSERT_TRUE(db.trim_entity(pl, cuts, {4.0, 1.0 + 2e-6}));
    const CadEntity* e = db.get_entity(pl);
    ASSERT_TRUE(e != nullptr);
    ASSERT_FALSE(e->is_closed());
    ASSERT_EQ(db.entities().size(), std::size_t{3});
    ASSERT_EQ(e->points().size(), std::size_t{6});
    ASSERT_NEAR(e->points()[0].x, 4.0, 0.0);
    ASSERT_NEAR(e->points()[0].y, 3.0, 1e-12);
    ASSERT_NEAR(e->points()[1].x, 4.0, 0.0);
    ASSERT_NEAR(e->points()[1].y, 4.0, 0.0);
    ASSERT_NEAR(e->points()[2].x, 0.0, 0.0);
    ASSERT_NEAR(e->points()[2].y, 4.0, 0.0);
    ASSERT_NEAR(e->points()[3].x, 0.0, 0.0);
    ASSERT_NEAR(e->points()[3].y, 0.0, 0.0);
    ASSERT_NEAR(e->points()[4].x, 4.0, 0.0);
    ASSERT_NEAR(e->points()[4].y, 0.0, 0.0);
    ASSERT_NEAR(e->points()[5].x, 4.0, 0.0);
    ASSERT_NEAR(e->points()[5].y, 1.0, 1e-12);
    const std::string after = db.serialize();
    ASSERT_TRUE(one_undo(db, before, after));
    return true;
}

TEST_CASE(TrimPolyline_BulgePickOnHitIsAmbiguous) {
    CadDatabase db;
    const uint64_t pl = db.add_polyline({{0.0, 0.0}, {2.0, 0.0}}, {1.0, 0.0}, false);
    const double a0 = PI * 1.25;
    const double a1 = PI * 1.75;
    const uint64_t c0 = db.add_line({1.0, 0.0}, {1.0 + 2.0 * std::cos(a0), 2.0 * std::sin(a0)});
    const uint64_t c1 = db.add_line({1.0, 0.0}, {1.0 + 2.0 * std::cos(a1), 2.0 * std::sin(a1)});
    ASSERT_TRUE(pl != 0 && c0 != 0 && c1 != 0);
    const std::vector<uint64_t> cuts{c0, c1};
    const Point2D on{1.0 + std::cos(a0), std::sin(a0)};
    ASSERT_TRUE(refused(db, pl, cuts, on));
    ASSERT_TRUE(refused(db, pl, cuts, {1.0 + std::cos(a0 + 0.5e-6), std::sin(a0 + 0.5e-6)}));
    const std::string before = db.serialize();
    const Point2D side{1.0 + std::cos(a0 + 2e-6), std::sin(a0 + 2e-6)};
    ASSERT_TRUE(db.trim_entity(pl, cuts, side));
    const CadEntity* kept = db.get_entity(pl);
    const CadEntity* rest = other_of(db, pl, EntityType::Polyline);
    ASSERT_TRUE(kept != nullptr && rest != nullptr);
    ASSERT_EQ(kept->points().size(), std::size_t{2});
    ASSERT_EQ(rest->points().size(), std::size_t{2});
    ASSERT_NEAR(kept->points()[0].x, 1.0 + std::cos(a1), 1e-12);
    ASSERT_NEAR(kept->points()[0].y, std::sin(a1), 1e-12);
    ASSERT_NEAR(kept->points()[1].x, 2.0, 0.0);
    ASSERT_NEAR(kept->points()[1].y, 0.0, 0.0);
    ASSERT_NEAR(kept->bulges()[0], std::tan(PI / 16.0), 1e-12);
    ASSERT_NEAR(rest->points()[0].x, 0.0, 0.0);
    ASSERT_NEAR(rest->points()[0].y, 0.0, 0.0);
    ASSERT_NEAR(rest->points()[1].x, 1.0 + std::cos(a0), 1e-12);
    ASSERT_NEAR(rest->points()[1].y, std::sin(a0), 1e-12);
    ASSERT_NEAR(rest->bulges()[0], std::tan(PI / 16.0), 1e-12);
    const std::string after = db.serialize();
    ASSERT_TRUE(one_undo(db, before, after));
    return true;
}

// The only cut is at x = 7. The pick at x = 3 is before it, so the
// start side has nothing to keep. The original line becomes (7,0)-(10,0).
TEST_CASE(TrimPolyline_APickBeforeTheCutKeepsTheFarEnd) {
    CadDatabase db;
    const uint64_t pl = db.add_polyline({{0.0, 0.0}, {10.0, 0.0}}, false);
    const uint64_t cut = db.add_line({7.0, -1.0}, {7.0, 1.0});
    ASSERT_TRUE(pl != 0 && cut != 0);
    const std::string before = db.serialize();
    ASSERT_TRUE(db.trim_entity(pl, {cut}, {3.0, 0.0}));
    const CadEntity* kept = db.get_entity(pl);
    ASSERT_TRUE(kept != nullptr);
    ASSERT_TRUE(other_of(db, pl, EntityType::Polyline) == nullptr);
    ASSERT_EQ(db.entities().size(), std::size_t{2});
    ASSERT_EQ(kept->points().size(), std::size_t{2});
    ASSERT_NEAR(kept->points()[0].x, 7.0, 1e-12);
    ASSERT_NEAR(kept->points()[0].y, 0.0, 0.0);
    ASSERT_NEAR(kept->points()[1].x, 10.0, 0.0);
    ASSERT_NEAR(kept->points()[1].y, 0.0, 0.0);
    const std::string after = db.serialize();
    ASSERT_TRUE(one_undo(db, before, after));
    return true;
}

// A cut within 1e-6 of either end is that end. An open line does not
// trim there: both cuts are refused and the stored ends stay 0 and 10.
TEST_CASE(TrimPolyline_ACutOnEitherEndStays) {
    const double near = 0.5e-6;
    CadDatabase start_db;
    const uint64_t start_line = start_db.add_polyline({{0.0, 0.0}, {10.0, 0.0}}, false);
    const uint64_t start_cut = start_db.add_line({near, -1.0}, {near, 1.0});
    ASSERT_TRUE(start_line != 0 && start_cut != 0);
    ASSERT_TRUE(refused(start_db, start_line, {start_cut}, {5.0, 0.0}));
    const CadEntity* start_ent = start_db.get_entity(start_line);
    ASSERT_TRUE(start_ent != nullptr);
    ASSERT_NEAR(start_ent->points()[0].x, 0.0, 0.0);
    ASSERT_NEAR(start_ent->points()[1].x, 10.0, 0.0);

    CadDatabase end_db;
    const uint64_t end_line = end_db.add_polyline({{0.0, 0.0}, {10.0, 0.0}}, false);
    const uint64_t end_cut = end_db.add_line({10.0 - near, -1.0}, {10.0 - near, 1.0});
    ASSERT_TRUE(end_line != 0 && end_cut != 0);
    ASSERT_TRUE(refused(end_db, end_line, {end_cut}, {5.0, 0.0}));
    const CadEntity* end_ent = end_db.get_entity(end_line);
    ASSERT_TRUE(end_ent != nullptr);
    ASSERT_NEAR(end_ent->points()[0].x, 0.0, 0.0);
    ASSERT_NEAR(end_ent->points()[1].x, 10.0, 0.0);
    return true;
}

// Two cuts sit 0.3e-6 either side of the east point of a circle of
// radius 10. Across the seam they are one cut, so the circle stays whole.
TEST_CASE(TrimCircle_CutsBesideTheSeamAreOne) {
    CadDatabase db;
    const double radius = 10.0;
    const double ang = 0.3e-6 / radius;
    const double y = radius * std::sin(ang);
    const uint64_t cir = db.add_circle({0.0, 0.0}, radius);
    const uint64_t above = db.add_line({9.0, y}, {11.0, y});
    const uint64_t below = db.add_line({9.0, -y}, {11.0, -y});
    ASSERT_TRUE(cir != 0 && above != 0 && below != 0);
    ASSERT_TRUE(refused(db, cir, {above, below}, {0.0, radius}));
    const CadEntity* e = db.get_entity(cir);
    ASSERT_TRUE(e != nullptr);
    ASSERT_EQ(e->type(), EntityType::Circle);
    ASSERT_NEAR(e->radius(), radius, 0.0);
    ASSERT_NEAR(e->center_pt().x, 0.0, 0.0);
    ASSERT_NEAR(e->center_pt().y, 0.0, 0.0);
    return true;
}

// An ellipse centered at (5, 1), 6 long and 3 tall, crosses the line
// (0, 0)-(10, 0) at 5 +/- sqrt(5). A pick between those hits shortens
// the line to the side after the pick.
// A circle at (40, 0) with radius 5 misses the quarter arc of radius 10.
// The arc stays from 0 to pi/2.
TEST_CASE(Trim_AnEllipseCutsTheLineAndACircleMissesAnArc) {
    CadDatabase crossed;
    const uint64_t line = crossed.add_line({0.0, 0.0}, {10.0, 0.0});
    const uint64_t oval = crossed.add_ellipse({5.0, 1.0}, {3.0, 0.0}, 0.5);
    ASSERT_TRUE(line != 0 && oval != 0);
    ASSERT_TRUE(crossed.trim_entity(line, {oval}, {5.0, 0.0}));
    ASSERT_NEAR(crossed.get_entity(line)->start_pt().x, 5.0 + std::sqrt(5.0), 1e-6);
    ASSERT_NEAR(crossed.get_entity(line)->end_pt().x, 10.0, 0.0);
    ASSERT_NEAR(crossed.get_entity(line)->end_pt().y, 0.0, 0.0);
    ASSERT_EQ(crossed.size(), std::size_t{3});

    CadDatabase apart;
    const double quarter = std::acos(-1.0) * 0.5;
    const uint64_t arc = apart.add_arc({0.0, 0.0}, 10.0, 0.0, quarter);
    const uint64_t far = apart.add_circle({40.0, 0.0}, 5.0);
    ASSERT_TRUE(arc != 0 && far != 0);
    const double pick = quarter * 0.5;
    ASSERT_TRUE(refused(apart, arc, {far}, {10.0 * std::cos(pick), 10.0 * std::sin(pick)}));
    const CadEntity* kept = apart.get_entity(arc);
    ASSERT_TRUE(kept != nullptr);
    ASSERT_NEAR(kept->radius(), 10.0, 0.0);
    ASSERT_NEAR(kept->start_angle(), 0.0, 0.0);
    ASSERT_NEAR(kept->end_angle(), quarter, 0.0);
    ASSERT_EQ(apart.size(), std::size_t{2});
    return true;
}
