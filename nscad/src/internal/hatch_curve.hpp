// NSCAD 2D CAD Kernel - INTERNAL hatch line+arc loop helpers.
//
// curve_loops is the lossless hatch boundary. boundary_loops is the
// tessellated Polygon2D view used by older consumers. Straight hatches
// keep curve_loops empty.
//
// WARNING: PRIVATE HEADER. Not installed. Public API is in include/nscad/*.hpp.
#ifndef NSCAD_SRC_INTERNAL_HATCH_CURVE_HPP
#define NSCAD_SRC_INTERNAL_HATCH_CURVE_HPP

#include "nscad/geometry.hpp"
#include "nscad/hatch.hpp"
#include "nscad/precision.hpp"
#include "nscad/region.hpp"
#include "nscad/transform2d.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace nscad::kernel::detail {

[[nodiscard]] inline double ring_bulge(const BulgeRing& ring, std::size_t i) noexcept {
    return i < ring.bulges.size() ? ring.bulges[i] : 0.0;
}

inline void pad_ring_bulges(BulgeRing& ring) {
    if (ring.bulges.size() < ring.vertices.size()) {
        ring.bulges.resize(ring.vertices.size(), 0.0);
    }
}

[[nodiscard]] inline bool ring_has_arc(const BulgeRing& ring) noexcept {
    const std::size_t n = ring.vertices.size();
    if (n < 2) {
        return false;
    }
    for (std::size_t i = 0; i < n; ++i) {
        if (Geometry::bulge_kind(ring.vertices[i], ring.vertices[(i + 1) % n], ring_bulge(ring, i)) ==
            BulgeKind::Arc) {
            return true;
        }
    }
    return false;
}

[[nodiscard]] inline bool curve_loops_have_arc(const std::vector<CurveRegion>& loops) noexcept {
    for (const CurveRegion& shape : loops) {
        if (ring_has_arc(shape.outer)) {
            return true;
        }
        for (const BulgeRing& hole : shape.holes) {
            if (ring_has_arc(hole)) {
                return true;
            }
        }
    }
    return false;
}

inline void reverse_bulge_ring(BulgeRing& ring) {
    const std::size_t n = ring.vertices.size();
    if (n == 0) {
        return;
    }
    pad_ring_bulges(ring);
    std::vector<double> reversed(n, 0.0);
    for (std::size_t i = 0; i < n; ++i) {
        reversed[i] = -ring.bulges[(2 * n - 2 - i) % n];
    }
    std::reverse(ring.vertices.begin(), ring.vertices.end());
    ring.bulges = std::move(reversed);
}

[[nodiscard]] inline Polygon2D tessellate_bulge_ring(const BulgeRing& ring) {
    return Polygon2D(Geometry::tessellate_polyline(ring.vertices, ring.bulges, true));
}

[[nodiscard]] inline bool tessellate_curve_region(const CurveRegion& src, PolygonWithHoles& out) {
    out.outer = tessellate_bulge_ring(src.outer);
    if (out.outer.vertices.empty()) {
        return false;
    }
    out.holes.clear();
    out.holes.reserve(src.holes.size());
    for (const BulgeRing& hole : src.holes) {
        Polygon2D tess = tessellate_bulge_ring(hole);
        if (tess.vertices.empty()) {
            return false;
        }
        out.holes.push_back(std::move(tess));
    }
    return true;
}

[[nodiscard]] inline KernelError curve_ring_error(const BulgeRing& ring) noexcept;
[[nodiscard]] inline KernelError curve_region_error(const CurveRegion& shape) noexcept;

[[nodiscard]] inline KernelError hatch_curve_loops_error(const HatchKernel& hk) noexcept {
    for (const CurveRegion& shape : hk.curve_loops) {
        if (const KernelError err = curve_region_error(shape); err != KernelError::None) {
            return err;
        }
    }
    return KernelError::None;
}

[[nodiscard]] inline bool ring_vertices_match(const Polygon2D& a, const Polygon2D& b) noexcept {
    const std::size_t n = a.vertices.size();
    if (n != b.vertices.size() || n == 0) {
        return n == b.vertices.size();
    }
    for (std::size_t k = 0; k < n; ++k) {
        bool same = true;
        for (std::size_t i = 0; i < n; ++i) {
            if (Geometry::distance(a.vertices[(i + k) % n], b.vertices[i]) > policy::GEOMETRIC_EPS) {
                same = false;
                break;
            }
        }
        if (same) {
            return true;
        }
    }
    return false;
}

[[nodiscard]] inline bool hatch_views_match(const std::vector<PolygonWithHoles>& stored,
                                            const std::vector<PolygonWithHoles>& view) noexcept {
    if (stored.size() != view.size()) {
        return false;
    }
    for (std::size_t i = 0; i < stored.size(); ++i) {
        if (!ring_vertices_match(stored[i].outer, view[i].outer) ||
            stored[i].holes.size() != view[i].holes.size()) {
            return false;
        }
        for (std::size_t h = 0; h < stored[i].holes.size(); ++h) {
            if (!ring_vertices_match(stored[i].holes[h], view[i].holes[h])) {
                return false;
            }
        }
    }
    return true;
}

[[nodiscard]] inline KernelError tessellate_hatch_curve_view(const HatchKernel& hk,
                                                            std::vector<PolygonWithHoles>& view) {
    view.clear();
    view.reserve(hk.curve_loops.size());
    for (const CurveRegion& src : hk.curve_loops) {
        PolygonWithHoles shape;
        if (!tessellate_curve_region(src, shape)) {
            return KernelError::DegeneratePolygon;
        }
        view.push_back(std::move(shape));
    }
    return KernelError::None;
}

inline void drop_straight_curve_loops(HatchKernel& hk) noexcept {
    if (!hk.curve_loops.empty() && !curve_loops_have_arc(hk.curve_loops)) {
        hk.curve_loops.clear();
    }
}

// Validate curve_loops first. Fill boundary_loops only when it is empty.
// When both records are present they must agree; a mismatch is not repaired.
[[nodiscard]] inline KernelError prepare_hatch_curve_view(HatchKernel& hk) {
    if (hk.curve_loops.empty()) {
        return KernelError::None;
    }
    if (const KernelError err = hatch_curve_loops_error(hk); err != KernelError::None) {
        return err;
    }
    std::vector<PolygonWithHoles> view;
    if (const KernelError err = tessellate_hatch_curve_view(hk, view); err != KernelError::None) {
        return err;
    }
    if (hk.boundary_loops.empty()) {
        hk.boundary_loops = std::move(view);
    } else if (!hatch_views_match(hk.boundary_loops, view)) {
        return KernelError::InvalidEntityProperty;
    }
    drop_straight_curve_loops(hk);
    return KernelError::None;
}

// Rebuild the tessellated view from curve_loops after a curve mutation.
[[nodiscard]] inline KernelError sync_hatch_boundary_view(HatchKernel& hk) {
    if (hk.curve_loops.empty()) {
        return KernelError::None;
    }
    if (const KernelError err = hatch_curve_loops_error(hk); err != KernelError::None) {
        return err;
    }
    std::vector<PolygonWithHoles> view;
    if (const KernelError err = tessellate_hatch_curve_view(hk, view); err != KernelError::None) {
        return err;
    }
    hk.boundary_loops = std::move(view);
    drop_straight_curve_loops(hk);
    return KernelError::None;
}

inline void translate_bulge_ring(BulgeRing& ring, const Point2D& delta) noexcept {
    for (Point2D& pt : ring.vertices) {
        pt += delta;
    }
}

inline void translate_curve_loops(std::vector<CurveRegion>& loops, const Point2D& delta) noexcept {
    for (CurveRegion& shape : loops) {
        translate_bulge_ring(shape.outer, delta);
        for (BulgeRing& hole : shape.holes) {
            translate_bulge_ring(hole, delta);
        }
    }
}

inline void transform_bulge_ring(BulgeRing& ring, const Transform2D& m, bool negate_bulge) noexcept {
    for (Point2D& pt : ring.vertices) {
        pt = m.transform(pt);
    }
    if (negate_bulge) {
        pad_ring_bulges(ring);
        for (double& b : ring.bulges) {
            b = -b;
        }
    }
}

inline void transform_curve_loops(std::vector<CurveRegion>& loops, const Transform2D& m,
                                  bool negate_bulge) noexcept {
    for (CurveRegion& shape : loops) {
        transform_bulge_ring(shape.outer, m, negate_bulge);
        for (BulgeRing& hole : shape.holes) {
            transform_bulge_ring(hole, m, negate_bulge);
        }
    }
}

inline void expand_bulge_ring_bounds(Bounds2D& box, const BulgeRing& ring) noexcept {
    const std::size_t n = ring.vertices.size();
    if (n == 0) {
        return;
    }
    for (std::size_t i = 0; i < n; ++i) {
        box.expand(Geometry::arc_segment_bounds(ring.vertices[i], ring.vertices[(i + 1) % n],
                                                ring_bulge(ring, i)));
    }
}

[[nodiscard]] inline KernelError curve_ring_error(const BulgeRing& ring) noexcept {
    const std::size_t n = ring.vertices.size();
    if (n < 2) {
        return KernelError::DegeneratePolyline;
    }
    if (!ring.bulges.empty() && ring.bulges.size() != n) {
        return KernelError::InvalidEntityProperty;
    }
    for (const Point2D& pt : ring.vertices) {
        if (!std::isfinite(pt.x) || !std::isfinite(pt.y)) {
            return KernelError::InvalidCoordinates;
        }
        if (std::abs(pt.x) > policy::MAX_COORDINATE || std::abs(pt.y) > policy::MAX_COORDINATE) {
            return KernelError::CoordinateOutOfRange;
        }
    }
    for (const double b : ring.bulges) {
        if (!std::isfinite(b)) {
            return KernelError::InvalidCoordinates;
        }
    }
    if (n == 2 && !ring_has_arc(ring)) {
        return KernelError::DegeneratePolyline;
    }
    for (std::size_t i = 0; i < n; ++i) {
        const Point2D& p1 = ring.vertices[i];
        const Point2D& p2 = ring.vertices[(i + 1) % n];
        const double b = ring_bulge(ring, i);
        if (Geometry::bulge_kind(p1, p2, b) != BulgeKind::Arc) {
            continue;
        }
        const Bounds2D box = Geometry::arc_segment_bounds(p1, p2, b);
        if (box.is_empty() || !std::isfinite(box.min_pt.x) || !std::isfinite(box.min_pt.y) ||
            !std::isfinite(box.max_pt.x) || !std::isfinite(box.max_pt.y) ||
            std::abs(box.min_pt.x) > policy::MAX_COORDINATE ||
            std::abs(box.min_pt.y) > policy::MAX_COORDINATE ||
            std::abs(box.max_pt.x) > policy::MAX_COORDINATE ||
            std::abs(box.max_pt.y) > policy::MAX_COORDINATE) {
            return KernelError::CoordinateOutOfRange;
        }
    }
    const Polygon2D tess = tessellate_bulge_ring(ring);
    if (tess.vertices.size() < 3) {
        return KernelError::DegeneratePolygon;
    }
    return KernelError::None;
}

[[nodiscard]] inline KernelError curve_region_error(const CurveRegion& shape) noexcept {
    if (const KernelError err = curve_ring_error(shape.outer); err != KernelError::None) {
        return err;
    }
    for (const BulgeRing& hole : shape.holes) {
        if (const KernelError err = curve_ring_error(hole); err != KernelError::None) {
            return err;
        }
    }
    return KernelError::None;
}

} // namespace nscad::kernel::detail

#endif // NSCAD_SRC_INTERNAL_HATCH_CURVE_HPP
