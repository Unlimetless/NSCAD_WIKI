// NSCAD 2D CAD Kernel - Grip Editing API
// Defines grip roles, grip points, and stretching primitives for interactive CAD manipulation.
#ifndef NSCAD_GRIP_HPP
#define NSCAD_GRIP_HPP

#include "geometry.hpp"
#include "entities.hpp"
#include <cstdint>
#include <vector>

namespace nscad::kernel {

class CadDatabase;

/// Functional role of a grip handle on an entity.
enum class GripRole : uint8_t {
    Endpoint = 0,    // Line start/end, Polyline vertex, Arc start/end
    Midpoint,        // Line mid, Polyline edge mid, Arc sweep mid
    Center,          // Circle, Arc, Ellipse center
    Quadrant,        // Circle cardinal points, Ellipse major/minor axis endpoints
    Radius,          // Circle/Arc radial handle
    TextInsertion,   // Text insertion point, Dimension text location
    DimensionAnchor, // Dimension origin/witness points
    InsertOrigin     // Block reference insertion point
};

[[nodiscard]] constexpr const char* to_string(GripRole role) noexcept {
    switch (role) {
        case GripRole::Endpoint:        return "Endpoint";
        case GripRole::Midpoint:        return "Midpoint";
        case GripRole::Center:          return "Center";
        case GripRole::Quadrant:        return "Quadrant";
        case GripRole::Radius:          return "Radius";
        case GripRole::TextInsertion:   return "TextInsertion";
        case GripRole::DimensionAnchor: return "DimensionAnchor";
        case GripRole::InsertOrigin:    return "InsertOrigin";
        default:                        return "Unknown";
    }
}

/// A discrete grip handle located on an entity in world coordinates.
struct GripPoint {
    Point2D position{0.0, 0.0};
    GripRole role{GripRole::Endpoint};
    uint64_t entity_id{0};
    uint32_t sub_index{0};
};

/// Result code for grip stretching operations.
enum class StretchResult : uint8_t {
    Ok = 0,
    InvalidGrip,
    DegenerateShape,
    NoEntity,
    // Appended. The entity's layer is locked.
    LayerLocked,
    // Appended. The stretched entity fails validation
    // for another reason, e.g. a point beyond policy::MAX_COORDINATE;
    // last_error() names it.
    InvalidResult
};

[[nodiscard]] constexpr const char* to_string(StretchResult res) noexcept {
    switch (res) {
        case StretchResult::Ok:              return "Ok";
        case StretchResult::InvalidGrip:     return "InvalidGrip";
        case StretchResult::DegenerateShape: return "DegenerateShape";
        case StretchResult::NoEntity:        return "NoEntity";
        case StretchResult::LayerLocked:     return "LayerLocked";
        case StretchResult::InvalidResult:   return "InvalidResult";
        default:                             return "Unknown";
    }
}

/// Extracts all interactive grip points for an entity.
[[nodiscard]] std::vector<GripPoint> grip_points(const CadEntity& entity) noexcept;

/// Convenience overload: extracts grip points for an entity in the database by ID.
[[nodiscard]] std::vector<GripPoint> grip_points(const CadDatabase& db, uint64_t entity_id) noexcept;

} // namespace nscad::kernel

#endif // NSCAD_GRIP_HPP
