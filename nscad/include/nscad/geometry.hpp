// NSCAD 2D CAD Kernel - geometry primitives.
// Single-responsibility header (point/box/analytic/polygon). Also hosts the
// kernel-wide mathematical constants (PI, TWO_PI), the resolve safety rails
// (MAX_EXPLODE_DEPTH, DEFAULT_RESOLVE_BUDGET, ResolveBudget), and the
// KernelError enum + to_string - because every layer (entities, db,
// dimensions) depends on these.
#ifndef NSCAD_GEOMETRY_HPP
#define NSCAD_GEOMETRY_HPP

#include "precision.hpp"
#include <cstddef>
#include <cstdint>
#include <cmath>
#include <limits>
#include <span>
#include <string>
#include <utility>
#include <vector>

// Kernel Versioning: the macros are generated from the
// single source of truth (project VERSION in CMakeLists.txt) into the build
// tree at configure time; they are no longer hand-mirrored here. The include
// sits outside every namespace so the generated header stays self-contained.
#include "nscad/version.hpp"

namespace nscad::kernel {

// Mathematical constants (numeric tolerances and coordinate envelope live in nscad/precision.hpp)
inline constexpr double PI = 3.14159265358979323846;
inline constexpr double TWO_PI = 6.28318530717958647692;

// Resolve safety rails
inline constexpr std::size_t MAX_EXPLODE_DEPTH = 64;
// Single resolve-depth contract: the bounds/visit walker and
// the explode walker share one nesting cap, so one graph resolves
// identically through every API (the AABB never misses exploded geometry).
inline constexpr std::size_t MAX_RESOLVE_DEPTH = 64;
inline constexpr std::size_t DEFAULT_RESOLVE_BUDGET = 1'000'000;

struct ResolveBudget {
    std::size_t remaining{DEFAULT_RESOLVE_BUDGET};
    bool overflow{false};
    // Charges `units` (default 1). When fewer than `units`
    // remain, the budget is exhausted (remaining = 0) and overflow is set.
    [[nodiscard]] bool try_consume(std::size_t units = 1) noexcept {
        if (units > remaining) { remaining = 0; overflow = true; return false; }
        remaining -= units;
        return true;
    }
};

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
    InsertShear               // 54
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
    }
    return "Unknown";
}

// Text alignment enums (DXF group 72/73, ISO 3098).
// Preserves text anchor alignment during rotations and transformations.
// Lives here (not entities.hpp) so attribute.hpp - which cannot
// include entities.hpp (entities.hpp includes attribute.hpp) - can carry
// TextHAlign/TextVAlign fields on AttributeDef without a circular include.
enum class TextHAlign : uint8_t {
    Left     = 0,  // DXF group 72 = 0 (default)
    Center   = 1,  // DXF group 72 = 1
    Right    = 2,  // DXF group 72 = 2
};

enum class TextVAlign : uint8_t {
    Baseline = 0,  // DXF group 73 = 0 (default)
    Bottom   = 1,  // DXF group 73 = 1
    Middle   = 2,  // DXF group 73 = 2
    Top      = 3,  // DXF group 73 = 3
};

// Point2D - column-vector convention. EXACT operator== (strict-weak-ordering);
// use nearly_equals for tolerance-aware comparisons.
struct Point2D {
    double x{0.0};
    double y{0.0};

    constexpr Point2D operator+(const Point2D& o) const noexcept { return {x + o.x, y + o.y}; }
    constexpr Point2D operator-(const Point2D& o) const noexcept { return {x - o.x, y - o.y}; }
    constexpr Point2D operator-()                const noexcept { return {-x, -y}; }
    constexpr Point2D operator*(double s)       const noexcept { return {x * s, y * s}; }
    // +0 and -0 return {+0,+0}. NaN and +/-Inf use IEEE division.
    constexpr Point2D operator/(double s) const noexcept {
        if (is_zero_divisor(s)) { return {0.0, 0.0}; }
        return {x / s, y / s};
    }
    Point2D& operator+=(const Point2D& o) noexcept { x += o.x; y += o.y; return *this; }
    Point2D& operator-=(const Point2D& o) noexcept { x -= o.x; y -= o.y; return *this; }
    Point2D& operator*=(double s) noexcept { x *= s; y *= s; return *this; }
    Point2D& operator/=(double s) noexcept {
        if (is_zero_divisor(s)) { x = 0.0; y = 0.0; return *this; }
        x /= s;
        y /= s;
        return *this;
    }

    constexpr double dot(const Point2D& o)   const noexcept { return x * o.x + y * o.y; }
    constexpr double cross(const Point2D& o) const noexcept { return x * o.y - y * o.x; }
    constexpr double length_sq()             const noexcept { return x * x + y * y; }
    // Unscaled sqrt(x*x + y*y). Defined for finite coordinates inside
    // [-MAX_COORDINATE, MAX_COORDINATE]. A coordinate delta whose absolute
    // value exceeds about 1.4e154 (outside that envelope) can overflow the
    // square to +Inf. Tiny non-zero magnitudes below about 1.49e-154, still
    // inside the envelope and far below GEOMETRIC_EPS, can underflow the
    // square to 0. Unscaled arithmetic is accurate across CAD scale
    // [GEOMETRIC_EPS, MAX_COORDINATE].
    double length()                          const noexcept { return std::sqrt(length_sq()); }

    // Named exact_equal for bit-exact identity
    // (suppressing -Wfloat-equal deliberately), nearly_equals for geometric
    // tolerance-aware equality. operator== is replaced by exact_equal to prevent
    // accidental float equality without deliberate intent.
    [[nodiscard]] constexpr bool exact_equal(const Point2D& o) const noexcept {
#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wfloat-equal"
#endif
        return x == o.x && y == o.y;
#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic pop
#endif
    }

    // Axis-aligned (L-infinity) comparison: true iff both coordinates and
    // tolerance are finite, tolerance >= 0, and |x - rhs.x| <= tolerance &&
    // |y - rhs.y| <= tolerance (not Euclidean distance; diagonal separation may
    // reach sqrt(2) * tolerance).
    [[nodiscard]] bool nearly_equals(const Point2D& rhs, double tolerance = policy::GEOMETRIC_EPS) const noexcept;
    // {+0,+0} only for policy::is_zero(length()). A non-finite length returns {NaN,NaN}.
    [[nodiscard]] Point2D normalized()        const noexcept;
    [[nodiscard]] Point2D perpendicular()     const noexcept { return {-y, x}; }
    // Unscaled Euclidean distance. Same envelope precondition as length().
    [[nodiscard]] double distance_to(const Point2D& other) const noexcept;
    [[nodiscard]] double distance_to_sq(const Point2D& other) const noexcept;

private:
    // True only for +0.0 and -0.0. False for NaN and +/-Inf.
    // Ordered compares: NaN fails both sides, so it is not treated as zero.
    // constexpr, and no == on a double (-Wfloat-equal).
    [[nodiscard]] static constexpr bool is_zero_divisor(double s) noexcept {
        return s <= 0.0 && s >= 0.0;
    }
};

/// A 2D vertex with DXF group 42 arc bulge support.
struct Vertex2D {
    Point2D pt{0.0, 0.0};
    double bulge{0.0}; // tan(theta / 4): 0 = line, >0 = CCW arc, <0 = CW arc
};

// Commutative scalar multiplication (s * p).
// Placed at namespace scope so the implicit `this` is on the right operand.
inline constexpr Point2D operator*(double s, const Point2D& p) noexcept {
    return {s * p.x, s * p.y};
}

// Bounds2D - axis-aligned bounding box. Comparisons use policy::GEOMETRIC_EPS
// (1 um geometric tolerance contract; audit C-8).
struct Bounds2D {
    Point2D min_pt{0.0, 0.0};
    Point2D max_pt{0.0, 0.0};
    bool empty{true};

    Bounds2D() noexcept = default;
    /// Box spanning p1 and p2. Any non-finite coordinate yields an empty box (same rule as expand).
    Bounds2D(const Point2D& p1, const Point2D& p2) noexcept;

    [[nodiscard]] bool   is_empty() const noexcept { return empty; }
    [[nodiscard]] double width()    const noexcept { return empty ? 0.0 : max_pt.x - min_pt.x; }
    [[nodiscard]] double height()   const noexcept { return empty ? 0.0 : max_pt.y - min_pt.y; }
    [[nodiscard]] double area()     const noexcept { return empty ? 0.0 : (max_pt.x - min_pt.x) * (max_pt.y - min_pt.y); }
    /// Returns the center of the bounding box.
    /// @note Callers must check !is_empty() first; an empty box returns {0.0, 0.0}.
    [[nodiscard]] Point2D center()  const noexcept {
        return empty ? Point2D{0.0, 0.0} : Point2D{(min_pt.x + max_pt.x) * 0.5, (min_pt.y + max_pt.y) * 0.5};
    }

    void reset() noexcept { min_pt = {0.0, 0.0}; max_pt = {0.0, 0.0}; empty = true; }
    /// @note Non-finite points (NaN/Inf) are ignored.
    void expand(const Point2D& pt) noexcept;
    void expand(const Bounds2D& other) noexcept;

    [[nodiscard]] bool contains(const Point2D& pt) const noexcept;
    [[nodiscard]] bool contains(const Bounds2D& other) const noexcept;
    [[nodiscard]] bool intersects(const Bounds2D& other) const noexcept;
};

// The arc of a polyline segment from p1 to p2 with a DXF bulge
// (group 42): bulge = tan(sweep / 4), positive when the arc runs
// counter-clockwise from p1 to p2, 1 for a semicircle and 0 for a straight
// segment. A positive bulge therefore lies to the right of the direction
// p1 to p2. Geometry::bulge_arc is the one place that computes it.
struct BulgeArc {
    Point2D center{0.0, 0.0};
    double radius{0.0};
    double start_angle{0.0};      // angle of p1 seen from center, in [0, 2 pi)
    double sweep{0.0};            // signed included angle 4 atan(bulge)
    Point2D midpoint{0.0, 0.0};   // the arc point halfway from p1 to p2
};

// What a segment from p1 to p2 with a bulge is. Its sagitta
// s = |bulge| * chord / 2 is the largest distance between the arc and the
// chord, so s <= GEOMETRIC_EPS means the arc and the chord are one curve
// under the same-point distance: Straight. A larger s is an Arc, unless the
// chord itself is at most GEOMETRIC_EPS: then p1 and p2 are one point and
// the arc has no defined position (it turns with the chord direction). That
// case and any non-finite input are Degenerate.
enum class BulgeKind { Straight, Arc, Degenerate };

// Geometry - analytic helpers. Parallelism test is RELATIVE (scale-aware at
// 8-digit grid coordinates; audit 0.2.0).
class Geometry {
public:
    /// Unscaled Euclidean distance, equal to a.distance_to(b).
    /// Precondition: finite coordinates inside [-MAX_COORDINATE, MAX_COORDINATE].
    /// A coordinate delta whose absolute value exceeds about 1.4e154 (outside
    /// that envelope) can overflow dx*dx+dy*dy to +Inf. Tiny non-zero
    /// magnitudes below about 1.49e-154, still inside the envelope and far
    /// below GEOMETRIC_EPS, can underflow the square to 0. Unscaled
    /// arithmetic is accurate across CAD scale [GEOMETRIC_EPS, MAX_COORDINATE].
    [[nodiscard]] static double distance(const Point2D& a, const Point2D& b) noexcept;
    /// Closest point on the closed segment [seg_a, seg_b].
    /// Any non-finite coordinate of pt, seg_a, or seg_b returns {NaN, NaN}.
    /// Unscaled dot-product projection. Precondition: finite coordinates
    /// inside [-MAX_COORDINATE, MAX_COORDINATE]. Tiny non-zero segment
    /// lengths below about 1.49e-154, still inside that envelope and far
    /// below GEOMETRIC_EPS, can underflow |v|^2 to 0 and return seg_a.
    /// A zero-length segment returns seg_a. Unscaled arithmetic is accurate
    /// across CAD scale [GEOMETRIC_EPS, MAX_COORDINATE].
    [[nodiscard]] static Point2D closest_point_on_segment(const Point2D& pt,
                                                           const Point2D& seg_a,
                                                           const Point2D& seg_b) noexcept;
    /// Euclidean distance from pt to the closed segment [seg_a, seg_b].
    /// Equal to distance(pt, closest_point_on_segment(pt, seg_a, seg_b)).
    /// Any non-finite coordinate of pt, seg_a, or seg_b returns quiet NaN.
    /// Precondition: finite coordinates inside [-MAX_COORDINATE, MAX_COORDINATE].
    /// A coordinate delta whose absolute value exceeds about 1.4e154 (outside
    /// that envelope) can overflow the unscaled square to +Inf. Tiny non-zero
    /// magnitudes below about 1.49e-154, still inside the envelope and far
    /// below GEOMETRIC_EPS, can underflow the square to 0. Unscaled
    /// arithmetic is accurate across CAD scale [GEOMETRIC_EPS, MAX_COORDINATE].
    [[nodiscard]] static double distance_to_segment(const Point2D& pt,
                                                    const Point2D& seg_a,
                                                    const Point2D& seg_b) noexcept;

    /// Intersection of the infinite lines through (p1, p2) and (p3, p4).
    /// Returns false and leaves out_intersection unchanged for non-finite
    /// input, a parallel or zero-length direction, a non-finite determinant
    /// or parameter, or a non-finite hit. On success writes the hit.
    /// Precondition: finite coordinates inside [-MAX_COORDINATE, MAX_COORDINATE].
    /// DBL_MAX-scale coordinates are out of contract: an intermediate
    /// difference or length can overflow, and the call then returns false
    /// without writing out_intersection. Arithmetic is unscaled.
    [[nodiscard]] static bool intersect_lines(const Point2D& p1, const Point2D& p2,
                                               const Point2D& p3, const Point2D& p4,
                                               Point2D& out_intersection) noexcept;
    /// Intersection of the closed segments [p1, p2] and [p3, p4].
    /// Returns false and leaves out_intersection unchanged for non-finite
    /// input, a parallel or zero-length segment, a collinear overlap, a miss
    /// farther than GEOMETRIC_EPS beyond an endpoint, or a non-finite hit.
    /// A crossing within GEOMETRIC_EPS of an endpoint is accepted and the
    /// hit is clamped onto the segment. The window is
    /// detail::param_on_segment on each segment length, and parallelism uses
    /// detail::segment_parallel_tol on both segment lengths. Zero-length segments
    /// are rejected. A non-zero segment shorter than GEOMETRIC_EPS can still
    /// cross. Collinear overlap is reported by segments_overlap.
    /// Precondition: the endpoints of the two segments are finite
    /// coordinates inside [-MAX_COORDINATE, MAX_COORDINATE]. An
    /// out-of-envelope cutter whose crossing lies farther than
    /// GEOMETRIC_EPS beyond an endpoint returns false without writing
    /// out_intersection; any other out-of-envelope input is outside
    /// the precondition.
    /// DBL_MAX-scale coordinates are out of contract: an intermediate
    /// difference or length can overflow, and the call then returns false
    /// without writing out_intersection. Arithmetic is unscaled.
    [[nodiscard]] static bool intersect_segments(const Point2D& p1, const Point2D& p2,
                                                 const Point2D& p3, const Point2D& p4,
                                                 Point2D& out_intersection) noexcept;
    /// True when the closed segments overlap on a common supporting line.
    /// Returns false for any non-finite coordinate, for a length at most
    /// GEOMETRIC_EPS, when any intermediate length, distance, or parameter
    /// is non-finite, when either segment is farther than GEOMETRIC_EPS
    /// from the other supporting line, or when the projected intervals are
    /// disjoint beyond GEOMETRIC_EPS. The relation is symmetric in the two
    /// segments. Interval slack is GEOMETRIC_EPS along each segment (via
    /// detail::param_before_start and detail::param_after_end).
    /// Precondition: finite coordinates inside [-MAX_COORDINATE, MAX_COORDINATE].
    /// DBL_MAX-scale spans are out of contract. Arithmetic is unscaled.
    [[nodiscard]] static bool segments_overlap(const Point2D& p1, const Point2D& p2,
                                               const Point2D& p3, const Point2D& p4) noexcept;

    struct ClipLineResult {
        bool intersects{false};
        Point2D enter{0.0, 0.0};
        Point2D exit{0.0, 0.0};
    };
    /// Returns false (no result) for non-finite input, a box with a non-finite corner, or overflowing output.
    [[nodiscard]] static ClipLineResult clip_line_to_box(const Point2D& p1, const Point2D& p2, const Bounds2D& box) noexcept;
    /// Extends p1 backward by d1 and p2 forward by d2. A finite length at or below
    /// GEOMETRIC_EPS returns {p1, p2}, matching Point2D::normalized() returning {0, 0}.
    /// A non-finite length returns quiet NaN endpoints.
    [[nodiscard]] static std::pair<Point2D, Point2D> extend_segment(const Point2D& p1, const Point2D& p2,
                                                                   double d1, double d2) noexcept;

    /// Direction from 'from' to 'to' in (-pi, pi]. Returns 0 when the points coincide (direction undefined).
    /// A non-finite from or to coordinate returns quiet NaN.
    [[nodiscard]] static double angle(const Point2D& from, const Point2D& to) noexcept;
    /// Returns rad mapped into [0, TWO_PI). A value already in [0, TWO_PI) is unchanged.
    /// A result that rounds to TWO_PI is folded to 0. Non-finite input returns NaN.
    [[nodiscard]] static double normalize_angle(double rad) noexcept;
    [[nodiscard]] static constexpr double deg_to_rad(double d) noexcept { return d * PI / 180.0; }
    [[nodiscard]] static constexpr double rad_to_deg(double r) noexcept { return r * 180.0 / PI; }

    /// Signed shoelace area of pts, positive when counter-clockwise.
    /// Any NaN or Inf vertex returns quiet NaN, including a span shorter than 3.
    /// A finite span shorter than 3 returns 0.
    [[nodiscard]] static double signed_area(std::span<const Point2D> pts) noexcept;

    /// Variable-inset offset of polygon. A span shorter than the vertex count,
    /// n < 3, a non-finite vertex, or any non-finite inset in the full span
    /// returns empty.
    [[nodiscard]] static std::vector<Point2D> offset_polygon_variable(
        const std::vector<Point2D>& polygon,
        std::span<const double> edge_insets) noexcept;

    /// Returns false (no result) for non-finite input or overflowing output.
    /// Failure leaves out_i1 and out_i2 unchanged and sets out_count to 0.
    /// On success writes the hit or hits.
    /// out_i1 and out_i2 must be distinct objects; an alias sets out_count to 0,
    /// returns false, and leaves the aliased object unchanged.
    [[nodiscard]] static bool intersect_line_circle(const Point2D& p1, const Point2D& p2,
                                                    const Point2D& center, double radius,
                                                    Point2D& out_i1, Point2D& out_i2,
                                                    int& out_count) noexcept;
    /// Returns false (no result) for non-finite input or overflowing output.
    /// Failure leaves out_i1 and out_i2 unchanged and sets out_count to 0.
    /// On success writes the hit or hits.
    /// out_i1 and out_i2 must be distinct objects; an alias sets out_count to 0,
    /// returns false, and leaves the aliased object unchanged.
    [[nodiscard]] static bool intersect_circle_circle(const Point2D& c1, double r1,
                                                      const Point2D& c2, double r2,
                                                      Point2D& out_i1, Point2D& out_i2,
                                                      int& out_count) noexcept;
    /// Returns false (no result) for non-finite input or overflowing output.
    /// Failure leaves out_i1 and out_i2 unchanged and sets out_count to 0.
    /// On success writes the hit or hits that lie on the arc.
    /// Arc membership uses radius-scaled detail::arc_angle_tol(radius)
    /// (same-point GEOMETRIC_EPS distance along the arc at both ends).
    /// A zero-radius arc is a single point at center and accepts any finite
    /// start_angle/end_angle; non-finite angles are rejected.
    /// out_i1 and out_i2 must be distinct objects; an alias sets out_count to 0,
    /// returns false, and leaves the aliased object unchanged.
    [[nodiscard]] static bool intersect_line_arc(const Point2D& p1, const Point2D& p2,
                                                 const Point2D& center, double radius,
                                                 double start_angle, double end_angle,
                                                 Point2D& out_i1, Point2D& out_i2,
                                                 int& out_count) noexcept;
    /// CCW arc test with ANGLE_EPS slack. start == end is treated as a full circle; valid database arcs never have that (valid_arc_angles rejects it as DegenerateArc).
    [[nodiscard]] static bool is_angle_on_arc(double angle, double start_angle, double end_angle) noexcept;

    // ----- Polyline Bulge Support -----
    /// The one rule that says whether a segment is an arc (see
    /// BulgeKind). Every bulge consumer asks it; none compares a bulge
    /// against a threshold of its own.
    [[nodiscard]] static BulgeKind bulge_kind(const Point2D& p1, const Point2D& p2, double bulge) noexcept;
    /// bulge_kind(p1, p2, bulge) is BulgeKind::Arc.
    [[nodiscard]] static bool is_arc_bulge(const Point2D& p1, const Point2D& p2, double bulge) noexcept;
    /// The one bulge formula (see BulgeArc); every bulge consumer
    /// uses it. Returns false and leaves out unchanged when the segment has
    /// no arc: bulge_kind is not Arc, or the arc is too large to compute.
    [[nodiscard]] static bool bulge_arc(const Point2D& p1, const Point2D& p2, double bulge,
                                        BulgeArc& out) noexcept;
    /// The point halfway along the segment: the arc midpoint, or the chord
    /// midpoint when the finite segment is Straight or short-chord Degenerate
    /// and (p1 + p2) * 0.5 stays finite. A non-finite point or bulge, an
    /// overflowing chord, an Arc whose formula overflows, or a finite Straight
    /// or short-chord Degenerate segment whose (p1 + p2) * 0.5 overflows
    /// returns a quiet NaN point.
    [[nodiscard]] static Point2D bulge_midpoint(const Point2D& p1, const Point2D& p2, double bulge) noexcept;
    /// The length along the segment: the arc length, or the chord length when
    /// the finite segment is Straight or short-chord Degenerate. A non-finite
    /// point or bulge, an overflowing chord, or an Arc whose formula overflows
    /// returns quiet NaN.
    [[nodiscard]] static double bulge_segment_length(const Point2D& p1, const Point2D& p2, double bulge) noexcept;
    /// The signed area between the chord and the arc: positive for a
    /// positive bulge (the arc lies to the right of p1 to p2, outside a
    /// counter-clockwise ring), 0 when the finite segment is Straight or
    /// short-chord Degenerate. A non-finite point or bulge, an overflowing
    /// chord, or an Arc whose formula or computed area overflows returns
    /// quiet NaN.
    [[nodiscard]] static double bulge_segment_area(const Point2D& p1, const Point2D& p2, double bulge) noexcept;
    /// The signed area of the closed ring pts with its bulges, positive when
    /// counter-clockwise. bulges is empty or has one value per point; a
    /// missing value reads as 0. Every vertex is scanned first: any NaN or
    /// Inf coordinate returns quiet NaN, including a span shorter than 2.
    /// Every bulge in the full span is scanned: any NaN or Inf bulge
    /// returns quiet NaN, including entries past the vertex count. A finite
    /// span shorter than 2 returns 0. An overflowing chord, Arc overflow,
    /// or a non-finite accumulated area returns quiet NaN.
    [[nodiscard]] static double bulge_ring_signed_area(std::span<const Point2D> pts,
                                                       std::span<const double> bulges) noexcept;
    /// The vertices of the polyline with every arc segment replaced by its
    /// tessellate_bulge points. A closed result does not repeat the first
    /// point. A missing bulge value reads as 0. Every vertex is scanned
    /// first: any NaN or Inf coordinate returns empty, including a span
    /// shorter than 2. Every bulge in the full span is scanned: any NaN or
    /// Inf bulge returns empty, including entries past the vertex count.
    /// max_chord_error must be finite and positive. An overflowing chord,
    /// Arc overflow, or a failed tessellate_bulge segment returns empty.
    /// A finite Straight or finite short-chord Degenerate polyline keeps
    /// its finite vertices.
    [[nodiscard]] static std::vector<Point2D> tessellate_polyline(std::span<const Point2D> pts,
                                                                  std::span<const double> bulges,
                                                                  bool closed,
                                                                  double max_chord_error = policy::TESSELLATION_CHORD_ERROR);
    /// Returns false (no result) for non-finite input or overflowing output.
    /// The end angle is normalized to [0, 2 pi).
    [[nodiscard]] static bool bulge_to_arc(const Point2D& p1, const Point2D& p2, double bulge,
                                           Point2D& out_center, double& out_radius,
                                           double& out_start_angle, double& out_end_angle) noexcept;
    /// Returns the bounding box of the bulge segment from p1 to p2.
    /// A valid Arc returns the arc box. A finite Straight or finite short-chord
    /// Degenerate returns the finite chord box. Non-finite p1, p2 or bulge, an
    /// overflowing chord, or Arc overflow returns an empty Bounds2D.
    [[nodiscard]] static Bounds2D arc_segment_bounds(const Point2D& p1, const Point2D& p2, double bulge) noexcept;
    /// Returns the points along the bulge arc from p1 to p2. The first point is
    /// exactly p1 and the last is exactly p2.
    /// Invalid input (non-finite p1, p2, bulge or max_chord_error, or
    /// max_chord_error <= 0), an overflowing chord, or an Arc whose formula
    /// overflows returns empty. A finite Straight or finite short-chord
    /// Degenerate segment with finite max_chord_error > 0 returns the
    /// chord {p1, p2}.
    /// The step count is clamped to [2, 256]. Below that cap, max_chord_error
    /// is the sagitta bound. At the 256 cap, max_chord_error is not guaranteed.
    [[nodiscard]] static std::vector<Point2D> tessellate_bulge(const Point2D& p1, const Point2D& p2,
                                                              double bulge,
                                                              double max_chord_error = policy::TESSELLATION_CHORD_ERROR) noexcept;
};

// Polygon2D - vertex-based polygon. Translation-invariant area/centroid for
// large-magnitude coordinate precision. offset and offset_edges return an
// empty polygon (no error code) for a non-finite distance, a non-finite
// miter limit, or a miter limit below 1. A limit of 1 is accepted; the
// default is 4. An invalid polygon has documented safe results:
// contains_point and is_simple return false; offset, offset_edges and slice
// return empty; area, perimeter and signed_area return 0 and centroid
// returns {0,0} for a non-finite vertex or fewer than 3 vertices.
// offset and offset_edges: see nscad/polygon_offset.hpp; offset_rings: see
// nscad/offset_rings.hpp; slice: see nscad/polygon_slice.hpp.
class Polygon2D {
public:
    std::vector<Point2D> vertices;

    Polygon2D() = default;
    Polygon2D(std::initializer_list<Point2D> list) : vertices(list) {}
    Polygon2D(std::vector<Point2D> v) : vertices(std::move(v)) {}

    [[nodiscard]] std::size_t  size() const noexcept { return vertices.size(); }
    [[nodiscard]] bool         empty() const noexcept { return vertices.empty(); }
    // Precondition: i < size(). Unchecked, like
    // std::vector::operator[]; an index out of range is undefined behaviour.
    [[nodiscard]] const Point2D& operator[](std::size_t i) const noexcept { return vertices[i]; }
    Point2D& operator[](std::size_t i) noexcept { return vertices[i]; }
    void add_vertex(const Point2D& p) { vertices.push_back(p); }

    [[nodiscard]] double signed_area() const noexcept;
    [[nodiscard]] double area()         const noexcept;
    [[nodiscard]] bool   is_ccw()       const noexcept;
    void ensure_ccw() noexcept;

    [[nodiscard]] Point2D centroid()    const noexcept;
    [[nodiscard]] double perimeter()    const noexcept;
    [[nodiscard]] bool   contains_point(const Point2D& pt) const noexcept;
    [[nodiscard]] Bounds2D bounds()     const noexcept;
    [[nodiscard]] bool   is_simple()    const noexcept;
    // An edge is zero-length when its two vertices (the last
    // vertex and the first for the closing edge) lie within
    // policy::MIN_LEN_SQ (squared distance). Such an edge is a single point
    // that is already an end of the edges next to it, so it adds no point to
    // the boundary of the loop: dropping the vertex before it leaves the
    // boundary, and so whether the loop is simple, unchanged. The vertices
    // are not changed. vertex_count_without_zero_length_edges is the number
    // of vertices left after that drop (0 when every edge is zero-length);
    // is_simple_ignoring_zero_length_edges is is_simple of the loop left
    // after it, without copying the vertices.
    [[nodiscard]] std::size_t vertex_count_without_zero_length_edges() const noexcept;
    [[nodiscard]] bool   is_simple_ignoring_zero_length_edges() const noexcept;

    /// None if usable; InvalidCoordinates (NaN/Inf vertex)
    /// CoordinateOutOfRange (|x| or |y| > MAX_COORDINATE), DegeneratePolygon
    /// (fewer than 3 distinct vertices after dropping consecutive duplicates
    /// and a closing duplicate, or a width at most 2*GEOMETRIC_EPS plus one
    /// ulp of the largest absolute coordinate). Width is the minimum, over
    /// the edges, of the maximum perpendicular distance from that edge's
    /// line to a vertex.
    [[nodiscard]] KernelError validate() const noexcept;
};

} // namespace nscad::kernel

#endif // NSCAD_GEOMETRY_HPP
