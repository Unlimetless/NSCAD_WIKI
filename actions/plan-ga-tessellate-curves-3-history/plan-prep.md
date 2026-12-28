# Plan Prep: ga-tessellate-curves batch 3

- **Schema:** `plan-prep-v1`
- **Unit:** `ga-tessellate-curves` (`wiki/sources/mod-geometry.md`)
- **Batch:** `3`
- **Base commit:** `ccc7519`
- **Batch ACT IDs:** `ACT-GEOMETRY-089`
- **Remaining APPROVED:** 1
- **Next proposed ACT ID:** `PROPOSED:ACT-GEOMETRY-091`

## Batch ACT Rows and Verdict Item Mapping

| ACT ID | Kind | Target | Verdict Items | Decision |
|---|---|---|---|---|
| `ACT-GEOMETRY-089` | `TEST_GAP` | `nscad/tests/input_gate/geometry_non_finite.cpp:119-124` | Item 19 | Add direct regression tests pinning all unit fixes (Items 1-10: non-finite/overflow/excess-bulge/bad-tolerance tessellation and arc_segment_bounds, finite Straight and short-chord Degenerate chord pins, intersect_line_circle/intersect_circle_circle/intersect_line_arc overflow out-param preservation and alias rejection) across geometry_non_finite.cpp and bulge_polyline_shapes.cpp. |

## Batch Verdict Item Texts

### Item 19 - no listed test drives the verified defect paths (DEFECT; ACT-GEOMETRY-089)

**Verdict:** DEFECT

**Difference:** clear_defect. The existing-tests pass read the eleven test files that call the unit functions and found no assertion that drives tessellate_polyline with a NaN vertex, a NaN bulge or an excess NaN bulge, arc_segment_bounds with a NaN bulge or a DBL_MAX p2, tessellate_bulge with a NaN endpoint, or the seeded out-parameters of intersect_line_circle and intersect_circle_circle on the overflow and alias paths. The NaN and Inf assertions in nscad/tests/geometry/bulge.cpp:343-352 and nscad/tests/geometry/bulge_arc_math.cpp:319-327 call bulge_kind, bulge_midpoint and bulge_segment_length, and the input-gate tests at nscad/tests/input_gate/geometry_non_finite.cpp:119-124 assert only the false return and the count, never the out-parameters. Without such tests the fixes of Items 1 to 10 would not be pinned.

**Criteria:**

- Mathematical correctness: the measured values that no test pins are the 2-point NaN-carrying result, the 13-point and 15-point excess-bulge results, the chord box and the out_i1 overwrite.
- Numerical stability and determinism: every cited probe printed identical bodies at -O0 and -O2 (verify.md:30-31).
- 2D CAD scale: the DBL_MAX overflow paths are the untested ones; the envelope paths are covered by finite tests.
- Kernel simplicity: one input-gate test file per failure channel would close the gap.
- Kernel Design Tree consistency: Tree-3.2 requires that tests pinning wrong behaviour are rewritten in the same step; LES-POLICY-011 is the record behind it.

**Tree:** EV:SOURCE Tree-3.2 (non-pending, applies).

**Evidence:** EV:MEASURED evidence/vf_gtc_core-O0.txt:28-31 EV:MEASURED evidence/vf_gtc_core-O0.txt:47-49 EV:MEASURED evidence/vf_gtc_core-O0.txt:57 EV:MEASURED evidence/vf_gtc_core-O0.txt:73 EV:MEASURED evidence/vf_gtc_callers-O0.txt:14-20 EV:SOURCE nscad/tests/geometry/bulge.cpp:343-352 EV:SOURCE nscad/tests/geometry/bulge_arc_math.cpp:319-327 EV:SOURCE nscad/tests/geometry/bulge_polyline_shapes.cpp:209-250 EV:SOURCE nscad/tests/input_gate/geometry_non_finite.cpp:119-124 EV:SOURCE LES-POLICY-011 EV:SOURCE Tree-3.2

**Sources:** passes/existing-tests/report.md:13-24, passes/existing-tests/report.md:27-33; verify.md:37-60; research.md:1447-1451.


## Later Batches (APPROVED, not deferred)

- (none)

## Existing OPEN Rows in This Unit

- `ACT-GEOMETRY-087` (`DEFECT`) `nscad/src/hatch/HatchLoops.cpp:80-83`
- `ACT-GEOMETRY-088` (`DEFECT`) `nscad/src/geometry/Entity.cpp:31-43`

## Changed Functions (this batch only)


## TEST_GAP Live Inventory (read-only kernel; test-only Q5)

- **Pure TEST_GAP mode:** `true` (use `scripts/run_red_test.py --expect-green` for new and `REWRITE-TEST` cases; kernel `nscad/src/` and `nscad/include/` must stay untouched)
- **NO-OP allowed:** `false` (`remaining_gaps`: 11)
- **Named decision test files:** `nscad/tests/geometry/bulge_polyline_shapes.cpp`, `nscad/tests/input_gate/geometry_non_finite.cpp`

### Unit Functions (for TEST_GAP coverage only; NOT changed_functions)

- `nscad::kernel::(anon)::ChordFrame::at` @ `nscad/src/geometry/Geometry.cpp:80` `Point2D (double) const noexcept`
- `nscad::kernel::(anon)::chord_frame` @ `nscad/src/geometry/Geometry.cpp:86` `ChordFrame (const Point2D &, const Point2D &, double, const BulgeArc &) noexcept`
- `nscad::kernel::tessellate_polyline` @ `nscad/src/geometry/Geometry.cpp:662` `std::vector<Point2D> (std::span<const Point2D>, std::span<const double>, bool, double)`
- `nscad::kernel::arc_segment_bounds` @ `nscad/src/geometry/Geometry.cpp:707` `Bounds2D (const Point2D &, const Point2D &, double) noexcept`
- `nscad::kernel::tessellate_bulge` @ `nscad/src/geometry/Geometry.cpp:747` `std::vector<Point2D> (const Point2D &, const Point2D &, double, double) noexcept`
- `nscad::kernel::is_angle_on_arc` @ `nscad/src/geometry/Geometry.cpp:805` `bool (double, double, double) noexcept`
- `nscad::kernel::intersect_line_circle` @ `nscad/src/geometry/Geometry.cpp:816` `bool (const Point2D &, const Point2D &, const Point2D &, double, Point2D &, Point2D &, int &) noexcept`
- `nscad::kernel::intersect_circle_circle` @ `nscad/src/geometry/Geometry.cpp:863` `bool (const Point2D &, double, const Point2D &, double, Point2D &, Point2D &, int &) noexcept`
- `nscad::kernel::intersect_line_arc` @ `nscad/src/geometry/Geometry.cpp:918` `bool (const Point2D &, const Point2D &, const Point2D &, double, double, double, Point2D &, Point2D &, int &) noexcept`

### Scoped Public Functions (reviewer zrev-v<k>- probe union must call all)

- `nscad::kernel::tessellate_polyline` @ `nscad/src/geometry/Geometry.cpp:662` `std::vector<Point2D> (std::span<const Point2D>, std::span<const double>, bool, double)`
- `nscad::kernel::arc_segment_bounds` @ `nscad/src/geometry/Geometry.cpp:707` `Bounds2D (const Point2D &, const Point2D &, double) noexcept`
- `nscad::kernel::tessellate_bulge` @ `nscad/src/geometry/Geometry.cpp:747` `std::vector<Point2D> (const Point2D &, const Point2D &, double, double) noexcept`
- `nscad::kernel::intersect_line_circle` @ `nscad/src/geometry/Geometry.cpp:816` `bool (const Point2D &, const Point2D &, const Point2D &, double, Point2D &, Point2D &, int &) noexcept`
- `nscad::kernel::intersect_circle_circle` @ `nscad/src/geometry/Geometry.cpp:863` `bool (const Point2D &, double, const Point2D &, double, Point2D &, Point2D &, int &) noexcept`
- `nscad::kernel::intersect_line_arc` @ `nscad/src/geometry/Geometry.cpp:918` `bool (const Point2D &, const Point2D &, const Point2D &, double, double, double, Point2D &, Point2D &, int &) noexcept`

### Live Test Files and TEST_CASE Inventory

- `nscad/tests/geometry/arc_ccw_angle_order.cpp` (direct AST test): `ArcAngleOrder_QuarterArcCCW` (12-16), `ArcAngleOrder_SwappedGivesComplement` (19-23), `ArcAngleOrder_WrapThroughZero` (26-30), `ArcAngleOrder_EndpointsIncluded` (33-37), `ArcAngleOrder_LineArcIntersectionFollowsOrder` (40-53), `ArcAngleOrder_ATangentIsOneHitAndAClearLineIsNone` (58-72)
- `nscad/tests/geometry/bulge.cpp` (direct AST test): `Bulge_SagittaAtDistIsStraight` (19-37), `Bulge_SagittaAboveDistIsArc` (40-69), `Bulge_LongChordSmallBulgeIsArc` (73-84), `Bulge_EveryCheckAgrees` (88-106), `Bulge_AllZeroVerticesStoreNoBulges` (109-117), `FlatArc_BoundsContainApexOnLongChord` (122-134), `FlatArc_TessellatedPointsOnArc` (138-157), `FlatArc_BoundsFollowQuarterTurns` (161-185), `FlatArc_EnvelopeCheckUsesTrueBox` (190-198), `Bulge_SegmentAreaContinuousAtSeriesSwitch` (203-217), `Bulge_TessellationDefaultIsPolicyChordError` (220-234), `TessellateBulge_ChordErrorHoldsBelowStepCap` (239-291), `Bulge_OneVertexAndABrokenBulgeAreRefused` (293-310), `Bulge_AChordThatOverflowsIsNotAnArc` (313-319), `Bulge_IsArcBulgeMatchesKind` (323-354)
- `nscad/tests/geometry/bulge_arc_math.cpp` (direct AST test): `BulgeToArc_CentreRadiusAndEndsOnEveryChord` (98-117), `BulgeArc_SweepAndMidpointAreOnTheArc` (121-146), `ArcSegmentBounds_ExactBoxOnEveryChord` (149-168), `TessellateBulge_PointsOnTheArcAndItsSide` (173-203), `BulgeSegmentLength_ClosedForm` (207-227), `BulgeRingSignedArea_ClosedForm` (232-268), `TessellatePolyline_VerticesAndClosedRing` (272-308), `BulgeArc_NoArcCases` (313-329), `PolylineBounds_UseTheArc` (332-344), `GripAndSnapMidpoint_AreTheArcMidpoint` (378-411), `StretchMidpointGrip_MovesBySameDelta` (417-436), `ExplodeInsert_KeepsTheArc` (440-479), `HatchLoops_FollowTheArcs` (484-503), `BulgeMidpointLength_InvalidInputsReturnNaN` (508-574), `BulgeSegmentArea_InvalidInputsReturnNaN` (578-614), `BulgeRingSignedArea_InvalidInputsReturnNaN` (618-660)
- `nscad/tests/geometry/bulge_polyline_shapes.cpp` (direct AST test; named-in-decision): `Bulge_GeometryBulgeToArcSemicircleCCW` (7-24), `Bulge_GeometryBulgeToArcSemicircleCW` (26-41), `Bulge_ArcSegmentBounds_ExtremaTightBox` (43-55), `Bulge_ArcSegmentBounds_SouthernExtrema` (57-69), `Bulge_ArcSegmentBounds_ZeroBulgeIsChordBox` (71-82), `Bulge_TessellateBulge_PointsLieOnArc` (84-104), `Bulge_DatabaseAddPolylineWithBulges` (106-127), `Bulge_DatabasePolylineBoundsExpandsWithArcApex` (129-151), `Bulge_TessellateBulgeMidpointMatchesDocumentedConvention` (159-175), `Bulge_TinyBulgeBoundsDoesNotExplode` (180-200), `Bulge_TessellateBulgeDegenerateInputReturnsTwoPoints` (205-248), `TessellatePolyline_InvalidInputsReturnEmpty` (252-289)
- `nscad/tests/geometry/bulge_tessellation_endpoints.cpp` (direct AST test): `TessellateBulge_ExactEndpoints_PositiveBulge` (20-33), `TessellateBulge_ExactEndpoints_NegativeBulge` (36-49), `TessellateBulge_ExactEndpoints_LargeCoords` (52-65), `TessellateBulge_InteriorOnCircle` (69-88)
- `nscad/tests/geometry/intersect_circle_circle.cpp` (direct AST test): `IntersectCircleCircle_HitsApart_TwoHits` (11-19), `IntersectCircleCircle_Touching_OneHit` (21-30), `IntersectCircleCircle_OneInsideTheOtherHasNoHit` (32-54), `IntersectCircleCircle_ApartOrTheSameCenterHasNoHit` (58-69), `IntersectCircleCircle_PreserveOutputsOnFailure` (72-101)
- `nscad/tests/geometry/intersect_line_circle.cpp` (direct AST test): `IntersectLineCircle_ShortLineThroughSmallCircle_TwoHits` (21-28), `IntersectLineCircle_SameLineAnyLength_SameHits` (30-39), `IntersectLineCircle_TangentWithinDist_OneHit` (41-53)
- `nscad/tests/input_gate/associative_hatch_loop_cap.cpp` (direct AST test): `AssociativeHatch_OverCapStraight_RefusedUnchanged` (93-103), `AssociativeHatch_OverCapBulge_RefusedUnchanged` (105-119), `AssociativeHatch_AtCap_SaveLoadSameVertices` (121-142), `AssociativeHatch_UpdateToOverCap_RefusedUnchanged` (144-160), `AssociativeHatch_BoundaryPastCap_DissociatesUndoRedo` (162-203), `AssociativeHatch_LockedHatchBoundaryPastCap_Unchanged` (205-224)
- `nscad/tests/input_gate/geometry_non_finite.cpp` (direct AST test; named-in-decision): `IntersectLines_PreserveOutputOnFailure` (14-36), `SegmentsOverlap_NonFiniteReturnsFalse` (38-66), `SegmentsOverlap_DmaxIntermediateRejected` (68-77), `IntersectLines` (79-90), `IntersectSegments` (92-101), `IntersectSegments_TheOtherPoints` (103-114), `IntersectLineCircle` (116-126), `IntersectCircleCircle` (128-138), `BulgeToArc` (140-151), `ArcSegmentBounds` (153-157), `ClipLine` (159-167), `OffsetPolygonVariable` (169-184), `BoundsIgnoresNaN` (186-198), `ClosestPoint_NonFiniteReturnsNaN` (200-256), `DistanceToSegment_NonFiniteReturnsNaN` (258-287), `ClipLine_NaNBoxRejected` (289-297), `ClipLine_DblMaxSpanRejected` (299-306), `ExtendSegment_OverflowNaN` (308-314), `Angle_NonFiniteReturnsNaN` (316-336), `SignedArea_NonFiniteReturnsNaN` (338-359), `OffsetPolygonVariable_ExcessNaNRejected` (361-370), `OffsetPolygonVariable_ExcessInfRejected` (372-379), `ArcSegmentBounds_InvalidAndOverflowReturnEmpty` (383-419), `IntersectLineCircle_PreserveOutputsAliasAndReach` (423-472), `IntersectCircleCircle_AliasRejected` (474-513), `IntersectLineArc_AliasRejected` (515-536)
- `nscad/tests/refint/hatch.cpp` (text ref in nscad/tests): `Hatch_AddOrUpdateWithMissingBoundaryId_Refused` (36-59), `Hatch_CopySelection_HatchBeforeItsBoundary` (63-78), `Hatch_AddWithMissingBoundaryId_Refused` (101-113), `Hatch_BoundaryThatIsNoClosedPolyline_Refused` (118-146), `Hatch_RemoveBoundary_DissociatesInOneStep` (152-197), `Hatch_ClosedTwoPointArc_IsABoundary` (252-259), `Hatch_ClosedTwoPointStraight_IsNotABoundary` (263-279), `Hatch_RemoveBoundary_LockedHatchLayer_Refused` (284-301), `Hatch_AScaleBelowZeroLeavesTheFill` (303-330)
- `nscad/tests/test_r420_size_conversion.cpp` (direct AST test): `SizeBoundIsMinOfSafeIntegralAndSizeMax` (58-67), `SizeBoundIsInclusiveAndNextValueRejected` (72-93), `SizeConversionAround2Pow32` (96-114), `MTextWrapWidthAbove2Pow32IsUnboundedOnEveryPlatform` (120-136), `TessellateBulgeStepCountStaysCapped` (141-158)

### Remaining Unpinned Gaps (must be closed in Q5 when non-empty)

| Function | Channel | Suggested File | Reason |
|---|---|---|---|
| `tessellate_polyline` | `bad_tolerance_negative` | `nscad/tests/geometry/bulge_polyline_shapes.cpp` | No live TEST_CASE drives tessellate_polyline with negative tolerance (< 0). |
| `tessellate_polyline` | `bad_tolerance_inf` | `nscad/tests/geometry/bulge_polyline_shapes.cpp` | No live TEST_CASE drives tessellate_polyline with +/-Inf tolerance. |
| `intersect_line_circle` | `non_finite_inf` | `nscad/tests/input_gate/geometry_non_finite.cpp` | No live TEST_CASE drives intersect_line_circle with an Inf/-Inf input. |
| `intersect_circle_circle` | `non_finite_inf` | `nscad/tests/input_gate/geometry_non_finite.cpp` | No live TEST_CASE drives intersect_circle_circle with an Inf/-Inf input. |
| `intersect_circle_circle` | `out_param_preservation_overflow_in_decision_files` | `nscad/tests/input_gate/geometry_non_finite.cpp` | intersect_circle_circle out_param_preservation_overflow is pinned only in nscad/tests/geometry/intersect_circle_circle.cpp:IntersectCircleCircle_PreserveOutputsOnFailure, not in the ACT decision's named test files (nscad/tests/geometry/bulge_polyline_shapes.cpp, nscad/tests/input_gate/geometry_non_finite.cpp). |
| `intersect_circle_circle` | `out_param_preservation_nan_in_decision_files` | `nscad/tests/input_gate/geometry_non_finite.cpp` | intersect_circle_circle out_param_preservation_nan is pinned only in nscad/tests/geometry/intersect_circle_circle.cpp:IntersectCircleCircle_PreserveOutputsOnFailure, not in the ACT decision's named test files (nscad/tests/geometry/bulge_polyline_shapes.cpp, nscad/tests/input_gate/geometry_non_finite.cpp). |
| `intersect_line_arc` | `non_finite_nan` | `nscad/tests/input_gate/geometry_non_finite.cpp` | No live TEST_CASE drives intersect_line_arc with a NaN input. |
| `intersect_line_arc` | `non_finite_inf` | `nscad/tests/input_gate/geometry_non_finite.cpp` | No live TEST_CASE drives intersect_line_arc with an Inf/-Inf input. |
| `intersect_line_arc` | `overflow_input` | `nscad/tests/input_gate/geometry_non_finite.cpp` | No live TEST_CASE drives intersect_line_arc with a DBL_MAX/1e300 overflow input. |
| `intersect_line_arc` | `out_param_preservation_overflow` | `nscad/tests/input_gate/geometry_non_finite.cpp` | No live TEST_CASE drives intersect_line_arc with DBL_MAX/overflow and asserts seeded out-parameter preservation. |
| `intersect_line_arc` | `out_param_preservation_nan` | `nscad/tests/input_gate/geometry_non_finite.cpp` | No live TEST_CASE drives intersect_line_arc with NaN input and asserts seeded out-parameter preservation. |

## Undocumented Contracts

### Required (batch items - Q2 must carry DOCUMENT or CHANGE)

- (none)

### Related CORRECT items (informational)

- (none)

## Coverage List 1: Callers (Q1 required)


Source/include caller files (direct + call sites): 0 files, 0 call sites (full list in `plan-prep.json`)

## Coverage List 2: Existing Tests (Q3 required, always on)

Test files: 11
- `nscad/tests/geometry/arc_ccw_angle_order.cpp` (direct AST test)
- `nscad/tests/geometry/bulge.cpp` (direct AST test)
- `nscad/tests/geometry/bulge_arc_math.cpp` (direct AST test)
- `nscad/tests/geometry/bulge_polyline_shapes.cpp` (direct AST test)
- `nscad/tests/geometry/bulge_tessellation_endpoints.cpp` (direct AST test)
- `nscad/tests/geometry/intersect_circle_circle.cpp` (direct AST test)
- `nscad/tests/geometry/intersect_line_circle.cpp` (direct AST test)
- `nscad/tests/input_gate/associative_hatch_loop_cap.cpp` (direct AST test)
- `nscad/tests/input_gate/geometry_non_finite.cpp` (direct AST test)
- `nscad/tests/refint/hatch.cpp` (text ref in nscad/tests)
- `nscad/tests/test_r420_size_conversion.cpp` (direct AST test)

Test call sites: 0 (full list in `plan-prep.json`)

## Coverage List 3: Policy Constants (count summary ONLY)

- (none)

## Selected Lessons (5 + 5 partition)

### Sweep Lessons
- (none)

### Reference-Only Lessons (no verdict table rows)
- `LES-POLICY-011` (`TEST_HYGIENE`): Tests that pin a defect are rewritten in the same step as the fix
  - **Anti-Pattern:** `Bulge_SagittaAboveDistIsArc` asserted exactly 3 points and an apex sample at `y = -2e-6` for a 2e-6 bulge with 1e-9 chord error, which locked the 0.01 rad floor (the step sagitta was about 500 times the requested bound). In the math module, tests pinned fmod-based sine and cosine bits at 1e7 and asserted bit-equality with an fmod twin.
  - **Verified Rule:** List, per fix, every existing assertion that pins the defective value (file and line), and change them in the same step to range or truth-based assertions (point-count range, ULP distance to an oracle). Never keep a passing test that pins wrong behavior.
  - **Principle:** A test that pins a defective value is changed in the same step as the fix to a range or truth-based assertion; a passing test is never kept for that reason.
  - **Applies To:** an assertion in `nscad/tests` that asserts the exact defective value (point count, bits, apex sample) of the function being fixed

## Coverage List 4: Verdict Hits (helpers + sweep lessons)

- **Total unique `(file, line)` verdict hits:** 0 (full list in `plan-prep.json`)
- **Multi-source merged locations:** 0

| Source | Unique Hits |
|---|---:|
| (none) | 0 |

### Compact Verdict Hit List

| File:Line | Unit (Status) | Open ACTs | Sources | Snippet |
|---|---|---|---|---|
| (none) | - | - | - | - |

## Relevant Internal Helpers (33 defs in 5 files)

- `nscad/src/internal/angle_reduce.hpp`
- `nscad/src/internal/exact_crossing.hpp`
- `nscad/src/internal/exact_orient.hpp`
- `nscad/src/internal/polygon_internal.hpp`
- `nscad/src/internal/tolerance.hpp`
