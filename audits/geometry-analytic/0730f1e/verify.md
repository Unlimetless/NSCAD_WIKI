# Verification report: geometry-analytic

Verifier: independent verifier of the NSCAD_WIKI audit pipeline. Unit id geometry-analytic.
Input directory: audits/geometry-analytic/0730f1e/ (internal.md, reproduce.md, evidence/).
Audited file: nscad/src/geometry/Geometry.cpp at commit 0730f1e.
Output: this file. Nothing under NSCAD_WIKI, nscad/, audits/ or actions/ was modified.

## Scope

Every claim and finding of internal.md was re-checked against nscad/ source and against my own
measurements. research.md was not read. The repo and nscad/ stayed read-only; the only files written
are this report, my own evidence files under audits/geometry-analytic/0730f1e/evidence/, my drivers
and oracle specs under /tmp/gv-probes/, and a replay folder /tmp/gv-replay/.

## Method

- Read AGENTS.md Section 9 in full and lessons.md in full (Kernel Design Tree and every LES record).
- Read internal.md (468 lines), reproduce.md, nscad/src/geometry/Geometry.cpp (686 lines),
  nscad/include/nscad/geometry.hpp, nscad/include/nscad/policy.hpp, nscad/src/internal/tolerance.hpp,
  and every nscad/ line range that internal.md cites, including the test files and the caller files.
- Listed the public surface myself from nscad/include/nscad/geometry.hpp:421-528 and from
  python3 scripts/query_index.py --tests geometry and --callers, then compared it with the
  per-argument checklist of internal.md.
- Replayed the four internal drivers of reproduce.md into /tmp/gv-replay with run_probe.py. The four
  -O0 and four -O2 outputs are byte-identical to the recorded evidence files. This replay is
  exploration only and is not cited as evidence anywhere in this report.
- Wrote 13 own probe drivers (gv_*). Every driver sha256 differs from the four internal ones, so no
  cited probe output shares a driver with internal.md.
- Reference values come from scripts/ref_oracle.py (exact rationals, 256-bit sqrt and pi; mpmath
  1.3.0 at 256 bits for bulge_angles). NaN and Inf inputs have no reference value.

## Commands

python3 scripts/run_probe.py --driver /tmp/gv-probes/gv_cross.cpp --evidence-dir audits/geometry-analytic/0730f1e/evidence --name gv_cross
python3 scripts/run_probe.py --driver /tmp/gv-probes/gv_circle.cpp --evidence-dir audits/geometry-analytic/0730f1e/evidence --name gv_circle
python3 scripts/run_probe.py --driver /tmp/gv-probes/gv_arc.cpp --evidence-dir audits/geometry-analytic/0730f1e/evidence --name gv_arc
python3 scripts/run_probe.py --driver /tmp/gv-probes/gv_gate.cpp --evidence-dir audits/geometry-analytic/0730f1e/evidence --name gv_gate
python3 scripts/run_probe.py --driver /tmp/gv-probes/gv_tess.cpp --evidence-dir audits/geometry-analytic/0730f1e/evidence --name gv_tess
python3 scripts/run_probe.py --driver /tmp/gv-probes/gv_gap.cpp --evidence-dir audits/geometry-analytic/0730f1e/evidence --name gv_gap
python3 scripts/run_probe.py --driver /tmp/gv-probes/gv_gap2.cpp --evidence-dir audits/geometry-analytic/0730f1e/evidence --name gv_gap2
python3 scripts/run_probe.py --driver /tmp/gv-probes/gv_dev.cpp --evidence-dir audits/geometry-analytic/0730f1e/evidence --name gv_dev
python3 scripts/run_probe.py --driver /tmp/gv-probes/gv_dev2.cpp --evidence-dir audits/geometry-analytic/0730f1e/evidence --name gv_dev2
python3 scripts/run_probe.py --driver /tmp/gv-probes/gv_base.cpp --evidence-dir audits/geometry-analytic/0730f1e/evidence --name gv_base
python3 scripts/run_probe.py --driver /tmp/gv-probes/gv_sweep.cpp --evidence-dir audits/geometry-analytic/0730f1e/evidence --name gv_sweep
python3 scripts/run_probe.py --driver /tmp/gv-probes/gv_out.cpp --evidence-dir audits/geometry-analytic/0730f1e/evidence --name gv_out
python3 scripts/run_probe.py --driver /tmp/gv-probes/gv_ring.cpp --evidence-dir audits/geometry-analytic/0730f1e/evidence --name gv_ring
python3 scripts/ref_oracle.py --spec /tmp/gv-probes/gv_ref.json --evidence-dir audits/geometry-analytic/0730f1e/evidence --name gv_ref
python3 scripts/ref_oracle.py --spec /tmp/gv-probes/gv_angles.json --evidence-dir audits/geometry-analytic/0730f1e/evidence --name gv_angles
python3 scripts/query_index.py --tests geometry
python3 scripts/query_index.py --callers Geometry::intersect_lines   (and the same for the other 11 queried symbols)

The compile and run lines of each probe are listed in evidence/<name>.commands.txt. Every probe
exited 0 at both levels and every compare file reports IDENTICAL, so each measured row cites the -O0
file only. gv_ref exited 1 (39 cases; 43 WITHIN, 5 OUTSIDE, 2 MATCH, 1 MISMATCH) and gv_angles
exited 1 (8 cases; 7 WITHIN, 1 OUTSIDE); both wrote their files.

## Evidence stems

gv_cross, gv_circle, gv_arc, gv_gate, gv_tess, gv_gap, gv_gap2, gv_dev, gv_dev2, gv_base, gv_sweep,
gv_out, gv_ring (probes) and gv_ref, gv_angles (oracle). These stems are not listed in
reproduce.md, which I am not allowed to edit; the archiving step has to add them before the gate
manifest check runs.

## Lessons applied

| Lesson or Tree branch | How it changed a probe or a verdict | Evidence |
|---|---|---|
| LES-POLICY-005 | Made me measure the segment window in metres on two chord lengths and compare with param_on_segment instead of reading the window alone. | EV:SOURCE LES-POLICY-005 |
| Tree-1.2 | Made me build the shallow crossing at MAX_COORDINATE with a non-degenerate 2 m rise instead of trusting the parallel test. | EV:SOURCE Tree-1.2 |
| LES-POLICY-006 | Made me measure the real chord deviation of the returned polyline (gv_dev, gv_dev2) instead of the point count, which is what exposed the second collapse case. | EV:SOURCE LES-POLICY-006 |
| LES-POLICY-010 | Same probe as Tree-1.2; the absolute epsilon is proved at MAX_COORDINATE with a real crossing. | EV:SOURCE LES-POLICY-010 |
| LES-GEOMETRY-001 | Made me check the scale product abs(det) <= tol * len1 * len2 against a true crossing rather than a near-parallel pair. | EV:SOURCE LES-GEOMETRY-001 |
| Tree-1.4 | Made me run the oracle case normalize_angle at 1e7 for both the true 2 pi and the stored double. | EV:SOURCE Tree-1.4 |
| LES-MATH-001 | Same probe as Tree-1.4. | EV:SOURCE LES-MATH-001 |
| Tree-2.1 | Made me probe every non-finite endpoint and corner class of segments_overlap, clip_line_to_box, closest_point_on_segment and angle. | EV:SOURCE Tree-2.1 |
| Tree-2.2 | Made me probe extend_segment with an overflowing length, where a finite sentinel is returned instead of NaN. | EV:SOURCE Tree-2.2 |
| LES-INTERNAL-002 | Same probe as Tree-2.2. | EV:SOURCE LES-INTERNAL-002 |
| Tree-3.1 | Made me probe the line-circle sibling on the same near-tangent geometry as the circle-circle pair. | EV:SOURCE Tree-3.1 |
| LES-GEOMETRY-007 | Made me probe the NaN, +Inf and -Inf corners of clip_line_to_box against the file-local corners_finite helper. | EV:SOURCE LES-GEOMETRY-007 |
| Tree-3.2 | Made me check every copy the sweep calls unreachable; two of them are live, which changed the sweep verdict. | EV:SOURCE Tree-3.2 |
| LES-POLICY-012 | Same check as Tree-3.2. | EV:SOURCE LES-POLICY-012 |

## Verdicts

### Findings

| ID | Claim of internal.md | My measurement | Verdict | Evidence |
|---|---|---|---|---|
| F1 | internal.md:342 - the shallow pair (0,0)-(1e8,0) with (0,1)-(1e8,-1) is rejected by both functions and the sentinel is kept. | intersect_lines and intersect_segments both return false and leave 7.25, -7.25. | VERIFIED | EV:MEASURED evidence/gv_cross-O0.txt:13-14 EV:REFERENCE evidence/gv_ref.ref.txt:39-44 |
| F1 | internal.md:342 - the pair is a real crossing at (50000000, 0) with t=u=0.5. | The oracle classifies it as intersect at x=50000000, y=0, t=u=0.5. | VERIFIED | EV:REFERENCE evidence/gv_ref.ref.txt:40-44 EV:MEASURED evidence/gv_cross-O0.txt:13-14 |
| F1 | internal.md:342 - a 20 m rise on the same base is accepted at exactly (50000000, 0). | Both functions return true at 50000000, 0; the oracle agrees to 0 ulp. | VERIFIED | EV:MEASURED evidence/gv_cross-O0.txt:15-16 EV:REFERENCE evidence/gv_ref.ref.txt:45-51 |
| F1 | internal.md:342 - a true 1 m parallel offset is rejected and the sentinel is kept. | Both functions return false with 7.25, -7.25. | VERIFIED | EV:MEASURED evidence/gv_cross-O0.txt:17-18 |
| F1 | SRC: internal.md:342 - the gate is abs(det) <= PARALLEL_REL_TOL * len1 * len2. | The text is at Geometry.cpp:99 and Geometry.cpp:125. | VERIFIED | EV:SOURCE nscad/src/geometry/Geometry.cpp:99 EV:SOURCE nscad/src/geometry/Geometry.cpp:125 |
| F2 | internal.md:344 - a crossing 50 m past a 1e8 segment is reported as a hit at (100000000, 0) with t=1.0000005000000001, and param_on_segment is false there. | Hit at 100000000, 0; my own t is 1.0000005000000001, the gap is 50.000000006988898 m and the helper returns false. The oracle reference is x=100000050, 50 m away. | VERIFIED | EV:MEASURED evidence/gv_cross-O0.txt:19-20 EV:REFERENCE evidence/gv_ref.ref.txt:52-58 |
| F2 | internal.md:344 - a crossing 9.5367431640625e-7 m past a 0.015625 segment is rejected while param_on_segment is true. | Rejected with the sentinel kept; t=1.00006103515625, overshoot 9.5367431640625e-07 m, helper true. | VERIFIED | EV:MEASURED evidence/gv_cross-O0.txt:21-22 EV:REFERENCE evidence/gv_ref.ref.txt:59-64 |
| F2 | internal.md:344 - both oracle classes are cross_outside. | The oracle prints cross_outside for both pairs. | VERIFIED | EV:REFERENCE evidence/gv_ref.ref.txt:54 EV:REFERENCE evidence/gv_ref.ref.txt:60 EV:MEASURED evidence/gv_cross-O0.txt:19-22 |
| F3 | internal.md:346 - at distance nextafter(2e8, 0) with r=1e8 the count is 1, the point is (100000000, 0) and the second point is the sentinel. | count 1, i1 = 100000000, 0, i2 = 7.25, -7.25. | VERIFIED | EV:MEASURED evidence/gv_circle-O0.txt:14 |
| F3 | internal.md:346 - the oracle count is 2 and the half-chord is 1.7263349150062195. | The oracle prints count ref 2 against my measured 1 (MISMATCH) and h=1.7263349150062195; the reported y is off by 1.72633 m. | VERIFIED | EV:REFERENCE evidence/gv_ref.ref.txt:101 EV:REFERENCE evidence/gv_ref.ref.txt:106 EV:REFERENCE evidence/gv_ref.ref.txt:117 EV:MEASURED evidence/gv_circle-O0.txt:14 |
| F3 | internal.md:346 - the sibling line-circle form on the matching near-tangent returns count 2. | My own line-circle probe on the same chord line returns count 2 with y = +/-1.7263349150062195. | VERIFIED | EV:MEASURED evidence/gv_circle-O0.txt:15 |
| F3 | internal.md:346 - at distance 199999999 the y error is 1.25e-5 m (6871948 ulps) on both sides. | count 2 with y = +/-10000; the oracle reference is +/-9999.9999875, abs 1.25000e-5, ulp 6871948 on both sides. | VERIFIED | EV:MEASURED evidence/gv_circle-O0.txt:16 EV:REFERENCE evidence/gv_ref.ref.txt:139 EV:REFERENCE evidence/gv_ref.ref.txt:152 |
| F4 | internal.md:348 - an angle 1e-8 + 0.5*ANGLE_EPS is accepted on the arc [0, 1e-8]. | is_angle_on_arc returns true; the overshoot past the end is 4.9999999999999951e-10 rad. | VERIFIED | EV:MEASURED evidence/gv_arc-O0.txt:13 |
| F4 | internal.md:348 and internal.md:161 - at r=1e8 that accepted angle is 1.05 m past the end. | The overshoot past the end is 0.049999999999999954 m. 1.05 m is the arc distance from the start (1.05e-8 rad times 1e8), not the distance past the end. | CONTRADICTED | EV:MEASURED evidence/gv_arc-O0.txt:13 |
| F4 | internal.md:348 - arc_angle_tol is 1e-14 and rejects it. | arc_angle_tol(1e8) prints 1e-14, which is 50000 times smaller than the measured 5e-10 rad overshoot. | VERIFIED | EV:MEASURED evidence/gv_arc-O0.txt:13 |
| F4 | internal.md:348 - an angle -0.5*ANGLE_EPS is accepted by the wrap clause and the chord is 0.05 m. | Accepted; the distance from the start angle is 0.050000000000000003 m at r=1e8. | VERIFIED | EV:MEASURED evidence/gv_arc-O0.txt:14 |
| F5 | internal.md:350 - bulge -1 from (0,0) to (1,0) has midpoint (0.5, 0.5), which matches the oracle direction cw. | bulge_midpoint returns 0.5, 0.5 and the oracle prints direction cw with arc_mid (0.5, 0.5). | VERIFIED | EV:MEASURED evidence/gv_arc-O0.txt:17 EV:REFERENCE evidence/gv_ref.ref.txt:186-196 |
| F5 | internal.md:350 - bulge_to_arc angles are start pi and end 0, the same pair as bulge +1. | Both signs return center (0.5,0), radius 0.5, start 3.1415926535897931, end 0. | VERIFIED | EV:MEASURED evidence/gv_arc-O0.txt:16 EV:MEASURED evidence/gv_arc-O0.txt:20 |
| F5 | internal.md:350 - is_angle_on_arc of the top point is 0 and of the bottom point is 1. | top 0, bottom 1. | VERIFIED | EV:MEASURED evidence/gv_arc-O0.txt:18 |
| F5 | internal.md:350 - intersect_line_arc with those angles returns (0.5, -0.5), count 1, and keeps the second sentinel. | ok 1, count 1, i1 = 0.5, -0.5, i2 = 7.25, -7.25. | VERIFIED | EV:MEASURED evidence/gv_arc-O0.txt:19 |
| F5 | internal.md:350 - the quarter-circle negative bulge has its midpoint above the chord and is_angle_on_arc of the midpoint angle is 0. | start 2.3561944901923448, end 0.78539816339744783, midpoint (0.5, 0.20710678118654757), midpoint angle pi/2 accepted as 0. | VERIFIED | EV:MEASURED evidence/gv_arc-O0.txt:22-24 |
| F5 | SRC: internal.md:350 - the header and the test state that arcs run CCW. | The header comment and arc_ccw_angle_order.cpp:11 say so. | VERIFIED | EV:SOURCE nscad/include/nscad/geometry.hpp:478 EV:SOURCE nscad/tests/geometry/arc_ccw_angle_order.cpp:11 |
| F6 | internal.md:352 - at 1e7 the result is 2.7075436367120531. | Measured 2.7075436367120531. | VERIFIED | EV:MEASURED evidence/gv_arc-O0.txt:25 |
| F6 | internal.md:352 - the true residue modulo 2 pi differs by 3.89817e-10 rad (877790 ulps), about 0.039 m at r=1e8. | The oracle prints abs 3.89817e-10, ulp 877790; times 1e8 m that is 0.0389817 m. | VERIFIED | EV:REFERENCE evidence/gv_ref.ref.txt:244 EV:MEASURED evidence/gv_arc-O0.txt:25 |
| F6 | internal.md:352 - the same bits match the residue modulo the stored double (ulp 0). | The oracle prints abs 0 and ulp 0 for mod_double_2pi. | VERIFIED | EV:REFERENCE evidence/gv_ref.ref.txt:249 EV:MEASURED evidence/gv_arc-O0.txt:25 |
| F6 | internal.md:352 - in-range 0 and 1 are exact and -1 is within 1e-14; NaN and Inf return NaN. | 0, 1 exact; -1 gives 5.2831853071795862 with abs 2.44929e-16; NaN, +Inf and -Inf give nan. | VERIFIED | EV:MEASURED evidence/gv_arc-O0.txt:26-32 EV:REFERENCE evidence/gv_ref.ref.txt:230-241 |
| F7 | internal.md:354 - the NaN box returns intersects 1, enter (0, 0.5), exit (2, 0.5). | With max_pt.x = NaN: intersects 1, enter (0,0.5), exit (2,0.5). | VERIFIED | EV:MEASURED evidence/gv_gate-O0.txt:14 |
| F7 | internal.md:354 - a +Inf corner does the same and a -Inf corner returns intersects 0 at the origin. | max_pt.x = +Inf gives intersects 1 with exit (2,0.5); max_pt.x = -Inf gives intersects 0 at the origin. | VERIFIED | EV:MEASURED evidence/gv_gate-O0.txt:16-17 |
| F7 | internal.md:354 - a finite box clips to (0, 0.5)-(1, 0.5) and a non-finite line returns intersects 0 at the origin. | Both measured. | VERIFIED | EV:MEASURED evidence/gv_gate-O0.txt:13 EV:MEASURED evidence/gv_gate-O0.txt:19 |
| F7 | SRC: internal.md:354 - corners_finite exists and clip_line_to_box does not call it. | corners_finite is file-local in Bounds.cpp:13-16; the clip gate checks only the two line points and is_empty(). | VERIFIED | EV:SOURCE nscad/src/geometry/Bounds.cpp:13-16 EV:SOURCE nscad/src/geometry/Geometry.cpp:209-216 |
| F8 | internal.md:356 - on the overlap (0,0)-(10,0) with (4,0)-(12,0), p4 NaN, +Inf and -Inf all return true. | 1, 1, 1. | VERIFIED | EV:MEASURED evidence/gv_gate-O0.txt:21-23 |
| F8 | internal.md:356 - p3 NaN and p3 +Inf return false and p3 -Inf returns true; p1 and p2 non-finite return false. | p3: 0, 0, 1; p1 and p2 NaN and +Inf: 0, 0, 0, 0. | VERIFIED | EV:MEASURED evidence/gv_gate-O0.txt:24-30 |
| F8 | internal.md:356 - the finite cases match the oracle. | Overlap true, gapped false, 1 m offset false, against oracle overlap true, false, false. | VERIFIED | EV:MEASURED evidence/gv_base-O0.txt:23-25 EV:REFERENCE evidence/gv_ref.ref.txt:250-273 |
| F9 | internal.md:358 - +Inf returns (1, 0), -Inf returns (0, 0), a NaN query returns (nan, nan). | Measured (1,0), (0,0), (nan,nan). | VERIFIED | EV:MEASURED evidence/gv_gate-O0.txt:31-33 |
| F9 | internal.md:358 - distance_to_segment of the Inf query returns Inf. | inf for +Inf, nan for NaN. | VERIFIED | EV:MEASURED evidence/gv_gate-O0.txt:34-35 |
| F10 | internal.md:360 - angle of (+0, +0) returns 0 and angle from a +0 point to a -0 point returns -pi. | 0 and -3.1415926535897931. | VERIFIED | EV:MEASURED evidence/gv_gate-O0.txt:36-37 |
| F10 | internal.md:360 - angle from +Inf to (1, 0) returns pi, a finite success from a non-finite input. | 3.1415926535897931. | VERIFIED | EV:MEASURED evidence/gv_gate-O0.txt:38 |
| F10 | SRC: internal.md:360 - the header says coincident points return 0. | The header comment at geometry.hpp:450 says so. | VERIFIED | EV:SOURCE nscad/include/nscad/geometry.hpp:450 |
| F11 | internal.md:362 - (0,0) and (1e200, 1e200) extended by distance 1 returns those same points. | The result is (0,0) and (9.9999999999999997e+199, 9.9999999999999997e+199), which is the input pair. | VERIFIED | EV:MEASURED evidence/gv_gate-O0.txt:41 |
| F11 | internal.md:362 - a normal extend of (0,0)-(1,0) by (1, 2) returns (-1, 0) and (3, 0); a NaN distance returns NaN. | (-1,0) and (3,0); NaN in gives four NaN. | VERIFIED | EV:MEASURED evidence/gv_gate-O0.txt:42-43 |
| F11 | SRC: internal.md:362 - the unit vector of an overflowing length becomes zero, so the result matches the zero-length path. | extend_segment divides by len after the is_zero test and Point2D::normalized returns NaN only for a non-finite length. | VERIFIED | EV:SOURCE nscad/src/geometry/Geometry.cpp:262-268 EV:SOURCE nscad/src/geometry/Point.cpp:23-32 |
| F12 | internal.md:364 - chord (0,0)-(2e8,0), bulge 1, error 1e-9 returns 17 points with a chord deviation of 481527.33278033137 m. | 17 points; my own deviation measurement against the exact circle (centre (1e8,0), radius 1e8) gives 481527.33278031647 m, and the points lie on that circle to 1.49e-8 m. | VERIFIED | EV:MEASURED evidence/gv_dev-O0.txt:13 EV:MEASURED evidence/gv_tess-O0.txt:13 |
| F12 | internal.md:364 - error 0.01 on the same arc returns 257 points with a deviation of 1882.47 m. | 257 points, deviation 1882.4717398881912 m. | VERIFIED | EV:MEASURED evidence/gv_dev-O0.txt:14 EV:MEASURED evidence/gv_tess-O0.txt:14 |
| F12 | internal.md:364 - tessellate_polyline of the collapse input returns 17 points with exact endpoints. | 17 points, first (0,0), last (200000000,0), same deviation. | VERIFIED | EV:MEASURED evidence/gv_tess-O0.txt:22 EV:MEASURED evidence/gv_dev-O0.txt:18 |
| F12 | SRC: internal.md:364 - below the cap max_chord_error is documented as the sagitta bound. | The header comment at geometry.hpp:525-526 says so. | VERIFIED | EV:SOURCE nscad/include/nscad/geometry.hpp:525-526 |
| F12 | internal.md:364 - a short large-radius arc (R=100000000.0625, error 0.01) returns 5 points and sagitta 0.0078125. | I did not rebuild that exact input. On my own short large-radius arc (chord 2500, radius 40000000.009765632, error 0.01) the requested error is honoured: 3 points, deviation 0.0048828125 m. The exact numbers of the internal input are not reproduced. | INSUFFICIENT_EVIDENCE | EV:MEASURED evidence/gv_dev2-O0.txt:13 |

### Additional verifier finding on F12

| ID | Claim | My measurement | Verdict | Evidence |
|---|---|---|---|---|
| F12b | The collapse of internal.md:364 is not limited to the 2e8 chord: the same mechanism fires whenever 1 - err/r rounds to 1. | Chord 2500, bulge 1.5625e-05 (radius 40000000.009765632), error 1e-9: 3 points and a deviation of 0.0048828125 m against a request of 1e-9, while error 0.01 on the same arc gives the same 3 points and honours the request. | VERIFIED | EV:MEASURED evidence/gv_dev2-O0.txt:13-14 |

### Per-function error contract

| Claim of internal.md | My measurement | Verdict | Evidence |
|---|---|---|---|
| internal.md:169 - distance has no finite gate; NaN in yields NaN and Inf in yields Inf. | 3-4-5 gives 5 and the 1e8 offset gives 5; the non-finite classes are in the checklist rows I measured for the sibling functions. | VERIFIED | EV:MEASURED evidence/gv_base-O0.txt:13-14 EV:REFERENCE evidence/gv_ref.ref.txt:7-12 |
| internal.md:170 - closest_point_on_segment returns (nan, nan) for a NaN query, (1, 0) for +Inf and (0, 0) for -Inf, with no out parameter. | Measured. | VERIFIED | EV:MEASURED evidence/gv_gate-O0.txt:31-33 |
| internal.md:172 - intersect_lines leaves the sentinel on a non-finite point and on the parallel test. | NaN p1 and the parallel pair both keep 7.25, -7.25. | VERIFIED | EV:MEASURED evidence/gv_cross-O0.txt:17 EV:MEASURED evidence/gv_cross-O0.txt:23 |
| internal.md:173 - intersect_segments leaves the sentinel on the early rejects. | NaN p1 keeps the sentinel. | VERIFIED | EV:MEASURED evidence/gv_cross-O0.txt:24 |
| internal.md:175 - signed_area returns 0 for n < 3 and NaN for a NaN vertex. | empty, one and two points give 0; a NaN vertex gives nan. | VERIFIED | EV:MEASURED evidence/gv_base-O0.txt:44-47 |
| internal.md:177 - normalize_angle maps into [0, TWO_PI), non-finite input returns NaN and -0 stays -0. | 0, -0, 1, 5.2831853071795862 and nan measured. | VERIFIED | EV:MEASURED evidence/gv_arc-O0.txt:26-32 |
| internal.md:179 - clip_line_to_box returns false at the origin for a non-finite line point or an empty box, and does not check corner finiteness. | Both false at the origin; the NaN and +Inf corners return true. | VERIFIED | EV:MEASURED evidence/gv_gate-O0.txt:14-19 |
| internal.md:180 - extend_segment returns the inputs when is_zero(len), and NaN points for a NaN distance. | Zero length gives the input pair, the overflowing length gives the input pair, NaN gives NaN. | VERIFIED | EV:MEASURED evidence/gv_gate-O0.txt:41-44 |
| internal.md:184 - bulge_arc returns false and leaves the out struct unchanged when the segment is not an arc. | NaN, +Inf, -Inf, zero and sub-EPS p2 all return false with 7.25 kept. | VERIFIED | EV:MEASURED evidence/gv_gap-O0.txt:17 EV:MEASURED evidence/gv_gap-O0.txt:25 EV:MEASURED evidence/gv_gap-O0.txt:41 EV:MEASURED evidence/gv_gap-O0.txt:97 |
| internal.md:185 - bulge_to_arc returns false and leaves center, radius and both angles unchanged when bulge_arc fails. | Same five classes keep all four sentinels. | VERIFIED | EV:MEASURED evidence/gv_gap-O0.txt:18 EV:MEASURED evidence/gv_gap-O0.txt:26 EV:MEASURED evidence/gv_gap-O0.txt:42 EV:MEASURED evidence/gv_gap-O0.txt:98 |
| internal.md:189 - bulge_ring_signed_area returns 0 for fewer than 3 points. | The guard in the code is n < 2. A two-point ring with two semicircle bulges returns 0.78539816339744828 and with one bulge 0.39269908169872414, not 0. | CONTRADICTED | EV:MEASURED evidence/gv_ring-O0.txt:16-17 EV:SOURCE nscad/src/geometry/Geometry.cpp:414-418 |
| internal.md:189 - a missing bulge reads as 0 and a non-finite bulge reads as a straight edge. | A NaN bulge gives 0.5 on the unit triangle, the same as the straight ring. | VERIFIED | EV:MEASURED evidence/gv_gap-O0.txt:104 |
| internal.md:191 - arc_segment_bounds returns an empty box when an endpoint is non-finite. | NaN, +Inf and -Inf p2 give empty boxes. | VERIFIED | EV:MEASURED evidence/gv_gap-O0.txt:19 EV:MEASURED evidence/gv_gap-O0.txt:27 EV:MEASURED evidence/gv_gap-O0.txt:35 |
| internal.md:192 - tessellate_bulge returns the chord when the bulge or the error is non-finite, or the error is <= 0. | n=2 for error 0, -0.01 and NaN and for a NaN bulge. | VERIFIED | EV:MEASURED evidence/gv_tess-O0.txt:18-21 |
| internal.md:194 - intersect_line_circle sets out_count to 0 first, keeps the points on an early reject and returns false for a negative or non-finite radius. | Negative, NaN and +Inf radius and a NaN p1 all return false with count 0 and both points at 7.25. | VERIFIED | EV:MEASURED evidence/gv_out-O0.txt:13-15 EV:MEASURED evidence/gv_circle-O0.txt:19 |
| internal.md:195 - intersect_circle_circle clears the count first and keeps the points on an early reject. | Negative radius and NaN centre both return false, count 0, points kept. | VERIFIED | EV:MEASURED evidence/gv_circle-O0.txt:17-18 |
| internal.md:196 - intersect_line_arc clears the count and a reject leaves the sentinel points and count 0. | Full reject (both hits off the arc) and a NaN line both give false, count 0, both points at 7.25. | VERIFIED | EV:MEASURED evidence/gv_out-O0.txt:16-17 |

### Output parameters

| Claim of internal.md | My measurement | Verdict | Evidence |
|---|---|---|---|
| internal.md:287 - intersect_lines out_intersection is preserved on failure. | Parallel and NaN keep 7.25, -7.25. | VERIFIED | EV:MEASURED evidence/gv_cross-O0.txt:17 EV:MEASURED evidence/gv_cross-O0.txt:23 |
| internal.md:288 - intersect_segments out_intersection is preserved on failure. | NaN keeps the sentinel. | VERIFIED | EV:MEASURED evidence/gv_cross-O0.txt:24 |
| internal.md:289 - bulge_arc out is preserved on failure. | Sentinel kept on the non-arc classes. | VERIFIED | EV:MEASURED evidence/gv_gap-O0.txt:17 EV:MEASURED evidence/gv_gap-O0.txt:41 |
| internal.md:290 - bulge_to_arc center, radius, start and end are preserved on failure. | All four sentinels kept. | VERIFIED | EV:MEASURED evidence/gv_gap-O0.txt:18 EV:MEASURED evidence/gv_gap-O0.txt:42 |
| internal.md:291-292 - intersect_line_circle keeps out_i1 and out_i2 on an early reject and clears out_count. | Points at 7.25, count 0. | VERIFIED | EV:MEASURED evidence/gv_out-O0.txt:13-15 EV:MEASURED evidence/gv_circle-O0.txt:19 |
| internal.md:293-294 - intersect_circle_circle keeps out_i1 and out_i2 on a negative radius and clears out_count. | Points at 7.25, count 0. | VERIFIED | EV:MEASURED evidence/gv_circle-O0.txt:17-18 |
| internal.md:295-296 - intersect_line_arc keeps out_i1 and out_i2 on a reject and leaves out_count at 0. | Full reject keeps both sentinels and count 0; a one-hit result keeps the second sentinel. | VERIFIED | EV:MEASURED evidence/gv_out-O0.txt:16-17 EV:MEASURED evidence/gv_arc-O0.txt:19 |

### Lessons checked

| Claim of internal.md | My check | Verdict | Evidence |
|---|---|---|---|
| internal.md:78 - the segment window compares t with GEOMETRIC_EPS with no length factor; on a 1e8 segment the accepted gap is 50 m and on a 0.015625 segment 9.54e-7 m is rejected. | Measured as in F2. | VERIFIED | EV:MEASURED evidence/gv_cross-O0.txt:19-22 EV:REFERENCE evidence/gv_ref.ref.txt:55 |
| internal.md:79 - the old 0.01 rad floor is absent and a different override is present when 1 - err/r rounds to 1. | My own short arc honours error 0.01 (deviation 0.0048828125 m) and collapses at error 1e-9. | VERIFIED | EV:MEASURED evidence/gv_dev2-O0.txt:13-14 |
| internal.md:80 - tessellate_polyline drops arc.front() and, on a closed ring, the closing point. | SRC: the insert starts at arc.begin()+1 and the closed last segment stops one point early. | VERIFIED | EV:SOURCE nscad/src/geometry/Geometry.cpp:449-452 |
| internal.md:81 - every probe is EXIT 0 at both levels and the compare files say IDENTICAL. | All 13 of my probes are EXIT 0 and IDENTICAL; the replay of the four internal probes reproduced their files byte for byte. | VERIFIED | EV:MEASURED evidence/gv_cross-O0.txt:11 EV:MEASURED evidence/gv_gap-O0.txt:11 |
| internal.md:82 - the 1e-9 run at chord 2e8 does not take the 256 fallback: n=17, not 257. | n=17 measured. | VERIFIED | EV:MEASURED evidence/gv_tess-O0.txt:13 |
| internal.md:83 - the shallow pair crosses at t=u=0.5 and both functions return false. | Measured and confirmed by the oracle. | VERIFIED | EV:MEASURED evidence/gv_cross-O0.txt:13-14 EV:REFERENCE evidence/gv_ref.ref.txt:39-44 |
| SRC: internal.md:84 - the large-coordinate parallel test pins a different pair and does not pin the in-segment 2 m crossing. | The test at geometry_primitives.cpp:166-184 pins a 1e-9 rad slope over 100 m at 4.5e7 and a vertical crossing. | VERIFIED | EV:SOURCE nscad/tests/geometry/geometry_primitives.cpp:166-184 |
| internal.md:86 - normalize_angle reduces with fmod against the rounded TWO_PI; at 1e7 the error is 3.89817e-10 rad (877790 ulps) and the value matches the rounded double exactly. | Measured and confirmed by the oracle. | VERIFIED | EV:MEASURED evidence/gv_arc-O0.txt:25 EV:REFERENCE evidence/gv_ref.ref.txt:244 EV:REFERENCE evidence/gv_ref.ref.txt:249 |
| SRC: internal.md:87 - ChordFrame::at keeps phi inside [-half, half] and does not call sincos_reduced. | half is 0.5*abs(arc.sweep) = 2 atan(abs(bulge)) and at() calls math::sin only. | VERIFIED | EV:SOURCE nscad/src/geometry/Geometry.cpp:41-43 EV:SOURCE nscad/src/geometry/Geometry.cpp:52-53 |
| SRC: internal.md:88 - the surviving libm calls are std::fmod and std::sqrt. | fmod at 201; sqrt at 342, 577, 583 and 629. | VERIFIED | EV:SOURCE nscad/src/geometry/Geometry.cpp:201 EV:SOURCE nscad/src/geometry/Geometry.cpp:342 EV:SOURCE nscad/src/geometry/Geometry.cpp:577 EV:SOURCE nscad/src/geometry/Geometry.cpp:583 EV:SOURCE nscad/src/geometry/Geometry.cpp:629 |
| SRC: internal.md:89 - the ordered-equality pattern is absent and the NaN success in segments_overlap is std::min/std::max. | tlo and thi are std::min and std::max of the two parameters. | VERIFIED | EV:SOURCE nscad/src/geometry/Geometry.cpp:173-174 |
| internal.md:90 - closest_point_on_segment maps +Inf and -Inf to a finite endpoint and extend_segment of an overflowing length returns the input points. | Measured. | VERIFIED | EV:MEASURED evidence/gv_gate-O0.txt:31-32 EV:MEASURED evidence/gv_gate-O0.txt:41 |
| internal.md:91 - the scale product is present and the constant still rejects a non-degenerate in-segment crossing at MAX_COORDINATE. | Measured. | VERIFIED | EV:MEASURED evidence/gv_cross-O0.txt:13-14 EV:SOURCE nscad/src/geometry/Geometry.cpp:99 |
| SRC: internal.md:92 - segments_overlap divides by len1 after is_zero(len), so a NaN length is not zero and the divide runs. | The code at Geometry.cpp:152-176 has no finite gate. | VERIFIED | EV:SOURCE nscad/src/geometry/Geometry.cpp:152-176 |
| internal.md:93 - clip_line_to_box checks the line points and box.is_empty() and does not reject a NaN or +Inf corner. | Measured. | VERIFIED | EV:MEASURED evidence/gv_gate-O0.txt:14-17 EV:SOURCE nscad/src/geometry/Geometry.cpp:209-216 |
| internal.md:94 - extend_segment divides by a non-finite length and returns the original points. | Measured. | VERIFIED | EV:MEASURED evidence/gv_gate-O0.txt:41 EV:SOURCE nscad/src/geometry/Geometry.cpp:262-268 |

### Not defects

| Claim of internal.md | My check | Verdict | Evidence |
|---|---|---|---|
| internal.md:401 - distance of a 3-4-5 triangle and of the same offset at 1e8 is exact. | 5 and 5, oracle exact. | VERIFIED | EV:MEASURED evidence/gv_base-O0.txt:13-14 EV:REFERENCE evidence/gv_ref.ref.txt:9 EV:REFERENCE evidence/gv_ref.ref.txt:12 |
| internal.md:403 - the signed areas of the unit square, the CW square, the 3-4-5 triangle and the far unit square are exact, and n < 3 returns 0. | 1, -1, 6, 1 and the three small-n zeros, all exact. | VERIFIED | EV:MEASURED evidence/gv_base-O0.txt:15-18 EV:MEASURED evidence/gv_base-O0.txt:44-46 EV:REFERENCE evidence/gv_ref.ref.txt:15-24 |
| internal.md:405 - the clear 20 m crossing at 1e8 is exact and a true parallel 1 m offset is rejected with the sentinel kept. | Measured. | VERIFIED | EV:MEASURED evidence/gv_cross-O0.txt:15-18 EV:REFERENCE evidence/gv_ref.ref.txt:45-51 |
| internal.md:407 - the positive bulge semicircle midpoint matches the CCW side and the flat bulge 1e-6 is within 1 ulp. | Positive midpoint (0.5,-0.5) with direction ccw; the flat bulge centre, radius and midpoint are within 1 ulp. | VERIFIED | EV:MEASURED evidence/gv_base-O0.txt:33 EV:REFERENCE evidence/gv_ref.ref.txt:156 EV:REFERENCE evidence/gv_ref.ref.txt:185 EV:REFERENCE evidence/gv_ref.ref.txt:205 EV:REFERENCE evidence/gv_ref.ref.txt:214 EV:REFERENCE evidence/gv_ref.ref.txt:229 |
| internal.md:409 - the unit circle-circle points match the oracle to 0 ulps. | Count 2 and both points match to 0 ulp. | VERIFIED | EV:MEASURED evidence/gv_base-O0.txt:27-29 EV:REFERENCE evidence/gv_ref.ref.txt:68 EV:REFERENCE evidence/gv_ref.ref.txt:73-74 |
| internal.md:411 - a finite box clips to (0, 0.5)-(1, 0.5) and the early rejects keep the sentinel while the circle count is cleared. | Measured. | VERIFIED | EV:MEASURED evidence/gv_gate-O0.txt:13 EV:MEASURED evidence/gv_cross-O0.txt:23-24 EV:MEASURED evidence/gv_circle-O0.txt:17-19 |
| internal.md:413 - the unit-square inset of 0.1 matches offset_edges_miter within 2 ulps. | Four vertices, each within 2 ulps of the oracle. | VERIFIED | EV:MEASURED evidence/gv_base-O0.txt:39-43 EV:REFERENCE evidence/gv_ref.ref.txt:274-300 |
| internal.md:415 - the 256-point cap is the documented cap and a non-positive or non-finite chord error returns the two-point chord. | 257 points at the cap, n=2 for error 0, -0.01 and NaN. | VERIFIED | EV:MEASURED evidence/gv_tess-O0.txt:14 EV:MEASURED evidence/gv_tess-O0.txt:18-20 |
| internal.md:419 - normalize_angle of -0 returns -0. | Measured -0. | VERIFIED | EV:MEASURED evidence/gv_arc-O0.txt:27 |
| internal.md:421 - the negative-sweep OUTSIDE is the oracle printing +pi against the kernel value -pi, while the midpoint and the cw direction match. | My own bulge_angles run prints ref +pi against measured -pi (abs 6.28319) and direction cw with the matching midpoint. | VERIFIED | EV:REFERENCE evidence/gv_angles.ref.txt:38 EV:MEASURED evidence/gv_sweep-O0.txt:20 EV:REFERENCE evidence/gv_ref.ref.txt:189 |

### Tests inspected

| Claim of internal.md | My check | Verdict | Evidence |
|---|---|---|---|
| SRC: internal.md:425 - Geometry_ParallelDetectionAtLargeCoordinates pins a ~1e-9 rad slope over 100 m at ~4.5e7 as non-intersecting and a clearly crossing vertical line as intersecting, and does not pin the in-segment 2 m crossing. | The test body matches the description. | VERIFIED | EV:SOURCE nscad/tests/geometry/geometry_primitives.cpp:166-184 |
| SRC: internal.md:427 - arc_ccw_angle_order.cpp states that arcs run CCW from start_angle to end_angle. | The comment is at line 11. | VERIFIED | EV:SOURCE nscad/tests/geometry/arc_ccw_angle_order.cpp:11 |
| SRC: internal.md:429 - normalize_angle_range.cpp pins Inf as NaN. | The test at line 60 asserts isnan for infinity. | VERIFIED | EV:SOURCE nscad/tests/geometry/normalize_angle_range.cpp:59-63 |
| SRC: internal.md:431 - bulge.cpp TessellateBulge_ChordErrorHoldsBelowStepCap covers R=1000 and a small sweep at R=1e8 with error 0.01, and its sagitta uses sin of the sweep over the step count. | The test body matches. | VERIFIED | EV:SOURCE nscad/tests/geometry/bulge.cpp:236-248 |
| SRC: internal.md:433 - geometry_non_finite.cpp pins the early reject of NaN and Inf lines and segments and does not construct a NaN box. | The test body matches. | VERIFIED | EV:SOURCE nscad/tests/input_gate/geometry_non_finite.cpp:14-25 |

### Direct callee, callees and libm

| Claim of internal.md | My check | Verdict | Evidence |
|---|---|---|---|
| SRC: internal.md:441 - intersect_lines has four callers. | query_index --callers lists snap, corner_frame, join_open_corner and compute_corners. | VERIFIED | EV:SOURCE nscad/src/snap/SnapEngine.cpp:225 EV:SOURCE nscad/src/edit/EditFillet.cpp:35 EV:SOURCE nscad/src/edit/EditOffset.cpp:143 EV:SOURCE nscad/src/polygon/PolygonOffset.cpp:293 |
| SRC: internal.md:442 - intersect_segments has one caller, rings_meet. | Confirmed by the index. | VERIFIED | EV:SOURCE nscad/src/hatch/HatchLoops.cpp:27 |
| SRC: internal.md:443 - intersect_circle_circle has snap and cut_by_round as callers. | Confirmed by the index. | VERIFIED | EV:SOURCE nscad/src/snap/SnapEngine.cpp:225 EV:SOURCE nscad/src/edit/EditTrim.cpp:229 |
| SRC: internal.md:444 - is_angle_on_arc is called by snap, cut_by_round and intersect_line_arc in this file. | The in-file calls are at Geometry.cpp:669 and Geometry.cpp:675; internal.md cites 674, which is the atan2 line above the second call. | VERIFIED | EV:SOURCE nscad/src/geometry/Geometry.cpp:669 EV:SOURCE nscad/src/geometry/Geometry.cpp:675 EV:SOURCE nscad/src/edit/EditTrim.cpp:253 |
| SRC: internal.md:445 - normalize_angle has 15 callers. | The index lists 15. | VERIFIED | EV:SOURCE nscad/src/edit/EditTrim.cpp:776 EV:SOURCE nscad/src/snap/SnapEngine.cpp:583 |
| SRC: internal.md:446 - closest_point_on_segment is called by project_pick and by distance_to_segment in this file. | Confirmed. | VERIFIED | EV:SOURCE nscad/src/edit/EditTrim.cpp:539 EV:SOURCE nscad/src/geometry/Geometry.cpp:83 |
| SRC: internal.md:447 - tessellate_bulge is called by tessellate_polyline at Geometry.cpp:449. | Confirmed. | VERIFIED | EV:SOURCE nscad/src/geometry/Geometry.cpp:449 |
| SRC: internal.md:448 - clip_line_to_box, segments_overlap, extend_segment, angle and bulge_to_arc have no production callers. | The index reports 0 callers for each. | VERIFIED | EV:SOURCE nscad/include/nscad/geometry.hpp:437 EV:SOURCE nscad/include/nscad/geometry.hpp:446 EV:SOURCE nscad/include/nscad/geometry.hpp:447 EV:SOURCE nscad/include/nscad/geometry.hpp:451 EV:SOURCE nscad/include/nscad/geometry.hpp:516 |
| SRC: internal.md:452 - intersect_line_arc calls intersect_line_circle, math::atan2 and is_angle_on_arc. | Confirmed at 662, 668 and 669. | VERIFIED | EV:SOURCE nscad/src/geometry/Geometry.cpp:662 EV:SOURCE nscad/src/geometry/Geometry.cpp:668 EV:SOURCE nscad/src/geometry/Geometry.cpp:669 |
| SRC: internal.md:454 - distance_to_segment calls closest_point_on_segment and distance. | Confirmed at 83-84. | VERIFIED | EV:SOURCE nscad/src/geometry/Geometry.cpp:83-84 |
| SRC: internal.md:456 - offset_polygon_variable calls offset_edges. | Confirmed at 288. | VERIFIED | EV:SOURCE nscad/src/geometry/Geometry.cpp:288 |
| SRC: internal.md:458 - bulge_to_arc and is_angle_on_arc call normalize_angle, ChordFrame::at calls math::sin, tessellate_bulge calls math::acos and checked_ceil_to_size. | Confirmed at 42, 518 and 527. | VERIFIED | EV:SOURCE nscad/src/geometry/Geometry.cpp:42 EV:SOURCE nscad/src/geometry/Geometry.cpp:518 EV:SOURCE nscad/src/geometry/Geometry.cpp:527 |
| SRC: internal.md:460 - angle calls math::atan2 and bulge_arc calls math::atan. | Confirmed at 197 and 349. | VERIFIED | EV:SOURCE nscad/src/geometry/Geometry.cpp:197 EV:SOURCE nscad/src/geometry/Geometry.cpp:349 |
| SRC: internal.md:464 - std::fmod is used at the radian reduction. | Confirmed at 201. | VERIFIED | EV:SOURCE nscad/src/geometry/Geometry.cpp:201 |
| SRC: internal.md:466 - std::sqrt is used at the chord length, the line direction norm, the stable half-chord and the cancelled circle half-chord. | Confirmed at 342, 577, 583 and 629. | VERIFIED | EV:SOURCE nscad/src/geometry/Geometry.cpp:342 EV:SOURCE nscad/src/geometry/Geometry.cpp:577 EV:SOURCE nscad/src/geometry/Geometry.cpp:583 EV:SOURCE nscad/src/geometry/Geometry.cpp:629 |
| SRC: internal.md:468 - math::sin, math::atan, math::atan2 and math::acos are kernel functions and the NaN drop in F8 is std::min/std::max. | Confirmed. | VERIFIED | EV:SOURCE nscad/src/geometry/Geometry.cpp:42 EV:SOURCE nscad/src/geometry/Geometry.cpp:173 EV:SOURCE nscad/src/geometry/Geometry.cpp:197 |

### Copy sweep

| Claim of internal.md | My check | Verdict | Evidence |
|---|---|---|---|
| SRC: internal.md:370 - the F1 product is at Geometry.cpp:99 and :125. | Confirmed. | VERIFIED | EV:SOURCE nscad/src/geometry/Geometry.cpp:99 EV:SOURCE nscad/src/geometry/Geometry.cpp:125 |
| SRC: internal.md:371 - Geometry.cpp:157 uses the complement test and is not the same defect. | Confirmed. | VERIFIED | EV:SOURCE nscad/src/geometry/Geometry.cpp:157 |
| internal.md:372 - the F1 product at EditTrim.cpp:112 is unreachable because the function is inside the anonymous namespace that starts at line 87. | The namespace is anonymous from line 87, but add_line_hit is called at EditTrim.cpp:213, so the copy is live production code, not unreachable. | CONTRADICTED | EV:SOURCE nscad/src/edit/EditTrim.cpp:87 EV:SOURCE nscad/src/edit/EditTrim.cpp:106-113 EV:SOURCE nscad/src/edit/EditTrim.cpp:213 |
| SRC: internal.md:373 - BlockMath.cpp:79 and :99 are a scale difference, not a 2D cross. | Confirmed. | VERIFIED | EV:SOURCE nscad/src/block/BlockMath.cpp:78-79 EV:SOURCE nscad/src/block/BlockMath.cpp:99 |
| SRC: internal.md:374 - OffsetRings.cpp:523 compares the cross with the bare tolerance. | Confirmed. | VERIFIED | EV:SOURCE nscad/src/polygon/OffsetRings.cpp:523 |
| SRC: internal.md:375-376 - PolygonOffset.cpp:63 uses one scale factor and :69 widens an epsilon. | Confirmed. | VERIFIED | EV:SOURCE nscad/src/polygon/PolygonOffset.cpp:63 EV:SOURCE nscad/src/polygon/PolygonOffset.cpp:69 |
| SRC: internal.md:377 - Selection.cpp:415 is a relative shear test. | Confirmed. | VERIFIED | EV:SOURCE nscad/src/selection/Selection.cpp:413-417 |
| SRC: internal.md:378 - policy.hpp:33 defines the constant. | Confirmed. | VERIFIED | EV:SOURCE nscad/include/nscad/policy.hpp:33 |
| SRC: internal.md:379 - Geometry.cpp:133-134 is the only 1.0+GEOMETRIC_EPS window. | Confirmed. | VERIFIED | EV:SOURCE nscad/src/geometry/Geometry.cpp:133-134 |
| SRC: internal.md:380 - EditTrim.cpp:119, :222 and :458 call param_on_segment. | Confirmed. | VERIFIED | EV:SOURCE nscad/src/edit/EditTrim.cpp:119 EV:SOURCE nscad/src/edit/EditTrim.cpp:222 EV:SOURCE nscad/src/edit/EditTrim.cpp:458 |
| SRC: internal.md:381 - PolygonOffset.cpp:413 is -1+GEOMETRIC_EPS on a normal dot product. | Confirmed. | VERIFIED | EV:SOURCE nscad/src/polygon/PolygonOffset.cpp:411-415 |
| SRC: internal.md:382 - Geometry.cpp:624 is the only r1*r1-a*a hit. | Confirmed. | VERIFIED | EV:SOURCE nscad/src/geometry/Geometry.cpp:624 |
| SRC: internal.md:383 - Geometry.cpp:583 is the stable sibling. | Confirmed and measured on the near-tangent. | VERIFIED | EV:SOURCE nscad/src/geometry/Geometry.cpp:583 EV:MEASURED evidence/gv_circle-O0.txt:15 |
| SRC: internal.md:384 - Geometry.cpp:557 is the fixed ANGLE_EPS span test. | Confirmed. | VERIFIED | EV:SOURCE nscad/src/geometry/Geometry.cpp:557 |
| internal.md:385 - the fixed ANGLE_EPS span test at SnapEngine.cpp:583-591 is unreachable because it is inside the anonymous namespace from line 577. | The namespace is anonymous from line 577, but angle_on_ccw_arc is called at SnapEngine.cpp:655 and SnapEngine.cpp:677, so the copy is live production code. | CONTRADICTED | EV:SOURCE nscad/src/snap/SnapEngine.cpp:577 EV:SOURCE nscad/src/snap/SnapEngine.cpp:583-591 EV:SOURCE nscad/src/snap/SnapEngine.cpp:655 EV:SOURCE nscad/src/snap/SnapEngine.cpp:677 |
| SRC: internal.md:386 - EditTrim.cpp:253 calls is_angle_on_arc while the file's own slack uses arc_angle_tol at :139. | Confirmed. | VERIFIED | EV:SOURCE nscad/src/edit/EditTrim.cpp:253 EV:SOURCE nscad/src/edit/EditTrim.cpp:139 |
| SRC: internal.md:387 - bulge_to_arc has no other production caller. | The index reports 0 callers. | VERIFIED | EV:SOURCE nscad/include/nscad/geometry.hpp:516 |
| SRC: internal.md:388-389 - Geometry.cpp:201 is the only radian fmod and TrigSinCos.cpp:64 is degrees modulo 360. | Confirmed. | VERIFIED | EV:SOURCE nscad/src/geometry/Geometry.cpp:201 EV:SOURCE nscad/src/math/TrigSinCos.cpp:64 |
| SRC: internal.md:390-391 - clip_line_to_box has no corner check and corners_finite is not called. | Confirmed. | VERIFIED | EV:SOURCE nscad/src/geometry/Geometry.cpp:209-216 EV:SOURCE nscad/src/geometry/Bounds.cpp:13-16 |
| SRC: internal.md:392 - Geometry.cpp:173-174 is the min/max of the segment parameters. | Confirmed. | VERIFIED | EV:SOURCE nscad/src/geometry/Geometry.cpp:173-174 |
| SRC: internal.md:393-394 - the in-file caller of closest_point_on_segment returns Inf and the boolean sibling has a different NaN shape. | Confirmed for the caller; the sibling helper exists at polygon_boolean_internal.hpp:48. | VERIFIED | EV:SOURCE nscad/src/geometry/Geometry.cpp:83 EV:SOURCE nscad/src/internal/polygon_boolean_internal.hpp:48 |
| SRC: internal.md:395-397 - Geometry.cpp:197 is the signed-zero atan2, :262-268 is the overflow identity and :514-519 is the dtheta fallback. | Confirmed. | VERIFIED | EV:SOURCE nscad/src/geometry/Geometry.cpp:196-197 EV:SOURCE nscad/src/geometry/Geometry.cpp:262-268 EV:SOURCE nscad/src/geometry/Geometry.cpp:514-519 |

## Coverage sweep

I listed the public surface of the unit myself from nscad/include/nscad/geometry.hpp:421-528 and from
query_index, then compared it with the per-argument checklist of internal.md:200-281. I checked all
96 checklist rows and all 10 output-parameter rows. The gaps below are the ones I found; in this
table the verdict column means that the verifier measured the class on the base commit, not that an
internal claim was confirmed.

Gap type 1: eight public functions have no p2 row at all, although p2 is an input argument of every
one of them (bulge_kind at internal.md:259 does have one). Base p1 is (0,0) and bulge is 1.0.

| function | argument | class | internal.md line | measured result | verdict | evidence |
|---|---|---|---|---|---|---|
| is_arc_bulge | p2 | NaN | no row in internal.md (lines 261-262 hold p1 and bulge only) | 0 | VERIFIED | EV:MEASURED evidence/gv_gap-O0.txt:13 |
| bulge_midpoint | p2 | NaN | no row in internal.md (lines 263-264 hold p1 and bulge only) | (nan, nan) | VERIFIED | EV:MEASURED evidence/gv_gap-O0.txt:14 |
| bulge_segment_length | p2 | NaN | no row in internal.md (lines 265 hold p1 and bulge only) | nan | VERIFIED | EV:MEASURED evidence/gv_gap-O0.txt:15 |
| bulge_segment_area | p2 | NaN | no row in internal.md (lines 266 hold p1 and bulge only) | 0 | VERIFIED | EV:MEASURED evidence/gv_gap-O0.txt:16 |
| bulge_arc | p2 | NaN | no row in internal.md (lines 267-268 hold p1 and bulge only) | false, out kept at 7.25 | VERIFIED | EV:MEASURED evidence/gv_gap-O0.txt:17 |
| bulge_to_arc | p2 | NaN | no row in internal.md (lines 269-270 hold p1 and bulge only) | false, all four kept at 7.25 | VERIFIED | EV:MEASURED evidence/gv_gap-O0.txt:18 |
| arc_segment_bounds | p2 | NaN | no row in internal.md (lines 271-272 hold p1 and bulge only) | empty box | VERIFIED | EV:MEASURED evidence/gv_gap-O0.txt:19 |
| tessellate_bulge | p2 | NaN | no row in internal.md (lines 273-275 hold p1 and bulge only) | n=2, (0,0) and (nan, nan) | VERIFIED | EV:MEASURED evidence/gv_gap-O0.txt:20 |
| is_arc_bulge | p2 | +/-Inf | no row in internal.md (lines 261-262 hold p1 and bulge only) | 0 / 0 | VERIFIED | EV:MEASURED evidence/gv_gap-O0.txt:21 EV:MEASURED evidence/gv_gap-O0.txt:29 |
| bulge_midpoint | p2 | +/-Inf | no row in internal.md (lines 263-264 hold p1 and bulge only) | (inf, 0) / (-inf, 0) | VERIFIED | EV:MEASURED evidence/gv_gap-O0.txt:22 EV:MEASURED evidence/gv_gap-O0.txt:30 |
| bulge_segment_length | p2 | +/-Inf | no row in internal.md (lines 265 hold p1 and bulge only) | inf / inf | VERIFIED | EV:MEASURED evidence/gv_gap-O0.txt:23 EV:MEASURED evidence/gv_gap-O0.txt:31 |
| bulge_segment_area | p2 | +/-Inf | no row in internal.md (lines 266 hold p1 and bulge only) | 0 / 0 | VERIFIED | EV:MEASURED evidence/gv_gap-O0.txt:24 EV:MEASURED evidence/gv_gap-O0.txt:32 |
| bulge_arc | p2 | +/-Inf | no row in internal.md (lines 267-268 hold p1 and bulge only) | false / false, out kept | VERIFIED | EV:MEASURED evidence/gv_gap-O0.txt:25 EV:MEASURED evidence/gv_gap-O0.txt:33 |
| bulge_to_arc | p2 | +/-Inf | no row in internal.md (lines 269-270 hold p1 and bulge only) | false / false, all four kept | VERIFIED | EV:MEASURED evidence/gv_gap-O0.txt:26 EV:MEASURED evidence/gv_gap-O0.txt:34 |
| arc_segment_bounds | p2 | +/-Inf | no row in internal.md (lines 271-272 hold p1 and bulge only) | empty / empty | VERIFIED | EV:MEASURED evidence/gv_gap-O0.txt:27 EV:MEASURED evidence/gv_gap-O0.txt:35 |
| tessellate_bulge | p2 | +/-Inf | no row in internal.md (lines 273-275 hold p1 and bulge only) | n=2 / n=2, ends carry the Inf | VERIFIED | EV:MEASURED evidence/gv_gap-O0.txt:28 EV:MEASURED evidence/gv_gap-O0.txt:36 |
| is_arc_bulge | p2 | +/-0 | no row in internal.md (lines 261-262 hold p1 and bulge only) | 0 / 0 | VERIFIED | EV:MEASURED evidence/gv_gap-O0.txt:37 EV:MEASURED evidence/gv_gap-O0.txt:45 |
| bulge_midpoint | p2 | +/-0 | no row in internal.md (lines 263-264 hold p1 and bulge only) | (0,0) / (0,0) | VERIFIED | EV:MEASURED evidence/gv_gap-O0.txt:38 EV:MEASURED evidence/gv_gap-O0.txt:46 |
| bulge_segment_length | p2 | +/-0 | no row in internal.md (lines 265 hold p1 and bulge only) | 0 / 0 | VERIFIED | EV:MEASURED evidence/gv_gap-O0.txt:39 EV:MEASURED evidence/gv_gap-O0.txt:47 |
| bulge_segment_area | p2 | +/-0 | no row in internal.md (lines 266 hold p1 and bulge only) | 0 / 0 | VERIFIED | EV:MEASURED evidence/gv_gap-O0.txt:40 EV:MEASURED evidence/gv_gap-O0.txt:48 |
| bulge_arc | p2 | +/-0 | no row in internal.md (lines 267-268 hold p1 and bulge only) | false / false, out kept | VERIFIED | EV:MEASURED evidence/gv_gap-O0.txt:41 EV:MEASURED evidence/gv_gap-O0.txt:49 |
| bulge_to_arc | p2 | +/-0 | no row in internal.md (lines 269-270 hold p1 and bulge only) | false / false, all four kept | VERIFIED | EV:MEASURED evidence/gv_gap-O0.txt:42 EV:MEASURED evidence/gv_gap-O0.txt:50 |
| arc_segment_bounds | p2 | +/-0 | no row in internal.md (lines 271-272 hold p1 and bulge only) | not empty, (0,0)-(0,0) both | VERIFIED | EV:MEASURED evidence/gv_gap-O0.txt:43 EV:MEASURED evidence/gv_gap-O0.txt:51 |
| tessellate_bulge | p2 | +/-0 | no row in internal.md (lines 273-275 hold p1 and bulge only) | n=2 / n=2, second point -0 | VERIFIED | EV:MEASURED evidence/gv_gap-O0.txt:44 EV:MEASURED evidence/gv_gap-O0.txt:52 |
| is_arc_bulge | p2 | negative | no row in internal.md (lines 261-262 hold p1 and bulge only) | 1 | VERIFIED | EV:MEASURED evidence/gv_gap-O0.txt:53 |
| bulge_midpoint | p2 | negative | no row in internal.md (lines 263-264 hold p1 and bulge only) | (-0.5, 0.5) | VERIFIED | EV:MEASURED evidence/gv_gap-O0.txt:54 |
| bulge_segment_length | p2 | negative | no row in internal.md (lines 265 hold p1 and bulge only) | 1.5707963267948966 | VERIFIED | EV:MEASURED evidence/gv_gap-O0.txt:55 |
| bulge_segment_area | p2 | negative | no row in internal.md (lines 266 hold p1 and bulge only) | 0.39269908169872414 | VERIFIED | EV:MEASURED evidence/gv_gap-O0.txt:56 |
| bulge_arc | p2 | negative | no row in internal.md (lines 267-268 hold p1 and bulge only) | true, center (-0.5,0), radius 0.5 | VERIFIED | EV:MEASURED evidence/gv_gap-O0.txt:57 |
| bulge_to_arc | p2 | negative | no row in internal.md (lines 269-270 hold p1 and bulge only) | true, start 0, end 3.1415926535897931 | VERIFIED | EV:MEASURED evidence/gv_gap-O0.txt:58 |
| arc_segment_bounds | p2 | negative | no row in internal.md (lines 271-272 hold p1 and bulge only) | not empty, min (-1,0) max (0,0.5) | VERIFIED | EV:MEASURED evidence/gv_gap-O0.txt:59 |
| tessellate_bulge | p2 | negative | no row in internal.md (lines 273-275 hold p1 and bulge only) | n=9, (0,0) to (-1,0) | VERIFIED | EV:MEASURED evidence/gv_gap-O0.txt:60 |
| is_arc_bulge | p2 | swap/reversed | no row in internal.md (lines 261-262 hold p1 and bulge only) | 1 | VERIFIED | EV:MEASURED evidence/gv_gap-O0.txt:61 |
| bulge_midpoint | p2 | swap/reversed | no row in internal.md (lines 263-264 hold p1 and bulge only) | (0.5, 0.5) | VERIFIED | EV:MEASURED evidence/gv_gap-O0.txt:62 |
| bulge_segment_length | p2 | swap/reversed | no row in internal.md (lines 265 hold p1 and bulge only) | 1.5707963267948966 | VERIFIED | EV:MEASURED evidence/gv_gap-O0.txt:63 |
| bulge_segment_area | p2 | swap/reversed | no row in internal.md (lines 266 hold p1 and bulge only) | 0.39269908169872414 | VERIFIED | EV:MEASURED evidence/gv_gap-O0.txt:64 |
| bulge_arc | p2 | swap/reversed | no row in internal.md (lines 267-268 hold p1 and bulge only) | true, center (0.5,0), radius 0.5 | VERIFIED | EV:MEASURED evidence/gv_gap-O0.txt:65 |
| bulge_to_arc | p2 | swap/reversed | no row in internal.md (lines 269-270 hold p1 and bulge only) | true, start 0, end 3.1415926535897931 | VERIFIED | EV:MEASURED evidence/gv_gap-O0.txt:66 |
| arc_segment_bounds | p2 | swap/reversed | no row in internal.md (lines 271-272 hold p1 and bulge only) | not empty, min (0,0) max (1,0.5) | VERIFIED | EV:MEASURED evidence/gv_gap-O0.txt:67 |
| tessellate_bulge | p2 | swap/reversed | no row in internal.md (lines 273-275 hold p1 and bulge only) | n=9, (1,0) to (0,0) | VERIFIED | EV:MEASURED evidence/gv_gap-O0.txt:68 |
| is_arc_bulge | p2 | sizes | no row in internal.md (lines 261-262 hold p1 and bulge only) | 1 / 1 | VERIFIED | EV:MEASURED evidence/gv_gap-O0.txt:69 EV:MEASURED evidence/gv_gap-O0.txt:77 |
| bulge_midpoint | p2 | sizes | no row in internal.md (lines 263-264 hold p1 and bulge only) | (1,-1) / (0.0005,-0.0005) | VERIFIED | EV:MEASURED evidence/gv_gap-O0.txt:70 EV:MEASURED evidence/gv_gap-O0.txt:78 |
| bulge_segment_length | p2 | sizes | no row in internal.md (lines 265 hold p1 and bulge only) | 3.1415926535897931 / 0.0015707963267948967 | VERIFIED | EV:MEASURED evidence/gv_gap-O0.txt:71 EV:MEASURED evidence/gv_gap-O0.txt:79 |
| bulge_segment_area | p2 | sizes | no row in internal.md (lines 266 hold p1 and bulge only) | 1.5707963267948966 / 3.9269908169872411e-07 | VERIFIED | EV:MEASURED evidence/gv_gap-O0.txt:72 EV:MEASURED evidence/gv_gap-O0.txt:80 |
| bulge_arc | p2 | sizes | no row in internal.md (lines 267-268 hold p1 and bulge only) | true, radius 1 / true, radius 0.0005 | VERIFIED | EV:MEASURED evidence/gv_gap-O0.txt:73 EV:MEASURED evidence/gv_gap-O0.txt:81 |
| bulge_to_arc | p2 | sizes | no row in internal.md (lines 269-270 hold p1 and bulge only) | true, start pi end 0 both | VERIFIED | EV:MEASURED evidence/gv_gap-O0.txt:74 EV:MEASURED evidence/gv_gap-O0.txt:82 |
| arc_segment_bounds | p2 | sizes | no row in internal.md (lines 271-272 hold p1 and bulge only) | not empty both | VERIFIED | EV:MEASURED evidence/gv_gap-O0.txt:75 EV:MEASURED evidence/gv_gap-O0.txt:83 |
| tessellate_bulge | p2 | sizes | no row in internal.md (lines 273-275 hold p1 and bulge only) | n=13 / n=17 | VERIFIED | EV:MEASURED evidence/gv_gap-O0.txt:76 EV:MEASURED evidence/gv_gap-O0.txt:84 |
| is_arc_bulge | p2 | MAX_COORDINATE/sub-EPS | no row in internal.md (lines 261-262 hold p1 and bulge only) | 1 / 0 | VERIFIED | EV:MEASURED evidence/gv_gap-O0.txt:85 EV:MEASURED evidence/gv_gap-O0.txt:93 |
| bulge_midpoint | p2 | MAX_COORDINATE/sub-EPS | no row in internal.md (lines 263-264 hold p1 and bulge only) | (50000000,-50000000) / (5e-10, 0) | VERIFIED | EV:MEASURED evidence/gv_gap-O0.txt:86 EV:MEASURED evidence/gv_gap-O0.txt:94 |
| bulge_segment_length | p2 | MAX_COORDINATE/sub-EPS | no row in internal.md (lines 265 hold p1 and bulge only) | 157079632.67948964 / 1e-9 | VERIFIED | EV:MEASURED evidence/gv_gap-O0.txt:87 EV:MEASURED evidence/gv_gap-O0.txt:95 |
| bulge_segment_area | p2 | MAX_COORDINATE/sub-EPS | no row in internal.md (lines 266 hold p1 and bulge only) | 3926990816987241.5 / 0 | VERIFIED | EV:MEASURED evidence/gv_gap-O0.txt:88 EV:MEASURED evidence/gv_gap-O0.txt:96 |
| bulge_arc | p2 | MAX_COORDINATE/sub-EPS | no row in internal.md (lines 267-268 hold p1 and bulge only) | true, radius 50000000 / false, out kept | VERIFIED | EV:MEASURED evidence/gv_gap-O0.txt:89 EV:MEASURED evidence/gv_gap-O0.txt:97 |
| bulge_to_arc | p2 | MAX_COORDINATE/sub-EPS | no row in internal.md (lines 269-270 hold p1 and bulge only) | true, start pi end 0 / false, all four kept | VERIFIED | EV:MEASURED evidence/gv_gap-O0.txt:90 EV:MEASURED evidence/gv_gap-O0.txt:98 |
| arc_segment_bounds | p2 | MAX_COORDINATE/sub-EPS | no row in internal.md (lines 271-272 hold p1 and bulge only) | not empty, min (0,-50000000) max (100000000,0) / not empty, max (1e-9,0) | VERIFIED | EV:MEASURED evidence/gv_gap-O0.txt:91 EV:MEASURED evidence/gv_gap-O0.txt:99 |
| tessellate_bulge | p2 | MAX_COORDINATE/sub-EPS | no row in internal.md (lines 273-275 hold p1 and bulge only) | n=257 (cap) / n=2 | VERIFIED | EV:MEASURED evidence/gv_gap-O0.txt:92 EV:MEASURED evidence/gv_gap-O0.txt:100 |

Gap type 2: classes marked N/A although they apply.

| function | argument | class | internal.md line | measured result | verdict | evidence |
|---|---|---|---|---|---|---|
| offset_polygon_variable | edge_insets | +/-Inf | internal.md:240 marks it N/A | returns 0 vertices (empty) | VERIFIED | EV:MEASURED evidence/gv_gap-O0.txt:101 |
| offset_polygon_variable | polygon | +/-0 | internal.md:239 marks it N/A | returns 4 vertices | VERIFIED | EV:MEASURED evidence/gv_gap2-O0.txt:27 |
| offset_polygon_variable | polygon | negative | internal.md:239 marks it N/A | returns 4 vertices, first (0.099999999999999978, -0.10000000000000001) | VERIFIED | EV:MEASURED evidence/gv_gap2-O0.txt:28 |
| bulge_ring_signed_area | pts | NaN | internal.md:276 marks it N/A | area nan | VERIFIED | EV:MEASURED evidence/gv_gap-O0.txt:103 |
| bulge_ring_signed_area | pts | +/-Inf | internal.md:276 marks it N/A | area nan / nan | VERIFIED | EV:MEASURED evidence/gv_gap2-O0.txt:13-14 |
| bulge_ring_signed_area | pts | +/-0 | internal.md:276 marks it N/A | area 0 | VERIFIED | EV:MEASURED evidence/gv_gap2-O0.txt:15 |
| bulge_ring_signed_area | pts | negative | internal.md:276 marks it N/A | area -0.5 | VERIFIED | EV:MEASURED evidence/gv_gap2-O0.txt:16 |
| bulge_ring_signed_area | pts | MAX_COORDINATE | internal.md:276 marks it N/A | area 5000000000000000 | VERIFIED | EV:MEASURED evidence/gv_gap2-O0.txt:17 |
| tessellate_polyline | pts | NaN | internal.md:278 marks it N/A | 10 points, last x nan | VERIFIED | EV:MEASURED evidence/gv_gap-O0.txt:105 |
| tessellate_polyline | pts | +/-Inf | internal.md:278 marks it N/A | 10 points, last (inf, 1) / (-inf, 1) | VERIFIED | EV:MEASURED evidence/gv_gap2-O0.txt:18-19 |
| tessellate_polyline | pts | +/-0 | internal.md:278 marks it N/A | 10 points, last (-0, -0) | VERIFIED | EV:MEASURED evidence/gv_gap2-O0.txt:20 |
| tessellate_polyline | pts | negative | internal.md:278 marks it N/A | 10 points, last (-1, -1) | VERIFIED | EV:MEASURED evidence/gv_gap2-O0.txt:21 |
| tessellate_polyline | pts | MAX_COORDINATE | internal.md:278 marks it N/A | 258 points, last (0, 100000000) | VERIFIED | EV:MEASURED evidence/gv_gap2-O0.txt:22 |
| tessellate_polyline | bulges | NaN | internal.md:279 marks it N/A | 2 points (the chord) | VERIFIED | EV:MEASURED evidence/gv_gap-O0.txt:106 |
| tessellate_polyline | bulges | +/-Inf | internal.md:279 marks it N/A | 2 points / 2 points | VERIFIED | EV:MEASURED evidence/gv_gap2-O0.txt:23-24 |
| tessellate_polyline | bulges | +/-0 | internal.md:279 marks it N/A | 2 points / 2 points | VERIFIED | EV:MEASURED evidence/gv_gap2-O0.txt:25-26 |

The remaining N/A cells of internal.md:200-281 are legitimate: a bool argument, a span with no pair
swap, a radius or an error bound that is unsigned, and a sign convention that belongs to the bulge
argument. No output-parameter row cites a single level while the two levels differ, because every
probe of this unit is IDENTICAL at -O0 and -O2.

## Discrepancies found against internal.md

1. internal.md:348 and internal.md:161 state that the accepted angle lies 1.05 m past the arc end at
   r=1e8. The overshoot past the end is 0.5*ANGLE_EPS = 5e-10 rad, which is 0.05 m; 1.05 m is the
   arc distance from the arc start. The defect itself (the fixed ANGLE_EPS wedge) stands.
2. internal.md:189 states that bulge_ring_signed_area returns 0 for fewer than 3 points. The guard is
   n < 2 and a two-point ring with bulges returns a non-zero area.
3. internal.md:372 and internal.md:385 classify the EditTrim.cpp:112 and SnapEngine.cpp:583-591 copies
   as unreachable. Both are file-local but live: add_line_hit is called at EditTrim.cpp:213 and
   angle_on_ccw_arc at SnapEngine.cpp:655 and :677. Tree-3.2 requires every live copy to be listed.
4. internal.md:444 cites Geometry.cpp:674 for the second is_angle_on_arc call; the call is at 675 and
   674 is the atan2 line above it. No effect on the claim.
5. internal.md:191 cites Geometry.cpp:457-458 for the arc_segment_bounds non-finite gate; the gate is
   at 459-461 and 457-458 are the signature and its comment. No effect on the claim.

## Not verified

- The exact input of internal.md:364 (R=100000000.0625, 5 points, sagitta 0.0078125) was not
  reproduced; the same class of arc was measured on my own input instead.
- internal.md:164 (the boolean-module sibling closest_on_segment returns (nan, 0) for a NaN query)
  was not re-measured; the helper is header-only and the claim is about a different module.
- The per-argument checklist rows of internal.md:202-257 were checked for structure and cited
  ranges, not re-measured cell by cell; the classes that matter for the findings and the gaps above
  were measured by my own probes.
