// NSCAD 2D CAD Kernel - Transaction Guard Implementation (FAZ 4.3)
#include "nscad/transaction.hpp"
#include "nscad/database.hpp"
#include "internal/ascii_utils.hpp"
#include "internal/semantic_check.hpp"

namespace nscad::kernel {

namespace {

// Journal size estimate helpers: object size plus owned heap
// content (size(), not capacity()).
std::size_t str_bytes(const std::string& s) noexcept { return s.size(); }

std::size_t polygon_bytes(const Polygon2D& p) noexcept {
    return p.vertices.size() * sizeof(Point2D);
}

std::size_t entity_bytes(const CadEntity& e) noexcept {
    std::size_t b = sizeof(CadEntity);
    b += str_bytes(e.layer) + str_bytes(e.line_type);
    b += detail::semantic_stored_bytes(e.fields);
    switch (e.type()) {
        case EntityType::Polyline:
            b += e.points().size() * sizeof(Point2D);
            b += e.bulges().size() * sizeof(double);
            break;
        case EntityType::Leader:
            b += e.points().size() * sizeof(Point2D);
            b += e.leader_tips().size() * sizeof(Point2D);
            b += str_bytes(e.text_value());
            break;
        case EntityType::Text:
        case EntityType::MText:
            b += str_bytes(e.text_value());
            break;
        case EntityType::Dimension:
            b += str_bytes(e.text_override());
            b += str_bytes(e.dim_unit_suffix());
            b += str_bytes(e.dim_style_name());
            break;
        case EntityType::Insert:
            b += str_bytes(e.block_name());
            for (const auto& a : e.attribute_values()) {
                b += sizeof(AttributeValue) + str_bytes(a.value);
            }
            break;
        case EntityType::Hatch: {
            const HatchKernel& h = e.hatch();
            b += str_bytes(h.pattern_id);
            b += h.boundary_ids.size() * sizeof(uint64_t);
            for (const auto& loop : h.boundary_loops) {
                b += sizeof(PolygonWithHoles) + polygon_bytes(loop.outer);
                for (const auto& hole : loop.holes) {
                    b += sizeof(Polygon2D) + polygon_bytes(hole);
                }
            }
            for (const auto& loop : h.curve_loops) {
                b += sizeof(CurveRegion) + loop.outer.vertices.size() * sizeof(Point2D) +
                     loop.outer.bulges.size() * sizeof(double);
                for (const auto& hole : loop.holes) {
                    b += sizeof(BulgeRing) + hole.vertices.size() * sizeof(Point2D) +
                         hole.bulges.size() * sizeof(double);
                }
            }
            break;
        }
        default:
            break;
    }
    return b;
}

std::size_t block_bytes(const CadBlock& blk) noexcept {
    std::size_t b = sizeof(CadBlock) + str_bytes(blk.name) + str_bytes(blk.description);
    for (const auto& e : blk.entities) {
        b += entity_bytes(e);
    }
    for (const auto& d : blk.attribute_defs) {
        b += sizeof(AttributeDef) + str_bytes(d.tag) + str_bytes(d.prompt) +
             str_bytes(d.default_value);
    }
    b += detail::semantic_stored_bytes(blk.fields);
    return b;
}

std::size_t delta_bytes(const InverseDelta& d) noexcept {
    std::size_t b = sizeof(InverseDelta) + str_bytes(d.layer_name) + str_bytes(d.block_name);
    if (d.pre_entity) {
        b += entity_bytes(*d.pre_entity);
    }
    if (d.pre_layer) {
        b += str_bytes(d.pre_layer->name) + str_bytes(d.pre_layer->line_type);
    }
    if (d.pre_layers) {
        for (const auto& l : *d.pre_layers) {
            b += sizeof(CadLayer) + str_bytes(l.name) + str_bytes(l.line_type);
        }
    }
    if (d.pre_linetypes) {
        for (const auto& l : *d.pre_linetypes) {
            b += sizeof(CadLinetype) + str_bytes(l.name) + str_bytes(l.description) +
                 l.pattern.size() * sizeof(double);
        }
    }
    if (d.pre_text_styles) {
        for (const auto& t : *d.pre_text_styles) {
            b += sizeof(CadTextStyle) + str_bytes(t.name) + str_bytes(t.font_family);
        }
    }
    if (d.pre_dim_styles) {
        for (const auto& s : *d.pre_dim_styles) {
            b += sizeof(DimStyle) + str_bytes(s.name) + str_bytes(s.unit_suffix);
        }
    }
    if (d.pre_constraints) {
        b += d.pre_constraints->size() * sizeof(Constraint);
    }
    if (d.pre_block) {
        b += str_bytes(d.pre_block->first) + block_bytes(d.pre_block->second);
    }
    if (d.pre_order) {
        b += d.pre_order->size() * sizeof(uint64_t);
    }
    return b;
}

} // namespace

std::size_t estimate_bytes(const CadTransaction& tx) noexcept {
    std::size_t b = sizeof(CadTransaction);
    for (const auto& d : tx.deltas) {
        b += delta_bytes(d);
    }
    return b;
}

// The guard used to call begin_transaction() and then end
// whatever transaction was open. Built inside an open transaction, its
// begin was refused (NestedTransaction), yet its destructor rolled back the
// OUTER transaction and commit() committed it early: a helper with its own
// guard silently undid the caller's work. A guard now records what it
// opened (its transaction serial and, when nested, a savepoint) and ends
// only that.
TransactionGuard::TransactionGuard(CadDatabase& db)
    : db_(db) {
    if (db_.in_transaction_) {
        nested_ = true;
        serial_ = db_.transaction_serial_;
        mark_ = db_.active_deltas_.size();
        outer_mark_ = db_.savepoint_mark_;
        db_.savepoint_mark_ = mark_;
        db_.last_error_ = KernelError::None;
    } else if (db_.begin_transaction()) {
        serial_ = db_.transaction_serial_;
    }
}

TransactionGuard::~TransactionGuard() {
    rollback();
}

bool TransactionGuard::owns_open_scope() const noexcept {
    if (serial_ == 0 || !db_.in_transaction_ || db_.transaction_serial_ != serial_) {
        return false;
    }
    // A nested guard owns the innermost savepoint only; an outer guard that
    // already ended reset the mark, so a stale inner guard does nothing.
    return !nested_ ||
           (db_.savepoint_mark_ == mark_ && db_.active_deltas_.size() >= mark_);
}

void TransactionGuard::commit() noexcept {
    if (ended_) {
        return;
    }
    ended_ = true;
    if (!owns_open_scope()) {
        return;
    }
    if (nested_) {
        // The work since the savepoint simply stays in the outer transaction.
        db_.savepoint_mark_ = outer_mark_;
        db_.last_error_ = KernelError::None;
        return;
    }
    db_.commit_transaction();
}

void TransactionGuard::rollback() noexcept {
    if (ended_) {
        return;
    }
    ended_ = true;
    if (!owns_open_scope()) {
        return;
    }
    if (nested_) {
        db_.rollback_deltas(mark_);
        db_.savepoint_mark_ = outer_mark_;
        db_.last_error_ = KernelError::None;
        return;
    }
    db_.rollback_transaction();
}

bool CadDatabase::begin_transaction() noexcept {
    last_error_ = KernelError::None;
    if (in_transaction_) {
        last_error_ = KernelError::NestedTransaction;
        return false; // Reentrant transactions rejected
    }
    in_transaction_ = true;
    ++transaction_serial_;
    savepoint_mark_ = 0;
    active_deltas_.clear();
    recorded_block_names_.clear();  // per-transaction block delta set
    release_parked_nodes();
    return true;
}

bool CadDatabase::commit_transaction() noexcept {
    last_error_ = KernelError::None;
    if (!in_transaction_) {
        last_error_ = KernelError::NoActiveTransaction;
        return false;
    }
    // Journal first, then end the transaction. The journal push
    // allocates nothing (UndoStack keeps fixed rings), so there is no point
    // where the redo history is cleared or the transaction is closed but
    // the committed work is not in the undo history yet.
    bool dropped = false;
    if (!active_deltas_.empty()) {
        // Multi-step undo: journal the committed deltas instead of
        // discarding them. UndoStack::push clears the redo journal
        // (Principle 1) and front-trims beyond MAX_DEPTH or the byte budget.
        // A transaction larger than the whole budget stays
        // applied but is not journalled; the history is cleared and
        // reported through history_dropped().
        dropped = !undo_stack_.push(CadTransaction{std::move(active_deltas_)});
    }
    active_deltas_.clear();
    recorded_block_names_.clear();
    release_parked_nodes();
    in_transaction_ = false;
    savepoint_mark_ = 0;
    history_dropped_ = dropped;
    return true;
}

bool CadDatabase::rollback_transaction() noexcept {
    last_error_ = KernelError::None;
    if (!in_transaction_) {
        last_error_ = KernelError::NoActiveTransaction;
        return false;
    }
    rollback_deltas(0);
    in_transaction_ = false;
    savepoint_mark_ = 0;
    last_error_ = KernelError::None;
    return true;
}

// Rollback allocates nothing, so it cannot fail half way. It
// used to copy every saved entity, layer, table and block back out of the
// journal and give each restored entity a new index entry; rollback is
// noexcept, so a failed allocation there ended the program with the
// document half restored. Now:
//   - the saved values are MOVED back: the entries are dropped right after;
//   - a removed entity or block gets back the node its removal parked
//     (remove_entity, remove_block), so no node is allocated;
//   - the draw order is restored by swapping entities in place.
// Re-inserting a parked index node does not rehash: the index never holds
// more entries during rollback than it held at some point of the
// transaction, and the bucket array never shrinks during a transaction
// (detail::reserve_buckets). entities_ likewise never needs more capacity
// than the transaction already reached.
void CadDatabase::rollback_deltas(std::size_t from) noexcept {
    if (from > active_deltas_.size()) {
        return;
    }
    rollback_in_progress_ = true;
    for (std::size_t i = active_deltas_.size(); i > from; --i) {
        InverseDelta& d = active_deltas_[i - 1];
        switch (d.op) {
            case DeltaOp::Add:
                remove_entity(d.entity_id);
                break;
            case DeltaOp::Remove:
                if (d.pre_entity) {
                    restore_entity(std::move(*d.pre_entity));
                }
                break;
            // A Move entry keeps the entity as it was; restoring
            // that value is exact, where moving back by -delta could round.
            case DeltaOp::Update:
            case DeltaOp::Move:
                if (d.pre_entity) {
                    const auto it = id_index_.find(d.pre_entity->id);
                    if (it != id_index_.end()) {
                        entities_[it->second] = std::move(*d.pre_entity);
                    }
                }
                break;
            case DeltaOp::LayerState:
                if (d.pre_layer.has_value()) {
                    // One move: the loop assigns the first matching layer and
                    // stops, so later names do not observe a moved-from layer.
                    CadLayer restored = std::move(d.pre_layer.value());
                    for (auto& lyr : layers_) {
                        if (detail::ascii_equals_ci(lyr.name, d.layer_name)) {
                            lyr = std::move(restored);
                            break;
                        }
                    }
                }
                break;
            case DeltaOp::LayerTable:
                if (d.pre_layers) {
                    layers_ = std::move(*d.pre_layers);
                }
                break;
            case DeltaOp::LinetypeTable:
                if (d.pre_linetypes) {
                    linetypes_ = std::move(*d.pre_linetypes);
                }
                break;
            case DeltaOp::TextStyleTable:
                if (d.pre_text_styles) {
                    text_styles_ = std::move(*d.pre_text_styles);
                }
                break;
            case DeltaOp::DimStyleTable:
                if (d.pre_dim_styles) {
                    dim_styles_ = std::move(*d.pre_dim_styles);
                }
                break;
            case DeltaOp::BlockDefs:
                // Per-block rollback: restore only the block this
                // delta belongs to (the original key spelling is preserved).
                restore_block(d);
                break;
            case DeltaOp::DrawOrder:
                if (d.pre_order) restore_draw_order(*d.pre_order);
                break;
            case DeltaOp::ConstraintTable:
                if (d.pre_constraints) constraints_.constraints() = std::move(*d.pre_constraints);
                break;
        }
    }
    // / A block stays marked as recorded only while a
    // delta that is kept still holds its first state.
    if (from == 0) {
        recorded_block_names_.clear();
    } else {
        const BlockNameLess less{};
        for (std::size_t i = from; i < active_deltas_.size(); ++i) {
            const InverseDelta& d = active_deltas_[i];
            if (d.op != DeltaOp::BlockDefs) {
                continue;
            }
            bool kept = false;
            for (std::size_t j = 0; j < from && !kept; ++j) {
                const InverseDelta& k = active_deltas_[j];
                kept = k.op == DeltaOp::BlockDefs && !less(k.block_name, d.block_name) &&
                       !less(d.block_name, k.block_name);
            }
            if (!kept) {
                recorded_block_names_.erase(d.block_name);
            }
        }
    }
    active_deltas_.erase(active_deltas_.begin() + static_cast<std::ptrdiff_t>(from),
                         active_deltas_.end());
    if (from == 0) {
        release_parked_nodes();
    }
    rollback_in_progress_ = false;
    bounds_dirty_ = true;
    spatial_index_dirty_ = true;
    layer_index_dirty_ = true;
}

// Puts a removed entity back at the end with an index node
// parked by its removal. Each Remove entry parked exactly one node, so one
// is always there; the allocating branch only keeps the index right if
// that ever stops being true.
void CadDatabase::restore_entity(CadEntity&& entity) noexcept {
    const std::size_t pos = entities_.size();
    if (!parked_index_nodes_.empty()) {
        auto node = std::move(parked_index_nodes_.back());
        parked_index_nodes_.pop_back();
        node.key() = entity.id;
        node.mapped() = pos;
        id_index_.insert(std::move(node));
    } else {
        id_index_.emplace(entity.id, pos);
    }
    entities_.push_back(std::move(entity));
}

// Frees the nodes parked by the transaction that just ended.
void CadDatabase::release_parked_nodes() noexcept {
    parked_index_nodes_.clear();
    parked_block_nodes_.clear();
}

bool CadDatabase::recorded_since_savepoint(DeltaOp op) const noexcept {
    for (std::size_t i = savepoint_mark_; i < active_deltas_.size(); ++i) {
        if (active_deltas_[i].op == op) {
            return true;
        }
    }
    return false;
}

bool CadDatabase::block_recorded_since_savepoint(const std::string& name) const noexcept {
    if (recorded_block_names_.find(name) == recorded_block_names_.end()) {
        return false;
    }
    if (savepoint_mark_ == 0) {
        return true;
    }
    const BlockNameLess less{};
    for (std::size_t i = savepoint_mark_; i < active_deltas_.size(); ++i) {
        const InverseDelta& d = active_deltas_[i];
        if (d.op == DeltaOp::BlockDefs && !less(d.block_name, name) && !less(name, d.block_name)) {
            return true;
        }
    }
    return false;
}

// The old end_own_transaction(own, ok) ended only a transaction
// the operation had opened itself. Inside a caller's transaction a failed
// step left the steps before it in place: with an entity limit of 4 and
// three lines selected, copy_selection() returned 0 (EntityLimitExceeded)
// and kept one copy. The scope is now a TransactionGuard, which opens a
// savepoint inside an open transaction, so a failure reverts exactly the
// work of the operation in both cases.
void CadDatabase::end_op_scope(TransactionGuard& scope, bool ok) noexcept {
    if (ok) {
        scope.commit();
        return;
    }
    // The rollback resets last_error_ like every mutating call. The
    // operation reports why its step failed, so that error is kept.
    const KernelError err = last_error_;
    scope.rollback();
    last_error_ = err;
}

} // namespace nscad::kernel
