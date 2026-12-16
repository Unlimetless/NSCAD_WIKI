# Internal audit: geometry-analytic

## Scope

Unit id geometry-analytic. Audited file: nscad/src/geometry/Geometry.cpp (definitions from distance at line 58 through intersect_line_arc at line 654). source_commit 0730f1e. Tree-4.1.2 is pending and carries no contract, so no finding is mapped to it. Carry-over backlog items: none. nscad/ and the wiki repo were not modified. Outputs are only under audits/geometry-analytic/0730f1e/.

## Method

Read index.md, wiki/sources/mod-geometry.md, and lessons.md (Kernel Design Tree and every LES record) before the probes. Callers and the PARALLEL_REL_TOL tolerance query used python3 scripts/query_index.py. Runtime claims come only from run_probe.py outputs and ref_oracle.py outputs under evidence/. -O0 and -O2 bodies are identical for every probe (compare result IDENTICAL), so a measured claim cites the -O0 file. Numeric claims for oracle operations also cite ga_ref.ref.txt or ga_angles.ref.txt. NaN and Inf inputs have no reference value.

## Commands

Probes and oracles (also listed in reproduce.md):

python3 scripts/run_probe.py --driver /tmp/ga-probes/ga_meas.cpp --evidence-dir audits/geometry-analytic/0730f1e/evidence --name ga_meas

python3 scripts/run_probe.py --driver /tmp/ga-probes/ga_args.cpp --evidence-dir audits/geometry-analytic/0730f1e/evidence --name ga_args

python3 scripts/run_probe.py --driver /tmp/ga-probes/ga_rest.cpp --evidence-dir audits/geometry-analytic/0730f1e/evidence --name ga_rest

python3 scripts/run_probe.py --driver /tmp/ga-probes/ga_caller.cpp --evidence-dir audits/geometry-analytic/0730f1e/evidence --name ga_caller

python3 scripts/ref_oracle.py --spec /tmp/ga-probes/ga_ref.json --evidence-dir audits/geometry-analytic/0730f1e/evidence --name ga_ref

python3 scripts/ref_oracle.py --spec /tmp/ga-probes/ga_angles.json --evidence-dir audits/geometry-analytic/0730f1e/evidence --name ga_angles

Compile and run lines are the eight lines in evidence/ga_meas.commands.txt, evidence/ga_args.commands.txt, evidence/ga_rest.commands.txt and evidence/ga_caller.commands.txt (git archive, cmake -O0, build kernel, c++ link, run, then the same for -O2).

Callers and tolerance:

python3 scripts/query_index.py --callers Geometry::intersect_lines

python3 scripts/query_index.py --callers Geometry::intersect_segments

python3 scripts/query_index.py --callers Geometry::intersect_circle_circle

python3 scripts/query_index.py --callers Geometry::is_angle_on_arc

python3 scripts/query_index.py --callers Geometry::normalize_angle

python3 scripts/query_index.py --callers Geometry::clip_line_to_box

python3 scripts/query_index.py --callers Geometry::segments_overlap

python3 scripts/query_index.py --callers Geometry::closest_point_on_segment

python3 scripts/query_index.py --callers Geometry::extend_segment

python3 scripts/query_index.py --callers Geometry::angle

python3 scripts/query_index.py --callers Geometry::bulge_to_arc

python3 scripts/query_index.py --callers Geometry::tessellate_bulge

python3 scripts/query_index.py --tolerance PARALLEL_REL_TOL

Copy-sweep searches (nscad/src and nscad/include):

rg -n PARALLEL_REL_TOL nscad --glob '*.cpp' --glob '*.hpp'

rg -n "std::fmod\\(" nscad/src --glob '*.cpp'

rg -n "r1 \\* r1 - a \\* a|1\\.0 \\+ policy::GEOMETRIC_EPS|\\(radius - h\\) \\* \\(radius \\+ h\\)" nscad --glob '*.cpp' --glob '*.hpp'

rg -n "param_on_segment|arc_angle_tol|is_angle_on_arc" nscad/src/edit/EditTrim.cpp

rg -n angle_on_ccw_arc nscad/src/snap/SnapEngine.cpp

## Reproduce

See audits/geometry-analytic/0730f1e/reproduce.md. Evidence stems: ga_meas, ga_args, ga_rest, ga_caller, ga_ref, ga_angles.

## Lessons checked

| ID | In this unit | Evidence |
|---|---|---|
| LES-POLICY-004 | Present. intersect_segments uses a dimensionless t window; is_angle_on_arc uses a fixed ANGLE_EPS. The shared helpers param_on_segment and arc_angle_tol are not called. | EV:SOURCE LES-POLICY-004 EV:SOURCE nscad/src/geometry/Geometry.cpp:133 EV:SOURCE nscad/src/internal/tolerance.hpp:33 EV:MEASURED evidence/ga_meas-O0.txt:40-48 |
| LES-POLICY-005 | Present. The segment window compares t with GEOMETRIC_EPS (metres) with no length factor. On a 1e8 segment the accepted gap is 50 m; on a 0.015625 segment a 9.54e-7 m gap is rejected. | EV:SOURCE LES-POLICY-005 EV:MEASURED evidence/ga_meas-O0.txt:40-48 EV:REFERENCE evidence/ga_ref.ref.txt:61 |
| LES-POLICY-006 | The old 0.01 rad floor is absent: a large-radius short arc at error 0.01 has sagitta 0.0078125. A different override is present: when 1 - err/r rounds to 1, dtheta stays PI/16 and a below-cap run violates the requested sagitta. | EV:SOURCE LES-POLICY-006 EV:MEASURED evidence/ga_meas-O0.txt:222-227 |
| LES-POLICY-007 | Applied. tessellate_polyline drops arc.front() and, on a closed ring, the closing point. The measured closed count is that drop, not an off-by-one. | EV:SOURCE LES-POLICY-007 EV:SOURCE nscad/src/geometry/Geometry.cpp:450-452 EV:MEASURED evidence/ga_meas-O0.txt:230-233 |
| LES-POLICY-008 | Applied. Every probe status is EXIT 0 at both levels and the compare files say IDENTICAL. No floating-point flag claim is made. | EV:SOURCE LES-POLICY-008 EV:MEASURED evidence/ga_meas-O0.txt:11 EV:MEASURED evidence/ga_args-O0.txt:11 EV:MEASURED evidence/ga_rest-O0.txt:11 EV:MEASURED evidence/ga_caller-O0.txt:11 |
| LES-POLICY-009 | The checked_ceil_to_size failure path exists and falls back to 256. The 1e-9 run at chord 2e8 does not take it: n=17, not 257. | EV:SOURCE LES-POLICY-009 EV:SOURCE nscad/src/geometry/Geometry.cpp:525-529 EV:MEASURED evidence/ga_meas-O0.txt:226-227 |
| LES-POLICY-010 | Present. Lines (0,0)-(1e8,0) and (0,1)-(1e8,-1) cross at t=u=0.5 and both intersect functions return false. | EV:SOURCE LES-POLICY-010 EV:MEASURED evidence/ga_meas-O0.txt:31-33 EV:REFERENCE evidence/ga_ref.ref.txt:46-50 |
| LES-POLICY-011 | The large-coordinate parallel test pins a different pair (about 1e-9 rad over 100 m) and does not pin the in-segment 2 m crossing. | EV:SOURCE LES-POLICY-011 EV:SOURCE nscad/tests/geometry/geometry_primitives.cpp:166-175 |
| LES-POLICY-012 | Applied. The copy sweep below lists every PARALLEL_REL_TOL hit from query_index --tolerance and the formula greps. | EV:SOURCE LES-POLICY-012 EV:SOURCE nscad/include/nscad/policy.hpp:33 |
| LES-MATH-001 | Present. normalize_angle reduces with fmod against the rounded TWO_PI. At 1e7 the error vs true 2pi is 3.89817e-10 rad (877790 ulps) and the value matches the rounded double exactly. | EV:SOURCE LES-MATH-001 EV:SOURCE nscad/src/geometry/Geometry.cpp:201 EV:MEASURED evidence/ga_meas-O0.txt:133 EV:REFERENCE evidence/ga_ref.ref.txt:251 |
| LES-MATH-002 | Absent for ChordFrame::at. phi stays inside [-half, half] with half = 2 atan(abs(bulge)), so the argument of math::sin stays inside the contracted domain. sincos_reduced is not required there and is not called. | EV:SOURCE LES-MATH-002 EV:SOURCE nscad/src/geometry/Geometry.cpp:41-43 EV:SOURCE nscad/src/internal/angle_reduce.hpp:31 |
| LES-MATH-009 | Present. Surviving libm calls are std::fmod and std::sqrt, listed under Libm. | EV:SOURCE LES-MATH-009 EV:SOURCE nscad/src/geometry/Geometry.cpp:201 EV:SOURCE nscad/src/geometry/Geometry.cpp:342 |
| LES-INTERNAL-001 | The !(a<b)&&!(b<a) pattern is absent. The NaN success in segments_overlap is std::min/std::max, which drop a NaN operand. | EV:SOURCE LES-INTERNAL-001 EV:SOURCE nscad/src/geometry/Geometry.cpp:173-174 EV:MEASURED evidence/ga_meas-O0.txt:54-55 |
| LES-INTERNAL-002 | Present. closest_point_on_segment maps +Inf and -Inf queries to a finite endpoint. extend_segment of an overflowing length returns the input points. | EV:SOURCE LES-INTERNAL-002 EV:MEASURED evidence/ga_meas-O0.txt:174-175 EV:MEASURED evidence/ga_meas-O0.txt:189-190 |
| LES-GEOMETRY-001 | The scale product abs(det) <= tol * len1 * len2 is present. The constant 1e-7 still rejects a non-degenerate in-segment crossing at MAX_COORDINATE. | EV:SOURCE LES-GEOMETRY-001 EV:SOURCE nscad/src/geometry/Geometry.cpp:99 EV:MEASURED evidence/ga_meas-O0.txt:31-37 |
| LES-GEOMETRY-002 | Present in segments_overlap: after is_zero(len) it divides by len1. A NaN length is not zero, so the divide runs and a NaN endpoint can return true. | EV:SOURCE LES-GEOMETRY-002 EV:SOURCE nscad/src/geometry/Geometry.cpp:152-176 EV:MEASURED evidence/ga_args-O0.txt:173-175 |
| LES-GEOMETRY-007 | Present. clip_line_to_box checks the line points and box.is_empty(), and does not reject a NaN or +Inf corner. A NaN box returns intersects 1. | EV:SOURCE LES-GEOMETRY-007 EV:SOURCE nscad/src/geometry/Geometry.cpp:209-216 EV:MEASURED evidence/ga_meas-O0.txt:199-202 |
| LES-GEOMETRY-008 | Present as the extend path. Point2D::normalized would return NaN for a non-finite length; extend_segment divides by that length and returns the original points. | EV:SOURCE LES-GEOMETRY-008 EV:SOURCE nscad/src/geometry/Geometry.cpp:262-268 EV:MEASURED evidence/ga_meas-O0.txt:189-190 |

## Contracts

Geometry.cpp includes geometry.hpp, math.hpp, polygon_offset.hpp, policy.hpp, algorithm and cmath. It includes no header under nscad/src/internal/. EV:SOURCE nscad/src/geometry/Geometry.cpp:6-11

finite_pt (file-local) is true only when both coordinates are finite. The comment says a single NaN or Inf coordinate must never become a successful result. EV:SOURCE nscad/src/geometry/Geometry.cpp:16-18

PARALLEL_REL_TOL is an alias of policy::PARALLEL_REL_TOL (1e-7). The comment says the test flags only truly parallel directions and is calibrated for edges of at least 1 m. EV:SOURCE nscad/src/geometry/Geometry.cpp:20-23 EV:SOURCE nscad/include/nscad/policy.hpp:33

Policy constants used below: MAX_COORDINATE 1e8, GEOMETRIC_EPS 1e-6, ANGLE_EPS 1e-9, ANGLE_ABS = GEOMETRIC_EPS/MAX_COORDINATE, MIN_LEN_SQ 1e-12, TESSELLATION_CHORD_ERROR 0.01. EV:SOURCE nscad/include/nscad/policy.hpp:17 EV:SOURCE nscad/include/nscad/policy.hpp:26-34 EV:SOURCE nscad/include/nscad/policy.hpp:48

GEOMETRIC_TOLERANCE equals policy::GEOMETRIC_EPS. TWO_PI is the rounded double written in the header. EV:SOURCE nscad/include/nscad/geometry.hpp:31 EV:SOURCE nscad/include/nscad/geometry.hpp:34

### Helper inventory

| Helper | Contract | Evidence |
|---|---|---|
| param_inside | t is more than GEOMETRIC_EPS from both ends, in metres. | EV:SOURCE nscad/src/internal/tolerance.hpp:18 |
| param_before_start | t is more than GEOMETRIC_EPS before the start, in metres. | EV:SOURCE nscad/src/internal/tolerance.hpp:23 |
| param_after_end | t is more than GEOMETRIC_EPS past the end, in metres. | EV:SOURCE nscad/src/internal/tolerance.hpp:28 |
| param_on_segment | s is on the segment or past an end by at most GEOMETRIC_EPS metres. | EV:SOURCE nscad/src/internal/tolerance.hpp:33 |
| same_param | two parameters name the same point within GEOMETRIC_EPS metres. | EV:SOURCE nscad/src/internal/tolerance.hpp:38 |
| arc_angle_tol | +Inf for signed zero; quiet_NaN for negative, NaN or Inf; else max(ANGLE_ABS, GEOMETRIC_EPS/r). | EV:SOURCE nscad/src/internal/tolerance.hpp:48 |
| length_reaches | far reaches need when it falls short by at most GEOMETRIC_EPS. | EV:SOURCE nscad/src/internal/tolerance.hpp:60 |
| exact_proper_crossing | exact proper crossing of two segments. | EV:SOURCE nscad/src/internal/exact_crossing.hpp:301 |
| exact_range_ok | point coordinates are inside the exact-predicate range. | EV:SOURCE nscad/src/internal/exact_orient.hpp:59 |
| orient_sign | exact orientation sign of three points. | EV:SOURCE nscad/src/internal/exact_orient.hpp:71 |
| same_value | ordered equality that is false for NaN. | EV:SOURCE nscad/src/internal/exact_orient.hpp:115 |
| same_point | both coordinates pass same_value. | EV:SOURCE nscad/src/internal/exact_orient.hpp:123 |
| on_closed_segment | point lies on the closed segment. | EV:SOURCE nscad/src/internal/exact_orient.hpp:129 |
| segments_meet | two segments meet under the exact predicate. | EV:SOURCE nscad/src/internal/exact_orient.hpp:136 |
| quarter_sweep_bulge | tan of a partial sweep; abs(sweep) above 2^22 returns quiet_NaN. | EV:SOURCE nscad/src/internal/partial_bulge.hpp:14 |
| sincos_reduced | sin and cos of a stored angle, Payne-Hanek past 2^20, no libm fmod. | EV:SOURCE nscad/src/internal/angle_reduce.hpp:31 |
| reduce_large_angle | fold into (-pi, pi]; not the 1 ULP tail. | EV:SOURCE nscad/src/internal/angle_reduce.hpp:33 |
| to_ascii_upper | branchless ASCII uppercase; non-ASCII bytes pass through. | EV:SOURCE nscad/src/internal/ascii_utils.hpp:21 |
| ascii_equals_ci | case-insensitive byte equality. | EV:SOURCE nscad/src/internal/ascii_utils.hpp:29 |
| attribute_def_ids_valid | ATTDEF ids lie in [1, MAX_ENTITY_ID] with no duplicate. | EV:SOURCE nscad/src/internal/attribute_ids.hpp:15 |
| attribute_def_error | ATTDEF content rule for a block or one candidate. | EV:SOURCE nscad/src/internal/attribute_ids.hpp:28 |
| serialize_attribute_defs | write a block's ATTDEF table. | EV:SOURCE nscad/src/internal/attribute_persistence.hpp:18 |
| inherited_from_insert | attributes inherited from an insert. | EV:SOURCE nscad/src/internal/block_resolve.hpp:40 |
| emit_resolved | emit one resolved block entity. | EV:SOURCE nscad/src/internal/block_resolve.hpp:62 |
| edit_shape_error | KernelError when an edit op cannot read the entity. | EV:SOURCE nscad/src/internal/edit_guards.hpp:27 |
| editable | entity type the edit ops accept. | EV:SOURCE nscad/src/internal/edit_internal.hpp:13 |
| spelling_matches_safe_int | JSON number spelling matches a safe integer. | EV:SOURCE nscad/src/internal/json_dom.hpp:63 |
| json_number_to_int64 | convert a JSON number to int64. | EV:SOURCE nscad/src/internal/json_dom.hpp:171 |
| parse_point | parse one JSON point. | EV:SOURCE nscad/src/internal/json_dom.hpp:922 |
| layer_record_error | layer record check, MAX_LAYER_LINE_WEIGHT is 2.11. | EV:SOURCE nscad/src/internal/layer_rules.hpp:40 |
| loop_width | minimum over edges of the maximum perpendicular reach. | EV:SOURCE nscad/src/internal/loop_width.hpp:21 |
| thinner_than_width_cut | loop is thinner than the width cut. | EV:SOURCE nscad/src/internal/loop_width.hpp:64 |
| symbol_name_fault | empty, too long, control, or punctuation. | EV:SOURCE nscad/src/internal/name_checks.hpp:57 |
| offset_rings_by_boolean | build an offset from strips when offset() is empty. | EV:SOURCE nscad/src/internal/offset_construction.hpp:34 |
| serialize_entity | write one entity. | EV:SOURCE nscad/src/internal/persistence_entities.hpp:11 |
| closest_on_segment | boolean-module closest point on a segment. | EV:SOURCE nscad/src/internal/polygon_boolean_internal.hpp:48 |
| all_finite | every point of a vector is finite. | EV:SOURCE nscad/src/internal/polygon_internal.hpp:17 |
| within_geometric_eps | two points lie within GEOMETRIC_EPS. | EV:SOURCE nscad/src/internal/polygon_internal.hpp:21 |
| reserve_extra | reserve n more vector slots. | EV:SOURCE nscad/src/internal/reserve.hpp:32 |
| semantic_key_ok | key is non-empty, within the byte cap, and printable ASCII. | EV:SOURCE nscad/src/internal/semantic_check.hpp:17 |
| semantic_fields_error | semantic field list check. | EV:SOURCE nscad/src/internal/semantic_check.hpp:107 |
| read_semantic_fields | read semantic fields from JSON. | EV:SOURCE nscad/src/internal/semantic_persistence.hpp:217 |
| readable_text_angle | fold an atan2 angle into one readable half-turn. | EV:SOURCE nscad/src/internal/text_angle.hpp:32 |

corners_finite is file-local in Bounds.cpp, not under internal/. It is the sibling clip_line_to_box does not call. EV:SOURCE nscad/src/geometry/Bounds.cpp:13-16

### Which helpers apply

- intersect_segments should use param_on_segment. It compares t and u with a dimensionless +/- GEOMETRIC_EPS instead. The measured split: a 50 m overshoot (t=1.0000005) is accepted and clamped, while param_on_segment is false; a 9.54e-7 m overshoot is rejected, while param_on_segment is true. EV:SOURCE nscad/src/geometry/Geometry.cpp:133-134 EV:SOURCE nscad/src/internal/tolerance.hpp:33 EV:MEASURED evidence/ga_meas-O0.txt:40-48
- is_angle_on_arc should use arc_angle_tol. It uses a fixed ANGLE_EPS and also accepts a wedge of ANGLE_EPS before the start. At r=1e8 the helper is 1e-14 and rejects an angle the function accepts, whose chord is 1.05 m. EV:SOURCE nscad/src/geometry/Geometry.cpp:557 EV:SOURCE nscad/src/internal/tolerance.hpp:48 EV:MEASURED evidence/ga_meas-O0.txt:123-128
- normalize_angle should use the reduction helper for a large radian. It uses std::fmod of the rounded TWO_PI. sincos_reduced does not apply to ChordFrame::at. EV:SOURCE nscad/src/geometry/Geometry.cpp:201 EV:SOURCE nscad/src/internal/angle_reduce.hpp:31 EV:MEASURED evidence/ga_meas-O0.txt:133
- quarter_sweep_bulge does not apply: this file has no partial-sweep tan. EV:SOURCE nscad/src/internal/partial_bulge.hpp:14 EV:SOURCE nscad/src/geometry/Geometry.cpp:349
- closest_on_segment is a sibling, not a helper this file must call. On a NaN query both results are non-finite: Geometry returns (nan, nan) and the sibling returns (nan, 0). An axis-aligned foot matches. EV:SOURCE nscad/src/internal/polygon_boolean_internal.hpp:48 EV:MEASURED evidence/ga_meas-O0.txt:178-182
- The other inventory rows (exact predicates, ASCII, attributes, blocks, edit guards, JSON, layers, names, offset construction, persistence, reserve, semantic, text angle) are not used by any function in this file. EV:SOURCE nscad/src/geometry/Geometry.cpp:6-11

### Per-function error contract

- distance returns the Euclidean length. It has no finite gate: NaN in yields NaN, Inf in yields Inf. EV:SOURCE nscad/include/nscad/geometry.hpp:421 EV:MEASURED evidence/ga_args-O0.txt:13-15
- closest_point_on_segment returns a point. A NaN query returns (nan, nan). A +Inf query returns the finite end (1, 0) and a -Inf query returns (0, 0). There is no out parameter. EV:SOURCE nscad/src/geometry/Geometry.cpp:62 EV:MEASURED evidence/ga_args-O0.txt:31-33
- distance_to_segment returns the distance to that closest point, so an Inf query returns Inf and a NaN query returns NaN. EV:SOURCE nscad/src/geometry/Geometry.cpp:82-84 EV:MEASURED evidence/ga_meas-O0.txt:176-177
- intersect_lines returns false and does not write out when any point is non-finite, when the parallel test fires, or when the computed point is non-finite. The early reject leaves the sentinel. EV:SOURCE nscad/include/nscad/geometry.hpp:429-430 EV:SOURCE nscad/src/geometry/Geometry.cpp:87-110 EV:MEASURED evidence/ga_meas-O0.txt:154-157
- intersect_segments uses the same parallel gate, then accepts t and u in [-GEOMETRIC_EPS, 1+GEOMETRIC_EPS], clamps t into [0, 1], writes out, and returns false if that point is non-finite. Early reject leaves the sentinel. EV:SOURCE nscad/src/geometry/Geometry.cpp:112-143 EV:MEASURED evidence/ga_args-O0.txt:116-118
- segments_overlap has no finite_pt gate. A zero length returns false. A NaN or Inf on p4 of a collinear overlap returns true. EV:SOURCE nscad/src/geometry/Geometry.cpp:146-176 EV:MEASURED evidence/ga_args-O0.txt:173-175
- signed_area returns 0 for n < 3. A NaN vertex returns NaN. There is no reject. EV:SOURCE nscad/src/geometry/Geometry.cpp:179-182 EV:MEASURED evidence/ga_meas-O0.txt:23-26
- angle is math::atan2 of the difference. The header says coincident points return 0. +0 to +0 returns 0. +0 to -0 returns -pi. A +Inf origin returns pi, a finite value. EV:SOURCE nscad/include/nscad/geometry.hpp:450-451 EV:MEASURED evidence/ga_args-O0.txt:247-258
- normalize_angle maps through fmod into [0, TWO_PI). Non-finite input returns NaN. -0 stays -0 because the comparison rad < 0 is false. EV:SOURCE nscad/include/nscad/geometry.hpp:452-453 EV:SOURCE nscad/src/geometry/Geometry.cpp:200-206 EV:MEASURED evidence/ga_args-O0.txt:264-268
- deg_to_rad and rad_to_deg are header inline multiplies by PI/180. NaN stays NaN, Inf stays Inf, -0 stays -0. EV:SOURCE nscad/include/nscad/geometry.hpp:454-455 EV:MEASURED evidence/ga_args-O0.txt:273-282
- clip_line_to_box returns intersects false and the origin when a line point is non-finite or the box is empty. It does not check corner finiteness. A NaN corner and a +Inf corner return intersects true. A -Inf corner returns intersects false at the origin. EV:SOURCE nscad/include/nscad/geometry.hpp:445-446 EV:SOURCE nscad/src/geometry/Geometry.cpp:209-257 EV:MEASURED evidence/ga_meas-O0.txt:191-202 EV:MEASURED evidence/ga_args-O0.txt:201-209
- extend_segment returns the inputs when is_zero(len), which includes a zero length and an overflowing length whose unit vector is zero. A NaN distance returns NaN points. There is no separate failure flag. EV:SOURCE nscad/src/geometry/Geometry.cpp:260-268 EV:MEASURED evidence/ga_meas-O0.txt:183-190
- offset_polygon_variable returns empty when n < 3, insets are shorter than n, or any used vertex or inset is non-finite. Extra insets are ignored. It then calls offset_edges and drops a non-finite result vertex. EV:SOURCE nscad/src/geometry/Geometry.cpp:271-291 EV:MEASURED evidence/ga_args-O0.txt:304-318
- bulge_kind returns Degenerate (2) for a non-finite input, Straight (0) when the sagitta is at most GEOMETRIC_EPS, Degenerate when the chord is at most GEOMETRIC_EPS, otherwise Arc (1). EV:SOURCE nscad/include/nscad/geometry.hpp:410-415 EV:SOURCE nscad/src/geometry/Geometry.cpp:300 EV:MEASURED evidence/ga_args-O0.txt:458-467
- is_arc_bulge is bulge_kind == Arc. EV:SOURCE nscad/include/nscad/geometry.hpp:486-487 EV:MEASURED evidence/ga_args-O0.txt:459
- bulge_arc returns false and leaves the out struct unchanged when the segment is not an arc. EV:SOURCE nscad/include/nscad/geometry.hpp:488-490 EV:MEASURED evidence/ga_meas-O0.txt:162-164
- bulge_to_arc returns false and leaves center, radius and both angles unchanged when bulge_arc fails. The end angle is normalized into [0, 2pi). EV:SOURCE nscad/include/nscad/geometry.hpp:514-516 EV:MEASURED evidence/ga_meas-O0.txt:165-169
- bulge_midpoint returns the arc midpoint, or the chord midpoint when there is no arc. A NaN endpoint yields a NaN chord midpoint. EV:SOURCE nscad/include/nscad/geometry.hpp:493-494 EV:MEASURED evidence/ga_args-O0.txt:460
- bulge_segment_length returns the arc length, or the chord length when there is no arc. EV:SOURCE nscad/include/nscad/geometry.hpp:496-497 EV:MEASURED evidence/ga_args-O0.txt:630-632
- bulge_segment_area returns the signed chord-to-arc area, positive for a positive bulge, and 0 when there is no arc. EV:SOURCE nscad/include/nscad/geometry.hpp:498-500 EV:MEASURED evidence/ga_args-O0.txt:605-606
- bulge_ring_signed_area returns 0 for fewer than 3 points. A missing bulge reads as 0. A non-finite bulge reads as a straight edge. EV:SOURCE nscad/include/nscad/geometry.hpp:502-506 EV:MEASURED evidence/ga_args-O0.txt:719-728
- tessellate_polyline returns the vertices with each arc replaced. A non-arc polyline is copied. arc.front() is dropped. A bad chord error leaves the original vertices. EV:SOURCE nscad/include/nscad/geometry.hpp:507-513 EV:SOURCE nscad/src/geometry/Geometry.cpp:450-452 EV:MEASURED evidence/ga_rest-O0.txt:29-37
- arc_segment_bounds returns an empty box when an endpoint is non-finite. EV:SOURCE nscad/src/geometry/Geometry.cpp:457-458 EV:MEASURED evidence/ga_meas-O0.txt:210
- tessellate_bulge returns the chord {p1, p2} when the bulge or the error is non-finite, the error is <= 0, or bulge_arc fails. Below the 256 cap, max_chord_error is documented as the sagitta bound. At the cap it is not guaranteed. EV:SOURCE nscad/include/nscad/geometry.hpp:520-526 EV:SOURCE nscad/src/geometry/Geometry.cpp:499-519 EV:MEASURED evidence/ga_args-O0.txt:710-718
- is_angle_on_arc is a CCW test. start == end is a full circle. Non-finite angles return false after normalize_angle yields NaN. The accept test is cur <= span + ANGLE_EPS or cur >= TWO_PI - ANGLE_EPS. EV:SOURCE nscad/include/nscad/geometry.hpp:478 EV:SOURCE nscad/src/geometry/Geometry.cpp:549-557 EV:MEASURED evidence/ga_args-O0.txt:429-435
- intersect_line_circle sets out_count to 0 first, so the count is not preserved. The points are left unchanged on an early reject. A negative or non-finite radius returns false. A miss is h > r + GEOMETRIC_EPS. One point when 2*w <= GEOMETRIC_EPS. The half-chord uses (r-h)*(r+h). EV:SOURCE nscad/include/nscad/geometry.hpp:463-465 EV:SOURCE nscad/src/geometry/Geometry.cpp:560-599 EV:MEASURED evidence/ga_meas-O0.txt:158-161
- intersect_circle_circle also clears the count first and keeps the points on early reject. The half-chord is sqrt(max(0, r1*r1 - a*a)). One point when 2*h <= GEOMETRIC_EPS. out_i1 is to the left of c1 toward c2. EV:SOURCE nscad/src/geometry/Geometry.cpp:603-651 EV:MEASURED evidence/ga_meas-O0.txt:61-72
- intersect_line_arc clears the count, calls intersect_line_circle, and keeps a hit only when is_angle_on_arc accepts it. A reject leaves the sentinel points and count 0. EV:SOURCE nscad/src/geometry/Geometry.cpp:654-683 EV:MEASURED evidence/ga_rest-O0.txt:13-14

## Measurements

### Per-argument checklist

Base segment for point classes is (0,0)-(1,0) unless the line says otherwise. The last numeric field on each ga_args line is 1 when every printed coordinate is finite. N/A sizes means the argument is one point or one double, not a span. EV:SOURCE nscad/include/nscad/geometry.hpp:421

| function | argument | NaN | +/-Inf | +/-0 | negative | sign convention | swap/reversed | sizes | MAX_COORDINATE/sub-EPS | evidence |
|---|---|---|---|---|---|---|---|---|---|---|
| distance | a | nan | inf / inf | 1 / 1 | 2.828 | N/A (not a signed scalar) | both orders 5 | N/A (one point) | 99999999 / 1.000 | EV:MEASURED evidence/ga_args-O0.txt:13-29 EV:SOURCE nscad/include/nscad/geometry.hpp:421 |
| distance | b | nan | inf / inf | 0 / 0 | 2.236 | N/A (not a signed scalar) | both orders 5 | N/A (one point) | 100000000 / 1e-9 | EV:MEASURED evidence/ga_args-O0.txt:21-29 EV:SOURCE nscad/include/nscad/geometry.hpp:421 |
| closest_point_on_segment | pt | (nan, nan) | (1, 0) / (0, 0) | (0, 0) / (0, 0) | (0, 0) | N/A (not a signed scalar) | ab and ba both (0.5, 0) | N/A (one point) | (1, 0) / (1e-9, 0) | EV:MEASURED evidence/ga_args-O0.txt:31-56 EV:SOURCE nscad/include/nscad/geometry.hpp:422 |
| closest_point_on_segment | seg_a | (nan, nan) | (1, 0) / (1, 0) | (0.5, 0) / (0.5, 0) | (1, 0) | N/A (not a signed scalar) | ab and ba both (0.5, 0) | N/A (one point) | (1, 0) / (0.5, 0) | EV:MEASURED evidence/ga_args-O0.txt:39-56 EV:SOURCE nscad/include/nscad/geometry.hpp:422 |
| closest_point_on_segment | seg_b | (nan, nan) | (inf, 0) / (0, 0) | (0, 0) / (0, 0) | (0, 0) | N/A (not a signed scalar) | ab and ba both (0.5, 0) | N/A (one point) | (0.5, 0) / (1e-9, 0) | EV:MEASURED evidence/ga_args-O0.txt:47-56 EV:SOURCE nscad/include/nscad/geometry.hpp:422 |
| distance_to_segment | pt | nan | inf / inf | 0 / 0 | 2.236 | N/A (not a signed scalar) | ab and ba both 1 | N/A (one point) | 99999999 / 0 | EV:MEASURED evidence/ga_args-O0.txt:57-82 EV:SOURCE nscad/include/nscad/geometry.hpp:425 |
| distance_to_segment | seg_a | nan | 1.118 / 1.118 | 1 / 1 | 1.118 | N/A (not a signed scalar) | ab and ba both 1 | N/A (one point) | 1.118 / 1 | EV:MEASURED evidence/ga_args-O0.txt:65-82 EV:SOURCE nscad/include/nscad/geometry.hpp:425 |
| distance_to_segment | seg_b | nan | inf / 1.118 | 1.118 / 1.118 | 1.118 | N/A (not a signed scalar) | ab and ba both 1 | N/A (one point) | 1 / 1.118 | EV:MEASURED evidence/ga_args-O0.txt:73-82 EV:SOURCE nscad/include/nscad/geometry.hpp:425 |
| intersect_lines | p1 | false, sentinel kept | false / false | hit (0.5, 0.5) / (0.5, 0.5) | hit | N/A (not a signed scalar) | swap hits (0.5, 0.5) both orders | N/A (one point) | hit / hit | EV:MEASURED evidence/ga_args-O0.txt:83-115 EV:SOURCE nscad/include/nscad/geometry.hpp:430 |
| intersect_lines | p2 | false, sentinel kept | false / false | false (both ends become the origin) | hit | N/A (not a signed scalar) | swap hits both orders | N/A (one point) | hit / hit | EV:MEASURED evidence/ga_args-O0.txt:91-115 EV:SOURCE nscad/include/nscad/geometry.hpp:430 |
| intersect_lines | p3 | false, sentinel kept | false / false | hit (0, 0) / (0, 0) | false | N/A (not a signed scalar) | swap hits both orders | N/A (one point) | hit (0, 0) / hit (0, 0) | EV:MEASURED evidence/ga_args-O0.txt:99-115 EV:SOURCE nscad/include/nscad/geometry.hpp:430 |
| intersect_lines | p4 | false, sentinel kept | false / false | hit (0, 0) / (0, 0) | hit (-0.5, -0.5) | N/A (not a signed scalar) | swap hits both orders | N/A (one point) | hit / hit | EV:MEASURED evidence/ga_args-O0.txt:107-115 EV:SOURCE nscad/include/nscad/geometry.hpp:430 |
| intersect_segments | p1 | false, sentinel kept | false / false | hit (0.5, 0.5) both | hit | N/A (not a signed scalar) | swap hits both orders | N/A (one point) | hit (1, 1) / hit | EV:MEASURED evidence/ga_args-O0.txt:116-148 EV:SOURCE nscad/include/nscad/geometry.hpp:434 |
| intersect_segments | p2 | false, sentinel kept | false / false | false / false | false | N/A (not a signed scalar) | swap hits both orders | N/A (one point) | hit (1, 0) / false | EV:MEASURED evidence/ga_args-O0.txt:124-148 EV:SOURCE nscad/include/nscad/geometry.hpp:434 |
| intersect_segments | p3 | false, sentinel kept | false / false | hit (0, 0) both | false | N/A (not a signed scalar) | swap hits both orders | N/A (one point) | hit (0, 0) / hit (0, 0) | EV:MEASURED evidence/ga_args-O0.txt:132-148 EV:SOURCE nscad/include/nscad/geometry.hpp:434 |
| intersect_segments | p4 | false, sentinel kept | false / false | hit (0, 0) both | false | N/A (not a signed scalar) | swap hits both orders | N/A (one point) | hit / hit | EV:MEASURED evidence/ga_args-O0.txt:140-148 EV:SOURCE nscad/include/nscad/geometry.hpp:434 |
| segments_overlap | p1 | false | false / false | true / true | false | N/A (not a signed scalar) | fwd and rev both true | N/A (one point) | true / true | EV:MEASURED evidence/ga_args-O0.txt:149-182 EV:SOURCE nscad/include/nscad/geometry.hpp:437 |
| segments_overlap | p2 | false | false / false | false / false | false | N/A (not a signed scalar) | fwd and rev both true | N/A (one point) | true / false | EV:MEASURED evidence/ga_args-O0.txt:157-182 EV:SOURCE nscad/include/nscad/geometry.hpp:437 |
| segments_overlap | p3 | false | false / true | true / true | false | N/A (not a signed scalar) | fwd and rev both true | N/A (one point) | false / true | EV:MEASURED evidence/ga_args-O0.txt:165-182 EV:SOURCE nscad/include/nscad/geometry.hpp:437 |
| segments_overlap | p4 | true | true / true | true / true | false | N/A (not a signed scalar) | fwd and rev both true | N/A (one point) | true / true | EV:MEASURED evidence/ga_args-O0.txt:173-182 EV:SOURCE nscad/include/nscad/geometry.hpp:437 |
| clip_line_to_box | p1 | false, origin | false / false | hit / hit | false | N/A (not a signed scalar) | fwd enter (0, 1); rev enter (1, 0) | N/A (one point) | false / hit | EV:MEASURED evidence/ga_args-O0.txt:183-200 EV:SOURCE nscad/include/nscad/geometry.hpp:446 |
| clip_line_to_box | p2 | false, origin | false / false | hit at the point / hit | false | N/A (not a signed scalar) | fwd and rev both hit | N/A (one point) | hit / hit | EV:MEASURED evidence/ga_args-O0.txt:191-200 EV:SOURCE nscad/include/nscad/geometry.hpp:446 |
| clip_line_to_box | box | intersects 1, exit x=2 | +Inf intersects 1 exit x=2; -Inf intersects 0 | zero box hits the point | clips the negative box | swapped corners reorder and clip | swap of the two corners hits | empty box intersects 0 | max box clips to 1e8; sub box clips | EV:MEASURED evidence/ga_args-O0.txt:201-209 EV:SOURCE nscad/include/nscad/geometry.hpp:446 |
| extend_segment | p1 | nan points | nan / nan | extends / extends | extends the negative quadrant | N/A (not a signed scalar) | fwd (-1, 3); rev (2, -2) | N/A (one point) | start moves to 1e8+1 / extends | EV:MEASURED evidence/ga_args-O0.txt:210-245 EV:SOURCE nscad/include/nscad/geometry.hpp:447 |
| extend_segment | p2 | nan points | nan / nan | zero-length identity / identity | extends | N/A (not a signed scalar) | fwd (-1, 3); rev (2, -2) | N/A (one point) | end moves to 1e8+1 / short end | EV:MEASURED evidence/ga_args-O0.txt:218-245 EV:SOURCE nscad/include/nscad/geometry.hpp:447 |
| extend_segment | d1 | nan | -Inf / +Inf | no move / no move | shortens the start to (1, 0) | negative shortens, positive extends | N/A (distances are not an endpoint swap) | N/A (one double) | start at -1e8 / start at -1e-9 | EV:MEASURED evidence/ga_args-O0.txt:226-234 EV:SOURCE nscad/include/nscad/geometry.hpp:447 |
| extend_segment | d2 | nan | +Inf / -Inf | no move / no move | shortens the end to (0, 0) | negative shortens, positive extends | N/A (distances are not an endpoint swap) | N/A (one double) | end at 1e8+1 / end just past 1 | EV:MEASURED evidence/ga_args-O0.txt:235-243 EV:SOURCE nscad/include/nscad/geometry.hpp:447 |
| angle | from | nan | +Inf gives pi; -Inf gives 0 | 0 / 0 | 0.785 | N/A (the point is not a bulge) | fwd pi/2; rev -pi/2 | N/A (one point) | pi / 0 | EV:MEASURED evidence/ga_args-O0.txt:246-263 EV:SOURCE nscad/include/nscad/geometry.hpp:451 |
| angle | to | nan | +Inf gives 0; -Inf gives pi | +0 gives 0; -0 gives -pi | -2.034 | signed zero breaks the coincident-0 contract | fwd pi/2; rev -pi/2 | N/A (one point) | 0 / 0 | EV:MEASURED evidence/ga_args-O0.txt:254-263 EV:SOURCE nscad/include/nscad/geometry.hpp:450 |
| normalize_angle | rad | nan | nan / nan | 0 / -0 | 5.2831853071795862 | N/A (the sign is the negative class) | N/A (one argument) | N/A (one double) | 1.9426951384021862 / 1e-9 | EV:MEASURED evidence/ga_args-O0.txt:264-272 EV:SOURCE nscad/include/nscad/geometry.hpp:453 |
| deg_to_rad | deg | nan | +Inf / -Inf | 0 / -0 | -0.01745 | negative input stays negative | N/A (one argument) | N/A (one double) | 1745329.25 / 1.745e-11 | EV:MEASURED evidence/ga_args-O0.txt:273-289 EV:SOURCE nscad/include/nscad/geometry.hpp:454 |
| rad_to_deg | rad | nan | +Inf / -Inf | 0 / -0 | -57.296 | negative input stays negative | N/A (one argument) | N/A (one double) | 5.730e9 / 5.730e-8 | EV:MEASURED evidence/ga_args-O0.txt:274-290 EV:SOURCE nscad/include/nscad/geometry.hpp:455 |
| signed_area | pts | nan | nan / nan | 0 / 0 | -4 | CW square is -1 | N/A (a ring has no pair swap here) | empty 0, one 0, two 0, three-point triangle 6; no documented upper n | collinear max-vertex 0 / sub 0 | EV:MEASURED evidence/ga_args-O0.txt:291-303 EV:SOURCE nscad/src/geometry/Geometry.cpp:179 |
| offset_polygon_variable | polygon | empty | empty / empty | N/A (a vertex class, not a scalar zero) | N/A (measured as a vertex sign on the inset row) | N/A (not a signed scalar) | N/A (no pair swap of a ring) | empty 0, one 0, two 0, n=3 returns 3, n=4 returns 4 | max returns 0 vertices; sub returns 0 | EV:MEASURED evidence/ga_args-O0.txt:304-320 EV:SOURCE nscad/src/geometry/Geometry.cpp:275 |
| offset_polygon_variable | edge_insets | empty | N/A (Inf inset not in this block) | zero inset returns the square | negative inset outsets | negative outsets, positive insets | N/A (no pair swap) | short span returns empty; exact returns 4; extra insets ignored, still 4 | N/A (max and sub are on the polygon row) | EV:MEASURED evidence/ga_args-O0.txt:309-318 EV:SOURCE nscad/src/geometry/Geometry.cpp:275 |
| intersect_circle_circle | c1 | false, count 0, sentinel | false / false | count 2 / count 2 | false | N/A (not a signed scalar) | fwd left y positive; rev left y negative | N/A (one point) | false / count 2 | EV:MEASURED evidence/ga_args-O0.txt:321-356 EV:SOURCE nscad/include/nscad/geometry.hpp:469 |
| intersect_circle_circle | c2 | false, sentinel | false / false | false (coincident centres) / false | false | N/A (not a signed scalar) | fwd and rev both count 2 | N/A (one point) | false / false | EV:MEASURED evidence/ga_args-O0.txt:329-356 EV:SOURCE nscad/include/nscad/geometry.hpp:469 |
| intersect_circle_circle | r1 | false, count 0 | false / false | count 1 at (0, 0) both | false | N/A (a radius is unsigned) | N/A (radii are not endpoints) | N/A (one double) | false (containment) / count 1 | EV:MEASURED evidence/ga_args-O0.txt:337-345 EV:SOURCE nscad/include/nscad/geometry.hpp:469 |
| intersect_circle_circle | r2 | false, count 0 | false / false | count 1 at (1, 0) both | false | N/A (a radius is unsigned) | N/A (radii are not endpoints) | N/A (one double) | false / count 1 | EV:MEASURED evidence/ga_args-O0.txt:346-354 EV:SOURCE nscad/include/nscad/geometry.hpp:469 |
| intersect_line_circle | p1 | false, count 0, sentinel | false / false | count 2 / count 2 | false | N/A (not a signed scalar) | fwd (-1, 0); rev (1, 0) | N/A (one point) | count 2 / count 2 | EV:MEASURED evidence/ga_args-O0.txt:357-391 EV:SOURCE nscad/include/nscad/geometry.hpp:464 |
| intersect_line_circle | p2 | false, sentinel | false / false | count 2 / count 2 | false | N/A (not a signed scalar) | fwd and rev both count 2 | N/A (one point) | count 2 / count 2 | EV:MEASURED evidence/ga_args-O0.txt:365-391 EV:SOURCE nscad/include/nscad/geometry.hpp:464 |
| intersect_line_circle | center | false, sentinel | false / false | count 2 / count 2 | false | N/A (not a signed scalar) | fwd and rev both count 2 | N/A (one point) | count 2 at x=1e8 / count 2 | EV:MEASURED evidence/ga_args-O0.txt:373-391 EV:SOURCE nscad/include/nscad/geometry.hpp:464 |
| intersect_line_circle | radius | false, count 0 | false / false | count 1 at (0, 0) both | false | N/A (a radius is unsigned) | N/A (a radius is not an endpoint) | N/A (one double) | count 2 at x=-1e8 / count 1 | EV:MEASURED evidence/ga_args-O0.txt:381-389 EV:SOURCE nscad/include/nscad/geometry.hpp:464 |
| intersect_line_arc | p1 | false, count 0, sentinel | false / false | count 1 / count 1 | false | N/A (not a signed scalar) | fwd and reversed angles both count 1 | N/A (one point) | count 2 / count 1 | EV:MEASURED evidence/ga_args-O0.txt:392-428 EV:SOURCE nscad/include/nscad/geometry.hpp:473 |
| intersect_line_arc | p2 | false, count 0, sentinel | false / false | count 1 / count 1 | false | N/A (not a signed scalar) | same swap rows | N/A (one point) | count 2 / count 1 | EV:MEASURED evidence/ga_rest-O0.txt:13-28 EV:SOURCE nscad/include/nscad/geometry.hpp:473 |
| intersect_line_arc | center | false, count 0, sentinel | false / false | count 2 / count 2 | false | N/A (not a signed scalar) | same swap rows | N/A (one point) | count 2 / count 2 | EV:MEASURED evidence/ga_rest-O0.txt:14-28 EV:SOURCE nscad/include/nscad/geometry.hpp:473 |
| intersect_line_arc | radius | false, count 0 | false / false | false / false | false | N/A (a radius is unsigned) | N/A (a radius is not an endpoint) | N/A (one double) | count 2 / false | EV:MEASURED evidence/ga_args-O0.txt:400-424 EV:SOURCE nscad/include/nscad/geometry.hpp:473 |
| intersect_line_arc | start_angle | false | false / false | count 2 / count 2 | count 2 | CCW only; a negative start is normalized | reversed angles change the hit | N/A (one double) | count 1 / count 2 | EV:MEASURED evidence/ga_args-O0.txt:401-428 EV:SOURCE nscad/include/nscad/geometry.hpp:478 |
| intersect_line_arc | end_angle | false | false / false | count 2 / count 2 | count 2 | CCW only | reversed angles change the hit | N/A (one double) | count 1 / false | EV:MEASURED evidence/ga_args-O0.txt:402-428 EV:SOURCE nscad/include/nscad/geometry.hpp:478 |
| is_angle_on_arc | angle | false | false / false | true / true | false | a negative angle is normalized into [0, 2pi) | fwd true; rev false | N/A (one double) | false / true | EV:MEASURED evidence/ga_args-O0.txt:429-457 EV:SOURCE nscad/include/nscad/geometry.hpp:479 |
| is_angle_on_arc | start_angle | false | false / false | true / true | true | negative start still accepts the base angle | fwd true; rev false | N/A (one double) | false / true | EV:MEASURED evidence/ga_args-O0.txt:430-457 EV:SOURCE nscad/include/nscad/geometry.hpp:479 |
| is_angle_on_arc | end_angle | false | false / false | true / true | true | negative end still accepts the base angle | fwd true; rev false | N/A (one double) | true / false | EV:MEASURED evidence/ga_args-O0.txt:431-457 EV:SOURCE nscad/include/nscad/geometry.hpp:479 |
| bulge_kind | p1 | 2 Degenerate | 2 / 2 | 1 Arc / 1 Arc | 1 Arc | N/A (the sign is the bulge row) | fwd Arc; rev Arc | N/A (one point) | Arc / Arc | EV:MEASURED evidence/ga_args-O0.txt:458-529 EV:SOURCE nscad/include/nscad/geometry.hpp:485 |
| bulge_kind | p2 | 2 | 2 / 2 | follows the p1 pattern on the p2 block | Arc | N/A (the sign is the bulge row) | fwd Arc; rev Arc | N/A (one point) | Arc on the finite classes | EV:MEASURED evidence/ga_args-O0.txt:530-601 EV:SOURCE nscad/include/nscad/geometry.hpp:485 |
| bulge_kind | bulge | 2 | 2 / 2 | 0 Straight / 0 Straight | 1 Arc, midpoint y positive | +1 mid y=-0.5; -1 mid y=+0.5 | N/A (bulge is not an endpoint) | N/A (one double) | Arc (huge) / Straight (sub-EPS sagitta) | EV:MEASURED evidence/ga_args-O0.txt:602-682 EV:SOURCE nscad/include/nscad/geometry.hpp:410 |
| is_arc_bulge | p1 | 0 | 0 / 0 | 1 / 1 | 1 | N/A (the sign is the bulge row) | fwd 1; rev 1 | N/A (one point) | 1 / 1 | EV:MEASURED evidence/ga_args-O0.txt:459-529 EV:SOURCE nscad/include/nscad/geometry.hpp:487 |
| is_arc_bulge | bulge | 0 | 0 / 0 | 0 / 0 | 1 | +1 and -1 are both arcs | N/A (one scalar) | N/A (one double) | 1 / 0 | EV:MEASURED evidence/ga_args-O0.txt:603-675 EV:SOURCE nscad/include/nscad/geometry.hpp:487 |
| bulge_midpoint | p1 | (nan, 0) | (inf, 0) / (-inf, 0) | arc mid (0.5, -0.5) both | finite arc mid | N/A (sign is the bulge) | fwd (0.5, -0.5); rev (0.5, 0.5) | N/A (one point) | finite / finite | EV:MEASURED evidence/ga_args-O0.txt:460-529 EV:SOURCE nscad/include/nscad/geometry.hpp:495 |
| bulge_midpoint | bulge | chord mid (0.5, 0), finite | chord mid / chord mid | chord mid / chord mid | (0.5, 0.5) | +1 is (0.5, -0.5); -1 is (0.5, 0.5) | N/A (one scalar) | N/A (one double) | huge mid / chord mid | EV:MEASURED evidence/ga_args-O0.txt:604-709 EV:SOURCE nscad/include/nscad/geometry.hpp:495 |
| bulge_segment_length | bulge | chord length 1 | chord 1 / chord 1 | chord 1 / chord 1 | arc length 1.5708 | both signs share the semicircle length | N/A (one scalar) | N/A (one double) | huge length / chord 1 | EV:MEASURED evidence/ga_args-O0.txt:605-678 EV:SOURCE nscad/include/nscad/geometry.hpp:497 |
| bulge_segment_area | bulge | 0 | 0 / 0 | 0 / 0 | -0.3927 | positive bulge positive area; negative bulge negative area | N/A (one scalar) | N/A (one double) | huge area / 0 | EV:MEASURED evidence/ga_args-O0.txt:606-705 EV:SOURCE nscad/include/nscad/geometry.hpp:501 |
| bulge_arc | p1 | false, sentinel kept | false / false | true / true | true | N/A (sign is the bulge) | fwd and rev both true, center (0.5, 0) | N/A (one point) | true / true | EV:MEASURED evidence/ga_args-O0.txt:464-529 EV:SOURCE nscad/include/nscad/geometry.hpp:491 |
| bulge_arc | bulge | false, sentinel kept | false / false | false / false | true, radius 0.5 | +1 and -1 share center (0.5, 0) and radius 0.5 | N/A (one scalar) | N/A (one double) | true / false | EV:MEASURED evidence/ga_args-O0.txt:608-680 EV:SOURCE nscad/include/nscad/geometry.hpp:491 |
| bulge_to_arc | p1 | false, angles and center kept | false / false | true, start pi, end 0 | true | N/A (sign is the bulge) | rev start 0 end pi | N/A (one point) | true / true | EV:MEASURED evidence/ga_args-O0.txt:465-529 EV:SOURCE nscad/include/nscad/geometry.hpp:516 |
| bulge_to_arc | bulge | false, sentinel kept | false / false | false / false | true, start pi, end 0 | -1 uses the same start pi and end 0 as +1 | N/A (one scalar) | N/A (one double) | true / false | EV:MEASURED evidence/ga_args-O0.txt:609-708 EV:SOURCE nscad/include/nscad/geometry.hpp:516 |
| arc_segment_bounds | p1 | empty | empty / empty | not empty / not empty | not empty | N/A (sign is the bulge) | fwd y down to -0.5; rev y up to 0.5 | N/A (one point) | not empty / not empty | EV:MEASURED evidence/ga_args-O0.txt:463-526 EV:SOURCE nscad/src/geometry/Geometry.cpp:457 |
| arc_segment_bounds | bulge | chord box, not empty | chord box / chord box | chord box / chord box | box up to y=0.5 | +1 box goes to y=-0.5; -1 box goes to y=0.5 | N/A (one scalar) | N/A (one double) | huge box / chord box | EV:MEASURED evidence/ga_args-O0.txt:607-679 EV:SOURCE nscad/src/geometry/Geometry.cpp:457 |
| tessellate_bulge | p1 | n=2, ends flag 0 | n=2 / n=2 | n=9, ends exact | n=15 | N/A (sign is the bulge) | fwd n=9; rev n=9 | N/A (one point) | n=257 (cap) / n=9 | EV:MEASURED evidence/ga_args-O0.txt:466-529 EV:SOURCE nscad/include/nscad/geometry.hpp:527 |
| tessellate_bulge | bulge | n=2 | n=2 / n=2 | n=2 / n=2 | n=9 | +1 and -1 both n=9 | N/A (one scalar) | N/A (one double) | n=257 / n=2 | EV:MEASURED evidence/ga_args-O0.txt:610-682 EV:SOURCE nscad/include/nscad/geometry.hpp:527 |
| tessellate_bulge | max_chord_error | n=2 | n=2 / n=2 | n=2 / n=2 | n=2 | N/A (an error is unsigned) | N/A (one scalar) | N/A (one double) | n=17 / n=257 (cap on the unit semicircle) | EV:MEASURED evidence/ga_args-O0.txt:710-718 EV:SOURCE nscad/include/nscad/geometry.hpp:525 |
| bulge_ring_signed_area | pts | N/A (nan vertex is on the bulge channel here) | N/A (same) | N/A (same) | N/A (same) | N/A (a ring) | N/A (no pair swap) | empty 0, one 0, two 0, n=3 is 0.5 | N/A (no max-vertex class in this block) | EV:MEASURED evidence/ga_args-O0.txt:719-722 EV:SOURCE nscad/include/nscad/geometry.hpp:505 |
| bulge_ring_signed_area | bulges | reads as straight, area 0.5 | straight / straight | straight / straight | area 0.1073 | positive bulge raises the area to 0.8927 | N/A (a span) | short span still the arc area; extra bulge ignored, area 0.5 | huge area / straight 0.5 | EV:MEASURED evidence/ga_args-O0.txt:723-735 EV:SOURCE nscad/include/nscad/geometry.hpp:505 |
| tessellate_polyline | pts | N/A (nan vertex not in this block) | N/A (same) | N/A (same) | N/A (same) | N/A (a polyline) | N/A (no pair swap) | empty 0, one 1, two 13, three 14 | N/A (no max class) | EV:MEASURED evidence/ga_args-O0.txt:736-741 EV:SOURCE nscad/include/nscad/geometry.hpp:510 |
| tessellate_polyline | bulges | N/A (nan bulge is on the error block) | N/A (same) | N/A (same) | n=14 | negative bulge still tessellates | N/A (a span) | empty bulges copy 3 vertices | N/A (no max bulge class) | EV:MEASURED evidence/ga_args-O0.txt:742-743 EV:SOURCE nscad/include/nscad/geometry.hpp:510 |
| tessellate_polyline | max_chord_error | n=3 (original vertices) | n=3 / n=3 | n=3 / n=3 | n=3 | N/A (an error is unsigned) | N/A (one scalar) | N/A (one double) | n=18 / n=258 | EV:MEASURED evidence/ga_rest-O0.txt:29-37 EV:SOURCE nscad/include/nscad/geometry.hpp:513 |
| tessellate_polyline | closed | N/A (a bool) | N/A (a bool) | N/A (a bool) | N/A (a bool) | N/A (a bool) | N/A (a bool) | false n=14; true n=14 and the closed result does not repeat the first point | N/A (a bool) | EV:MEASURED evidence/ga_args-O0.txt:740-741 EV:MEASURED evidence/ga_meas-O0.txt:232-233 EV:SOURCE nscad/include/nscad/geometry.hpp:508 |

### Output parameters

| function | parameter | preserved on failure? | evidence |
|---|---|---|---|
| intersect_lines | out_intersection | yes, sentinel 7.25 kept on parallel and on NaN | EV:MEASURED evidence/ga_meas-O0.txt:154-157 |
| intersect_segments | out_intersection | yes, sentinel kept on NaN | EV:MEASURED evidence/ga_args-O0.txt:116 |
| bulge_arc | BulgeArc out | yes, center and radius sentinel kept | EV:MEASURED evidence/ga_meas-O0.txt:162-164 |
| bulge_to_arc | center, radius, start, end | yes, all four sentinels kept | EV:MEASURED evidence/ga_meas-O0.txt:165-169 |
| intersect_line_circle | out_i1, out_i2 | yes on early reject | EV:MEASURED evidence/ga_meas-O0.txt:160-161 |
| intersect_line_circle | out_count | no, set to 0 before the reject | EV:MEASURED evidence/ga_meas-O0.txt:159 EV:SOURCE nscad/src/geometry/Geometry.cpp:564 |
| intersect_circle_circle | out_i1, out_i2 | yes on a negative radius | EV:MEASURED evidence/ga_args-O0.txt:342 |
| intersect_circle_circle | out_count | no, set to 0 first | EV:MEASURED evidence/ga_meas-O0.txt:159 EV:SOURCE nscad/src/geometry/Geometry.cpp:607 |
| intersect_line_arc | out_i1, out_i2 | yes, 7.25 kept | EV:MEASURED evidence/ga_rest-O0.txt:13 |
| intersect_line_arc | out_count | no, set to 0 and left at 0 | EV:MEASURED evidence/ga_rest-O0.txt:13 EV:SOURCE nscad/src/geometry/Geometry.cpp:659 |

### Sibling stable forms

intersect_line_circle computes the half-chord as sqrt((radius-h)*(radius+h)). intersect_circle_circle computes h2 = r1*r1 - a*a and then sqrt(max(0, h2)). EV:SOURCE nscad/src/geometry/Geometry.cpp:583 EV:SOURCE nscad/src/geometry/Geometry.cpp:624

On unit circles the two intersection points match the oracle to 0 ulps and the count matches 2. EV:MEASURED evidence/ga_meas-O0.txt:57-60 EV:REFERENCE evidence/ga_ref.ref.txt:75

On the near-tangent pair at distance nextafter(2e8, 0) with r=1e8, the line-circle form returns count 2 and w = 1.7263349150062195, and w^2 equals (R-y)*(R+y) with absolute error 0. The circle-circle form returns count 1 at (100000000, 0) and leaves the second point as the sentinel. The oracle count is 2 and the half-chord is 1.7263349150062195 (h2 = 2.9802322387695312). The reported y is 0, absolute error 1.72633 m. EV:MEASURED evidence/ga_meas-O0.txt:61-85 EV:REFERENCE evidence/ga_ref.ref.txt:108 EV:REFERENCE evidence/ga_ref.ref.txt:110-111 EV:REFERENCE evidence/ga_ref.ref.txt:124

On the separated pair at distance 199999999 the circle-circle count is 2 and both y values are +/-10000 against the oracle +/-9999.9999875, absolute error 1.25e-5 m, 6871948 ulps. EV:MEASURED evidence/ga_meas-O0.txt:67-72 EV:REFERENCE evidence/ga_ref.ref.txt:146 EV:REFERENCE evidence/ga_ref.ref.txt:159

### Caller impact

intersect_lines callers are snap, corner_frame, join_open_corner and compute_corners, all file-local except snap. The public function is the measured effect: the shallow pair returns false and keeps the sentinel. EV:SOURCE nscad/src/snap/SnapEngine.cpp:225 EV:SOURCE nscad/src/edit/EditFillet.cpp:35 EV:MEASURED evidence/ga_meas-O0.txt:31-33

intersect_segments has one caller, rings_meet. The public function shows the same false reject on the shallow pair and the clamp on the past-long pair. EV:SOURCE nscad/src/hatch/HatchLoops.cpp:27 EV:MEASURED evidence/ga_meas-O0.txt:33 EV:MEASURED evidence/ga_meas-O0.txt:40-44

intersect_circle_circle callers are snap and cut_by_round. The public function returns count 1 for the near-tangent pair whose half-chord is 1.726 m. EV:SOURCE nscad/src/edit/EditTrim.cpp:229 EV:MEASURED evidence/ga_meas-O0.txt:62-65

is_angle_on_arc callers are snap, cut_by_round, and intersect_line_arc in this file. The public arc test accepts the 1.05 m past-end angle, and intersect_line_arc of the negative semicircle returns the bottom point. EV:SOURCE nscad/src/geometry/Geometry.cpp:669 EV:SOURCE nscad/src/edit/EditTrim.cpp:253 EV:MEASURED evidence/ga_meas-O0.txt:111-114 EV:MEASURED evidence/ga_meas-O0.txt:123-124

normalize_angle has 15 callers, including trim_entity, fillet_lines, stretch_grip, transform_selection, and angle_on_ccw_arc. The public function is the measured effect at 1e7. EV:SOURCE nscad/src/edit/EditTrim.cpp:776 EV:SOURCE nscad/src/snap/SnapEngine.cpp:583 EV:MEASURED evidence/ga_meas-O0.txt:133

clip_line_to_box, segments_overlap, extend_segment, angle and bulge_to_arc have no production callers. The public function is the visible effect. EV:SOURCE nscad/include/nscad/geometry.hpp:446 EV:MEASURED evidence/ga_meas-O0.txt:199-202

closest_point_on_segment callers are distance_to_segment in this file and project_pick. An Inf query returns the finite end (1, 0), and distance_to_segment of that query returns Inf. EV:SOURCE nscad/src/geometry/Geometry.cpp:83 EV:SOURCE nscad/src/edit/EditTrim.cpp:539 EV:MEASURED evidence/ga_meas-O0.txt:174-176

tessellate_bulge is called by tessellate_polyline. The same input (chord 2e8, bulge 1, error 1e-9) returns 17 points with both endpoints exact, which is the collapsed step, not the 257-point cap. EV:SOURCE nscad/src/geometry/Geometry.cpp:449 EV:MEASURED evidence/ga_caller-O0.txt:13-14 EV:MEASURED evidence/ga_meas-O0.txt:226-227

### Analytic references

- distance (0,0) to (3,4) is 5 exact, and the same offset at 1e8 is 5. EV:REFERENCE evidence/ga_ref.ref.txt:9 EV:REFERENCE evidence/ga_ref.ref.txt:12
- unit square area 1, CW square -1, 3-4-5 triangle 6, far unit square 1, all exact. EV:REFERENCE evidence/ga_ref.ref.txt:21 EV:REFERENCE evidence/ga_ref.ref.txt:24 EV:REFERENCE evidence/ga_ref.ref.txt:27 EV:REFERENCE evidence/ga_ref.ref.txt:30
- crossing segments meet at (0.5, 0.5) exact. The clear 20 m rise at 1e8 meets at (50000000, 0) exact. EV:MEASURED evidence/ga_meas-O0.txt:27-37 EV:REFERENCE evidence/ga_ref.ref.txt:41 EV:REFERENCE evidence/ga_ref.ref.txt:54-55
- past-long class is cross_outside at x=100000050; the kernel clamps to 100000000. past-short class is cross_outside and the kernel returns false. EV:REFERENCE evidence/ga_ref.ref.txt:60-61 EV:REFERENCE evidence/ga_ref.ref.txt:67-70
- positive semicircle midpoint (0.5, -0.5) matches, direction ccw. Negative semicircle midpoint (0.5, 0.5) matches, direction cw. Flat bulge 1e-6 on a chord of 1000 is within 1 ulp on center, radius and midpoint. EV:REFERENCE evidence/ga_ref.ref.txt:191-192 EV:REFERENCE evidence/ga_ref.ref.txt:196 EV:REFERENCE evidence/ga_ref.ref.txt:202-203 EV:REFERENCE evidence/ga_ref.ref.txt:211-212 EV:REFERENCE evidence/ga_ref.ref.txt:221 EV:REFERENCE evidence/ga_ref.ref.txt:235-236
- positive bulge sweep is within 0 ulps of pi. Arc length is within 0 ulps. The negative sweep OUTSIDE is the oracle printing +pi. EV:REFERENCE evidence/ga_angles.ref.txt:10 EV:REFERENCE evidence/ga_angles.ref.txt:17 EV:REFERENCE evidence/ga_angles.ref.txt:41
- normalize of 0 and of 1 are exact. normalize of -1 is within 0 ulps of the true residue. EV:REFERENCE evidence/ga_ref.ref.txt:239 EV:REFERENCE evidence/ga_ref.ref.txt:247 EV:REFERENCE evidence/ga_ref.ref.txt:256
- collinear overlap is true, a gapped pair is false, a 1 m offset is false. EV:MEASURED evidence/ga_meas-O0.txt:50-53 EV:REFERENCE evidence/ga_ref.ref.txt:258-259 EV:REFERENCE evidence/ga_ref.ref.txt:267
- unit-square inset 0.1 matches offset_edges_miter within 2 ulps. EV:MEASURED evidence/ga_meas-O0.txt:149-153 EV:REFERENCE evidence/ga_ref.ref.txt:283

Quarter circle, beyond the shared-endpoint semicircle: bulge = -(sqrt(2)-1), midpoint (0.5, 0.20710678118654757) above the chord, start 2.3561944901923448, end 0.78539816339744783, midpoint angle pi/2, is_angle_on_arc of that angle is 0. EV:MEASURED evidence/ga_args-O0.txt:746-753

## Findings

F1. intersect_lines and intersect_segments reject a real in-segment crossing. Lines (0,0)-(1e8,0) and (0,1)-(1e8,-1) meet at (50000000, 0) with t=u=0.5. Both functions return false and keep the sentinel. abs(det) is below PARALLEL_REL_TOL times the two lengths. A 20 m rise on the same base is accepted at exactly (50000000, 0). A true 1 m parallel offset is rejected and the sentinel is kept. Tree: Tree-1.2. EV:SOURCE nscad/src/geometry/Geometry.cpp:99 EV:SOURCE nscad/src/geometry/Geometry.cpp:125 EV:MEASURED evidence/ga_meas-O0.txt:31-39 EV:REFERENCE evidence/ga_ref.ref.txt:46-55 EV:SOURCE Tree-1.2

F2. intersect_segments windows t and u by a dimensionless GEOMETRIC_EPS and then clamps t into [0, 1]. A crossing 50 m past a 1e8 segment (t=1.0000005000000001) is reported as a hit at the endpoint (100000000, 0). param_on_segment is false there. A crossing 9.5367431640625e-7 m past a 0.015625 segment (t=1.00006103515625) is rejected, while param_on_segment is true. Both oracle classes are cross_outside. Tree: Tree-1.1 and Tree-1.3. EV:SOURCE nscad/src/geometry/Geometry.cpp:133-136 EV:SOURCE nscad/src/internal/tolerance.hpp:33 EV:MEASURED evidence/ga_meas-O0.txt:40-48 EV:REFERENCE evidence/ga_ref.ref.txt:60-70 EV:SOURCE Tree-1.1 EV:SOURCE Tree-1.3

F3. intersect_circle_circle cancels the half-chord. At distance nextafter(2e8, 0) and r=1e8 the count is 1 and the point is (100000000, 0). The oracle count is 2 and the half-chord is 1.7263349150062195. The sibling line-circle form on the matching near-tangent returns count 2 and an exact w^2. At distance 199999999 the y error is 1.25e-5 m (6871948 ulps) on both sides. Tree: Tree-3.1. EV:SOURCE nscad/src/geometry/Geometry.cpp:624 EV:SOURCE nscad/src/geometry/Geometry.cpp:583 EV:MEASURED evidence/ga_meas-O0.txt:61-85 EV:REFERENCE evidence/ga_ref.ref.txt:108 EV:REFERENCE evidence/ga_ref.ref.txt:124 EV:REFERENCE evidence/ga_ref.ref.txt:146 EV:SOURCE Tree-3.1

F4. is_angle_on_arc uses a fixed ANGLE_EPS and a before-start wedge, with no radius. An angle 1e-8 + 0.5*ANGLE_EPS is accepted on the arc [0, 1e-8]; at r=1e8 that is 1.05 m past the end, and arc_angle_tol is 1e-14 and rejects it. An angle -0.5*ANGLE_EPS is accepted by the wrap clause; the chord is 0.05 m. Tree: Tree-1.1. EV:SOURCE nscad/src/geometry/Geometry.cpp:553-557 EV:SOURCE nscad/src/internal/tolerance.hpp:48 EV:MEASURED evidence/ga_meas-O0.txt:123-128 EV:SOURCE Tree-1.1

F5. bulge_to_arc reports a CCW angle pair for a CW bulge, and is_angle_on_arc then selects the other side. Bulge -1 from (0,0) to (1,0) has midpoint (0.5, 0.5), which matches the oracle (direction cw). bulge_to_arc angles are start pi and end 0, the same pair as bulge +1. is_angle_on_arc of the top point is 0 and of the bottom point is 1. intersect_line_arc with those angles returns (0.5, -0.5), count 1, and keeps the second sentinel. The quarter-circle negative bulge has its midpoint above the chord and is_angle_on_arc of the midpoint angle is 0. The header says arcs run CCW, so this is a composition defect of bulge_to_arc with that test. Tree: Tree-3.1. EV:SOURCE nscad/include/nscad/geometry.hpp:478 EV:SOURCE nscad/tests/geometry/arc_ccw_angle_order.cpp:11 EV:MEASURED evidence/ga_meas-O0.txt:95 EV:MEASURED evidence/ga_meas-O0.txt:105-114 EV:MEASURED evidence/ga_args-O0.txt:746-753 EV:REFERENCE evidence/ga_ref.ref.txt:196 EV:REFERENCE evidence/ga_ref.ref.txt:202-203 EV:SOURCE Tree-3.1

F6. normalize_angle reduces with std::fmod against the rounded TWO_PI. At 1e7 the result is 2.7075436367120531. The true residue modulo 2pi differs by 3.89817e-10 rad (877790 ulps). The same bits match the residue modulo the stored double (ulp 0). At r=1e8 that angle is about 0.039 m, above GEOMETRIC_EPS. In-range 0 and 1 are exact, and -1 is within 1e-14. NaN and Inf return NaN, which is the header contract and has no reference value. Tree: Tree-1.4. EV:SOURCE nscad/src/geometry/Geometry.cpp:200-206 EV:SOURCE nscad/include/nscad/geometry.hpp:34 EV:SOURCE nscad/include/nscad/geometry.hpp:452 EV:MEASURED evidence/ga_meas-O0.txt:129-136 EV:REFERENCE evidence/ga_ref.ref.txt:251 EV:REFERENCE evidence/ga_ref.ref.txt:256 EV:SOURCE Tree-1.4

F7. clip_line_to_box accepts a NaN corner and a +Inf corner. The NaN box returns intersects 1, enter (0, 0.5), exit (2, 0.5), and both points are finite. The exit x is the unclipped line end. A +Inf corner does the same. A -Inf corner returns intersects 0 at the origin. A finite box clips (0, 0.5) to (1, 0.5). corners_finite exists and is not called. A non-finite line returns intersects 0 at the origin, which is an explicit failure. Tree: Tree-2.1. EV:SOURCE nscad/src/geometry/Geometry.cpp:209-216 EV:SOURCE nscad/src/geometry/Bounds.cpp:13 EV:MEASURED evidence/ga_meas-O0.txt:191-202 EV:MEASURED evidence/ga_args-O0.txt:201-203 EV:SOURCE Tree-2.1

F8. segments_overlap returns true for a NaN or Inf endpoint. On the overlap (0,0)-(10,0) with (4,0)-(12,0), p4 NaN, +Inf and -Inf all return true. p3 NaN and p3 +Inf return false, and p3 -Inf returns true. p1 and p2 non-finite return false. std::min and std::max drop a NaN, and an Inf parameter makes the overlap test succeed. There is no finite_pt call. Finite cases match the oracle. Tree: Tree-2.1. EV:SOURCE nscad/src/geometry/Geometry.cpp:146-176 EV:MEASURED evidence/ga_meas-O0.txt:54-55 EV:MEASURED evidence/ga_args-O0.txt:165-175 EV:REFERENCE evidence/ga_ref.ref.txt:258-259 EV:SOURCE Tree-2.1

F9. closest_point_on_segment maps a non-finite query to a finite endpoint. +Inf returns (1, 0). -Inf returns (0, 0). A NaN query returns (nan, nan), which is not a finite success. distance_to_segment of the Inf query returns Inf. The file-local comment says a NaN or Inf coordinate must not become a successful result. Tree: Tree-2.1. EV:SOURCE nscad/src/geometry/Geometry.cpp:16-18 EV:SOURCE nscad/src/geometry/Geometry.cpp:62 EV:MEASURED evidence/ga_meas-O0.txt:174-177 EV:MEASURED evidence/ga_args-O0.txt:32-33 EV:SOURCE Tree-2.1

F10. angle from a +0 point to a -0 point returns -pi. The header says coincident points return 0, and +0 equals -0. angle of (+0, +0) returns 0. angle from +Inf to (1, 0) returns pi, a finite success from a non-finite input. Tree: none. The closest branch is Tree-2.1, which covers NaN and Inf rejection and does not state a signed-zero angle contract. The finite +Inf result is the Tree-2.1 part; the signed-zero result is not. EV:SOURCE nscad/include/nscad/geometry.hpp:450 EV:MEASURED evidence/ga_args-O0.txt:247 EV:MEASURED evidence/ga_args-O0.txt:249 EV:MEASURED evidence/ga_args-O0.txt:258 EV:MEASURED evidence/ga_meas-O0.txt:148 EV:SOURCE Tree-2.1

F11. extend_segment of an overflowing length is a silent identity. (0,0) and (1e200, 1e200) extended by distance 1 returns those same points. The length is Inf, is_zero(Inf) is false, and the unit vector becomes zero, so the result matches the zero-length path and is not distinguishable from it. A normal extend of (0,0)-(1,0) by (1, 2) returns (-1, 0) and (3, 0). A NaN distance returns NaN. Tree: Tree-2.2. EV:SOURCE nscad/src/geometry/Geometry.cpp:262-268 EV:SOURCE nscad/src/geometry/Point.cpp:23 EV:MEASURED evidence/ga_meas-O0.txt:183-190 EV:SOURCE Tree-2.2

F12. tessellate_bulge leaves dtheta at PI/16 when 1 - err/r rounds to 1. Chord (0,0)-(2e8, 0), bulge 1 (radius 1e8), error 1e-9: 17 points and sagitta 481527.33278033137, under the 256 cap. The header says that below the cap, max_chord_error is the sagitta bound. The documented cap is a different case: error 0.01 on the same arc returns 257 points and sagitta 1882.47, which the header allows. A short large-radius arc (R=100000000.0625, error 0.01) returns 5 points and sagitta 0.0078125, so the old angle floor is gone. tessellate_polyline of the collapse input returns 17 points with exact endpoints. Tree: Tree-1.3. EV:SOURCE nscad/src/geometry/Geometry.cpp:514-519 EV:SOURCE nscad/include/nscad/geometry.hpp:525-526 EV:MEASURED evidence/ga_meas-O0.txt:219-227 EV:MEASURED evidence/ga_caller-O0.txt:13-14 EV:SOURCE Tree-1.3

### Copy sweep

| Finding pattern | Hit | Class | Evidence |
|---|---|---|---|
| F1 abs(det) <= PARALLEL_REL_TOL * len * len | Geometry.cpp:99 and :125 | same defect, measured on both functions | EV:SOURCE nscad/src/geometry/Geometry.cpp:99 EV:SOURCE nscad/src/geometry/Geometry.cpp:125 EV:MEASURED evidence/ga_meas-O0.txt:31-33 |
| F1 same product, complement test | Geometry.cpp:157 | not the same: overlap uses the complement, and the finite overlap cases match the oracle | EV:SOURCE nscad/src/geometry/Geometry.cpp:157 EV:REFERENCE evidence/ga_ref.ref.txt:258-259 |
| F1 same product | EditTrim.cpp:112 | unreachable: the function is inside the anonymous namespace that starts at line 87 | EV:SOURCE nscad/src/edit/EditTrim.cpp:87 EV:SOURCE nscad/src/edit/EditTrim.cpp:112 |
| F1 constant, different formula | BlockMath.cpp:79 and :99 | not the same: a scale difference, not a 2D cross | EV:SOURCE nscad/src/block/BlockMath.cpp:79 EV:SOURCE nscad/src/block/BlockMath.cpp:99 |
| F1 constant, no length product | OffsetRings.cpp:523 | not the same: cross compared with the bare tolerance | EV:SOURCE nscad/src/polygon/OffsetRings.cpp:523 |
| F1 constant times one scale | PolygonOffset.cpp:63 | not the same: one scale factor, not len1*len2 | EV:SOURCE nscad/src/polygon/PolygonOffset.cpp:63 |
| F1 constant widening an epsilon | PolygonOffset.cpp:69 | not the same: GEOMETRIC_EPS*(1+tol) | EV:SOURCE nscad/src/polygon/PolygonOffset.cpp:69 |
| F1 constant on a ratio | Selection.cpp:415 | not the same: a relative shear test | EV:SOURCE nscad/src/selection/Selection.cpp:415 |
| F1 constant | policy.hpp:33 | definition of the constant, not a second predicate | EV:SOURCE nscad/include/nscad/policy.hpp:33 |
| F2 t <= 1+GEOMETRIC_EPS | Geometry.cpp:133-134 | same defect, the only 1.0+GEOMETRIC_EPS hit | EV:SOURCE nscad/src/geometry/Geometry.cpp:133 EV:MEASURED evidence/ga_meas-O0.txt:40-48 |
| F2 dimensioned parameter | EditTrim.cpp:119, :222, :458 | not the same: those sites call param_on_segment | EV:SOURCE nscad/src/edit/EditTrim.cpp:119 EV:SOURCE nscad/src/internal/tolerance.hpp:33 |
| F2 lookalike epsilon | PolygonOffset.cpp:413 | not the same: -1+GEOMETRIC_EPS on a normal dot product | EV:SOURCE nscad/src/polygon/PolygonOffset.cpp:413 |
| F3 r1*r1-a*a | Geometry.cpp:624 | same defect, the only hit | EV:SOURCE nscad/src/geometry/Geometry.cpp:624 EV:MEASURED evidence/ga_meas-O0.txt:62-65 |
| F3 (radius-h)*(radius+h) | Geometry.cpp:583 | the stable sibling, measured exact on the near-tangent | EV:SOURCE nscad/src/geometry/Geometry.cpp:583 EV:MEASURED evidence/ga_meas-O0.txt:82-85 |
| F4 fixed ANGLE_EPS span | Geometry.cpp:557 | same defect | EV:SOURCE nscad/src/geometry/Geometry.cpp:557 EV:MEASURED evidence/ga_meas-O0.txt:123-128 |
| F4 fixed ANGLE_EPS span, no wrap clause | SnapEngine.cpp:583-591 | unreachable: anonymous namespace from line 577 | EV:SOURCE nscad/src/snap/SnapEngine.cpp:577 EV:SOURCE nscad/src/snap/SnapEngine.cpp:583 |
| F4 call, not a copy | EditTrim.cpp:253 | not the same formula: it calls is_angle_on_arc; the file's own slack uses arc_angle_tol | EV:SOURCE nscad/src/edit/EditTrim.cpp:253 EV:SOURCE nscad/src/edit/EditTrim.cpp:139 |
| F5 CCW angles from a CW bulge | Geometry.cpp bulge_to_arc then is_angle_on_arc | same defect; bulge_to_arc has no other production caller | EV:SOURCE nscad/src/geometry/Geometry.cpp:361 EV:MEASURED evidence/ga_meas-O0.txt:105-114 |
| F6 fmod by TWO_PI | Geometry.cpp:201 | same defect, the only radian fmod | EV:SOURCE nscad/src/geometry/Geometry.cpp:201 EV:MEASURED evidence/ga_meas-O0.txt:133 |
| F6 fmod by 360 | TrigSinCos.cpp:64 | not the same: degrees modulo 360 | EV:SOURCE nscad/src/math/TrigSinCos.cpp:64 |
| F7 clip without a corner finite check | Geometry.cpp:209 | same defect; no production caller and no second copy | EV:SOURCE nscad/src/geometry/Geometry.cpp:209 EV:MEASURED evidence/ga_meas-O0.txt:199-202 |
| F7 corners_finite | Bounds.cpp:13 | not the same: the helper clip does not call | EV:SOURCE nscad/src/geometry/Bounds.cpp:13 |
| F8 min/max of segment parameters | Geometry.cpp:173-174 | same defect; no production caller | EV:SOURCE nscad/src/geometry/Geometry.cpp:173 EV:MEASURED evidence/ga_args-O0.txt:173-175 |
| F9 Inf query to a finite end | Geometry.cpp closest_point_on_segment | same defect; the in-file caller distance_to_segment returns Inf | EV:SOURCE nscad/src/geometry/Geometry.cpp:62 EV:MEASURED evidence/ga_meas-O0.txt:174-176 |
| F9 sibling NaN shape | polygon_boolean_internal.hpp:48 | not the same defect: both NaN results are non-finite, and the shapes differ | EV:SOURCE nscad/src/internal/polygon_boolean_internal.hpp:48 EV:MEASURED evidence/ga_meas-O0.txt:180-182 |
| F10 signed-zero atan2 | Geometry.cpp:197 | same defect; angle has no production caller | EV:SOURCE nscad/src/geometry/Geometry.cpp:196-197 EV:MEASURED evidence/ga_args-O0.txt:258 |
| F11 overflow length identity | Geometry.cpp:262-268 | same defect; extend_segment has no production caller | EV:SOURCE nscad/src/geometry/Geometry.cpp:262 EV:MEASURED evidence/ga_meas-O0.txt:189-190 |
| F12 dtheta stays PI/16 | Geometry.cpp:514-519 | same defect; the caller tessellate_polyline returns 17 points | EV:SOURCE nscad/src/geometry/Geometry.cpp:514 EV:MEASURED evidence/ga_caller-O0.txt:13 |

## Not defects

Distance of a 3-4-5 triangle and of the same offset at 1e8 is exact. EV:REFERENCE evidence/ga_ref.ref.txt:9 EV:REFERENCE evidence/ga_ref.ref.txt:12

Signed areas of the unit square, the CW square, the 3-4-5 triangle and the far unit square are exact. n < 3 returns 0. EV:REFERENCE evidence/ga_ref.ref.txt:21-30 EV:MEASURED evidence/ga_meas-O0.txt:23-25

The clear 20 m crossing at 1e8 is exact, and a true parallel 1 m offset is rejected with the sentinel kept. EV:REFERENCE evidence/ga_ref.ref.txt:54-55 EV:MEASURED evidence/ga_meas-O0.txt:38-39

Positive bulge semicircle midpoint matches the CCW side. Flat bulge 1e-6 is within 1 ulp. EV:REFERENCE evidence/ga_ref.ref.txt:191-192 EV:REFERENCE evidence/ga_ref.ref.txt:221

Line-circle near-tangent w^2 is exact. Unit circle-circle points match to 0 ulps. EV:MEASURED evidence/ga_meas-O0.txt:82-85 EV:REFERENCE evidence/ga_ref.ref.txt:75

A finite box clips to (0, 0.5)-(1, 0.5). Early rejects of lines, segments and circles keep the sentinel, and the circle count is cleared to 0. EV:MEASURED evidence/ga_meas-O0.txt:191-193 EV:MEASURED evidence/ga_meas-O0.txt:154-161

The unit-square inset of 0.1 matches offset_edges_miter within 2 ulps. A short inset span returns empty, and extra insets are ignored. The max-coordinate polygon returning 0 vertices is the offset_edges result after this wrapper drops non-finite vertices, not a second formula in this file. EV:MEASURED evidence/ga_meas-O0.txt:149-153 EV:REFERENCE evidence/ga_ref.ref.txt:283 EV:MEASURED evidence/ga_args-O0.txt:309-311 EV:SOURCE nscad/src/geometry/Geometry.cpp:288-291

The 256-point cap (257 points, sagitta 1882.47 against a request of 0.01) is the documented cap. The short large-radius arc meets the 0.01 sagitta. A non-positive or non-finite chord error returns the two-point chord. EV:SOURCE nscad/include/nscad/geometry.hpp:525-526 EV:MEASURED evidence/ga_meas-O0.txt:219-225 EV:MEASURED evidence/ga_args-O0.txt:710-715

Closed polyline tessellation does not repeat the first point. The count is the dropped-front arc plus the remaining vertex. EV:MEASURED evidence/ga_meas-O0.txt:230-233 EV:SOURCE nscad/src/geometry/Geometry.cpp:450-452

normalize_angle of -0 returns -0. Signed zero compares equal to 0, and the header range is [0, 2pi). This is recorded, not treated as a second defect beside F6. EV:MEASURED evidence/ga_meas-O0.txt:130 EV:SOURCE nscad/include/nscad/geometry.hpp:452

The ga_angles negative-sweep OUTSIDE is the oracle printing +pi against the kernel value -pi, which is 4*atan(-1). The midpoint and the cw direction match. EV:REFERENCE evidence/ga_angles.ref.txt:17 EV:REFERENCE evidence/ga_ref.ref.txt:196 EV:MEASURED evidence/ga_meas-O0.txt:96

## Tests inspected

geometry_primitives.cpp Geometry_ParallelDetectionAtLargeCoordinates pins a slope of about 1e-9 rad over a 100 m segment at about 4.5e7 as non-intersecting, and a clearly crossing vertical line as intersecting within GEOMETRIC_TOLERANCE. It does not pin the in-segment 2 m crossing of a 1e8 segment. EV:SOURCE nscad/tests/geometry/geometry_primitives.cpp:166-184

arc_ccw_angle_order.cpp states that arcs run CCW from start_angle to end_angle. That supports F5; it does not pin the negative-bulge composition. EV:SOURCE nscad/tests/geometry/arc_ccw_angle_order.cpp:11

normalize_angle_range.cpp pins [0, TWO_PI), the tiny negative fold to 0, multiples of the stored TWO_PI, and Inf as NaN. It does not pin a true 2pi residue at 1e7. EV:SOURCE nscad/tests/geometry/normalize_angle_range.cpp:1-4 EV:SOURCE nscad/tests/geometry/normalize_angle_range.cpp:60

bulge.cpp TessellateBulge_ChordErrorHoldsBelowStepCap covers R=1000 and a small sweep at R=1e8 with error 0.01, and the 256 cap. It does not cover max_chord_error=1e-9. Its sagitta uses sin of the sweep over the step count. EV:SOURCE nscad/tests/geometry/bulge.cpp:236-243

geometry_non_finite.cpp pins the early reject of NaN and Inf lines and segments. It does not construct a NaN box or the write-then-check path. EV:SOURCE nscad/tests/input_gate/geometry_non_finite.cpp:14-24

None of the inspected tests contradicted the measured findings. They pin different inputs. EV:SOURCE nscad/tests/geometry/geometry_primitives.cpp:166 EV:MEASURED evidence/ga_meas-O0.txt:31-33

## Direct callee

### Header-symbol callers

- intersect_lines: snap at SnapEngine.cpp:225, corner_frame at EditFillet.cpp:35, join_open_corner at EditOffset.cpp:143, compute_corners at PolygonOffset.cpp:293. EV:SOURCE nscad/src/snap/SnapEngine.cpp:225 EV:SOURCE nscad/src/edit/EditFillet.cpp:35 EV:SOURCE nscad/src/edit/EditOffset.cpp:143 EV:SOURCE nscad/src/polygon/PolygonOffset.cpp:293
- intersect_segments: rings_meet at HatchLoops.cpp:27. EV:SOURCE nscad/src/hatch/HatchLoops.cpp:27
- intersect_circle_circle: snap at SnapEngine.cpp:225 and cut_by_round at EditTrim.cpp:229. EV:SOURCE nscad/src/edit/EditTrim.cpp:229
- is_angle_on_arc: snap, cut_by_round, and intersect_line_arc at Geometry.cpp:669 and :674. EV:SOURCE nscad/src/geometry/Geometry.cpp:669 EV:SOURCE nscad/src/edit/EditTrim.cpp:253
- normalize_angle: 15 callers, including trim_entity, fillet_lines, stretch_grip, transform_selection, grip_points, compute_hatch_fill, transform_entity, snap, bounds, arc_angles_error, and the file-local sweep helpers plus angle_on_ccw_arc. EV:SOURCE nscad/src/edit/EditTrim.cpp:776 EV:SOURCE nscad/src/snap/SnapEngine.cpp:583
- closest_point_on_segment: project_pick at EditTrim.cpp:539, and distance_to_segment at Geometry.cpp:83 (the in-file call is not in the header-symbol caller list). EV:SOURCE nscad/src/edit/EditTrim.cpp:539 EV:SOURCE nscad/src/geometry/Geometry.cpp:83
- tessellate_bulge: tessellate_polyline at Geometry.cpp:449. EV:SOURCE nscad/src/geometry/Geometry.cpp:449
- clip_line_to_box, segments_overlap, extend_segment, angle, bulge_to_arc: no production callers. EV:SOURCE nscad/include/nscad/geometry.hpp:437 EV:SOURCE nscad/include/nscad/geometry.hpp:446 EV:SOURCE nscad/include/nscad/geometry.hpp:447 EV:SOURCE nscad/include/nscad/geometry.hpp:451 EV:SOURCE nscad/include/nscad/geometry.hpp:516

## Callees

intersect_line_arc calls intersect_line_circle, math::atan2 and is_angle_on_arc. EV:SOURCE nscad/src/geometry/Geometry.cpp:662 EV:SOURCE nscad/src/geometry/Geometry.cpp:668 EV:SOURCE nscad/src/geometry/Geometry.cpp:669

distance_to_segment calls closest_point_on_segment and distance. EV:SOURCE nscad/src/geometry/Geometry.cpp:83-84

offset_polygon_variable calls offset_edges. EV:SOURCE nscad/src/geometry/Geometry.cpp:288

bulge_to_arc and is_angle_on_arc call normalize_angle. ChordFrame::at calls math::sin. tessellate_bulge calls math::acos and policy::checked_ceil_to_size. EV:SOURCE nscad/src/geometry/Geometry.cpp:42 EV:SOURCE nscad/src/geometry/Geometry.cpp:518 EV:SOURCE nscad/src/geometry/Geometry.cpp:527 EV:SOURCE nscad/include/nscad/policy.hpp:200

angle calls math::atan2. bulge_arc calls math::atan and normalize_angle. EV:SOURCE nscad/src/geometry/Geometry.cpp:197 EV:SOURCE nscad/src/geometry/Geometry.cpp:349-350

## Libm

std::fmod at the radian reduction. This is the F6 defect and a determinism exception under Tree-1.4. EV:SOURCE nscad/src/geometry/Geometry.cpp:201 EV:MEASURED evidence/ga_meas-O0.txt:133 EV:SOURCE Tree-1.4

std::sqrt of the chord length, of the line-direction norm, of the stable half-chord, and of the cancelled circle half-chord. EV:SOURCE nscad/src/geometry/Geometry.cpp:342 EV:SOURCE nscad/src/geometry/Geometry.cpp:577 EV:SOURCE nscad/src/geometry/Geometry.cpp:583 EV:SOURCE nscad/src/geometry/Geometry.cpp:629

math::sin, math::atan, math::atan2 and math::acos are kernel functions, not libm. std::abs, std::min, std::max and std::clamp are used as well; the NaN drop in F8 is std::min/std::max. EV:SOURCE nscad/src/geometry/Geometry.cpp:42 EV:SOURCE nscad/src/geometry/Geometry.cpp:173 EV:SOURCE nscad/src/geometry/Geometry.cpp:197
