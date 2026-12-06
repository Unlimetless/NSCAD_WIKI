// NSCAD 2D CAD Kernel - find_by_layer() follows the draw order.
// The layer index lists ids in draw order. The four draw order moves did not
// mark it stale, so once it was built it kept the old order.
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

// The ids of layer in the order of entities(), which is the draw order.
std::vector<uint64_t> in_draw_order(const CadDatabase& db, const std::string& layer) {
    std::vector<uint64_t> ids;
    for (const CadEntity& e : db.entities()) {
        if (e.layer == layer) ids.push_back(e.id);
    }
    return ids;
}

} // namespace

TEST_CASE(FindByLayer_FollowsMoveToFrontAndBack) {
    CadDatabase db;
    ASSERT_TRUE(db.add_layer(CadLayer{"OUTLN"}));
    const uint64_t a = add_line(db, "OUTLN", 0.0);
    const uint64_t b = add_line(db, "OUTLN", 1.0);
    const uint64_t c = add_line(db, "OUTLN", 2.0);
    ASSERT_TRUE(add_line(db, "0", 3.0) != 0);
    ASSERT_EQ(db.find_by_layer("OUTLN"), (std::vector<uint64_t>{a, b, c}));
    ASSERT_TRUE(db.move_to_back(c));
    ASSERT_EQ(db.find_by_layer("OUTLN"), (std::vector<uint64_t>{c, a, b}));
    ASSERT_TRUE(db.move_to_front(a));
    ASSERT_EQ(db.find_by_layer("OUTLN"), (std::vector<uint64_t>{c, b, a}));
    ASSERT_EQ(db.find_by_layer("OUTLN"), in_draw_order(db, "OUTLN"));
    return true;
}

TEST_CASE(FindByLayer_FollowsMoveAboveAndBelow) {
    CadDatabase db;
    ASSERT_TRUE(db.add_layer(CadLayer{"OUTLN"}));
    const uint64_t a = add_line(db, "OUTLN", 0.0);
    const uint64_t x = add_line(db, "0", 1.0);
    const uint64_t b = add_line(db, "OUTLN", 2.0);
    const uint64_t c = add_line(db, "OUTLN", 3.0);
    ASSERT_EQ(db.find_by_layer("OUTLN"), (std::vector<uint64_t>{a, b, c}));
    ASSERT_TRUE(db.move_above(a, c));
    ASSERT_EQ(db.find_by_layer("OUTLN"), (std::vector<uint64_t>{b, c, a}));
    ASSERT_TRUE(db.move_below(c, x));
    ASSERT_EQ(db.find_by_layer("OUTLN"), (std::vector<uint64_t>{c, b, a}));
    ASSERT_EQ(db.find_by_layer("OUTLN"), in_draw_order(db, "OUTLN"));
    // A move to the slot it already has changes nothing and is not an error.
    ASSERT_TRUE(db.move_above(b, c));
    ASSERT_EQ(db.last_error(), KernelError::None);
    ASSERT_EQ(db.find_by_layer("OUTLN"), (std::vector<uint64_t>{c, b, a}));
    return true;
}
