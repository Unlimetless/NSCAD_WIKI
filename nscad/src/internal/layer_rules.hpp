// NSCAD 2D CAD Kernel - INTERNAL layer-record rule.
//
// One rule for a layer record, used by the API and the loader:
//   - the name follows the symbol-name rule (src/internal/name_checks.hpp);
//   - color_rgb is a 24-bit RGB value (at most 0xFFFFFF): the BYLAYER and
//     BYBLOCK color sentinels belong to entities, not to layers;
//   - line_weight is finite and in [0, MAX_LAYER_LINE_WEIGHT] mm, so the
//     negative BYLAYER and BYBLOCK sentinels are refused too;
//   - line_type is not empty and is not BYLAYER or BYBLOCK in any case;
//   - transparency is finite; it is then clamped to [0, 1]. The
//     clamp serves API requests only: the loader refuses a transparency
//     outside [0, 1] before it calls this rule.
// Whether line_type names a linetype of the table is not checked here.
// The checks used to live in each caller, and each copy was incomplete.
//
// Used by:
//   - src/database/CadDatabase.cpp (add_layer, load_standard_layers)
//   - src/format/Persistence.cpp (loaded layers)
//
// WARNING: PRIVATE HEADER. Not installed. Public API is in include/nscad/*.hpp.
#ifndef NSCAD_SRC_INTERNAL_LAYER_RULES_HPP
#define NSCAD_SRC_INTERNAL_LAYER_RULES_HPP

#include "nscad/entities.hpp"
#include "nscad/geometry.hpp"

namespace nscad::kernel::detail {

// Heaviest layer line weight in mm (the AutoCAD maximum, 2.11 mm).
inline constexpr double MAX_LAYER_LINE_WEIGHT = 2.11;

// Checks `layer` against the rule above. On success the
// transparency is clamped to [0, 1] (a no-op for a loaded layer)
// and KernelError::None is returned. On
// failure `layer` is unchanged and the result is EmptyLayerName or
// InvalidLayerName for the name, InvalidLayerProperty for anything else.
// When `field` is not null it then receives the name of the first bad
// field as it is written in a saved file: "name", "color_rgb",
// "line_weight", "line_type" or "transparency".
[[nodiscard]] KernelError layer_record_error(CadLayer& layer, const char** field = nullptr) noexcept;

} // namespace nscad::kernel::detail

#endif // NSCAD_SRC_INTERNAL_LAYER_RULES_HPP
