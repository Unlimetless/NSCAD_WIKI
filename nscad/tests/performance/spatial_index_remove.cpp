// NSCAD 2D CAD Kernel - SpatialIndex removal tests
//
// fixes four defects in SpatialIndex:
//   1. remove() scanned the whole tree (O(N)) instead of descending along the
//      known bounds of the target entity (O(log N)).
//   2. There was no CondenseTree step, so an underfull node was left behind
//      and the fill level of the tree could degrade without notice.
//   3. Duplicate entity ids were accepted, so one id could appear twice in
//      the tree.
//   4. Empty bounding boxes were silently ignored instead of being rejected.
//
// These tests cannot compile or pass without the fix: insert() returns bool
// (it used to return void, so the rejection of empty bounds and of duplicate
// ids could not be observed), and check_invariants() is a new API that has no
// counterpart in the pre-fix code.
#include "test_framework.h"
#include "kernel.h"
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <map>
#include <vector>

using namespace nscad::kernel;

namespace {

// Deterministic grid of boxes so the tree shape is reproducible.
Bounds2D cell(double x, double y) {
    return Bounds2D(Point2D(x, y), Point2D(x + 10.0, y + 10.0));
}

// Deterministic linear congruential generator (no <random>, so the test
// output is reproducible on every platform).
uint64_t next_random(uint64_t& state) {
    state = state * 6364136223846793005ULL + 1442695040888963407ULL;
    return state >> 33;
}

// Random non-empty box with a deterministic shape.
Bounds2D random_box(uint64_t& state) {
    const double x = static_cast<double>(next_random(state) % 1000);
    const double y = static_cast<double>(next_random(state) % 1000);
    const double w = 1.0 + static_cast<double>(next_random(state) % 20);
    const double h = 1.0 + static_cast<double>(next_random(state) % 20);
    return Bounds2D(Point2D(x, y), Point2D(x + w, y + h));
}

} // namespace

// 1) Removing an unknown id fails and changes nothing.
TEST_CASE(SpatialRemove_UnknownIdKeepsIndex) {
    SpatialIndex index;
    ASSERT_TRUE(index.insert(1, cell(0.0, 0.0)));
    ASSERT_TRUE(index.insert(2, cell(100.0, 100.0)));

    ASSERT_FALSE(index.remove(999));
    ASSERT_EQ(index.size(), std::size_t{2});
    ASSERT_TRUE(index.check_invariants());

    const auto res = index.query_crossing(Bounds2D(Point2D(-5.0, -5.0), Point2D(200.0, 200.0)));
    ASSERT_EQ(res.size(), std::size_t{2});
    return true;
}

// 2) Removing a known id succeeds and the entry disappears from the queries.
TEST_CASE(SpatialRemove_KnownIdRemovesEntry) {
    SpatialIndex index;
    ASSERT_TRUE(index.insert(1, cell(0.0, 0.0)));
    ASSERT_TRUE(index.insert(2, cell(100.0, 100.0)));

    ASSERT_TRUE(index.remove(1));
    ASSERT_EQ(index.size(), std::size_t{1});
    ASSERT_TRUE(index.check_invariants());

    const auto res = index.query_point(Point2D(5.0, 5.0), 0.0);
    ASSERT_TRUE(res.empty());
    ASSERT_TRUE(index.remove(1) == false);
    ASSERT_EQ(index.size(), std::size_t{1});
    ASSERT_TRUE(index.check_invariants());
    return true;
}

// 3) A duplicate id is rejected and the index is left untouched.
TEST_CASE(SpatialRemove_DuplicateIdRejected) {
    SpatialIndex index;
    ASSERT_TRUE(index.insert(7, cell(0.0, 0.0)));
    const std::size_t size_before = index.size();

    ASSERT_FALSE(index.insert(7, cell(500.0, 500.0)));
    ASSERT_EQ(index.size(), size_before);
    ASSERT_TRUE(index.check_invariants());

    // The original bounds must still be the indexed ones.
    const auto res = index.query_point(Point2D(505.0, 505.0), 0.0);
    ASSERT_TRUE(res.empty());
    ASSERT_EQ(index.query_point(Point2D(5.0, 5.0), 0.0).size(), std::size_t{1});
    return true;
}

// 4) An empty box is rejected and the index is left untouched.
TEST_CASE(SpatialRemove_EmptyBoundsRejected) {
    SpatialIndex index;
    ASSERT_TRUE(index.insert(1, cell(0.0, 0.0)));
    const std::size_t size_before = index.size();

    ASSERT_FALSE(index.insert(2, Bounds2D()));
    ASSERT_EQ(index.size(), size_before);
    ASSERT_TRUE(index.check_invariants());
    return true;
}

// 5) Removing from a populated tree keeps the invariants and every survivor.
TEST_CASE(SpatialRemove_ManyEntriesKeepInvariants) {
    SpatialIndex index;
    constexpr int N = 60;
    for (int i = 0; i < N; ++i) {
        const double x = static_cast<double>(i % 10) * 50.0;
        const double y = static_cast<double>(i / 10) * 50.0;
        ASSERT_TRUE(index.insert(static_cast<uint64_t>(i + 1), cell(x, y)));
    }
    ASSERT_EQ(index.size(), static_cast<std::size_t>(N));
    ASSERT_TRUE(index.check_invariants());

    // Remove every third entry; the tree must condense and stay valid.
    for (int i = 0; i < N; i += 3) {
        ASSERT_TRUE(index.remove(static_cast<uint64_t>(i + 1)));
        ASSERT_TRUE(index.check_invariants());
    }

    const std::size_t expected = static_cast<std::size_t>(N) - static_cast<std::size_t>((N + 2) / 3);
    ASSERT_EQ(index.size(), expected);
    ASSERT_TRUE(index.check_invariants());

    // Every survivor is still reachable and every removed one is gone.
    for (int i = 0; i < N; ++i) {
        const double x = static_cast<double>(i % 10) * 50.0;
        const double y = static_cast<double>(i / 10) * 50.0;
        const auto res = index.query_point(Point2D(x + 5.0, y + 5.0), 0.0);
        if (i % 3 == 0) {
            ASSERT_TRUE(res.empty());
        } else {
            ASSERT_EQ(res.size(), std::size_t{1});
            ASSERT_EQ(res[0], static_cast<uint64_t>(i + 1));
        }
    }
    return true;
}

// 6) Removing every entry empties the index and leaves it consistent.
TEST_CASE(SpatialRemove_RemoveAllEmptiesIndex) {
    SpatialIndex index;
    constexpr int N = 25;
    for (int i = 0; i < N; ++i) {
        const double x = static_cast<double>(i % 5) * 40.0;
        const double y = static_cast<double>(i / 5) * 40.0;
        ASSERT_TRUE(index.insert(static_cast<uint64_t>(i + 1), cell(x, y)));
    }
    ASSERT_TRUE(index.check_invariants());

    for (int i = 0; i < N; ++i) {
        ASSERT_TRUE(index.remove(static_cast<uint64_t>(i + 1)));
        ASSERT_TRUE(index.check_invariants());
    }

    ASSERT_TRUE(index.empty());
    ASSERT_EQ(index.size(), std::size_t{0});
    ASSERT_TRUE(index.bounds().empty);
    ASSERT_TRUE(index.check_invariants());
    return true;
}

// 7) Bulk removal on a large tree: the survivors must stay reachable.
TEST_CASE(SpatialRemove_BulkLargeKeepsInvariants) {
    SpatialIndex index;
    constexpr int N = 5000;

    for (int i = 0; i < N; ++i) {
        const double x = static_cast<double>(i % 100) * 20.0;
        const double y = static_cast<double>(i / 100) * 20.0;
        ASSERT_TRUE(index.insert(static_cast<uint64_t>(i + 1), cell(x, y)));
    }
    ASSERT_EQ(index.size(), static_cast<std::size_t>(N));
    ASSERT_TRUE(index.check_invariants());

    // Remove all but the last hundred entries.
    for (int i = 1; i <= N - 100; ++i) {
        ASSERT_TRUE(index.remove(static_cast<uint64_t>(i)));
    }
    ASSERT_EQ(index.size(), std::size_t{100});
    ASSERT_TRUE(index.check_invariants());

    // The survivors must be exactly the ids 4901..5000.
    auto res = index.query_crossing(Bounds2D(Point2D(-1e6, -1e6), Point2D(1e6, 1e6)));
    std::sort(res.begin(), res.end());
    ASSERT_EQ(res.size(), std::size_t{100});
    for (std::size_t k = 0; k < res.size(); ++k) {
        ASSERT_EQ(res[k], static_cast<uint64_t>(4901 + k));
    }
    return true;
}

// 8) Random insert/remove sequence compared against a brute force mirror.
TEST_CASE(SpatialRemove_RandomOpsMatchBruteForce) {
    SpatialIndex index;
    std::map<uint64_t, Bounds2D> mirror;
    uint64_t state = 0x9E3779B97F4A7C15ULL;
    uint64_t next_id = 1;

    constexpr int STEPS = 20000;
    for (int step = 0; step < STEPS; ++step) {
        const uint64_t r = next_random(state);
        if (mirror.empty() || (r % 10) < 6) {
            const Bounds2D b = random_box(state);
            ASSERT_TRUE(index.insert(next_id, b));
            mirror.emplace(next_id, b);
            ++next_id;
        } else {
            // Pick the (r % size)-th entry of the mirror.
            auto it = mirror.begin();
            std::advance(it, static_cast<std::ptrdiff_t>(r % mirror.size()));
            const uint64_t id = it->first;
            ASSERT_TRUE(index.remove(id));
            mirror.erase(it);
        }

        if ((step % 1000) != 999) {
            continue;
        }

        ASSERT_TRUE(index.check_invariants());
        ASSERT_EQ(index.size(), mirror.size());

        // Compare the spatial queries against a brute force scan of the mirror.
        for (int q = 0; q < 5; ++q) {
            Bounds2D query = random_box(state);
            query.expand(random_box(state));

            std::vector<uint64_t> expect_crossing;
            std::vector<uint64_t> expect_window;
            for (const auto& entry : mirror) {
                if (entry.second.intersects(query)) {
                    expect_crossing.push_back(entry.first);
                }
                if (query.contains(entry.second)) {
                    expect_window.push_back(entry.first);
                }
            }

            auto crossing = index.query_crossing(query);
            std::sort(crossing.begin(), crossing.end());
            ASSERT_EQ(crossing.size(), expect_crossing.size());
            for (std::size_t k = 0; k < crossing.size(); ++k) {
                ASSERT_EQ(crossing[k], expect_crossing[k]);
            }

            auto window = index.query_window(query);
            std::sort(window.begin(), window.end());
            ASSERT_EQ(window.size(), expect_window.size());
            for (std::size_t k = 0; k < window.size(); ++k) {
                ASSERT_EQ(window[k], expect_window[k]);
            }
        }
    }
    return true;
}

// 9) An id can be reinserted with the same box after it was removed.
TEST_CASE(SpatialRemove_ReinsertAfterRemove) {
    SpatialIndex index;
    constexpr int N = 300;

    std::vector<Bounds2D> boxes(N);
    for (int i = 0; i < N; ++i) {
        const double x = static_cast<double>(i % 20) * 30.0;
        const double y = static_cast<double>(i / 20) * 30.0;
        boxes[static_cast<std::size_t>(i)] = cell(x, y);
        ASSERT_TRUE(index.insert(static_cast<uint64_t>(i + 1), boxes[static_cast<std::size_t>(i)]));
    }
    ASSERT_TRUE(index.check_invariants());

    // Remove the odd ids.
    for (int i = 0; i < N; i += 2) {
        ASSERT_TRUE(index.remove(static_cast<uint64_t>(i + 1)));
    }
    ASSERT_TRUE(index.check_invariants());

    // Reinsert the removed ids with the same boxes.
    for (int i = 0; i < N; i += 2) {
        ASSERT_TRUE(index.insert(static_cast<uint64_t>(i + 1), boxes[static_cast<std::size_t>(i)]));
    }
    ASSERT_EQ(index.size(), static_cast<std::size_t>(N));
    ASSERT_TRUE(index.check_invariants());

    // Every id is present again and reachable.
    for (int i = 0; i < N; ++i) {
        const auto res = index.query_point(
            Point2D(boxes[static_cast<std::size_t>(i)].min_pt.x + 5.0,
                    boxes[static_cast<std::size_t>(i)].min_pt.y + 5.0),
            0.0);
        ASSERT_EQ(res.size(), std::size_t{1});
        ASSERT_EQ(res[0], static_cast<uint64_t>(i + 1));
    }

    // Removing everything empties the index.
    for (int i = 0; i < N; ++i) {
        ASSERT_TRUE(index.remove(static_cast<uint64_t>(i + 1)));
    }
    ASSERT_TRUE(index.empty());
    ASSERT_EQ(index.size(), std::size_t{0});
    ASSERT_TRUE(index.check_invariants());
    return true;
}
