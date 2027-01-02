// NSCAD 2D CAD Kernel - Internal Entity Persistence Interface
#ifndef NSCAD_INTERNAL_PERSISTENCE_ENTITIES_HPP
#define NSCAD_INTERNAL_PERSISTENCE_ENTITIES_HPP

#include "nscad/entities.hpp"
#include "internal/json_dom.hpp"
#include <string>

namespace nscad::kernel::detail {

void serialize_entity(std::string& out, const CadEntity& ent, const std::string& indent);
// Reads one entity record. On false, err names the failed field
// (or, with err.sub set, the attribute value and its field); err.key stays
// null when the record is not an object.
[[nodiscard]] bool deserialize_entity(const JsonValue& val, CadEntity& ent, FieldError& err,
                                     bool allow_curve_loops);

} // namespace nscad::kernel::detail

#endif // NSCAD_INTERNAL_PERSISTENCE_ENTITIES_HPP
