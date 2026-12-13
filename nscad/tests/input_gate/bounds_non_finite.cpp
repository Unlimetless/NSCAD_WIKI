// Bounds2D(p1, p2) must not build a non-empty box from
// non-finite points. A NaN box would intersect EVERY box (all NaN
// comparisons are false), so every spatial query would return every entity.
// The constructor now follows the same rule as expand(): non-finite -> empty.
#include "test_framework.h"
#include "kernel.h"
#include <limits>
#include <vector>

using namespace nscad::kernel;

namespace {
const double NaN = std::numeric_limits<double>::quiet_NaN();
const double Inf = std::numeric_limits<double>::infinity();
} // namespace

TEST_CASE(Bounds_NaNCorner_IsEmpty) {
    ASSERT_TRUE(Bounds2D({NaN, 0.0}, {1.0, 1.0}).is_empty());
    ASSERT_TRUE(Bounds2D({0.0, 0.0}, {Inf, 1.0}).is_empty());
    ASSERT_FALSE(Bounds2D({0.0, 0.0}, {1.0, 1.0}).is_empty());

    // A finite box keeps its measurable extent.
    const Bounds2D finite_box({0.0, 0.0}, {2.0, 4.0});
    ASSERT_NEAR(finite_box.width(), 2.0, 1e-12);
    ASSERT_NEAR(finite_box.height(), 4.0, 1e-12);

    return true;
}

TEST_CASE(Bounds_NaNBox_IntersectsNothing) {
    const Bounds2D nan_box({NaN, NaN}, {NaN, NaN});
    const Bounds2D normal_box({0.0, 0.0}, {1.0, 1.0});

    ASSERT_TRUE(nan_box.is_empty());
    ASSERT_FALSE(nan_box.intersects(normal_box));
    ASSERT_FALSE(normal_box.intersects(nan_box));

    return true;
}

TEST_CASE(Query_NaN_ReturnsNothing) {
    CadDatabase db;
    db.add_line({0.0, 0.0}, {10.0, 0.0});
    db.add_line({0.0, 5.0}, {10.0, 5.0});
    ASSERT_EQ(db.size(), std::size_t{2});

    const Bounds2D nan_box({NaN, NaN}, {NaN, NaN});

    ASSERT_TRUE(db.query_crossing(nan_box).empty());
    ASSERT_TRUE(db.query_point({NaN, NaN}, 1.0).empty());
    ASSERT_TRUE(db.query_window(nan_box).empty());
    ASSERT_TRUE(db.query_crossing(Bounds2D({0.0, 0.0}, {Inf, Inf})).empty());

    return true;
}

TEST_CASE(Query_Finite_Unchanged) {
    CadDatabase db;
    db.add_line({0.0, 0.0}, {10.0, 0.0});
    db.add_line({0.0, 5.0}, {10.0, 5.0});
    ASSERT_EQ(db.size(), std::size_t{2});

    ASSERT_EQ(db.query_crossing(Bounds2D({-1.0, -1.0}, {11.0, 1.0})).size(), std::size_t{1});
    ASSERT_EQ(db.query_window(Bounds2D({-1.0, -1.0}, {11.0, 6.0})).size(), std::size_t{2});
    ASSERT_EQ(db.query_point({5.0, 5.0}, 0.1).size(), std::size_t{1});

    return true;
}

// ACT-GEOMETRY-018. Public-field NaN is the state expand(Bounds) must not copy.
TEST_CASE(Bounds_ExpandNaNBoxIntersectsNothing) {
    const Bounds2D unit({0.0, 0.0}, {1.0, 1.0});
    const Bounds2D far({1e8, 1e8}, {1e8, 1e8});

    Bounds2D poison;
    poison.empty = false;
    poison.min_pt = {NaN, NaN};
    poison.max_pt = {NaN, NaN};
    ASSERT_FALSE(poison.intersects(unit));
    ASSERT_FALSE(unit.intersects(poison));
    ASSERT_FALSE(poison.intersects(far));
    ASSERT_FALSE(far.intersects(poison));
    ASSERT_FALSE(poison.contains(poison));

    Bounds2D acc;
    acc.expand(poison);
    ASSERT_TRUE(acc.is_empty());

    Bounds2D kept({0.0, 0.0}, {2.0, 3.0});
    kept.expand(poison);
    ASSERT_FALSE(kept.is_empty());
    ASSERT_NEAR(kept.min_pt.x, 0.0, 0.0);
    ASSERT_NEAR(kept.min_pt.y, 0.0, 0.0);
    ASSERT_NEAR(kept.max_pt.x, 2.0, 0.0);
    ASSERT_NEAR(kept.max_pt.y, 3.0, 0.0);

    Bounds2D one_nan;
    one_nan.empty = false;
    one_nan.min_pt = {0.0, 0.0};
    one_nan.max_pt = {NaN, 1.0};
    ASSERT_FALSE(one_nan.intersects(unit));
    ASSERT_FALSE(one_nan.contains(one_nan));
    Bounds2D one_acc;
    one_acc.expand(one_nan);
    ASSERT_TRUE(one_acc.is_empty());

    Bounds2D wide;
    wide.empty = false;
    wide.min_pt = {-Inf, -Inf};
    wide.max_pt = {Inf, Inf};
    ASSERT_FALSE(wide.intersects(unit));
    ASSERT_FALSE(wide.contains(wide));

    Bounds2D box({0.0, 0.0}, {1.0, 1.0});
    box.expand(Bounds2D({2.0, -1.0}, {4.0, 3.0}));
    ASSERT_NEAR(box.min_pt.x, 0.0, 0.0);
    ASSERT_NEAR(box.min_pt.y, -1.0, 0.0);
    ASSERT_NEAR(box.max_pt.x, 4.0, 0.0);
    ASSERT_NEAR(box.max_pt.y, 3.0, 0.0);
    ASSERT_TRUE(box.intersects(unit));
    ASSERT_TRUE(box.contains(unit));
    return true;
}
