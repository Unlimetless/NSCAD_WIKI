// NSCAD 2D CAD Kernel - block API + epoch/bounds cache management.
// This translation unit owns:
//   * BlockNameLess::operator()       (case-insensitive std::map comparator)
//   * CadBlock::local_bounds()         (document-free, dirty-keyed cache)
//   * CadDatabase::block_bounds(name)  (one-level nested INSERT, uncached)
//   * CadDatabase::add_block           (REDEFINES the cache key - bumps
//                                       block_epoch_ AND marks bounds dirty)
//   * CadDatabase::remove_block        (bump + dirty)
//   * CadDatabase::valid_block_name ( symbol-name rule plus
//                                       `<> / \ " : ; ? * | = \` ,`)
//   * CadDatabase::get_block / has_block
//
// add_block bumps the epoch and marks database bounds dirty in lockstep with remove_block.
// Replacing an existing block also marks the spatial index dirty: a query stores each
// insert box and rebuilds it from the block only when that flag is set.
#include "nscad/attribute.hpp"
#include "nscad/database.hpp"
#include "nscad/entities.hpp"
#include "nscad/geometry.hpp"
#include "nscad/transaction.hpp"
#include "nscad/transform2d.hpp"
#include "internal/ascii_utils.hpp"
#include "internal/attribute_ids.hpp"
#include "internal/name_checks.hpp"
#include "internal/hatch_curve.hpp"
#include "internal/refint.hpp"
#include "internal/reserve.hpp"
#include "internal/semantic_check.hpp"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace nscad::kernel {

// ============================================================================
// BlockNameLess - ASCII case-insensitive comparison (AutoCAD convention)
// ============================================================================
bool BlockNameLess::operator()(const std::string& a, const std::string& b) const noexcept {
    return std::lexicographical_compare(
        a.begin(), a.end(), b.begin(), b.end(),
        [](unsigned char x, unsigned char y) noexcept {
            return detail::to_ascii_upper(x) < detail::to_ascii_upper(y);
        });
}

// ============================================================================
// CadBlock::local_bounds - cached document-free box
//
// Nested INSERT counts as its insert point. One-level nested resolution
// lives on CadDatabase::block_bounds and does not write cached_bounds_.
// Exact deep bounds come from CadDatabase::bounds(), which uses the
// shared resolve budget.
// ============================================================================
Bounds2D CadBlock::local_bounds() const noexcept {
    if (!bounds_dirty_) {
        return cached_bounds_;
    }
    cached_bounds_.reset();
    for (const auto& sub : entities) {
        if (sub.type() == EntityType::Insert) {
            cached_bounds_.expand(sub.insert_pt());
        } else {
            cached_bounds_.expand(sub.bounds());
        }
    }
    bounds_dirty_ = false;
    return cached_bounds_;
}

// ============================================================================
// CadDatabase::block_bounds - ONE level of nested-INSERT resolution
//
// This resolves exactly one level: the nested block's own
// entities (its INSERTs count as their insert point). There is no
// recursive call, so a block cycle (A -> B -> A) cannot recurse.
// The result is not stored in CadBlock::cached_bounds_.
// ============================================================================
Bounds2D CadDatabase::block_bounds(const std::string& name) const noexcept {
    const CadBlock* blk = get_block(name);
    if (blk == nullptr) {
        return Bounds2D{};
    }
    Bounds2D out;
    for (const auto& sub : blk->entities) {
        if (sub.type() == EntityType::Insert) {
            const CadBlock* nested = get_block(sub.block_name());
            if (nested != nullptr) {
                // One level only: the nested block's own entities,
                // its inserts counted as their insert point. No recursive
                // call, so a block cycle cannot recurse. Exact deep bounds
                // come from CadDatabase::bounds() (resolve budget).
                const Transform2D nm = Transform2D::from_block_insert(sub, *nested);
                Bounds2D nb;
                for (const auto& inner : nested->entities) {
                    if (inner.type() == EntityType::Insert) {
                        nb.expand(inner.insert_pt());
                    } else {
                        nb.expand(inner.bounds());
                    }
                }
                out.expand(nm.transform_bounds(nb));
                continue;
            }
            out.expand(sub.insert_pt());   // unresolved: point only
        } else {
            out.expand(sub.bounds());
        }
    }
    return out;
}

// ============================================================================
// CadDatabase - block table API
// ============================================================================
// One symbol-name rule (src/internal/name_checks.hpp): not empty,
// at most 255 bytes, no 0x00-0x1F and no DEL, plus the block punctuation
// set, which now also holds the comma. Control characters and commas used
// to be accepted.
bool CadDatabase::valid_block_name(const std::string& name) noexcept {
    if (detail::symbol_name_fault(name, detail::BLOCK_NAME_PUNCTUATION) != detail::NameFault::None) {
        last_error_ = KernelError::InvalidBlockName;
        return false;
    }
    return true;
}

// Records the previous state of ONE block as the first change of
// that block inside the active transaction.
//
// The old implementation copied the WHOLE block table (every block and every
// block entity) into the journal before the first block change of a
// transaction, and it scanned active_deltas_ linearly to find out whether the
// table had already been recorded. Both the cost and the undo memory grew
// with the SIZE of the table instead of with the number of CHANGED blocks.
//
// Now one delta per changed block is recorded: the lookup name plus the
// previous map key/value pair (an empty pair means the block did not exist).
// recorded_block_names_ (a set) replaces the linear scan.
void CadDatabase::record_block(const std::string& name) {
    if (!in_transaction_ || rollback_in_progress_) {
        return;
    }
    // The FIRST change of a name wins: it holds the state from before the
    // transaction touched that block. Inside a nested
    // TransactionGuard the first change since its savepoint is recorded
    // too, so the guard can revert its own work alone.
    if (block_recorded_since_savepoint(name)) {
        return;
    }
    // The entry is built and journal capacity reserved before the name is
    // marked as recorded: the name used to be marked first, so a failed
    // allocation after it left a block change that was never journalled.
    InverseDelta d{};
    d.op = DeltaOp::BlockDefs;
    d.block_name = name;
    const auto it = block_table_.find(name);
    if (it != block_table_.end()) {
        d.pre_block = std::make_pair(it->first, it->second);
    }
    detail::reserve_extra(active_deltas_, 1);
    recorded_block_names_.insert(name);
    active_deltas_.push_back(std::move(d));
}

// Rolls back a single block entry.
//
// The current entry for the name (looked up with the table's own
// case-insensitive comparator) is replaced by the saved key/value pair, so
// the ORIGINAL key spelling is restored exactly. An empty saved state means
// the block did not exist and is removed.
// Nothing is allocated: the saved pair is moved out of the entry
// (rollback drops it afterwards) into the node of the current entry, or,
// when the block was removed in the transaction, into a node parked by
// remove_block(). The old version copied the block into a new node.
void CadDatabase::restore_block(InverseDelta& d) noexcept {
    BlockTable::node_type node{};
    const auto it = block_table_.find(d.block_name);
    if (it != block_table_.end()) {
        node = block_table_.extract(it);
    }
    if (d.pre_block.has_value()) {
        if (!node && !parked_block_nodes_.empty()) {
            node = std::move(parked_block_nodes_.back());
            parked_block_nodes_.pop_back();
        }
        if (node) {
            node.key() = std::move(d.pre_block->first);
            node.mapped() = std::move(d.pre_block->second);
            // The cached bounds belong to the previous content.
            node.mapped().invalidate_bounds();
            block_table_.insert(std::move(node));
        } else {
            // Not reached: every removal in a transaction parks a node.
            d.pre_block->second.invalidate_bounds();
            block_table_.emplace(std::move(d.pre_block->first), std::move(d.pre_block->second));
        }
    }
    // Same epoch/bounds bookkeeping as add_block and remove_block: the
    // block-local bounds cache and the database bounds must both be woken up.
    ++block_epoch_;
    bounds_dirty_ = true;
}

bool CadDatabase::add_block(CadBlock block) {
    if (!valid_block_name(block.name)) {
        return false;
    }
    // Base point follows the same coordinate contract:
    // a non-finite or out-of-envelope base point would poison every insert referencing this block.
    if (!valid_point(block.base_point)) {
        return false;
    }
    // Sub-entities follow the same per-type validation as add_entity.
    for (auto& sub : block.entities) {
        if (sub.type() == EntityType::Hatch) {
            if (const KernelError curve_err = detail::prepare_hatch_curve_view(sub.hatch());
                curve_err != KernelError::None) {
                last_error_ = curve_err;
                return false;
            }
        }
        if (!valid_entity(sub, false)) {
            return false;
        }
        // Explode maps the content to model entities, which need
        // an existing layer (register_error); the lock is not checked.
        if (!has_layer(sub.layer)) {
            last_error_ = KernelError::UnknownLayer;
            return false;
        }
    }
    // The ATTDEF table obeys the id contract (unique,
    // 1..MAX_ENTITY_ID). Repeated ids used to be stored as given.
    // And the ATTDEF content rule (InvalidAttributeDef): empty
    // tags, tags with a space or an exclamation mark, case-insensitive
    // duplicate tags, NaN or negative heights and unknown alignments used
    // to be stored as given.
    const KernelError attdef_error = detail::attribute_def_error(block);
    if (attdef_error != KernelError::None) {
        last_error_ = attdef_error;
        return false;
    }
    // Block records follow the same field rule as an entity. A failure
    // leaves the block table unchanged.
    if (const KernelError fields_error = detail::semantic_fields_error(block.fields);
        fields_error != KernelError::None) {
        last_error_ = fields_error;
        return false;
    }
    // Invariant B. A block's content is its entities plus the
    // placed content of its nested blocks: finite and unique on a DAG,
    // infinite on a cycle, and undefined at an edge to a missing block.
    const auto find = [this](const std::string& n) { return get_block(n); };
    const KernelError graph_error = detail::block_graph_error(block, find);
    if (graph_error != KernelError::None) {
        last_error_ = graph_error;
        return false;
    }
    // Invariant A: a nested value names a definition of its
    // block (the block cannot nest itself).
    const auto orphan = [&](const CadEntity& e) { return detail::orphan_value(e, find); };
    if (std::any_of(block.entities.begin(), block.entities.end(), orphan)) {
        last_error_ = KernelError::InvalidAttributeDefId;
        return false;
    }
    // The tag is unique in a block ignoring case and is
    // what the user sees; the id is a block-local handle. So a redefinition
    // gives each value of every insert of the block, model or nested, the
    // id of the new definition of its tag. A value whose tag is gone is
    // dropped when empty and refused when not (AttributeDefInUse).
    std::vector<std::pair<std::size_t, CadEntity>> remapped;  // model index
    std::vector<std::pair<std::string, CadBlock>> renested;
    if (const CadBlock* old = get_block(block.name); old != nullptr) {
        KernelError lost = KernelError::None;
        std::vector<AttributeValue> vals;
        const auto remap = [&](const CadEntity& e) {  // true: vals differ
            vals.clear();
            if (e.type() != EntityType::Insert || !detail::ascii_equals_ci(e.block_name(), block.name)) return false;
            bool changed = false;
            for (const AttributeValue& av : e.attribute_values()) {
                const auto def = old->get_attribute_def(av.tag_def_id);
                const auto next = def ? block.find_attribute_def(def->tag) : std::nullopt;
                if (!next && !av.value.empty()) lost = KernelError::AttributeDefInUse;
                changed = changed || !next || next->id != av.tag_def_id;
                if (next) {
                    vals.push_back(av);
                    vals.back().tag_def_id = next->id;
                }
            }
            return changed;
        };
        for (std::size_t i = 0; i < entities_.size(); ++i) {
            if (!remap(entities_[i])) continue;
            remapped.emplace_back(i, entities_[i]);
            remapped.back().second.attribute_values() = vals;
        }
        for (const auto& [bname, blk] : block_table_) {
            // A plain block, not an optional: the copy is made on the first
            // changed insert and then edited. Same contents as before.
            bool copied = false;
            CadBlock copy;
            for (std::size_t j = 0; j < blk.entities.size(); ++j) {
                if (!remap(blk.entities[j])) continue;
                if (!copied) {
                    copy = blk;
                    copied = true;
                }
                copy.entities[j].attribute_values() = vals;
            }
            if (copied) renested.emplace_back(bname, std::move(copy));
        }
        if (lost != KernelError::None) {
            last_error_ = lost;
            return false;
        }
    }
    // Redefine-safe: insert-or-replace; existing INSERT references resolve
    // to the new definition automatically.
    block.invalidate_bounds();
    // The name must be read BEFORE the move: `std::move(block)`
    // leaves `block.name` in a moved-from (empty) state, and a second lookup
    // with that key inserted a stray "" block into the table.
    // Per-block delta: only the affected block is captured.
    // The name is read from `block` before the move.
    // Prepare, then commit: a new block is built in a node of its
    // own before the journal entry, so inserting the node after it does not
    // allocate (block_table_[name] allocated after the entry).
    const std::string name = block.name;
    auto it = block_table_.find(name);
    // A new name cannot already be drawn. A replace can move every insert
    // of this block, including one reached through a parent, whether or
    // not an attribute id changed.
    const bool replaced = it != block_table_.end();
    // The journal is the same on both paths. A new block is moved into a
    // node before that journal, so the insert afterwards does not allocate.
    // An existing block is moved into its slot only on the other path, so
    // block is moved once.
    const auto journal_redefine = [&] {
        record_block(name);
        // The remap is journaled with the definition.
        for (const auto& [bname, blk] : renested) record_block(bname);
        if (in_transaction_ && !rollback_in_progress_ && !remapped.empty()) {
            std::vector<InverseDelta> pre;
            pre.reserve(remapped.size());
            for (const auto& r : remapped) {
                pre.push_back(InverseDelta{DeltaOp::Update, r.second.id, {}, entities_[r.first], {}, {}});
            }
            detail::reserve_extra(active_deltas_, pre.size());
            for (InverseDelta& x : pre) active_deltas_.push_back(std::move(x));
        }
    };
    if (!replaced) {
        BlockTable staged;
        staged.emplace(name, std::move(block));
        BlockTable::node_type node = staged.extract(staged.begin());
        journal_redefine();
        it = block_table_.insert(std::move(node)).position;
    } else {
        journal_redefine();
        it->second = std::move(block);
    }
    it->second.bounds_dirty_ = true;
    for (auto& r : remapped) entities_[r.first] = std::move(r.second);
    for (auto& [bname, blk] : renested) {
        CadBlock& dst = block_table_.find(bname)->second;
        dst = std::move(blk);
        dst.bounds_dirty_ = true;
    }
    if (replaced) spatial_index_dirty_ = true;
    // Bumping the epoch and marking the database bounds dirty wakes up
    //   * CadBlock::local_bounds's epoch-keyed cache, AND
    //   * CadDatabase::bounds()'s cached_bounds_ field
    // for every (parent) block that referenced this block by name.
    ++block_epoch_;
    bounds_dirty_ = true;
    last_error_ = KernelError::None;
    return true;
}

const CadBlock* CadDatabase::get_block(const std::string& name) const noexcept {
    const auto it = block_table_.find(name);
    return it == block_table_.end() ? nullptr : &it->second;
}

bool CadDatabase::has_block(const std::string& name) const noexcept {
    return block_table_.find(name) != block_table_.end();
}

bool CadDatabase::remove_block(const std::string& name) {
    const auto it = block_table_.find(name);
    if (it == block_table_.end()) {
        last_error_ = KernelError::UnknownBlock;
        return false;
    }
    // Refuse while any INSERT entity still references the block
    // (case-insensitive, via the block table's own key comparison).
    for (const auto& e : entities_) {
        if (e.type() == EntityType::Insert && block_table_.find(e.block_name()) == it) {
            last_error_ = KernelError::BlockInUse;
            return false;
        }
    }
    // And while another block nests it (invariant B).
    const auto find = [this](const std::string& n) { return get_block(n); };
    for (const auto& [bname, blk] : block_table_) {
        if (detail::block_nests(blk, &it->second, find)) {
            last_error_ = KernelError::BlockInUse;
            return false;
        }
    }
    // Inside a transaction the node is parked, not freed, so
    // rolling the removal back needs no allocation. Its content is dropped
    // (the journal entry holds the saved copy).
    const bool park = in_transaction_ && !rollback_in_progress_;
    if (park) {
        detail::reserve_extra(parked_block_nodes_, 1);
    }
    record_block(name);
    if (park) {
        BlockTable::node_type node = block_table_.extract(it);
        node.mapped() = CadBlock{};
        parked_block_nodes_.push_back(std::move(node));
    } else {
        block_table_.erase(it);
    }
    ++block_epoch_;
    bounds_dirty_ = true;
    last_error_ = KernelError::None;
    return true;
}

} // namespace nscad::kernel
