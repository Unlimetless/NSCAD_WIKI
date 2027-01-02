// NSCAD 2D CAD Kernel - point-set Delaunay triangulation.
// Layer L3: depends only on geometry, region, precision, and error.
// A4d1 exports the point-set kernel. Constrained Region / CurveRegion
// triangulation is A4d2 and is not declared here.
#ifndef NSCAD_TRIANGULATE_HPP
#define NSCAD_TRIANGULATE_HPP

#include "error.hpp"
#include "geometry.hpp"
#include "precision.hpp"
#include "region.hpp"
#include <cstdint>
#include <span>
#include <vector>

namespace nscad::kernel {

struct Triangle {
    // Indices into Triangulation::vertices. The triple is counter-clockwise.
    std::uint32_t i = 0;
    std::uint32_t j = 0;
    std::uint32_t k = 0;
};

struct Triangulation {
    std::vector<Point2D> vertices;
    std::vector<Triangle> triangles;
    KernelError error{KernelError::None};

    [[nodiscard]] bool empty() const noexcept { return triangles.empty(); }
};

/// Delaunay triangulation of a finite point set.
/// Duplicate points (ordered equality, +0 equals -0) collapse to the
/// first occurrence after a deterministic (x, y) sort.
///   InvalidCoordinates   - a NaN/Inf coordinate.
///   CoordinateOutOfRange - |x| or |y| > MAX_COORDINATE.
///   DegeneratePolygon    - fewer than 3 distinct points, or every
///                          remaining point is collinear.
///   WorkBudgetExceeded   - policy::MAX_TOPOLOGY_WORK was exhausted.
/// On any error the result is empty: no partial triangle list.
[[nodiscard]] Triangulation delaunay(std::span<const Point2D> points) noexcept;

}  // namespace nscad::kernel

#endif  // NSCAD_TRIANGULATE_HPP
