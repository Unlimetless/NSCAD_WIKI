// NSCAD 2D CAD Kernel - INTERNAL hatch pattern angle under an affine transform.
//
// HatchEngine draws each family at normalize(line.angle_rad + hk.angle_rad).
// The stored angle is therefore an offset from the pattern base, not the
// world scan direction. A rotation adds the same offset to every family, so
// det >= 0 keeps the historical rule normalize(angle_rad + rot). A reflection
// (det < 0) must carry the world direction of the first family through the
// linear map and subtract that family's base, otherwise ANSI31 at angle 0
// stays at +45 deg under mirror_x.
//
// Used by:
//   - src/block/BlockMath.cpp (transform_entity Hatch)
//   - src/selection/Selection.cpp (associative hatch rebuild)
//
// WARNING: PRIVATE HEADER. Not installed. Public API is in include/nscad/*.hpp.
#ifndef NSCAD_SRC_INTERNAL_HATCH_ANGLE_HPP
#define NSCAD_SRC_INTERNAL_HATCH_ANGLE_HPP

#include "nscad/geometry.hpp"
#include "nscad/hatch.hpp"
#include "nscad/math.hpp"
#include "nscad/transform2d.hpp"

#include <cmath>

namespace nscad::kernel::detail {

[[nodiscard]] inline double hatch_pattern_base_angle(const HatchKernel& hk) noexcept {
    const HatchPattern* pat = PatternTable::instance().get(hk.pattern_id);
    if (pat != nullptr && !pat->lines.empty()) {
        return pat->lines[0].angle_rad;
    }
    return 0.0;
}

// rot is atan2(m.m10(), m.m00()), the same first-column angle the
// det >= 0 callers already used, so that path stays bit-identical.
[[nodiscard]] inline double transformed_hatch_angle(const HatchKernel& hk,
                                                    const Transform2D& m,
                                                    double rot) noexcept {
    if (!(m.determinant() < 0.0)) {
        return Geometry::normalize_angle(hk.angle_rad + rot);
    }
    const double base = hatch_pattern_base_angle(hk);
    const double world = Geometry::normalize_angle(base + hk.angle_rad);
    double world_sin = 0.0;
    double world_cos = 0.0;
    math::sincos(world, world_sin, world_cos);
    const Point2D mapped = m.transform_vector(Point2D{world_cos, world_sin});
    const double mapped_len = math::hypot(mapped.x, mapped.y);
    if (!std::isfinite(mapped_len) || !(mapped_len > 0.0)) {
        return Geometry::normalize_angle(hk.angle_rad + rot);
    }
    return Geometry::normalize_angle(math::atan2(mapped.y, mapped.x) - base);
}

} // namespace nscad::kernel::detail

#endif // NSCAD_SRC_INTERNAL_HATCH_ANGLE_HPP
