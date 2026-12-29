// NSCAD 2D CAD Kernel - SpatialIndex Unit Tests
#include "test_framework.h"
#include "kernel.h"
#include <algorithm>

using namespace nscad::kernel;

TEST_CASE(SpatialIndex_InsertAndQueryPoint) {
    SpatialIndex index;
    ASSERT_TRUE(index.empty());
    ASSERT_EQ(index.size(), std::size_t{0});

    // Insert 3 boxes
    index.insert(1, Bounds2D(Point2D(0.0, 0.0), Point2D(10.0, 10.0)));
    index.insert(2, Bounds2D(Point2D(20.0, 20.0), Point2D(30.0, 30.0)));
    index.insert(3, Bounds2D(Point2D(40.0, 40.0), Point2D(50.0, 50.0)));

    ASSERT_EQ(index.size(), std::size_t{3});

    // Query inside box 1
    auto res1 = index.query_point(Point2D(5.0, 5.0), 0.0);
    ASSERT_EQ(res1.size(), std::size_t{1});
    ASSERT_EQ(res1[0], 1ULL);

    // Query in between with zero tolerance -> none
    auto res_none = index.query_point(Point2D(15.0, 15.0), 0.0);
    ASSERT_TRUE(res_none.empty());

    // Query in between with tolerance 6.0 -> reaches both box 1 and box 2
    auto res_tol = index.query_point(Point2D(15.0, 15.0), 6.0);
    ASSERT_EQ(res_tol.size(), std::size_t{2});
    return true;
}

TEST_CASE(SpatialIndex_QueryWindowStrictInside) {
    SpatialIndex index;
    // Box 1: [10, 20] x [10, 20]
    index.insert(1, Bounds2D(Point2D(10.0, 10.0), Point2D(20.0, 20.0)));
    // Box 2: [25, 35] x [25, 35]
    index.insert(2, Bounds2D(Point2D(25.0, 25.0), Point2D(35.0, 35.0)));

    // Window [5, 22] x [5, 22] strictly contains Box 1, but does not intersect Box 2
    auto res1 = index.query_window(Bounds2D(Point2D(5.0, 5.0), Point2D(22.0, 22.0)));
    ASSERT_EQ(res1.size(), std::size_t{1});
    ASSERT_EQ(res1[0], 1ULL);

    // Window [5, 15] x [5, 15] partially intersects Box 1 (crosses), but does NOT fully contain it
    auto res_partial = index.query_window(Bounds2D(Point2D(5.0, 5.0), Point2D(15.0, 15.0)));
    ASSERT_TRUE(res_partial.empty()); // strict window requires full enclosure
    return true;
}

TEST_CASE(SpatialIndex_QueryCrossingOverlap) {
    SpatialIndex index;
    index.insert(1, Bounds2D(Point2D(10.0, 10.0), Point2D(20.0, 20.0)));
    index.insert(2, Bounds2D(Point2D(30.0, 30.0), Point2D(40.0, 40.0)));

    // Crossing window [15, 35] x [15, 35] overlaps BOTH box 1 and box 2
    auto res = index.query_crossing(Bounds2D(Point2D(15.0, 15.0), Point2D(35.0, 35.0)));
    ASSERT_EQ(res.size(), std::size_t{2});

    // Crossing window outside all boxes
    auto res_out = index.query_crossing(Bounds2D(Point2D(100.0, 100.0), Point2D(110.0, 110.0)));
    ASSERT_TRUE(res_out.empty());
    return true;
}

TEST_CASE(SpatialIndex_RemoveInvalidatesResults) {
    SpatialIndex index;
    index.insert(10, Bounds2D(Point2D(0.0, 0.0), Point2D(5.0, 5.0)));
    index.insert(20, Bounds2D(Point2D(10.0, 10.0), Point2D(15.0, 15.0)));
    ASSERT_EQ(index.size(), std::size_t{2});

    ASSERT_TRUE(index.remove(10));
    ASSERT_EQ(index.size(), std::size_t{1});

    // 10 should no longer be found
    auto res = index.query_point(Point2D(2.0, 2.0));
    ASSERT_TRUE(res.empty());

    // 20 is still intact
    auto res2 = index.query_point(Point2D(12.0, 12.0));
    ASSERT_EQ(res2.size(), std::size_t{1});
    ASSERT_EQ(res2[0], 20ULL);

    // Removing non-existent returns false
    ASSERT_FALSE(index.remove(999));
    return true;
}

TEST_CASE(SpatialIndex_SplitAndRebalance) {
    SpatialIndex index;
    // Insert 50 entities on a grid to trigger multiple R-Tree splits (capacity=16)
    for (uint64_t i = 0; i < 50; ++i) {
        double x = static_cast<double>(i % 10) * 10.0;
        double y = static_cast<double>(i / 10) * 10.0;
        index.insert(i + 1, Bounds2D(Point2D(x, y), Point2D(x + 5.0, y + 5.0)));
    }

    ASSERT_EQ(index.size(), std::size_t{50});

    // Query encompassing the entire grid must return all 50 entities
    auto all_res = index.query_window(Bounds2D(Point2D(-5.0, -5.0), Point2D(120.0, 120.0)));
    ASSERT_EQ(all_res.size(), std::size_t{50});

    // Query point at cell (3, 2) -> (30, 20) corresponds to i = 23 -> id = 24
    auto single = index.query_point(Point2D(32.0, 22.0));
    ASSERT_EQ(single.size(), std::size_t{1});
    ASSERT_EQ(single[0], 24ULL);
    return true;
}

TEST_CASE(SpatialIndex_CadDatabaseIntegration) {
    CadDatabase db;
    uint64_t l1 = db.add_line(Point2D(0.0, 0.0), Point2D(10.0, 0.0));
    uint64_t l2 = db.add_line(Point2D(50.0, 50.0), Point2D(60.0, 50.0));
    uint64_t c1 = db.add_circle(Point2D(100.0, 100.0), 10.0);

    ASSERT_EQ(db.size(), std::size_t{3});

    // Point query near l1 with 1.0 tolerance
    auto q1 = db.query_point(Point2D(5.0, 0.5), 1.0);
    ASSERT_EQ(q1.size(), std::size_t{1});
    ASSERT_EQ(q1[0], l1);

    // Crossing window encompassing l1 and l2
    auto q_cross = db.query_crossing(Bounds2D(Point2D(-5.0, -5.0), Point2D(55.0, 55.0)));
    ASSERT_EQ(q_cross.size(), std::size_t{2});
    ASSERT_TRUE(q_cross[0] == l2 || q_cross[1] == l2);

    // Window selection strictly covering circle c1 ([90, 110] x [90, 110])
    auto q_win = db.query_window(Bounds2D(Point2D(85.0, 85.0), Point2D(115.0, 115.0)));
    ASSERT_EQ(q_win.size(), std::size_t{1});
    ASSERT_EQ(q_win[0], c1);

    // Delete l1 and verify query_point no longer returns it (lazy rebuild verification)
    ASSERT_TRUE(db.remove_entity(l1));
    auto q1_after = db.query_point(Point2D(5.0, 0.5), 1.0);
    ASSERT_TRUE(q1_after.empty());
    return true;
}

TEST_CASE(SpatialIndex_QueryPoint_RejectsInvalidTolerance) {
    SpatialIndex idx;
    ASSERT_TRUE(idx.insert(1, Bounds2D({0.0, 0.0}, {10.0, 10.0})));

    // Control: 0.0 tolerance finds an enclosing box.
    ASSERT_EQ(idx.query_point({5.0, 5.0}, 0.0).size(), std::size_t{1});

    // Non-finite or negative tolerance returns empty.
    const double qnan = std::numeric_limits<double>::quiet_NaN();
    const double inf = std::numeric_limits<double>::infinity();
    ASSERT_TRUE(idx.query_point({5.0, 5.0}, qnan).empty());
    ASSERT_TRUE(idx.query_point({5.0, 5.0}, -1.0).empty());
    ASSERT_TRUE(idx.query_point({5.0, 5.0}, inf).empty());
    ASSERT_TRUE(idx.query_point({5.0, 5.0}, -inf).empty());
    return true;
}
