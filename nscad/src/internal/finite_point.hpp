// NSCAD 2D CAD Kernel - INTERNAL finite-point predicate.
// One owner of the NaN/Inf vertex check used by Geometry, Ellipse,
// arrangement, and Snap. Public API is in include/nscad/*.hpp.
#ifndef NSCAD_SRC_INTERNAL_FINITE_POINT_HPP
#define NSCAD_SRC_INTERNAL_FINITE_POINT_HPP

#include "nscad/geometry.hpp"
#include <cmath>

namespace nscad::kernel {

[[nodiscard]] inline bool finite_pt(const Point2D& p) noexcept {
    return std::isfinite(p.x) && std::isfinite(p.y);
}

} // namespace nscad::kernel

#endif // NSCAD_SRC_INTERNAL_FINITE_POINT_HPP
