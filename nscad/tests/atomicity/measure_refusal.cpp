// NSCAD 2D CAD Kernel - a refused single-dimension write changes nothing
//
// measure_segment, measure_points, measure_diameter, measure_ordinate and the
// two-point measure_stacked_tiers wrote the dimension style before add_entity
// ran its entity-limit and id-space checks. A refused call then returned 0
// but left the style behind: inside a transaction as a DimStyleTable delta,
// outside one with no way to undo it. Every check now runs before the first
// write, so each refusal leaves the serialized document (entities and all
// tables), the next id and the transaction deltas exactly as they were.
#include "test_framework.h"
#include "kernel.h"
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <string>

using namespace nscad::kernel;

namespace {

enum class Op { Segment, Points, Diameter, Ordinate, StackedTwoPoints };

// The id of the one dimension the call adds, or 0.
std::uint64_t run(CadDatabase& db, Op op, const DimStyle& s) {
    switch (op) {
    case Op::Segment: return Dimension::measure_segment(db, {0.0, 0.0}, {10.0, 0.0}, 1.0, s);
    case Op::Points: return Dimension::measure_points(db, {0.0, 0.0}, {10.0, 0.0}, {5.0, 1.0}, s);
    case Op::Diameter: return Dimension::measure_diameter(db, {-5.0, 0.0}, {5.0, 0.0}, s);
    case Op::Ordinate:
        return Dimension::measure_ordinate(db, {0.0, 0.0}, {4.0, 3.0}, {4.0, 8.0}, OrdinateAxis::X, s);
    case Op::StackedTwoPoints: {
        const auto ids = Dimension::measure_stacked_tiers(db, {0.0, 0.0}, {10.0, 0.0}, {}, 1.0, s);
        return ids.size() == 1 ? ids.front() : 0;
    }
    }
    return 0;
}

DimStyle new_style() {
    DimStyle s;
    s.name = "FIXP1";
    s.text_height = 7.0;
    return s;
}

// The entity limit refuses the dimension; nothing else may change.
bool refused_unchanged(Op op) {
    for (const bool in_txn : {false, true}) {
        CadDatabase db;
        ASSERT_TRUE(db.add_line({0.0, 5.0}, {10.0, 5.0}) != 0);
        db.set_entity_limit(db.size());
        if (in_txn) ASSERT_TRUE(db.begin_transaction());
        const std::string doc = db.serialize();
        const std::size_t deltas = db.transaction_delta_count();
        const double standard_height = db.get_dim_style("STANDARD")->text_height;

        ASSERT_EQ(run(db, op, new_style()), 0u);
        ASSERT_EQ(db.last_error(), KernelError::EntityLimitExceeded);
        ASSERT_FALSE(db.has_dim_style("FIXP1"));
        ASSERT_EQ(db.transaction_delta_count(), deltas);
        ASSERT_TRUE(db.serialize() == doc);

        // STANDARD with other values. That conflicts with the stored
        // STANDARD, and the style checks run before the entity limit, so the
        // first failing check is the conflict. Nothing changes either way.
        DimStyle standard = new_style();
        standard.name = "STANDARD";
        ASSERT_EQ(run(db, op, standard), 0u);
        ASSERT_EQ(db.last_error(), KernelError::DimStyleConflict);
        ASSERT_NEAR(db.get_dim_style("STANDARD")->text_height, standard_height, 1e-12);
        ASSERT_EQ(db.transaction_delta_count(), deltas);
        ASSERT_TRUE(db.serialize() == doc);
        if (in_txn) ASSERT_TRUE(db.commit_transaction());
    }
    return true;
}

} // namespace

TEST_CASE(Segment_EntityLimit_Unchanged) { return refused_unchanged(Op::Segment); }
TEST_CASE(Points_EntityLimit_Unchanged) { return refused_unchanged(Op::Points); }
TEST_CASE(Diameter_EntityLimit_Unchanged) { return refused_unchanged(Op::Diameter); }
TEST_CASE(Ordinate_EntityLimit_Unchanged) { return refused_unchanged(Op::Ordinate); }
TEST_CASE(StackedTwoPoints_EntityLimit_Unchanged) {
    return refused_unchanged(Op::StackedTwoPoints);
}

// Success is unchanged: a limit that fits exactly is accepted, the id is the
// old next id, the style is added, and inside a transaction there is one
// DimStyleTable delta plus one Add delta, both undone by a rollback.
TEST_CASE(Success_StyleAndEntity_TwoDeltas) {
    for (const Op op : {Op::Segment, Op::Points, Op::Diameter, Op::Ordinate, Op::StackedTwoPoints}) {
        CadDatabase db;
        db.set_entity_limit(db.size() + 1);
        ASSERT_TRUE(db.begin_transaction());
        const std::size_t deltas = db.transaction_delta_count();
        const std::uint64_t id = run(db, op, new_style());
        ASSERT_TRUE(id != 0);
        ASSERT_TRUE(db.get_entity(id) != nullptr);
        ASSERT_EQ(db.last_error(), KernelError::None);
        ASSERT_TRUE(db.has_dim_style("FIXP1"));
        ASSERT_EQ(db.transaction_delta_count(), deltas + 2);
        ASSERT_TRUE(db.rollback_transaction());
        ASSERT_FALSE(db.has_dim_style("FIXP1"));
        ASSERT_EQ(db.size(), 0u);
    }
    return true;
}
