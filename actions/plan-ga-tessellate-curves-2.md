# Fix Plan - ga-tessellate-curves batch 2 (ACT-GEOMETRY-080, ACT-GEOMETRY-081, ACT-GEOMETRY-082, ACT-GEOMETRY-084, ACT-GEOMETRY-085)

- **Plan Format:** `plan-v2-schema`
- **Plan Status:** `COMPLETED (ccc7519)` (applied to local twin `NSCAD_WIKI/nscad/` by owner push, verified via `ctest` 10/10 + `kernel_tests` 1778/1778 + `build_index.py` + `lint_wiki.py --strict`)
- **Unit:** `ga-tessellate-curves` (`wiki/sources/mod-geometry.md`)
- **Batch:** `2`
- **Base commit:** `1627967`
- **Source Archives:** [verdict.md](../audits/ga-tessellate-curves/6cc6630/verdict.md), [verify.md](../audits/ga-tessellate-curves/6cc6630/verify.md)
- **Backlog:** [backlog.md](../actions/backlog.md)
- **Module Card:** [mod-geometry.md](../wiki/sources/mod-geometry.md)
- **Commands:** `python3 scripts/run_probe.py --driver /tmp/nscad-scratch/ga-tessellate-curves-2-pln/gtc_b2_q5.cpp --evidence-dir plan-ga-tessellate-curves-2-history/evidence --name gtc_b2_base`; `python3 scripts/run_probe.py --driver /tmp/nscad-scratch/ga-tessellate-curves-2-pln/gtc_b2_arc.cpp --evidence-dir plan-ga-tessellate-curves-2-history/evidence --name gtc_b2_arc_base`; `python3 scripts/run_probe.py --driver /tmp/nscad-scratch/ga-tessellate-curves-2-pln/gtc_b2_ref.cpp --evidence-dir plan-ga-tessellate-curves-2-history/evidence --name gtc_b2_ref_base`; `python3 scripts/run_probe.py --driver /tmp/nscad-scratch/ga-tessellate-curves-2-pln/gtc_b2_q5.cpp --plan plan-ga-tessellate-curves-2-history/plan-v1.md --evidence-dir plan-ga-tessellate-curves-2-history/evidence --name gtc_b2_fix`; `python3 scripts/run_probe.py --driver /tmp/nscad-scratch/ga-tessellate-curves-2-pln/gtc_b2_arc.cpp --plan plan-ga-tessellate-curves-2-history/plan-v1.md --evidence-dir plan-ga-tessellate-curves-2-history/evidence --name gtc_b2_arc_fix`; `python3 scripts/run_probe.py --driver /tmp/nscad-scratch/ga-tessellate-curves-2-pln/gtc_b2_ref.cpp --plan plan-ga-tessellate-curves-2-history/plan-v1.md --evidence-dir plan-ga-tessellate-curves-2-history/evidence --name gtc_b2_ref_fix`; `python3 scripts/ref_oracle.py --spec /tmp/nscad-scratch/ga-tessellate-curves-2-pln/gtc_b2_oracle.json --evidence-dir plan-ga-tessellate-curves-2-history/evidence --name gtc_b2_oracle`; `python3 scripts/run_red_test.py --overlay nscad/tests/input_gate/geometry_non_finite.cpp=/tmp/nscad-scratch/ga-tessellate-curves-2-pln/geometry_non_finite_overlay.cpp --evidence-dir plan-ga-tessellate-curves-2-history/evidence --test ArcSegmentBounds_InvalidAndOverflowReturnEmpty --test IntersectLineCircle_PreserveOutputsAliasAndReach --test IntersectCircleCircle_AliasRejected --test IntersectLineArc_AliasRejected --name gtc_b2_red`. Base `-O0` and `-O2` probe bodies are IDENTICAL (`evidence/gtc_b2_base.compare.txt`, `evidence/gtc_b2_arc_base.compare.txt`, `evidence/gtc_b2_ref_base.compare.txt`). Post-fix `-O0` and `-O2` probe bodies are IDENTICAL (`evidence/gtc_b2_fix.compare.txt`, `evidence/gtc_b2_arc_fix.compare.txt`, `evidence/gtc_b2_ref_fix.compare.txt`).

## Files Permitted to Edit in Phase 4

- `nscad/src/geometry/Geometry.cpp`
- `nscad/include/nscad/geometry.hpp`
- `nscad/tests/input_gate/geometry_non_finite.cpp`

## 1. Scope

| ID | Kind | Target | Included? | Edit |
|---|---|---|---|---|
| `ACT-GEOMETRY-080` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:707-739` | Yes | `arc_segment_bounds` returns arc bounds for a valid Arc, a finite chord box for a finite Straight and a finite short-chord Degenerate, and empty `Bounds2D{}` for non-finite p1/p2/bulge, an overflowing chord, or Arc overflow; document on `geometry.hpp:619`. |
| `ACT-GEOMETRY-081` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:707-739` | Yes | `arc_segment_bounds` returns empty `Bounds2D{}` when chord length overflows or `BulgeKind::Arc` overflows `bulge_arc` (DBL_MAX p2 or 1e300 bulge), keeping the chord box only for finite Straight and finite short-chord Degenerate. |
| `ACT-GEOMETRY-082` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:810-851` | Yes | `intersect_line_circle` computes hits in local temporaries, validates `finite_pt`, and writes `out_i1`/`out_i2` only on success; document preservation on `geometry.hpp:539-543`. |
| `ACT-GEOMETRY-084` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:810-851` | Yes | Fail closed on aliased out-parameters across `intersect_line_circle`, `intersect_circle_circle`, and `intersect_line_arc`: if `&out_i1 == &out_i2` set `out_count = 0` and return false without modifying the aliased object; document on `geometry.hpp:539-555`. |
| `ACT-GEOMETRY-085` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:810-851` | Yes | Replace the three inline `GEOMETRIC_EPS` reach tests in `intersect_line_circle` (`Geometry.cpp:830`) and `intersect_circle_circle` (`Geometry.cpp:866`, `Geometry.cpp:869`) with `detail::length_reaches`, preserving numeric behavior. |
| `ACT-GEOMETRY-070` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:707-739` | Yes | Carry-over OPEN row closed with ACT-GEOMETRY-080: a NaN bulge with finite endpoints returns empty `Bounds2D{}`. |
| `ACT-GEOMETRY-042` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:810-851` | Yes | Carry-over OPEN row closed with ACT-GEOMETRY-082: hits stay in local temporaries until `finite_pt` succeeds. |
| `ACT-GEOMETRY-089` | `TEST_GAP` | `nscad/tests/input_gate/geometry_non_finite.cpp:119-124` | No | `APPROVED (batch 3)` |
| `PROPOSED:ACT-GEOMETRY-090` | `DEFECT` | `nscad/src/snap/SnapEngine.cpp:666` | No | Same-class inline reach `d <= entity.radius() + policy::GEOMETRIC_EPS` equals `detail::length_reaches(entity.radius(), d)` at `nscad/src/internal/tolerance.hpp:58-62`; residual for snap-engine, not edited in this batch. |

### Later Batches (APPROVED, not deferred)

- `ACT-GEOMETRY-089`: `APPROVED (batch 3)`

### Existing OPEN Rows in This Unit

- `ACT-GEOMETRY-087` (`DEFECT`) `nscad/src/hatch/HatchLoops.cpp:80-83` (`OPEN`)
- `ACT-GEOMETRY-088` (`DEFECT`) `nscad/src/geometry/Entity.cpp:31-43` (`OPEN`)

### Policy Constants Summary

- `GEOMETRIC_EPS` has 158 refs across src and include (161 test hits).

### Same-class GEOMETRIC_EPS reach residuals

ROUND1-SWEEP `grep -En '\+ policy::GEOMETRIC_EPS|- policy::GEOMETRIC_EPS' nscad/src nscad/include` returned the three in-batch sites `nscad/src/geometry/Geometry.cpp:830`, `nscad/src/geometry/Geometry.cpp:866` and `nscad/src/geometry/Geometry.cpp:869`, the helper body `nscad/src/internal/tolerance.hpp:61`, and one further same-class inline site `nscad/src/snap/SnapEngine.cpp:666`. The remaining sweep hits pad boxes, scanline windows, parameter slack, cosine bounds or a closer-point test and are not the length-reach class.

## 2. Batch Callers and Existing Tests

### Q1. Impact map

- Changed functions: `arc_segment_bounds` (`nscad/src/geometry/Geometry.cpp:707-739`), `intersect_line_circle` (`nscad/src/geometry/Geometry.cpp:810-851`). ACT-GEOMETRY-084 and ACT-GEOMETRY-085 rewrite `intersect_circle_circle` (`nscad/src/geometry/Geometry.cpp:853-903`) and `intersect_line_arc` (`nscad/src/geometry/Geometry.cpp:905-935`). EV:SOURCE nscad/src/geometry/Geometry.cpp:707-739 EV:SOURCE nscad/src/geometry/Geometry.cpp:810-851 EV:SOURCE nscad/src/geometry/Geometry.cpp:853-903 EV:SOURCE nscad/src/geometry/Geometry.cpp:905-935
- `nscad/include/nscad/geometry.hpp`: declarations stay; comments on lines 539-555 and 619 document empty-on-invalid arc boxes, preserved out-parameters, and distinct out-parameter objects. The sibling declarations at `nscad/include/nscad/geometry.hpp:547` and `nscad/include/nscad/geometry.hpp:551` receive the distinct-out-parameter comment. EV:SOURCE nscad/include/nscad/geometry.hpp:539-543 EV:SOURCE nscad/include/nscad/geometry.hpp:544-550 EV:SOURCE nscad/include/nscad/geometry.hpp:547 EV:SOURCE nscad/include/nscad/geometry.hpp:551 EV:SOURCE nscad/include/nscad/geometry.hpp:551-555 EV:SOURCE nscad/include/nscad/geometry.hpp:619
- Caller files: `nscad/src/database/DatabaseValidation.cpp`, `nscad/src/edit/EditTrim.cpp`, `nscad/src/geometry/Entity.cpp`, `nscad/src/geometry/Geometry.cpp`, `nscad/src/snap/SnapEngine.cpp`, `nscad/include/nscad/geometry.hpp`. EV:SOURCE nscad/src/database/DatabaseValidation.cpp:175 EV:SOURCE nscad/src/edit/EditTrim.cpp:219 EV:SOURCE nscad/src/edit/EditTrim.cpp:235 EV:SOURCE nscad/src/geometry/Entity.cpp:42 EV:SOURCE nscad/src/geometry/Geometry.cpp:913 EV:SOURCE nscad/src/snap/SnapEngine.cpp:463 EV:SOURCE nscad/src/snap/SnapEngine.cpp:471
- `polyline_bulge_error` (`nscad/src/database/DatabaseValidation.cpp:149`): call site `nscad/src/database/DatabaseValidation.cpp:175` runs only after `bulge_kind` is Arc and `bulge_arc` succeeds. A NaN bulge is Degenerate and returns `DegeneratePolyline` before this call. A DBL_MAX chord is Degenerate and returns `DegeneratePolyline` before this call. A 1e300 bulge is Arc, `bulge_arc` fails, and the function returns `CoordinateOutOfRange` before this call. A valid Arc still expands the arc box; an empty box still returns `CoordinateOutOfRange`. The call is not dropped. Base and post-fix semicircle box is min (0,-1) max (2,0). EV:SOURCE nscad/src/database/DatabaseValidation.cpp:175 EV:SOURCE nscad/src/database/DatabaseValidation.cpp:163 EV:SOURCE nscad/src/database/DatabaseValidation.cpp:172 EV:MEASURED evidence/gtc_b2_base-O0.txt:13 EV:MEASURED evidence/gtc_b2_fix-O0.txt:15
- `bounds` (`nscad/src/geometry/Entity.cpp:23`): call site `nscad/src/geometry/Entity.cpp:42` expands `arc_segment_bounds` for every polyline segment. After the rewrite a NaN, Inf, overflowing chord, or Arc overflow box is empty, so `expand` of that box is a no-op. The vertex loop at `nscad/src/geometry/Entity.cpp:32` still expands the finite endpoints, so an in-memory NaN-bulge polyline still publishes the chord box. That remaining Entity publication stays OPEN as ACT-GEOMETRY-088. A finite Straight or finite Arc segment still expands the same box. The call is not dropped. Base NaN bulge box is empty=0 min (0,0) max (2,0); post-fix NaN bulge box is empty=1; post-fix semicircle box is min (0,-1) max (2,0). EV:SOURCE nscad/src/geometry/Entity.cpp:42 EV:SOURCE nscad/src/geometry/Entity.cpp:32 EV:MEASURED evidence/gtc_b2_base-O0.txt:14 EV:MEASURED evidence/gtc_b2_fix-O0.txt:16 EV:MEASURED evidence/gtc_b2_fix-O0.txt:15
- `cut_by_segment` (`nscad/src/edit/EditTrim.cpp:210`): call site `nscad/src/edit/EditTrim.cpp:219` drops the arc cut when `intersect_line_circle` returns false. Success still records hits that lie on the cutter span. Failure now leaves the seeded out points untouched; the caller already ignores those seeds on the false branch. Distinct local `i1` and `i2` keep the two-hit path. Base unit line-circle returns two hits (-1,0) and (1,0); base DBL_MAX overflow returns ok=0 count=0 with i1=(nan,nan). Post-fix unit line-circle stays two hits; post-fix DBL_MAX overflow returns ok=0 count=0 with i1=(7,7) and i2=(8,8). EV:SOURCE nscad/src/edit/EditTrim.cpp:219 EV:MEASURED evidence/gtc_b2_base-O0.txt:33 EV:MEASURED evidence/gtc_b2_base-O0.txt:29 EV:MEASURED evidence/gtc_b2_fix-O0.txt:35 EV:MEASURED evidence/gtc_b2_fix-O0.txt:31
- `cut_by_round` (`nscad/src/edit/EditTrim.cpp:229`): call site `nscad/src/edit/EditTrim.cpp:235` uses `intersect_line_circle` when the cutter is a Circle. A false return drops the cut. Success still records one or two hits. Distinct local `i1` and `i2` keep the two-hit path, so the alias reject is unreachable. The Arc cutter branch at `nscad/src/edit/EditTrim.cpp:236` calls `intersect_line_arc` with the same distinct locals; a false return drops the cut, and a two-hit success still records both hits. The arc-target branch at `nscad/src/edit/EditTrim.cpp:246` calls `intersect_circle_circle` with distinct local `i1` and `i2`; a false return drops the cut, a true return keeps the finite reach window, and the alias reject is unreachable. Base and post-fix unit line-circle returns two hits; post-fix unit circle-circle returns two hits (0.5,0.8660254037844386) and (0.5,-0.8660254037844386); post-fix two-hit line-arc returns (-0.8660254037844386,-0.5) and (0.8660254037844386,-0.5). EV:SOURCE nscad/src/edit/EditTrim.cpp:235 EV:SOURCE nscad/src/edit/EditTrim.cpp:236 EV:SOURCE nscad/src/edit/EditTrim.cpp:246 EV:SOURCE nscad/src/edit/EditTrim.cpp:243 EV:MEASURED evidence/gtc_b2_base-O0.txt:33 EV:MEASURED evidence/gtc_b2_fix-O0.txt:35 EV:MEASURED evidence/gtc_b2_base-O0.txt:42 EV:MEASURED evidence/gtc_b2_fix-O0.txt:44 EV:MEASURED evidence/gtc_b2_arc_base-O0.txt:13 EV:MEASURED evidence/gtc_b2_arc_fix-O0.txt:15
- `intersect_line_arc` (`nscad/src/geometry/Geometry.cpp:905`): call site `nscad/src/geometry/Geometry.cpp:913` passes local `c1` and `c2`, so the inner `intersect_line_circle` call is never aliased. After the rewrite a false line-circle result still returns false from `intersect_line_arc`. Two line-circle hits still filter by arc angle. The outer alias check on `intersect_line_arc` runs before this call. Base and post-fix two-hit line-arc on y=-0.5 with start PI/2 and end 0 returns hits (-0.8660254037844386,-0.5) and (0.8660254037844386,-0.5). EV:SOURCE nscad/src/geometry/Geometry.cpp:913 EV:MEASURED evidence/gtc_b2_arc_base-O0.txt:13 EV:MEASURED evidence/gtc_b2_arc_fix-O0.txt:15
- `snap` (`nscad/src/snap/SnapEngine.cpp:225`): call sites `nscad/src/snap/SnapEngine.cpp:463` and `nscad/src/snap/SnapEngine.cpp:471` add intersection points only when `intersect_line_circle` returns true. A miss or overflow stays on the else path and adds no snap point. Distinct local `i1` and `i2` keep the two-hit path, so the alias reject is unreachable. Success hits stay the same. Call sites `nscad/src/snap/SnapEngine.cpp:480` and `nscad/src/snap/SnapEngine.cpp:488` add line-arc hits only when `intersect_line_arc` returns true; a false return adds no snap point; distinct locals keep the two-hit path. Call sites `nscad/src/snap/SnapEngine.cpp:497`, `nscad/src/snap/SnapEngine.cpp:506`, `nscad/src/snap/SnapEngine.cpp:514` and `nscad/src/snap/SnapEngine.cpp:523` add circle-circle hits only when `intersect_circle_circle` returns true; a false return adds no snap point; distinct locals keep the two-hit path and the finite reach window. Base and post-fix unit line-circle returns two hits (-1,0) and (1,0); base and post-fix NaN p1 preserves seeds (7,7) and (8,8); post-fix two-hit line-arc returns (-0.8660254037844386,-0.5) and (0.8660254037844386,-0.5); post-fix unit circle-circle returns (0.5,0.8660254037844386) and (0.5,-0.8660254037844386). EV:SOURCE nscad/src/snap/SnapEngine.cpp:463 EV:SOURCE nscad/src/snap/SnapEngine.cpp:471 EV:SOURCE nscad/src/snap/SnapEngine.cpp:480 EV:SOURCE nscad/src/snap/SnapEngine.cpp:488 EV:SOURCE nscad/src/snap/SnapEngine.cpp:497 EV:SOURCE nscad/src/snap/SnapEngine.cpp:506 EV:SOURCE nscad/src/snap/SnapEngine.cpp:514 EV:SOURCE nscad/src/snap/SnapEngine.cpp:523 EV:SOURCE nscad/src/snap/SnapEngine.cpp:495 EV:SOURCE nscad/src/snap/SnapEngine.cpp:504 EV:SOURCE nscad/src/snap/SnapEngine.cpp:512 EV:SOURCE nscad/src/snap/SnapEngine.cpp:521 EV:MEASURED evidence/gtc_b2_base-O0.txt:33 EV:MEASURED evidence/gtc_b2_base-O0.txt:30 EV:MEASURED evidence/gtc_b2_fix-O0.txt:35 EV:MEASURED evidence/gtc_b2_fix-O0.txt:32 EV:MEASURED evidence/gtc_b2_arc_base-O0.txt:13 EV:MEASURED evidence/gtc_b2_arc_fix-O0.txt:15 EV:MEASURED evidence/gtc_b2_base-O0.txt:42 EV:MEASURED evidence/gtc_b2_fix-O0.txt:44

### Q3. Existing tests

- `nscad/tests/geometry/bulge.cpp`: unaffected. Finite Straight sagitta 1e-6 keeps the chord box min (0,0) max (2,0); finite Arc sagitta 2e-6 keeps min y -1.9999999999999999e-06. EV:SOURCE nscad/tests/geometry/bulge.cpp:31 EV:SOURCE nscad/tests/geometry/bulge.cpp:66 EV:MEASURED evidence/gtc_b2_base-O0.txt:23 EV:MEASURED evidence/gtc_b2_base-O0.txt:24 EV:MEASURED evidence/gtc_b2_fix-O0.txt:25 EV:MEASURED evidence/gtc_b2_fix-O0.txt:26
- `nscad/tests/geometry/bulge_arc_math.cpp`: unaffected. The unit semicircle box stays min (0,-1) max (2,0). Post-fix `bulge_arc` radius 1, center (1,0) and mid (1,-1) match the oracle at 0 ULP. EV:SOURCE nscad/tests/geometry/bulge_arc_math.cpp:165 EV:MEASURED evidence/gtc_b2_base-O0.txt:13 EV:MEASURED evidence/gtc_b2_fix-O0.txt:15 EV:MEASURED evidence/gtc_b2_ref_fix-O0.txt:15 EV:REFERENCE evidence/gtc_b2_oracle.ref.txt:13 EV:REFERENCE evidence/gtc_b2_oracle.ref.txt:14 EV:REFERENCE evidence/gtc_b2_oracle.ref.txt:16
- `nscad/tests/geometry/bulge_polyline_shapes.cpp`: unaffected. Finite semicircle boxes and the zero-bulge chord box stay the finite success path. EV:SOURCE nscad/tests/geometry/bulge_polyline_shapes.cpp:48 EV:SOURCE nscad/tests/geometry/bulge_polyline_shapes.cpp:75 EV:MEASURED evidence/gtc_b2_base-O0.txt:13 EV:MEASURED evidence/gtc_b2_base-O0.txt:22 EV:MEASURED evidence/gtc_b2_fix-O0.txt:15 EV:MEASURED evidence/gtc_b2_fix-O0.txt:24
- `nscad/tests/geometry/intersect_line_circle.cpp`: unaffected. A miss of 0.5*GEOMETRIC_EPS stays one hit and a miss of 2*GEOMETRIC_EPS stays a miss. EV:SOURCE nscad/tests/geometry/intersect_line_circle.cpp:42 EV:SOURCE nscad/tests/geometry/intersect_line_circle.cpp:51 EV:MEASURED evidence/gtc_b2_base-O0.txt:36 EV:MEASURED evidence/gtc_b2_base-O0.txt:38 EV:MEASURED evidence/gtc_b2_fix-O0.txt:38 EV:MEASURED evidence/gtc_b2_fix-O0.txt:40
- `nscad/tests/input_gate/geometry_non_finite.cpp`: existing cases stay; four new cases are appended. NaN center still returns false with count 0, a finite pair still returns two hits, and a NaN endpoint still returns an empty box. EV:SOURCE nscad/tests/input_gate/geometry_non_finite.cpp:119 EV:SOURCE nscad/tests/input_gate/geometry_non_finite.cpp:153 EV:MEASURED evidence/gtc_b2_base-O0.txt:31 EV:MEASURED evidence/gtc_b2_base-O0.txt:33 EV:MEASURED evidence/gtc_b2_base-O0.txt:17 EV:MEASURED evidence/gtc_b2_fix-O0.txt:33 EV:MEASURED evidence/gtc_b2_fix-O0.txt:35 EV:MEASURED evidence/gtc_b2_fix-O0.txt:19
- `nscad/tests/test_math_migration_annotation.cpp`: transitive FrozenBits pin, unaffected. The finite hatch square does not pin invalid bulge boxes or overflow out-parameter writes. EV:SOURCE nscad/tests/test_math_migration_annotation.cpp:25 EV:MEASURED evidence/gtc_b2_base-O0.txt:13 EV:MEASURED evidence/gtc_b2_fix-O0.txt:15
- `nscad/tests/test_math_migration_edit.cpp`: transitive FrozenBits pin, unaffected. Finite polyline bulge 0.5 trim bits and finite arc snap bits stay on the finite success path of `intersect_line_circle` and `intersect_line_arc`. EV:SOURCE nscad/tests/test_math_migration_edit.cpp:24 EV:SOURCE nscad/tests/test_math_migration_edit.cpp:157 EV:MEASURED evidence/gtc_b2_base-O0.txt:33 EV:MEASURED evidence/gtc_b2_arc_base-O0.txt:13 EV:MEASURED evidence/gtc_b2_fix-O0.txt:35 EV:MEASURED evidence/gtc_b2_arc_fix-O0.txt:15
- `nscad/tests/test_math_migration_geometry.cpp`: transitive FrozenBits pin, unaffected. `MathMigrationGeometry_AngleAndBoundsFrozenBits` pins Arc entity bounds, and the Arc path of `CadEntity::bounds` does not call `arc_segment_bounds`. EV:SOURCE nscad/tests/test_math_migration_geometry.cpp:117 EV:SOURCE nscad/src/geometry/Entity.cpp:42 EV:MEASURED evidence/gtc_b2_base-O0.txt:13 EV:MEASURED evidence/gtc_b2_fix-O0.txt:15

## 3. ACT-GEOMETRY-080 - DEFECT (`nscad/src/geometry/Geometry.cpp:707-739`)

### Q2. Breakage and contract risk

- Undocumented contract: CHANGE for Item 5 (arc_segment_bounds returns a non-empty chord box for a NaN or Inf bulge). The live declaration is `nscad/include/nscad/geometry.hpp:619`. EV:SOURCE nscad/include/nscad/geometry.hpp:619 EV:SOURCE nscad/src/geometry/Geometry.cpp:707-718
- Base NaN bulge, +Inf bulge and -Inf bulge on (0,0)-(2,0) each return empty=0 min (0,0) max (2,0). After the fix each of those inputs returns empty=1. NaN and Inf have no oracle reference. The sibling `bulge_midpoint` already returns quiet NaN on a non-finite bulge. EV:MEASURED evidence/gtc_b2_base-O0.txt:14 EV:MEASURED evidence/gtc_b2_base-O0.txt:15 EV:MEASURED evidence/gtc_b2_base-O0.txt:16 EV:MEASURED evidence/gtc_b2_fix-O0.txt:16 EV:MEASURED evidence/gtc_b2_fix-O0.txt:17 EV:MEASURED evidence/gtc_b2_fix-O0.txt:18 EV:SOURCE nscad/src/geometry/Geometry.cpp:550 EV:SOURCE Tree-2.2 EV:SOURCE Tree-3.1 EV:SOURCE LES-INTERNAL-002
- Base NaN p1, +Inf p1 and -Inf p2 already return empty=1. After the fix those endpoint rejects stay empty. EV:MEASURED evidence/gtc_b2_base-O0.txt:17 EV:MEASURED evidence/gtc_b2_base-O0.txt:18 EV:MEASURED evidence/gtc_b2_base-O0.txt:19 EV:MEASURED evidence/gtc_b2_fix-O0.txt:19 EV:MEASURED evidence/gtc_b2_fix-O0.txt:20 EV:MEASURED evidence/gtc_b2_fix-O0.txt:21
- Finite Straight bulge 0 and sagitta-at-eps bulge 1e-6 keep the chord box min (0,0) max (2,0). Finite short-chord Degenerate (0,0)-(1e-6,0) bulge 3 keeps max x 9.9999999999999995e-07. The unit semicircle stays min (0,-1) max (2,0). Envelope semicircles at +1e8 and -1e8 keep min y -1. EV:MEASURED evidence/gtc_b2_base-O0.txt:22 EV:MEASURED evidence/gtc_b2_base-O0.txt:23 EV:MEASURED evidence/gtc_b2_base-O0.txt:25 EV:MEASURED evidence/gtc_b2_base-O0.txt:13 EV:MEASURED evidence/gtc_b2_base-O0.txt:26 EV:MEASURED evidence/gtc_b2_base-O0.txt:27 EV:MEASURED evidence/gtc_b2_fix-O0.txt:24 EV:MEASURED evidence/gtc_b2_fix-O0.txt:25 EV:MEASURED evidence/gtc_b2_fix-O0.txt:27 EV:MEASURED evidence/gtc_b2_fix-O0.txt:15 EV:MEASURED evidence/gtc_b2_fix-O0.txt:28 EV:MEASURED evidence/gtc_b2_fix-O0.txt:29 EV:MEASURED evidence/gtc_b2_ref_fix-O0.txt:15 EV:REFERENCE evidence/gtc_b2_oracle.ref.txt:13
- Carry-over ACT-GEOMETRY-070 is the same NaN-bulge empty-box contract and closes with this rewrite. EV:SOURCE nscad/src/geometry/Geometry.cpp:707 EV:MEASURED evidence/gtc_b2_base-O0.txt:14 EV:MEASURED evidence/gtc_b2_fix-O0.txt:16

### Q4. New test requirements

- TEST_CASE(ArcSegmentBounds_InvalidAndOverflowReturnEmpty) EV:MEASURED evidence/gtc_b2_red.result.txt:9

### Q5. Edit specification

#### OP: REPLACE
- **FILE:** `nscad/src/geometry/Geometry.cpp`
- **LINES:** `707-739`
- **REPLACEMENT:**
```cpp
Bounds2D Geometry::arc_segment_bounds(const Point2D& p1, const Point2D& p2, double bulge) noexcept {
    // non-finite input or overflow -> failure, never a NaN success
    if (!finite_pt(p1) || !finite_pt(p2) || !std::isfinite(bulge)) {
        return Bounds2D{};
    }
    Bounds2D b;
    b.expand(p1);
    b.expand(p2);

    BulgeArc arc;
    if (!bulge_arc(p1, p2, bulge, arc)) {
        const double chord = (p2 - p1).length();
        // Overflowing chord, or an Arc whose formula overflowed: empty.
        // Finite Straight and finite short-chord Degenerate keep the chord box.
        if (!std::isfinite(chord) || bulge_kind(p1, p2, bulge) == BulgeKind::Arc) {
            return Bounds2D{};
        }
        return b;
    }
    // The circle point facing the axis direction d is at
    // phi_d = atan2(d . t, d . n) in the chord frame; it is on the arc iff
    // |phi_d| < half. No angular slack: a direction just outside the arc
    // has its extreme at an endpoint, which is already in the box.
    const ChordFrame f = chord_frame(p1, p2, bulge, arc);
    const Point2D dirs[4] = {{1.0, 0.0}, {0.0, 1.0}, {-1.0, 0.0}, {0.0, -1.0}};
    for (const Point2D& d : dirs) {
        const double phi = math::atan2(d.dot(f.t), d.dot(f.n));
        // The sweep ends are the chord endpoints, already expanded. phi
        // equal to +/-half is that end. Reconstructing it with math::sin(phi)
        // is not guaranteed to hit the endpoint bit-for-bit, so it could fall
        // off the chord and grow the box.
        // An interior cardinal (strictly inside the open sweep) is the
        // only extra point. No angular slack is added.
        if (std::abs(phi) < f.half) {
            b.expand(f.at(phi));
        }
    }
    return b;
}
```

#### OP: REPLACE
- **FILE:** `nscad/include/nscad/geometry.hpp`
- **LINES:** `619`
- **REPLACEMENT:**
```cpp
    /// Returns the bounding box of the bulge segment from p1 to p2.
    /// A valid Arc returns the arc box. A finite Straight or finite short-chord
    /// Degenerate returns the finite chord box. Non-finite p1, p2 or bulge, an
    /// overflowing chord, or Arc overflow returns an empty Bounds2D.
    [[nodiscard]] static Bounds2D arc_segment_bounds(const Point2D& p1, const Point2D& p2, double bulge) noexcept;
```

#### OP: APPEND
- **FILE:** `nscad/tests/input_gate/geometry_non_finite.cpp`
- **CONTENT:**
```cpp

// Invalid bulge, overflowing chord and Arc overflow return an empty box.
// Finite Straight and finite short-chord Degenerate keep the chord box.
TEST_CASE(ArcSegmentBounds_InvalidAndOverflowReturnEmpty) {
    const Point2D p1{0.0, 0.0};
    const Point2D p2{2.0, 0.0};
    const double ninf = -Inf;
    const double dmax = std::numeric_limits<double>::max();

    ASSERT_TRUE(Geometry::arc_segment_bounds(p1, p2, NaN).is_empty());
    ASSERT_TRUE(Geometry::arc_segment_bounds(p1, p2, Inf).is_empty());
    ASSERT_TRUE(Geometry::arc_segment_bounds(p1, p2, ninf).is_empty());
    ASSERT_TRUE(Geometry::arc_segment_bounds(Point2D{Inf, 0.0}, p2, 1.0).is_empty());
    ASSERT_TRUE(Geometry::arc_segment_bounds(p1, Point2D{ninf, 0.0}, 1.0).is_empty());
    ASSERT_TRUE(Geometry::arc_segment_bounds(p1, Point2D{dmax, 0.0}, 1.0).is_empty());
    ASSERT_TRUE(Geometry::arc_segment_bounds(p1, p2, 1e300).is_empty());
    ASSERT_TRUE(Geometry::arc_segment_bounds(Point2D{1.0e308, 0.0}, Point2D{-1.0e308, 0.0}, 1.0).is_empty());

    const Bounds2D straight = Geometry::arc_segment_bounds(p1, p2, 0.0);
    ASSERT_FALSE(straight.is_empty());
    ASSERT_NEAR(straight.min_pt.x, 0.0, 0.0);
    ASSERT_NEAR(straight.max_pt.x, 2.0, 0.0);
    ASSERT_NEAR(straight.min_pt.y, 0.0, 0.0);
    ASSERT_NEAR(straight.max_pt.y, 0.0, 0.0);

    const Bounds2D short_deg = Geometry::arc_segment_bounds(Point2D{0.0, 0.0}, Point2D{1e-6, 0.0}, 3.0);
    ASSERT_FALSE(short_deg.is_empty());
    ASSERT_NEAR(short_deg.min_pt.x, 0.0, 0.0);
    ASSERT_NEAR(short_deg.max_pt.x, 1e-6, 0.0);
    ASSERT_NEAR(short_deg.min_pt.y, 0.0, 0.0);
    ASSERT_NEAR(short_deg.max_pt.y, 0.0, 0.0);

    const Bounds2D semi = Geometry::arc_segment_bounds(p1, p2, 1.0);
    ASSERT_FALSE(semi.is_empty());
    ASSERT_NEAR(semi.min_pt.x, 0.0, 0.0);
    ASSERT_NEAR(semi.min_pt.y, -1.0, 0.0);
    ASSERT_NEAR(semi.max_pt.x, 2.0, 0.0);
    ASSERT_NEAR(semi.max_pt.y, 0.0, 0.0);
    return true;
}

// Failure leaves out_i1 and out_i2 unchanged and sets out_count to 0.
// Aliased out-parameters fail closed. The GEOMETRIC_EPS reach window stays.
TEST_CASE(IntersectLineCircle_PreserveOutputsAliasAndReach) {
    const double dmax = std::numeric_limits<double>::max();
    Point2D i1{7.0, 7.0};
    Point2D i2{8.0, 8.0};
    int count = 9;
    ASSERT_FALSE(Geometry::intersect_line_circle(Point2D{-dmax, 0.0}, Point2D{dmax, 0.0},
                                                 Point2D{0.0, 0.0}, 1.0, i1, i2, count));
    ASSERT_EQ(count, 0);
    ASSERT_TRUE(i1.exact_equal(Point2D{7.0, 7.0}));
    ASSERT_TRUE(i2.exact_equal(Point2D{8.0, 8.0}));

    i1 = Point2D{7.0, 7.0};
    i2 = Point2D{8.0, 8.0};
    count = 9;
    ASSERT_FALSE(Geometry::intersect_line_circle(Point2D{NaN, 0.0}, Point2D{2.0, 0.0},
                                                 Point2D{0.0, 0.0}, 1.0, i1, i2, count));
    ASSERT_EQ(count, 0);
    ASSERT_TRUE(i1.exact_equal(Point2D{7.0, 7.0}));
    ASSERT_TRUE(i2.exact_equal(Point2D{8.0, 8.0}));

    Point2D both{7.0, 7.0};
    count = 9;
    ASSERT_FALSE(Geometry::intersect_line_circle(Point2D{-2.0, 0.0}, Point2D{2.0, 0.0},
                                                 Point2D{0.0, 0.0}, 1.0, both, both, count));
    ASSERT_EQ(count, 0);
    ASSERT_TRUE(both.exact_equal(Point2D{7.0, 7.0}));

    i1 = Point2D{7.0, 7.0};
    i2 = Point2D{8.0, 8.0};
    count = 9;
    ASSERT_TRUE(Geometry::intersect_line_circle(Point2D{-2.0, 0.0}, Point2D{2.0, 0.0},
                                                Point2D{0.0, 0.0}, 1.0, i1, i2, count));
    ASSERT_EQ(count, 2);
    ASSERT_NEAR(i1.x, -1.0, 0.0);
    ASSERT_NEAR(i1.y, 0.0, 0.0);
    ASSERT_NEAR(i2.x, 1.0, 0.0);
    ASSERT_NEAR(i2.y, 0.0, 0.0);

    const double eps = policy::GEOMETRIC_EPS;
    ASSERT_TRUE(Geometry::intersect_line_circle(Point2D{-5.0, 1.0 + 0.5 * eps}, Point2D{5.0, 1.0 + 0.5 * eps},
                                                Point2D{0.0, 0.0}, 1.0, i1, i2, count));
    ASSERT_EQ(count, 1);
    ASSERT_TRUE(Geometry::intersect_line_circle(Point2D{-5.0, 1.0 + eps}, Point2D{5.0, 1.0 + eps},
                                                Point2D{0.0, 0.0}, 1.0, i1, i2, count));
    ASSERT_EQ(count, 1);
    ASSERT_FALSE(Geometry::intersect_line_circle(Point2D{-5.0, 1.0 + 2.0 * eps}, Point2D{5.0, 1.0 + 2.0 * eps},
                                                 Point2D{0.0, 0.0}, 1.0, i1, i2, count));
    ASSERT_EQ(count, 0);
    return true;
}

TEST_CASE(IntersectCircleCircle_AliasRejected) {
    Point2D both{7.0, 7.0};
    int count = 9;
    ASSERT_FALSE(Geometry::intersect_circle_circle(Point2D{0.0, 0.0}, 1.0, Point2D{1.0, 0.0}, 1.0,
                                                   both, both, count));
    ASSERT_EQ(count, 0);
    ASSERT_TRUE(both.exact_equal(Point2D{7.0, 7.0}));

    Point2D i1{7.0, 7.0};
    Point2D i2{8.0, 8.0};
    count = 9;
    ASSERT_TRUE(Geometry::intersect_circle_circle(Point2D{0.0, 0.0}, 1.0, Point2D{1.0, 0.0}, 1.0,
                                                  i1, i2, count));
    ASSERT_EQ(count, 2);
    ASSERT_NEAR(i1.x, 0.5, 1e-12);
    ASSERT_NEAR(i1.y, 0.8660254037844386, 1e-12);
    ASSERT_NEAR(i2.x, 0.5, 1e-12);
    ASSERT_NEAR(i2.y, -0.8660254037844386, 1e-12);

    const double eps = policy::GEOMETRIC_EPS;
    ASSERT_TRUE(Geometry::intersect_circle_circle(Point2D{0.0, 0.0}, 1.0, Point2D{2.0 + 0.5 * eps, 0.0}, 1.0,
                                                  i1, i2, count));
    ASSERT_EQ(count, 1);
    ASSERT_TRUE(Geometry::intersect_circle_circle(Point2D{0.0, 0.0}, 1.0, Point2D{2.0 + eps, 0.0}, 1.0,
                                                  i1, i2, count));
    ASSERT_EQ(count, 1);
    ASSERT_FALSE(Geometry::intersect_circle_circle(Point2D{0.0, 0.0}, 1.0, Point2D{2.0 + 2.0 * eps, 0.0}, 1.0,
                                                   i1, i2, count));
    ASSERT_EQ(count, 0);
    ASSERT_TRUE(Geometry::intersect_circle_circle(Point2D{0.0, 0.0}, 5.0, Point2D{4.0 - 0.5 * eps, 0.0}, 1.0,
                                                  i1, i2, count));
    ASSERT_EQ(count, 1);
    ASSERT_TRUE(Geometry::intersect_circle_circle(Point2D{0.0, 0.0}, 5.0, Point2D{4.0 - eps, 0.0}, 1.0,
                                                  i1, i2, count));
    ASSERT_EQ(count, 1);
    ASSERT_FALSE(Geometry::intersect_circle_circle(Point2D{0.0, 0.0}, 5.0, Point2D{4.0 - 2.0 * eps, 0.0}, 1.0,
                                                   i1, i2, count));
    ASSERT_EQ(count, 0);
    return true;
}

TEST_CASE(IntersectLineArc_AliasRejected) {
    Point2D both{7.0, 7.0};
    int count = 9;
    ASSERT_FALSE(Geometry::intersect_line_arc(Point2D{-2.0, -0.5}, Point2D{2.0, -0.5},
                                              Point2D{0.0, 0.0}, 1.0, PI / 2.0, 0.0,
                                              both, both, count));
    ASSERT_EQ(count, 0);
    ASSERT_TRUE(both.exact_equal(Point2D{7.0, 7.0}));

    Point2D i1{7.0, 7.0};
    Point2D i2{8.0, 8.0};
    count = 9;
    ASSERT_TRUE(Geometry::intersect_line_arc(Point2D{-2.0, -0.5}, Point2D{2.0, -0.5},
                                             Point2D{0.0, 0.0}, 1.0, PI / 2.0, 0.0,
                                             i1, i2, count));
    ASSERT_EQ(count, 2);
    ASSERT_NEAR(i1.x, -0.8660254037844386, 1e-12);
    ASSERT_NEAR(i1.y, -0.5, 1e-12);
    ASSERT_NEAR(i2.x, 0.8660254037844386, 1e-12);
    ASSERT_NEAR(i2.y, -0.5, 1e-12);
    return true;
}
```

## 4. ACT-GEOMETRY-081 - DEFECT (`nscad/src/geometry/Geometry.cpp:707-739`)

### Q2. Breakage and contract risk

- Undocumented contract: CHANGE for Item 6 (arc_segment_bounds returns the chord box after an overflowing arc). EV:SOURCE nscad/src/geometry/Geometry.cpp:708 EV:SOURCE nscad/include/nscad/geometry.hpp:619
- Base DBL_MAX p2 bulge 1 returns empty=0 max x 1.7976931348623157e+308. Base bulge 1e300 on (0,0)-(2,0) returns empty=0 min (0,0) max (2,0). Base overflowing chord (1e308,0)-(-1e308,0) bulge 1 returns empty=0 min x -1e+308 max x 1e+308. After the fix each of those inputs returns empty=1. DBL_MAX and Inf have no oracle reference. EV:MEASURED evidence/gtc_b2_base-O0.txt:20 EV:MEASURED evidence/gtc_b2_base-O0.txt:21 EV:MEASURED evidence/gtc_b2_base-O0.txt:28 EV:MEASURED evidence/gtc_b2_fix-O0.txt:22 EV:MEASURED evidence/gtc_b2_fix-O0.txt:23 EV:MEASURED evidence/gtc_b2_fix-O0.txt:30 EV:SOURCE Tree-2.2
- Finite Straight and finite short-chord Degenerate keep the chord box, matching `tessellate_bulge` and `bulge_midpoint`. EV:MEASURED evidence/gtc_b2_base-O0.txt:22 EV:MEASURED evidence/gtc_b2_base-O0.txt:25 EV:MEASURED evidence/gtc_b2_fix-O0.txt:24 EV:MEASURED evidence/gtc_b2_fix-O0.txt:27 EV:SOURCE nscad/src/geometry/Geometry.cpp:755 EV:SOURCE nscad/src/geometry/Geometry.cpp:562

### Q4. New test requirements

- TEST_CASE(ArcSegmentBounds_InvalidAndOverflowReturnEmpty) EV:MEASURED evidence/gtc_b2_red.result.txt:9

### Q5. Edit specification

- **NO-OP:** The `arc_segment_bounds` overflow rewrite and header comment are specified under ACT-GEOMETRY-080.

## 5. ACT-GEOMETRY-082 - DEFECT (`nscad/src/geometry/Geometry.cpp:810-851`)

### Q2. Breakage and contract risk

- Undocumented contract: CHANGE for Item 7 (intersect_line_circle writes out_i1 on the overflow failure path). EV:SOURCE nscad/include/nscad/geometry.hpp:539-543 EV:SOURCE nscad/src/geometry/Geometry.cpp:843-848
- Base DBL_MAX endpoints against the unit circle return ok=0 count=0 i1=(nan,nan) i2=(8,8). After the fix the same call returns ok=0 count=0 and preserves i1=(7,7) and i2=(8,8). NaN and Inf have no oracle reference. EV:MEASURED evidence/gtc_b2_base-O0.txt:29 EV:MEASURED evidence/gtc_b2_fix-O0.txt:31 EV:SOURCE LES-GEOMETRY-009 EV:SOURCE Tree-2.2 EV:SOURCE Tree-3.1
- Base NaN p1, NaN center and +Inf p1 already preserve seeds (7,7) and (8,8) with ok=0 count=0. After the fix those rejects stay preserved. EV:MEASURED evidence/gtc_b2_base-O0.txt:30 EV:MEASURED evidence/gtc_b2_base-O0.txt:31 EV:MEASURED evidence/gtc_b2_base-O0.txt:32 EV:MEASURED evidence/gtc_b2_fix-O0.txt:32 EV:MEASURED evidence/gtc_b2_fix-O0.txt:33 EV:MEASURED evidence/gtc_b2_fix-O0.txt:34
- The unit line-circle pair stays two hits (-1,0) and (1,0). The envelope line at x=1e8 stays two hits. EV:MEASURED evidence/gtc_b2_base-O0.txt:33 EV:MEASURED evidence/gtc_b2_base-O0.txt:35 EV:MEASURED evidence/gtc_b2_fix-O0.txt:35 EV:MEASURED evidence/gtc_b2_fix-O0.txt:37
- Carry-over ACT-GEOMETRY-042 is the same local-temp preservation contract and closes with this rewrite. EV:SOURCE nscad/src/geometry/Geometry.cpp:835 EV:SOURCE nscad/src/geometry/Geometry.cpp:843 EV:MEASURED evidence/gtc_b2_base-O0.txt:29 EV:MEASURED evidence/gtc_b2_fix-O0.txt:31

### Q4. New test requirements

- TEST_CASE(IntersectLineCircle_PreserveOutputsAliasAndReach) EV:MEASURED evidence/gtc_b2_red.result.txt:10

### Q5. Edit specification

#### OP: REPLACE
- **FILE:** `nscad/src/geometry/Geometry.cpp`
- **LINES:** `810-851`
- **REPLACEMENT:**
```cpp
bool Geometry::intersect_line_circle(const Point2D& p1, const Point2D& p2,
                                     const Point2D& center, double radius,
                                     Point2D& out_i1, Point2D& out_i2,
                                     int& out_count) noexcept {
    out_count = 0;
    if (&out_i1 == &out_i2) {
        return false;
    }
    // non-finite input or overflow -> failure, never a NaN success
    if (!finite_pt(p1) || !finite_pt(p2) || !finite_pt(center)) return false;
    if (radius < 0.0 || !std::isfinite(radius)) return false;
    const Point2D d = p2 - p1;
    const double a = d.dot(d);
    if (a < policy::MIN_LEN_SQ) return false;

    // Decided by distances, so the answer no longer depends on the
    // length of p1-p2: the discriminant compared with GEOMETRIC_EPS scaled
    // with the squared length. h is the distance from center to the line.
    // A miss by at most GEOMETRIC_EPS touches; two hits closer than that
    // are one point (D7). Otherwise the hits, in the order of p1 to p2.
    const Point2D u = d * (1.0 / std::sqrt(a));
    const Point2D foot = p1 + u * (center - p1).dot(u);
    const double h = (center - foot).length();
    if (!detail::length_reaches(radius, h)) {
        return false;
    }
    const double w = h < radius ? std::sqrt((radius - h) * (radius + h)) : 0.0;
    if (2.0 * w <= policy::GEOMETRIC_EPS) {
        const Point2D hit = foot;
        if (!finite_pt(hit)) {
            return false;
        }
        out_i1 = hit;
        out_count = 1;
        return true;
    }
    const Point2D hit1 = foot - u * w;
    const Point2D hit2 = foot + u * w;
    if (!finite_pt(hit1) || !finite_pt(hit2)) {
        return false;
    }
    out_i1 = hit1;
    out_i2 = hit2;
    out_count = 2;
    return true;
}
```

#### OP: REPLACE
- **FILE:** `nscad/include/nscad/geometry.hpp`
- **LINES:** `539-543`
- **REPLACEMENT:**
```cpp
    /// Returns false (no result) for non-finite input or overflowing output.
    /// Failure leaves out_i1 and out_i2 unchanged and sets out_count to 0.
    /// On success writes the hit or hits.
    /// out_i1 and out_i2 must be distinct objects; an alias sets out_count to 0,
    /// returns false, and leaves the aliased object unchanged.
    [[nodiscard]] static bool intersect_line_circle(const Point2D& p1, const Point2D& p2,
                                                    const Point2D& center, double radius,
                                                    Point2D& out_i1, Point2D& out_i2,
                                                    int& out_count) noexcept;
```

## 6. ACT-GEOMETRY-084 - DEFECT (`nscad/src/geometry/Geometry.cpp:810-851`)

### Q2. Breakage and contract risk

- Undocumented contract: CHANGE for Item 9 (aliasing out_i1 with out_i2 silently loses the first hit). EV:SOURCE nscad/include/nscad/geometry.hpp:539-555 EV:SOURCE nscad/src/geometry/Geometry.cpp:843-844 EV:SOURCE nscad/src/geometry/Geometry.cpp:899-900 EV:SOURCE nscad/src/geometry/Geometry.cpp:931-932
- Base aliased unit line-circle returns ok=1 count=2 both=(1,0). Base aliased unit circle-circle returns ok=1 count=2 both=(0.5,-0.8660254037844386). Base aliased two-hit line-arc returns ok=1 count=2 both=(0.8660254037844386,-0.5). After the fix each aliased call returns ok=0 count=0 and leaves the seed (7,7) unchanged. EV:MEASURED evidence/gtc_b2_base-O0.txt:34 EV:MEASURED evidence/gtc_b2_base-O0.txt:43 EV:MEASURED evidence/gtc_b2_arc_base-O0.txt:14 EV:MEASURED evidence/gtc_b2_fix-O0.txt:36 EV:MEASURED evidence/gtc_b2_fix-O0.txt:45 EV:MEASURED evidence/gtc_b2_arc_fix-O0.txt:16
- Distinct out-parameters keep the two-hit success path: line-circle (-1,0)/(1,0), circle-circle (0.5,0.8660254037844386)/(0.5,-0.8660254037844386), line-arc (-0.8660254037844386,-0.5)/(0.8660254037844386,-0.5). Post-fix circle-circle left y 0.8660254037844386 matches the oracle at 0 ULP. EV:MEASURED evidence/gtc_b2_base-O0.txt:33 EV:MEASURED evidence/gtc_b2_base-O0.txt:42 EV:MEASURED evidence/gtc_b2_arc_base-O0.txt:13 EV:MEASURED evidence/gtc_b2_fix-O0.txt:35 EV:MEASURED evidence/gtc_b2_fix-O0.txt:44 EV:MEASURED evidence/gtc_b2_arc_fix-O0.txt:15 EV:MEASURED evidence/gtc_b2_ref_fix-O0.txt:16 EV:REFERENCE evidence/gtc_b2_oracle.ref.txt:25 EV:REFERENCE evidence/gtc_b2_oracle.ref.txt:27
- Circle-circle DBL_MAX radii already preserve seeds (7,7) and (8,8). Line-arc DBL_MAX and NaN already preserve seeds. Those preservation paths stay. EV:MEASURED evidence/gtc_b2_base-O0.txt:44 EV:MEASURED evidence/gtc_b2_arc_base-O0.txt:15 EV:MEASURED evidence/gtc_b2_arc_base-O0.txt:16 EV:MEASURED evidence/gtc_b2_fix-O0.txt:46 EV:MEASURED evidence/gtc_b2_arc_fix-O0.txt:17 EV:MEASURED evidence/gtc_b2_arc_fix-O0.txt:18

### Q4. New test requirements

- TEST_CASE(IntersectLineCircle_PreserveOutputsAliasAndReach) EV:MEASURED evidence/gtc_b2_red.result.txt:10
- TEST_CASE(IntersectCircleCircle_AliasRejected) EV:MEASURED evidence/gtc_b2_red.result.txt:11
- TEST_CASE(IntersectLineArc_AliasRejected) EV:MEASURED evidence/gtc_b2_red.result.txt:12

### Q5. Edit specification

#### OP: REPLACE
- **FILE:** `nscad/src/geometry/Geometry.cpp`
- **LINES:** `853-903`
- **REPLACEMENT:**
```cpp
bool Geometry::intersect_circle_circle(const Point2D& c1, double r1,
                                       const Point2D& c2, double r2,
                                       Point2D& out_i1, Point2D& out_i2,
                                       int& out_count) noexcept {
    out_count = 0;
    if (&out_i1 == &out_i2) {
        return false;
    }
    // non-finite input or overflow -> failure, never a NaN success
    if (!finite_pt(c1) || !finite_pt(c2)) return false;
    if (r1 < 0.0 || r2 < 0.0 || !std::isfinite(r1) || !std::isfinite(r2)) return false;
    const Point2D d = c2 - c1;
    const double dist = d.length();
    if (dist < policy::GEOMETRIC_EPS) {
        return false;
    }
    if (!detail::length_reaches(r1 + r2, dist)) {
        return false;
    }
    if (!detail::length_reaches(dist, std::abs(r1 - r2))) {
        return false;
    }

    const double a = (r1 * r1 - r2 * r2 + dist * dist) / (2.0 * dist);
    const double h2 = r1 * r1 - a * a;
    const Point2D p0 = c1 + d * (a / dist);
    // h is half the distance between the hits: one point when they
    // are within GEOMETRIC_EPS (D7). h2 is a squared length and was compared
    // with GEOMETRIC_EPS, so hits up to 2 mm apart were one point.
    const double h = std::sqrt(std::max(0.0, h2));

    if (2.0 * h <= policy::GEOMETRIC_EPS) {
        const Point2D hit = p0;
        // non-finite output -> failure, never a NaN success
        if (!finite_pt(hit)) {
            return false;
        }
        out_i1 = hit;
        out_count = 1;
        return true;
    }

    const Point2D n{-d.y / dist, d.x / dist};
    const Point2D hit1 = p0 + n * h;
    const Point2D hit2 = p0 - n * h;
    // non-finite output -> failure, never a NaN success
    if (!finite_pt(hit1) || !finite_pt(hit2)) {
        return false;
    }
    out_i1 = hit1;
    out_i2 = hit2;
    out_count = 2;
    return true;
}
```

#### OP: REPLACE
- **FILE:** `nscad/src/geometry/Geometry.cpp`
- **LINES:** `905-935`
- **REPLACEMENT:**
```cpp
bool Geometry::intersect_line_arc(const Point2D& p1, const Point2D& p2,
                                  const Point2D& center, double radius,
                                  double start_angle, double end_angle,
                                  Point2D& out_i1, Point2D& out_i2,
                                  int& out_count) noexcept {
    out_count = 0;
    if (&out_i1 == &out_i2) {
        return false;
    }
    Point2D c1, c2;
    int count = 0;
    if (!intersect_line_circle(p1, p2, center, radius, c1, c2, count)) {
        return false;
    }
    Point2D pts[2];
    int valid = 0;
    if (count >= 1) {
        const double a1 = math::atan2(c1.y - center.y, c1.x - center.x);
        if (is_angle_on_arc(a1, start_angle, end_angle)) {
            pts[valid++] = c1;
        }
    }
    if (count == 2) {
        const double a2 = math::atan2(c2.y - center.y, c2.x - center.x);
        if (is_angle_on_arc(a2, start_angle, end_angle)) {
            pts[valid++] = c2;
        }
    }
    if (valid == 0) return false;
    out_i1 = pts[0];
    if (valid >= 2) out_i2 = pts[1];
    out_count = valid;
    return true;
}
```

#### OP: REPLACE
- **FILE:** `nscad/include/nscad/geometry.hpp`
- **LINES:** `544-550`
- **REPLACEMENT:**
```cpp
    /// Returns false (no result) for non-finite input or overflowing output.
    /// Failure leaves out_i1 and out_i2 unchanged and sets out_count to 0.
    /// On success writes the hit or hits.
    /// out_i1 and out_i2 must be distinct objects; an alias sets out_count to 0,
    /// returns false, and leaves the aliased object unchanged.
    [[nodiscard]] static bool intersect_circle_circle(const Point2D& c1, double r1,
                                                      const Point2D& c2, double r2,
                                                      Point2D& out_i1, Point2D& out_i2,
                                                      int& out_count) noexcept;
```

#### OP: REPLACE
- **FILE:** `nscad/include/nscad/geometry.hpp`
- **LINES:** `551-555`
- **REPLACEMENT:**
```cpp
    /// Returns false (no result) for non-finite input or overflowing output.
    /// Failure leaves out_i1 and out_i2 unchanged and sets out_count to 0.
    /// On success writes the hit or hits that lie on the arc.
    /// out_i1 and out_i2 must be distinct objects; an alias sets out_count to 0,
    /// returns false, and leaves the aliased object unchanged.
    [[nodiscard]] static bool intersect_line_arc(const Point2D& p1, const Point2D& p2,
                                                 const Point2D& center, double radius,
                                                 double start_angle, double end_angle,
                                                 Point2D& out_i1, Point2D& out_i2,
                                                 int& out_count) noexcept;
```

## 7. ACT-GEOMETRY-085 - DEFECT (`nscad/src/geometry/Geometry.cpp:810-851`)

### Q2. Breakage and contract risk

- The three live reach tests are `Geometry.cpp:830`, `Geometry.cpp:866` and `Geometry.cpp:869`. `detail::length_reaches` is the shared predicate at `nscad/src/internal/tolerance.hpp:58-62`. EV:SOURCE nscad/src/geometry/Geometry.cpp:830 EV:SOURCE nscad/src/geometry/Geometry.cpp:866 EV:SOURCE nscad/src/geometry/Geometry.cpp:869 EV:SOURCE nscad/src/internal/tolerance.hpp:58-62 EV:SOURCE LES-POLICY-004 EV:SOURCE LES-POLICY-012 EV:SOURCE Tree-1.3
- Base line-circle miss of 0.5*GEOMETRIC_EPS and of GEOMETRIC_EPS is accepted with count 1; a miss of 2*GEOMETRIC_EPS is rejected. `length_reaches` returns 1, 1 and 0 on the same three pairs. After the rewrite those windows stay. EV:MEASURED evidence/gtc_b2_base-O0.txt:36 EV:MEASURED evidence/gtc_b2_base-O0.txt:37 EV:MEASURED evidence/gtc_b2_base-O0.txt:38 EV:MEASURED evidence/gtc_b2_base-O0.txt:39 EV:MEASURED evidence/gtc_b2_base-O0.txt:40 EV:MEASURED evidence/gtc_b2_base-O0.txt:41 EV:MEASURED evidence/gtc_b2_fix-O0.txt:38 EV:MEASURED evidence/gtc_b2_fix-O0.txt:39 EV:MEASURED evidence/gtc_b2_fix-O0.txt:40 EV:MEASURED evidence/gtc_b2_fix-O0.txt:41 EV:MEASURED evidence/gtc_b2_fix-O0.txt:42 EV:MEASURED evidence/gtc_b2_fix-O0.txt:43
- Base external circle-circle dist 2+0.5*eps and 2+eps are accepted; 2+2*eps is rejected. Base internal dist 4-0.5*eps and 4-eps are accepted; 4-2*eps is rejected. After the rewrite those windows stay. EV:MEASURED evidence/gtc_b2_base-O0.txt:45 EV:MEASURED evidence/gtc_b2_base-O0.txt:46 EV:MEASURED evidence/gtc_b2_base-O0.txt:47 EV:MEASURED evidence/gtc_b2_base-O0.txt:48 EV:MEASURED evidence/gtc_b2_base-O0.txt:49 EV:MEASURED evidence/gtc_b2_base-O0.txt:50 EV:MEASURED evidence/gtc_b2_fix-O0.txt:47 EV:MEASURED evidence/gtc_b2_fix-O0.txt:48 EV:MEASURED evidence/gtc_b2_fix-O0.txt:49 EV:MEASURED evidence/gtc_b2_fix-O0.txt:50 EV:MEASURED evidence/gtc_b2_fix-O0.txt:51 EV:MEASURED evidence/gtc_b2_fix-O0.txt:52
- Threshold straddle: y=1.0000005000000001 stays ok=1 count=1; y=1.0000500000000001 stays ok=0 count=0. EV:MEASURED evidence/gtc_b2_base-O0.txt:54 EV:MEASURED evidence/gtc_b2_base-O0.txt:55 EV:MEASURED evidence/gtc_b2_fix-O0.txt:56 EV:MEASURED evidence/gtc_b2_fix-O0.txt:57
- The same-class inline site `nscad/src/snap/SnapEngine.cpp:666` stays untouched in this batch and is recorded as the Included? = No residual. The helper definition remains `nscad/src/internal/tolerance.hpp:58-62`. EV:SOURCE nscad/src/snap/SnapEngine.cpp:666 EV:SOURCE nscad/src/internal/tolerance.hpp:58-62 EV:SOURCE nscad/src/geometry/Geometry.cpp:830

### Q4. New test requirements

- TEST_CASE(IntersectLineCircle_PreserveOutputsAliasAndReach) EV:MEASURED evidence/gtc_b2_red.result.txt:10
- TEST_CASE(IntersectCircleCircle_AliasRejected) EV:MEASURED evidence/gtc_b2_red.result.txt:11

### Q5. Edit specification

- **NO-OP:** The `detail::length_reaches` replacements are specified in the ACT-GEOMETRY-082 `intersect_line_circle` rewrite and the ACT-GEOMETRY-084 `intersect_circle_circle` rewrite.

## Proposed Backlog Additions

Next free proposed ACT ID: `PROPOSED:ACT-GEOMETRY-090`.

- `PROPOSED:ACT-GEOMETRY-090` (`DEFECT`) `nscad/src/snap/SnapEngine.cpp:666`: replace the inline reach `d <= entity.radius() + policy::GEOMETRIC_EPS` with `detail::length_reaches(entity.radius(), d)`. Residual of ACT-GEOMETRY-085; snap-engine owns the file.

## Residue grep

Superseded Round 1 wording is the sibling-edit label, the claim that this batch proposes no residual row, and the Q1 caller bullets that omitted the sibling call sites.

```
grep -En 'Sibling edits for ACT-GEOMETRY-084' plan-ga-tessellate-curves-2.md
grep -En 'No new backlog rows are proposed' plan-ga-tessellate-curves-2.md
grep -En 'also rewrite' plan-ga-tessellate-curves-2.md
```

## Plan History

`actions/plan-ga-tessellate-curves-2-history/` is an unchanged copy of the Phase 3 plan folder (plan versions, reviews, evidence); each review binds its plan by PLAN-SHA256.

- [plan-v1.md](plan-ga-tessellate-curves-2-history/plan-v1.md) sha256 `1d266c25e99c9b20c069cc2877995ebc7d8d740afc1b5a46971af95387f6f8a6`, review [plan-review-v1.md](plan-ga-tessellate-curves-2-history/plan-review-v1.md) (`REVISE`)
- [plan-v2.md](plan-ga-tessellate-curves-2-history/plan-v2.md) sha256 `3c184e91734dae19f648b5937c23eabc6800dbcd29e8d5d297f8491144508743`, review [plan-review-v2.md](plan-ga-tessellate-curves-2-history/plan-review-v2.md) (`PASS`)
- evidence: `plan-ga-tessellate-curves-2-history/evidence/` (81 file(s))
- prep: [plan-prep.md](plan-ga-tessellate-curves-2-history/plan-prep.md)
- prep: [plan-prep-frozen.md](plan-ga-tessellate-curves-2-history/plan-prep-frozen.md)
- q5-scan: [plan-prep-q5-v1.md](plan-ga-tessellate-curves-2-history/plan-prep-q5-v1.md)
- q5-scan: [plan-prep-q5-v2.md](plan-ga-tessellate-curves-2-history/plan-prep-q5-v2.md)
- verdicts: `plan-ga-tessellate-curves-2-history/verdicts-v1.json`, `plan-ga-tessellate-curves-2-history/verdicts-v2.json` (2 file(s))
- review-fixes: `plan-ga-tessellate-curves-2-history/review-fixes-v1.json` (1 file(s))
- dry-run: `plan-ga-tessellate-curves-2-history/dryrun/` (10 file(s))
