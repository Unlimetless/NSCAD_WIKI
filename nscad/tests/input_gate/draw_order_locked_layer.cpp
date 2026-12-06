// NSCAD 2D CAD Kernel - draw order moves respect locked layers.
// The moved entity must not be on a locked layer; the reference of
// move_above() and move_below() may be, since it keeps its place.
#include "test_framework.h"
#include "kernel.h"
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

using namespace nscad::kernel;

namespace {

uint64_t add_line(CadDatabase& db, const std::string& layer, double y) {
    CadEntity e;
    e.become(EntityType::Line);
    e.layer = layer;
    e.start_pt() = {0.0, y};
    e.end_pt() = {5.0, y};
    return db.add_entity(e);
}

std::vector<uint64_t> draw_order(const CadDatabase& db) {
    std::vector<uint64_t> ids;
    for (const CadEntity& e : db.entities()) ids.push_back(e.id);
    return ids;
}

} // namespace

TEST_CASE(MoveToFront_LockedTargetIsLayerLocked) {
    CadDatabase db;
    ASSERT_TRUE(db.add_layer(CadLayer{"MARK"}));
    const uint64_t k = add_line(db, "MARK", 0.0);
    const uint64_t x = add_line(db, "0", 1.0);
    const uint64_t y = add_line(db, "0", 2.0);
    ASSERT_TRUE(db.set_layer_locked("MARK", true));
    ASSERT_FALSE(db.move_to_front(k));
    ASSERT_EQ(db.last_error(), KernelError::LayerLocked);
    ASSERT_TRUE(db.move_to_back(y));
    ASSERT_FALSE(db.move_to_back(k));
    ASSERT_EQ(db.last_error(), KernelError::LayerLocked);
    ASSERT_EQ(draw_order(db), (std::vector<uint64_t>{y, k, x}));
    ASSERT_TRUE(db.set_layer_locked("MARK", false));
    ASSERT_TRUE(db.move_to_front(k));
    ASSERT_EQ(draw_order(db), (std::vector<uint64_t>{y, x, k}));
    return true;
}

TEST_CASE(MoveAbove_LockedTargetIsLayerLocked) {
    CadDatabase db;
    ASSERT_TRUE(db.add_layer(CadLayer{"MARK"}));
    const uint64_t x = add_line(db, "0", 0.0);
    const uint64_t k = add_line(db, "MARK", 1.0);
    const uint64_t y = add_line(db, "0", 2.0);
    ASSERT_TRUE(db.set_layer_locked("MARK", true));
    ASSERT_FALSE(db.move_above(k, y));
    ASSERT_EQ(db.last_error(), KernelError::LayerLocked);
    ASSERT_FALSE(db.move_below(k, x));
    ASSERT_EQ(db.last_error(), KernelError::LayerLocked);
    // Refused even when it is already in that slot: the request moves it.
    ASSERT_FALSE(db.move_above(k, x));
    ASSERT_EQ(db.last_error(), KernelError::LayerLocked);
    ASSERT_EQ(draw_order(db), (std::vector<uint64_t>{x, k, y}));
    return true;
}

TEST_CASE(MoveAbove_LockedReferenceIsAllowed) {
    CadDatabase db;
    ASSERT_TRUE(db.add_layer(CadLayer{"MARK"}));
    const uint64_t k1 = add_line(db, "MARK", 0.0);
    const uint64_t k2 = add_line(db, "MARK", 1.0);
    const uint64_t x = add_line(db, "0", 2.0);
    ASSERT_TRUE(db.set_layer_locked("MARK", true));
    ASSERT_TRUE(db.move_below(x, k1));
    ASSERT_EQ(db.last_error(), KernelError::None);
    ASSERT_EQ(draw_order(db), (std::vector<uint64_t>{x, k1, k2}));
    ASSERT_TRUE(db.move_above(x, k1));
    ASSERT_EQ(draw_order(db), (std::vector<uint64_t>{k1, x, k2}));
    ASSERT_TRUE(db.move_above(x, k2));
    ASSERT_EQ(db.last_error(), KernelError::None);
    ASSERT_EQ(draw_order(db), (std::vector<uint64_t>{k1, k2, x}));
    return true;
}
