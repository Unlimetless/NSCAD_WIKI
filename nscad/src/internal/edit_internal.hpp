// NSCAD 2D CAD Kernel - INTERNAL helpers shared across edit modules.
//
// Shared declarations:
//   editable    - true for Line, Polyline, Arc, and Circle entities
//   copy_style  - copies layer, color_rgb, line_weight, and line_type
#ifndef NSCAD_INTERNAL_EDIT_INTERNAL_HPP
#define NSCAD_INTERNAL_EDIT_INTERNAL_HPP

#include "nscad/entities.hpp"

namespace nscad::kernel::internal {

bool editable(EntityType type) noexcept;
void copy_style(CadEntity& dst, const CadEntity& src);

} // namespace nscad::kernel::internal

#endif
