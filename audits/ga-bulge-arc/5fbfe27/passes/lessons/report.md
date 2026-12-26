# lessons: ga-bulge-arc

## Scope

Unit ga-bulge-arc, file nscad/src/geometry/Geometry.cpp, functions F01-F08: bulge_kind, is_arc_bulge, bulge_arc, bulge_to_arc, bulge_midpoint, bulge_segment_length, bulge_segment_area, bulge_ring_signed_area. Pending Kernel Design Tree branches 4.2-4.4 carry no contract. Each LESSONS row of tables/lists.tsv is answered below.

## Commands

Probe: python3 scripts/run_probe.py --driver /tmp/gba_les.cpp --evidence-dir audits/ga-bulge-arc/5fbfe27/evidence --name gba_les
The probe printed IDENTICAL bodies at -O0 and -O2. Command record: evidence/gba_les.commands.txt

## Lessons checked

- LES-POLICY-006 APPLIES=NO. F01-F08 take no caller-supplied chord-error bound and apply no step clamp. Same-file caller tessellate_bulge clamps steps to [2, 256]; a 0.0105 rad arc at R=1e8 m with bound 0.01 m returned 257 points and max midpoint sagitta 0.0210285484790802, the documented cap regime. EV:SOURCE LES-POLICY-006 EV:SOURCE nscad/src/geometry/Geometry.cpp:473-597 EV:SOURCE nscad/src/geometry/Geometry.cpp:703-704 EV:SOURCE nscad/include/nscad/geometry.hpp:601-602 EV:MEASURED evidence/gba_les-O0.txt:22 EV:MEASURED evidence/gba_les-O0.txt:25
- LES-POLICY-007 APPLIES=NO. F01-F08 return a kind, bool, arc, point, length or area; none of those results is a point list that a caller deduplicates. Same-file tessellate_polyline is the sole caller of tessellate_bulge and, on an open two-point semicircle, kept tess_n=257 and poly_n=257. EV:SOURCE LES-POLICY-007 EV:SOURCE nscad/src/geometry/Geometry.cpp:600-627 EV:SOURCE nscad/src/geometry/Geometry.cpp:664 EV:MEASURED evidence/gba_les-O0.txt:23
- LES-POLICY-009 APPLIES=NO. F01-F08 do not call checked_ceil_to_size or the other checked conversions. The same-file call is tessellate_bulge, which falls back to 256 steps when the conversion returns false. EV:SOURCE LES-POLICY-009 EV:SOURCE nscad/src/geometry/Geometry.cpp:698-702 EV:SOURCE nscad/src/geometry/Geometry.cpp:473-597
- LES-GEOMETRY-009 APPLIES=YES. bulge_arc and bulge_to_arc return bool and write out-parameters only on success. NaN bulge: arc_nan_hit=0 preserved=1 radius=7; to_nan_hit=0 preserved=1 with seed (3,4), radius 5, start 0.25, end 0.75. Unit semicircle: arc_ok_hit=1 radius=1. EV:SOURCE LES-GEOMETRY-009 EV:SOURCE nscad/src/geometry/Geometry.cpp:495-531 EV:SOURCE nscad/src/geometry/Geometry.cpp:534-545 EV:SOURCE nscad/include/nscad/geometry.hpp:564-568 EV:SOURCE nscad/include/nscad/geometry.hpp:590-594 EV:MEASURED evidence/gba_les-O0.txt:13-15
- LES-GEOMETRY-010 APPLIES=NO. F01-F08 have no segment-parameter window on t in [0, 1]. bulge_kind compares sagitta and chord length with GEOMETRIC_EPS; same-file intersect_segments calls detail::param_on_segment. EV:SOURCE LES-GEOMETRY-010 EV:SOURCE nscad/src/geometry/Geometry.cpp:482-485 EV:SOURCE nscad/src/geometry/Geometry.cpp:203 EV:SOURCE nscad/src/internal/tolerance.hpp:33
- LES-GEOMETRY-011 APPLIES=NO. F01-F08 are not a two-segment overlap predicate. Swap of endpoints (0,0)-(2,0) bulge 0.5 keeps kind_fwd=arc kind_rev=arc same=1, which is endpoint order of one segment. EV:SOURCE LES-GEOMETRY-011 EV:SOURCE nscad/src/geometry/Geometry.cpp:473-488 EV:MEASURED evidence/gba_les-O0.txt:24
- LES-GEOMETRY-012 APPLIES=NO. F01-F08 are not closest-point-on-segment or point-to-segment distance helpers and have no endpoint clamp branches. EV:SOURCE LES-GEOMETRY-012 EV:SOURCE nscad/src/geometry/Geometry.cpp:473-597 EV:SOURCE nscad/src/geometry/Geometry.cpp:102-103
- LES-GEOMETRY-013 APPLIES=YES. bulge_arc writes start_angle through normalize_angle, and bulge_to_arc writes end_angle through normalize_angle. Unit semicircle: start=3.1415926535897931 end=0, both in [0, TWO_PI). Geometry.cpp has no std::fmod. EV:SOURCE LES-GEOMETRY-013 EV:SOURCE nscad/src/geometry/Geometry.cpp:523 EV:SOURCE nscad/src/geometry/Geometry.cpp:544 EV:SOURCE nscad/src/geometry/Geometry.cpp:305-370 EV:MEASURED evidence/gba_les-O0.txt:16
- LES-GEOMETRY-014 APPLIES=NO. F01-F08 are not a line clip against a Bounds2D. Same-file clip_line_to_box is outside this unit. EV:SOURCE LES-GEOMETRY-014 EV:SOURCE nscad/src/geometry/Geometry.cpp:373-424 EV:SOURCE nscad/src/geometry/Geometry.cpp:473-597
- LES-GEOMETRY-015 APPLIES=NO. F01-F08 do not extend a segment along its direction. Same-file extend_segment is outside this unit. EV:SOURCE LES-GEOMETRY-015 EV:SOURCE nscad/src/geometry/Geometry.cpp:427-439 EV:SOURCE nscad/src/geometry/Geometry.cpp:473-597
- LES-GEOMETRY-016 APPLIES=YES. bulge_kind gates both endpoints with finite_pt before length and atan is not used there; bulge_arc writes start_angle from atan2 only after that gate. NaN p1: kind=degenerate, arc_hit=0, preserved=1. +Inf p2: kind=degenerate, is_arc=0. EV:SOURCE LES-GEOMETRY-016 EV:SOURCE nscad/src/geometry/Geometry.cpp:474 EV:SOURCE nscad/src/geometry/Geometry.cpp:523 EV:SOURCE nscad/include/nscad/geometry.hpp:416-422 EV:MEASURED evidence/gba_les-O0.txt:17-18
- LES-GEOMETRY-017 APPLIES=YES. bulge_ring_signed_area takes std::span<const double> bulges and loops only i < n && i < bulges.size(), so an excess NaN past the four square points is not scanned. ring_base=5.5707963267948966 ring_excess_nan=5.5707963267948966 same=1. Header says a missing value reads as 0 and does not state the excess-span rule. EV:SOURCE LES-GEOMETRY-017 EV:SOURCE nscad/src/geometry/Geometry.cpp:587-597 EV:SOURCE nscad/include/nscad/geometry.hpp:578-581 EV:MEASURED evidence/gba_les-O0.txt:20
- LES-GEOMETRY-018 APPLIES=YES. bulge_ring_signed_area is a signed-area entry on a point span, distinct from Geometry::signed_area. Two-point NaN span: signed_area nan and ring nan. One-point NaN span: signed_area nan while ring returns 0 because n < 2 returns before the signed_area call. Header of the ring function does not document non-finite vertices. EV:SOURCE LES-GEOMETRY-018 EV:SOURCE nscad/src/geometry/Geometry.cpp:587-593 EV:SOURCE nscad/src/geometry/Geometry.cpp:276-284 EV:SOURCE nscad/include/nscad/geometry.hpp:527-530 EV:SOURCE nscad/include/nscad/geometry.hpp:578-581 EV:MEASURED evidence/gba_les-O0.txt:21

## Measurements

- Probe gba_les at commit 5fbfe271437e printed identical -O0 and -O2 bodies. EV:MEASURED evidence/gba_les-O0.txt:13 EV:MEASURED evidence/gba_les-O2.txt:13
- NaN bulge on (0,0)-(2,0): kind=degenerate, midpoint (1,0) finite, length=2, area=0. EV:MEASURED evidence/gba_les-O0.txt:19
- LES-GEOMETRY-009 failure preservation and success write are on lines 13-15 of the same probe. EV:MEASURED evidence/gba_les-O0.txt:13-15
- LES-GEOMETRY-017 excess NaN bulge left the ring area unchanged at 5.5707963267948966. EV:MEASURED evidence/gba_les-O0.txt:20
- LES-GEOMETRY-018 one-point NaN ring=0 while signed_area is NaN; two-point NaN ring is NaN. EV:MEASURED evidence/gba_les-O0.txt:21

## Findings

- LES-GEOMETRY-017 pattern is present: an excess NaN bulge past the vertex count is ignored and the ring stays 5.5707963267948966. EV:SOURCE LES-GEOMETRY-017 EV:MEASURED evidence/gba_les-O0.txt:20 EV:SOURCE nscad/src/geometry/Geometry.cpp:594
- LES-GEOMETRY-018 pattern is present on the one-point NaN span: ring returns 0 while signed_area returns NaN, and the ring header does not document non-finite vertices. EV:SOURCE LES-GEOMETRY-018 EV:MEASURED evidence/gba_les-O0.txt:21 EV:SOURCE nscad/src/geometry/Geometry.cpp:590-591 EV:SOURCE nscad/include/nscad/geometry.hpp:578-581

## Not defects

- LES-POLICY-006 short-arc tessellation at the 256-step cap is outside F01-F08; the header states that max_chord_error is not guaranteed at that cap. EV:SOURCE LES-POLICY-006 EV:SOURCE nscad/include/nscad/geometry.hpp:601-602 EV:MEASURED evidence/gba_les-O0.txt:22
- LES-GEOMETRY-009 out-parameters of bulge_arc and bulge_to_arc stayed at the seed on NaN bulge. EV:SOURCE LES-GEOMETRY-009 EV:MEASURED evidence/gba_les-O0.txt:13-14
- LES-GEOMETRY-013 start and end of the unit semicircle lie in [0, TWO_PI). EV:SOURCE LES-GEOMETRY-013 EV:MEASURED evidence/gba_les-O0.txt:16
