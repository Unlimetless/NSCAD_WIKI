VERDICT: REVISE
PLAN-FILE: plan-v2.md
PLAN-SHA256: 98eaa91443db9d2d6446eeae215cc8d50fce620552cdefe27394dc1e683c2b60

## Independent post-fix check on the Q5 tree

- Reviewer probe `zrev-v2-gba` (driver sha256 957ba00fb8dd45fb19e92a6a8f66e3076a4fc325221f5819938b8ca10dd2fa6f, distinct from every planner driver and from `zrev-v1-gba`) calls the patched `Geometry::bulge_midpoint` and `Geometry::bulge_segment_length` of the Q5-applied kernel; the -O0 and -O2 bodies are identical. EV:MEASURED evidence/zrev-v2-gba-O0.txt:15-18 EV:MEASURED evidence/zrev-v2-gba-O2.txt:15-18
- Every invalid input named by the plan returns a quiet-NaN point and a quiet-NaN length: NaN, +Inf and -Inf bulge, NaN and Inf coordinates, the overflowing chord, the DBL_MAX bulge, the DBL_MAX endpoint and the Arc overflow. EV:MEASURED evidence/zrev-v2-gba-O0.txt:19-45 EV:MEASURED evidence/zrev-v2-gba-O2.txt:19-45
- The DBL_MAX and overflow coverage of the two changed non-oracle functions is printed with the actual returned values. EV:MEASURED evidence/zrev-v2-gba-O0.txt:40-45 EV:MEASURED evidence/zrev-v2-gba-O2.txt:40-45
- The finite values pinned by the plan hold: Straight midpoint (1, 0) and length 2; short-chord Degenerate midpoint 4.9999999999999998e-07 and length 9.9999999999999995e-07; semicircle midpoint (1, -1) and length 3.1415926535897931; bulge 0.5 midpoint (1, -0.5) and length 2.3182380450040303. EV:MEASURED evidence/zrev-v2-gba-O0.txt:46-54 EV:MEASURED evidence/zrev-v2-gba-O0.txt:112-114 EV:MEASURED evidence/zrev-v2-gba-O2.txt:46-54
- The CAD envelope is printed as actual numeric values: envelope semicircle midpoint (0, -100000000) and length 314159265.35897928. EV:MEASURED evidence/zrev-v2-gba-O0.txt:55-57 EV:MEASURED evidence/zrev-v2-gba-O2.txt:55-57
- The endpoint-sum overflow branch of the Q5 body is measured on both documented segment classes: the finite Straight drive returns a quiet-NaN midpoint with length 0, and the finite short-chord Degenerate drive returns a quiet-NaN midpoint with length 4.9999999999999998e-07. EV:MEASURED evidence/zrev-v2-gba-O0.txt:58-63 EV:MEASURED evidence/zrev-v2-gba-O2.txt:58-63
- The 1e-6 sagitta threshold is measured on both sides: sagitta 5e-7 and 1e-6 stay Straight with midpoint (1, 0) and length 2, sagitta 2e-6 and 1e-4 are Arc. EV:MEASURED evidence/zrev-v2-gba-O0.txt:100-111 EV:MEASURED evidence/zrev-v2-gba-O2.txt:100-111
- The independent reference run on the same post-fix probe lines reports 6 cases, 8 WITHIN, 0 OUTSIDE, 0 MISMATCH. EV:REFERENCE evidence/zrev-v2-gba.ref.txt:49
- `bulge_midpoint` and `bulge_segment_length` are not operations of `scripts/ref_oracle.py --list-ops`, so no changed oracle op exists and the oracle coverage gate does not bind; the reference run above is supporting evidence only. EV:REFERENCE evidence/zrev-v2-gba.ref.txt:7-8
- Reviewer probe `zrev-v2-residue-b` (driver sha256 be368569aebdbe543105c610f2ecb3947e8cf2de6602e12bbb10e7b367292091, distinct from every planner driver and from `zrev-v1-gba` and `zrev-v2-gba`) re-runs the seven declared Residue grep patterns of plan-v2.md against plan-v2.md and repeats the changed-function coverage drives on the Q5 tree; it was produced by `python3 scripts/run_probe.py --driver /tmp/nscad-scratch/ga-bulge-arc-1-rev/zrev_v2_residue_b.cpp --plan /tmp/nscad-plan/ga-bulge-arc-1/plan-v2.md --evidence-dir /tmp/nscad-plan/ga-bulge-arc-1/evidence --name zrev-v2-residue-b`, and the -O0 and -O2 bodies are identical. EV:MEASURED evidence/zrev-v2-residue-b-O0.txt:15-40 EV:MEASURED evidence/zrev-v2-residue-b-O2.txt:15-40
- The repeated coverage drives agree with `zrev-v2-gba`: quiet NaN on NaN, +Inf and -Inf bulge, NaN and Inf coordinates, the overflowing chord, the Arc overflow, the DBL_MAX bulge and the DBL_MAX endpoint; envelope semicircle midpoint (0, -100000000) and length 314159265.35897928; the endpoint-sum overflow branches return a quiet-NaN midpoint with length 0 on the Straight drive and 4.9999999999999998e-07 on the short-chord Degenerate drive. EV:MEASURED evidence/zrev-v2-residue-b-O0.txt:18-29 EV:MEASURED evidence/zrev-v2-residue-b-O2.txt:18-29

## Bit-exact pin proof for the Q5 test edits

- `REWRITE-TEST: BulgeArc_NoArcCases`: the five `bulge_arc` calls all return false, `arc.radius` stays exactly 7 after them, `bulge_segment_area` on the Straight segment is exactly 0, and the 1e-13 diagonal midpoint is exactly (1, 2). EV:MEASURED evidence/zrev-v2-gba-O0.txt:15-18 EV:MEASURED evidence/zrev-v2-gba-O2.txt:15-18
- `TEST_CASE(BulgeMidpointLength_InvalidInputsReturnNaN)`: every `ASSERT_NEAR` expected pin of the Q5 block is reproduced on the Q5 tree. Length 2.0 with tol 0.0 is measured 2 (0 ULP); length 1e-6 with tol 0.0 is measured 9.9999999999999995e-07, the double nearest the literal (0 ULP); length PI with tol 1e-15 is measured 3.1415926535897931 (abs 0); length PI * 1e8 with tol 1e-6 is measured 314159265.35897928 (abs 3.90829e-8, inside tol); length 0.0 with tol 0.0 on the endpoint-sum overflow drive is measured 0 (0 ULP). EV:MEASURED evidence/zrev-v2-gba-O0.txt:46-63 EV:MEASURED evidence/zrev-v2-gba-O2.txt:46-63 EV:REFERENCE evidence/zrev-v2-gba.ref.txt:35 EV:REFERENCE evidence/zrev-v2-gba.ref.txt:42 EV:REFERENCE evidence/zrev-v2-gba.ref.txt:45 EV:REFERENCE evidence/zrev-v2-gba.ref.txt:48
- `TEST_CASE(Bulge_IsArcBulgeMatchesKind)`: every `is_arc_bulge` and `bulge_kind` drive of the Q5 block is reproduced, including the 1e-6 threshold and one step beside it, the short chord, the overflowing chord and the NaN and Inf inputs. EV:MEASURED evidence/zrev-v2-gba-O0.txt:64-99 EV:MEASURED evidence/zrev-v2-gba-O2.txt:64-99
- The Q5 test edits contain no 8-16 hex-digit pin, so no hex pin proof is required. EV:MEASURED evidence/zrev-v2-gba-O0.txt:15-114

## Round 1 fixes

- F1 closed: the new `bulge_midpoint` contract comment names a finite Straight or short-chord Degenerate segment whose (p1 + p2) * 0.5 overflows as a quiet-NaN case, and the `!finite_pt(mid)` branch is kept in the Q5 body. EV:SOURCE nscad/include/nscad/geometry.hpp:569-571 EV:MEASURED evidence/zrev-v2-gba-O0.txt:58-63
- F2 closed: `BulgeMidpointLength_InvalidInputsReturnNaN` now drives the finite Straight endpoint-sum overflow beside the finite chord length of `bulge_segment_length`. EV:MEASURED evidence/zrev-v2-gba-O0.txt:58-60
- F3 closed: the ACT-GEOMETRY-060 Q2 list records the finite endpoint-sum overflow path with the reviewer post-fix measurement. EV:MEASURED evidence/zrev-v2-gba-O0.txt:58-63 EV:SOURCE nscad/src/geometry/Geometry.cpp:548-554
- The `verdicts-v2.json` reasons sampled for technical truth hold at their cited lines: the `is_arc_bulge` declaration, definition and `tessellate_polyline` call, and the quiet-NaN returns of the geometry primitives. EV:SOURCE nscad/include/nscad/geometry.hpp:563 EV:SOURCE nscad/src/geometry/Geometry.cpp:491-492 EV:SOURCE nscad/src/geometry/Geometry.cpp:611
- The Q1 caller outcomes hold: `grip_points` pushes the midpoint grip unconditionally and `test_candidate_point` keeps a NaN candidate because `dist > tolerance` is false for a NaN distance; `bulge_segment_length` has no production caller. EV:SOURCE nscad/src/edit/Grip.cpp:48 EV:SOURCE nscad/src/snap/SnapEngine.cpp:296 EV:SOURCE nscad/src/snap/SnapEngine.cpp:35-46

## Fixes

F1 (plan text, Scope): the ACT-GEOMETRY-061 Scope row is now technically false and contradicts itself.

- The row at plan-v2.md:25 still says "Return quiet NaN from `bulge_segment_length` on the same invalid inputs", and the ACT-GEOMETRY-060 row it refers to was extended in this revision with a fifth class: a finite Straight or short-chord Degenerate segment whose (p1 + p2) * 0.5 overflows. EV:SOURCE nscad/src/geometry/Geometry.cpp:556-562
- On the Q5 tree that fifth class returns a finite chord length from `bulge_segment_length`, not quiet NaN: the Straight drive measures 0 and the Degenerate drive measures 4.9999999999999998e-07. EV:MEASURED evidence/zrev-v2-gba-O0.txt:58-63 EV:MEASURED evidence/zrev-v2-gba-O2.txt:58-63
- The second clause of the same cell ("keep the finite chord length on Straight and short-chord Degenerate") states the opposite of the first clause for that class, and the plan's own ACT-GEOMETRY-061 Q2 text says the Straight length stays 0. EV:MEASURED evidence/zrev-v2-gba-O0.txt:58-60
- Required: rewrite the ACT-GEOMETRY-061 Scope row so that it names the four invalid-input classes on which `bulge_segment_length` returns quiet NaN (NaN, Inf, overflowing chord, Arc overflow) and states that the endpoint-sum overflow class keeps the finite chord length.

F2 (residue): the Residue grep block asserts a result that the declared command does not produce.

- The block at plan-v2.md:397-398 declares `grep -En 'plan-v[1]\.md' /tmp/nscad-plan/ga-bulge-arc-1/plan-v2.md` with "0 stale hits". EV:MEASURED evidence/zrev-v2-residue-b-O0.txt:33-40 EV:MEASURED evidence/zrev-v2-residue-b-O2.txt:33-40
- Running that exact command on plan-v2.md returns one hit, at plan-v2.md:388, the prose line "Changed or removed from `plan-v1.md`:". The other six declared residue commands return no hit, as claimed. EV:MEASURED evidence/zrev-v2-residue-b-O0.txt:35-40 EV:MEASURED evidence/zrev-v2-residue-b-O2.txt:35-40
- Required: either reword plan-v2.md:388 so that the declared regex genuinely returns 0 hits, or narrow the declared regex to command and citation lines and state the true hit count. EV:MEASURED evidence/zrev-v2-residue-b-O0.txt:35-36 EV:MEASURED evidence/zrev-v2-residue-b-O2.txt:35-36

F3 (test): the short-chord Degenerate half of the endpoint-sum overflow contract is documented but unpinned.

- The new `bulge_midpoint` contract comment names two classes for the quiet-NaN overflow branch, a finite Straight and a finite short-chord Degenerate segment, and the ACT-GEOMETRY-060 Q2 text gives the post-fix midpoint and length of the Degenerate drive. EV:SOURCE nscad/include/nscad/geometry.hpp:569-571
- The Q5 test block at plan-v2.md:307-312 drives only the Straight class (bulge 0.0 on two equal 1.5e308 points); no test drives a finite short-chord Degenerate segment whose (p1 + p2) * 0.5 overflows. EV:MEASURED evidence/zrev-v2-gba-O0.txt:61-63
- The behaviour itself is correct on the Q5 tree, so this is a coverage gap on a documented behaviour change, not a code defect. EV:MEASURED evidence/zrev-v2-gba-O0.txt:58-63
- The reviewer post-fix probe confirms that the suggested Degenerate drive behaves as the plan documents: (1.5e308, 0) to (1.5e308, 5e-7) with bulge 5 is Degenerate and returns a quiet-NaN midpoint with length 4.9999999999999998e-07. EV:MEASURED evidence/zrev-v2-residue-b-O0.txt:29 EV:MEASURED evidence/zrev-v2-residue-b-O2.txt:29
- Required: add a drive to `BulgeMidpointLength_InvalidInputsReturnNaN` that pins the quiet-NaN midpoint of a finite short-chord Degenerate segment whose (p1 + p2) * 0.5 overflows beside the finite chord length of `bulge_segment_length` on the same input, with its own base-commit RED row.

## Owner-approval exceptions

- None listed in `### Q4.`; every new or rewritten test is a `TEST_CASE` or `REWRITE-TEST` name with a base-commit red-run row.

## Additional Sweep Commands

- None declared in this round; the sweep scope stays frozen to plan-prep-frozen.md.
