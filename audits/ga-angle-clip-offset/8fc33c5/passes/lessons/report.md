# Lessons

Unit ga-angle-clip-offset. Pass lessons. Kernel commit 8fc33c5. Pending Tree 4.1.3 carries no contract for this unit.

## Scope

- LESSONS rows from tables/lists.tsv: LES-POLICY-006, LES-POLICY-007, LES-POLICY-009, LES-MATH-001, LES-MATH-002, LES-MATH-009, LES-GEOMETRY-009, LES-GEOMETRY-010, LES-GEOMETRY-011, LES-GEOMETRY-012. Unit functions are signed_area, angle, normalize_angle, clip_line_to_box, extend_segment, and offset_polygon_variable in nscad/src/geometry/Geometry.cpp. EV:SOURCE nscad/src/geometry/Geometry.cpp:239 EV:SOURCE nscad/src/geometry/Geometry.cpp:256 EV:SOURCE nscad/src/geometry/Geometry.cpp:260 EV:SOURCE nscad/src/geometry/Geometry.cpp:269 EV:SOURCE nscad/src/geometry/Geometry.cpp:320 EV:SOURCE nscad/src/geometry/Geometry.cpp:331

## Method

- Read lessons.md in full. For each LESSONS id, compare the Applies To pattern with the six unit functions. Measure runtime with one probe when the pattern can be present or absent at a named input. Every answer line names the lesson id and carries a SOURCE tag for that id.

## Commands

- Probe: `python3 scripts/run_probe.py --driver /tmp/gaco_les.cpp --evidence-dir audits/ga-angle-clip-offset/8fc33c5/evidence --name gaco_les`. Result IDENTICAL at -O0 and -O2.
- Reference: `python3 scripts/ref_oracle.py --spec /tmp/gaco_les_na.json --evidence-dir audits/ga-angle-clip-offset/8fc33c5/evidence --name gaco_les_na`. Spec omits measured_from. Exit 1 because two fields are OUTSIDE.

## Contracts

- LES-POLICY-006 APPLIES=NO. The lesson applies to a clamp of a caller-supplied tolerance, step, or error bound. clip_line_to_box clamps enter and exit coordinates to the box after Liang-Barsky, which is a geometric clip and not an error-bound floor. tessellate_bulge still clamps steps with `if (steps > 256) steps = 256` at nscad/src/geometry/Geometry.cpp:591; that function is outside this unit list. Finite clip of (-1,5)-(11,5) against [0,10]x[0,10] measured hit 1, enter 0,5, exit 10,5. EV:SOURCE LES-POLICY-006 EV:SOURCE nscad/src/geometry/Geometry.cpp:312-315 EV:SOURCE nscad/src/geometry/Geometry.cpp:590-591 EV:MEASURED evidence/gaco_les-O0.txt:16 EV:MEASURED evidence/gaco_les-O2.txt:16

- LES-POLICY-007 APPLIES=NO. The lesson is an audit-process rule: trace every caller before a count or off-by-one claim. None of the six unit functions returns a tessellation point count. tessellate_polyline is the sole AST caller of tessellate_bulge and drops the shared start of each arc at nscad/src/geometry/Geometry.cpp:510-512; both functions sit outside this unit list. EV:SOURCE LES-POLICY-007 EV:SOURCE nscad/src/geometry/Geometry.cpp:487-512 EV:SOURCE nscad/src/geometry/Geometry.cpp:551

- LES-POLICY-009 APPLIES=NO. The lesson applies to a call of a checked conversion whose false branch is undocumented. The only checked_ceil_to_size call in Geometry.cpp is tessellate_bulge at nscad/src/geometry/Geometry.cpp:587, with fallback steps = 256. None of the six unit functions calls checked_floor_to_int64, checked_ceil_to_int64, checked_floor_to_size, checked_ceil_to_size, or checked_stream_size. EV:SOURCE LES-POLICY-009 EV:SOURCE nscad/src/geometry/Geometry.cpp:585-591 EV:SOURCE nscad/src/geometry/Geometry.cpp:239-354

- LES-MATH-001 APPLIES=YES. normalize_angle reduces with std::fmod(rad, TWO_PI) at nscad/src/geometry/Geometry.cpp:261. TWO_PI is the double 6.28318530717958647692 at nscad/include/nscad/geometry.hpp:34. Input 1e7 measured 2.7075436367120531. The independent true 2*pi remainder is 2.707543636322236, abs 3.89817e-10, rel 1.43974e-10, ulp 877790, OUTSIDE. The same measured value matches mod_double_2pi with abs 0. reduce_large_angle(1e7) folded into [0, 2*pi) measured 2.707543636322236. Input TWO_PI measured 0, which matches mod_double_2pi and is OUTSIDE the true 2*pi remainder 6.283185307179586. EV:SOURCE LES-MATH-001 EV:SOURCE nscad/src/geometry/Geometry.cpp:260-266 EV:SOURCE nscad/include/nscad/geometry.hpp:34 EV:SOURCE Tree-1.4 EV:MEASURED evidence/gaco_les-O0.txt:13 EV:MEASURED evidence/gaco_les-O2.txt:13 EV:REFERENCE evidence/gaco_les_na.ref.txt:8 EV:REFERENCE evidence/gaco_les_na.ref.txt:9 EV:REFERENCE evidence/gaco_les_na.ref.txt:11 EV:CELL F03.rad.C5 evidence/gaco_b1_matrix

- LES-MATH-002 APPLIES=NO. The lesson applies to sin, cos, or sincos of a stored or user-supplied angle that can exceed 2^20. angle returns math::atan2(to.y - from.y, to.x - from.x). normalize_angle does not evaluate sine or cosine. ChordFrame::at calls math::sin at nscad/src/geometry/Geometry.cpp:44-45; that helper is outside this unit list. East direction measured 0. Coincident points measured 0. EV:SOURCE LES-MATH-002 EV:SOURCE nscad/src/geometry/Geometry.cpp:256-257 EV:SOURCE nscad/src/geometry/Geometry.cpp:260-266 EV:SOURCE nscad/src/geometry/Geometry.cpp:44-45 EV:MEASURED evidence/gaco_les-O0.txt:14 EV:MEASURED evidence/gaco_les-O2.txt:14

- LES-MATH-009 APPLIES=YES. The lesson lists surviving libm calls on paths that claim bit-identical output. normalize_angle still calls std::fmod at nscad/src/geometry/Geometry.cpp:261. Input 0 measured 0. Input -0 measured -0. Input NaN, +Inf, and -Inf each measured nan, matching the header sentence that non-finite input returns NaN. Input 1e7 measured 2.7075436367120531, the double-TWO_PI remainder. EV:SOURCE LES-MATH-009 EV:SOURCE nscad/src/geometry/Geometry.cpp:260-266 EV:SOURCE nscad/include/nscad/geometry.hpp:518 EV:MEASURED evidence/gaco_les-O0.txt:13 EV:MEASURED evidence/gaco_les-O2.txt:13 EV:REFERENCE evidence/gaco_les_na.ref.txt:9 EV:CELL F03.rad.C1 evidence/gaco_b1_matrix EV:CELL F03.rad.C2 evidence/gaco_b1_matrix EV:CELL F03.rad.C3 evidence/gaco_b1_matrix

- LES-GEOMETRY-009 APPLIES=NO. The lesson applies to a function that returns bool and writes an intersection or hit into an out Point2D. clip_line_to_box returns ClipLineResult by value. NaN p1 measured hit 0 with enter 0,0. offset_polygon_variable returns a vector; a NaN vertex measured empty size 0. intersect_line_circle still writes out_i1 at nscad/src/geometry/Geometry.cpp:645 before the finite_pt check at :647-649; that function is outside this unit list. EV:SOURCE LES-GEOMETRY-009 EV:SOURCE nscad/src/geometry/Geometry.cpp:269-276 EV:SOURCE nscad/src/geometry/Geometry.cpp:331-346 EV:SOURCE nscad/src/geometry/Geometry.cpp:645-649 EV:MEASURED evidence/gaco_les-O0.txt:16 EV:MEASURED evidence/gaco_les-O2.txt:16 EV:MEASURED evidence/gaco_les-O0.txt:18 EV:MEASURED evidence/gaco_les-O2.txt:18

- LES-GEOMETRY-010 APPLIES=NO. The lesson applies to an on-segment test of a parameter t in [0, 1] without multiplying by segment length. intersect_segments calls detail::param_on_segment at nscad/src/geometry/Geometry.cpp:166. clip_line_to_box keeps Liang-Barsky t0 and t1 inside [0, 1] by construction and does not compare raw t to GEOMETRIC_EPS. Finite clip measured enter 0,5 and exit 10,5 on the box edges. EV:SOURCE LES-GEOMETRY-010 EV:SOURCE nscad/src/geometry/Geometry.cpp:286-301 EV:SOURCE nscad/src/geometry/Geometry.cpp:165-167 EV:SOURCE nscad/src/internal/tolerance.hpp:33-34 EV:MEASURED evidence/gaco_les-O0.txt:16 EV:MEASURED evidence/gaco_les-O2.txt:16

- LES-GEOMETRY-011 APPLIES=NO. The lesson applies to a boolean predicate on two segments that should stay invariant when the segments are exchanged. segments_overlap checks both supporting lines at nscad/src/geometry/Geometry.cpp:202-214 and is outside this unit list. clip_line_to_box swap of (-1,5)-(11,5) measured enter 0,5 exit 10,5 forward and enter 10,5 exit 0,5 swapped, so the clipped endpoints exchange with the inputs. EV:SOURCE LES-GEOMETRY-011 EV:SOURCE nscad/src/geometry/Geometry.cpp:202-214 EV:SOURCE nscad/src/geometry/Geometry.cpp:269-317 EV:MEASURED evidence/gaco_les-O0.txt:16 EV:MEASURED evidence/gaco_les-O2.txt:16

- LES-GEOMETRY-012 APPLIES=NO. The lesson applies to a closest-point-on-segment or point-to-segment distance helper with endpoint clamp branches. closest_point_on_segment gates finite_pt at nscad/src/geometry/Geometry.cpp:65-67 and is outside this unit list. extend_segment has no finite_pt gate: NaN p1 measured nan,nan and +Inf p1 measured nan,0 then nan,0, so this probe did not observe an Inf input clamped onto a finite endpoint. clip_line_to_box gates p1 and p2 with finite_pt; NaN p1 measured hit 0. EV:SOURCE LES-GEOMETRY-012 EV:SOURCE nscad/src/geometry/Geometry.cpp:64-67 EV:SOURCE nscad/src/geometry/Geometry.cpp:320-328 EV:SOURCE nscad/src/geometry/Geometry.cpp:269-272 EV:MEASURED evidence/gaco_les-O0.txt:17 EV:MEASURED evidence/gaco_les-O2.txt:17 EV:MEASURED evidence/gaco_les-O0.txt:16 EV:MEASURED evidence/gaco_les-O2.txt:16

## Measurements

- F01 signed_area of (0,0),(4,0),(0,3) measured 6. A NaN vertex measured nan. A two-point span measured 0. EV:MEASURED evidence/gaco_les-O0.txt:15 EV:MEASURED evidence/gaco_les-O2.txt:15 EV:SOURCE nscad/src/geometry/Geometry.cpp:239-253

- F02 angle of a NaN from-point measured nan. EV:MEASURED evidence/gaco_les-O0.txt:14 EV:MEASURED evidence/gaco_les-O2.txt:14 EV:SOURCE nscad/src/geometry/Geometry.cpp:256-257

- F03 normalize_angle(0) measured 0 versus true mod_2pi abs 0. EV:MEASURED evidence/gaco_les-O0.txt:13 EV:MEASURED evidence/gaco_les-O2.txt:13 EV:REFERENCE evidence/gaco_les_na.ref.txt:14

- F04 clip against a box whose min_pt.x is NaN and empty is false measured hit 1 and enter -1,5. The header requires false for non-finite input. EV:MEASURED evidence/gaco_les-O0.txt:16 EV:MEASURED evidence/gaco_les-O2.txt:16 EV:SOURCE nscad/src/geometry/Geometry.cpp:269-276 EV:SOURCE nscad/include/nscad/geometry.hpp:510-511

- F05 extend of (0,0)-(10,0) by 1 m measured first -1,0 and second 11,0. Zero-length (2,3)-(2,3) measured 2,3. EV:MEASURED evidence/gaco_les-O0.txt:17 EV:MEASURED evidence/gaco_les-O2.txt:17 EV:SOURCE nscad/src/geometry/Geometry.cpp:320-328

- F06 offset of a 10 m square with insets 1 measured size 4 and first vertex 1,1. EV:MEASURED evidence/gaco_les-O0.txt:18 EV:MEASURED evidence/gaco_les-O2.txt:18 EV:SOURCE nscad/src/geometry/Geometry.cpp:331-354

## Findings

- FINDING F-1. LES-MATH-001 and LES-MATH-009 apply: normalize_angle reduces by std::fmod against the rounded double TWO_PI. Input 1e7 measured 2.7075436367120531 versus true 2*pi remainder 2.707543636322236, abs 3.89817e-10. EV:SOURCE LES-MATH-001 EV:SOURCE LES-MATH-009 EV:SOURCE nscad/src/geometry/Geometry.cpp:261 EV:MEASURED evidence/gaco_les-O0.txt:13 EV:MEASURED evidence/gaco_les-O2.txt:13 EV:REFERENCE evidence/gaco_les_na.ref.txt:8 EV:REFERENCE evidence/gaco_les_na.ref.txt:9

## Not defects

- LES-POLICY-006, LES-POLICY-007, and LES-POLICY-009 name Geometry.cpp sites in tessellate_bulge and tessellate_polyline, which are outside the six unit functions of ga-angle-clip-offset. EV:SOURCE LES-POLICY-006 EV:SOURCE LES-POLICY-007 EV:SOURCE LES-POLICY-009 EV:SOURCE nscad/src/geometry/Geometry.cpp:487-512 EV:SOURCE nscad/src/geometry/Geometry.cpp:551-591

- LES-MATH-002 does not apply: the unit angle path is math::atan2, and normalize_angle does not call sin or cos. EV:SOURCE LES-MATH-002 EV:SOURCE nscad/src/geometry/Geometry.cpp:256-257 EV:MEASURED evidence/gaco_les-O0.txt:14 EV:MEASURED evidence/gaco_les-O2.txt:14

- LES-GEOMETRY-009, LES-GEOMETRY-010, LES-GEOMETRY-011, and LES-GEOMETRY-012 name intersect_lines, intersect_segments, segments_overlap, and closest_point_on_segment, which sit in the same file and outside this unit list. EV:SOURCE LES-GEOMETRY-009 EV:SOURCE LES-GEOMETRY-010 EV:SOURCE LES-GEOMETRY-011 EV:SOURCE LES-GEOMETRY-012 EV:SOURCE nscad/src/geometry/Geometry.cpp:64-67 EV:SOURCE nscad/src/geometry/Geometry.cpp:165-167 EV:SOURCE nscad/src/geometry/Geometry.cpp:202-214
