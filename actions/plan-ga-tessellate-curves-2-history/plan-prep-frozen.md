# Plan Prep: ga-tessellate-curves batch 2

- **Schema:** `plan-prep-frozen-v1`
- **Unit:** `ga-tessellate-curves` (`wiki/sources/mod-geometry.md`)
- **Batch:** `2`
- **Base commit:** `1627967`
- **Batch ACT IDs:** `ACT-GEOMETRY-080`, `ACT-GEOMETRY-081`, `ACT-GEOMETRY-082`, `ACT-GEOMETRY-084`, `ACT-GEOMETRY-085`
- **Remaining APPROVED:** 6
- **Next proposed ACT ID:** `PROPOSED:ACT-GEOMETRY-090`

## Batch ACT Rows and Verdict Item Mapping

| ACT ID | Kind | Target | Verdict Items | Decision |
|---|---|---|---|---|
| `ACT-GEOMETRY-080` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:707-739` | Item 5 | arc_segment_bounds returns arc bounds for valid Arc, finite chord box for finite Straight and finite short-chord Degenerate (never equate all Degenerate with empty), and empty Bounds2D{} for non-finite p1/p2/bulge, overflowing chord, or Arc overflow; document on geometry.hpp:610; include carry-over OPEN row ACT-GEOMETRY-070 as Included? = Yes in the same Phase 3 batch Scope table so both close FIXED together. |
| `ACT-GEOMETRY-081` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:707-739` | Item 6 | arc_segment_bounds returns empty Bounds2D{} when chord length overflows or BulgeKind::Arc overflows bulge_arc (e.g. DBL_MAX p2 or 1e300 bulge), keeping chord box only for finite Straight and finite short-chord Degenerate; document on geometry.hpp:610. |
| `ACT-GEOMETRY-082` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:810-851` | Item 7 | intersect_line_circle computes hits into local temporaries, validates finite_pt, and writes out_i1/out_i2 only on success (leaving out_i1/out_i2 untouched and out_count = 0 on failure); document out-parameter preservation on geometry.hpp:539-543; include carry-over OPEN row ACT-GEOMETRY-042 as Included? = Yes in the same Phase 3 batch Scope table so both close FIXED together. |
| `ACT-GEOMETRY-084` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:810-851` | Item 9 | Fail closed on aliased out-parameters across intersect_line_circle, intersect_circle_circle, and intersect_line_arc: if (&out_i1 == &out_i2) set out_count = 0 and return false without modifying the aliased object, and document the distinct-out-parameters contract on geometry.hpp:539-553. |
| `ACT-GEOMETRY-085` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:810-851` | Item 10 | Replace the three inline GEOMETRIC_EPS reach tests in intersect_line_circle (Geometry.cpp:815) and intersect_circle_circle (Geometry.cpp:851, 854) with detail::length_reaches (Tree-1.3, LES-POLICY-004), preserving numeric behavior. |

## Batch Verdict Item Texts

### Item 5 - arc_segment_bounds returns a non-empty chord box for a NaN or Inf bulge (DEFECT; ACT-GEOMETRY-080)

**Verdict:** DEFECT

**Difference:** clear_defect; undocumented contract. The declaration at nscad/include/nscad/geometry.hpp:610 has no doc comment at all, so nothing states the non-finite bulge rule. ezdxf builds the arc box from the two endpoints plus the main-axis points that fall inside the sweep (research.md:642-660, https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/arc.py) and lyon from the endpoints plus the local extrema (research.md:680-724, https://docs.rs/lyon_geom/latest/src/lyon_geom/arc.rs.html); neither documents a box for an invalid arc. NSCAD returns the non-empty chord box min (0,0) max (2,0) for a NaN, +Inf or -Inf bulge on finite endpoints, while bulge_kind is Degenerate, bulge_arc fails and bulge_midpoint returns NaN on the same input, and while the same function returns an empty box for a NaN endpoint.

**Criteria:**

- Mathematical correctness: box_nan_bulge, box_pinf_bulge and box_ninf_bulge are all empty=0 with min (0,0) and max (2,0); the unit semicircle box is min (0,-1) max (2,0); a NaN endpoint returns empty=1. The mechanism is the chord box built at nscad/src/geometry/Geometry.cpp:697-699 and returned at nscad/src/geometry/Geometry.cpp:702-704 when bulge_arc fails.
- Numerical stability and determinism: identical bodies at -O0 and -O2 (verify.md:30-31).
- 2D CAD scale: the in-envelope box is correct (Item 13); the defect is the invalid-input channel.
- Kernel simplicity: one gate for the endpoints and none for the bulge is the whole difference from the sibling metrics.
- Kernel Design Tree consistency: Tree-2.2 (a degenerate-input path must not publish a finite result) and Tree-3.1 (sibling agreement) are contradicted.

**Tree:** EV:SOURCE Tree-2.2 (non-pending, contradicted). EV:SOURCE Tree-3.1 (non-pending, contradicted).

**Evidence:** EV:MEASURED evidence/vf_gtc_core-O0.txt:47-49 EV:MEASURED evidence/vf_gtc_core-O2.txt:47-49 EV:MEASURED evidence/vf_gtc_core-O0.txt:20-22 EV:MEASURED evidence/vf_gtc_core-O0.txt:50-51 EV:SOURCE nscad/src/geometry/Geometry.cpp:692-704 EV:SOURCE nscad/include/nscad/geometry.hpp:610 EV:SOURCE LES-INTERNAL-002 EV:SOURCE Tree-2.2 EV:SOURCE Tree-3.1

**Sources:** internal.md:40-41, internal.md:52, internal.md:57, internal.md:62-63, internal.md:72; passes/probe-matrix/b2/cells.md:55-56; passes/siblings/report.md:19, passes/siblings/report.md:46; passes/copy-sweep/report.md:22-23, passes/copy-sweep/report.md:40; verify.md:41, verify.md:49, verify.md:55; research.md:642-660, research.md:680-724.

### Item 6 - arc_segment_bounds returns the chord box after an overflowing arc (DEFECT; ACT-GEOMETRY-081)

**Verdict:** DEFECT

**Difference:** clear_defect; undocumented contract. The body comment at nscad/src/geometry/Geometry.cpp:693 states that non-finite input or overflow is a failure and never a NaN success, and the declaration at nscad/include/nscad/geometry.hpp:610 states nothing. With p2 at DBL_MAX and bulge 1 the arc cannot be computed (bulge_kind is Degenerate, bulge_arc fails, bulge_midpoint is NaN) and the function returns the non-empty box min (0,0) max (1.7976931348623157e+308), which is the box of the chord and not a bound of the requested semicircle. No surveyed system documents a coordinate-range limit for an arc bounding box (research.md:1452-1456).

**Criteria:**

- Mathematical correctness: box_dmax_p2 is empty=0 with max x 1.7976931348623157e+308 and min y 0, while the same chord at the envelope (p2 = 1e8) gives min y -50000000, so the chord box understates the arc extent only when the arc computation overflowed.
- Numerical stability and determinism: identical bodies at -O0 and -O2 (verify.md:30-31).
- 2D CAD scale: the in-envelope case is correct; DBL_MAX is outside the 1e8 envelope, and the returned box silently replaces an arc that cannot be represented.
- Kernel simplicity: the failure channel of bulge_arc is not distinguished from the finite no-arc case.
- Kernel Design Tree consistency: Tree-2.2 (no silent fallback on a degenerate or overflowing input) is contradicted.

**Tree:** EV:SOURCE Tree-2.2 (non-pending, contradicted).

**Evidence:** EV:MEASURED evidence/vf_gtc_core-O0.txt:52 EV:MEASURED evidence/vf_gtc_core-O2.txt:52 EV:MEASURED evidence/vf_gtc_core-O0.txt:23 EV:MEASURED evidence/vf_gtc_cells-O0.txt:28-30 EV:MEASURED evidence/vf_gtc_cells-O2.txt:28-30 EV:SOURCE nscad/src/geometry/Geometry.cpp:692-704 EV:SOURCE nscad/include/nscad/geometry.hpp:610 EV:SOURCE Tree-2.2

**Sources:** internal.md:39, internal.md:77, internal.md:79; passes/probe-matrix/b2/cells.md:52; passes/caller-impact/report.md:16, passes/caller-impact/report.md:24; verify.md:42, verify.md:60; research.md:1452-1456.

### Item 7 - intersect_line_circle writes out_i1 on the overflow failure path (DEFECT; ACT-GEOMETRY-082)

**Verdict:** DEFECT

**Difference:** clear_defect; undocumented contract. The header at nscad/include/nscad/geometry.hpp:539-543 states only that the function returns false for non-finite input or overflowing output; it does not state that the out-parameters are preserved. The sibling contract does: intersect_lines and intersect_segments document that a failure leaves the out-parameter unchanged (LES-GEOMETRY-009), and the same-file siblings intersect_line_arc and intersect_lines keep the seeds on the same DBL_MAX input. The external systems return tuples or counts and document no out-parameter behaviour (research.md:823-893, https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/circle.py). NSCAD returns false with out_count 0 and out_i1 overwritten with (nan,nan) while out_i2 keeps its seed.

**Criteria:**

- Mathematical correctness: with endpoints (-DBL_MAX,0)-(DBL_MAX,0) against the unit circle the call returns ok=0, count=0, i1=(nan,nan) and i2=(8,8); a NaN p1 and a NaN center keep both seeds (7,7) and (8,8). The mechanism is that nscad/src/geometry/Geometry.cpp:828-829 writes both hits before the finiteness check at nscad/src/geometry/Geometry.cpp:831-834.
- Numerical stability and determinism: identical bodies at -O0 and -O2 (verify.md:30-31).
- 2D CAD scale: the finite envelope case is correct (Item 15); the mutation appears only on the overflow path.
- Kernel simplicity: the local-temp pattern that the sibling intersection routines use is missing here.
- Kernel Design Tree consistency: Tree-2.2 (explicit failure signals, out-parameters untouched on failure) and Tree-3.1 (sibling agreement) are contradicted.

**Tree:** EV:SOURCE Tree-2.2 (non-pending, contradicted). EV:SOURCE Tree-3.1 (non-pending, contradicted).

**Evidence:** EV:MEASURED evidence/vf_gtc_core-O0.txt:57 EV:MEASURED evidence/vf_gtc_core-O2.txt:57 EV:MEASURED evidence/vf_gtc_core-O0.txt:55-56 EV:MEASURED evidence/vf_gtc_core-O0.txt:78 EV:MEASURED evidence/vf_gtc_lines-O0.txt:15-16 EV:SOURCE nscad/src/geometry/Geometry.cpp:820-836 EV:SOURCE nscad/include/nscad/geometry.hpp:539-543 EV:SOURCE LES-GEOMETRY-009 EV:SOURCE Tree-2.2 EV:SOURCE Tree-3.1

**Sources:** internal.md:46, internal.md:53, internal.md:58, internal.md:66, internal.md:73; passes/probe-matrix/b4/cells.md:60; passes/siblings/report.md:22, passes/siblings/report.md:47; passes/copy-sweep/report.md:31, passes/copy-sweep/report.md:41; verify.md:43, verify.md:50, verify.md:56; research.md:823-893.

### Item 9 - aliasing out_i1 with out_i2 silently loses the first hit (DEFECT; ACT-GEOMETRY-084)

**Verdict:** DEFECT

**Difference:** clear_defect; undocumented contract. No header in nscad/include/nscad/geometry.hpp:539-553 states an aliasing precondition for the two out-parameters, and no surveyed system documents an out-parameter aliasing rule (research.md:823-893, research.md:947-1000). When the caller passes the same object as out_i1 and out_i2, intersect_line_circle and intersect_circle_circle return out_count 2 while the single object holds the second hit, so the first hit is lost without any signal. The three siblings behave the same way, so this is a shared API gap and not a sibling disagreement; the owner decision is between documenting an aliasing precondition and detecting the alias.

**Criteria:**

- Mathematical correctness: on the unit line-circle pair the aliased call returns ok=1, count=2 and both=(1,0); on the unit circle-circle pair it returns ok=1, count=2 and both=(0.5,-0.8660254037844386). The second write at nscad/src/geometry/Geometry.cpp:829 and nscad/src/geometry/Geometry.cpp:879 overwrites the first.
- Numerical stability and determinism: identical bodies at -O0 and -O2 (verify.md:30-31).
- 2D CAD scale: independent of scale.
- Kernel simplicity: the two writes are unconditional, so nothing in the function can observe the alias.
- Kernel Design Tree consistency: Tree-3.1 is followed (all three siblings agree); no non-pending branch states an aliasing contract, so the item carries Tree: none for the contract itself.

**Tree:** Tree: none - no non-pending branch covers out-parameter aliasing; Tree-3.1 is followed because the three siblings share the outcome.

**Evidence:** EV:MEASURED evidence/vf_gtc_core-O0.txt:59 EV:MEASURED evidence/vf_gtc_core-O2.txt:59 EV:MEASURED evidence/vf_gtc_core-O0.txt:75 EV:MEASURED evidence/vf_gtc_core-O2.txt:75 EV:REFERENCE evidence/vf_gtc_oracle.ref.txt:14-17 EV:SOURCE nscad/src/geometry/Geometry.cpp:828-830 EV:SOURCE nscad/src/geometry/Geometry.cpp:877-880 EV:SOURCE nscad/include/nscad/geometry.hpp:539-553

**Sources:** internal.md:47, internal.md:49; passes/probe-matrix/b4/cells.md:61, passes/probe-matrix/b5/cells.md:61; passes/siblings/report.md:46-48; verify.md:44, verify.md:46, verify.md:98-100; research.md:823-893, research.md:947-1000.

### Item 10 - the three reach tests restate detail::length_reaches inline (DEFECT; ACT-GEOMETRY-085)

**Verdict:** DEFECT

**Difference:** clear_defect. detail::length_reaches is the shared GEOMETRIC_EPS reach predicate (nscad/src/internal/tolerance.hpp:58-62), and the same-file sibling intersect_segments calls the shared parameter helper while intersect_line_circle and intersect_circle_circle restate the reach rule three times as h > radius + GEOMETRIC_EPS, dist > r1 + r2 + GEOMETRIC_EPS and dist < abs(r1 - r2) - GEOMETRIC_EPS. The measured windows agree with the helper on every probed case, so there is no numeric difference today; the defect is the missing shared predicate required by Tree-1.3 and LES-POLICY-004, and no header or doc comment states that the inline spelling is intended. ezdxf spells its tangent tests once with abs_tol (research.md:1292-1299, https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/circle.py), which is the same single-predicate shape.

**Criteria:**

- Mathematical correctness: a miss of 0.5*GEOMETRIC_EPS and of GEOMETRIC_EPS is accepted and a miss of 2*GEOMETRIC_EPS is rejected on the line-circle, external circle-circle and internal circle-circle tests, and length_reaches returns 1, 1 and 0 on the same three pairs.
- Numerical stability and determinism: identical bodies at -O0 and -O2 (verify.md:30-31).
- 2D CAD scale: the reach window is the 1e-6 m GEOMETRIC_EPS at every scale; the envelope line-circle at x=1e8 returns two hits.
- Kernel simplicity: three private copies of one boundary convention.
- Kernel Design Tree consistency: Tree-1.3 (one boundary convention, one shared helper) is contradicted; LES-POLICY-004 and LES-POLICY-012 are the records behind it.

**Tree:** EV:SOURCE Tree-1.3 (non-pending, contradicted).

**Evidence:** EV:MEASURED evidence/vf_gtc_core-O0.txt:61-69 EV:MEASURED evidence/vf_gtc_core-O2.txt:61-69 EV:MEASURED evidence/gtc_helpers-O0.txt:13-25 EV:MEASURED evidence/gtc_les-O0.txt:23 EV:SOURCE nscad/src/geometry/Geometry.cpp:815 EV:SOURCE nscad/src/geometry/Geometry.cpp:851-854 EV:SOURCE nscad/src/internal/tolerance.hpp:58-62 EV:SOURCE LES-POLICY-004 EV:SOURCE LES-POLICY-012 EV:SOURCE Tree-1.3

**Sources:** internal.md:60-61; passes/helpers/report.md:46, passes/helpers/report.md:50; passes/copy-sweep/report.md:25; verify.md:52; research.md:1292-1299.


## Later Batches (APPROVED, not deferred)

- Batch 3: `ACT-GEOMETRY-089`

## Existing OPEN Rows in This Unit

- `ACT-GEOMETRY-042` (`DEFECT`) `nscad/src/geometry/Geometry.cpp:835`, `nscad/src/geometry/Geometry.cpp:843-844`
- `ACT-GEOMETRY-070` (`DEFECT`) `nscad/src/geometry/Geometry.cpp:707-719`
- `ACT-GEOMETRY-087` (`DEFECT`) `nscad/src/hatch/HatchLoops.cpp:80-83`
- `ACT-GEOMETRY-088` (`DEFECT`) `nscad/src/geometry/Entity.cpp:31-43`

## Changed Functions (this batch only)

- `nscad::kernel::arc_segment_bounds` @ `nscad/src/geometry/Geometry.cpp:707-739` `Bounds2D (const Point2D &, const Point2D &, double) noexcept`
- `nscad::kernel::intersect_line_circle` @ `nscad/src/geometry/Geometry.cpp:810-851` `bool (const Point2D &, const Point2D &, const Point2D &, double, Point2D &, Point2D &, int &) noexcept`

## Undocumented Contracts

### Required (batch items - Q2 must carry DOCUMENT or CHANGE)

- `ACT-GEOMETRY-080` -> Item 5 (DEFECT): arc_segment_bounds returns a non-empty chord box for a NaN or Inf bulge
- `ACT-GEOMETRY-081` -> Item 6 (DEFECT): arc_segment_bounds returns the chord box after an overflowing arc
- `ACT-GEOMETRY-082` -> Item 7 (DEFECT): intersect_line_circle writes out_i1 on the overflow failure path
- `ACT-GEOMETRY-084` -> Item 9 (DEFECT): aliasing out_i1 with out_i2 silently loses the first hit

### Related CORRECT items (informational)

- (none)

## Coverage List 1: Callers (Q1 required)

- `nscad::kernel::arc_segment_bounds`: direct_callers=2, affected_modules=10, transitive_blast_radius=65, callees=7
  - direct caller: `nscad::kernel::(anon)::polyline_bulge_error` (short: `polyline_bulge_error`) @ `nscad/src/database/DatabaseValidation.cpp:149` (call sites: `nscad/src/database/DatabaseValidation.cpp:175`)
  - direct caller: `nscad::kernel::bounds` (short: `bounds`) @ `nscad/src/geometry/Entity.cpp:23` (call sites: `nscad/src/geometry/Entity.cpp:42`)
- `nscad::kernel::intersect_line_circle`: direct_callers=4, affected_modules=3, transitive_blast_radius=11, callees=6
  - direct caller: `nscad::kernel::(anon)::cut_by_segment` (short: `cut_by_segment`) @ `nscad/src/edit/EditTrim.cpp:210` (call sites: `nscad/src/edit/EditTrim.cpp:219`)
  - direct caller: `nscad::kernel::(anon)::cut_by_round` (short: `cut_by_round`) @ `nscad/src/edit/EditTrim.cpp:229` (call sites: `nscad/src/edit/EditTrim.cpp:235`)
  - direct caller: `nscad::kernel::intersect_line_arc` (short: `intersect_line_arc`) @ `nscad/src/geometry/Geometry.cpp:905` (call sites: `nscad/src/geometry/Geometry.cpp:913`)
  - direct caller: `nscad::kernel::snap` (short: `snap`) @ `nscad/src/snap/SnapEngine.cpp:225` (call sites: `nscad/src/snap/SnapEngine.cpp:463`, `nscad/src/snap/SnapEngine.cpp:471`)

Source/include caller files (direct + call sites): 6 files, 9 call sites (full list in `plan-prep-frozen.json`)
- `nscad/include/nscad/geometry.hpp`
- `nscad/src/database/DatabaseValidation.cpp`
- `nscad/src/edit/EditTrim.cpp`
- `nscad/src/geometry/Entity.cpp`
- `nscad/src/geometry/Geometry.cpp`
- `nscad/src/snap/SnapEngine.cpp`

## Coverage List 2: Existing Tests (Q3 required, always on)

Test files: 8
- `nscad/tests/geometry/bulge.cpp` (direct AST test)
- `nscad/tests/geometry/bulge_arc_math.cpp` (direct AST test)
- `nscad/tests/geometry/bulge_polyline_shapes.cpp` (direct AST test)
- `nscad/tests/geometry/intersect_line_circle.cpp` (direct AST test)
- `nscad/tests/input_gate/geometry_non_finite.cpp` (direct AST test)
- `nscad/tests/test_math_migration_annotation.cpp` (transitive FrozenBits pin)
- `nscad/tests/test_math_migration_edit.cpp` (transitive FrozenBits pin)
- `nscad/tests/test_math_migration_geometry.cpp` (transitive FrozenBits pin)

Test call sites: 18 (full list in `plan-prep-frozen.json`)

## Coverage List 3: Policy Constants (count summary ONLY)

| Constant | Tolerance Refs (`src+include`) | Test Grep Hits | Command |
|---|---:|---:|---|
| `GEOMETRIC_EPS` | 158 | 161 | `python3 scripts/query_index.py --tolerance GEOMETRIC_EPS` |

## Selected Lessons (5 + 5 partition)

### Sweep Lessons
- `LES-GEOMETRY-009` (`API_CONTRACT`): Intersection out-parameters unchanged on every failure path
  - **Anti-Pattern:** `Geometry::intersect_lines` and `Geometry::intersect_segments` wrote `out_intersection` before finiteness checks or after an overflow path, so a failure could leave a stale seed, a non-finite pair, or a hit from a parallel miss (`ov_preserved=0` on overflow in probe-matrix class 12).
  - **Verified Rule:** Compute the candidate hit in a local `Point2D`; reject non-finite `det`, lengths, cross products, parameters, and the hit with `std::isfinite` and `finite_pt`; assign `out_intersection` only on success. The header documents that failures leave the out-parameter unchanged (`nscad/include/nscad/geometry.hpp:462-464`, `nscad/include/nscad/geometry.hpp:472-474`).
  - **Principle:** A boolean geometry routine must not mutate out-parameters unless every success check has passed.
  - **Sweep:** Search: `grep -rnE 'intersect_(lines|segments)|out_intersection' nscad/src nscad/include`. Each routine that fills an out `Point2D` on a false return needs a local-temp pattern.
  - **Command:** `grep -En 'intersect_(lines|segments)|out_intersection' nscad/src nscad/include nscad/tests`
  - **Applies To:** a function that returns `bool` and writes an intersection or hit into an out `Point2D` reference
- `LES-INTERNAL-002` (`API_CONTRACT`): Misuse paths return quiet_NaN, not arbitrary finite sentinels
  - **Anti-Pattern:** Returning `4.0` on empty `BigInt` denominator or silently using `ANGLE_ABS` when `arc_angle_tol` receives a negative, NaN, or infinite radius hides caller bugs and poisons downstream geometry.
  - **Verified Rule:** `div_term_to_double` asserts `!den.mag.limbs.empty()` in debug and returns `quiet_NaN` on empty denominator in all builds. `arc_angle_tol` keeps signed zero as `+Inf` radius semantics but returns `quiet_NaN` when `r` is not a positive finite radius.
  - **Principle:** Misuse and out-of-domain paths return quiet NaN or a fail-closed result, never an arbitrary finite sentinel.
  - **Sweep:** Search: `grep -rn 'quiet_NaN' nscad/src nscad/include`; `grep -rn 'assert(' nscad/src/internal`. In every function with a documented precondition, check that no branch returns a finite fallback constant.
  - **Command:** `grep -En quiet_NaN nscad/src nscad/include nscad/tests`
  - **Command:** `grep -En 'assert\(' nscad/src nscad/include nscad/tests`
  - **Applies To:** a function that returns a finite fallback constant (for example `4.0` or `ANGLE_ABS`) on empty, negative, NaN or infinite input
- `LES-POLICY-004` (`NUMERIC_POLICY`): One tolerance, one boundary convention, one shared predicate
  - **Anti-Pattern:** The same threshold was applied with opposite operators at the boundary. `Transform2D::is_invertible` and `validate` required `abs(det) > DET_EPS` while `inverse` rejected only `abs(det) < DET_EPS`: at `det == 1e-12` `inverse` succeeded with a `1e12` factor and also accepted a NaN determinant. `Point2D::normalized()` treated length `<= GEOMETRIC_EPS` as zero while `Constraint.cpp` used strict `<` on `MIN_LEN_SQ`, so a 5 m `FixedDistance` collapsed to 0 m only at exactly `1e-6 m`. `PolygonSlice` kept equality in one place and dropped it in another.
  - **Verified Rule:** Choose the inclusive or exclusive convention once. Derive secondary predicates from the primary one (`inverse` calls `is_invertible()`, which also rejects NaN). Unify squared-length tests with the inclusive `<= MIN_LEN_SQ` form used by `normalized()`. Add tests at the exact boundary and one ULP either side.
  - **Principle:** One threshold has one boundary operator, and every sibling predicate is derived from the primary one instead of being re-spelled.
  - **Sweep:** Search: `python3 scripts/query_index.py --tolerance MIN_LEN_SQ`; `python3 scripts/query_index.py --tolerance DET_EPS`; `grep -rnE 'policy::(MIN_LEN_SQ|DET_EPS|DENOM_EPS)' nscad/src nscad/include`. List the operator (`<`, `<=`, `>`, `>=`) at every hit; a threshold that appears with both an inclusive and an exclusive operator is a copy to unify.
  - **Command:** `grep -En 'policy::(MIN_LEN_SQ|DET_EPS|DENOM_EPS)' nscad/src nscad/include nscad/tests`
  - **Applies To:** a policy threshold (`DET_EPS`, `MIN_LEN_SQ`, `DENOM_EPS`) compared with `<` at one site and `<=` at another, or a sibling method that re-spells the primary predicate
- `LES-POLICY-012` (`CALLSITE_SWEEP`): Fix every copy of a predicate and list unchanged same-class sites
  - **Anti-Pattern:** The `FixedDistance` ternary `length_sq < MIN_LEN_SQ` existed at four sites in `Constraint.cpp` (`:163`, `:437`, `:449`, `:457`); fixing only the line named in the backlog would have left the database solver broken. The same strict-`<` class remains in the Parallel and Perpendicular branches.
  - **Verified Rule:** When a predicate class is fixed, grep every instance of the constant and operator pair, fix all copies in scope, and record each untouched same-class site as a residual with file and line. The next audit of the unit starts from that residual list. Current residuals: strict `<` at `nscad/src/constraint/Constraint.cpp:127`, `:143` (standalone Parallel and Perpendicular), `:366`, `:410` (database anchor branches), `:352`, `:396` (entity-direction guards).
  - **Principle:** When a predicate class is fixed, every instance of the constant-and-operator pair is found and listed; Tree 3.2 decides which copies are fixed now and which are recorded as residuals with file and line.
  - **Sweep:** Search: `python3 scripts/query_index.py --tolerance MIN_LEN_SQ`; `grep -rnE 'length_sq\(\) *(<|<=|>|>=) *policy::MIN_LEN_SQ' nscad/src nscad/include`. List every hit with its operator, then apply Tree 3.2 to each.
  - **Command:** `grep -En 'length_sq\(\) *(<|<=|>|>=) *policy::MIN_LEN_SQ' nscad/src nscad/include nscad/tests`
  - **Applies To:** the same constant-and-operator comparison (for example `length_sq() < policy::MIN_LEN_SQ`) repeated at several sites

### Reference-Only Lessons (no verdict table rows)
- (none)

## Coverage List 4: Verdict Hits (helpers + sweep lessons)

- **Total unique `(file, line)` verdict hits:** 339 (full list in `plan-prep-frozen.json`)
- **Multi-source merged locations:** 18

| Source | Unique Hits |
|---|---:|
| `LES-GEOMETRY-009` | 42 |
| `LES-INTERNAL-002` | 168 |
| `LES-POLICY-004` | 35 |
| `LES-POLICY-012` | 15 |
| `changed-fn:nscad::kernel::arc_segment_bounds` | 3 |
| `changed-fn:nscad::kernel::intersect_line_circle` | 6 |
| `helper:detail::length_reaches` | 6 |
| `round1-review` | 82 |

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
| `nscad/include/nscad/geometry.hpp:469` | geometry-primitives (AUDITED (0730f1e)) | - | LES-GEOMETRY-009 | `[[nodiscard]] static bool intersect_lines(const Point2D& p1, const Point2D& p2,` |
| `nscad/include/nscad/geometry.hpp:471` | geometry-primitives (AUDITED (0730f1e)) | - | LES-GEOMETRY-009 | `Point2D& out_intersection) noexcept;` |
| `nscad/include/nscad/geometry.hpp:490` | geometry-primitives (AUDITED (0730f1e)) | - | LES-GEOMETRY-009 | `[[nodiscard]] static bool intersect_segments(const Point2D& p1, const Point2D& p2,` |
| `nscad/include/nscad/geometry.hpp:492` | geometry-primitives (AUDITED (0730f1e)) | - | LES-GEOMETRY-009 | `Point2D& out_intersection) noexcept;` |
| `nscad/include/nscad/geometry.hpp:540` | geometry-primitives (AUDITED (0730f1e)) | - | changed-fn:nscad::kernel::intersect_line_circle | `[[nodiscard]] static bool intersect_line_circle(const Point2D& p1, const Point2D& p2,` |
| `nscad/include/nscad/geometry.hpp:547` | geometry-primitives (AUDITED (0730f1e)) | - | round1-review | `[[nodiscard]] static bool intersect_circle_circle(const Point2D& c1, double r1,` |
| `nscad/include/nscad/geometry.hpp:551` | geometry-primitives (AUDITED (0730f1e)) | - | round1-review | `[[nodiscard]] static bool intersect_line_arc(const Point2D& p1, const Point2D& p2,` |
| `nscad/include/nscad/geometry.hpp:619` | geometry-primitives (AUDITED (0730f1e)) | - | changed-fn:nscad::kernel::arc_segment_bounds, round1-review | `[[nodiscard]] static Bounds2D arc_segment_bounds(const Point2D& p1, const Point2D& p2, double bulge) noexcept;` |
| `nscad/include/nscad/policy.hpp:181` | policy (AUDITED (c1d496b)) | ACT-POLICY-004 | LES-INTERNAL-002 | `static_assert(MAX_SIZE_FROM_DOUBLE >= 0.0 && MAX_SIZE_FROM_DOUBLE <= MAX_SAFE_INTEGRAL,` |
| `nscad/include/nscad/policy.hpp:183` | policy (AUDITED (c1d496b)) | ACT-POLICY-004 | LES-INTERNAL-002 | `static_assert(static_cast<std::uint64_t>(MAX_SIZE_FROM_DOUBLE) <= static_cast<std::uint64_t>(SIZE_MAX),` |
| `nscad/include/nscad/transform2d.hpp:114` | transform2d (AUDITED (3a57002)) | - | LES-POLICY-004 | `[[nodiscard]] bool is_invertible(double eps = policy::DET_EPS) const noexcept {` |
| `nscad/src/boolean/PolygonBoolean.cpp:316` | polygon-boolean (PENDING) | - | round1-review | `for (auto it = reps_by_x.lower_bound(p.x - policy::GEOMETRIC_EPS);` |
| `nscad/src/boolean/PolygonBoolean.cpp:317` | polygon-boolean (PENDING) | - | round1-review | `it != reps_by_x.end() && !(it->first > p.x + policy::GEOMETRIC_EPS); ++it) {` |
| `nscad/src/boolean/PolygonBoolean.cpp:607` | polygon-boolean (PENDING) | - | round1-review | `const double lo = std::min(a.x, b.x) - policy::GEOMETRIC_EPS;` |
| `nscad/src/boolean/PolygonBoolean.cpp:608` | polygon-boolean (PENDING) | - | round1-review | `const double hi = std::max(a.x, b.x) + policy::GEOMETRIC_EPS;` |
| `nscad/src/boolean/PolygonBoolean.cpp:609` | polygon-boolean (PENDING) | - | round1-review | `const double ylo = std::min(a.y, b.y) - policy::GEOMETRIC_EPS;` |
| `nscad/src/boolean/PolygonBoolean.cpp:610` | polygon-boolean (PENDING) | - | round1-review | `const double yhi = std::max(a.y, b.y) + policy::GEOMETRIC_EPS;` |
| `nscad/src/boolean/PolygonBoolean.cpp:716` | polygon-boolean (PENDING) | - | round1-review | `auto it = std::lower_bound(vertex_xs.begin(), vertex_xs.end(), p.x - policy::GEOMETRIC_EPS);` |
| `nscad/src/boolean/PolygonBoolean.cpp:717` | polygon-boolean (PENDING) | - | round1-review | `for (; it != vertex_xs.end() && !(*it > p.x + policy::GEOMETRIC_EPS); ++it) {` |
| `nscad/src/constraint/Constraint.cpp:127` | constraint-solver (PENDING) | - | LES-POLICY-004, LES-POLICY-012 | `if (c.anchor_a.length_sq() < policy::MIN_LEN_SQ) {` |
| `nscad/src/constraint/Constraint.cpp:143` | constraint-solver (PENDING) | - | LES-POLICY-004, LES-POLICY-012 | `if (c.anchor_a.length_sq() < policy::MIN_LEN_SQ) {` |
| `nscad/src/constraint/Constraint.cpp:163` | constraint-solver (PENDING) | - | LES-POLICY-004, LES-POLICY-012 | `Point2D u = (v.length_sq() <= policy::MIN_LEN_SQ) ? Point2D{1.0, 0.0} : v.normalized();` |
| `nscad/src/constraint/Constraint.cpp:352` | constraint-solver (PENDING) | - | LES-POLICY-004, LES-POLICY-012 | `if (dir_a.length_sq() < policy::MIN_LEN_SQ) {` |
| `nscad/src/constraint/Constraint.cpp:366` | constraint-solver (PENDING) | - | LES-POLICY-004, LES-POLICY-012 | `if (c.anchor_a.length_sq() < policy::MIN_LEN_SQ) {` |
| `nscad/src/constraint/Constraint.cpp:396` | constraint-solver (PENDING) | - | LES-POLICY-004, LES-POLICY-012 | `if (dir_a.length_sq() < policy::MIN_LEN_SQ) {` |
| `nscad/src/constraint/Constraint.cpp:410` | constraint-solver (PENDING) | - | LES-POLICY-004, LES-POLICY-012 | `if (c.anchor_a.length_sq() < policy::MIN_LEN_SQ) {` |
| `nscad/src/constraint/Constraint.cpp:437` | constraint-solver (PENDING) | - | LES-POLICY-004, LES-POLICY-012 | `const Point2D u = (v.length_sq() <= policy::MIN_LEN_SQ) ? Point2D{1.0, 0.0} : v.normalized();` |
| `nscad/src/constraint/Constraint.cpp:449` | constraint-solver (PENDING) | - | LES-POLICY-004, LES-POLICY-012 | `const Point2D u = (v.length_sq() <= policy::MIN_LEN_SQ) ? Point2D{1.0, 0.0} : v.normalized();` |
| `nscad/src/constraint/Constraint.cpp:457` | constraint-solver (PENDING) | - | LES-POLICY-004, LES-POLICY-012 | `const Point2D u = (v.length_sq() <= policy::MIN_LEN_SQ) ? Point2D{1.0, 0.0} : v.normalized();` |
| `nscad/src/database/DatabaseValidation.cpp:175` | database-validation-refint (PENDING) | - | changed-fn:nscad::kernel::arc_segment_bounds, round1-review | `const Bounds2D box = Geometry::arc_segment_bounds(p1, p2, b);` |
| `nscad/src/database/DatabaseValidation.cpp:193` | database-validation-refint (PENDING) | - | LES-POLICY-004, LES-POLICY-012 | `if ((p - pts.front()).length_sq() >= policy::MIN_LEN_SQ) {` |
| `nscad/src/edit/EditFillet.cpp:37` | edit-fillet-offset (PENDING) | - | LES-GEOMETRY-009 | `if (!Geometry::intersect_lines(line_a.start_pt(), line_a.end_pt(), line_b.start_pt(), line_b.end_pt(), corner)) {` |
| `nscad/src/edit/EditFillet.cpp:42` | edit-fillet-offset (PENDING) | - | LES-POLICY-004, LES-POLICY-012 | `if (u.length_sq() < policy::MIN_LEN_SQ \|\| v.length_sq() < policy::MIN_LEN_SQ) {` |
| `nscad/src/edit/EditFillet.cpp:57` | edit-fillet-offset (PENDING) | - | helper:detail::length_reaches | `if (!detail::length_reaches(far_a, need_a) \|\| !detail::length_reaches(far_b, need_b)) {` |
| `nscad/src/edit/EditOffset.cpp:147` | edit-fillet-offset (PENDING) | - | LES-GEOMETRY-009 | `const bool intersected = Geometry::intersect_lines(prev.sa, prev.sb, curr.sa, curr.sb, isect);` |
| `nscad/src/edit/EditOffset.cpp:256` | edit-fillet-offset (PENDING) | - | LES-POLICY-004, LES-POLICY-012 | `if (dot <= 0.0 \|\| off.length_sq() < policy::MIN_LEN_SQ) {` |
| `nscad/src/edit/EditTrim.cpp:98` | edit-trim (PENDING) | ACT-GEOMETRY-040 | LES-POLICY-004 | `if (len2 < policy::MIN_LEN_SQ) return 0.0;` |
| `nscad/src/edit/EditTrim.cpp:219` | edit-trim (PENDING) | - | changed-fn:nscad::kernel::intersect_line_circle | `if (!Geometry::intersect_line_circle(c, d, target.center, target.radius, i1, i2, count)) return;` |
| `nscad/src/edit/EditTrim.cpp:235` | edit-trim (PENDING) | - | changed-fn:nscad::kernel::intersect_line_circle | `? Geometry::intersect_line_circle(target.a, target.b, cutter.center_pt(), cutter.radius(), i1, i2, count)` |
| `nscad/src/edit/EditTrim.cpp:236` | edit-trim (PENDING) | - | round1-review | `: Geometry::intersect_line_arc(target.a, target.b, cutter.center_pt(), cutter.radius(),` |
| `nscad/src/edit/EditTrim.cpp:246` | edit-trim (PENDING) | - | round1-review | `if (!Geometry::intersect_circle_circle(target.center, target.radius, cutter.center_pt(), cutter.radius(),` |
| `nscad/src/edit/EditTrim.cpp:598` | edit-trim (PENDING) | - | round1-review | `if (local.back().s + policy::GEOMETRIC_EPS < s_hi) local.push_back(Sample{s_hi, p_hi});` |
| `nscad/src/edit/EditTrim.cpp:649` | edit-trim (PENDING) | - | round1-review | `if (s1 + policy::GEOMETRIC_EPS < s0) s0 = 0.0;` |
| `nscad/src/edit/EditTrim.cpp:966` | edit-trim (PENDING) | - | LES-POLICY-004, LES-POLICY-012 | `if ((b - a).length_sq() < policy::MIN_LEN_SQ) {` |
| `nscad/src/geometry/Entity.cpp:42` | entity-bounds (PENDING) | ACT-GEOMETRY-039, ACT-GEOMETRY-054, ACT-GEOMETRY-071, ACT-GEOMETRY-088 | changed-fn:nscad::kernel::arc_segment_bounds, round1-review | `b.expand(Geometry::arc_segment_bounds(points()[i], points()[(i + 1) % n], bg));` |
| `nscad/src/geometry/Geometry.cpp:103` | ga-distance-intersect (AUDITED (0a2ff18)) | - | LES-INTERNAL-002 | `const double nan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/src/geometry/Geometry.cpp:127` | ga-distance-intersect (AUDITED (0a2ff18)) | - | LES-INTERNAL-002 | `return std::numeric_limits<double>::quiet_NaN();` |
| `nscad/src/geometry/Geometry.cpp:133` | ga-distance-intersect (AUDITED (0a2ff18)) | - | LES-GEOMETRY-009 | `bool Geometry::intersect_lines(const Point2D& p1, const Point2D& p2,` |
| `nscad/src/geometry/Geometry.cpp:135` | ga-distance-intersect (AUDITED (0a2ff18)) | - | LES-GEOMETRY-009 | `Point2D& out_intersection) noexcept {` |
| `nscad/src/geometry/Geometry.cpp:166` | ga-distance-intersect (AUDITED (0a2ff18)) | - | LES-GEOMETRY-009 | `out_intersection = hit;` |
| `nscad/src/geometry/Geometry.cpp:170` | ga-distance-intersect (AUDITED (0a2ff18)) | - | LES-GEOMETRY-009 | `bool Geometry::intersect_segments(const Point2D& p1, const Point2D& p2,` |
| `nscad/src/geometry/Geometry.cpp:172` | ga-distance-intersect (AUDITED (0a2ff18)) | - | LES-GEOMETRY-009 | `Point2D& out_intersection) noexcept {` |
| `nscad/src/geometry/Geometry.cpp:209` | ga-distance-intersect (AUDITED (0a2ff18)) | - | LES-GEOMETRY-009 | `out_intersection = hit;` |
| `nscad/src/geometry/Geometry.cpp:279` | ga-angle-clip-offset (AUDITED (5fbfe27)) | - | LES-INTERNAL-002 | `return std::numeric_limits<double>::quiet_NaN();` |
| `nscad/src/geometry/Geometry.cpp:300` | ga-angle-clip-offset (AUDITED (5fbfe27)) | - | LES-INTERNAL-002 | `return std::numeric_limits<double>::quiet_NaN();` |
| `nscad/src/geometry/Geometry.cpp:307` | ga-angle-clip-offset (AUDITED (5fbfe27)) | - | LES-INTERNAL-002 | `return std::numeric_limits<double>::quiet_NaN();` |
| `nscad/src/geometry/Geometry.cpp:432` | ga-angle-clip-offset (AUDITED (5fbfe27)) | - | LES-INTERNAL-002 | `const double nan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/src/geometry/Geometry.cpp:551` | ga-bulge-arc (AUDITED (6cc6630)) | - | LES-INTERNAL-002 | `const double nan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/src/geometry/Geometry.cpp:563` | ga-bulge-arc (AUDITED (6cc6630)) | - | LES-INTERNAL-002 | `const double nan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/src/geometry/Geometry.cpp:568` | ga-bulge-arc (AUDITED (6cc6630)) | - | LES-INTERNAL-002 | `const double nan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/src/geometry/Geometry.cpp:577` | ga-bulge-arc (AUDITED (6cc6630)) | - | LES-INTERNAL-002 | `return std::numeric_limits<double>::quiet_NaN();` |
| `nscad/src/geometry/Geometry.cpp:587` | ga-bulge-arc (AUDITED (6cc6630)) | - | LES-INTERNAL-002 | `return std::numeric_limits<double>::quiet_NaN();` |
| `nscad/src/geometry/Geometry.cpp:595` | ga-bulge-arc (AUDITED (6cc6630)) | - | LES-INTERNAL-002 | `return std::numeric_limits<double>::quiet_NaN();` |
| `nscad/src/geometry/Geometry.cpp:603` | ga-bulge-arc (AUDITED (6cc6630)) | - | LES-INTERNAL-002 | `return std::numeric_limits<double>::quiet_NaN();` |
| `nscad/src/geometry/Geometry.cpp:623` | ga-bulge-arc (AUDITED (6cc6630)) | - | LES-INTERNAL-002 | `return std::numeric_limits<double>::quiet_NaN();` |
| `nscad/src/geometry/Geometry.cpp:633` | ga-bulge-arc (AUDITED (6cc6630)) | - | LES-INTERNAL-002 | `return std::numeric_limits<double>::quiet_NaN();` |
| `nscad/src/geometry/Geometry.cpp:638` | ga-bulge-arc (AUDITED (6cc6630)) | - | LES-INTERNAL-002 | `return std::numeric_limits<double>::quiet_NaN();` |
| `nscad/src/geometry/Geometry.cpp:647` | ga-bulge-arc (AUDITED (6cc6630)) | - | LES-INTERNAL-002 | `return std::numeric_limits<double>::quiet_NaN();` |
| `nscad/src/geometry/Geometry.cpp:652` | ga-bulge-arc (AUDITED (6cc6630)) | - | LES-INTERNAL-002 | `return std::numeric_limits<double>::quiet_NaN();` |
| `nscad/src/geometry/Geometry.cpp:656` | ga-bulge-arc (AUDITED (6cc6630)) | - | LES-INTERNAL-002 | `return std::numeric_limits<double>::quiet_NaN();` |
| `nscad/src/geometry/Geometry.cpp:707` | ga-tessellate-curves (PENDING) | ACT-GEOMETRY-070 | round1-review | `Bounds2D Geometry::arc_segment_bounds(const Point2D& p1, const Point2D& p2, double bulge) noexcept {` |
| `nscad/src/geometry/Geometry.cpp:820` | ga-tessellate-curves (PENDING) | ACT-GEOMETRY-042 | LES-POLICY-004 | `if (a < policy::MIN_LEN_SQ) return false;` |
| `nscad/src/geometry/Geometry.cpp:830` | ga-tessellate-curves (PENDING) | ACT-GEOMETRY-042 | round1-review | `if (h > radius + policy::GEOMETRIC_EPS) {` |
| `nscad/src/geometry/Geometry.cpp:853` | ga-tessellate-curves (PENDING) | ACT-GEOMETRY-042 | round1-review | `bool Geometry::intersect_circle_circle(const Point2D& c1, double r1,` |
| `nscad/src/geometry/Geometry.cpp:866` | ga-tessellate-curves (PENDING) | ACT-GEOMETRY-042 | round1-review | `if (dist > r1 + r2 + policy::GEOMETRIC_EPS) {` |
| `nscad/src/geometry/Geometry.cpp:869` | ga-tessellate-curves (PENDING) | ACT-GEOMETRY-042 | round1-review | `if (dist < std::abs(r1 - r2) - policy::GEOMETRIC_EPS) {` |
| `nscad/src/geometry/Geometry.cpp:905` | ga-tessellate-curves (PENDING) | - | round1-review | `bool Geometry::intersect_line_arc(const Point2D& p1, const Point2D& p2,` |
| `nscad/src/geometry/Geometry.cpp:913` | ga-tessellate-curves (PENDING) | - | changed-fn:nscad::kernel::intersect_line_circle | `if (!intersect_line_circle(p1, p2, center, radius, c1, c2, count)) {` |
| `nscad/src/geometry/Point.cpp:26` | geometry-primitives (AUDITED (0730f1e)) | - | LES-INTERNAL-002 | `const double nan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/src/geometry/Transform2D.cpp:79` | transform2d (AUDITED (3a57002)) | - | LES-INTERNAL-002 | `const double nan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/src/hatch/HatchEngine.cpp:274` | hatch (PENDING) | - | round1-review | `if (!policy::checked_ceil_to_int64((y_min - policy::GEOMETRIC_EPS - base_y) / spacing, k_start) \|\|` |
| `nscad/src/hatch/HatchEngine.cpp:275` | hatch (PENDING) | - | round1-review | `!policy::checked_floor_to_int64((y_max + policy::GEOMETRIC_EPS - base_y) / spacing, k_end)) {` |
| `nscad/src/hatch/HatchEngine.cpp:321` | hatch (PENDING) | - | round1-review | `if (scan_y < y_min - policy::GEOMETRIC_EPS \|\| scan_y > y_max + policy::GEOMETRIC_EPS) {` |
| `nscad/src/hatch/HatchLoops.cpp:35` | hatch (PENDING) | - | LES-GEOMETRY-009 | `if (Geometry::intersect_segments(p1, p2, q1, q2, hit) \|\|` |
| `nscad/src/internal/exact_crossing.hpp:243` | exact-predicates (AUDITED (e84897a)) | - | LES-INTERNAL-002 | `assert(!den.mag.limbs.empty());` |
| `nscad/src/internal/exact_crossing.hpp:245` | exact-predicates (AUDITED (e84897a)) | - | LES-INTERNAL-002 | `return std::numeric_limits<double>::quiet_NaN();` |
| `nscad/src/internal/exact_orient.hpp:72` | exact-predicates (AUDITED (e84897a)) | - | LES-INTERNAL-002 | `assert(exact_range_ok(a) && exact_range_ok(b) && exact_range_ok(c));` |
| `nscad/src/internal/json_dom.hpp:194` | json-dom (PENDING) | - | LES-INTERNAL-002 | `static_assert(std::is_integral_v<T> && std::is_integral_v<U>, "integer types required");` |
| `nscad/src/internal/json_dom.hpp:195` | json-dom (PENDING) | - | LES-INTERNAL-002 | `static_assert(sizeof(T) <= sizeof(U), "narrowing conversion only");` |
| `nscad/src/internal/tolerance.hpp:53` | exact-predicates (AUDITED (e84897a)) | - | LES-INTERNAL-002 | `return std::numeric_limits<double>::quiet_NaN();` |
| `nscad/src/internal/tolerance.hpp:60` | exact-predicates (AUDITED (e84897a)) | - | helper:detail::length_reaches | `[[nodiscard]] inline bool length_reaches(double far, double need) noexcept {` |
| `nscad/src/internal/tolerance.hpp:61` | exact-predicates (AUDITED (e84897a)) | - | round1-review | `return far >= need - policy::GEOMETRIC_EPS;` |
| `nscad/src/polygon/OffsetRings.cpp:351` | offset-rings (PENDING) | - | round1-review | `box.expand(Point2D{box.min_pt.x - policy::GEOMETRIC_EPS, box.min_pt.y - policy::GEOMETRIC_EPS});` |
| `nscad/src/polygon/OffsetRings.cpp:352` | offset-rings (PENDING) | - | round1-review | `box.expand(Point2D{box.max_pt.x + policy::GEOMETRIC_EPS, box.max_pt.y + policy::GEOMETRIC_EPS});` |
| `nscad/src/polygon/OffsetRingsCheck.cpp:358` | offset-rings (PENDING) | - | round1-review | `const double target = std::abs(distance) - policy::GEOMETRIC_EPS;` |
| `nscad/src/polygon/Polygon.cpp:79` | polygon-core-slice (PENDING) | - | LES-POLICY-004 | `return signed_area() > policy::MIN_LEN_SQ;` |
| `nscad/src/polygon/Polygon.cpp:83` | polygon-core-slice (PENDING) | - | LES-POLICY-004 | `if (signed_area() < -policy::MIN_LEN_SQ) {` |
| `nscad/src/polygon/Polygon.cpp:97` | polygon-core-slice (PENDING) | - | LES-POLICY-004 | `if (policy::is_zero(sa, policy::MIN_LEN_SQ)) {` |
| `nscad/src/polygon/PolygonOffset.cpp:301` | polygon-offset (PENDING) | - | LES-GEOMETRY-009 | `const bool intersected = Geometry::intersect_lines(` |
| `nscad/src/polygon/PolygonOffset.cpp:348` | polygon-offset (PENDING) | - | LES-GEOMETRY-009 | `const bool own_ok = Geometry::intersect_lines(` |
| `nscad/src/polygon/PolygonOffset.cpp:413` | polygon-offset (PENDING) | - | round1-review | `-1.0 + policy::GEOMETRIC_EPS \|\|` |
| `nscad/src/polygon/PolygonOffset.cpp:416` | polygon-offset (PENDING) | - | round1-review | `1.0 - policy::GEOMETRIC_EPS))) {` |
| `nscad/src/polygon/PolygonOffset.cpp:523` | polygon-offset (PENDING) | - | LES-POLICY-004 | `if (dot <= 0.0 \|\| len_sq < policy::MIN_LEN_SQ) {` |
| `nscad/src/polygon/PolygonOffset.cpp:869` | polygon-offset (PENDING) | - | LES-POLICY-004 | `if (state.result.signed_area() <= policy::MIN_LEN_SQ \|\| !state.result.is_simple()) {` |
| `nscad/src/polygon/PolygonSlice.cpp:78` | polygon-core-slice (PENDING) | ACT-POLICY-012, ACT-POLICY-016 | LES-POLICY-004 | `const double t = (std::abs(denom) > policy::DENOM_EPS) ? (dc / denom) : 0.5;` |
| `nscad/src/polygon/PolygonSlice.cpp:82` | polygon-core-slice (PENDING) | ACT-POLICY-012, ACT-POLICY-016 | LES-POLICY-004 | `const double t = (std::abs(denom) > policy::DENOM_EPS) ? (dc / denom) : 0.5;` |
| `nscad/src/polygon/PolygonSlice.cpp:91` | polygon-core-slice (PENDING) | ACT-POLICY-012, ACT-POLICY-016 | LES-POLICY-004 | `if (cleaned.empty() \|\| cleaned.back().distance_to_sq(pt) > policy::MIN_LEN_SQ) {` |
| `nscad/src/polygon/PolygonSlice.cpp:95` | polygon-core-slice (PENDING) | ACT-POLICY-012, ACT-POLICY-016 | LES-POLICY-004 | `if (cleaned.size() > 1 && cleaned.front().distance_to_sq(cleaned.back()) <= policy::MIN_LEN_SQ) {` |
| `nscad/src/polygon/PolygonSlice.cpp:100` | polygon-core-slice (PENDING) | ACT-POLICY-012, ACT-POLICY-016 | LES-POLICY-004 | `if (poly.size() >= 3 && poly.area() > policy::MIN_LEN_SQ) {` |
| `nscad/src/polygon/PolygonValidate.cpp:83` | polygon-core-slice (PENDING) | - | LES-POLICY-004, LES-POLICY-012 | `return (next - pts[i]).length_sq() < policy::MIN_LEN_SQ;` |
| `nscad/src/selection/Selection.cpp:465` | selection (PENDING) | - | LES-POLICY-004 | `if (dx * dx + dy * dy > policy::MIN_LEN_SQ) {` |
| `nscad/src/snap/SnapEngine.cpp:74` | snap-engine (PENDING) | ACT-GEOMETRY-033 | round1-review | `if (dist < best.distance - policy::GEOMETRIC_EPS) {` |
| `nscad/src/snap/SnapEngine.cpp:92` | snap-engine (PENDING) | ACT-GEOMETRY-033 | LES-POLICY-004 | `if (len_sq < policy::MIN_LEN_SQ) {` |
| `nscad/src/snap/SnapEngine.cpp:452` | snap-engine (PENDING) | ACT-GEOMETRY-069 | LES-GEOMETRY-009 | `if (Geometry::intersect_lines(e1->start_pt(), e1->end_pt(), e2->start_pt(), e2->end_pt(), inter)) {` |
| `nscad/src/snap/SnapEngine.cpp:463` | snap-engine (PENDING) | ACT-GEOMETRY-069 | changed-fn:nscad::kernel::intersect_line_circle | `if (Geometry::intersect_line_circle(e1->start_pt(), e1->end_pt(), e2->center_pt(), e2->radius(), i1, i2, c)) {` |
| `nscad/src/snap/SnapEngine.cpp:471` | snap-engine (PENDING) | ACT-GEOMETRY-069 | changed-fn:nscad::kernel::intersect_line_circle | `if (Geometry::intersect_line_circle(e2->start_pt(), e2->end_pt(), e1->center_pt(), e1->radius(), i1, i2, c)) {` |
| `nscad/src/snap/SnapEngine.cpp:480` | snap-engine (PENDING) | ACT-GEOMETRY-069 | round1-review | `if (Geometry::intersect_line_arc(e1->start_pt(), e1->end_pt(), e2->center_pt(), e2->radius(), e2->start_angle(), e2->...` |
| `nscad/src/snap/SnapEngine.cpp:488` | snap-engine (PENDING) | ACT-GEOMETRY-069 | round1-review | `if (Geometry::intersect_line_arc(e2->start_pt(), e2->end_pt(), e1->center_pt(), e1->radius(), e1->start_angle(), e1->...` |
| `nscad/src/snap/SnapEngine.cpp:497` | snap-engine (PENDING) | ACT-GEOMETRY-069 | round1-review | `if (Geometry::intersect_circle_circle(e1->center_pt(), e1->radius(), e2->center_pt(), e2->radius(), i1, i2, c)) {` |
| `nscad/src/snap/SnapEngine.cpp:506` | snap-engine (PENDING) | ACT-GEOMETRY-069 | round1-review | `if (Geometry::intersect_circle_circle(e1->center_pt(), e1->radius(), e2->center_pt(), e2->radius(), i1, i2, c)) {` |
| `nscad/src/snap/SnapEngine.cpp:514` | snap-engine (PENDING) | ACT-GEOMETRY-069 | round1-review | `if (Geometry::intersect_circle_circle(e2->center_pt(), e2->radius(), e1->center_pt(), e1->radius(), i1, i2, c)) {` |
| `nscad/src/snap/SnapEngine.cpp:523` | snap-engine (PENDING) | ACT-GEOMETRY-069 | round1-review | `if (Geometry::intersect_circle_circle(e1->center_pt(), e1->radius(), e2->center_pt(), e2->radius(), i1, i2, c)) {` |
| `nscad/src/snap/SnapEngine.cpp:666` | snap-engine (PENDING) | - | round1-review | `if (d <= entity.radius() + policy::GEOMETRIC_EPS) return result;` |
| `nscad/src/text/MText.cpp:78` | text-leader-mtext (PENDING) | ACT-POLICY-013 | round1-review | `if (policy::checked_floor_to_size((width + policy::GEOMETRIC_EPS) / char_w, converted)) {` |
| `nscad/tests/atomicity/constraint_solve_all_or_nothing.cpp:16` | tests (TEST) | - | LES-INTERNAL-002 | `return std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/atomicity/edit_guards_stretch_grip.cpp:224` | tests (TEST) | - | LES-INTERNAL-002 | `const double nan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/atomicity/journal_before_mutate.cpp:20` | tests (TEST) | - | LES-INTERNAL-002 | `constexpr double NaN = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/atomicity/measure_chain_all_or_nothing.cpp:13` | tests (TEST) | - | LES-INTERNAL-002 | `const double NaN = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/atomicity/register_entity_ids.cpp:37` | tests (TEST) | - | LES-INTERNAL-002 | `const double nan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/boolean/near_collinear_contract.cpp:561` | tests (TEST) | - | LES-POLICY-004 | `ASSERT_TRUE(std::abs(da.cross(db)) > policy::MIN_LEN_SQ);` |
| `nscad/tests/edit/edit_fillet.cpp:67` | tests (TEST) | - | LES-INTERNAL-002 | `ASSERT_EQ(db.chamfer_lines(line, circle, std::numeric_limits<double>::quiet_NaN(), 1.0), std::uint64_t{0});` |
| `nscad/tests/edit/edit_offset.cpp:305` | tests (TEST) | - | LES-INTERNAL-002 | `ASSERT_TRUE(db.offset_entity(line, std::numeric_limits<double>::quiet_NaN()).empty());` |
| `nscad/tests/edit/edit_offset.cpp:313` | tests (TEST) | - | LES-INTERNAL-002 | `ASSERT_FALSE(db.trim_entity(line, {other}, {std::numeric_limits<double>::quiet_NaN(), 0.0}));` |
| `nscad/tests/edit/edit_trim.cpp:192` | tests (TEST) | - | LES-INTERNAL-002 | `ASSERT_FALSE(db.extend_entity(line, {}, {std::numeric_limits<double>::quiet_NaN(), 0.0}));` |
| `nscad/tests/edit/edit_trim.cpp:234` | tests (TEST) | - | LES-INTERNAL-002 | `const double nan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/geometry/arc_ccw_angle_order.cpp:47` | tests (TEST) | - | round1-review | `(void)Geometry::intersect_line_arc(p1, p2, c, 1.0, 0.0, 90.0 * kDeg, i1, i2, n);` |
| `nscad/tests/geometry/arc_ccw_angle_order.cpp:50` | tests (TEST) | - | round1-review | `ASSERT_TRUE(Geometry::intersect_line_arc(p1, p2, c, 1.0, 90.0 * kDeg, 0.0, i1, i2, n));` |
| `nscad/tests/geometry/arc_ccw_angle_order.cpp:63` | tests (TEST) | - | round1-review | `ASSERT_TRUE(Geometry::intersect_line_arc({-10.0, 5.0}, {10.0, 5.0}, center, 5.0, 0.0, PI, i1, i2, count));` |
| `nscad/tests/geometry/arc_ccw_angle_order.cpp:69` | tests (TEST) | - | round1-review | `ASSERT_FALSE(Geometry::intersect_line_arc({-10.0, 10.0}, {10.0, 10.0}, center, 5.0, 0.0, PI, i1, i2, count));` |
| `nscad/tests/geometry/attribute_explode_metrics.cpp:124` | tests (TEST) | - | LES-INTERNAL-002 | `nan_def.text_height = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/geometry/boolean_basics.cpp:140` | tests (TEST) | - | LES-INTERNAL-002 | `{10.0, std::numeric_limits<double>::quiet_NaN()},` |
| `nscad/tests/geometry/bulge.cpp:31` | tests (TEST) | - | round1-review | `const Bounds2D b = Geometry::arc_segment_bounds(p1, p2, 1e-6);` |
| `nscad/tests/geometry/bulge.cpp:66` | tests (TEST) | - | round1-review | `const Bounds2D b = Geometry::arc_segment_bounds(p1, p2, 2e-6);` |
| `nscad/tests/geometry/bulge.cpp:125` | tests (TEST) | - | round1-review | `const Bounds2D b = Geometry::arc_segment_bounds(p1, p2, 1e-9);` |
| `nscad/tests/geometry/bulge.cpp:130` | tests (TEST) | - | round1-review | `const Bounds2D up = Geometry::arc_segment_bounds(p1, p2, -1e-9);` |
| `nscad/tests/geometry/bulge.cpp:174` | tests (TEST) | - | round1-review | `const Bounds2D got = Geometry::arc_segment_bounds(a, e, k.bulge);` |
| `nscad/tests/geometry/bulge.cpp:297` | tests (TEST) | - | LES-INTERNAL-002 | `const double nan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/geometry/bulge.cpp:326` | tests (TEST) | - | LES-INTERNAL-002 | `const double nan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/geometry/bulge_arc_math.cpp:152` | tests (TEST) | - | round1-review | `const Bounds2D b = Geometry::arc_segment_bounds(f.map({0.0, 0.0}), f.map({2.0, 0.0}), a.bulge);` |
| `nscad/tests/geometry/bulge_arc_math.cpp:165` | tests (TEST) | - | round1-review | `const Bounds2D semi = Geometry::arc_segment_bounds({0.0, 0.0}, {2.0, 0.0}, 1.0);` |
| `nscad/tests/geometry/bulge_arc_math.cpp:195` | tests (TEST) | - | round1-review | `const Bounds2D tight = Geometry::arc_segment_bounds(p1, p2, a.bulge);` |
| `nscad/tests/geometry/bulge_arc_math.cpp:324` | tests (TEST) | - | LES-INTERNAL-002 | `const double nan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/geometry/bulge_arc_math.cpp:404` | tests (TEST) | - | round1-review | `const Bounds2D arc = Geometry::arc_segment_bounds(p1, p2, a.bulge);` |
| `nscad/tests/geometry/bulge_arc_math.cpp:511` | tests (TEST) | - | LES-INTERNAL-002 | `const double nan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/geometry/bulge_arc_math.cpp:581` | tests (TEST) | - | LES-INTERNAL-002 | `const double nan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/geometry/bulge_arc_math.cpp:619` | tests (TEST) | - | LES-INTERNAL-002 | `const double nan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/geometry/bulge_polyline_shapes.cpp:48` | tests (TEST) | - | round1-review | `Bounds2D b = Geometry::arc_segment_bounds(p1, p2, bulge);` |
| `nscad/tests/geometry/bulge_polyline_shapes.cpp:62` | tests (TEST) | - | round1-review | `Bounds2D b = Geometry::arc_segment_bounds(p1, p2, bulge);` |
| `nscad/tests/geometry/bulge_polyline_shapes.cpp:75` | tests (TEST) | - | round1-review | `Bounds2D b = Geometry::arc_segment_bounds(p1, p2, 0.0);` |
| `nscad/tests/geometry/bulge_polyline_shapes.cpp:185` | tests (TEST) | - | round1-review | `const Bounds2D b = Geometry::arc_segment_bounds(p1, p2, tiny_bulge);` |
| `nscad/tests/geometry/bulge_polyline_shapes.cpp:192` | tests (TEST) | - | round1-review | `const Bounds2D b_neg = Geometry::arc_segment_bounds(p1, p2, -tiny_bulge);` |
| `nscad/tests/geometry/bulge_polyline_shapes.cpp:209` | tests (TEST) | - | LES-INTERNAL-002 | `const double nan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/geometry/bulge_polyline_shapes.cpp:253` | tests (TEST) | - | LES-INTERNAL-002 | `const double nan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/geometry/concave_ortho_real_scale_offset.cpp:42` | tests (TEST) | - | round1-review | `const double need = std::abs(d) - policy::GEOMETRIC_EPS;` |
| `nscad/tests/geometry/constraint_solver.cpp:1197` | tests (TEST) | - | LES-INTERNAL-002 | `lost.anchor_b = {std::numeric_limits<double>::quiet_NaN(), 0.0};` |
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
| `nscad/tests/geometry/geometry_primitives.cpp:469` | tests (TEST) | - | LES-INTERNAL-002 | `const double nan_insets[4] = {1.0, std::numeric_limits<double>::quiet_NaN(), 1.0, 1.0};` |
| `nscad/tests/geometry/geometry_primitives.cpp:511` | tests (TEST) | - | LES-INTERNAL-002 | `ASSERT_FALSE(policy::checked_floor_to_int64(std::numeric_limits<double>::quiet_NaN(), i64));` |
| `nscad/tests/geometry/geometry_primitives.cpp:512` | tests (TEST) | - | LES-INTERNAL-002 | `ASSERT_FALSE(policy::checked_ceil_to_int64(std::numeric_limits<double>::quiet_NaN(), i64));` |
| `nscad/tests/geometry/geometry_primitives.cpp:513` | tests (TEST) | - | LES-INTERNAL-002 | `ASSERT_FALSE(policy::checked_floor_to_size(std::numeric_limits<double>::quiet_NaN(), sz));` |
| `nscad/tests/geometry/geometry_primitives.cpp:514` | tests (TEST) | - | LES-INTERNAL-002 | `ASSERT_FALSE(policy::checked_ceil_to_size(std::numeric_limits<double>::quiet_NaN(), sz));` |
| `nscad/tests/geometry/geometry_primitives.cpp:663` | tests (TEST) | - | LES-INTERNAL-002 | `const double qnan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/geometry/geometry_primitives.cpp:758` | tests (TEST) | - | LES-INTERNAL-002 | `volatile double qnan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/geometry/geometry_primitives.cpp:835` | tests (TEST) | - | LES-INTERNAL-002 | `volatile double nan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/geometry/intersect_circle_circle.cpp:15` | tests (TEST) | - | round1-review | `ASSERT_TRUE(Geometry::intersect_circle_circle({0.0, 0.0}, 1.0, {1.9999995, 0.0}, 1.0, i1, i2, count));` |
| `nscad/tests/geometry/intersect_circle_circle.cpp:25` | tests (TEST) | - | round1-review | `ASSERT_TRUE(Geometry::intersect_circle_circle({0.0, 0.0}, 1.0, {2.0, 0.0}, 1.0, i1, i2, count));` |
| `nscad/tests/geometry/intersect_circle_circle.cpp:36` | tests (TEST) | - | round1-review | `ASSERT_FALSE(Geometry::intersect_circle_circle({0.0, 0.0}, 5.0, {1.0, 0.0}, 1.0, i1, i2, count));` |
| `nscad/tests/geometry/intersect_circle_circle.cpp:40` | tests (TEST) | - | round1-review | `ASSERT_FALSE(Geometry::intersect_circle_circle({0.0, 0.0}, -1.0, {3.0, 0.0}, 1.0, i1, i2, count));` |
| `nscad/tests/geometry/intersect_circle_circle.cpp:43` | tests (TEST) | - | LES-INTERNAL-002 | `const double nan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/geometry/intersect_circle_circle.cpp:45` | tests (TEST) | - | round1-review | `ASSERT_FALSE(Geometry::intersect_circle_circle({0.0, 0.0}, 1.0, {3.0, 0.0}, -1.0, i1, i2, count));` |
| `nscad/tests/geometry/intersect_circle_circle.cpp:48` | tests (TEST) | - | round1-review | `ASSERT_FALSE(Geometry::intersect_circle_circle({0.0, 0.0}, nan, {3.0, 0.0}, 1.0, i1, i2, count));` |
| `nscad/tests/geometry/intersect_circle_circle.cpp:51` | tests (TEST) | - | round1-review | `ASSERT_FALSE(Geometry::intersect_circle_circle({0.0, 0.0}, 1.0, {3.0, 0.0}, nan, i1, i2, count));` |
| `nscad/tests/geometry/intersect_circle_circle.cpp:62` | tests (TEST) | - | round1-review | `ASSERT_FALSE(Geometry::intersect_circle_circle({0.0, 0.0}, 1.0, {4.0, 0.0}, 1.0, i1, i2, count));` |
| `nscad/tests/geometry/intersect_circle_circle.cpp:66` | tests (TEST) | - | round1-review | `ASSERT_FALSE(Geometry::intersect_circle_circle({0.0, 0.0}, 5.0, {0.0, 0.0}, 3.0, i1, i2, count));` |
| `nscad/tests/geometry/intersect_circle_circle.cpp:74` | tests (TEST) | - | LES-INTERNAL-002 | `const double nan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/geometry/intersect_circle_circle.cpp:78` | tests (TEST) | - | round1-review | `ASSERT_FALSE(Geometry::intersect_circle_circle({0.0, 0.0}, dmax, {1.0, 0.0}, dmax, i1, i2, count));` |
| `nscad/tests/geometry/intersect_circle_circle.cpp:86` | tests (TEST) | - | round1-review | `ASSERT_FALSE(Geometry::intersect_circle_circle({nan, 0.0}, 1.0, {1.0, 0.0}, 1.0, i1, i2, count));` |
| `nscad/tests/geometry/intersect_circle_circle.cpp:94` | tests (TEST) | - | round1-review | `ASSERT_TRUE(Geometry::intersect_circle_circle({0.0, 0.0}, 1.0, {1.0, 0.0}, 1.0, i1, i2, count));` |
| `nscad/tests/geometry/offset_rings.cpp:105` | tests (TEST) | - | LES-GEOMETRY-009 | `if (!Geometry::intersect_lines(prev + n1 * distance, vertex + n1 * distance,` |
| `nscad/tests/geometry/offset_rings.cpp:1382` | tests (TEST) | - | round1-review | `ASSERT_TRUE(boundary_distance(src, p) >= d - policy::GEOMETRIC_EPS - slack);` |
| `nscad/tests/geometry/offset_rings.cpp:1433` | tests (TEST) | - | round1-review | `ASSERT_TRUE(boundary_distance(plain, p) >= 0.25 - policy::GEOMETRIC_EPS - slack);` |
| `nscad/tests/geometry/offset_rings.cpp:1467` | tests (TEST) | - | round1-review | `ASSERT_TRUE(boundary_distance(src, q) >= 1.5 - policy::GEOMETRIC_EPS - slack);` |
| `nscad/tests/geometry/offset_rings.cpp:1499` | tests (TEST) | - | round1-review | `ASSERT_TRUE(boundary_distance(src, q) >= 0.25 - policy::GEOMETRIC_EPS - slack);` |
| `nscad/tests/geometry/offset_rings.cpp:1587` | tests (TEST) | - | round1-review | `if (!(ring_source_distance(rings, src) >= std::abs(d) - policy::GEOMETRIC_EPS - slack)) {` |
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
| `nscad/tests/geometry/transform2d_basics.cpp:323` | tests (TEST) | - | LES-POLICY-004 | `ASSERT_TRUE(rejected(Transform2D(policy::DET_EPS, 0.0, 0.0, 0.0, 1.0, 0.0)));` |
| `nscad/tests/geometry/transform2d_basics.cpp:324` | tests (TEST) | - | LES-POLICY-004 | `ASSERT_TRUE(rejected(Transform2D(-policy::DET_EPS, 0.0, 0.0, 0.0, 1.0, 0.0)));` |
| `nscad/tests/geometry/transform2d_basics.cpp:325` | tests (TEST) | - | LES-POLICY-004 | `ASSERT_TRUE(rejected(Transform2D(std::nextafter(policy::DET_EPS, 0.0), 0.0, 0.0, 0.0, 1.0, 0.0)));` |
| `nscad/tests/geometry/transform2d_basics.cpp:327` | tests (TEST) | - | LES-POLICY-004 | `const Transform2D above(std::nextafter(policy::DET_EPS, 1.0), 0.0, 0.0, 0.0, 1.0, 0.0);` |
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
| `nscad/tests/input_gate/geometry_non_finite.cpp:131` | tests (TEST) | - | round1-review | `ASSERT_FALSE(Geometry::intersect_circle_circle(Point2D{NaN, 0.0}, 1.0,` |
| `nscad/tests/input_gate/geometry_non_finite.cpp:134` | tests (TEST) | - | round1-review | `ASSERT_TRUE(Geometry::intersect_circle_circle(Point2D{0.0, 0.0}, 1.0,` |
| `nscad/tests/input_gate/geometry_non_finite.cpp:154` | tests (TEST) | - | round1-review | `const Bounds2D b = Geometry::arc_segment_bounds(Point2D{NaN, 0.0}, Point2D{1.0, 0.0}, 1.0);` |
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
| `nscad/tests/internal/exact_predicates.cpp:249` | tests (TEST) | - | helper:detail::length_reaches | `ASSERT_TRUE(detail::length_reaches(thr, need));` |
| `nscad/tests/internal/exact_predicates.cpp:250` | tests (TEST) | - | helper:detail::length_reaches | `ASSERT_FALSE(detail::length_reaches(std::nextafter(thr, 0.0), need));` |
| `nscad/tests/internal/exact_predicates.cpp:251` | tests (TEST) | - | LES-INTERNAL-002 | `volatile double nan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/internal/exact_predicates.cpp:252` | tests (TEST) | - | helper:detail::length_reaches | `ASSERT_FALSE(detail::length_reaches(nan, need));` |
| `nscad/tests/internal/exact_predicates.cpp:253` | tests (TEST) | - | helper:detail::length_reaches | `ASSERT_TRUE(detail::length_reaches(std::numeric_limits<double>::infinity(), need));` |
| `nscad/tests/performance/hatch_scanline_cap.cpp:133` | tests (TEST) | - | round1-review | `const double lo = (0.0 - policy::GEOMETRIC_EPS) / spacing;` |
| `nscad/tests/performance/hatch_scanline_cap.cpp:134` | tests (TEST) | - | round1-review | `const double hi = (height + policy::GEOMETRIC_EPS) / spacing;` |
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
- **Added new unique verdict hits:** 79
- **Merged into existing verdict hits:** 3

- `grep -En 'intersect_circle_circle|intersect_line_arc' nscad/src nscad/include nscad/tests`
- `grep -En 'intersect_circle_circle|intersect_line_arc|arc_segment_bounds' nscad/src nscad/include nscad/tests`
- `grep -En '\+ policy::GEOMETRIC_EPS|- policy::GEOMETRIC_EPS' nscad/src nscad/include nscad/tests`
