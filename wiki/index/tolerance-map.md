---
type: index
title: "3-Layer Tolerance and Numeric Policy Map"
description: "Map of precision.hpp, checked_cast.hpp, limits.hpp and domain constants, internal/tolerance.hpp and arc_angle.hpp scaled helpers, and local numeric thresholds."
resource: "nscad/include/nscad/precision.hpp"
tags: [index, tolerance, policy, math]
authored_by: "build_index.py"
created: "2026-12-30"
updated: "2026-12-30"
source_commit: "002b303"
human_approved: false
---

# 3-Layer Tolerance and Numeric Policy Map

Parent: [Main Index](../../index.md) | Concept: [tolerance-policy](../concepts/tolerance-policy.md) | Module: [mod-policy](../sources/mod-policy.md)

## Layer 1 - Central Policy (`precision.hpp`, `checked_cast.hpp`, `limits.hpp`) & Domain Constants

| Constant | Type | Value | Defined At | Usage | Description |
|---|---|---|---|---|---|
| `policy::MAX_COORDINATE` | `double` | `1e8` | `nscad/include/nscad/precision.hpp:26` | 21 | Coordinate envelope, inclusive (metres). A finite coordinate is in range when \|x\| <= MAX_COORDINATE and \|y\| <= MAX_COORDINATE. The next representable value past either side is CoordinateOutOfRange.... |
| `policy::GEOMETRIC_EPS` | `double` | `1e-6` | `nscad/include/nscad/precision.hpp:31` | 159 | Spatial and geometric tolerances: Physical CAD linear coincidence floor (metres): 1 micrometer (1e-6 m), safely above double-precision noise across [-MAX_COORDINATE, MAX_COORDINATE]. |
| `policy::ANGLE_EPS` | `double` | `1e-9` | `nscad/include/nscad/precision.hpp:33` | 10 | Angular resolution floor (radians): ~5.73e-8 deg (~0.000000057 deg). |
| `policy::ANGLE_ABS` | `double` | `GEOMETRIC_EPS / MAX_COORDINATE` | `nscad/include/nscad/precision.hpp:37` | 4 | Lower bound on arc angular tolerance (radians): GEOMETRIC_EPS over the largest radius the envelope holds (MAX_COORDINATE), so DIST / r never goes below it for an arc inside the envelope (1e-14 rad ... |
| `policy::PARALLEL_REL_TOL` | `double` | `1e-7` | `nscad/include/nscad/precision.hpp:42` | 8 | Relative parallelism tolerance (dimensionless): \|det\| <= tol * \|d1\| * \|d2\|. Calibrated for the coordinate envelope (\|coord\| <= MAX_COORDINATE) with >= 1 m edges: stays safely above floating-point n... |
| `policy::REL_TOL` | `double` | `1e-7` | `nscad/include/nscad/precision.hpp:46` | 5 | General dimensionless relative tolerance for non-parallelism scale-invariant comparisons (e.g. isotropic singular-value equality in BlockMath, notch-tie snap band in PolygonOffset). |
| `policy::SCALE_EPS` | `double` | `1e-6` | `nscad/include/nscad/precision.hpp:50` | 4 | Minimum non-zero insert scale factor magnitude (dimensionless, closed lower bound: \|scale.x\| <= SCALE_EPS or \|scale.y\| <= SCALE_EPS is rejected by DatabaseValidation). |
| `policy::CLEARANCE_SLACK` | `double` | `1e-9` | `nscad/include/nscad/precision.hpp:54` | 3 | Drawing-scale rounding allowance (metres, 1 nm) for offset clearance checks and shifted-line matching; detail::clearance_slack scales it up by 64 ULPs at large coordinates. |
| `policy::MIN_LEN_SQ` | `double` | `GEOMETRIC_EPS * GEOMETRIC_EPS` | `nscad/include/nscad/precision.hpp:57` | 20 | Squared linear degeneracy floor (m^2): collapsed edge squared length and degenerate polygon area floor, derived directly from GEOMETRIC_EPS. |
| `policy::DET_EPS` | `double` | `1e-12` | `nscad/include/nscad/precision.hpp:63` | 3 | Dimensionless factor for Transform2D::is_invertible. The linear part is singular when abs(det) is not strictly greater than DET_EPS * scale * scale, where scale is the largest absolute value of m00... |
| `policy::DENOM_EPS` | `double` | `1e-15` | `nscad/include/nscad/precision.hpp:66` | 4 | Pure divide-by-zero denominator floor (metres) for half-plane clipping (PolygonSlice): keeps t = dc / (dc - dn) finite when dc and dn coincide. |
| `policy::UNDERFLOW_EPS` | `double` | `1e-300` | `nscad/include/nscad/precision.hpp:70` | 3 | Subnormal underflow guard (dimensionless) for numerical algorithms (e.g. off-diagonal e12 threshold in BlockMath eigendecomposition to select an axis eigenvector before dividing by vector length). |
| `policy::TESSELLATION_CHORD_ERROR` | `double` | `0.01` | `nscad/include/nscad/precision.hpp:76` | 4 | Default largest sagitta distance (metres) between a tessellated arc and its chords, for callers that do not pass an explicit chord error. Geometry::tessellate_bulge clamps its step count to [2, 256... |
| `policy::MAX_SAFE_INTEGRAL` | `double` | `9007199254740992.0` | `nscad/include/nscad/checked_cast.hpp:26` | 10 | Largest magnitude that a double can represent as an integer exactly (2^53). Beyond this, doubles can no longer represent consecutive integers, so an integral conversion would silently lose informat... |
| `policy::MAX_SIZE_FROM_DOUBLE` | `double` | `(static_cast<double>(SIZE_MAX) < MAX_SAFE_INTEGRAL) ? static_cast<double>(SIZE_MAX) : MAX_SAFE_INTEGRAL` | `nscad/include/nscad/checked_cast.hpp:57` | 5 | Largest double that is converted to std::size_t: the smaller of MAX_SAFE_INTEGRAL and SIZE_MAX. On a 64-bit target this is 2^53 (static_cast<double>(SIZE_MAX) rounds up to 2^64, the minimum still p... |
| `policy::MAX_HATCH_SCANLINES_PER_PATTERN_LINE` | `std::int64_t` | `10000` | `nscad/include/nscad/limits.hpp:19` | 3 | Maximum number of scanlines generated for a single hatch pattern line. This is the denial-of-service guard for minute pattern scales (a hatch pattern with a very small spacing would otherwise ask f... |
| `policy::MAX_HATCH_SEGMENTS` | `std::size_t` | `1000000` | `nscad/include/nscad/limits.hpp:31` | 2 | Whole-hatch output and work caps. The per-pattern-line scanline cap above does not bound the total: every scanline tests every boundary edge and emits one segment per inside interval, so a comb sha... |
| `policy::MAX_HATCH_EDGE_TESTS` | `std::size_t` | `100000000` | `nscad/include/nscad/limits.hpp:32` | 2 |  |
| `policy::MAX_SNAP_PAIR_TESTS` | `std::size_t` | `1000000` | `nscad/include/nscad/limits.hpp:44` | 2 | Intersection snap work cap. SnapEngine::snap tests each unordered pair of candidates whose conservative box contains the cursor. That is C(n_near, 2) tests, about 5-12 ns each (1000 crossing lines ... |
| `policy::MAX_UNDO_BYTES` | `std::size_t` | `std::size_t{256} * 1024u * 1024u` | `nscad/include/nscad/limits.hpp:52` | 2 | Undo/redo history byte budget (estimated journal size, see estimate_bytes(CadTransaction)). The 100 step depth alone did not bound memory: one step that removes 1M entities kept ~2 GB. The oldest s... |
| `policy::MAX_ENTITIES` | `std::size_t` | `1000000` | `nscad/include/nscad/limits.hpp:61` | 3 | Maximum number of entities in one document. Without it an array copy or explode could grow the entity table until the process runs out of memory. Adds beyond the limit are refused with KernelError:... |
| `policy::MAX_CONSTRAINTS` | `std::size_t` | `MAX_ENTITIES` | `nscad/include/nscad/limits.hpp:64` | 3 | add_constraint refuses a constraint beyond it (InvalidConstraint), so save never writes a table load refuses. |
| `policy::MAX_SIMPLE_CHECK_VERTICES` | `std::size_t` | `4096` | `nscad/include/nscad/limits.hpp:76` | 2 | Most vertices in one hatch boundary loop (outer loop or hole). Every loop is checked to be simple on add, edit, undo and load, and Polygon2D::is_simple_ignoring_zero_length_edges compares every pai... |
| `policy::MAX_JSON_DEPTH` | `std::size_t` | `128` | `nscad/include/nscad/limits.hpp:83` | 3 | Maximum nesting depth of objects/arrays accepted by the JSON reader. Real .nscad files nest a few levels; this stays far below the wasm stack limit. Exceeding it stops parsing and reports Persisten... |
| `policy::MAX_DOCUMENT_BYTES` | `std::uint64_t` | `256ull * 1024ull * 1024ull` | `nscad/include/nscad/limits.hpp:88` | 4 | Maximum size in bytes of a .nscad document accepted by load/deserialize/save. Exceeding it fails closed with PersistenceError::DocumentTooLarge (leaving the open document or existing target file un... |
| `policy::MAX_JSON_VALUES` | `std::size_t` | `std::size_t{4} * 1024u * 1024u` | `nscad/include/nscad/limits.hpp:95` | 3 | Maximum number of JSON values (scalars + containers) in one document. Measured: 50k entities = 650k values; 4M allows ~300k entities and caps parser memory near 500 MB. Exceeding it fails closed wi... |
| `policy::MAX_ENTITY_ID` | `std::uint64_t` | `(std::uint64_t{1} << 53) - 1` | `nscad/include/nscad/limits.hpp:104` | 16 | Largest valid entity id: 2^53 - 1. A .nscad file stores ids as JSON numbers, which the reader (and every JavaScript consumer of the wasm build) holds as doubles; a double holds every integer up to ... |
| `policy::MAX_SEMANTIC_KEY_BYTES` | `std::size_t` | `64` | `nscad/include/nscad/limits.hpp:110` | 2 | Opaque semantic field payload caps. The byte cap is an upper bound on a later extended-data payload, not a count of heap bytes. Exceeding any of these caps is refused with KernelError::InvalidSeman... |
| `policy::MAX_SEMANTIC_TEXT_BYTES` | `std::size_t` | `4096` | `nscad/include/nscad/limits.hpp:111` | 2 |  |
| `policy::MAX_SEMANTIC_LIST_ITEMS` | `std::size_t` | `256` | `nscad/include/nscad/limits.hpp:112` | 3 |  |
| `policy::MAX_SEMANTIC_FIELDS` | `std::size_t` | `64` | `nscad/include/nscad/limits.hpp:113` | 3 |  |
| `policy::MAX_SEMANTIC_BYTES` | `std::size_t` | `8192` | `nscad/include/nscad/limits.hpp:114` | 9 |  |
| `policy::MAX_EXPLODE_DEPTH` | `std::size_t` | `64` | `nscad/include/nscad/limits.hpp:128` | 2 | Resolve safety rails. Single resolve-depth contract: the bounds/visit walker and the explode walker share one nesting cap, so one graph resolves identically through every API (the AABB never misses... |
| `policy::MAX_RESOLVE_DEPTH` | `std::size_t` | `64` | `nscad/include/nscad/limits.hpp:129` | 3 |  |
| `policy::DEFAULT_RESOLVE_BUDGET` | `std::size_t` | `1'000'000` | `nscad/include/nscad/limits.hpp:130` | 3 |  |
| `MText::TEXT_WIDTH_FACTOR` | `double` | `0.6` | `nscad/include/nscad/mtext.hpp:17` | 6 | Monospace glyph width estimate (per height, per byte). |
| `SpatialIndex::AREA_EPS` | `double` | `1e-5` | `nscad/include/nscad/spatial_index.hpp:21` | 3 | R-tree bounding-box enlargement tie-breaker tolerance (m^2). |
| `nscad::kernel::MAX_DIM_PRECISION` | `std::uint8_t` | `6` | `nscad/include/nscad/dimensions.hpp:17` | 4 | Most decimals a dimension text may show. A 7th decimal is a 0.1 um digit, below the 1 um resolution (GEOMETRIC_EPS) under which the kernel calls two points the same, so it is not a digit of the geo... |
| `nscad::kernel::INV_SQRT_2` | `double` | `0.70710678118654752440` | `nscad/include/nscad/dimensions.hpp:20` | 4 | 1/sqrt(2): oblique dimension tick direction. |
| `nscad::kernel::DIM_CHAIN_MERGE_DIST` | `double` | `1e-3` | `nscad/include/nscad/dimensions.hpp:25` | 2 | Stacked tiers: chain points this close (metres, along the line) are one vertex. A distance, not a fraction of the segment: 0.01 of a 10 m segment merged two gaps 9 cm apart (D8). |

## Layer 2 - Scale-Sensitive Tolerance Helpers (`src/internal/tolerance.hpp`, `src/internal/arc_angle.hpp`)

| Helper Function | Call Count | Sample Call Sites |
|---|---|---|
| `detail::param_inside` | 1 | `nscad/src/edit/EditTrim.cpp:907` |
| `detail::param_before_start` | 3 | `nscad/src/edit/EditTrim.cpp:983`, `nscad/src/geometry/Geometry.cpp:263`, `nscad/src/geometry/Geometry.cpp:264` |
| `detail::param_after_end` | 3 | `nscad/src/edit/EditTrim.cpp:984`, `nscad/src/geometry/Geometry.cpp:263`, `nscad/src/geometry/Geometry.cpp:264` |
| `detail::param_on_segment` | 8 | `nscad/src/edit/EditTrim.cpp:123`, `nscad/src/edit/EditTrim.cpp:229`, `nscad/src/edit/EditTrim.cpp:464`, `nscad/src/geometry/Geometry.cpp:200` *(+4)* |
| `detail::same_param` | 3 | `nscad/src/edit/EditTrim.cpp:308`, `nscad/src/edit/EditTrim.cpp:533`, `nscad/src/edit/EditTrim.cpp:737` |
| `detail::arc_angle_tol` | 3 | `nscad/src/edit/EditTrim.cpp:141`, `nscad/src/edit/EditTrim.cpp:167`, `nscad/src/edit/EditTrim.cpp:866` |
| `detail::length_reaches` | 6 | `nscad/src/edit/EditFillet.cpp:58`, `nscad/src/edit/EditFillet.cpp:58`, `nscad/src/geometry/Geometry.cpp:837`, `nscad/src/geometry/Geometry.cpp:877` *(+2)* |
| `detail::clearance_slack` | 4 | `nscad/src/edit/EditOffset.cpp:96`, `nscad/src/polygon/OffsetRings.cpp:79`, `nscad/src/polygon/PolygonOffset.cpp:128`, `nscad/src/polygon/PolygonOffset.cpp:365` |
| `detail::is_degenerate_length_sq` | 18 | `nscad/src/constraint/Constraint.cpp:129`, `nscad/src/constraint/Constraint.cpp:145`, `nscad/src/constraint/Constraint.cpp:354`, `nscad/src/constraint/Constraint.cpp:368` *(+14)* |
| `detail::segment_parallel_tol` | 3 | `nscad/src/edit/EditTrim.cpp:116`, `nscad/src/geometry/Geometry.cpp:184`, `nscad/src/snap/SnapEngine.cpp:144` |
| `detail::angle_on_arc` | 11 | `nscad/src/edit/EditTrim.cpp:260`, `nscad/src/geometry/Geometry.cpp:934`, `nscad/src/geometry/Geometry.cpp:940`, `nscad/src/snap/SnapEngine.cpp:553` *(+7)* |

## Layer 3 - Local Numeric Thresholds & Error Bounds Outside Policy Headers

- `nscad/src/boolean/PolygonBoolean.cpp:650` ([boolean](../sources/mod-boolean.md)): `if (detail::exact::exact_range_ok(a1) && detail::exact::exact_range_ok(a2) &&`
- `nscad/src/boolean/PolygonBoolean.cpp:651` ([boolean](../sources/mod-boolean.md)): `detail::exact::exact_range_ok(b1) && detail::exact::exact_range_ok(b2)) {`
- `nscad/src/geometry/Geometry.cpp:316` ([geometry](../sources/mod-geometry.md)): `if (ax > 1048576.0) {`
- `nscad/src/internal/angle_reduce.hpp:34` ([internal](../sources/mod-internal.md)): `if (!(std::abs(a) > 1048576.0)) {`
- `nscad/src/internal/exact_orient.hpp:59` ([internal](../sources/mod-internal.md)): `[[nodiscard]] inline bool exact_range_ok(const Point2D& p) noexcept {`
- `nscad/src/internal/exact_orient.hpp:72` ([internal](../sources/mod-internal.md)): `assert(exact_range_ok(a) && exact_range_ok(b) && exact_range_ok(c));`
- `nscad/src/internal/exact_orient.hpp:73` ([internal](../sources/mod-internal.md)): `const double eps = std::numeric_limits<double>::epsilon() / 2.0;`
- `nscad/src/internal/loop_width.hpp:60` ([internal](../sources/mod-internal.md)): `return std::ldexp(std::numeric_limits<double>::epsilon(), std::ilogb(max_abs));`
- `nscad/src/polygon/OffsetRingsCheck.cpp:49` ([polygon](../sources/mod-polygon.md)): `constexpr double kUnit = std::numeric_limits<double>::epsilon() / 2.0;`
- `nscad/src/polygon/OffsetRingsCheck.cpp:50` ([polygon](../sources/mod-polygon.md)): `constexpr double kSlack = 16.0 * kUnit;`
- `nscad/src/polygon/OffsetRingsCheck.cpp:53` ([polygon](../sources/mod-polygon.md)): `return std::sqrt(x * x + y * y) * (1.0 - kSlack);`
- `nscad/src/polygon/OffsetRingsCheck.cpp:72` ([polygon](../sources/mod-polygon.md)): `const double dot_a_err = kSlack * (std::abs(ux * wx) + std::abs(uy * wy)) + floor_abs;`
- `nscad/src/polygon/OffsetRingsCheck.cpp:77` ([polygon](../sources/mod-polygon.md)): `const double dot_b_err = kSlack * (std::abs(ux * vx) + std::abs(uy * vy)) + floor_abs;`
- `nscad/src/polygon/OffsetRingsCheck.cpp:82` ([polygon](../sources/mod-polygon.md)): `const double cross_err = kSlack * (std::abs(ux * wy) + std::abs(uy * wx)) + floor_abs;`
- `nscad/src/polygon/OffsetRingsCheck.cpp:87` ([polygon](../sources/mod-polygon.md)): `return num / len * (1.0 - kSlack);`
- `nscad/src/polygon/OffsetRingsCheck.cpp:108` ([polygon](../sources/mod-polygon.md)): `return std::max(gx, gy) * (1.0 - kSlack);`
- `nscad/src/polygon/OffsetRingsCheck.cpp:342` ([polygon](../sources/mod-polygon.md)): `if (!exact::exact_range_ok(p)) {`
- `nscad/src/polygon/OffsetRingsCheck.cpp:348` ([polygon](../sources/mod-polygon.md)): `if (!exact::exact_range_ok(p)) {`
- `nscad/src/polygon/PolygonOffset.cpp:917` ([polygon](../sources/mod-polygon.md)): `const double wide = snap + 16.0 * std::numeric_limits<double>::epsilon() *`

## All References by Constant

### `policy::MAX_COORDINATE` (`1e8`) - 21 references

- `nscad/include/nscad/precision.hpp:26` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `inline constexpr double MAX_COORDINATE           = 1e8;`
- `nscad/include/nscad/precision.hpp:37` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `inline constexpr double ANGLE_ABS                = GEOMETRIC_EPS / MAX_COORDINATE;`
- `nscad/include/nscad/precision.hpp:79` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `static_assert(MAX_COORDINATE > 0.0, "MAX_COORDINATE must be positive");`
- `nscad/include/nscad/precision.hpp:80` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `static_assert(GEOMETRIC_EPS > MAX_COORDINATE * std::numeric_limits<double>::epsilon(),`
- `nscad/include/nscad/precision.hpp:82` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `static_assert(GEOMETRIC_EPS < MAX_COORDINATE,`
- `nscad/src/database/DatabaseValidation.cpp:41` ([database](../sources/mod-database.md)): `if (std::abs(p.x) > policy::MAX_COORDINATE || std::abs(p.y) > policy::MAX_COORDINATE) {`
- `nscad/src/database/DatabaseValidation.cpp:52` ([database](../sources/mod-database.md)): `if (r > policy::MAX_COORDINATE) {`
- `nscad/src/database/DatabaseValidation.cpp:599` ([database](../sources/mod-database.md)): `if (!(entity.text_height() >= 0.0 && entity.text_height() <= policy::MAX_COORDINATE)) {`
- `nscad/src/database/DatabaseValidation.cpp:614` ([database](../sources/mod-database.md)): `std::abs(entity.major_axis().x) > policy::MAX_COORDINATE || std::abs(entity.major_axis().y) > policy::MAX_COORDINATE ||`
- `nscad/src/dimension/Dimension.cpp:39` ([dimension](../sources/mod-dimension.md)): `return std::abs(p.x) <= policy::MAX_COORDINATE && std::abs(p.y) <= policy::MAX_COORDINATE;`
- `nscad/src/dimension/Dimension.cpp:64` ([dimension](../sources/mod-dimension.md)): `const auto length_ok = [](double v) noexcept { return v >= 0.0 && v <= policy::MAX_COORDINATE; };`
- `nscad/src/edit/Grip.cpp:283` ([edit](../sources/mod-edit.md)): `std::abs(new_pos.x) > policy::MAX_COORDINATE || std::abs(new_pos.y) > policy::MAX_COORDINATE) {`
- `nscad/src/internal/exact_orient.hpp:63` ([internal](../sources/mod-internal.md)): `return std::isfinite(v) && a <= policy::MAX_COORDINATE && (std::fpclassify(v) == FP_ZERO || a >= tiny);`
- `nscad/src/polygon/PolygonOffset.cpp:918` ([polygon](../sources/mod-polygon.md)): `policy::MAX_COORDINATE;`
- `nscad/src/polygon/PolygonValidate.cpp:203` ([polygon](../sources/mod-polygon.md)): `if (std::abs(v.x) > policy::MAX_COORDINATE || std::abs(v.y) > policy::MAX_COORDINATE) {`
- `nscad/src/selection/Selection.cpp:180` ([selection](../sources/mod-selection.md)): `std::abs(shifted.x) <= policy::MAX_COORDINATE &&`
- `nscad/src/selection/Selection.cpp:181` ([selection](../sources/mod-selection.md)): `std::abs(shifted.y) <= policy::MAX_COORDINATE;`
- `nscad/src/selection/Selection.cpp:309` ([selection](../sources/mod-selection.md)): `std::abs(p.x) <= policy::MAX_COORDINATE &&`
- `nscad/src/selection/Selection.cpp:310` ([selection](../sources/mod-selection.md)): `std::abs(p.y) <= policy::MAX_COORDINATE;`
- `nscad/src/selection/Selection.cpp:328` ([selection](../sources/mod-selection.md)): `std::abs(ent.major_axis().x) <= policy::MAX_COORDINATE &&`
- `nscad/src/selection/Selection.cpp:329` ([selection](../sources/mod-selection.md)): `std::abs(ent.major_axis().y) <= policy::MAX_COORDINATE;`

### `policy::GEOMETRIC_EPS` (`1e-6`) - 159 references

- `nscad/include/nscad/geometry.hpp:336` ([geometry](../sources/mod-geometry.md)): `[[nodiscard]] bool nearly_equals(const Point2D& rhs, double tolerance = policy::GEOMETRIC_EPS) const noexcept;`
- `nscad/include/nscad/precision.hpp:31` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `inline constexpr double GEOMETRIC_EPS            = 1e-6;`
- `nscad/include/nscad/precision.hpp:37` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `inline constexpr double ANGLE_ABS                = GEOMETRIC_EPS / MAX_COORDINATE;`
- `nscad/include/nscad/precision.hpp:57` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `inline constexpr double MIN_LEN_SQ               = GEOMETRIC_EPS * GEOMETRIC_EPS;`
- `nscad/include/nscad/precision.hpp:80` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `static_assert(GEOMETRIC_EPS > MAX_COORDINATE * std::numeric_limits<double>::epsilon(),`
- `nscad/include/nscad/precision.hpp:82` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `static_assert(GEOMETRIC_EPS < MAX_COORDINATE,`
- `nscad/include/nscad/precision.hpp:84` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `static_assert(DENOM_EPS > 0.0 && DENOM_EPS < GEOMETRIC_EPS,`
- `nscad/include/nscad/precision.hpp:86` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `static_assert(CLEARANCE_SLACK > 0.0 && CLEARANCE_SLACK < GEOMETRIC_EPS,`
- `nscad/include/nscad/precision.hpp:88` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `static_assert(TESSELLATION_CHORD_ERROR > GEOMETRIC_EPS,`
- `nscad/include/nscad/precision.hpp:111` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `[[nodiscard]] inline bool nearly_equal(double a, double b, double eps = GEOMETRIC_EPS) noexcept {`
- `nscad/include/nscad/precision.hpp:123` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `[[nodiscard]] inline bool is_zero(double a, double eps = GEOMETRIC_EPS) noexcept {`
- `nscad/include/nscad/region.hpp:44` ([polygon](../sources/mod-polygon.md)): `double tol = policy::GEOMETRIC_EPS) noexcept;`
- `nscad/include/nscad/transform2d.hpp:153` ([geometry](../sources/mod-geometry.md)): `[[nodiscard]] bool is_identity(double eps = policy::GEOMETRIC_EPS) const noexcept;`
- `nscad/include/nscad/transform2d.hpp:188` ([geometry](../sources/mod-geometry.md)): `[[nodiscard]] bool nearly_equals(const Transform2D& rhs, double eps = policy::GEOMETRIC_EPS) const noexcept;`
- `nscad/src/boolean/PolygonBoolean.cpp:316` ([boolean](../sources/mod-boolean.md)): `for (auto it = reps_by_x.lower_bound(p.x - policy::GEOMETRIC_EPS);`
- `nscad/src/boolean/PolygonBoolean.cpp:317` ([boolean](../sources/mod-boolean.md)): `it != reps_by_x.end() && !(it->first > p.x + policy::GEOMETRIC_EPS); ++it) {`
- `nscad/src/boolean/PolygonBoolean.cpp:607` ([boolean](../sources/mod-boolean.md)): `const double lo = std::min(a.x, b.x) - policy::GEOMETRIC_EPS;`
- `nscad/src/boolean/PolygonBoolean.cpp:608` ([boolean](../sources/mod-boolean.md)): `const double hi = std::max(a.x, b.x) + policy::GEOMETRIC_EPS;`
- `nscad/src/boolean/PolygonBoolean.cpp:609` ([boolean](../sources/mod-boolean.md)): `const double ylo = std::min(a.y, b.y) - policy::GEOMETRIC_EPS;`
- `nscad/src/boolean/PolygonBoolean.cpp:610` ([boolean](../sources/mod-boolean.md)): `const double yhi = std::max(a.y, b.y) + policy::GEOMETRIC_EPS;`
- `nscad/src/boolean/PolygonBoolean.cpp:716` ([boolean](../sources/mod-boolean.md)): `auto it = std::lower_bound(vertex_xs.begin(), vertex_xs.end(), p.x - policy::GEOMETRIC_EPS);`
- `nscad/src/boolean/PolygonBoolean.cpp:717` ([boolean](../sources/mod-boolean.md)): `for (; it != vertex_xs.end() && !(*it > p.x + policy::GEOMETRIC_EPS); ++it) {`
- `nscad/src/boolean/PolygonBoolean.cpp:1465` ([boolean](../sources/mod-boolean.md)): `if (!last->nearly_equals(loop[i], policy::GEOMETRIC_EPS)) {`
- `nscad/src/boolean/PolygonBoolean.cpp:1470` ([boolean](../sources/mod-boolean.md)): `if (count > 1 && loop.front().nearly_equals(*last, policy::GEOMETRIC_EPS)) {`
- `nscad/src/boolean/PolygonBoolean.cpp:1553` ([boolean](../sources/mod-boolean.md)): `const double cut = 2.0 * policy::GEOMETRIC_EPS + detail::placement_ulp(pts);`
- `nscad/src/boolean/PolygonBoolean.cpp:1728` ([boolean](../sources/mod-boolean.md)): `const double cut = policy::GEOMETRIC_EPS + detail::placement_ulp(loop);`
- `nscad/src/constraint/Constraint.cpp:134` ([constraint](../sources/mod-constraint.md)): `if (len_b <= policy::GEOMETRIC_EPS) {`
- `nscad/src/constraint/Constraint.cpp:150` ([constraint](../sources/mod-constraint.md)): `if (len_b <= policy::GEOMETRIC_EPS) {`
- `nscad/src/constraint/Constraint.cpp:361` ([constraint](../sources/mod-constraint.md)): `if (len_b <= policy::GEOMETRIC_EPS) len_b = 1.0;`
- `nscad/src/constraint/Constraint.cpp:374` ([constraint](../sources/mod-constraint.md)): `if (len_b <= policy::GEOMETRIC_EPS) len_b = 1.0;`
- `nscad/src/constraint/Constraint.cpp:405` ([constraint](../sources/mod-constraint.md)): `if (len_b <= policy::GEOMETRIC_EPS) len_b = 1.0;`
- `nscad/src/constraint/Constraint.cpp:418` ([constraint](../sources/mod-constraint.md)): `if (len_b <= policy::GEOMETRIC_EPS) len_b = 1.0;`
- `nscad/src/database/DatabaseValidation.cpp:210` ([database](../sources/mod-database.md)): `if (v.nearly_equals(a, policy::GEOMETRIC_EPS)) {`
- `nscad/src/database/DatabaseValidation.cpp:215` ([database](../sources/mod-database.md)): `} else if (!v.nearly_equals(*b, policy::GEOMETRIC_EPS)) {`
- `nscad/src/database/DatabaseValidation.cpp:512` ([database](../sources/mod-database.md)): `if (entity.start_pt().nearly_equals(entity.end_pt(), policy::GEOMETRIC_EPS)) {`
- `nscad/src/database/DatabaseValidation.cpp:668` ([database](../sources/mod-database.md)): `if (entity.points()[i].distance_to(entity.points()[i + 1]) > policy::GEOMETRIC_EPS) span = true;`
- `nscad/src/dimension/Dimension.cpp:227` ([dimension](../sources/mod-dimension.md)): `if (radius <= policy::GEOMETRIC_EPS) {`
- `nscad/src/dimension/Dimension.cpp:274` ([dimension](../sources/mod-dimension.md)): `if (diam <= policy::GEOMETRIC_EPS) {`
- `nscad/src/dimension/Dimension.cpp:324` ([dimension](../sources/mod-dimension.md)): `if (len1 <= policy::GEOMETRIC_EPS || len2 <= policy::GEOMETRIC_EPS || offset_radius <= policy::GEOMETRIC_EPS) {`
- `nscad/src/dimension/Dimension.cpp:746` ([dimension](../sources/mod-dimension.md)): `if (dist > policy::GEOMETRIC_EPS) {`
- `nscad/src/dimension/Dimension.cpp:858` ([dimension](../sources/mod-dimension.md)): `g.dim_line_start.distance_to(g.dim_line_end) > policy::GEOMETRIC_EPS ||`
- `nscad/src/dimension/Dimension.cpp:859` ([dimension](../sources/mod-dimension.md)): `g.ext1_start.distance_to(g.ext1_end) > policy::GEOMETRIC_EPS;`
- `nscad/src/dimension/Dimension.cpp:894` ([dimension](../sources/mod-dimension.md)): `if (span <= policy::GEOMETRIC_EPS || half * 2.0 >= span) {`
- `nscad/src/dimension/Dimension.cpp:915` ([dimension](../sources/mod-dimension.md)): `if (to - from <= policy::GEOMETRIC_EPS) return;`
- `nscad/src/dimension/Dimension.cpp:927` ([dimension](../sources/mod-dimension.md)): `if (g.ext1_start.distance_to(g.ext1_end) > policy::GEOMETRIC_EPS) {`
- `nscad/src/dimension/Dimension.cpp:935` ([dimension](../sources/mod-dimension.md)): `if (g.ext2_start.distance_to(g.ext2_end) > policy::GEOMETRIC_EPS) {`
- `nscad/src/dimension/Dimension.cpp:943` ([dimension](../sources/mod-dimension.md)): `if (g.tick1_start.distance_to(g.tick1_end) > policy::GEOMETRIC_EPS) {`
- `nscad/src/dimension/Dimension.cpp:951` ([dimension](../sources/mod-dimension.md)): `if (g.tick2_start.distance_to(g.tick2_end) > policy::GEOMETRIC_EPS) {`
- `nscad/src/edit/EditOffset.cpp:44` ([edit](../sources/mod-edit.md)): `if (len <= policy::GEOMETRIC_EPS) return {0.0, 0.0};`
- `nscad/src/edit/EditOffset.cpp:169` ([edit](../sources/mod-edit.md)): `const bool over = convex && std::abs(distance) > policy::GEOMETRIC_EPS &&`
- `nscad/src/edit/EditTrim.cpp:397` ([edit](../sources/mod-edit.md)): `return s > policy::GEOMETRIC_EPS;`
- `nscad/src/edit/EditTrim.cpp:415` ([edit](../sources/mod-edit.md)): `if (h.t <= policy::GEOMETRIC_EPS ||`
- `nscad/src/edit/EditTrim.cpp:416` ([edit](../sources/mod-edit.md)): `(chain.closed && chain.total - h.t <= policy::GEOMETRIC_EPS)) {`
- `nscad/src/edit/EditTrim.cpp:421` ([edit](../sources/mod-edit.md)): `if (!chain.closed && chain.total - h.t <= policy::GEOMETRIC_EPS) {`
- `nscad/src/edit/EditTrim.cpp:427` ([edit](../sources/mod-edit.md)): `if (std::abs(h.t - e.s0) <= policy::GEOMETRIC_EPS) {`
- `nscad/src/edit/EditTrim.cpp:432` ([edit](../sources/mod-edit.md)): `if (std::abs(h.t - e.s1) <= policy::GEOMETRIC_EPS) {`
- `nscad/src/edit/EditTrim.cpp:443` ([edit](../sources/mod-edit.md)): `return std::abs(p.t - q.t) <= policy::GEOMETRIC_EPS;`
- `nscad/src/edit/EditTrim.cpp:446` ([edit](../sources/mod-edit.md)): `hits.front().t + total - hits.back().t <= policy::GEOMETRIC_EPS) {`
- `nscad/src/edit/EditTrim.cpp:451` ([edit](../sources/mod-edit.md)): `return h.t <= policy::GEOMETRIC_EPS || total - h.t <= policy::GEOMETRIC_EPS;`
- `nscad/src/edit/EditTrim.cpp:461` ([edit](../sources/mod-edit.md)): `if (!(elen > policy::GEOMETRIC_EPS)) continue;`
- `nscad/src/edit/EditTrim.cpp:492` ([edit](../sources/mod-edit.md)): `if (gap * scale <= policy::GEOMETRIC_EPS) return true;`
- `nscad/src/edit/EditTrim.cpp:507` ([edit](../sources/mod-edit.md)): `if (before > policy::GEOMETRIC_EPS) {`
- `nscad/src/edit/EditTrim.cpp:509` ([edit](../sources/mod-edit.md)): `} else if (after > policy::GEOMETRIC_EPS) {`
- `nscad/src/edit/EditTrim.cpp:536` ([edit](../sources/mod-edit.md)): `if (removed * unit <= policy::GEOMETRIC_EPS) return false;`
- `nscad/src/edit/EditTrim.cpp:537` ([edit](../sources/mod-edit.md)): `if ((total - removed) * unit <= policy::GEOMETRIC_EPS) return false;`
- `nscad/src/edit/EditTrim.cpp:593` ([edit](../sources/mod-edit.md)): `if (s_hi - s_lo <= policy::GEOMETRIC_EPS) return local;`
- `nscad/src/edit/EditTrim.cpp:596` ([edit](../sources/mod-edit.md)): `if (e.s1 - s_lo <= policy::GEOMETRIC_EPS) continue;`
- `nscad/src/edit/EditTrim.cpp:597` ([edit](../sources/mod-edit.md)): `if (s_hi - e.s1 <= policy::GEOMETRIC_EPS) break;`
- `nscad/src/edit/EditTrim.cpp:600` ([edit](../sources/mod-edit.md)): `if (local.back().s + policy::GEOMETRIC_EPS < s_hi) local.push_back(Sample{s_hi, p_hi});`
- `nscad/src/edit/EditTrim.cpp:609` ([edit](../sources/mod-edit.md)): `if (tail.back().p.distance_to(head.front().p) <= policy::GEOMETRIC_EPS) i = 1;`
- `nscad/src/edit/EditTrim.cpp:633` ([edit](../sources/mod-edit.md)): `if (f0 * elen <= policy::GEOMETRIC_EPS && (1.0 - f1) * elen <= policy::GEOMETRIC_EPS) {`
- `nscad/src/edit/EditTrim.cpp:651` ([edit](../sources/mod-edit.md)): `if (s1 + policy::GEOMETRIC_EPS < s0) s0 = 0.0;`
- `nscad/src/edit/EditTrim.cpp:700` ([edit](../sources/mod-edit.md)): `if (s1 - s0 <= policy::GEOMETRIC_EPS) return out;`
- `nscad/src/edit/EditTrim.cpp:701` ([edit](../sources/mod-edit.md)): `const bool keep_left = s0 > policy::GEOMETRIC_EPS;`
- `nscad/src/edit/EditTrim.cpp:702` ([edit](../sources/mod-edit.md)): `const bool keep_right = chain.total - s1 > policy::GEOMETRIC_EPS;`
- `nscad/src/edit/EditTrim.cpp:740` ([edit](../sources/mod-edit.md)): `(hits.front().t + 1.0 - hits.back().t) * circ <= policy::GEOMETRIC_EPS) {`
- `nscad/src/edit/EditTrim.cpp:761` ([edit](../sources/mod-edit.md)): `if (!(len > policy::GEOMETRIC_EPS)) return cut;`
- `nscad/src/edit/EditTrim.cpp:769` ([edit](../sources/mod-edit.md)): `if ((cut.s1 - cut.s0) * len <= policy::GEOMETRIC_EPS) return cut;`
- `nscad/src/edit/EditTrim.cpp:770` ([edit](../sources/mod-edit.md)): `cut.keep_left = cut.s0 * len > policy::GEOMETRIC_EPS;`
- `nscad/src/edit/EditTrim.cpp:771` ([edit](../sources/mod-edit.md)): `cut.keep_right = (1.0 - cut.s1) * len > policy::GEOMETRIC_EPS;`
- `nscad/src/edit/Grip.cpp:418` ([edit](../sources/mod-edit.md)): `if (policy::is_zero(maj_len) || dist <= policy::GEOMETRIC_EPS) {`
- `nscad/src/geometry/Bounds.cpp:68` ([geometry](../sources/mod-geometry.md)): `return pt.x >= min_pt.x - policy::GEOMETRIC_EPS && pt.x <= max_pt.x + policy::GEOMETRIC_EPS &&`
- `nscad/src/geometry/Bounds.cpp:69` ([geometry](../sources/mod-geometry.md)): `pt.y >= min_pt.y - policy::GEOMETRIC_EPS && pt.y <= max_pt.y + policy::GEOMETRIC_EPS;`
- `nscad/src/geometry/Bounds.cpp:76` ([geometry](../sources/mod-geometry.md)): `return other.min_pt.x >= min_pt.x - policy::GEOMETRIC_EPS && other.max_pt.x <= max_pt.x + policy::GEOMETRIC_EPS &&`
- `nscad/src/geometry/Bounds.cpp:77` ([geometry](../sources/mod-geometry.md)): `other.min_pt.y >= min_pt.y - policy::GEOMETRIC_EPS && other.max_pt.y <= max_pt.y + policy::GEOMETRIC_EPS;`
- `nscad/src/geometry/Bounds.cpp:84` ([geometry](../sources/mod-geometry.md)): `if (max_pt.x < other.min_pt.x - policy::GEOMETRIC_EPS || min_pt.x > other.max_pt.x + policy::GEOMETRIC_EPS) {`
- `nscad/src/geometry/Bounds.cpp:87` ([geometry](../sources/mod-geometry.md)): `if (max_pt.y < other.min_pt.y - policy::GEOMETRIC_EPS || min_pt.y > other.max_pt.y + policy::GEOMETRIC_EPS) {`
- `nscad/src/geometry/Entity.cpp:260` ([geometry](../sources/mod-geometry.md)): `if (len <= policy::GEOMETRIC_EPS || arrow_size() <= policy::GEOMETRIC_EPS) return;`
- `nscad/src/geometry/Geometry.cpp:245` ([geometry](../sources/mod-geometry.md)): `if (dist3 > policy::GEOMETRIC_EPS || dist4 > policy::GEOMETRIC_EPS ||`
- `nscad/src/geometry/Geometry.cpp:246` ([geometry](../sources/mod-geometry.md)): `dist1 > policy::GEOMETRIC_EPS || dist2 > policy::GEOMETRIC_EPS) {`
- `nscad/src/geometry/Geometry.cpp:474` ([geometry](../sources/mod-geometry.md)): `if (sagitta <= policy::GEOMETRIC_EPS) {`
- `nscad/src/geometry/Geometry.cpp:477` ([geometry](../sources/mod-geometry.md)): `if (chord <= policy::GEOMETRIC_EPS) {`
- `nscad/src/geometry/Geometry.cpp:841` ([geometry](../sources/mod-geometry.md)): `if (2.0 * w <= policy::GEOMETRIC_EPS) {`
- `nscad/src/geometry/Geometry.cpp:874` ([geometry](../sources/mod-geometry.md)): `if (dist <= policy::GEOMETRIC_EPS) {`
- `nscad/src/geometry/Geometry.cpp:892` ([geometry](../sources/mod-geometry.md)): `if (2.0 * h <= policy::GEOMETRIC_EPS) {`
- `nscad/src/hatch/HatchEngine.cpp:216` ([hatch](../sources/mod-hatch.md)): `if (spacing <= policy::GEOMETRIC_EPS) {`
- `nscad/src/hatch/HatchEngine.cpp:271` ([hatch](../sources/mod-hatch.md)): `if (!policy::checked_ceil_to_int64((y_min - policy::GEOMETRIC_EPS - base_y) / spacing, k_start) ||`
- `nscad/src/hatch/HatchEngine.cpp:272` ([hatch](../sources/mod-hatch.md)): `!policy::checked_floor_to_int64((y_max + policy::GEOMETRIC_EPS - base_y) / spacing, k_end)) {`
- `nscad/src/hatch/HatchEngine.cpp:318` ([hatch](../sources/mod-hatch.md)): `if (scan_y < y_min - policy::GEOMETRIC_EPS || scan_y > y_max + policy::GEOMETRIC_EPS) {`
- `nscad/src/hatch/HatchEngine.cpp:352` ([hatch](../sources/mod-hatch.md)): `if (x_end - x_start <= policy::GEOMETRIC_EPS) {`
- `nscad/src/hatch/HatchLoops.cpp:36` ([hatch](../sources/mod-hatch.md)): `Geometry::distance_to_segment(p1, q1, q2) <= policy::GEOMETRIC_EPS ||`
- `nscad/src/hatch/HatchLoops.cpp:37` ([hatch](../sources/mod-hatch.md)): `Geometry::distance_to_segment(q1, p1, p2) <= policy::GEOMETRIC_EPS) {`
- `nscad/src/hatch/HatchLoops.cpp:54` ([hatch](../sources/mod-hatch.md)): `while (i < n && Geometry::distance(given[(i + k) % n], want[i]) <= policy::GEOMETRIC_EPS) ++i;`
- `nscad/src/internal/edit_guards.hpp:34` ([internal](../sources/mod-internal.md)): `if (e.start_pt().nearly_equals(e.end_pt(), policy::GEOMETRIC_EPS)) return KernelError::DegenerateLine;`
- `nscad/src/internal/loop_width.hpp:65` ([internal](../sources/mod-internal.md)): `const double cut = 2.0 * policy::GEOMETRIC_EPS + placement_ulp(loop);`
- `nscad/src/internal/polygon_boolean_internal.hpp:82` ([internal](../sources/mod-internal.md)): `const double eps = policy::GEOMETRIC_EPS;`
- `nscad/src/internal/polygon_boolean_internal.hpp:93` ([internal](../sources/mod-internal.md)): `const double eps = policy::GEOMETRIC_EPS;`
- `nscad/src/internal/tolerance.hpp:25` ([internal](../sources/mod-internal.md)): `return t * len > policy::GEOMETRIC_EPS && (1.0 - t) * len > policy::GEOMETRIC_EPS;`
- `nscad/src/internal/tolerance.hpp:30` ([internal](../sources/mod-internal.md)): `return -t * len > policy::GEOMETRIC_EPS;`
- `nscad/src/internal/tolerance.hpp:35` ([internal](../sources/mod-internal.md)): `return (t - 1.0) * len > policy::GEOMETRIC_EPS;`
- `nscad/src/internal/tolerance.hpp:40` ([internal](../sources/mod-internal.md)): `return -s * len <= policy::GEOMETRIC_EPS && (s - 1.0) * len <= policy::GEOMETRIC_EPS;`
- `nscad/src/internal/tolerance.hpp:45` ([internal](../sources/mod-internal.md)): `return std::abs(t1 - t2) * len <= policy::GEOMETRIC_EPS;`
- `nscad/src/internal/tolerance.hpp:61` ([internal](../sources/mod-internal.md)): `return std::max(policy::ANGLE_ABS, policy::GEOMETRIC_EPS / r);`
- `nscad/src/internal/tolerance.hpp:67` ([internal](../sources/mod-internal.md)): `return far >= need - policy::GEOMETRIC_EPS;`
- `nscad/src/internal/tolerance.hpp:96` ([internal](../sources/mod-internal.md)): `std::min(policy::PARALLEL_REL_TOL, policy::GEOMETRIC_EPS / max_len));`
- `nscad/src/polygon/OffsetRings.cpp:351` ([polygon](../sources/mod-polygon.md)): `box.expand(Point2D{box.min_pt.x - policy::GEOMETRIC_EPS, box.min_pt.y - policy::GEOMETRIC_EPS});`
- `nscad/src/polygon/OffsetRings.cpp:352` ([polygon](../sources/mod-polygon.md)): `box.expand(Point2D{box.max_pt.x + policy::GEOMETRIC_EPS, box.max_pt.y + policy::GEOMETRIC_EPS});`
- `nscad/src/polygon/OffsetRings.cpp:626` ([polygon](../sources/mod-polygon.md)): `const double band = std::max(construction_slack(ring, ring_src), policy::GEOMETRIC_EPS);`
- `nscad/src/polygon/OffsetRings.cpp:671` ([polygon](../sources/mod-polygon.md)): `if (!std::isfinite(distance) || !(std::abs(distance) > policy::GEOMETRIC_EPS)) {`
- `nscad/src/polygon/OffsetRingsCheck.cpp:358` ([polygon](../sources/mod-polygon.md)): `const double target = std::abs(distance) - policy::GEOMETRIC_EPS;`
- `nscad/src/polygon/Polygon.cpp:180` ([polygon](../sources/mod-polygon.md)): `return internal::polygon_contains_point(*this, pt, policy::GEOMETRIC_EPS);`
- `nscad/src/polygon/PolygonOffset.cpp:70` ([polygon](../sources/mod-polygon.md)): `return policy::GEOMETRIC_EPS * (1.0 + policy::REL_TOL);`
- `nscad/src/polygon/PolygonOffset.cpp:88` ([polygon](../sources/mod-polygon.md)): `if (!(incoming_len > policy::GEOMETRIC_EPS) || !(outgoing_len > policy::GEOMETRIC_EPS)) {`
- `nscad/src/polygon/PolygonOffset.cpp:250` ([polygon](../sources/mod-polygon.md)): `if (len > policy::GEOMETRIC_EPS) {`
- `nscad/src/polygon/PolygonOffset.cpp:352` ([polygon](../sources/mod-polygon.md)): `const bool over = own_ok && max_d > policy::GEOMETRIC_EPS &&`
- `nscad/src/polygon/PolygonOffset.cpp:364` ([polygon](../sources/mod-polygon.md)): `} else if (intersected && own_ok && min_d > policy::GEOMETRIC_EPS &&`
- `nscad/src/polygon/PolygonOffset.cpp:377` ([polygon](../sources/mod-polygon.md)): `} else if (!intersected && own_ok && min_d > policy::GEOMETRIC_EPS) {`
- `nscad/src/polygon/PolygonOffset.cpp:578` ([polygon](../sources/mod-polygon.md)): `if (!(elen > policy::GEOMETRIC_EPS)) {`
- `nscad/src/polygon/PolygonOffset.cpp:622` ([polygon](../sources/mod-polygon.md)): `disp.dot(in.lines[a0].normal) < -policy::GEOMETRIC_EPS &&`
- `nscad/src/polygon/PolygonOffset.cpp:623` ([polygon](../sources/mod-polygon.md)): `disp.dot(in.lines[b].normal) > policy::GEOMETRIC_EPS;`
- `nscad/src/polygon/PolygonOffset.cpp:896` ([polygon](../sources/mod-polygon.md)): `if (ad > policy::GEOMETRIC_EPS) {`
- `nscad/src/polygon/PolygonSlice.cpp:35` ([polygon](../sources/mod-polygon.md)): `if (p1.nearly_equals(p2, policy::GEOMETRIC_EPS)) {`
- `nscad/src/polygon/PolygonSlice.cpp:44` ([polygon](../sources/mod-polygon.md)): `if (dir_len <= policy::GEOMETRIC_EPS) {`
- `nscad/src/polygon/PolygonSlice.cpp:55` ([polygon](../sources/mod-polygon.md)): `if (dists[i] > policy::GEOMETRIC_EPS) has_pos = true;`
- `nscad/src/polygon/PolygonSlice.cpp:56` ([polygon](../sources/mod-polygon.md)): `if (dists[i] < -policy::GEOMETRIC_EPS) has_neg = true;`
- `nscad/src/polygon/PolygonSlice.cpp:73` ([polygon](../sources/mod-polygon.md)): `const bool c_in = keep_positive ? (dc >= -policy::GEOMETRIC_EPS) : (dc <= policy::GEOMETRIC_EPS);`
- `nscad/src/polygon/PolygonSlice.cpp:74` ([polygon](../sources/mod-polygon.md)): `const bool n_in = keep_positive ? (dn >= -policy::GEOMETRIC_EPS) : (dn <= policy::GEOMETRIC_EPS);`
- `nscad/src/polygon/PolygonValidate.cpp:46` ([polygon](../sources/mod-polygon.md)): `const double eps = policy::GEOMETRIC_EPS;`
- `nscad/src/polygon/PolygonValidate.cpp:74` ([polygon](../sources/mod-polygon.md)): `const double eps = policy::GEOMETRIC_EPS;`
- `nscad/src/polygon/PolygonValidate.cpp:219` ([polygon](../sources/mod-polygon.md)): `if (!last_kept->nearly_equals(v, policy::GEOMETRIC_EPS)) {`
- `nscad/src/polygon/PolygonValidate.cpp:226` ([polygon](../sources/mod-polygon.md)): `vertices.front().nearly_equals(*last_kept, policy::GEOMETRIC_EPS)) {`
- `nscad/src/snap/SnapEngine.cpp:77` ([snap](../sources/mod-snap.md)): `if (dist < best.distance - policy::GEOMETRIC_EPS) {`
- `nscad/src/snap/SnapEngine.cpp:82` ([snap](../sources/mod-snap.md)): `} else if (std::abs(dist - best.distance) <= policy::GEOMETRIC_EPS) {`
- `nscad/src/snap/SnapEngine.cpp:116` ([snap](../sources/mod-snap.md)): `const double min_x = std::min(a.x, b.x) - policy::GEOMETRIC_EPS;`
- `nscad/src/snap/SnapEngine.cpp:117` ([snap](../sources/mod-snap.md)): `const double max_x = std::max(a.x, b.x) + policy::GEOMETRIC_EPS;`
- `nscad/src/snap/SnapEngine.cpp:118` ([snap](../sources/mod-snap.md)): `const double min_y = std::min(a.y, b.y) - policy::GEOMETRIC_EPS;`
- `nscad/src/snap/SnapEngine.cpp:119` ([snap](../sources/mod-snap.md)): `const double max_y = std::max(a.y, b.y) + policy::GEOMETRIC_EPS;`
- `nscad/src/snap/SnapEngine.cpp:372` ([snap](../sources/mod-snap.md)): `if (d > policy::GEOMETRIC_EPS) {`
- `nscad/src/snap/SnapEngine.cpp:413` ([snap](../sources/mod-snap.md)): `if (d > policy::GEOMETRIC_EPS) {`
- `nscad/src/snap/SnapEngine.cpp:445` ([snap](../sources/mod-snap.md)): `const double near_radius = tolerance_ + 2.0 * policy::GEOMETRIC_EPS;`
- `nscad/src/snap/SnapEngine.cpp:650` ([snap](../sources/mod-snap.md)): `if (len <= policy::GEOMETRIC_EPS) return base;`
- `nscad/src/snap/SnapEngine.cpp:663` ([snap](../sources/mod-snap.md)): `if (!std::isfinite(spacing) || spacing <= policy::GEOMETRIC_EPS) return cursor;`
- `nscad/src/snap/SnapEngine.cpp:675` ([snap](../sources/mod-snap.md)): `if (!std::isfinite(entity.radius()) || entity.radius() <= policy::GEOMETRIC_EPS) return result;`
- `nscad/src/snap/SnapEngine.cpp:685` ([snap](../sources/mod-snap.md)): `if (cursor_d <= policy::GEOMETRIC_EPS ||`
- `nscad/src/text/Leader.cpp:21` ([text](../sources/mod-text.md)): `if (a.distance_to(b) <= policy::GEOMETRIC_EPS) return;`
- `nscad/src/text/Leader.cpp:34` ([text](../sources/mod-text.md)): `if (len <= policy::GEOMETRIC_EPS || size <= policy::GEOMETRIC_EPS) return;`
- `nscad/src/text/MText.cpp:78` ([text](../sources/mod-text.md)): `const bool bounded = width > policy::GEOMETRIC_EPS;`
- `nscad/src/text/MText.cpp:101` ([text](../sources/mod-text.md)): `if (std::isfinite(para_w) && width + policy::GEOMETRIC_EPS >= para_w) {`
- `nscad/src/text/MText.cpp:108` ([text](../sources/mod-text.md)): `if (!policy::checked_floor_to_size((width + policy::GEOMETRIC_EPS) / char_w, converted)) {`

### `policy::ANGLE_EPS` (`1e-9`) - 10 references

- `nscad/include/nscad/precision.hpp:33` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `inline constexpr double ANGLE_EPS                = 1e-9;`
- `nscad/include/nscad/precision.hpp:91` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `static_assert(ANGLE_ABS > 0.0 && ANGLE_ABS < ANGLE_EPS,`
- `nscad/src/database/DatabaseValidation.cpp:75` ([database](../sources/mod-database.md)): `if (span <= policy::ANGLE_EPS) {`
- `nscad/src/edit/EditFillet.cpp:74` ([edit](../sources/mod-edit.md)): `if (phi <= policy::ANGLE_EPS || phi >= PI - policy::ANGLE_EPS) {`
- `nscad/src/geometry/Entity.cpp:63` ([geometry](../sources/mod-geometry.md)): `if (span <= policy::ANGLE_EPS) {`
- `nscad/src/geometry/Entity.cpp:203` ([geometry](../sources/mod-geometry.md)): `if (span <= policy::ANGLE_EPS || span >= TWO_PI - policy::ANGLE_EPS) {`
- `nscad/src/geometry/Geometry.cpp:811` ([geometry](../sources/mod-geometry.md)): `return cur <= span + policy::ANGLE_EPS || cur >= TWO_PI - policy::ANGLE_EPS;`
- `nscad/src/internal/text_angle.hpp:35` ([internal](../sources/mod-internal.md)): `if (theta > PI * 0.5 + policy::ANGLE_EPS) {`
- `nscad/src/internal/text_angle.hpp:38` ([internal](../sources/mod-internal.md)): `if (theta <= -PI * 0.5 + policy::ANGLE_EPS) {`
- `nscad/src/snap/SnapEngine.cpp:647` ([snap](../sources/mod-snap.md)): `if (!std::isfinite(increment) || increment <= policy::ANGLE_EPS) return cursor;`

### `policy::ANGLE_ABS` (`GEOMETRIC_EPS / MAX_COORDINATE`) - 4 references

- `nscad/include/nscad/precision.hpp:37` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `inline constexpr double ANGLE_ABS                = GEOMETRIC_EPS / MAX_COORDINATE;`
- `nscad/include/nscad/precision.hpp:91` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `static_assert(ANGLE_ABS > 0.0 && ANGLE_ABS < ANGLE_EPS,`
- `nscad/src/internal/tolerance.hpp:61` ([internal](../sources/mod-internal.md)): `return std::max(policy::ANGLE_ABS, policy::GEOMETRIC_EPS / r);`
- `nscad/src/internal/tolerance.hpp:95` ([internal](../sources/mod-internal.md)): `return std::max(policy::ANGLE_ABS,`

### `policy::PARALLEL_REL_TOL` (`1e-7`) - 8 references

- `nscad/include/nscad/precision.hpp:42` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `inline constexpr double PARALLEL_REL_TOL         = 1e-7;`
- `nscad/include/nscad/precision.hpp:93` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `static_assert(PARALLEL_REL_TOL > 0.0 && PARALLEL_REL_TOL < 1.0,`
- `nscad/src/geometry/Geometry.cpp:146` ([geometry](../sources/mod-geometry.md)): `!(std::abs(det) > policy::PARALLEL_REL_TOL * len1 * len2)) {`
- `nscad/src/geometry/Geometry.cpp:232` ([geometry](../sources/mod-geometry.md)): `!(std::abs(cross) <= policy::PARALLEL_REL_TOL * len1 * len2)) {`
- `nscad/src/internal/tolerance.hpp:96` ([internal](../sources/mod-internal.md)): `std::min(policy::PARALLEL_REL_TOL, policy::GEOMETRIC_EPS / max_len));`
- `nscad/src/polygon/OffsetRings.cpp:523` ([polygon](../sources/mod-polygon.md)): `if (!(u.dot(su) > 0.0) || std::abs(u.cross(su)) > policy::PARALLEL_REL_TOL) {`
- `nscad/src/polygon/PolygonOffset.cpp:64` ([polygon](../sources/mod-polygon.md)): `return std::abs(a.cross(b)) <= policy::PARALLEL_REL_TOL * scale;`
- `nscad/src/selection/Selection.cpp:415` ([selection](../sources/mod-selection.md)): `if (!std::isfinite(rel) || rel > policy::PARALLEL_REL_TOL) {`

### `policy::REL_TOL` (`1e-7`) - 5 references

- `nscad/include/nscad/precision.hpp:46` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `inline constexpr double REL_TOL                  = 1e-7;`
- `nscad/include/nscad/precision.hpp:95` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `static_assert(REL_TOL > 0.0 && REL_TOL < 1.0,`
- `nscad/src/block/BlockMath.cpp:71` ([block](../sources/mod-block.md)): `const bool isotropic = std::abs(s1 - s2) <= policy::REL_TOL * s1;`
- `nscad/src/block/BlockMath.cpp:90` ([block](../sources/mod-block.md)): `return std::abs(sv.s1 - sv.s2) <= policy::REL_TOL * sv.s1;`
- `nscad/src/polygon/PolygonOffset.cpp:70` ([polygon](../sources/mod-polygon.md)): `return policy::GEOMETRIC_EPS * (1.0 + policy::REL_TOL);`

### `policy::SCALE_EPS` (`1e-6`) - 4 references

- `nscad/include/nscad/precision.hpp:50` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `inline constexpr double SCALE_EPS                = 1e-6;`
- `nscad/include/nscad/precision.hpp:97` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `static_assert(SCALE_EPS > 0.0 && SCALE_EPS < 1.0,`
- `nscad/src/database/DatabaseValidation.cpp:636` ([database](../sources/mod-database.md)): `policy::is_zero(entity.scale().x, policy::SCALE_EPS) ||`
- `nscad/src/database/DatabaseValidation.cpp:637` ([database](../sources/mod-database.md)): `policy::is_zero(entity.scale().y, policy::SCALE_EPS) ||`

### `policy::CLEARANCE_SLACK` (`1e-9`) - 3 references

- `nscad/include/nscad/precision.hpp:54` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `inline constexpr double CLEARANCE_SLACK          = 1e-9;`
- `nscad/include/nscad/precision.hpp:86` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `static_assert(CLEARANCE_SLACK > 0.0 && CLEARANCE_SLACK < GEOMETRIC_EPS,`
- `nscad/src/internal/tolerance.hpp:74` ([internal](../sources/mod-internal.md)): `return std::max(policy::CLEARANCE_SLACK,`

### `policy::MIN_LEN_SQ` (`GEOMETRIC_EPS * GEOMETRIC_EPS`) - 20 references

- `nscad/include/nscad/precision.hpp:57` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `inline constexpr double MIN_LEN_SQ               = GEOMETRIC_EPS * GEOMETRIC_EPS;`
- `nscad/include/nscad/precision.hpp:90` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `static_assert(MIN_LEN_SQ > 0.0, "MIN_LEN_SQ must be positive");`
- `nscad/src/constraint/Constraint.cpp:165` ([constraint](../sources/mod-constraint.md)): `Point2D u = (v.length_sq() <= policy::MIN_LEN_SQ) ? Point2D{1.0, 0.0} : v.normalized();`
- `nscad/src/constraint/Constraint.cpp:439` ([constraint](../sources/mod-constraint.md)): `const Point2D u = (v.length_sq() <= policy::MIN_LEN_SQ) ? Point2D{1.0, 0.0} : v.normalized();`
- `nscad/src/constraint/Constraint.cpp:451` ([constraint](../sources/mod-constraint.md)): `const Point2D u = (v.length_sq() <= policy::MIN_LEN_SQ) ? Point2D{1.0, 0.0} : v.normalized();`
- `nscad/src/constraint/Constraint.cpp:459` ([constraint](../sources/mod-constraint.md)): `const Point2D u = (v.length_sq() <= policy::MIN_LEN_SQ) ? Point2D{1.0, 0.0} : v.normalized();`
- `nscad/src/edit/EditOffset.cpp:206` ([edit](../sources/mod-edit.md)): `if (nrm.length_sq() <= policy::MIN_LEN_SQ) {`
- `nscad/src/edit/EditOffset.cpp:339` ([edit](../sources/mod-edit.md)): `if (n.length_sq() <= policy::MIN_LEN_SQ) {`
- `nscad/src/edit/EditTrim.cpp:832` ([edit](../sources/mod-edit.md)): `if (from_center.length_sq() <= policy::MIN_LEN_SQ) {`
- `nscad/src/internal/tolerance.hpp:81` ([internal](../sources/mod-internal.md)): `return !(len_sq > policy::MIN_LEN_SQ);`
- `nscad/src/polygon/Polygon.cpp:80` ([polygon](../sources/mod-polygon.md)): `return signed_area() > policy::MIN_LEN_SQ;`
- `nscad/src/polygon/Polygon.cpp:84` ([polygon](../sources/mod-polygon.md)): `if (signed_area() < -policy::MIN_LEN_SQ) {`
- `nscad/src/polygon/Polygon.cpp:98` ([polygon](../sources/mod-polygon.md)): `if (policy::is_zero(sa, policy::MIN_LEN_SQ)) {`
- `nscad/src/polygon/PolygonOffset.cpp:98` ([polygon](../sources/mod-polygon.md)): `return a.distance_to_sq(b) <= policy::MIN_LEN_SQ;`
- `nscad/src/polygon/PolygonOffset.cpp:870` ([polygon](../sources/mod-polygon.md)): `if (state.result.signed_area() <= policy::MIN_LEN_SQ || !state.result.is_simple()) {`
- `nscad/src/polygon/PolygonSlice.cpp:97` ([polygon](../sources/mod-polygon.md)): `if (cleaned.empty() || cleaned.back().distance_to_sq(pt) > policy::MIN_LEN_SQ) {`
- `nscad/src/polygon/PolygonSlice.cpp:101` ([polygon](../sources/mod-polygon.md)): `if (cleaned.size() > 1 && cleaned.front().distance_to_sq(cleaned.back()) <= policy::MIN_LEN_SQ) {`
- `nscad/src/polygon/PolygonSlice.cpp:106` ([polygon](../sources/mod-polygon.md)): `if (poly.size() >= 3 && poly.area() > policy::MIN_LEN_SQ &&`
- `nscad/src/selection/Selection.cpp:465` ([selection](../sources/mod-selection.md)): `if (dx * dx + dy * dy > policy::MIN_LEN_SQ) {`
- `nscad/src/snap/SnapEngine.cpp:126` ([snap](../sources/mod-snap.md)): `p.distance_to_sq(proj) <= policy::MIN_LEN_SQ;`

### `policy::DET_EPS` (`1e-12`) - 3 references

- `nscad/include/nscad/precision.hpp:63` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `inline constexpr double DET_EPS                  = 1e-12;`
- `nscad/include/nscad/precision.hpp:99` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `static_assert(DET_EPS > 0.0 && DET_EPS < 1.0,`
- `nscad/include/nscad/transform2d.hpp:115` ([geometry](../sources/mod-geometry.md)): `[[nodiscard]] bool is_invertible(double eps = policy::DET_EPS) const noexcept {`

### `policy::DENOM_EPS` (`1e-15`) - 4 references

- `nscad/include/nscad/precision.hpp:66` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `inline constexpr double DENOM_EPS                = 1e-15;`
- `nscad/include/nscad/precision.hpp:84` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `static_assert(DENOM_EPS > 0.0 && DENOM_EPS < GEOMETRIC_EPS,`
- `nscad/src/polygon/PolygonSlice.cpp:80` ([polygon](../sources/mod-polygon.md)): `const double t = (std::abs(denom) > policy::DENOM_EPS)`
- `nscad/src/polygon/PolygonSlice.cpp:86` ([polygon](../sources/mod-polygon.md)): `const double t = (std::abs(denom) > policy::DENOM_EPS)`

### `policy::UNDERFLOW_EPS` (`1e-300`) - 3 references

- `nscad/include/nscad/precision.hpp:70` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `inline constexpr double UNDERFLOW_EPS            = 1e-300;`
- `nscad/include/nscad/precision.hpp:101` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `static_assert(UNDERFLOW_EPS >= std::numeric_limits<double>::min() && UNDERFLOW_EPS < 1.0,`
- `nscad/src/block/BlockMath.cpp:50` ([block](../sources/mod-block.md)): `if (!(std::abs(e12) > policy::UNDERFLOW_EPS)) {`

### `policy::TESSELLATION_CHORD_ERROR` (`0.01`) - 4 references

- `nscad/include/nscad/geometry.hpp:623` ([geometry](../sources/mod-geometry.md)): `double max_chord_error = policy::TESSELLATION_CHORD_ERROR);`
- `nscad/include/nscad/geometry.hpp:645` ([geometry](../sources/mod-geometry.md)): `double max_chord_error = policy::TESSELLATION_CHORD_ERROR) noexcept;`
- `nscad/include/nscad/precision.hpp:76` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `inline constexpr double TESSELLATION_CHORD_ERROR = 0.01;`
- `nscad/include/nscad/precision.hpp:88` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `static_assert(TESSELLATION_CHORD_ERROR > GEOMETRIC_EPS,`

### `policy::MAX_SAFE_INTEGRAL` (`9007199254740992.0`) - 10 references

- `nscad/include/nscad/checked_cast.hpp:26` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `inline constexpr double MAX_SAFE_INTEGRAL = 9007199254740992.0;`
- `nscad/include/nscad/checked_cast.hpp:34` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `if (!(r >= -MAX_SAFE_INTEGRAL && r <= MAX_SAFE_INTEGRAL)) return false;`
- `nscad/include/nscad/checked_cast.hpp:45` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `if (!(r >= -MAX_SAFE_INTEGRAL && r <= MAX_SAFE_INTEGRAL)) return false;`
- `nscad/include/nscad/checked_cast.hpp:58` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `(static_cast<double>(SIZE_MAX) < MAX_SAFE_INTEGRAL) ? static_cast<double>(SIZE_MAX)`
- `nscad/include/nscad/checked_cast.hpp:59` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `: MAX_SAFE_INTEGRAL;`
- `nscad/include/nscad/checked_cast.hpp:61` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `static_assert(MAX_SIZE_FROM_DOUBLE >= 0.0 && MAX_SIZE_FROM_DOUBLE <= MAX_SAFE_INTEGRAL,`
- `nscad/src/internal/json_dom.hpp:67` ([internal](../sources/mod-internal.md)): `if (d < -policy::MAX_SAFE_INTEGRAL || d > policy::MAX_SAFE_INTEGRAL) return false;`
- `nscad/src/internal/json_dom.hpp:176` ([internal](../sources/mod-internal.md)): `if (d < -policy::MAX_SAFE_INTEGRAL || d > policy::MAX_SAFE_INTEGRAL) return false;`
- `nscad/src/internal/json_dom.hpp:185` ([internal](../sources/mod-internal.md)): `if (d > policy::MAX_SAFE_INTEGRAL) return false;         // above 2^53`
- `nscad/src/internal/semantic_check.hpp:66` ([internal](../sources/mod-internal.md)): `constexpr std::int64_t kExact = static_cast<std::int64_t>(policy::MAX_SAFE_INTEGRAL);`

### `policy::MAX_SIZE_FROM_DOUBLE` (`(static_cast<double>(SIZE_MAX) < MAX_SAFE_INTEGRAL) ? static_cast<double>(SIZE_MAX) : MAX_SAFE_INTEGRAL`) - 5 references

- `nscad/include/nscad/checked_cast.hpp:57` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `inline constexpr double MAX_SIZE_FROM_DOUBLE =`
- `nscad/include/nscad/checked_cast.hpp:61` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `static_assert(MAX_SIZE_FROM_DOUBLE >= 0.0 && MAX_SIZE_FROM_DOUBLE <= MAX_SAFE_INTEGRAL,`
- `nscad/include/nscad/checked_cast.hpp:63` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `static_assert(static_cast<std::uint64_t>(MAX_SIZE_FROM_DOUBLE) <= static_cast<std::uint64_t>(SIZE_MAX),`
- `nscad/include/nscad/checked_cast.hpp:73` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `if (!(r >= 0.0 && r <= MAX_SIZE_FROM_DOUBLE)) return false;`
- `nscad/include/nscad/checked_cast.hpp:86` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `if (!(r >= 0.0 && r <= MAX_SIZE_FROM_DOUBLE)) return false;`

### `policy::MAX_HATCH_SCANLINES_PER_PATTERN_LINE` (`10000`) - 3 references

- `nscad/include/nscad/limits.hpp:19` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `inline constexpr std::int64_t MAX_HATCH_SCANLINES_PER_PATTERN_LINE = 10000;`
- `nscad/src/hatch/HatchEngine.cpp:289` ([hatch](../sources/mod-hatch.md)): `if (k_end - k_start >= policy::MAX_HATCH_SCANLINES_PER_PATTERN_LINE) {`
- `nscad/src/hatch/HatchEngine.cpp:290` ([hatch](../sources/mod-hatch.md)): `k_end = k_start + policy::MAX_HATCH_SCANLINES_PER_PATTERN_LINE - 1;`

### `policy::MAX_HATCH_SEGMENTS` (`1000000`) - 2 references

- `nscad/include/nscad/limits.hpp:31` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `inline constexpr std::size_t MAX_HATCH_SEGMENTS   = 1000000;`
- `nscad/src/hatch/HatchEngine.cpp:356` ([hatch](../sources/mod-hatch.md)): `if (res.segments.size() >= policy::MAX_HATCH_SEGMENTS) {`

### `policy::MAX_HATCH_EDGE_TESTS` (`100000000`) - 2 references

- `nscad/include/nscad/limits.hpp:32` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `inline constexpr std::size_t MAX_HATCH_EDGE_TESTS = 100000000;`
- `nscad/src/hatch/HatchEngine.cpp:310` ([hatch](../sources/mod-hatch.md)): `if (edges_per_scanline > policy::MAX_HATCH_EDGE_TESTS - edge_tests) {`

### `policy::MAX_SNAP_PAIR_TESTS` (`1000000`) - 2 references

- `nscad/include/nscad/limits.hpp:44` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `inline constexpr std::size_t MAX_SNAP_PAIR_TESTS = 1000000;`
- `nscad/src/snap/SnapEngine.cpp:488` ([snap](../sources/mod-snap.md)): `if (pair_tests >= policy::MAX_SNAP_PAIR_TESTS) {`

### `policy::MAX_UNDO_BYTES` (`std::size_t{256} * 1024u * 1024u`) - 2 references

- `nscad/include/nscad/limits.hpp:52` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `inline constexpr std::size_t MAX_UNDO_BYTES = std::size_t{256} * 1024u * 1024u;`
- `nscad/include/nscad/undo_stack.hpp:36` ([undo](../sources/mod-undo.md)): `explicit UndoStack(std::size_t max_bytes = policy::MAX_UNDO_BYTES) noexcept`

### `policy::MAX_ENTITIES` (`1000000`) - 3 references

- `nscad/include/nscad/database.hpp:898` ([database](../sources/mod-database.md)): `std::size_t max_entities_{policy::MAX_ENTITIES};`
- `nscad/include/nscad/limits.hpp:61` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `inline constexpr std::size_t MAX_ENTITIES = 1000000;`
- `nscad/include/nscad/limits.hpp:64` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `inline constexpr std::size_t MAX_CONSTRAINTS = MAX_ENTITIES;`

### `policy::MAX_CONSTRAINTS` (`MAX_ENTITIES`) - 3 references

- `nscad/include/nscad/limits.hpp:64` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `inline constexpr std::size_t MAX_CONSTRAINTS = MAX_ENTITIES;`
- `nscad/src/constraint/Constraint.cpp:531` ([constraint](../sources/mod-constraint.md)): `if (constraints_.size() >= policy::MAX_CONSTRAINTS) {`
- `nscad/src/format/Persistence.cpp:936` ([format](../sources/mod-format.md)): `if (cons_val.arr_value().size() > policy::MAX_CONSTRAINTS) {`

### `policy::MAX_SIMPLE_CHECK_VERTICES` (`4096`) - 2 references

- `nscad/include/nscad/limits.hpp:76` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `inline constexpr std::size_t MAX_SIMPLE_CHECK_VERTICES = 4096;`
- `nscad/src/internal/refint.hpp:130` ([internal](../sources/mod-internal.md)): `if (loop.vertex_count_without_zero_length_edges() > policy::MAX_SIMPLE_CHECK_VERTICES) {`

### `policy::MAX_JSON_DEPTH` (`128`) - 3 references

- `nscad/include/nscad/limits.hpp:83` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `inline constexpr std::size_t MAX_JSON_DEPTH = 128;`
- `nscad/src/internal/json_dom.hpp:431` ([internal](../sources/mod-internal.md)): `if (depth_ >= policy::MAX_JSON_DEPTH) {`
- `nscad/src/internal/json_dom.hpp:444` ([internal](../sources/mod-internal.md)): `if (depth_ >= policy::MAX_JSON_DEPTH) {`

### `policy::MAX_DOCUMENT_BYTES` (`256ull * 1024ull * 1024ull`) - 4 references

- `nscad/include/nscad/limits.hpp:88` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `inline constexpr std::uint64_t MAX_DOCUMENT_BYTES = 256ull * 1024ull * 1024ull;`
- `nscad/src/format/Persistence.cpp:382` ([format](../sources/mod-format.md)): `if (static_cast<std::uint64_t>(json.size()) > policy::MAX_DOCUMENT_BYTES) {`
- `nscad/src/format/Persistence.cpp:1010` ([format](../sources/mod-format.md)): `policy::MAX_DOCUMENT_BYTES, policy::MAX_JSON_VALUES);`
- `nscad/src/format/Persistence.cpp:1074` ([format](../sources/mod-format.md)): `if (!policy::checked_stream_size(static_cast<long long>(end_pos), policy::MAX_DOCUMENT_BYTES, size)) {`

### `policy::MAX_JSON_VALUES` (`std::size_t{4} * 1024u * 1024u`) - 3 references

- `nscad/include/nscad/limits.hpp:95` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `inline constexpr std::size_t MAX_JSON_VALUES = std::size_t{4} * 1024u * 1024u;`
- `nscad/src/format/Persistence.cpp:1010` ([format](../sources/mod-format.md)): `policy::MAX_DOCUMENT_BYTES, policy::MAX_JSON_VALUES);`
- `nscad/src/internal/json_dom.hpp:339` ([internal](../sources/mod-internal.md)): `explicit JsonParser(std::string_view input, std::size_t max_values = policy::MAX_JSON_VALUES)`

### `policy::MAX_ENTITY_ID` (`(std::uint64_t{1} << 53) - 1`) - 16 references

- `nscad/include/nscad/limits.hpp:104` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `inline constexpr std::uint64_t MAX_ENTITY_ID = (std::uint64_t{1} << 53) - 1;`
- `nscad/src/block/Attribute.cpp:30` ([block](../sources/mod-block.md)): `next = (def.id < policy::MAX_ENTITY_ID) ? def.id + 1 : policy::MAX_ENTITY_ID + 1;`
- `nscad/src/block/Attribute.cpp:37` ([block](../sources/mod-block.md)): `if (next > next_attr_def_id_ && next <= policy::MAX_ENTITY_ID + 1) {`
- `nscad/src/block/Attribute.cpp:57` ([block](../sources/mod-block.md)): `if (id > policy::MAX_ENTITY_ID) {`
- `nscad/src/block/Attribute.cpp:74` ([block](../sources/mod-block.md)): `if (def.id == 0 || def.id > policy::MAX_ENTITY_ID) {`
- `nscad/src/database/DatabaseValidation.cpp:341` ([database](../sources/mod-database.md)): `if (entity.id > policy::MAX_ENTITY_ID) {`
- `nscad/src/database/DatabaseValidation.cpp:348` ([database](../sources/mod-database.md)): `} else if (next_id_ > policy::MAX_ENTITY_ID || pending_adds > policy::MAX_ENTITY_ID - next_id_) {`
- `nscad/src/database/DatabaseValidation.cpp:484` ([database](../sources/mod-database.md)): `if (entity.id > policy::MAX_ENTITY_ID) {`
- `nscad/src/database/DatabaseValidation.cpp:489` ([database](../sources/mod-database.md)): `if (bid > policy::MAX_ENTITY_ID) {`
- `nscad/src/database/DatabaseValidation.cpp:496` ([database](../sources/mod-database.md)): `if (av.tag_def_id > policy::MAX_ENTITY_ID) {`
- `nscad/src/format/Persistence.cpp:339` ([format](../sources/mod-format.md)): `if (def.id >= policy::MAX_ENTITY_ID) return policy::MAX_ENTITY_ID + 1;`
- `nscad/src/format/Persistence.cpp:824` ([format](../sources/mod-format.md)): `saved_hwm > policy::MAX_ENTITY_ID + 1) {`
- `nscad/src/format/Persistence.cpp:897` ([format](../sources/mod-format.md)): `if (ent.id > policy::MAX_ENTITY_ID) {`
- `nscad/src/format/Persistence.cpp:969` ([format](../sources/mod-format.md)): `if (saved_next_id <= max_id || saved_next_id > policy::MAX_ENTITY_ID + 1) {`
- `nscad/src/internal/semantic_check.hpp:75` ([internal](../sources/mod-internal.md)): `if (value.ref != 0 && value.ref > policy::MAX_ENTITY_ID) {`
- `nscad/src/undo/Undo.cpp:479` ([undo](../sources/mod-undo.md)): `if (pre.id == 0 || pre.id > policy::MAX_ENTITY_ID) return KernelError::InvalidEntityId;`

### `policy::MAX_SEMANTIC_KEY_BYTES` (`64`) - 2 references

- `nscad/include/nscad/limits.hpp:110` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `inline constexpr std::size_t MAX_SEMANTIC_KEY_BYTES = 64;`
- `nscad/src/internal/semantic_check.hpp:19` ([internal](../sources/mod-internal.md)): `if (key.empty() || key.size() > policy::MAX_SEMANTIC_KEY_BYTES) return false;`

### `policy::MAX_SEMANTIC_TEXT_BYTES` (`4096`) - 2 references

- `nscad/include/nscad/limits.hpp:111` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `inline constexpr std::size_t MAX_SEMANTIC_TEXT_BYTES = 4096;`
- `nscad/src/internal/semantic_check.hpp:34` ([internal](../sources/mod-internal.md)): `if (text.size() > policy::MAX_SEMANTIC_TEXT_BYTES) return false;`

### `policy::MAX_SEMANTIC_LIST_ITEMS` (`256`) - 3 references

- `nscad/include/nscad/limits.hpp:112` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `inline constexpr std::size_t MAX_SEMANTIC_LIST_ITEMS = 256;`
- `nscad/src/internal/semantic_check.hpp:113` ([internal](../sources/mod-internal.md)): `if (field.value.items.size() > policy::MAX_SEMANTIC_LIST_ITEMS) {`
- `nscad/src/internal/semantic_persistence.hpp:175` ([internal](../sources/mod-internal.md)): `if (raw.arr_value().size() > policy::MAX_SEMANTIC_LIST_ITEMS) {`

### `policy::MAX_SEMANTIC_FIELDS` (`64`) - 3 references

- `nscad/include/nscad/limits.hpp:113` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `inline constexpr std::size_t MAX_SEMANTIC_FIELDS = 64;`
- `nscad/src/internal/semantic_check.hpp:109` ([internal](../sources/mod-internal.md)): `if (fields.size() > policy::MAX_SEMANTIC_FIELDS) return KernelError::InvalidSemanticField;`
- `nscad/src/internal/semantic_persistence.hpp:231` ([internal](../sources/mod-internal.md)): `if (items.size() > policy::MAX_SEMANTIC_FIELDS) return fail_field(err, "fields", "at most 64 fields");`

### `policy::MAX_SEMANTIC_BYTES` (`8192`) - 9 references

- `nscad/include/nscad/limits.hpp:114` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `inline constexpr std::size_t MAX_SEMANTIC_BYTES = 8192;`
- `nscad/src/internal/semantic_check.hpp:132` ([internal](../sources/mod-internal.md)): `if (key_cost > policy::MAX_SEMANTIC_BYTES || cost > policy::MAX_SEMANTIC_BYTES - key_cost) {`
- `nscad/src/internal/semantic_check.hpp:137` ([internal](../sources/mod-internal.md)): `if (cost > policy::MAX_SEMANTIC_BYTES - 8) return KernelError::InvalidSemanticField;`
- `nscad/src/internal/semantic_check.hpp:141` ([internal](../sources/mod-internal.md)): `if (item_cost > policy::MAX_SEMANTIC_BYTES || cost > policy::MAX_SEMANTIC_BYTES - item_cost) {`
- `nscad/src/internal/semantic_check.hpp:148` ([internal](../sources/mod-internal.md)): `if (value_cost > policy::MAX_SEMANTIC_BYTES || cost > policy::MAX_SEMANTIC_BYTES - value_cost) {`
- `nscad/src/internal/semantic_persistence.hpp:116` ([internal](../sources/mod-internal.md)): `if (more > policy::MAX_SEMANTIC_BYTES || cost > policy::MAX_SEMANTIC_BYTES - more) return false;`
- `nscad/src/internal/semantic_persistence.hpp:246` ([internal](../sources/mod-internal.md)): `if (key.size() > policy::MAX_SEMANTIC_BYTES || !add_bounded(cost, 16 + key.size())) {`
- `nscad/src/internal/semantic_persistence.hpp:254` ([internal](../sources/mod-internal.md)): `if (child_text > policy::MAX_SEMANTIC_BYTES || !add_bounded(cost, 40 + child_text)) {`
- `nscad/src/internal/semantic_persistence.hpp:261` ([internal](../sources/mod-internal.md)): `if (text_bytes > policy::MAX_SEMANTIC_BYTES || !add_bounded(cost, 40 + text_bytes)) {`

### `policy::MAX_EXPLODE_DEPTH` (`64`) - 2 references

- `nscad/include/nscad/limits.hpp:128` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `inline constexpr std::size_t MAX_EXPLODE_DEPTH = 64;`
- `nscad/src/block/BlockResolve.cpp:177` ([block](../sources/mod-block.md)): `(max_depth < policy::MAX_EXPLODE_DEPTH) ? max_depth : policy::MAX_EXPLODE_DEPTH;`

### `policy::MAX_RESOLVE_DEPTH` (`64`) - 3 references

- `nscad/include/nscad/limits.hpp:129` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `inline constexpr std::size_t MAX_RESOLVE_DEPTH = 64;`
- `nscad/src/block/BlockResolve.cpp:111` ([block](../sources/mod-block.md)): `if (depth > policy::MAX_RESOLVE_DEPTH) {`
- `nscad/src/block/BlockResolve.cpp:160` ([block](../sources/mod-block.md)): `Transform2D::identity(), depth, policy::MAX_RESOLVE_DEPTH, budget, visitor);`

### `policy::DEFAULT_RESOLVE_BUDGET` (`1'000'000`) - 3 references

- `nscad/include/nscad/database.hpp:863` ([database](../sources/mod-database.md)): `std::size_t resolve_budget_{policy::DEFAULT_RESOLVE_BUDGET};`
- `nscad/include/nscad/geometry.hpp:34` ([geometry](../sources/mod-geometry.md)): `std::size_t remaining{policy::DEFAULT_RESOLVE_BUDGET};`
- `nscad/include/nscad/limits.hpp:130` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `inline constexpr std::size_t DEFAULT_RESOLVE_BUDGET = 1'000'000;`

### `MText::TEXT_WIDTH_FACTOR` (`0.6`) - 6 references

- `nscad/include/nscad/mtext.hpp:17` ([text](../sources/mod-text.md)) *(unqualified/local)*: `static constexpr double TEXT_WIDTH_FACTOR   = 0.6;`
- `nscad/src/dimension/Dimension.cpp:888` ([dimension](../sources/mod-dimension.md)): `const double estimated = static_cast<double>(label.size()) * height * MText::TEXT_WIDTH_FACTOR;`
- `nscad/src/geometry/Entity.cpp:113` ([geometry](../sources/mod-geometry.md)): `const double est_width = static_cast<double>(text_value().size()) * text_height() * MText::TEXT_WIDTH_FACTOR;`
- `nscad/src/geometry/Entity.cpp:276` ([geometry](../sources/mod-geometry.md)): `h * MText::TEXT_WIDTH_FACTOR;`
- `nscad/src/text/MText.cpp:74` ([text](../sources/mod-text.md)): `const double char_w = height * MText::TEXT_WIDTH_FACTOR;`
- `nscad/src/text/MText.cpp:164` ([text](../sources/mod-text.md)): `const double line_w = static_cast<double>(lines[i].size()) * step * MText::TEXT_WIDTH_FACTOR;`

### `SpatialIndex::AREA_EPS` (`1e-5`) - 3 references

- `nscad/include/nscad/spatial_index.hpp:21` ([selection](../sources/mod-selection.md)) *(unqualified/local)*: `static constexpr double AREA_EPS = 1e-5;`
- `nscad/src/selection/SpatialIndex.cpp:142` ([selection](../sources/mod-selection.md)): `prefer_old = (d1 < d2) || (policy::nearly_equal(d1, d2, SpatialIndex::AREA_EPS) && calc_area(old_node->bounds) < calc_area(new_sibling->boun`
- `nscad/src/selection/SpatialIndex.cpp:177` ([selection](../sources/mod-selection.md)): `if (enlarge < min_enlarge || (policy::nearly_equal(enlarge, min_enlarge, SpatialIndex::AREA_EPS) && area < min_area)) {`

### `nscad::kernel::MAX_DIM_PRECISION` (`6`) - 4 references

- `nscad/include/nscad/dimensions.hpp:17` ([dimension](../sources/mod-dimension.md)) *(unqualified/local)*: `inline constexpr std::uint8_t MAX_DIM_PRECISION = 6;`
- `nscad/src/database/DatabaseValidation.cpp:604` ([database](../sources/mod-database.md)) *(unqualified/local)*: `if (entity.dim_precision() > MAX_DIM_PRECISION ||`
- `nscad/src/dimension/Dimension.cpp:72` ([dimension](../sources/mod-dimension.md)) *(unqualified/local)*: `if (precision > MAX_DIM_PRECISION || detail::has_control_chars(unit_suffix)) {`
- `nscad/src/dimension/Dimension.cpp:94` ([dimension](../sources/mod-dimension.md)) *(unqualified/local)*: `const int prec = static_cast<int>(precision > MAX_DIM_PRECISION ? MAX_DIM_PRECISION : precision);`

### `nscad::kernel::INV_SQRT_2` (`0.70710678118654752440`) - 4 references

- `nscad/include/nscad/dimensions.hpp:20` ([dimension](../sources/mod-dimension.md)) *(unqualified/local)*: `inline constexpr double INV_SQRT_2 = 0.70710678118654752440;`
- `nscad/src/dimension/Dimension.cpp:160` ([dimension](../sources/mod-dimension.md)) *(unqualified/local)*: `const Point2D tick_vec = (u + n) * (style.tick_size * INV_SQRT_2);`
- `nscad/src/dimension/Dimension.cpp:241` ([dimension](../sources/mod-dimension.md)) *(unqualified/local)*: `const Point2D tick_vec = (u + n) * (style.tick_size * INV_SQRT_2);`
- `nscad/src/dimension/Dimension.cpp:287` ([dimension](../sources/mod-dimension.md)) *(unqualified/local)*: `const Point2D tick_vec = (u + n) * (style.tick_size * INV_SQRT_2);`

### `nscad::kernel::DIM_CHAIN_MERGE_DIST` (`1e-3`) - 2 references

- `nscad/include/nscad/dimensions.hpp:25` ([dimension](../sources/mod-dimension.md)) *(unqualified/local)*: `inline constexpr double DIM_CHAIN_MERGE_DIST = 1e-3;`
- `nscad/src/dimension/Dimension.cpp:772` ([dimension](../sources/mod-dimension.md)) *(unqualified/local)*: `const double merge = DIM_CHAIN_MERGE_DIST;`

