// NSCAD 2D CAD Kernel - Error Contract Tests
#include "test_framework.h"
#include "kernel.h"
#include <set>
#include <string>

using namespace nscad::kernel;
using namespace nscad::test;

TEST_CASE(ErrorContract_ErrorCodesAreStable) {
    ASSERT_EQ(static_cast<uint8_t>(KernelError::None), 0);
    ASSERT_EQ(static_cast<uint8_t>(KernelError::InvalidCoordinates), 1);
    ASSERT_EQ(static_cast<uint8_t>(KernelError::CoordinateOutOfRange), 2);
    ASSERT_EQ(static_cast<uint8_t>(KernelError::InvalidRadius), 3);
    ASSERT_EQ(static_cast<uint8_t>(KernelError::DegeneratePolyline), 4);
    ASSERT_EQ(static_cast<uint8_t>(KernelError::DegenerateArc), 5);
    ASSERT_EQ(static_cast<uint8_t>(KernelError::InvalidTextHeight), 6);
    ASSERT_EQ(static_cast<uint8_t>(KernelError::EmptyLayerName), 7);
    ASSERT_EQ(static_cast<uint8_t>(KernelError::DegenerateDimension), 8);
    ASSERT_EQ(static_cast<uint8_t>(KernelError::DuplicateEntityId), 9);
    ASSERT_EQ(static_cast<uint8_t>(KernelError::UnknownBlock), 10);
    ASSERT_EQ(static_cast<uint8_t>(KernelError::InvalidBlockName), 11);
    ASSERT_EQ(static_cast<uint8_t>(KernelError::DegenerateEllipse), 12);
    ASSERT_EQ(static_cast<uint8_t>(KernelError::InvalidEntityId), 13);
    ASSERT_EQ(static_cast<uint8_t>(KernelError::ResolveBudgetExceeded), 14);
    ASSERT_EQ(static_cast<uint8_t>(KernelError::InvalidEntityType), 15);
    ASSERT_EQ(static_cast<uint8_t>(KernelError::UnknownEntity), 16);
    ASSERT_EQ(static_cast<uint8_t>(KernelError::BlockInUse), 17);
    ASSERT_EQ(static_cast<uint8_t>(KernelError::InvalidCallback), 18);
    ASSERT_EQ(static_cast<uint8_t>(KernelError::TransactionPartiallyReverted), 19);
    ASSERT_EQ(static_cast<uint8_t>(KernelError::UnknownLayer), 20);
    ASSERT_EQ(static_cast<uint8_t>(KernelError::LayerLocked), 21);
    ASSERT_EQ(static_cast<uint8_t>(KernelError::NestedTransaction), 22);
    ASSERT_EQ(static_cast<uint8_t>(KernelError::TransactionActive), 23);
    ASSERT_EQ(static_cast<uint8_t>(KernelError::NoActiveTransaction), 24);
    ASSERT_EQ(static_cast<uint8_t>(KernelError::DegenerateLine), 25);
    ASSERT_EQ(static_cast<uint8_t>(KernelError::DegeneratePolygon), 26);
    ASSERT_EQ(static_cast<uint8_t>(KernelError::SingularTransform), 27);
    ASSERT_EQ(static_cast<uint8_t>(KernelError::InvalidTolerance), 28);
    ASSERT_EQ(static_cast<uint8_t>(KernelError::UnknownPattern), 29);
    ASSERT_EQ(static_cast<uint8_t>(KernelError::InvalidHatchScale), 30);
    ASSERT_EQ(static_cast<uint8_t>(KernelError::InvalidDimStyle), 31);
    ASSERT_EQ(static_cast<uint8_t>(KernelError::InvalidTextStyle), 32);
    ASSERT_EQ(static_cast<uint8_t>(KernelError::InvalidLinetype), 33);
    ASSERT_EQ(static_cast<uint8_t>(KernelError::InvalidConstraint), 34);
    ASSERT_EQ(static_cast<uint8_t>(KernelError::SelfIntersectingPolygon), 35);
    ASSERT_EQ(static_cast<uint8_t>(KernelError::BooleanTopologyError), 36);
    ASSERT_EQ(static_cast<uint8_t>(KernelError::EntityLimitExceeded), 37);
    ASSERT_EQ(static_cast<uint8_t>(KernelError::PersistenceFailed), 38);
    ASSERT_EQ(static_cast<uint8_t>(KernelError::InvalidAttributeDefId), 39);
    ASSERT_EQ(static_cast<uint8_t>(KernelError::LayerInUse), 40);
    ASSERT_EQ(static_cast<uint8_t>(KernelError::InvalidLayerName), 41);
    ASSERT_EQ(static_cast<uint8_t>(KernelError::InvalidLayerProperty), 42);
    ASSERT_EQ(static_cast<uint8_t>(KernelError::InvalidEntityProperty), 43);
    ASSERT_EQ(static_cast<uint8_t>(KernelError::InvalidAttributeDef), 44);
    ASSERT_EQ(static_cast<uint8_t>(KernelError::DimStyleConflict), 45);
    ASSERT_EQ(static_cast<uint8_t>(KernelError::DimPointNotOnLine), 46);
    ASSERT_EQ(static_cast<uint8_t>(KernelError::EntityInUse), 47);
    ASSERT_EQ(static_cast<uint8_t>(KernelError::BlockCycle), 48);
    ASSERT_EQ(static_cast<uint8_t>(KernelError::AttributeDefInUse), 49);
    ASSERT_EQ(static_cast<uint8_t>(KernelError::HistoryEmpty), 50);
    ASSERT_EQ(static_cast<uint8_t>(KernelError::NoIntersection), 51);
    ASSERT_EQ(static_cast<uint8_t>(KernelError::OutOfReach), 52);
    ASSERT_EQ(static_cast<uint8_t>(KernelError::InvalidSemanticField), 53);
    ASSERT_TRUE(std::string(to_string(KernelError::InvalidSemanticField)) ==
                "InvalidSemanticField (bad key, duplicate key, bad kind, nested list, "
                "non-finite real, bad text, ref above MAX_ENTITY_ID, or a field, list, or cost cap)");
    ASSERT_EQ(static_cast<uint8_t>(KernelError::InsertShear), 54);
    ASSERT_TRUE(std::string(to_string(KernelError::InsertShear)) ==
                "InsertShear (composed insert transform is not a translation, rotation and axis scale)");
    ASSERT_EQ(static_cast<uint8_t>(KernelError::WorkBudgetExceeded), 55);
    ASSERT_TRUE(std::string(to_string(KernelError::WorkBudgetExceeded)) ==
                "WorkBudgetExceeded (topology work budget exhausted; result is empty)");
    return true;
}

TEST_CASE(ErrorContract_ErrorNamesAreUnique) {
    std::set<std::string> seen;
    for (uint8_t i = 0; i <= 55; ++i) {
        auto code = static_cast<KernelError>(i);
        std::string msg = to_string(code);
        ASSERT_FALSE(msg.empty());
        ASSERT_FALSE(msg == "Unknown");
        ASSERT_TRUE(seen.find(msg) == seen.end());
        seen.insert(msg);
    }
    return true;
}

TEST_CASE(ErrorContract_OutOfRangeTextMatchesPolicy) {
    std::string msg = to_string(KernelError::CoordinateOutOfRange);
    ASSERT_TRUE(msg.find("1e8") != std::string::npos);
    ASSERT_TRUE(msg.find("1e7") == std::string::npos);
    return true;
}

TEST_CASE(ErrorContract_LastErrorResetOnEntry) {
    CadDatabase db;
    // Set a known error
    db.remove_block("NONEXISTENT_BLOCK");
    ASSERT_EQ(db.last_error(), KernelError::UnknownBlock);

    // Any successful mutation resets to None
    uint64_t id = db.add_line({0.0, 0.0}, {10.0, 0.0});
    ASSERT_TRUE(id != 0u);
    ASSERT_EQ(db.last_error(), KernelError::None);
    return true;
}

TEST_CASE(ErrorContract_UnknownLayerOnLayerMutators) {
    CadDatabase db;
    bool r1 = db.set_layer_visible("missing_layer", false);
    ASSERT_FALSE(r1);
    ASSERT_EQ(db.last_error(), KernelError::UnknownLayer);

    bool r2 = db.set_layer_locked("missing_layer", true);
    ASSERT_FALSE(r2);
    ASSERT_EQ(db.last_error(), KernelError::UnknownLayer);

    bool r3 = db.set_layer_frozen("missing_layer", true);
    ASSERT_FALSE(r3);
    ASSERT_EQ(db.last_error(), KernelError::UnknownLayer);

    bool r4 = db.set_layer_plottable("missing_layer", false);
    ASSERT_FALSE(r4);
    ASSERT_EQ(db.last_error(), KernelError::UnknownLayer);

    bool r5 = db.set_layer_transparency("missing_layer", 0.5);
    ASSERT_FALSE(r5);
    ASSERT_EQ(db.last_error(), KernelError::UnknownLayer);

    // Existing layer resets last_error to None on success
    bool r_ok = db.set_layer_locked("0", true);
    ASSERT_TRUE(r_ok);
    ASSERT_EQ(db.last_error(), KernelError::None);
    return true;
}

TEST_CASE(ErrorContract_TransactionErrors) {
    CadDatabase db;
    // NoActiveTransaction on commit/rollback when not in transaction
    bool c0 = db.commit_transaction();
    ASSERT_FALSE(c0);
    ASSERT_EQ(db.last_error(), KernelError::NoActiveTransaction);

    bool r0 = db.rollback_transaction();
    ASSERT_FALSE(r0);
    ASSERT_EQ(db.last_error(), KernelError::NoActiveTransaction);

    // Begin transaction succeeds
    bool b1 = db.begin_transaction();
    ASSERT_TRUE(b1);
    ASSERT_EQ(db.last_error(), KernelError::None);

    // Nested begin_transaction fails with NestedTransaction
    bool b2 = db.begin_transaction();
    ASSERT_FALSE(b2);
    ASSERT_EQ(db.last_error(), KernelError::NestedTransaction);

    // Undo/Redo while in transaction fails with TransactionActive
    bool u = db.undo();
    ASSERT_FALSE(u);
    ASSERT_EQ(db.last_error(), KernelError::TransactionActive);

    bool rd = db.redo();
    ASSERT_FALSE(rd);
    ASSERT_EQ(db.last_error(), KernelError::TransactionActive);

    // Commit succeeds
    bool c1 = db.commit_transaction();
    ASSERT_TRUE(c1);
    ASSERT_EQ(db.last_error(), KernelError::None);
    return true;
}

TEST_CASE(ErrorContract_LayerLockedOnSelectionMutators) {
    CadDatabase db;
    CadLayer l{"LOCKED_TEST"};
    l.locked = false;
    db.add_layer(l);

    CadEntity ent;
    ent.become(EntityType::Line);
    ent.layer = "LOCKED_TEST";
    ent.start_pt() = {0.0, 0.0};
    ent.end_pt() = {10.0, 0.0};
    uint64_t id = db.add_entity(std::move(ent));
    ASSERT_TRUE(id != 0u);

    db.set_layer_locked("LOCKED_TEST", true);

    SelectionSet sel;
    sel.add(id);
    db.set_selection(sel);

    std::size_t moved = db.move_selection({1.0, 1.0});
    ASSERT_EQ(moved, 0u);
    ASSERT_EQ(db.last_error(), KernelError::LayerLocked);

    std::size_t copied = db.copy_selection({1.0, 1.0});
    ASSERT_EQ(copied, 0u);
    ASSERT_EQ(db.last_error(), KernelError::LayerLocked);

    std::size_t xformed = db.transform_selection(Transform2D::translation({1.0, 1.0}));
    ASSERT_EQ(xformed, 0u);
    ASSERT_EQ(db.last_error(), KernelError::LayerLocked);
    return true;
}

TEST_CASE(Layer_AddLayerReturnPolicy) {
    CadDatabase db;
    // Empty name returns false and sets EmptyLayerName
    bool r_empty = db.add_layer(CadLayer{""});
    ASSERT_FALSE(r_empty);
    ASSERT_EQ(db.last_error(), KernelError::EmptyLayerName);
    ASSERT_FALSE(db.has_layer(""));

    // Valid layer returns true and sets None
    bool r_x = db.add_layer(CadLayer{"EDGES", 0xFF0000, 0.5});
    ASSERT_TRUE(r_x);
    ASSERT_EQ(db.last_error(), KernelError::None);
    ASSERT_TRUE(db.has_layer("EDGES"));
    ASSERT_EQ(db.get_layer("EDGES")->color_rgb, 0xFF0000u);

    // Second call with same name (case-insensitive) updates layer and returns true (upsert policy)
    bool r_x2 = db.add_layer(CadLayer{"edges", 0x00FF00, 0.7});
    ASSERT_TRUE(r_x2);
    ASSERT_EQ(db.last_error(), KernelError::None);
    ASSERT_EQ(db.get_layer("EDGES")->color_rgb, 0x00FF00u);
    ASSERT_NEAR(db.get_layer("EDGES")->line_weight, 0.7, 1e-6);
    return true;
}

TEST_CASE(Validation_SingleValidatorEnforced) {
    CadDatabase db;
    // Degenerate line rejected
    uint64_t id_deg = db.add_line({1.0, 1.0}, {1.0, 1.0});
    ASSERT_EQ(id_deg, 0u);
    ASSERT_EQ(db.last_error(), KernelError::DegenerateLine);

    // Unknown layer rejected
    uint64_t id_unk = db.add_line({0.0, 0.0}, {10.0, 0.0}, "NONEXISTENT_LAYER");
    ASSERT_EQ(id_unk, 0u);
    ASSERT_EQ(db.last_error(), KernelError::UnknownLayer);

    // Locked layer addition rejected
    CadLayer locked_layer{"LOCKED"};
    locked_layer.locked = true;
    db.add_layer(locked_layer);
    uint64_t id_locked = db.add_line({0.0, 0.0}, {10.0, 0.0}, "LOCKED");
    ASSERT_EQ(id_locked, 0u);
    ASSERT_EQ(db.last_error(), KernelError::LayerLocked);

    // Locked layer removal rejected
    db.set_layer_locked("LOCKED", false);
    uint64_t id_valid = db.add_line({0.0, 0.0}, {10.0, 0.0}, "LOCKED");
    ASSERT_TRUE(id_valid != 0u);
    db.set_layer_locked("LOCKED", true);
    bool rm_locked = db.remove_entity(id_valid);
    ASSERT_FALSE(rm_locked);
    ASSERT_EQ(db.last_error(), KernelError::LayerLocked);

    // add_block with degenerate sub-entity rejected
    CadBlock blk;
    blk.name = "BAD_OPEN";
    blk.base_point = {0.0, 0.0};
    CadEntity sub;
    sub.become(EntityType::Line);
    sub.layer = "0";
    sub.start_pt() = {5.0, 5.0};
    sub.end_pt() = {5.0, 5.0};
    blk.entities.push_back(sub);
    bool blk_res = db.add_block(std::move(blk));
    ASSERT_FALSE(blk_res);
    ASSERT_EQ(db.last_error(), KernelError::DegenerateLine);
    return true;
}
