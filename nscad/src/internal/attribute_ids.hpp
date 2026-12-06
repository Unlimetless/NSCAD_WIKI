// NSCAD 2D CAD Kernel - Internal ATTDEF id table check
// One rule for every path that stores a block: add_block and load.
// Plus the ATTDEF content rule, shared by add_attribute_def.
#ifndef NSCAD_INTERNAL_ATTRIBUTE_IDS_HPP
#define NSCAD_INTERNAL_ATTRIBUTE_IDS_HPP

#include "nscad/entities.hpp"

namespace nscad::kernel::detail {

// True when every ATTDEF id of the block lies in [1, policy::MAX_ENTITY_ID]
// and no id appears twice. Id 0 is the "no definition" value of an
// attribute reference, a repeated id makes get_attribute_def ambiguous, and
// a larger id does not survive a save and load (JSON numbers are doubles).
[[nodiscard]] bool attribute_def_ids_valid(const CadBlock& block);

// The ATTDEF rule. None when the block's ATTDEF table is valid,
// InvalidAttributeDefId when attribute_def_ids_valid fails, otherwise
// InvalidAttributeDef when a definition breaks the rule: the tag must not be
// empty, must have at most MAX_SYMBOL_NAME (255) bytes and must not contain
// a space, an exclamation mark (both refused by AutoCAD) or a control
// character (0x00-0x1F or DEL); flags hold only ATTRIB_CONST, ATTRIB_VERIFY
// and ATTRIB_PRESET bits; no two tags of the
// block may be equal ignoring ASCII letter case (find_attribute_def matches
// tags that way); text_height is 0 (not given) or finite and positive; the
// alignments are enumerators; prompt and default_value hold no NUL. The tag
// keeps its case.
[[nodiscard]] KernelError attribute_def_error(const CadBlock& block);

// The same rule for one definition about to be added to the block:
// its own fields, and its tag against the tags already in the block. Ids are
// not checked (the caller assigns the id).
[[nodiscard]] KernelError attribute_def_error(const CadBlock& block, const AttributeDef& candidate);

} // namespace nscad::kernel::detail

#endif // NSCAD_INTERNAL_ATTRIBUTE_IDS_HPP
