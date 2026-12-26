# Verification report: ga-bulge-arc

## Scope and method

Unit ga-bulge-arc, input directory audits/ga-bulge-arc/5fbfe27, kernel commit 5fbfe271437e2935ca31dc5a17bc62be059c8589.

Every runtime claim below was re-measured with my own probe drivers (vf_gba_w1, vf_gba_call, vf_gba_ref, vf_gba_sign, vf_gba_gap), all written for this verification and all printing IDENTICAL bodies at -O0 and -O2. No probe output of the internal auditor is cited. Reference values come from scripts/ref_oracle.py (bulge_arc, bulge_angles, signed_area, distance); the segment area, the arc length and the ring area, which the oracle does not list, are compared in my own probe against closed-form constants (pi, pi/2, 4 + pi/2) and cited with the property evidence kind.

The Wave 2 findings (caller-impact, copy-sweep) were re-measured through in-memory CadEntity polylines with my own driver, not through the internal auditor's drivers.

Replay (exploration only, never cited): the internal driver evidence/src/gba_sib.cpp was recompiled against the -O0 kernel library into /tmp/vf-replay and its stdout was compared with the recorded body of evidence/gba_sib-O0.txt; the bodies are identical.

## Commands

- python3 scripts/run_probe.py --driver /tmp/vf_gba_w1.cpp --evidence-dir audits/ga-bulge-arc/5fbfe27/evidence --name vf_gba_w1
- python3 scripts/run_probe.py --driver /tmp/vf_gba_call.cpp --evidence-dir audits/ga-bulge-arc/5fbfe27/evidence --name vf_gba_call
- python3 scripts/run_probe.py --driver /tmp/vf_gba_ref.cpp --evidence-dir audits/ga-bulge-arc/5fbfe27/evidence --name vf_gba_ref
- python3 scripts/run_probe.py --driver /tmp/vf_gba_sign.cpp --evidence-dir audits/ga-bulge-arc/5fbfe27/evidence --name vf_gba_sign
- python3 scripts/run_probe.py --driver /tmp/vf_gba_gap.cpp --evidence-dir audits/ga-bulge-arc/5fbfe27/evidence --name vf_gba_gap
- python3 scripts/ref_oracle.py --spec /tmp/vf_gba_oracle.json --evidence-dir audits/ga-bulge-arc/5fbfe27/evidence --name vf_gba_oracle
- python3 scripts/ref_oracle.py --spec /tmp/vf_gba_angles.json --evidence-dir audits/ga-bulge-arc/5fbfe27/evidence --name vf_gba_angles
- python3 scripts/ref_oracle.py --spec /tmp/vf_gba_len.json --evidence-dir audits/ga-bulge-arc/5fbfe27/evidence --name vf_gba_len
- python3 scripts/evidence_check.py --kind verify audits/ga-bulge-arc/5fbfe27/verify.md

The compile and run commands of every probe are recorded in evidence/vf_gba_*.commands.txt.

## Verdicts

| finding | claim | verdict | evidence |
|---|---|---|---|
| probe-matrix:F-1 | F05.bulge.C1 (internal.md:33, passes/probe-matrix/b4/cells.md:21): bulge NaN on (0,0)-(2,0) returns the finite chord midpoint (1,0) while bulge_kind is Degenerate and bulge_arc rejects. | VERIFIED (own driver, same inputs) | EV:CELL F05.bulge.C1 evidence/vf_gba_w1 EV:MEASURED evidence/vf_gba_w1-O0.txt:13 EV:SOURCE nscad/src/geometry/Geometry.cpp:548-553 EV:SOURCE nscad/include/nscad/geometry.hpp:569-571 |
| probe-matrix:F-1 | F05.bulge.C2 (internal.md:34, passes/probe-matrix/b4/cells.md:22): bulge +Inf and -Inf on the same chord return the same finite midpoint (1,0). | VERIFIED (own driver, same inputs) | EV:CELL F05.bulge.C2 evidence/vf_gba_w1 EV:MEASURED evidence/vf_gba_w1-O0.txt:14 EV:SOURCE nscad/src/geometry/Geometry.cpp:548-553 |
| probe-matrix:F-2 | F06.bulge.C1 and F06.bulge.C2 (internal.md:35-36, passes/probe-matrix/b4/cells.md:48-49): bulge NaN, +Inf and -Inf on (0,0)-(2,0) return the finite chord length 2. | VERIFIED (own driver, same inputs) | EV:CELL F06.bulge.C1 evidence/vf_gba_w1 EV:CELL F06.bulge.C2 evidence/vf_gba_w1 EV:MEASURED evidence/vf_gba_w1-O0.txt:15-16 EV:REFERENCE evidence/vf_gba_oracle.ref.txt:34 EV:SOURCE nscad/src/geometry/Geometry.cpp:556-561 |
| probe-matrix:F-1 | F07.p1.C1, F07.p1.C2, F07.p2.C1, F07.p2.C2, F07.bulge.C1 and F07.bulge.C2 (internal.md:37-44, passes/probe-matrix/b5/cells.md:7-22): a NaN or Inf point coordinate and a NaN or Inf bulge all return the finite sentinel area 0 while the midpoint and the length of the same inputs are NaN or Inf. | VERIFIED (own driver, same inputs) | EV:CELL F07.p1.C1 evidence/vf_gba_w1 EV:CELL F07.p1.C2 evidence/vf_gba_w1 EV:CELL F07.p2.C1 evidence/vf_gba_w1 EV:CELL F07.p2.C2 evidence/vf_gba_w1 EV:CELL F07.bulge.C1 evidence/vf_gba_w1 EV:CELL F07.bulge.C2 evidence/vf_gba_w1 EV:MEASURED evidence/vf_gba_w1-O0.txt:17-22 EV:SOURCE nscad/src/geometry/Geometry.cpp:564-567 |
| probe-matrix:F-2 | F07.p1.C5, F07.p2.C5, F07.bulge.C5 and F07.C10 (internal.md:39-46, passes/probe-matrix/b5/cells.md:11-30): a DBL_MAX endpoint, a DBL_MAX bulge and a 1e300 bulge all return area 0 instead of a non-finite or failed result. | VERIFIED (own driver, same inputs) | EV:CELL F07.p1.C5 evidence/vf_gba_w1 EV:CELL F07.p2.C5 evidence/vf_gba_w1 EV:CELL F07.bulge.C5 evidence/vf_gba_w1 EV:CELL F07.C10 evidence/vf_gba_w1 EV:MEASURED evidence/vf_gba_w1-O0.txt:23-26 EV:SOURCE nscad/src/geometry/Geometry.cpp:564-567 |
| probe-matrix:F-4 | F08.pts.C5 (internal.md:47, passes/probe-matrix/b5/cells.md:38): the two-point ring with bulges (1,1) and a DBL_MAX second vertex returns 0. | VERIFIED (own driver, same inputs) | EV:CELL F08.pts.C5 evidence/vf_gba_w1 EV:MEASURED evidence/vf_gba_w1-O0.txt:27 EV:SOURCE nscad/src/geometry/Geometry.cpp:587-596 |
| probe-matrix:F-3 | F08.bulges.C1, F08.bulges.C2 and F08.bulges.C5 (internal.md:48-50, passes/probe-matrix/b5/cells.md:41-45): a NaN, +Inf or -Inf bulge in the two-point ring is absorbed as a zero segment area, so the ring stays at the one-semicircle value 1.5707963267948966. | VERIFIED (own driver, same inputs) | EV:CELL F08.bulges.C1 evidence/vf_gba_w1 EV:CELL F08.bulges.C2 evidence/vf_gba_w1 EV:CELL F08.bulges.C5 evidence/vf_gba_w1 EV:MEASURED evidence/vf_gba_w1-O0.txt:28-30 EV:SOURCE nscad/src/geometry/Geometry.cpp:587-596 |
| probe-matrix:F-5 | F08.C11 (internal.md:51, passes/probe-matrix/b5/cells.md:51): an excess NaN, +Inf or -Inf bulge past the vertex count is ignored and the ring stays at the base value 3.1415926535897931. | VERIFIED (own driver, same inputs) | EV:CELL F08.C11 evidence/vf_gba_w1 EV:MEASURED evidence/vf_gba_w1-O0.txt:31 EV:SOURCE nscad/src/geometry/Geometry.cpp:594-596 |
| siblings:F-1 | (internal.md:52, passes/siblings/report.md:19): on finite Arc inputs the midpoint equals the bulge_arc midpoint; unit_semi mid (1,-1) with abs 0 against the oracle. | VERIFIED (own probe plus oracle) | EV:MEASURED evidence/vf_gba_w1-O0.txt:36 EV:REFERENCE evidence/vf_gba_oracle.ref.txt:13-17 EV:SOURCE nscad/src/geometry/Geometry.cpp:548-553 |
| siblings:F-1 | (internal.md:58, passes/siblings/report.md:37): bulge_midpoint returns the finite chord midpoint (1,0) for bulge NaN and bulge +Inf on (0,0)-(2,0) while bulge_kind is Degenerate and bulge_arc rejects. | VERIFIED (own driver, same inputs) | EV:CELL F05.bulge.C1 evidence/vf_gba_w1 EV:CELL F05.bulge.C2 evidence/vf_gba_w1 EV:MEASURED evidence/vf_gba_w1-O0.txt:13-14 EV:SOURCE nscad/src/geometry/Geometry.cpp:473-488 |
| siblings:F-2 | (internal.md:53, passes/siblings/report.md:20): on finite Arc inputs the length equals radius times the absolute sweep; unit_semi length abs 1.22465e-16 ulp 0 against the oracle arc_length. | VERIFIED (own probe plus oracle) | EV:MEASURED evidence/vf_gba_ref-O0.txt:16 EV:REFERENCE evidence/vf_gba_len.ref.txt:13 EV:REFERENCE evidence/vf_gba_angles.ref.txt:10-13 EV:SOURCE nscad/src/geometry/Geometry.cpp:556-561 |
| siblings:F-2 | (internal.md:59, passes/siblings/report.md:38): bulge_segment_length returns the finite chord length 2 for bulge NaN and bulge +Inf on the same chord while the classification siblings reject. | VERIFIED (own driver, same inputs) | EV:CELL F06.bulge.C1 evidence/vf_gba_w1 EV:CELL F06.bulge.C2 evidence/vf_gba_w1 EV:MEASURED evidence/vf_gba_w1-O0.txt:15-16 EV:SOURCE nscad/src/geometry/Geometry.cpp:556-561 |
| siblings:F-3 | (internal.md:54, passes/siblings/report.md:21): on finite Arc inputs the signed area follows the bulge sign; unit_semi 1.5707963267948966 and the negated bulge the opposite. | VERIFIED (own probe plus closed form) | EV:MEASURED evidence/vf_gba_sign-O0.txt:13 EV:MEASURED evidence/vf_gba_w1-O0.txt:36 EV:PROPERTY evidence/vf_gba_ref-O0.txt:16 EV:SOURCE nscad/src/geometry/Geometry.cpp:564-567 |
| siblings:F-3 | (internal.md:60, passes/siblings/report.md:39): bulge_segment_area returns 0 for NaN p1.x, for a NaN bulge and for DBL_MAX p1.x, a finite sentinel that the midpoint and the length do not return on the same inputs. | VERIFIED (own driver, same inputs) | EV:MEASURED evidence/vf_gba_w1-O0.txt:17 EV:MEASURED evidence/vf_gba_w1-O0.txt:21 EV:MEASURED evidence/vf_gba_sign-O0.txt:14 EV:SOURCE nscad/src/geometry/Geometry.cpp:564-567 |
| siblings:F-4 | (internal.md:55, passes/siblings/report.md:22): the zero-bulge square ring is 4 and equals signed_area and the oracle area with abs 0. | VERIFIED (own probe plus oracle) | EV:MEASURED evidence/vf_gba_w1-O0.txt:33 EV:REFERENCE evidence/vf_gba_oracle.ref.txt:31 EV:SOURCE nscad/src/geometry/Geometry.cpp:587-597 |
| siblings:F-4 | (internal.md:61, passes/siblings/report.md:40): a NaN first bulge on the unit square returns 4, equal to the zero-bulge ring, so the non-finite bulge is absorbed as a zero segment area. | VERIFIED (own driver, same inputs) | EV:MEASURED evidence/vf_gba_w1-O0.txt:33 EV:MEASURED evidence/vf_gba_w1-O0.txt:28 EV:SOURCE nscad/src/geometry/Geometry.cpp:587-596 |
| siblings:F-5 | (internal.md:62, passes/siblings/report.md:41): a one-point span with a NaN vertex returns bulge_ring_signed_area 0 while the sibling signed_area returns nan on the same span. | VERIFIED (own driver, same inputs) | EV:MEASURED evidence/vf_gba_w1-O0.txt:34 EV:SOURCE nscad/src/geometry/Geometry.cpp:276-284 EV:SOURCE nscad/src/geometry/Geometry.cpp:587-593 |
| siblings:F-6 | (internal.md:63, passes/siblings/report.md:42): an excess NaN bulge after four square points and four finite bulges leaves the ring at 5.5707963267948966, the same as the base semicircle ring. | VERIFIED (own driver, same inputs) | EV:MEASURED evidence/vf_gba_w1-O0.txt:33 EV:PROPERTY evidence/vf_gba_ref-O0.txt:17 EV:SOURCE nscad/src/geometry/Geometry.cpp:594-596 |
| copy-sweep:F-1 | (internal.md:66, passes/copy-sweep/report.md:25): bulge_midpoint on a NaN and on a +Inf bulge returns the finite chord midpoint (1,0) while bulge_kind is Degenerate and bulge_arc rejects. | VERIFIED (own driver, same inputs) | EV:CELL F05.bulge.C1 evidence/vf_gba_w1 EV:CELL F05.bulge.C2 evidence/vf_gba_w1 EV:MEASURED evidence/vf_gba_w1-O0.txt:13-14 EV:SOURCE nscad/src/geometry/Geometry.cpp:548-553 |
| copy-sweep:F-1 | (internal.md:71, passes/copy-sweep/report.md:31): grip_points on an in-memory open polyline (0,0)-(2,0) with a NaN bulge yields 3 grips and a finite midpoint grip (1,0); the same polyline with bulge 1 yields midpoint y=-1. | VERIFIED (own driver) | EV:MEASURED evidence/vf_gba_call-O0.txt:13 EV:MEASURED evidence/vf_gba_call-O0.txt:15 EV:SOURCE nscad/src/edit/Grip.cpp:44-48 |
| copy-sweep:F-1 | (internal.md:72, passes/copy-sweep/report.md:32): a midpoint snap to cursor (1,0) on the in-memory NaN-bulge polyline snaps at (1,0); the bulge-1 polyline snaps at y=-1. | VERIFIED (own driver; my semicircle snap used cursor (1,0) with tolerance 10 and still returned y=-1) | EV:MEASURED evidence/vf_gba_call-O0.txt:13 EV:MEASURED evidence/vf_gba_call-O0.txt:15 EV:SOURCE nscad/src/snap/SnapEngine.cpp:291-296 |
| copy-sweep:F-1 | (internal.md:74, passes/copy-sweep/report.md:39): bulge_midpoint, grip_points and snap return a finite chord midpoint on a NaN bulge. | VERIFIED (own drivers) | EV:MEASURED evidence/vf_gba_w1-O0.txt:13 EV:MEASURED evidence/vf_gba_call-O0.txt:13 EV:SOURCE nscad/src/edit/Grip.cpp:44-48 EV:SOURCE nscad/src/snap/SnapEngine.cpp:291-296 |
| copy-sweep:F-2 | (internal.md:70 and 75, passes/copy-sweep/report.md:28 and 40): bulge_segment_length returns the finite chord length 2 on a NaN or +Inf bulge. | VERIFIED (own driver, same inputs) | EV:CELL F06.bulge.C1 evidence/vf_gba_w1 EV:CELL F06.bulge.C2 evidence/vf_gba_w1 EV:MEASURED evidence/vf_gba_w1-O0.txt:15-16 EV:SOURCE nscad/src/geometry/Geometry.cpp:556-561 |
| copy-sweep:F-3 | (internal.md:69 and 76, passes/copy-sweep/report.md:27 and 41): bulge_segment_area returns 0 on a NaN bulge, an Inf bulge, a NaN point and a DBL_MAX point. | VERIFIED (own driver, same inputs) | EV:MEASURED evidence/vf_gba_w1-O0.txt:17-22 EV:MEASURED evidence/vf_gba_sign-O0.txt:14 EV:SOURCE nscad/src/geometry/Geometry.cpp:564-567 |
| copy-sweep:F-4 | (internal.md:67 and 77, passes/copy-sweep/report.md:26 and 42): bulge_ring_signed_area absorbs a NaN bulge as area 0 and returns 0 on a one-point NaN span. | VERIFIED (own driver, same inputs) | EV:MEASURED evidence/vf_gba_w1-O0.txt:33-34 EV:MEASURED evidence/vf_gba_w1-O0.txt:28 EV:SOURCE nscad/src/geometry/Geometry.cpp:587-596 |
| copy-sweep:F-5 | (internal.md:68 and 78, passes/copy-sweep/report.md:26 and 43): bulge_ring_signed_area ignores an excess NaN bulge past the vertex count. | VERIFIED (own driver, same inputs) | EV:CELL F08.C11 evidence/vf_gba_w1 EV:MEASURED evidence/vf_gba_w1-O0.txt:31 EV:MEASURED evidence/vf_gba_w1-O0.txt:33 EV:SOURCE nscad/src/geometry/Geometry.cpp:594-596 |
| copy-sweep:F-6 | (internal.md:64 and 79, passes/copy-sweep/report.md:22 and 44): arc_segment_bounds on a NaN bulge with finite endpoints returns the non-empty chord box min (0,0) max (2,0), while the unit semicircle box has min y=-1. | VERIFIED (own driver) | EV:MEASURED evidence/vf_gba_call-O0.txt:13 EV:MEASURED evidence/vf_gba_call-O0.txt:15 EV:SOURCE nscad/src/geometry/Geometry.cpp:630-641 |
| copy-sweep:F-6 | (internal.md:65, passes/copy-sweep/report.md:23): CadEntity::bounds on the in-memory NaN-bulge polyline returns a non-empty box with min y=0 and max y=0; the same polyline with bulge 1 has min y=-1. | VERIFIED (own driver) | EV:MEASURED evidence/vf_gba_call-O0.txt:13 EV:MEASURED evidence/vf_gba_call-O0.txt:15 EV:SOURCE nscad/src/geometry/Entity.cpp:36-42 |
| copy-sweep:F-7 | (internal.md:73 and 80, passes/copy-sweep/report.md:35 and 45): tessellate_polyline keeps the 15-point semicircle tessellation with an excess NaN bulge, and the open two-point NaN span returns 2 points. | VERIFIED (own driver) | EV:MEASURED evidence/vf_gba_call-O0.txt:16 EV:SOURCE nscad/src/geometry/Geometry.cpp:600-621 |
| caller-impact:F-1 | (internal.md:81 and 83, passes/caller-impact/report.md:15 and 26): grip_points on an in-memory NaN or +Inf bulge returns 3 grips and a finite midpoint grip (1,0) through the caller at Grip.cpp:48. | VERIFIED (own driver) | EV:MEASURED evidence/vf_gba_call-O0.txt:13-14 EV:SOURCE nscad/src/edit/Grip.cpp:44-48 |
| caller-impact:F-2 | (internal.md:82 and 84, passes/caller-impact/report.md:20 and 27): snap on an in-memory NaN or +Inf bulge snaps to the finite midpoint (1,0) through the caller at SnapEngine.cpp:296. | VERIFIED (own driver) | EV:MEASURED evidence/vf_gba_call-O0.txt:13-14 EV:SOURCE nscad/src/snap/SnapEngine.cpp:291-296 |

## Sibling asymmetry

| input | measured | evidence |
|---|---|---|
| envelope chord (-1e8,0)-(1e8,0), bulge 1 (a much larger than the unit chord) | kind=arc, midpoint (50000000,-50000000), length 157079632.67948964, area 3926990816987241.5 | EV:MEASURED evidence/vf_gba_w1-O0.txt:38 |
| same envelope chord with the arguments swapped and the bulge negated | midpoint (50000000,-50000000), length 157079632.67948964, area -3926990816987241.5 | EV:MEASURED evidence/vf_gba_sign-O0.txt:15 |
| sagitta at the threshold: chord (0,0)-(2,0), bulge 1e-7 | kind=straight, midpoint (1,0), length 2, area 0 | EV:MEASURED evidence/vf_gba_w1-O0.txt:39 |
| DBL_MAX endpoint (DBL_MAX,0)-(2,0), bulge 1 | midpoint x 8.9884656743115785e+307 finite, length +inf, area 0 | EV:MEASURED evidence/vf_gba_sign-O0.txt:14 |

The three fallback siblings agree on the non-finite bulge (all three return the finite chord form) and disagree on the DBL_MAX endpoint, where the area returns 0 while the length returns +Inf.

## Lessons applied

| lesson or branch | effect on this verification | evidence |
|---|---|---|
| LES-INTERNAL-002 | Framed the verdict wording: a finite fallback constant on a non-finite input is the anti-pattern, which is why the chord midpoint (1,0), the chord length 2 and the area 0 are reported as sentinels rather than as results. | EV:SOURCE LES-INTERNAL-002 |
| LES-GEOMETRY-008 | Directed the DBL_MAX endpoint comparison: the length returns +Inf where a non-finite length is expected to fail explicitly, while the area returns 0. | EV:SOURCE LES-GEOMETRY-008 |
| LES-GEOMETRY-017 | Directed the excess-element probes (F08.C11, the square excess bulge and the tessellate_polyline excess bulge): a span-validated API must scan the whole span. | EV:SOURCE LES-GEOMETRY-017 |
| LES-GEOMETRY-018 | Directed the one-point and two-point NaN span rows that compare bulge_ring_signed_area with signed_area. | EV:SOURCE LES-GEOMETRY-018 |
| Tree-2.1 | Made every non-finite probe print bulge_kind, is_arc_bulge and the bulge_arc hit beside the fallback value, so the rejection of the classification siblings is measured on the same input. | EV:SOURCE Tree-2.1 |
| Tree-2.2 | Made the finite sentinel results the object of the verdict instead of the documented chord fallback. | EV:SOURCE Tree-2.2 |
| Tree-3.1 | Directed the sibling agreement rows and the asymmetric input rows above. | EV:SOURCE Tree-3.1 |
| Tree-4.1.3 | Directed the bulge_to_arc end-angle check (end 0 on the unit semicircle, within the [0, 2 pi) map) and the signed_area NaN comparison. | EV:SOURCE Tree-4.1.3 |

## Coverage sweep

I listed the unit functions myself (audits/units.json: bulge_kind, is_arc_bulge, bulge_arc, bulge_to_arc, bulge_midpoint, bulge_segment_length, bulge_segment_area, bulge_ring_signed_area; declarations at nscad/include/nscad/geometry.hpp:561-592) and compared them with tables/cells.tsv and the five probe-matrix cell tables. All 244 table rows were checked (177 ACTIVE and 67 NA_SCRIPT): no function, argument or output parameter is missing, no class cell is empty, every ACTIVE row resolves to exactly one CELL line in both the -O0 and the -O2 output of its cited stem, and the two levels are identical on every one of those 177 cells.

Two cells are treated as gaps because the class does apply to a std::span: a span can carry a null data pointer with size 0, which the script marked NA_SCRIPT.

| function | argument | class | internal.md line | measured result | verdict |
|---|---|---|---|---|---|
| nscad::kernel::bulge_ring_signed_area | pts: std::span<const Point2D> | 7 (NULL pointer) | no row in internal.md (passes/probe-matrix/b5/cells.md marks F08.pts.C7 NA_SCRIPT) | a span built from a null pointer with size 0 returns 0, identical to the empty span | VERIFIED (gap measured) EV:CELL F08.pts.C7 evidence/vf_gba_gap EV:MEASURED evidence/vf_gba_gap-O0.txt:13 |
| nscad::kernel::bulge_ring_signed_area | bulges: std::span<const double> | 7 (NULL pointer) | no row in internal.md (passes/probe-matrix/b5/cells.md marks F08.bulges.C7 NA_SCRIPT) | a span built from a null pointer with size 0 returns 0 on the two-point ring, identical to the empty span | VERIFIED (gap measured) EV:CELL F08.bulges.C7 evidence/vf_gba_gap EV:MEASURED evidence/vf_gba_gap-O0.txt:14 |

## NA_JUSTIFIED cells

na-justified.md lists no cell id, so there is no NA_JUSTIFIED cell to accept or reject.

## Driver independence

The driver sha256 values of my evidence sets are vf_gba_w1 84c52e771eb941af2a05083cbfe24004e0807f4ec095f369cc14efea63ca5c54, vf_gba_call f5129d0f3222136c5958a2e43fcbfa76cc626f228a2c37dcee335c1c12799c4f, vf_gba_ref 40a7f346d5c57d0ef89fab407abca80904e14727dfcdf82d5a462933ec710100, vf_gba_sign cc26df23328ba2c8dbf171b3b31cac1c70bbfdf4cd8a44c47ba98f52c80f5c09 and vf_gba_gap ed81e33a2cd72ec535aecadb8af96547ef7febe8c57c990ecaacbf3a36799a1c. None of them equals a driver sha256 cited in internal.md or in any pass report.

## Limits

- The caller-impact contract row for snap names cursor (1,-1) for the bulge-1 polyline; my probe used cursor (1,0) with tolerance 10 and measured the same snap point y=-1.
- bulge_angles ran with mpmath 1.3.0 installed, so the sweep, start, end and arc_length reference values are available; no case had to be reported as unavailable.
- No verdict above is CONTRADICTED; every re-measured claim reproduced the recorded result on the same input values.
