// NSCAD 2D CAD Kernel - INTERNAL translation-invariant shoelace.
// Fan around vertex 0 so intermediate magnitudes stay at the polygon
// extent. Callers keep their own public contracts: Geometry::signed_area
// returns NaN on a non-finite vertex; Polygon2D::signed_area returns 0.
#ifndef NSCAD_SRC_INTERNAL_SHOELACE_HPP
#define NSCAD_SRC_INTERNAL_SHOELACE_HPP

#include "nscad/geometry.hpp"
#include <cstddef>
#include <span>

namespace nscad::kernel::internal {

[[nodiscard]] inline double raw_signed_area(std::span<const Point2D> pts) noexcept {
    const std::size_t n = pts.size();
    if (n < 3) {
        return 0.0;
    }
    const Point2D& o = pts[0];
    double sum = 0.0;
    for (std::size_t i = 1; i + 1 < n; ++i) {
        sum += (pts[i] - o).cross(pts[i + 1] - o);
    }
    return 0.5 * sum;
}

} // namespace nscad::kernel::internal

#endif // NSCAD_SRC_INTERNAL_SHOELACE_HPP
