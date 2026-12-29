// NSCAD 2D CAD Kernel - Constraint Solver Write-Path Tests
// The constraint solver must write through the database's single write path
// (update_entity) and must be all-or-nothing: on failure neither the document
// nor the stored constraints change.
#include "test_framework.h"
#include "kernel.h"
#include "nscad/precision.hpp"
#include <cmath>
#include <limits>

using namespace nscad::kernel;

namespace {

double nan_value() {
    return std::numeric_limits<double>::quiet_NaN();
}

double inf_value() {
    return std::numeric_limits<double>::infinity();
}

} // namespace

// 1. A non-finite distance must be rejected at add() time and must not be
// stored. NaN used to pass the "distance < 0.0" test and later write NaN
// coordinates into the document.
TEST_CASE(Constraint_Add_RejectsNaNDistance) {
    ConstraintSolver solver;

    Constraint c;
    c.kind = ConstraintKind::FixedDistance;
    c.distance = nan_value();
    ASSERT_FALSE(solver.add(c));
    ASSERT_EQ(solver.size(), std::size_t{0});

    Constraint c2;
    c2.kind = ConstraintKind::FixedDistance;
    c2.distance = inf_value();
    ASSERT_FALSE(solver.add(c2));
    ASSERT_EQ(solver.size(), std::size_t{0});

    return true;
}

// 2. A non-finite target point or anchor must be rejected as well.
TEST_CASE(Constraint_Add_RejectsNaNTarget) {
    ConstraintSolver solver;

    Constraint c;
    c.kind = ConstraintKind::Coincident;
    c.target_point = Point2D{nan_value(), 0.0};
    ASSERT_FALSE(solver.add(c));
    ASSERT_EQ(solver.size(), std::size_t{0});

    Constraint c2;
    c2.kind = ConstraintKind::Coincident;
    c2.anchor_a = Point2D{inf_value(), 0.0};
    ASSERT_FALSE(solver.add(c2));
    ASSERT_EQ(solver.size(), std::size_t{0});

    return true;
}

// 3. An entity on a locked layer must not be modified: the solve fails with
// LayerLocked and the line geometry stays untouched.
TEST_CASE(Constraint_LockedLayer_NoChange) {
    CadDatabase db;
    ASSERT_TRUE(db.add_layer(CadLayer{"LCK"}));
    const uint64_t id = db.add_line({0.0, 0.0}, {10.0, 5.0}, "LCK");
    ASSERT_TRUE(id > 0);
    ASSERT_TRUE(db.set_layer_locked("LCK", true));

    Constraint c;
    c.kind = ConstraintKind::Vertical;
    c.entity_a = id;
    ASSERT_TRUE(db.add_constraint(c));

    ASSERT_FALSE(db.solve_constraints());
    ASSERT_TRUE(db.last_error() == KernelError::LayerLocked);

    const auto* line = db.get_entity(id);
    ASSERT_TRUE(line != nullptr);
    ASSERT_NEAR(line->start_pt().x, 0.0, policy::GEOMETRIC_EPS);
    ASSERT_NEAR(line->end_pt().x, 10.0, policy::GEOMETRIC_EPS);
    ASSERT_NEAR(line->end_pt().y, 5.0, policy::GEOMETRIC_EPS);

    return true;
}

// 4. A failing constraint late in the list must leave the whole document
// unchanged: the earlier constraint must not have been applied.
TEST_CASE(Constraint_LaterFailure_DocumentUnchanged) {
    CadDatabase db;
    CadLayer locked;
    locked.name = "L";
    ASSERT_TRUE(db.add_layer(locked));
    const uint64_t l1 = db.add_line({0.0, 0.0}, {10.0, 1.0});
    const uint64_t l2 = db.add_line({0.0, 5.0}, {10.0, 7.0}, "L");
    ASSERT_TRUE(l1 > 0 && l2 > 0);

    Constraint c1;
    c1.kind = ConstraintKind::Horizontal;
    c1.entity_a = l1;
    ASSERT_TRUE(db.add_constraint(c1));

    Constraint c2;
    c2.kind = ConstraintKind::Parallel;
    c2.entity_a = l1;
    c2.entity_b = l2;   // its layer is locked after the add
    ASSERT_TRUE(db.add_constraint(c2));
    ASSERT_TRUE(db.set_layer_locked("L", true));

    ASSERT_FALSE(db.solve_constraints());
    ASSERT_TRUE(db.last_error() == KernelError::LayerLocked);

    // The first constraint must not have been applied to the document.
    const auto* line1 = db.get_entity(l1);
    ASSERT_TRUE(line1 != nullptr);
    ASSERT_NEAR(line1->end_pt().y, 1.0, policy::GEOMETRIC_EPS);

    // The stored constraints must be unchanged as well.
    ASSERT_EQ(db.constraints().size(), std::size_t{2});
    const Constraint& stored = db.constraints().constraints()[0];
    ASSERT_NEAR(stored.anchor_a.x, 0.0, policy::GEOMETRIC_EPS);
    ASSERT_NEAR(stored.anchor_a.y, 0.0, policy::GEOMETRIC_EPS);
    ASSERT_NEAR(stored.anchor_b.x, 0.0, policy::GEOMETRIC_EPS);
    ASSERT_NEAR(stored.anchor_b.y, 0.0, policy::GEOMETRIC_EPS);

    return true;
}

// 5. A constraint that requires a Line but references another entity type
// must fail with InvalidConstraint.
TEST_CASE(Constraint_InvalidType_Error) {
    CadDatabase db;
    const uint64_t circ = db.add_circle({0.0, 0.0}, 2.0);
    const uint64_t line = db.add_line({0.0, 5.0}, {10.0, 7.0});
    ASSERT_TRUE(circ > 0 && line > 0);

    Constraint c;
    c.kind = ConstraintKind::Parallel;
    c.entity_a = circ;
    c.entity_b = line;
    ASSERT_FALSE(db.add_constraint(c));
    ASSERT_TRUE(db.last_error() == KernelError::InvalidConstraint);
    ASSERT_EQ(db.constraints().size(), std::size_t{0});

    const auto* l = db.get_entity(line);
    ASSERT_TRUE(l != nullptr);
    ASSERT_NEAR(l->end_pt().y, 7.0, policy::GEOMETRIC_EPS);

    return true;
}

// 6. The solve must be recorded in the transaction journal so that undo
// restores the original geometry.
TEST_CASE(Constraint_Transaction_Undo) {
    CadDatabase db;
    const uint64_t id = db.add_line({0.0, 0.0}, {10.0, 3.0});
    ASSERT_TRUE(id > 0);

    Constraint c;
    c.kind = ConstraintKind::Horizontal;
    c.entity_a = id;
    ASSERT_TRUE(db.add_constraint(c));

    ASSERT_TRUE(db.begin_transaction());
    ASSERT_TRUE(db.solve_constraints());

    const auto* solved = db.get_entity(id);
    ASSERT_TRUE(solved != nullptr);
    ASSERT_NEAR(solved->end_pt().y, 0.0, policy::GEOMETRIC_EPS);

    ASSERT_TRUE(db.commit_transaction());
    ASSERT_TRUE(db.undo());

    const auto* restored = db.get_entity(id);
    ASSERT_TRUE(restored != nullptr);
    ASSERT_NEAR(restored->end_pt().y, 3.0, policy::GEOMETRIC_EPS);

    return true;
}

// 7. A valid solve still applies the constraint and clears the error channel.
TEST_CASE(Constraint_Valid_Unchanged) {
    CadDatabase db;
    const uint64_t id = db.add_line({0.0, 0.0}, {3.0, 4.0});
    ASSERT_TRUE(id > 0);

    Constraint c;
    c.kind = ConstraintKind::FixedDistance;
    c.entity_a = id;
    c.distance = 10.0;
    ASSERT_TRUE(db.add_constraint(c));

    ASSERT_TRUE(db.solve_constraints());
    ASSERT_TRUE(db.last_error() == KernelError::None);

    const auto* line = db.get_entity(id);
    ASSERT_TRUE(line != nullptr);
    ASSERT_NEAR(line->end_pt().x, 6.0, policy::GEOMETRIC_EPS);
    ASSERT_NEAR(line->end_pt().y, 8.0, policy::GEOMETRIC_EPS);

    return true;
}

// 8. An entity used only as a read-only reference may sit on a locked layer:
// the constrained entity changes, the reference is never written.
TEST_CASE(Constraint_LockedReference_Allowed) {
    CadDatabase db;
    ASSERT_TRUE(db.add_layer(CadLayer{"REF"}));
    const uint64_t ref = db.add_line({0.0, 0.0}, {10.0, 0.0}, "REF");
    const uint64_t mov = db.add_line({0.0, 5.0}, {10.0, 8.0});
    ASSERT_TRUE(ref > 0 && mov > 0);
    ASSERT_TRUE(db.set_layer_locked("REF", true));

    Constraint c;
    c.kind = ConstraintKind::Parallel;
    c.entity_a = ref;
    c.entity_b = mov;
    ASSERT_TRUE(db.add_constraint(c));

    ASSERT_TRUE(db.solve_constraints());
    ASSERT_TRUE(db.last_error() == KernelError::None);

    const auto* m = db.get_entity(mov);
    ASSERT_TRUE(m != nullptr);
    ASSERT_NEAR(m->end_pt().y, 5.0, policy::GEOMETRIC_EPS);

    return true;
}
