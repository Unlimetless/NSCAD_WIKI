// NSCAD 2D CAD Kernel - Geometric & Numerical Precision Contracts
// Single-responsibility header: physical coordinate envelope, dimensioned
// geometric/angular/algebraic tolerances, and the two stateless scalar
// predicates that directly apply GEOMETRIC_EPS (nearly_equal, is_zero).
//
// Boundary with src/internal/tolerance.hpp:
//   precision.hpp holds the fundamental scalar tolerances and raw scalar
//   predicates. Length-scaled, radius-scaled, and magnitude-scaled derived
//   predicates (param_on_segment, length_reaches, arc_angle_tol,
//   clearance_slack) live in src/internal/tolerance.hpp and depend only on
//   precision.hpp.
#ifndef NSCAD_PRECISION_HPP
#define NSCAD_PRECISION_HPP

#include <cmath>
#include <limits>

namespace nscad::kernel::policy {

// Coordinate envelope, inclusive (metres). A finite coordinate is in range when
// |x| <= MAX_COORDINATE and |y| <= MAX_COORDINATE. The next representable
// value past either side is CoordinateOutOfRange.
// 1e8 lies in [2^26, 2^27), so one ULP there is 2^-26
// (1.4901161193847656e-8), still below GEOMETRIC_EPS (1e-6). A double at
// this magnitude does not represent every decimal exactly.
inline constexpr double MAX_COORDINATE           = 1e8;

// Spatial and geometric tolerances:
// Physical CAD linear coincidence floor (metres): 1 micrometer (1e-6 m),
// safely above double-precision noise across [-MAX_COORDINATE, MAX_COORDINATE].
inline constexpr double GEOMETRIC_EPS            = 1e-6;
// Angular resolution floor (radians): ~5.73e-8 deg (~0.000000057 deg).
inline constexpr double ANGLE_EPS                = 1e-9;
// Lower bound on arc angular tolerance (radians): GEOMETRIC_EPS over the
// largest radius the envelope holds (MAX_COORDINATE), so DIST / r never
// goes below it for an arc inside the envelope (1e-14 rad at 1e8 m).
inline constexpr double ANGLE_ABS                = GEOMETRIC_EPS / MAX_COORDINATE;
// Relative parallelism tolerance (dimensionless): |det| <= tol * |d1| * |d2|.
// Calibrated for the coordinate envelope (|coord| <= MAX_COORDINATE) with
// >= 1 m edges: stays safely above floating-point noise while flagging only
// nearly parallel directions.
inline constexpr double PARALLEL_REL_TOL         = 1e-7;
// General dimensionless relative tolerance for non-parallelism scale-invariant
// comparisons (e.g. isotropic singular-value equality in BlockMath, notch-tie
// snap band in PolygonOffset).
inline constexpr double REL_TOL                  = 1e-7;
// Minimum non-zero insert scale factor magnitude (dimensionless, closed lower
// bound: |scale.x| <= SCALE_EPS or |scale.y| <= SCALE_EPS is rejected by
// DatabaseValidation).
inline constexpr double SCALE_EPS                = 1e-6;
// Drawing-scale rounding allowance (metres, 1 nm) for offset clearance checks
// and shifted-line matching; detail::clearance_slack scales it up by 64 ULPs
// at large coordinates.
inline constexpr double CLEARANCE_SLACK          = 1e-9;
// Squared linear degeneracy floor (m^2): collapsed edge squared length and
// degenerate polygon area floor, derived directly from GEOMETRIC_EPS.
inline constexpr double MIN_LEN_SQ               = GEOMETRIC_EPS * GEOMETRIC_EPS;
// Dimensionless factor for Transform2D::is_invertible. The linear part is
// singular when abs(det) is not strictly greater than DET_EPS * scale * scale,
// where scale is the largest absolute value of m00, m01, m10, and m11.
// It is not an absolute determinant floor. A uniform scale and its inverse
// both pass while their determinants stay finite.
inline constexpr double DET_EPS                  = 1e-12;
// Pure divide-by-zero denominator floor (metres) for half-plane clipping
// (PolygonSlice): keeps t = dc / (dc - dn) finite when dc and dn coincide.
inline constexpr double DENOM_EPS                = 1e-15;
// Subnormal underflow guard (dimensionless) for numerical algorithms
// (e.g. off-diagonal e12 threshold in BlockMath eigendecomposition to select
// an axis eigenvector before dividing by vector length).
inline constexpr double UNDERFLOW_EPS            = 1e-300;
// Default largest sagitta distance (metres) between a tessellated arc and
// its chords, for callers that do not pass an explicit chord error.
// Geometry::tessellate_bulge clamps its step count to [2, 256]; below that
// cap, max_chord_error bounds the sagitta, and at the 256-step cap
// max_chord_error is not guaranteed.
inline constexpr double TESSELLATION_CHORD_ERROR = 0.01;

// Compile-time ordering and derivation invariants (each compares same units).
static_assert(MAX_COORDINATE > 0.0, "MAX_COORDINATE must be positive");
static_assert(GEOMETRIC_EPS > MAX_COORDINATE * std::numeric_limits<double>::epsilon(),
              "GEOMETRIC_EPS must exceed 1 ULP at MAX_COORDINATE");
static_assert(GEOMETRIC_EPS < MAX_COORDINATE,
              "GEOMETRIC_EPS must be strictly below MAX_COORDINATE");
static_assert(DENOM_EPS > 0.0 && DENOM_EPS < GEOMETRIC_EPS,
              "DENOM_EPS must lie strictly inside (0, GEOMETRIC_EPS)");
static_assert(CLEARANCE_SLACK > 0.0 && CLEARANCE_SLACK < GEOMETRIC_EPS,
              "CLEARANCE_SLACK must lie strictly inside (0, GEOMETRIC_EPS)");
static_assert(TESSELLATION_CHORD_ERROR > GEOMETRIC_EPS,
              "TESSELLATION_CHORD_ERROR must exceed GEOMETRIC_EPS");
static_assert(MIN_LEN_SQ > 0.0, "MIN_LEN_SQ must be positive");
static_assert(ANGLE_ABS > 0.0 && ANGLE_ABS < ANGLE_EPS,
              "ANGLE_ABS must lie strictly inside (0, ANGLE_EPS)");
static_assert(PARALLEL_REL_TOL > 0.0 && PARALLEL_REL_TOL < 1.0,
              "PARALLEL_REL_TOL must lie strictly inside (0, 1)");
static_assert(REL_TOL > 0.0 && REL_TOL < 1.0,
              "REL_TOL must lie strictly inside (0, 1)");
static_assert(SCALE_EPS > 0.0 && SCALE_EPS < 1.0,
              "SCALE_EPS must lie strictly inside (0, 1)");
static_assert(DET_EPS > 0.0 && DET_EPS < 1.0,
              "DET_EPS must lie strictly inside (0, 1)");
static_assert(UNDERFLOW_EPS >= std::numeric_limits<double>::min() && UNDERFLOW_EPS < 1.0,
              "UNDERFLOW_EPS must stay in the normal double range below 1");

// Fast absolute scalar comparison: true iff eps is finite and
// std::abs(a - b) <= eps. Uses IEEE-754 rounded subtraction (boundary
// acceptance may vary by up to ~0.5 ULP at large magnitudes). Non-finite
// operands (NaN, (+Inf, +Inf), (-Inf, -Inf)) and non-finite (NaN, +/-Inf)
// or negative eps return false. Default eps is GEOMETRIC_EPS (linear metres);
// callers comparing squared lengths, areas, or angles must pass the matching
// dimensioned tolerance explicitly.
[[nodiscard]] inline bool nearly_equal(double a, double b, double eps = GEOMETRIC_EPS) noexcept {
    if (!std::isfinite(eps)) return false;
    return std::abs(a - b) <= eps;
}

// Fast absolute zero predicate: true iff eps is finite and std::abs(a) <= eps
// (inclusive at +/-eps; signed zeros +0.0 and -0.0 match any finite eps >= 0.0).
// Returns false for NaN, +/-Inf, non-finite eps (NaN, +/-Inf), or negative eps.
// Because NaN returns false, callers that negate this predicate (!is_zero(x))
// must also check std::isfinite(x) before treating x as a non-zero finite value.
// Default eps is GEOMETRIC_EPS (linear metres); squared/area callers must pass
// MIN_LEN_SQ (or a matching dimensioned tolerance) explicitly.
[[nodiscard]] inline bool is_zero(double a, double eps = GEOMETRIC_EPS) noexcept {
    if (!std::isfinite(eps)) return false;
    return std::abs(a) <= eps;
}

} // namespace nscad::kernel::policy

#endif // NSCAD_PRECISION_HPP
