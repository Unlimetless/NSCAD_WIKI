// NSCAD 2D CAD Kernel - umbrella header (back-compat).
// All content lives in the SRP-aligned modular headers under nscad/
// (precision, checked_cast, limits, policy, math, error, geometry, polygon_offset,
// offset_rings, polygon_slice, transform2d, spatial_index, snap_engine,
// polygon_boolean, region, triangulate, simplify, attribute, entities, styles, dimensions,
// leader, mtext, grip, hatch, selection, transaction, undo_stack, constraint,
// persistence, database).
// New code should prefer the modular includes directly:
//
//     #include <nscad/geometry.hpp>     // Point2D, Bounds2D, Geometry, Polygon2D
//     #include <nscad/entities.hpp>     // CadLayer, CadEntity, CadBlock
//     #include <nscad/dimensions.hpp>   // DimStyle, DimensionGeometry, Dimension
//     #include <nscad/database.hpp>     // CadDatabase (full CRUD + visitor)
//
// Existing code that includes <kernel.h> keeps working unchanged.
// Single umbrella include for NSCAD 2D CAD Kernel.
#ifndef NSCAD_KERNEL_H
#define NSCAD_KERNEL_H

#include "nscad/precision.hpp"
#include "nscad/checked_cast.hpp"
#include "nscad/limits.hpp"
#include "nscad/policy.hpp"
#include "nscad/math.hpp"
#include "nscad/error.hpp"
#include "nscad/geometry.hpp"
#include "nscad/polygon_offset.hpp"
#include "nscad/offset_rings.hpp"
#include "nscad/polygon_slice.hpp"
#include "nscad/transform2d.hpp"
#include "nscad/spatial_index.hpp"
#include "nscad/snap_engine.hpp"
#include "nscad/polygon_boolean.hpp"
#include "nscad/region.hpp"
#include "nscad/triangulate.hpp"
#include "nscad/simplify.hpp"
#include "nscad/attribute.hpp"
#include "nscad/entities.hpp"
#include "nscad/styles.hpp"
#include "nscad/dimensions.hpp"
#include "nscad/leader.hpp"
#include "nscad/mtext.hpp"
#include "nscad/grip.hpp"
#include "nscad/hatch.hpp"
#include "nscad/selection.hpp"
#include "nscad/transaction.hpp"
#include "nscad/undo_stack.hpp"
#include "nscad/constraint.hpp"
#include "nscad/persistence.hpp"
#include "nscad/database.hpp"

#endif // NSCAD_KERNEL_H
