// NSCAD 2D CAD Kernel - the loops of an associative hatch (SRP: one file,
// one responsibility - the rebuild function f from boundaries to loops).
// f nests the loops by containment: the depth of a loop is the
// number of other loops that contain it. A loop of even depth is a
// counter-clockwise outer loop, one of odd depth a clockwise hole of its
// nearest container (depth one less). The winding number is then 1 in the
// region and 0 in every hole, so EvenOdd and NonZero fill the same region.
// Loops that cross or come within GEOMETRIC_EPS have no such nesting
// (SelfIntersectingPolygon).
//
// rings_meet keeps the hatch distance_to_segment rule. HoleValidation
// uses coincident + overlap + intersect_segments. Both already share
// sweep_cross_pairs for candidate generation.
//
// When any boundary has an arc, f also stores the exact line+arc
// rings in curve_loops. A straight hatch leaves curve_loops empty.
#include "nscad/entities.hpp"
#include "nscad/geometry.hpp"
#include "nscad/precision.hpp"
#include "nscad/polygon_boolean.hpp"
#include "internal/hatch_curve.hpp"
#include "internal/refint.hpp"
#include "internal/segment_sweep.hpp"
#include "internal/work_budget.hpp"
#include <algorithm>
#include <cstddef>
#include <utility>
#include <vector>

namespace nscad::kernel::detail {

namespace {

bool rings_meet(const std::vector<Point2D>& a, const std::vector<Point2D>& b) noexcept {
    std::vector<SweepSegment> sa = ring_sweep_segments(a);
    std::vector<SweepSegment> sb = ring_sweep_segments(b);
    std::vector<std::pair<std::size_t, std::size_t>> cand;
    if (!::nscad::kernel::detail::sweep_cross_pairs(sa, sb, policy::GEOMETRIC_EPS, cand)) {
        return true;
    }
    for (const auto& pair : cand) {
        if (!charge_work()) {
            return true;
        }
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

bool same_ring(Polygon2D given, const Polygon2D& want, bool hole) {
    given.ensure_ccw();
    if (hole) std::reverse(given.vertices.begin(), given.vertices.end());
    const std::size_t n = want.size();
    for (std::size_t k = 0; k < n && given.size() == n; ++k) {
        if (!charge_work()) {
            return false;
        }
        std::size_t i = 0;
        while (i < n && Geometry::distance(given[(i + k) % n], want[i]) <= policy::GEOMETRIC_EPS) ++i;
        if (i == n) return true;
    }
    return false;
}

template <typename T, typename Same>
bool matched(const std::vector<T>& given, const std::vector<T>& want, Same same) {
    std::vector<bool> used(want.size(), false);
    for (const T& g : given) {
        if (!charge_work()) {
            return false;
        }
        std::size_t j = 0;
        while (j < want.size() && (used[j] || !same(g, want[j]))) ++j;
        if (j == want.size()) return false;
        used[j] = true;
    }
    return given.size() == want.size();
}

KernelError hatch_fail() noexcept {
    return budget_exceeded() ? KernelError::WorkBudgetExceeded
                             : KernelError::SelfIntersectingPolygon;
}

KernelError build_hatch_loops(const std::vector<const CadEntity*>& boundaries,
                              std::vector<PolygonWithHoles>& loops,
                              std::vector<CurveRegion>& curves) {
    const std::size_t n = boundaries.size();
    std::vector<Polygon2D> rings;
    std::vector<BulgeRing> curve_rings;
    rings.reserve(n);
    curve_rings.reserve(n);
    for (const CadEntity* b : boundaries) {
        if (b == nullptr || !is_hatch_boundary(*b)) return KernelError::InvalidEntityProperty;
        rings.emplace_back(Geometry::tessellate_polyline(b->points(), b->bulges(), true));
        if (const KernelError err = rings.back().validate(); err != KernelError::None) return err;
        if (const KernelError err = detail::hatch_loop_vertex_cap_error(rings.back()); err != KernelError::None) return err;
        if (!rings.back().is_simple()) return hatch_fail();
        BulgeRing curve;
        curve.vertices = b->points();
        curve.bulges = b->bulges();
        pad_ring_bulges(curve);
        curve_rings.push_back(std::move(curve));
    }
    for (std::size_t i = 0; i < n; ++i) {
        for (std::size_t j = i + 1; j < n; ++j) {
            if (!charge_work()) return KernelError::WorkBudgetExceeded;
            if (rings_meet(rings[i].vertices, rings[j].vertices)) return hatch_fail();
        }
    }
    const auto inside = [&rings](std::size_t i, std::size_t j) {
        return i != j && rings[j].contains_point(rings[i].vertices[0]);
    };
    std::vector<std::size_t> depth(n, 0), parent(n, 0), slot(n, 0);
    for (std::size_t i = 0; i < n; ++i) {
        for (std::size_t j = 0; j < n; ++j) {
            if (!charge_work()) return KernelError::WorkBudgetExceeded;
            if (inside(i, j)) ++depth[i];
        }
    }
    for (std::size_t i = 0; i < n; ++i) {
        for (std::size_t j = 0; j < n; ++j) {
            if (!charge_work()) return KernelError::WorkBudgetExceeded;
            parent[i] = (inside(i, j) && depth[j] + 1 == depth[i]) ? j : parent[i];
        }
    }
    std::vector<PolygonWithHoles> built;
    std::vector<CurveRegion> built_curves;
    bool any_arc = false;
    for (const bool hole : {false, true}) {
        for (std::size_t i = 0; i < n; ++i) {
            if ((depth[i] % 2 == 1) != hole) continue;
            const bool flip_ccw = rings[i].signed_area() < -policy::MIN_LEN_SQ;
            rings[i].ensure_ccw();
            if (flip_ccw) {
                reverse_bulge_ring(curve_rings[i]);
            }
            if (ring_has_arc(curve_rings[i])) {
                any_arc = true;
            }
            if (!hole) {
                slot[i] = built.size();
                built.emplace_back().outer = std::move(rings[i]);
                built_curves.emplace_back().outer = std::move(curve_rings[i]);
                continue;
            }
            std::reverse(rings[i].vertices.begin(), rings[i].vertices.end());
            reverse_bulge_ring(curve_rings[i]);
            built[slot[parent[i]]].holes.push_back(std::move(rings[i]));
            built_curves[slot[parent[i]]].holes.push_back(std::move(curve_rings[i]));
        }
    }
    loops = std::move(built);
    curves = any_arc ? std::move(built_curves) : std::vector<CurveRegion>{};
    return KernelError::None;
}

} // namespace

KernelError hatch_loops(const std::vector<const CadEntity*>& boundaries, std::vector<PolygonWithHoles>& loops) {
    const bool nested = current_budget() != nullptr;
    WorkBudget local;
    BudgetScope scope(nested ? *current_budget() : local);
    std::vector<CurveRegion> curves;
    return build_hatch_loops(boundaries, loops, curves);
}

KernelError hatch_rebuild(const std::vector<const CadEntity*>& boundaries, HatchKernel& hk) {
    const bool nested = current_budget() != nullptr;
    WorkBudget local;
    BudgetScope scope(nested ? *current_budget() : local);
    std::vector<PolygonWithHoles> loops;
    std::vector<CurveRegion> curves;
    if (const KernelError err = build_hatch_loops(boundaries, loops, curves); err != KernelError::None) {
        return err;
    }
    hk.boundary_loops = std::move(loops);
    hk.curve_loops = std::move(curves);
    return KernelError::None;
}

KernelError settle_hatch_loops(const std::vector<const CadEntity*>& boundaries, HatchKernel& hk) {
    const bool nested = current_budget() != nullptr;
    WorkBudget local;
    BudgetScope scope(nested ? *current_budget() : local);
    std::vector<PolygonWithHoles> want;
    std::vector<CurveRegion> curves;
    if (const KernelError err = build_hatch_loops(boundaries, want, curves); err != KernelError::None) {
        return err;
    }
    const auto same_hole = [](const Polygon2D& g, const Polygon2D& w) { return same_ring(g, w, true); };
    const auto same_shape = [&same_hole](const PolygonWithHoles& g, const PolygonWithHoles& w) {
        return same_ring(g.outer, w.outer, false) && matched(g.holes, w.holes, same_hole);
    };
    if (!hk.boundary_loops.empty() && !matched(hk.boundary_loops, want, same_shape)) {
        return budget_exceeded() ? KernelError::WorkBudgetExceeded
                                 : KernelError::InvalidEntityProperty;
    }
    hk.boundary_loops = std::move(want);
    hk.curve_loops = std::move(curves);
    return KernelError::None;
}

} // namespace nscad::kernel::detail
