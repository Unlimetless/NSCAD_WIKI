// Checks for opaque field records. A failure is InvalidSemanticField.
// The cost is an upper bound on a later extended-data payload, not a heap size.
#ifndef NSCAD_INTERNAL_SEMANTIC_CHECK_HPP
#define NSCAD_INTERNAL_SEMANTIC_CHECK_HPP

#include "nscad/geometry.hpp"
#include "nscad/checked_cast.hpp"
#include "nscad/limits.hpp"
#include "nscad/semantic.hpp"
#include <cmath>
#include <cstddef>
#include <cstring>
#include <string>
#include <string_view>

namespace nscad::kernel::detail {

[[nodiscard]] inline bool semantic_key_ok(std::string_view key) noexcept {
    if (key.empty() || key.size() > policy::MAX_SEMANTIC_KEY_BYTES) return false;
    for (const char ch : key) {
        const auto c = static_cast<unsigned char>(ch);
        if (c < 0x21 || c > 0x7E || c == '"' || c == '\\') return false;
    }
    return true;
}

[[nodiscard]] inline bool same_key(const std::string& a, const std::string& b) noexcept {
    return a.size() == b.size() && std::memcmp(a.data(), b.data(), a.size()) == 0;
}

// Well-formed UTF-8, no overlong form, no surrogate, no code point above
// U+10FFFF, and no byte in 0x00..0x1F or 0x7F. Length is the caller's cap.
[[nodiscard]] inline bool semantic_text_ok(std::string_view text) noexcept {
    if (text.size() > policy::MAX_SEMANTIC_TEXT_BYTES) return false;
    for (std::size_t i = 0; i < text.size();) {
        const auto c = static_cast<unsigned char>(text[i]);
        if (c <= 0x1F || c == 0x7F) return false;
        if (c < 0x80) {
            ++i;
            continue;
        }
        std::size_t need = 0;
        if (c >= 0xC2 && c <= 0xDF) need = 2;
        else if (c >= 0xE0 && c <= 0xEF) need = 3;
        else if (c >= 0xF0 && c <= 0xF4) need = 4;
        else return false;
        if (i + need > text.size()) return false;
        for (std::size_t k = 1; k < need; ++k) {
            if ((static_cast<unsigned char>(text[i + k]) & 0xC0) != 0x80) return false;
        }
        const auto c1 = static_cast<unsigned char>(text[i + 1]);
        if (c == 0xE0 && c1 < 0xA0) return false;
        if (c == 0xED && c1 >= 0xA0) return false;
        if (c == 0xF0 && c1 < 0x90) return false;
        if (c == 0xF4 && c1 > 0x8F) return false;
        i += need;
    }
    return true;
}

[[nodiscard]] inline KernelError semantic_scalar_error(const SemanticValue& value) noexcept {
    switch (value.kind) {
        case SemanticKind::Int: {
            // Compare as integers. A cast to double first would round
            // 2^53+1 back into range and store it as 2^53.
            constexpr std::int64_t kExact = static_cast<std::int64_t>(policy::MAX_SAFE_INTEGRAL);
            if (value.i > kExact || value.i < -kExact) return KernelError::InvalidSemanticField;
            return KernelError::None;
        }
        case SemanticKind::Real:
            return std::isfinite(value.r) ? KernelError::None : KernelError::InvalidSemanticField;
        case SemanticKind::Text:
            return semantic_text_ok(value.text) ? KernelError::None : KernelError::InvalidSemanticField;
        case SemanticKind::Ref:
            if (value.ref != 0 && value.ref > policy::MAX_ENTITY_ID) {
                return KernelError::InvalidSemanticField;
            }
            return KernelError::None;
        case SemanticKind::List:
            return KernelError::InvalidSemanticField;
    }
    return KernelError::InvalidSemanticField;
}

[[nodiscard]] inline std::size_t semantic_text_bytes(const SemanticValue& value) noexcept {
    return value.kind == SemanticKind::Text ? value.text.size() : 0;
}

// Heap held by the records: the field objects, their keys, and their texts.
// capacity() is not counted. The encoded-size cost is a different number.
[[nodiscard]] inline std::size_t semantic_stored_bytes(const SemanticValue& value) noexcept {
    std::size_t b = value.text.size();
    b += value.items.size() * sizeof(SemanticValue);
    for (const SemanticValue& item : value.items) {
        b += semantic_stored_bytes(item);
    }
    return b;
}

[[nodiscard]] inline std::size_t semantic_stored_bytes(const std::vector<SemanticField>& fields) noexcept {
    std::size_t b = 0;
    for (const SemanticField& field : fields) {
        b += sizeof(SemanticField) + field.key.size() + semantic_stored_bytes(field.value);
    }
    return b;
}

[[nodiscard]] inline KernelError semantic_fields_error(const std::vector<SemanticField>& fields) noexcept {
    if (fields.size() > policy::MAX_SEMANTIC_FIELDS) return KernelError::InvalidSemanticField;
    for (const SemanticField& field : fields) {
        if (!semantic_key_ok(field.key)) return KernelError::InvalidSemanticField;
        if (field.value.kind == SemanticKind::List) {
            if (field.value.items.size() > policy::MAX_SEMANTIC_LIST_ITEMS) {
                return KernelError::InvalidSemanticField;
            }
            for (const SemanticValue& item : field.value.items) {
                if (const KernelError err = semantic_scalar_error(item); err != KernelError::None) return err;
            }
        } else if (const KernelError err = semantic_scalar_error(field.value); err != KernelError::None) {
            return err;
        }
    }
    for (std::size_t i = 0; i < fields.size(); ++i) {
        for (std::size_t j = i + 1; j < fields.size(); ++j) {
            if (same_key(fields[i].key, fields[j].key)) return KernelError::InvalidSemanticField;
        }
    }
    // 16 + key per field, 8 for a list, 40 + text bytes per scalar.
    std::size_t cost = 0;
    for (const SemanticField& field : fields) {
        const std::size_t key_cost = 16 + field.key.size();
        if (key_cost > policy::MAX_SEMANTIC_BYTES || cost > policy::MAX_SEMANTIC_BYTES - key_cost) {
            return KernelError::InvalidSemanticField;
        }
        cost += key_cost;
        if (field.value.kind == SemanticKind::List) {
            if (cost > policy::MAX_SEMANTIC_BYTES - 8) return KernelError::InvalidSemanticField;
            cost += 8;
            for (const SemanticValue& item : field.value.items) {
                const std::size_t item_cost = 40 + semantic_text_bytes(item);
                if (item_cost > policy::MAX_SEMANTIC_BYTES || cost > policy::MAX_SEMANTIC_BYTES - item_cost) {
                    return KernelError::InvalidSemanticField;
                }
                cost += item_cost;
            }
        } else {
            const std::size_t value_cost = 40 + semantic_text_bytes(field.value);
            if (value_cost > policy::MAX_SEMANTIC_BYTES || cost > policy::MAX_SEMANTIC_BYTES - value_cost) {
                return KernelError::InvalidSemanticField;
            }
            cost += value_cost;
        }
    }
    return KernelError::None;
}

} // namespace nscad::kernel::detail

#endif // NSCAD_INTERNAL_SEMANTIC_CHECK_HPP
