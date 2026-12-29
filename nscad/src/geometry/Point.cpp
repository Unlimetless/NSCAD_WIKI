// NSCAD 2D CAD Kernel - Point2D arithmetic operators (SRP: one file, one
// responsibility - arithmetic on 2D points). Owns operator+, operator-,
// operator*, operator/, nearly_equals, distance_to, length, normalized.
// Pure math, no state.
#include "nscad/geometry.hpp"
#include "nscad/precision.hpp"
#include <cmath>
#include <limits>

namespace nscad::kernel {

bool Point2D::nearly_equals(const Point2D& rhs, double tolerance) const noexcept {
    if (!std::isfinite(tolerance) || tolerance < 0.0) {
        return false;
    }
    if (!std::isfinite(x) || !std::isfinite(y) ||
        !std::isfinite(rhs.x) || !std::isfinite(rhs.y)) {
        return false;
    }
    return std::abs(x - rhs.x) <= tolerance && std::abs(y - rhs.y) <= tolerance;
}

Point2D Point2D::normalized() const noexcept {
    const double len = length();
    if (!std::isfinite(len)) {
        const double nan = std::numeric_limits<double>::quiet_NaN();
        return {nan, nan};
    }
    if (policy::is_zero(len)) {
        return {0.0, 0.0};
    }
    return {x / len, y / len};
}

double Point2D::distance_to(const Point2D& other) const noexcept {
    return std::sqrt(distance_to_sq(other));
}

double Point2D::distance_to_sq(const Point2D& other) const noexcept {
    const double dx = x - other.x;
    const double dy = y - other.y;
    return dx * dx + dy * dy;
}

} // namespace nscad::kernel
