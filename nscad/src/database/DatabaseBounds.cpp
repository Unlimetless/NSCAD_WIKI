// NSCAD 2D CAD Kernel - bounds cache + property-resolution helpers.
// Owns:
//   * CadDatabase::bounds()       - one budget shared across the whole walk
//                                   (bounds budget is shared, not per-INSERT,
//                                   so a malicious block graph cannot cost more than the budget total).
//   * resolve_color / resolve_line_weight / resolve_line_type
//                                 - BYBLOCK sentinels must NOT leak out of a block context.
#include "nscad/database.hpp"
#include "nscad/entities.hpp"
#include "nscad/geometry.hpp"
#include <cstdint>
#include <string>

namespace nscad::kernel {

uint32_t CadDatabase::resolve_color(const CadEntity& ent) const noexcept {
    // COLOR_BYBLOCK outside a block context resolves like BYLAYER
    // (the raw sentinel does not leak to renderers).
    if (ent.color_rgb != COLOR_BYLAYER && ent.color_rgb != COLOR_BYBLOCK) {
        return ent.color_rgb;
    }
    const auto* lyr = get_layer(ent.layer);
    return lyr ? lyr->color_rgb : 0xFFFFFF;
}

double CadDatabase::resolve_line_weight(const CadEntity& ent) const noexcept {
    // BYBLOCK outside a block context resolves like BYLAYER.
    if (!line_weight_is_bylayer(ent.line_weight) && !line_weight_is_byblock(ent.line_weight)) {
        return ent.line_weight;
    }
    const auto* lyr = get_layer(ent.layer);
    return lyr ? lyr->line_weight : 0.25;
}

std::string CadDatabase::resolve_line_type(const CadEntity& ent) const noexcept {
    // "BYBLOCK" outside a block context resolves like BYLAYER, as in
    // resolve_line_weight.
    if (ent.line_type != "BYLAYER" && ent.line_type != "BYBLOCK" && !ent.line_type.empty()) {
        return ent.line_type;
    }
    const auto* lyr = get_layer(ent.layer);
    return lyr ? lyr->line_type : "CONTINUOUS";
}

Bounds2D CadDatabase::bounds() const noexcept {
    if (bounds_dirty_) {
        cached_bounds_.reset();
        // ONE shared budget for the whole database walk:
        // a malicious block graph cannot cost more than the budget no matter
        // how many INSERT entities reference it. INSERT (block table) and
        // associative HATCH (boundary entity table) consult the database;
        // every other type is self-contained (CadEntity::bounds()).
        ResolveBudget budget{resolve_budget_};
        for (const auto& entity : entities_) {
            if (entity.type() == EntityType::Insert) {
                expand_insert_bounds(entity, cached_bounds_, budget);
            } else if (entity.type() == EntityType::Hatch) {
                // Associative hatches resolve boundary_ids
                // through the entity table (subset union; defense-in-depth).
                cached_bounds_.expand(entity_bounds(entity));
            } else {
                cached_bounds_.expand(entity.bounds());
            }
        }
        bounds_overflow_ = budget.overflow;
        bounds_dirty_ = false;
    }
    return cached_bounds_;
}

Bounds2D CadDatabase::entity_bounds(const CadEntity& ent) const noexcept {
    if (ent.type() == EntityType::Insert) {
        Bounds2D b;
        expand_insert_bounds(ent, b);
        return b;
    }
    Bounds2D b = ent.bounds();
    if (ent.type() == EntityType::Hatch && b.is_empty()) {
        for (uint64_t bid : ent.hatch().boundary_ids) {
            const auto* bent = get_entity(bid);
            // A hatch is a fill, never a boundary. Skipping hatch
            // boundaries removes self references and cycles, so bounds cannot
            // recurse without end.
            // An INSERT is not a boundary either: its bounds walk the
            // block, a hatch in that block may list the same INSERT, and the
            // block depth cap restarted at zero on every such hop. Only
            // self-contained geometry (bounds never consult the database)
            // counts, so this lookup is one level deep.
            if (bent != nullptr && bent->type() != EntityType::Hatch &&
                bent->type() != EntityType::Insert) {
                b.expand(bent->bounds());
            }
        }
    }
    return b;
}

Bounds2D CadDatabase::entity_bounds(uint64_t id) const noexcept {
    const CadEntity* ent = get_entity(id);
    if (ent == nullptr) {
        return Bounds2D{};
    }
    return entity_bounds(*ent);
}

} // namespace nscad::kernel
