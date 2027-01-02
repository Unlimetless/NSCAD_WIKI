// NSCAD 2D CAD Kernel - INTERNAL hole and well-formed region checks.
// One owner for hole_strictly_inside, wedges_overlap_at, holes_conflict,
// and holes_disjoint. RegionDecompose and RegionBoolean call this module.
#pragma once

#include "nscad/geometry.hpp"
#include "nscad/region.hpp"

namespace nscad::kernel::internal {

[[nodiscard]] bool hole_strictly_inside(const Polygon2D& hole, const Polygon2D& outer) noexcept;

[[nodiscard]] bool holes_disjoint(const std::vector<Polygon2D>& holes) noexcept;

[[nodiscard]] bool well_formed(const Region& r) noexcept;

[[nodiscard]] KernelError check_region(const Region& r) noexcept;

[[nodiscard]] bool same_ray(const Point2D& a, const Point2D& b) noexcept;

}  // namespace nscad::kernel::internal
