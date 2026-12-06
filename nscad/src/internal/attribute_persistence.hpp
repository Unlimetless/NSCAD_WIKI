// NSCAD 2D CAD Kernel - Internal Attribute Persistence Interface
// Isolated ATTDEF/ATTRIB (de)serialization so the legacy persistence TUs
// keep their SRP budgets: src/format/Persistence.cpp /
// src/format/PersistenceEntity.cpp only delegate (one call per hook).
// JSON helpers come from internal/json_dom.hpp.
#ifndef NSCAD_INTERNAL_ATTRIBUTE_PERSISTENCE_HPP
#define NSCAD_INTERNAL_ATTRIBUTE_PERSISTENCE_HPP

#include "json_dom.hpp"
#include "nscad/attribute.hpp"
#include <string>

namespace nscad::kernel::detail {

// Emits `,\n<indent>"attributeDefs": [ ... ]` for a block record.
// No-op when the block has no attribute definitions (legacy output stays
// byte-identical). Ends without a trailing newline.
void serialize_attribute_defs(std::string& out, const CadBlock& block,
                              const std::string& in2);

// Emits `,\n<indent>"attributeValues": [ ... ]` for an Insert record.
// No-op when the insert has no attribute values. Ends without a trailing
// newline.
void serialize_attr_values(std::string& out, const CadEntity& ent,
                            const std::string& in2);

// Restores block attribute definitions. Absent key -> legacy file, no-op.
// Returns false when an "id" is present but is not a
// non-negative integer (the record used to be dropped, freeing its id for
// reuse). The id table itself is checked by detail::attribute_def_ids_valid;
// the block's next ATTDEF id follows the ids present.
// Also false for a record that is not an object, bad flags or an
// alignment that is not an integer in 0..255. Values are read as stored
// (no clamping); detail::attribute_def_error checks the rest.
// Also false for a tag, prompt, default value or height of another
// JSON type, null included; err then names the field and the definition
// index. Also false for an attributeDefs of another type; every
// failure names its field, and err.key stays null only for a definition
// that is not an object.
[[nodiscard]] bool deserialize_attribute_defs(const JsonValue& block_val, CadBlock& block,
                                              FieldError& err);

// Restores Insert attribute values. Absent key -> no-op. A missing
// textPoint falls back to {0, 0}.
// Returns false for a value of another JSON type, null included;
// err then names the field and the attribute value index.
// Also false for an attributeValues of another type and for an
// entry that is not an object (err.key null), has a bad tagDefId or a bad
// textPoint; such entries used to be skipped or zeroed.
[[nodiscard]] bool deserialize_attr_values(const JsonValue& ent_val, CadEntity& ent,
                                           FieldError& err);

} // namespace nscad::kernel::detail

#endif // NSCAD_INTERNAL_ATTRIBUTE_PERSISTENCE_HPP
