// NSCAD 2D CAD Kernel - Formal Region Implementation
// Pure geometry helpers over Region (outer + holes). Zero database
// coupling; Polygon2D primitives do the heavy lifting.
#include "nscad/region.hpp"
#include "nscad/polygon_boolean.hpp"
#include "internal/polygon_internal.hpp"
#include "internal/work_budget.hpp"
#include <algorithm>
#include <cmath>

namespace nscad::kernel {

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
    // An invalid region, non-finite point, or non-finite/negative tolerance is never material.
    if (!std::isfinite(tol) || tol < 0.0) {
        return false;
    }
    if (validate(r) != KernelError::None) {
        return false;
    }
    if (!std::isfinite(p.x) || !std::isfinite(p.y)) {
        return false;
    }
    if (!r.outer.contains_point(p)) {
        return false;
    }
    for (const auto& h : r.holes) {
        // Inside the hole, or within `tol` of its boundary: not material.
        if (internal::polygon_contains_point(h, p, tol)) {
            return false;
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

std::vector<Region> region_union_polygon(const Region& r, const Polygon2D& c,
                                         KernelError* err) noexcept {
    // Union of well-formed R with hole-free C. Same material as
    // (O union C) minus union_i (H_i minus C).
    detail::WorkBudget local;
    const bool nested = detail::current_budget() != nullptr;
    detail::BudgetScope scope(nested ? *detail::current_budget() : local);
    auto fail = [&](KernelError code) {
        if (err != nullptr) {
            *err = code;
        }
        return std::vector<Region>{};
    };
    const KernelError r_err = validate(r);
    if (r_err != KernelError::None) {
        return fail(r_err);
    }
    const KernelError c_err = c.validate();
    if (c_err != KernelError::None) {
        return fail(c_err);
    }
    Region clip;
    clip.outer = c;
    const RegionBoolResult united = region_boolean(r, clip, PolygonBoolOp::Union);
    if (united.error != KernelError::None) {
        return fail(united.error);
    }
    if (err != nullptr) {
        *err = KernelError::None;
    }
    return united.shapes;
}

} // namespace nscad::kernel
