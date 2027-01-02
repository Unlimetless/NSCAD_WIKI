// Multi-ring offset built from strips, corner pieces, and one arrangement
// of P and every piece. offset_rings calls this only when offset()
// returned an empty polygon. Tests call it directly to compare the region
// with offset() where that path still produces one ring.
#ifndef NSCAD_INTERNAL_OFFSET_CONSTRUCTION_HPP
#define NSCAD_INTERNAL_OFFSET_CONSTRUCTION_HPP

#include "nscad/geometry.hpp"
#include "nscad/region.hpp"
#include <vector>

namespace nscad::kernel::detail {

// Local outcome of one offset_rings_by_boolean call. Not process-global:
// concurrent offset_rings calls do not share these counters.
struct OffsetConstructionStats {
    // Why the call returned empty. 0 means it returned rings; 1 a distance
    // within GEOMETRIC_EPS or fewer than three distinct vertices; 2 a ring
    // that is not simple; 3 an invalid piece; 4 an inset hole; 5 an
    // outset union that is not one shape; 6 an outset hole; 7 a built list
    // that failed the output check (check_failure says which check);
    // 20 + KernelError a boolean error.
    int fail_reason = 0;
    // When fail_reason is 7, the check_offset_rings code that rejected the
    // list (1 range, 2 simple, 3 clearance, 4 side, 5 interiors).
    int check_failure = 0;
    // Inset differences that came back with a hole. An inset hole is a
    // boolean defect: the result is discarded, not returned as a ring.
    int inset_holes = 0;
    // Outset unions that enclosed a hole. offset_rings cannot represent a
    // hole, so the result is discarded rather than dropping the hole.
    int outset_holes = 0;
};

[[nodiscard]] std::vector<Polygon2D> offset_rings_by_boolean(
    const Polygon2D& src, double distance, double miter_limit,
    OffsetConstructionStats* stats = nullptr);

// Output check of the construction path (OffsetRingsCheck.cpp).
// Exact or provably conservative: 0 when every ring is simple, lies at
// least |distance| - GEOMETRIC_EPS from every edge of the ORIGINAL source,
// is on the offset side of it, and the rings have disjoint interiors;
// otherwise the first failed check: 1 a coordinate outside the range of
// the exact predicates, 2 a ring that is not simple, 3 clearance, 4 a ring
// on the wrong side, 5 two rings whose interiors overlap.
[[nodiscard]] int check_offset_rings(const Polygon2D& src, double distance,
                                     const std::vector<Polygon2D>& rings);

// Same contract as check_offset_rings, with arc-point and arc-arc
// distances. ACT-GEOMETRY-037 stays OPEN; thresholds are not loosened.
[[nodiscard]] int check_offset_curve_rings(const BulgeRing& src, double distance,
                                           const std::vector<BulgeRing>& rings);

} // namespace nscad::kernel::detail

#endif
