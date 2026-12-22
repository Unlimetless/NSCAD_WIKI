# Existing tests

Unit ga-angle-clip-offset. Pass existing-tests. Kernel commit 8fc33c5. Pending Tree 4.1.3 carries no contract for this unit.

## Scope

- TESTS rows from tables/lists.tsv: 15 files under nscad/tests. Unit functions are signed_area, angle, normalize_angle, clip_line_to_box, extend_segment, and offset_polygon_variable. EV:SOURCE nscad/src/geometry/Geometry.cpp:239 EV:SOURCE nscad/src/geometry/Geometry.cpp:256 EV:SOURCE nscad/src/geometry/Geometry.cpp:260 EV:SOURCE nscad/src/geometry/Geometry.cpp:269 EV:SOURCE nscad/src/geometry/Geometry.cpp:320 EV:SOURCE nscad/src/geometry/Geometry.cpp:331

## Method

- Read wave1-summary.md, then each TESTS file at the call sites of the six unit functions. STATUS=COVERS when the file calls a unit function and asserts a documented finite or reject path. STATUS=PINS_BUG when an assertion locks a wave 1 WRONG result. STATUS=UNRELATED when the file never calls a unit function. Wave 1 findings used here: oracle-math:F-1, probe-matrix:F-1, probe-matrix:F-2, probe-matrix:F-3, probe-matrix:F-4, probe-matrix:F-5.

## Commands

- No new probe. Runtime citations reuse wave 1 evidence from `python3 scripts/run_probe.py --driver /tmp/gaco_om_drv.cpp --evidence-dir audits/ga-angle-clip-offset/8fc33c5/evidence --name gaco_om_drv` and `python3 scripts/ref_oracle.py --spec /tmp/gaco_om_f03.json --evidence-dir audits/ga-angle-clip-offset/8fc33c5/evidence --name gaco_om_f03`.

## Tests inspected

- nscad/tests/geometry/block_transform_shapes.cpp STATUS=COVERS. The directed-ellipse check folds start and end angles with Geometry::normalize_angle and adds TWO_PI when the span is negative. The call uses stored ellipse angles, not the 1e7 fmod remainder. EV:SOURCE nscad/tests/geometry/block_transform_shapes.cpp:241-243 EV:SOURCE nscad/include/nscad/geometry.hpp:518

- nscad/tests/geometry/boolean_characterization.cpp STATUS=COVERS. calc_poly_area sums abs(Geometry::signed_area(p)) over boolean result polygons and the 1000-vertex star cases assert those areas. EV:SOURCE nscad/tests/geometry/boolean_characterization.cpp:16-21 EV:SOURCE nscad/tests/geometry/boolean_characterization.cpp:68-72 EV:SOURCE nscad/src/geometry/Geometry.cpp:239-253

- nscad/tests/geometry/boolean_coincident_touching.cpp STATUS=COVERS. Nested_Difference_HoleClockwise asserts Geometry::signed_area of the hole vertices is negative. EV:SOURCE nscad/tests/geometry/boolean_coincident_touching.cpp:189 EV:SOURCE nscad/src/geometry/Geometry.cpp:239-253

- nscad/tests/geometry/boolean_holes.cpp STATUS=COVERS. Union_HoleIsClockwise asserts hole signed_area < 0 and outer signed_area > 0. ChainLoops_KeepsClockwiseLoop asserts signed_area of a clockwise square is -100. EV:SOURCE nscad/tests/geometry/boolean_holes.cpp:97-101 EV:SOURCE nscad/tests/geometry/boolean_holes.cpp:136 EV:SOURCE nscad/src/geometry/Geometry.cpp:239-253

- nscad/tests/geometry/boolean_regularized_contracts.cpp STATUS=COVERS. chain_loops areas are asserted as Geometry::signed_area 24 and 2. EV:SOURCE nscad/tests/geometry/boolean_regularized_contracts.cpp:182-183 EV:SOURCE nscad/src/geometry/Geometry.cpp:239-253

- nscad/tests/geometry/bulge_arc_math.cpp STATUS=COVERS. TessellatePolyline_VerticesAndClosedRing compares Geometry::signed_area of the tessellated closed ring with bulge_ring_signed_area and requires the chord area to fall short by at most 0.01 times arc length. EV:SOURCE nscad/tests/geometry/bulge_arc_math.cpp:299-303 EV:SOURCE nscad/src/geometry/Geometry.cpp:239-253

- nscad/tests/geometry/concave_ortho_offset.cpp STATUS=COVERS. The L-ring variable offset is asserted equal to offset_edges of the same distances. EV:SOURCE nscad/tests/geometry/concave_ortho_offset.cpp:134-138 EV:SOURCE nscad/src/geometry/Geometry.cpp:331-354

- nscad/tests/geometry/concave_ortho_offset_notch.cpp STATUS=COVERS. offset_polygon_variable of the U ring with eight distances of -3 is asserted equal to uniform offset(-3). EV:SOURCE nscad/tests/geometry/concave_ortho_offset_notch.cpp:225-228 EV:SOURCE nscad/src/geometry/Geometry.cpp:331-354

- nscad/tests/geometry/concave_ortho_shapes.h STATUS=COVERS. Loop orientation checks call Geometry::signed_area and require outer loops positive and hole loops negative. EV:SOURCE nscad/tests/geometry/concave_ortho_shapes.h:177-180 EV:SOURCE nscad/tests/geometry/concave_ortho_shapes.h:193-195 EV:SOURCE nscad/src/geometry/Geometry.cpp:239-253

- nscad/tests/geometry/geometry_primitives.cpp STATUS=COVERS. Geometry_AngleConversions asserts normalize_angle of -PI/2, 2.5*PI and 0, and angle of the east and north axes. Clip cases assert a crossing segment, a contained segment, a miss, an empty box, and a degenerate point. Extend asserts a 2 m / 3 m axis extend and a zero-length pair. Offset cases assert a uniform inset, variable insets, an L ring, a short inset span, a NaN inset inside the first n entries, and collapse to empty. None of these assertions uses a NaN or Inf box corner, a DBL_MAX span, or an excess inset past n. EV:SOURCE nscad/tests/geometry/geometry_primitives.cpp:137-143 EV:SOURCE nscad/tests/geometry/geometry_primitives.cpp:283-288 EV:SOURCE nscad/tests/geometry/geometry_primitives.cpp:335-343 EV:SOURCE nscad/tests/geometry/geometry_primitives.cpp:361-370 EV:SOURCE nscad/tests/geometry/geometry_primitives.cpp:377-387 EV:SOURCE nscad/tests/geometry/geometry_primitives.cpp:469-470 EV:SOURCE nscad/include/nscad/geometry.hpp:510-518

- nscad/tests/geometry/normalize_angle_range.cpp STATUS=PINS_BUG FINDING F-1. NormalizeAngle_TwoPi asserts normalize_angle(TWO_PI) is in [0, TWO_PI) and near 0. NormalizeAngle_FourPi asserts normalize_angle(2*TWO_PI) near 0. Wave 1 measured normalize_angle(TWO_PI) as 0, while the true 2*pi remainder of that double is TWO_PI itself. The same file also covers tiny-negative fold to 0, -PI to PI, Inf to NaN, and coincident angle 0. EV:SOURCE nscad/tests/geometry/normalize_angle_range.cpp:35-38 EV:SOURCE nscad/tests/geometry/normalize_angle_range.cpp:43-46 EV:SOURCE nscad/tests/geometry/normalize_angle_range.cpp:20-24 EV:SOURCE nscad/tests/geometry/normalize_angle_range.cpp:59-60 EV:SOURCE nscad/tests/geometry/normalize_angle_range.cpp:67-69 EV:MEASURED evidence/gaco_om_drv-O0.txt:15 EV:MEASURED evidence/gaco_om_drv-O2.txt:15 EV:REFERENCE evidence/gaco_om_f03.ref.txt:20 EV:REFERENCE evidence/gaco_om_f03.ref.txt:21 EV:SOURCE nscad/src/geometry/Geometry.cpp:260-266 EV:SOURCE nscad/include/nscad/geometry.hpp:518 EV:SOURCE LES-MATH-001 EV:SOURCE LES-POLICY-011

- nscad/tests/geometry/trim_span.cpp STATUS=COVERS. TrimArc_StoredAnglePastOneTurnCuts asserts normalize_angle of the trimmed end angle equals PI/4 after a stored start of 4*PI. EV:SOURCE nscad/tests/geometry/trim_span.cpp:62-74 EV:SOURCE nscad/include/nscad/geometry.hpp:518

- nscad/tests/input_gate/geometry_non_finite.cpp STATUS=COVERS. ClipLine asserts a NaN p1 returns intersects false, then a finite crossing returns true. OffsetPolygonVariable asserts a NaN vertex returns empty and a finite square returns four finite vertices. The file does not drive a NaN or Inf box corner. EV:SOURCE nscad/tests/input_gate/geometry_non_finite.cpp:161-165 EV:SOURCE nscad/tests/input_gate/geometry_non_finite.cpp:171-181 EV:SOURCE nscad/src/geometry/Geometry.cpp:271-272 EV:SOURCE nscad/src/geometry/Geometry.cpp:343-345

- nscad/tests/install_consumer/main.cpp STATUS=COVERS. The smoke consumer sums abs(Geometry::signed_area) of the two disjoint 10 by 10 union squares and requires 200. EV:SOURCE nscad/tests/install_consumer/main.cpp:31-35 EV:SOURCE nscad/src/geometry/Geometry.cpp:239-253

- nscad/tests/test_math_migration_geometry.cpp STATUS=COVERS. MathMigrationGeometry_AngleAndBoundsFrozenBits asserts four Geometry::angle bit patterns from (1, 2) to finite targets. Wave 1 oracle-math marked F02 angle CONTRACT=OK on axis and diagonal inputs. EV:SOURCE nscad/tests/test_math_migration_geometry.cpp:104-114 EV:SOURCE nscad/src/geometry/Geometry.cpp:256-257 EV:SOURCE nscad/include/nscad/geometry.hpp:515-516

## Findings

- FINDING F-1. nscad/tests/geometry/normalize_angle_range.cpp pins the stored-TWO_PI fold: NormalizeAngle_TwoPi requires normalize_angle(TWO_PI) near 0, and NormalizeAngle_FourPi requires normalize_angle(2*TWO_PI) near 0. Wave 1 oracle-math:F-1 measured TWO_PI returning 0 while the true 2*pi remainder is TWO_PI, abs 6.28319. LES-POLICY-011 requires a test that pins a defective value to be rewritten with the fix. EV:SOURCE nscad/tests/geometry/normalize_angle_range.cpp:35-38 EV:SOURCE nscad/tests/geometry/normalize_angle_range.cpp:43-46 EV:MEASURED evidence/gaco_om_drv-O0.txt:15 EV:MEASURED evidence/gaco_om_drv-O2.txt:15 EV:REFERENCE evidence/gaco_om_f03.ref.txt:20 EV:REFERENCE evidence/gaco_om_f03.ref.txt:21 EV:SOURCE nscad/src/geometry/Geometry.cpp:261 EV:SOURCE LES-MATH-001 EV:SOURCE LES-POLICY-011

## Not defects

- No listed test asserts clip_line_to_box success on a NaN or Inf box corner, clip of a DBL_MAX span, extend_segment of a DBL_MAX segment, offset_polygon_variable with an excess NaN or Inf inset, or normalize_angle at 1e7. Those wave 1 findings are untested in this list rather than pinned. EV:SOURCE nscad/tests/geometry/geometry_primitives.cpp:283-370 EV:SOURCE nscad/tests/input_gate/geometry_non_finite.cpp:159-183 EV:SOURCE nscad/tests/geometry/normalize_angle_range.cpp:20-60 EV:MEASURED evidence/gaco_om_drv-O0.txt:15-17 EV:MEASURED evidence/gaco_om_drv-O2.txt:15-17

- geometry_primitives.cpp asserts normalize_angle only at -PI/2, 2.5*PI and 0, with 1e-12 tolerance. Those inputs sit far below the 1e7 remainder error of 3.89817e-10 rad. EV:SOURCE nscad/tests/geometry/geometry_primitives.cpp:137-139 EV:REFERENCE evidence/gaco_om_f03.ref.txt:26 EV:REFERENCE evidence/gaco_om_f03.ref.txt:27

- block_transform_shapes.cpp and trim_span.cpp call normalize_angle on stored entity angles of a few turns. They do not freeze the 1e7 fmod bits. EV:SOURCE nscad/tests/geometry/block_transform_shapes.cpp:241 EV:SOURCE nscad/tests/geometry/trim_span.cpp:74 EV:SOURCE nscad/src/geometry/Geometry.cpp:260-266
