# Plan Prep: ga-bulge-arc batch 1

- **Schema:** `plan-prep-frozen-v1`
- **Unit:** `ga-bulge-arc` (`wiki/sources/mod-geometry.md`)
- **Batch:** `1`
- **Base commit:** `5fbfe27`
- **Batch ACT IDs:** `ACT-GEOMETRY-060`, `ACT-GEOMETRY-061`, `ACT-GEOMETRY-073`, `ACT-GEOMETRY-074`
- **Remaining APPROVED:** 11
- **Next proposed ACT ID:** `PROPOSED:ACT-GEOMETRY-076`

## Batch ACT Rows and Verdict Item Mapping

| ACT ID | Kind | Target | Verdict Items | Decision |
|---|---|---|---|---|
| `ACT-GEOMETRY-060` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:548-554` | Item 7 | Finite Straight and finite short-chord Degenerate keep chord midpoint, chord length and area 0. Invalid NaN Inf overflowing chord or Arc overflow returns quiet_NaN. Non-finite check stays first. BulgeKind stays Straight Arc Degenerate. Ring scans all finite pts and the full bulges span before n<2. |
| `ACT-GEOMETRY-061` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:556-562` | Item 8 | Finite Straight and finite short-chord Degenerate keep chord midpoint, chord length and area 0. Invalid NaN Inf overflowing chord or Arc overflow returns quiet_NaN. Non-finite check stays first. BulgeKind stays Straight Arc Degenerate. Ring scans all finite pts and the full bulges span before n<2. |
| `ACT-GEOMETRY-073` | `TEST_GAP` | `nscad/tests/geometry/bulge_arc_math.cpp:309-322` | Item 18 | Finite Straight and finite short-chord Degenerate keep chord midpoint, chord length and area 0. Invalid NaN Inf overflowing chord or Arc overflow returns quiet_NaN. Non-finite check stays first. BulgeKind stays Straight Arc Degenerate. Ring scans all finite pts and the full bulges span before n<2. |
| `ACT-GEOMETRY-074` | `TEST_GAP` | `nscad/tests/geometry/bulge.cpp:22-23` | Item 19 | Finite Straight and finite short-chord Degenerate keep chord midpoint, chord length and area 0. Invalid NaN Inf overflowing chord or Arc overflow returns quiet_NaN. Non-finite check stays first. BulgeKind stays Straight Arc Degenerate. Ring scans all finite pts and the full bulges span before n<2. |

## Batch Verdict Item Texts

### Item 7 - bulge_midpoint returns the finite chord midpoint on a NaN or Inf bulge (DEFECT; ACT-GEOMETRY-060)

**Verdict:** DEFECT

**Difference:** clear_defect. undocumented contract. The header states the arc midpoint, or the chord midpoint when the segment has no arc, and does not name a NaN or Inf bulge (nscad/include/nscad/geometry.hpp:569-571). bulge_kind classifies that input Degenerate and bulge_arc rejects it. GEOS documents the arc midpoint as a curve quantity (research.md:209-210, https://libgeos.org/doxygen/classgeos_1_1geom_1_1CircularArc.html). No researched system documents a finite chord midpoint for a non-finite bulge (research.md:475-482). Tree-2.2 and LES-INTERNAL-002 forbid a finite sentinel on non-finite input.

**Criteria:**

- Mathematical correctness: on (0,0)-(2,0) a NaN bulge returns midpoint (1,0) with val_finite=1, while kind is 2 and arc_hit is 0. +Inf and -Inf return the same finite midpoint (1,0).
- Numerical stability and determinism: identical at -O0 and -O2.
- 2D CAD scale: the finite fallback is independent of the 1e8 m envelope; a poisoned bulge still yields a legal-looking point.
- Kernel simplicity: returning a quiet NaN point on Degenerate non-finite input is one extra gate beside the existing chord fallback for finite Straight and short-chord cases.
- Kernel Design Tree consistency: Tree-2.2 and Tree-3.1 are contradicted. F01-F04 reject the same input; F05 publishes a finite point.

**Tree:** EV:SOURCE Tree-2.2 (non-pending, contradicted). EV:SOURCE Tree-3.1 (non-pending, contradicted).

**Evidence:** EV:CELL F05.bulge.C1 evidence/vf_gba_w1 EV:CELL F05.bulge.C2 evidence/vf_gba_w1 EV:MEASURED evidence/vf_gba_w1-O0.txt:13-14 EV:MEASURED evidence/vf_gba_w1-O2.txt:13-14 EV:SOURCE nscad/include/nscad/geometry.hpp:569-571 EV:SOURCE nscad/src/geometry/Geometry.cpp:548-553 EV:SOURCE LES-INTERNAL-002 EV:SOURCE Tree-2.2 EV:SOURCE Tree-3.1

**Sources:** internal.md:33-34, internal.md:58, internal.md:66; passes/probe-matrix/b4/cells.md:21-22; passes/siblings/report.md:37; passes/copy-sweep/report.md:25; verify.md:31-32, verify.md:40, verify.md:49 (all VERIFIED); research.md:209-210, research.md:475-482.

### Item 8 - bulge_segment_length returns the finite chord length on a NaN or Inf bulge (DEFECT; ACT-GEOMETRY-061)

**Verdict:** DEFECT

**Difference:** clear_defect. undocumented contract. The header states the arc length, or the chord length, and does not name a NaN or Inf bulge (nscad/include/nscad/geometry.hpp:572-573). GEOS documents "Return the length of the arc." (research.md:241-242, https://libgeos.org/doxygen/classgeos_1_1geom_1_1CircularArc.html). On the measured non-finite bulge the classification siblings reject and the length is the finite chord 2.

**Criteria:**

- Mathematical correctness: NaN bulge returns length 2 with val_finite=1. +Inf and -Inf return length 2. The chord oracle distance is 2 abs 0, which is the Straight length, while kind is Degenerate.
- Numerical stability and determinism: identical at -O0 and -O2.
- 2D CAD scale: a poisoned bulge still yields a legal length inside any envelope.
- Kernel simplicity: a quiet NaN length on non-finite Degenerate input matches the sibling reject of F01-F04.
- Kernel Design Tree consistency: Tree-2.2 and Tree-3.1 are contradicted.

**Tree:** EV:SOURCE Tree-2.2 (non-pending, contradicted). EV:SOURCE Tree-3.1 (non-pending, contradicted).

**Evidence:** EV:CELL F06.bulge.C1 evidence/vf_gba_w1 EV:CELL F06.bulge.C2 evidence/vf_gba_w1 EV:MEASURED evidence/vf_gba_w1-O0.txt:15-16 EV:MEASURED evidence/vf_gba_w1-O2.txt:15-16 EV:REFERENCE evidence/vf_gba_oracle.ref.txt:34 EV:SOURCE nscad/include/nscad/geometry.hpp:572-573 EV:SOURCE nscad/src/geometry/Geometry.cpp:556-561 EV:SOURCE LES-INTERNAL-002 EV:SOURCE Tree-2.2 EV:SOURCE Tree-3.1

**Sources:** internal.md:35-36, internal.md:59, internal.md:70; passes/probe-matrix/b4/cells.md:48-49; passes/siblings/report.md:38; passes/copy-sweep/report.md:28; verify.md:33, verify.md:42, verify.md:53 (all VERIFIED); research.md:241-242, research.md:475-482.

### Item 18 - no listed test drives the F05-F08 NaN, Inf, overflow or excess-span paths (DEFECT; ACT-GEOMETRY-073)

**Verdict:** DEFECT

**Difference:** clear_defect. The existing-tests pass records that no assertion calls bulge_midpoint, bulge_segment_length, bulge_segment_area or bulge_ring_signed_area with a NaN or Inf bulge, a NaN point, or an excess NaN bulge (passes/existing-tests/report.md:23). BulgeArc_NoArcCases comments that a non-finite value makes the midpoint the chord midpoint and the area 0, while the assertions only require bulge_arc false for NaN, the chord midpoint for finite bulge 1e-13, and area 0 for bulge 0 (nscad/tests/geometry/bulge_arc_math.cpp:309-322). LES-POLICY-011 requires a driving test of the defect paths. The defect behaviour itself is VERIFIED in Items 7-14 and Item 20. No researched system is cited for this coverage gap (research.md:475-482).

**Criteria:**

- Mathematical correctness: the untested paths are the finite sentinels of Items 7-14 and Item 20.
- Numerical stability and determinism: those measured lines are identical at -O0 and -O2, so a driving test is level independent.
- 2D CAD scale: the untested paths include the envelope-adjacent overflow drives of Items 10 and 14.
- Kernel simplicity: the drives belong in the existing bulge and input-gate tests.
- Kernel Design Tree consistency: Tree-3.2 requires the pinning tests to be rewritten in the same step as the fix.

**Tree:** EV:SOURCE Tree-3.2 (non-pending, contradicted).

**Evidence:** EV:MEASURED evidence/vf_gba_w1-O0.txt:13-31 EV:MEASURED evidence/vf_gba_w1-O2.txt:13-31 EV:SOURCE nscad/tests/geometry/bulge_arc_math.cpp:309-322 EV:SOURCE nscad/tests/geometry/bulge.cpp:19-36 EV:SOURCE LES-POLICY-011 EV:SOURCE Tree-3.2

**Sources:** passes/existing-tests/report.md:13-14, passes/existing-tests/report.md:23, passes/existing-tests/report.md:28; verify.md:31-38 (VERIFIED defect drives); research.md:475-482.

### Item 19 - is_arc_bulge has no direct call in nscad/tests (DEFECT; ACT-GEOMETRY-074)

**Verdict:** DEFECT

**Difference:** clear_defect. The existing-tests pass records that is_arc_bulge has no call in nscad/tests, while bulge_kind is covered on finite Straight, Arc and overflowing-chord Degenerate inputs (passes/existing-tests/report.md:31). LES-INTERNAL-004 applies to header-only internal predicates and does not cover this Geometry.cpp function. Tree-3.2 requires the whole surface of a predicate to be tested. The boolean contract itself is CORRECT in Item 2; the gap is coverage. No researched system publishes this named predicate (research.md:507-509).

**Criteria:**

- Mathematical correctness: Item 2 is the contract; this item is the missing direct test of that contract.
- Numerical stability and determinism: the measured is_arc=0 drive of Item 2 is identical at -O0 and -O2.
- 2D CAD scale: a direct test can use the same envelope and threshold drives as bulge_kind.
- Kernel simplicity: one TEST_CASE that calls is_arc_bulge beside bulge_kind is enough.
- Kernel Design Tree consistency: Tree-3.2 requires the whole surface of a predicate to be tested.

**Tree:** EV:SOURCE Tree-3.2 (non-pending, coverage gap).

**Evidence:** EV:MEASURED evidence/vf_gba_w1-O0.txt:13 EV:MEASURED evidence/vf_gba_w1-O2.txt:13 EV:SOURCE nscad/include/nscad/geometry.hpp:562-563 EV:SOURCE nscad/src/geometry/Geometry.cpp:491-492 EV:SOURCE nscad/tests/geometry/bulge.cpp:22-23 EV:SOURCE Tree-3.2

**Sources:** passes/existing-tests/report.md:31; verify.md:31 (VERIFIED is_arc=0 on the NaN bulge); research.md:507-509.


## Later Batches (APPROVED, not deferred)

- Batch 2: `ACT-GEOMETRY-062`, `ACT-GEOMETRY-063`, `ACT-GEOMETRY-064`, `ACT-GEOMETRY-065`, `ACT-GEOMETRY-066`, `ACT-GEOMETRY-067`, `ACT-GEOMETRY-075`

## Existing OPEN Rows in This Unit

- `ACT-GEOMETRY-068` (`DEFECT`) `nscad/src/edit/Grip.cpp:47-48`
- `ACT-GEOMETRY-069` (`DEFECT`) `nscad/src/snap/SnapEngine.cpp:295-296`
- `ACT-GEOMETRY-071` (`DEFECT`) `nscad/src/geometry/Entity.cpp:36-42`

## Changed Functions (this batch only)

- `nscad::kernel::bulge_midpoint` @ `nscad/src/geometry/Geometry.cpp:548-554` `Point2D (const Point2D &, const Point2D &, double) noexcept`
- `nscad::kernel::bulge_segment_length` @ `nscad/src/geometry/Geometry.cpp:556-562` `double (const Point2D &, const Point2D &, double) noexcept`

## Undocumented Contracts

### Required (batch items - Q2 must carry DOCUMENT or CHANGE)

- `ACT-GEOMETRY-060` -> Item 7 (DEFECT): bulge_midpoint returns the finite chord midpoint on a NaN or Inf bulge
- `ACT-GEOMETRY-061` -> Item 8 (DEFECT): bulge_segment_length returns the finite chord length on a NaN or Inf bulge

### Related CORRECT items (informational)

- (none)

## Coverage List 1: Callers (Q1 required)

- `nscad::kernel::bulge_midpoint`: direct_callers=3, affected_modules=3, transitive_blast_radius=6, callees=3
  - direct caller: `nscad::kernel::grip_points` (short: `grip_points`) @ `nscad/src/edit/Grip.cpp:18` (call sites: `nscad/src/edit/Grip.cpp:48`)
  - direct caller: `nscad::kernel::stretch_grip` (short: `stretch_grip`) @ `nscad/src/edit/Grip.cpp:281` (call sites: `nscad/src/edit/Grip.cpp:350`)
  - direct caller: `nscad::kernel::snap` (short: `snap`) @ `nscad/src/snap/SnapEngine.cpp:225` (call sites: `nscad/src/snap/SnapEngine.cpp:296`)
- `nscad::kernel::bulge_segment_length`: direct_callers=0, affected_modules=0, transitive_blast_radius=0, callees=2

Source/include caller files (direct + call sites): 3 files, 5 call sites (full list in `plan-prep-frozen.json`)
- `nscad/include/nscad/geometry.hpp`
- `nscad/src/edit/Grip.cpp`
- `nscad/src/snap/SnapEngine.cpp`

## Coverage List 2: Existing Tests (Q3 required, always on)

Test files: 4
- `nscad/tests/geometry/bulge.cpp` (direct AST test)
- `nscad/tests/geometry/bulge_arc_math.cpp` (direct AST test)
- `nscad/tests/geometry/grip_points_stretch.cpp` (direct AST test)
- `nscad/tests/test_math_migration_edit.cpp` (transitive FrozenBits pin)

Test call sites: 22 (full list in `plan-prep-frozen.json`)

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
- `LES-INTERNAL-004` (`TEST_HYGIENE`): Header-only exact predicates need direct production-symbol tests
  - **Anti-Pattern:** Relying only on transitive boolean/tolerance characterization tests leaves `orient_sign`, `same_value`, `arc_angle_tol`, and crossing helpers at Direct (0) AST coverage with no oracle pins for NaN, parameter boundaries, or tie cases.
  - **Verified Rule:** Add `nscad/tests/internal/exact_predicates.cpp` calling production symbols in the three internal headers; register it in `kernel_tests` via `CMakeLists.txt`.
  - **Principle:** A header-only predicate is called directly by a test of its production symbol; transitive tests do not count.
  - **Applies To:** an inline function in `nscad/src/internal/*.hpp` with no direct call in `nscad/tests`
- `LES-POLICY-011` (`TEST_HYGIENE`): Tests that pin a defect are rewritten in the same step as the fix
  - **Anti-Pattern:** `Bulge_SagittaAboveDistIsArc` asserted exactly 3 points and an apex sample at `y = -2e-6` for a 2e-6 bulge with 1e-9 chord error, which locked the 0.01 rad floor (the step sagitta was about 500 times the requested bound). In the math module, tests pinned fmod-based sine and cosine bits at 1e7 and asserted bit-equality with an fmod twin.
  - **Verified Rule:** List, per fix, every existing assertion that pins the defective value (file and line), and change them in the same step to range or truth-based assertions (point-count range, ULP distance to an oracle). Never keep a passing test that pins wrong behavior.
  - **Principle:** A test that pins a defective value is changed in the same step as the fix to a range or truth-based assertion; a passing test is never kept for that reason.
  - **Applies To:** an assertion in `nscad/tests` that asserts the exact defective value (point count, bits, apex sample) of the function being fixed

## Coverage List 4: Verdict Hits (helpers + sweep lessons)

- **Total unique `(file, line)` verdict hits:** 156 (full list in `plan-prep-frozen.json`)
- **Multi-source merged locations:** 0

| Source | Unique Hits |
|---|---:|
| `LES-INTERNAL-002` | 148 |
| `changed-fn:nscad::kernel::bulge_midpoint` | 4 |
| `changed-fn:nscad::kernel::bulge_segment_length` | 1 |
| `round1-review` | 3 |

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
| `nscad/include/nscad/geometry.hpp:563` | geometry-primitives (AUDITED (0730f1e)) | - | round1-review | `[[nodiscard]] static bool is_arc_bulge(const Point2D& p1, const Point2D& p2, double bulge) noexcept;` |
| `nscad/include/nscad/geometry.hpp:571` | geometry-primitives (AUDITED (0730f1e)) | - | changed-fn:nscad::kernel::bulge_midpoint | `[[nodiscard]] static Point2D bulge_midpoint(const Point2D& p1, const Point2D& p2, double bulge) noexcept;` |
| `nscad/include/nscad/geometry.hpp:573` | geometry-primitives (AUDITED (0730f1e)) | - | changed-fn:nscad::kernel::bulge_segment_length | `[[nodiscard]] static double bulge_segment_length(const Point2D& p1, const Point2D& p2, double bulge) noexcept;` |
| `nscad/include/nscad/policy.hpp:181` | policy (AUDITED (c1d496b)) | ACT-POLICY-004 | LES-INTERNAL-002 | `static_assert(MAX_SIZE_FROM_DOUBLE >= 0.0 && MAX_SIZE_FROM_DOUBLE <= MAX_SAFE_INTEGRAL,` |
| `nscad/include/nscad/policy.hpp:183` | policy (AUDITED (c1d496b)) | ACT-POLICY-004 | LES-INTERNAL-002 | `static_assert(static_cast<std::uint64_t>(MAX_SIZE_FROM_DOUBLE) <= static_cast<std::uint64_t>(SIZE_MAX),` |
| `nscad/src/edit/Grip.cpp:48` | edit-grip (PENDING) | ACT-GEOMETRY-068 | changed-fn:nscad::kernel::bulge_midpoint | `const Point2D mid = Geometry::bulge_midpoint(p1, p2, b);` |
| `nscad/src/edit/Grip.cpp:350` | edit-grip (PENDING) | - | changed-fn:nscad::kernel::bulge_midpoint | `const Point2D mid = Geometry::bulge_midpoint(ent->points()[grip.sub_index], ent->points()[next_idx], b);` |
| `nscad/src/geometry/Geometry.cpp:103` | ga-distance-intersect (AUDITED (0a2ff18)) | - | LES-INTERNAL-002 | `const double nan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/src/geometry/Geometry.cpp:127` | ga-distance-intersect (AUDITED (0a2ff18)) | - | LES-INTERNAL-002 | `return std::numeric_limits<double>::quiet_NaN();` |
| `nscad/src/geometry/Geometry.cpp:279` | ga-angle-clip-offset (AUDITED (5fbfe27)) | - | LES-INTERNAL-002 | `return std::numeric_limits<double>::quiet_NaN();` |
| `nscad/src/geometry/Geometry.cpp:300` | ga-angle-clip-offset (AUDITED (5fbfe27)) | - | LES-INTERNAL-002 | `return std::numeric_limits<double>::quiet_NaN();` |
| `nscad/src/geometry/Geometry.cpp:307` | ga-angle-clip-offset (AUDITED (5fbfe27)) | - | LES-INTERNAL-002 | `return std::numeric_limits<double>::quiet_NaN();` |
| `nscad/src/geometry/Geometry.cpp:432` | ga-angle-clip-offset (AUDITED (5fbfe27)) | - | LES-INTERNAL-002 | `const double nan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/src/geometry/Geometry.cpp:491` | ga-bulge-arc (PENDING) | - | round1-review | `bool Geometry::is_arc_bulge(const Point2D& p1, const Point2D& p2, double bulge) noexcept {` |
| `nscad/src/geometry/Geometry.cpp:611` | ga-tessellate-curves (PENDING) | ACT-GEOMETRY-070, ACT-GEOMETRY-072 | round1-review | `if (is_arc_bulge(pts[i], pts[(i + 1) % n], bulges[i])) has_arc = true;` |
| `nscad/src/geometry/Point.cpp:26` | geometry-primitives (AUDITED (0730f1e)) | - | LES-INTERNAL-002 | `const double nan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/src/geometry/Transform2D.cpp:79` | transform2d (AUDITED (3a57002)) | - | LES-INTERNAL-002 | `const double nan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/src/internal/exact_crossing.hpp:243` | exact-predicates (AUDITED (e84897a)) | - | LES-INTERNAL-002 | `assert(!den.mag.limbs.empty());` |
| `nscad/src/internal/exact_crossing.hpp:245` | exact-predicates (AUDITED (e84897a)) | - | LES-INTERNAL-002 | `return std::numeric_limits<double>::quiet_NaN();` |
| `nscad/src/internal/exact_orient.hpp:72` | exact-predicates (AUDITED (e84897a)) | - | LES-INTERNAL-002 | `assert(exact_range_ok(a) && exact_range_ok(b) && exact_range_ok(c));` |
| `nscad/src/internal/json_dom.hpp:194` | json-dom (PENDING) | - | LES-INTERNAL-002 | `static_assert(std::is_integral_v<T> && std::is_integral_v<U>, "integer types required");` |
| `nscad/src/internal/json_dom.hpp:195` | json-dom (PENDING) | - | LES-INTERNAL-002 | `static_assert(sizeof(T) <= sizeof(U), "narrowing conversion only");` |
| `nscad/src/internal/tolerance.hpp:53` | exact-predicates (AUDITED (e84897a)) | - | LES-INTERNAL-002 | `return std::numeric_limits<double>::quiet_NaN();` |
| `nscad/src/snap/SnapEngine.cpp:296` | snap-engine (PENDING) | ACT-GEOMETRY-069 | changed-fn:nscad::kernel::bulge_midpoint | `const Point2D mid = Geometry::bulge_midpoint(p1, p2, b);` |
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

## Round 1 Frozen Sweep Additions

- **Source review:** `plan-review-v1.md`
- **Added new unique verdict hits:** 3
- **Merged into existing verdict hits:** 0

- `grep -En is_arc_bulge nscad/src nscad/include nscad/tests`
