// NSCAD 2D CAD Kernel - entity draw order.
// record/restore_draw_order and the four move_* helpers (move_in_draw_order).
#include "nscad/database.hpp"
#include "nscad/entities.hpp"
#include "nscad/geometry.hpp"
#include "nscad/transaction.hpp"
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

namespace nscad::kernel {

// Snapshots the entity draw order once per transaction, before its first
// reorder or removal, so rollback/undo restore the original order.
void CadDatabase::record_draw_order() {
    if (!in_transaction_ || rollback_in_progress_) return;
    if (recorded_since_savepoint(DeltaOp::DrawOrder)) return;
    InverseDelta d{};
    d.op = DeltaOp::DrawOrder;
    std::vector<uint64_t> order;
    order.reserve(entities_.size());
    for (const auto& e : entities_) order.push_back(e.id);
    d.pre_order = std::move(order);
    active_deltas_.push_back(std::move(d));
}

// Reorders entities_ to match `order`. No-op if the id sets differ (defensive).
// The entities are swapped into place, so nothing is allocated:
// slot i receives the entity that `order` puts there, looked up through
// id_index_, which is kept current after every swap. The old version built
// a new vector, which allocated during rollback and could also leave
// entities_ with less capacity than the transaction had reached.
// libstdc++ unordered_map::end() is a null hash node, so GCC -O3
// -Wnull-dereference rejects an unchecked find()->second. The iterators
// are checked beside the read. Both scans finish before the first swap.
// The loop only stores mapped values, so those keys stay present and the
// in-loop checks do not run. A scan miss returns with entities_ untouched
// and inserts nothing.
void CadDatabase::restore_draw_order(const std::vector<uint64_t>& order) noexcept {
    if (order.size() != entities_.size()) return;
    for (uint64_t id : order) {
        if (id_index_.find(id) == id_index_.end()) return;
    }
    for (const CadEntity& entity : entities_) {
        if (id_index_.find(entity.id) == id_index_.end()) return;
    }
    for (std::size_t i = 0; i < order.size(); ++i) {
        const auto placed = id_index_.find(order[i]);
        if (placed == id_index_.end()) return;
        const std::size_t j = placed->second;
        if (j <= i) continue;  // already in place (or a repeated id)
        const auto moved = id_index_.find(entities_[i].id);
        if (moved == id_index_.end()) return;
        std::swap(entities_[i], entities_[j]);
        moved->second = j;
        placed->second = i;
    }
}

// The one body of the four draw order moves: the entity in slot
// from ends in slot to. The old order is journaled once, and the layer index
// is marked stale because find_by_layer() lists ids in draw order; the
// bounds and the spatial index do not depend on the order.
// Only the entity in slot from changes its place, so it must not
// be on a locked layer, while a locked reference may stay where it is: the
// order of two locked entities never changes.
bool CadDatabase::move_in_draw_order(std::size_t from, std::size_t to) {
    if (const CadLayer* lyr = get_layer(entities_[from].layer); lyr && lyr->locked) {
        last_error_ = KernelError::LayerLocked;
        return false;
    }
    if (from != to) {
        record_draw_order();
        const auto base = entities_.begin();
        const auto lo = static_cast<std::ptrdiff_t>(std::min(from, to));
        const auto hi = static_cast<std::ptrdiff_t>(std::max(from, to));
        if (from < to) {
            std::rotate(base + lo, base + lo + 1, base + hi + 1);
        } else {
            std::rotate(base + lo, base + hi, base + hi + 1);
        }
        // The rotated span still holds the same entity ids, each already a
        // key. The end() check is the null hash node GCC -O3 warns on; a
        // hit only stores the new slot and does not allocate. A miss would
        // be a broken index, and the rotate above has already happened, so
        // this does not report a new error or roll the span back.
        for (std::size_t i = std::min(from, to); i <= std::max(from, to); ++i) {
            const auto it = id_index_.find(entities_[i].id);
            if (it != id_index_.end()) it->second = i;
        }
        layer_index_dirty_ = true;
    }
    last_error_ = KernelError::None;
    return true;
}

bool CadDatabase::move_to_front(uint64_t id) {
    const auto it = id_index_.find(id);
    if (it == id_index_.end()) {
        last_error_ = KernelError::UnknownEntity;
        return false;
    }
    return move_in_draw_order(it->second, entities_.size() - 1);
}

bool CadDatabase::move_to_back(uint64_t id) {
    const auto it = id_index_.find(id);
    if (it == id_index_.end()) {
        last_error_ = KernelError::UnknownEntity;
        return false;
    }
    return move_in_draw_order(it->second, 0);
}

bool CadDatabase::move_above(uint64_t target_id, uint64_t ref_id) {
    if (target_id == ref_id) {
        last_error_ = KernelError::None;
        return true;
    }
    const auto it_tgt = id_index_.find(target_id);
    const auto it_ref = id_index_.find(ref_id);
    if (it_tgt == id_index_.end() || it_ref == id_index_.end()) {
        last_error_ = KernelError::UnknownEntity;
        return false;
    }
    const std::size_t tgt_idx = it_tgt->second;
    const std::size_t ref_idx = it_ref->second;
    return move_in_draw_order(tgt_idx, (tgt_idx < ref_idx) ? ref_idx : (ref_idx + 1));
}

bool CadDatabase::move_below(uint64_t target_id, uint64_t ref_id) {
    if (target_id == ref_id) {
        last_error_ = KernelError::None;
        return true;
    }
    const auto it_tgt = id_index_.find(target_id);
    const auto it_ref = id_index_.find(ref_id);
    if (it_tgt == id_index_.end() || it_ref == id_index_.end()) {
        last_error_ = KernelError::UnknownEntity;
        return false;
    }
    const std::size_t tgt_idx = it_tgt->second;
    const std::size_t ref_idx = it_ref->second;
    return move_in_draw_order(tgt_idx, (tgt_idx < ref_idx) ? (ref_idx - 1) : ref_idx);
}

} // namespace nscad::kernel
