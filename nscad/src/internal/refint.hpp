// NSCAD 2D CAD Kernel - INTERNAL reference integrity predicates.
// Invariant H, reference part: every boundary id of a hatch
// names a live entity. Used by src/database/DatabaseValidation.cpp and
// src/database/DatabaseCrud.cpp.
// That entity is a closed polyline with at least 3 vertices, or with
// 2 vertices and an arc, and no id repeats.
// src/database/CadDatabase.cpp keeps it when a boundary is removed.
// src/undo/Undo.cpp keeps it on undo and redo.
// Invariant B: the block graph is a DAG whose every edge ends at
// an existing block.
// Invariant A: every attribute value names a definition of the
// block of its insert.
// Invariant C2: every stored constraint names live entities of
// a type its kind acts on (src/constraint/Constraint.cpp).
//
// WARNING: PRIVATE HEADER. Not installed. Public API is in include/nscad/*.hpp.
#ifndef NSCAD_SRC_INTERNAL_REFINT_HPP
#define NSCAD_SRC_INTERNAL_REFINT_HPP

#include "nscad/database.hpp"
#include "nscad/limits.hpp"
#include "internal/ascii_utils.hpp"
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <map>
#include <utility>
#include <vector>

namespace nscad::kernel::detail {

// A closed curve bounds a region. A polyline does so with 3 vertices,
// or with 2 vertices when one segment is an arc. A straight closed
// pair does not. A line, an insert, a circle or a hatch cannot.
[[nodiscard]] inline bool is_hatch_boundary(const CadEntity& e) noexcept {
    if (e.type() != EntityType::Polyline || !e.is_closed()) {
        return false;
    }
    if (e.points().size() >= 3) {
        return true;
    }
    if (e.points().size() != 2 || e.bulges().size() != 2) {
        return false;
    }
    const BulgeKind a = Geometry::bulge_kind(e.points()[0], e.points()[1], e.bulges()[0]);
    const BulgeKind b = Geometry::bulge_kind(e.points()[1], e.points()[0], e.bulges()[1]);
    return a == BulgeKind::Arc || b == BulgeKind::Arc;
}

// The boundary ids of hatch against the state find(id) describes (the
// entity of that id, or nullptr), so a write can check its final state. A
// missing id is UnknownEntity. Allocates nothing.
// A repeated id, or one that is no hatch boundary, is
// InvalidEntityProperty. O(k^2) in the k ids for the repeat test.
template <typename Find>
[[nodiscard]] KernelError boundary_ids_error(const CadEntity& hatch, Find&& find) noexcept {
    if (hatch.type() != EntityType::Hatch) return KernelError::None;
    const std::vector<uint64_t>& ids = hatch.hatch().boundary_ids;
    for (std::size_t i = 0; i < ids.size(); ++i) {
        const auto end = ids.begin() + static_cast<std::ptrdiff_t>(i);
        if (std::find(ids.begin(), end, ids[i]) != end) return KernelError::InvalidEntityProperty;
        const CadEntity* b = find(ids[i]);
        if (b == nullptr) return KernelError::UnknownEntity;
        if (!is_hatch_boundary(*b)) return KernelError::InvalidEntityProperty;
    }
    return KernelError::None;
}

// The same rule against the entities stored in db.
[[nodiscard]] inline KernelError boundary_ids_error(const CadDatabase& db, const CadEntity& hatch) noexcept {
    return boundary_ids_error(hatch, [&db](uint64_t id) { return db.get_entity(id); });
}

// True when sel holds this associative hatch and every boundary, so a
// move or transform of sel rebuilds it. Boundaries alone do not: the
// hatch keeps the loops it has and stops being associative.
[[nodiscard]] inline bool hatch_rebuilds_from_selection(const CadEntity& ent, const SelectionSet& sel) noexcept {
    if (ent.type() != EntityType::Hatch || !ent.hatch().is_associative()) return false;
    if (!sel.contains(ent.id)) return false;
    for (uint64_t id : ent.hatch().boundary_ids) {
        if (!sel.contains(id)) return false;
    }
    return true;
}

// Sets slot to sel for the life of the scope.
struct RebuildScope {
    const SelectionSet*& slot;
    RebuildScope(const SelectionSet*& s, const SelectionSet& sel) noexcept : slot(s) { slot = &sel; }
    ~RebuildScope() { slot = nullptr; }
    RebuildScope(const RebuildScope&) = delete;
    RebuildScope& operator=(const RebuildScope&) = delete;
};

// The one way a hatch stops being associative (NQ3): no boundary
// ids and no flag. The loops it draws are kept.
inline void dissociate(HatchKernel& hk) noexcept {
    hk.boundary_ids.clear();
    hk.flags &= ~HATCH_ASSOCIATIVE;
}

// Sets slot, for the life of the scope, to the ids of the hatches
// of entities that name a boundary. A bulk edit adds no hatch and makes
// none associative, so these are all the hatches it can dissociate.
struct UsersScope {
    const std::vector<uint64_t>*& slot;
    std::vector<uint64_t> ids;
    UsersScope(const std::vector<uint64_t>*& s, const std::vector<CadEntity>& entities) : slot(s) {
        for (const CadEntity& e : entities) {
            if (e.type() == EntityType::Hatch && !e.hatch().boundary_ids.empty()) ids.push_back(e.id);
        }
        slot = &ids;
    }
    ~UsersScope() { slot = nullptr; }
    UsersScope(const UsersScope&) = delete;
    UsersScope& operator=(const UsersScope&) = delete;
};

// True when e is a hatch that names id as a boundary.
[[nodiscard]] inline bool hatch_uses(const CadEntity& e, uint64_t id) noexcept {
    if (e.type() != EntityType::Hatch) return false;
    const std::vector<uint64_t>& ids = e.hatch().boundary_ids;
    return std::find(ids.begin(), ids.end(), id) != ids.end();
}

// The vertex cap of one hatch loop. A stored loop and a derived
// associative ring both refuse a count above this with
// EntityLimitExceeded. Simplicity stays with the caller.
[[nodiscard]] inline KernelError hatch_loop_vertex_cap_error(const Polygon2D& loop) noexcept {
    if (loop.vertex_count_without_zero_length_edges() > policy::MAX_SIMPLE_CHECK_VERTICES) {
        return KernelError::EntityLimitExceeded;
    }
    return KernelError::None;
}

// The rebuild function f (src/hatch/HatchLoops.cpp): the loops of
// the closed polylines boundaries, nested by containment. Leaves loops
// unchanged and returns the reason when there is no such nesting.
KernelError hatch_loops(const std::vector<const CadEntity*>& boundaries, std::vector<PolygonWithHoles>& loops);

// Rebuilds tessellated boundary_loops and, when any boundary has an arc,
// exact curve_loops. Leaves hk loops unchanged on failure.
KernelError hatch_rebuild(const std::vector<const CadEntity*>& boundaries, HatchKernel& hk);

// Stores f of boundaries in hk when boundary_loops is empty, or
// returns the reason f has none (hk then stays unchanged).
// Also when boundary_loops holds the same rings (up to order, start
// vertex and orientation, each vertex within GEOMETRIC_EPS); other loops
// are InvalidEntityProperty. curve_loops is refreshed from the live
// boundaries on success.
KernelError settle_hatch_loops(const std::vector<const CadEntity*>& boundaries, HatchKernel& hk);

// Invariant H for the loops of an associative hatch e, against
// the state find(id) describes (as boundary_ids_error, checked first).
template <typename Find>
[[nodiscard]] KernelError settle_loops(CadEntity& e, Find&& find) {
    if (e.type() != EntityType::Hatch || !e.hatch().is_associative()) return KernelError::None;
    std::vector<const CadEntity*> boundaries;
    boundaries.reserve(e.hatch().boundary_ids.size());
    for (uint64_t id : e.hatch().boundary_ids) boundaries.push_back(find(id));
    return settle_hatch_loops(boundaries, e.hatch());
}

// Invariant B for blk against the table find(name) describes
// (the block of that name, or nullptr), assumed a DAG: each nested name
// exists (UnknownBlock) and no path leads back to blk.name (BlockCycle).
// The definition blk replaces is never entered, since reaching its name
// ends the walk. Each block is entered once.
template <typename Find>
[[nodiscard]] KernelError block_graph_error(const CadBlock& blk, Find&& find) {
    std::vector<const CadBlock*> todo{&blk};
    std::vector<const CadBlock*> seen;
    while (!todo.empty()) {
        const CadBlock* b = todo.back();
        todo.pop_back();
        if (std::find(seen.begin(), seen.end(), b) != seen.end()) continue;
        seen.push_back(b);
        for (const CadEntity& sub : b->entities) {
            if (sub.type() != EntityType::Insert) continue;
            if (ascii_equals_ci(sub.block_name(), blk.name)) return KernelError::BlockCycle;
            const CadBlock* next = find(sub.block_name());
            if (next == nullptr && b == &blk) return KernelError::UnknownBlock;
            if (next != nullptr) todo.push_back(next);
        }
    }
    return KernelError::None;
}

// Invariant B over a whole table (a map from name to CadBlock
// with find()): each nested name exists (UnknownBlock) and there is no
// cycle (BlockCycle). One depth-first walk; a block is done once all it
// nests is done, so meeting a block that is not done (on the walk's path)
// closes a cycle. O((V + E) log V).
template <typename Table>
[[nodiscard]] KernelError block_table_error(const Table& table) {
    std::map<const CadBlock*, bool> done;  // false: on the path
    std::vector<std::pair<const CadBlock*, std::size_t>> path;
    for (const auto& entry : table) {
        if (!done.emplace(&entry.second, false).second) continue;
        path.emplace_back(&entry.second, 0);
        while (!path.empty()) {
            const CadBlock* b = path.back().first;
            const std::size_t i = path.back().second++;
            if (i == b->entities.size()) {
                done[b] = true;
                path.pop_back();
                continue;
            }
            const CadEntity& sub = b->entities[i];
            if (sub.type() != EntityType::Insert) continue;
            const auto it = table.find(sub.block_name());
            if (it == table.end()) return KernelError::UnknownBlock;
            const auto [d, fresh] = done.emplace(&it->second, false);
            if (fresh) path.emplace_back(&it->second, 0);
            else if (!d->second) return KernelError::BlockCycle;
        }
    }
    return KernelError::None;
}

// True when an insert in blk names a block that find(name) maps
// to target.
template <typename Find>
[[nodiscard]] bool block_nests(const CadBlock& blk, const CadBlock* target, Find&& find) {
    return std::any_of(blk.entities.begin(), blk.entities.end(), [&](const CadEntity& sub) {
        return sub.type() == EntityType::Insert && find(sub.block_name()) == target;
    });
}

// Invariant A: each attribute value of an insert e names a
// definition of its block, the one find(name) describes. True when one
// does not; an insert of a missing block is left to Invariant B.
template <typename Find>
[[nodiscard]] bool orphan_value(const CadEntity& e, Find&& find) {
    if (e.type() != EntityType::Insert) return false;
    const CadBlock* blk = find(e.block_name());
    if (blk == nullptr) return false;
    const std::vector<AttributeDef>& defs = blk->attribute_defs;
    return std::any_of(e.attribute_values().begin(), e.attribute_values().end(), [&](const AttributeValue& av) {
        return std::none_of(defs.begin(), defs.end(), [&](const AttributeDef& d) { return d.id == av.tag_def_id; });
    });
}

// The entity types each kind acts on: anything else would be a
// stored constraint the solve reports as kept while changing nothing.
[[nodiscard]] inline bool constraint_acts_on(ConstraintKind k, EntityType t) noexcept {
    const bool curve = t == EntityType::Line || t == EntityType::Circle || t == EntityType::Arc ||
                       t == EntityType::Ellipse;
    switch (k) {
        case ConstraintKind::Coincident:
            return curve || t == EntityType::Text || t == EntityType::Insert || t == EntityType::Polyline;
        case ConstraintKind::Horizontal:
        case ConstraintKind::Vertical:
        case ConstraintKind::FixedDistance:
            return curve;
        case ConstraintKind::Parallel:
        case ConstraintKind::Perpendicular:
            return t == EntityType::Line;
    }
    return false;
}

// Invariant C2 for c against the state find(id) describes: a
// known kind, two different ids when both are set (InvalidConstraint),
// and each set id names a live entity (UnknownEntity) the kind acts on
// (InvalidConstraint). Id 0 means no entity (a point anchor). The solve
// acts on one entity alone only when it is a Line (a circle alone has no
// direction or length), and on Parallel or Perpendicular only with both.
template <typename Find>
[[nodiscard]] KernelError constraint_error(const Constraint& c, Find&& find) noexcept {
    const bool pair = c.kind == ConstraintKind::Parallel || c.kind == ConstraintKind::Perpendicular;
    if (static_cast<unsigned>(c.kind) > static_cast<unsigned>(ConstraintKind::FixedDistance) ||
        (c.entity_a != 0 && c.entity_a == c.entity_b) || (pair && (c.entity_a == 0) != (c.entity_b == 0))) {
        return KernelError::InvalidConstraint;
    }
    for (const uint64_t id : {c.entity_a, c.entity_b}) {
        if (id == 0) continue;
        const CadEntity* e = find(id);
        if (e == nullptr) return KernelError::UnknownEntity;
        if (!constraint_acts_on(c.kind, e->type())) return KernelError::InvalidConstraint;
    }
    const bool alone = c.kind != ConstraintKind::Coincident && !pair && c.entity_b == 0;
    if (alone && c.entity_a != 0 && find(c.entity_a)->type() != EntityType::Line) {
        return KernelError::InvalidConstraint;
    }
    return KernelError::None;
}

// f of the boundaries of hatch in db, moved by delta (src/selection/Selection.cpp).
KernelError loops_from_boundaries(const CadDatabase& db, const CadEntity& hatch, const Point2D& delta,
                                  HatchKernel& hk);

} // namespace nscad::kernel::detail

#endif // NSCAD_SRC_INTERNAL_REFINT_HPP
