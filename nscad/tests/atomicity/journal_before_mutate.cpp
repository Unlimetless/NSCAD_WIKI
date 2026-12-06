// NSCAD 2D CAD Kernel - journal before mutate: layer values and moves
//
// Layer values are checked before they are stored (a non-finite
// line weight or transparency is InvalidLayerProperty, 42), move_entity()
// follows the layer rule of update_entity(), and a moved entity is restored
// exactly by rollback and undo. The allocation order of the edit primitives
// is checked in tests/test_fix130_alloc_order.cpp (kernel_alloc_probe_tests).
#include "test_framework.h"
#include "kernel.h"
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <string>

using namespace nscad::kernel;

namespace {

constexpr double NaN = std::numeric_limits<double>::quiet_NaN();
constexpr double INF = std::numeric_limits<double>::infinity();

// Refuses `layer` with InvalidLayerProperty and changes nothing: no layer,
// the same document and, inside a transaction, no journal entry.
bool layer_refused(CadDatabase& db, const CadLayer& layer) {
    const std::string before = db.serialize();
    const std::size_t deltas = db.transaction_delta_count();
    ASSERT_FALSE(db.add_layer(layer));
    ASSERT_EQ(db.last_error(), KernelError::InvalidLayerProperty);
    ASSERT_TRUE(db.get_layer(layer.name) == nullptr);
    ASSERT_EQ(db.serialize(), before);
    ASSERT_EQ(db.transaction_delta_count(), deltas);
    return true;
}

bool all_values_refused(CadDatabase& db) {
    for (const double bad : {NaN, INF, -INF}) {
        CadLayer lw{"BAD_LW"};
        lw.line_weight = bad;
        ASSERT_TRUE(layer_refused(db, lw));
        CadLayer tr{"BAD_TR"};
        tr.transparency = bad;
        ASSERT_TRUE(layer_refused(db, tr));
    }
    return true;
}

} // namespace

TEST_CASE(AddLayer_NonFinite_RefusedUnchanged) {
    CadDatabase db;
    ASSERT_TRUE(all_values_refused(db));
    ASSERT_FALSE(db.serialize().empty());   // still saveable
    return true;
}

TEST_CASE(AddLayer_NonFinite_InTransaction_NoDelta) {
    CadDatabase db;
    ASSERT_TRUE(db.begin_transaction());
    ASSERT_TRUE(all_values_refused(db));
    ASSERT_TRUE(db.commit_transaction());
    ASSERT_FALSE(db.can_undo());
    return true;
}

// An upsert of an existing layer with a bad value keeps the stored layer.
TEST_CASE(AddLayer_NonFiniteUpsert_KeepsLayer) {
    CadDatabase db;
    CadLayer edges{"EDGES"};
    edges.line_weight = 0.5;
    ASSERT_TRUE(db.add_layer(edges));
    CadLayer bad{"edges"};
    bad.line_weight = NaN;
    ASSERT_FALSE(db.add_layer(bad));
    ASSERT_EQ(db.last_error(), KernelError::InvalidLayerProperty);
    ASSERT_EQ(db.get_layer("EDGES")->name, std::string("EDGES"));
    ASSERT_NEAR(db.get_layer("EDGES")->line_weight, 0.5, 0.0);
    return true;
}

TEST_CASE(InvalidLayerProperty_ErrorCodeAppended) {
    ASSERT_EQ(static_cast<int>(KernelError::InvalidLayerProperty), 42);
    const char* text = to_string(KernelError::InvalidLayerProperty);
    ASSERT_EQ(std::strncmp(text, "InvalidLayerProperty", 20), 0);
    return true;
}

TEST_CASE(AddLayer_ClampsTransparency) {
    CadDatabase db;
    CadLayer hi{"HI"};
    hi.transparency = 1.5;
    CadLayer lo{"LO"};
    lo.transparency = -0.5;
    CadLayer mid{"MID"};
    mid.transparency = 0.42;
    ASSERT_TRUE(db.add_layer(hi) && db.add_layer(lo) && db.add_layer(mid));
    ASSERT_EQ(db.last_error(), KernelError::None);
    ASSERT_NEAR(db.get_layer("HI")->transparency, 1.0, 0.0);
    ASSERT_NEAR(db.get_layer("LO")->transparency, 0.0, 0.0);
    ASSERT_NEAR(db.get_layer("MID")->transparency, 0.42, 0.0);
    return true;
}

TEST_CASE(SetLayerTransparency_NonFinite_RefusedUnchanged) {
    CadDatabase db;
    CadLayer a{"A"};
    a.transparency = 0.25;
    ASSERT_TRUE(db.add_layer(a));
    ASSERT_TRUE(db.begin_transaction());
    const std::string before = db.serialize();
    for (const double bad : {NaN, INF, -INF}) {
        ASSERT_FALSE(db.set_layer_transparency("A", bad));
        ASSERT_EQ(db.last_error(), KernelError::InvalidLayerProperty);
        ASSERT_NEAR(db.get_layer("A")->transparency, 0.25, 0.0);
    }
    ASSERT_EQ(db.serialize(), before);
    ASSERT_EQ(db.transaction_delta_count(), std::size_t{0});
    ASSERT_TRUE(db.commit_transaction());
    // An unknown layer is still UnknownLayer, also for a bad value.
    ASSERT_FALSE(db.set_layer_transparency("NOPE", NaN));
    ASSERT_EQ(db.last_error(), KernelError::UnknownLayer);
    ASSERT_TRUE(db.set_layer_transparency("A", 0.75));
    ASSERT_NEAR(db.get_layer("A")->transparency, 0.75, 0.0);
    return true;
}

// The layer rule of update_entity(): a locked layer refuses the move and
// changes nothing, also inside a transaction.
TEST_CASE(MoveEntity_LockedLayer_RefusedUnchanged) {
    CadDatabase db;
    ASSERT_TRUE(db.add_layer(CadLayer{"LCK"}));
    CadEntity e;
    e.become(EntityType::Line);
    e.layer = "LCK";
    e.start_pt() = {0.0, 0.0};
    e.end_pt() = {1.0, 0.0};
    const uint64_t id = db.add_entity(e);
    ASSERT_TRUE(id != 0);
    ASSERT_TRUE(db.set_layer_locked("LCK", true));
    ASSERT_TRUE(db.begin_transaction());
    const std::string before = db.serialize();
    ASSERT_FALSE(db.move_entity(id, {1.0, 0.0}));
    ASSERT_EQ(db.last_error(), KernelError::LayerLocked);
    ASSERT_EQ(db.serialize(), before);
    ASSERT_EQ(db.transaction_delta_count(), std::size_t{0});
    ASSERT_TRUE(db.rollback_transaction());
    return true;
}

// 0.1 moved by 1e6 and back by -1e6 is 0.099999999976716936, not 0.1:
// rollback restores the stored value, not the translated one.
TEST_CASE(MoveRollback_RestoresBitExact) {
    CadDatabase db;
    const uint64_t id = db.add_line({0.1, 0.3}, {0.7, 0.9});
    ASSERT_TRUE(id != 0);
    const std::string before = db.serialize();
    ASSERT_TRUE(db.begin_transaction());
    ASSERT_TRUE(db.move_entity(id, {1.0e6, 1.0e6}));
    ASSERT_TRUE(db.move_entity(id, {-3.0e5, 7.0}));
    ASSERT_EQ(db.transaction_delta_count(), std::size_t{2});
    ASSERT_TRUE(db.rollback_transaction());
    ASSERT_EQ(db.serialize(), before);
    return true;
}

// Undo and redo restore the stored values bit for bit as well.
TEST_CASE(MoveUndo_RestoresBitExact) {
    CadDatabase db;
    const uint64_t id = db.add_line({0.1, 0.3}, {0.7, 0.9});
    ASSERT_TRUE(id != 0);
    const std::string before = db.serialize();
    ASSERT_TRUE(db.begin_transaction());
    ASSERT_TRUE(db.move_entity(id, {1.0e6, 1.0e6}));
    ASSERT_TRUE(db.commit_transaction());
    const std::string moved = db.serialize();
    ASSERT_TRUE(db.undo());
    ASSERT_EQ(db.serialize(), before);
    ASSERT_TRUE(db.redo());
    ASSERT_EQ(db.serialize(), moved);
    ASSERT_TRUE(db.undo());
    ASSERT_EQ(db.serialize(), before);
    return true;
}
