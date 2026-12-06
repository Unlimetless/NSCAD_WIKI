// NSCAD 2D CAD Kernel - Transaction & Undo Unit Tests (FAZ 4.3)
#include "test_framework.h"
#include "kernel.h"
#include <cmath>

using namespace nscad::kernel;

// 1. Empty transaction commit is a safe no-op
TEST_CASE(Transaction_EmptyCommit_NoOp) {
    CadDatabase db;
    ASSERT_FALSE(db.in_transaction());
    ASSERT_TRUE(db.begin_transaction());
    ASSERT_TRUE(db.in_transaction());
    ASSERT_EQ(db.transaction_delta_count(), std::size_t{0});

    ASSERT_TRUE(db.commit_transaction());
    ASSERT_FALSE(db.in_transaction());
    ASSERT_EQ(db.size(), std::size_t{0});

    return true;
}

// 2. Empty transaction rollback is a safe no-op
TEST_CASE(Transaction_EmptyRollback_NoOp) {
    CadDatabase db;
    ASSERT_TRUE(db.begin_transaction());
    ASSERT_TRUE(db.rollback_transaction());
    ASSERT_FALSE(db.in_transaction());
    ASSERT_EQ(db.size(), std::size_t{0});

    return true;
}

// 3. Rollback restores removed entity and removes added entity
TEST_CASE(Transaction_AddRemove_RollbackRestores) {
    CadDatabase db;
    const uint64_t id1 = db.add_line({0.0, 0.0}, {10.0, 0.0});
    ASSERT_TRUE(id1 > 0);
    ASSERT_EQ(db.size(), std::size_t{1});

    ASSERT_TRUE(db.begin_transaction());

    const uint64_t id2 = db.add_circle({5.0, 5.0}, 2.0);
    ASSERT_TRUE(id2 > 0);
    ASSERT_EQ(db.size(), std::size_t{2});

    ASSERT_TRUE(db.remove_entity(id1));
    ASSERT_EQ(db.size(), std::size_t{1});
    ASSERT_TRUE(db.get_entity(id1) == nullptr);
    ASSERT_TRUE(db.get_entity(id2) != nullptr);

    ASSERT_TRUE(db.rollback_transaction());
    ASSERT_FALSE(db.in_transaction());

    // id2 (added inside tx) must be removed
    ASSERT_TRUE(db.get_entity(id2) == nullptr);

    // id1 (removed inside tx) must be restored with its exact id
    const auto* ent1 = db.get_entity(id1);
    ASSERT_TRUE(ent1 != nullptr);
    ASSERT_EQ(ent1->id, id1);
    ASSERT_EQ(ent1->type(), EntityType::Line);
    ASSERT_EQ(db.size(), std::size_t{1});

    return true;
}

// 4. Rollback restores moved entity position
TEST_CASE(Transaction_Move_RollbackRestoresPosition) {
    CadDatabase db;
    const uint64_t id = db.add_line({0.0, 0.0}, {10.0, 0.0});
    ASSERT_TRUE(id > 0);

    ASSERT_TRUE(db.begin_transaction());
    ASSERT_TRUE(db.move_entity(id, {5.0, 7.0}));

    const auto* moved = db.get_entity(id);
    ASSERT_TRUE(moved != nullptr);
    ASSERT_NEAR(moved->start_pt().x, 5.0, 1e-6);
    ASSERT_NEAR(moved->start_pt().y, 7.0, 1e-6);

    ASSERT_TRUE(db.rollback_transaction());
    ASSERT_FALSE(db.in_transaction());

    const auto* restored = db.get_entity(id);
    ASSERT_TRUE(restored != nullptr);
    ASSERT_NEAR(restored->start_pt().x, 0.0, 1e-6);
    ASSERT_NEAR(restored->start_pt().y, 0.0, 1e-6);
    ASSERT_NEAR(restored->end_pt().x, 10.0, 1e-6);
    ASSERT_NEAR(restored->end_pt().y, 0.0, 1e-6);

    return true;
}

// 5. Rollback restores modified layer states
TEST_CASE(Transaction_LayerSet_RollbackRestoresVisibility) {
    CadDatabase db;
    CadLayer lyr;
    lyr.name = "TX_LAYER";
    lyr.visible = true;
    lyr.frozen = false;
    db.add_layer(lyr);

    ASSERT_TRUE(db.begin_transaction());
    ASSERT_TRUE(db.set_layer_visible("TX_LAYER", false));
    ASSERT_TRUE(db.set_layer_frozen("TX_LAYER", true));

    const auto* mid = db.get_layer("TX_LAYER");
    ASSERT_TRUE(mid != nullptr);
    ASSERT_FALSE(mid->visible);
    ASSERT_TRUE(mid->frozen);

    ASSERT_TRUE(db.rollback_transaction());
    ASSERT_FALSE(db.in_transaction());

    const auto* restored = db.get_layer("TX_LAYER");
    ASSERT_TRUE(restored != nullptr);
    ASSERT_TRUE(restored->visible);
    ASSERT_FALSE(restored->frozen);

    return true;
}

// 6. Nested transactions are rejected (reentrant protection)
TEST_CASE(Transaction_NestedNotSupported_Reentrant) {
    CadDatabase db;
    ASSERT_TRUE(db.begin_transaction());
    ASSERT_FALSE(db.begin_transaction()); // Reentrant begin rejected
    ASSERT_TRUE(db.in_transaction());

    ASSERT_TRUE(db.commit_transaction());
    ASSERT_FALSE(db.in_transaction());

    ASSERT_FALSE(db.commit_transaction());   // Not in transaction
    ASSERT_FALSE(db.rollback_transaction()); // Not in transaction

    return true;
}

// 7. Atomic batch rollback reverts multi-step changes
TEST_CASE(Transaction_AtomicBatch_AllOrNothing) {
    CadDatabase db;
    const uint64_t id1 = db.add_line({0.0, 0.0}, {10.0, 0.0});
    const uint64_t id2 = db.add_line({0.0, 5.0}, {10.0, 5.0});
    ASSERT_EQ(db.size(), std::size_t{2});

    ASSERT_TRUE(db.begin_transaction());
    ASSERT_TRUE(db.move_entity(id1, {10.0, 0.0}));
    ASSERT_TRUE(db.move_entity(id2, {20.0, 0.0}));
    const uint64_t id3 = db.add_circle({0.0, 10.0}, 2.0);
    ASSERT_TRUE(id3 > 0);
    ASSERT_EQ(db.size(), std::size_t{3});

    // Rollback batch
    ASSERT_TRUE(db.rollback_transaction());
    ASSERT_EQ(db.size(), std::size_t{2});
    ASSERT_TRUE(db.get_entity(id3) == nullptr);

    const auto* ent1 = db.get_entity(id1);
    ASSERT_TRUE(ent1 != nullptr);
    ASSERT_NEAR(ent1->start_pt().x, 0.0, 1e-6);

    const auto* ent2 = db.get_entity(id2);
    ASSERT_TRUE(ent2 != nullptr);
    ASSERT_NEAR(ent2->start_pt().x, 0.0, 1e-6);

    return true;
}

// 8. RAII TransactionGuard rolls back if uncommitted on scope exit
TEST_CASE(TransactionGuard_DtorRollsBackOnUncommitted) {
    CadDatabase db;
    const uint64_t id1 = db.add_line({0.0, 0.0}, {10.0, 0.0});
    ASSERT_TRUE(id1 > 0);
    ASSERT_EQ(db.size(), std::size_t{1});

    // Scope 1: exits without commit -> auto-rollback
    {
        TransactionGuard guard(db);
        ASSERT_TRUE(db.in_transaction());
        db.add_line({10.0, 10.0}, {20.0, 20.0});
        ASSERT_EQ(db.size(), std::size_t{2});
    }

    ASSERT_FALSE(db.in_transaction());
    ASSERT_EQ(db.size(), std::size_t{1});

    // Scope 2: committed -> changes persist
    {
        TransactionGuard guard(db);
        ASSERT_TRUE(db.in_transaction());
        db.add_line({30.0, 30.0}, {40.0, 40.0});
        ASSERT_EQ(db.size(), std::size_t{2});
        guard.commit();
    }

    ASSERT_FALSE(db.in_transaction());
    ASSERT_EQ(db.size(), std::size_t{2});

    return true;
}

// 9. clear() after a committed transaction resets all document state
TEST_CASE(Clear_AfterCommit_ResetsAllState) {
    CadDatabase db;
    ASSERT_TRUE(db.begin_transaction());
    const uint64_t id1 = db.add_line({0.0, 0.0}, {10.0, 0.0});
    ASSERT_TRUE(id1 > 0);
    ASSERT_TRUE(db.commit_transaction());
    ASSERT_FALSE(db.in_transaction());

    // Register a constraint (if the solver accepts it) so the reset is
    // verified on a non-empty constraint set as well.
    Constraint c;
    c.kind = ConstraintKind::Coincident;
    c.entity_a = id1;
    c.entity_b = id1;
    const bool constraint_added = db.add_constraint(c);
    if (constraint_added) {
        ASSERT_EQ(db.constraints().size(), std::size_t{1});
    }

    // Select the entity so the selection reset is verified too.
    SelectionSet sel;
    sel.add(id1);
    db.set_selection(std::move(sel));
    ASSERT_EQ(db.selection().size(), std::size_t{1});
    ASSERT_TRUE(db.undo_depth() > 0u);

    // clear() succeeds outside a transaction and resets everything.
    ASSERT_TRUE(db.clear());
    ASSERT_FALSE(db.in_transaction());
    ASSERT_EQ(db.undo_depth(), 0u);
    ASSERT_EQ(db.size(), 0u);
    ASSERT_TRUE(db.selection().empty());
    ASSERT_TRUE(db.constraints().empty());
    ASSERT_TRUE(db.last_error() == KernelError::None);

    return true;
}

// 10. Rollback removes a layer added inside the transaction
TEST_CASE(Transaction_AddLayer_RollbackRemovesNewLayer) {
    CadDatabase db;
    ASSERT_TRUE(db.begin_transaction());
    ASSERT_TRUE(db.add_layer(CadLayer{"L1", 0xFF0000, 0.25, "CONTINUOUS", true, false}));
    ASSERT_TRUE(db.get_layer("L1") != nullptr);

    ASSERT_TRUE(db.rollback_transaction());
    ASSERT_TRUE(db.get_layer("L1") == nullptr);

    return true;
}

// 11. Rollback restores the previous state of an overwritten layer
TEST_CASE(Transaction_AddLayer_OverwriteRollbackRestoresOld) {
    CadDatabase db;
    ASSERT_TRUE(db.add_layer(CadLayer{"L1", 0xFF0000, 0.25, "CONTINUOUS", true, false}));

    ASSERT_TRUE(db.begin_transaction());
    ASSERT_TRUE(db.add_layer(CadLayer{"L1", 0x00FF00, 0.25, "CONTINUOUS", true, false}));
    ASSERT_TRUE(db.rollback_transaction());

    const auto* lyr = db.get_layer("L1");
    ASSERT_TRUE(lyr != nullptr);
    ASSERT_EQ(lyr->color_rgb, 0xFF0000u);

    return true;
}

// 12. Undo/redo replays layer table changes
TEST_CASE(Transaction_AddLayer_UndoRedo) {
    CadDatabase db;
    ASSERT_TRUE(db.begin_transaction());
    ASSERT_TRUE(db.add_layer(CadLayer{"L1", 0xFF0000, 0.25, "CONTINUOUS", true, false}));
    ASSERT_TRUE(db.commit_transaction());
    ASSERT_TRUE(db.get_layer("L1") != nullptr);

    ASSERT_TRUE(db.undo());
    ASSERT_TRUE(db.get_layer("L1") == nullptr);

    ASSERT_TRUE(db.redo());
    ASSERT_TRUE(db.get_layer("L1") != nullptr);

    return true;
}

// 13. Rollback removes a linetype added inside the transaction
TEST_CASE(Transaction_AddLinetype_RollbackRemoves) {
    CadDatabase db;
    ASSERT_TRUE(db.begin_transaction());
    ASSERT_TRUE(db.add_linetype(CadLinetype{"LT1", "x", {1.0, -1.0}, 2.0}));
    ASSERT_TRUE(db.has_linetype("LT1"));

    ASSERT_TRUE(db.rollback_transaction());
    ASSERT_TRUE(!db.has_linetype("LT1"));

    return true;
}

// 14. Undo/redo replays linetype table changes
TEST_CASE(Transaction_AddLinetype_UndoRedo) {
    CadDatabase db;
    ASSERT_TRUE(db.begin_transaction());
    ASSERT_TRUE(db.add_linetype(CadLinetype{"LT1", "x", {1.0, -1.0}, 2.0}));
    ASSERT_TRUE(db.commit_transaction());
    ASSERT_TRUE(db.has_linetype("LT1"));

    ASSERT_TRUE(db.undo());
    ASSERT_TRUE(!db.has_linetype("LT1"));

    ASSERT_TRUE(db.redo());
    ASSERT_TRUE(db.has_linetype("LT1"));

    return true;
}

// 15. Rollback removes a text style added inside the transaction
TEST_CASE(Transaction_AddTextStyle_RollbackRemoves) {
    CadDatabase db;
    ASSERT_TRUE(db.begin_transaction());
    CadTextStyle style{};
    style.name = "TS1";
    ASSERT_TRUE(db.add_text_style(style));
    ASSERT_TRUE(db.has_text_style("TS1"));

    ASSERT_TRUE(db.rollback_transaction());
    ASSERT_TRUE(!db.has_text_style("TS1"));

    return true;
}

// 16. Undo/redo replays text style table changes
TEST_CASE(Transaction_AddTextStyle_UndoRedo) {
    CadDatabase db;
    ASSERT_TRUE(db.begin_transaction());
    CadTextStyle style{};
    style.name = "TS1";
    ASSERT_TRUE(db.add_text_style(style));
    ASSERT_TRUE(db.commit_transaction());
    ASSERT_TRUE(db.has_text_style("TS1"));

    ASSERT_TRUE(db.undo());
    ASSERT_TRUE(!db.has_text_style("TS1"));

    ASSERT_TRUE(db.redo());
    ASSERT_TRUE(db.has_text_style("TS1"));

    return true;
}

// 17. Rollback removes a dimension style added inside the transaction
TEST_CASE(Transaction_AddDimStyle_RollbackRemoves) {
    CadDatabase db;
    ASSERT_TRUE(db.begin_transaction());
    DimStyle style{};
    style.name = "DS1";
    ASSERT_TRUE(db.add_dim_style(style));
    ASSERT_TRUE(db.has_dim_style("DS1"));

    ASSERT_TRUE(db.rollback_transaction());
    ASSERT_TRUE(!db.has_dim_style("DS1"));

    return true;
}

// 18. Undo/redo replays dimension style table changes
TEST_CASE(Transaction_AddDimStyle_UndoRedo) {
    CadDatabase db;
    ASSERT_TRUE(db.begin_transaction());
    DimStyle style{};
    style.name = "DS1";
    ASSERT_TRUE(db.add_dim_style(style));
    ASSERT_TRUE(db.commit_transaction());
    ASSERT_TRUE(db.has_dim_style("DS1"));

    ASSERT_TRUE(db.undo());
    ASSERT_TRUE(!db.has_dim_style("DS1"));

    ASSERT_TRUE(db.redo());
    ASSERT_TRUE(db.has_dim_style("DS1"));

    return true;
}

// 19. Rollback removes a block added inside the transaction
TEST_CASE(Transaction_AddBlock_RollbackRemoves) {
    CadDatabase db;
    CadBlock b{};
    b.name = "B1";
    ASSERT_TRUE(db.begin_transaction());
    ASSERT_TRUE(db.add_block(b));
    ASSERT_TRUE(db.has_block("B1"));

    ASSERT_TRUE(db.rollback_transaction());
    ASSERT_TRUE(!db.has_block("B1"));

    return true;
}

// 20. Undo/redo replays block table changes
TEST_CASE(Transaction_AddBlock_UndoRedo) {
    CadDatabase db;
    CadBlock b{};
    b.name = "B1";
    ASSERT_TRUE(db.begin_transaction());
    ASSERT_TRUE(db.add_block(b));
    ASSERT_TRUE(db.commit_transaction());
    ASSERT_TRUE(db.has_block("B1"));

    ASSERT_TRUE(db.undo());
    ASSERT_TRUE(!db.has_block("B1"));

    ASSERT_TRUE(db.redo());
    ASSERT_TRUE(db.has_block("B1"));

    return true;
}

// 21. Rollback restores a block removed inside the transaction
TEST_CASE(Transaction_RemoveBlock_RollbackRestores) {
    CadDatabase db;
    CadBlock b{};
    b.name = "B1";
    ASSERT_TRUE(db.add_block(b));
    ASSERT_TRUE(db.has_block("B1"));

    ASSERT_TRUE(db.begin_transaction());
    ASSERT_TRUE(db.remove_block("B1"));
    ASSERT_TRUE(!db.has_block("B1"));

    ASSERT_TRUE(db.rollback_transaction());
    ASSERT_TRUE(db.has_block("B1"));

    return true;
}

// 22. Rollback restores the previous definition of a redefined block
TEST_CASE(Transaction_RedefineBlock_RollbackRestoresOld) {
    CadDatabase db;
    CadBlock b{};
    b.name = "B1";
    b.description = "old";
    ASSERT_TRUE(db.add_block(b));

    ASSERT_TRUE(db.begin_transaction());
    CadBlock b2{};
    b2.name = "B1";
    b2.description = "new";
    ASSERT_TRUE(db.add_block(b2));
    ASSERT_TRUE(db.get_block("B1") != nullptr);
    ASSERT_EQ(db.get_block("B1")->description, "new");

    ASSERT_TRUE(db.rollback_transaction());
    const CadBlock* restored = db.get_block("B1");
    ASSERT_TRUE(restored != nullptr);
    ASSERT_EQ(restored->description, "old");

    return true;
}

// 23. Rollback restores the draw order after a reorder
TEST_CASE(Transaction_MoveToBack_RollbackRestoresOrder) {
    CadDatabase db;
    const uint64_t a = db.add_line({0.0, 0.0}, {10.0, 0.0});
    const uint64_t b = db.add_line({0.0, 1.0}, {10.0, 1.0});
    const uint64_t c = db.add_line({0.0, 2.0}, {10.0, 2.0});

    ASSERT_TRUE(db.begin_transaction());
    ASSERT_TRUE(db.move_to_back(c));
    ASSERT_EQ(db.entities()[0].id, c);

    ASSERT_TRUE(db.rollback_transaction());
    ASSERT_EQ(db.entities().size(), std::size_t{3});
    ASSERT_EQ(db.entities()[0].id, a);
    ASSERT_EQ(db.entities()[1].id, b);
    ASSERT_EQ(db.entities()[2].id, c);

    return true;
}

// 24. Undo/redo replays draw order changes
TEST_CASE(Transaction_MoveAbove_UndoRedo) {
    CadDatabase db;
    const uint64_t a = db.add_line({0.0, 0.0}, {10.0, 0.0});
    const uint64_t b = db.add_line({0.0, 1.0}, {10.0, 1.0});
    const uint64_t c = db.add_line({0.0, 2.0}, {10.0, 2.0});

    ASSERT_TRUE(db.begin_transaction());
    ASSERT_TRUE(db.move_above(a, c));
    ASSERT_TRUE(db.commit_transaction());
    ASSERT_EQ(db.entities()[0].id, b);
    ASSERT_EQ(db.entities()[1].id, c);
    ASSERT_EQ(db.entities()[2].id, a);

    ASSERT_TRUE(db.undo());
    ASSERT_EQ(db.entities()[0].id, a);
    ASSERT_EQ(db.entities()[1].id, b);
    ASSERT_EQ(db.entities()[2].id, c);

    ASSERT_TRUE(db.redo());
    ASSERT_EQ(db.entities()[0].id, b);
    ASSERT_EQ(db.entities()[1].id, c);
    ASSERT_EQ(db.entities()[2].id, a);

    return true;
}

// 25. Rollback restores a removed entity at its original draw position
TEST_CASE(Transaction_RemoveMiddle_RollbackKeepsPosition) {
    CadDatabase db;
    const uint64_t a = db.add_line({0.0, 0.0}, {10.0, 0.0});
    const uint64_t b = db.add_line({0.0, 1.0}, {10.0, 1.0});
    const uint64_t c = db.add_line({0.0, 2.0}, {10.0, 2.0});

    ASSERT_TRUE(db.begin_transaction());
    ASSERT_TRUE(db.remove_entity(b));
    ASSERT_EQ(db.entities().size(), std::size_t{2});

    ASSERT_TRUE(db.rollback_transaction());
    ASSERT_EQ(db.entities().size(), std::size_t{3});
    ASSERT_EQ(db.entities()[0].id, a);
    ASSERT_EQ(db.entities()[1].id, b);
    ASSERT_EQ(db.entities()[2].id, c);

    return true;
}

// 26. Undo restores a removed entity at its original draw position
TEST_CASE(Transaction_RemoveMiddle_UndoKeepsPosition) {
    CadDatabase db;
    const uint64_t a = db.add_line({0.0, 0.0}, {10.0, 0.0});
    const uint64_t b = db.add_line({0.0, 1.0}, {10.0, 1.0});
    const uint64_t c = db.add_line({0.0, 2.0}, {10.0, 2.0});

    ASSERT_TRUE(db.begin_transaction());
    ASSERT_TRUE(db.remove_entity(b));
    ASSERT_TRUE(db.commit_transaction());
    ASSERT_EQ(db.entities().size(), std::size_t{2});

    ASSERT_TRUE(db.undo());
    ASSERT_EQ(db.entities().size(), std::size_t{3});
    ASSERT_EQ(db.entities()[0].id, a);
    ASSERT_EQ(db.entities()[1].id, b);
    ASSERT_EQ(db.entities()[2].id, c);

    return true;
}

// 27. TransactionGuard::rollback() explicitly discards the transaction
TEST_CASE(TransactionGuard_ExplicitRollback) {
    CadDatabase db;
    const uint64_t a = db.add_line({0.0, 0.0}, {10.0, 0.0});
    const uint64_t b = db.add_line({0.0, 1.0}, {10.0, 1.0});
    const uint64_t c = db.add_line({0.0, 2.0}, {10.0, 2.0});
    ASSERT_EQ(db.size(), std::size_t{3});

    {
        TransactionGuard guard(db);
        ASSERT_TRUE(db.in_transaction());
        db.add_line({0.0, 3.0}, {10.0, 3.0});
        ASSERT_EQ(db.size(), std::size_t{4});
        guard.rollback();
    }

    ASSERT_FALSE(db.in_transaction());
    ASSERT_EQ(db.size(), std::size_t{3});
    ASSERT_EQ(db.entities()[0].id, a);
    ASSERT_EQ(db.entities()[1].id, b);
    ASSERT_EQ(db.entities()[2].id, c);

    return true;
}

TEST_CASE(Transaction_APlottableChangeRollsBack) {
    CadDatabase db;
    CadLayer lyr;
    lyr.name = "NOTES";
    ASSERT_TRUE(db.add_layer(lyr));
    ASSERT_TRUE(db.get_layer("NOTES")->is_plottable());
    ASSERT_TRUE(db.begin_transaction());
    ASSERT_TRUE(db.set_layer_plottable("NOTES", false));
    ASSERT_FALSE(db.get_layer("NOTES")->is_plottable());
    ASSERT_TRUE(db.rollback_transaction());
    ASSERT_TRUE(db.get_layer("NOTES")->is_plottable());
    return true;
}
