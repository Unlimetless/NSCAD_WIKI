// NSCAD 2D CAD Kernel - Hatch Boundary Through INSERT Tests
// An associative hatch resolves its boundary ids through the entity table.
// Hatch boundaries were skipped, but an INSERT boundary was still
// followed: INSERT bounds walk the block, and a hatch inside that block can
// list the same INSERT as its boundary. bounds() then recursed without end
// (every build, also after loading such a file), and every INSERT reached
// through a hatch restarted the block depth cap at zero. Only self-contained
// geometry (types whose bounds never consult the database) may now act as a
// hatch boundary, so INSERT and HATCH boundaries are skipped.
#include "test_framework.h"
#include "kernel.h"
#include "nscad/geometry.hpp"
#include <cmath>
#include <cstdint>
#include <string>

using namespace nscad::kernel;

namespace {

// True when the box matches the expected axis aligned rectangle.
bool box_is(const Bounds2D& box, double min_x, double min_y, double max_x, double max_y) {
    if (box.is_empty()) return false;
    if (std::abs(box.min_pt.x - min_x) > policy::GEOMETRIC_EPS) return false;
    if (std::abs(box.min_pt.y - min_y) > policy::GEOMETRIC_EPS) return false;
    if (std::abs(box.max_pt.x - max_x) > policy::GEOMETRIC_EPS) return false;
    if (std::abs(box.max_pt.y - max_y) > policy::GEOMETRIC_EPS) return false;
    return true;
}

// Block "HB" holds a line (0,0)-(10,10) and an associative hatch without
// loops whose only boundary id is the top-level INSERT of "HB" itself.
// Returns the id of that INSERT, or 0 on failure.
uint64_t build_cycle(CadDatabase& db) {
    CadBlock blk;
    blk.name = "HB";
    CadEntity line;
    line.become(EntityType::Line);
    line.start_pt() = {0.0, 0.0};
    line.end_pt() = {10.0, 10.0};
    blk.entities.push_back(line);
    if (!db.add_block(blk)) return 0;
    const uint64_t ins = db.add_insert("HB", {0.0, 0.0});
    if (ins == 0) return 0;
    CadEntity h;
    h.become(EntityType::Hatch);
    h.hatch().pattern_id = "SOLID";
    h.hatch().scale = 1.0;
    h.hatch().boundary_ids = {ins};
    blk.entities.push_back(h);
    if (!db.add_block(blk)) return 0;
    return ins;
}

} // namespace

// 1. The cycle built through the API must terminate. The INSERT box is the
// line; the hatch inside the block contributes nothing.
TEST_CASE(HatchInsertCycle_Api_Terminates) {
    CadDatabase db;
    const uint64_t ins = build_cycle(db);
    ASSERT_TRUE(ins != 0);
    const CadEntity* ent = db.get_entity(ins);
    ASSERT_TRUE(ent != nullptr);
    ASSERT_TRUE(box_is(db.entity_bounds(*ent), 0.0, 0.0, 10.0, 10.0));
    ASSERT_TRUE(box_is(db.bounds(), 0.0, 0.0, 10.0, 10.0));
    return true;
}

// 2. The same document saved and loaded again must terminate as well: a
// hostile file must not crash the kernel.
TEST_CASE(HatchInsertCycle_Load_Terminates) {
    CadDatabase db;
    ASSERT_TRUE(build_cycle(db) != 0);
    const std::string json = serialize_database(db);
    CadDatabase loaded;
    ASSERT_TRUE(deserialize_database(loaded, json).ok);
    ASSERT_TRUE(box_is(loaded.bounds(), 0.0, 0.0, 10.0, 10.0));
    return true;
}

// 3. A top-level associative hatch. An INSERT boundary is now
// refused (InvalidEntityProperty); a closed polyline boundary counts. The
// test replaces the insert-skipped line-counts hatch-boundary case.
TEST_CASE(HatchBoundary_InsertRefused_PolylineCounts) {
    CadDatabase db;
    CadBlock blk;
    blk.name = "B";
    CadEntity far_line;
    far_line.become(EntityType::Line);
    far_line.start_pt() = {100.0, 100.0};
    far_line.end_pt() = {200.0, 200.0};
    blk.entities.push_back(far_line);
    ASSERT_TRUE(db.add_block(blk));
    const uint64_t ins = db.add_insert("B", {0.0, 0.0});
    ASSERT_TRUE(ins != 0);
    const uint64_t line_id = db.add_polyline({{0.0, 0.0}, {5.0, 0.0}, {5.0, 5.0}}, true, "0");
    ASSERT_TRUE(line_id != 0);

    HatchKernel hk;
    hk.pattern_id = "SOLID";
    hk.scale = 1.0;
    ASSERT_EQ(db.add_hatch_associative(hk, {ins, line_id}, "0"), uint64_t{0});
    ASSERT_TRUE(db.last_error() == KernelError::InvalidEntityProperty);
    const uint64_t hid = db.add_hatch_associative(hk, {line_id}, "0");
    ASSERT_TRUE(hid != 0);
    const CadEntity* hatch = db.get_entity(hid);
    ASSERT_TRUE(hatch != nullptr);
    ASSERT_TRUE(box_is(db.entity_bounds(*hatch), 0.0, 0.0, 5.0, 5.0));
    return true;
}
