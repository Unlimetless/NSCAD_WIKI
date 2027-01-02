// Internal open line+arc offset used by EditOffset. Closed rings use
// offset_rings(BulgeRing).
#pragma once

#include "nscad/region.hpp"

namespace nscad::kernel::detail {

[[nodiscard]] bool offset_open_curve(const BulgeRing& chain, double distance, BulgeRing& out,
                                     KernelError& error);

}  // namespace nscad::kernel::detail
