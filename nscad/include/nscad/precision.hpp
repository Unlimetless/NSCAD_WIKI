// NSCAD 2D CAD Kernel - Geometric & Numerical Precision Contracts
// Single-responsibility header: physical coordinate envelope, dimensioned
// geometric/angular/algebraic tolerances, and the two stateless scalar
// predicates that directly apply GEOMETRIC_EPS (nearly_equal, is_zero).
//
// Boundary with src/internal/tolerance.hpp:
//   precision.hpp holds the fundamental scalar tolerances and raw scalar
//   predicates. Length-scaled and radius-scaled derived predicates
//   (param_on_segment, length_reaches, arc_angle_tol) live in
//   src/internal/tolerance.hpp and depend only on precision.hpp.
#ifndef NSCAD_PRECISION_HPP
#define NSCAD_PRECISION_HPP

#include <cmath>
#include <cstdint>

namespace nscad::kernel::policy {

// Coordinate envelope, inclusive. A finite coordinate is in range when
// |x| <= MAX_COORDINATE and |y| <= MAX_COORDINATE. The next representable
// value past either side is CoordinateOutOfRange.
// 1e8 lies in [2^26, 2^27), so one ULP there is 2^-26
// (1.4901161193847656e-8), still below GEOMETRIC_EPS (1e-6). A double at
// this magnitude does not represent every decimal exactly.
inline constexpr double MAX_COORDINATE           = 1e8;

// Spatial and Geometric Tolerances:
// Physical CAD tolerance floor is 1 micrometer (1e-6 m), safely above floating-point noise.
inline constexpr double GEOMETRIC_EPS            = 1e-6;   // 1 um coordinate comparison (m)
inline constexpr double ANGLE_EPS                = 1e-9;   // ~5.73e-8 deg (~0.000000057 deg) angular resolution (rad)
// Floor of the angle tolerance on an arc: GEOMETRIC_EPS over the
// largest radius the envelope holds (MAX_COORDINATE), so DIST / r never
// goes below it for an arc inside the envelope. The quotient is 1e-14
// at MAX_COORDINATE = 1e8.
inline constexpr double ANGLE_ABS                = GEOMETRIC_EPS / MAX_COORDINATE;
inline constexpr double PARALLEL_REL_TOL         = 1e-7;   // Scale-aware parallelism relative tolerance (dimensionless)
inline constexpr double MIN_LEN_SQ               = 1e-12;  // Degenerate collapsed edge / area squared length floor (m^2)
// Dimensionless factor for Transform2D::is_invertible. The linear part is
// singular when abs(det) is not strictly greater than DET_EPS * scale * scale,
// where scale is the largest absolute value of m00, m01, m10, and m11.
// It is not an absolute determinant floor. A uniform scale and its inverse
// both pass while their determinants stay finite.
inline constexpr double DET_EPS                  = 1e-12;
// Pure divide-by-zero denominator floor for line/halfplane clipping
// (PolygonSlice): keeps t = dc / (dc - dn) finite when dc and dn coincide.
inline constexpr double DENOM_EPS                = 1e-15;
inline constexpr double UNDERFLOW_EPS            = 1e-300; // Subnormal underflow guard for numerical algorithms
// Default largest distance (metres) between a tessellated arc and
// its chords, for callers that do not pass one.
inline constexpr double TESSELLATION_CHORD_ERROR = 0.01;

// Fast absolute scalar comparison: true iff std::abs(a - b) <= eps.
// Uses IEEE-754 rounded subtraction (boundary acceptance may vary by up to
// ~0.5 ULP at large magnitudes). Non-finite operands (NaN, (+Inf, +Inf),
// (-Inf, -Inf)) and NaN or negative eps return false. Default eps is
// GEOMETRIC_EPS (linear metres); callers comparing squared lengths, areas,
// or angles must pass the matching dimensioned tolerance explicitly.
[[nodiscard]] inline bool nearly_equal(double a, double b, double eps = GEOMETRIC_EPS) noexcept {
    return std::abs(a - b) <= eps;
}

// Fast absolute zero predicate: true iff std::abs(a) <= eps (inclusive at
// +/-eps; signed zeros +0.0 and -0.0 match any eps >= 0.0). Returns false
// for NaN, +/-Inf, NaN eps, or negative eps. Because NaN returns false,
// callers that negate this predicate (!is_zero(x)) must also check
// std::isfinite(x) before treating x as a non-zero finite value. Default
// eps is GEOMETRIC_EPS (linear metres); squared/area callers must pass
// MIN_LEN_SQ (or a matching dimensioned tolerance) explicitly.
[[nodiscard]] inline bool is_zero(double a, double eps = GEOMETRIC_EPS) noexcept {
    return std::abs(a) <= eps;
}

} // namespace nscad::kernel::policy

#endif // NSCAD_PRECISION_HPP
