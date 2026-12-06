// NSCAD 2D CAD Kernel - Formal Region Implementation
// Pure geometry helpers over Region (outer + holes). Zero database
// coupling; Polygon2D primitives do the heavy lifting.
#include "nscad/region.hpp"
#include "nscad/polygon_boolean.hpp"
#include "internal/polygon_boolean_internal.hpp"
#include <algorithm>
#include <cmath>

namespace nscad::kernel {

namespace {

// On the boundary: coincident with an edge, by the polygon boolean's one
// predicate (Euclidean distance to the finite segment <= GEOMETRIC_EPS).
bool on_boundary(const Polygon2D& poly, const Point2D& p) noexcept {
    const std::size_t n = poly.size();
    for (std::size_t i = 0; i < n; ++i) {
        if (internal::coincident(p, poly[i], poly[(i + 1) % n])) {
            return true;
        }
    }
    return false;
}

// Closed membership of p in a component of a boolean result: inside or
// on its outer boundary, and not strictly inside one of its holes.
bool in_component_closed(const PolygonWithHoles& sh, const Point2D& p) noexcept {
    if (!sh.outer.contains_point(p) && !on_boundary(sh.outer, p)) {
        return false;
    }
    for (const Polygon2D& h : sh.holes) {
        if (h.contains_point(p) && !on_boundary(h, p)) {
            return false;
        }
    }
    return true;
}

// The component of O union C that contains the outer O. O is connected,
// so it lies in exactly one component, and every vertex of O lies in that
// component's closure (on its boundary or inside, never in one of its
// voids: a void of O union C is outside O). Returns the index, or
// shapes.size() when no component or more than one component contains
// every vertex of O (no unique owner: the caller reports the failure).
std::size_t component_of_outer(const std::vector<PolygonWithHoles>& shapes,
                               const Polygon2D& outer) noexcept {
    const std::size_t none = shapes.size();
    if (shapes.size() == 1) {
        return 0;
    }
    std::size_t owner = none;
    for (std::size_t k = 0; k < shapes.size(); ++k) {
        bool all = true;
        for (const Point2D& v : outer.vertices) {
            if (!in_component_closed(shapes[k], v)) {
                all = false;
                break;
            }
        }
        if (all) {
            if (owner != none) {
                return none;
            }
            owner = k;
        }
    }
    return owner;
}

} // namespace

KernelError validate(const Region& r) noexcept {
    // Outer first, then every hole: first failing code wins.
    const KernelError outer_err = r.outer.validate();
    if (outer_err != KernelError::None) {
        return outer_err;
    }
    for (const auto& h : r.holes) {
        const KernelError hole_err = h.validate();
        if (hole_err != KernelError::None) {
            return hole_err;
        }
    }
    return KernelError::None;
}

bool is_point_inside(const Region& r, Point2D p, double tol) noexcept {
    // An invalid region is never material.
    if (validate(r) != KernelError::None) {
        return false;
    }
    // A non-finite query point is never material.
    if (!std::isfinite(p.x) || !std::isfinite(p.y)) {
        return false;
    }
    if (!r.outer.contains_point(p)) {
        return false;
    }
    for (const auto& h : r.holes) {
        // Inside the hole, or within `tol` of its boundary: not material.
        if (h.contains_point(p)) {
            return false;
        }
        const std::size_t n = h.vertices.size();
        for (std::size_t i = 0, j = n - 1; i < n; j = i++) {
            if (Geometry::distance_to_segment(p, h.vertices[i], h.vertices[j]) <= tol) {
                return false;
            }
        }
    }
    return true;
}

Bounds2D region_bounds(const Region& r) noexcept {
    Bounds2D b = r.outer.bounds();
    for (const auto& h : r.holes) {
        b.expand(h.bounds());
    }
    return b;
}

double signed_area(const Region& r) noexcept {
    // An invalid region reports the safe value 0.
    if (validate(r) != KernelError::None) {
        return 0.0;
    }
    // Winding-agnostic: holes subtract regardless of their orientation.
    double a = r.outer.signed_area();
    for (const auto& h : r.holes) {
        a -= std::abs(h.signed_area());
    }
    return a;
}

Region& ensure_winding(Region& r) noexcept {
    if (r.outer.signed_area() < 0.0) {
        std::reverse(r.outer.vertices.begin(), r.outer.vertices.end());
    }
    for (auto& h : r.holes) {
        if (h.signed_area() > 0.0) {
            std::reverse(h.vertices.begin(), h.vertices.end());
        }
    }
    return r;
}

std::vector<Region> decompose_into_simple_regions(const Region& r) noexcept {
    // An invalid region decomposes to an empty result.
    if (validate(r) != KernelError::None) {
        return {};
    }
    if (!r.outer.is_simple()) {
        return {};  // Complex outer: sweep-line decomposition is not yet implemented.
    }
    for (const auto& h : r.holes) {
        if (!h.is_simple()) {
            return {};  // Complex hole: same deferred contract.
        }
    }
    return {r};  // Simple region passes through unchanged.
}

std::vector<Region> region_union_polygon(const Region& r, const Polygon2D& c) {
    // (O union C) \ union_i (H_i \ C). Not (O union C) \ (H union C).
    // The holes of O union C itself are voids outside O; they stay holes.
    // Residual H_i \ C may be an annulus (outer + holes): the outer is a hole
    // fragment on some united component; each residual hole is a C-part that
    // lived inside H_i and becomes its own island Region. No rectangle
    // decomposition; every returned Region must validate.
    if (validate(r) != KernelError::None || c.validate() != KernelError::None) {
        return {};
    }
    const PolyBoolResult united = polygon_boolean(r.outer.vertices, c.vertices, PolygonBoolOp::Union);
    if (united.error != KernelError::None || united.shapes.empty()) {
        return {};
    }
    std::vector<Polygon2D> hole_frags;
    std::vector<Polygon2D> islands;
    for (const Polygon2D& hole : r.holes) {
        const PolyBoolResult shrunk =
            polygon_boolean(hole.vertices, c.vertices, PolygonBoolOp::Difference);
        if (shrunk.error != KernelError::None) {
            return {};
        }
        // Every loop polygon_boolean returns is kept: it has already
        // dropped loops no wider than 2*GEOMETRIC_EPS and loops with fewer
        // than three distinct vertices (the width rule of validate()), so
        // a small but valid hole or island is never filtered by its area.
        for (const PolygonWithHoles& sh : shrunk.shapes) {
            hole_frags.push_back(sh.outer);
            // C-parts carved out of H_i: separate island Regions.
            for (const Polygon2D& inner : sh.holes) {
                islands.push_back(inner);
            }
        }
    }
    // Every hole fragment is a part of some H_i, and H_i lies inside O, so
    // every fragment belongs to the one component that contains O. The
    // assignment is topological (by the connectedness of O), never by a
    // sampled interior point, so a fragment of any valid width is kept.
    std::size_t owner = united.shapes.size();
    if (!hole_frags.empty()) {
        owner = component_of_outer(united.shapes, r.outer);
        if (owner == united.shapes.size()) {
            return {};
        }
    }
    std::vector<Region> out;
    out.reserve(united.shapes.size() + islands.size());
    for (std::size_t k = 0; k < united.shapes.size(); ++k) {
        const PolygonWithHoles& sh = united.shapes[k];
        Region reg;
        reg.outer = sh.outer;
        // O union C encloses a void wherever C closes a loop around
        // material-free space outside O (a bracket across the outer
        // boundary). The void is a hole of the united component.
        reg.holes = sh.holes;
        if (k == owner) {
            reg.holes.insert(reg.holes.end(), hole_frags.begin(), hole_frags.end());
        }
        ensure_winding(reg);
        if (validate(reg) != KernelError::None) {
            return {};
        }
        out.push_back(std::move(reg));
    }
    for (Polygon2D& island : islands) {
        Region reg;
        reg.outer = std::move(island);
        ensure_winding(reg);
        if (validate(reg) != KernelError::None) {
            return {};
        }
        out.push_back(std::move(reg));
    }
    return out;
}

} // namespace nscad::kernel
