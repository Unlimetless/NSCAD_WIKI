// NSCAD 2D CAD Kernel - 2D Polygon Half-Plane Slicing
// Splits a Polygon2D along an infinite line.
#ifndef NSCAD_POLYGON_SLICE_HPP
#define NSCAD_POLYGON_SLICE_HPP

#include "geometry.hpp"
#include <vector>

namespace nscad::kernel {

[[nodiscard]] std::vector<Polygon2D> slice(const Polygon2D& polygon, const Point2D& p1, const Point2D& p2);

} // namespace nscad::kernel

#endif // NSCAD_POLYGON_SLICE_HPP
