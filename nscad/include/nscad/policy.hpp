// NSCAD 2D CAD Kernel - Policy Umbrella Header (back-compat).
// The former monolithic policy.hpp is split by single responsibility into:
//   - nscad/precision.hpp    (coordinate envelope, tolerances, nearly_equal, is_zero)
//   - nscad/checked_cast.hpp (UB-free float/stream integer conversions)
//   - nscad/limits.hpp       (document, format, resolve, work, and DoS resource caps)
// Internal kernel code includes the narrow header it needs directly.
// Domain-owned constants live in their owning headers:
//   - nscad/dimensions.hpp    (MAX_DIM_PRECISION, DIM_CHAIN_MERGE_DIST, INV_SQRT_2)
//   - nscad/mtext.hpp         (MText::TEXT_WIDTH_FACTOR)
//   - nscad/spatial_index.hpp (SpatialIndex::AREA_EPS)
#ifndef NSCAD_POLICY_HPP
#define NSCAD_POLICY_HPP

#include "precision.hpp"
#include "checked_cast.hpp"
#include "limits.hpp"

#endif // NSCAD_POLICY_HPP
