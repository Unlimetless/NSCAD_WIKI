// NSCAD Kernel - Characterization tests for API error contracts & edge cases
// Captures and documents the existing baseline behaviors from audit harnesses
// (h_a3, h_a5, h_a6, h_d2, h_d3). Contract tests will tighten later.

#include "test_framework.h"
#include "kernel.h"
#include <string>
#include <vector>

using namespace nscad::kernel;
using namespace nscad::test;

// Api_Char_A3_SolveOnMovedDatabase and Api_Char_D2_MTextWrapExtremeWidth
// moved verbatim to tests/test_ub_characterization.cpp (opt-in
// kernel_ub_characterization target): they deliberately trigger a
// stack-use-after-scope and an out-of-range cast; the pinned baseline varies
// by compiler. UB characterization; intended to become a contract test.

TEST_CASE(Api_Char_A5_LastErrorConsistency) {
    CadDatabase db;

    // Nested begin_transaction: first returns true, second returns false
    bool b1 = db.begin_transaction();
    ASSERT_TRUE(b1);
    ASSERT_EQ(std::string(db.last_error_message()), "None");

    bool b2 = db.begin_transaction();
    ASSERT_FALSE(b2);
    ASSERT_EQ(db.last_error(), KernelError::NestedTransaction);

    db.commit_transaction();

    // Removing non-existent block sets UnknownBlock
    bool rm = db.remove_block("NOPE");
    ASSERT_FALSE(rm);
    ASSERT_EQ(std::string(db.last_error_message()), "UnknownBlock");

    // set_layer_locked clears on entry and sets UnknownLayer on missing
    bool r_miss = db.set_layer_locked("missing", true);
    ASSERT_FALSE(r_miss);
    ASSERT_EQ(db.last_error(), KernelError::UnknownLayer);

    bool r_0 = db.set_layer_locked("0", true);
    ASSERT_TRUE(r_0);
    ASSERT_EQ(db.last_error(), KernelError::None);

    // add_layer with empty name sets EmptyLayerName
    db.add_layer(CadLayer{""});
    ASSERT_EQ(std::string(db.last_error_message()), "EmptyLayerName");
    ASSERT_FALSE(db.has_layer(""));
    return true;
}

TEST_CASE(Api_Char_A6_DegenerateEntities) {
    CadDatabase db;

    // Zero-length line: rejected with DegenerateLine
    uint64_t id1 = db.add_line({1.0, 1.0}, {1.0, 1.0});
    ASSERT_EQ(id1, 0u);
    ASSERT_EQ(db.last_error(), KernelError::DegenerateLine);

    // Unknown layer: rejected with UnknownLayer
    uint64_t id2 = db.add_line({0.0, 0.0}, {1.0, 1.0}, "NOPE");
    ASSERT_EQ(id2, 0u);
    ASSERT_EQ(db.last_error(), KernelError::UnknownLayer);

    // Adding to locked layer: rejected with LayerLocked
    CadLayer l{"L1"};
    l.locked = true;
    db.add_layer(l);
    uint64_t id3 = db.add_line({0.0, 0.0}, {1.0, 1.0}, "L1");
    ASSERT_EQ(id3, 0u);
    ASSERT_EQ(db.last_error(), KernelError::LayerLocked);

    // Removing entity on locked layer: rejected with LayerLocked
    db.set_layer_locked("L1", false);
    uint64_t id4 = db.add_line({0.0, 0.0}, {1.0, 1.0}, "L1");
    ASSERT_TRUE(id4 != 0u);
    db.set_layer_locked("L1", true);
    bool rm = db.remove_entity(id4);
    ASSERT_FALSE(rm);
    ASSERT_EQ(db.last_error(), KernelError::LayerLocked);

    // add_block degenerate sub-entity rejected
    CadBlock blk;
    blk.name = "OPEN";
    blk.base_point = {0.0, 0.0};
    CadEntity sub;
    sub.become(EntityType::Line);
    sub.layer = "0";
    sub.start_pt() = {0.0, 0.0};
    sub.end_pt() = {0.0, 0.0};
    blk.entities.push_back(sub);
    bool ab = db.add_block(std::move(blk));
    ASSERT_FALSE(ab);
    ASSERT_EQ(db.last_error(), KernelError::DegenerateLine);
    return true;
}

// Api_Char_D2_MTextWrapExtremeWidth moved verbatim to
// tests/test_ub_characterization.cpp (opt-in kernel_ub_characterization
// target): the extreme 1e300 width triggers an out-of-range cast whose
// pinned baseline varies by compiler. UB characterization is intended to
// become a contract test.

TEST_CASE(Api_Char_D3_HatchScanlineTruncation) {
    HatchKernel hk;
    hk.pattern_id = "ANSI31";
    hk.flags = 0;
    hk.scale = 0.0002;
    hk.angle_rad = 0.0;
    Region r;
    r.outer.vertices = {{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}};
    hk.boundary_loops.push_back(r);

    auto res = compute_hatch_fill(hk);
    // The scanline cap (10000) is no longer silent: the
    // clipped pattern line is reported through HatchResult.truncated and
    // HatchResult.clipped_pattern_lines, while the emitted geometry stays
    // capped at 10000 segments.
    ASSERT_EQ(res.segments.size(), 10000u);
    ASSERT_TRUE(res.truncated);
    ASSERT_TRUE(res.clipped_pattern_lines >= 1u);
    return true;
}
