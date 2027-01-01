// NSCAD 2D CAD Kernel - edit-op input guards.
//
// offset_entity, trim_entity, extend_entity,
// fillet_lines and chamfer_lines index the points of a stored entity
// (front(), back(), [i], [i + 1]) and divide by segment lengths and radii.
// Previously a caller could clear the points through get_entity_mut(),
// and extend_entity() then called front()/back() on an empty vector (abort
// under _GLIBCXX_ASSERTIONS, undefined behaviour in Release). Every public
// path that stores an entity now runs valid_entity() first, so these shapes
// cannot reach the edit ops through the API; the edit ops still check this
// guard before they read any geometry (of the edited entity and of every
// cutter), so a broken invariant gives an error code instead of an
// out-of-bounds access.
#pragma once

#include "nscad/entities.hpp"
#include "nscad/geometry.hpp"
#include "nscad/precision.hpp"
#include <cmath>

namespace nscad::kernel::detail {

// Returns KernelError::None when the edit ops can read `e` safely, else the
// error code they report. Checks the edit-op types (Line, Polyline, Arc,
// Circle, Ellipse); every other type returns None, the edit ops reject those
// types with InvalidEntityType.
[[nodiscard]] inline KernelError edit_shape_error(const CadEntity& e) noexcept {
    const auto finite = [](const Point2D& p) noexcept {
        return std::isfinite(p.x) && std::isfinite(p.y);
    };
    switch (e.type()) {
        case EntityType::Line:
            if (!finite(e.start_pt()) || !finite(e.end_pt())) return KernelError::InvalidCoordinates;
            if (e.start_pt().nearly_equals(e.end_pt(), policy::GEOMETRIC_EPS)) return KernelError::DegenerateLine;
            return KernelError::None;
        case EntityType::Polyline:
            if (e.points().size() < 2) return KernelError::DegeneratePolyline;
            for (const Point2D& p : e.points()) {
                if (!finite(p)) return KernelError::InvalidCoordinates;
            }
            return KernelError::None;
        case EntityType::Arc:
            if (!std::isfinite(e.start_angle()) || !std::isfinite(e.end_angle())) return KernelError::InvalidCoordinates;
            [[fallthrough]];
        case EntityType::Circle:
            if (!finite(e.center_pt())) return KernelError::InvalidCoordinates;
            if (!std::isfinite(e.radius()) || !(e.radius() > 0.0)) return KernelError::InvalidRadius;
            return KernelError::None;
        case EntityType::Ellipse:
            if (!finite(e.center_pt()) || !finite(e.major_axis())) return KernelError::InvalidCoordinates;
            if (!std::isfinite(e.axis_ratio()) || !(e.axis_ratio() > 0.0) || e.axis_ratio() > 1.0) {
                return KernelError::DegenerateEllipse;
            }
            if (!std::isfinite(e.major_axis().length()) || policy::is_zero(e.major_axis().length())) {
                return KernelError::DegenerateEllipse;
            }
            if (!std::isfinite(e.start_angle()) || !std::isfinite(e.end_angle())) {
                return KernelError::InvalidCoordinates;
            }
            return KernelError::None;
        default:
            return KernelError::None;
    }
}

} // namespace nscad::kernel::detail
