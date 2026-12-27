# Verification: ga-tessellate-curves

## Scope

Independent Phase 2 verification of the staged internal audit of unit ga-tessellate-curves
(input directory audits/ga-tessellate-curves/6cc6630, kernel commit 6cc66309055ed015e3e8ff2c27e7256fd24ae6bd).
The verifier read internal.md, passes/<id>/report.md, passes/probe-matrix/b1..b6/cells.md,
tables/cells.tsv, tables/batches.tsv, na-justified.md, reproduce.md and the cited nscad/ line
ranges, and wrote its own probe drivers. research.md was not opened. No file under NSCAD_WIKI,
nscad/ or the input directory was modified; the only new files are this report and the
evidence written by scripts/run_probe.py and scripts/ref_oracle.py into
audits/ga-tessellate-curves/6cc6630/evidence.

Driver independence: the verifier drivers are /tmp/vf_gtc_core.cpp
(sha256=c4f0fc81344735bb72600423272c167a423a85d7c78ba507aa278837283ab5bc),
/tmp/vf_gtc_callers.cpp (sha256=d1e9d615821d98922545f91d8958f5f5ea8a22bb666a3ffe406b383d9284e9b6),
/tmp/vf_gtc_cells.cpp and /tmp/vf_gtc_lines.cpp. None of these hashes equals any driver hash
cited in internal.md or in any pass report.

## Commands

Probe: python3 scripts/run_probe.py --driver /tmp/vf_gtc_core.cpp --evidence-dir audits/ga-tessellate-curves/6cc6630/evidence --name vf_gtc_core
Probe: python3 scripts/run_probe.py --driver /tmp/vf_gtc_callers.cpp --evidence-dir audits/ga-tessellate-curves/6cc6630/evidence --name vf_gtc_callers
Probe: python3 scripts/run_probe.py --driver /tmp/vf_gtc_cells.cpp --evidence-dir audits/ga-tessellate-curves/6cc6630/evidence --name vf_gtc_cells
Probe: python3 scripts/run_probe.py --driver /tmp/vf_gtc_lines.cpp --evidence-dir audits/ga-tessellate-curves/6cc6630/evidence --name vf_gtc_lines
Oracle: python3 scripts/ref_oracle.py --spec /tmp/vf_gtc_oracle.json --evidence-dir audits/ga-tessellate-curves/6cc6630/evidence --name vf_gtc_oracle
Replay (exploration only, never cited): python3 scripts/run_probe.py --driver audits/ga-tessellate-curves/6cc6630/evidence/src/gtc_b5_matrix.cpp --evidence-dir /tmp/vf-gtc-replay --name replay_b5
Self-check: python3 scripts/evidence_check.py --kind verify audits/ga-tessellate-curves/6cc6630/verify.md

All four verifier probes printed IDENTICAL bodies at -O0 and -O2. The oracle printed 2 cases,
9 WITHIN, 0 OUTSIDE, 0 MATCH, 0 MISMATCH.

## Verdicts

| finding | claim | verdict | evidence |
|---|---|---|---|
| probe-matrix:F-1 | F03.pts.C1 and F03.pts.C2: tessellate_polyline returns a 2-point result that carries the NaN or +/-Inf vertex coordinate instead of rejecting the input (internal.md:34-35, passes/probe-matrix/b2/cells.md:7-8, nscad/src/geometry/Geometry.cpp:675-677) | VERIFIED | EV:MEASURED evidence/vf_gtc_core-O0.txt:28-31 EV:MEASURED evidence/vf_gtc_cells-O0.txt:19-22 EV:SOURCE nscad/src/geometry/Geometry.cpp:675-677 |
| probe-matrix:F-1 | F05.p1.C1, F05.p1.C2, F05.p2.C1 and F05.p2.C2: tessellate_bulge returns the chord {p1, p2} with the non-finite coordinate inside it (internal.md:42-45, passes/probe-matrix/b3/cells.md:7-8, nscad/src/geometry/Geometry.cpp:726-743) | VERIFIED | EV:MEASURED evidence/vf_gtc_core-O0.txt:15-19 EV:MEASURED evidence/vf_gtc_cells-O0.txt:23-26 EV:SOURCE nscad/src/geometry/Geometry.cpp:726-743 |
| probe-matrix:F-2 | F03.bulges.C1 and F03.bulges.C2: a NaN or +/-Inf bulge on the open unit span returns the finite 2-point chord (0,0)-(2,0) (internal.md:36-37, passes/probe-matrix/b2/cells.md:14-15, nscad/include/nscad/geometry.hpp:613-615) | VERIFIED | EV:MEASURED evidence/vf_gtc_core-O0.txt:32-34 EV:MEASURED evidence/vf_gtc_core-O0.txt:20-22 EV:SOURCE nscad/include/nscad/geometry.hpp:613-615 |
| probe-matrix:F-3 | F03.C11: an excess NaN, +Inf or -Inf bulge past the vertex count keeps the 13-point tessellation of the open two-point span (internal.md:38, passes/probe-matrix/b2/cells.md:38, nscad/src/geometry/Geometry.cpp:672-674) | VERIFIED | EV:MEASURED evidence/vf_gtc_cells-O0.txt:14-17 EV:MEASURED evidence/vf_gtc_core-O0.txt:39-41 EV:SOURCE nscad/src/geometry/Geometry.cpp:672-674 |
| probe-matrix:F-4 | F04.bulge.C1 and F04.bulge.C2: arc_segment_bounds on a NaN, +Inf or -Inf bulge with finite endpoints returns the non-empty chord box min (0,0) max (2,0) (internal.md:40-41, passes/probe-matrix/b2/cells.md:55-56, nscad/src/geometry/Geometry.cpp:698-702) | VERIFIED | EV:MEASURED evidence/vf_gtc_core-O0.txt:47-49 EV:MEASURED evidence/vf_gtc_core-O0.txt:20-22 EV:SOURCE nscad/src/geometry/Geometry.cpp:698-702 |
| probe-matrix:F-5 | F04.p2.C5: a DBL_MAX, 1e8 or denormal p2 with bulge 1 returns a non-empty box whose max x is the endpoint (internal.md:39, passes/probe-matrix/b2/cells.md:52, nscad/src/geometry/Geometry.cpp:693-703) | VERIFIED | EV:MEASURED evidence/vf_gtc_core-O0.txt:52 EV:MEASURED evidence/vf_gtc_cells-O0.txt:28-30 EV:SOURCE nscad/src/geometry/Geometry.cpp:693-703 |
| probe-matrix:F-1 | F07.C12: intersect_line_circle with DBL_MAX endpoints returns false, sets out_count 0 and writes out_i1 as (nan,nan) while out_i2 keeps its seed (internal.md:46, passes/probe-matrix/b4/cells.md:60, nscad/src/geometry/Geometry.cpp:820-833) | VERIFIED | EV:MEASURED evidence/vf_gtc_core-O0.txt:57 EV:MEASURED evidence/vf_gtc_core-O0.txt:55-56 EV:SOURCE nscad/src/geometry/Geometry.cpp:820-833 |
| probe-matrix:F-2 | F07.C13: aliasing out_i1 with out_i2 keeps out_count 2 while the single object holds the second hit (1,0) (internal.md:47, passes/probe-matrix/b4/cells.md:61, nscad/src/geometry/Geometry.cpp:828-830) | VERIFIED | EV:MEASURED evidence/vf_gtc_core-O0.txt:59 EV:MEASURED evidence/vf_gtc_core-O0.txt:54 EV:SOURCE nscad/src/geometry/Geometry.cpp:828-830 |
| probe-matrix:F-1 | F08.C12: intersect_circle_circle with radii DBL_MAX returns false, sets out_count 0 and writes out_i1 as (nan,nan) while out_i2 keeps its seed (internal.md:48, passes/probe-matrix/b5/cells.md:60, nscad/src/geometry/Geometry.cpp:866-883) | VERIFIED | EV:MEASURED evidence/vf_gtc_core-O0.txt:73 EV:MEASURED evidence/vf_gtc_core-O0.txt:72 EV:SOURCE nscad/src/geometry/Geometry.cpp:866-883 |
| probe-matrix:F-2 | F08.C13: aliasing out_i1 with out_i2 keeps out_count 2 while the single object holds the second hit (0.5,-0.8660254037844386) (internal.md:49, passes/probe-matrix/b5/cells.md:61, nscad/src/geometry/Geometry.cpp:877-879) | VERIFIED | EV:MEASURED evidence/vf_gtc_core-O0.txt:75 EV:REFERENCE evidence/vf_gtc_oracle.ref.txt:14-17 EV:SOURCE nscad/src/geometry/Geometry.cpp:877-879 |
| siblings:F-1 | tessellate_polyline with a NaN first vertex on (nan,0)-(2,0) bulge 1 returns 2 points with nan x, while arc_segment_bounds returns an empty box and bulge_midpoint returns nan (internal.md:50, internal.md:55, passes/siblings/report.md:18, passes/siblings/report.md:44, nscad/src/geometry/Geometry.cpp:675-677) | VERIFIED | EV:MEASURED evidence/vf_gtc_core-O0.txt:15 EV:MEASURED evidence/vf_gtc_core-O0.txt:28 EV:SOURCE nscad/src/geometry/Geometry.cpp:675-677 |
| siblings:F-2 | tessellate_polyline on the closed square with four finite bulges plus an excess NaN, +Inf or -Inf bulge keeps the 15-point tessellation while bulge_ring_signed_area returns nan on the same span (internal.md:51, internal.md:56, passes/siblings/report.md:18, passes/siblings/report.md:45, nscad/src/geometry/Geometry.cpp:672-674) | VERIFIED | EV:MEASURED evidence/vf_gtc_core-O0.txt:36 EV:MEASURED evidence/vf_gtc_core-O0.txt:39-41 EV:SOURCE nscad/src/geometry/Geometry.cpp:672-674 |
| siblings:F-3 | arc_segment_bounds on a NaN bulge with finite endpoints (0,0)-(2,0) returns the chord box min (0,0) max (2,0) while bulge_kind is Degenerate, bulge_arc fails and bulge_midpoint returns nan; the unit semicircle box is min (0,-1) max (2,0) and a 1e-7 bulge is Straight with min y 0 (internal.md:52, internal.md:57, passes/siblings/report.md:19, passes/siblings/report.md:46, nscad/src/geometry/Geometry.cpp:698-702) | VERIFIED | EV:MEASURED evidence/vf_gtc_core-O0.txt:20 EV:MEASURED evidence/vf_gtc_core-O0.txt:14 EV:MEASURED evidence/vf_gtc_core-O0.txt:25 EV:SOURCE nscad/src/geometry/Geometry.cpp:698-702 |
| siblings:F-4 | intersect_line_circle on the finite line (-2,0)-(2,0) against the unit circle returns count 2 at (-1,0) and (1,0); a NaN p1 keeps both seeds; DBL_MAX endpoints write out_i1 as (nan,nan) while the siblings intersect_line_arc and intersect_lines keep the seeds (internal.md:53, internal.md:58, passes/siblings/report.md:22, passes/siblings/report.md:47, nscad/src/geometry/Geometry.cpp:820-833) | VERIFIED | EV:MEASURED evidence/vf_gtc_core-O0.txt:54 EV:MEASURED evidence/vf_gtc_core-O0.txt:55 EV:MEASURED evidence/vf_gtc_core-O0.txt:57 EV:MEASURED evidence/vf_gtc_core-O0.txt:78 EV:MEASURED evidence/vf_gtc_lines-O0.txt:15-16 EV:SOURCE nscad/src/geometry/Geometry.cpp:820-833 |
| siblings:F-5 | intersect_circle_circle on unit circles at (0,0) and (1,0) returns count 2 at (0.5,0.8660254037844386) and (0.5,-0.8660254037844386); a NaN c1 keeps both seeds; radii DBL_MAX write out_i1 as (nan,nan) while out_i2 keeps its seed (internal.md:54, internal.md:59, passes/siblings/report.md:23, passes/siblings/report.md:48, nscad/src/geometry/Geometry.cpp:866-883) | VERIFIED | EV:MEASURED evidence/vf_gtc_core-O0.txt:71 EV:MEASURED evidence/vf_gtc_core-O0.txt:72 EV:MEASURED evidence/vf_gtc_core-O0.txt:73 EV:REFERENCE evidence/vf_gtc_oracle.ref.txt:14-17 EV:SOURCE nscad/src/geometry/Geometry.cpp:866-883 |
| helpers:F-1 | intersect_line_circle rejects when h > radius + GEOMETRIC_EPS and intersect_circle_circle rejects when dist > r1 + r2 + GEOMETRIC_EPS or dist < abs(r1 - r2) - GEOMETRIC_EPS; no unit function calls detail::length_reaches, and the measured windows agree with length_reaches(radius, h), length_reaches(r1 + r2, dist) and length_reaches(dist, abs(r1 - r2)) (internal.md:60-61, passes/helpers/report.md:46, passes/helpers/report.md:50, nscad/src/geometry/Geometry.cpp:815, nscad/src/internal/tolerance.hpp:58-61) | VERIFIED | EV:MEASURED evidence/vf_gtc_core-O0.txt:61-63 EV:MEASURED evidence/vf_gtc_core-O0.txt:64-66 EV:MEASURED evidence/vf_gtc_core-O0.txt:67-69 EV:SOURCE nscad/src/geometry/Geometry.cpp:815 EV:SOURCE nscad/src/internal/tolerance.hpp:58-61 |
| copy-sweep:F-1 | tessellate_polyline with a NaN first vertex on (nan,0)-(2,0) bulge 1 returns 2 points with first x nan (internal.md:68, internal.md:70, passes/copy-sweep/report.md:34, passes/copy-sweep/report.md:38, nscad/src/geometry/Geometry.cpp:662-688) | VERIFIED | EV:MEASURED evidence/vf_gtc_core-O0.txt:28 EV:MEASURED evidence/vf_gtc_cells-O0.txt:19-20 EV:SOURCE nscad/src/geometry/Geometry.cpp:662-688 |
| copy-sweep:F-2 | tessellate_polyline and detail::hatch_loops keep the 15-point semicircle tessellation when an excess NaN, +Inf or -Inf bulge is present, and hatch_loops returns the 4-vertex square when the first bulge is NaN or +Inf (internal.md:64, internal.md:69, internal.md:71, passes/copy-sweep/report.md:26, passes/copy-sweep/report.md:34, passes/copy-sweep/report.md:39, nscad/src/hatch/HatchLoops.cpp:80-83) | VERIFIED | EV:MEASURED evidence/vf_gtc_core-O0.txt:39-43 EV:MEASURED evidence/vf_gtc_callers-O0.txt:14-19 EV:SOURCE nscad/src/hatch/HatchLoops.cpp:80-83 |
| copy-sweep:F-3 | arc_segment_bounds and CadEntity::bounds return a finite chord box for a NaN, +Inf or -Inf bulge on finite endpoints (internal.md:62-63, internal.md:72, passes/copy-sweep/report.md:22-23, passes/copy-sweep/report.md:40, nscad/src/geometry/Entity.cpp:31-43) | VERIFIED | EV:MEASURED evidence/vf_gtc_core-O0.txt:47-49 EV:MEASURED evidence/vf_gtc_callers-O0.txt:22-25 EV:SOURCE nscad/src/geometry/Entity.cpp:31-43 |
| copy-sweep:F-4 | intersect_line_circle with DBL_MAX endpoints (-DBL_MAX,0)-(DBL_MAX,0) against the unit circle returns ok 0, count 0 and writes out_i1 as (nan,nan) while out_i2 stays (8,8) (internal.md:66, internal.md:73, passes/copy-sweep/report.md:31, passes/copy-sweep/report.md:41, nscad/src/geometry/Geometry.cpp:795-834) | VERIFIED | EV:MEASURED evidence/vf_gtc_core-O0.txt:57 EV:SOURCE nscad/src/geometry/Geometry.cpp:795-834 |
| copy-sweep:F-5 | intersect_circle_circle with radii DBL_MAX at (0,0) and (1,0) returns ok 0, count 0 and writes out_i1 as (nan,nan) while out_i2 stays (8,8) (internal.md:65, internal.md:74, passes/copy-sweep/report.md:29, passes/copy-sweep/report.md:42, nscad/src/geometry/Geometry.cpp:838-886) | VERIFIED | EV:MEASURED evidence/vf_gtc_core-O0.txt:73 EV:SOURCE nscad/src/geometry/Geometry.cpp:838-886 |
| copy-sweep:F-6 | tessellate_bulge with a NaN first endpoint on (nan,0)-(2,0) bulge 1 returns 2 points with first x nan (internal.md:67, internal.md:75, passes/copy-sweep/report.md:33, passes/copy-sweep/report.md:43, nscad/src/geometry/Geometry.cpp:726-743) | VERIFIED | EV:MEASURED evidence/vf_gtc_core-O0.txt:15 EV:MEASURED evidence/vf_gtc_cells-O0.txt:23 EV:SOURCE nscad/src/geometry/Geometry.cpp:726-743 |
| caller-impact:F-1 | detail::hatch_loops keeps the 15-vertex semicircle loop when an excess NaN, +Inf or -Inf bulge is present, returns the 4-vertex square when the first bulge is NaN or +Inf, and rejects a NaN first vertex with error 1 (internal.md:76, internal.md:78, passes/caller-impact/report.md:14, passes/caller-impact/report.md:23, nscad/src/hatch/HatchLoops.cpp:80-83) | VERIFIED | EV:MEASURED evidence/vf_gtc_callers-O0.txt:14-20 EV:SOURCE nscad/src/hatch/HatchLoops.cpp:80-83 |
| caller-impact:F-2 | CadEntity::bounds on an in-memory NaN, +Inf or -Inf bulge returns the finite chord box min y 0 max x 2, the unit semicircle keeps min y -1, and a DBL_MAX p2 returns a non-empty box with max x 1.7976931348623157e+308 (internal.md:77, internal.md:79, passes/caller-impact/report.md:16, passes/caller-impact/report.md:24, nscad/src/geometry/Entity.cpp:31-43) | VERIFIED | EV:MEASURED evidence/vf_gtc_callers-O0.txt:22-26 EV:SOURCE nscad/src/geometry/Entity.cpp:31-43 |

## Lessons applied

| lesson | how it changed a probe or a verdict | evidence |
|---|---|---|
| LES-POLICY-004 | The reach-window probes were placed at 0.5*GEOMETRIC_EPS and 2*GEOMETRIC_EPS on all three reach tests and compared with the shared helper instead of accepting the inline comparison by reading. | EV:SOURCE LES-POLICY-004 |
| LES-POLICY-008 | Every probe input passes through a volatile slot and each driver was built and run at -O0 and -O2 before any output was cited. | EV:SOURCE LES-POLICY-008 |
| LES-GEOMETRY-009 | The out-parameter probes seed out_i1 with (7,7), out_i2 with (8,8) and out_count with 5, so a failure that writes an out-parameter is visible in the printed values. | EV:SOURCE LES-GEOMETRY-009 |
| LES-GEOMETRY-017 | The excess-bulge probe uses the exact Phase 1 input, an open two-point span with bulges [1,0,nan], so the span-validation claim is measured on the audited input and not on a longer span. | EV:SOURCE LES-GEOMETRY-017 |
| LES-GEOMETRY-019 | The NaN and Inf bulge probes measure bulge_kind, bulge_arc, bulge_midpoint and bulge_segment_length beside arc_segment_bounds, which is what makes the chord box a sibling difference. | EV:SOURCE LES-GEOMETRY-019 |
| LES-GEOMETRY-021 | bulge_ring_signed_area was measured on the same excess spans as tessellate_polyline, which is the contrast the siblings findings rest on. | EV:SOURCE LES-GEOMETRY-021 |
| LES-GEOMETRY-022 | A 1e-7 bulge was measured to confirm the Straight classification and the chord box, so the NaN-bulge box is compared with a classified finite case. | EV:SOURCE LES-GEOMETRY-022 |
| LES-INTERNAL-002 | The chord-box verdicts rest on the rule that a misuse path must not publish a finite sentinel; the probes therefore print the box emptiness and both corners. | EV:SOURCE LES-INTERNAL-002 |
| Tree-1.3 | The helpers verdict compares the three inline reach tests with the one shared predicate rather than judging each site alone. | EV:SOURCE Tree-1.3 |
| Tree-2.1 | The class 1 and class 2 probes poison one coordinate at a time in x and in y, on the first and on the second vertex. | EV:SOURCE Tree-2.1 |
| Tree-2.2 | The overflow probes check the failure signal and the out-parameters together, which is the contract the F07 and F08 findings turn on. | EV:SOURCE Tree-2.2 |
| Tree-3.1 | One probe function measures the whole bulge sibling family on identical inputs, so a sibling disagreement is a single printed line. | EV:SOURCE Tree-3.1 |
| Tree-3.2 | The caller probes were added for hatch_loops and CadEntity::bounds because the sweep lists them as the copies that publish the wave 1 result. | EV:SOURCE Tree-3.2 |
| Tree-4.1.4 | The bulge metric contracts of the closed unit ga-bulge-arc fixed which sibling values the tessellation and bounds probes must print. | EV:SOURCE Tree-4.1.4 |

## Coverage sweep

No gap was found: the verifier enumerated the 7 public unit functions and their 37 input arguments
and output parameters from nscad/include/nscad/geometry.hpp plus the 2 anonymous-namespace functions
with their 6 parameters from nscad/src/geometry/Geometry.cpp, and checked all 355 table rows of
tables/cells.tsv against the 355 rows of passes/probe-matrix/b1..b6/cells.md; every function,
argument, output parameter and class 1-13 cell has a row, the status of every row matches the
script table, and each of the 239 ACTIVE cells cites a stem whose -O0 and -O2 files exist and
contain exactly one CELL line for that cell id.

## NA_JUSTIFIED

na-justified.md lists no cell id, so no acceptance row is required; the file was read and its
table body is empty.

## Notes

- The F08.C13 alias value was re-measured on the same input as Phase 1 (unit circles at (0,0) and
  (1,0)); the aliased object holds the second hit (0.5,-0.8660254037844386), which agrees with the
  archived cell line and with the source order of the two writes.
- The internal auditor driver of batch 5 was replayed into /tmp/vf-gtc-replay for exploration only;
  its output body is identical to the archived evidence and is not cited anywhere in this report.
- No evidence file was edited by hand; every cited file was written by run_probe.py or
  ref_oracle.py.
