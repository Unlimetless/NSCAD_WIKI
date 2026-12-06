// NSCAD 2D CAD Kernel - undo, redo and rollback restore the constraint table
// Constraint edits in a transaction are journaled (one table
// snapshot per transaction); a refused call changes nothing.
#include "test_framework.h"
#include "kernel.h"
#include <cstddef>
#include <cstdint>

using namespace nscad::kernel;

namespace {

Constraint flat(std::uint64_t id, double distance = 0.0) {
    Constraint c;
    c.kind = distance < 0.0 ? ConstraintKind::FixedDistance : ConstraintKind::Horizontal;
    c.entity_a = id;
    c.distance = distance;
    return c;
}

} // namespace

TEST_CASE(ConstraintEdit_RollbackRestoresTable) {
    CadDatabase db;
    const std::uint64_t a = db.add_line({0.0, 0.0}, {10.0, 5.0});
    ASSERT_TRUE(db.add_constraint(flat(a)));
    ASSERT_TRUE(db.begin_transaction());
    ASSERT_TRUE(db.add_constraint(flat(a)) && db.remove_constraint(0));
    db.clear_constraints();
    ASSERT_EQ(db.transaction_delta_count(), std::size_t{1});
    ASSERT_TRUE(db.rollback_transaction());
    ASSERT_EQ(db.constraints().size(), std::size_t{1});
    // A refused add or remove stores nothing and journals nothing.
    ASSERT_TRUE(db.begin_transaction());
    ASSERT_FALSE(db.add_constraint(flat(a, -1.0)));
    ASSERT_TRUE(db.last_error() == KernelError::InvalidConstraint);
    ASSERT_FALSE(db.remove_constraint(5));
    ASSERT_TRUE(db.last_error() == KernelError::InvalidConstraint);
    ASSERT_EQ(db.transaction_delta_count(), std::size_t{0});
    ASSERT_TRUE(db.commit_transaction());
    ASSERT_EQ(db.constraints().size(), std::size_t{1});
    return true;
}

TEST_CASE(ConstraintEdit_UndoRedo) {
    CadDatabase db;
    const std::uint64_t a = db.add_line({0.0, 0.0}, {10.0, 5.0});
    ASSERT_TRUE(db.add_constraint(flat(a)));
    for (const bool remove : {true, false}) {
        ASSERT_TRUE(db.begin_transaction());
        ASSERT_TRUE(remove ? db.remove_constraint(0) : db.add_constraint(flat(a)));
        ASSERT_TRUE(db.commit_transaction());
        const std::size_t after = remove ? 0u : 1u;
        ASSERT_EQ(db.constraints().size(), after);
        ASSERT_TRUE(db.undo());
        ASSERT_EQ(db.constraints().size(), 1u - after);
        ASSERT_TRUE(db.redo());
        ASSERT_EQ(db.constraints().size(), after);
    }
    return true;
}
