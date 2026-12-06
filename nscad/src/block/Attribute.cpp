// NSCAD 2D CAD Kernel - Block Attribute Implementation
// CadBlock ATTDEF management + attribute-to-text explosion with CAD/ATTRIB
// rendering semantics. Pure data operations; zero database coupling.
#include "nscad/attribute.hpp"
#include "nscad/entities.hpp"
#include "nscad/policy.hpp"
#include "internal/ascii_utils.hpp"
#include "internal/attribute_ids.hpp"
#include "internal/name_checks.hpp"

#include <algorithm>
#include <cmath>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace nscad::kernel {

// The old add did `def.id = next_attr_def_id_++` with no
// check: at UINT64_MAX it issued UINT64_MAX, then the reserved id 0, then 1
// again, and a counter that lagged behind ids pushed into the public
// attribute_defs vector (or loaded) issued an id that was already taken.
// The next id is now derived from the counter AND the ids present, and it
// saturates at MAX_ENTITY_ID + 1 (an id above the cap leaves no valid id
// after it). Linear in attribute_defs, like get/remove_attribute_def.
uint64_t CadBlock::next_attribute_def_id() const noexcept {
    uint64_t next = next_attr_def_id_;
    for (const auto& def : attribute_defs) {
        if (def.id >= next) {
            next = (def.id < policy::MAX_ENTITY_ID) ? def.id + 1 : policy::MAX_ENTITY_ID + 1;
        }
    }
    return next;
}

void CadBlock::restore_attribute_def_high_water(uint64_t next) noexcept {
    if (next > next_attr_def_id_ && next <= policy::MAX_ENTITY_ID + 1) {
        next_attr_def_id_ = next;
    }
}

uint64_t CadBlock::add_attribute_def(AttributeDef def) {
    KernelError ignored = KernelError::None;
    return add_attribute_def(std::move(def), ignored);
}

uint64_t CadBlock::add_attribute_def(AttributeDef def, KernelError& error) {
    // A definition that breaks the ATTDEF rule is refused here,
    // before an id is issued, instead of being found later by add_block.
    const KernelError def_error = detail::attribute_def_error(*this, def);
    if (def_error != KernelError::None) {
        error = def_error;
        return 0;
    }
    const uint64_t id = next_attribute_def_id();
    next_attr_def_id_ = id;
    if (id > policy::MAX_ENTITY_ID) {
        error = KernelError::InvalidAttributeDefId;   // id space exhausted
        return 0;
    }
    def.id = id;
    attribute_defs.push_back(std::move(def));
    next_attr_def_id_ = id + 1;
    error = KernelError::None;
    return id;
}

namespace detail {

bool attribute_def_ids_valid(const CadBlock& block) {
    std::vector<uint64_t> ids;
    ids.reserve(block.attribute_defs.size());
    for (const auto& def : block.attribute_defs) {
        if (def.id == 0 || def.id > policy::MAX_ENTITY_ID) {
            return false;
        }
        ids.push_back(def.id);
    }
    std::sort(ids.begin(), ids.end());
    return std::adjacent_find(ids.begin(), ids.end()) == ids.end();
}

namespace {

// The tag follows the symbol name rule of name_checks.hpp (not
// empty, at most MAX_SYMBOL_NAME bytes, no control character) and may not
// contain the two characters AutoCAD refuses in a tag: a space and an
// exclamation mark.
constexpr std::string_view ATTDEF_TAG_PUNCTUATION = " !";

// The only ATTDEF flag bits the kernel defines.
constexpr uint32_t KNOWN_ATTRIB_FLAGS = ATTRIB_CONST | ATTRIB_VERIFY | ATTRIB_PRESET;

bool has_nul(const std::string& s) noexcept {
    return s.find(char{0}) != std::string::npos;
}

// Every field rule of one definition; tag uniqueness is checked
// by the callers against the rest of the block.
bool attribute_def_fields_valid(const AttributeDef& def) noexcept {
    if (symbol_name_fault(def.tag, ATTDEF_TAG_PUNCTUATION) != NameFault::None) {
        return false;
    }
    if ((def.flags & ~KNOWN_ATTRIB_FLAGS) != 0u) {
        return false;   // unknown flag bit
    }
    // 0 is "not given"; a negative or non-finite height used to be stored
    // and made the document unsaveable (JSON has no NaN or infinity).
    if (!std::isfinite(def.text_height) || def.text_height < 0.0) {
        return false;
    }
    if (static_cast<uint8_t>(def.text_halign) > static_cast<uint8_t>(TextHAlign::Right) ||
        static_cast<uint8_t>(def.text_valign) > static_cast<uint8_t>(TextVAlign::Top)) {
        return false;
    }
    return !has_nul(def.prompt) && !has_nul(def.default_value);
}

} // anonymous namespace

KernelError attribute_def_error(const CadBlock& block) {
    if (!attribute_def_ids_valid(block)) {
        return KernelError::InvalidAttributeDefId;
    }
    std::vector<std::string> tags;
    tags.reserve(block.attribute_defs.size());
    for (const auto& def : block.attribute_defs) {
        if (!attribute_def_fields_valid(def)) {
            return KernelError::InvalidAttributeDef;
        }
        tags.push_back(to_ascii_upper_string(def.tag));
    }
    std::sort(tags.begin(), tags.end());
    if (std::adjacent_find(tags.begin(), tags.end()) != tags.end()) {
        return KernelError::InvalidAttributeDef;
    }
    return KernelError::None;
}

KernelError attribute_def_error(const CadBlock& block, const AttributeDef& candidate) {
    if (!attribute_def_fields_valid(candidate)) {
        return KernelError::InvalidAttributeDef;
    }
    for (const auto& def : block.attribute_defs) {
        if (ascii_equals_ci(def.tag, candidate.tag)) {
            return KernelError::InvalidAttributeDef;
        }
    }
    return KernelError::None;
}

} // namespace detail

bool CadBlock::remove_attribute_def(uint64_t def_id) {
    for (std::size_t i = 0; i < attribute_defs.size(); ++i) {
        if (attribute_defs[i].id == def_id) {
            // Snapshot the next id before the erase. Dropping the highest
            // id must not free it. The next save writes that high-water.
            next_attr_def_id_ = next_attribute_def_id();
            attribute_defs.erase(attribute_defs.begin() + static_cast<std::ptrdiff_t>(i));
            return true; // Ids are never recycled.
        }
    }
    return false;
}

std::optional<AttributeDef> CadBlock::get_attribute_def(uint64_t def_id) const {
    for (const auto& def : attribute_defs) {
        if (def.id == def_id) {
            return def;
        }
    }
    return std::nullopt;
}

std::optional<AttributeDef> CadBlock::find_attribute_def(std::string_view tag) const {
    for (const auto& def : attribute_defs) {
        if (detail::ascii_equals_ci(def.tag, tag)) {
            return def;
        }
    }
    return std::nullopt;
}

namespace attribute_ops {

std::vector<CadEntity> explode_attributes_to_text(
    const std::vector<AttributeValue>& values, const CadBlock& block) {
    std::vector<CadEntity> texts;
    texts.reserve(values.size());
    // Root cause of the O(values x defs) cost: the definition was resolved
    // per value with block.get_attribute_def(), which scans attribute_defs
    // linearly and copies the AttributeDef (strings included). The lookup is
    // therefore done once, in a local id -> definition index. emplace keeps
    // the FIRST definition of a repeated id, which is exactly what the old
    // linear scan resolved to. The index is local on purpose: attribute_defs
    // is public and pushed to directly, so a cached index would go stale.
    std::unordered_map<uint64_t, const AttributeDef*> defs_by_id;
    defs_by_id.reserve(block.attribute_defs.size());
    for (const auto& candidate : block.attribute_defs) {
        defs_by_id.emplace(candidate.id, &candidate);
    }
    for (const auto& value : values) {
        // CAD/ATTRIB semantics: render the plain value, falling back to the
        // definition default when the instance value is empty.
        // The definition is now looked up UNCONDITIONALLY: besides
        // the default fallback it is the source of text metrics (height +
        // alignment). A non-empty value with no definition still renders
        // with 2.5 / Left / Baseline.
        const auto found = defs_by_id.find(value.tag_def_id);
        const AttributeDef* def = (found != defs_by_id.end()) ? found->second : nullptr;
        std::string rendered = value.value;
        if (rendered.empty() && def != nullptr) {
            rendered = def->default_value;
        }
        if (rendered.empty()) {
            continue; // Nothing to draw.
        }
        CadEntity text;
        text.become(EntityType::Text);
        text.id = 0;                                  // Explode contract: caller assigns ids.
        text.insert_pt() = value.text_point;            // Block-local position.
        text.text_value() = std::move(rendered);
        // Text metrics come from the definition. text_height == 0
        // (or non-finite) means "not given" -> ATTRIB_DEFAULT_TEXT_HEIGHT.
        const bool has_height =
            def != nullptr && std::isfinite(def->text_height) && def->text_height > 0.0;
        text.text_height() = has_height ? def->text_height : ATTRIB_DEFAULT_TEXT_HEIGHT;
        text.text_halign() = (def != nullptr) ? def->text_halign : TextHAlign::Left;
        text.text_valign() = (def != nullptr) ? def->text_valign : TextVAlign::Baseline;
        text.layer = LAYER_DEFAULT;                   // Inherited from the INSERT by the resolve pipeline.
        text.color_rgb = COLOR_BYBLOCK;               // Inherited from the INSERT by the resolve pipeline.
        texts.push_back(std::move(text));
    }
    return texts;
}

} // namespace attribute_ops

} // namespace nscad::kernel
