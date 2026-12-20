---
type: index
title: "3-Layer Tolerance and Numeric Policy Map"
description: "Map of policy.hpp constants, internal/tolerance.hpp scaled helpers and local numeric thresholds."
resource: "nscad/include/nscad/policy.hpp"
tags: [index, tolerance, policy, math]
authored_by: "build_index.py"
created: "2026-12-20"
updated: "2026-12-20"
source_commit: "335f131"
human_approved: false
---

# 3-Layer Tolerance and Numeric Policy Map

Parent: [Main Index](../../index.md) | Concept: [tolerance-policy](../concepts/tolerance-policy.md) | Module: [mod-policy](../sources/mod-policy.md)

## Layer 1 - Central `policy.hpp` & `internal/tolerance.hpp` Constants

| Constant | Type | Value | Defined At | Usage | Description |
|---|---|---|---|---|---|
| `MAX_COORDINATE` | `double` | `1e8` | `nscad/include/nscad/policy.hpp:17` | 19 | Coordinate envelope, inclusive. A finite coordinate is in range when \|x\| <= MAX_COORDINATE and \|y\| <= MAX_COORDINATE. The next representable value past either side is CoordinateOutOfRange. 1e8 lies... |
| `MAX_DIM_PRECISION` | `std::uint8_t` | `6` | `nscad/include/nscad/policy.hpp:22` | 4 | Most decimals a dimension text may show. A 7th decimal is a 0.1 um digit, below the 1 um resolution (GEOMETRIC_EPS) under which the kernel calls two points the same, so it is not a digit of the geo... |
| `GEOMETRIC_EPS` | `double` | `1e-6` | `nscad/include/nscad/policy.hpp:26` | 160 | Spatial and Geometric Tolerances: Physical CAD tolerance floor is 1 micrometer (1e-6 m), safely above floating-point noise. |
| `ANGLE_EPS` | `double` | `1e-9` | `nscad/include/nscad/policy.hpp:27` | 20 |  |
| `ANGLE_ABS` | `double` | `GEOMETRIC_EPS / MAX_COORDINATE` | `nscad/include/nscad/policy.hpp:32` | 2 | Floor of the angle tolerance on an arc: GEOMETRIC_EPS over the largest radius the envelope holds (MAX_COORDINATE), so DIST / r never goes below it for an arc inside the envelope. The quotient is 1e... |
| `PARALLEL_REL_TOL` | `double` | `1e-7` | `nscad/include/nscad/policy.hpp:33` | 12 |  |
| `MIN_LEN_SQ` | `double` | `1e-12` | `nscad/include/nscad/policy.hpp:34` | 28 |  |
| `DET_EPS` | `double` | `1e-12` | `nscad/include/nscad/policy.hpp:40` | 2 | Dimensionless factor for Transform2D::is_invertible. The linear part is singular when abs(det) is not strictly greater than DET_EPS * scale * scale, where scale is the largest absolute value of m00... |
| `AREA_EPS` | `double` | `1e-5` | `nscad/include/nscad/policy.hpp:41` | 3 |  |
| `DENOM_EPS` | `double` | `1e-15` | `nscad/include/nscad/policy.hpp:42` | 3 |  |
| `UNDERFLOW_EPS` | `double` | `1e-300` | `nscad/include/nscad/policy.hpp:43` | 2 |  |
| `INV_SQRT_2` | `double` | `0.70710678118654752440` | `nscad/include/nscad/policy.hpp:45` | 4 | Named numerical contracts (previously unnamed literals): |
| `TESSELLATION_CHORD_ERROR` | `double` | `0.01` | `nscad/include/nscad/policy.hpp:48` | 3 | Default largest distance (metres) between a tessellated arc and its chords, for callers that do not pass one. |
| `TEXT_WIDTH_FACTOR` | `double` | `0.6` | `nscad/include/nscad/policy.hpp:49` | 6 |  |
| `DIM_CHAIN_MERGE_DIST` | `double` | `1e-3` | `nscad/include/nscad/policy.hpp:53` | 2 | Stacked tiers: chain points this close (metres, along the line) are one vertex. A distance, not a fraction of the segment: 0.01 of a 10 m segment merged two gaps 9 cm apart (D8). |
| `MAX_HATCH_SCANLINES_PER_PATTERN_LINE` | `std::int64_t` | `10000` | `nscad/include/nscad/policy.hpp:62` | 3 | Maximum number of scanlines generated for a single hatch pattern line. This is the denial-of-service guard for minute pattern scales (a hatch pattern with a very small spacing would otherwise ask f... |
| `MAX_HATCH_SEGMENTS` | `std::size_t` | `1000000` | `nscad/include/nscad/policy.hpp:74` | 2 | Whole-hatch output and work caps. The per-pattern-line scanline cap above does not bound the total: every scanline tests every boundary edge and emits one segment per inside interval, so a comb sha... |
| `MAX_HATCH_EDGE_TESTS` | `std::size_t` | `100000000` | `nscad/include/nscad/policy.hpp:75` | 2 |  |
| `MAX_SNAP_PAIR_TESTS` | `std::size_t` | `1000000` | `nscad/include/nscad/policy.hpp:87` | 2 | Intersection snap work cap. SnapEngine::snap tests each unordered pair of candidates whose conservative box contains the cursor. That is C(n_near, 2) tests, about 5-12 ns each (1000 crossing lines ... |
| `MAX_UNDO_BYTES` | `std::size_t` | `std::size_t{256} * 1024u * 1024u` | `nscad/include/nscad/policy.hpp:95` | 2 | Undo/redo history byte budget (estimated journal size, see estimate_bytes(CadTransaction)). The 100 step depth alone did not bound memory: one step that removes 1M entities kept ~2 GB. The oldest s... |
| `MAX_ENTITIES` | `std::size_t` | `1000000` | `nscad/include/nscad/policy.hpp:104` | 3 | Maximum number of entities in one document. Without it an array copy or explode could grow the entity table until the process runs out of memory. Adds beyond the limit are refused with KernelError:... |
| `MAX_CONSTRAINTS` | `std::size_t` | `MAX_ENTITIES` | `nscad/include/nscad/policy.hpp:107` | 3 | add_constraint refuses a constraint beyond it (InvalidConstraint), so save never writes a table load refuses. |
| `MAX_SIMPLE_CHECK_VERTICES` | `std::size_t` | `4096` | `nscad/include/nscad/policy.hpp:119` | 2 | Most vertices in one hatch boundary loop (outer loop or hole). Every loop is checked to be simple on add, edit, undo and load, and Polygon2D::is_simple_ignoring_zero_length_edges compares every pai... |
| `MAX_SAFE_INTEGRAL` | `double` | `9007199254740992.0` | `nscad/include/nscad/policy.hpp:146` | 10 | Largest magnitude that a double can represent as an integer exactly (2^53). Beyond this, doubles can no longer represent consecutive integers, so an integral conversion would silently lose informat... |
| `MAX_JSON_DEPTH` | `std::size_t` | `128` | `nscad/include/nscad/policy.hpp:210` | 3 | Maximum nesting depth of objects/arrays accepted by the JSON reader. Real .nscad files nest a few levels; this stays far below the wasm stack limit. |
| `MAX_DOCUMENT_BYTES` | `std::uint64_t` | `256ull * 1024ull * 1024ull` | `nscad/include/nscad/policy.hpp:213` | 4 | Maximum size in bytes of a .nscad document accepted by load/deserialize. |
| `MAX_JSON_VALUES` | `std::size_t` | `std::size_t{4} * 1024u * 1024u` | `nscad/include/nscad/policy.hpp:218` | 3 | Maximum number of JSON values (scalars + containers) in one document. Measured: 50k entities = 650k values; 4M allows ~300k entities and caps parser memory near 500 MB. |
| `MAX_ENTITY_ID` | `std::uint64_t` | `(std::uint64_t{1} << 53) - 1` | `nscad/include/nscad/policy.hpp:227` | 16 | Largest valid entity id: 2^53 - 1. A .nscad file stores ids as JSON numbers, which the reader (and every JavaScript consumer of the wasm build) holds as doubles; a double holds every integer up to ... |
| `MAX_SEMANTIC_KEY_BYTES` | `std::size_t` | `64` | `nscad/include/nscad/policy.hpp:231` | 2 | Opaque field records. The byte cap is an upper bound on a later extended-data payload, not a count of heap bytes. |
| `MAX_SEMANTIC_TEXT_BYTES` | `std::size_t` | `4096` | `nscad/include/nscad/policy.hpp:232` | 2 |  |
| `MAX_SEMANTIC_LIST_ITEMS` | `std::size_t` | `256` | `nscad/include/nscad/policy.hpp:233` | 3 |  |
| `MAX_SEMANTIC_FIELDS` | `std::size_t` | `64` | `nscad/include/nscad/policy.hpp:234` | 3 |  |
| `MAX_SEMANTIC_BYTES` | `std::size_t` | `8192` | `nscad/include/nscad/policy.hpp:235` | 9 |  |

## Layer 2 - Scale-Sensitive Tolerance Helpers (`src/internal/tolerance.hpp`)

| Helper Function | Call Count | Sample Call Sites |
|---|---|---|
| `detail::param_inside` | 1 | `nscad/src/edit/EditTrim.cpp:901` |
| `detail::param_before_start` | 1 | `nscad/src/edit/EditTrim.cpp:977` |
| `detail::param_after_end` | 1 | `nscad/src/edit/EditTrim.cpp:978` |
| `detail::param_on_segment` | 3 | `nscad/src/edit/EditTrim.cpp:119`, `nscad/src/edit/EditTrim.cpp:222`, `nscad/src/edit/EditTrim.cpp:458` |
| `detail::same_param` | 2 | `nscad/src/edit/EditTrim.cpp:301`, `nscad/src/edit/EditTrim.cpp:735` |
| `detail::arc_angle_tol` | 3 | `nscad/src/edit/EditTrim.cpp:139`, `nscad/src/edit/EditTrim.cpp:161`, `nscad/src/edit/EditTrim.cpp:864` |
| `detail::length_reaches` | 2 | `nscad/src/edit/EditFillet.cpp:57`, `nscad/src/edit/EditFillet.cpp:57` |

## Layer 3 - Local Numeric Thresholds & Error Bounds Outside `policy.hpp`

- `nscad/src/boolean/PolygonBoolean.cpp:650` ([boolean](../sources/mod-boolean.md)): `if (detail::exact::exact_range_ok(a1) && detail::exact::exact_range_ok(a2) &&`
- `nscad/src/boolean/PolygonBoolean.cpp:651` ([boolean](../sources/mod-boolean.md)): `detail::exact::exact_range_ok(b1) && detail::exact::exact_range_ok(b2)) {`
- `nscad/src/edit/EditOffset.cpp:99` ([edit](../sources/mod-edit.md)): `64.0 * std::numeric_limits<double>::epsilon() * magnitude);`
- `nscad/src/internal/angle_reduce.hpp:34` ([internal](../sources/mod-internal.md)): `if (!(std::abs(a) > 1048576.0)) {`
- `nscad/src/internal/exact_orient.hpp:59` ([internal](../sources/mod-internal.md)): `[[nodiscard]] inline bool exact_range_ok(const Point2D& p) noexcept {`
- `nscad/src/internal/exact_orient.hpp:72` ([internal](../sources/mod-internal.md)): `assert(exact_range_ok(a) && exact_range_ok(b) && exact_range_ok(c));`
- `nscad/src/internal/exact_orient.hpp:73` ([internal](../sources/mod-internal.md)): `const double eps = std::numeric_limits<double>::epsilon() / 2.0;`
- `nscad/src/internal/loop_width.hpp:60` ([internal](../sources/mod-internal.md)): `return std::ldexp(std::numeric_limits<double>::epsilon(), std::ilogb(max_abs));`
- `nscad/src/polygon/OffsetRings.cpp:79` ([polygon](../sources/mod-polygon.md)): `64.0 * std::numeric_limits<double>::epsilon() * magnitude);`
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
- `nscad/src/polygon/PolygonOffset.cpp:131` ([polygon](../sources/mod-polygon.md)): `64.0 * std::numeric_limits<double>::epsilon() * magnitude);`
- `nscad/src/polygon/PolygonOffset.cpp:916` ([polygon](../sources/mod-polygon.md)): `const double wide = snap + 16.0 * std::numeric_limits<double>::epsilon() *`

## All References by Constant

### `MAX_COORDINATE` (`1e8`) - 19 references

- `nscad/include/nscad/geometry.hpp:32` ([geometry](../sources/mod-geometry.md)) *(unqualified/local)*: `inline constexpr double MAX_COORDINATE = policy::MAX_COORDINATE;`
- `nscad/include/nscad/policy.hpp:17` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `inline constexpr double MAX_COORDINATE       = 1e8;`
- `nscad/include/nscad/policy.hpp:32` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `inline constexpr double ANGLE_ABS            = GEOMETRIC_EPS / MAX_COORDINATE;`
- `nscad/src/database/DatabaseValidation.cpp:38` ([database](../sources/mod-database.md)) *(unqualified/local)*: `if (std::abs(p.x) > MAX_COORDINATE || std::abs(p.y) > MAX_COORDINATE) {`
- `nscad/src/database/DatabaseValidation.cpp:49` ([database](../sources/mod-database.md)) *(unqualified/local)*: `if (r > MAX_COORDINATE) {`
- `nscad/src/database/DatabaseValidation.cpp:596` ([database](../sources/mod-database.md)) *(unqualified/local)*: `if (!(entity.text_height() >= 0.0 && entity.text_height() <= policy::MAX_COORDINATE)) {`
- `nscad/src/database/DatabaseValidation.cpp:611` ([database](../sources/mod-database.md)) *(unqualified/local)*: `std::abs(entity.major_axis().x) > MAX_COORDINATE || std::abs(entity.major_axis().y) > MAX_COORDINATE ||`
- `nscad/src/dimension/Dimension.cpp:38` ([dimension](../sources/mod-dimension.md)) *(unqualified/local)*: `return std::abs(p.x) <= policy::MAX_COORDINATE && std::abs(p.y) <= policy::MAX_COORDINATE;`
- `nscad/src/dimension/Dimension.cpp:63` ([dimension](../sources/mod-dimension.md)) *(unqualified/local)*: `const auto length_ok = [](double v) noexcept { return v >= 0.0 && v <= policy::MAX_COORDINATE; };`
- `nscad/src/edit/Grip.cpp:283` ([edit](../sources/mod-edit.md)) *(unqualified/local)*: `std::abs(new_pos.x) > policy::MAX_COORDINATE || std::abs(new_pos.y) > policy::MAX_COORDINATE) {`
- `nscad/src/internal/exact_orient.hpp:63` ([internal](../sources/mod-internal.md)) *(unqualified/local)*: `return std::isfinite(v) && a <= policy::MAX_COORDINATE && (std::fpclassify(v) == FP_ZERO || a >= tiny);`
- `nscad/src/polygon/PolygonOffset.cpp:917` ([polygon](../sources/mod-polygon.md)) *(unqualified/local)*: `policy::MAX_COORDINATE;`
- `nscad/src/polygon/PolygonValidate.cpp:202` ([polygon](../sources/mod-polygon.md)) *(unqualified/local)*: `if (std::abs(v.x) > policy::MAX_COORDINATE || std::abs(v.y) > policy::MAX_COORDINATE) {`
- `nscad/src/selection/Selection.cpp:180` ([selection](../sources/mod-selection.md)) *(unqualified/local)*: `std::abs(shifted.x) <= policy::MAX_COORDINATE &&`
- `nscad/src/selection/Selection.cpp:181` ([selection](../sources/mod-selection.md)) *(unqualified/local)*: `std::abs(shifted.y) <= policy::MAX_COORDINATE;`
- `nscad/src/selection/Selection.cpp:309` ([selection](../sources/mod-selection.md)) *(unqualified/local)*: `std::abs(p.x) <= policy::MAX_COORDINATE &&`
- `nscad/src/selection/Selection.cpp:310` ([selection](../sources/mod-selection.md)) *(unqualified/local)*: `std::abs(p.y) <= policy::MAX_COORDINATE;`
- `nscad/src/selection/Selection.cpp:328` ([selection](../sources/mod-selection.md)) *(unqualified/local)*: `std::abs(ent.major_axis().x) <= policy::MAX_COORDINATE &&`
- `nscad/src/selection/Selection.cpp:329` ([selection](../sources/mod-selection.md)) *(unqualified/local)*: `std::abs(ent.major_axis().y) <= policy::MAX_COORDINATE;`

### `MAX_DIM_PRECISION` (`6`) - 4 references

- `nscad/include/nscad/policy.hpp:22` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `inline constexpr std::uint8_t MAX_DIM_PRECISION = 6;`
- `nscad/src/database/DatabaseValidation.cpp:601` ([database](../sources/mod-database.md)) *(unqualified/local)*: `if (entity.dim_precision() > policy::MAX_DIM_PRECISION ||`
- `nscad/src/dimension/Dimension.cpp:71` ([dimension](../sources/mod-dimension.md)) *(unqualified/local)*: `if (precision > policy::MAX_DIM_PRECISION || detail::has_control_chars(unit_suffix)) {`
- `nscad/src/dimension/Dimension.cpp:93` ([dimension](../sources/mod-dimension.md)) *(unqualified/local)*: `const int prec = static_cast<int>(precision > policy::MAX_DIM_PRECISION ? policy::MAX_DIM_PRECISION : precision);`

### `GEOMETRIC_EPS` (`1e-6`) - 160 references

- `nscad/include/nscad/geometry.hpp:31` ([geometry](../sources/mod-geometry.md)) *(unqualified/local)*: `inline constexpr double GEOMETRIC_TOLERANCE = policy::GEOMETRIC_EPS;`
- `nscad/include/nscad/hatch.hpp:160` ([hatch](../sources/mod-hatch.md)) *(unqualified/local)*: `double tolerance = policy::GEOMETRIC_EPS) noexcept;`
- `nscad/include/nscad/policy.hpp:26` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `inline constexpr double GEOMETRIC_EPS        = 1e-6;   // 1 um coordinate comparison`
- `nscad/include/nscad/policy.hpp:32` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `inline constexpr double ANGLE_ABS            = GEOMETRIC_EPS / MAX_COORDINATE;`
- `nscad/include/nscad/policy.hpp:122` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `[[nodiscard]] inline bool nearly_equal(double a, double b, double eps = GEOMETRIC_EPS) noexcept {`
- `nscad/include/nscad/policy.hpp:126` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `[[nodiscard]] inline bool is_zero(double a, double eps = GEOMETRIC_EPS) noexcept {`
- `nscad/include/nscad/region.hpp:42` ([polygon](../sources/mod-polygon.md)) *(unqualified/local)*: `double tol = policy::GEOMETRIC_EPS) noexcept;`
- `nscad/src/block/BlockMath.cpp:59` ([block](../sources/mod-block.md)) *(unqualified/local)*: `if (alen > policy::GEOMETRIC_EPS) {`
- `nscad/src/block/BlockMath.cpp:78` ([block](../sources/mod-block.md)) *(unqualified/local)*: `const bool isotropic = s1 <= policy::GEOMETRIC_EPS ||`
- `nscad/src/block/BlockMath.cpp:99` ([block](../sources/mod-block.md)) *(unqualified/local)*: `return sv.s1 <= policy::GEOMETRIC_EPS || std::abs(sv.s1 - sv.s2) <= policy::PARALLEL_REL_TOL * sv.s1;`
- `nscad/src/boolean/PolygonBoolean.cpp:316` ([boolean](../sources/mod-boolean.md)) *(unqualified/local)*: `for (auto it = reps_by_x.lower_bound(p.x - policy::GEOMETRIC_EPS);`
- `nscad/src/boolean/PolygonBoolean.cpp:317` ([boolean](../sources/mod-boolean.md)) *(unqualified/local)*: `it != reps_by_x.end() && !(it->first > p.x + policy::GEOMETRIC_EPS); ++it) {`
- `nscad/src/boolean/PolygonBoolean.cpp:607` ([boolean](../sources/mod-boolean.md)) *(unqualified/local)*: `const double lo = std::min(a.x, b.x) - policy::GEOMETRIC_EPS;`
- `nscad/src/boolean/PolygonBoolean.cpp:608` ([boolean](../sources/mod-boolean.md)) *(unqualified/local)*: `const double hi = std::max(a.x, b.x) + policy::GEOMETRIC_EPS;`
- `nscad/src/boolean/PolygonBoolean.cpp:609` ([boolean](../sources/mod-boolean.md)) *(unqualified/local)*: `const double ylo = std::min(a.y, b.y) - policy::GEOMETRIC_EPS;`
- `nscad/src/boolean/PolygonBoolean.cpp:610` ([boolean](../sources/mod-boolean.md)) *(unqualified/local)*: `const double yhi = std::max(a.y, b.y) + policy::GEOMETRIC_EPS;`
- `nscad/src/boolean/PolygonBoolean.cpp:716` ([boolean](../sources/mod-boolean.md)) *(unqualified/local)*: `auto it = std::lower_bound(vertex_xs.begin(), vertex_xs.end(), p.x - policy::GEOMETRIC_EPS);`
- `nscad/src/boolean/PolygonBoolean.cpp:717` ([boolean](../sources/mod-boolean.md)) *(unqualified/local)*: `for (; it != vertex_xs.end() && !(*it > p.x + policy::GEOMETRIC_EPS); ++it) {`
- `nscad/src/boolean/PolygonBoolean.cpp:1465` ([boolean](../sources/mod-boolean.md)) *(unqualified/local)*: `if (!last->nearly_equals(loop[i], policy::GEOMETRIC_EPS)) {`
- `nscad/src/boolean/PolygonBoolean.cpp:1470` ([boolean](../sources/mod-boolean.md)) *(unqualified/local)*: `if (count > 1 && loop.front().nearly_equals(*last, policy::GEOMETRIC_EPS)) {`
- `nscad/src/boolean/PolygonBoolean.cpp:1553` ([boolean](../sources/mod-boolean.md)) *(unqualified/local)*: `const double cut = 2.0 * policy::GEOMETRIC_EPS + detail::placement_ulp(pts);`
- `nscad/src/boolean/PolygonBoolean.cpp:1728` ([boolean](../sources/mod-boolean.md)) *(unqualified/local)*: `const double cut = policy::GEOMETRIC_EPS + detail::placement_ulp(loop);`
- `nscad/src/constraint/Constraint.cpp:132` ([constraint](../sources/mod-constraint.md)) *(unqualified/local)*: `if (len_b < policy::GEOMETRIC_EPS) {`
- `nscad/src/constraint/Constraint.cpp:148` ([constraint](../sources/mod-constraint.md)) *(unqualified/local)*: `if (len_b < policy::GEOMETRIC_EPS) {`
- `nscad/src/constraint/Constraint.cpp:359` ([constraint](../sources/mod-constraint.md)) *(unqualified/local)*: `if (len_b < policy::GEOMETRIC_EPS) len_b = 1.0;`
- `nscad/src/constraint/Constraint.cpp:372` ([constraint](../sources/mod-constraint.md)) *(unqualified/local)*: `if (len_b < policy::GEOMETRIC_EPS) len_b = 1.0;`
- `nscad/src/constraint/Constraint.cpp:403` ([constraint](../sources/mod-constraint.md)) *(unqualified/local)*: `if (len_b < policy::GEOMETRIC_EPS) len_b = 1.0;`
- `nscad/src/constraint/Constraint.cpp:416` ([constraint](../sources/mod-constraint.md)) *(unqualified/local)*: `if (len_b < policy::GEOMETRIC_EPS) len_b = 1.0;`
- `nscad/src/database/DatabaseValidation.cpp:207` ([database](../sources/mod-database.md)) *(unqualified/local)*: `if (v.nearly_equals(a, policy::GEOMETRIC_EPS)) {`
- `nscad/src/database/DatabaseValidation.cpp:212` ([database](../sources/mod-database.md)) *(unqualified/local)*: `} else if (!v.nearly_equals(*b, policy::GEOMETRIC_EPS)) {`
- `nscad/src/database/DatabaseValidation.cpp:509` ([database](../sources/mod-database.md)) *(unqualified/local)*: `if (entity.start_pt().nearly_equals(entity.end_pt(), policy::GEOMETRIC_EPS)) {`
- `nscad/src/database/DatabaseValidation.cpp:664` ([database](../sources/mod-database.md)) *(unqualified/local)*: `if (entity.points()[i].distance_to(entity.points()[i + 1]) > policy::GEOMETRIC_EPS) span = true;`
- `nscad/src/dimension/Dimension.cpp:226` ([dimension](../sources/mod-dimension.md)) *(unqualified/local)*: `if (radius <= policy::GEOMETRIC_EPS) {`
- `nscad/src/dimension/Dimension.cpp:273` ([dimension](../sources/mod-dimension.md)) *(unqualified/local)*: `if (diam <= policy::GEOMETRIC_EPS) {`
- `nscad/src/dimension/Dimension.cpp:323` ([dimension](../sources/mod-dimension.md)) *(unqualified/local)*: `if (len1 <= policy::GEOMETRIC_EPS || len2 <= policy::GEOMETRIC_EPS || offset_radius <= policy::GEOMETRIC_EPS) {`
- `nscad/src/dimension/Dimension.cpp:745` ([dimension](../sources/mod-dimension.md)) *(unqualified/local)*: `if (dist > policy::GEOMETRIC_EPS) {`
- `nscad/src/dimension/Dimension.cpp:857` ([dimension](../sources/mod-dimension.md)) *(unqualified/local)*: `g.dim_line_start.distance_to(g.dim_line_end) > policy::GEOMETRIC_EPS ||`
- `nscad/src/dimension/Dimension.cpp:858` ([dimension](../sources/mod-dimension.md)) *(unqualified/local)*: `g.ext1_start.distance_to(g.ext1_end) > policy::GEOMETRIC_EPS;`
- `nscad/src/dimension/Dimension.cpp:893` ([dimension](../sources/mod-dimension.md)) *(unqualified/local)*: `if (span <= policy::GEOMETRIC_EPS || half * 2.0 >= span) {`
- `nscad/src/dimension/Dimension.cpp:914` ([dimension](../sources/mod-dimension.md)) *(unqualified/local)*: `if (to - from <= policy::GEOMETRIC_EPS) return;`
- `nscad/src/dimension/Dimension.cpp:926` ([dimension](../sources/mod-dimension.md)) *(unqualified/local)*: `if (g.ext1_start.distance_to(g.ext1_end) > policy::GEOMETRIC_EPS) {`
- `nscad/src/dimension/Dimension.cpp:934` ([dimension](../sources/mod-dimension.md)) *(unqualified/local)*: `if (g.ext2_start.distance_to(g.ext2_end) > policy::GEOMETRIC_EPS) {`
- `nscad/src/dimension/Dimension.cpp:942` ([dimension](../sources/mod-dimension.md)) *(unqualified/local)*: `if (g.tick1_start.distance_to(g.tick1_end) > policy::GEOMETRIC_EPS) {`
- `nscad/src/dimension/Dimension.cpp:950` ([dimension](../sources/mod-dimension.md)) *(unqualified/local)*: `if (g.tick2_start.distance_to(g.tick2_end) > policy::GEOMETRIC_EPS) {`
- `nscad/src/edit/EditOffset.cpp:43` ([edit](../sources/mod-edit.md)) *(unqualified/local)*: `if (len < policy::GEOMETRIC_EPS) return {0.0, 0.0};`
- `nscad/src/edit/EditOffset.cpp:172` ([edit](../sources/mod-edit.md)) *(unqualified/local)*: `const bool over = convex && std::abs(distance) > policy::GEOMETRIC_EPS &&`
- `nscad/src/edit/EditOffset.cpp:209` ([edit](../sources/mod-edit.md)) *(unqualified/local)*: `if (nrm.length_sq() < policy::GEOMETRIC_EPS) {`
- `nscad/src/edit/EditOffset.cpp:342` ([edit](../sources/mod-edit.md)) *(unqualified/local)*: `if (n.length_sq() < policy::GEOMETRIC_EPS) {`
- `nscad/src/edit/EditTrim.cpp:390` ([edit](../sources/mod-edit.md)) *(unqualified/local)*: `return s > policy::GEOMETRIC_EPS;`
- `nscad/src/edit/EditTrim.cpp:408` ([edit](../sources/mod-edit.md)) *(unqualified/local)*: `if (h.t <= policy::GEOMETRIC_EPS ||`
- `nscad/src/edit/EditTrim.cpp:409` ([edit](../sources/mod-edit.md)) *(unqualified/local)*: `(chain.closed && chain.total - h.t <= policy::GEOMETRIC_EPS)) {`
- `nscad/src/edit/EditTrim.cpp:414` ([edit](../sources/mod-edit.md)) *(unqualified/local)*: `if (!chain.closed && chain.total - h.t <= policy::GEOMETRIC_EPS) {`
- `nscad/src/edit/EditTrim.cpp:420` ([edit](../sources/mod-edit.md)) *(unqualified/local)*: `if (std::abs(h.t - e.s0) <= policy::GEOMETRIC_EPS) {`
- `nscad/src/edit/EditTrim.cpp:425` ([edit](../sources/mod-edit.md)) *(unqualified/local)*: `if (std::abs(h.t - e.s1) <= policy::GEOMETRIC_EPS) {`
- `nscad/src/edit/EditTrim.cpp:436` ([edit](../sources/mod-edit.md)) *(unqualified/local)*: `return std::abs(p.t - q.t) <= policy::GEOMETRIC_EPS;`
- `nscad/src/edit/EditTrim.cpp:439` ([edit](../sources/mod-edit.md)) *(unqualified/local)*: `hits.front().t + total - hits.back().t <= policy::GEOMETRIC_EPS) {`
- `nscad/src/edit/EditTrim.cpp:444` ([edit](../sources/mod-edit.md)) *(unqualified/local)*: `return h.t <= policy::GEOMETRIC_EPS || total - h.t <= policy::GEOMETRIC_EPS;`
- `nscad/src/edit/EditTrim.cpp:454` ([edit](../sources/mod-edit.md)) *(unqualified/local)*: `if (!(elen > policy::GEOMETRIC_EPS)) continue;`
- `nscad/src/edit/EditTrim.cpp:459` ([edit](../sources/mod-edit.md)) *(unqualified/local)*: `} else if (h.t * elen < -policy::GEOMETRIC_EPS ||`
- `nscad/src/edit/EditTrim.cpp:460` ([edit](../sources/mod-edit.md)) *(unqualified/local)*: `(h.t - 1.0) * elen > policy::GEOMETRIC_EPS) {`
- `nscad/src/edit/EditTrim.cpp:490` ([edit](../sources/mod-edit.md)) *(unqualified/local)*: `if (gap * scale <= policy::GEOMETRIC_EPS) return true;`
- `nscad/src/edit/EditTrim.cpp:505` ([edit](../sources/mod-edit.md)) *(unqualified/local)*: `if (before > policy::GEOMETRIC_EPS) {`
- `nscad/src/edit/EditTrim.cpp:507` ([edit](../sources/mod-edit.md)) *(unqualified/local)*: `} else if (after > policy::GEOMETRIC_EPS) {`
- `nscad/src/edit/EditTrim.cpp:531` ([edit](../sources/mod-edit.md)) *(unqualified/local)*: `if (std::abs(before.t - after.t) * unit <= policy::GEOMETRIC_EPS) return false;`
- `nscad/src/edit/EditTrim.cpp:534` ([edit](../sources/mod-edit.md)) *(unqualified/local)*: `if (removed * unit <= policy::GEOMETRIC_EPS) return false;`
- `nscad/src/edit/EditTrim.cpp:535` ([edit](../sources/mod-edit.md)) *(unqualified/local)*: `if ((total - removed) * unit <= policy::GEOMETRIC_EPS) return false;`
- `nscad/src/edit/EditTrim.cpp:591` ([edit](../sources/mod-edit.md)) *(unqualified/local)*: `if (s_hi - s_lo <= policy::GEOMETRIC_EPS) return local;`
- `nscad/src/edit/EditTrim.cpp:594` ([edit](../sources/mod-edit.md)) *(unqualified/local)*: `if (e.s1 - s_lo <= policy::GEOMETRIC_EPS) continue;`
- `nscad/src/edit/EditTrim.cpp:595` ([edit](../sources/mod-edit.md)) *(unqualified/local)*: `if (s_hi - e.s1 <= policy::GEOMETRIC_EPS) break;`
- `nscad/src/edit/EditTrim.cpp:598` ([edit](../sources/mod-edit.md)) *(unqualified/local)*: `if (local.back().s + policy::GEOMETRIC_EPS < s_hi) local.push_back(Sample{s_hi, p_hi});`
- `nscad/src/edit/EditTrim.cpp:607` ([edit](../sources/mod-edit.md)) *(unqualified/local)*: `if (tail.back().p.distance_to(head.front().p) <= policy::GEOMETRIC_EPS) i = 1;`
- `nscad/src/edit/EditTrim.cpp:631` ([edit](../sources/mod-edit.md)) *(unqualified/local)*: `if (f0 * elen <= policy::GEOMETRIC_EPS && (1.0 - f1) * elen <= policy::GEOMETRIC_EPS) {`
- `nscad/src/edit/EditTrim.cpp:649` ([edit](../sources/mod-edit.md)) *(unqualified/local)*: `if (s1 + policy::GEOMETRIC_EPS < s0) s0 = 0.0;`
- `nscad/src/edit/EditTrim.cpp:698` ([edit](../sources/mod-edit.md)) *(unqualified/local)*: `if (s1 - s0 <= policy::GEOMETRIC_EPS) return out;`
- `nscad/src/edit/EditTrim.cpp:699` ([edit](../sources/mod-edit.md)) *(unqualified/local)*: `const bool keep_left = s0 > policy::GEOMETRIC_EPS;`
- `nscad/src/edit/EditTrim.cpp:700` ([edit](../sources/mod-edit.md)) *(unqualified/local)*: `const bool keep_right = chain.total - s1 > policy::GEOMETRIC_EPS;`
- `nscad/src/edit/EditTrim.cpp:738` ([edit](../sources/mod-edit.md)) *(unqualified/local)*: `(hits.front().t + 1.0 - hits.back().t) * circ <= policy::GEOMETRIC_EPS) {`
- `nscad/src/edit/EditTrim.cpp:759` ([edit](../sources/mod-edit.md)) *(unqualified/local)*: `if (!(len > policy::GEOMETRIC_EPS)) return cut;`
- `nscad/src/edit/EditTrim.cpp:767` ([edit](../sources/mod-edit.md)) *(unqualified/local)*: `if ((cut.s1 - cut.s0) * len <= policy::GEOMETRIC_EPS) return cut;`
- `nscad/src/edit/EditTrim.cpp:768` ([edit](../sources/mod-edit.md)) *(unqualified/local)*: `cut.keep_left = cut.s0 * len > policy::GEOMETRIC_EPS;`
- `nscad/src/edit/EditTrim.cpp:769` ([edit](../sources/mod-edit.md)) *(unqualified/local)*: `cut.keep_right = (1.0 - cut.s1) * len > policy::GEOMETRIC_EPS;`
- `nscad/src/edit/EditTrim.cpp:830` ([edit](../sources/mod-edit.md)) *(unqualified/local)*: `if (from_center.length_sq() <= policy::GEOMETRIC_EPS * policy::GEOMETRIC_EPS) {`
- `nscad/src/edit/Grip.cpp:417` ([edit](../sources/mod-edit.md)) *(unqualified/local)*: `if (policy::is_zero(maj_len) || dist <= policy::GEOMETRIC_EPS) {`
- `nscad/src/edit/Grip.cpp:420` ([edit](../sources/mod-edit.md)) *(unqualified/local)*: `ent->axis_ratio() = std::clamp(dist / maj_len, policy::GEOMETRIC_EPS, 1.0);`
- `nscad/src/geometry/Entity.cpp:260` ([geometry](../sources/mod-geometry.md)) *(unqualified/local)*: `if (len <= policy::GEOMETRIC_EPS || arrow_size() <= policy::GEOMETRIC_EPS) return;`
- `nscad/src/geometry/Geometry.cpp:141` ([geometry](../sources/mod-geometry.md)) *(unqualified/local)*: `if (t >= -policy::GEOMETRIC_EPS && t <= 1.0 + policy::GEOMETRIC_EPS &&`
- `nscad/src/geometry/Geometry.cpp:142` ([geometry](../sources/mod-geometry.md)) *(unqualified/local)*: `u >= -policy::GEOMETRIC_EPS && u <= 1.0 + policy::GEOMETRIC_EPS) {`
- `nscad/src/geometry/Geometry.cpp:317` ([geometry](../sources/mod-geometry.md)) *(unqualified/local)*: `if (sagitta <= policy::GEOMETRIC_EPS) {`
- `nscad/src/geometry/Geometry.cpp:320` ([geometry](../sources/mod-geometry.md)) *(unqualified/local)*: `if (chord <= policy::GEOMETRIC_EPS) {`
- `nscad/src/geometry/Geometry.cpp:588` ([geometry](../sources/mod-geometry.md)) *(unqualified/local)*: `if (h > radius + policy::GEOMETRIC_EPS) {`
- `nscad/src/geometry/Geometry.cpp:592` ([geometry](../sources/mod-geometry.md)) *(unqualified/local)*: `if (2.0 * w <= policy::GEOMETRIC_EPS) {`
- `nscad/src/geometry/Geometry.cpp:621` ([geometry](../sources/mod-geometry.md)) *(unqualified/local)*: `if (dist < policy::GEOMETRIC_EPS) {`
- `nscad/src/geometry/Geometry.cpp:624` ([geometry](../sources/mod-geometry.md)) *(unqualified/local)*: `if (dist > r1 + r2 + policy::GEOMETRIC_EPS) {`
- `nscad/src/geometry/Geometry.cpp:627` ([geometry](../sources/mod-geometry.md)) *(unqualified/local)*: `if (dist < std::abs(r1 - r2) - policy::GEOMETRIC_EPS) {`
- `nscad/src/geometry/Geometry.cpp:639` ([geometry](../sources/mod-geometry.md)) *(unqualified/local)*: `if (2.0 * h <= policy::GEOMETRIC_EPS) {`
- `nscad/src/hatch/HatchEngine.cpp:185` ([hatch](../sources/mod-hatch.md)) *(unqualified/local)*: `if (!std::isfinite(hk.scale) || hk.scale <= policy::GEOMETRIC_EPS) {`
- `nscad/src/hatch/HatchEngine.cpp:219` ([hatch](../sources/mod-hatch.md)) *(unqualified/local)*: `if (spacing <= policy::GEOMETRIC_EPS) {`
- `nscad/src/hatch/HatchEngine.cpp:274` ([hatch](../sources/mod-hatch.md)) *(unqualified/local)*: `if (!policy::checked_ceil_to_int64((y_min - policy::GEOMETRIC_EPS - base_y) / spacing, k_start) ||`
- `nscad/src/hatch/HatchEngine.cpp:275` ([hatch](../sources/mod-hatch.md)) *(unqualified/local)*: `!policy::checked_floor_to_int64((y_max + policy::GEOMETRIC_EPS - base_y) / spacing, k_end)) {`
- `nscad/src/hatch/HatchEngine.cpp:321` ([hatch](../sources/mod-hatch.md)) *(unqualified/local)*: `if (scan_y < y_min - policy::GEOMETRIC_EPS || scan_y > y_max + policy::GEOMETRIC_EPS) {`
- `nscad/src/hatch/HatchEngine.cpp:355` ([hatch](../sources/mod-hatch.md)) *(unqualified/local)*: `if (x_end - x_start <= policy::GEOMETRIC_EPS) {`
- `nscad/src/hatch/HatchLoops.cpp:36` ([hatch](../sources/mod-hatch.md)) *(unqualified/local)*: `Geometry::distance_to_segment(p1, q1, q2) <= policy::GEOMETRIC_EPS ||`
- `nscad/src/hatch/HatchLoops.cpp:37` ([hatch](../sources/mod-hatch.md)) *(unqualified/local)*: `Geometry::distance_to_segment(q1, p1, p2) <= policy::GEOMETRIC_EPS) {`
- `nscad/src/hatch/HatchLoops.cpp:54` ([hatch](../sources/mod-hatch.md)) *(unqualified/local)*: `while (i < n && Geometry::distance(given[(i + k) % n], want[i]) <= policy::GEOMETRIC_EPS) ++i;`
- `nscad/src/internal/edit_guards.hpp:34` ([internal](../sources/mod-internal.md)) *(unqualified/local)*: `if (e.start_pt().nearly_equals(e.end_pt(), policy::GEOMETRIC_EPS)) return KernelError::DegenerateLine;`
- `nscad/src/internal/loop_width.hpp:65` ([internal](../sources/mod-internal.md)) *(unqualified/local)*: `const double cut = 2.0 * policy::GEOMETRIC_EPS + placement_ulp(loop);`
- `nscad/src/internal/polygon_boolean_internal.hpp:81` ([internal](../sources/mod-internal.md)) *(unqualified/local)*: `const double eps = policy::GEOMETRIC_EPS;`
- `nscad/src/internal/polygon_boolean_internal.hpp:92` ([internal](../sources/mod-internal.md)) *(unqualified/local)*: `const double eps = policy::GEOMETRIC_EPS;`
- `nscad/src/internal/polygon_boolean_internal.hpp:138` ([internal](../sources/mod-internal.md)) *(unqualified/local)*: `const double eps_sq = policy::GEOMETRIC_EPS * policy::GEOMETRIC_EPS;`
- `nscad/src/internal/tolerance.hpp:19` ([internal](../sources/mod-internal.md)) *(unqualified/local)*: `return t * len > policy::GEOMETRIC_EPS && (1.0 - t) * len > policy::GEOMETRIC_EPS;`
- `nscad/src/internal/tolerance.hpp:24` ([internal](../sources/mod-internal.md)) *(unqualified/local)*: `return -t * len > policy::GEOMETRIC_EPS;`
- `nscad/src/internal/tolerance.hpp:29` ([internal](../sources/mod-internal.md)) *(unqualified/local)*: `return (t - 1.0) * len > policy::GEOMETRIC_EPS;`
- `nscad/src/internal/tolerance.hpp:34` ([internal](../sources/mod-internal.md)) *(unqualified/local)*: `return -s * len <= policy::GEOMETRIC_EPS && (s - 1.0) * len <= policy::GEOMETRIC_EPS;`
- `nscad/src/internal/tolerance.hpp:39` ([internal](../sources/mod-internal.md)) *(unqualified/local)*: `return std::abs(t1 - t2) * len <= policy::GEOMETRIC_EPS;`
- `nscad/src/internal/tolerance.hpp:55` ([internal](../sources/mod-internal.md)) *(unqualified/local)*: `return std::max(policy::ANGLE_ABS, policy::GEOMETRIC_EPS / r);`
- `nscad/src/internal/tolerance.hpp:61` ([internal](../sources/mod-internal.md)) *(unqualified/local)*: `return far >= need - policy::GEOMETRIC_EPS;`
- `nscad/src/polygon/OffsetRings.cpp:351` ([polygon](../sources/mod-polygon.md)) *(unqualified/local)*: `box.expand(Point2D{box.min_pt.x - policy::GEOMETRIC_EPS, box.min_pt.y - policy::GEOMETRIC_EPS});`
- `nscad/src/polygon/OffsetRings.cpp:352` ([polygon](../sources/mod-polygon.md)) *(unqualified/local)*: `box.expand(Point2D{box.max_pt.x + policy::GEOMETRIC_EPS, box.max_pt.y + policy::GEOMETRIC_EPS});`
- `nscad/src/polygon/OffsetRings.cpp:626` ([polygon](../sources/mod-polygon.md)) *(unqualified/local)*: `const double band = std::max(construction_slack(ring, ring_src), policy::GEOMETRIC_EPS);`
- `nscad/src/polygon/OffsetRings.cpp:671` ([polygon](../sources/mod-polygon.md)) *(unqualified/local)*: `if (!std::isfinite(distance) || !(std::abs(distance) > policy::GEOMETRIC_EPS)) {`
- `nscad/src/polygon/OffsetRingsCheck.cpp:358` ([polygon](../sources/mod-polygon.md)) *(unqualified/local)*: `const double target = std::abs(distance) - policy::GEOMETRIC_EPS;`
- `nscad/src/polygon/PolygonOffset.cpp:69` ([polygon](../sources/mod-polygon.md)) *(unqualified/local)*: `return policy::GEOMETRIC_EPS * (1.0 + policy::PARALLEL_REL_TOL);`
- `nscad/src/polygon/PolygonOffset.cpp:87` ([polygon](../sources/mod-polygon.md)) *(unqualified/local)*: `if (!(incoming_len > policy::GEOMETRIC_EPS) || !(outgoing_len > policy::GEOMETRIC_EPS)) {`
- `nscad/src/polygon/PolygonOffset.cpp:97` ([polygon](../sources/mod-polygon.md)) *(unqualified/local)*: `return a.distance_to_sq(b) <= policy::GEOMETRIC_EPS * policy::GEOMETRIC_EPS;`
- `nscad/src/polygon/PolygonOffset.cpp:253` ([polygon](../sources/mod-polygon.md)) *(unqualified/local)*: `if (len > policy::GEOMETRIC_EPS) {`
- `nscad/src/polygon/PolygonOffset.cpp:355` ([polygon](../sources/mod-polygon.md)) *(unqualified/local)*: `const bool over = own_ok && max_d > policy::GEOMETRIC_EPS &&`
- `nscad/src/polygon/PolygonOffset.cpp:367` ([polygon](../sources/mod-polygon.md)) *(unqualified/local)*: `} else if (intersected && own_ok && min_d > policy::GEOMETRIC_EPS &&`
- `nscad/src/polygon/PolygonOffset.cpp:376` ([polygon](../sources/mod-polygon.md)) *(unqualified/local)*: `} else if (!intersected && own_ok && min_d > policy::GEOMETRIC_EPS) {`
- `nscad/src/polygon/PolygonOffset.cpp:413` ([polygon](../sources/mod-polygon.md)) *(unqualified/local)*: `-1.0 + policy::GEOMETRIC_EPS ||`
- `nscad/src/polygon/PolygonOffset.cpp:416` ([polygon](../sources/mod-polygon.md)) *(unqualified/local)*: `1.0 - policy::GEOMETRIC_EPS))) {`
- `nscad/src/polygon/PolygonOffset.cpp:577` ([polygon](../sources/mod-polygon.md)) *(unqualified/local)*: `if (!(elen > policy::GEOMETRIC_EPS)) {`
- `nscad/src/polygon/PolygonOffset.cpp:621` ([polygon](../sources/mod-polygon.md)) *(unqualified/local)*: `disp.dot(in.lines[a0].normal) < -policy::GEOMETRIC_EPS &&`
- `nscad/src/polygon/PolygonOffset.cpp:622` ([polygon](../sources/mod-polygon.md)) *(unqualified/local)*: `disp.dot(in.lines[b].normal) > policy::GEOMETRIC_EPS;`
- `nscad/src/polygon/PolygonOffset.cpp:895` ([polygon](../sources/mod-polygon.md)) *(unqualified/local)*: `if (ad > policy::GEOMETRIC_EPS) {`
- `nscad/src/polygon/PolygonSlice.cpp:33` ([polygon](../sources/mod-polygon.md)) *(unqualified/local)*: `if (p1.nearly_equals(p2, policy::GEOMETRIC_EPS)) {`
- `nscad/src/polygon/PolygonSlice.cpp:42` ([polygon](../sources/mod-polygon.md)) *(unqualified/local)*: `if (dir_len < policy::GEOMETRIC_EPS) {`
- `nscad/src/polygon/PolygonSlice.cpp:53` ([polygon](../sources/mod-polygon.md)) *(unqualified/local)*: `if (dists[i] > policy::GEOMETRIC_EPS) has_pos = true;`
- `nscad/src/polygon/PolygonSlice.cpp:54` ([polygon](../sources/mod-polygon.md)) *(unqualified/local)*: `if (dists[i] < -policy::GEOMETRIC_EPS) has_neg = true;`
- `nscad/src/polygon/PolygonSlice.cpp:71` ([polygon](../sources/mod-polygon.md)) *(unqualified/local)*: `const bool c_in = keep_positive ? (dc >= -policy::GEOMETRIC_EPS) : (dc <= policy::GEOMETRIC_EPS);`
- `nscad/src/polygon/PolygonSlice.cpp:72` ([polygon](../sources/mod-polygon.md)) *(unqualified/local)*: `const bool n_in = keep_positive ? (dn >= -policy::GEOMETRIC_EPS) : (dn <= policy::GEOMETRIC_EPS);`
- `nscad/src/polygon/PolygonValidate.cpp:45` ([polygon](../sources/mod-polygon.md)) *(unqualified/local)*: `const double eps = policy::GEOMETRIC_EPS;`
- `nscad/src/polygon/PolygonValidate.cpp:73` ([polygon](../sources/mod-polygon.md)) *(unqualified/local)*: `const double eps = policy::GEOMETRIC_EPS;`
- `nscad/src/polygon/PolygonValidate.cpp:218` ([polygon](../sources/mod-polygon.md)) *(unqualified/local)*: `if (!last_kept->nearly_equals(v, policy::GEOMETRIC_EPS)) {`
- `nscad/src/polygon/PolygonValidate.cpp:225` ([polygon](../sources/mod-polygon.md)) *(unqualified/local)*: `vertices.front().nearly_equals(*last_kept, policy::GEOMETRIC_EPS)) {`
- `nscad/src/selection/Selection.cpp:687` ([selection](../sources/mod-selection.md)) *(unqualified/local)*: `if (linear > policy::GEOMETRIC_EPS) {`
- `nscad/src/snap/SnapEngine.cpp:74` ([snap](../sources/mod-snap.md)) *(unqualified/local)*: `if (dist < best.distance - policy::GEOMETRIC_EPS) {`
- `nscad/src/snap/SnapEngine.cpp:79` ([snap](../sources/mod-snap.md)) *(unqualified/local)*: `} else if (std::abs(dist - best.distance) <= policy::GEOMETRIC_EPS) {`
- `nscad/src/snap/SnapEngine.cpp:108` ([snap](../sources/mod-snap.md)) *(unqualified/local)*: `bool point_on_segment(const Point2D& p, const Point2D& a, const Point2D& b, double eps = policy::GEOMETRIC_EPS) noexcept {`
- `nscad/src/snap/SnapEngine.cpp:324` ([snap](../sources/mod-snap.md)) *(unqualified/local)*: `if (d > policy::GEOMETRIC_EPS) {`
- `nscad/src/snap/SnapEngine.cpp:365` ([snap](../sources/mod-snap.md)) *(unqualified/local)*: `if (d > policy::GEOMETRIC_EPS) {`
- `nscad/src/snap/SnapEngine.cpp:397` ([snap](../sources/mod-snap.md)) *(unqualified/local)*: `const double near_radius = tolerance_ + 2.0 * policy::GEOMETRIC_EPS;`
- `nscad/src/snap/SnapEngine.cpp:619` ([snap](../sources/mod-snap.md)) *(unqualified/local)*: `if (len <= policy::GEOMETRIC_EPS) return base;`
- `nscad/src/snap/SnapEngine.cpp:632` ([snap](../sources/mod-snap.md)) *(unqualified/local)*: `if (!std::isfinite(spacing) || spacing <= policy::GEOMETRIC_EPS) return cursor;`
- `nscad/src/snap/SnapEngine.cpp:644` ([snap](../sources/mod-snap.md)) *(unqualified/local)*: `if (!std::isfinite(entity.radius()) || entity.radius() <= policy::GEOMETRIC_EPS) return result;`
- `nscad/src/snap/SnapEngine.cpp:654` ([snap](../sources/mod-snap.md)) *(unqualified/local)*: `if (cursor_d <= policy::GEOMETRIC_EPS ||`
- `nscad/src/snap/SnapEngine.cpp:666` ([snap](../sources/mod-snap.md)) *(unqualified/local)*: `if (d <= entity.radius() + policy::GEOMETRIC_EPS) return result;`
- `nscad/src/text/Leader.cpp:20` ([text](../sources/mod-text.md)) *(unqualified/local)*: `if (a.distance_to(b) <= policy::GEOMETRIC_EPS) return;`
- `nscad/src/text/Leader.cpp:33` ([text](../sources/mod-text.md)) *(unqualified/local)*: `if (len <= policy::GEOMETRIC_EPS || size <= policy::GEOMETRIC_EPS) return;`
- `nscad/src/text/MText.cpp:70` ([text](../sources/mod-text.md)) *(unqualified/local)*: `if (width > policy::GEOMETRIC_EPS && char_w > policy::GEOMETRIC_EPS) {`
- `nscad/src/text/MText.cpp:78` ([text](../sources/mod-text.md)) *(unqualified/local)*: `if (policy::checked_floor_to_size((width + policy::GEOMETRIC_EPS) / char_w, converted)) {`

### `ANGLE_EPS` (`1e-9`) - 20 references

- `nscad/include/nscad/geometry.hpp:30` ([geometry](../sources/mod-geometry.md)) *(unqualified/local)*: `inline constexpr double EPSILON = policy::ANGLE_EPS;`
- `nscad/include/nscad/policy.hpp:27` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `inline constexpr double ANGLE_EPS            = 1e-9;   // ~5.73e-8 deg (~0.000000057 deg) angular resolution`
- `nscad/src/block/BlockMath.cpp:193` ([block](../sources/mod-block.md)) *(unqualified/local)*: `if (angle > PI * 0.5 + policy::ANGLE_EPS) {`
- `nscad/src/block/BlockMath.cpp:195` ([block](../sources/mod-block.md)) *(unqualified/local)*: `} else if (angle < -PI * 0.5 - policy::ANGLE_EPS) {`
- `nscad/src/database/DatabaseValidation.cpp:72` ([database](../sources/mod-database.md)) *(unqualified/local)*: `if (span < policy::ANGLE_EPS) {`
- `nscad/src/edit/EditFillet.cpp:73` ([edit](../sources/mod-edit.md)) *(unqualified/local)*: `if (phi < policy::ANGLE_EPS || phi > PI - policy::ANGLE_EPS) {`
- `nscad/src/edit/EditOffset.cpp:98` ([edit](../sources/mod-edit.md)) *(unqualified/local)*: `const double slack = std::max(policy::ANGLE_EPS,`
- `nscad/src/geometry/Entity.cpp:63` ([geometry](../sources/mod-geometry.md)) *(unqualified/local)*: `if (span < policy::ANGLE_EPS) {`
- `nscad/src/geometry/Entity.cpp:203` ([geometry](../sources/mod-geometry.md)) *(unqualified/local)*: `if (span < policy::ANGLE_EPS || span >= TWO_PI - policy::ANGLE_EPS) {`
- `nscad/src/geometry/Geometry.cpp:565` ([geometry](../sources/mod-geometry.md)) *(unqualified/local)*: `return cur <= span + policy::ANGLE_EPS || cur >= TWO_PI - policy::ANGLE_EPS;`
- `nscad/src/internal/text_angle.hpp:33` ([internal](../sources/mod-internal.md)) *(unqualified/local)*: `if (theta > PI * 0.5 + policy::ANGLE_EPS) {`
- `nscad/src/internal/text_angle.hpp:36` ([internal](../sources/mod-internal.md)) *(unqualified/local)*: `if (theta <= -PI * 0.5 + policy::ANGLE_EPS) {`
- `nscad/src/polygon/OffsetRings.cpp:78` ([polygon](../sources/mod-polygon.md)) *(unqualified/local)*: `return std::max(policy::ANGLE_EPS,`
- `nscad/src/polygon/PolygonOffset.cpp:130` ([polygon](../sources/mod-polygon.md)) *(unqualified/local)*: `const double slack = std::max(policy::ANGLE_EPS,`
- `nscad/src/polygon/PolygonOffset.cpp:368` ([polygon](../sources/mod-polygon.md)) *(unqualified/local)*: `gap < min_d - policy::ANGLE_EPS) {`
- `nscad/src/snap/SnapEngine.cpp:591` ([snap](../sources/mod-snap.md)) *(unqualified/local)*: `return rel <= span + policy::ANGLE_EPS;`
- `nscad/src/snap/SnapEngine.cpp:616` ([snap](../sources/mod-snap.md)) *(unqualified/local)*: `if (!std::isfinite(increment) || increment <= policy::ANGLE_EPS) return cursor;`
- `nscad/src/text/Leader.cpp:52` ([text](../sources/mod-text.md)) *(unqualified/local)*: `const bool flip = angle > PI * 0.5 + policy::ANGLE_EPS || angle < -PI * 0.5 - policy::ANGLE_EPS;`
- `nscad/src/text/Leader.cpp:53` ([text](../sources/mod-text.md)) *(unqualified/local)*: `if (angle > PI * 0.5 + policy::ANGLE_EPS) angle -= PI;`
- `nscad/src/text/Leader.cpp:54` ([text](../sources/mod-text.md)) *(unqualified/local)*: `else if (angle < -PI * 0.5 - policy::ANGLE_EPS) angle += PI;`

### `ANGLE_ABS` (`GEOMETRIC_EPS / MAX_COORDINATE`) - 2 references

- `nscad/include/nscad/policy.hpp:32` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `inline constexpr double ANGLE_ABS            = GEOMETRIC_EPS / MAX_COORDINATE;`
- `nscad/src/internal/tolerance.hpp:55` ([internal](../sources/mod-internal.md)) *(unqualified/local)*: `return std::max(policy::ANGLE_ABS, policy::GEOMETRIC_EPS / r);`

### `PARALLEL_REL_TOL` (`1e-7`) - 12 references

- `nscad/include/nscad/policy.hpp:33` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `inline constexpr double PARALLEL_REL_TOL     = 1e-7;   // Scale-aware parallelism relative tolerance`
- `nscad/src/block/BlockMath.cpp:79` ([block](../sources/mod-block.md)) *(unqualified/local)*: `std::abs(s1 - s2) <= policy::PARALLEL_REL_TOL * s1;`
- `nscad/src/block/BlockMath.cpp:99` ([block](../sources/mod-block.md)) *(unqualified/local)*: `return sv.s1 <= policy::GEOMETRIC_EPS || std::abs(sv.s1 - sv.s2) <= policy::PARALLEL_REL_TOL * sv.s1;`
- `nscad/src/edit/EditTrim.cpp:112` ([edit](../sources/mod-edit.md)) *(unqualified/local)*: `if (std::abs(det) <= policy::PARALLEL_REL_TOL * d1.length() * d2.length()) {`
- `nscad/src/geometry/Geometry.cpp:24` ([geometry](../sources/mod-geometry.md)) *(unqualified/local)*: `inline constexpr double PARALLEL_REL_TOL = policy::PARALLEL_REL_TOL;`
- `nscad/src/geometry/Geometry.cpp:107` ([geometry](../sources/mod-geometry.md)) *(unqualified/local)*: `if (std::abs(det) <= PARALLEL_REL_TOL * d1.length() * d2.length()) {`
- `nscad/src/geometry/Geometry.cpp:133` ([geometry](../sources/mod-geometry.md)) *(unqualified/local)*: `if (std::abs(det) <= PARALLEL_REL_TOL * d1.length() * d2.length()) {`
- `nscad/src/geometry/Geometry.cpp:165` ([geometry](../sources/mod-geometry.md)) *(unqualified/local)*: `if (std::abs(d1.cross(d2)) > PARALLEL_REL_TOL * len1 * len2) {`
- `nscad/src/polygon/OffsetRings.cpp:523` ([polygon](../sources/mod-polygon.md)) *(unqualified/local)*: `if (!(u.dot(su) > 0.0) || std::abs(u.cross(su)) > policy::PARALLEL_REL_TOL) {`
- `nscad/src/polygon/PolygonOffset.cpp:63` ([polygon](../sources/mod-polygon.md)) *(unqualified/local)*: `return std::abs(a.cross(b)) <= policy::PARALLEL_REL_TOL * scale;`
- `nscad/src/polygon/PolygonOffset.cpp:69` ([polygon](../sources/mod-polygon.md)) *(unqualified/local)*: `return policy::GEOMETRIC_EPS * (1.0 + policy::PARALLEL_REL_TOL);`
- `nscad/src/selection/Selection.cpp:415` ([selection](../sources/mod-selection.md)) *(unqualified/local)*: `if (!std::isfinite(rel) || rel > policy::PARALLEL_REL_TOL) {`

### `MIN_LEN_SQ` (`1e-12`) - 28 references

- `nscad/include/nscad/policy.hpp:34` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `inline constexpr double MIN_LEN_SQ           = 1e-12;  // Degenerate collapsed edge squared length floor`
- `nscad/src/constraint/Constraint.cpp:127` ([constraint](../sources/mod-constraint.md)) *(unqualified/local)*: `if (c.anchor_a.length_sq() < policy::MIN_LEN_SQ) {`
- `nscad/src/constraint/Constraint.cpp:143` ([constraint](../sources/mod-constraint.md)) *(unqualified/local)*: `if (c.anchor_a.length_sq() < policy::MIN_LEN_SQ) {`
- `nscad/src/constraint/Constraint.cpp:163` ([constraint](../sources/mod-constraint.md)) *(unqualified/local)*: `Point2D u = (v.length_sq() <= policy::MIN_LEN_SQ) ? Point2D{1.0, 0.0} : v.normalized();`
- `nscad/src/constraint/Constraint.cpp:352` ([constraint](../sources/mod-constraint.md)) *(unqualified/local)*: `if (dir_a.length_sq() < policy::MIN_LEN_SQ) {`
- `nscad/src/constraint/Constraint.cpp:366` ([constraint](../sources/mod-constraint.md)) *(unqualified/local)*: `if (c.anchor_a.length_sq() < policy::MIN_LEN_SQ) {`
- `nscad/src/constraint/Constraint.cpp:396` ([constraint](../sources/mod-constraint.md)) *(unqualified/local)*: `if (dir_a.length_sq() < policy::MIN_LEN_SQ) {`
- `nscad/src/constraint/Constraint.cpp:410` ([constraint](../sources/mod-constraint.md)) *(unqualified/local)*: `if (c.anchor_a.length_sq() < policy::MIN_LEN_SQ) {`
- `nscad/src/constraint/Constraint.cpp:437` ([constraint](../sources/mod-constraint.md)) *(unqualified/local)*: `const Point2D u = (v.length_sq() <= policy::MIN_LEN_SQ) ? Point2D{1.0, 0.0} : v.normalized();`
- `nscad/src/constraint/Constraint.cpp:449` ([constraint](../sources/mod-constraint.md)) *(unqualified/local)*: `const Point2D u = (v.length_sq() <= policy::MIN_LEN_SQ) ? Point2D{1.0, 0.0} : v.normalized();`
- `nscad/src/constraint/Constraint.cpp:457` ([constraint](../sources/mod-constraint.md)) *(unqualified/local)*: `const Point2D u = (v.length_sq() <= policy::MIN_LEN_SQ) ? Point2D{1.0, 0.0} : v.normalized();`
- `nscad/src/database/DatabaseValidation.cpp:193` ([database](../sources/mod-database.md)) *(unqualified/local)*: `if ((p - pts.front()).length_sq() >= policy::MIN_LEN_SQ) {`
- `nscad/src/edit/EditFillet.cpp:42` ([edit](../sources/mod-edit.md)) *(unqualified/local)*: `if (u.length_sq() < policy::MIN_LEN_SQ || v.length_sq() < policy::MIN_LEN_SQ) {`
- `nscad/src/edit/EditOffset.cpp:256` ([edit](../sources/mod-edit.md)) *(unqualified/local)*: `if (dot <= 0.0 || off.length_sq() < policy::MIN_LEN_SQ) {`
- `nscad/src/edit/EditTrim.cpp:98` ([edit](../sources/mod-edit.md)) *(unqualified/local)*: `if (len2 < policy::MIN_LEN_SQ) return 0.0;`
- `nscad/src/edit/EditTrim.cpp:966` ([edit](../sources/mod-edit.md)) *(unqualified/local)*: `if ((b - a).length_sq() < policy::MIN_LEN_SQ) {`
- `nscad/src/geometry/Geometry.cpp:578` ([geometry](../sources/mod-geometry.md)) *(unqualified/local)*: `if (a < policy::MIN_LEN_SQ) return false;`
- `nscad/src/polygon/Polygon.cpp:79` ([polygon](../sources/mod-polygon.md)) *(unqualified/local)*: `return signed_area() > policy::MIN_LEN_SQ;`
- `nscad/src/polygon/Polygon.cpp:83` ([polygon](../sources/mod-polygon.md)) *(unqualified/local)*: `if (signed_area() < -policy::MIN_LEN_SQ) {`
- `nscad/src/polygon/Polygon.cpp:97` ([polygon](../sources/mod-polygon.md)) *(unqualified/local)*: `if (policy::is_zero(sa, policy::MIN_LEN_SQ)) {`
- `nscad/src/polygon/PolygonOffset.cpp:523` ([polygon](../sources/mod-polygon.md)) *(unqualified/local)*: `if (dot <= 0.0 || len_sq < policy::MIN_LEN_SQ) {`
- `nscad/src/polygon/PolygonOffset.cpp:869` ([polygon](../sources/mod-polygon.md)) *(unqualified/local)*: `if (state.result.signed_area() <= policy::MIN_LEN_SQ || !state.result.is_simple()) {`
- `nscad/src/polygon/PolygonSlice.cpp:91` ([polygon](../sources/mod-polygon.md)) *(unqualified/local)*: `if (cleaned.empty() || cleaned.back().distance_to_sq(pt) > policy::MIN_LEN_SQ) {`
- `nscad/src/polygon/PolygonSlice.cpp:95` ([polygon](../sources/mod-polygon.md)) *(unqualified/local)*: `if (cleaned.size() > 1 && cleaned.front().distance_to_sq(cleaned.back()) <= policy::MIN_LEN_SQ) {`
- `nscad/src/polygon/PolygonSlice.cpp:100` ([polygon](../sources/mod-polygon.md)) *(unqualified/local)*: `if (poly.size() >= 3 && poly.area() > policy::MIN_LEN_SQ) {`
- `nscad/src/polygon/PolygonValidate.cpp:83` ([polygon](../sources/mod-polygon.md)) *(unqualified/local)*: `return (next - pts[i]).length_sq() < policy::MIN_LEN_SQ;`
- `nscad/src/selection/Selection.cpp:465` ([selection](../sources/mod-selection.md)) *(unqualified/local)*: `if (dx * dx + dy * dy > policy::MIN_LEN_SQ) {`
- `nscad/src/snap/SnapEngine.cpp:92` ([snap](../sources/mod-snap.md)) *(unqualified/local)*: `if (len_sq < policy::MIN_LEN_SQ) {`

### `DET_EPS` (`1e-12`) - 2 references

- `nscad/include/nscad/policy.hpp:40` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `inline constexpr double DET_EPS               = 1e-12;`
- `nscad/include/nscad/transform2d.hpp:114` ([geometry](../sources/mod-geometry.md)) *(unqualified/local)*: `[[nodiscard]] bool is_invertible(double eps = policy::DET_EPS) const noexcept {`

### `AREA_EPS` (`1e-5`) - 3 references

- `nscad/include/nscad/policy.hpp:41` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `inline constexpr double AREA_EPS              = 1e-5;   // Minimal non-degenerate polygon area threshold`
- `nscad/src/selection/SpatialIndex.cpp:141` ([selection](../sources/mod-selection.md)) *(unqualified/local)*: `prefer_old = (d1 < d2) || (policy::nearly_equal(d1, d2, policy::AREA_EPS) && calc_area(old_node->bounds) < calc_area(new_sibling->bounds));`
- `nscad/src/selection/SpatialIndex.cpp:176` ([selection](../sources/mod-selection.md)) *(unqualified/local)*: `if (enlarge < min_enlarge || (policy::nearly_equal(enlarge, min_enlarge, policy::AREA_EPS) && area < min_area)) {`

### `DENOM_EPS` (`1e-15`) - 3 references

- `nscad/include/nscad/policy.hpp:42` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `inline constexpr double DENOM_EPS             = 1e-15;  // Denominator near-zero floor for clipping and serializing`
- `nscad/src/polygon/PolygonSlice.cpp:78` ([polygon](../sources/mod-polygon.md)) *(unqualified/local)*: `const double t = (std::abs(denom) > policy::DENOM_EPS) ? (dc / denom) : 0.5;`
- `nscad/src/polygon/PolygonSlice.cpp:82` ([polygon](../sources/mod-polygon.md)) *(unqualified/local)*: `const double t = (std::abs(denom) > policy::DENOM_EPS) ? (dc / denom) : 0.5;`

### `UNDERFLOW_EPS` (`1e-300`) - 2 references

- `nscad/include/nscad/policy.hpp:43` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `inline constexpr double UNDERFLOW_EPS         = 1e-300; // Subnormal underflow guard for numerical algorithms`
- `nscad/src/block/BlockMath.cpp:53` ([block](../sources/mod-block.md)) *(unqualified/local)*: `if (!(std::abs(e12) > policy::UNDERFLOW_EPS)) {`

### `INV_SQRT_2` (`0.70710678118654752440`) - 4 references

- `nscad/include/nscad/policy.hpp:45` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `inline constexpr double INV_SQRT_2         = 0.70710678118654752440; // 1/sqrt(2): oblique dimension tick direction`
- `nscad/src/dimension/Dimension.cpp:159` ([dimension](../sources/mod-dimension.md)) *(unqualified/local)*: `const Point2D tick_vec = (u + n) * (style.tick_size * policy::INV_SQRT_2);`
- `nscad/src/dimension/Dimension.cpp:240` ([dimension](../sources/mod-dimension.md)) *(unqualified/local)*: `const Point2D tick_vec = (u + n) * (style.tick_size * policy::INV_SQRT_2);`
- `nscad/src/dimension/Dimension.cpp:286` ([dimension](../sources/mod-dimension.md)) *(unqualified/local)*: `const Point2D tick_vec = (u + n) * (style.tick_size * policy::INV_SQRT_2);`

### `TESSELLATION_CHORD_ERROR` (`0.01`) - 3 references

- `nscad/include/nscad/geometry.hpp:545` ([geometry](../sources/mod-geometry.md)) *(unqualified/local)*: `double max_chord_error = policy::TESSELLATION_CHORD_ERROR);`
- `nscad/include/nscad/geometry.hpp:561` ([geometry](../sources/mod-geometry.md)) *(unqualified/local)*: `double max_chord_error = policy::TESSELLATION_CHORD_ERROR) noexcept;`
- `nscad/include/nscad/policy.hpp:48` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `inline constexpr double TESSELLATION_CHORD_ERROR = 0.01;`

### `TEXT_WIDTH_FACTOR` (`0.6`) - 6 references

- `nscad/include/nscad/policy.hpp:49` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `inline constexpr double TEXT_WIDTH_FACTOR  = 0.6;   // Monospace glyph width estimate (per height, per byte)`
- `nscad/src/dimension/Dimension.cpp:887` ([dimension](../sources/mod-dimension.md)) *(unqualified/local)*: `const double estimated = static_cast<double>(label.size()) * height * policy::TEXT_WIDTH_FACTOR;`
- `nscad/src/geometry/Entity.cpp:113` ([geometry](../sources/mod-geometry.md)) *(unqualified/local)*: `const double est_width = static_cast<double>(text_value().size()) * text_height() * policy::TEXT_WIDTH_FACTOR;`
- `nscad/src/geometry/Entity.cpp:276` ([geometry](../sources/mod-geometry.md)) *(unqualified/local)*: `h * policy::TEXT_WIDTH_FACTOR;`
- `nscad/src/text/MText.cpp:68` ([text](../sources/mod-text.md)) *(unqualified/local)*: `const double char_w = height * policy::TEXT_WIDTH_FACTOR;`
- `nscad/src/text/MText.cpp:125` ([text](../sources/mod-text.md)) *(unqualified/local)*: `const double line_w = static_cast<double>(lines[i].size()) * step * policy::TEXT_WIDTH_FACTOR;`

### `DIM_CHAIN_MERGE_DIST` (`1e-3`) - 2 references

- `nscad/include/nscad/policy.hpp:53` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `inline constexpr double DIM_CHAIN_MERGE_DIST = 1e-3;`
- `nscad/src/dimension/Dimension.cpp:771` ([dimension](../sources/mod-dimension.md)) *(unqualified/local)*: `const double merge = policy::DIM_CHAIN_MERGE_DIST;`

### `MAX_HATCH_SCANLINES_PER_PATTERN_LINE` (`10000`) - 3 references

- `nscad/include/nscad/policy.hpp:62` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `inline constexpr std::int64_t MAX_HATCH_SCANLINES_PER_PATTERN_LINE = 10000;`
- `nscad/src/hatch/HatchEngine.cpp:292` ([hatch](../sources/mod-hatch.md)) *(unqualified/local)*: `if (k_end - k_start >= policy::MAX_HATCH_SCANLINES_PER_PATTERN_LINE) {`
- `nscad/src/hatch/HatchEngine.cpp:293` ([hatch](../sources/mod-hatch.md)) *(unqualified/local)*: `k_end = k_start + policy::MAX_HATCH_SCANLINES_PER_PATTERN_LINE - 1;`

### `MAX_HATCH_SEGMENTS` (`1000000`) - 2 references

- `nscad/include/nscad/policy.hpp:74` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `inline constexpr std::size_t MAX_HATCH_SEGMENTS   = 1000000;`
- `nscad/src/hatch/HatchEngine.cpp:359` ([hatch](../sources/mod-hatch.md)) *(unqualified/local)*: `if (res.segments.size() >= policy::MAX_HATCH_SEGMENTS) {`

### `MAX_HATCH_EDGE_TESTS` (`100000000`) - 2 references

- `nscad/include/nscad/policy.hpp:75` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `inline constexpr std::size_t MAX_HATCH_EDGE_TESTS = 100000000;`
- `nscad/src/hatch/HatchEngine.cpp:313` ([hatch](../sources/mod-hatch.md)) *(unqualified/local)*: `if (edges_per_scanline > policy::MAX_HATCH_EDGE_TESTS - edge_tests) {`

### `MAX_SNAP_PAIR_TESTS` (`1000000`) - 2 references

- `nscad/include/nscad/policy.hpp:87` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `inline constexpr std::size_t MAX_SNAP_PAIR_TESTS = 1000000;`
- `nscad/src/snap/SnapEngine.cpp:440` ([snap](../sources/mod-snap.md)) *(unqualified/local)*: `if (pair_tests >= policy::MAX_SNAP_PAIR_TESTS) {`

### `MAX_UNDO_BYTES` (`std::size_t{256} * 1024u * 1024u`) - 2 references

- `nscad/include/nscad/policy.hpp:95` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `inline constexpr std::size_t MAX_UNDO_BYTES = std::size_t{256} * 1024u * 1024u;`
- `nscad/include/nscad/undo_stack.hpp:36` ([undo](../sources/mod-undo.md)) *(unqualified/local)*: `explicit UndoStack(std::size_t max_bytes = policy::MAX_UNDO_BYTES) noexcept`

### `MAX_ENTITIES` (`1000000`) - 3 references

- `nscad/include/nscad/database.hpp:896` ([database](../sources/mod-database.md)) *(unqualified/local)*: `std::size_t max_entities_{policy::MAX_ENTITIES};`
- `nscad/include/nscad/policy.hpp:104` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `inline constexpr std::size_t MAX_ENTITIES = 1000000;`
- `nscad/include/nscad/policy.hpp:107` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `inline constexpr std::size_t MAX_CONSTRAINTS = MAX_ENTITIES;`

### `MAX_CONSTRAINTS` (`MAX_ENTITIES`) - 3 references

- `nscad/include/nscad/policy.hpp:107` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `inline constexpr std::size_t MAX_CONSTRAINTS = MAX_ENTITIES;`
- `nscad/src/constraint/Constraint.cpp:529` ([constraint](../sources/mod-constraint.md)) *(unqualified/local)*: `if (constraints_.size() >= policy::MAX_CONSTRAINTS) {`
- `nscad/src/format/Persistence.cpp:935` ([format](../sources/mod-format.md)) *(unqualified/local)*: `if (cons_val.arr_value().size() > policy::MAX_CONSTRAINTS) {`

### `MAX_SIMPLE_CHECK_VERTICES` (`4096`) - 2 references

- `nscad/include/nscad/policy.hpp:119` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `inline constexpr std::size_t MAX_SIMPLE_CHECK_VERTICES = 4096;`
- `nscad/src/internal/refint.hpp:129` ([internal](../sources/mod-internal.md)) *(unqualified/local)*: `if (loop.vertex_count_without_zero_length_edges() > policy::MAX_SIMPLE_CHECK_VERTICES) {`

### `MAX_SAFE_INTEGRAL` (`9007199254740992.0`) - 10 references

- `nscad/include/nscad/policy.hpp:146` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `inline constexpr double MAX_SAFE_INTEGRAL = 9007199254740992.0;`
- `nscad/include/nscad/policy.hpp:154` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `if (!(r >= -MAX_SAFE_INTEGRAL && r <= MAX_SAFE_INTEGRAL)) return false;`
- `nscad/include/nscad/policy.hpp:165` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `if (!(r >= -MAX_SAFE_INTEGRAL && r <= MAX_SAFE_INTEGRAL)) return false;`
- `nscad/include/nscad/policy.hpp:178` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `(static_cast<double>(SIZE_MAX) < MAX_SAFE_INTEGRAL) ? static_cast<double>(SIZE_MAX)`
- `nscad/include/nscad/policy.hpp:179` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `: MAX_SAFE_INTEGRAL;`
- `nscad/include/nscad/policy.hpp:181` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `static_assert(MAX_SIZE_FROM_DOUBLE >= 0.0 && MAX_SIZE_FROM_DOUBLE <= MAX_SAFE_INTEGRAL,`
- `nscad/src/internal/json_dom.hpp:66` ([internal](../sources/mod-internal.md)) *(unqualified/local)*: `if (d < -policy::MAX_SAFE_INTEGRAL || d > policy::MAX_SAFE_INTEGRAL) return false;`
- `nscad/src/internal/json_dom.hpp:175` ([internal](../sources/mod-internal.md)) *(unqualified/local)*: `if (d < -policy::MAX_SAFE_INTEGRAL || d > policy::MAX_SAFE_INTEGRAL) return false;`
- `nscad/src/internal/json_dom.hpp:184` ([internal](../sources/mod-internal.md)) *(unqualified/local)*: `if (d > policy::MAX_SAFE_INTEGRAL) return false;         // above 2^53`
- `nscad/src/internal/semantic_check.hpp:65` ([internal](../sources/mod-internal.md)) *(unqualified/local)*: `constexpr std::int64_t kExact = static_cast<std::int64_t>(policy::MAX_SAFE_INTEGRAL);`

### `MAX_JSON_DEPTH` (`128`) - 3 references

- `nscad/include/nscad/policy.hpp:210` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `inline constexpr std::size_t MAX_JSON_DEPTH = 128;`
- `nscad/src/internal/json_dom.hpp:430` ([internal](../sources/mod-internal.md)) *(unqualified/local)*: `if (depth_ >= policy::MAX_JSON_DEPTH) {`
- `nscad/src/internal/json_dom.hpp:443` ([internal](../sources/mod-internal.md)) *(unqualified/local)*: `if (depth_ >= policy::MAX_JSON_DEPTH) {`

### `MAX_DOCUMENT_BYTES` (`256ull * 1024ull * 1024ull`) - 4 references

- `nscad/include/nscad/policy.hpp:213` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `inline constexpr std::uint64_t MAX_DOCUMENT_BYTES = 256ull * 1024ull * 1024ull;`
- `nscad/src/format/Persistence.cpp:381` ([format](../sources/mod-format.md)) *(unqualified/local)*: `if (static_cast<std::uint64_t>(json.size()) > policy::MAX_DOCUMENT_BYTES) {`
- `nscad/src/format/Persistence.cpp:1009` ([format](../sources/mod-format.md)) *(unqualified/local)*: `policy::MAX_DOCUMENT_BYTES, policy::MAX_JSON_VALUES);`
- `nscad/src/format/Persistence.cpp:1073` ([format](../sources/mod-format.md)) *(unqualified/local)*: `if (!policy::checked_stream_size(static_cast<long long>(end_pos), policy::MAX_DOCUMENT_BYTES, size)) {`

### `MAX_JSON_VALUES` (`std::size_t{4} * 1024u * 1024u`) - 3 references

- `nscad/include/nscad/policy.hpp:218` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `inline constexpr std::size_t MAX_JSON_VALUES = std::size_t{4} * 1024u * 1024u;`
- `nscad/src/format/Persistence.cpp:1009` ([format](../sources/mod-format.md)) *(unqualified/local)*: `policy::MAX_DOCUMENT_BYTES, policy::MAX_JSON_VALUES);`
- `nscad/src/internal/json_dom.hpp:338` ([internal](../sources/mod-internal.md)) *(unqualified/local)*: `explicit JsonParser(std::string_view input, std::size_t max_values = policy::MAX_JSON_VALUES)`

### `MAX_ENTITY_ID` (`(std::uint64_t{1} << 53) - 1`) - 16 references

- `nscad/include/nscad/policy.hpp:227` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `inline constexpr std::uint64_t MAX_ENTITY_ID = (std::uint64_t{1} << 53) - 1;`
- `nscad/src/block/Attribute.cpp:30` ([block](../sources/mod-block.md)) *(unqualified/local)*: `next = (def.id < policy::MAX_ENTITY_ID) ? def.id + 1 : policy::MAX_ENTITY_ID + 1;`
- `nscad/src/block/Attribute.cpp:37` ([block](../sources/mod-block.md)) *(unqualified/local)*: `if (next > next_attr_def_id_ && next <= policy::MAX_ENTITY_ID + 1) {`
- `nscad/src/block/Attribute.cpp:57` ([block](../sources/mod-block.md)) *(unqualified/local)*: `if (id > policy::MAX_ENTITY_ID) {`
- `nscad/src/block/Attribute.cpp:74` ([block](../sources/mod-block.md)) *(unqualified/local)*: `if (def.id == 0 || def.id > policy::MAX_ENTITY_ID) {`
- `nscad/src/database/DatabaseValidation.cpp:338` ([database](../sources/mod-database.md)) *(unqualified/local)*: `if (entity.id > policy::MAX_ENTITY_ID) {`
- `nscad/src/database/DatabaseValidation.cpp:345` ([database](../sources/mod-database.md)) *(unqualified/local)*: `} else if (next_id_ > policy::MAX_ENTITY_ID || pending_adds > policy::MAX_ENTITY_ID - next_id_) {`
- `nscad/src/database/DatabaseValidation.cpp:481` ([database](../sources/mod-database.md)) *(unqualified/local)*: `if (entity.id > policy::MAX_ENTITY_ID) {`
- `nscad/src/database/DatabaseValidation.cpp:486` ([database](../sources/mod-database.md)) *(unqualified/local)*: `if (bid > policy::MAX_ENTITY_ID) {`
- `nscad/src/database/DatabaseValidation.cpp:493` ([database](../sources/mod-database.md)) *(unqualified/local)*: `if (av.tag_def_id > policy::MAX_ENTITY_ID) {`
- `nscad/src/format/Persistence.cpp:338` ([format](../sources/mod-format.md)) *(unqualified/local)*: `if (def.id >= policy::MAX_ENTITY_ID) return policy::MAX_ENTITY_ID + 1;`
- `nscad/src/format/Persistence.cpp:823` ([format](../sources/mod-format.md)) *(unqualified/local)*: `saved_hwm > policy::MAX_ENTITY_ID + 1) {`
- `nscad/src/format/Persistence.cpp:896` ([format](../sources/mod-format.md)) *(unqualified/local)*: `if (ent.id > policy::MAX_ENTITY_ID) {`
- `nscad/src/format/Persistence.cpp:968` ([format](../sources/mod-format.md)) *(unqualified/local)*: `if (saved_next_id <= max_id || saved_next_id > policy::MAX_ENTITY_ID + 1) {`
- `nscad/src/internal/semantic_check.hpp:74` ([internal](../sources/mod-internal.md)) *(unqualified/local)*: `if (value.ref != 0 && value.ref > policy::MAX_ENTITY_ID) {`
- `nscad/src/undo/Undo.cpp:478` ([undo](../sources/mod-undo.md)) *(unqualified/local)*: `if (pre.id == 0 || pre.id > policy::MAX_ENTITY_ID) return KernelError::InvalidEntityId;`

### `MAX_SEMANTIC_KEY_BYTES` (`64`) - 2 references

- `nscad/include/nscad/policy.hpp:231` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `inline constexpr std::size_t MAX_SEMANTIC_KEY_BYTES = 64;`
- `nscad/src/internal/semantic_check.hpp:18` ([internal](../sources/mod-internal.md)) *(unqualified/local)*: `if (key.empty() || key.size() > policy::MAX_SEMANTIC_KEY_BYTES) return false;`

### `MAX_SEMANTIC_TEXT_BYTES` (`4096`) - 2 references

- `nscad/include/nscad/policy.hpp:232` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `inline constexpr std::size_t MAX_SEMANTIC_TEXT_BYTES = 4096;`
- `nscad/src/internal/semantic_check.hpp:33` ([internal](../sources/mod-internal.md)) *(unqualified/local)*: `if (text.size() > policy::MAX_SEMANTIC_TEXT_BYTES) return false;`

### `MAX_SEMANTIC_LIST_ITEMS` (`256`) - 3 references

- `nscad/include/nscad/policy.hpp:233` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `inline constexpr std::size_t MAX_SEMANTIC_LIST_ITEMS = 256;`
- `nscad/src/internal/semantic_check.hpp:112` ([internal](../sources/mod-internal.md)) *(unqualified/local)*: `if (field.value.items.size() > policy::MAX_SEMANTIC_LIST_ITEMS) {`
- `nscad/src/internal/semantic_persistence.hpp:175` ([internal](../sources/mod-internal.md)) *(unqualified/local)*: `if (raw.arr_value().size() > policy::MAX_SEMANTIC_LIST_ITEMS) {`

### `MAX_SEMANTIC_FIELDS` (`64`) - 3 references

- `nscad/include/nscad/policy.hpp:234` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `inline constexpr std::size_t MAX_SEMANTIC_FIELDS = 64;`
- `nscad/src/internal/semantic_check.hpp:108` ([internal](../sources/mod-internal.md)) *(unqualified/local)*: `if (fields.size() > policy::MAX_SEMANTIC_FIELDS) return KernelError::InvalidSemanticField;`
- `nscad/src/internal/semantic_persistence.hpp:231` ([internal](../sources/mod-internal.md)) *(unqualified/local)*: `if (items.size() > policy::MAX_SEMANTIC_FIELDS) return fail_field(err, "fields", "at most 64 fields");`

### `MAX_SEMANTIC_BYTES` (`8192`) - 9 references

- `nscad/include/nscad/policy.hpp:235` ([policy](../sources/mod-policy.md)) *(unqualified/local)*: `inline constexpr std::size_t MAX_SEMANTIC_BYTES = 8192;`
- `nscad/src/internal/semantic_check.hpp:131` ([internal](../sources/mod-internal.md)) *(unqualified/local)*: `if (key_cost > policy::MAX_SEMANTIC_BYTES || cost > policy::MAX_SEMANTIC_BYTES - key_cost) {`
- `nscad/src/internal/semantic_check.hpp:136` ([internal](../sources/mod-internal.md)) *(unqualified/local)*: `if (cost > policy::MAX_SEMANTIC_BYTES - 8) return KernelError::InvalidSemanticField;`
- `nscad/src/internal/semantic_check.hpp:140` ([internal](../sources/mod-internal.md)) *(unqualified/local)*: `if (item_cost > policy::MAX_SEMANTIC_BYTES || cost > policy::MAX_SEMANTIC_BYTES - item_cost) {`
- `nscad/src/internal/semantic_check.hpp:147` ([internal](../sources/mod-internal.md)) *(unqualified/local)*: `if (value_cost > policy::MAX_SEMANTIC_BYTES || cost > policy::MAX_SEMANTIC_BYTES - value_cost) {`
- `nscad/src/internal/semantic_persistence.hpp:116` ([internal](../sources/mod-internal.md)) *(unqualified/local)*: `if (more > policy::MAX_SEMANTIC_BYTES || cost > policy::MAX_SEMANTIC_BYTES - more) return false;`
- `nscad/src/internal/semantic_persistence.hpp:246` ([internal](../sources/mod-internal.md)) *(unqualified/local)*: `if (key.size() > policy::MAX_SEMANTIC_BYTES || !add_bounded(cost, 16 + key.size())) {`
- `nscad/src/internal/semantic_persistence.hpp:254` ([internal](../sources/mod-internal.md)) *(unqualified/local)*: `if (child_text > policy::MAX_SEMANTIC_BYTES || !add_bounded(cost, 40 + child_text)) {`
- `nscad/src/internal/semantic_persistence.hpp:261` ([internal](../sources/mod-internal.md)) *(unqualified/local)*: `if (text_bytes > policy::MAX_SEMANTIC_BYTES || !add_bounded(cost, 40 + text_bytes)) {`

