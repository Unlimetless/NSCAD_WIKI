// NSCAD 2D CAD Kernel - intersection snap pair cap (R5a).
//
// SnapEngine::snap used to test every unordered pair of candidates whose
// conservative box contains the cursor. policy::MAX_SNAP_PAIR_TESTS now
// stops that loop before the next test would pass the cap. The near list
// is ordered by squared distance from the cursor to that box, then by
// ascending entity id, so the cut does not follow span or query order.
#include "test_framework.h"
#include "kernel.h"

#include <bit>
#include <cstddef>
#include <cstdint>
#include <vector>

using namespace nscad::kernel;

namespace {

CadEntity make_line(uint64_t id, Point2D a, Point2D b) {
    CadEntity e;
    e.id = id;
    e.become(EntityType::Line);
    e.start_pt() = a;
    e.end_pt() = b;
    return e;
}

bool same_bits(double a, double b) {
    return std::bit_cast<std::uint64_t>(a) == std::bit_cast<std::uint64_t>(b);
}

// Bit-identical SnapResult, including the cap fields.
bool identical(const SnapResult& a, const SnapResult& b) {
    return a.snapped == b.snapped &&
           a.truncated == b.truncated &&
           a.mode == b.mode &&
           a.entity_id == b.entity_id &&
           a.pair_tests == b.pair_tests &&
           a.error == b.error &&
           a.point.exact_equal(b.point) &&
           same_bits(a.distance, b.distance);
}

// Same hit, ignoring how many pair tests produced it.
bool same_hit(const SnapResult& a, const SnapResult& b) {
    return a.snapped == b.snapped &&
           a.truncated == b.truncated &&
           a.mode == b.mode &&
           a.entity_id == b.entity_id &&
           a.error == b.error &&
           a.point.exact_equal(b.point) &&
           same_bits(a.distance, b.distance);
}

std::uint64_t full_pair_count(std::size_t n) {
    return static_cast<std::uint64_t>(n) * static_cast<std::uint64_t>(n - 1) / std::uint64_t{2};
}

// per_axis lines each way, on the integer coordinates 0 .. per_axis-1.
// The two lines through the origin are appended last, higher id first, so
// a span-order pair loop would meet their crossing as its last pair and
// would report the higher id.
struct CrossingGrid {
    std::vector<CadEntity> lines;
    uint64_t horizontal_id{0};
    uint64_t vertical_id{0};
};

CrossingGrid make_crossing_grid(int per_axis, double extent) {
    CrossingGrid grid;
    grid.lines.reserve(static_cast<std::size_t>(per_axis) * std::size_t{2});
    for (int i = 1; i < per_axis; ++i) {
        const double c = static_cast<double>(i);
        grid.lines.push_back(make_line(
            static_cast<uint64_t>(10000 + i),
            Point2D{-extent, c}, Point2D{extent, c}));
    }
    for (int i = 1; i < per_axis; ++i) {
        const double c = static_cast<double>(i);
        grid.lines.push_back(make_line(
            static_cast<uint64_t>(20000 + i),
            Point2D{c, -extent}, Point2D{c, extent}));
    }
    grid.vertical_id = uint64_t{20000};
    grid.horizontal_id = uint64_t{10000};
    grid.lines.push_back(make_line(
        grid.vertical_id, Point2D{0.0, -extent}, Point2D{0.0, extent}));
    grid.lines.push_back(make_line(
        grid.horizontal_id, Point2D{-extent, 0.0}, Point2D{extent, 0.0}));
    return grid;
}

// count horizontal lines, y = 1 .. count-1, then y = 0 last.
std::vector<CadEntity> make_parallel_lines(int count, double extent, uint64_t& origin_id) {
    std::vector<CadEntity> lines;
    lines.reserve(static_cast<std::size_t>(count));
    for (int i = 1; i < count; ++i) {
        const double y = static_cast<double>(i);
        lines.push_back(make_line(
            static_cast<uint64_t>(30000 + i),
            Point2D{-extent, y}, Point2D{extent, y}));
    }
    origin_id = uint64_t{30000};
    lines.push_back(make_line(
        origin_id, Point2D{-extent, 0.0}, Point2D{extent, 0.0}));
    return lines;
}

std::vector<std::size_t> identity_order(std::size_t n) {
    std::vector<std::size_t> order(n);
    for (std::size_t i = 0; i < n; ++i) {
        order[i] = i;
    }
    return order;
}

std::vector<std::size_t> reversed_order(std::size_t n) {
    std::vector<std::size_t> order(n);
    for (std::size_t i = 0; i < n; ++i) {
        order[i] = n - 1 - i;
    }
    return order;
}

// Fixed LCG Fisher-Yates. The same n always yields the same permutation.
std::vector<std::size_t> shuffled_order(std::size_t n) {
    std::vector<std::size_t> order = identity_order(n);
    std::uint32_t state = 0xA5A5u;
    for (std::size_t i = n; i > 1; --i) {
        state = state * 1664525u + 1013904223u;
        const auto span = static_cast<std::uint32_t>(i);
        const std::size_t j = static_cast<std::size_t>(state % span);
        const std::size_t tmp = order[i - 1];
        order[i - 1] = order[j];
        order[j] = tmp;
    }
    return order;
}

SnapResult snap_order(const SnapEngine& engine, const Point2D& cursor,
                      const std::vector<CadEntity>& lines,
                      const std::vector<std::size_t>& order) {
    std::vector<const CadEntity*> span;
    span.reserve(order.size());
    for (std::size_t index : order) {
        span.push_back(&lines[index]);
    }
    return engine.snap(cursor, span);
}

bool add_in_order(CadDatabase& db, const std::vector<CadEntity>& lines,
                  const std::vector<std::size_t>& order) {
    for (std::size_t index : order) {
        if (db.add_entity(lines[index]) == 0) {
            return false;
        }
    }
    return db.size() == lines.size();
}

} // namespace

// (a) Below the cap every pair still runs, truncated stays false, and the
//     hit matches the two crossing lines (including when that pair is given
//     higher-id first). The historical two-line span is unchanged.
TEST_CASE(SnapPairCap_BelowCapMatchesFullScan) {
    const CadEntity l1 = make_line(10, Point2D{0.0, 5.0}, Point2D{10.0, 5.0});
    const CadEntity l2 = make_line(20, Point2D{5.0, 0.0}, Point2D{5.0, 10.0});
    const Point2D historical{5.0, 5.0};
    SnapEngine historical_engine(SNAP_INTERSECTION, 2.0);

    const CadEntity* forward[] = {&l1, &l2};
    const CadEntity* backward[] = {&l2, &l1};
    const SnapResult forward_res = historical_engine.snap(historical, forward);
    const SnapResult backward_res = historical_engine.snap(historical, backward);

    ASSERT_TRUE(forward_res.snapped);
    ASSERT_TRUE(forward_res.mode == SnapMode::Intersection);
    ASSERT_EQ(forward_res.entity_id, uint64_t{10});
    ASSERT_TRUE(forward_res.point.exact_equal(Point2D{5.0, 5.0}));
    ASSERT_NEAR(forward_res.distance, 0.0, 1e-12);
    ASSERT_FALSE(forward_res.truncated);
    ASSERT_EQ(forward_res.pair_tests, std::size_t{1});
    ASSERT_EQ(forward_res.error, KernelError::None);
    ASSERT_TRUE(identical(forward_res, backward_res));

    constexpr int per_axis = 20;
    constexpr double extent = 1024.0;
    const CrossingGrid grid = make_crossing_grid(per_axis, extent);
    const std::size_t n = grid.lines.size();
    const std::uint64_t pairs = full_pair_count(n);
    ASSERT_EQ(n, std::size_t{40});
    ASSERT_TRUE(pairs <= static_cast<std::uint64_t>(policy::MAX_SNAP_PAIR_TESTS));

    const Point2D cursor{0.0, 0.0};
    SnapEngine engine(SNAP_INTERSECTION, 100.0);
    const SnapResult res = snap_order(engine, cursor, grid.lines, identity_order(n));

    const CadEntity vertical = make_line(
        grid.vertical_id, Point2D{0.0, -extent}, Point2D{0.0, extent});
    const CadEntity horizontal = make_line(
        grid.horizontal_id, Point2D{-extent, 0.0}, Point2D{extent, 0.0});
    const CadEntity* higher_id_first[] = {&vertical, &horizontal};
    const SnapResult pair = engine.snap(cursor, higher_id_first);

    ASSERT_TRUE(res.snapped);
    ASSERT_TRUE(res.mode == SnapMode::Intersection);
    ASSERT_EQ(res.entity_id, grid.horizontal_id);
    ASSERT_TRUE(res.point.exact_equal(Point2D{0.0, 0.0}));
    ASSERT_NEAR(res.distance, 0.0, 1e-12);
    ASSERT_FALSE(res.truncated);
    ASSERT_EQ(res.error, KernelError::None);
    ASSERT_EQ(res.pair_tests, static_cast<std::size_t>(pairs));
    ASSERT_EQ(pair.pair_tests, std::size_t{1});
    ASSERT_FALSE(pair.truncated);
    ASSERT_TRUE(same_hit(res, pair));
    return true;
}

// (b) Above the cap the loop stops, error stays None, and the cursor still
//     snaps to the crossing of the two lines that pass through it. Those
//     two lines are last in the span, so only the distance order reaches
//     them before the cap.
TEST_CASE(SnapPairCap_AboveCapSnapsToNearestCrossing) {
    constexpr int per_axis = 708;
    constexpr double extent = 1024.0;
    const CrossingGrid grid = make_crossing_grid(per_axis, extent);
    const std::size_t n = grid.lines.size();
    const std::uint64_t pairs = full_pair_count(n);
    ASSERT_EQ(n, std::size_t{1416});
    ASSERT_TRUE(pairs > static_cast<std::uint64_t>(policy::MAX_SNAP_PAIR_TESTS));

    const Point2D cursor{0.0, 0.0};
    SnapEngine engine(SNAP_INTERSECTION, 2000.0);
    const SnapResult res = snap_order(engine, cursor, grid.lines, identity_order(n));

    ASSERT_TRUE(res.snapped);
    ASSERT_TRUE(res.mode == SnapMode::Intersection);
    ASSERT_EQ(res.entity_id, grid.horizontal_id);
    ASSERT_TRUE(res.point.exact_equal(Point2D{0.0, 0.0}));
    ASSERT_NEAR(res.distance, 0.0, 1e-12);
    ASSERT_TRUE(res.truncated);
    ASSERT_EQ(res.error, KernelError::None);
    ASSERT_EQ(res.pair_tests, policy::MAX_SNAP_PAIR_TESTS);
    return true;
}

// (c) Reversed span, shuffled span, and two database insertion orders of
//     the same entities are bit-identical, including above the cap.
TEST_CASE(SnapPairCap_OrderIndependent) {
    constexpr int per_axis = 708;
    constexpr double extent = 1024.0;
    const CrossingGrid grid = make_crossing_grid(per_axis, extent);
    const std::size_t n = grid.lines.size();
    const Point2D cursor{0.0, 0.0};
    SnapEngine engine(SNAP_INTERSECTION, 2000.0);

    const std::vector<std::size_t> forward = identity_order(n);
    const std::vector<std::size_t> reversed = reversed_order(n);
    const std::vector<std::size_t> shuffled = shuffled_order(n);
    bool shuffled_differs = false;
    bool shuffled_not_reversed = false;
    for (std::size_t i = 0; i < n; ++i) {
        if (shuffled[i] != forward[i]) shuffled_differs = true;
        if (shuffled[i] != reversed[i]) shuffled_not_reversed = true;
    }
    ASSERT_TRUE(shuffled_differs);
    ASSERT_TRUE(shuffled_not_reversed);

    const SnapResult span_forward = snap_order(engine, cursor, grid.lines, forward);
    const SnapResult span_reversed = snap_order(engine, cursor, grid.lines, reversed);
    const SnapResult span_shuffled = snap_order(engine, cursor, grid.lines, shuffled);

    ASSERT_TRUE(span_forward.truncated);
    ASSERT_EQ(span_forward.pair_tests, policy::MAX_SNAP_PAIR_TESTS);
    ASSERT_EQ(span_forward.error, KernelError::None);
    ASSERT_TRUE(identical(span_forward, span_reversed));
    ASSERT_TRUE(identical(span_forward, span_shuffled));

    CadDatabase inserted_forward;
    CadDatabase inserted_reversed;
    ASSERT_TRUE(add_in_order(inserted_forward, grid.lines, forward));
    ASSERT_TRUE(add_in_order(inserted_reversed, grid.lines, reversed));
    const SnapResult db_forward = engine.snap(cursor, inserted_forward);
    const SnapResult db_reversed = engine.snap(cursor, inserted_reversed);
    ASSERT_TRUE(identical(span_forward, db_forward));
    ASSERT_TRUE(identical(span_forward, db_reversed));
    return true;
}

// (d) Parallel lines do not intersect. Above the cap the call still
//     finishes, reports the cut, and snaps by the non-intersection mode.
//     No timing assertion: returning is the bound.
TEST_CASE(SnapPairCap_ParallelLinesAboveCap) {
    constexpr int count = 1416;
    constexpr double extent = 8192.0;
    uint64_t origin_id = 0;
    const std::vector<CadEntity> lines = make_parallel_lines(count, extent, origin_id);
    const std::size_t n = lines.size();
    const std::uint64_t pairs = full_pair_count(n);
    ASSERT_EQ(n, std::size_t{1416});
    ASSERT_TRUE(pairs > static_cast<std::uint64_t>(policy::MAX_SNAP_PAIR_TESTS));

    const Point2D cursor{3.0, 0.25};
    SnapEngine engine(SNAP_NEAREST | SNAP_INTERSECTION, 4096.0);
    const SnapResult res = snap_order(engine, cursor, lines, identity_order(n));

    ASSERT_TRUE(res.snapped);
    ASSERT_TRUE(res.mode == SnapMode::Nearest);
    ASSERT_EQ(res.entity_id, origin_id);
    ASSERT_TRUE(res.point.exact_equal(Point2D{3.0, 0.0}));
    ASSERT_NEAR(res.distance, 0.25, 1e-12);
    ASSERT_TRUE(res.truncated);
    ASSERT_EQ(res.error, KernelError::None);
    ASSERT_EQ(res.pair_tests, policy::MAX_SNAP_PAIR_TESTS);
    return true;
}
