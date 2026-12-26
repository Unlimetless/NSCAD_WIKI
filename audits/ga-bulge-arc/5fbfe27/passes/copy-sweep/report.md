# copy-sweep: ga-bulge-arc

## Scope

Unit ga-bulge-arc, file nscad/src/geometry/Geometry.cpp. Patterns were taken from wave 1 findings on bulge_midpoint, bulge_segment_length, bulge_segment_area and bulge_ring_signed_area. The sweep searched nscad/src and nscad/include only.

## Commands

Patterns: passes/copy-sweep/patterns.txt
Sweep: python3 scripts/audit_stage.py --sweep /tmp/gba_cs_patterns.txt --unit ga-bulge-arc
Probe: python3 scripts/run_probe.py --driver /tmp/gba_cs.cpp --evidence-dir audits/ga-bulge-arc/5fbfe27/evidence --name gba_cs
Follow-up probe: python3 scripts/run_probe.py --driver /tmp/gba_cs2.cpp --evidence-dir audits/ga-bulge-arc/5fbfe27/evidence --name gba_cs2
Both probes printed IDENTICAL bodies at -O0 and -O2.

## Contracts

- nscad::kernel::(anon)::build_chain CONTRACT=OK. Stored NaN bulge is rejected before trim: add_polyline nan_id=0 nan_err=1. Stored unit semicircle trim_entity trimmed=1 after_n=2. The chord-length fallback in build_chain is not reached with a NaN bulge on the public database path. EV:MEASURED evidence/gba_cs2-O0.txt:13 EV:MEASURED evidence/gba_cs2-O0.txt:15 EV:SOURCE nscad/src/edit/EditTrim.cpp:379-384 EV:SOURCE nscad/src/database/DatabaseValidation.cpp:521-524
- nscad::kernel::(anon)::chord_frame CONTRACT=OK. The chord-midpoint formula is the arc frame origin after a successful bulge_arc. Unit semicircle bulge_arc hit=1 midpoint (1,-1), while the chord midpoint x is 1. NaN bulge makes bulge_arc fail, so chord_frame is not the NaN fallback. EV:MEASURED evidence/gba_cs-O0.txt:13 EV:MEASURED evidence/gba_cs-O0.txt:17 EV:SOURCE nscad/src/geometry/Geometry.cpp:86-93 EV:SOURCE nscad/src/geometry/Geometry.cpp:640-647
- nscad::kernel::(anon)::hits_against CONTRACT=OK. The n < 2 break is a polyline-cutter guard that skips segment cuts; it is not the bulge-ring early return. Stored trim of a two-point semicircle against a two-point cutter succeeded with trimmed=1. EV:MEASURED evidence/gba_cs2-O0.txt:15 EV:SOURCE nscad/src/edit/EditTrim.cpp:266-271
- nscad::kernel::(anon)::polyline_bulge_error CONTRACT=REJECT. add_polyline of (0,0)-(2,0) with a NaN bulge returns id 0 and last_error 1 InvalidCoordinates, so the NaN bulge never becomes a stored arc. EV:MEASURED evidence/gba_cs-O0.txt:16 EV:MEASURED evidence/gba_cs2-O0.txt:13 EV:SOURCE nscad/src/database/DatabaseValidation.cpp:521-526
- nscad::kernel::Geometry::rad_to_deg CONTRACT=OK. Sweep hits on geometry.hpp:571-581 are the bulge API declarations; the index attributed those header lines to rad_to_deg, whose body is r * 180 / PI. rad_to_deg(PI)=180. EV:MEASURED evidence/gba_cs-O0.txt:16 EV:SOURCE nscad/include/nscad/geometry.hpp:525 EV:SOURCE nscad/include/nscad/geometry.hpp:571-581
- nscad::kernel::arc_segment_bounds CONTRACT=WRONG FINDING F-6. NaN bulge on finite (0,0)-(2,0) returns a non-empty chord box min (0,0) max (2,0), while the unit semicircle box min y is -1. The NaN bulge is treated as a straight chord instead of a failed box. EV:MEASURED evidence/gba_cs-O0.txt:13 EV:SOURCE nscad/src/geometry/Geometry.cpp:630-641 EV:SOURCE LES-INTERNAL-002
- nscad::kernel::bounds CONTRACT=WRONG FINDING F-6. An in-memory open polyline (0,0)-(2,0) with a NaN bulge returns a non-empty box min y=0 max y=0; the same polyline with bulge 1 has min y=-1. The bounds copy uses arc_segment_bounds and keeps the finite chord box. EV:MEASURED evidence/gba_cs-O0.txt:15 EV:SOURCE nscad/src/geometry/Entity.cpp:36-42 EV:SOURCE LES-INTERNAL-002
- nscad::kernel::bulge_arc CONTRACT=REJECT. NaN bulge and +Inf bulge on (0,0)-(2,0) both return hit 0; bulge_kind is Degenerate. Unit semicircle hit=1. EV:MEASURED evidence/gba_cs-O0.txt:13 EV:MEASURED evidence/gba_cs-O0.txt:17 EV:SOURCE nscad/include/nscad/geometry.hpp:564-568 EV:SOURCE nscad/src/geometry/Geometry.cpp:495-500
- nscad::kernel::bulge_midpoint CONTRACT=WRONG FINDING F-1. NaN bulge and +Inf bulge on (0,0)-(2,0) return the finite chord midpoint (1,0), while bulge_kind is Degenerate and bulge_arc rejects. EV:MEASURED evidence/gba_cs-O0.txt:13 EV:CELL F05.bulge.C1 evidence/gba_b4_matrix EV:CELL F05.bulge.C2 evidence/gba_b4_matrix EV:SOURCE nscad/include/nscad/geometry.hpp:569-571 EV:SOURCE nscad/src/geometry/Geometry.cpp:548-553 EV:SOURCE LES-INTERNAL-002
- nscad::kernel::bulge_ring_signed_area CONTRACT=WRONG FINDING F-4. Zero-bulge square ring=4; a NaN first bulge also returns 4. A one-point NaN span returns 0 while signed_area returns nan. An excess NaN bulge after the semicircle ring leaves 5.5707963267948966, the same as the base semicircle ring (FINDING F-5). EV:MEASURED evidence/gba_cs-O0.txt:14 EV:CELL F08.bulges.C1 evidence/gba_b5_matrix-2 EV:CELL F08.C11 evidence/gba_b5_matrix-2 EV:SOURCE nscad/src/geometry/Geometry.cpp:587-596 EV:SOURCE LES-GEOMETRY-017 EV:SOURCE LES-INTERNAL-002
- nscad::kernel::bulge_segment_area CONTRACT=WRONG FINDING F-3. NaN bulge, +Inf bulge, NaN p1.x and DBL_MAX p1.x all return the finite sentinel 0. EV:MEASURED evidence/gba_cs-O0.txt:13 EV:CELL F07.bulge.C1 evidence/gba_b5_matrix-2 EV:CELL F07.p1.C1 evidence/gba_b5_matrix-2 EV:CELL F07.p1.C5 evidence/gba_b5_matrix-2 EV:SOURCE nscad/include/nscad/geometry.hpp:574-576 EV:SOURCE nscad/src/geometry/Geometry.cpp:564-567 EV:SOURCE LES-INTERNAL-002
- nscad::kernel::bulge_segment_length CONTRACT=WRONG FINDING F-2. NaN bulge and +Inf bulge on (0,0)-(2,0) return the finite chord length 2. EV:MEASURED evidence/gba_cs-O0.txt:13 EV:CELL F06.bulge.C1 evidence/gba_b4_matrix EV:CELL F06.bulge.C2 evidence/gba_b4_matrix EV:SOURCE nscad/include/nscad/geometry.hpp:572-573 EV:SOURCE nscad/src/geometry/Geometry.cpp:556-561 EV:SOURCE LES-INTERNAL-002
- nscad::kernel::bulge_to_arc CONTRACT=REJECT. NaN bulge returns hit 0 and leaves the seeded radius 7 unchanged. EV:MEASURED evidence/gba_cs-O0.txt:13 EV:SOURCE nscad/include/nscad/geometry.hpp:590-594 EV:SOURCE nscad/src/geometry/Geometry.cpp:534-545 EV:SOURCE LES-GEOMETRY-009
- nscad::kernel::calculate_diameter CONTRACT=OK. Diameter from (0,0) to (2,0) has error 0, measured_length 2, text x=1. The chord-midpoint formula places dimension text; it does not consume a bulge. EV:MEASURED evidence/gba_cs-O0.txt:16 EV:SOURCE nscad/src/dimension/Dimension.cpp:298-299
- nscad::kernel::grip_points CONTRACT=WRONG FINDING F-1. An in-memory open polyline (0,0)-(2,0) with a NaN bulge yields 3 grips and a finite midpoint grip (1,0). The same polyline with bulge 1 yields midpoint y=-1. grip_points calls bulge_midpoint and inherits the finite chord-midpoint fallback. EV:MEASURED evidence/gba_cs-O0.txt:15 EV:MEASURED evidence/gba_cs2-O0.txt:16 EV:SOURCE nscad/src/edit/Grip.cpp:47-48 EV:SOURCE LES-INTERNAL-002
- nscad::kernel::snap CONTRACT=WRONG FINDING F-1. Midpoint snap to cursor (1,0) on the in-memory NaN-bulge polyline snaps=1 at (1,0). The bulge-1 polyline snaps at y=-1 for cursor (1,-1). snap calls bulge_midpoint and inherits the finite chord-midpoint fallback. EV:MEASURED evidence/gba_cs-O0.txt:15 EV:SOURCE nscad/src/snap/SnapEngine.cpp:295-296 EV:SOURCE LES-INTERNAL-002
- nscad::kernel::stretch_grip CONTRACT=OK. A stored unit semicircle has midpoint grip (1,-1); stretch_grip to (1,-1) returns 0 Ok. A NaN bulge cannot be stored: add_polyline nan_id=0. EV:MEASURED evidence/gba_cs2-O0.txt:13-14 EV:SOURCE nscad/src/edit/Grip.cpp:349-350 EV:SOURCE nscad/src/database/DatabaseValidation.cpp:521-524
- nscad::kernel::tessellate_bulge CONTRACT=OK. The header documents that a non-finite bulge returns the chord {p1, p2}. NaN bulge on (0,0)-(2,0) returns 2 points with second x=2; bulge 1 returns 13 points. EV:MEASURED evidence/gba_cs-O0.txt:13 EV:SOURCE nscad/include/nscad/geometry.hpp:596-600 EV:SOURCE nscad/src/geometry/Geometry.cpp:667-673
- nscad::kernel::tessellate_polyline CONTRACT=SILENT_DROP FINDING F-7. Closed square with semicircle bulges tessellates to 15 points; the same ring with an excess NaN bulge also returns 15 points, so the extra NaN is ignored. NaN bulge on the open two-point span returns 2 points through the documented tessellate_bulge chord fallback. EV:MEASURED evidence/gba_cs-O0.txt:14 EV:SOURCE nscad/src/geometry/Geometry.cpp:610-621 EV:SOURCE nscad/include/nscad/geometry.hpp:583-585 EV:SOURCE LES-GEOMETRY-017

## Findings

- FINDING F-1: bulge_midpoint, grip_points and snap return a finite chord midpoint on a NaN bulge. EV:MEASURED evidence/gba_cs-O0.txt:13 EV:MEASURED evidence/gba_cs-O0.txt:15 EV:MEASURED evidence/gba_cs2-O0.txt:16
- FINDING F-2: bulge_segment_length returns the finite chord length 2 on a NaN or +Inf bulge. EV:MEASURED evidence/gba_cs-O0.txt:13
- FINDING F-3: bulge_segment_area returns 0 on NaN bulge, Inf bulge, NaN point and DBL_MAX point. EV:MEASURED evidence/gba_cs-O0.txt:13
- FINDING F-4: bulge_ring_signed_area absorbs a NaN bulge as area 0 and returns 0 on a one-point NaN span. EV:MEASURED evidence/gba_cs-O0.txt:14
- FINDING F-5: bulge_ring_signed_area ignores an excess NaN bulge past the vertex count. EV:MEASURED evidence/gba_cs-O0.txt:14 EV:SOURCE LES-GEOMETRY-017
- FINDING F-6: arc_segment_bounds and CadEntity::bounds return a finite chord box for a NaN bulge on finite endpoints. EV:MEASURED evidence/gba_cs-O0.txt:13 EV:MEASURED evidence/gba_cs-O0.txt:15 EV:SOURCE LES-INTERNAL-002
- FINDING F-7: tessellate_polyline ignores an excess NaN bulge and keeps the 15-point semicircle tessellation. EV:MEASURED evidence/gba_cs-O0.txt:14 EV:SOURCE LES-GEOMETRY-017

## Not defects

- bulge_arc and bulge_to_arc reject a NaN bulge and bulge_to_arc preserves the seeded radius 7. EV:MEASURED evidence/gba_cs-O0.txt:13
- tessellate_bulge returns the documented two-point chord for a NaN bulge. EV:MEASURED evidence/gba_cs-O0.txt:13 EV:SOURCE nscad/include/nscad/geometry.hpp:598-600
- polyline_bulge_error, through add_polyline, rejects a NaN bulge with InvalidCoordinates. EV:MEASURED evidence/gba_cs2-O0.txt:13
- chord_frame, hits_against, calculate_diameter, rad_to_deg, build_chain and stretch_grip do not reproduce the wave 1 finite NaN-bulge fallback on the measured inputs. EV:MEASURED evidence/gba_cs-O0.txt:16-17 EV:MEASURED evidence/gba_cs2-O0.txt:13-15
