// NSCAD 2D CAD Kernel - Selection Set Membership Complexity
//
// These are REGRESSION TESTS.
//
// SelectionSet kept the entity ids in a single
// std::vector. contains() and remove() were linear std::find scans, remove()
// also shifted the tail of the vector, and add() called contains(). Window,
// crossing and layer selection call add() once per candidate, so selecting k
// entities was O(k^2) (about 1 s at 100k entities).
//
// The selection set now keeps the live ids in an unordered map from id to
// vector index, so contains(), add() and remove() are O(1). A removed id is
// overwritten in place with a tombstone and the id vector is compacted
// lazily when ids() is called.
//
// A complexity fix with unchanged observable behavior. These tests
// therefore pin the exact observable behavior of the original implementation,
// so that the faster implementation is proven to keep the selection order,
// the duplicate and zero rejection, the toggle semantics and the clear
// semantics identical.
#include "test_framework.h"
#include "kernel.h"
#include "nscad/selection.hpp"
#include <cstdint>
#include <vector>
#include <cstddef>

using namespace nscad::kernel;

namespace {

// Compares the full id vector of a selection set with the expected ids.
bool ids_equal(const SelectionSet& sel, const std::vector<uint64_t>& expected) {
    const std::vector<uint64_t>& actual = sel.ids();
    if (actual.size() != expected.size()) return false;
    for (std::size_t i = 0; i < expected.size(); ++i) {
        if (actual[i] != expected[i]) return false;
    }
    return true;
}

} // namespace

TEST_CASE(Sel_AddKeepsOrder) {
    SelectionSet sel;
    ASSERT_TRUE(sel.add(5));
    ASSERT_TRUE(sel.add(3));
    ASSERT_TRUE(sel.add(9));
    ASSERT_EQ(sel.size(), std::size_t{3});
    const std::vector<uint64_t> expected = {5, 3, 9};
    ASSERT_TRUE(ids_equal(sel, expected));
    return true;
}

TEST_CASE(Sel_RejectsDuplicateAndZero) {
    SelectionSet sel;
    ASSERT_TRUE(sel.add(5));
    ASSERT_FALSE(sel.add(5));
    ASSERT_FALSE(sel.add(0));
    ASSERT_EQ(sel.size(), std::size_t{1});
    const std::vector<uint64_t> expected = {5};
    ASSERT_TRUE(ids_equal(sel, expected));
    return true;
}

TEST_CASE(Sel_RemoveMiddleKeepsOrder) {
    SelectionSet sel;
    for (uint64_t i = 1; i <= 5; ++i) {
        ASSERT_TRUE(sel.add(i));
    }
    ASSERT_TRUE(sel.remove(3));
    ASSERT_FALSE(sel.remove(3));
    ASSERT_FALSE(sel.contains(3));
    ASSERT_EQ(sel.size(), std::size_t{4});
    const std::vector<uint64_t> expected = {1, 2, 4, 5};
    ASSERT_TRUE(ids_equal(sel, expected));
    return true;
}

TEST_CASE(Sel_ReAddGoesToEnd) {
    SelectionSet sel;
    ASSERT_TRUE(sel.add(1));
    ASSERT_TRUE(sel.add(2));
    ASSERT_TRUE(sel.add(3));
    ASSERT_TRUE(sel.remove(1));
    ASSERT_TRUE(sel.add(1));
    const std::vector<uint64_t> expected = {2, 3, 1};
    ASSERT_TRUE(ids_equal(sel, expected));
    return true;
}

TEST_CASE(Sel_ToggleTwice) {
    SelectionSet sel;
    sel.toggle(7);
    ASSERT_TRUE(sel.contains(7));
    sel.toggle(7);
    ASSERT_TRUE(sel.empty());
    ASSERT_EQ(sel.size(), std::size_t{0});
    ASSERT_TRUE(sel.ids().empty());
    return true;
}

TEST_CASE(Sel_RemoveAllThenAdd) {
    SelectionSet sel;
    for (uint64_t i = 1; i <= 4; ++i) {
        ASSERT_TRUE(sel.add(i));
    }
    for (uint64_t i = 1; i <= 4; ++i) {
        ASSERT_TRUE(sel.remove(i));
    }
    ASSERT_EQ(sel.size(), std::size_t{0});
    ASSERT_TRUE(sel.add(9));
    const std::vector<uint64_t> expected = {9};
    ASSERT_TRUE(ids_equal(sel, expected));
    return true;
}

TEST_CASE(Sel_ManyInterleaved) {
    SelectionSet sel;
    for (uint64_t i = 1; i <= 100000; ++i) {
        ASSERT_TRUE(sel.add(i));
    }
    for (uint64_t i = 2; i <= 100000; i += 2) {
        ASSERT_TRUE(sel.remove(i));
    }
    ASSERT_EQ(sel.size(), std::size_t{50000});
    ASSERT_FALSE(sel.contains(2));
    ASSERT_TRUE(sel.contains(99999));

    const std::vector<uint64_t>& actual = sel.ids();
    ASSERT_EQ(actual.size(), std::size_t{50000});
    for (std::size_t i = 0; i < actual.size(); ++i) {
        ASSERT_EQ(actual[i], static_cast<uint64_t>(2 * i + 1));
    }
    return true;
}

TEST_CASE(Sel_ClearResets) {
    SelectionSet sel;
    ASSERT_TRUE(sel.add(1));
    ASSERT_TRUE(sel.add(2));
    ASSERT_TRUE(sel.remove(1));
    sel.clear();
    ASSERT_TRUE(sel.empty());
    ASSERT_EQ(sel.size(), std::size_t{0});
    ASSERT_TRUE(sel.add(1));
    const std::vector<uint64_t> expected = {1};
    ASSERT_TRUE(ids_equal(sel, expected));
    return true;
}
