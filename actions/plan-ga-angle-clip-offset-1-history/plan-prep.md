# Plan Prep: ga-angle-clip-offset batch 1

- **Schema:** `plan-prep-v1`
- **Unit:** `ga-angle-clip-offset` (`wiki/sources/mod-geometry.md`)
- **Batch:** `1`
- **Base commit:** `8fc33c5`
- **Batch ACT IDs:** `ACT-GEOMETRY-044`, `ACT-GEOMETRY-045`, `ACT-GEOMETRY-046`, `ACT-GEOMETRY-047`, `ACT-GEOMETRY-051`
- **Remaining APPROVED:** 9
- **Next proposed ACT ID:** `PROPOSED:ACT-GEOMETRY-054`

## Batch ACT Rows and Verdict Item Mapping

| ACT ID | Kind | Target | Verdict Items | Decision |
|---|---|---|---|---|
| `ACT-GEOMETRY-044` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:261` | Item 1 | remove std::fmod and reduce via reduce_pio2/reduce_pio2_large with only if (r >= TWO_PI) r = 0.0 at the end, keeping strict [0, TWO_PI) in double (TWO_PI, 2*TWO_PI, -1e-17 -> 0.0; -TWO_PI -> 2.4492935982947064e-16; 1e7 -> 2.707543636322236); no special multiple-of-TWO_PI rule and no fold_full_turn; do not edit span or store callers; document the [0, TWO_PI) wrap on geometry.hpp:517-518; list all direct callers in the sweep and measure why EditFillet.cpp:134-135 cannot reach a2-a1 == -TWO_PI under the EditFillet.cpp:73-74 phi gate; keep NormalizeAngle_TwoPi, NormalizeAngle_FourPi, NormalizeAngle_TinyNegative and bulge_polyline_shapes.cpp:21 expecting 0; add NormalizeAngle_Large1e7 and tighten NormalizeAngle_MinusTwoPi (2.4492935982947064e-16) in batch 1. |
| `ACT-GEOMETRY-045` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:274-276` | Item 2 | (none) |
| `ACT-GEOMETRY-046` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:309-317` | Item 3 | (none) |
| `ACT-GEOMETRY-047` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:320-328` | Item 5 | (none) |
| `ACT-GEOMETRY-051` | `DESIGN_DECISION` | `nscad/src/geometry/Geometry.cpp:324` | Item 7 | keep policy::is_zero(len) (len <= 1e-6 m) returning {p1, p2} for finite segments in Geometry::extend_segment; document this threshold and its mathematical equivalence to Point2D::normalized() returning {0, 0} on geometry.hpp:512-513; leave DBL_MAX length overflow to ACT-GEOMETRY-047. |

## Batch Verdict Item Texts

### Item 1 - normalize_angle reduces modulo the rounded double TWO_PI and the error reaches production callers (DEFECT; ACT-GEOMETRY-044)

**Verdict:** DEFECT

**Difference:** clear_defect. NSCAD reduces with std::fmod(rad, TWO_PI) against the stored double, while the only documented external intervals belong to angle functions (Boost.Geometry azimuth -pi..pi, PostGIS ST_Azimuth 0..2pi, Open CASCADE 0..PI and -PI..PI) and no researched system documents a standalone wrapping function (research.md:325-332, research.md:750-751). The interval choice [0, 2*pi) is a legitimate design choice; the accuracy of the reduction is not.

**Criteria:**

- Mathematical correctness: at input 1e7 the function returns 2.7075436367120531 while the true 2*pi remainder is 2.707543636322236, abs 3.89817e-10 rad, ulp 877790. At input TWO_PI it returns 0 while the true remainder of that double is 6.283185307179586, a full turn.
- Numerical stability and determinism: the output is identical at -O0 and -O2 and deterministic on the measured platform, but the error grows with the turn count. The sibling detail::reduce_large_angle returns the true remainder 2.707543636322236 at the same input, so the two reducers in the same kernel disagree.
- 2D CAD scale: at radius MAX_COORDINATE the remainder error moves results beyond GEOMETRIC_EPS (1e-6 m). Measured deltas: grip and snap midpoint 0.073187116533517838 m, selection and block explode start grip 0.016393661499023438 m, hatch first segment 0.0018357336521148682 m, trim start grip 0.016217827796936035 m. add_arc rejects a valid arc with error 5 because the kernel span 7.1018302350012164e-10 is below ANGLE_EPS while the true span 1.1000000910144081e-09 is above it, and bounds of that arc is the full envelope box instead of a local box.
- Kernel simplicity: the inline fmod is a second reduction rule beside the shared Payne-Hanek helper; calling the shared helper is the simpler kernel.
- Kernel Design Tree consistency: Tree-1.4 forbids reduction by a rounded fmod(2*pi) and LES-MATH-001 states the same rule. The measured behaviour contradicts both, so it is not a design choice grounded in that branch.

**Tree:** EV:SOURCE Tree-1.4 (non-pending, contradicted). Unit branch 4.1.3 is pending and carries no contract.

**Evidence:** EV:MEASURED evidence/vf_gaco_core-O0.txt:13 EV:MEASURED evidence/vf_gaco_core-O2.txt:13 EV:REFERENCE evidence/vf_gaco_na.ref.txt:9 EV:REFERENCE evidence/vf_gaco_na.ref.txt:10 EV:REFERENCE evidence/vf_gaco_na.ref.txt:13 EV:MEASURED evidence/vf_gaco_callers-O0.txt:13-21 EV:MEASURED evidence/vf_gaco_callers-O2.txt:13-21 EV:SOURCE nscad/src/geometry/Geometry.cpp:260-266 EV:SOURCE nscad/include/nscad/geometry.hpp:517-518 EV:SOURCE nscad/src/internal/angle_reduce.hpp:33 EV:SOURCE nscad/include/nscad/policy.hpp:26-27 EV:SOURCE LES-MATH-001 EV:SOURCE LES-MATH-009

**Sources:** internal.md:43, internal.md:50, internal.md:55, internal.md:56, internal.md:63, internal.md:80-84 (oracle-math:F-1, siblings:F-1, helpers:F-1, lessons:F-1, copy-sweep:F-1, caller-impact:F-1 to caller-impact:F-5); passes/oracle-math/report.md:30; passes/siblings/report.md:41; passes/helpers/report.md:83; passes/lessons/report.md:56; passes/copy-sweep/report.md:40; passes/caller-impact/report.md:76-84; verify.md:43, verify.md:46, verify.md:50, verify.md:51, verify.md:52, verify.md:57-61 (all VERIFIED); research.md:325-332, research.md:750-751.

**Note on LES-MATH-009:** that record lists the surviving std::fmod call as a determinism exception that must be listed with file and line. It does not license the remainder error, and Tree-1.4 and LES-MATH-001 forbid the reduction itself.

### Item 2 - clip_line_to_box accepts a box with a non-finite corner (DEFECT; ACT-GEOMETRY-045)

**Verdict:** DEFECT

**Difference:** clear_defect. QCAD clipToXY sets both endpoints invalid when the line is entirely outside the box (research.md:343-345), GEOS states that its rectangle clip is not guaranteed to return valid results (research.md:386) and Shapely returns an empty collection for input that does not overlap the bounds (research.md:404-405). NSCAD promises the stronger rule in its own header, false for non-finite input, and its Bounds2D siblings fail closed on the same box, so accepting the box is a defect and not a documented trade-off.

**Criteria:**

- Mathematical correctness: a box with a NaN corner has no defined region, yet the function returns intersects=true and enter (-1,5) for a box whose min_pt.x is NaN.
- Numerical stability and determinism: the output is identical at -O0 and -O2, but four of the eight Inf corner drives measure hit=1 and four measure hit=0, so the outcome depends on which corner is poisoned.
- 2D CAD scale: the acceptance is independent of magnitude; at envelope scale every clip against a corrupted box silently succeeds.
- Kernel simplicity: one finite-corner gate, already file-local in Bounds.cpp, aligns the function with its siblings.
- Kernel Design Tree consistency: Tree-2.1 requires non-finite rejection before any numeric comparison for bounds query operations, and LES-GEOMETRY-007 requires a query on a box with a non-finite corner to fail closed. Both are contradicted.

**Tree:** EV:SOURCE Tree-2.1 (non-pending, contradicted).

**Evidence:** EV:CELL F04.box.C1 evidence/vf_gaco_core EV:CELL F04.box.C2 evidence/vf_gaco_core EV:MEASURED evidence/vf_gaco_core-O0.txt:15-26 EV:MEASURED evidence/vf_gaco_core-O2.txt:15-26 EV:MEASURED evidence/vf_gaco_core-O0.txt:30-32 EV:MEASURED evidence/vf_gaco_core-O2.txt:30-32 EV:MEASURED evidence/vf_gaco_sweep2-O0.txt:13 EV:MEASURED evidence/vf_gaco_sweep2-O2.txt:13 EV:SOURCE nscad/src/geometry/Geometry.cpp:274-276 EV:SOURCE nscad/include/nscad/geometry.hpp:510-511 EV:SOURCE nscad/src/geometry/Bounds.cpp:63-80 EV:SOURCE Tree-2.1 EV:SOURCE LES-GEOMETRY-007

**Sources:** internal.md:33, internal.md:34, internal.md:51, internal.md:64 (probe-matrix:F-1, probe-matrix:F-2, siblings:F-2, copy-sweep:F-2); passes/probe-matrix/b1/cells.md:85-86; passes/siblings/report.md:43; passes/copy-sweep/report.md:42; verify.md:38, verify.md:39, verify.md:47, verify.md:53 (all VERIFIED); research.md:343-345, research.md:386, research.md:404-405.

### Item 3 - clip_line_to_box returns a NaN hit for a DBL_MAX span (DEFECT; ACT-GEOMETRY-046)

**Verdict:** DEFECT

**Difference:** clear_defect. The header requires false for overflowing output (nscad/include/nscad/geometry.hpp:510-511), yet the function returns intersects=true with NaN enter.x and exit.x while the exact edge hits are (-1,0) and (1,0). No researched system documents a NaN success for a rectangle clip.

**Criteria:**

- Mathematical correctness: dx = p2.x - p1.x overflows to +Inf, so t0 * dx is not finite and enter.x = p1.x + t0 * dx is NaN; the clamp at the end of the function passes NaN through and the hit is still reported as true.
- Numerical stability and determinism: identical at -O0 and -O2; a NaN result is returned as a valid hit, so every caller that trusts intersects receives a non-finite point.
- 2D CAD scale: the DBL_MAX span is outside the 1e8 m envelope, but the header states the failure rule for overflowing output, so the contract is documented and violated. Inside the envelope dx stays finite and the path is unaffected.
- Kernel simplicity: one finiteness test on enter and exit before returning true is enough.
- Kernel Design Tree consistency: Tree-2.2 requires an explicit failure signal instead of a NaN success, and the sibling principle of LES-GEOMETRY-009 is that a boolean geometry routine does not publish a hit unless every success check has passed.

**Tree:** EV:SOURCE Tree-2.2 (non-pending, contradicted).

**Evidence:** EV:CELL F04.p1.C5 evidence/vf_gaco_core EV:MEASURED evidence/vf_gaco_core-O0.txt:27-28 EV:MEASURED evidence/vf_gaco_core-O2.txt:27-28 EV:REFERENCE evidence/vf_gaco_clip.ref.txt:17 EV:REFERENCE evidence/vf_gaco_clip.ref.txt:24 EV:SOURCE nscad/src/geometry/Geometry.cpp:283-284 EV:SOURCE nscad/src/geometry/Geometry.cpp:309-317 EV:SOURCE nscad/include/nscad/geometry.hpp:510-511 EV:SOURCE Tree-2.2 EV:SOURCE LES-GEOMETRY-009

**Sources:** internal.md:35, internal.md:44, internal.md:52, internal.md:65 (probe-matrix:F-3, oracle-math:F-2, siblings:F-3, copy-sweep:F-3); passes/probe-matrix/b1/cells.md:87; passes/oracle-math/report.md:32; passes/siblings/report.md:45; passes/copy-sweep/report.md:44; verify.md:40, verify.md:44, verify.md:48, verify.md:54 (all VERIFIED); research.md:352-377, research.md:756-757.

### Item 5 - extend_segment drops the requested extension when the length overflows (DEFECT; ACT-GEOMETRY-047)

**Verdict:** DEFECT

**Difference:** clear_defect; undocumented contract. PostGIS ST_LineExtend documents extension of a line by a distance along the line (research.md:446-456). NSCAD returns the input endpoints, so the requested extension is silently dropped. The declaration of extend_segment carries no doc comment, so the overflow behaviour is an undocumented contract.

**Criteria:**

- Mathematical correctness: the length of (0,0)-(DBL_MAX,0) overflows to +Inf, the unit vector v / len collapses to (0,0) and both extended endpoints equal the input endpoints. Measured: (0,0) and (DBL_MAX,0) while the closed-form first endpoint (-1,0) is at distance 1 from the origin.
- Numerical stability and determinism: identical at -O0 and -O2; the sibling Point2D::normalized of the same vector returns NaN, so the two paths of the kernel disagree on the same overflow.
- 2D CAD scale: the DBL_MAX span is outside the 1e8 m envelope. The envelope precondition is documented for segments_overlap (nscad/include/nscad/geometry.hpp:500-501) but not for extend_segment, so nothing tells a caller that this input is out of contract.
- Kernel simplicity: one std::isfinite(len) test before the divide, exactly as Point2D::normalized already does.
- Kernel Design Tree consistency: Tree-2.2 forbids a silent fallback on a degenerate path and LES-GEOMETRY-008 requires NaN when the length is non-finite. Both are contradicted.

**Tree:** EV:SOURCE Tree-2.2 (non-pending, contradicted).

**Evidence:** EV:CELL F05.p2.C5 evidence/vf_gaco_core EV:MEASURED evidence/vf_gaco_core-O0.txt:33 EV:MEASURED evidence/vf_gaco_core-O2.txt:33 EV:REFERENCE evidence/vf_gaco_ext.ref.txt:9 EV:MEASURED evidence/vf_gaco_sweep2-O0.txt:14 EV:MEASURED evidence/vf_gaco_sweep2-O2.txt:14 EV:SOURCE nscad/src/geometry/Geometry.cpp:320-328 EV:SOURCE nscad/include/nscad/geometry.hpp:512-513 EV:SOURCE nscad/include/nscad/geometry.hpp:500-501 EV:SOURCE nscad/src/geometry/Point.cpp:23-32 EV:SOURCE Tree-2.2 EV:SOURCE LES-GEOMETRY-008

**Sources:** internal.md:38, internal.md:45, internal.md:53, internal.md:66 (probe-matrix:F-4, oracle-math:F-3, siblings:F-4, copy-sweep:F-4); passes/probe-matrix/b2/cells.md:65; passes/oracle-math/report.md:34; passes/siblings/report.md:47; passes/copy-sweep/report.md:46; verify.md:41, verify.md:45, verify.md:49, verify.md:55 (all VERIFIED); research.md:446-456, research.md:753-754.

### Item 7 - extend_segment treats a length below GEOMETRIC_EPS as degenerate (DESIGN_DECISION; ACT-GEOMETRY-051)

**Verdict:** DESIGN_DECISION

**Difference:** design_choice; undocumented contract. PostGIS ignores duplicate points and does not add a point for a zero distance (research.md:452-455). NSCAD returns the input endpoints for any segment shorter than GEOMETRIC_EPS (1e-6 m), which is the lower end of the documented 2D CAD scale. The rule is not stated on the extend_segment declaration, so it is an undocumented contract that needs an owner decision: document the rule or gate it explicitly.

**Design source:** EV:SOURCE nscad/include/nscad/policy.hpp:126-127 (header contract of policy::is_zero, which compares |a| <= eps with eps defaulting to GEOMETRIC_EPS at nscad/include/nscad/policy.hpp:26).

**Criteria:**

- Mathematical correctness: a segment shorter than the coordinate resolution of the kernel has no reliable direction, so the extension is dropped instead of being computed from noise. Measured: a segment of length 5e-7 returns the input endpoints because policy::is_zero(len) is true.
- Numerical stability and determinism: identical at -O0 and -O2; the gate is a single comparison against a dimensioned tolerance.
- 2D CAD scale: GEOMETRIC_EPS is 1e-6 m, the documented lower end of the envelope, so the gate sits exactly at the scale boundary.
- Kernel simplicity: one is_zero call, no extra state.
- Kernel Design Tree consistency: Tree-1.1 requires tolerances to carry a physical dimension; comparing a length in metres against GEOMETRIC_EPS in metres is consistent with that branch.

**Tree:** EV:SOURCE Tree-1.1 (non-pending, consistent).

**Evidence:** EV:MEASURED evidence/vf_gaco_core-O0.txt:33 EV:MEASURED evidence/vf_gaco_core-O2.txt:33 EV:SOURCE nscad/src/geometry/Geometry.cpp:323-326 EV:SOURCE nscad/include/nscad/policy.hpp:26-27 EV:SOURCE nscad/include/nscad/policy.hpp:126-127 EV:SOURCE Tree-1.1

**Sources:** passes/siblings/report.md:23, passes/siblings/report.md:59; passes/lessons/report.md:38; verify.md:73 (VERIFIED); research.md:452-455.


## Later Batches (APPROVED, not deferred)

- Batch 2: `ACT-GEOMETRY-048`, `ACT-GEOMETRY-049`, `ACT-GEOMETRY-050`, `ACT-GEOMETRY-053`

## Existing OPEN Rows in This Unit

- (none)

## Changed Functions (this batch only)

- `nscad::kernel::normalize_angle` @ `nscad/src/geometry/Geometry.cpp:260` `double (double) noexcept`
- `nscad::kernel::clip_line_to_box` @ `nscad/src/geometry/Geometry.cpp:269` `Geometry::ClipLineResult (const Point2D &, const Point2D &, const Bounds2D &) noexcept`
- `nscad::kernel::extend_segment` @ `nscad/src/geometry/Geometry.cpp:320` `std::pair<Point2D, Point2D> (const Point2D &, const Point2D &, double, double) noexcept`

## Undocumented Contracts

### Required (batch items - Q2 must carry DOCUMENT or CHANGE)

- `ACT-GEOMETRY-047` -> Item 5 (DEFECT): extend_segment drops the requested extension when the length overflows
- `ACT-GEOMETRY-051` -> Item 7 (DESIGN_DECISION): extend_segment treats a length below GEOMETRIC_EPS as degenerate

### Related CORRECT items (informational)

- Item 4 (CORRECT, mentions clip_line_to_box): clip_line_to_box finite clipping matches the exact reference
- Item 6 (CORRECT, mentions extend_segment): extend_segment finite extension matches the exact reference

## Coverage List 1: Callers (Q1 required)

- `nscad::kernel::normalize_angle`: direct_callers=18, affected_modules=12, transitive_blast_radius=110, callees=0
- `nscad::kernel::clip_line_to_box`: direct_callers=0, affected_modules=0, transitive_blast_radius=0, callees=3
- `nscad::kernel::extend_segment`: direct_callers=0, affected_modules=0, transitive_blast_radius=0, callees=6

Source/include caller files (direct + call sites): 11 files, 47 call sites (full list in `plan-prep.json`)
- `nscad/include/nscad/geometry.hpp`
- `nscad/src/block/BlockMath.cpp`
- `nscad/src/database/DatabaseValidation.cpp`
- `nscad/src/edit/EditFillet.cpp`
- `nscad/src/edit/EditTrim.cpp`
- `nscad/src/edit/Grip.cpp`
- `nscad/src/geometry/Entity.cpp`
- `nscad/src/geometry/Geometry.cpp`
- `nscad/src/hatch/HatchEngine.cpp`
- `nscad/src/selection/Selection.cpp`
- `nscad/src/snap/SnapEngine.cpp`

## Coverage List 2: Existing Tests (Q3 required, always on)

Test files: 8
- `nscad/tests/geometry/block_transform_shapes.cpp` (text ref in nscad/tests)
- `nscad/tests/geometry/geometry_primitives.cpp` (direct AST test)
- `nscad/tests/geometry/normalize_angle_range.cpp` (direct AST test)
- `nscad/tests/geometry/trim_span.cpp` (direct AST test)
- `nscad/tests/input_gate/geometry_non_finite.cpp` (direct AST test)
- `nscad/tests/test_math_migration_annotation.cpp` (transitive FrozenBits pin)
- `nscad/tests/test_math_migration_edit.cpp` (transitive FrozenBits pin)
- `nscad/tests/test_math_migration_geometry.cpp` (transitive FrozenBits pin)

Test call sites: 21 (full list in `plan-prep.json`)

## Coverage List 3: Policy Constants (count summary ONLY)

| Constant | Tolerance Refs (`src+include`) | Test Grep Hits | Command |
|---|---:|---:|---|
| `ANGLE_EPS` | 20 | 10 | `python3 scripts/query_index.py --tolerance ANGLE_EPS` |
| `GEOMETRIC_EPS` | 158 | 161 | `python3 scripts/query_index.py --tolerance GEOMETRIC_EPS` |
| `MAX_COORDINATE` | 19 | 40 | `python3 scripts/query_index.py --tolerance MAX_COORDINATE` |

## Selected Lessons (5 + 5 partition)

### Sweep Lessons
- `LES-GEOMETRY-007` (`API_CONTRACT`): Bounds2D query ops fail closed when any corner is non-finite
  - **Anti-Pattern:** A box with all-NaN corners had `empty == false`, every separation test failed, and `intersects` returned true against every finite box; `expand(const Bounds2D&)` could copy that poison onto an empty receiver (constructor and `expand(Point)` already refused non-finite input; see LES-GEOMETRY-004 for mapped corners).
  - **Verified Rule:** `corners_finite` requires all four corner coordinates finite. `expand(const Bounds2D&)`, `intersects`, and both `contains` overloads return immediately (no merge, `intersects`/`contains` false) when either operand fails that test. Finite boxes keep the existing `GEOMETRIC_TOLERANCE` separation logic.
  - **Principle:** A query on a box with a non-finite corner fails closed (false, no merge) before any separation test.
  - **Sweep:** Search: `grep -rn 'corners_finite' nscad/src`; `grep -rnE 'Bounds2D::(intersects|contains|expand)' nscad/src`. Any other function that compares `min_pt` and `max_pt` of a `Bounds2D` must reject a non-finite corner first.
  - **Command:** `grep -En corners_finite nscad/src nscad/include nscad/tests`
  - **Command:** `grep -En 'Bounds2D::(intersects|contains|expand)' nscad/src nscad/include nscad/tests`
  - **Applies To:** a function that compares `Bounds2D` corners (`min_pt`, `max_pt`) with no finite-corner test
- `LES-GEOMETRY-008` (`API_CONTRACT`): Point2D normalized returns {NaN,NaN} when length is non-finite
  - **Anti-Pattern:** When `length_sq` overflow made `length()` `+Inf`, `normalized()` divided by `Inf` and returned `{+0,+0}`, conflating component overflow with the `{+0,+0}` short-vector sentinel from `policy::is_zero` (see LES-POLICY-004).
  - **Verified Rule:** After `length()` is computed, if `!std::isfinite(len)` return `{quiet_NaN, quiet_NaN}` before `policy::is_zero(len)`. `{+0,+0}` remains only for finite length inside the `is_zero` branch. In-envelope vectors are unchanged because their length stays finite below overflow.
  - **Principle:** A normalize or divide-by-length result tells overflow (non-finite length) apart from a short vector: overflow returns quiet NaN, not the short-vector sentinel.
  - **Sweep:** Search: `python3 scripts/query_index.py --callers normalized`; `grep -rnE '/ *(len|length)( |;|\))' nscad/src nscad/include`. Each division by a computed length needs `std::isfinite(len)` before the `is_zero` test.
  - **Command:** `grep -En '/ *(len|length)( |;|\))' nscad/src nscad/include nscad/tests`
  - **Applies To:** a divide by a computed length where the length can overflow to infinity before the short-vector test
- `LES-GEOMETRY-009` (`API_CONTRACT`): Intersection out-parameters unchanged on every failure path
  - **Anti-Pattern:** `Geometry::intersect_lines` and `Geometry::intersect_segments` wrote `out_intersection` before finiteness checks or after an overflow path, so a failure could leave a stale seed, a non-finite pair, or a hit from a parallel miss (`ov_preserved=0` on overflow in probe-matrix class 12).
  - **Verified Rule:** Compute the candidate hit in a local `Point2D`; reject non-finite `det`, lengths, cross products, parameters, and the hit with `std::isfinite` and `finite_pt`; assign `out_intersection` only on success. The header documents that failures leave the out-parameter unchanged (`nscad/include/nscad/geometry.hpp:462-464`, `nscad/include/nscad/geometry.hpp:472-474`).
  - **Principle:** A boolean geometry routine must not mutate out-parameters unless every success check has passed.
  - **Sweep:** Search: `grep -rnE 'intersect_(lines|segments)|out_intersection' nscad/src nscad/include`. Each routine that fills an out `Point2D` on a false return needs a local-temp pattern.
  - **Command:** `grep -En 'intersect_(lines|segments)|out_intersection' nscad/src nscad/include nscad/tests`
  - **Applies To:** a function that returns `bool` and writes an intersection or hit into an out `Point2D` reference
- `LES-MATH-001` (`TRIG_REDUCTION`): Never reduce a large angle by fmod with a rounded 2*pi
  - **Anti-Pattern:** `reduce_large_angle` returned `std::fmod(a, TWO_PI)` for |a| > 2^20 and callers fed it to an accurate `sincos`. The stored `TWO_PI` differs from the real 2*pi by 2.449e-16, so the phase error grows with turn count: the sine was 6371143 ULP (3.537e-10) wrong at 1e7, 1.417e-9 wrong at 1e8, the sign was wrong at 1e20, and the unit direction error of 3.90e-9 rad moved a point at radius 1e8 by 0.390 length units (about 3.90e5 times `ANGLE_ABS`).
  - **Verified Rule:** Never reduce modulo a rounded double multiple of pi. Use multiword (Payne-Hanek) reduction whose cost does not depend on the exponent, and derive its error budget against the envelope (angle error times radius versus `GEOMETRIC_EPS`). The implemented reducer uses a 1280-bit 2/pi table and a 160-bit fraction, remainder error below 2^-120 rad.
  - **Principle:** Never reduce an angle modulo a rounded double multiple of pi; use a reduction whose error budget is derived against the coordinate envelope.
  - **Sweep:** Search: `grep -rnE 'std::fmod\(' nscad/src nscad/include`; `grep -rnE 'TWO_PI|reduce_large_angle' nscad/src nscad/include`. Every hit that reduces an angle is a copy.
  - **Command:** `grep -En 'std::fmod\(' nscad/src nscad/include nscad/tests`
  - **Command:** `grep -En 'TWO_PI|reduce_large_angle' nscad/src nscad/include nscad/tests`
  - **Applies To:** an angle reduced with `fmod` or by subtracting a multiple of a double `TWO_PI`

### Reference-Only Lessons (no verdict table rows)
- `LES-MATH-009` (`DETERMINISM`): List every surviving libm call as a determinism exception
  - **Anti-Pattern:** The kernel trig sources are fixed, but libm `std::fmod` is platform dependent. Only one Apple clang and macOS libm were measured, so other platforms are INSUFFICIENT_EVIDENCE. After the fix, `std::fmod` remains in `Geometry::normalize_angle` and `sincos_deg`; grip and snap spans use `normalize_angle`.
  - **Verified Rule:** Any libm call on a path that claims bit-identical output is a determinism exception and must be listed with file and line. Mark unmeasured platforms INSUFFICIENT_EVIDENCE. Kernel sources rely on `-ffp-contract=off` plus per-file pragmas. Residual list: `nscad/src/geometry/Geometry.cpp:201`, `nscad/src/math/TrigSinCos.cpp:64`.
  - **Principle:** Any libm call on a path that claims bit-identical output is a determinism exception and is listed with file and line.
  - **Applies To:** a libm call (`std::fmod`, `std::sin`, ...) on a path that promises bit-identical results across platforms

## Coverage List 4: Verdict Hits (helpers + sweep lessons)

- **Total unique `(file, line)` verdict hits:** 160 (full list in `plan-prep.json`)
- **Multi-source merged locations:** 8

| Source | Unique Hits |
|---|---:|
| `LES-GEOMETRY-007` | 10 |
| `LES-GEOMETRY-008` | 9 |
| `LES-GEOMETRY-009` | 42 |
| `LES-MATH-001` | 62 |
| `helper:detail::reduce_large_angle` | 8 |
| `helper:policy::is_zero` | 37 |

### Compact Verdict Hit List

| File:Line | Unit (Status) | Open ACTs | Sources | Snippet |
|---|---|---|---|---|
| `nscad/include/nscad/geometry.hpp:34` | geometry-primitives (AUDITED (0730f1e)) | - | LES-MATH-001 | `inline constexpr double TWO_PI = 6.28318530717958647692;` |
| `nscad/include/nscad/geometry.hpp:469` | geometry-primitives (AUDITED (0730f1e)) | - | LES-GEOMETRY-009 | `[[nodiscard]] static bool intersect_lines(const Point2D& p1, const Point2D& p2,` |
| `nscad/include/nscad/geometry.hpp:471` | geometry-primitives (AUDITED (0730f1e)) | - | LES-GEOMETRY-009 | `Point2D& out_intersection) noexcept;` |
| `nscad/include/nscad/geometry.hpp:490` | geometry-primitives (AUDITED (0730f1e)) | - | LES-GEOMETRY-009 | `[[nodiscard]] static bool intersect_segments(const Point2D& p1, const Point2D& p2,` |
| `nscad/include/nscad/geometry.hpp:492` | geometry-primitives (AUDITED (0730f1e)) | - | LES-GEOMETRY-009 | `Point2D& out_intersection) noexcept;` |
| `nscad/include/nscad/policy.hpp:126` | policy (AUDITED (c1d496b)) | ACT-POLICY-003, ACT-POLICY-006 | helper:policy::is_zero | `[[nodiscard]] inline bool is_zero(double a, double eps = GEOMETRIC_EPS) noexcept {` |
| `nscad/src/block/BlockMath.cpp:192` | block-resolve-math (PENDING) | - | LES-MATH-001 | `if (angle > PI) angle -= TWO_PI; // (-PI, PI]` |
| `nscad/src/database/DatabaseValidation.cpp:70` | database-validation-refint (PENDING) | - | LES-MATH-001 | `span += TWO_PI;` |
| `nscad/src/database/DatabaseValidation.cpp:618` | database-validation-refint (PENDING) | - | helper:policy::is_zero | `policy::is_zero(entity.major_axis().length()) \|\|` |
| `nscad/src/database/DatabaseValidation.cpp:633` | database-validation-refint (PENDING) | - | helper:policy::is_zero | `policy::is_zero(entity.scale().x) \|\| policy::is_zero(entity.scale().y) \|\|` |
| `nscad/src/dimension/Dimension.cpp:132` | dimension (PENDING) | ACT-GEOMETRY-035 | helper:policy::is_zero | `if (policy::is_zero(length)) {` |
| `nscad/src/dimension/Dimension.cpp:198` | dimension (PENDING) | ACT-GEOMETRY-035 | helper:policy::is_zero | `if (policy::is_zero(length)) {` |
| `nscad/src/dimension/Dimension.cpp:333` | dimension (PENDING) | - | LES-MATH-001 | `while (span < 0.0) span += TWO_PI;` |
| `nscad/src/dimension/Dimension.cpp:334` | dimension (PENDING) | - | LES-MATH-001 | `while (span >= TWO_PI) span -= TWO_PI;` |
| `nscad/src/dimension/Dimension.cpp:556` | dimension (PENDING) | - | helper:policy::is_zero | `if (policy::is_zero(length)) {` |
| `nscad/src/dimension/Dimension.cpp:723` | dimension (PENDING) | - | helper:policy::is_zero | `if (policy::is_zero(length)) {` |
| `nscad/src/dimension/Dimension.cpp:861` | dimension (PENDING) | - | helper:policy::is_zero | `} else if (policy::is_zero(g.measured_length)) {` |
| `nscad/src/edit/EditFillet.cpp:37` | edit-fillet-offset (PENDING) | - | LES-GEOMETRY-009 | `if (!Geometry::intersect_lines(line_a.start_pt(), line_a.end_pt(), line_b.start_pt(), line_b.end_pt(), corner)) {` |
| `nscad/src/edit/EditFillet.cpp:135` | edit-fillet-offset (PENDING) | - | LES-MATH-001 | `if (sweep <= 0.0) sweep += TWO_PI;` |
| `nscad/src/edit/EditFillet.cpp:139` | edit-fillet-offset (PENDING) | - | LES-MATH-001 | `if (std::abs((TWO_PI - sweep) - target) < std::abs(sweep - target)) {` |
| `nscad/src/edit/EditFillet.cpp:141` | edit-fillet-offset (PENDING) | - | LES-MATH-001 | `span = TWO_PI - sweep;` |
| `nscad/src/edit/EditOffset.cpp:147` | edit-fillet-offset (PENDING) | - | LES-GEOMETRY-009 | `const bool intersected = Geometry::intersect_lines(prev.sa, prev.sb, curr.sa, curr.sb, isect);` |
| `nscad/src/edit/EditTrim.cpp:130` | edit-trim (PENDING) | ACT-GEOMETRY-040 | LES-MATH-001 | `if (sweep <= 0.0) sweep += TWO_PI;` |
| `nscad/src/edit/EditTrim.cpp:138` | edit-trim (PENDING) | ACT-GEOMETRY-040 | LES-MATH-001 | `if (d < 0.0) d += TWO_PI;` |
| `nscad/src/edit/EditTrim.cpp:151` | edit-trim (PENDING) | - | LES-MATH-001 | `if (d < 0.0) d += TWO_PI;` |
| `nscad/src/edit/EditTrim.cpp:152` | edit-trim (PENDING) | - | LES-MATH-001 | `return (d - sweep < TWO_PI - d) ? 1.0 : 0.0;` |
| `nscad/src/edit/EditTrim.cpp:163` | edit-trim (PENDING) | - | LES-MATH-001 | `if (d > tol) d -= TWO_PI;` |
| `nscad/src/edit/EditTrim.cpp:839` | edit-trim (PENDING) | - | LES-MATH-001 | `target.sweep = TWO_PI;` |
| `nscad/src/edit/EditTrim.cpp:841` | edit-trim (PENDING) | - | LES-MATH-001 | `const double circ = ent->radius() * TWO_PI;` |
| `nscad/src/edit/EditTrim.cpp:844` | edit-trim (PENDING) | - | LES-MATH-001 | `math::atan2(from_center.y, from_center.x)) / TWO_PI;` |
| `nscad/src/edit/EditTrim.cpp:855` | edit-trim (PENDING) | - | LES-MATH-001 | `next.start_angle() = after.t * TWO_PI;` |
| `nscad/src/edit/EditTrim.cpp:856` | edit-trim (PENDING) | - | LES-MATH-001 | `next.end_angle() = next.start_angle() + span * TWO_PI;` |
| `nscad/src/edit/Grip.cpp:76` | edit-grip (PENDING) | - | LES-MATH-001 | `if (span <= 0.0) span += TWO_PI;` |
| `nscad/src/edit/Grip.cpp:365` | edit-grip (PENDING) | - | helper:policy::is_zero | `if (policy::is_zero(new_r) \|\| !std::isfinite(new_r)) {` |
| `nscad/src/edit/Grip.cpp:388` | edit-grip (PENDING) | - | helper:policy::is_zero | `if (!policy::is_zero(new_r)) {` |
| `nscad/src/edit/Grip.cpp:393` | edit-grip (PENDING) | - | helper:policy::is_zero | `if (policy::is_zero(new_r) \|\| !std::isfinite(new_r)) {` |
| `nscad/src/edit/Grip.cpp:410` | edit-grip (PENDING) | - | helper:policy::is_zero | `if (policy::is_zero(len)) {` |
| `nscad/src/edit/Grip.cpp:417` | edit-grip (PENDING) | - | helper:policy::is_zero | `if (policy::is_zero(maj_len) \|\| dist <= policy::GEOMETRIC_EPS) {` |
| `nscad/src/geometry/Bounds.cpp:13` | geometry-primitives (AUDITED (0730f1e)) | - | LES-GEOMETRY-007 | `[[nodiscard]] bool corners_finite(const Bounds2D& box) noexcept {` |
| `nscad/src/geometry/Bounds.cpp:33` | geometry-primitives (AUDITED (0730f1e)) | - | LES-GEOMETRY-007 | `void Bounds2D::expand(const Point2D& pt) noexcept {` |
| `nscad/src/geometry/Bounds.cpp:48` | geometry-primitives (AUDITED (0730f1e)) | - | LES-GEOMETRY-007 | `void Bounds2D::expand(const Bounds2D& other) noexcept {` |
| `nscad/src/geometry/Bounds.cpp:50` | geometry-primitives (AUDITED (0730f1e)) | - | LES-GEOMETRY-007 | `if (other.empty \|\| !corners_finite(other)) {` |
| `nscad/src/geometry/Bounds.cpp:63` | geometry-primitives (AUDITED (0730f1e)) | - | LES-GEOMETRY-007 | `bool Bounds2D::contains(const Point2D& pt) const noexcept {` |
| `nscad/src/geometry/Bounds.cpp:64` | geometry-primitives (AUDITED (0730f1e)) | - | LES-GEOMETRY-007 | `if (empty \|\| !corners_finite(*this)) {` |
| `nscad/src/geometry/Bounds.cpp:71` | geometry-primitives (AUDITED (0730f1e)) | - | LES-GEOMETRY-007 | `bool Bounds2D::contains(const Bounds2D& other) const noexcept {` |
| `nscad/src/geometry/Bounds.cpp:72` | geometry-primitives (AUDITED (0730f1e)) | - | LES-GEOMETRY-007 | `if (empty \|\| other.empty \|\| !corners_finite(*this) \|\| !corners_finite(other)) {` |
| `nscad/src/geometry/Bounds.cpp:79` | geometry-primitives (AUDITED (0730f1e)) | - | LES-GEOMETRY-007 | `bool Bounds2D::intersects(const Bounds2D& other) const noexcept {` |
| `nscad/src/geometry/Bounds.cpp:80` | geometry-primitives (AUDITED (0730f1e)) | - | LES-GEOMETRY-007 | `if (empty \|\| other.empty \|\| !corners_finite(*this) \|\| !corners_finite(other)) {` |
| `nscad/src/geometry/Entity.cpp:58` | entity-bounds (PENDING) | ACT-GEOMETRY-039 | LES-MATH-001 | `span += TWO_PI;` |
| `nscad/src/geometry/Entity.cpp:89` | entity-bounds (PENDING) | ACT-GEOMETRY-039 | LES-MATH-001 | `test_c += TWO_PI;` |
| `nscad/src/geometry/Entity.cpp:181` | entity-bounds (PENDING) | ACT-GEOMETRY-039 | helper:policy::is_zero | `if (policy::is_zero(a_len)) {` |
| `nscad/src/geometry/Entity.cpp:199` | entity-bounds (PENDING) | ACT-GEOMETRY-039 | LES-MATH-001 | `span += TWO_PI;` |
| `nscad/src/geometry/Entity.cpp:203` | entity-bounds (PENDING) | ACT-GEOMETRY-039 | LES-MATH-001 | `if (span < policy::ANGLE_EPS \|\| span >= TWO_PI - policy::ANGLE_EPS) {` |
| `nscad/src/geometry/Entity.cpp:233` | entity-bounds (PENDING) | ACT-GEOMETRY-039 | LES-MATH-001 | `test_c += TWO_PI;` |
| `nscad/src/geometry/Entity.cpp:261` | entity-bounds (PENDING) | ACT-GEOMETRY-039 | LES-GEOMETRY-008 | `const Point2D u = delta / len;` |
| `nscad/src/geometry/Geometry.cpp:96` | ga-distance-intersect (AUDITED (0a2ff18)) | - | LES-GEOMETRY-009 | `bool Geometry::intersect_lines(const Point2D& p1, const Point2D& p2,` |
| `nscad/src/geometry/Geometry.cpp:98` | ga-distance-intersect (AUDITED (0a2ff18)) | - | LES-GEOMETRY-009 | `Point2D& out_intersection) noexcept {` |
| `nscad/src/geometry/Geometry.cpp:129` | ga-distance-intersect (AUDITED (0a2ff18)) | - | LES-GEOMETRY-009 | `out_intersection = hit;` |
| `nscad/src/geometry/Geometry.cpp:133` | ga-distance-intersect (AUDITED (0a2ff18)) | - | LES-GEOMETRY-009 | `bool Geometry::intersect_segments(const Point2D& p1, const Point2D& p2,` |
| `nscad/src/geometry/Geometry.cpp:135` | ga-distance-intersect (AUDITED (0a2ff18)) | - | LES-GEOMETRY-009 | `Point2D& out_intersection) noexcept {` |
| `nscad/src/geometry/Geometry.cpp:172` | ga-distance-intersect (AUDITED (0a2ff18)) | - | LES-GEOMETRY-009 | `out_intersection = hit;` |
| `nscad/src/geometry/Geometry.cpp:191` | ga-distance-intersect (AUDITED (0a2ff18)) | - | helper:policy::is_zero | `if (policy::is_zero(len1) \|\| policy::is_zero(len2)) {` |
| `nscad/src/geometry/Geometry.cpp:261` | ga-angle-clip-offset (PENDING) | - | LES-MATH-001 | `rad = std::fmod(rad, TWO_PI);` |
| `nscad/src/geometry/Geometry.cpp:263` | ga-angle-clip-offset (PENDING) | - | LES-MATH-001 | `rad += TWO_PI;` |
| `nscad/src/geometry/Geometry.cpp:265` | ga-angle-clip-offset (PENDING) | - | LES-MATH-001 | `if (rad >= TWO_PI) { rad = 0.0; } // rounding of tiny negative + TWO_PI can give exactly TWO_PI` |
| `nscad/src/geometry/Geometry.cpp:290` | ga-angle-clip-offset (PENDING) | - | helper:policy::is_zero | `if (policy::is_zero(p)) {` |
| `nscad/src/geometry/Geometry.cpp:324` | ga-angle-clip-offset (PENDING) | - | helper:policy::is_zero | `if (policy::is_zero(len)) {` |
| `nscad/src/geometry/Geometry.cpp:327` | ga-angle-clip-offset (PENDING) | - | LES-GEOMETRY-008 | `const Point2D u = v / len;` |
| `nscad/src/geometry/Geometry.cpp:614` | ga-tessellate-curves (PENDING) | ACT-GEOMETRY-042, ACT-GEOMETRY-043 | LES-MATH-001 | `if (span <= 0.0) span += TWO_PI;` |
| `nscad/src/geometry/Geometry.cpp:616` | ga-tessellate-curves (PENDING) | ACT-GEOMETRY-042, ACT-GEOMETRY-043 | LES-MATH-001 | `if (cur < 0.0) cur += TWO_PI;` |
| `nscad/src/geometry/Geometry.cpp:617` | ga-tessellate-curves (PENDING) | ACT-GEOMETRY-042, ACT-GEOMETRY-043 | LES-MATH-001 | `return cur <= span + policy::ANGLE_EPS \|\| cur >= TWO_PI - policy::ANGLE_EPS;` |
| `nscad/src/geometry/Point.cpp:29` | geometry-primitives (AUDITED (0730f1e)) | - | helper:policy::is_zero | `if (policy::is_zero(len)) {` |
| `nscad/src/hatch/HatchLoops.cpp:35` | hatch (PENDING) | - | LES-GEOMETRY-009 | `if (Geometry::intersect_segments(p1, p2, q1, q2, hit) \|\|` |
| `nscad/src/internal/angle_reduce.hpp:33` | math (AUDITED (9b40265)) | - | LES-MATH-001, helper:detail::reduce_large_angle | `[[nodiscard]] inline double reduce_large_angle(double a) noexcept {` |
| `nscad/src/internal/angle_reduce.hpp:47` | math (AUDITED (9b40265)) | - | LES-MATH-001 | `folded -= TWO_PI;` |
| `nscad/src/internal/loop_width.hpp:35` | offset-rings (PENDING) | - | LES-GEOMETRY-008 | `const double dist = std::abs((p - a).cross(dir)) / len;` |
| `nscad/src/math/TrigSinCos.cpp:64` | math (AUDITED (9b40265)) | - | LES-MATH-001 | `const double arem = std::fabs(std::fmod(deg, 360.0));` |
| `nscad/src/polygon/OffsetRingsCheck.cpp:87` | offset-rings (PENDING) | - | LES-GEOMETRY-008 | `return num / len * (1.0 - kSlack);` |
| `nscad/src/polygon/Polygon.cpp:97` | polygon-core-slice (PENDING) | - | helper:policy::is_zero | `if (policy::is_zero(sa, policy::MIN_LEN_SQ)) {` |
| `nscad/src/polygon/PolygonOffset.cpp:171` | polygon-offset (PENDING) | - | LES-GEOMETRY-008 | `const Point2D u = delta / len;` |
| `nscad/src/polygon/PolygonOffset.cpp:254` | polygon-offset (PENDING) | - | LES-GEOMETRY-008 | `const Point2D tangent = edge / len;` |
| `nscad/src/polygon/PolygonOffset.cpp:301` | polygon-offset (PENDING) | - | LES-GEOMETRY-009 | `const bool intersected = Geometry::intersect_lines(` |
| `nscad/src/polygon/PolygonOffset.cpp:348` | polygon-offset (PENDING) | - | LES-GEOMETRY-009 | `const bool own_ok = Geometry::intersect_lines(` |
| `nscad/src/snap/SnapEngine.cpp:351` | snap-engine (PENDING) | - | LES-MATH-001 | `if (span <= 0.0) span += TWO_PI;` |
| `nscad/src/snap/SnapEngine.cpp:371` | snap-engine (PENDING) | - | LES-MATH-001 | `if (span <= 0.0) span += TWO_PI;` |
| `nscad/src/snap/SnapEngine.cpp:373` | snap-engine (PENDING) | - | LES-MATH-001 | `if (cur_span < 0.0) cur_span += TWO_PI;` |
| `nscad/src/snap/SnapEngine.cpp:452` | snap-engine (PENDING) | - | LES-GEOMETRY-009 | `if (Geometry::intersect_lines(e1->start_pt(), e1->end_pt(), e2->start_pt(), e2->end_pt(), inter)) {` |
| `nscad/src/snap/SnapEngine.cpp:588` | snap-engine (PENDING) | - | LES-MATH-001 | `if (span <= 0.0) span += TWO_PI;` |
| `nscad/src/snap/SnapEngine.cpp:590` | snap-engine (PENDING) | - | LES-MATH-001 | `if (rel < 0.0) rel += TWO_PI;` |
| `nscad/src/tables/StyleTables.cpp:131` | tables-styles (PENDING) | - | helper:policy::is_zero | `if (policy::is_zero(linetype.pattern_length) && !linetype.pattern.empty()) {` |
| `nscad/src/text/Leader.cpp:34` | text-leader-mtext (PENDING) | - | LES-GEOMETRY-008 | `const Point2D u = delta / len;` |
| `nscad/tests/boolean/near_collinear_contract.cpp:367` | tests (TEST) | - | LES-GEOMETRY-008 | `return std::abs((point - origin).cross(dir)) / len;` |
| `nscad/tests/geometry/block_transform_shapes.cpp:228` | tests (TEST) | - | LES-MATH-001 | `const double t1 = is_directed(shape) ? kQuarter : TWO_PI;` |
| `nscad/tests/geometry/block_transform_shapes.cpp:243` | tests (TEST) | - | LES-MATH-001 | `span += TWO_PI;` |
| `nscad/tests/geometry/bulge_arc_math.cpp:110` | tests (TEST) | - | LES-MATH-001 | `ASSERT_TRUE(start >= 0.0 && start < TWO_PI && end >= 0.0 && end < TWO_PI);` |
| `nscad/tests/geometry/bulge_arc_math.cpp:128` | tests (TEST) | - | LES-MATH-001 | `ASSERT_NEAR(arc.sweep, sweep_half - TWO_PI, 1e-14);` |
| `nscad/tests/geometry/bulge_arc_math.cpp:212` | tests (TEST) | - | LES-MATH-001 | `ASSERT_NEAR(Geometry::bulge_segment_length(p1, p2, 2.0), 1.25 * (TWO_PI - 1.8545904360032244), 1e-14);` |
| `nscad/tests/geometry/bulge_arc_math.cpp:246` | tests (TEST) | - | LES-MATH-001 | `ASSERT_NEAR(area(2.0), 4.0 + 0.78125 * (TWO_PI - 1.8545904360032244 + 0.96), 1e-14);` |
| `nscad/tests/geometry/geometry_primitives.cpp:82` | tests (TEST) | - | LES-GEOMETRY-009 | `ASSERT_TRUE(Geometry::intersect_segments(a1, a2, b1, b2, isect));` |
| `nscad/tests/geometry/geometry_primitives.cpp:89` | tests (TEST) | - | LES-GEOMETRY-009 | `ASSERT_FALSE(Geometry::intersect_segments(c1, c2, d1, d2, isect));` |
| `nscad/tests/geometry/geometry_primitives.cpp:92` | tests (TEST) | - | LES-GEOMETRY-009 | `ASSERT_TRUE(Geometry::intersect_lines(c1, c2, d1, d2, isect));` |
| `nscad/tests/geometry/geometry_primitives.cpp:99` | tests (TEST) | - | LES-GEOMETRY-009 | `ASSERT_FALSE(Geometry::intersect_lines(p1, p2, p3, p4, isect));` |
| `nscad/tests/geometry/geometry_primitives.cpp:175` | tests (TEST) | - | LES-GEOMETRY-009 | `ASSERT_FALSE(Geometry::intersect_lines(a1, a2, b1, b2, hit));` |
| `nscad/tests/geometry/geometry_primitives.cpp:182` | tests (TEST) | - | LES-GEOMETRY-009 | `ASSERT_TRUE(Geometry::intersect_lines(c1, c2, d1, d2, hit));` |
| `nscad/tests/geometry/geometry_primitives.cpp:190` | tests (TEST) | - | LES-GEOMETRY-009 | `ASSERT_FALSE(Geometry::intersect_segments(Point2D{0.0, 0.0}, Point2D{1e6, 0.0},` |
| `nscad/tests/geometry/geometry_primitives.cpp:194` | tests (TEST) | - | LES-GEOMETRY-009 | `ASSERT_FALSE(Geometry::intersect_segments(Point2D{0.0, 0.0}, Point2D{1e6, 0.0},` |
| `nscad/tests/geometry/geometry_primitives.cpp:197` | tests (TEST) | - | LES-GEOMETRY-009 | `ASSERT_FALSE(Geometry::intersect_segments(Point2D{-MAX_COORDINATE, 0.0}, Point2D{MAX_COORDINATE, 0.0},` |
| `nscad/tests/geometry/geometry_primitives.cpp:200` | tests (TEST) | - | LES-GEOMETRY-009 | `ASSERT_FALSE(Geometry::intersect_segments(Point2D{0.0, 0.0}, Point2D{10000.0, 0.0},` |
| `nscad/tests/geometry/geometry_primitives.cpp:202` | tests (TEST) | - | LES-GEOMETRY-009 | `ASSERT_TRUE(Geometry::intersect_segments(Point2D{0.0, 0.0}, Point2D{0.1, 0.0},` |
| `nscad/tests/geometry/geometry_primitives.cpp:206` | tests (TEST) | - | LES-GEOMETRY-009 | `ASSERT_TRUE(Geometry::intersect_segments(Point2D{0.0, 0.0}, Point2D{1.0, 0.0},` |
| `nscad/tests/geometry/geometry_primitives.cpp:210` | tests (TEST) | - | LES-GEOMETRY-009 | `ASSERT_TRUE(Geometry::intersect_segments(Point2D{0.0, 5.0}, Point2D{10.0, 5.0},` |
| `nscad/tests/geometry/geometry_primitives.cpp:643` | tests (TEST) | - | helper:policy::is_zero | `ASSERT_TRUE(policy::is_zero(0.0));` |
| `nscad/tests/geometry/geometry_primitives.cpp:644` | tests (TEST) | - | helper:policy::is_zero | `ASSERT_TRUE(policy::is_zero(-0.0));` |
| `nscad/tests/geometry/geometry_primitives.cpp:647` | tests (TEST) | - | helper:policy::is_zero | `ASSERT_TRUE(policy::is_zero(policy::GEOMETRIC_EPS));` |
| `nscad/tests/geometry/geometry_primitives.cpp:648` | tests (TEST) | - | helper:policy::is_zero | `ASSERT_TRUE(policy::is_zero(-policy::GEOMETRIC_EPS));` |
| `nscad/tests/geometry/geometry_primitives.cpp:650` | tests (TEST) | - | helper:policy::is_zero | `ASSERT_FALSE(policy::is_zero(past_default));` |
| `nscad/tests/geometry/geometry_primitives.cpp:651` | tests (TEST) | - | helper:policy::is_zero | `ASSERT_FALSE(policy::is_zero(-past_default));` |
| `nscad/tests/geometry/geometry_primitives.cpp:654` | tests (TEST) | - | helper:policy::is_zero | `ASSERT_TRUE(policy::is_zero(0.0, 0.0));` |
| `nscad/tests/geometry/geometry_primitives.cpp:655` | tests (TEST) | - | helper:policy::is_zero | `ASSERT_TRUE(policy::is_zero(-0.0, 0.0));` |
| `nscad/tests/geometry/geometry_primitives.cpp:656` | tests (TEST) | - | helper:policy::is_zero | `ASSERT_FALSE(policy::is_zero(std::numeric_limits<double>::denorm_min(), 0.0));` |
| `nscad/tests/geometry/geometry_primitives.cpp:657` | tests (TEST) | - | helper:policy::is_zero | `ASSERT_TRUE(policy::is_zero(0.0, -0.0));` |
| `nscad/tests/geometry/geometry_primitives.cpp:658` | tests (TEST) | - | helper:policy::is_zero | `ASSERT_FALSE(policy::is_zero(0.0, -1.0));` |
| `nscad/tests/geometry/geometry_primitives.cpp:659` | tests (TEST) | - | helper:policy::is_zero | `ASSERT_TRUE(policy::is_zero(1e-3, 1e-3));` |
| `nscad/tests/geometry/geometry_primitives.cpp:660` | tests (TEST) | - | helper:policy::is_zero | `ASSERT_FALSE(policy::is_zero(std::nextafter(1e-3, 2.0), 1e-3));` |
| `nscad/tests/geometry/geometry_primitives.cpp:665` | tests (TEST) | - | helper:policy::is_zero | `ASSERT_FALSE(policy::is_zero(qnan));` |
| `nscad/tests/geometry/geometry_primitives.cpp:666` | tests (TEST) | - | helper:policy::is_zero | `ASSERT_FALSE(policy::is_zero(inf));` |
| `nscad/tests/geometry/geometry_primitives.cpp:667` | tests (TEST) | - | helper:policy::is_zero | `ASSERT_FALSE(policy::is_zero(-inf));` |
| `nscad/tests/geometry/geometry_primitives.cpp:668` | tests (TEST) | - | helper:policy::is_zero | `ASSERT_FALSE(policy::is_zero(0.0, qnan));` |
| `nscad/tests/geometry/normalize_angle_range.cpp:14` | tests (TEST) | - | LES-MATH-001 | `return r >= 0.0 && r < TWO_PI;` |
| `nscad/tests/geometry/normalize_angle_range.cpp:29` | tests (TEST) | - | LES-MATH-001 | `const double r = Geometry::normalize_angle(-TWO_PI);` |
| `nscad/tests/geometry/normalize_angle_range.cpp:36` | tests (TEST) | - | LES-MATH-001 | `const double r = Geometry::normalize_angle(TWO_PI);` |
| `nscad/tests/geometry/normalize_angle_range.cpp:44` | tests (TEST) | - | LES-MATH-001 | `const double r = Geometry::normalize_angle(2.0 * TWO_PI);` |
| `nscad/tests/geometry/offset_rings.cpp:105` | tests (TEST) | - | LES-GEOMETRY-009 | `if (!Geometry::intersect_lines(prev + n1 * distance, vertex + n1 * distance,` |
| `nscad/tests/geometry/trim_span.cpp:380` | tests (TEST) | - | LES-MATH-001 | `ASSERT_NEAR(e->end_angle(), TWO_PI, 1e-12);` |
| `nscad/tests/input_gate/geometry_non_finite.cpp:16` | tests (TEST) | - | LES-GEOMETRY-009 | `ASSERT_FALSE(Geometry::intersect_lines(Point2D{1e308, 0.0}, Point2D{1.7e308, 1e308},` |
| `nscad/tests/input_gate/geometry_non_finite.cpp:21` | tests (TEST) | - | LES-GEOMETRY-009 | `ASSERT_FALSE(Geometry::intersect_lines(Point2D{1e308, 0.0}, Point2D{1e308, 1.0},` |
| `nscad/tests/input_gate/geometry_non_finite.cpp:26` | tests (TEST) | - | LES-GEOMETRY-009 | `ASSERT_FALSE(Geometry::intersect_segments(Point2D{1e308, 0.0}, Point2D{1.7e308, 1e308},` |
| `nscad/tests/input_gate/geometry_non_finite.cpp:31` | tests (TEST) | - | LES-GEOMETRY-009 | `ASSERT_TRUE(Geometry::intersect_lines(Point2D{0.0, 0.0}, Point2D{2.0, 2.0},` |
| `nscad/tests/input_gate/geometry_non_finite.cpp:81` | tests (TEST) | - | LES-GEOMETRY-009 | `ASSERT_FALSE(Geometry::intersect_lines(Point2D{NaN, 0.0}, Point2D{2.0, 2.0},` |
| `nscad/tests/input_gate/geometry_non_finite.cpp:83` | tests (TEST) | - | LES-GEOMETRY-009 | `ASSERT_FALSE(Geometry::intersect_lines(Point2D{0.0, 0.0}, Point2D{2.0, 2.0},` |
| `nscad/tests/input_gate/geometry_non_finite.cpp:85` | tests (TEST) | - | LES-GEOMETRY-009 | `ASSERT_TRUE(Geometry::intersect_lines(Point2D{0.0, 0.0}, Point2D{2.0, 2.0},` |
| `nscad/tests/input_gate/geometry_non_finite.cpp:94` | tests (TEST) | - | LES-GEOMETRY-009 | `ASSERT_FALSE(Geometry::intersect_segments(Point2D{NaN, 0.0}, Point2D{2.0, 2.0},` |
| `nscad/tests/input_gate/geometry_non_finite.cpp:96` | tests (TEST) | - | LES-GEOMETRY-009 | `ASSERT_TRUE(Geometry::intersect_segments(Point2D{0.0, 0.0}, Point2D{2.0, 2.0},` |
| `nscad/tests/input_gate/geometry_non_finite.cpp:105` | tests (TEST) | - | LES-GEOMETRY-009 | `ASSERT_FALSE(Geometry::intersect_segments(Point2D{0.0, 0.0}, Point2D{NaN, 0.0},` |
| `nscad/tests/input_gate/geometry_non_finite.cpp:108` | tests (TEST) | - | LES-GEOMETRY-009 | `ASSERT_FALSE(Geometry::intersect_segments(Point2D{0.0, 0.0}, Point2D{1.0, 0.0},` |
| `nscad/tests/input_gate/geometry_non_finite.cpp:110` | tests (TEST) | - | LES-GEOMETRY-009 | `ASSERT_FALSE(Geometry::intersect_segments(Point2D{0.0, 0.0}, Point2D{1.0, 0.0},` |
| `nscad/tests/internal/exact_predicates.cpp:218` | tests (TEST) | - | LES-GEOMETRY-008 | `const double t_edge = GEOMETRIC_EPS / len;` |
| `nscad/tests/test_database.cpp:135` | tests (TEST) | - | LES-MATH-001 | `ASSERT_EQ(db.add_arc({0.0, 0.0}, 5.0, 0.0, TWO_PI), 0UL);` |
| `nscad/tests/test_includes.cpp:56` | tests (TEST) | - | LES-MATH-001 | `ASSERT_NEAR(TWO_PI, 2.0 * PI, 1e-15);` |
| `nscad/tests/test_math_migration_annotation.cpp:150` | tests (TEST) | - | LES-MATH-001 | `const double red = std::fmod(big, TWO_PI);` |
| `nscad/tests/test_math_migration_edit.cpp:196` | tests (TEST) | - | LES-MATH-001 | `const double red_s = std::fmod(big_s, TWO_PI);` |
| `nscad/tests/test_math_migration_edit.cpp:197` | tests (TEST) | - | LES-MATH-001 | `const double red_e = std::fmod(big_e, TWO_PI);` |
| `nscad/tests/test_math_migration_geometry.cpp:168` | tests (TEST) | - | LES-MATH-001, helper:detail::reduce_large_angle | `ASSERT_EQ(bits_of(nd::reduce_large_angle(0.0)), UINT64_C(0x0000000000000000));` |
| `nscad/tests/test_math_migration_geometry.cpp:169` | tests (TEST) | - | LES-MATH-001, helper:detail::reduce_large_angle | `ASSERT_EQ(bits_of(nd::reduce_large_angle(-0.0)), UINT64_C(0x8000000000000000));` |
| `nscad/tests/test_math_migration_geometry.cpp:172` | tests (TEST) | - | LES-MATH-001, helper:detail::reduce_large_angle | `ASSERT_EQ(bits_of(nd::reduce_large_angle(bound)), bits_of(bound));` |
| `nscad/tests/test_math_migration_geometry.cpp:174` | tests (TEST) | - | LES-MATH-001, helper:detail::reduce_large_angle | `ASSERT_TRUE(std::isnan(nd::reduce_large_angle(std::numeric_limits<double>::quiet_NaN())));` |
| `nscad/tests/test_math_migration_geometry.cpp:175` | tests (TEST) | - | LES-MATH-001, helper:detail::reduce_large_angle | `ASSERT_TRUE(std::isnan(nd::reduce_large_angle(std::numeric_limits<double>::infinity())));` |
| `nscad/tests/test_math_migration_geometry.cpp:176` | tests (TEST) | - | LES-MATH-001, helper:detail::reduce_large_angle | `ASSERT_TRUE(std::isnan(nd::reduce_large_angle(-std::numeric_limits<double>::infinity())));` |
| `nscad/tests/test_math_migration_geometry.cpp:228` | tests (TEST) | - | LES-MATH-001, helper:detail::reduce_large_angle | `const double folded = nd::reduce_large_angle(just_over);` |
| `nscad/tests/test_simplify.cpp:109` | tests (TEST) | - | LES-MATH-001 | `const double angle = (TWO_PI * static_cast<double>(i)) / static_cast<double>(N);` |

## Relevant Internal Helpers (33 defs in 5 files)

- `nscad/src/internal/angle_reduce.hpp`
- `nscad/src/internal/exact_crossing.hpp`
- `nscad/src/internal/exact_orient.hpp`
- `nscad/src/internal/polygon_internal.hpp`
- `nscad/src/internal/tolerance.hpp`
