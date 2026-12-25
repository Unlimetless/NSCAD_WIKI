# Plan Prep: ga-angle-clip-offset batch 2

- **Schema:** `plan-prep-v1`
- **Unit:** `ga-angle-clip-offset` (`wiki/sources/mod-geometry.md`)
- **Batch:** `2`
- **Base commit:** `be05970`
- **Batch ACT IDs:** `ACT-GEOMETRY-048`, `ACT-GEOMETRY-049`, `ACT-GEOMETRY-050`, `ACT-GEOMETRY-053`
- **Remaining APPROVED:** 4
- **Next proposed ACT ID:** `PROPOSED:ACT-GEOMETRY-059`

## Batch ACT Rows and Verdict Item Mapping

| ACT ID | Kind | Target | Verdict Items | Decision |
|---|---|---|---|---|
| `ACT-GEOMETRY-048` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:293-295` | Item 13 | (none) |
| `ACT-GEOMETRY-049` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:434-458` | Item 9 | (none) |
| `ACT-GEOMETRY-050` | `DESIGN_DECISION` | `nscad/src/geometry/Geometry.cpp:276-291` | Item 11 | in Geometry::signed_area, reject any NaN or Inf vertex with quiet_NaN before the n<3 check; keep finite n<3 returning 0; document both rules on geometry.hpp:522; leave Polygon2D::signed_area documented 0 unchanged. |
| `ACT-GEOMETRY-053` | `TEST_GAP` | `nscad/tests/input_gate/geometry_non_finite.cpp:161-181` | Item 15 | (none) |

## Batch Verdict Item Texts

### Item 9 - offset_polygon_variable validates only the first n insets (DEFECT; ACT-GEOMETRY-049)

**Verdict:** DEFECT

**Difference:** clear_defect; undocumented contract. A span longer than the vertex count is accepted: insets [1,1,1,1] plus one excess NaN, +Inf or -Inf entry return a 4-vertex offset, while a NaN inside the first n entries returns empty. The inline contract at nscad/src/geometry/Geometry.cpp:338 states that non-finite input or overflow is a failure and never a NaN success, and the header at nscad/include/nscad/polygon_offset.hpp:54-58 states only the short-span rule, so the excess-entry behaviour is an undocumented contract.

**Criteria:**

- Mathematical correctness: the returned polygon is the exact miter offset of the first n insets, so no wrong geometry is produced; the defect is that a non-finite entry past the vertex count is neither rejected nor documented.
- Numerical stability and determinism: identical at -O0 and -O2; the gate loop stops at n, so the outcome depends on the position of the non-finite entry.
- 2D CAD scale: the inconsistency is independent of magnitude and therefore holds at every envelope scale.
- Kernel simplicity: one loop bound or one size check makes the gate cover the whole span.
- Kernel Design Tree consistency: Tree-2.1 requires non-finite input to be rejected before any numeric comparison, and Tree-2.2 forbids a silent fallback on a misuse path. Both are contradicted for entries past n.

**Tree:** EV:SOURCE Tree-2.1 EV:SOURCE Tree-2.2 (both non-pending, both contradicted).

**Evidence:** EV:CELL F06.C11 evidence/vf_gaco_core EV:MEASURED evidence/vf_gaco_core-O0.txt:34 EV:MEASURED evidence/vf_gaco_core-O2.txt:34 EV:MEASURED evidence/vf_gaco_core-O0.txt:40 EV:MEASURED evidence/vf_gaco_core-O2.txt:40 EV:REFERENCE evidence/vf_gaco_oe.ref.txt:9-10 EV:SOURCE nscad/src/geometry/Geometry.cpp:331-354 EV:SOURCE nscad/include/nscad/polygon_offset.hpp:54-58 EV:SOURCE Tree-2.1 EV:SOURCE Tree-2.2

**Sources:** internal.md:39, internal.md:67 (probe-matrix:F-5, copy-sweep:F-5); passes/probe-matrix/b2/cells.md:66; passes/copy-sweep/report.md:48; passes/siblings/report.md:61; verify.md:42, verify.md:56 (VERIFIED); research.md:747-748.

### Item 11 - signed_area of a ring with a non-finite vertex (DESIGN_DECISION; ACT-GEOMETRY-050)

**Verdict:** DESIGN_DECISION

**Difference:** design_choice; undocumented contract. Geometry::signed_area returns NaN for a ring with a NaN vertex, while the sibling Polygon2D::signed_area returns 0, which its own header documents (nscad/include/nscad/geometry.hpp:603-604). The declaration of Geometry::signed_area states nothing, so the NaN rule is an undocumented contract that needs an owner decision: document the NaN contract on the declaration or align the two functions.

**Design source:** EV:SOURCE Tree-2.2 (misuse and degenerate-input paths return quiet NaN rather than an arbitrary finite sentinel), with EV:SOURCE LES-INTERNAL-002 as the record behind that branch.

**Criteria:**

- Mathematical correctness: a ring with a NaN vertex has no defined area; NaN is the honest value and 0 would assert an area that does not exist.
- Numerical stability and determinism: identical at -O0 and -O2; NaN propagates without a division.
- 2D CAD scale: independent of magnitude.
- Kernel simplicity: no gate is needed; the gap is documentation, not a second rule.
- Kernel Design Tree consistency: Tree-2.2 supports the NaN result. Tree-3.1 covers sibling methods on the same type and does not cover a static Geometry function against a Polygon2D method, so the sibling difference is not a Tree-3.1 violation.

**Tree:** EV:SOURCE Tree-2.2 (non-pending, consistent).

**Evidence:** EV:MEASURED evidence/vf_gaco_area2-O0.txt:13 EV:MEASURED evidence/vf_gaco_area2-O2.txt:13 EV:SOURCE nscad/src/geometry/Geometry.cpp:239-253 EV:SOURCE nscad/include/nscad/geometry.hpp:522 EV:SOURCE nscad/include/nscad/geometry.hpp:603-604 EV:SOURCE Tree-2.2 EV:SOURCE LES-INTERNAL-002

**Sources:** passes/siblings/report.md:15, passes/siblings/report.md:51; passes/helpers/report.md:87; verify.md:69 (VERIFIED); research.md:759-760.

### Item 13 - angle of a non-finite from-point returns a finite direction (DEFECT; ACT-GEOMETRY-048)

**Verdict:** DEFECT

**Difference:** clear_defect; undocumented contract. A +Inf from-point measures pi and a -Inf from-point measures 0, so a non-finite input produces a finite direction, while the header states only the range and the coincident rule. No researched 2D kernel documents a numeric angle for a zero-length operand (research.md:762-763); Open CASCADE raises ConstructionError for a direction whose magnitude is at most Resolution (research.md:246), and std::atan2 documents NaN on a domain error (research.md:317-319). The sibling is_angle_on_arc already fails closed on NaN, measuring 0.

**Criteria:**

- Mathematical correctness: the direction from a point at infinity is undefined; pi and 0 are fabricated values, not results.
- Numerical stability and determinism: identical at -O0 and -O2; the value depends on the sign of the infinite coordinate, so two invalid inputs give two different finite answers.
- 2D CAD scale: the input is outside the envelope, but the function has neither a gate nor a documented precondition, so a caller has no way to know that the input is out of contract.
- Kernel simplicity: one finite gate on both points, as clip_line_to_box already applies at nscad/src/geometry/Geometry.cpp:271-272.
- Kernel Design Tree consistency: Tree-2.2 forbids a finite result from an Inf input, the class of clamping an Inf query onto a finite value. Tree-2.1 does not name angle, and unit branch 4.1.3 is pending.

**Tree:** EV:SOURCE Tree-2.2 (non-pending, contradicted).

**Evidence:** EV:MEASURED evidence/vf_gaco_area2-O0.txt:14 EV:MEASURED evidence/vf_gaco_area2-O2.txt:14 EV:SOURCE nscad/src/geometry/Geometry.cpp:256-257 EV:SOURCE nscad/src/geometry/Geometry.cpp:271-272 EV:SOURCE nscad/include/nscad/geometry.hpp:515-516 EV:SOURCE Tree-2.2 EV:SOURCE LES-INTERNAL-002

**Sources:** passes/siblings/report.md:17, passes/siblings/report.md:31, passes/siblings/report.md:55; passes/lessons/report.md:44; verify.md:70, verify.md:71 (VERIFIED); research.md:246, research.md:317-319, research.md:762-763.

### Item 15 - the verified defect paths are not driven by any listed test (DEFECT; ACT-GEOMETRY-053)

**Verdict:** DEFECT

**Difference:** clear_defect. The internal auditor records that no listed test asserts clip_line_to_box success on a NaN or Inf box corner, a DBL_MAX clip span, extend_segment of a DBL_MAX segment, offset_polygon_variable with an excess NaN or Inf inset, or normalize_angle at 1e7 (passes/existing-tests/report.md:55). The verifier did not re-measure that coverage statement; the defect behaviour itself is VERIFIED at verify.md:38-42.

**Criteria:**

- Mathematical correctness: not applicable; the item is about test coverage of the verified defects of Items 1, 2, 3, 5 and 9.
- Numerical stability and determinism: the measured defect lines are identical at -O0 and -O2, so a test that drives them is level independent.
- 2D CAD scale: the untested paths are exactly the scale-end and non-finite drives of the envelope.
- Kernel simplicity: the drives belong in the existing input-gate test file, not in new kernel code.
- Kernel Design Tree consistency: Tree-3.2 requires the whole surface of a fix to be swept, and a fix without a driving test leaves the defect unpinned.

**Tree:** EV:SOURCE Tree-3.2 (non-pending, contradicted).

**Evidence:** EV:MEASURED evidence/vf_gaco_core-O0.txt:15-40 EV:MEASURED evidence/vf_gaco_core-O2.txt:15-40 EV:SOURCE nscad/tests/input_gate/geometry_non_finite.cpp:161-181 EV:SOURCE nscad/tests/geometry/geometry_primitives.cpp:283-370 EV:SOURCE LES-POLICY-011 EV:SOURCE Tree-3.2

**Sources:** internal.md:33-39; passes/existing-tests/report.md:43, passes/existing-tests/report.md:55; verify.md:38-42, verify.md:80; research.md:756-757.


## Later Batches (APPROVED, not deferred)

- (none)

## Existing OPEN Rows in This Unit

- (none)

## Changed Functions (this batch only)

- `nscad::kernel::signed_area` @ `nscad/src/geometry/Geometry.cpp:276-291` `double (std::span<const Point2D>) noexcept`
- `nscad::kernel::angle` @ `nscad/src/geometry/Geometry.cpp:293-295` `double (const Point2D &, const Point2D &) noexcept`
- `nscad::kernel::offset_polygon_variable` @ `nscad/src/geometry/Geometry.cpp:434-458` `std::vector<Point2D> (const std::vector<Point2D> &, std::span<const double>) noexcept`

## Undocumented Contracts

### Required (batch items - Q2 must carry DOCUMENT or CHANGE)

- `ACT-GEOMETRY-048` -> Item 13 (DEFECT): angle of a non-finite from-point returns a finite direction
- `ACT-GEOMETRY-049` -> Item 9 (DEFECT): offset_polygon_variable validates only the first n insets
- `ACT-GEOMETRY-050` -> Item 11 (DESIGN_DECISION): signed_area of a ring with a non-finite vertex

### Related CORRECT items (informational)

- Item 10 (CORRECT, mentions signed_area): signed_area finite results match the signed-area precedents

## Coverage List 1: Callers (Q1 required)

- `nscad::kernel::signed_area`: direct_callers=7, affected_modules=5, transitive_blast_radius=17, callees=2
  - direct caller: `nscad::kernel::(anon)::trace_loops` (short: `trace_loops`) @ `nscad/src/boolean/PolygonBoolean.cpp:1621` (call sites: `nscad/src/boolean/PolygonBoolean.cpp:1668`)
  - direct caller: `nscad::kernel::(anon)::as_clockwise` (short: `as_clockwise`) @ `nscad/src/boolean/PolygonBoolean.cpp:1680` (call sites: `nscad/src/boolean/PolygonBoolean.cpp:1682`)
  - direct caller: `nscad::kernel::(anon)::loops_to_result` (short: `loops_to_result`) @ `nscad/src/boolean/PolygonBoolean.cpp:1757` (call sites: `nscad/src/boolean/PolygonBoolean.cpp:1770`, `nscad/src/boolean/PolygonBoolean.cpp:1796`)
  - direct caller: `nscad::kernel::bulge_ring_signed_area` (short: `bulge_ring_signed_area`) @ `nscad/src/geometry/Geometry.cpp:577` (call sites: `nscad/src/geometry/Geometry.cpp:583`)
  - direct caller: `nscad::kernel::internal::normalize_ccw` (short: `normalize_ccw`) @ `nscad/src/internal/polygon_boolean_internal.hpp:23` (call sites: `nscad/src/internal/polygon_boolean_internal.hpp:25`)
  - direct caller: `nscad::kernel::internal::split_repeated_vertices` (short: `split_repeated_vertices`) @ `nscad/src/internal/polygon_boolean_internal.hpp:130` (call sites: `nscad/src/internal/polygon_boolean_internal.hpp:133`, `nscad/src/internal/polygon_boolean_internal.hpp:159`)
  - direct caller: `nscad::kernel::internal::chain_loops` (short: `chain_loops`) @ `nscad/src/internal/polygon_boolean_internal.hpp:187` (call sites: `nscad/src/internal/polygon_boolean_internal.hpp:242`)
- `nscad::kernel::angle`: direct_callers=0, affected_modules=0, transitive_blast_radius=0, callees=1
- `nscad::kernel::offset_polygon_variable`: direct_callers=0, affected_modules=0, transitive_blast_radius=0, callees=2

Source/include caller files (direct + call sites): 7 files, 19 call sites (full list in `plan-prep.json`)
- `nscad/include/nscad/geometry.hpp`
- `nscad/include/nscad/region.hpp`
- `nscad/src/boolean/PolygonBoolean.cpp`
- `nscad/src/geometry/Geometry.cpp`
- `nscad/src/internal/polygon_boolean_internal.hpp`
- `nscad/src/polygon/Polygon.cpp`
- `nscad/src/polygon/Region.cpp`

## Coverage List 2: Existing Tests (Q3 required, always on)

Test files: 14
- `nscad/tests/geometry/boolean_characterization.cpp` (direct AST test)
- `nscad/tests/geometry/boolean_coincident_touching.cpp` (direct AST test)
- `nscad/tests/geometry/boolean_holes.cpp` (direct AST test)
- `nscad/tests/geometry/boolean_regularized_contracts.cpp` (direct AST test)
- `nscad/tests/geometry/bulge_arc_math.cpp` (direct AST test)
- `nscad/tests/geometry/concave_ortho_offset.cpp` (direct AST test)
- `nscad/tests/geometry/concave_ortho_offset_notch.cpp` (direct AST test)
- `nscad/tests/geometry/concave_ortho_shapes.h` (direct AST test)
- `nscad/tests/geometry/geometry_primitives.cpp` (direct AST test)
- `nscad/tests/geometry/normalize_angle_range.cpp` (direct AST test)
- `nscad/tests/input_gate/geometry_non_finite.cpp` (direct AST test)
- `nscad/tests/install_consumer/main.cpp` (text ref in nscad/tests)
- `nscad/tests/test_math_migration_geometry.cpp` (direct AST test)
- `nscad/tests/test_math_migration_boolean.cpp` (transitive FrozenBits pin)

Test call sites: 39 (full list in `plan-prep.json`)

## Coverage List 3: Policy Constants (count summary ONLY)

- (none)

## Selected Lessons (5 + 5 partition)

### Sweep Lessons
- `LES-INTERNAL-002` (`API_CONTRACT`): Misuse paths return quiet_NaN, not arbitrary finite sentinels
  - **Anti-Pattern:** Returning `4.0` on empty `BigInt` denominator or silently using `ANGLE_ABS` when `arc_angle_tol` receives a negative, NaN, or infinite radius hides caller bugs and poisons downstream geometry.
  - **Verified Rule:** `div_term_to_double` asserts `!den.mag.limbs.empty()` in debug and returns `quiet_NaN` on empty denominator in all builds. `arc_angle_tol` keeps signed zero as `+Inf` radius semantics but returns `quiet_NaN` when `r` is not a positive finite radius.
  - **Principle:** Misuse and out-of-domain paths return quiet NaN or a fail-closed result, never an arbitrary finite sentinel.
  - **Sweep:** Search: `grep -rn 'quiet_NaN' nscad/src nscad/include`; `grep -rn 'assert(' nscad/src/internal`. In every function with a documented precondition, check that no branch returns a finite fallback constant.
  - **Command:** `grep -En quiet_NaN nscad/src nscad/include nscad/tests`
  - **Command:** `grep -En 'assert\(' nscad/src nscad/include nscad/tests`
  - **Applies To:** a function that returns a finite fallback constant (for example `4.0` or `ANGLE_ABS`) on empty, negative, NaN or infinite input

### Reference-Only Lessons (no verdict table rows)
- `LES-POLICY-011` (`TEST_HYGIENE`): Tests that pin a defect are rewritten in the same step as the fix
  - **Anti-Pattern:** `Bulge_SagittaAboveDistIsArc` asserted exactly 3 points and an apex sample at `y = -2e-6` for a 2e-6 bulge with 1e-9 chord error, which locked the 0.01 rad floor (the step sagitta was about 500 times the requested bound). In the math module, tests pinned fmod-based sine and cosine bits at 1e7 and asserted bit-equality with an fmod twin.
  - **Verified Rule:** List, per fix, every existing assertion that pins the defective value (file and line), and change them in the same step to range or truth-based assertions (point-count range, ULP distance to an oracle). Never keep a passing test that pins wrong behavior.
  - **Principle:** A test that pins a defective value is changed in the same step as the fix to a range or truth-based assertion; a passing test is never kept for that reason.
  - **Applies To:** an assertion in `nscad/tests` that asserts the exact defective value (point count, bits, apex sample) of the function being fixed

## Coverage List 4: Verdict Hits (helpers + sweep lessons)

- **Total unique `(file, line)` verdict hits:** 165 (full list in `plan-prep.json`)
- **Multi-source merged locations:** 0

| Source | Unique Hits |
|---|---:|
| `LES-INTERNAL-002` | 146 |
| `changed-fn:nscad::kernel::angle` | 1 |
| `changed-fn:nscad::kernel::offset_polygon_variable` | 1 |
| `changed-fn:nscad::kernel::signed_area` | 17 |

### Compact Verdict Hit List

| File:Line | Unit (Status) | Open ACTs | Sources | Snippet |
|---|---|---|---|---|
| `nscad/include/nscad/entities.hpp:179` | entities-semantic (PENDING) | - | LES-INTERNAL-002 | `static_assert(std::variant_size_v<Payload> == 11);` |
| `nscad/include/nscad/entities.hpp:180` | entities-semantic (PENDING) | - | LES-INTERNAL-002 | `static_assert(std::is_same_v<std::variant_alternative_t<0, Payload>, LineData>);` |
| `nscad/include/nscad/entities.hpp:181` | entities-semantic (PENDING) | - | LES-INTERNAL-002 | `static_assert(std::is_same_v<std::variant_alternative_t<1, Payload>, PolylineData>);` |
| `nscad/include/nscad/entities.hpp:182` | entities-semantic (PENDING) | - | LES-INTERNAL-002 | `static_assert(std::is_same_v<std::variant_alternative_t<2, Payload>, ArcData>);` |
| `nscad/include/nscad/entities.hpp:183` | entities-semantic (PENDING) | - | LES-INTERNAL-002 | `static_assert(std::is_same_v<std::variant_alternative_t<3, Payload>, CircleData>);` |
| `nscad/include/nscad/entities.hpp:184` | entities-semantic (PENDING) | - | LES-INTERNAL-002 | `static_assert(std::is_same_v<std::variant_alternative_t<4, Payload>, TextData>);` |
| `nscad/include/nscad/entities.hpp:185` | entities-semantic (PENDING) | - | LES-INTERNAL-002 | `static_assert(std::is_same_v<std::variant_alternative_t<5, Payload>, DimensionData>);` |
| `nscad/include/nscad/entities.hpp:186` | entities-semantic (PENDING) | - | LES-INTERNAL-002 | `static_assert(std::is_same_v<std::variant_alternative_t<6, Payload>, EllipseData>);` |
| `nscad/include/nscad/entities.hpp:187` | entities-semantic (PENDING) | - | LES-INTERNAL-002 | `static_assert(std::is_same_v<std::variant_alternative_t<7, Payload>, InsertData>);` |
| `nscad/include/nscad/entities.hpp:188` | entities-semantic (PENDING) | - | LES-INTERNAL-002 | `static_assert(std::is_same_v<std::variant_alternative_t<8, Payload>, HatchKernel>);` |
| `nscad/include/nscad/entities.hpp:189` | entities-semantic (PENDING) | - | LES-INTERNAL-002 | `static_assert(std::is_same_v<std::variant_alternative_t<9, Payload>, LeaderData>);` |
| `nscad/include/nscad/entities.hpp:190` | entities-semantic (PENDING) | - | LES-INTERNAL-002 | `static_assert(std::is_same_v<std::variant_alternative_t<10, Payload>, MTextData>);` |
| `nscad/include/nscad/entities.hpp:191` | entities-semantic (PENDING) | - | LES-INTERNAL-002 | `static_assert(static_cast<std::size_t>(EntityType::Line) == 0);` |
| `nscad/include/nscad/entities.hpp:192` | entities-semantic (PENDING) | - | LES-INTERNAL-002 | `static_assert(static_cast<std::size_t>(EntityType::Polyline) == 1);` |
| `nscad/include/nscad/entities.hpp:193` | entities-semantic (PENDING) | - | LES-INTERNAL-002 | `static_assert(static_cast<std::size_t>(EntityType::Arc) == 2);` |
| `nscad/include/nscad/entities.hpp:194` | entities-semantic (PENDING) | - | LES-INTERNAL-002 | `static_assert(static_cast<std::size_t>(EntityType::Circle) == 3);` |
| `nscad/include/nscad/entities.hpp:195` | entities-semantic (PENDING) | - | LES-INTERNAL-002 | `static_assert(static_cast<std::size_t>(EntityType::Text) == 4);` |
| `nscad/include/nscad/entities.hpp:196` | entities-semantic (PENDING) | - | LES-INTERNAL-002 | `static_assert(static_cast<std::size_t>(EntityType::Dimension) == 5);` |
| `nscad/include/nscad/entities.hpp:197` | entities-semantic (PENDING) | - | LES-INTERNAL-002 | `static_assert(static_cast<std::size_t>(EntityType::Ellipse) == 6);` |
| `nscad/include/nscad/entities.hpp:198` | entities-semantic (PENDING) | - | LES-INTERNAL-002 | `static_assert(static_cast<std::size_t>(EntityType::Insert) == 7);` |
| `nscad/include/nscad/entities.hpp:199` | entities-semantic (PENDING) | - | LES-INTERNAL-002 | `static_assert(static_cast<std::size_t>(EntityType::Hatch) == 8);` |
| `nscad/include/nscad/entities.hpp:200` | entities-semantic (PENDING) | - | LES-INTERNAL-002 | `static_assert(static_cast<std::size_t>(EntityType::Leader) == 9);` |
| `nscad/include/nscad/entities.hpp:201` | entities-semantic (PENDING) | - | LES-INTERNAL-002 | `static_assert(static_cast<std::size_t>(EntityType::MText) == 10);` |
| `nscad/include/nscad/geometry.hpp:519` | geometry-primitives (AUDITED (0730f1e)) | - | changed-fn:nscad::kernel::angle | `[[nodiscard]] static double angle(const Point2D& from, const Point2D& to) noexcept;` |
| `nscad/include/nscad/geometry.hpp:526` | geometry-primitives (AUDITED (0730f1e)) | - | changed-fn:nscad::kernel::signed_area | `[[nodiscard]] static double signed_area(std::span<const Point2D> pts) noexcept;` |
| `nscad/include/nscad/geometry.hpp:528` | geometry-primitives (AUDITED (0730f1e)) | - | changed-fn:nscad::kernel::offset_polygon_variable | `[[nodiscard]] static std::vector<Point2D> offset_polygon_variable(` |
| `nscad/include/nscad/geometry.hpp:627` | geometry-primitives (AUDITED (0730f1e)) | - | changed-fn:nscad::kernel::signed_area | `[[nodiscard]] double signed_area() const noexcept;` |
| `nscad/include/nscad/policy.hpp:181` | policy (AUDITED (c1d496b)) | ACT-POLICY-004 | LES-INTERNAL-002 | `static_assert(MAX_SIZE_FROM_DOUBLE >= 0.0 && MAX_SIZE_FROM_DOUBLE <= MAX_SAFE_INTEGRAL,` |
| `nscad/include/nscad/policy.hpp:183` | policy (AUDITED (c1d496b)) | ACT-POLICY-004 | LES-INTERNAL-002 | `static_assert(static_cast<std::uint64_t>(MAX_SIZE_FROM_DOUBLE) <= static_cast<std::uint64_t>(SIZE_MAX),` |
| `nscad/include/nscad/region.hpp:51` | region-simplify (PENDING) | - | changed-fn:nscad::kernel::signed_area | `[[nodiscard]] double signed_area(const Region& r) noexcept;` |
| `nscad/src/boolean/PolygonBoolean.cpp:1668` | polygon-boolean (PENDING) | - | changed-fn:nscad::kernel::signed_area | `if (std::abs(Geometry::signed_area(loop)) > 0.0) {` |
| `nscad/src/boolean/PolygonBoolean.cpp:1682` | polygon-boolean (PENDING) | - | changed-fn:nscad::kernel::signed_area | `if (Geometry::signed_area(out) > 0.0) {` |
| `nscad/src/boolean/PolygonBoolean.cpp:1770` | polygon-boolean (PENDING) | - | changed-fn:nscad::kernel::signed_area | `if (Geometry::signed_area(loop) > 0.0) {` |
| `nscad/src/boolean/PolygonBoolean.cpp:1796` | polygon-boolean (PENDING) | - | changed-fn:nscad::kernel::signed_area | `const double a = std::abs(Geometry::signed_area(outer_loops[i]));` |
| `nscad/src/geometry/Geometry.cpp:103` | ga-distance-intersect (AUDITED (0a2ff18)) | - | LES-INTERNAL-002 | `const double nan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/src/geometry/Geometry.cpp:127` | ga-distance-intersect (AUDITED (0a2ff18)) | - | LES-INTERNAL-002 | `return std::numeric_limits<double>::quiet_NaN();` |
| `nscad/src/geometry/Geometry.cpp:299` | ga-angle-clip-offset (PENDING) | - | LES-INTERNAL-002 | `return std::numeric_limits<double>::quiet_NaN();` |
| `nscad/src/geometry/Geometry.cpp:424` | ga-angle-clip-offset (PENDING) | - | LES-INTERNAL-002 | `const double nan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/src/geometry/Geometry.cpp:583` | ga-bulge-arc (PENDING) | ACT-GEOMETRY-042 | changed-fn:nscad::kernel::signed_area | `double area = signed_area(pts);` |
| `nscad/src/geometry/Point.cpp:26` | geometry-primitives (AUDITED (0730f1e)) | - | LES-INTERNAL-002 | `const double nan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/src/geometry/Transform2D.cpp:79` | transform2d (AUDITED (3a57002)) | - | LES-INTERNAL-002 | `const double nan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/src/internal/exact_crossing.hpp:243` | exact-predicates (AUDITED (e84897a)) | - | LES-INTERNAL-002 | `assert(!den.mag.limbs.empty());` |
| `nscad/src/internal/exact_crossing.hpp:245` | exact-predicates (AUDITED (e84897a)) | - | LES-INTERNAL-002 | `return std::numeric_limits<double>::quiet_NaN();` |
| `nscad/src/internal/exact_orient.hpp:72` | exact-predicates (AUDITED (e84897a)) | - | LES-INTERNAL-002 | `assert(exact_range_ok(a) && exact_range_ok(b) && exact_range_ok(c));` |
| `nscad/src/internal/json_dom.hpp:194` | json-dom (PENDING) | - | LES-INTERNAL-002 | `static_assert(std::is_integral_v<T> && std::is_integral_v<U>, "integer types required");` |
| `nscad/src/internal/json_dom.hpp:195` | json-dom (PENDING) | - | LES-INTERNAL-002 | `static_assert(sizeof(T) <= sizeof(U), "narrowing conversion only");` |
| `nscad/src/internal/polygon_boolean_internal.hpp:25` | polygon-boolean (PENDING) | ACT-GEOMETRY-032 | changed-fn:nscad::kernel::signed_area | `if (Geometry::signed_area(pts) < 0.0) {` |
| `nscad/src/internal/polygon_boolean_internal.hpp:133` | polygon-boolean (PENDING) | - | changed-fn:nscad::kernel::signed_area | `if (loop.size() >= 3 && std::abs(Geometry::signed_area(loop)) > 0.0) {` |
| `nscad/src/internal/polygon_boolean_internal.hpp:159` | polygon-boolean (PENDING) | - | changed-fn:nscad::kernel::signed_area | `if (cur.size() >= 3 && std::abs(Geometry::signed_area(cur)) > 0.0) {` |
| `nscad/src/internal/polygon_boolean_internal.hpp:242` | polygon-boolean (PENDING) | - | changed-fn:nscad::kernel::signed_area | `if (closed && loop.size() >= 3 && std::abs(Geometry::signed_area(loop)) > 0.0) {` |
| `nscad/src/internal/tolerance.hpp:53` | exact-predicates (AUDITED (e84897a)) | - | LES-INTERNAL-002 | `return std::numeric_limits<double>::quiet_NaN();` |
| `nscad/src/polygon/Polygon.cpp:75` | polygon-core-slice (PENDING) | - | changed-fn:nscad::kernel::signed_area | `return std::abs(signed_area());` |
| `nscad/src/polygon/Polygon.cpp:79` | polygon-core-slice (PENDING) | - | changed-fn:nscad::kernel::signed_area | `return signed_area() > policy::MIN_LEN_SQ;` |
| `nscad/src/polygon/Polygon.cpp:83` | polygon-core-slice (PENDING) | - | changed-fn:nscad::kernel::signed_area | `if (signed_area() < -policy::MIN_LEN_SQ) {` |
| `nscad/src/polygon/Polygon.cpp:96` | polygon-core-slice (PENDING) | - | changed-fn:nscad::kernel::signed_area | `const double sa = signed_area();` |
| `nscad/src/polygon/Region.cpp:123` | region-simplify (PENDING) | - | changed-fn:nscad::kernel::signed_area | `double signed_area(const Region& r) noexcept {` |
| `nscad/tests/atomicity/constraint_solve_all_or_nothing.cpp:16` | tests (TEST) | - | LES-INTERNAL-002 | `return std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/atomicity/edit_guards_stretch_grip.cpp:224` | tests (TEST) | - | LES-INTERNAL-002 | `const double nan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/atomicity/journal_before_mutate.cpp:20` | tests (TEST) | - | LES-INTERNAL-002 | `constexpr double NaN = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/atomicity/measure_chain_all_or_nothing.cpp:13` | tests (TEST) | - | LES-INTERNAL-002 | `const double NaN = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/atomicity/register_entity_ids.cpp:37` | tests (TEST) | - | LES-INTERNAL-002 | `const double nan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/edit/edit_fillet.cpp:67` | tests (TEST) | - | LES-INTERNAL-002 | `ASSERT_EQ(db.chamfer_lines(line, circle, std::numeric_limits<double>::quiet_NaN(), 1.0), std::uint64_t{0});` |
| `nscad/tests/edit/edit_offset.cpp:305` | tests (TEST) | - | LES-INTERNAL-002 | `ASSERT_TRUE(db.offset_entity(line, std::numeric_limits<double>::quiet_NaN()).empty());` |
| `nscad/tests/edit/edit_offset.cpp:313` | tests (TEST) | - | LES-INTERNAL-002 | `ASSERT_FALSE(db.trim_entity(line, {other}, {std::numeric_limits<double>::quiet_NaN(), 0.0}));` |
| `nscad/tests/edit/edit_trim.cpp:192` | tests (TEST) | - | LES-INTERNAL-002 | `ASSERT_FALSE(db.extend_entity(line, {}, {std::numeric_limits<double>::quiet_NaN(), 0.0}));` |
| `nscad/tests/edit/edit_trim.cpp:234` | tests (TEST) | - | LES-INTERNAL-002 | `const double nan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/geometry/attribute_explode_metrics.cpp:124` | tests (TEST) | - | LES-INTERNAL-002 | `nan_def.text_height = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/geometry/boolean_basics.cpp:140` | tests (TEST) | - | LES-INTERNAL-002 | `{10.0, std::numeric_limits<double>::quiet_NaN()},` |
| `nscad/tests/geometry/bulge.cpp:297` | tests (TEST) | - | LES-INTERNAL-002 | `const double nan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/geometry/bulge_polyline_shapes.cpp:213` | tests (TEST) | - | LES-INTERNAL-002 | `const double nan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/geometry/constraint_solver.cpp:1197` | tests (TEST) | - | LES-INTERNAL-002 | `lost.anchor_b = {std::numeric_limits<double>::quiet_NaN(), 0.0};` |
| `nscad/tests/geometry/geometry_primitives.cpp:469` | tests (TEST) | - | LES-INTERNAL-002 | `const double nan_insets[4] = {1.0, std::numeric_limits<double>::quiet_NaN(), 1.0, 1.0};` |
| `nscad/tests/geometry/geometry_primitives.cpp:511` | tests (TEST) | - | LES-INTERNAL-002 | `ASSERT_FALSE(policy::checked_floor_to_int64(std::numeric_limits<double>::quiet_NaN(), i64));` |
| `nscad/tests/geometry/geometry_primitives.cpp:512` | tests (TEST) | - | LES-INTERNAL-002 | `ASSERT_FALSE(policy::checked_ceil_to_int64(std::numeric_limits<double>::quiet_NaN(), i64));` |
| `nscad/tests/geometry/geometry_primitives.cpp:513` | tests (TEST) | - | LES-INTERNAL-002 | `ASSERT_FALSE(policy::checked_floor_to_size(std::numeric_limits<double>::quiet_NaN(), sz));` |
| `nscad/tests/geometry/geometry_primitives.cpp:514` | tests (TEST) | - | LES-INTERNAL-002 | `ASSERT_FALSE(policy::checked_ceil_to_size(std::numeric_limits<double>::quiet_NaN(), sz));` |
| `nscad/tests/geometry/geometry_primitives.cpp:663` | tests (TEST) | - | LES-INTERNAL-002 | `const double qnan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/geometry/geometry_primitives.cpp:758` | tests (TEST) | - | LES-INTERNAL-002 | `volatile double qnan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/geometry/geometry_primitives.cpp:835` | tests (TEST) | - | LES-INTERNAL-002 | `volatile double nan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/geometry/intersect_circle_circle.cpp:43` | tests (TEST) | - | LES-INTERNAL-002 | `const double nan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/geometry/polygon_basics.cpp:95` | tests (TEST) | - | LES-INTERNAL-002 | `const double nan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/geometry/polygon_offset.cpp:499` | tests (TEST) | - | LES-INTERNAL-002 | `std::numeric_limits<double>::quiet_NaN(),` |
| `nscad/tests/geometry/polygon_offset.cpp:924` | tests (TEST) | - | LES-INTERNAL-002 | `const double nan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/geometry/polygon_slice.cpp:30` | tests (TEST) | - | LES-INTERNAL-002 | `const double nan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/geometry/region_basics.cpp:103` | tests (TEST) | - | LES-INTERNAL-002 | `const double nan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/geometry/selection_set_transforms.cpp:521` | tests (TEST) | - | LES-INTERNAL-002 | `ASSERT_EQ(db.move_selection({std::numeric_limits<double>::quiet_NaN(), 0.0}), std::size_t{0});` |
| `nscad/tests/geometry/selection_set_transforms.cpp:537` | tests (TEST) | - | LES-INTERNAL-002 | `std::numeric_limits<double>::quiet_NaN(), 0.0)),` |
| `nscad/tests/geometry/snap_engine.cpp:206` | tests (TEST) | - | LES-INTERNAL-002 | `static_assert(snap_supports(EntityType::Line, SnapMode::Endpoint));` |
| `nscad/tests/geometry/snap_engine.cpp:207` | tests (TEST) | - | LES-INTERNAL-002 | `static_assert(snap_supports(EntityType::Line, SnapMode::Midpoint));` |
| `nscad/tests/geometry/snap_engine.cpp:208` | tests (TEST) | - | LES-INTERNAL-002 | `static_assert(snap_supports(EntityType::Line, SnapMode::Perpendicular));` |
| `nscad/tests/geometry/snap_engine.cpp:209` | tests (TEST) | - | LES-INTERNAL-002 | `static_assert(snap_supports(EntityType::Line, SnapMode::Nearest));` |
| `nscad/tests/geometry/snap_engine.cpp:210` | tests (TEST) | - | LES-INTERNAL-002 | `static_assert(!snap_supports(EntityType::Line, SnapMode::Center));` |
| `nscad/tests/geometry/snap_engine.cpp:211` | tests (TEST) | - | LES-INTERNAL-002 | `static_assert(!snap_supports(EntityType::Line, SnapMode::None));` |
| `nscad/tests/geometry/snap_engine.cpp:214` | tests (TEST) | - | LES-INTERNAL-002 | `static_assert(snap_supports(EntityType::Polyline, SnapMode::Endpoint));` |
| `nscad/tests/geometry/snap_engine.cpp:215` | tests (TEST) | - | LES-INTERNAL-002 | `static_assert(snap_supports(EntityType::Polyline, SnapMode::Midpoint));` |
| `nscad/tests/geometry/snap_engine.cpp:216` | tests (TEST) | - | LES-INTERNAL-002 | `static_assert(snap_supports(EntityType::Polyline, SnapMode::Perpendicular));` |
| `nscad/tests/geometry/snap_engine.cpp:217` | tests (TEST) | - | LES-INTERNAL-002 | `static_assert(snap_supports(EntityType::Polyline, SnapMode::Nearest));` |
| `nscad/tests/geometry/snap_engine.cpp:218` | tests (TEST) | - | LES-INTERNAL-002 | `static_assert(!snap_supports(EntityType::Polyline, SnapMode::Center));` |
| `nscad/tests/geometry/snap_engine.cpp:221` | tests (TEST) | - | LES-INTERNAL-002 | `static_assert(snap_supports(EntityType::Arc, SnapMode::Endpoint));` |
| `nscad/tests/geometry/snap_engine.cpp:222` | tests (TEST) | - | LES-INTERNAL-002 | `static_assert(snap_supports(EntityType::Arc, SnapMode::Midpoint));` |
| `nscad/tests/geometry/snap_engine.cpp:223` | tests (TEST) | - | LES-INTERNAL-002 | `static_assert(snap_supports(EntityType::Arc, SnapMode::Center));` |
| `nscad/tests/geometry/snap_engine.cpp:224` | tests (TEST) | - | LES-INTERNAL-002 | `static_assert(snap_supports(EntityType::Arc, SnapMode::Nearest));` |
| `nscad/tests/geometry/snap_engine.cpp:225` | tests (TEST) | - | LES-INTERNAL-002 | `static_assert(snap_supports(EntityType::Arc, SnapMode::Tangent));` |
| `nscad/tests/geometry/snap_engine.cpp:226` | tests (TEST) | - | LES-INTERNAL-002 | `static_assert(!snap_supports(EntityType::Arc, SnapMode::Perpendicular));` |
| `nscad/tests/geometry/snap_engine.cpp:229` | tests (TEST) | - | LES-INTERNAL-002 | `static_assert(snap_supports(EntityType::Circle, SnapMode::Center));` |
| `nscad/tests/geometry/snap_engine.cpp:230` | tests (TEST) | - | LES-INTERNAL-002 | `static_assert(snap_supports(EntityType::Circle, SnapMode::Nearest));` |
| `nscad/tests/geometry/snap_engine.cpp:231` | tests (TEST) | - | LES-INTERNAL-002 | `static_assert(snap_supports(EntityType::Circle, SnapMode::Tangent));` |
| `nscad/tests/geometry/snap_engine.cpp:232` | tests (TEST) | - | LES-INTERNAL-002 | `static_assert(!snap_supports(EntityType::Circle, SnapMode::Endpoint));` |
| `nscad/tests/geometry/snap_engine.cpp:233` | tests (TEST) | - | LES-INTERNAL-002 | `static_assert(!snap_supports(EntityType::Line, SnapMode::Tangent));` |
| `nscad/tests/geometry/snap_engine.cpp:234` | tests (TEST) | - | LES-INTERNAL-002 | `static_assert(!snap_supports(EntityType::Circle, SnapMode::Midpoint));` |
| `nscad/tests/geometry/snap_engine.cpp:237` | tests (TEST) | - | LES-INTERNAL-002 | `static_assert(!snap_supports(EntityType::Text, SnapMode::Endpoint));` |
| `nscad/tests/geometry/snap_engine.cpp:238` | tests (TEST) | - | LES-INTERNAL-002 | `static_assert(!snap_supports(EntityType::Dimension, SnapMode::Nearest));` |
| `nscad/tests/geometry/snap_engine.cpp:239` | tests (TEST) | - | LES-INTERNAL-002 | `static_assert(!snap_supports(EntityType::Insert, SnapMode::Center));` |
| `nscad/tests/geometry/snap_engine.cpp:558` | tests (TEST) | - | LES-INTERNAL-002 | `const SnapResult bad = ends.snap(Point2D{std::numeric_limits<double>::quiet_NaN(), 0.0}, line_only);` |
| `nscad/tests/geometry/snap_engine.cpp:898` | tests (TEST) | - | LES-INTERNAL-002 | `broken.end_pt() = {std::numeric_limits<double>::quiet_NaN(), 0.0};` |
| `nscad/tests/geometry/snap_engine.cpp:912` | tests (TEST) | - | LES-INTERNAL-002 | `const SnapResult bad = engine.snap(Point2D{std::numeric_limits<double>::quiet_NaN(), 0.0}, db);` |
| `nscad/tests/geometry/snap_engine.cpp:928` | tests (TEST) | - | LES-INTERNAL-002 | `circle.radius() = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/geometry/transform2d_basics.cpp:334` | tests (TEST) | - | LES-INTERNAL-002 | `const double nan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/geometry/transform2d_basics.cpp:347` | tests (TEST) | - | LES-INTERNAL-002 | `volatile double nan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/geometry/transform2d_basics.cpp:410` | tests (TEST) | - | LES-INTERNAL-002 | `nan_box.max_pt.x = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/hatch/pattern_table.cpp:15` | tests (TEST) | - | LES-INTERNAL-002 | `static_assert(!Registers<PatternTable>);` |
| `nscad/tests/hatch/pattern_table.cpp:16` | tests (TEST) | - | LES-INTERNAL-002 | `static_assert(!std::is_default_constructible_v<PatternTable>);` |
| `nscad/tests/input_gate/attdef_rule.cpp:34` | tests (TEST) | - | LES-INTERNAL-002 | `constexpr double NaN = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/input_gate/bounds_non_finite.cpp:13` | tests (TEST) | - | LES-INTERNAL-002 | `const double NaN = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/input_gate/dimension_calculate_errors.cpp:12` | tests (TEST) | - | LES-INTERNAL-002 | `const double NaN = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/input_gate/dimension_style_contract.cpp:13` | tests (TEST) | - | LES-INTERNAL-002 | `const double NaN = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/input_gate/edit_api_errors.cpp:12` | tests (TEST) | - | LES-INTERNAL-002 | `const double NaN = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/input_gate/entity_common_fields.cpp:59` | tests (TEST) | - | LES-INTERNAL-002 | `std::numeric_limits<double>::quiet_NaN()};` |
| `nscad/tests/input_gate/entity_type_fields.cpp:36` | tests (TEST) | - | LES-INTERNAL-002 | `constexpr double NaN = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/input_gate/geometry_non_finite.cpp:10` | tests (TEST) | - | LES-INTERNAL-002 | `const double NaN = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/input_gate/layer_record_rule.cpp:33` | tests (TEST) | - | LES-INTERNAL-002 | `std::numeric_limits<double>::quiet_NaN()};` |
| `nscad/tests/input_gate/measure_input.cpp:25` | tests (TEST) | - | LES-INTERNAL-002 | `constexpr double kNaN = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/input_gate/mtext_leader_no_repair.cpp:19` | tests (TEST) | - | LES-INTERNAL-002 | `constexpr double kNaN = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/input_gate/operation_result_errors.cpp:12` | tests (TEST) | - | LES-INTERNAL-002 | `const double NaN = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/input_gate/polygon_validation.cpp:13` | tests (TEST) | - | LES-INTERNAL-002 | `const double NaN = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/input_gate/semantic_field.cpp:121` | tests (TEST) | - | LES-INTERNAL-002 | `ASSERT_TRUE(refused(segment({field("w", real_value(std::numeric_limits<double>::quiet_NaN()))})));` |
| `nscad/tests/input_gate/style_tables_measure_errors.cpp:12` | tests (TEST) | - | LES-INTERNAL-002 | `const double NaN = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/input_gate/transform_snap_errors.cpp:12` | tests (TEST) | - | LES-INTERNAL-002 | `const double NaN = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/internal/exact_predicates.cpp:38` | tests (TEST) | - | LES-INTERNAL-002 | `volatile double nan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/internal/exact_predicates.cpp:90` | tests (TEST) | - | LES-INTERNAL-002 | `const double nan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/internal/exact_predicates.cpp:205` | tests (TEST) | - | LES-INTERNAL-002 | `volatile double nan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/internal/exact_predicates.cpp:239` | tests (TEST) | - | LES-INTERNAL-002 | `volatile double nan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/internal/exact_predicates.cpp:251` | tests (TEST) | - | LES-INTERNAL-002 | `volatile double nan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/persistence/hostile_characterization.cpp:53` | tests (TEST) | - | LES-INTERNAL-002 | `edit.start_pt().x = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/persistence/hostile_characterization.cpp:62` | tests (TEST) | - | LES-INTERNAL-002 | `bad_layer.line_weight = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/persistence/hostile_characterization.cpp:72` | tests (TEST) | - | LES-INTERNAL-002 | `weighted.line_weight = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/refint/hatch.cpp:319` | tests (TEST) | - | LES-INTERNAL-002 | `bad.hatch().angle_rad = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/test_database.cpp:419` | tests (TEST) | - | LES-INTERNAL-002 | `bad.end_pt().x = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/test_determinism_corpus.cpp:84` | tests (TEST) | - | LES-INTERNAL-002 | `static_assert(sizeof(CadEntity) == 248, "CadEntity size must be 248 bytes (wasm32)");` |
| `nscad/tests/test_determinism_corpus.cpp:87` | tests (TEST) | - | LES-INTERNAL-002 | `static_assert(sizeof(CadEntity) == 352, "CadEntity size must be 352 bytes (MSVC, x64)");` |
| `nscad/tests/test_determinism_corpus.cpp:94` | tests (TEST) | - | LES-INTERNAL-002 | `static_assert(sizeof(CadEntity) == 312, "CadEntity size must be 312 bytes (libc++, 64-bit)");` |
| `nscad/tests/test_determinism_corpus.cpp:97` | tests (TEST) | - | LES-INTERNAL-002 | `static_assert(sizeof(CadEntity) == 352, "CadEntity size must be 352 bytes (libstdc++, 64-bit)");` |
| `nscad/tests/test_math_arc.cpp:190` | tests (TEST) | - | LES-INTERNAL-002 | `const double qnan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/test_math_arc.cpp:200` | tests (TEST) | - | LES-INTERNAL-002 | `const double qnan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/test_math_inverse.cpp:92` | tests (TEST) | - | LES-INTERNAL-002 | `ASSERT_TRUE(std::isnan(nm::tan(std::numeric_limits<double>::quiet_NaN())));` |
| `nscad/tests/test_math_inverse.cpp:138` | tests (TEST) | - | LES-INTERNAL-002 | `ASSERT_TRUE(std::isnan(nm::atan(std::numeric_limits<double>::quiet_NaN())));` |
| `nscad/tests/test_math_inverse.cpp:194` | tests (TEST) | - | LES-INTERNAL-002 | `const double qnan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/test_math_migration_geometry.cpp:152` | tests (TEST) | - | LES-INTERNAL-002 | `const double qnan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/test_math_migration_geometry.cpp:174` | tests (TEST) | - | LES-INTERNAL-002 | `ASSERT_TRUE(std::isnan(nd::reduce_large_angle(std::numeric_limits<double>::quiet_NaN())));` |
| `nscad/tests/test_math_trig.cpp:167` | tests (TEST) | - | LES-INTERNAL-002 | `const double qnan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/test_mtext.cpp:65` | tests (TEST) | - | LES-INTERNAL-002 | `const auto nan_width = MText::wrap("hello world", std::numeric_limits<double>::quiet_NaN(), 1e-3);` |
| `nscad/tests/test_mtext.cpp:78` | tests (TEST) | - | LES-INTERNAL-002 | `const auto nan_height = MText::wrap("hello world", 1.0, std::numeric_limits<double>::quiet_NaN());` |
| `nscad/tests/test_r412_cleanup.cpp:12` | tests (TEST) | - | LES-INTERNAL-002 | `const double NaN = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/test_styles.cpp:93` | tests (TEST) | - | LES-INTERNAL-002 | `nan_pattern.pattern = {10.0, std::numeric_limits<double>::quiet_NaN()};` |
| `nscad/tests/test_styles.cpp:162` | tests (TEST) | - | LES-INTERNAL-002 | `bad.oblique_angle_rad = std::numeric_limits<double>::quiet_NaN();` |

## Relevant Internal Helpers (33 defs in 5 files)

- `nscad/src/internal/angle_reduce.hpp`
- `nscad/src/internal/exact_crossing.hpp`
- `nscad/src/internal/exact_orient.hpp`
- `nscad/src/internal/polygon_internal.hpp`
- `nscad/src/internal/tolerance.hpp`
