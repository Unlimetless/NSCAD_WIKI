// RegionBoolean.cpp - boolean of two well-formed Regions.
//
// Fill rule: NonZeroWinding on every ring. Material is fill(outer) minus
// the union of fill(hole_i). Hole-free inputs reuse polygon_boolean.
// Otherwise every ring of both Regions is one planar arrangement.
#include "nscad/polygon_boolean.hpp"
#include "nscad/math.hpp"
#include "internal/arrangement.hpp"
#include "internal/hole_validation.hpp"
#include "internal/polygon_boolean_internal.hpp"
#include "internal/work_budget.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace nscad::kernel {

namespace {

struct RegionSideIndex {
    arrangement::RingSideIndex outer;
    std::vector<arrangement::RingSideIndex> holes;
};

[[nodiscard]] RegionSideIndex make_region_index(const Region& r) {
    RegionSideIndex index;
    index.outer = arrangement::RingSideIndex(r.outer.vertices);
    index.holes.reserve(r.holes.size());
    for (const Polygon2D& hole : r.holes) {
        index.holes.emplace_back(hole.vertices);
    }
    return index;
}

[[nodiscard]] bool material_side(const RegionSideIndex& index, const Point2D& from,
                                 const Point2D& to, bool left) noexcept {
    const arrangement::Sides outer = index.outer.sides(from, to);
    if (!(left ? outer.left : outer.right)) {
        return false;
    }
    for (const arrangement::RingSideIndex& hole : index.holes) {
        const arrangement::Sides hs = hole.sides(from, to);
        if (left ? hs.left : hs.right) {
            return false;
        }
    }
    return true;
}

[[nodiscard]] bool apply_op(PolygonBoolOp op, bool a, bool b) noexcept {
    switch (op) {
    case PolygonBoolOp::Union:
        return a || b;
    case PolygonBoolOp::Intersection:
        return a && b;
    case PolygonBoolOp::Difference:
        return a && !b;
    case PolygonBoolOp::Xor:
        return a != b;
    }
    return false;
}

void collect_rings(const Region& r, std::vector<std::vector<Point2D>>& rings) {
    rings.push_back(r.outer.vertices);
    for (const Polygon2D& hole : r.holes) {
        rings.push_back(hole.vertices);
    }
}

[[nodiscard]] RegionBoolResult from_polygon_boolean(const Region& a, const Region& b,
                                                    PolygonBoolOp op) {
    const PolyBoolResult pb = polygon_boolean(a.outer.vertices, b.outer.vertices, op);
    RegionBoolResult out;
    out.error = pb.error;
    if (pb.error != KernelError::None) {
        return out;
    }
    out.shapes = pb.shapes;
    for (Region& reg : out.shapes) {
        ensure_winding(reg);
    }
    return out;
}

[[nodiscard]] RegionBoolResult boolean_arrangement(const Region& a, const Region& b,
                                                   PolygonBoolOp op) {
    RegionBoolResult out;
    std::vector<std::vector<Point2D>> rings;
    collect_rings(a, rings);
    collect_rings(b, rings);
    arrangement::Policy policy;
    policy.kind = arrangement::Kind::Region;
    const arrangement::Graph g = arrangement::build(rings, policy);
    if (g.error != KernelError::None || g.nodes.empty() || g.edges.empty()) {
        out.error = g.error != KernelError::None
                        ? g.error
                        : (detail::budget_exceeded() ? KernelError::WorkBudgetExceeded
                                                     : KernelError::BooleanTopologyError);
        return out;
    }
    std::vector<arrangement::Half> halves;
    if (!arrangement::build_halves(g, halves)) {
        out.error = KernelError::BooleanTopologyError;
        return out;
    }
    const RegionSideIndex index_a = make_region_index(a);
    const RegionSideIndex index_b = make_region_index(b);
    std::vector<char> keep(halves.size(), 0);
    for (std::size_t i = 0; i < halves.size(); ++i) {
        const Point2D& from = g.nodes[halves[i].from];
        const Point2D& to = g.nodes[halves[i].to];
        const bool left = apply_op(op, material_side(index_a, from, to, true),
                                   material_side(index_b, from, to, true));
        const bool right = apply_op(op, material_side(index_a, from, to, false),
                                    material_side(index_b, from, to, false));
        if (left != right && left) {
            keep[i] = 1;
        }
        if (detail::budget_exceeded()) {
            out.error = KernelError::WorkBudgetExceeded;
            return out;
        }
    }
    std::vector<std::vector<Point2D>> loops;
    if (!arrangement::trace_selected_loops(g, halves, keep, loops, out.error)) {
        return out;
    }
    if (detail::budget_exceeded()) {
        out.error = KernelError::WorkBudgetExceeded;
        return out;
    }
    if (loops.empty()) {
        out.error = KernelError::None;
        return out;
    }
    KernelError error = KernelError::None;
    out.shapes = arrangement::nest_loops(std::move(loops), error);
    if (detail::budget_exceeded()) {
        out.shapes.clear();
        out.error = KernelError::WorkBudgetExceeded;
        return out;
    }
    out.error = error;
    if (error != KernelError::None) {
        out.shapes.clear();
    }
    return out;
}

}  // namespace

RegionBoolResult region_boolean(const Region& a, const Region& b, PolygonBoolOp op) noexcept {
    detail::WorkBudget local;
    const bool nested = detail::current_budget() != nullptr;
    detail::BudgetScope scope(nested ? *detail::current_budget() : local);

    RegionBoolResult out;
    const KernelError a_err = internal::check_region(a);
    if (a_err != KernelError::None) {
        out.error = a_err;
        return out;
    }
    const KernelError b_err = internal::check_region(b);
    if (b_err != KernelError::None) {
        out.error = b_err;
        return out;
    }
    if (detail::budget_exceeded()) {
        out.error = KernelError::WorkBudgetExceeded;
        return out;
    }
    if (a.holes.empty() && b.holes.empty()) {
        return from_polygon_boolean(a, b, op);
    }
    return boolean_arrangement(a, b, op);
}

}  // namespace nscad::kernel
