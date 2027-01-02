// A4e-1 lock tests: hatch curve_loops stay in sync with the tessellated view.
#include "test_framework.h"
#include "kernel.h"
#include "nscad/persistence.hpp"

#include <cmath>
#include <cstdint>
#include <limits>
#include <string>
#include <vector>

using namespace nscad::kernel;

namespace {

const std::vector<Point2D> kSquare{{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}};
const std::vector<Point2D> kCirclePts{{0.0, 0.0}, {10.0, 0.0}};
const std::vector<double> kCircleBulges{1.0, 1.0};

HatchKernel solid_fill() {
    HatchKernel hk;
    hk.pattern_id = "SOLID";
    hk.flags = HATCH_SOLID;
    return hk;
}

} // namespace

TEST_CASE(A4e1_StraightHatchOmitsCurveLoops) {
    CadDatabase db;
    const uint64_t outline = db.add_polyline(kSquare, true);
    ASSERT_TRUE(outline != 0);
    const uint64_t hatch = db.add_hatch_associative(solid_fill(), {outline});
    ASSERT_TRUE(hatch != 0);
    const CadEntity* ent = db.get_entity(hatch);
    ASSERT_TRUE(ent != nullptr);
    ASSERT_TRUE(ent->hatch().curve_loops.empty());
    ASSERT_EQ(ent->hatch().boundary_loops.size(), 1u);
    const std::string json = db.serialize();
    ASSERT_TRUE(json.find("\"curve_loops\"") == std::string::npos);
    ASSERT_TRUE(json.find("\"version\": \"0.11.0\"") != std::string::npos);
    return true;
}

TEST_CASE(A4e1_BulgedHatchStoresCurveLoops) {
    CadDatabase db;
    const uint64_t outline = db.add_polyline(kCirclePts, kCircleBulges, true);
    ASSERT_TRUE(outline != 0);
    const uint64_t hatch = db.add_hatch_associative(solid_fill(), {outline});
    ASSERT_TRUE(hatch != 0);
    const HatchKernel& hk = db.get_entity(hatch)->hatch();
    ASSERT_EQ(hk.curve_loops.size(), 1u);
    ASSERT_EQ(hk.curve_loops[0].outer.vertices.size(), 2u);
    ASSERT_EQ(hk.curve_loops[0].outer.bulges.size(), 2u);
    ASSERT_TRUE(hk.boundary_loops[0].outer.vertices.size() > 2u);
    const Bounds2D box = db.get_entity(hatch)->bounds();
    ASSERT_NEAR(box.min_pt.y, -5.0, 1e-6);
    ASSERT_NEAR(box.max_pt.y, 5.0, 1e-6);
    return true;
}

TEST_CASE(A4e1_CurveLoopsRoundTrip) {
    CadDatabase db;
    const uint64_t outline = db.add_polyline(kCirclePts, kCircleBulges, true);
    const uint64_t hatch = db.add_hatch_associative(solid_fill(), {outline});
    ASSERT_TRUE(outline != 0 && hatch != 0);
    const std::string json = db.serialize();
    ASSERT_TRUE(json.find("\"curve_loops\"") != std::string::npos);
    CadDatabase loaded;
    ASSERT_TRUE(loaded.deserialize(json));
    const CadEntity* ent = loaded.get_entity(hatch);
    ASSERT_TRUE(ent != nullptr);
    ASSERT_EQ(ent->hatch().curve_loops.size(), 1u);
    ASSERT_EQ(ent->hatch().curve_loops[0].outer.vertices.size(), 2u);
    ASSERT_NEAR(ent->hatch().curve_loops[0].outer.bulges[0], 1.0, 0.0);
    ASSERT_TRUE(ent->hatch().boundary_loops[0].outer.vertices.size() > 2u);
    return true;
}

TEST_CASE(A4e1_Format010StillLoadsWithoutCurveLoops) {
    CadDatabase src;
    HatchKernel hk = solid_fill();
    PolygonWithHoles shape;
    shape.outer = Polygon2D(kSquare);
    hk.boundary_loops.push_back(shape);
    ASSERT_TRUE(src.add_hatch_baked(hk) != 0);
    std::string doc = src.serialize();
    const std::string from = "\"version\": \"0.11.0\"";
    const std::string to = "\"version\": \"0.10.0\"";
    const std::size_t at = doc.find(from);
    ASSERT_TRUE(at != std::string::npos);
    doc.replace(at, from.size(), to);
    ASSERT_TRUE(doc.find("\"curve_loops\"") == std::string::npos);
    CadDatabase db;
    const PersistenceResult res = deserialize_database(db, doc);
    ASSERT_TRUE(res.ok);
    ASSERT_EQ(db.size(), 1u);
    const CadEntity* ent = db.get_entity(1);
    ASSERT_TRUE(ent != nullptr);
    ASSERT_TRUE(ent->hatch().curve_loops.empty());
    ASSERT_EQ(ent->hatch().boundary_loops.size(), 1u);
    return true;
}

TEST_CASE(A4e1_UniformMirrorKeepsCurveLoopsAndNegatesBulge) {
    CadDatabase db;
    CadBlock blk;
    blk.name = "ARC";
    CadEntity outline;
    outline.become(EntityType::Polyline);
    outline.points() = kCirclePts;
    outline.bulges() = kCircleBulges;
    outline.is_closed() = true;
    blk.entities.push_back(outline);
    CadEntity hatch;
    hatch.become(EntityType::Hatch);
    hatch.hatch() = solid_fill();
    CurveRegion region;
    region.outer.vertices = kCirclePts;
    region.outer.bulges = kCircleBulges;
    hatch.hatch().curve_loops.push_back(region);
    blk.entities.push_back(hatch);
    ASSERT_TRUE(db.add_block(blk));
    const uint64_t placed = db.add_insert("ARC", {0.0, 0.0}, {-1.0, 1.0});
    ASSERT_TRUE(placed != 0);
    const std::vector<CadEntity> parts = db.explode_insert(*db.get_entity(placed));
    ASSERT_EQ(parts.size(), 2u);
    const HatchKernel* hk = nullptr;
    for (const CadEntity& part : parts) {
        if (part.type() == EntityType::Hatch) {
            hk = &part.hatch();
        }
    }
    ASSERT_TRUE(hk != nullptr);
    ASSERT_EQ(hk->curve_loops.size(), 1u);
    ASSERT_NEAR(hk->curve_loops[0].outer.bulges[0], -1.0, 0.0);
    ASSERT_NEAR(hk->curve_loops[0].outer.bulges[1], -1.0, 0.0);
    ASSERT_TRUE(hk->boundary_loops[0].outer.vertices.size() > 2u);
    return true;
}

TEST_CASE(A4e1_NonUniformScaleClearsCurveLoops) {
    CadDatabase db;
    CadBlock blk;
    blk.name = "ARC";
    CadEntity hatch;
    hatch.become(EntityType::Hatch);
    hatch.hatch() = solid_fill();
    CurveRegion region;
    region.outer.vertices = kCirclePts;
    region.outer.bulges = kCircleBulges;
    hatch.hatch().curve_loops.push_back(region);
    blk.entities.push_back(hatch);
    ASSERT_TRUE(db.add_block(blk));
    const uint64_t placed = db.add_insert("ARC", {0.0, 0.0}, {2.0, 1.0});
    ASSERT_TRUE(placed != 0);
    const std::vector<CadEntity> parts = db.explode_insert(*db.get_entity(placed));
    ASSERT_EQ(parts.size(), 1u);
    ASSERT_TRUE(parts[0].hatch().curve_loops.empty());
    ASSERT_TRUE(parts[0].hatch().boundary_loops[0].outer.vertices.size() > 2u);
    return true;
}

TEST_CASE(A4e1_GripWalksCurveLoopsAndRetessellates) {
    CadDatabase db;
    const uint64_t outline = db.add_polyline(kCirclePts, kCircleBulges, true);
    const uint64_t hatch = db.add_hatch_associative(solid_fill(), {outline});
    ASSERT_TRUE(outline != 0 && hatch != 0);
    const std::vector<GripPoint> grips = grip_points(*db.get_entity(hatch));
    ASSERT_EQ(grips.size(), 2u);
    ASSERT_EQ(grips[0].sub_index, 0u);
    ASSERT_EQ(db.stretch_grip(hatch, grips[0], {-1.0, 0.0}), StretchResult::Ok);
    const HatchKernel& hk = db.get_entity(hatch)->hatch();
    ASSERT_TRUE(hk.boundary_ids.empty());
    ASSERT_EQ(hk.curve_loops.size(), 1u);
    ASSERT_NEAR(hk.curve_loops[0].outer.vertices[0].x, -1.0, 0.0);
    ASSERT_TRUE(hk.boundary_loops[0].outer.vertices.size() > 2u);
    ASSERT_NEAR(hk.boundary_loops[0].outer.vertices[0].x, -1.0, 1e-9);
    return true;
}

TEST_CASE(A4e1_TranslateKeepsCurveAndTessellationTogether) {
    CadDatabase db;
    const uint64_t outline = db.add_polyline(kCirclePts, kCircleBulges, true);
    const uint64_t hatch = db.add_hatch_associative(solid_fill(), {outline});
    ASSERT_TRUE(outline != 0 && hatch != 0);
    ASSERT_TRUE(db.move_entity(hatch, {3.0, 4.0}));
    const HatchKernel& hk = db.get_entity(hatch)->hatch();
    ASSERT_EQ(hk.curve_loops.size(), 1u);
    ASSERT_NEAR(hk.curve_loops[0].outer.vertices[0].x, 3.0, 0.0);
    ASSERT_NEAR(hk.curve_loops[0].outer.vertices[0].y, 4.0, 0.0);
    ASSERT_NEAR(hk.boundary_loops[0].outer.vertices[0].x, 3.0, 1e-9);
    ASSERT_NEAR(hk.boundary_loops[0].outer.vertices[0].y, 4.0, 1e-9);
    return true;
}

TEST_CASE(A4e1_Format010RejectsCurveLoopsKey) {
    CadDatabase src;
    const uint64_t outline = src.add_polyline(kCirclePts, kCircleBulges, true);
    ASSERT_TRUE(outline != 0);
    ASSERT_TRUE(src.add_hatch_associative(solid_fill(), {outline}) != 0);
    std::string doc = src.serialize();
    ASSERT_TRUE(doc.find("\"curve_loops\"") != std::string::npos);
    const std::string from = "\"version\": \"0.11.0\"";
    const std::string to = "\"version\": \"0.10.0\"";
    const std::size_t at = doc.find(from);
    ASSERT_TRUE(at != std::string::npos);
    doc.replace(at, from.size(), to);
    CadDatabase db;
    const PersistenceResult res = deserialize_database(db, doc);
    ASSERT_FALSE(res.ok);
    return true;
}

TEST_CASE(A4e1_BulgedHoleRoundTripKeepsClockwiseHole) {
    CadDatabase db;
    const std::vector<Point2D> outer{{0.0, 0.0}, {20.0, 0.0}, {20.0, 20.0}, {0.0, 20.0}};
    const std::vector<Point2D> hole{{8.0, 10.0}, {12.0, 10.0}};
    const std::vector<double> hole_bulges{1.0, 1.0};
    const uint64_t plate = db.add_polyline(outer, true);
    const uint64_t island = db.add_polyline(hole, hole_bulges, true);
    ASSERT_TRUE(plate != 0 && island != 0);
    const uint64_t hatch = db.add_hatch_associative(solid_fill(), {plate, island});
    ASSERT_TRUE(hatch != 0);
    const HatchKernel& stored = db.get_entity(hatch)->hatch();
    ASSERT_EQ(stored.curve_loops.size(), 1u);
    ASSERT_EQ(stored.curve_loops[0].holes.size(), 1u);
    ASSERT_EQ(stored.curve_loops[0].holes[0].vertices.size(), 2u);
    ASSERT_EQ(stored.curve_loops[0].holes[0].bulges.size(), 2u);
    ASSERT_FALSE(stored.boundary_loops[0].holes[0].is_ccw());
    const std::string json = db.serialize();
    ASSERT_TRUE(json.find("\"hole_bulges\"") != std::string::npos);
    CadDatabase loaded;
    ASSERT_TRUE(loaded.deserialize(json));
    const HatchKernel& back = loaded.get_entity(hatch)->hatch();
    ASSERT_EQ(back.curve_loops.size(), 1u);
    ASSERT_EQ(back.curve_loops[0].holes.size(), 1u);
    ASSERT_EQ(back.curve_loops[0].holes[0].bulges.size(), 2u);
    ASSERT_NEAR(back.curve_loops[0].holes[0].bulges[0], stored.curve_loops[0].holes[0].bulges[0], 0.0);
    ASSERT_FALSE(back.boundary_loops[0].holes[0].is_ccw());
    return true;
}

TEST_CASE(A4e1_NanCurveLoopsReturnInvalidCoordinates) {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    HatchKernel hk = solid_fill();
    CurveRegion region;
    region.outer.vertices = {{nan, 0.0}, {10.0, 0.0}};
    region.outer.bulges = kCircleBulges;
    hk.curve_loops.push_back(region);
    CadDatabase db;
    ASSERT_EQ(db.add_hatch_baked(hk), uint64_t{0});
    ASSERT_EQ(db.last_error(), KernelError::InvalidCoordinates);
    const HatchResult fill = compute_hatch_fill(hk);
    ASSERT_EQ(fill.error, KernelError::InvalidCoordinates);
    return true;
}

TEST_CASE(A4e1_FillRejectsMismatchedCurveBulgeCount) {
    HatchKernel hk = solid_fill();
    CurveRegion region;
    region.outer.vertices = {{0.0, 0.0}, {10.0, 0.0}, {0.0, 10.0}};
    region.outer.bulges = {1.0};
    hk.curve_loops.push_back(region);
    const HatchResult fill = compute_hatch_fill(hk);
    ASSERT_EQ(fill.error, KernelError::InvalidEntityProperty);
    CadDatabase db;
    ASSERT_EQ(db.add_hatch_baked(hk), uint64_t{0});
    ASSERT_EQ(db.last_error(), KernelError::InvalidEntityProperty);
    return true;
}

TEST_CASE(A4e1_CorruptBoundaryLoopsWithCurveLoopsRejected) {
    CadDatabase src;
    const uint64_t outline = src.add_polyline(kCirclePts, kCircleBulges, true);
    ASSERT_TRUE(outline != 0);
    ASSERT_TRUE(src.add_hatch_associative(solid_fill(), {outline}) != 0);
    std::string json = src.serialize();
    const std::size_t loops = json.find("\"boundary_loops\"");
    ASSERT_TRUE(loops != std::string::npos);
    const std::size_t pt = json.find("[0.0, 0.0]", loops);
    ASSERT_TRUE(pt != std::string::npos);
    json.replace(pt, 10, "[999.0, 999.0]");
    CadDatabase db;
    const PersistenceResult res = deserialize_database(db, json);
    ASSERT_FALSE(res.ok);
    return true;
}

TEST_CASE(A4e1_UndoRedoKeepsCurveAndTessellationTogether) {
    CadDatabase db;
    const uint64_t outline = db.add_polyline(kCirclePts, kCircleBulges, true);
    const uint64_t hatch = db.add_hatch_associative(solid_fill(), {outline});
    ASSERT_TRUE(outline != 0 && hatch != 0);
    const HatchKernel before = db.get_entity(hatch)->hatch();

    ASSERT_TRUE(db.begin_transaction());
    ASSERT_TRUE(db.move_entity(hatch, {3.0, 4.0}));
    ASSERT_TRUE(db.commit_transaction());
    ASSERT_TRUE(db.undo());
    const HatchKernel& undone_move = db.get_entity(hatch)->hatch();
    ASSERT_EQ(undone_move.curve_loops.size(), before.curve_loops.size());
    ASSERT_NEAR(undone_move.curve_loops[0].outer.vertices[0].x, before.curve_loops[0].outer.vertices[0].x, 0.0);
    ASSERT_NEAR(undone_move.boundary_loops[0].outer.vertices[0].x, before.boundary_loops[0].outer.vertices[0].x, 0.0);
    ASSERT_TRUE(db.redo());
    const HatchKernel& redone_move = db.get_entity(hatch)->hatch();
    ASSERT_NEAR(redone_move.curve_loops[0].outer.vertices[0].x, 3.0, 0.0);
    ASSERT_NEAR(redone_move.boundary_loops[0].outer.vertices[0].x, 3.0, 1e-9);

    const std::vector<GripPoint> grips = grip_points(*db.get_entity(hatch));
    ASSERT_EQ(grips.size(), 2u);
    ASSERT_TRUE(db.begin_transaction());
    ASSERT_EQ(db.stretch_grip(hatch, grips[0], {2.0, 4.0}), StretchResult::Ok);
    ASSERT_TRUE(db.commit_transaction());
    ASSERT_TRUE(db.undo());
    const HatchKernel& undone_stretch = db.get_entity(hatch)->hatch();
    ASSERT_NEAR(undone_stretch.curve_loops[0].outer.vertices[0].x, 3.0, 0.0);
    ASSERT_NEAR(undone_stretch.boundary_loops[0].outer.vertices[0].x, 3.0, 1e-9);
    ASSERT_TRUE(db.redo());
    const HatchKernel& redone_stretch = db.get_entity(hatch)->hatch();
    ASSERT_NEAR(redone_stretch.curve_loops[0].outer.vertices[0].x, 2.0, 0.0);
    ASSERT_NEAR(redone_stretch.boundary_loops[0].outer.vertices[0].x, 2.0, 1e-9);
    return true;
}

TEST_CASE(A4e1_StraightCurveLoopsAreNormalized) {
    HatchKernel hk = solid_fill();
    CurveRegion region;
    region.outer.vertices = kSquare;
    region.outer.bulges = {0.0, 0.0, 0.0, 0.0};
    hk.curve_loops.push_back(region);
    CadDatabase db;
    const uint64_t hatch = db.add_hatch_baked(hk);
    ASSERT_TRUE(hatch != 0);
    ASSERT_TRUE(db.get_entity(hatch)->hatch().curve_loops.empty());
    ASSERT_EQ(db.get_entity(hatch)->hatch().boundary_loops.size(), 1u);
    ASSERT_TRUE(db.serialize().find("\"curve_loops\"") == std::string::npos);
    return true;
}
