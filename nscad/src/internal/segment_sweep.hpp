// NSCAD 2D CAD Kernel - INTERNAL 1D x-sweep with a y-interval tree.
// Candidate generator only. Decision predicates stay with the caller.
// Event order is x, type (start before end), y, then segment id, so
// closed boxes that meet at an endpoint stay active together. Reported
// pairs are unique and sorted. A budget overflow returns false and
// leaves the pair list empty.
#pragma once

#include "nscad/geometry.hpp"

#include <cstddef>
#include <utility>
#include <vector>

namespace nscad::kernel::detail {

struct SweepSegment {
    Point2D a;
    Point2D b;
    std::size_t id = 0;
};

// Every pair (i, j) with i < j whose axis-aligned boxes, each inflated by
// pad, overlap. ids in segs are ignored; the pair stores the vector index.
[[nodiscard]] bool sweep_overlap_pairs(
    const std::vector<SweepSegment>& segs, double pad,
    std::vector<std::pair<std::size_t, std::size_t>>& pairs);

// Every pair (ia, ib) whose inflated boxes overlap. ia indexes a, ib
// indexes b.
[[nodiscard]] bool sweep_cross_pairs(
    const std::vector<SweepSegment>& a, const std::vector<SweepSegment>& b, double pad,
    std::vector<std::pair<std::size_t, std::size_t>>& pairs);

// Every pair (point index, segment index) whose point box inflated by pad
// overlaps the segment box inflated by pad.
[[nodiscard]] bool sweep_point_hits(
    const std::vector<Point2D>& points, const std::vector<SweepSegment>& segs, double pad,
    std::vector<std::pair<std::size_t, std::size_t>>& hits);

inline std::vector<SweepSegment> ring_sweep_segments(const std::vector<Point2D>& ring) {
    std::vector<SweepSegment> segs;
    segs.reserve(ring.size());
    for (std::size_t i = 0; i < ring.size(); ++i) {
        segs.push_back(SweepSegment{ring[i], ring[(i + 1) % ring.size()], i});
    }
    return segs;
}

inline std::vector<SweepSegment> chain_sweep_segments(const std::vector<Point2D>& chain) {
    std::vector<SweepSegment> segs;
    if (chain.size() < 2) {
        return segs;
    }
    segs.reserve(chain.size() - 1);
    for (std::size_t i = 0; i + 1 < chain.size(); ++i) {
        segs.push_back(SweepSegment{chain[i], chain[i + 1], i});
    }
    return segs;
}

}  // namespace nscad::kernel::detail
