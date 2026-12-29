// NSCAD 2D CAD Kernel - Style Tables Implementation (Linetype, TextStyle, DimStyle)
#include "nscad/database.hpp"
#include "nscad/precision.hpp"
#include "internal/ascii_utils.hpp"
#include "internal/name_checks.hpp"
#include "internal/reserve.hpp"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace nscad::kernel {

namespace {

using detail::ascii_equals_ci;
// Shared check that also detects NUL (src/internal/name_checks.hpp).
using detail::has_control_chars;

// One symbol-name rule for every table (src/internal/name_checks.hpp).
bool bad_style_name(const std::string& name) noexcept {
    return detail::symbol_name_fault(name) != detail::NameFault::None;
}

// Index of the entry named `name` (case-insensitive) or size().
template <typename T>
std::size_t style_slot(const std::vector<T>& table, const std::string& name) noexcept {
    std::size_t i = 0;
    while (i < table.size() && !ascii_equals_ci(table[i].name, name)) {
        ++i;
    }
    return i;
}

} // namespace

// Builds the built-in default tables apart from the database;
// clear() builds them before it changes anything.
CadDatabase::DefaultTables CadDatabase::default_tables() {
    DefaultTables t;
    t.layers.push_back(CadLayer{LAYER_DEFAULT, 0xFFFFFF, 0.25, "CONTINUOUS", true, false});

    t.linetypes.push_back(CadLinetype{"CONTINUOUS", "Solid line", {}, 0.0});
    t.linetypes.push_back(CadLinetype{"DASHED", "Dashed __ __ __ __", {12.7, -6.35}, 19.05});
    t.linetypes.push_back(CadLinetype{"HIDDEN", "Hidden _ _ _ _ _ _", {6.35, -3.175}, 9.525});
    t.linetypes.push_back(CadLinetype{"CENTER", "Center ____ _ ____ _", {31.75, -6.35, 6.35, -6.35}, 50.8});
    t.linetypes.push_back(CadLinetype{"PHANTOM", "Phantom ______ _ _ ______", {31.75, -6.35, 6.35, -6.35, 6.35, -6.35}, 63.5});
    t.linetypes.push_back(CadLinetype{"DOT", "Dot . . . . . . . .", {0.0, -6.35}, 6.35});

    t.text_styles.push_back(CadTextStyle{"STANDARD", "Arial", 0.0, 1.0, 0.0, false, false, false});

    t.dim_styles.push_back(DimStyle{});
    return t;
}

// Exchanges the four tables with `tables`. Does not allocate.
void CadDatabase::swap_tables(DefaultTables& tables) noexcept {
    layers_.swap(tables.layers);
    linetypes_.swap(tables.linetypes);
    text_styles_.swap(tables.text_styles);
    dim_styles_.swap(tables.dim_styles);
}

// Single source of the built-in defaults: adds every
// missing built-in default without touching existing records. The values are
// the same as in default_tables(). Each default is appended and
// rotated to the front: vector::insert at begin() trips a GCC 13 Release
// -Wnull-dereference false positive in the reallocation path.
void CadDatabase::ensure_defaults() {
    if (!has_layer(LAYER_DEFAULT)) {
        layers_.push_back(CadLayer{LAYER_DEFAULT, 0xFFFFFF, 0.25, "CONTINUOUS", true, false});
        std::rotate(layers_.begin(), layers_.end() - 1, layers_.end());
    }
    if (!has_linetype("CONTINUOUS")) {
        linetypes_.push_back(CadLinetype{"CONTINUOUS", "Solid line", {}, 0.0});
        std::rotate(linetypes_.begin(), linetypes_.end() - 1, linetypes_.end());
    }
    if (!has_text_style("STANDARD")) {
        text_styles_.push_back(CadTextStyle{"STANDARD", "Arial", 0.0, 1.0, 0.0, false, false, false});
        std::rotate(text_styles_.begin(), text_styles_.end() - 1, text_styles_.end());
    }
    if (!has_dim_style("STANDARD")) {
        dim_styles_.push_back(DimStyle{});
        std::rotate(dim_styles_.begin(), dim_styles_.end() - 1, dim_styles_.end());
    }
}

// ----- Linetype Table -----

// Snapshots a style table once per transaction, before its first structural
// change, so rollback/undo can restore it.
void CadDatabase::record_style_table(DeltaOp op) {
    if (!in_transaction_ || rollback_in_progress_) {
        return;
    }
    if (recorded_since_savepoint(op)) {
        return;
    }
    InverseDelta d{};
    d.op = op;
    if (op == DeltaOp::LinetypeTable) {
        d.pre_linetypes = linetypes_;
    } else if (op == DeltaOp::TextStyleTable) {
        d.pre_text_styles = text_styles_;
    } else if (op == DeltaOp::DimStyleTable) {
        d.pre_dim_styles = dim_styles_;
    } else {
        return;
    }
    active_deltas_.push_back(std::move(d));
}

bool CadDatabase::add_linetype(CadLinetype linetype) {
    // the error channel is reset on entry; a rejection records WHY.
    last_error_ = KernelError::None;
    if (bad_style_name(linetype.name)) {
        last_error_ = KernelError::InvalidLinetype;
        return false;
    }
    for (double p : linetype.pattern) {
        if (!std::isfinite(p)) {
            last_error_ = KernelError::InvalidLinetype;
            return false;
        }
    }
    if (!std::isfinite(linetype.pattern_length) || linetype.pattern_length < 0.0) {
        last_error_ = KernelError::InvalidLinetype;
        return false;
    }
    if (policy::is_zero(linetype.pattern_length) && !linetype.pattern.empty()) {
        double sum = 0.0;
        for (double p : linetype.pattern) {
            sum += std::abs(p);
        }
        linetype.pattern_length = sum;
    }

    // Capacity for a new entry is reserved before the journal entry.
    const std::size_t index = style_slot(linetypes_, linetype.name);
    if (index == linetypes_.size()) {
        detail::reserve_extra(linetypes_, 1);
    }
    record_style_table(DeltaOp::LinetypeTable);
    if (index < linetypes_.size()) {
        linetypes_[index] = std::move(linetype);
    } else {
        linetypes_.push_back(std::move(linetype));
    }
    return true;
}

const CadLinetype* CadDatabase::get_linetype(const std::string& name) const noexcept {
    for (const auto& l : linetypes_) {
        if (ascii_equals_ci(l.name, name)) {
            return &l;
        }
    }
    return nullptr;
}

bool CadDatabase::has_linetype(const std::string& name) const noexcept {
    return get_linetype(name) != nullptr;
}

// ----- Text Style Table -----

bool CadDatabase::add_text_style(CadTextStyle style) {
    // the error channel is reset on entry; a rejection records WHY.
    last_error_ = KernelError::None;
    if (bad_style_name(style.name)) {
        last_error_ = KernelError::InvalidTextStyle;
        return false;
    }
    if (has_control_chars(style.font_family)) {
        last_error_ = KernelError::InvalidTextStyle;
        return false;
    }
    if (!std::isfinite(style.fixed_height) || style.fixed_height < 0.0) {
        last_error_ = KernelError::InvalidTextStyle;
        return false;
    }
    if (!std::isfinite(style.width_factor) || style.width_factor <= 0.0) {
        last_error_ = KernelError::InvalidTextStyle;
        return false;
    }
    if (!std::isfinite(style.oblique_angle_rad)) {
        last_error_ = KernelError::InvalidTextStyle;
        return false;
    }

    // Capacity for a new entry is reserved before the journal entry.
    const std::size_t index = style_slot(text_styles_, style.name);
    if (index == text_styles_.size()) {
        detail::reserve_extra(text_styles_, 1);
    }
    record_style_table(DeltaOp::TextStyleTable);
    if (index < text_styles_.size()) {
        text_styles_[index] = std::move(style);
    } else {
        text_styles_.push_back(std::move(style));
    }
    return true;
}

const CadTextStyle* CadDatabase::get_text_style(const std::string& name) const noexcept {
    for (const auto& s : text_styles_) {
        if (ascii_equals_ci(s.name, name)) {
            return &s;
        }
    }
    return nullptr;
}

bool CadDatabase::has_text_style(const std::string& name) const noexcept {
    return get_text_style(name) != nullptr;
}

// ----- Dimension Style Table -----

KernelError CadDatabase::dim_style_error(const DimStyle& style) const noexcept {
    if (bad_style_name(style.name)) {
        return KernelError::InvalidDimStyle;
    }
    // one source of truth: DimStyle::validate()
    if (style.validate() != KernelError::None) {
        return KernelError::InvalidDimStyle;
    }
    return KernelError::None;
}

bool CadDatabase::add_dim_style(DimStyle style) {
    // the error channel is reset on entry; a rejection records WHY.
    last_error_ = KernelError::None;
    if (const KernelError err = dim_style_error(style); err != KernelError::None) {
        last_error_ = err;
        return false;
    }

    // Capacity for a new entry is reserved before the journal entry.
    const std::size_t index = style_slot(dim_styles_, style.name);
    if (index == dim_styles_.size()) {
        detail::reserve_extra(dim_styles_, 1);
    }
    record_style_table(DeltaOp::DimStyleTable);
    if (index < dim_styles_.size()) {
        dim_styles_[index] = std::move(style);
    } else {
        dim_styles_.push_back(std::move(style));
    }
    return true;
}

const DimStyle* CadDatabase::get_dim_style(const std::string& name) const noexcept {
    for (const auto& d : dim_styles_) {
        if (ascii_equals_ci(d.name, name)) {
            return &d;
        }
    }
    return nullptr;
}

bool CadDatabase::has_dim_style(const std::string& name) const noexcept {
    return get_dim_style(name) != nullptr;
}

} // namespace nscad::kernel
