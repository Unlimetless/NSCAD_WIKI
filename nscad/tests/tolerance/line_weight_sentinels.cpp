// NSCAD 2D CAD Kernel - the line weight sentinels are exact.
// BYLAYER is -1 and BYBLOCK is -2, codes rather than measurements: a weight
// near one of them (it used to be within 1e-6) is neither a sentinel nor a
// valid weight, so add and load refuse it, and only the exact values resolve.
#include "test_framework.h"
#include "kernel.h"
#include "nscad/persistence.hpp"
#include <cstddef>
#include <cstdint>
#include <string>

using namespace nscad::kernel;

namespace {

CadEntity segment(double weight) {
    CadEntity e;
    e.become(EntityType::Line);
    e.start_pt() = {0.0, 0.0};
    e.end_pt() = {5.0, 0.0};
    e.line_weight = weight;
    return e;
}

} // namespace

TEST_CASE(LineWeight_NearSentinelRefused) {
    for (const double w : {-1.0000005, -0.9999995, -2.0000005, -1.9999995}) {
        CadDatabase db;
        ASSERT_EQ(db.add_entity(segment(w)), uint64_t{0});
        ASSERT_EQ(db.last_error(), KernelError::InvalidEntityProperty);
        CadBlock blk;
        blk.name = "MARK";
        blk.entities.push_back(segment(w));
        ASSERT_FALSE(db.add_block(blk));
        ASSERT_EQ(db.last_error(), KernelError::InvalidEntityProperty);
    }
    return true;
}

TEST_CASE(LineWeight_LoadNearSentinelRefused) {
    CadDatabase src;
    ASSERT_TRUE(src.add_entity(segment(LINEWEIGHT_BYBLOCK)) != 0);
    const std::string json = serialize_database(src);
    const std::string key = std::string(1, '"') + "line_weight" + '"' + ": ";
    const std::size_t at = json.find(key + "-2");
    ASSERT_TRUE(at != std::string::npos);
    std::size_t end = at + key.size();
    while (end < json.size() && json[end] != ',' && json[end] >= ' ') ++end;
    std::string bad = json;
    bad.replace(at, end - at, key + "-2.0000001");
    CadDatabase db;
    const PersistenceResult r = deserialize_database(db, bad);
    ASSERT_FALSE(r.ok);
    ASSERT_EQ(r.error, PersistenceError::CorruptEntity);
    CadDatabase good;
    ASSERT_TRUE(deserialize_database(good, json).ok);
    return true;
}

TEST_CASE(LineWeight_ExactSentinelsResolve) {
    CadDatabase db;
    CadLayer outln{"OUTLN"};
    outln.line_weight = 0.35;
    (void)db.add_layer(outln);
    CadEntity by_layer = segment(LINEWEIGHT_BYLAYER);
    by_layer.layer = "OUTLN";
    CadEntity by_block = segment(LINEWEIGHT_BYBLOCK);
    by_block.layer = "OUTLN";
    const uint64_t a = db.add_entity(by_layer);
    const uint64_t b = db.add_entity(by_block);
    ASSERT_TRUE(a != 0 && b != 0);
    ASSERT_NEAR(db.resolve_line_weight(*db.get_entity(a)), 0.35, 0.0);
    ASSERT_NEAR(db.resolve_line_weight(*db.get_entity(b)), 0.35, 0.0);
    CadBlock blk;
    blk.name = "MARK";
    blk.entities.push_back(segment(LINEWEIGHT_BYBLOCK));
    ASSERT_TRUE(db.add_block(blk));
    const uint64_t ins = db.add_insert("MARK", {0.0, 0.0}, {1.0, 1.0}, 0.0, "OUTLN", COLOR_BYLAYER);
    ASSERT_TRUE(ins != 0);
    CadEntity insert = *db.get_entity(ins);
    insert.line_weight = 0.5;
    ASSERT_TRUE(db.update_entity(insert));
    const auto parts = db.explode_insert(*db.get_entity(ins));
    ASSERT_EQ(parts.size(), std::size_t{1});
    ASSERT_NEAR(parts[0].line_weight, 0.5, 0.0);
    return true;
}
