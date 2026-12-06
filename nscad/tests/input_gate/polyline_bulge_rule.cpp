// NSCAD 2D CAD Kernel - polyline bulge rule
//
// The bulges of a polyline were only checked to be finite. A line
// outline on layer OUTLN could be stored with 3 points and 1 bulge (every
// reader padded the missing values with 0), with 2 closed points and no
// arc (a zero-area ring), or with an arc far outside the drawing: a 1-unit
// segment with bulge 1e12 had bounds reaching y = 5e11. bulges is now empty
// or holds one value per point (DXF group 42, one entry for each vertex; the
// last value is used only when closed), else DegeneratePolyline. A closed
// polyline needs 3 points, or 2 points with an arc (the donut of bulges 1
// and 1 stays valid), else DegeneratePolyline. Every arc segment must stay
// inside policy::MAX_COORDINATE, else CoordinateOutOfRange; the same holds
// after move_entity, transform_selection and stretch_grip. The loader uses
// the same rule and refuses such a file with CorruptEntity (CorruptBlock
// for a block entity).
#include "test_framework.h"
#include "kernel.h"
#include "nscad/persistence.hpp"
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

using namespace nscad::kernel;

namespace {

constexpr KernelError kDegenerate = KernelError::DegeneratePolyline;
constexpr KernelError kRange = KernelError::CoordinateOutOfRange;

struct Outline {
    std::vector<Point2D> points;
    std::vector<double> bulges;
    bool closed;
};

void add_outln(CadDatabase& db) {
    (void)db.add_layer(CadLayer{"OUTLN", 0xFF0000, 0.25, "CONTINUOUS", true, false});
}

uint64_t add(CadDatabase& db, const Outline& o) {
    return db.add_polyline(o.points, o.bulges, o.closed, "OUTLN");
}

// add_polyline, add_entity and add_block refuse the outline with the error
// and leave the drawing (one valid line) and the journal unchanged.
bool add_refused(const Outline& o, KernelError expected) {
    CadDatabase db;
    add_outln(db);
    (void)db.add_polyline({{0.0, 0.0}, {4.0, 0.0}}, false, "OUTLN");
    const std::string before = serialize_database(db);
    const std::size_t depth = db.undo_depth();
    ASSERT_EQ(add(db, o), uint64_t{0});
    ASSERT_EQ(db.last_error(), expected);
    CadEntity ent;
    ent.become(EntityType::Polyline);
    ent.layer = "OUTLN";
    ent.points() = o.points;
    ent.bulges() = o.bulges;
    ent.is_closed() = o.closed;
    ASSERT_EQ(db.add_entity(ent), uint64_t{0});
    ASSERT_EQ(db.last_error(), expected);
    CadBlock blk;
    blk.name = "PROFILE";
    ent.layer = "0";
    blk.entities.push_back(ent);
    ASSERT_FALSE(db.add_block(blk));
    ASSERT_EQ(db.last_error(), expected);
    ASSERT_EQ(db.undo_depth(), depth);
    ASSERT_EQ(serialize_database(db), before);
    return true;
}

bool add_accepted(const Outline& o) {
    CadDatabase db;
    add_outln(db);
    const uint64_t id = add(db, o);
    ASSERT_TRUE(id != 0);
    ASSERT_EQ(db.get_entity(id)->bulges().size(), o.bulges.size());
    CadDatabase copy;
    ASSERT_TRUE(deserialize_database(copy, serialize_database(db)).ok);
    ASSERT_EQ(serialize_database(copy), serialize_database(db));
    return true;
}

std::string quoted(const std::string& text) {
    return std::string(1, '"') + text + '"';
}

// A saved plan with one polyline on OUTLN (or one in block PROFILE).
std::string saved_plan(const Outline& o, bool in_block) {
    CadDatabase db;
    add_outln(db);
    if (in_block) {
        CadBlock blk;
        blk.name = "PROFILE";
        CadEntity ent;
        ent.become(EntityType::Polyline);
        ent.points() = o.points;
        ent.bulges() = o.bulges;
        ent.is_closed() = o.closed;
        blk.entities.push_back(ent);
        (void)db.add_block(blk);
    } else {
        (void)add(db, o);
    }
    return serialize_database(db);
}

// The JSON text with the bulges array of the first polyline replaced.
std::string with_bulges(const std::string& json, const std::string& array) {
    std::string out = json;
    const std::size_t at = out.find(quoted("bulges") + ": [");
    if (at == std::string::npos) return out;
    const std::size_t end = out.find(']', at);
    out.replace(at, end + 1 - at, quoted("bulges") + ": " + array);
    return out;
}

bool load_refused(const std::string& json, PersistenceError expected) {
    CadDatabase db;
    add_outln(db);
    (void)db.add_polyline({{0.0, 0.0}, {4.0, 0.0}}, false, "OUTLN");
    const std::string before = serialize_database(db);
    const PersistenceResult r = deserialize_database(db, json);
    ASSERT_FALSE(r.ok);
    ASSERT_EQ(r.error, expected);
    ASSERT_EQ(serialize_database(db), before);
    return true;
}

const std::vector<Point2D> kSegment = {{0.0, 0.0}, {4.0, 0.0}, {4.0, 3.0}};

}  // namespace

// G2: 3 points with 1 bulge used to be stored and padded with 0.
TEST_CASE(BulgeCountMustMatchPoints) {
    ASSERT_TRUE(add_refused({kSegment, {1.0}, false}, kDegenerate));
    ASSERT_TRUE(add_refused({kSegment, {1.0, 0.0}, false}, kDegenerate));
    ASSERT_TRUE(add_refused({kSegment, {1.0, 0.0, 0.0, 0.0}, false}, kDegenerate));
    ASSERT_TRUE(add_refused({kSegment, {0.0, 0.5}, true}, kDegenerate));
    ASSERT_TRUE(add_refused({{{0.0, 0.0}, {4.0, 0.0}}, {1.0}, false}, kDegenerate));
    ASSERT_TRUE(add_accepted({kSegment, {}, false}));
    ASSERT_TRUE(add_accepted({kSegment, {0.5, 0.0, 0.0}, false}));
    ASSERT_TRUE(add_accepted({kSegment, {0.5, 0.0, -0.5}, true}));
    return true;
}

// G3: 2 closed points without an arc are a zero-area back-and-forth ring.
TEST_CASE(ClosedTwoPointsNeedAnArc) {
    const std::vector<Point2D> two = {{0.0, 0.0}, {2.0, 0.0}};
    ASSERT_TRUE(add_refused({two, {}, true}, kDegenerate));
    ASSERT_TRUE(add_refused({two, {0.0, 0.0}, true}, kDegenerate));
    ASSERT_TRUE(add_refused({two, {1e-13, -1e-13}, true}, kDegenerate));
    // The last bulge belongs to the closing segment, unused when open.
    ASSERT_TRUE(add_accepted({two, {0.0, 1.0}, false}));
    ASSERT_TRUE(add_accepted({two, {0.0, 1.0}, true}));
    ASSERT_TRUE(add_accepted({two, {1.0, 1.0}, true}));   // DONUT
    ASSERT_TRUE(add_accepted({two, {}, false}));
    ASSERT_TRUE(add_accepted({{{0.0, 0.0}, {2.0, 0.0}, {1.0, 1.0}}, {}, true}));
    return true;
}

// G1: the arc of a 1-unit segment with bulge 1e12 reached y = 5e11. The
// envelope is checked, not a bulge cap: a semicircle on a 1.9e7 chord at
// y = 9.1e7 rises to 1.005e8.
TEST_CASE(ArcOutsideCoordinateRangeRefused) {
    const std::vector<Point2D> unit = {{0.0, 0.0}, {1.0, 0.0}};
    ASSERT_TRUE(add_refused({unit, {1e12, 0.0}, false}, kRange));
    ASSERT_TRUE(add_refused({unit, {-1e12, 0.0}, false}, kRange));
    ASSERT_TRUE(add_refused({unit, {1e200, 0.0}, false}, kRange));   // arc overflows
    const std::vector<Point2D> chord = {{-9.5e6, 9.1e7}, {9.5e6, 9.1e7}};
    ASSERT_TRUE(add_refused({chord, {-1.0, 0.0}, false}, kRange));
    ASSERT_TRUE(add_accepted({chord, {1.0, 0.0}, false}));           // bows to y = 8.15e7
    // Only the closing segment bows out: refused when closed, unused when open.
    ASSERT_TRUE(add_refused({chord, {1.0, 1.0}, true}, kRange));
    ASSERT_TRUE(add_accepted({chord, {1.0, 1.0}, false}));
    ASSERT_TRUE(add_accepted({unit, {1e5, 0.0}, false}));            // radius 2.5e4
    // Coincident points carry no arc, as every reader treats them.
    ASSERT_TRUE(add_accepted({{{0.0, 0.0}, {0.0, 0.0}, {1.0, 0.0}}, {1e12, 0.0, 0.0}, false}));
    return true;
}

// The envelope is the box of the true arc for every bulge, not
// only for a semicircle. On a chord of 4e6 a bulge of 0.5 sags 1e6 and a
// bulge of 2 sags 4e6: at y = -9.86e7 the first reaches -9.96e7 and is kept,
// at y = -9.65e7 the second reaches -1.005e8 and is refused. The mirrored
// arcs bow up the same way. The box of the old wrong circle gave the
// opposite answer for all four.
TEST_CASE(ArcEnvelopeOfEveryBulge) {
    BulgeArc arc;
    const std::vector<Point2D> low = {{-2e6, -9.86e7}, {2e6, -9.86e7}};
    ASSERT_TRUE(Geometry::bulge_arc(low[0], low[1], 0.5, arc));
    ASSERT_NEAR(arc.midpoint.y, -9.96e7, 1e-6);
    ASSERT_TRUE(add_accepted({low, {0.5, 0.0}, false}));
    const std::vector<Point2D> deep = {{-2e6, -9.65e7}, {2e6, -9.65e7}};
    ASSERT_TRUE(Geometry::bulge_arc(deep[0], deep[1], 2.0, arc));
    ASSERT_NEAR(arc.midpoint.y, -1.005e8, 1e-6);
    ASSERT_TRUE(add_refused({deep, {2.0, 0.0}, false}, kRange));
    ASSERT_TRUE(add_accepted({{{-2e6, 9.86e7}, {2e6, 9.86e7}}, {-0.5, 0.0}, false}));
    ASSERT_TRUE(add_refused({{{-2e6, 9.65e7}, {2e6, 9.65e7}}, {-2.0, 0.0}, false}, kRange));
    return true;
}

// An edit that pushes an arc out of range is refused and changes nothing.
// The semicircle on the chord from x = 2e5 to x = 0 at y = 9.985e7 rises to
// 9.995e7.
TEST_CASE(EditPushingArcOutRefused) {
    CadDatabase db;
    add_outln(db);
    const uint64_t id = add(db, {{{2e5, 9.985e7}, {0.0, 9.985e7}}, {1.0, 0.0}, false});
    ASSERT_TRUE(id != 0);
    ASSERT_NEAR(db.get_entity(id)->bounds().max_pt.y, 9.995e7, 1e-3);
    const std::string before = serialize_database(db);
    const std::size_t depth = db.undo_depth();

    ASSERT_FALSE(db.move_entity(id, {0.0, 1e5}));
    ASSERT_EQ(db.last_error(), kRange);
    ASSERT_EQ(serialize_database(db), before);

    SelectionSet sel;
    (void)sel.add(id);
    db.set_selection(sel);
    ASSERT_EQ(db.transform_selection(Transform2D::translation({0.0, 1e5})), std::size_t{0});
    ASSERT_EQ(db.last_error(), kRange);
    ASSERT_EQ(db.transform_selection(Transform2D::scaling(1.01)), std::size_t{0});
    ASSERT_EQ(db.last_error(), kRange);
    ASSERT_EQ(serialize_database(db), before);

    const GripPoint end{{0.0, 9.985e7}, GripRole::Endpoint, id, 1};
    ASSERT_EQ(db.stretch_grip(id, end, {-2e5, 9.985e7}), StretchResult::InvalidResult);
    ASSERT_EQ(db.last_error(), kRange);
    ASSERT_EQ(serialize_database(db), before);
    ASSERT_EQ(db.undo_depth(), depth);

    // Moves that keep the arc inside still work.
    ASSERT_TRUE(db.move_entity(id, {0.0, 2e4}));
    ASSERT_EQ(db.stretch_grip(id, end, {1e5, 9.987e7}), StretchResult::Ok);
    return true;
}

TEST_CASE(Load_PolylineBadBulges_CorruptEntity) {
    const std::string segment = saved_plan({kSegment, {0.5, 0.0, 0.0}, false}, false);
    for (const char* bad : {"[0.5]", "[0.5, 0]", "[0.5, 0, 0, 0]", "[1e12, 0, 0]"}) {
        const std::string json = with_bulges(segment, bad);
        ASSERT_TRUE(json != segment);
        ASSERT_TRUE(load_refused(json, PersistenceError::CorruptEntity));
    }
    const std::string donut = saved_plan({{{0.0, 0.0}, {2.0, 0.0}}, {1.0, 1.0}, true}, false);
    ASSERT_TRUE(load_refused(with_bulges(donut, "[0, 0]"), PersistenceError::CorruptEntity));
    ASSERT_TRUE(load_refused(with_bulges(donut, "[1]"), PersistenceError::CorruptEntity));
    const std::string block = saved_plan({kSegment, {0.5, 0.0, 0.0}, false}, true);
    ASSERT_TRUE(load_refused(with_bulges(block, "[0.5]"), PersistenceError::CorruptBlock));
    ASSERT_TRUE(load_refused(with_bulges(block, "[1e12, 0, 0]"), PersistenceError::CorruptBlock));
    // The valid files still load.
    for (const std::string* json : {&segment, &donut, &block}) {
        CadDatabase db;
        ASSERT_TRUE(deserialize_database(db, *json).ok);
        ASSERT_EQ(serialize_database(db), *json);
    }
    return true;
}
