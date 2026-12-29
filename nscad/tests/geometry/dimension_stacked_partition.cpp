// NSCAD 2D CAD Kernel - the stacked inner chain partitions the line
//
// The inner tier shows that the parts add up to the whole, so its
// dimensions must partition [start, end]: the first starts at start, the
// last ends at end and consecutive ones share a vertex. The old filter
// merged on fractions of the line length with end in the list, so mids 5
// and 9.95 on 0..10 dropped end (inner 5.00 + 4.95, outer 10.00), and it
// rebuilt end as start + u * L, which differs from end in some lines. The
// merge distance was 0.01 of the length (10 cm on a 10 m line), so two
// openings 9 cm apart lost one; it is 1 mm now (D8). Part 2: a point more
// than 1 um from the segment (beyond the span or off the line) was dropped
// or projected without an error; it is refused with DimPointNotOnLine.
#include "test_framework.h"
#include "kernel.h"
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <random>
#include <string>
#include <vector>

using namespace nscad::kernel;

namespace {

// D8: the merge distance, 1 mm (DIM_CHAIN_MERGE_DIST in dimensions.hpp).
constexpr double kMerge = 1e-3;

bool same_bits(const Point2D& a, const Point2D& b) {
    return std::bit_cast<std::uint64_t>(a.x) == std::bit_cast<std::uint64_t>(b.x) &&
           std::bit_cast<std::uint64_t>(a.y) == std::bit_cast<std::uint64_t>(b.y);
}

// True when ids are an inner chain from start to end with shared vertices,
// followed by the outer start..end dimension, or one plain dimension.
bool partitions(const CadDatabase& db, const std::vector<uint64_t>& ids,
                const Point2D& start, const Point2D& end) {
    if (ids.empty()) return false;
    std::vector<const CadEntity*> dims;
    for (const uint64_t id : ids) {
        const CadEntity* e = db.get_entity(id);
        if (e == nullptr || e->type() != EntityType::Dimension) return false;
        dims.push_back(e);
    }
    const CadEntity& outer = *dims.back();
    if (!same_bits(outer.origin1(), start) || !same_bits(outer.origin2(), end)) return false;
    if (dims.size() == 1) return true;
    if (dims.size() == 2) return false;
    if (!same_bits(dims.front()->origin1(), start)) return false;
    if (!same_bits(dims[dims.size() - 2]->origin2(), end)) return false;
    double sum = 0.0;
    for (std::size_t i = 0; i + 1 < dims.size(); ++i) {
        if (i + 2 < dims.size() && !same_bits(dims[i]->origin2(), dims[i + 1]->origin1())) {
            return false;
        }
        if (!(dims[i]->measured_value() > kMerge)) return false;
        sum += dims[i]->measured_value();
    }
    // A sum of collinear lengths rounds; the shared vertices are exact.
    return std::fabs(sum - outer.measured_value()) <= 1e-9 * (1.0 + outer.measured_value());
}

std::vector<uint64_t> stacked(CadDatabase& db, const Point2D& start, const Point2D& end,
                              const std::vector<Point2D>& mids) {
    return Dimension::measure_stacked_tiers(db, start, end, mids, 1.0);
}

// Number of inner dimensions (0 for the one-dimension fallback).
std::size_t inner_count(const Point2D& start, const Point2D& end,
                        const std::vector<Point2D>& mids) {
    CadDatabase db;
    const std::vector<uint64_t> ids = stacked(db, start, end, mids);
    ASSERT_TRUE(partitions(db, ids, start, end));
    return ids.size() == 1 ? 0 : ids.size() - 1;
}

} // namespace

TEST_CASE(StackedDimension_Mids5And995_EndKept) {
    CadDatabase db;
    const std::vector<uint64_t> ids = stacked(db, {0.0, 0.0}, {10.0, 0.0}, {{5.0, 0.0}, {9.95, 0.0}});
    ASSERT_EQ(ids.size(), std::size_t{4});
    ASSERT_TRUE(partitions(db, ids, {0.0, 0.0}, {10.0, 0.0}));
    ASSERT_TRUE(db.get_entity(ids[0])->text_override() == "5.00");
    ASSERT_TRUE(db.get_entity(ids[1])->text_override() == "4.95");
    ASSERT_TRUE(db.get_entity(ids[2])->text_override() == "0.05");
    ASSERT_TRUE(db.get_entity(ids[3])->text_override() == "10.00");
    return true;
}

// 2000 lines of length 0.01 to 1e4 in every direction, 1 to 6 mids each on
// the line; mt19937_64 output is defined by the standard, and the doubles are
// built from its bits, so the sweep is the same on every platform.
TEST_CASE(StackedDimension_RandomSegments_PartitionExact) {
    std::mt19937_64 gen(20261103u);
    const auto unit = [&gen] { return static_cast<double>(gen() >> 11) * 0x1p-53; };
    int mismatches = 0;
    for (int w = 0; w < 2000; ++w) {
        const Point2D start{-1e4 + 2e4 * unit(), -1e4 + 2e4 * unit()};
        const double angle = 6.283185307179586 * unit();
        const double length = 0.01 + 1e4 * unit();
        const Point2D end{start.x + length * std::cos(angle), start.y + length * std::sin(angle)};
        std::vector<Point2D> mids;
        const int k = 1 + static_cast<int>(gen() % 6u);
        for (int i = 0; i < k; ++i) {
            const double t = unit();
            mids.push_back({start.x + (end.x - start.x) * t, start.y + (end.y - start.y) * t});
        }
        CadDatabase db;
        const std::vector<uint64_t> ids = stacked(db, start, end, mids);
        if (!partitions(db, ids, start, end) || db.last_error() != KernelError::None) {
            ++mismatches;
        }
    }
    ASSERT_EQ(mismatches, 0);
    return true;
}

TEST_CASE(StackedDimension_MergeDistanceIsOneMillimetre) {
    const Point2D o{0.0, 0.0};
    // Openings 9 cm apart on a 10 m line and on a 1 m line: both kept.
    ASSERT_EQ(inner_count(o, {10.0, 0.0}, {{4.0, 0.0}, {4.09, 0.0}, {6.0, 0.0}}), std::size_t{4});
    ASSERT_EQ(inner_count(o, {1.0, 0.0}, {{0.4, 0.0}, {0.49, 0.0}}), std::size_t{3});
    // 5 mm from start on a 10 m line is a vertex (the old rule dropped it).
    ASSERT_EQ(inner_count(o, {10.0, 0.0}, {{0.005, 0.0}}), std::size_t{2});
    // Within 1 mm of an endpoint: the endpoint stays, the mid goes.
    ASSERT_EQ(inner_count(o, {10.0, 0.0}, {{0.0005, 0.0}, {5.0, 0.0}, {9.9995, 0.0}}),
              std::size_t{2});
    // Gaps of 0.8 mm chain into one vertex at the first point (D7).
    CadDatabase db;
    const std::vector<uint64_t> ids =
        stacked(db, o, {10.0, 0.0}, {{4.0016, 0.0}, {4.0, 0.0}, {4.0008, 0.0}});
    ASSERT_EQ(ids.size(), std::size_t{3});
    ASSERT_TRUE(partitions(db, ids, o, {10.0, 0.0}));
    ASSERT_TRUE(db.get_entity(ids[0])->text_override() == "4.00");
    // A group that reaches end transitively is end.
    ASSERT_EQ(inner_count(o, {10.0, 0.0}, {{5.0, 0.0}, {9.9984, 0.0}, {9.9992, 0.0}}),
              std::size_t{2});
    return true;
}

// ----- part 2: a point off the segment is refused ---------------------------

namespace {

// Refused with DimPointNotOnLine and nothing written, in a transaction and
// outside one.
bool refused(const Point2D& start, const Point2D& end, const std::vector<Point2D>& mids) {
    for (const bool in_txn : {false, true}) {
        CadDatabase db;
        if (in_txn) {
            ASSERT_TRUE(db.begin_transaction());
        }
        const std::string doc = db.serialize();
        ASSERT_TRUE(stacked(db, start, end, mids).empty());
        ASSERT_EQ(db.last_error(), KernelError::DimPointNotOnLine);
        ASSERT_EQ(db.size(), std::size_t{0});
        ASSERT_EQ(db.transaction_delta_count(), std::size_t{0});
        ASSERT_TRUE(db.serialize() == doc);
    }
    return true;
}

} // namespace

TEST_CASE(StackedDimension_PointBeyondSpanOrOffLine_Refused) {
    const Point2D o{0.0, 0.0};
    const Point2D e{10.0, 0.0};
    ASSERT_TRUE(refused(o, e, {{15.0, 0.0}}));
    ASSERT_TRUE(refused(o, e, {{15.0, 0.0}, {-3.0, 0.0}}));
    ASSERT_TRUE(refused(o, e, {{5.0, 3.0}}));
    ASSERT_TRUE(refused(o, e, {{5.0, 0.0}, {5.0, 2e-6}}));
    ASSERT_TRUE(refused(o, e, {{10.0 + 2e-6, 0.0}}));
    ASSERT_TRUE(refused(o, e, {{-2e-6, 0.0}}));
    // 2 um along the normal (-0.8, 0.6) of a diagonal line.
    ASSERT_TRUE(refused(o, {3.0, 4.0}, {{1.5 - 1.6e-6, 2.0 + 1.2e-6}}));
    return true;
}

TEST_CASE(StackedDimension_PointWithinDist_Accepted) {
    const Point2D o{0.0, 0.0};
    const Point2D e{10.0, 0.0};
    {
        CadDatabase db;
        const std::vector<uint64_t> ids = stacked(db, o, e, {{5.0, 5e-7}});
        ASSERT_EQ(ids.size(), std::size_t{3});
        ASSERT_TRUE(partitions(db, ids, o, e));
        ASSERT_TRUE(same_bits(db.get_entity(ids[0])->origin2(), {5.0, 0.0}));
    }
    ASSERT_EQ(inner_count(o, e, {{5.0, 0.0}, {10.0 + 5e-7, 0.0}}), std::size_t{2});
    ASSERT_EQ(inner_count(o, e, {{-5e-7, 0.0}, {5.0, 0.0}}), std::size_t{2});
    ASSERT_EQ(inner_count(o, {3.0, 4.0}, {{1.5 - 4e-7, 2.0 + 3e-7}}), std::size_t{2});
    return true;
}

TEST_CASE(DimPointNotOnLine_ErrorCodeValueIsStable) {
    ASSERT_EQ(static_cast<int>(KernelError::DimPointNotOnLine), 46);
    ASSERT_TRUE(std::string(to_string(KernelError::DimPointNotOnLine)) != "Unknown");
    return true;
}
