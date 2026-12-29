// Polygon.cpp - Core Polygon2D measurements, winding, containment, and bounds.
//
// Public entry points:
//   Polygon2D::signed_area     - signed area via translation-invariant shoelace
//   Polygon2D::area            - non-negative area
//   Polygon2D::is_ccw          - true when signed area is above MIN_LEN_SQ
//   Polygon2D::ensure_ccw      - reverses vertices when signed area is below -MIN_LEN_SQ
//   Polygon2D::centroid        - area-weighted centroid (or vertex average when abs(area) <= MIN_LEN_SQ)
//   Polygon2D::perimeter       - closed boundary length
//   Polygon2D::contains_point  - ray-casting and boundary containment test
//   Polygon2D::bounds          - axis-aligned bounding box
//
// Internal steps / helpers (in file order):
//   internal::all_finite            - true when every vertex coordinate is finite
//   raw_signed_area                 - translation-invariant shoelace formula
//   internal::polygon_contains_point - ray-cast + boundary check with explicit tolerance
//
// Shared with: PolygonValidate.cpp and Region.cpp via src/internal/polygon_internal.hpp
// Tests: tests/geometry/polygon_basics.cpp, tests/input_gate/polygon_validation.cpp
// Contract: returns 0.0 / false / empty bounds on degenerate or non-finite input.
#include "nscad/geometry.hpp"
#include "nscad/precision.hpp"
#include "internal/polygon_internal.hpp"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <utility>

namespace nscad::kernel {

namespace internal {

// True when every vertex coordinate is finite (no NaN/Inf).
bool all_finite(const std::vector<Point2D>& pts) noexcept {
    for (const auto& p : pts) {
        if (!std::isfinite(p.x) || !std::isfinite(p.y)) {
            return false;
        }
    }
    return true;
}

} // namespace internal

namespace {

// Translation-invariant shoelace (fan around vertex 0): subtracting
// the anchor keeps intermediate magnitudes at the polygon EXTENT scale, so
// accuracy is preserved even at large coordinate magnitudes.
double raw_signed_area(const std::vector<Point2D>& pts) noexcept {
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

} // namespace

double Polygon2D::signed_area() const noexcept {
    // Safe value 0 for a non-finite vertex or fewer than 3 vertices.
    if (vertices.size() < 3 || !internal::all_finite(vertices)) {
        return 0.0;
    }
    return raw_signed_area(vertices);
}

double Polygon2D::area() const noexcept {
    // signed_area() already reports the safe value 0.
    return std::abs(signed_area());
}

bool Polygon2D::is_ccw() const noexcept {
    return signed_area() > policy::MIN_LEN_SQ;
}

void Polygon2D::ensure_ccw() noexcept {
    if (signed_area() < -policy::MIN_LEN_SQ) {
        std::reverse(vertices.begin(), vertices.end());
    }
}

Point2D Polygon2D::centroid() const noexcept {
    const size_t n = vertices.size();
    // Safe value {0,0} for a non-finite vertex or fewer than 3
    // vertices.
    if (n < 3 || !internal::all_finite(vertices)) {
        return {0.0, 0.0};
    }

    const double sa = signed_area();
    if (policy::is_zero(sa, policy::MIN_LEN_SQ)) {
        // Degenerate polygon, return vertex average
        Point2D sum{0.0, 0.0};
        for (const auto& v : vertices) {
            sum += v;
        }
        return sum / static_cast<double>(n);
    }

    // Translation-invariant centroid (relative to anchor vertex 0) - keeps
    // full precision at 8-digit coordinate magnitudes.
    const Point2D& o = vertices[0];
    double cx = 0.0;
    double cy = 0.0;
    for (size_t i = 0; i < n; ++i) {
        const size_t next = (i + 1) % n;
        const Point2D u1 = vertices[i] - o;
        const Point2D u2 = vertices[next] - o;
        const double factor = u1.cross(u2);
        cx += (u1.x + u2.x) * factor;
        cy += (u1.y + u2.y) * factor;
    }

    const double denom = 6.0 * sa;
    return o + Point2D{cx / denom, cy / denom};
}

double Polygon2D::perimeter() const noexcept {
    const size_t n = vertices.size();
    // Safe value 0 for a non-finite vertex or fewer than 3 vertices.
    if (n < 3 || !internal::all_finite(vertices)) {
        return 0.0;
    }

    double total = 0.0;
    for (size_t i = 0; i < n; ++i) {
        const size_t next = (i + 1) % n;
        total += vertices[i].distance_to(vertices[next]);
    }
    return total;
}

namespace internal {

bool polygon_contains_point(const Polygon2D& poly, const Point2D& pt,
                            double boundary_tol) noexcept {
    // An invalid polygon or invalid query/tolerance contains no point.
    if (poly.validate() != KernelError::None) {
        return false;
    }
    if (!std::isfinite(pt.x) || !std::isfinite(pt.y) ||
        !std::isfinite(boundary_tol) || boundary_tol < 0.0) {
        return false;
    }
    const size_t n = poly.vertices.size();
    if (n < 3) {
        return false;
    }

    bool inside = false;
    for (size_t i = 0, j = n - 1; i < n; j = i++) {
        if (Geometry::distance_to_segment(pt, poly.vertices[i], poly.vertices[j]) <= boundary_tol) {
            return true;
        }

        const bool yi_gt = poly.vertices[i].y > pt.y;
        const bool yj_gt = poly.vertices[j].y > pt.y;
        if (yi_gt != yj_gt) {
            const double intersect_x = poly.vertices[j].x +
                (pt.y - poly.vertices[j].y) * (poly.vertices[i].x - poly.vertices[j].x) /
                (poly.vertices[i].y - poly.vertices[j].y);
            if (pt.x < intersect_x) {
                inside = !inside;
            }
        }
    }
    return inside;
}

} // namespace internal

bool Polygon2D::contains_point(const Point2D& pt) const noexcept {
    return internal::polygon_contains_point(*this, pt, policy::GEOMETRIC_EPS);
}

Bounds2D Polygon2D::bounds() const noexcept {
    Bounds2D b;
    for (const auto& v : vertices) {
        b.expand(v);
    }
    return b;
}


} // namespace nscad::kernel
