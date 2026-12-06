// NSCAD Kernel - Characterization tests for transactions & undo interactions
// Captures and documents the existing baseline behaviors from audit harnesses
// (h_a2, h_a4, h_k3, h_k3b, h_k3c). Contract tests will tighten later.

#include "test_framework.h"
#include "kernel.h"
#include <vector>

using namespace nscad::kernel;
using namespace nscad::test;

TEST_CASE(Transaction_Char_A2_StaleStateAfterDeserialize) {
    CadDatabase db;
    db.add_line({0.0, 0.0}, {10.0, 0.0});
    db.add_line({0.0, 0.0}, {0.0, 10.0});

    SelectionSet sel;
    sel.add(1);
    db.set_selection(sel);

    Constraint c;
    c.kind = ConstraintKind::Horizontal;
    c.entity_a = 1;
    c.entity_b = 0;
    db.add_constraint(c);

    db.begin_transaction();
    db.add_line({100.0, 100.0}, {110.0, 100.0});
    db.commit_transaction();

    // Baseline: pre-load state
    ASSERT_TRUE(db.can_undo());
    ASSERT_EQ(db.selection().ids().size(), 1u);
    ASSERT_EQ(db.constraints().size(), 1u);

    // Now deserialize a completely new drawing
    CadDatabase src;
    src.add_line({500.0, 500.0}, {600.0, 500.0});
    auto res = deserialize_database(db, src.serialize());
    ASSERT_TRUE(res.ok);

    // Deserialize routes through clear(), which now also
    // resets selection and constraints, so no stale state survives a load.
    ASSERT_FALSE(db.can_undo());
    ASSERT_TRUE(db.selection().ids().empty());
    ASSERT_EQ(db.constraints().size(), 0u);

    // remove_selection() can no longer delete an entity of the new document.
    size_t removed = db.remove_selection();
    ASSERT_EQ(removed, 0u);
    ASSERT_EQ(db.size(), 1u);
    return true;
}

TEST_CASE(Transaction_Char_A4_RollbackLeak) {
    CadDatabase db;
    uint64_t a = db.add_line({0.0, 0.0}, {10.0, 0.0});
    uint64_t b = db.add_line({0.0, 1.0}, {10.0, 1.0});

    ASSERT_EQ(db.entities()[0].id, a);
    ASSERT_EQ(db.entities()[1].id, b);

    db.begin_transaction();
    CadBlock blk;
    blk.name = "B2";
    blk.base_point = {0.0, 0.0};
    bool add_ret = db.add_block(std::move(blk));
    ASSERT_TRUE(add_ret);

    db.move_to_front(b);
    ASSERT_EQ(db.entities()[0].id, a);

    bool rb = db.rollback_transaction();
    ASSERT_TRUE(rb);

    // Rollback restores the block table, so B2 is gone.
    ASSERT_FALSE(db.has_block("B2"));
    return true;
}

TEST_CASE(Transaction_Char_K3_LoadInTransactionRejected) {
    CadDatabase db;
    db.begin_transaction();
    db.add_line({0.0, 0.0}, {1.0, 1.0});
    const std::string before = db.serialize();

    CadDatabase src;
    src.add_line({500.0, 500.0}, {600.0, 500.0});
    auto r = deserialize_database(db, src.serialize());
    ASSERT_FALSE(r.ok);
    ASSERT_EQ(static_cast<int>(r.error), static_cast<int>(PersistenceError::TransactionActive));
    ASSERT_TRUE(db.last_error() == KernelError::TransactionActive);
    ASSERT_TRUE(db.in_transaction());
    ASSERT_EQ(db.transaction_delta_count(), 1u);

    // The open document is left byte-identical.
    ASSERT_TRUE(db.serialize() == before);

    // The member API is rejected the same way.
    ASSERT_FALSE(db.deserialize(src.serialize()));
    ASSERT_TRUE(db.serialize() == before);

    // The transaction still works normally afterwards.
    ASSERT_TRUE(db.commit_transaction());
    ASSERT_TRUE(db.undo());
    ASSERT_EQ(db.size(), 0u);

    // Load during a transaction is rejected.
    return true;
}

TEST_CASE(Transaction_Char_K3B_LoadInTransactionRejectedForAnyAddCount) {
    // Scenario: 1 add before deserialize
    {
        CadDatabase db;
        db.begin_transaction();
        db.add_line({0.0, 0.0}, {1.0, 1.0});
        CadDatabase src;
        src.add_line({500.0, 500.0}, {600.0, 500.0});
        auto r = deserialize_database(db, src.serialize());
        ASSERT_FALSE(r.ok);
        ASSERT_EQ(db.size(), 1u);
        ASSERT_TRUE(db.commit_transaction());
        ASSERT_TRUE(db.undo());
        ASSERT_EQ(db.size(), 0u);
    }
    // Scenario: 2 adds before deserialize
    {
        CadDatabase db;
        db.begin_transaction();
        db.add_line({0.0, 0.0}, {1.0, 1.0});
        db.add_line({1.0, 1.0}, {2.0, 2.0});
        CadDatabase src;
        src.add_line({500.0, 500.0}, {600.0, 500.0});
        auto r = deserialize_database(db, src.serialize());
        ASSERT_FALSE(r.ok);
        ASSERT_EQ(db.size(), 2u);
        ASSERT_TRUE(db.commit_transaction());
        ASSERT_TRUE(db.undo());
        ASSERT_EQ(db.size(), 0u);
    }
    // Scenario: 3 adds before deserialize
    {
        CadDatabase db;
        db.begin_transaction();
        db.add_line({0.0, 0.0}, {1.0, 1.0});
        db.add_line({1.0, 1.0}, {2.0, 2.0});
        db.add_line({2.0, 2.0}, {3.0, 3.0});
        CadDatabase src;
        src.add_line({500.0, 500.0}, {600.0, 500.0});
        auto r = deserialize_database(db, src.serialize());
        ASSERT_FALSE(r.ok);
        ASSERT_EQ(db.size(), 3u);
        ASSERT_TRUE(db.commit_transaction());
        ASSERT_TRUE(db.undo());
        ASSERT_EQ(db.size(), 0u);
    }
    return true;
}

TEST_CASE(Transaction_Char_K3C_ClearInTransaction) {
    CadDatabase db;
    db.begin_transaction();
    db.add_line({0.0, 0.0}, {1.0, 1.0});

    // clear() must reject an open transaction: it returns false, reports
    // TransactionActive and leaves the document untouched.
    ASSERT_FALSE(db.clear());
    ASSERT_TRUE(db.last_error() == KernelError::TransactionActive);
    ASSERT_TRUE(db.in_transaction());
    ASSERT_EQ(db.size(), 1u);
    ASSERT_EQ(db.transaction_delta_count(), 1u);

    // Commit still succeeds and the committed line is undoable.
    bool c = db.commit_transaction();
    ASSERT_TRUE(c);
    ASSERT_TRUE(db.undo());
    ASSERT_EQ(db.size(), 0u);
    return true;
}
