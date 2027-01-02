// NSCAD 2D CAD Kernel - exception-free error channel.
// Leaf header: KernelError and to_string only. Every layer (entities, db,
// dimensions) depends on this channel. Raw ints are stored by tests, golden
// files, and bridges; values are APPENDED at the end and never reordered.
#ifndef NSCAD_ERROR_HPP
#define NSCAD_ERROR_HPP

#include <cstdint>

namespace nscad::kernel {

// KernelError - exception-free error channel; APPENDED at the end (raw ints
// are stored by tests, golden files, and bridges).
enum class KernelError : uint8_t {
    None = 0,
    InvalidCoordinates,
    CoordinateOutOfRange,
    InvalidRadius,
    DegeneratePolyline,
    DegenerateArc,
    InvalidTextHeight,
    EmptyLayerName,
    DegenerateDimension,
    DuplicateEntityId,
    UnknownBlock,
    InvalidBlockName,
    DegenerateEllipse,
    InvalidEntityId,
    ResolveBudgetExceeded,
    InvalidEntityType,
    UnknownEntity,
    BlockInUse,
    InvalidCallback,
    TransactionPartiallyReverted,
    UnknownLayer,
    LayerLocked,
    NestedTransaction,
    TransactionActive,
    NoActiveTransaction,
    DegenerateLine,
    DegeneratePolygon,   // 26
    SingularTransform,   // 27
    InvalidTolerance,    // 28
    UnknownPattern,      // 29
    InvalidHatchScale,   // 30
    InvalidDimStyle,     // 31
    InvalidTextStyle,    // 32
    InvalidLinetype,     // 33
    InvalidConstraint,   // 34
    // A polygon boundary crosses itself (bow-tie input).
    SelfIntersectingPolygon,   // 35
    // The boolean result edges did not form a valid closed region
    // (an unclosed chain, or a hole without a containing outer boundary).
    BooleanTopologyError,     // 36
    // The document already holds the maximum number of entities
    // (policy::MAX_ENTITIES); the add was refused.
    EntityLimitExceeded,      // 37
    // load/deserialize rejected the document or the
    // file; the PersistenceResult carries the detailed reason.
    PersistenceFailed,        // 38
    // An ATTDEF id is 0, repeated in its block or above
    // policy::MAX_ENTITY_ID, or the block has no ATTDEF id left to issue.
    InvalidAttributeDefId,    // 39
    // undo() or redo() refused because it would restore a layer
    // table without a layer that an entity still uses.
    LayerInUse,               // 40
    // add_layer() or load_standard_layers() refused a
    // layer name with a control character (0x00-0x1F) or DEL (0x7F), or
    // one longer than 255 bytes; an empty name stays EmptyLayerName.
    InvalidLayerName,         // 41
    // add_layer() or load_standard_layers() refused a
    // layer property: a color above 0xFFFFFF, a line weight that is not
    // finite or not in [0, 2.11] mm, an empty, BYLAYER or BYBLOCK line type
    // or a non-finite transparency; or set_layer_transparency() refused a
    // non-finite value.
    InvalidLayerProperty,     // 42
    // An entity field is out of range: a color that is not a
    // 24-bit RGB value, BYLAYER or BYBLOCK, a line weight that is not
    // BYLAYER, BYBLOCK or a finite value in [0, 2.11] mm, or a dimension
    // type, ordinate axis, text alignment, hatch rule or hatch flag bit that
    // the enum does not define. An unknown entity type is InvalidEntityType.
    // Also a dimension measured value that is not finite, an
    // empty Text or MText string, or two attribute values of an Insert for
    // the same definition id.
    InvalidEntityProperty,    // 43
    // An attribute definition (ATTDEF) is invalid: an empty tag, a
    // tag longer than 255 bytes or with a space, an exclamation mark or a
    // control character, two tags of one block that differ only in letter
    // case, a flag bit other than ATTRIB_CONST, ATTRIB_VERIFY and
    // ATTRIB_PRESET, a text height that is negative or not finite, an
    // alignment the enum does not define, or a prompt or default value with
    // a NUL character.
    InvalidAttributeDef,      // 44
    // A measure call names a stored dimension style whose fields
    // differ from the requested ones. The stored style is kept and nothing
    // is written; add_dim_style() is the call that changes a style.
    DimStyleConflict,         // 45
    // A stacked-tier intermediate point is farther than
    // GEOMETRIC_EPS (1 um, Euclidean) from the segment start..end: beyond
    // the span or off the line. Such a point cannot split the segment.
    DimPointNotOnLine,        // 46
    // Undo or redo would remove or reshape an entity that a live
    // hatch names as a boundary. Replay is the exact inverse of a journaled
    // step, so it cannot dissociate a hatch that the step does not name.
    EntityInUse,              // 47
    // add_block() refused a definition that reaches itself
    // through nested inserts: the content of a cycle is infinite.
    BlockCycle,               // 48
    // A redefinition drops the definition of a tag that a model
    // or nested insert of the block holds a non-empty value for.
    AttributeDefInUse,        // 49
    // undo() with no step to undo, or redo() with no step to
    // redo. Nothing changes; before, false came with None.
    HistoryEmpty,             // 50
    // The inputs do not meet where the edit needs them to: trim
    // found no cutter crossing inside the picked part, extend found none
    // ahead of the picked end. Before, this was InvalidCoordinates, which
    // names a NaN or infinite input only. Also fillet or chamfer
    // lines that are parallel, or meet at the midpoint of one of them.
    NoIntersection,           // 51
    // A fillet radius or chamfer distance puts a new line end
    // past the far end of its line (before: InvalidCoordinates).
    OutOfReach,               // 52
    // A field record is not storable: bad key, duplicate key, bad kind,
    // nested list, non-finite real, bad text, a ref above MAX_ENTITY_ID,
    // or a field, list, or encoded-size cap. A dangling ref is not this error.
    InvalidSemanticField,     // 53
    // The composed insert is not a translation, rotation and per-axis
    // scale. Insert stores only T*R*S, so a shear is refused and the
    // entity is left unchanged.
    InsertShear,              // 54
    // A boolean, region decomposition, or offset_rings call exhausted
    // policy::MAX_TOPOLOGY_WORK. The result is empty; no partial rings.
    WorkBudgetExceeded        // 55
};

[[nodiscard]] constexpr const char* to_string(KernelError err) noexcept {
    switch (err) {
        case KernelError::None:                 return "None";
        case KernelError::InvalidCoordinates:   return "InvalidCoordinates (NaN/Inf coordinate)";
        case KernelError::CoordinateOutOfRange: return "CoordinateOutOfRange (|x| or |y| > 1e8)";
        case KernelError::InvalidRadius:        return "InvalidRadius (radius <= 0 or not finite)";
        case KernelError::DegeneratePolyline:   return "DegeneratePolyline (too few points or a bulge count that is not 0 or one per point)";
        case KernelError::DegenerateArc:        return "DegenerateArc (angular span ~0)";
        case KernelError::InvalidTextHeight:    return "InvalidTextHeight (height <= 0 or not finite; 0 on a dimension is the style height)";
        case KernelError::EmptyLayerName:       return "EmptyLayerName";
        case KernelError::DegenerateDimension:  return "DegenerateDimension (coincident witness points)";
        case KernelError::DuplicateEntityId:    return "DuplicateEntityId";
        case KernelError::UnknownBlock:         return "UnknownBlock";
        case KernelError::InvalidBlockName:     return "InvalidBlockName";
        case KernelError::DegenerateEllipse:    return "DegenerateEllipse (zero major axis or ratio out of (0, 1])";
        case KernelError::InvalidEntityId:      return "InvalidEntityId (id > MAX_ENTITY_ID (2^53-1), attribute definition id 0 or id space exhausted)";
        case KernelError::ResolveBudgetExceeded:return "ResolveBudgetExceeded (walk budget exhausted; result is partial)";
        case KernelError::InvalidEntityType:    return "InvalidEntityType (unknown entity type, fill on an open polyline, or explode/visit without an Insert entity)";
        case KernelError::UnknownEntity:        return "UnknownEntity (id not found)";
        case KernelError::BlockInUse:           return "BlockInUse (block still referenced by an INSERT)";
        case KernelError::InvalidCallback:      return "InvalidCallback (visitor is empty)";
        case KernelError::TransactionPartiallyReverted:
            return "TransactionPartiallyReverted (one or more deltas could not be inverted; state may be incomplete)";
        case KernelError::UnknownLayer:         return "UnknownLayer";
        case KernelError::LayerLocked:          return "LayerLocked";
        case KernelError::NestedTransaction:    return "NestedTransaction";
        case KernelError::TransactionActive:    return "TransactionActive";
        case KernelError::NoActiveTransaction:  return "NoActiveTransaction";
        case KernelError::DegenerateLine:       return "DegenerateLine";
        case KernelError::DegeneratePolygon:    return "DegeneratePolygon (fewer than 3 distinct vertices, zero area or non-finite vertex)";
        case KernelError::SingularTransform:    return "SingularTransform (matrix not invertible or not finite)";
        case KernelError::InvalidTolerance:     return "InvalidTolerance (tolerance/epsilon negative or not finite)";
        // The requested hatch pattern name is not in the pattern table.
        case KernelError::UnknownPattern:       return "UnknownPattern";
        // The hatch pattern scale is not finite or not positive.
        case KernelError::InvalidHatchScale:   return "InvalidHatchScale (hatch scale not finite or <= 0)";
        // A dimension style field is not finite or out of range.
        case KernelError::InvalidDimStyle:     return "InvalidDimStyle (dim style field not finite or out of range)";
        // A text style name or field is invalid.
        case KernelError::InvalidTextStyle:    return "InvalidTextStyle (text style name or field invalid)";
        // A linetype name or pattern is invalid.
        case KernelError::InvalidLinetype:     return "InvalidLinetype (linetype name or pattern invalid)";
        // A constraint cannot be applied (unsupported entity type or degenerate reference).
        case KernelError::InvalidConstraint:   return "InvalidConstraint (constraint cannot be applied)";
        // A polygon boundary crosses itself (bow-tie input).
        case KernelError::SelfIntersectingPolygon: return "SelfIntersectingPolygon (polygon boundary crosses itself)";
        // The boolean result edges did not form a valid closed region.
        case KernelError::BooleanTopologyError: return "BooleanTopologyError (boolean result edges did not form a valid closed region)";
        case KernelError::EntityLimitExceeded: return "EntityLimitExceeded (document entity count limit reached)";
        // Also the code of a failed save() or serialize().
        case KernelError::PersistenceFailed:   return "PersistenceFailed (load, deserialize, serialize or save failed; see PersistenceResult)";
        case KernelError::InvalidAttributeDefId:
            return "InvalidAttributeDefId (ATTDEF id 0, repeated or > MAX_ENTITY_ID (2^53-1), or ATTDEF id space exhausted)";
        case KernelError::LayerInUse:
            return "LayerInUse (undo/redo would remove a layer that an entity still uses)";
        case KernelError::InvalidLayerName:
            return "InvalidLayerName (layer name has a control character 0x00-0x1F or DEL, or more than 255 bytes)";
        case KernelError::InvalidLayerProperty:
            return "InvalidLayerProperty (layer color above 0xFFFFFF, line weight not in [0, 2.11] mm, "
                   "line type empty, BYLAYER or BYBLOCK, or a NaN or infinite value)";
        case KernelError::InvalidEntityProperty:
            return "InvalidEntityProperty (entity color not 24-bit RGB, BYLAYER or BYBLOCK, "
                   "line weight not BYLAYER, BYBLOCK or in [0, 2.11] mm, an unknown enum value, "
                   "a dimension measured value that is not finite, an empty text "
                   "or a repeated attribute definition id on an Insert)";
        case KernelError::InvalidAttributeDef:
            return "InvalidAttributeDef (ATTDEF tag empty, over 255 bytes, with a space, an exclamation "
                   "mark or a control character, or repeated in the block ignoring case; unknown flag "
                   "bit; text height negative or not finite; unknown alignment; NUL in the prompt or "
                   "default value)";
        case KernelError::DimStyleConflict:
            return "DimStyleConflict (a stored dimension style of that name has other values)";
        case KernelError::DimPointNotOnLine:
            return "DimPointNotOnLine (an intermediate point is more than 1 um from the measured segment)";
        case KernelError::EntityInUse:
            return "EntityInUse (a live hatch names it as a boundary)";
        case KernelError::BlockCycle:
            return "BlockCycle (the block would contain itself through nested inserts)";
        case KernelError::AttributeDefInUse:
            return "AttributeDefInUse (an insert holds a value for a tag the redefinition drops)";
        case KernelError::HistoryEmpty:
            return "HistoryEmpty (no step to undo or redo)";
        case KernelError::NoIntersection:
            return "NoIntersection (the entities do not meet where the edit needs them to)";
        case KernelError::OutOfReach:
            return "OutOfReach (the radius or distance is longer than a line reaches)";
        case KernelError::InvalidSemanticField:
            return "InvalidSemanticField (bad key, duplicate key, bad kind, nested list, "
                   "non-finite real, bad text, ref above MAX_ENTITY_ID, or a field, list, or cost cap)";
        case KernelError::InsertShear:
            return "InsertShear (composed insert transform is not a translation, rotation and axis scale)";
        case KernelError::WorkBudgetExceeded:
            return "WorkBudgetExceeded (topology work budget exhausted; result is empty)";
    }
    return "Unknown";
}

} // namespace nscad::kernel

#endif // NSCAD_ERROR_HPP
