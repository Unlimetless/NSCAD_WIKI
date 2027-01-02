// NSCAD 2D CAD Kernel - block resolution and resolve walks.
#include "nscad/database.hpp"
#include "nscad/entities.hpp"
#include "nscad/geometry.hpp"
#include "nscad/limits.hpp"
#include "nscad/transform2d.hpp"
#include "nscad/attribute.hpp"
#include "internal/block_resolve.hpp"
#include <algorithm>
#include <cstddef>
#include <vector>

namespace nscad::kernel {

namespace {

// policy::MAX_RESOLVE_DEPTH and policy::MAX_EXPLODE_DEPTH live in
// nscad/limits.hpp (shared with the explode walker; the old local 32 cap
// diverged from policy::MAX_EXPLODE_DEPTH = 64).

// Shared resolve walker (depth-first, cycle-safe, budget-capped).
// Primitive sub-entities are transformed through `m` (local affine
// + inherited) and reported through `emit`. Nested inserts recurse with the
// composed affine until max_depth.
// Resolve cost of one sub-entity: its vertex count (polyline
// points, leader tips, hatch boundary loop vertices), at least one unit.
// A 5000-vertex polyline must cost 5000 units, not one like a line.
std::size_t resolve_cost(const CadEntity& e) noexcept {
    std::size_t v = 0;
    if (const PolylineData* poly = e.try_as<PolylineData>()) v += poly->points.size();
    if (const LeaderData* leader = e.try_as<LeaderData>()) {
        v += leader->points.size();
        v += leader->leader_tips.size();
    }
    if (const HatchKernel* hatch = e.try_as<HatchKernel>()) {
        for (const auto& loop : hatch->boundary_loops) {
            v += loop.outer.vertices.size();
            for (const auto& hole : loop.holes) v += hole.vertices.size();
        }
        for (const auto& loop : hatch->curve_loops) {
            v += loop.outer.vertices.size();
            for (const auto& hole : loop.holes) v += hole.vertices.size();
        }
    }
    return v > 0 ? v : 1;
}

// Not a template any more and no CadEntity in the frame: a
// nested INSERT is passed by const reference together with its effective
// inherited attributes (`inh`), and every resolved entity is built in
// detail::emit_resolved (another translation unit). The emit callback is
// type-erased once by the caller, so this recursive frame only holds the
// composed affine, the inherited attributes and loop state.
void resolve_walk(const CadDatabase& db, const CadEntity& ins,
                  const detail::InheritedAttrs& inh,
                  const Transform2D& parent,
                  std::size_t depth, std::size_t max_depth,
                  ResolveBudget& budget,
                  const CadDatabase::EntityVisitor& emit) {
    if (depth > max_depth) {
        // A depth cut drops geometry: report it like a budget
        // overflow (same rule as expand_block_corners).
        budget.overflow = true;
        return;
    }
    if (!budget.try_consume()) {
        return;
    }
    const CadBlock* blk = db.get_block(ins.block_name());
    if (blk == nullptr) {
        return;
    }
    const Transform2D m = parent * Transform2D::from_block_insert(ins, *blk);
    for (const auto& sub : blk->entities) {
        if (sub.type() == EntityType::Insert) {
            // The sub INSERT itself supplies block_name, the
            // placement and attribute_values; only the inherited attributes
            // differ, and they travel in inherit_nested's result.
            resolve_walk(db, sub, detail::inherit_nested(sub, inh), m,
                         depth + 1, max_depth, budget, emit);
        } else {
            if (!budget.try_consume(resolve_cost(sub))) {
                return;
            }
            detail::emit_resolved(sub, m, inh, emit);
        }
    }

    // ATTRIB instances render as text on top of the block content:
    // local-space texts flow through the same affine transform + inheritance
    // pipeline as sub-entities, so visit_insert / explode_insert /
    // explode_insert_all all stay consistent for free.
    if (!ins.attribute_values().empty()) {
        for (const CadEntity& attr_text :
             attribute_ops::explode_attributes_to_text(ins.attribute_values(), *blk)) {
            if (!budget.try_consume()) {
                return;
            }
            detail::emit_resolved(attr_text, m, inh, emit);
        }
    }
}

// Recursive, allocation-free INSERT bounds expansion:
// Corners of each sub-entity's local AABB transformed through the composed affine.
// The budget is charged once per SUB-ENTITY (not once per block
// visit), the same rule as resolve_walk: the work is visits x entities, so a
// large block inserted many times must still be bounded by the budget.
// Depth overflow sets budget.overflow, so the caller applies the
// containment fallback and flags bounds_overflow_ instead of dropping the
// geometry silently.
void expand_block_corners(const CadBlock& blk, const CadDatabase& db,
                          const Transform2D& m, std::size_t depth,
                          ResolveBudget& budget, Bounds2D& out) {
    if (depth > policy::MAX_RESOLVE_DEPTH) {
        // Depth overflow is reported like budget overflow, so the
        // caller adds the insert point and flags bounds_overflow_.
        budget.overflow = true;
        return;
    }
    for (const auto& sub : blk.entities) {
        // one unit per INSERT, vertex count per other sub-entity
        const std::size_t cost =
            (sub.type() == EntityType::Insert) ? std::size_t{1} : resolve_cost(sub);
        if (!budget.try_consume(cost)) {
            return;
        }
        if (sub.type() == EntityType::Insert) {
            const CadBlock* nested = db.get_block(sub.block_name());
            if (nested == nullptr) {
                out.expand(sub.insert_pt());
                continue;
            }
            expand_block_corners(*nested, db,
                                 m * Transform2D::from_block_insert(sub, *nested),
                                 depth + 1, budget, out);
        } else {
            const Bounds2D lb = db.entity_bounds(sub);
            if (!lb.is_empty()) {
                out.expand(m.transform_bounds(lb));
            }
        }
    }
}

} // anonymous namespace

void CadDatabase::visit_insert(const CadEntity& insert_ent,
                               const EntityVisitor& visitor,
                               std::size_t depth, bool* truncated) const {
    if (truncated != nullptr) { *truncated = false; }
    if (insert_ent.type() != EntityType::Insert) {
        last_error_ = KernelError::InvalidEntityType;
        return;
    }
    if (!visitor) {
        last_error_ = KernelError::InvalidCallback;
        return;
    }
    last_error_ = KernelError::None;
    ResolveBudget budget{resolve_budget_};
    // The visitor is already type-erased: it is passed straight on.
    resolve_walk(*this, insert_ent, detail::inherited_from_insert(insert_ent),
                 Transform2D::identity(), depth, policy::MAX_RESOLVE_DEPTH, budget, visitor);
    if (budget.overflow) {
        last_error_ = KernelError::ResolveBudgetExceeded;
    }
    if (truncated != nullptr) { *truncated = budget.overflow; }
}

std::vector<CadEntity> CadDatabase::explode_insert(const CadEntity& insert_ent,
                                                   std::size_t max_depth,
                                                   bool* truncated) const {
    if (truncated != nullptr) { *truncated = false; }
    if (insert_ent.type() != EntityType::Insert) {
        last_error_ = KernelError::InvalidEntityType;
        return {};
    }
    last_error_ = KernelError::None;
    const std::size_t capped_depth =
        (max_depth < policy::MAX_EXPLODE_DEPTH) ? max_depth : policy::MAX_EXPLODE_DEPTH;
    ResolveBudget budget{resolve_budget_};
    std::vector<CadEntity> out;
    // Type-erased once here, not once per recursion level.
    const EntityVisitor collect = [&out](const CadEntity& resolved) { out.push_back(resolved); };
    resolve_walk(*this, insert_ent, detail::inherited_from_insert(insert_ent),
                 Transform2D::identity(), 0, capped_depth, budget, collect);
    if (budget.overflow) {
        last_error_ = KernelError::ResolveBudgetExceeded;
    }
    if (truncated != nullptr) { *truncated = budget.overflow; }
    return out;
}

std::vector<CadEntity> CadDatabase::explode_insert_all(const CadEntity& insert_ent,
                                                       std::size_t max_depth) const {
    return explode_insert(insert_ent, max_depth, nullptr);
}

void CadDatabase::expand_insert_bounds(const CadEntity& ins, Bounds2D& out) const noexcept {
    ResolveBudget budget{resolve_budget_};
    expand_insert_bounds(ins, out, budget);
    if (budget.overflow) {
        bounds_overflow_ = true;
    }
}

void CadDatabase::expand_insert_bounds(const CadEntity& ins, Bounds2D& out,
                                       ResolveBudget& budget) const noexcept {
    const CadBlock* blk = get_block(ins.block_name());
    if (blk == nullptr) {
        out.expand(ins.insert_pt());
        return;
    }
    expand_block_corners(*blk, *this, Transform2D::from_block_insert(ins, *blk), 0, budget, out);
    if (budget.overflow) {
        out.expand(ins.insert_pt());   // flagged containment fallback
    }
}

} // namespace nscad::kernel
