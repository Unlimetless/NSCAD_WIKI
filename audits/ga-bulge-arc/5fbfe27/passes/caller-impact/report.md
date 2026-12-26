# caller-impact: ga-bulge-arc

## Scope

Unit ga-bulge-arc, file nscad/src/geometry/Geometry.cpp. CALLER rows from tables/lists.tsv. Wave 1 findings are the WRONG and SILENT_DROP cells on F05 bulge_midpoint, F06 bulge_segment_length, F07 bulge_segment_area and F08 bulge_ring_signed_area. F01-F04 rejected non-finite bulge in wave 1.

## Commands

Probe: python3 scripts/run_probe.py --driver /tmp/gba_ci.cpp --evidence-dir audits/ga-bulge-arc/5fbfe27/evidence --name gba_ci
The probe printed IDENTICAL bodies at -O0 and -O2.

## Contracts

- nscad::kernel::stretch_grip CONTRACT=OK. Not affected by a wave 1 finding. add_polyline of (0,0)-(2,0) with a NaN bulge returns id 0 and last_error 1; update_entity of a stored semicircle with a NaN bulge returns false and last_error 1. The stored semicircle midpoint grip is (1,-1) and stretch_grip to that point returns 0 Ok. stretch_grip calls bulge_midpoint only on stored finite bulges. EV:MEASURED evidence/gba_ci-O0.txt:20-21 EV:SOURCE nscad/src/edit/Grip.cpp:349-350 EV:SOURCE nscad/src/database/DatabaseValidation.cpp:521-524
- nscad::kernel::grip_points CONTRACT=WRONG FINDING F-1. Affected by wave 1 probe-matrix F05.bulge.C1 and F05.bulge.C2. An in-memory open polyline (0,0)-(2,0) with a NaN bulge yields 3 grips and a finite midpoint grip (1,0). The +Inf bulge yields the same finite midpoint. The bulge-1 polyline yields midpoint y=-1. grip_points calls bulge_midpoint and inherits the finite chord-midpoint fallback. EV:CELL F05.bulge.C1 evidence/gba_ci EV:CELL F05.bulge.C2 evidence/gba_ci EV:MEASURED evidence/gba_ci-O0.txt:13-15 EV:SOURCE nscad/src/edit/Grip.cpp:47-48 EV:SOURCE LES-INTERNAL-002
- nscad::kernel::detail::is_hatch_boundary CONTRACT=REJECT. Not affected by a wave 1 finding. A closed 2-point polyline with bulges 1 and 1 is a hatch boundary. The same pair with NaN bulges or +Inf bulges is not a boundary. bulge_kind of the NaN bulge is Degenerate (kind 2). A closed 4-point square is a boundary from the vertex-count rule. EV:MEASURED evidence/gba_ci-O0.txt:16 EV:SOURCE nscad/src/internal/refint.hpp:34-46 EV:SOURCE nscad/src/geometry/Geometry.cpp:473-475
- nscad::kernel::tessellate_bulge CONTRACT=OK. Not affected by a wave 1 finding. NaN bulge and +Inf bulge on (0,0)-(2,0) return 2 points with second x=2. Bulge 1 returns 13 points. The caller uses bulge_arc, which rejects the NaN bulge, and the header documents the two-point chord. EV:MEASURED evidence/gba_ci-O0.txt:17 EV:SOURCE nscad/include/nscad/geometry.hpp:596-600 EV:SOURCE nscad/src/geometry/Geometry.cpp:667-681
- nscad::kernel::arc_segment_bounds CONTRACT=OK. Not affected by a wave 1 finding. bulge_arc rejects the NaN bulge and leaves the seeded radius 7. The NaN and +Inf bulge boxes are non-empty chord boxes min y=0 max y=0. The bulge-1 box has min y=-1. The caller uses F03, which wave 1 marked REJECT on NaN bulge. EV:MEASURED evidence/gba_ci-O0.txt:18 EV:SOURCE nscad/src/geometry/Geometry.cpp:630-641 EV:SOURCE nscad/include/nscad/geometry.hpp:564-568
- nscad::kernel::tessellate_polyline CONTRACT=OK. Not affected by a wave 1 finding. is_arc_bulge is 0 on the NaN bulge and 1 on bulge 1. The open NaN span tessellates to 2 points. The closed square with one semicircle tessellates to 15 points. The same ring with an excess NaN bulge also returns 15 points; that span loop does not call F08. EV:MEASURED evidence/gba_ci-O0.txt:19 EV:SOURCE nscad/src/geometry/Geometry.cpp:610-621 EV:SOURCE nscad/include/nscad/geometry.hpp:583-585
- nscad::kernel::snap CONTRACT=WRONG FINDING F-2. Affected by wave 1 probe-matrix F05.bulge.C1 and F05.bulge.C2. Midpoint snap to cursor (1,0) on the in-memory NaN-bulge polyline snaps=1 at (1,0). The +Inf bulge snaps at the same finite point. The bulge-1 polyline snaps at y=-1 for cursor (1,-1). snap calls bulge_midpoint and inherits the finite chord-midpoint fallback. EV:CELL F05.bulge.C1 evidence/gba_ci EV:CELL F05.bulge.C2 evidence/gba_ci EV:MEASURED evidence/gba_ci-O0.txt:13-15 EV:SOURCE nscad/src/snap/SnapEngine.cpp:295-296 EV:SOURCE LES-INTERNAL-002
- nscad::kernel::(anon)::polyline_bulge_error CONTRACT=REJECT. Not affected by a wave 1 finding. add_polyline of (0,0)-(2,0) with a NaN bulge or a +Inf bulge returns id 0 and last_error 1 InvalidCoordinates. The finite semicircle stores with last_error 0. The stored path never delivers a NaN bulge to polyline_bulge_error. EV:MEASURED evidence/gba_ci-O0.txt:20 EV:SOURCE nscad/src/database/DatabaseValidation.cpp:149-166 EV:SOURCE nscad/src/database/DatabaseValidation.cpp:521-526
- nscad::kernel::(anon)::build_chain CONTRACT=OK. Not affected by a wave 1 finding. A stored unit semicircle trim against a vertical cutter succeeds with trimmed=1 and after_n=2. add_polyline of the NaN bulge returns id 0, so trim never builds a chain from a NaN bulge. build_chain calls bulge_arc and uses the chord length when that call fails. EV:MEASURED evidence/gba_ci-O0.txt:22 EV:SOURCE nscad/src/edit/EditTrim.cpp:379-384 EV:SOURCE nscad/src/database/DatabaseValidation.cpp:521-524

## Findings

- FINDING F-1: grip_points on an in-memory NaN or +Inf bulge returns a finite midpoint grip (1,0), reaching wave 1 F05 through the caller at nscad/src/edit/Grip.cpp:48. EV:CELL F05.bulge.C1 evidence/gba_ci EV:CELL F05.bulge.C2 evidence/gba_ci EV:MEASURED evidence/gba_ci-O0.txt:13-14 EV:SOURCE nscad/src/edit/Grip.cpp:47-48 EV:SOURCE LES-INTERNAL-002
- FINDING F-2: snap on an in-memory NaN or +Inf bulge snaps to the finite midpoint (1,0), reaching wave 1 F05 through the caller at nscad/src/snap/SnapEngine.cpp:296. EV:CELL F05.bulge.C1 evidence/gba_ci EV:CELL F05.bulge.C2 evidence/gba_ci EV:MEASURED evidence/gba_ci-O0.txt:13-14 EV:SOURCE nscad/src/snap/SnapEngine.cpp:295-296 EV:SOURCE LES-INTERNAL-002

## Measurements

- Probe gba_ci at commit 5fbfe271437e printed identical -O0 and -O2 bodies. CELL F05.bulge.C1 grip_midx=1 grip_midy=0 grip_finite=1 snap=1 snap_x=1 snap_y=0. CELL F05.bulge.C2 repeats those finite chord-midpoint values for +Inf bulge. EV:MEASURED evidence/gba_ci-O0.txt:13-14 EV:MEASURED evidence/gba_ci-O2.txt:13-14 EV:CELL F05.bulge.C1 evidence/gba_ci EV:CELL F05.bulge.C2 evidence/gba_ci
- Finite semicircle callers: grip midpoint y=-1, snap y=-1, tessellate_bulge 13 points, arc_segment_bounds min y=-1, tessellate_polyline 15 points. EV:MEASURED evidence/gba_ci-O0.txt:15 EV:MEASURED evidence/gba_ci-O0.txt:17-19
- Database gates: NaN and +Inf add_polyline id 0 last_error 1; stored semicircle id nonzero; update_entity NaN refused; trim of the stored semicircle succeeds. EV:MEASURED evidence/gba_ci-O0.txt:20-22
- Wave 1 F06, F07 and F08 have no row in the CALLER list. The only nscad/src call of bulge_segment_area is bulge_ring_signed_area. bulge_segment_length and bulge_ring_signed_area have no nscad/src caller outside their definitions. EV:SOURCE nscad/src/geometry/Geometry.cpp:556-561 EV:SOURCE nscad/src/geometry/Geometry.cpp:564-567 EV:SOURCE nscad/src/geometry/Geometry.cpp:587-597 EV:SOURCE nscad/include/nscad/geometry.hpp:572-581

## Not defects

- stretch_grip, polyline_bulge_error and build_chain do not see a stored NaN or Inf bulge: add_polyline and update_entity reject those values with InvalidCoordinates. EV:MEASURED evidence/gba_ci-O0.txt:20-22 EV:SOURCE nscad/src/database/DatabaseValidation.cpp:521-524
- is_hatch_boundary, tessellate_bulge, arc_segment_bounds and tessellate_polyline consume F01-F03, which wave 1 marked REJECT or OK on NaN bulge. Finite semicircle results stay on the arc. EV:MEASURED evidence/gba_ci-O0.txt:16-19 EV:SOURCE nscad/src/geometry/Geometry.cpp:473-475 EV:SOURCE nscad/src/geometry/Geometry.cpp:495-500
- grip_points and snap keep the documented finite arc midpoint y=-1 on bulge 1. EV:MEASURED evidence/gba_ci-O0.txt:15 EV:SOURCE nscad/include/nscad/geometry.hpp:569-570
