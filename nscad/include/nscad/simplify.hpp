// NSCAD 2D CAD Kernel - Douglas-Peucker Polyline Simplification
// Pure level-of-detail (LOD) vertex reduction for web viewport zoom-out
// and dense DXF import smoothing. Zero database coupling: operates only on
// Point2D spans and standard containers.
//
// Contract:
//   * Retention criterion: a vertex survives when its distance to the
//     current chord SEGMENT EXCEEDS epsilon (d > epsilon). The distance is
//     the true point-to-segment distance: the perpendicular height when the
//     projection falls inside the segment, otherwise the distance to the
//     nearer endpoint. A degenerate segment (a == b) measures |p - a|.
//   * epsilon must be finite and >= 0; an invalid epsilon is reported
//     through SimplifyResult::error (InvalidTolerance) and the point list
//     stays empty.
//   * Output preserves input vertex order.
//   * simplify_dp        - open polylines (endpoints always retained).
//   * simplify_dp_closed - closed rings (anchor-split at vertex 0 and its
//     farthest vertex; ring order and closure preserved; rings of <= 3
//     vertices are returned unchanged). A simplified ring that ends up with
//     fewer than 3 vertices is not a polygon: it is reported as
//     DegeneratePolygon with an empty point list.
#ifndef NSCAD_SIMPLIFY_HPP
#define NSCAD_SIMPLIFY_HPP

#include "geometry.hpp"
#include <span>
#include <vector>

namespace nscad::kernel {

/// Result of a Douglas-Peucker simplification: the retained points
/// plus the reason when the result is empty because the input was invalid.
struct SimplifyResult {
    /// The retained vertices. Empty when the input was rejected or when
    /// a closed ring collapsed below three vertices.
    std::vector<Point2D> points;
    /// Reason channel:
    ///   None               - the input was valid; an empty point list is a
    ///                        legitimate outcome (for example an empty input).
    ///   InvalidTolerance   - epsilon is negative or not finite.
    ///   InvalidCoordinates - an input point has a NaN/Inf coordinate.
    ///   DegeneratePolygon  - a closed ring simplified to fewer than three
    ///                        vertices, so it no longer spans an area.
    KernelError error{KernelError::None};
};

/// Iterative (stack-based) Douglas-Peucker simplification of an open
/// polyline. Endpoints are always retained. No recursion - deep-input safe.
/// A vertex is kept when its distance to the current chord segment exceeds
/// epsilon (the true point-to-segment distance, clamped to the endpoints).
/// Returns a SimplifyResult: an invalid epsilon or a non-finite
/// input point yields an empty point list with the reason in `error`.
[[nodiscard]] SimplifyResult simplify_dp(std::span<const Point2D> pts,
                                         double epsilon) noexcept;

/// Douglas-Peucker for closed rings (polygons). Splits the ring at vertex 0
/// and the vertex farthest from it, simplifies both open chains with the
/// same engine, and merges them back into ring order without duplicating
/// the shared anchors.
/// Returns a SimplifyResult: an invalid epsilon or a non-finite
/// input point yields an empty point list with the reason in `error`.
/// A ring that simplifies to fewer than three vertices is reported as
/// DegeneratePolygon with an empty point list.
[[nodiscard]] SimplifyResult simplify_dp_closed(std::span<const Point2D> ring,
                                                 double epsilon) noexcept;

} // namespace nscad::kernel

#endif // NSCAD_SIMPLIFY_HPP
