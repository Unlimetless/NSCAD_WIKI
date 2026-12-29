// NSCAD 2D CAD Kernel - INTERNAL readable text angle.
//
// One rule for the text angle of a label on an undirected segment
// (the aligned, radial and diameter dimension text, and a dimension rebuilt
// by transform_selection). The segment from a to
// b is the segment from b to a, so the angle must depend only on the
// direction class {theta, theta + PI}: f(theta) = f(theta + PI). The result
// lies in the half-open interval (-PI/2 + ANGLE_EPS, PI/2 + ANGLE_EPS] of
// width exactly PI, which holds exactly one member of each class, so
// vertical text is +PI/2 whichever end is picked first. The old rule kept
// the closed interval [-PI/2 - ANGLE_EPS, PI/2 + ANGLE_EPS] of width
// PI + 2 ANGLE_EPS, which holds both +PI/2 and -PI/2, so a downward pick
// gave -PI/2. ANGLE_EPS only moves the cut off the exact vertical.
//
// Used by:
//   - src/dimension/Dimension.cpp (calculate, calculate_radial, calculate_diameter)
//   - src/selection/Selection.cpp (apply_record_transform)
//   - src/block/BlockMath.cpp (transform_entity Text/MText)
//   - src/text/Leader.cpp (add_note)
//
// WARNING: PRIVATE HEADER. Not installed. Public API is in include/nscad/*.hpp.
#ifndef NSCAD_SRC_INTERNAL_TEXT_ANGLE_HPP
#define NSCAD_SRC_INTERNAL_TEXT_ANGLE_HPP

#include "nscad/geometry.hpp"
#include "nscad/precision.hpp"

namespace nscad::kernel::detail {

// theta is an atan2 result in [-PI, PI]; the result is in
// (-PI/2 + ANGLE_EPS, PI/2 + ANGLE_EPS]. Above the interval one half turn
// back lands in (-PI/2 + ANGLE_EPS, 0]; at or below its lower end one half
// turn forward lands in [0, PI/2 + ANGLE_EPS].
[[nodiscard]] constexpr double readable_text_angle(double theta) noexcept {
    if (theta > PI * 0.5 + policy::ANGLE_EPS) {
        return theta - PI;
    }
    if (theta <= -PI * 0.5 + policy::ANGLE_EPS) {
        return theta + PI;
    }
    return theta;
}

} // namespace nscad::kernel::detail

#endif // NSCAD_SRC_INTERNAL_TEXT_ANGLE_HPP
