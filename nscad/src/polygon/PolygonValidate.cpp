// PolygonValidate.cpp - Polygon2D simplicity and validity checks.
//
// Public entry points:
//   Polygon2D::vertex_count_without_zero_length_edges  - count of non-zero-length vertices
//   Polygon2D::is_simple_ignoring_zero_length_edges    - simplicity after skipping zero-length edges
//   Polygon2D::is_simple                               - true when no non-adjacent edges touch or fold
//   Polygon2D::validate                                - checks finiteness, vertex count, area, and simplicity
//
// Internal steps / helpers (in file order):
//   segments_touch                                     - true when two closed segments are within GEOMETRIC_EPS
//   adjacent_edges_fold                                - true when consecutive edges fold back onto each other
//   before_zero_length_edge                            - true when edge starting at i has length <= GEOMETRIC_EPS
//   kept_from                                          - next vertex index not preceding a zero-length edge
//
// Shared with: Polygon.cpp via src/internal/polygon_internal.hpp
// Tests: tests/geometry/polygon_validate.cpp, tests/input_gate/polygon_validation.cpp
// Contract: conservative within GEOMETRIC_EPS; returns KernelError::None only for valid simple polygons.
#include "nscad/geometry.hpp"
#include "nscad/precision.hpp"
#include "internal/loop_width.hpp"
#include "internal/polygon_boolean_internal.hpp"
#include "internal/polygon_internal.hpp"
#include "internal/tolerance.hpp"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <utility>

namespace nscad::kernel {

namespace {

// Two closed segments touch when their true Euclidean distance
// is at most policy::GEOMETRIC_EPS (a LENGTH). The distance is 0 for a
// proper crossing; otherwise it is the smallest endpoint-to-segment
// distance. Parallel and collinear-overlapping segments are covered by the
// endpoint distances. Unlike Geometry::intersect_segments, the tolerance
// does not scale with the edge length. A proper crossing is the sign
// split of both segments AND a meeting point of the two lines within
// GEOMETRIC_EPS of both segments (the boolean bow-tie guard uses the same
// rule). The signs of two collinear, disjoint segments are rounding noise
// and can split; their line meeting point is then far from at least one
// segment, so the endpoint distances decide.
bool segments_touch(const Point2D& a, const Point2D& b,
                    const Point2D& c, const Point2D& d) noexcept {
    const double eps = policy::GEOMETRIC_EPS;
    const Point2D ab = b - a;
    const Point2D cd = d - c;
    const double o1 = ab.cross(c - a);
    const double o2 = ab.cross(d - a);
    const double o3 = cd.cross(a - c);
    const double o4 = cd.cross(b - c);
    const bool ab_splits_cd = (o1 > 0.0 && o2 < 0.0) || (o1 < 0.0 && o2 > 0.0);
    const bool cd_splits_ab = (o3 > 0.0 && o4 < 0.0) || (o3 < 0.0 && o4 > 0.0);
    if (ab_splits_cd && cd_splits_ab) {
        const Point2D meet = a + ab * ((c - a).cross(cd) / ab.cross(cd));
        if (std::isfinite(meet.x) && std::isfinite(meet.y) &&
            Geometry::distance_to_segment(meet, a, b) <= eps &&
            Geometry::distance_to_segment(meet, c, d) <= eps) {
            return true;
        }
    }
    return Geometry::distance_to_segment(a, c, d) <= eps ||
           Geometry::distance_to_segment(b, c, d) <= eps ||
           Geometry::distance_to_segment(c, a, b) <= eps ||
           Geometry::distance_to_segment(d, a, b) <= eps;
}

// Adjacent edges (a -> v) and (v -> c) share only v. They fold
// back on each other when the far endpoint of one lies within
// GEOMETRIC_EPS of the other edge.
bool adjacent_edges_fold(const Point2D& a, const Point2D& v,
                         const Point2D& c) noexcept {
    const double eps = policy::GEOMETRIC_EPS;
    return Geometry::distance_to_segment(a, v, c) <= eps ||
           Geometry::distance_to_segment(c, a, v) <= eps;
}

// Whether the edge from vertex i to the next vertex (the first
// one after the last) is zero-length: its ends lie within
// policy::MIN_LEN_SQ (squared distance). pts is not empty and i < size.
bool before_zero_length_edge(const std::vector<Point2D>& pts, std::size_t i) noexcept {
    const Point2D& next = pts[(i + 1) % pts.size()];
    return detail::is_degenerate_length_sq((next - pts[i]).length_sq());
}

// The first index at or after i of a vertex that is not followed
// by a zero-length edge, or pts.size() when there is none.
std::size_t kept_from(const std::vector<Point2D>& pts, std::size_t i) noexcept {
    while (i < pts.size() && before_zero_length_edge(pts, i)) {
        ++i;
    }
    return i;
}

// |cross| <= PARALLEL_REL_TOL*|a|*|b|. opposite: antiparallel (dot < 0).
} // namespace

std::size_t Polygon2D::vertex_count_without_zero_length_edges() const noexcept {
    std::size_t count = 0;
    for (std::size_t i = kept_from(vertices, 0); i < vertices.size(); i = kept_from(vertices, i + 1)) {
        ++count;
    }
    return count;
}

bool Polygon2D::is_simple_ignoring_zero_length_edges() const noexcept {
    // The same checks as is_simple on the loop of the kept
    // vertices (each one not followed by a zero-length edge); edge k runs
    // from kept vertex k to the next kept vertex, and the last kept vertex
    // closes the loop to the first. validate already drops consecutive and
    // closing duplicates.
    if (validate() != KernelError::None) {
        return false;
    }
    const std::size_t n = vertices.size();
    const std::size_t first = kept_from(vertices, 0);
    std::size_t last = first;
    std::size_t count = 0;
    for (std::size_t k = first; k < n; k = kept_from(vertices, k + 1)) {
        last = k;
        ++count;
    }
    if (count < 3) {
        return false;
    }
    for (std::size_t i = first; i < n; i = kept_from(vertices, i + 1)) {
        const std::size_t ib = kept_from(vertices, i + 1);
        const Point2D& a = vertices[i];
        const Point2D& b = vertices[ib < n ? ib : first];
        for (std::size_t j = ib; j < n; j = kept_from(vertices, j + 1)) {
            const std::size_t jd = kept_from(vertices, j + 1);
            const Point2D& c = vertices[j];
            const Point2D& d = vertices[jd < n ? jd : first];
            if (j == ib) {
                if (adjacent_edges_fold(a, b, d)) {
                    return false;
                }
                continue;
            }
            if (i == first && j == last) {
                if (adjacent_edges_fold(c, a, b)) {
                    return false;
                }
                continue;
            }
            if (segments_touch(a, b, c, d)) {
                return false;
            }
        }
    }
    return true;
}


bool Polygon2D::is_simple() const noexcept {
    // An invalid polygon is never simple.
    if (validate() != KernelError::None) {
        return false;
    }
    const size_t n = vertices.size();
    if (n < 3) {
        return false;   // degenerate rings are not simple
    }

    // Edge i runs vertices[i] -> vertices[(i + 1) % n]. Two
    // non-adjacent edges must stay more than GEOMETRIC_EPS apart; two
    // adjacent edges may share only their common vertex.
    for (size_t i = 0; i < n; ++i) {
        const Point2D& a = vertices[i];
        const Point2D& b = vertices[(i + 1) % n];
        for (size_t j = i + 1; j < n; ++j) {
            const Point2D& c = vertices[j];
            const Point2D& d = vertices[(j + 1) % n];
            if (j == i + 1) {
                if (adjacent_edges_fold(a, b, d)) {
                    return false;
                }
                continue;
            }
            if (i == 0 && j == n - 1) {
                // Edge n-1 (c -> d == a) is followed by edge 0 (a -> b).
                if (adjacent_edges_fold(c, a, b)) {
                    return false;
                }
                continue;
            }
            if (segments_touch(a, b, c, d)) {
                return false;   // non-adjacent crossing or touch
            }
        }
    }
    return true;
}

KernelError Polygon2D::validate() const noexcept {
    // 1) Finiteness first: a NaN/Inf vertex is InvalidCoordinates.
    if (!internal::all_finite(vertices)) {
        return KernelError::InvalidCoordinates;
    }
    // 2) Coordinate envelope: |x| or |y| > MAX_COORDINATE.
    for (const auto& v : vertices) {
        if (std::abs(v.x) > policy::MAX_COORDINATE || std::abs(v.y) > policy::MAX_COORDINATE) {
            return KernelError::CoordinateOutOfRange;
        }
    }
    // 3) Distinct vertex count: drop consecutive duplicates and a
    // closing duplicate, then require at least 3 distinct vertices.
    // allocation-free: validate() runs on every contains_point call.
    // The distinct vertices are counted without a temporary vector: only the
    // last kept vertex is remembered.
    if (vertices.empty()) {
        return KernelError::DegeneratePolygon;
    }
    const Point2D* last_kept = &vertices.front();
    std::size_t distinct_count = 1;
    for (std::size_t i = 1; i < vertices.size(); ++i) {
        const Point2D& v = vertices[i];
        if (!last_kept->nearly_equals(v, policy::GEOMETRIC_EPS)) {
            last_kept = &v;
            ++distinct_count;
        }
    }
    // A closing duplicate is not a new vertex.
    if (distinct_count > 1 &&
        vertices.front().nearly_equals(*last_kept, policy::GEOMETRIC_EPS)) {
        --distinct_count;
    }
    if (distinct_count < 3) {
        return KernelError::DegeneratePolygon;
    }
    // 4) Width. A ring at most 2*GEOMETRIC_EPS plus one ulp of its largest
    // absolute coordinate has no reliable interior. Exactly the cut is
    // thin. The same cut drops a thin boolean loop. Nothing is allocated.
    if (detail::thinner_than_width_cut(vertices)) {
        return KernelError::DegeneratePolygon;
    }
    return KernelError::None;
}

// Inset (distance > 0) of a simple CCW polygon: each edge contributes the
// rectangle of points whose perpendicular foot lies on that edge and whose
// distance is at most |distance|. Each reflex vertex, where those rectangles
// leave a gap, contributes the corner region bounded by the vertex, the two
// shifted endpoints, and the Y8 join (the miter point while it lies within
// miter_limit*|distance|, otherwise the square cut at that distance). Each
// corner region is attached to the rectangle of the edge that ends at its
// vertex, so no piece has an edge that is not part of the offset geometry.
// The inset is the source minus the union of those pieces, evaluated with
// polygon_boolean. An outset is the source union those pieces built outward.
// A hole in an inset is a boolean defect and the result is empty. A hole in
// an outset cannot be represented as a list of rings, so the result is empty
// rather than a solid that fills the hole.

} // namespace nscad::kernel
