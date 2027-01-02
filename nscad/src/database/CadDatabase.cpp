// NSCAD 2D CAD Kernel - core database.
// This translation unit is intentionally modular: constructor,
// add_entity/get_entity/remove_entity. Everything else lives
// in specialized TUs:
//   * src/database/DatabaseCrud.cpp       - add_line / add_polyline / add_arc / add_circle
//                                           / add_text / add_dimension / add_insert / add_ellipse
//   * src/database/DatabaseValidation.cpp - valid_* helpers + register_entity + valid_entity
//   * src/database/DatabaseBounds.cpp     - bounds() + resolve_color/line_weight/line_type
//   * src/database/DatabaseLayers.cpp     - layer table + layer index + find_by_layer/visible/selectable/plottable
//   * src/database/DatabaseDrawOrder.cpp  - record/restore_draw_order + move_to_front/back/above/below
//   * src/block/BlockApi.cpp              - block table + local_bounds
//   * src/block/BlockResolve.cpp          - resolve_walk / visit_insert / explode_insert
//   * src/edit/Grip.cpp                   - grip points + move_entity + stretch_grip
//   * src/selection/Selection.cpp         - SelectionSet + move/remove selection + selection_grips
//   * src/undo/Transaction.cpp            - begin/commit/rollback + TransactionGuard
#include "nscad/database.hpp"
#include "nscad/constraint.hpp"
#include "nscad/entities.hpp"
#include "nscad/geometry.hpp"
#include "nscad/transaction.hpp"
#include "internal/ascii_utils.hpp"
#include "internal/layer_rules.hpp"
#include "internal/hatch_curve.hpp"
#include "internal/refint.hpp"
#include "internal/reserve.hpp"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <optional>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace nscad::kernel {

CadDatabase::CadDatabase() {
    DefaultTables tables = default_tables();
    swap_tables(tables);
}

bool CadDatabase::clear() noexcept {
    if (in_transaction_) {
        last_error_ = KernelError::TransactionActive;
        return false;
    }
    // The default tables are built first: a failure there leaves
    // the document and its history as they were. Everything after this
    // line only swaps or clears, which does not allocate, so the drawing,
    // the tables and the undo/redo history are emptied together. The
    // tables used to be built after the entities were gone, and a failure
    // then kept the history of a drawing that no longer existed.
    DefaultTables tables = default_tables();
    entities_.clear();
    id_index_.clear();
    swap_tables(tables);
    bounds_dirty_ = true;
    spatial_index_dirty_ = true;
    layer_index_dirty_ = true;
    last_error_ = KernelError::None;
    // Stale-journal invalidation: undo/redo entries would reference
    // wiped entities and layers. deserialize_database() builds a fresh CadDatabase and moves it in, so load() and deserialize() also start with an empty undo history.
    undo_stack_.clear();
    history_dropped_ = false;  // it reported a history that is gone
    // next_id_ intentionally NOT reset - CAD handle convention (ids never reused).
    block_table_.clear();
    ++block_epoch_;
    // Defense in depth: unreachable while the guard above rejects an open
    // transaction; kept on purpose so clear() always yields a clean state.
    selection_.clear();
    constraints_.clear();
    active_deltas_.clear();
    in_transaction_ = false;
    rollback_in_progress_ = false;
    return true;
}

uint64_t CadDatabase::add_entity(CadEntity entity) {
    if (entity.type() == EntityType::Hatch) {
        if (const KernelError curve_err = detail::prepare_hatch_curve_view(entity.hatch());
            curve_err != KernelError::None) {
            last_error_ = curve_err;
            return 0;
        }
    }
    KernelError err = check_insert(entity);
    if (err == KernelError::None) {
        err = detail::settle_loops(entity, [this](uint64_t id) { return get_entity(id); });
    }
    if (err != KernelError::None) {
        last_error_ = err;
        return 0;
    }
    if (!register_entity(entity)) {
        return 0;
    }
    return entities_.back().id;
}

const CadEntity* CadDatabase::get_entity(uint64_t id) const noexcept {
    const auto it = id_index_.find(id);
    return it == id_index_.end() ? nullptr : &entities_[it->second];
}

CadEntity* CadDatabase::get_entity_mut(uint64_t id) noexcept {
    const auto it = id_index_.find(id);
    if (it == id_index_.end()) {
        return nullptr;
    }
    bounds_dirty_ = true;
    spatial_index_dirty_ = true;
    layer_index_dirty_ = true;
    return &entities_[it->second];
}

bool CadDatabase::update_entity(const CadEntity& entity) {
    last_error_ = KernelError::None;
    CadEntity prepared = entity;
    if (prepared.type() == EntityType::Hatch) {
        if (const KernelError curve_err = detail::prepare_hatch_curve_view(prepared.hatch());
            curve_err != KernelError::None) {
            last_error_ = curve_err;
            return false;
        }
    }
    if (const KernelError err = check_update(prepared); err != KernelError::None) {
        last_error_ = err;
        return false;
    }
    // Prepare, then commit: the new value, the journal entry and
    // the journal capacity are prepared first; the push and the move-assignment
    // after them do not allocate. The old copy-assignment allocated after
    // the journal entry (or, outside a transaction, halfway through the
    // stored entity).
    const auto it = id_index_.find(prepared.id);
    CadEntity next = prepared;
    // The loops of an associative hatch are f of its boundaries.
    const KernelError err = rollback_in_progress_
        ? KernelError::None
        : detail::settle_loops(next, [this](uint64_t id) { return get_entity(id); });
    // A hatch this edit takes off its boundaries is dissociated
    // in the same step (NQ3). Only a hatch boundary can be named.
    std::vector<std::pair<std::size_t, CadEntity>> baked;
    const KernelError use_err = !rollback_in_progress_  // the boundary test is in it
        ? dissociated_users(entity.id, &next, baked)
        : KernelError::None;
    if (err != KernelError::None || use_err != KernelError::None) {
        last_error_ = err != KernelError::None ? err : use_err;
        return false;
    }
    if (in_transaction_ && !rollback_in_progress_) {
        InverseDelta d{DeltaOp::Update, entity.id, {}, entities_[it->second], {}, {}};
        std::vector<InverseDelta> dissociated;
        dissociated.reserve(baked.size());
        for (const auto& b : baked) {
            dissociated.push_back(InverseDelta{DeltaOp::Update, entities_[b.first].id, {}, entities_[b.first], {}, {}});
        }
        detail::reserve_extra(active_deltas_, 1 + baked.size());
        active_deltas_.push_back(std::move(d));
        for (InverseDelta& x : dissociated) active_deltas_.push_back(std::move(x));
    }
    entities_[it->second] = std::move(next);
    for (auto& b : baked) entities_[b.first] = std::move(b.second);
    bounds_dirty_ = true;
    spatial_index_dirty_ = true;
    layer_index_dirty_ = true;
    last_error_ = KernelError::None;
    return true;
}

// Each hatch naming id whose loops are not f of its boundaries
// once id is next (nullptr: id removed) keeps its loops, with ids and flag
// cleared (NQ3). A hatch on a locked layer refuses this (LayerLocked).
// A hatch the running move_selection() or transform_selection()
// rebuilds is skipped. Every associative hatch stores loops.
// Only a hatch boundary can be named, so any other id
// has no user. Inside a bulk edit only users_scope_ is scanned.
KernelError CadDatabase::dissociated_users(uint64_t id, const CadEntity* next,
                                           std::vector<std::pair<std::size_t, CadEntity>>& baked) const {
    const CadEntity* stored = get_entity(id);
    if (stored == nullptr || !detail::is_hatch_boundary(*stored)) return KernelError::None;
    const auto find = [this, id, next](uint64_t bid) { return bid == id ? next : get_entity(bid); };
    const auto visit = [&](std::size_t i) {
        if (!detail::hatch_uses(entities_[i], id)) return KernelError::None;
        if (rebuild_scope_ != nullptr && detail::hatch_rebuilds_from_selection(entities_[i], *rebuild_scope_)) {
            return KernelError::None;
        }
        CadEntity hatch = entities_[i];
        if (next != nullptr && detail::settle_loops(hatch, find) == KernelError::None) return KernelError::None;
        const CadLayer* lyr = get_layer(hatch.layer);
        if (lyr && lyr->locked) return KernelError::LayerLocked;
        detail::dissociate(hatch.hatch());
        baked.emplace_back(i, std::move(hatch));
        return KernelError::None;
    };
    KernelError err = KernelError::None;
    if (users_scope_ != nullptr) {
        for (std::size_t k = 0; k < users_scope_->size() && err == KernelError::None; ++k) {
            const auto it = id_index_.find((*users_scope_)[k]);
            if (it != id_index_.end()) err = visit(it->second);
        }
        return err;
    }
    for (std::size_t i = 0; i < entities_.size() && err == KernelError::None; ++i) err = visit(i);
    return err;
}

bool CadDatabase::remove_entity(uint64_t id) {
    return remove_entities(&id, 1);
}

namespace {

struct HatchBake {
    std::size_t index{0};
    CadEntity prior{};
    CadEntity next{};
};

struct PlannedRemoval {
    uint64_t id{0};
    std::size_t index{0};
    CadEntity prior{};
    std::vector<HatchBake> bakes;
};

const CadEntity* prepared_hatch(const std::unordered_map<std::size_t, CadEntity>& overs,
                                std::size_t index) {
    const auto found = overs.find(index);
    return found == overs.end() ? nullptr : &found->second;
}

} // namespace

// Rows already taken out of id_index_ leave the vector together.
// Survivors keep their relative order. The index is rewritten once.
void CadDatabase::compact_entities() {
    const auto unindexed = [this](const CadEntity& e) {
        return id_index_.find(e.id) == id_index_.end();
    };
    entities_.erase(std::remove_if(entities_.begin(), entities_.end(), unindexed), entities_.end());
    for (std::size_t i = 0; i < entities_.size(); ++i) {
        const auto it = id_index_.find(entities_[i].id);
        if (it == id_index_.end()) {
            continue;
        }
        it->second = i;
    }
    bounds_dirty_ = true;
    spatial_index_dirty_ = true;
    layer_index_dirty_ = true;
}

bool CadDatabase::remove_entities(const uint64_t* ids, std::size_t count) {
    last_error_ = KernelError::None;
    if (count == 0) {
        return true;
    }
    // Rollback of an Add. The entity is erased and nothing is
    // journaled. This path must not allocate: rollback is noexcept.
    if (rollback_in_progress_) {
        for (std::size_t k = 0; k < count; ++k) {
            if (id_index_.find(ids[k]) == id_index_.end()) {
                last_error_ = KernelError::UnknownEntity;
                return false;
            }
        }
        for (std::size_t k = 0; k < count; ++k) {
            const auto it = id_index_.find(ids[k]);
            if (it == id_index_.end()) {
                last_error_ = KernelError::UnknownEntity;
                return false;
            }
            id_index_.erase(it);
            (void)selection_.remove(ids[k]);
        }
        compact_entities();
        last_error_ = KernelError::None;
        return true;
    }
    // Checks and hatch copies finish before the first journal write.
    // A later refusal must not roll back a Remove whose row is still
    // in the vector: restore would append a second copy.
    struct Slot {
        uint64_t id{0};
        std::size_t index{0};
    };
    std::vector<Slot> slots;
    slots.reserve(count);
    for (std::size_t k = 0; k < count; ++k) {
        const auto it = id_index_.find(ids[k]);
        if (it == id_index_.end()) {
            last_error_ = KernelError::UnknownEntity;
            return false;
        }
        const CadLayer* lyr = get_layer(entities_[it->second].layer);
        if (lyr && lyr->locked) {
            last_error_ = KernelError::LayerLocked;
            return false;
        }
        slots.push_back(Slot{ids[k], it->second});
    }
    std::vector<PlannedRemoval> plan;
    plan.reserve(slots.size());
    std::unordered_set<uint64_t> gone;
    gone.reserve(slots.size());
    std::unordered_map<std::size_t, CadEntity> overs;
    for (const Slot& slot : slots) {
        PlannedRemoval step;
        step.id = slot.id;
        step.index = slot.index;
        if (const CadEntity* prior = prepared_hatch(overs, slot.index)) {
            step.prior = *prior;
        } else {
            step.prior = entities_[slot.index];
        }
        // Same walk as dissociated_users, reading a hatch already
        // prepared earlier in this call instead of the stored one.
        // An id prepared above is skipped: its row is still here, but
        // a later boundary must not see it.
        const CadEntity& stored = entities_[slot.index];
        KernelError err = KernelError::None;
        if (detail::is_hatch_boundary(stored)) {
            const auto visit = [&](std::size_t i) {
                const CadEntity* prepared = prepared_hatch(overs, i);
                const CadEntity& cur = prepared != nullptr ? *prepared : entities_[i];
                if (gone.find(cur.id) != gone.end()) return KernelError::None;
                if (!detail::hatch_uses(cur, slot.id)) return KernelError::None;
                if (rebuild_scope_ != nullptr &&
                    detail::hatch_rebuilds_from_selection(cur, *rebuild_scope_)) {
                    return KernelError::None;
                }
                const CadLayer* lyr = get_layer(cur.layer);
                if (lyr && lyr->locked) return KernelError::LayerLocked;
                CadEntity next = cur;
                detail::dissociate(next.hatch());
                step.bakes.push_back(HatchBake{i, cur, next});
                overs.insert_or_assign(i, std::move(next));
                return KernelError::None;
            };
            if (users_scope_ != nullptr) {
                for (std::size_t u = 0; u < users_scope_->size() && err == KernelError::None; ++u) {
                    const uint64_t hid = (*users_scope_)[u];
                    if (gone.find(hid) != gone.end()) continue;
                    const auto hit = id_index_.find(hid);
                    if (hit != id_index_.end()) err = visit(hit->second);
                }
            } else {
                for (std::size_t i = 0; i < entities_.size() && err == KernelError::None; ++i) {
                    if (gone.find(entities_[i].id) != gone.end()) continue;
                    err = visit(i);
                }
            }
        }
        if (err != KernelError::None) {
            last_error_ = err;
            return false;
        }
        gone.insert(slot.id);
        plan.push_back(std::move(step));
    }
    const bool journal = in_transaction_;
    std::vector<Constraint>& table = constraints_.constraints();
    const auto names_removed = [&plan](const Constraint& c) {
        for (const PlannedRemoval& step : plan) {
            if (c.entity_a == step.id || c.entity_b == step.id) return true;
        }
        return false;
    };
    const bool drops = std::any_of(table.begin(), table.end(), names_removed);
    // Capacity, then the two snapshots, then the per-id records.
    // Draw order is journaled before any Remove. Undo applies it
    // after the removed entities are back; a later snapshot does not
    // match that list and the entities stay at the end.
    if (journal) {
        std::size_t extra = plan.size();
        for (const PlannedRemoval& step : plan) extra += step.bakes.size();
        if (!recorded_since_savepoint(DeltaOp::DrawOrder)) ++extra;
        if (drops && !recorded_since_savepoint(DeltaOp::ConstraintTable)) ++extra;
        detail::reserve_extra(active_deltas_, extra);
        detail::reserve_extra(parked_index_nodes_, plan.size());
    }
    if (drops) record_constraint_table();
    record_draw_order();
    for (PlannedRemoval& step : plan) {
        for (HatchBake& bake : step.bakes) {
            if (journal) {
                const uint64_t hid = entities_[bake.index].id;
                InverseDelta upd{DeltaOp::Update, hid, {}, std::move(bake.prior), {}, {}};
                active_deltas_.push_back(std::move(upd));
            }
            entities_[bake.index] = std::move(bake.next);
        }
        const auto located = id_index_.find(step.id);
        if (located != id_index_.end()) {
            if (journal) {
                InverseDelta removed{DeltaOp::Remove, step.id, {}, std::move(step.prior), {}, {}};
                active_deltas_.push_back(std::move(removed));
                parked_index_nodes_.push_back(id_index_.extract(located));
            } else {
                id_index_.erase(located);
            }
            (void)selection_.remove(step.id);
        }
    }
    if (drops) {
        table.erase(std::remove_if(table.begin(), table.end(), names_removed), table.end());
    }
    compact_entities();
    last_error_ = KernelError::None;
    return true;
}

void CadDatabase::ensure_spatial_index() const {
    if (!spatial_index_dirty_) {
        return;
    }
    // Rebuild-on-mutation policy: every structural mutation
    // (add/update/move/remove) marks the index dirty and the next query
    // rebuilds the whole R-tree. O(N) amortized per mutation, always
    // correct, trivially safe. An incremental insert/remove path (Guttman
    // condense) is deferred behind a benchmark gate.
    spatial_index_.clear();
    for (const auto& ent : entities_) {
        const Bounds2D b = entity_bounds(ent);
        if (!b.empty) {
            spatial_index_.insert(ent.id, b);
        }
    }
    spatial_index_dirty_ = false;
}

std::vector<uint64_t> CadDatabase::query_point(const Point2D& pt, double tolerance) const {
    ensure_spatial_index();
    return spatial_index_.query_point(pt, tolerance);
}

std::vector<uint64_t> CadDatabase::query_window(const Bounds2D& box) const {
    ensure_spatial_index();
    return spatial_index_.query_window(box);
}

std::vector<uint64_t> CadDatabase::query_crossing(const Bounds2D& box) const {
    ensure_spatial_index();
    return spatial_index_.query_crossing(box);
}

} // namespace nscad::kernel
