// NSCAD 2D CAD Kernel - a constraint names live entities it acts on
// Invariant C2: add_constraint refuses an unknown kind, a dead
// id, the same id twice and a type the kind does not act on (OQ3).
// remove_entity drops the constraints naming the entity in the
// same step; undo or redo that would leave one naming a dead id is refused.
#include "test_framework.h"
#include "kernel.h"
#include <cstddef>
#include <cstdint>

using namespace nscad::kernel;

namespace {

Constraint make(ConstraintKind kind, std::uint64_t a, std::uint64_t b = 0) {
    Constraint c;
    c.kind = kind;
    c.entity_a = a;
    c.entity_b = b;
    return c;
}

} // namespace

TEST_CASE(ConstraintAdd_RefusesBadReference) {
    CadDatabase db;
    const std::uint64_t w = db.add_line({0.0, 0.0}, {10.0, 5.0});
    const std::uint64_t circ = db.add_circle({0.0, 0.0}, 2.0);
    const std::uint64_t pl = db.add_polyline({{0.0, 0.0}, {4.0, 0.0}, {4.0, 3.0}}, false);
    struct Case {
        Constraint c;
        KernelError want;
    };
    const Case cases[] = {
        {make(static_cast<ConstraintKind>(42), w), KernelError::InvalidConstraint},
        {make(ConstraintKind::Horizontal, 999999), KernelError::UnknownEntity},
        {make(ConstraintKind::Parallel, w, 999999), KernelError::UnknownEntity},
        {make(ConstraintKind::Parallel, w, w), KernelError::InvalidConstraint},
        {make(ConstraintKind::Horizontal, circ), KernelError::InvalidConstraint},
        {make(ConstraintKind::Horizontal, circ, w), KernelError::None},
        {make(ConstraintKind::Parallel, w), KernelError::InvalidConstraint},
        {make(ConstraintKind::Horizontal, pl), KernelError::InvalidConstraint},
        {make(ConstraintKind::Perpendicular, w, circ), KernelError::InvalidConstraint},
    };
    for (const Case& k : cases) {
        const std::size_t before = db.constraints().size();
        ASSERT_EQ(db.add_constraint(k.c), k.want == KernelError::None);
        ASSERT_TRUE(db.last_error() == k.want);
        ASSERT_EQ(db.constraints().size(), before + (k.want == KernelError::None ? 1u : 0u));
    }
    ConstraintSolver standalone;
    ASSERT_FALSE(standalone.add(make(static_cast<ConstraintKind>(42), 0)));
    return true;
}

TEST_CASE(ConstraintAdd_AcceptsTypeTable) {
    CadDatabase db;
    const std::uint64_t w = db.add_line({0.0, 0.0}, {10.0, 5.0});
    const std::uint64_t w2 = db.add_line({0.0, 2.0}, {10.0, 9.0});
    const std::uint64_t arc = db.add_arc({0.0, 0.0}, 2.0, 0.0, 1.0);
    const std::uint64_t txt = db.add_text({1.0, 1.0}, "A", 2.5);
    ASSERT_TRUE(w > 0 && w2 > 0 && arc > 0 && txt > 0);
    const std::uint64_t pl = db.add_polyline({{0.0, 0.0}, {4.0, 0.0}, {4.0, 3.0}}, false);
    ASSERT_TRUE(db.add_constraint(make(ConstraintKind::Coincident, txt, pl)));
    ASSERT_TRUE(db.add_constraint(make(ConstraintKind::Vertical, arc, w)));
    ASSERT_TRUE(db.add_constraint(make(ConstraintKind::FixedDistance, w)));
    ASSERT_TRUE(db.add_constraint(make(ConstraintKind::Perpendicular, w, w2)));
    ASSERT_EQ(db.constraints().size(), std::size_t{4});
    return true;
}

TEST_CASE(ConstraintRemoveEntity_DropsItsConstraints) {
    CadDatabase db;
    const std::uint64_t a = db.add_line({0.0, 0.0}, {10.0, 5.0});
    const std::uint64_t b = db.add_line({0.0, 2.0}, {10.0, 9.0});
    ASSERT_TRUE(db.add_constraint(make(ConstraintKind::Horizontal, a)));
    ASSERT_TRUE(db.add_constraint(make(ConstraintKind::Horizontal, b)));
    ASSERT_TRUE(db.begin_transaction());
    ASSERT_TRUE(db.remove_entity(a));
    ASSERT_EQ(db.constraints().size(), std::size_t{1});
    ASSERT_TRUE(db.solve_constraints());
    ASSERT_TRUE(db.rollback_transaction());
    ASSERT_EQ(db.constraints().size(), std::size_t{2});
    ASSERT_TRUE(db.get_entity(a) != nullptr);
    return true;
}

TEST_CASE(ConstraintRemoveEntity_UndoRedo) {
    CadDatabase db;
    const std::uint64_t a = db.add_line({0.0, 0.0}, {10.0, 5.0});
    ASSERT_TRUE(db.add_constraint(make(ConstraintKind::Horizontal, a)));
    ASSERT_TRUE(db.begin_transaction());
    ASSERT_TRUE(db.remove_entity(a));
    ASSERT_TRUE(db.commit_transaction());
    ASSERT_TRUE(db.undo());
    ASSERT_TRUE(db.get_entity(a) != nullptr);
    ASSERT_EQ(db.constraints().size(), std::size_t{1});
    ASSERT_TRUE(db.redo());
    ASSERT_TRUE(db.get_entity(a) == nullptr);
    ASSERT_EQ(db.constraints().size(), std::size_t{0});
    return true;
}

TEST_CASE(ConstraintUndo_NamedEntity_EntityInUse) {
    CadDatabase db;
    ASSERT_TRUE(db.begin_transaction());
    const std::uint64_t a = db.add_line({0.0, 0.0}, {10.0, 5.0});
    ASSERT_TRUE(db.commit_transaction());
    // Added outside a transaction: not part of any undo step.
    ASSERT_TRUE(db.add_constraint(make(ConstraintKind::Horizontal, a)));
    ASSERT_FALSE(db.undo());
    ASSERT_TRUE(db.last_error() == KernelError::EntityInUse);
    ASSERT_TRUE(db.get_entity(a) != nullptr);
    ASSERT_EQ(db.constraints().size(), std::size_t{1});
    return true;
}
