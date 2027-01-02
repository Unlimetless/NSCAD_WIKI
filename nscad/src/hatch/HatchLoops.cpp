// NSCAD 2D CAD Kernel - the loops of an associative hatch (SRP: one file,
// one responsibility - the rebuild function f from boundaries to loops).
// f nests the loops by containment: the depth of a loop is the
// number of other loops that contain it. A loop of even depth is a
// counter-clockwise outer loop, one of odd depth a clockwise hole of its
// nearest container (depth one less). The winding number is then 1 in the
// region and 0 in every hole, so EvenOdd and NonZero fill the same region.
// Loops that cross or come within GEOMETRIC_EPS have no such nesting
// (SelfIntersectingPolygon).
#include "nscad/entities.hpp"
#include "nscad/geometry.hpp"
#include "nscad/precision.hpp"
#include "nscad/polygon_boolean.hpp"
#include "internal/refint.hpp"
#include "internal/segment_sweep.hpp"
#include <algorithm>
#include <cstddef>
#include <utility>
#include <vector>

namespace nscad::kernel::detail {

namespace {

// True when the closed rings a and b cross, or a vertex of one is within
// GEOMETRIC_EPS of an edge of the other (two segments that do not cross
// are at the distance of an end of one to the other).
bool rings_meet(const std::vector<Point2D>& a, const std::vector<Point2D>& b) noexcept {
    std::vector<SweepSegment> sa = ring_sweep_segments(a);
    std::vector<SweepSegment> sb = ring_sweep_segments(b);
    std::vector<std::pair<std::size_t, std::size_t>> cand;
    if (!::nscad::kernel::detail::sweep_cross_pairs(sa, sb, policy::GEOMETRIC_EPS, cand)) {
        return true;
    }
    for (const auto& pair : cand) {
        const Point2D& p1 = a[pair.first];
        const Point2D& p2 = a[(pair.first + 1) % a.size()];
        const Point2D& q1 = b[pair.second];
        const Point2D& q2 = b[(pair.second + 1) % b.size()];
        Point2D hit{0.0, 0.0};
        if (Geometry::intersect_segments(p1, p2, q1, q2, hit) ||
            Geometry::distance_to_segment(p1, q1, q2) <= policy::GEOMETRIC_EPS ||
            Geometry::distance_to_segment(q1, p1, p2) <= policy::GEOMETRIC_EPS) {
            return true;
        }
    }
    return false;
}

// True when given, turned the way f turns it (counter-clockwise,
// then reversed for a hole), has the vertices of want in the same cyclic
// order from some start vertex, each within GEOMETRIC_EPS.
bool same_ring(Polygon2D given, const Polygon2D& want, bool hole) {
    given.ensure_ccw();
    if (hole) std::reverse(given.vertices.begin(), given.vertices.end());
    const std::size_t n = want.size();
    for (std::size_t k = 0; k < n && given.size() == n; ++k) {
        std::size_t i = 0;
        while (i < n && Geometry::distance(given[(i + k) % n], want[i]) <= policy::GEOMETRIC_EPS) ++i;
        if (i == n) return true;
    }
    return false;
}

// True when each element of given matches (same) a different one of want.
template <typename T, typename Same>
bool matched(const std::vector<T>& given, const std::vector<T>& want, Same same) {
    std::vector<bool> used(want.size(), false);
    for (const T& g : given) {
        std::size_t j = 0;
        while (j < want.size() && (used[j] || !same(g, want[j]))) ++j;
        if (j == want.size()) return false;
        used[j] = true;
    }
    return given.size() == want.size();
}

} // namespace

KernelError hatch_loops(const std::vector<const CadEntity*>& boundaries, std::vector<PolygonWithHoles>& loops) {
    const std::size_t n = boundaries.size();
    std::vector<Polygon2D> rings;
    rings.reserve(n);
    for (const CadEntity* b : boundaries) {
        if (b == nullptr || !is_hatch_boundary(*b)) return KernelError::InvalidEntityProperty;
        // A bulged boundary gives the loop of its arcs.
        rings.emplace_back(Geometry::tessellate_polyline(b->points(), b->bulges(), true));
        if (const KernelError err = rings.back().validate(); err != KernelError::None) return err;
        // Equivalent to the simplicity half of hatch_loop_error: is_simple()
        // is at least as strict, because a ring with a zero-length edge is
        // never is_simple(), and both failures return SelfIntersectingPolygon.
        if (const KernelError err = detail::hatch_loop_vertex_cap_error(rings.back()); err != KernelError::None) return err;
        // A ring that crosses itself has no inside to nest by.
        if (!rings.back().is_simple()) return KernelError::SelfIntersectingPolygon;
    }
    for (std::size_t i = 0; i < n; ++i) {
        for (std::size_t j = i + 1; j < n; ++j) {
            if (rings_meet(rings[i].vertices, rings[j].vertices)) return KernelError::SelfIntersectingPolygon;
        }
    }
    // Rings that do not meet are nested or apart, so one vertex decides.
    const auto inside = [&rings](std::size_t i, std::size_t j) {
        return i != j && rings[j].contains_point(rings[i].vertices[0]);
    };
    std::vector<std::size_t> depth(n, 0), parent(n, 0), slot(n, 0);
    // inside() is bool. Counting with an int 1/0 ternary is a signed
    // conversion into depth's size_t, which -Wsign-conversion rejects.
    // Incrementing is the same count: one per containing ring, zero otherwise.
    for (std::size_t i = 0; i < n; ++i) {
        for (std::size_t j = 0; j < n; ++j) {
            if (inside(i, j)) ++depth[i];
        }
    }
    for (std::size_t i = 0; i < n; ++i) {
        for (std::size_t j = 0; j < n; ++j) parent[i] = (inside(i, j) && depth[j] + 1 == depth[i]) ? j : parent[i];
    }
    // Outer loops first, then each hole joins the shape of its parent.
    std::vector<PolygonWithHoles> built;
    for (const bool hole : {false, true}) {
        for (std::size_t i = 0; i < n; ++i) {
            if ((depth[i] % 2 == 1) != hole) continue;
            rings[i].ensure_ccw();
            if (!hole) {
                slot[i] = built.size();
                built.emplace_back().outer = std::move(rings[i]);
                continue;
            }
            std::reverse(rings[i].vertices.begin(), rings[i].vertices.end());
            built[slot[parent[i]]].holes.push_back(std::move(rings[i]));
        }
    }
    loops = std::move(built);
    return KernelError::None;
}

KernelError settle_hatch_loops(const std::vector<const CadEntity*>& boundaries, std::vector<PolygonWithHoles>& loops) {
    std::vector<PolygonWithHoles> want;
    if (const KernelError err = hatch_loops(boundaries, want); err != KernelError::None) return err;
    // Given loops are kept only if they are those of f.
    const auto same_hole = [](const Polygon2D& g, const Polygon2D& w) { return same_ring(g, w, true); };
    const auto same_shape = [&same_hole](const PolygonWithHoles& g, const PolygonWithHoles& w) {
        return same_ring(g.outer, w.outer, false) && matched(g.holes, w.holes, same_hole);
    };
    if (!loops.empty() && !matched(loops, want, same_shape)) return KernelError::InvalidEntityProperty;
    loops = std::move(want);
    return KernelError::None;
}

} // namespace nscad::kernel::detail
