// NSCAD 2D CAD Kernel - Formal Region (outer + holes)
// First-class region type: outer boundary CCW, holes CW (AutoCAD / Open
// Design Alliance winding convention). Semantically upgrades the former
// PolygonWithHoles (kept as an alias in polygon_boolean.hpp for 100%
// source compatibility). Pure geometry helper - not a CAD entity type;
// Hatch boundary loops use this structure. Zero database coupling.
#ifndef NSCAD_REGION_HPP
#define NSCAD_REGION_HPP

#include "geometry.hpp"
#include "precision.hpp"
#include <cstddef>
#include <vector>

namespace nscad::kernel {

/// Closed line+arc ring. bulges is empty (every edge a chord) or one
/// value per vertex. A 2-vertex ring is valid only when at least one
/// edge is an arc.
struct BulgeRing {
    std::vector<Point2D> vertices;
    std::vector<double> bulges;
};

/// Exact line+arc region: one outer BulgeRing plus 0..N hole rings.
/// Region stays the tessellated Polygon2D view of the same shape.
struct CurveRegion {
    BulgeRing outer;
    std::vector<BulgeRing> holes;
};

/// Planar region: one outer boundary plus 0..N interior holes.
struct Region {
    Polygon2D outer{};
    std::vector<Polygon2D> holes{};

    /// Material area: outer minus holes, clamped at zero (contract carried
    /// over from PolygonWithHoles so existing call sites keep compiling).
    [[nodiscard]] double area() const noexcept {
        double a = outer.area();
        for (const auto& h : holes) {
            a -= h.area();
        }
        return (a > 0.0) ? a : 0.0;
    }
    [[nodiscard]] bool empty() const noexcept { return outer.empty(); }
    [[nodiscard]] std::size_t hole_count() const noexcept { return holes.size(); }
};

/// None if usable: outer.validate() must be None and every
/// hole.validate() must be None; returns the first failing code.
[[nodiscard]] KernelError validate(const Region& r) noexcept;

/// Material test: inside the outer boundary (using policy::GEOMETRIC_EPS) and
/// neither inside a hole nor within `tol` of any hole edge (hole-boundary
/// proximity tolerance). False for an invalid region, a non-finite p, or a
/// non-finite/negative tol.
[[nodiscard]] bool is_point_inside(const Region& r, Point2D p,
                                   double tol = policy::GEOMETRIC_EPS) noexcept;

/// Axis-aligned bounds of outer + all holes (holes may exceed the outer
/// boundary; bounds reports the true envelope).
[[nodiscard]] Bounds2D region_bounds(const Region& r) noexcept;

/// Signed area: outer.signed_area() - sum(|hole.signed_area()|).
/// Winding-agnostic: holes subtract regardless of their orientation.
/// 0 for an invalid region.
[[nodiscard]] double signed_area(const Region& r) noexcept;

/// Enforces the winding convention in place: outer CCW, holes CW.
Region& ensure_winding(Region& r) noexcept;

/// Splits self-touching / complex regions into simple ones.
/// Fill rule: NonZeroWinding on every ring. Material is
/// fill(outer) minus the union of fill(hole_i).
/// A well-formed region (every ring simple, every hole strictly inside
/// the outer, holes interior-disjoint) returns one region: a copy of
/// the input after ensure_winding. Holes may meet at a single vertex
/// when their interiors stay disjoint; they must not cross, share a
/// positive-length edge, T-touch, overlap in interior angle, or nest.
/// Otherwise outer and holes are one
/// arrangement. Boundary pieces stay only where material differs
/// across the piece. Each connected material component becomes a
/// simple Region. Output holes are interior-disjoint; they may meet
/// at a single vertex and do not share a positive-length edge.
/// Empty for an invalid region, an untraceable arrangement, or a work
/// budget overflow. If err is not null, every return writes *err:
/// None on success or a valid empty result, the validate() code on
/// invalid input, BooleanTopologyError when the arrangement cannot be
/// traced, WorkBudgetExceeded when policy::MAX_TOPOLOGY_WORK is hit.
[[nodiscard]] std::vector<Region> decompose_into_simple_regions(
    const Region& r, KernelError* err = nullptr) noexcept;

/// Material of region R = O \\ H united with a simple polygon C:
///   (O union C) minus the union over i of (H_i minus C).
/// Holes shrink by C (each H_i \\ C may split, vanish, or become an
/// annulus). O union C may itself enclose a void, for example when C
/// is a bracket whose two arms cross the outer boundary; each such void
/// is a hole of its united component. Residual outers are hole
/// fragments of the united component that contains O (every H_i lies in
/// O, and O lies in one component; the assignment never samples an
/// interior point, so a fragment of any valid width is kept); residual
/// holes are C-parts that
/// lived inside some H_i and are emitted
/// as separate island Regions (e.g. C strictly inside a hole yields
/// {O, holes including that residual} and {outer C}). Not
/// (O union C) minus (H union C), which would remove C. Empty when R or C
/// is invalid, a boolean step fails, or no single component contains every
/// vertex of O. Each returned region validates
/// with CCW outer and CW holes. If err is not null, every return writes
/// *err: None on success or a valid empty result, the validate() code
/// on invalid input, SelfIntersectingPolygon when a ring is not simple,
/// BooleanTopologyError when R is not well-formed or the union cannot
/// be traced, WorkBudgetExceeded when policy::MAX_TOPOLOGY_WORK is hit.
[[nodiscard]] std::vector<Region> region_union_polygon(const Region& r,
                                                       const Polygon2D& c,
                                                       KernelError* err = nullptr) noexcept;

} // namespace nscad::kernel

#endif // NSCAD_REGION_HPP
