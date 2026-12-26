VERDICT: REVISE
PLAN-FILE: plan-v1.md
PLAN-SHA256: 8fc3891aac3ebcd1c760bebf878aa03c756fb8bd511e2de9a68b31f5a1a558a6

## Independent post-fix check on the Q5 tree

- Reviewer probe `zrev-v1-gba` (driver sha256 310b77aad033b8518bbc5612c28aaabf360fee616bf46d27e176dd9e7ba17b2b, distinct from every planner driver) calls the patched `Geometry::bulge_midpoint` and `Geometry::bulge_segment_length` of the Q5-applied kernel; the -O0 and -O2 bodies are identical. EV:MEASURED evidence/zrev-v1-gba-O0.txt:15-16 EV:MEASURED evidence/zrev-v1-gba-O2.txt:15-16
- Every invalid input named by the plan returns a quiet-NaN point and a quiet-NaN length: NaN, +Inf and -Inf bulge, NaN and Inf coordinates, the overflowing chord, the DBL_MAX endpoint and both Arc overflow drives. EV:MEASURED evidence/zrev-v1-gba-O0.txt:15-36 EV:MEASURED evidence/zrev-v1-gba-O2.txt:15-36
- Every finite value pinned by the plan and by the Q5 tests is reproduced: Straight midpoint (1, 0) and length 2; the 1e-13 diagonal midpoint (1, 2) and length 4.4721359549995796; the short-chord Degenerate midpoint 4.9999999999999998e-07 and length 9.9999999999999995e-07; the semicircle midpoint (1, -1) and length 3.1415926535897931; bulge 0.5 midpoint (1, -0.5) and length 2.3182380450040303; the envelope semicircle midpoint (0, -100000000) and length 314159265.35897928. EV:MEASURED evidence/zrev-v1-gba-O0.txt:37-50 EV:MEASURED evidence/zrev-v1-gba-O2.txt:37-50
- The pins of the rewritten `BulgeArc_NoArcCases` and of the new `Bulge_IsArcBulgeMatchesKind` hold: `bulge_segment_area` 0 on the Straight segment, `arc.radius` still 7 after the NaN and 1e300 `bulge_arc` failures, and the `bulge_kind` and `is_arc_bulge` values at bulge 0, 1e-6, 1 and 2e-6, on the short chord, on the overflowing chord and on the NaN bulge. EV:MEASURED evidence/zrev-v1-gba-O0.txt:51-64 EV:MEASURED evidence/zrev-v1-gba-O2.txt:51-64
- The 1e-6 sagitta threshold is measured on both sides: sagitta 5e-7 and 1e-6 stay Straight with midpoint (1, 0) and length 2, sagitta 2e-6 and 1e-4 are Arc. EV:MEASURED evidence/zrev-v1-gba-O0.txt:65-76 EV:MEASURED evidence/zrev-v1-gba-O2.txt:65-76
- The DBL_MAX-scale Arc drive (0, 0) to (1.3e154, 0) with bulge 1.34e154 is classified Arc, fails `bulge_arc` and returns quiet NaN from both changed functions. EV:MEASURED evidence/zrev-v1-gba-O0.txt:80-85 EV:MEASURED evidence/zrev-v1-gba-O2.txt:80-85

## Semantic checks that hold

- Q1 `grip_points`: the midpoint grip is pushed unconditionally, so a quiet-NaN midpoint is published and not dropped; the remaining in-memory publish is OPEN ACT-GEOMETRY-068. EV:SOURCE nscad/src/edit/Grip.cpp:48
- Q1 `snap`: the midpoint candidate is fed to `test_candidate_point`, whose `dist > tolerance` guard is false for a NaN distance, so the NaN candidate is not dropped. EV:SOURCE nscad/src/snap/SnapEngine.cpp:296 EV:SOURCE nscad/src/snap/SnapEngine.cpp:35-46
- Q1 `stretch_grip`: the call works on the stored entity, and a stored polyline cannot carry a NaN bulge. EV:SOURCE nscad/src/edit/Grip.cpp:350 EV:SOURCE nscad/tests/geometry/bulge.cpp:293-301
- The sampled `verdicts-v1.json` reasons are technically true at their cited lines: the quiet-NaN returns of `closest_point_on_segment`, `distance_to_segment`, `signed_area`, `angle`, `normalize_angle` and `extend_segment`. EV:SOURCE nscad/src/geometry/Geometry.cpp:101-104 EV:SOURCE nscad/src/geometry/Geometry.cpp:125-127 EV:SOURCE nscad/src/geometry/Geometry.cpp:276-279 EV:SOURCE nscad/src/geometry/Geometry.cpp:298-300 EV:SOURCE nscad/src/geometry/Geometry.cpp:305-307 EV:SOURCE nscad/src/geometry/Geometry.cpp:428-432
- The Q5 test edits compile under the kernel flags: `bulge.cpp` already includes `<cmath>` and `<limits>`, and `bulge_arc_math.cpp` has `<cmath>` and the `<initializer_list>` anchor of the new `<limits>` insert, with `near_pt` and `PI` in scope. EV:SOURCE nscad/tests/geometry/bulge.cpp:9-12 EV:SOURCE nscad/tests/geometry/bulge_arc_math.cpp:19-22 EV:SOURCE nscad/tests/geometry/bulge_arc_math.cpp:84-86 EV:SOURCE nscad/include/nscad/geometry.hpp:33
- Copy sweep: `is_arc_bulge` has no call in `nscad/tests`, so the ACT-GEOMETRY-074 coverage gap is real, and `bulge_midpoint` / `bulge_segment_length` have no caller outside the two declared production files and the two declared test files. EV:SOURCE nscad/src/geometry/Geometry.cpp:491-492 EV:SOURCE nscad/include/nscad/geometry.hpp:562-563

## Fixes

F1 (contract, `q5_edit`): the Q5 `bulge_midpoint` body has a fourth quiet-NaN branch that neither the new contract comment nor the Q2 text names, and on that branch the two changed siblings disagree.

- Measured on the Q5 tree: `bulge_kind({1.5e308, 0}, {1.5e308, 0}, 0.0)` is Straight, `bulge_midpoint` returns `x=nan y=nan`, and `bulge_segment_length` returns the finite chord `0`. EV:MEASURED evidence/zrev-v1-gba-O0.txt:77-79 EV:MEASURED evidence/zrev-v1-gba-O2.txt:77-79
- The branch is the `!finite_pt(mid)` test of the Q5 body; the base body returns `(p1 + p2) * 0.5` with no finiteness test. EV:SOURCE nscad/src/geometry/Geometry.cpp:548-554
- The new comment names only a non-finite point or bulge, an overflowing chord and an Arc whose formula overflows, and it states that a finite Straight segment keeps the chord midpoint. EV:SOURCE nscad/include/nscad/geometry.hpp:569-571
- Sibling methods must agree on every valid and boundary input. EV:SOURCE Tree-3.1
- Required: extend the new `bulge_midpoint` contract comment so that a finite Straight or short-chord Degenerate segment whose `(p1 + p2) * 0.5` overflows is named as a quiet-NaN case. Do not drop the branch: the base body has no finiteness test on the chord midpoint.

F2 (test, `q4_test`): no new or rewritten test drives that branch, so the contract comment and the sibling behaviour stay unpinned.

- The new drives cover the NaN and Inf bulge, the NaN and Inf coordinates, the overflowing chord, the DBL_MAX endpoint and the Arc overflow, and none of them uses a finite Straight segment whose endpoint sum overflows. EV:MEASURED evidence/zrev-v1-gba-O0.txt:15-36 EV:MEASURED evidence/zrev-v1-gba-O0.txt:77-79
- Required: add a drive to `BulgeMidpointLength_InvalidInputsReturnNaN` that pins the quiet-NaN midpoint of a finite Straight segment whose endpoint sum overflows beside the finite chord length of `bulge_segment_length` on the same input.

F3 (plan text, `plan_text`): the ACT-GEOMETRY-060 Q2 breakage list does not record this behaviour change, so the plan's own contract-risk section is incomplete.

- The Q2 list covers the NaN and Inf bulge, the NaN and Inf coordinates, the overflowing chord, the DBL_MAX endpoint and the Arc overflow only. EV:SOURCE nscad/src/geometry/Geometry.cpp:548-554
- Required: record the finite-Straight endpoint-sum overflow path in the ACT-GEOMETRY-060 Q2 text, with the reviewer post-fix measurement.

## Owner-approval exceptions

- None listed in `### Q4.`; every new or rewritten test is a `TEST_CASE` or `REWRITE-TEST` name with a red-run row.

## Additional Sweep Commands

ROUND1-SWEEP: `grep -En 'is_arc_bulge' nscad/src nscad/include nscad/tests`
