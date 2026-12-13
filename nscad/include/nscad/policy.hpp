// NSCAD 2D CAD Kernel - Numerical Policies & Contracts
#ifndef NSCAD_POLICY_HPP
#define NSCAD_POLICY_HPP

#include <cmath>
#include <cstddef>
#include <cstdint>

namespace nscad::kernel::policy {

// Coordinate envelope, inclusive. A finite coordinate is in range when
// |x| <= MAX_COORDINATE and |y| <= MAX_COORDINATE. The next representable
// value past either side is CoordinateOutOfRange.
// 1e8 lies in [2^26, 2^27), so one ULP there is 2^-26
// (1.4901161193847656e-8), still below GEOMETRIC_EPS (1e-6). A double at
// this magnitude does not represent every decimal exactly.
inline constexpr double MAX_COORDINATE       = 1e8;

// Most decimals a dimension text may show. A 7th decimal is a
// 0.1 um digit, below the 1 um resolution (GEOMETRIC_EPS) under which the
// kernel calls two points the same, so it is not a digit of the geometry.
inline constexpr std::uint8_t MAX_DIM_PRECISION = 6;

// Spatial and Geometric Tolerances:
// Physical CAD tolerance floor is 1 micrometer (1e-6 m), safely above floating-point noise.
inline constexpr double GEOMETRIC_EPS        = 1e-6;   // 1 um coordinate comparison
inline constexpr double ANGLE_EPS            = 1e-9;   // ~5.73e-8 deg (~0.000000057 deg) angular resolution
// Floor of the angle tolerance on an arc: GEOMETRIC_EPS over the
// largest radius the envelope holds (MAX_COORDINATE), so DIST / r never
// goes below it for an arc inside the envelope. The quotient is 1e-14
// at MAX_COORDINATE = 1e8.
inline constexpr double ANGLE_ABS            = GEOMETRIC_EPS / MAX_COORDINATE;
inline constexpr double PARALLEL_REL_TOL     = 1e-7;   // Scale-aware parallelism relative tolerance
inline constexpr double MIN_LEN_SQ           = 1e-12;  // Degenerate collapsed edge squared length floor
// Dimensionless factor for Transform2D::is_invertible. The linear part is
// singular when abs(det) is not strictly greater than DET_EPS * scale * scale,
// where scale is the largest absolute value of m00, m01, m10, and m11.
// It is not an absolute determinant floor. A uniform scale and its inverse
// both pass while their determinants stay finite.
inline constexpr double DET_EPS               = 1e-12;
inline constexpr double AREA_EPS              = 1e-5;   // Minimal non-degenerate polygon area threshold
inline constexpr double DENOM_EPS             = 1e-15;  // Denominator near-zero floor for clipping and serializing
inline constexpr double UNDERFLOW_EPS         = 1e-300; // Subnormal underflow guard for numerical algorithms
// Named numerical contracts (previously unnamed literals):
inline constexpr double INV_SQRT_2         = 0.70710678118654752440; // 1/sqrt(2): oblique dimension tick direction
// Default largest distance (metres) between a tessellated arc and
// its chords, for callers that do not pass one.
inline constexpr double TESSELLATION_CHORD_ERROR = 0.01;
inline constexpr double TEXT_WIDTH_FACTOR  = 0.6;   // Monospace glyph width estimate (per height, per byte)
// Stacked tiers: chain points this close (metres, along the line)
// are one vertex. A distance, not a fraction of the segment: 0.01 of a 10 m
// segment merged two gaps 9 cm apart (D8).
inline constexpr double DIM_CHAIN_MERGE_DIST = 1e-3;


// Maximum number of scanlines generated for a single hatch pattern line.
// This is the denial-of-service guard for minute pattern scales (a hatch
// pattern with a very small spacing would otherwise ask for millions of
// scanlines). Hitting the cap clips the pattern line; the clipping is
// reported through HatchResult (clipped_pattern_lines / truncated), it is
// never silent.
inline constexpr std::int64_t MAX_HATCH_SCANLINES_PER_PATTERN_LINE = 10000;

// Whole-hatch output and work caps. The per-pattern-line
// scanline cap above does not bound the total: every scanline tests every
// boundary edge and emits one segment per inside interval, so a comb shaped
// or many-vertex boundary could still ask for tens of millions of segments
// (24.75M segments / 1 GB measured at a 10k vertex comb). A typical
// hatch stays far below both caps.
//   MAX_HATCH_SEGMENTS   : total segments in one HatchResult (~32 MB).
//   MAX_HATCH_EDGE_TESTS : total scanline x boundary edge tests (~0.3 s).
// Hitting either cap stops the fill; the geometry emitted so far is kept
// and the cut is reported through HatchResult (output_capped / truncated).
inline constexpr std::size_t MAX_HATCH_SEGMENTS   = 1000000;
inline constexpr std::size_t MAX_HATCH_EDGE_TESTS = 100000000;

// Intersection snap work cap. SnapEngine::snap tests each unordered pair
// of candidates whose conservative box contains the cursor. That is
// C(n_near, 2) tests, about 5-12 ns each (1000 crossing lines measured
// at 5.8 ms, 10000 lines at 0.54 s). MAX_SNAP_PAIR_TESTS is the most
// pair tests one snap() call performs. Before the loop the candidates
// are ordered by squared distance from the cursor to that box, then by
// ascending entity id, and the loop stops before the next test would
// pass the cap. The best point found so far is kept. The cut is reported
// on SnapResult::truncated (pair_tests is the number performed). It is
// not a KernelError: error stays None.
inline constexpr std::size_t MAX_SNAP_PAIR_TESTS = 1000000;

// Undo/redo history byte budget (estimated journal size, see
// estimate_bytes(CadTransaction)). The 100 step depth alone did not bound
// memory: one step that removes 1M entities kept ~2 GB. The oldest steps are
// dropped until the history fits; a single step larger than the budget is
// applied but not journalled, and the history it would invalidate is
// cleared and reported (CadDatabase::history_dropped()).
inline constexpr std::size_t MAX_UNDO_BYTES = std::size_t{256} * 1024u * 1024u;

// Maximum number of entities in one document. Without it an
// array copy or explode could grow the entity table until the process runs
// out of memory. Adds beyond the limit are refused with
// KernelError::EntityLimitExceeded. Transaction rollback is exempt; undo
// and redo are refused before any change when they would exceed it.
// Note: this is a memory guard, not a save guarantee; the save limits
// (MAX_DOCUMENT_BYTES, MAX_JSON_VALUES) are checked separately on save.
inline constexpr std::size_t MAX_ENTITIES = 1000000;
// add_constraint refuses a constraint beyond it
// (InvalidConstraint), so save never writes a table load refuses.
inline constexpr std::size_t MAX_CONSTRAINTS = MAX_ENTITIES;

// Most vertices in one hatch boundary loop (outer loop or hole).
// Every loop is checked to be simple on add, edit, undo and load, and
// Polygon2D::is_simple_ignoring_zero_length_edges compares every pair of
// edges: a 4096-vertex loop costs about 0.13 s in a Release build
// (measured on a 4096-gon). A bigger loop is refused with
// KernelError::EntityLimitExceeded. The count leaves out each vertex
// followed by a zero-length edge (a repeated vertex or a closing
// duplicate), as the check ignores those edges. A typical
// outline stays far below the cap; note that each arc of a bulged
// boundary adds up to 256 loop points (Geometry::tessellate_bulge).
inline constexpr std::size_t MAX_SIMPLE_CHECK_VERTICES = 4096;


[[nodiscard]] inline bool nearly_equal(double a, double b, double eps = GEOMETRIC_EPS) noexcept {
    return std::abs(a - b) <= eps;
}

[[nodiscard]] inline bool is_zero(double a, double eps = GEOMETRIC_EPS) noexcept {
    return std::abs(a) <= eps;
}

// ---------------------------------------------------------------------------
// Controlled float -> integer conversions.
//
// Converting a floating-point value to an integer type whose range the value
// does not fit is undefined behaviour (C++20 [conv.fpint]). The kernel used to
// cast raw `double` scanline/width/step counts straight into `int64_t` and
// `std::size_t`, which turned hostile or merely extreme inputs (NaN, Inf,
// 1e300) into UB. These helpers make the conversion explicit and total: they
// succeed only for finite values whose rounded result stays inside the
// exactly representable integer range, and they leave `out` untouched when
// they fail.
// ---------------------------------------------------------------------------

// Largest magnitude that a double can represent as an integer exactly
// (2^53). Beyond this, doubles can no longer represent consecutive integers,
// so an integral conversion would silently lose information.
inline constexpr double MAX_SAFE_INTEGRAL = 9007199254740992.0;

// Rounds `v` towards -inf and stores the result in `out`.
// Returns false (without touching `out`) when `v` is not finite or when the
// rounded value falls outside +/- MAX_SAFE_INTEGRAL.
[[nodiscard]] inline bool checked_floor_to_int64(double v, std::int64_t& out) noexcept {
    if (!std::isfinite(v)) return false;
    const double r = std::floor(v);
    if (!(r >= -MAX_SAFE_INTEGRAL && r <= MAX_SAFE_INTEGRAL)) return false;
    out = static_cast<std::int64_t>(r);
    return true;
}

// Rounds `v` towards +inf and stores the result in `out`.
// Returns false (without touching `out`) under the same rules as
// checked_floor_to_int64.
[[nodiscard]] inline bool checked_ceil_to_int64(double v, std::int64_t& out) noexcept {
    if (!std::isfinite(v)) return false;
    const double r = std::ceil(v);
    if (!(r >= -MAX_SAFE_INTEGRAL && r <= MAX_SAFE_INTEGRAL)) return false;
    out = static_cast<std::int64_t>(r);
    return true;
}

// Largest double that is converted to std::size_t: the
// smaller of MAX_SAFE_INTEGRAL and SIZE_MAX. On a 64-bit target this is 2^53
// (static_cast<double>(SIZE_MAX) rounds up to 2^64, the minimum still picks
// 2^53). On a 32-bit target such as wasm32 it is SIZE_MAX = 4294967295, which
// a double represents exactly. Checking only against MAX_SAFE_INTEGRAL let
// values in (SIZE_MAX, 2^53] reach static_cast<std::size_t>, which is
// undefined behavior on a 32-bit target.
inline constexpr double MAX_SIZE_FROM_DOUBLE =
    (static_cast<double>(SIZE_MAX) < MAX_SAFE_INTEGRAL) ? static_cast<double>(SIZE_MAX)
                                                        : MAX_SAFE_INTEGRAL;
// The bound itself must be a valid std::size_t, or the cast below is UB.
static_assert(MAX_SIZE_FROM_DOUBLE >= 0.0 && MAX_SIZE_FROM_DOUBLE <= MAX_SAFE_INTEGRAL,
              "MAX_SIZE_FROM_DOUBLE out of the exact integer range");
static_assert(static_cast<std::uint64_t>(MAX_SIZE_FROM_DOUBLE) <= static_cast<std::uint64_t>(SIZE_MAX),
              "MAX_SIZE_FROM_DOUBLE does not fit std::size_t");

// Rounds `v` towards -inf and stores the result in `out` as a size.
// Returns false (without touching `out`) when `v` is not finite, when `v` is
// negative, or when the rounded value exceeds MAX_SIZE_FROM_DOUBLE.
[[nodiscard]] inline bool checked_floor_to_size(double v, std::size_t& out) noexcept {
    if (!std::isfinite(v) || v < 0.0) return false;
    const double r = std::floor(v);
    if (!(r >= 0.0 && r <= MAX_SIZE_FROM_DOUBLE)) return false;
    out = static_cast<std::size_t>(r);
    return true;
}

// Rounds `v` towards +inf and stores the result in `out` as a size.
// Returns false (without touching `out`) under the same rules as
// checked_floor_to_size.
[[nodiscard]] inline bool checked_ceil_to_size(double v, std::size_t& out) noexcept {
    if (!std::isfinite(v) || v < 0.0) return false;
    const double r = std::ceil(v);
    if (!(r >= 0.0 && r <= MAX_SIZE_FROM_DOUBLE)) return false;
    out = static_cast<std::size_t>(r);
    return true;
}

// Maximum nesting depth of objects/arrays accepted by the JSON reader.
// Real .nscad files nest a few levels; this stays far below the wasm stack limit.
inline constexpr std::size_t MAX_JSON_DEPTH = 128;

// Maximum size in bytes of a .nscad document accepted by load/deserialize.
inline constexpr std::uint64_t MAX_DOCUMENT_BYTES = 256ull * 1024ull * 1024ull;

// Maximum number of JSON values (scalars + containers) in one document.
// Measured: 50k entities = 650k values; 4M allows ~300k entities and caps
// parser memory near 500 MB.
inline constexpr std::size_t MAX_JSON_VALUES = std::size_t{4} * 1024u * 1024u;

// Largest valid entity id: 2^53 - 1. A .nscad file
// stores ids as JSON numbers, which the reader (and every JavaScript
// consumer of the wasm build) holds as doubles; a double holds every integer
// up to 2^53 exactly, so every id up to 2^53 - 1 survives save and load
// unchanged (it is also Number.MAX_SAFE_INTEGER). The id counter may reach
// MAX_ENTITY_ID + 1 (2^53, also exact): the id space is then exhausted and
// the next automatic add fails with InvalidEntityId (no wrap to 0).
inline constexpr std::uint64_t MAX_ENTITY_ID = (std::uint64_t{1} << 53) - 1;

// Opaque field records. The byte cap is an upper bound on a later
// extended-data payload, not a count of heap bytes.
inline constexpr std::size_t MAX_SEMANTIC_KEY_BYTES = 64;
inline constexpr std::size_t MAX_SEMANTIC_TEXT_BYTES = 4096;
inline constexpr std::size_t MAX_SEMANTIC_LIST_ITEMS = 256;
inline constexpr std::size_t MAX_SEMANTIC_FIELDS = 64;
inline constexpr std::size_t MAX_SEMANTIC_BYTES = 8192;

// Converts a stream size to size_t. Returns false (out untouched) if size is
// negative (tellg failure), larger than max_bytes, or not representable in size_t.
[[nodiscard]] inline bool checked_stream_size(long long size, std::uint64_t max_bytes, std::size_t& out) noexcept {
    if (size < 0) return false;
    const auto u = static_cast<std::uint64_t>(size);
    if (u > max_bytes) return false;
    if (u > static_cast<std::uint64_t>(SIZE_MAX)) return false;
    out = static_cast<std::size_t>(u);
    return true;
}

} // namespace nscad::kernel::policy

#endif // NSCAD_POLICY_HPP
