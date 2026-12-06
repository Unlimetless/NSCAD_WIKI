// NSCAD 2D CAD Kernel - a bulge between one point twice. A
// segment whose ends are at most 1e-6 apart but whose sagitta is larger
// has no defined arc (Geometry::bulge_kind Degenerate): add, update and
// load refuse it. A sagitta of at most 1e-6 there is straight and stays.
#include "test_framework.h"
#include "kernel.h"
#include "nscad/persistence.hpp"
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

using namespace nscad::kernel;

namespace {

const std::vector<Point2D> kTwice{{0.0, 0.0}, {1e-7, 0.0}, {4.0, 0.0}};

// The JSON text with the bulges array of the first polyline replaced.
std::string with_bulges(const std::string& json, const std::string& array) {
    const std::string key = std::string(1, '"') + "bulges" + '"' + ": ";
    std::string out = json;
    const std::size_t at = out.find(key + "[");
    if (at == std::string::npos) return out;
    const std::size_t end = out.find(']', at);
    out.replace(at, end + 1 - at, key + array);
    return out;
}

} // namespace

TEST_CASE(Polyline_SamePointArcRefused) {
    CadDatabase db;
    const std::string before = serialize_database(db);
    ASSERT_EQ(db.add_polyline(kTwice, {1000.0, 0.0, 0.0}, false), uint64_t{0});
    ASSERT_EQ(db.last_error(), KernelError::DegeneratePolyline);
    CadEntity ent;
    ent.become(EntityType::Polyline);
    ent.points() = kTwice;
    ent.bulges() = {-1000.0, 0.0, 0.0};
    ASSERT_EQ(db.add_entity(ent), uint64_t{0});
    ASSERT_EQ(db.last_error(), KernelError::DegeneratePolyline);
    ASSERT_EQ(serialize_database(db), before);
    return true;
}

TEST_CASE(Polyline_SamePointSmallBulgeIsStraight) {
    CadDatabase db;
    const uint64_t id = db.add_polyline(kTwice, {1.0, 0.0, 0.0}, false);
    ASSERT_TRUE(id != 0);
    const Bounds2D b = db.get_entity(id)->bounds(&db);
    ASSERT_NEAR(b.min_pt.y, 0.0, 0.0);
    ASSERT_NEAR(b.max_pt.y, 0.0, 0.0);
    return true;
}

TEST_CASE(Polyline_UpdateToSamePointArcRefused) {
    CadDatabase db;
    const uint64_t id = db.add_polyline({{0.0, 0.0}, {1.0, 0.0}, {4.0, 0.0}}, {1000.0, 0.0, 0.0}, false);
    ASSERT_TRUE(id != 0);
    const std::string before = serialize_database(db);
    CadEntity ent = *db.get_entity(id);
    ent.points() = kTwice;
    ASSERT_FALSE(db.update_entity(ent));
    ASSERT_EQ(db.last_error(), KernelError::DegeneratePolyline);
    ASSERT_EQ(serialize_database(db), before);
    return true;
}

TEST_CASE(Polyline_LoadSamePointArcRefused) {
    CadDatabase src;
    ASSERT_TRUE(src.add_polyline(kTwice, {1.0, 0.0, 0.0}, false) != 0);
    CadBlock blk;
    blk.name = "PROFILE";
    CadEntity ent;
    ent.become(EntityType::Polyline);
    ent.points() = kTwice;
    ent.bulges() = {1.0, 0.0, 0.0};
    blk.entities.push_back(ent);
    CadDatabase in_block;
    ASSERT_TRUE(in_block.add_block(blk));
    const std::string json = serialize_database(src);
    const std::string block_json = serialize_database(in_block);
    for (const std::string* good : {&json, &block_json}) {
        CadDatabase db;
        ASSERT_TRUE(deserialize_database(db, *good).ok);
    }
    const std::string bad = with_bulges(json, "[1000, 0, 0]");
    const std::string bad_block = with_bulges(block_json, "[1000, 0, 0]");
    ASSERT_TRUE(bad != json && bad_block != block_json);
    CadDatabase db;
    PersistenceResult r = deserialize_database(db, bad);
    ASSERT_FALSE(r.ok);
    ASSERT_EQ(r.error, PersistenceError::CorruptEntity);
    r = deserialize_database(db, bad_block);
    ASSERT_FALSE(r.ok);
    ASSERT_EQ(r.error, PersistenceError::CorruptBlock);
    return true;
}
