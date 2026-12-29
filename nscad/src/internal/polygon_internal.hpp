// NSCAD 2D CAD Kernel - INTERNAL helpers shared across polygon modules.
//
// Shared declarations:
//   all_finite                    - true when every vertex coordinate is finite
//   polygon_contains_point        - ray-cast + boundary-distance check with explicit tolerance
//   offset_corner_is_convex_side  - true when the offset corner is on the convex side
//   within_geometric_eps          - true when two points are within GEOMETRIC_EPS
//   segments_cross                - true on proper open-segment crossing
//   miter_cut_hits                - intersects miter corner ray with bevel limit line
#ifndef NSCAD_INTERNAL_POLYGON_INTERNAL_HPP
#define NSCAD_INTERNAL_POLYGON_INTERNAL_HPP

#include "nscad/geometry.hpp"
#include <vector>

namespace nscad::kernel::internal {

bool all_finite(const std::vector<Point2D>& pts) noexcept;
bool polygon_contains_point(const Polygon2D& poly, const Point2D& pt,
                            double boundary_tol) noexcept;
bool offset_corner_is_convex_side(const Point2D& prev_a, const Point2D& vertex,
                                  const Point2D& next_b, double d_prev,
                                  double d_curr) noexcept;
bool within_geometric_eps(const Point2D& a, const Point2D& b) noexcept;
bool segments_cross(const Point2D& a, const Point2D& b,
                    const Point2D& c, const Point2D& d) noexcept;
bool miter_cut_hits(const Point2D& vertex, const Point2D& toward, double lim,
                    const Point2D& prev_a, const Point2D& prev_b,
                    const Point2D& curr_a, const Point2D& curr_b,
                    Point2D& hit_prev, Point2D& hit_curr) noexcept;

} // namespace nscad::kernel::internal

#endif
