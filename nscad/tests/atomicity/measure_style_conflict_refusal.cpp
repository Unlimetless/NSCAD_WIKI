// NSCAD 2D CAD Kernel - a measure call never overwrites a stored dimension style
//
// A dimension means its geometry together with the style it names, and
// explode() takes the gap, extension and tick sizes from that style. Every
// successful measure_* call used to write its style over a stored one of the
// same name, a default argument included, which changed every older
// dimension that names it. Now the named style is added when absent, nothing
// is written when every stored field is equal, and the call is refused with
// DimStyleConflict when any field differs. A refusal changes nothing.
#include "test_framework.h"
#include "kernel.h"
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <string>
#include <vector>

using namespace nscad::kernel;

namespace {

enum class Op { Segment, Points, Diameter, Ordinate, Chain, Stacked };

// The number of dimensions the call adds (0 on refusal).
std::size_t run(CadDatabase& db, Op op, const DimStyle& s) {
    const std::vector<Point2D> pts = {{0.0, 0.0}, {10.0, 0.0}, {20.0, 0.0}};
    const std::vector<Point2D> mid = {{10.0, 0.0}};
    switch (op) {
    case Op::Segment: return Dimension::measure_segment(db, {0.0, 0.0}, {10.0, 0.0}, 1.0, s) != 0;
    case Op::Points: return Dimension::measure_points(db, {0.0, 0.0}, {10.0, 0.0}, {5.0, 1.0}, s) != 0;
    case Op::Diameter: return Dimension::measure_diameter(db, {-5.0, 0.0}, {5.0, 0.0}, s) != 0;
    case Op::Ordinate:
        return Dimension::measure_ordinate(db, {0.0, 0.0}, {4.0, 3.0}, {4.0, 8.0}, OrdinateAxis::X, s) != 0;
    case Op::Chain: return Dimension::measure_chain(db, pts, 1.0, s).size();
    case Op::Stacked:
        return Dimension::measure_stacked_tiers(db, {0.0, 0.0}, {20.0, 0.0}, mid, 1.0, s).size();
    }
    return 0;
}

constexpr Op kOps[] = {Op::Segment, Op::Points, Op::Diameter, Op::Ordinate, Op::Chain, Op::Stacked};

// A copy of the default style with field k (0 to 7) changed.
DimStyle changed_field(int k) {
    DimStyle s;
    switch (k) {
    case 0: s.text_height = 0.35; break;
    case 1: s.text_gap = 0.2; break;
    case 2: s.extension_offset = 0.2; break;
    case 3: s.extension_overshoot = 0.5; break;
    case 4: s.tick_size = 0.3; break;
    case 5: s.tier_spacing = 2.0; break;
    case 6: s.precision = 3; break;
    case 7: s.unit_suffix = " m"; break;
    }
    return s;
}

} // namespace

TEST_CASE(ErrorCode_Is45) {
    ASSERT_EQ(static_cast<int>(KernelError::DimStyleConflict), 45);
    ASSERT_TRUE(std::string(to_string(KernelError::DimStyleConflict)) != "Unknown");
    return true;
}

// The plan repro: a user STANDARD survives a measure call with the default
// argument, in every writer, with and without a transaction.
TEST_CASE(DefaultArgument_OnUserStandard_Refused) {
    for (const Op op : kOps) {
        for (const bool in_txn : {false, true}) {
            CadDatabase db;
            ASSERT_TRUE(db.add_dim_style(changed_field(0)));
            if (in_txn) ASSERT_TRUE(db.begin_transaction());
            const std::string doc = db.serialize();
            const std::size_t deltas = db.transaction_delta_count();
            ASSERT_EQ(run(db, op, DimStyle{}), 0u);
            ASSERT_EQ(db.last_error(), KernelError::DimStyleConflict);
            ASSERT_NEAR(db.get_dim_style("STANDARD")->text_height, 0.35, 1e-12);
            ASSERT_EQ(db.transaction_delta_count(), deltas);
            ASSERT_TRUE(db.serialize() == doc);
        }
    }
    return true;
}

// Each field on its own is enough for a conflict.
TEST_CASE(EveryField_Conflicts) {
    for (int k = 0; k < 8; ++k) {
        CadDatabase db;
        ASSERT_TRUE(db.add_layer(CadLayer{"A-DIM"}));
        const std::string doc = db.serialize();
        ASSERT_EQ(run(db, Op::Segment, changed_field(k)), 0u);
        ASSERT_EQ(db.last_error(), KernelError::DimStyleConflict);
        ASSERT_TRUE(db.serialize() == doc);
    }
    return true;
}

// Equal fields: the dimensions are added and the style table is not written
// (one Add delta per dimension, no DimStyleTable delta). The name matches
// without ASCII case and the stored name is not renamed; a stored gap of +0
// equals a requested -0.
TEST_CASE(EqualStyle_NoStyleDelta) {
    for (const Op op : kOps) {
        CadDatabase db;
        DimStyle s;
        s.text_gap = 0.0;
        ASSERT_TRUE(db.add_dim_style(s));
        ASSERT_TRUE(db.begin_transaction());
        s.name = "standard";
        s.text_gap = -0.0;
        const std::size_t n = run(db, op, s);
        ASSERT_TRUE(n > 0);
        ASSERT_EQ(db.last_error(), KernelError::None);
        ASSERT_EQ(db.transaction_delta_count(), n);
        ASSERT_EQ(db.dim_styles().size(), 1u);
        ASSERT_EQ(db.dim_styles()[0].name, "STANDARD");
        ASSERT_TRUE(db.commit_transaction());
    }
    return true;
}

// Absent: the style is added once, with one DimStyleTable delta.
TEST_CASE(AbsentStyle_Added) {
    for (const Op op : kOps) {
        CadDatabase db;
        ASSERT_TRUE(db.begin_transaction());
        DimStyle s = changed_field(0);
        s.name = "FIXP2";
        const std::size_t n = run(db, op, s);
        ASSERT_TRUE(n > 0);
        ASSERT_EQ(db.transaction_delta_count(), n + 1);
        ASSERT_NEAR(db.get_dim_style("FIXP2")->text_height, 0.35, 1e-12);
        ASSERT_NEAR(db.get_dim_style("STANDARD")->text_height, 0.6, 1e-12);
        ASSERT_TRUE(db.commit_transaction());
    }
    return true;
}
