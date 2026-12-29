// NSCAD 2D CAD Kernel - Multi-step Undo / Redo
// Orchestration unit: CadDatabase::undo()/redo() replay committed
// transactions by inverse-applying their deltas in reverse order. Every
// applied delta yields its own forward-effect delta, which is appended to
// the opposite journal - the single prepare_replay()/apply_replay() engine
// therefore serves BOTH directions; no separate redo state machine exists.
// A step is replayed in two phases: prepare (every allocation,
// nothing visible changes), then apply (moves only, cannot fail). It
// leaves its journal only after it is applied.
#include "nscad/undo_stack.hpp"
#include "nscad/database.hpp"
#include "nscad/limits.hpp"
#include "internal/ascii_utils.hpp"
#include "internal/refint.hpp"
#include "internal/reserve.hpp"
#include <algorithm>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <map>
#include <optional>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace nscad::kernel {

namespace {

using detail::ascii_equals_ci;

// Index of the layer `name` (case-insensitive) or layers.size().
std::size_t layer_slot(const std::vector<CadLayer>& layers, const std::string& name) noexcept {
    std::size_t i = 0;
    while (i < layers.size() && !ascii_equals_ci(layers[i].name, name)) ++i;
    return i;
}

bool same_bits(double a, double b) noexcept {
    return std::bit_cast<std::uint64_t>(a) == std::bit_cast<std::uint64_t>(b);
}

// True when `cur` and `next` differ at most in the lock flag.
bool same_but_lock(const CadLayer& cur, const CadLayer& next) noexcept {
    return cur.name == next.name && cur.color_rgb == next.color_rgb &&
           same_bits(cur.line_weight, next.line_weight) && cur.line_type == next.line_type &&
           cur.visible == next.visible && cur.frozen == next.frozen &&
           cur.plottable == next.plottable && same_bits(cur.transparency, next.transparency);
}

// A locked layer record may only be unlocked (or left as it is):
// that is what undo of a committed set_layer_locked(true) and redo of a
// committed set_layer_locked(false) restore. Any other change of a layer
// that is locked before the change is refused, because a layer state or
// table delta restores the whole record and would also unlock it.
bool locked_change(const CadLayer& cur, const CadLayer& next) noexcept {
    return cur.locked && !same_but_lock(cur, next);
}

// For a draw order restore from `order` to `target`: the index in
// `order` of the id at each position of `target`. Empty when `target` is
// not a permutation of `order`; then the order is kept, as
// restore_draw_order() does.
std::vector<std::size_t> order_source(const std::vector<uint64_t>& order,
                                      const std::vector<uint64_t>& target) {
    std::vector<std::size_t> source;
    if (target.size() != order.size()) return source;
    std::unordered_map<uint64_t, std::size_t> at;
    at.reserve(order.size());
    for (std::size_t i = 0; i < order.size(); ++i) at.emplace(order[i], i);
    std::vector<char> used(order.size(), 0);
    source.reserve(target.size());
    for (const uint64_t id : target) {
        const auto it = at.find(id);
        if (it == at.end() || used[it->second] != 0) return {};
        used[it->second] = 1;
        source.push_back(it->second);
    }
    return source;
}

// libstdc++ unordered_map::end() is a null hash node. GCC -O3
// -Wnull-dereference warns on find()->second unless the iterator is
// checked beside the read. apply_replay and permute report no error and
// must not return after a missing key: the index would no longer match
// the entities. prepare_replay already refuses a plan whose ids are
// absent, so this path does not run for a plan it accepted.
[[noreturn]] void missing_index() noexcept {
    std::abort();
}

std::size_t& index_at(std::unordered_map<uint64_t, std::size_t>& index, uint64_t id) noexcept {
    const auto it = index.find(id);
    if (it == index.end()) missing_index();
    return it->second;
}

// Puts entities[source[i]] at position i for every i, in place:
// each cycle of the permutation is walked once, moving one entity at a
// time, then the index is updated. `done` has space for every entity.
void permute(std::vector<CadEntity>& entities, std::unordered_map<uint64_t, std::size_t>& index,
             const std::vector<std::size_t>& source, std::vector<char>& done) noexcept {
    const std::size_t n = source.size();
    for (std::size_t i = 0; i < n; ++i) {
        if (index.find(entities[i].id) == index.end()) missing_index();
    }
    std::fill(done.begin(), done.begin() + static_cast<std::ptrdiff_t>(n), char{0});
    for (std::size_t start = 0; start < n; ++start) {
        if (done[start] != 0) continue;
        done[start] = 1;
        if (source[start] == start) continue;
        CadEntity first = std::move(entities[start]);
        std::size_t j = start;
        while (source[j] != start) {
            entities[j] = std::move(entities[source[j]]);
            j = source[j];
            done[j] = 1;
        }
        entities[j] = std::move(first);
    }
    for (std::size_t i = 0; i < n; ++i) index_at(index, entities[i].id) = i;
}

} // namespace

// What prepare_replay() builds for apply_replay(): one entry per
// delta in apply order, the step for the opposite journal, and the final
// tables. Every value that apply_replay() installs is already a copy here,
// and every container node it needs is already allocated.
struct CadDatabase::ReplayPlan {
    struct Step {
        DeltaOp op{DeltaOp::Add};
        uint64_t id{0};
        std::optional<CadEntity> entity{};                  // Remove, Move, Update
        std::unordered_map<uint64_t, std::size_t>::node_type index_node{};  // Remove
        std::string block_name{};                           // BlockDefs
        BlockTable::node_type block_node{};                 // BlockDefs; empty: erase only
        std::vector<std::size_t> order_source{};            // DrawOrder; empty: keep the order
    };
    std::vector<Step> steps{};
    CadTransaction opposite{};
    std::vector<char> order_done{};                         // DrawOrder scratch
    std::optional<std::vector<CadLayer>> layers{};
    std::optional<std::vector<CadLinetype>> linetypes{};
    std::optional<std::vector<CadTextStyle>> text_styles{};
    std::optional<std::vector<DimStyle>> dim_styles{};
    std::optional<std::vector<Constraint>> constraints{};
};

// Prepare phase of undo and redo. Walks tx.deltas in apply order
// (last to first) on a simulated state, as replay_error() does: an overlay
// of the entities, the block entries, the layer table, the style tables
// and the draw order as the earlier deltas leave them. For each delta it
// copies the value to install and the current value (which becomes the
// delta of the opposite journal):
//   Add(id)              -> erase id                -> Remove(id, entity)
//   Remove(id, pre)      -> re-register pre         -> Add(id)
//   Move(id, delta, pre) -> overwrite with pre      -> Move(id, -delta, post)
//   Update(id, pre)      -> overwrite with pre      -> Update(id, post)
//   LayerState(pre)      -> restore the record      -> LayerState(post)
//   LayerTable, LinetypeTable, TextStyleTable, DimStyleTable(pre)
//                        -> restore the table       -> the same op(post)
//   ConstraintTable(pre) -> restore the table       -> the same op(post)
//   BlockDefs(pre)       -> restore the entry       -> BlockDefs(post)
//   DrawOrder(pre)       -> restore the order       -> (see below)
// The opposite journal gets ONE DrawOrder delta for the whole
// step instead of one per DrawOrder delta: the full order from before this
// replay, put at index 0 so that the next replay applies it last, after
// every entity is back. The old per-delta inverse was the order at that
// point of this replay, so an entity that the step added after its draw
// order snapshot was missing from it and came back at the end on redo.
// It also allocates the id_index_ and block_table_ nodes, space in
// entities_ and id_index_, and the draw order permutations. Only capacity
// changes; nothing visible does. Run after replay_error(), which has
// already refused every step that cannot be applied; a delta without its
// payload is still refused here (TransactionPartiallyReverted).
KernelError CadDatabase::prepare_replay(const CadTransaction& tx, ReplayPlan& plan) {
    std::size_t adds = 0;
    bool has_order = false;
    bool has_layers = false;
    for (const InverseDelta& d : tx.deltas) {
        if (d.op == DeltaOp::Remove) ++adds;
        if (d.op == DeltaOp::DrawOrder) has_order = true;
        if (d.op == DeltaOp::LayerState || d.op == DeltaOp::LayerTable) has_layers = true;
    }
    std::unordered_map<uint64_t, const CadEntity*> current;  // nullptr: removed
    const auto entity_at = [this, &current](uint64_t id) -> const CadEntity* {
        const auto it = current.find(id);
        return it != current.end() ? it->second : get_entity(id);
    };
    std::map<std::string, const std::optional<std::pair<std::string, CadBlock>>*, BlockNameLess>
        blocks;
    std::unordered_map<uint64_t, std::size_t> index_nodes;
    BlockTable block_nodes;
    std::vector<uint64_t> order;
    if (has_order) {
        order.reserve(entities_.size() + adds);
        for (const CadEntity& e : entities_) order.push_back(e.id);
    }
    if (has_layers) plan.layers = layers_;
    const std::vector<CadLinetype>* linetypes = &linetypes_;
    const std::vector<CadTextStyle>* text_styles = &text_styles_;
    const std::vector<DimStyle>* dim_styles = &dim_styles_;
    const std::vector<Constraint>* constraints = &constraints_.constraints();
    plan.steps.reserve(tx.deltas.size());
    plan.opposite.deltas.reserve(tx.deltas.size());
    if (has_order) {
        InverseDelta final_order{};
        final_order.op = DeltaOp::DrawOrder;
        final_order.pre_order = order;
        plan.opposite.deltas.push_back(std::move(final_order));
    }
    for (auto it = tx.deltas.rbegin(); it != tx.deltas.rend(); ++it) {
        const InverseDelta& d = *it;
        ReplayPlan::Step step{};
        step.op = d.op;
        step.id = d.entity_id;
        InverseDelta inv{};
        inv.op = d.op;
        inv.entity_id = d.entity_id;
        switch (d.op) {
            case DeltaOp::Add: {
                const CadEntity* ent = entity_at(d.entity_id);
                if (ent == nullptr) return KernelError::TransactionPartiallyReverted;
                inv.op = DeltaOp::Remove;
                inv.pre_entity = *ent;
                current[d.entity_id] = nullptr;
                if (has_order) order.erase(std::find(order.begin(), order.end(), d.entity_id));
                break;
            }
            case DeltaOp::Remove: {
                if (!d.pre_entity) return KernelError::TransactionPartiallyReverted;
                inv.op = DeltaOp::Add;
                step.id = d.pre_entity->id;
                step.entity = *d.pre_entity;
                step.index_node = index_nodes.extract(index_nodes.emplace(step.id, 0).first);
                current[step.id] = &*d.pre_entity;
                if (has_order) order.push_back(step.id);
                break;
            }
            // A Move entry keeps the entity as it was before the
            // move and is restored like an Update: exact, where translating
            // back by -delta could round. The forward delta is kept
            // (negated) for the opposite journal.
            case DeltaOp::Move:
            case DeltaOp::Update: {
                const CadEntity* ent = entity_at(d.entity_id);
                if (ent == nullptr || !d.pre_entity) return KernelError::TransactionPartiallyReverted;
                inv.delta = -d.delta;
                inv.pre_entity = *ent;
                step.id = d.pre_entity->id;
                step.entity = *d.pre_entity;
                current[step.id] = &*d.pre_entity;
                break;
            }
            case DeltaOp::LayerState: {
                const std::size_t slot = layer_slot(*plan.layers, d.layer_name);
                if (slot == plan.layers->size() || !d.pre_layer) {
                    return KernelError::TransactionPartiallyReverted;
                }
                inv.layer_name = d.layer_name;
                inv.pre_layer = (*plan.layers)[slot];
                (*plan.layers)[slot] = *d.pre_layer;
                break;
            }
            case DeltaOp::LayerTable:
                if (!d.pre_layers) return KernelError::TransactionPartiallyReverted;
                inv.pre_layers = *plan.layers;
                *plan.layers = *d.pre_layers;
                break;
            case DeltaOp::LinetypeTable:
                if (!d.pre_linetypes) return KernelError::TransactionPartiallyReverted;
                inv.pre_linetypes = *linetypes;
                linetypes = &*d.pre_linetypes;
                break;
            case DeltaOp::TextStyleTable:
                if (!d.pre_text_styles) return KernelError::TransactionPartiallyReverted;
                inv.pre_text_styles = *text_styles;
                text_styles = &*d.pre_text_styles;
                break;
            case DeltaOp::DimStyleTable:
                if (!d.pre_dim_styles) return KernelError::TransactionPartiallyReverted;
                inv.pre_dim_styles = *dim_styles;
                dim_styles = &*d.pre_dim_styles;
                break;
            case DeltaOp::ConstraintTable:
                if (!d.pre_constraints) return KernelError::TransactionPartiallyReverted;
                inv.pre_constraints = *constraints;
                constraints = &*d.pre_constraints;
                break;
            case DeltaOp::BlockDefs: {
                // Per-block delta: the current entry of this one
                // block (its key spelling and its value) becomes the delta
                // of the opposite journal. An empty pre_block is a valid
                // state: the block did not exist before.
                inv.block_name = d.block_name;
                step.block_name = d.block_name;
                if (const auto seen = blocks.find(d.block_name); seen != blocks.end()) {
                    inv.pre_block = *seen->second;
                } else if (const auto cur = block_table_.find(d.block_name); cur != block_table_.end()) {
                    inv.pre_block = std::make_pair(cur->first, cur->second);
                }
                if (d.pre_block) {
                    CadBlock restored = d.pre_block->second;
                    // The cached bounds belong to the previous content.
                    restored.invalidate_bounds();
                    step.block_node = block_nodes.extract(
                        block_nodes.emplace(d.pre_block->first, std::move(restored)).first);
                }
                blocks[d.block_name] = &d.pre_block;
                break;
            }
            case DeltaOp::DrawOrder:
                if (!d.pre_order) return KernelError::TransactionPartiallyReverted;
                step.order_source = order_source(order, *d.pre_order);
                if (!step.order_source.empty()) order = *d.pre_order;
                break;
        }
        plan.steps.push_back(std::move(step));
        if (d.op != DeltaOp::DrawOrder) plan.opposite.deltas.push_back(std::move(inv));
    }
    if (linetypes != &linetypes_) plan.linetypes = *linetypes;
    if (text_styles != &text_styles_) plan.text_styles = *text_styles;
    if (dim_styles != &dim_styles_) plan.dim_styles = *dim_styles;
    if (constraints != &constraints_.constraints()) plan.constraints = *constraints;
    detail::reserve_extra(entities_, adds);
    detail::reserve_buckets(id_index_, id_index_.size() + adds);
    if (has_order) plan.order_done.assign(entities_.size() + adds, 0);
    return KernelError::None;
}

// Apply phase of undo and redo: moves the prepared values and
// nodes into place, in the same order as the deltas were prepared. Erasing
// an entity, an index node or a block entry only frees; nothing here
// allocates or can fail.
void CadDatabase::apply_replay(ReplayPlan& plan) noexcept {
    for (ReplayPlan::Step& s : plan.steps) {
        switch (s.op) {
            case DeltaOp::Add: {
                const auto it = id_index_.find(s.id);
                if (it == id_index_.end()) missing_index();
                const std::size_t idx = it->second;
                for (std::size_t i = idx + 1; i < entities_.size(); ++i) {
                    if (id_index_.find(entities_[i].id) == id_index_.end()) missing_index();
                }
                id_index_.erase(it);
                (void)selection_.remove(s.id);  // Invariant S
                entities_.erase(entities_.begin() + static_cast<std::ptrdiff_t>(idx));
                for (std::size_t i = idx; i < entities_.size(); ++i) {
                    index_at(id_index_, entities_[i].id) = i;
                }
                break;
            }
            case DeltaOp::Remove:
                s.index_node.mapped() = entities_.size();
                (void)id_index_.insert(std::move(s.index_node));
                if (s.id >= next_id_) next_id_ = s.id + 1;
                // prepare_replay stores the entity for a Remove. An empty
                // payload is a broken plan: apply has no error return, so
                // it stops instead of pushing nothing and reporting success.
                if (!s.entity.has_value()) missing_index();
                entities_.push_back(std::move(s.entity.value()));
                break;
            case DeltaOp::Move:
            case DeltaOp::Update:
                if (!s.entity.has_value()) missing_index();
                entities_[index_at(id_index_, s.id)] = std::move(s.entity.value());
                break;
            case DeltaOp::BlockDefs: {
                if (const auto it = block_table_.find(s.block_name); it != block_table_.end()) {
                    block_table_.erase(it);
                }
                if (!s.block_node.empty()) (void)block_table_.insert(std::move(s.block_node));
                ++block_epoch_;
                break;
            }
            case DeltaOp::DrawOrder:
                if (!s.order_source.empty()) permute(entities_, id_index_, s.order_source, plan.order_done);
                break;
            case DeltaOp::LayerState:
            case DeltaOp::LayerTable:
            case DeltaOp::LinetypeTable:
            case DeltaOp::TextStyleTable:
            case DeltaOp::DimStyleTable:
            case DeltaOp::ConstraintTable:
                break;  // the final tables are moved in below
        }
    }
    if (plan.layers) layers_ = std::move(*plan.layers);
    if (plan.linetypes) linetypes_ = std::move(*plan.linetypes);
    if (plan.text_styles) text_styles_ = std::move(*plan.text_styles);
    if (plan.dim_styles) dim_styles_ = std::move(*plan.dim_styles);
    if (plan.constraints) constraints_.constraints() = std::move(*plan.constraints);
    bounds_dirty_ = true;
    spatial_index_dirty_ = true;
    layer_index_dirty_ = true;
}

// Runs every check that applying the step would run (those of
// remove_entity, register_entity and update_entity), in
// the same apply order, on a simulated state: a copy of the layer table, an
// overlay of the entities the earlier deltas add, remove or change, the
// block names they add or remove, and the entity count. Undo and redo are
// not exempt from layer locks or the entity limit (only rollback is). A
// layer table restore must not drop a locked layer or a layer that an
// entity still uses. A delta without its payload cannot be inverted
// (TransactionPartiallyReverted). Allocates, writes nothing.
KernelError CadDatabase::replay_error(const CadTransaction& tx) const {
    std::vector<CadLayer> layers = layers_;
    std::unordered_map<uint64_t, const CadEntity*> changed;  // nullptr: removed
    std::map<std::string, const CadBlock*, BlockNameLess> blocks;  // nullptr: removed
    std::size_t count = entities_.size();
    const std::vector<Constraint>* table = &constraints_.constraints();

    const auto entity_at = [&](uint64_t id) -> const CadEntity* {
        const auto it = changed.find(id);
        return it != changed.end() ? it->second : get_entity(id);
    };
    const auto block_exists = [&](const std::string& name) -> bool {
        const auto it = blocks.find(name);
        return it != blocks.end() ? it->second != nullptr : has_block(name);
    };
    // The lock check of remove_entity and the old layer of update_entity:
    // a missing layer is not checked there.
    const auto lock_error = [&](const std::string& name) -> KernelError {
        const std::size_t i = layer_slot(layers, name);
        return i < layers.size() && layers[i].locked ? KernelError::LayerLocked : KernelError::None;
    };
    // layer_error() on the simulated table.
    const auto target_error = [&](const std::string& name) -> KernelError {
        const std::size_t i = layer_slot(layers, name);
        if (i == layers.size()) return KernelError::UnknownLayer;
        return layers[i].locked ? KernelError::LayerLocked : KernelError::None;
    };
    const auto layer_in_use = [&](const std::string& name) -> bool {
        for (const auto& e : entities_) {
            const CadEntity* cur = entity_at(e.id);
            if (cur != nullptr && ascii_equals_ci(cur->layer, name)) return true;
        }
        for (const auto& [id, cur] : changed) {
            if (cur != nullptr && get_entity(id) == nullptr && ascii_equals_ci(cur->layer, name)) return true;
        }
        // Block content uses a layer too (simulated definitions).
        const auto uses = [&](const CadBlock& blk) {
            return std::any_of(blk.entities.begin(), blk.entities.end(),
                               [&](const CadEntity& sub) { return ascii_equals_ci(sub.layer, name); });
        };
        for (const auto& [bname, blk] : block_table_) {
            if (blocks.find(bname) == blocks.end() && uses(blk)) return true;
        }
        for (const auto& [bname, blk] : blocks) {
            if (blk != nullptr && uses(*blk)) return true;
        }
        return false;
    };

    KernelError err = KernelError::None;
    for (auto it = tx.deltas.rbegin(); it != tx.deltas.rend(); ++it) {
        const InverseDelta& d = *it;
        switch (d.op) {
            case DeltaOp::Add: {  // remove_entity(id)
                const CadEntity* ent = entity_at(d.entity_id);
                if (ent == nullptr) return KernelError::UnknownEntity;
                err = lock_error(ent->layer);
                if (err != KernelError::None) return err;
                changed[d.entity_id] = nullptr;
                --count;
                break;
            }
            case DeltaOp::Remove: {  // register_entity(pre)
                if (!d.pre_entity) return KernelError::TransactionPartiallyReverted;
                const CadEntity& pre = *d.pre_entity;
                err = target_error(pre.layer);
                if (err != KernelError::None) return err;
                if (count >= max_entities_) return KernelError::EntityLimitExceeded;
                if (pre.id == 0 || pre.id > policy::MAX_ENTITY_ID) return KernelError::InvalidEntityId;
                if (entity_at(pre.id) != nullptr) return KernelError::DuplicateEntityId;
                changed[pre.id] = &pre;
                ++count;
                break;
            }
            // A Move entry is restored like an Update (its pre
            // value), so it gets the same checks, including target_error():
            // the restored layer must exist and must not be locked.
            case DeltaOp::Move:
            case DeltaOp::Update: {  // update_entity(pre)
                if (entity_at(d.entity_id) == nullptr) return KernelError::UnknownEntity;
                if (!d.pre_entity) return KernelError::TransactionPartiallyReverted;
                const CadEntity& pre = *d.pre_entity;
                if (pre.id == 0) return KernelError::InvalidEntityId;
                const CadEntity* target = entity_at(pre.id);
                if (target == nullptr) return KernelError::UnknownEntity;
                if (pre.type() == EntityType::Insert && !block_exists(pre.block_name())) return KernelError::UnknownBlock;
                err = entity_error(pre, false);
                if (err != KernelError::None) return err;
                err = lock_error(target->layer);
                if (err != KernelError::None) return err;
                err = target_error(pre.layer);
                if (err != KernelError::None) return err;
                changed[pre.id] = &pre;
                break;
            }
            case DeltaOp::LayerState: {
                const std::size_t i = layer_slot(layers, d.layer_name);
                if (i == layers.size()) return KernelError::UnknownLayer;
                if (!d.pre_layer) return KernelError::TransactionPartiallyReverted;
                if (locked_change(layers[i], *d.pre_layer)) return KernelError::LayerLocked;
                layers[i] = *d.pre_layer;
                break;
            }
            case DeltaOp::LayerTable: {
                if (!d.pre_layers) return KernelError::TransactionPartiallyReverted;
                for (const CadLayer& cur : layers) {
                    const std::size_t i = layer_slot(*d.pre_layers, cur.name);
                    if (i == d.pre_layers->size()) {
                        if (cur.locked) return KernelError::LayerLocked;
                        if (layer_in_use(cur.name)) return KernelError::LayerInUse;
                    } else if (locked_change(cur, (*d.pre_layers)[i])) {
                        return KernelError::LayerLocked;
                    }
                }
                layers = *d.pre_layers;
                break;
            }
            case DeltaOp::LinetypeTable:
                if (!d.pre_linetypes) return KernelError::TransactionPartiallyReverted;
                break;
            case DeltaOp::TextStyleTable:
                if (!d.pre_text_styles) return KernelError::TransactionPartiallyReverted;
                break;
            case DeltaOp::DimStyleTable:
                if (!d.pre_dim_styles) return KernelError::TransactionPartiallyReverted;
                break;
            case DeltaOp::ConstraintTable:
                if (!d.pre_constraints) return KernelError::TransactionPartiallyReverted;
                table = &*d.pre_constraints;
                break;
            case DeltaOp::BlockDefs:
                blocks[d.block_name] = d.pre_block ? &d.pre_block->second : nullptr;
                break;
            case DeltaOp::DrawOrder:
                if (!d.pre_order) return KernelError::TransactionPartiallyReverted;
                break;
        }
    }
    // The hatch boundary rule on the simulated final state. A
    // hatch the step leaves alone keeps its ids, so each entity it names
    // that the step removes is EntityInUse, and each one the step turns
    // into anything but a hatch boundary as well. A hatch the step restores
    // or changes gets the check of add_hatch_associative().
    for (const auto& e : entities_) {
        if (e.type() != EntityType::Hatch || changed.find(e.id) != changed.end()) continue;
        for (const uint64_t bid : e.hatch().boundary_ids) {
            const auto c = changed.find(bid);
            if (c != changed.end() && (c->second == nullptr || !detail::is_hatch_boundary(*c->second))) {
                return KernelError::EntityInUse;
            }
        }
    }
    for (const auto& [id, cur] : changed) {
        if (cur != nullptr) {
            err = detail::boundary_ids_error(*cur, entity_at);
            if (err != KernelError::None) return err;
        }
    }
    // Invariant C2 on the simulated final state: a constraint
    // that names an entity the step removes is EntityInUse (a constraint
    // added after that entity's step), as for a hatch boundary.
    for (const Constraint& c : *table) {
        err = detail::constraint_error(c, entity_at);
        if (err != KernelError::None) return err == KernelError::UnknownEntity ? KernelError::EntityInUse : err;
    }
    // Invariant B on the simulated final state. A block or
    // insert the step leaves alone keeps its names, so each one naming a
    // block the step removes is BlockInUse. A block or insert the step
    // restores or changes gets the check of add_block() or add_entity().
    const auto block_at = [&](const std::string& name) -> const CadBlock* {
        const auto it = blocks.find(name);
        return it != blocks.end() ? it->second : get_block(name);
    };
    const auto names_missing = [&](const CadEntity& e) {
        return e.type() == EntityType::Insert && block_at(e.block_name()) == nullptr;
    };
    // Invariant A the same way: a value the step leaves alone
    // that loses its definition is InvalidAttributeDefId, as a redefinition.
    const auto orphan = [&](const CadEntity& e) { return detail::orphan_value(e, block_at); };
    for (const auto& [bname, blk] : blocks) {
        if (blk != nullptr) {
            err = detail::block_graph_error(*blk, block_at);
            if (err != KernelError::None) return err;
        }
        if (blk != nullptr && std::any_of(blk->entities.begin(), blk->entities.end(), orphan)) {
            return KernelError::InvalidAttributeDefId;
        }
    }
    for (const auto& [id, cur] : changed) {
        if (cur != nullptr && names_missing(*cur)) return KernelError::UnknownBlock;
        if (cur != nullptr && orphan(*cur)) return KernelError::InvalidEntityProperty;
    }
    if (blocks.empty()) return KernelError::None;
    for (const auto& [bname, blk] : block_table_) {
        if (blocks.find(bname) != blocks.end()) continue;
        if (std::any_of(blk.entities.begin(), blk.entities.end(), names_missing)) return KernelError::BlockInUse;
        if (std::any_of(blk.entities.begin(), blk.entities.end(), orphan)) return KernelError::InvalidAttributeDefId;
    }
    for (const auto& e : entities_) {
        if (changed.find(e.id) != changed.end()) continue;
        if (names_missing(e)) return KernelError::BlockInUse;
        if (orphan(e)) return KernelError::InvalidAttributeDefId;
    }
    return KernelError::None;
}

// The body of undo() and redo(). The step stays on its journal
// until it is applied: replay_error() refuses it with no change, then
// prepare_replay() makes every allocation, still with no visible change,
// and apply_replay() cannot fail. Only then is the step taken off its
// journal and the opposite step pushed; neither allocates. An
// allocation failure (fatal) can therefore only happen while the
// drawing and both journals are still unchanged.
bool CadDatabase::replay(bool redo) noexcept {
    last_error_ = KernelError::None;
    if (in_transaction_) {
        last_error_ = KernelError::TransactionActive;
        return false; // Undo and redo are rejected while a transaction is active.
    }
    const CadTransaction* top = redo ? undo_stack_.peek_redo() : undo_stack_.peek_undo();
    if (top == nullptr) {
        history_dropped_ = false;
        last_error_ = KernelError::HistoryEmpty;
        return false;
    }
    // Check the whole step before anything changes.
    KernelError err = replay_error(*top);
    ReplayPlan plan;
    if (err == KernelError::None) err = prepare_replay(*top, plan);
    if (err != KernelError::None) {
        last_error_ = err;
        return false;
    }
    apply_replay(plan);
    history_dropped_ = false;
    const bool journal = !plan.opposite.deltas.empty();
    // A step larger than the budget is not journalled.
    if (redo) {
        (void)undo_stack_.pop_redo();
        // push_undo preserves the redo journal (consecutive redos survive).
        if (journal) history_dropped_ = !undo_stack_.push_undo(std::move(plan.opposite));
    } else {
        (void)undo_stack_.pop_undo();
        if (journal) history_dropped_ = !undo_stack_.push_redo(std::move(plan.opposite));
    }
    return true;
}

bool CadDatabase::undo() noexcept {
    return replay(false);
}

bool CadDatabase::redo() noexcept {
    return replay(true);
}

} // namespace nscad::kernel
