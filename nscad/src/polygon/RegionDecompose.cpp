// RegionDecompose.cpp - split a complex Region into simple Regions.
//
// Fill rule: NonZeroWinding on every ring. Material is fill(outer) minus
// the union of fill(hole_i). A well-formed region returns one wound copy.
// Otherwise outer and holes are one planar arrangement.
#include "nscad/region.hpp"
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

void write_err(KernelError* err, KernelError code) noexcept {
    if (err != nullptr) {
        *err = code;
    }
}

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

[[nodiscard]] std::vector<Region> decompose_arrangement(const Region& r, KernelError& error) {
    std::vector<std::vector<Point2D>> rings;
    rings.push_back(r.outer.vertices);
    for (const Polygon2D& hole : r.holes) {
        rings.push_back(hole.vertices);
    }
    arrangement::Policy policy;
    policy.kind = arrangement::Kind::Region;
    const arrangement::Graph g = arrangement::build(rings, policy);
    if (g.error != KernelError::None || g.nodes.empty() || g.edges.empty()) {
        error = g.error != KernelError::None
                    ? g.error
                    : (detail::budget_exceeded() ? KernelError::WorkBudgetExceeded
                                                 : KernelError::BooleanTopologyError);
        return {};
    }
    std::vector<arrangement::Half> halves;
    if (!arrangement::build_halves(g, halves)) {
        error = KernelError::BooleanTopologyError;
        return {};
    }
    const RegionSideIndex index = make_region_index(r);
    std::vector<char> keep(halves.size(), 0);
    for (std::size_t i = 0; i < halves.size(); ++i) {
        const Point2D& from = g.nodes[halves[i].from];
        const Point2D& to = g.nodes[halves[i].to];
        const bool left = material_side(index, from, to, true);
        const bool right = material_side(index, from, to, false);
        if (left != right && left) {
            keep[i] = 1;
        }
        if (detail::budget_exceeded()) {
            error = KernelError::WorkBudgetExceeded;
            return {};
        }
    }
    std::vector<std::vector<Point2D>> loops;
    if (!arrangement::trace_selected_loops(g, halves, keep, loops, error)) {
        return {};
    }
    if (loops.empty()) {
        error = KernelError::None;
        return {};
    }
    return arrangement::nest_loops(std::move(loops), error);
}

}  // namespace

std::vector<Region> decompose_into_simple_regions(const Region& r, KernelError* err) noexcept {
    detail::WorkBudget local;
    const bool nested = detail::current_budget() != nullptr;
    detail::BudgetScope scope(nested ? *detail::current_budget() : local);

    const KernelError valid = validate(r);
    if (valid != KernelError::None) {
        write_err(err, valid);
        return {};
    }
    if (internal::well_formed(r)) {
        if (detail::budget_exceeded()) {
            write_err(err, KernelError::WorkBudgetExceeded);
            return {};
        }
        Region copy = r;
        ensure_winding(copy);
        write_err(err, KernelError::None);
        return {std::move(copy)};
    }
    if (detail::budget_exceeded()) {
        write_err(err, KernelError::WorkBudgetExceeded);
        return {};
    }
    KernelError error = KernelError::None;
    std::vector<Region> parts = decompose_arrangement(r, error);
    if (detail::budget_exceeded()) {
        write_err(err, KernelError::WorkBudgetExceeded);
        return {};
    }
    write_err(err, error);
    if (error != KernelError::None) {
        return {};
    }
    return parts;
}

}  // namespace nscad::kernel
