// NSCAD 2D CAD Kernel - 2D Polygon Boolean Operations
// Analytical 2D CSG operations: Union, Intersection, Difference, and Xor.
#ifndef NSCAD_POLYGON_BOOLEAN_HPP
#define NSCAD_POLYGON_BOOLEAN_HPP

#include "geometry.hpp"
#include "region.hpp"
#include <span>
#include <vector>

namespace nscad::kernel {

enum class PolygonBoolOp : uint8_t {
    Union = 0,
    Intersection,
    Difference, // Subject \ Clip
    Xor         // Symmetric Difference
};

// PolygonWithHoles is now an alias of the formal Region type
// (region.hpp): outer CCW + holes CW, with area() / empty() kept source
// compatible. All existing call sites (hatch boundary loops, persistence,
// boolean results) compile and behave unchanged.
using PolygonWithHoles = Region;

struct PolyBoolResult {
    // Boundary loops of the result: every outer boundary first
    // (counter-clockwise), followed by every hole boundary (clockwise). The
    // loops are the raw boundary of the result; the materialized regions with
    // their outer/hole association are in .shapes.
    std::vector<std::vector<Point2D>> polygons;
    std::vector<PolygonWithHoles> shapes;

    // Reason channel: why the result is empty.
    //   None                 - the input was valid; an empty result is a
    //                          legitimate geometric outcome (for example two
    //                          disjoint squares intersected).
    //   InvalidCoordinates   - a NaN/Inf vertex.
    //   CoordinateOutOfRange - |x| or |y| > MAX_COORDINATE.
    //   DegeneratePolygon    - fewer than 3 distinct vertices or zero area.
    //   SelfIntersectingPolygon - the subject or the clip polygon
    //                          boundary crosses itself (bow-tie input). The
    //                          result is empty (no polygons, no shapes) and
    //                          this error is set.
    //   BooleanTopologyError - the boolean result edges did not form
    //                          a valid closed region (an unclosed chain, or a
    //                          hole without a containing outer boundary).
    //                          The result is empty (no polygons, no shapes) and
    //                          this error is set.
    //   WorkBudgetExceeded   - policy::MAX_TOPOLOGY_WORK was exhausted.
    //                          The result is empty; no partial loops.
    // A valid empty result keeps error == None; a rejected input always
    // carries a non-None error, so the two cases are distinguishable.
    KernelError error{KernelError::None};

    [[nodiscard]] bool empty() const noexcept { return polygons.empty() && shapes.empty(); }
    [[nodiscard]] std::size_t piece_count() const noexcept { return polygons.size(); }
    [[nodiscard]] bool has_holes() const noexcept {
        for (const auto& s : shapes) {
            if (!s.holes.empty()) return true;
        }
        return false;
    }
    [[nodiscard]] double total_shape_area() const noexcept {
        double sum = 0.0;
        for (const auto& s : shapes) sum += s.area();
        return sum;
    }
};

/// Computes 2D boolean set operations between two planar polygons.
/// @param subject The primary polygon vertices (counter-clockwise or clockwise).
/// @param clip    The clipping/operand polygon vertices.
/// @param op      The boolean operation (Union, Intersection, Difference, Xor).
/// @return 0..N resulting disjoint polygon loops.
/// If the subject or the clip polygon boundary crosses itself
/// (bow-tie input), the operation is rejected: the returned result has no
/// polygons and no shapes and PolyBoolResult::error is
/// KernelError::SelfIntersectingPolygon. A valid but geometrically empty
/// result (for example the Intersection of two disjoint squares) keeps
/// PolyBoolResult::error == KernelError::None.
/// Topology failures report KernelError::BooleanTopologyError;
/// a work-budget overflow reports KernelError::WorkBudgetExceeded;
/// partial output is never returned.
[[nodiscard]] PolyBoolResult polygon_boolean(
    std::span<const Point2D> subject,
    std::span<const Point2D> clip,
    PolygonBoolOp op) noexcept;

} // namespace nscad::kernel

#endif // NSCAD_POLYGON_BOOLEAN_HPP
