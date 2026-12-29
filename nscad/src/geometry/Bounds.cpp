// NSCAD 2D CAD Kernel - Bounds2D AABB operations (SRP: one file, one
// responsibility - the geometry of axis-aligned bounding boxes).
// Owns expand, intersects, contains, reset, and similar primitive ops
// on Bounds2D. Database-level bounds CACHE lives in src/database/DatabaseBounds.cpp.
#include "nscad/geometry.hpp"
#include "nscad/precision.hpp"
#include <algorithm>
#include <cmath>

namespace nscad::kernel {

namespace {

[[nodiscard]] bool corners_finite(const Bounds2D& box) noexcept {
    return std::isfinite(box.min_pt.x) && std::isfinite(box.min_pt.y) &&
           std::isfinite(box.max_pt.x) && std::isfinite(box.max_pt.y);
}

} // namespace

Bounds2D::Bounds2D(const Point2D& p1, const Point2D& p2) noexcept
    : min_pt{std::min(p1.x, p2.x), std::min(p1.y, p2.y)},
      max_pt{std::max(p1.x, p2.x), std::max(p1.y, p2.y)},
      empty{false} {
    // non-finite corner -> empty box, same rule as expand(); a NaN box must never intersect everything
    if (!std::isfinite(p1.x) || !std::isfinite(p1.y) ||
        !std::isfinite(p2.x) || !std::isfinite(p2.y)) {
        min_pt = {0.0, 0.0};
        max_pt = {0.0, 0.0};
        empty = true;
    }
}

void Bounds2D::expand(const Point2D& pt) noexcept {
    // a non-finite point is ignored so one NaN cannot poison every bounds consumer
    if (!std::isfinite(pt.x) || !std::isfinite(pt.y)) return;
    if (empty) {
        min_pt = pt;
        max_pt = pt;
        empty = false;
        return;
    }
    min_pt.x = std::min(min_pt.x, pt.x);
    min_pt.y = std::min(min_pt.y, pt.y);
    max_pt.x = std::max(max_pt.x, pt.x);
    max_pt.y = std::max(max_pt.y, pt.y);
}

void Bounds2D::expand(const Bounds2D& other) noexcept {
    // Match the constructor: a non-finite corner is not a box and is not merged.
    if (other.empty || !corners_finite(other)) {
        return;
    }
    if (empty) {
        *this = other;
        return;
    }
    expand(other.min_pt);
    expand(other.max_pt);
}

// Containment/intersection tests use policy::GEOMETRIC_EPS (1 um coordinate envelope contract)
// safely above the double-precision floating-point noise floor across the entire coordinate grid.
bool Bounds2D::contains(const Point2D& pt) const noexcept {
    if (empty || !corners_finite(*this)) {
        return false;
    }
    return pt.x >= min_pt.x - policy::GEOMETRIC_EPS && pt.x <= max_pt.x + policy::GEOMETRIC_EPS &&
           pt.y >= min_pt.y - policy::GEOMETRIC_EPS && pt.y <= max_pt.y + policy::GEOMETRIC_EPS;
}

bool Bounds2D::contains(const Bounds2D& other) const noexcept {
    if (empty || other.empty || !corners_finite(*this) || !corners_finite(other)) {
        return false;
    }
    return other.min_pt.x >= min_pt.x - policy::GEOMETRIC_EPS && other.max_pt.x <= max_pt.x + policy::GEOMETRIC_EPS &&
           other.min_pt.y >= min_pt.y - policy::GEOMETRIC_EPS && other.max_pt.y <= max_pt.y + policy::GEOMETRIC_EPS;
}

bool Bounds2D::intersects(const Bounds2D& other) const noexcept {
    if (empty || other.empty || !corners_finite(*this) || !corners_finite(other)) {
        return false;
    }
    if (max_pt.x < other.min_pt.x - policy::GEOMETRIC_EPS || min_pt.x > other.max_pt.x + policy::GEOMETRIC_EPS) {
        return false;
    }
    if (max_pt.y < other.min_pt.y - policy::GEOMETRIC_EPS || min_pt.y > other.max_pt.y + policy::GEOMETRIC_EPS) {
        return false;
    }
    return true;
}

} // namespace nscad::kernel
