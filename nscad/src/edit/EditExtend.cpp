// EditExtend.cpp - extend a Line or open Polyline endpoint to the nearest
// cutter intersection.
//
// Public entry points:
//   CadDatabase::extend_entity  - extends a Line or open Polyline endpoint
//
// Shared with: EditTrim.cpp via src/internal/edit_trim_internal.hpp
// Tests: tests/edit/edit_trim.cpp, tests/tolerance/extend_reach.cpp
// Contract: atomic via TransactionGuard; returns false with last_error() set
// on invalid/locked/missing input.
#include "nscad/database.hpp"
#include "nscad/entities.hpp"
#include "nscad/geometry.hpp"
#include "nscad/precision.hpp"
#include "internal/edit_guards.hpp"
#include "internal/edit_trim_internal.hpp"
#include "internal/tolerance.hpp"

#include <cmath>
#include <vector>

namespace nscad::kernel {

using edit_trim::collect_hits;
using edit_trim::Hit;
using edit_trim::param_on;
using edit_trim::segment_query;

bool CadDatabase::extend_entity(uint64_t id, const std::vector<uint64_t>& cutter_ids, const Point2D& pick) {
    const CadEntity* ent = get_entity(id);
    if (ent == nullptr) {
        last_error_ = KernelError::UnknownEntity;
        return false;
    }
    if (ent->type() != EntityType::Line && ent->type() != EntityType::Polyline) {
        last_error_ = KernelError::InvalidEntityType;
        return false;
    }
    if (ent->type() == EntityType::Polyline && ent->is_closed()) {
        last_error_ = KernelError::InvalidEntityType;
        return false;
    }
    if (!std::isfinite(pick.x) || !std::isfinite(pick.y)) {
        last_error_ = KernelError::InvalidCoordinates;
        return false;
    }
    if (const KernelError err = detail::edit_shape_error(*ent); err != KernelError::None) {
        last_error_ = err;
        return false;
    }

    Point2D a;
    Point2D b;
    bool at_start = true;
    if (ent->type() == EntityType::Line) {
        a = ent->start_pt();
        b = ent->end_pt();
        const double t_pick = param_on(a, b, pick);
        at_start = t_pick <= 0.5;
    } else {
        const std::size_t n = ent->points().size();
        at_start = pick.distance_to(ent->points()[0]) <= pick.distance_to(ent->points()[n - 1]);
        if (at_start) {
            a = ent->points()[0];
            b = ent->points()[1];
        } else {
            a = ent->points()[n - 2];
            b = ent->points()[n - 1];
        }
        if (detail::is_degenerate_length_sq((b - a).length_sq())) {
            last_error_ = KernelError::DegeneratePolyline;
            return false;
        }
    }

    const std::vector<Hit> hits = collect_hits(*this, segment_query(a, b), id, cutter_ids);
    const Hit* best = nullptr;
    const double len = (b - a).length();
    for (const Hit& hit : hits) {
        if (at_start) {
            if (detail::param_before_start(hit.t, len) && (best == nullptr || hit.t > best->t)) best = &hit;
        } else if (detail::param_after_end(hit.t, len) && (best == nullptr || hit.t < best->t)) {
            best = &hit;
        }
    }
    if (best == nullptr) {
        last_error_ = KernelError::NoIntersection;
        return false;
    }

    CadEntity next = *ent;
    if (next.type() == EntityType::Line) {
        if (at_start) next.start_pt() = best->point;
        else next.end_pt() = best->point;
    } else if (at_start) {
        next.points().front() = best->point;
    } else {
        next.points().back() = best->point;
    }
    TransactionGuard scope(*this);
    const bool ok = update_entity(next);
    end_op_scope(scope, ok);
    return ok;
}

} // namespace nscad::kernel
