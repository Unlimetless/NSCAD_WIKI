VERDICT: REVISE
PLAN-FILE: plan-v1.md
PLAN-SHA256: 1d266c25e99c9b20c069cc2877995ebc7d8d740afc1b5a46971af95387f6f8a6

## Independent post-fix verification (Q5 tree)

Reviewer probes were built with `scripts/run_probe.py --plan plan-v1.md` against the Q5-applied kernel (`q5_sha256: 2efeae947a5593c4d6aeea134b1efd9462bc5c662e1f36663e89ce8f5f978b05`, commit `1627967`). The `-O0` and `-O2` bodies are identical in all four evidence sets.

- `TEST_CASE(ArcSegmentBounds_InvalidAndOverflowReturnEmpty)`: the NaN, +Inf and -Inf bulge, the +Inf p1, the -Inf p2, the DBL_MAX p2, the 1e300 bulge and the overflowing chord all return empty=1 on the patched kernel; the finite Straight box stays min (0,0) max (2,0), the short-chord Degenerate box keeps max x 9.9999999999999995e-07 and the unit semicircle box stays min (0,-1) max (2,0), so every `ASSERT_NEAR(..., 0.0)` pin of the new test holds bit for bit. EV:MEASURED evidence/zrev-v1-box-O0.txt:15-30 EV:MEASURED evidence/zrev-v1-box-O2.txt:15-30
- `TEST_CASE(IntersectLineCircle_PreserveOutputsAliasAndReach)`: the DBL_MAX overflow, the NaN p1 and the Inf center drives return ok=0 count=0 with the seeds (7,7) and (8,8) intact, the aliased drive returns ok=0 count=0 with both=(7,7), the distinct unit pair returns exactly (-1,0) and (1,0), and the reach window stays accepted with count 1 at 0.5*eps and at eps and rejected at 2*eps. EV:MEASURED evidence/zrev-v1-ilc-O0.txt:15-28 EV:MEASURED evidence/zrev-v1-ilc-O2.txt:15-28
- `TEST_CASE(IntersectCircleCircle_AliasRejected)`: the aliased drive returns ok=0 count=0 with both=(7,7), the distinct pair returns (0.5, 0.8660254037844386) and (0.5, -0.8660254037844386), and the external and internal windows stay accepted at 0.5*eps and at eps and rejected at 2*eps. EV:MEASURED evidence/zrev-v1-icc-O0.txt:15-29 EV:MEASURED evidence/zrev-v1-icc-O2.txt:15-29
- `TEST_CASE(IntersectLineArc_AliasRejected)`: the aliased drive returns ok=0 count=0 with both=(7,7) and the distinct drive returns the two hits (-0.8660254037844386,-0.5) and (0.8660254037844386,-0.5). EV:MEASURED evidence/zrev-v1-ila-O0.txt:15-20 EV:MEASURED evidence/zrev-v1-ila-O2.txt:15-20
- Oracle-supported changed op `circle_circle`: both post-fix cases are WITHIN at 0 ULP with 0 OUTSIDE and 0 MISMATCH, each citing a same-review Q5-tree probe line. EV:REFERENCE evidence/zrev-v1-icc-oracle.ref.txt:14-17 EV:REFERENCE evidence/zrev-v1-icc-oracle.ref.txt:25-28
- No numeric defect was found in the Q5 edits, the Q2 outcomes, the sampled verdict reasons or the four new tests; the two findings below are impact-map and sweep-record defects.

## Findings

### F1 - the Q1 impact map omits the direct callers of the two sibling functions this batch rewrites

- The plan itself declares that this batch rewrites `intersect_circle_circle` and `intersect_line_arc` and gives both a new out-parameter contract, but it lists them as sibling edits and not as changed functions with caller bullets. EV:SOURCE nscad/src/geometry/Geometry.cpp:853-903 EV:SOURCE nscad/src/geometry/Geometry.cpp:905-935 EV:SOURCE nscad/include/nscad/geometry.hpp:544-550 EV:SOURCE nscad/include/nscad/geometry.hpp:551-555
- `snap` calls `intersect_line_arc` at two further sites and `intersect_circle_circle` at four further sites, and the plan cites none of them. EV:SOURCE nscad/src/snap/SnapEngine.cpp:480 EV:SOURCE nscad/src/snap/SnapEngine.cpp:488 EV:SOURCE nscad/src/snap/SnapEngine.cpp:497 EV:SOURCE nscad/src/snap/SnapEngine.cpp:506 EV:SOURCE nscad/src/snap/SnapEngine.cpp:514 EV:SOURCE nscad/src/snap/SnapEngine.cpp:523
- `cut_by_round` calls `intersect_circle_circle` in its arc-target branch, and the plan cites only the line-circle and line-arc sites of that function. EV:SOURCE nscad/src/edit/EditTrim.cpp:246 EV:SOURCE nscad/src/edit/EditTrim.cpp:235 EV:SOURCE nscad/src/edit/EditTrim.cpp:236
- All seven uncovered sites pass distinct local `i1` and `i2`, so the new fail-closed alias path is unreachable there, the false branch still adds no snap point and still drops the cut, and the circle-circle reach window is unchanged for finite input; the plan states no branch outcome for any of them. EV:SOURCE nscad/src/snap/SnapEngine.cpp:495 EV:SOURCE nscad/src/snap/SnapEngine.cpp:504 EV:SOURCE nscad/src/snap/SnapEngine.cpp:512 EV:SOURCE nscad/src/snap/SnapEngine.cpp:521 EV:SOURCE nscad/src/edit/EditTrim.cpp:243
- Required fix: add Q1 direct-caller bullets for `snap` and for `cut_by_round` covering the seven sites, each stating the true branch outcome at its cited call site, with source call-site citations and a post-fix measured citation where a numeric outcome is claimed. EV:SOURCE nscad/src/snap/SnapEngine.cpp:480 EV:SOURCE nscad/src/edit/EditTrim.cpp:246

### F2 - no residual is recorded for the same-class inline reach site outside Geometry.cpp

- This batch fixes the class "a length reaches a needed length when it falls short by at most GEOMETRIC_EPS", spelled inline at three sites and shared as one helper; the batch decision requires the shared predicate and the sweep rule requires every untouched same-class site to be recorded as a residual with file and line. EV:SOURCE nscad/src/geometry/Geometry.cpp:830 EV:SOURCE nscad/src/geometry/Geometry.cpp:866 EV:SOURCE nscad/src/geometry/Geometry.cpp:869 EV:SOURCE nscad/src/internal/tolerance.hpp:58-62 EV:SOURCE LES-POLICY-012 EV:SOURCE Tree-3.2
- The same rule is spelled inline once more in `snap_tangent`: the guard `d <= entity.radius() + policy::GEOMETRIC_EPS` is `detail::length_reaches(entity.radius(), d)`, and no prep scan names that site. EV:SOURCE nscad/src/snap/SnapEngine.cpp:666 EV:SOURCE nscad/src/snap/SnapEngine.cpp:668
- The Scope table has no `Included? = No` residual row for it and the plan proposes no new backlog id, so the untouched same-class site is not recorded at all. EV:SOURCE nscad/src/snap/SnapEngine.cpp:666
- Required fix: add a Scope row with `Included? = No` and `PROPOSED:ACT-GEOMETRY-090` for that site (or include it mechanically through `detail::length_reaches` if the file may be edited in this batch), and list every further same-class site returned by the declared sweep below with file and line. EV:SOURCE nscad/src/snap/SnapEngine.cpp:666 EV:SOURCE nscad/src/internal/tolerance.hpp:58-62

## Round 1 sweep commands (new, for the freeze)

- ROUND1-SWEEP: `grep -En 'intersect_circle_circle|intersect_line_arc' nscad/src`
- ROUND1-SWEEP: `grep -En 'intersect_circle_circle|intersect_line_arc|arc_segment_bounds' nscad/include`
- ROUND1-SWEEP: `grep -En '\+ policy::GEOMETRIC_EPS|- policy::GEOMETRIC_EPS' nscad/src nscad/include`
