// NSCAD 2D CAD Kernel - layer table.
// Mutators, layer-flag queries, the layer index, and the layer-table journal hook.
#include "nscad/database.hpp"
#include "nscad/entities.hpp"
#include "nscad/geometry.hpp"
#include "nscad/transaction.hpp"
#include "internal/ascii_utils.hpp"
#include "internal/layer_rules.hpp"
#include "internal/reserve.hpp"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <string>
#include <utility>
#include <vector>

namespace nscad::kernel {

// Snapshots the layer table once per transaction, before its first
// structural change, so rollback/undo can restore it.
void CadDatabase::record_layer_table() {
    if (!in_transaction_ || rollback_in_progress_) return;
    if (recorded_since_savepoint(DeltaOp::LayerTable)) return;
    InverseDelta d{};
    d.op = DeltaOp::LayerTable;
    d.pre_layers = layers_;
    active_deltas_.push_back(std::move(d));
}

// One layer-record rule (src/internal/layer_rules.hpp): the name
// rule, a 24-bit color, a line weight in [0, 2.11] mm, a line type that is
// not empty, BYLAYER or BYBLOCK, and a finite transparency, which is then
// clamped to [0, 1] like set_layer_transparency(). A bad name keeps
// EmptyLayerName or InvalidLayerName; any other fault is
// InvalidLayerProperty. A negative (BYLAYER) line weight or a color
// sentinel used to be stored, and entities on the layer then resolved to
// a negative width or to the raw sentinel.
// Capacity for a new layer is reserved before the layer table is
// journalled, so no allocation follows the first write.
bool CadDatabase::add_layer(CadLayer layer) {
    last_error_ = detail::layer_record_error(layer);
    if (last_error_ != KernelError::None) {
        return false;
    }
    auto slot = layers_.begin();
    while (slot != layers_.end() && !detail::ascii_equals_ci(slot->name, layer.name)) {
        ++slot;
    }
    const std::size_t index = static_cast<std::size_t>(slot - layers_.begin());
    if (index == layers_.size()) {
        detail::reserve_extra(layers_, 1);
    }
    record_layer_table();
    if (index < layers_.size()) {
        layers_[index] = std::move(layer);
    } else {
        layers_.push_back(std::move(layer));
    }
    return true;
}

const CadLayer* CadDatabase::get_layer(const std::string& name) const noexcept {
    for (const auto& l : layers_) {
        if (detail::ascii_equals_ci(l.name, name)) return &l;
    }
    return nullptr;
}

bool CadDatabase::has_layer(const std::string& name) const noexcept {
    return get_layer(name) != nullptr;
}

bool CadDatabase::set_layer_visible(const std::string& name, bool visible) {
    last_error_ = KernelError::None;
    if (!has_layer(name)) {
        last_error_ = KernelError::UnknownLayer;
        return false;
    }
    for (auto& l : layers_) {
        if (detail::ascii_equals_ci(l.name, name)) {
            if (in_transaction_ && !rollback_in_progress_) {
                active_deltas_.push_back({DeltaOp::LayerState, 0, {}, {}, l.name, l});
            }
            l.visible = visible;
            bounds_dirty_ = true;
            return true;
        }
    }
    last_error_ = KernelError::UnknownLayer;
    return false;
}

bool CadDatabase::set_layer_locked(const std::string& name, bool locked) {
    last_error_ = KernelError::None;
    if (!has_layer(name)) {
        last_error_ = KernelError::UnknownLayer;
        return false;
    }
    for (auto& l : layers_) {
        if (detail::ascii_equals_ci(l.name, name)) {
            if (in_transaction_ && !rollback_in_progress_) {
                active_deltas_.push_back({DeltaOp::LayerState, 0, {}, {}, l.name, l});
            }
            l.locked = locked;
            return true;
        }
    }
    last_error_ = KernelError::UnknownLayer;
    return false;
}

bool CadDatabase::set_layer_frozen(const std::string& name, bool frozen) {
    last_error_ = KernelError::None;
    if (!has_layer(name)) {
        last_error_ = KernelError::UnknownLayer;
        return false;
    }
    for (auto& l : layers_) {
        if (detail::ascii_equals_ci(l.name, name)) {
            if (in_transaction_ && !rollback_in_progress_) {
                active_deltas_.push_back({DeltaOp::LayerState, 0, {}, {}, l.name, l});
            }
            l.frozen = frozen;
            bounds_dirty_ = true;
            return true;
        }
    }
    last_error_ = KernelError::UnknownLayer;
    return false;
}

bool CadDatabase::set_layer_plottable(const std::string& name, bool plottable) {
    last_error_ = KernelError::None;
    if (!has_layer(name)) {
        last_error_ = KernelError::UnknownLayer;
        return false;
    }
    for (auto& l : layers_) {
        if (detail::ascii_equals_ci(l.name, name)) {
            if (in_transaction_ && !rollback_in_progress_) {
                active_deltas_.push_back({DeltaOp::LayerState, 0, {}, {}, l.name, l});
            }
            l.plottable = plottable;
            return true;
        }
    }
    last_error_ = KernelError::UnknownLayer;
    return false;
}

bool CadDatabase::set_layer_transparency(const std::string& name, double transparency) {
    last_error_ = KernelError::None;
    if (!has_layer(name)) {
        last_error_ = KernelError::UnknownLayer;
        return false;
    }
    // std::clamp passes NaN through, so NaN used to be stored.
    if (!std::isfinite(transparency)) {
        last_error_ = KernelError::InvalidLayerProperty;
        return false;
    }
    for (auto& l : layers_) {
        if (detail::ascii_equals_ci(l.name, name)) {
            if (in_transaction_ && !rollback_in_progress_) {
                active_deltas_.push_back({DeltaOp::LayerState, 0, {}, {}, l.name, l});
            }
            l.transparency = std::clamp(transparency, 0.0, 1.0);
            return true;
        }
    }
    last_error_ = KernelError::UnknownLayer;
    return false;
}

std::size_t CadDatabase::load_standard_layers(
    const std::vector<CadLayer>& std_layers) {
    // All or nothing: every entry is checked with the
    // add_layer() rule (name and properties, src/internal/layer_rules.hpp)
    // before the first write, including entries that name a layer that
    // already exists. One bad entry refuses the whole list, and the first
    // bad entry in list order decides last_error(). Nothing is added and,
    // because record_layer_table() runs only after the check, no layer-table
    // delta is journalled. The properties used to be stored unchecked, so a
    // NaN line weight made the document unsavable.
    // Only missing layers are added. A layer that already exists
    // (matched case-insensitively, as in add_layer() and get_layer()) is
    // kept unchanged, as a CAD program ignores a duplicate definition. When
    // the list names a layer twice (LAYER_A and layer_a), the first entry wins
    // and the later one is skipped. The existing layer used to be
    // overwritten, so loading a catalog reset the colors a user had chosen,
    // and the case-sensitive match turned LAYER_A and layer_a into two layers.
    std::vector<CadLayer> items;
    items.reserve(std_layers.size());
    for (const auto& entry : std_layers) {
        CadLayer item = entry;
        last_error_ = detail::layer_record_error(item);
        if (last_error_ != KernelError::None) {
            return 0;
        }
        const auto same = [&item](const CadLayer& other) {
            return detail::ascii_equals_ci(other.name, item.name);
        };
        if (std::none_of(layers_.begin(), layers_.end(), same) &&
            std::none_of(items.begin(), items.end(), same)) {
            items.push_back(std::move(item));
        }
    }
    last_error_ = KernelError::None;
    if (items.empty()) {
        // Every layer is already there: nothing changes, nothing is journalled.
        return 0;
    }
    // The new table is built in a local copy and swapped in after
    // the journal entry: every copy (and allocation) happens before the
    // first write, so the table is never left partly updated.
    std::vector<CadLayer> next;
    next.reserve(layers_.size() + items.size());
    next.insert(next.end(), layers_.begin(), layers_.end());
    next.insert(next.end(), std::make_move_iterator(items.begin()),
                std::make_move_iterator(items.end()));
    record_layer_table();
    layers_.swap(next);
    bounds_dirty_ = true;
    return items.size();
}

std::vector<uint64_t> CadDatabase::find_by_layer(const std::string& layer) const {
    ensure_layer_index();
    const auto it = layer_index_.find(detail::to_ascii_upper_string(layer));
    if (it == layer_index_.end()) {
        return {};
    }
    return it->second;
}

std::vector<uint64_t> CadDatabase::find_visible() const {
    std::vector<uint64_t> result;
    result.reserve(entities_.size());
    for (const auto& ent : entities_) {
        const auto* lyr = get_layer(ent.layer);
        if (!lyr || lyr->is_visible()) {
            result.push_back(ent.id);
        }
    }
    return result;
}

std::vector<uint64_t> CadDatabase::find_selectable() const {
    std::vector<uint64_t> result;
    result.reserve(entities_.size());
    for (const auto& ent : entities_) {
        const auto* lyr = get_layer(ent.layer);
        if (!lyr || lyr->is_selectable()) {
            result.push_back(ent.id);
        }
    }
    return result;
}

std::vector<uint64_t> CadDatabase::find_plottable() const {
    std::vector<uint64_t> result;
    result.reserve(entities_.size());
    for (const auto& ent : entities_) {
        const auto* lyr = get_layer(ent.layer);
        if (!lyr || lyr->is_plottable()) {
            result.push_back(ent.id);
        }
    }
    return result;
}

void CadDatabase::ensure_layer_index() const {
    if (!layer_index_dirty_) {
        return;
    }
    layer_index_.clear();
    for (const auto& ent : entities_) {
        layer_index_[detail::to_ascii_upper_string(ent.layer)].push_back(ent.id);
    }
    layer_index_dirty_ = false;
}

} // namespace nscad::kernel
