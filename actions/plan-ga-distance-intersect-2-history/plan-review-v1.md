VERDICT: REVISE
PLAN-FILE: plan-v1.md
PLAN-SHA256: be6d455c91147a4e0c0f0fe6ca6dc7b99f5ce82dac5906d385b31f09cb8734a3

# Independent review of plan-v1.md - unit ga-distance-intersect, batch 2, base commit 335f131

## 1. Static gate and structure

- `python3 scripts/evidence_check.py --kind plan --base-commit 335f131 /tmp/nscad-plan/ga-distance-intersect-2/plan-v1.md` prints `143 claim block(s)` and `Problems: 0`, exit 0. The static tag, red-row and Q5-overlay checks raise no finding. EV:SOURCE nscad/src/geometry/Geometry.cpp:95-185
- The plan has exactly one `- **Plan Status:**` line, at `plan-v1.md:10`, followed by `DRAFT`. EV:SOURCE nscad/include/nscad/geometry.hpp:461-470
- `## Files Permitted to Edit in Phase 4` (`plan-v1.md:34`) lists six backticked `nscad/...` paths that cover every file the Q5 edits touch, including `nscad/tests/tolerance/is_simple_distance.cpp`. EV:SOURCE nscad/tests/tolerance/is_simple_distance.cpp:1-9
- The four test files are registered at `nscad/CMakeLists.txt:465`, `:511`, `:546` and `:659`, and `-Wfloat-equal` is an error at `nscad/CMakeLists.txt:53`. EV:SOURCE nscad/CMakeLists.txt:465 EV:SOURCE nscad/CMakeLists.txt:53
- Phase 4 verification builds out of tree (`cmake -S nscad -B /tmp/nscad-phase4-ga-distance-intersect/build`) and ends with `test ! -d nscad/build`; it never targets `Unlimetless/nscad`. EV:SOURCE nscad/src/geometry/Geometry.cpp:95
- Every cited `nscad/src/geometry/Geometry.cpp` range matches the working tree: `intersect_lines` at `:95-118`, the parallel test at `:107`, the pre-check write at `:113`, `intersect_segments` at `:120-152`, the dimensionless window at `:141-142`, the pre-check write at `:144`, `segments_overlap` at `:154-185`, `policy::is_zero` at `:160-161`, `dist3`/`dist4` at `:172-174`, the slack at `:183`. EV:SOURCE nscad/src/geometry/Geometry.cpp:95-185
- The header ranges match: `intersect_lines` declaration `nscad/include/nscad/geometry.hpp:461-464`, `intersect_segments` `:465-468`, `segments_overlap` `:469-470`, `GEOMETRIC_TOLERANCE` at `:31`, `MAX_COORDINATE` at `:32`. EV:SOURCE nscad/include/nscad/geometry.hpp:31 EV:SOURCE nscad/include/nscad/geometry.hpp:461-470
- The constants match: `MAX_COORDINATE` at `nscad/include/nscad/policy.hpp:17`, `GEOMETRIC_EPS` at `:26`, `PARALLEL_REL_TOL` at `:33`, `is_zero` at `:126-127`. EV:SOURCE nscad/include/nscad/policy.hpp:17 EV:SOURCE nscad/include/nscad/policy.hpp:26 EV:SOURCE nscad/include/nscad/policy.hpp:33 EV:SOURCE nscad/include/nscad/policy.hpp:126
- `#include "internal/tolerance.hpp"` is the form already used at `nscad/src/edit/EditTrim.cpp:62` and `nscad/src/edit/EditFillet.cpp:23`, so the planned include at `plan-v1.md:150` compiles from `nscad/src/geometry/`. EV:SOURCE nscad/src/edit/EditTrim.cpp:62 EV:SOURCE nscad/src/edit/EditFillet.cpp:23

## 2. Independent commands run for this review

```text
python3 scripts/evidence_check.py --kind plan --base-commit 335f131 /tmp/nscad-plan/ga-distance-intersect-2/plan-v1.md
python3 scripts/run_red_test.py --overlay nscad/tests/input_gate/geometry_non_finite.cpp=/tmp/nscad-rev-gadi2/ov_geometry_non_finite.cpp --overlay nscad/tests/geometry/geometry_primitives.cpp=/tmp/nscad-rev-gadi2/ov_geometry_primitives.cpp --overlay nscad/tests/boolean/near_collinear_contract.cpp=/tmp/nscad-rev-gadi2/ov_near_collinear_contract.cpp --evidence-dir /tmp/nscad-plan/ga-distance-intersect-2/evidence --name zrev-v1-red --test IntersectLines_PreserveOutputOnFailure --test IntersectSegments_LengthScaledWindow --test SegmentsOverlap_NonFiniteReturnsFalse --test SegmentsOverlap_SwapSymmetric --test SegmentsOverlap_DmaxIntermediateRejected --test Boolean_NearCollinear_PerpDistanceMatchesSegmentsOverlap
python3 scripts/run_probe.py --driver /tmp/nscad-rev-gadi2/zrev_measure.cpp --evidence-dir /tmp/nscad-plan/ga-distance-intersect-2/evidence --name zrev-v1-measure
python3 scripts/run_probe.py --driver /tmp/nscad-rev-gadi2/zrev_ov2.cpp --evidence-dir /tmp/nscad-plan/ga-distance-intersect-2/evidence --name zrev-v1-ov2
python3 scripts/ref_oracle.py --spec /tmp/nscad-rev-gadi2/zrev_oracle.json --evidence-dir /tmp/nscad-plan/ga-distance-intersect-2/evidence --name zrev-v1-oracle
python3 scripts/query_index.py --impact intersect_lines
python3 scripts/query_index.py --impact intersect_segments
python3 scripts/query_index.py --callers segments_overlap
python3 scripts/query_index.py --callees intersect_lines
python3 scripts/query_index.py --symbol param_on_segment
python3 scripts/query_index.py --callers param_on_segment
python3 scripts/query_index.py --symbol finite_pt
python3 scripts/query_index.py --tests geometry
python3 scripts/plan_batches.py --unit ga-distance-intersect --start 2
```

The overlays were built by me from the plan's fenced `TEST_CASE` code on a copy of each current `nscad/tests/` file; no planner overlay or driver was copied. Both probes printed IDENTICAL output at `-O0` and `-O2`. The oracle exited 1 with `24 case(s); 18 WITHIN, 4 OUTSIDE, 8 MATCH, 3 MISMATCH`; the OUTSIDE and MISMATCH rows are the current window and swap defects the plan fixes.

## 3. Independent red re-run

| Test | my base -O0 | my base -O2 | planner row |
|---|---|---|---|
| IntersectLines_PreserveOutputOnFailure | RED | RED | RED (`evidence/gadi_b2_red.result.txt:11`) |
| IntersectSegments_LengthScaledWindow | RED | RED | RED (`evidence/gadi_b2_red.result.txt:12`) |
| SegmentsOverlap_NonFiniteReturnsFalse | RED | RED | RED (`evidence/gadi_b2_red.result.txt:13`) |
| SegmentsOverlap_SwapSymmetric | RED | RED | RED (`evidence/gadi_b2_red.result.txt:14`) |
| SegmentsOverlap_DmaxIntermediateRejected | RED | RED | RED (`evidence/gadi_b2_red.result.txt:15`) |
| Boolean_NearCollinear_PerpDistanceMatchesSegmentsOverlap | RED | RED | RED (`evidence/gadi_b2_red.result.txt:16`) |

- My run exited 0 and every named test is RED at both levels, so no test is GREEN, ABSENT, NOT_REACHED or COMPILE_ERROR on base and no owner-approval exception exists in this plan. EV:MEASURED evidence/zrev-v1-red.result.txt:11-16
- All six tests compile on the base API, so none of them needs a new-API exception. EV:MEASURED evidence/zrev-v1-red.result.txt:11-16
- None of the six test names exists in `nscad/tests/` today, and `nscad/tests/input_gate/geometry_non_finite.cpp` has no `segments_overlap` case. EV:SOURCE nscad/tests/input_gate/geometry_non_finite.cpp:14-49 EV:SOURCE nscad/tests/geometry/geometry_primitives.cpp:147-164

## 4. Independent re-measurement (all plan figures reproduced)

- `intersect_lines` on `{1e308,0},{1.7e308,1e308},{0,0},{0,0}` returns false and writes `(nan,nan)`; on `{1e308,0},{1e308,1},{0,0},{1,2}` it returns false and writes `(nan,inf)`; both leave the seed `(7,7)` overwritten. EV:MEASURED evidence/zrev-v1-measure-O0.txt:13-14 EV:MEASURED evidence/zrev-v1-measure-O2.txt:13-14
- NaN `p1.x` and a parallel pair already return false and preserve `(7,7)`; `intersect_segments` on the NaN-bypass inputs already preserves `(7,7)`; the diagonal crossing writes `(1,1)` and aliasing `out_intersection` with `p1` still writes `(1,1)`. EV:MEASURED evidence/zrev-v1-measure-O0.txt:15-19
- The `DBL_MAX` crossings return false and preserve `(7,7)` for both functions, and `(-1,0)-(DBL_MAX,0)` also preserves; the `MAX_COORDINATE` crossings return true at `(0,0)`. EV:MEASURED evidence/zrev-v1-measure-O0.txt:20-24
- The four long-edge misses return true on base and the parameter helper rejects them: `t=-4.9999999999999998e-07` on `1e6` (`on=0`), `t=1.0000005000000001` on `1e6` (`on=0`), `t=1.0000000025` on `2e8` (`on=0`), `t=-4.9999999999999998e-07` on `1e4` (`on=0`). EV:MEASURED evidence/zrev-v1-measure-O0.txt:25-34
- The `0.1 m` `0.5 um` miss returns false and preserves `(7,7)` while `param_on_segment(1.000005, 0.1)` is true; the `1 m` `0.5 um` miss returns true at `(0,0)` and `param_on_segment(-4.9999999999999998e-07, 1.0)` is true. EV:MEASURED evidence/zrev-v1-measure-O0.txt:29-36
- Unit crossing `(5,5)`, endpoint touch `(2,0)`, T-junction `(5,0)`, the three zero-length rejections and the `5e-7 m` short crossing at `x=2.4999999999999999e-07` all reproduce; `segments_overlap` of the short pair is false and of the collinear pair is true. EV:MEASURED evidence/zrev-v1-measure-O0.txt:37-46
- `param_on_segment(0.5, 0.0)` is true, so the zero-length reject must stay in front of the new window. EV:MEASURED evidence/zrev-v1-measure-O0.txt:47
- `segments_overlap` returns true on the finite overlap, false on NaN of `p1.x..p3.y`, true on NaN of `p4.x`/`p4.y`, false on `+Inf` of `p1.x`/`p2.x`, true on `+Inf` of `p3.x`/`p4.x`, false on `+Inf` of `p3.y`/`p4.y`; `-Inf` gives the same pattern and `-Inf`/`+Inf` on `p1.y`/`p2.y` are false. EV:MEASURED evidence/zrev-v1-measure-O0.txt:48-62 EV:MEASURED evidence/zrev-v1-ov2-O0.txt:21-30
- Swap asymmetry reproduces: the 100 m / 1 m pair is true forward and false reversed, the `1e6` m / 1 m pair is true forward and false reversed. EV:MEASURED evidence/zrev-v1-measure-O0.txt:63-66
- Endpoint touch is true, disjoint collinear is false, the 5 mm gap on 10 km is false, the 0.5 um gap is true, the envelope span is true, `ov_dmax_end` is true and the opposite `DBL_MAX` pair is false. EV:MEASURED evidence/zrev-v1-measure-O0.txt:67-73
- The 10 m near-collinear contract pair is true in both orders for the `below`, `exact` and `cross` clips and false in both orders for the one-ULP-above clip. EV:MEASURED evidence/zrev-v1-ov2-O0.txt:13-20
- Signed zero and a negative-coordinate overlap are true on base. EV:MEASURED evidence/zrev-v1-ov2-O0.txt:31-32
- My reference values equal the planner's field for field: `ref -0.5` and `ref 1000000.5` and `ref 100000000.5` and `ref -0.005` for the four misses, `ref 0.1000005` for the `0.1 m` miss, `ref 2.5e-07` for the short crossing, `dist4 ref 5e-08` forward and `ref 4.999999999999994e-06` reversed, `ref 0.04999999999999993` for the `1e6` reversed case, `t3 ref 5.562684646268003e-309` for `ov_dmax_end`, and `overlap ref false` for `ov_100_1_ab`, `ov_1e6_1_ab` and `ov_gap_half_um`. EV:REFERENCE evidence/zrev-v1-oracle.ref.txt:38 EV:REFERENCE evidence/zrev-v1-oracle.ref.txt:45 EV:REFERENCE evidence/zrev-v1-oracle.ref.txt:51 EV:REFERENCE evidence/zrev-v1-oracle.ref.txt:58 EV:REFERENCE evidence/zrev-v1-oracle.ref.txt:65 EV:REFERENCE evidence/zrev-v1-oracle.ref.txt:79 EV:REFERENCE evidence/zrev-v1-oracle.ref.txt:108 EV:REFERENCE evidence/zrev-v1-oracle.ref.txt:110 EV:REFERENCE evidence/zrev-v1-oracle.ref.txt:119 EV:REFERENCE evidence/zrev-v1-oracle.ref.txt:137 EV:REFERENCE evidence/zrev-v1-oracle.ref.txt:171 EV:REFERENCE evidence/zrev-v1-oracle.ref.txt:189 EV:REFERENCE evidence/zrev-v1-oracle.ref.txt:192
- The plan's post-fix clamp expectation `(0.1, 0)` for the `0.1 m` miss and `(0, 0)` for the `1 m` miss is what the specified `std::clamp` postcondition produces. EV:MEASURED evidence/zrev-v1-measure-O0.txt:76-77

## 5. Independent copy sweep

- `out_intersection =` has exactly two hits, `nscad/src/geometry/Geometry.cpp:113` and `:144`, both included. EV:SOURCE nscad/src/geometry/Geometry.cpp:113 EV:SOURCE nscad/src/geometry/Geometry.cpp:144
- `abs(det)` hits `nscad/src/geometry/Geometry.cpp:107` and `:133`, `nscad/src/edit/EditTrim.cpp:112`, `nscad/include/nscad/transform2d.hpp:132`, the comment `nscad/include/nscad/policy.hpp:36` and `nscad/tests/geometry/constraint_solver.cpp:97`. The EditTrim copy is deferred with `PROPOSED:ACT-GEOMETRY-040`; there is no shared helper for this form, so the deferral matches Tree-3.2. EV:SOURCE nscad/src/edit/EditTrim.cpp:112 EV:SOURCE Tree-3.2
- `is_zero(len` hits `nscad/src/geometry/Geometry.cpp:160` and `:272`, `nscad/src/geometry/Point.cpp:29`, `nscad/src/edit/Grip.cpp:410` and `nscad/src/dimension/Dimension.cpp:132`; every hit is listed in the item 5 table. EV:SOURCE nscad/src/geometry/Geometry.cpp:160 EV:SOURCE nscad/src/geometry/Geometry.cpp:272 EV:SOURCE nscad/src/geometry/Point.cpp:29 EV:SOURCE nscad/src/edit/Grip.cpp:410 EV:SOURCE nscad/src/dimension/Dimension.cpp:132
- `dist3`/`dist4` and `GEOMETRIC_TOLERANCE /` have no hit outside `nscad/src/geometry/Geometry.cpp:172-174` and `:183`. EV:SOURCE nscad/src/geometry/Geometry.cpp:172-174 EV:SOURCE nscad/src/geometry/Geometry.cpp:183
- `1.0 + policy::GEOMETRIC_EPS` has no hit anywhere in `nscad/`, so the dimensionless window has exactly one copy, the one the plan replaces at `nscad/src/geometry/Geometry.cpp:141-142`. EV:SOURCE nscad/src/geometry/Geometry.cpp:141-142
- `param_on_segment` has three callers, all in `nscad/src/edit/EditTrim.cpp` (`:119`, `:222`, `:458`), and is already length-scaled there. EV:SOURCE nscad/src/edit/EditTrim.cpp:119 EV:SOURCE nscad/src/edit/EditTrim.cpp:222 EV:SOURCE nscad/src/edit/EditTrim.cpp:458
- `segments_overlap` has no production caller; `python3 scripts/query_index.py --callers segments_overlap` prints `callers (0)` for both the definition and the header. EV:SOURCE nscad/src/geometry/Geometry.cpp:154 EV:SOURCE nscad/include/nscad/geometry.hpp:469

## 6. Required fixes before approval

1. `plan-v1.md:397` replaces `nscad/tests/tolerance/is_simple_distance.cpp:1-8`, but the file's header comment occupies lines 1-9. Line 9, `// test between adjacent edges.`, survives the replacement and is left as an orphan comment line after the new last line `// GEOMETRIC_EPS window through detail::param_on_segment.`. Replace `:1-9` instead of `:1-8`. EV:SOURCE nscad/tests/tolerance/is_simple_distance.cpp:9 EV:SOURCE nscad/tests/tolerance/is_simple_distance.cpp:3-8

2. `plan-v1.md:272` and `plan-v1.md:313` stop at the two direct tests of `intersect_segments`. `python3 scripts/query_index.py --impact intersect_segments` lists Transitive Tests (22), including `nscad/tests/geometry/hatch.cpp`, `nscad/tests/input_gate/hatch_loop_simplicity.cpp` and `nscad/tests/refint/hatch.cpp`. The only production caller, `rings_meet` at `nscad/src/hatch/HatchLoops.cpp:35`, decides `hatch_loops` at `nscad/src/hatch/HatchLoops.cpp:93`, so a changed `rings_meet` result changes a returned `KernelError`. The window change is bidirectional: it narrows on long edges (`param_on_segment(-4.9999999999999998e-07, 1e6)` is false while base returns true) and widens on short edges (`param_on_segment(1.000005, 0.1)` is true while base returns false). Add to the item 4 Q3 the inspection of those 22 files and the per-file statement that no assertion changes. EV:SOURCE nscad/src/hatch/HatchLoops.cpp:35-37 EV:SOURCE nscad/src/hatch/HatchLoops.cpp:93 EV:MEASURED evidence/zrev-v1-measure-O0.txt:25-30

3. `plan-v1.md:433` gives the new `IntersectSegments_LengthScaledWindow` case a cutter at `MAX_COORDINATE + 0.5`, while the header text the same plan writes at `plan-v1.md:388` states `Precondition: finite coordinates inside [-MAX_COORDINATE, MAX_COORDINATE]`. The new test would pin behavior for an input the plan declares out of contract. State in the `intersect_segments` header that the precondition covers the endpoints of the two segments and that a cutter outside the envelope still returns false without writing `out_intersection`. EV:SOURCE nscad/include/nscad/policy.hpp:17 EV:MEASURED evidence/zrev-v1-measure-O0.txt:31-32

4. `plan-v1.md:81` cites one `Geometry::intersect_lines` call site in `compute_corners`, `nscad/src/polygon/PolygonOffset.cpp:301`. There is a second call in the same function at `nscad/src/polygon/PolygonOffset.cpp:348`, seeded `own{0.0, 0.0}` and read only under `own_ok`, so the new no-write-on-failure contract reaches it. Add that call site to the item 2 impact map. EV:SOURCE nscad/src/polygon/PolygonOffset.cpp:301 EV:SOURCE nscad/src/polygon/PolygonOffset.cpp:348

5. `plan-v1.md:272` says `rings_meet` "also accepts a pair when either endpoint-to-segment distance is `<= GEOMETRIC_EPS`". The fallback at `nscad/src/hatch/HatchLoops.cpp:36-37` tests only `distance_to_segment(p1, q1, q2)` and `distance_to_segment(q1, p1, p2)`, that is the start endpoint of each edge pair, not either endpoint. Correct the sentence, because the item 4 Q2 hatch argument rests on it. EV:SOURCE nscad/src/hatch/HatchLoops.cpp:36-37 EV:MEASURED evidence/zrev-v1-measure-O0.txt:75

6. `plan-v1.md:72` states that `ACT-GEOMETRY-031` is `FIXED (335f131)` and is not reopened. The backlog row for `ACT-GEOMETRY-031` requires direct tests for `intersect_lines` output preservation, the `intersect_segments` length-scaled window on `0.1 m`, `1e6 m` and `1e8 m` segments, `segments_overlap` on NaN and Inf inputs and `segments_overlap` swap symmetry, and none of those tests exists in `nscad/tests/` today. State that the new tests of items 2, 4, 6, 7 and 8 close the remaining part of that TEST_GAP instead of asserting that it is closed. EV:SOURCE nscad/tests/input_gate/geometry_non_finite.cpp:14-49 EV:MEASURED evidence/zrev-v1-red.result.txt:11-16

## 7. Checks that passed

- No missed production caller at function level: `--impact intersect_lines` lists the same four callers and blast radius 16, `--impact intersect_segments` lists `rings_meet` and blast radius 7, `--callees intersect_lines` lists the same six callees. EV:SOURCE nscad/src/snap/SnapEngine.cpp:452 EV:SOURCE nscad/src/edit/EditFillet.cpp:37 EV:SOURCE nscad/src/edit/EditOffset.cpp:147 EV:SOURCE nscad/src/polygon/PolygonOffset.cpp:301
- `--tests geometry` reports 111 direct and 201 transitive module tests, and `plan_batches.py --unit ga-distance-intersect --start 2` prints the seven ACT ids and `Remaining APPROVED: 7`, as the plan states. EV:SOURCE nscad/tests/geometry/geometry_primitives.cpp:76
- The existing `intersect_lines` caller in `nscad/tests/geometry/offset_rings.cpp:105` reads its out parameter only after a true return, so the new no-write contract does not change it. EV:SOURCE nscad/tests/geometry/offset_rings.cpp:105-108
- The rewritten `Boolean_NearCollinear_PerpDistanceMatchesSegmentsOverlap` compiles on base under the kernel flags and is RED at both levels, and the two added swap assertions are the red driver; the `CONTRACT_TEST` macro at `nscad/tests/boolean/near_collinear_contract.cpp:418` stays in use by the other four cases. EV:SOURCE nscad/tests/boolean/near_collinear_contract.cpp:418 EV:MEASURED evidence/zrev-v1-red.result.txt:16
- The deferral of `nscad/src/polygon/PolygonValidate.cpp:36-37` with `PROPOSED:ACT-GEOMETRY-041` is correct: the comment there reads "Unlike Geometry::intersect_segments, the tolerance does not scale with the edge length", which becomes stale after this batch, and the file belongs to a future unaudited unit with no shared helper to fix it through. EV:SOURCE nscad/src/polygon/PolygonValidate.cpp:36-37 EV:SOURCE Tree-3.2
- No new helper is proposed where an existing one fits: `detail::param_on_segment` at `nscad/src/internal/tolerance.hpp:33` and `finite_pt` at `nscad/src/geometry/Geometry.cpp:19` are both reused. EV:SOURCE nscad/src/internal/tolerance.hpp:33 EV:SOURCE nscad/src/geometry/Geometry.cpp:19
