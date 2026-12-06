// NSCAD 2D CAD Kernel - a constraint solve is one journaled step
// The entity updates and the constraint anchors are written
// together, a failed solve leaves no trace, a no-change solve writes nothing.
#include "test_framework.h"
#include "kernel.h"
#include <cstddef>
#include <cstdint>
#include <string>

using namespace nscad::kernel;

namespace {

// A line pulled by its start anchor towards (9, 4); the solve moves the
// anchor, so a second solve depends on whether the anchor was restored.
std::uint64_t pulled_line(CadDatabase& db) {
    const std::uint64_t id = db.add_line({0.0, 0.0}, {10.0, 5.0});
    Constraint c;
    c.kind = ConstraintKind::Coincident;
    c.entity_a = id;
    c.target_point = Point2D{9.0, 4.0};
    db.add_constraint(c);
    return id;
}

std::string solved_once_fresh() {
    CadDatabase db;
    pulled_line(db);
    if (!db.solve_constraints()) return {};
    return serialize_database(db);
}

} // namespace

TEST_CASE(Solve_RollbackRestoresAnchors) {
    CadDatabase db;
    pulled_line(db);
    ASSERT_TRUE(db.begin_transaction());
    ASSERT_TRUE(db.solve_constraints());
    ASSERT_TRUE(db.rollback_transaction());
    ASSERT_TRUE(db.solve_constraints());
    ASSERT_TRUE(serialize_database(db) == solved_once_fresh());
    return true;
}

TEST_CASE(Solve_UndoRestoresAnchors) {
    CadDatabase db;
    pulled_line(db);
    ASSERT_TRUE(db.begin_transaction());
    ASSERT_TRUE(db.solve_constraints());
    ASSERT_TRUE(db.commit_transaction());
    ASSERT_TRUE(db.undo());
    ASSERT_TRUE(db.solve_constraints());
    ASSERT_TRUE(serialize_database(db) == solved_once_fresh());
    return true;
}

TEST_CASE(Solve_OutsideTransaction_OneUndoStep) {
    CadDatabase db;
    pulled_line(db);
    const std::uint64_t b = db.add_line({0.0, 0.0}, {10.0, 5.0});
    Constraint h;
    h.kind = ConstraintKind::Horizontal;
    h.entity_a = b;
    ASSERT_TRUE(db.add_constraint(h));
    const std::string before = serialize_database(db);
    const std::size_t depth = db.undo_depth();
    ASSERT_TRUE(db.solve_constraints());
    ASSERT_EQ(db.undo_depth(), depth + 1);
    ASSERT_TRUE(db.undo());
    ASSERT_TRUE(serialize_database(db) == before);
    return true;
}

TEST_CASE(Solve_Satisfied_WritesNothing) {
    CadDatabase db;
    const std::uint64_t id = db.add_line({0.0, 0.0}, {10.0, 0.0});
    Constraint h;
    h.kind = ConstraintKind::Horizontal;
    h.entity_a = id;
    ASSERT_TRUE(db.add_constraint(h));
    // The first solve stores the anchors; the line already satisfies it.
    ASSERT_TRUE(db.solve_constraints());
    ASSERT_TRUE(db.begin_transaction());
    ASSERT_TRUE(db.solve_constraints());
    ASSERT_EQ(db.transaction_delta_count(), std::size_t{0});
    ASSERT_TRUE(db.commit_transaction());
    const std::size_t depth = db.undo_depth();
    ASSERT_TRUE(db.solve_constraints());
    ASSERT_EQ(db.undo_depth(), depth);
    return true;
}

TEST_CASE(Solve_LaterFailure_NoJournalEntry) {
    CadDatabase db;
    CadLayer layer;
    layer.name = "HATCH";
    ASSERT_TRUE(db.add_layer(layer));
    const std::uint64_t l = db.add_line({0.0, 0.0}, {10.0, 5.0});
    const std::uint64_t p = db.add_polyline({{0.0, 0.0}, {10.0, 0.0}, {10.0, 8.0}, {0.0, 8.0}}, true);
    ASSERT_TRUE(db.add_hatch_associative(HatchKernel{}, {p}, "HATCH") != 0);
    ASSERT_TRUE(db.set_layer_locked("HATCH", true));
    Constraint a;
    a.kind = ConstraintKind::Horizontal;
    a.entity_a = l;
    ASSERT_TRUE(db.add_constraint(a));
    Constraint b;
    b.kind = ConstraintKind::Coincident;
    b.entity_a = p;
    b.anchor_a = {10.0, 8.0};
    b.target_point = Point2D{12.0, 9.0};
    ASSERT_TRUE(db.add_constraint(b));
    const std::string before = serialize_database(db);
    // The line update succeeds, the polyline update is refused (its
    // associative hatch is on a locked layer): the call reverts itself.
    ASSERT_TRUE(db.begin_transaction());
    ASSERT_FALSE(db.solve_constraints());
    ASSERT_TRUE(db.last_error() != KernelError::None);
    ASSERT_EQ(db.transaction_delta_count(), std::size_t{0});
    ASSERT_TRUE(db.commit_transaction());
    const std::size_t depth = db.undo_depth();
    ASSERT_FALSE(db.solve_constraints());
    ASSERT_EQ(db.undo_depth(), depth);
    ASSERT_TRUE(serialize_database(db) == before);
    return true;
}
