// NSCAD 2D CAD Kernel - 2D Polygon Offset Operations
// Uniform and per-edge parallel curves of a Polygon2D.
#ifndef NSCAD_POLYGON_OFFSET_HPP
#define NSCAD_POLYGON_OFFSET_HPP

#include "geometry.hpp"
#include <span>

namespace nscad::kernel {

/// Closed parallel curve. Positive distance moves each edge along the
/// left normal of the counter-clockwise ring, which insets either
/// winding; the result keeps the input orientation. miter_limit
/// defaults to 4.
///
/// A non-finite distance, a non-finite miter_limit, or a miter_limit
/// below 1 returns an empty polygon. Nothing else is reported: these
/// methods do not set an error code. An invalid ring returns the same
/// empty polygon.
///
/// Where two shifted edges are still neighbours, the corner is the
/// exact intersection of the two shifted lines on the concave side of
/// the offset (positive distance at a convex vertex, negative distance
/// at a reflex vertex). The limit is not applied there. The convex
/// side is decided from the turn and the two edge distances, which
/// stays decided when the turn is nearly straight. On the convex side
/// the corner is that intersection while it lies at most miter_limit
/// times the larger absolute edge distance from the original vertex.
/// Beyond that, the corner is two vertices, the hits of the two
/// shifted lines with the line perpendicular to their bisector at that
/// distance from the original vertex. Both vertices lie on the shifted
/// lines. When those two hits, or a hit and the miter point, lie
/// within GEOMETRIC_EPS, the corner is the single miter point. A
/// limit of 1 on a right angle is the 45-degree cut at distance |d|
/// along the bisector.
///
/// A corner whose edges are no longer neighbours, because an edge
/// between them was dropped, uses that same rule, clipped to the two
/// shifted lines that remain. If the raw join would come closer than
/// the offset distance to a dropped vertex, the cut is taken at that
/// distance along the vertex bisector. A parallel join on that convex
/// side is the same cut, not the midpoint of the two endpoints.
/// When every distance has the same sign, that cut is kept only while
/// the ring is simple and stays at least the smallest absolute
/// distance from the source, past a rounding slack of 1e-9 or a few
/// dozen ulps at the coordinate magnitude. If the cut comes closer or
/// crosses the source, the corner falls back to the plain join: the
/// intersection of the shifted lines, or the midpoint of the endpoints
/// when they are parallel. The result is empty only when neither join
/// is a simple ring at that clearance. Several simple rings are empty
/// here; offset_rings returns each of them. No error code is set.
[[nodiscard]] Polygon2D offset(const Polygon2D& polygon, double distance, double miter_limit = 4.0);

/// Same corner rule and empty-polygon rule as offset. distances[i] is
/// the shift of the edge from vertex i to the next vertex, and the last
/// edge closes the ring. A span shorter than the vertex count returns
/// an empty polygon. The distance used at a corner is the larger of
/// the two absolute edge distances.
[[nodiscard]] Polygon2D offset_edges(const Polygon2D& polygon, std::span<const double> distances, double miter_limit = 4.0);

} // namespace nscad::kernel

#endif // NSCAD_POLYGON_OFFSET_HPP
