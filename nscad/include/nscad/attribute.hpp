// NSCAD 2D CAD Kernel - Block Attribute Types (ATTDEF / ATTRIB)
// Pure data model: attribute definitions (templates) live on CadBlock,
// attribute values (instances) live on Insert entities. The explosion
// helper renders values as block-LOCAL text entities; the existing block
// resolve pipeline (affine transform + inheritance) then places them in
// world space exactly like block sub-entities. Zero database coupling.
#ifndef NSCAD_ATTRIBUTE_HPP
#define NSCAD_ATTRIBUTE_HPP

#include "geometry.hpp"
#include <cstdint>
#include <string>
#include <vector>

namespace nscad::kernel {

struct CadBlock;    // entities.hpp
struct CadEntity;   // entities.hpp

// Attribute definition flags (DXF ATTDEF semantic subset).
inline constexpr uint32_t ATTRIB_CONST  = 1u << 0;  // Fixed value, no prompt
inline constexpr uint32_t ATTRIB_VERIFY = 1u << 1;  // Verify value on input
inline constexpr uint32_t ATTRIB_PRESET = 1u << 2;  // Preset default on insert

// Rendered text height when no other height source exists.
inline constexpr double ATTRIB_DEFAULT_TEXT_HEIGHT = 2.5;

/// Attribute definition (template) attached to a CadBlock.
struct AttributeDef {
    // The tag is not empty, has at most 255 bytes, no space,
    // exclamation mark or control character and is unique in its block
    // ignoring case. flags holds only ATTRIB_* bits.
    std::string tag;             // Identifier, e.g. "TAG_NO"
    std::string prompt;          // User-facing prompt
    std::string default_value;   // Rendered when the instance value is empty
    uint32_t flags{0};           // ATTRIB_* bit set
    uint64_t id{0};              // Assigned by CadBlock::add_attribute_def
    // Rendered text metrics (DXF ATTDEF group 40 / 72 / 74).
    // text_height == 0 means "not given" -> explode falls back to
    // ATTRIB_DEFAULT_TEXT_HEIGHT. Alignment defaults to Left/Baseline
    // (the CadEntity Text default), so a definition without these fields
    // renders exactly like attribute text from before those fields were stored.
    double text_height{0.0};
    TextHAlign text_halign{TextHAlign::Left};
    TextVAlign text_valign{TextVAlign::Baseline};
};

/// Attribute value (instance) attached to an Insert entity.
struct AttributeValue {
    uint64_t tag_def_id{0};         // Reference to AttributeDef.id
    std::string value;              // Rendered value (overrides the default)
    Point2D text_point{0.0, 0.0};   // Block-local text position
};

namespace attribute_ops {

/// Renders attribute values as block-LOCAL text entities with CAD/ATTRIB
/// semantics: the rendered string is the plain value - or the definition
/// default when the instance value is empty - never "TAG: value".
/// Contract: a value with a NON-EMPTY string renders even when
/// its definition is missing (best-effort); only an empty value with no
/// resolvable default is skipped. No per-value diagnostics are returned.
/// Local-space contract: insert_pt = text_point, layer = "0",
/// color = BYBLOCK, so transform_entity + inheritance resolve world
/// placement, rotation, scale, layer and color. Height and
/// alignment come from the definition (text_height == 0 or a missing
/// definition -> ATTRIB_DEFAULT_TEXT_HEIGHT / Left / Baseline).
[[nodiscard]] std::vector<CadEntity> explode_attributes_to_text(
    const std::vector<AttributeValue>& values, const CadBlock& block);

} // namespace attribute_ops

} // namespace nscad::kernel

#endif // NSCAD_ATTRIBUTE_HPP
