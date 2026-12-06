// NSCAD Kernel - chain_loops tolerance and reporting tests
// The chaining uses one consistent distance tolerance (policy::GEOMETRIC_EPS)
// for both the edge matching and the loop closure. A chain that does not
// close is reported through the all_closed flag instead of being silently
// discarded, and a closed loop is kept regardless of its area.
//
// 1. ChainLoops_GapAboveEps_ReportsUnclosed - a closing gap of 1e-4 exceeds
//    GEOMETRIC_EPS (1e-6): the chain does not close and is reported.
// 2. ChainLoops_GapBelowEps_Closes - a closing gap of 5e-7 is within
//    GEOMETRIC_EPS: the chain closes and produces exactly one loop.
// 3. ChainLoops_SmallTriangle_Kept - a perfectly closed triangle with area
//    1e-8 is kept: the former area gate discarded small loops.

#include "test_framework.h"
#include "kernel.h"
#include "internal/polygon_boolean_internal.hpp"
#include <vector>

using namespace nscad::kernel;
using namespace nscad::kernel::internal;
using namespace nscad::test;

TEST_CASE(ChainLoops_GapAboveEps_ReportsUnclosed) {
    // A 4-edge path where the closing gap is 1e-4, above GEOMETRIC_EPS (1e-6).
    std::vector<Edge> edges = {
        {{0.0, 0.0}, {10.0, 0.0}},
        {{10.0, 0.0}, {10.0, 10.0}},
        {{10.0, 10.0}, {0.0, 10.0}},
        {{0.0, 10.0}, {0.0, 1e-4}}
    };

    bool all_closed = true;
    auto loops = chain_loops(edges, &all_closed);

    // The chain cannot be closed: the failure is reported, not swallowed.
    ASSERT_FALSE(all_closed);
    ASSERT_TRUE(loops.empty());
    return true;
}

TEST_CASE(ChainLoops_GapBelowEps_Closes) {
    // The same 4-edge path with a closing gap of 5e-7, within GEOMETRIC_EPS.
    std::vector<Edge> edges = {
        {{0.0, 0.0}, {10.0, 0.0}},
        {{10.0, 0.0}, {10.0, 10.0}},
        {{10.0, 10.0}, {0.0, 10.0}},
        {{0.0, 10.0}, {0.0, 5e-7}}
    };

    bool all_closed = false;
    auto loops = chain_loops(edges, &all_closed);

    ASSERT_TRUE(all_closed);
    ASSERT_EQ(loops.size(), 1u);
    return true;
}

TEST_CASE(ChainLoops_SmallTriangle_Kept) {
    // A perfectly closed triangle with area 1e-8: kept, no area gate.
    // Legs of 1e-4 and 2e-4 give an area of exactly 1e-8.
    std::vector<Edge> edges = {
        {{0.0, 0.0}, {1e-4, 0.0}},
        {{1e-4, 0.0}, {0.0, 2e-4}},
        {{0.0, 2e-4}, {0.0, 0.0}}
    };

    bool all_closed = false;
    auto loops = chain_loops(edges, &all_closed);

    ASSERT_TRUE(all_closed);
    ASSERT_EQ(loops.size(), 1u);
    ASSERT_EQ(loops[0].size(), 3u);
    return true;
}
