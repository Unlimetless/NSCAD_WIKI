// PolygonBoolean.cpp - Analytical 2D CSG boolean operations (Union, Intersection, Difference, Xor).
//
// Public entry points:
//   polygon_boolean          - evaluates Union, Intersection, Difference, or Xor on two polygons
//
// Shared with: src/boolean/ArrangementGraph.cpp, ArrangementWinding.cpp,
// and ArrangementTrace.cpp via src/internal/arrangement.hpp
// Tests: tests/geometry/boolean_basics.cpp, tests/boolean/coincidence_predicate_contract.cpp, tests/boolean/eps_boundary_contract.cpp
// Contract: never a wrong result; may return empty
#include "nscad/polygon_boolean.hpp"
#include "internal/arrangement.hpp"
#include "internal/polygon_boolean_internal.hpp"
#include "internal/work_budget.hpp"

#include <span>
#include <vector>

namespace nscad::kernel {

namespace {

[[nodiscard]] KernelError validate_span(std::span<const Point2D> poly) noexcept {
    return Polygon2D(std::vector<Point2D>(poly.begin(), poly.end())).validate();
}

}  // namespace

PolyBoolResult polygon_boolean(
    std::span<const Point2D> subject,
    std::span<const Point2D> clip,
    PolygonBoolOp op) noexcept {

    detail::WorkBudget local;
    const bool nested = detail::current_budget() != nullptr;
    detail::BudgetScope scope(nested ? *detail::current_budget() : local);

    PolyBoolResult empty_res;
    auto budget_fail = [&]() {
        PolyBoolResult over;
        over.error = KernelError::WorkBudgetExceeded;
        return over;
    };

    const KernelError subject_err = validate_span(subject);
    if (subject_err != KernelError::None) {
        empty_res.error = subject_err;
        return empty_res;
    }
    const KernelError clip_err = validate_span(clip);
    if (clip_err != KernelError::None) {
        empty_res.error = clip_err;
        return empty_res;
    }

    const auto S = internal::normalize_ccw(subject);
    const auto C = internal::normalize_ccw(clip);

    if (arrangement::ring_self_intersects(S) || arrangement::ring_self_intersects(C)) {
        if (detail::budget_exceeded()) {
            return budget_fail();
        }
        empty_res.error = KernelError::SelfIntersectingPolygon;
        return empty_res;
    }
    if (detail::budget_exceeded()) {
        return budget_fail();
    }

    return arrangement::polygon_boolean_arranged(S, C, op);
}

}  // namespace nscad::kernel
