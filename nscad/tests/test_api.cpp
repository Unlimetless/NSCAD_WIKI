// PHASE C - API coverage tests (deletion / formatting / tolerance /
// resolve budget / dimension semantics). These are regression tests for the
// safety + helper APIs added in v0.3.x - none of them are audit-grade
// defects, but they pin the documented contract.
#include "test_framework.h"
#include "test_helpers.h"
#include "kernel.h"
#include <cmath>

using namespace nscad::kernel;
using nscad_test_helpers::make_line_block;
using nscad_test_helpers::add_bomb_blocks;

TEST_CASE(API_RemoveEntityO1SwapWithTail) {
    CadDatabase db;
    const uint64_t a = db.add_line({0.0, 0.0}, {1.0, 0.0});
    const uint64_t b = db.add_line({2.0, 0.0}, {3.0, 0.0});
    const uint64_t c = db.add_line({4.0, 0.0}, {5.0, 0.0});
    ASSERT_EQ(db.size(), std::size_t{3});

    // Remove the middle one - tail (id=c) must take its slot; id=c stays valid.
    ASSERT_TRUE(db.remove_entity(b));
    ASSERT_EQ(db.size(), std::size_t{2});
    ASSERT_TRUE(db.get_entity(b) == nullptr);
    ASSERT_TRUE(db.get_entity(a) != nullptr);
    ASSERT_TRUE(db.get_entity(c) != nullptr);

    // Bounds must reflect the new state.
    const Bounds2D bb = db.bounds();
    ASSERT_NEAR(bb.min_pt.x, 0.0, 1e-9);
    ASSERT_NEAR(bb.max_pt.x, 5.0, 1e-9);

    // Ids are NEVER reused - new entities get fresh, larger ids.
    const uint64_t d = db.add_line({6.0, 0.0}, {7.0, 0.0});
    ASSERT_TRUE(d > c);

    // Removing an unknown id is rejected.
    ASSERT_FALSE(db.remove_entity(9999));
    ASSERT_TRUE(db.last_error() == KernelError::UnknownEntity);
    return true;
}

TEST_CASE(API_RemoveBlockRefusesWhenInUse) {
    CadDatabase db;
    ASSERT_TRUE(db.add_block(make_line_block("OPEN")));
    const uint64_t id = db.add_insert("OPEN", {0.0, 0.0});
    ASSERT_TRUE(id != 0);

    ASSERT_FALSE(db.remove_block("OPEN"));           // still referenced
    ASSERT_TRUE(db.last_error() == KernelError::BlockInUse);

    ASSERT_TRUE(db.remove_entity(id));
    ASSERT_TRUE(db.remove_block("OPEN"));            // free now
    ASSERT_TRUE(db.last_error() == KernelError::None);

    ASSERT_FALSE(db.remove_block("OPEN"));           // already gone
    ASSERT_TRUE(db.last_error() == KernelError::UnknownBlock);
    return true;
}

TEST_CASE(API_FormatLengthReuse) {
    // Exposed for bridges/exporters - must match the engine's formatter.
    ASSERT_EQ(Dimension::format_length(20.0, 2, " m"), "20.00 m");
    ASSERT_EQ(Dimension::format_length(20.0, 9, " m"), "20.000000 m");
    ASSERT_EQ(Dimension::format_length(20.0, 0, " m"), "20 m");
    ASSERT_EQ(Dimension::format_length(1.5e8, 1, " m"), "150000000.0 m");   // no overflow
    // output is sized exactly, never truncated
    {
        const std::string big = Dimension::format_length(1e300, 6, " m");
        ASSERT_EQ(big.size(), static_cast<std::size_t>(310));
        ASSERT_EQ(big.substr(big.size() - 2), std::string(" m"));
        const std::string long_suffix(200, 'x');
        ASSERT_EQ(Dimension::format_length(1.0, 1, long_suffix), "1.0" + long_suffix);
    }
    return true;
}

TEST_CASE(API_BoundsToleranceUsesGeometric) {
    // Audit C-8: containment must use 1 um tolerance, not raw 1e-9 epsilon.
    Bounds2D a(Point2D{0.0, 0.0}, Point2D{10.0, 10.0});
    ASSERT_TRUE(a.contains(Point2D{10.0 + 5e-7, 5e-7}));   // 1 um inside
    ASSERT_FALSE(a.contains(Point2D{10.0 + 5e-4, 0.0}));   // 0.5 mm outside
    Bounds2D b(Point2D{0.0, 0.0}, Point2D{10.0, 10.0});
    Bounds2D c(Point2D{10.0 + 5e-7, 0.0}, Point2D{15.0, 5.0});
    ASSERT_TRUE(a.intersects(c));
    return true;
}

TEST_CASE(API_ResolveBudgetExposedViaClearError) {
    CadDatabase db;
    db.set_resolve_budget(5);
    ASSERT_TRUE(add_bomb_blocks(db, "Z", 3));
    const uint64_t id = db.add_insert("Z", {0.0, 0.0});
    bool truncated = false;
    const auto parts = db.explode_insert(*db.get_entity(id), 16, &truncated);
    ASSERT_TRUE(truncated);
    ASSERT_TRUE(parts.size() <= 5);
    ASSERT_TRUE(db.last_error() == KernelError::ResolveBudgetExceeded);
    return true;
}

TEST_CASE(API_DimensionSemanticsDocumentedAndConsistent) {
    // The same field (dim_p1/dim_p2) carries the WITNESS POINTS for entities
    // created by add_dimension and the DIM LINE endpoints for measure_*
    // creations. This test pins the documented contract (C-7).
    CadDatabase db;
    const uint64_t wid = db.add_dimension({2.0, 2.0}, {12.0, 2.0}, {7.0, 8.0});
    const auto* w = db.get_entity(wid);
    ASSERT_TRUE(w->dim_p1().nearly_equals(Point2D{2.0, 2.0}));
    ASSERT_TRUE(w->dim_p2().nearly_equals(Point2D{12.0, 2.0}));

    const uint64_t mid = Dimension::measure_segment(db, {2.0, 2.0}, {12.0, 2.0}, 1.0);
    const auto* m = db.get_entity(mid);
    ASSERT_TRUE(m->dim_p1().nearly_equals(Point2D{2.0, 3.0}));    // dim line @ offset 1
    ASSERT_TRUE(m->dim_p2().nearly_equals(Point2D{12.0, 3.0}));
    return true;
}
