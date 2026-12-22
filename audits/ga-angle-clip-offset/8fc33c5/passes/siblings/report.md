# Siblings

Unit ga-angle-clip-offset. Pass siblings. Kernel commit 8fc33c5. Pending Tree 4.1.3 carries no contract for this unit.

## Scope

- SIBLINGS rows F01 signed_area, F02 angle, F03 normalize_angle, F04 clip_line_to_box, F05 extend_segment, F06 offset_polygon_variable from tables/lists.tsv. EV:SOURCE nscad/src/geometry/Geometry.cpp:239 EV:SOURCE nscad/src/geometry/Geometry.cpp:256 EV:SOURCE nscad/src/geometry/Geometry.cpp:260 EV:SOURCE nscad/src/geometry/Geometry.cpp:269 EV:SOURCE nscad/src/geometry/Geometry.cpp:320 EV:SOURCE nscad/src/geometry/Geometry.cpp:331

## Commands

- Probe: `python3 scripts/run_probe.py --driver /tmp/gaco_sib_drv.cpp --evidence-dir audits/ga-angle-clip-offset/8fc33c5/evidence --name gaco_sib`. Result IDENTICAL at -O0 and -O2.

## Contracts

- F01 nscad::kernel::signed_area. Siblings Polygon2D::signed_area and bulge_ring_signed_area. Finite CCW triangle (0,0),(4,0),(0,3) measured 6 on all three. Two-point span measured 0 on Geometry::signed_area and Polygon2D::signed_area. NaN vertex measured nan on Geometry::signed_area and bulge_ring_signed_area, and 0 on Polygon2D::signed_area. Inf vertex measured nan on Geometry::signed_area and 0 on Polygon2D::signed_area. Polygon2D documents return 0 for a non-finite vertex; Geometry::signed_area has no such header sentence. CONTRACT=OK. EV:MEASURED evidence/gaco_sib-O0.txt:13 EV:MEASURED evidence/gaco_sib-O2.txt:13 EV:SOURCE nscad/src/geometry/Geometry.cpp:239-253 EV:SOURCE nscad/src/polygon/Polygon.cpp:65-70 EV:SOURCE nscad/include/nscad/geometry.hpp:522 EV:SOURCE nscad/include/nscad/geometry.hpp:603-604 EV:SOURCE LES-INTERNAL-002

- F02 nscad::kernel::angle. Sibling normalize_angle. East direction measured 0 and normalize_angle of that value measured 0. South direction measured -1.5707963267948966 and normalize_angle of that value measured 4.7123889803846897. Coincident points measured 0. NaN from-point measured nan, matching normalize_angle(NaN). Plus-Inf from-point measured 3.1415926535897931 while normalize_angle(+Inf) measured nan. The header places angle in (-pi, pi] and returns 0 on coincidence; normalize_angle maps into [0, 2*pi) and returns NaN on non-finite input. CONTRACT=OK. EV:MEASURED evidence/gaco_sib-O0.txt:14 EV:MEASURED evidence/gaco_sib-O2.txt:14 EV:SOURCE nscad/src/geometry/Geometry.cpp:256-257 EV:SOURCE nscad/include/nscad/geometry.hpp:515-518

- F03 nscad::kernel::normalize_angle. Siblings angle, is_angle_on_arc, and detail::reduce_large_angle. Input 0 measured 0. Input -0 measured -0. Input TWO_PI measured 0. Input NaN and +Inf measured nan, matching reduce_large_angle. Input 1e7 measured 2.7075436367120531 while reduce_large_angle mapped into [0, 2*pi) measured 2.707543636322236. is_angle_on_arc(NaN, 0, pi) measured 0. The fmod reduction disagrees with the Payne-Hanek sibling at 1e7. CONTRACT=WRONG FINDING F-1. EV:MEASURED evidence/gaco_sib-O0.txt:15 EV:MEASURED evidence/gaco_sib-O2.txt:15 EV:SOURCE nscad/src/geometry/Geometry.cpp:260-266 EV:SOURCE nscad/src/internal/angle_reduce.hpp:33-40 EV:SOURCE nscad/include/nscad/geometry.hpp:518 EV:SOURCE LES-MATH-001 EV:SOURCE LES-MATH-009

- F04 nscad::kernel::clip_line_to_box. Siblings Bounds2D::contains, Bounds2D::intersects, and intersect_segments. Finite clip of (-1,5)-(11,5) against [0,10]x[0,10] measured hit 1 and enter.x 0. NaN p1 measured hit 0, matching intersect_segments false with out-parameter 9 preserved. Empty box measured hit 0. Box with min_pt.x NaN measured clip hit 1 and enter.x -1, while contains and intersects of that box measured 0. Box with min_pt.x -Inf measured clip hit 1 and enter.x -1, while contains and intersects measured 0. Clip of (-DBL_MAX,0)-(DBL_MAX,0) against [-1,1]x[-1,1] measured hit 1 and enter.x nan. The header requires false for non-finite input or overflowing output. CONTRACT=WRONG FINDING F-2 FINDING F-3. EV:MEASURED evidence/gaco_sib-O0.txt:16 EV:MEASURED evidence/gaco_sib-O2.txt:16 EV:SOURCE nscad/src/geometry/Geometry.cpp:269-276 EV:SOURCE nscad/src/geometry/Bounds.cpp:63-80 EV:SOURCE nscad/include/nscad/geometry.hpp:510-511 EV:SOURCE LES-GEOMETRY-007

- F05 nscad::kernel::extend_segment. Siblings closest_point_on_segment and Point2D::normalized. Axis extend of (0,0)-(10,0) by 1 m measured first.x -1 and second.x 11. NaN p1 measured nan endpoints, matching closest_point_on_segment nan. Zero-length (2,3)-(2,3) measured (2,3), matching closest_point_on_segment of a zero-length segment. Length 5e-7 measured original endpoints because is_zero(len) is true at GEOMETRIC_EPS. Length 1.5e-6 measured first.x -1. Segment (0,0)-(DBL_MAX,0) measured length +Inf and returned original endpoints 0 and DBL_MAX, while Point2D::normalized of (DBL_MAX,0) measured nan. CONTRACT=WRONG FINDING F-4. EV:MEASURED evidence/gaco_sib-O0.txt:17 EV:MEASURED evidence/gaco_sib-O2.txt:17 EV:SOURCE nscad/src/geometry/Geometry.cpp:320-328 EV:SOURCE nscad/src/geometry/Geometry.cpp:64-67 EV:SOURCE nscad/src/geometry/Point.cpp:23-32 EV:SOURCE nscad/include/nscad/geometry.hpp:512-513 EV:SOURCE LES-GEOMETRY-008 EV:SOURCE LES-GEOMETRY-012

- F06 nscad::kernel::offset_polygon_variable. Sibling offset_edges. CCW 10 m square with insets 1 measured 4 vertices and first.x 1 on both. NaN inset, NaN vertex, two-point ring, 2*MAX_COORDINATE square, and bowtie each measured empty on both. Excess fifth NaN inset measured 4 vertices on both. CONTRACT=OK. EV:MEASURED evidence/gaco_sib-O0.txt:18 EV:MEASURED evidence/gaco_sib-O2.txt:18 EV:MEASURED evidence/gaco_sib-O0.txt:19 EV:SOURCE nscad/src/geometry/Geometry.cpp:331-354 EV:SOURCE nscad/src/polygon/PolygonOffset.cpp:950-970 EV:SOURCE nscad/include/nscad/polygon_offset.hpp:54-58

## Measurements

- F01 two-point bulge_ring_signed_area with bulges 0 and 1 measured 6.2831853071795862, while Geometry::signed_area of the same two points measured 0. The ring sibling adds bulge_segment_area on the closing edges. EV:MEASURED evidence/gaco_sib-O0.txt:13 EV:SOURCE nscad/src/geometry/Geometry.cpp:474-483

- F02 minus-Inf from-point measured angle 0. EV:MEASURED evidence/gaco_sib-O0.txt:14

- F03 is_angle_on_arc(0.5, 0, pi) measured 1. EV:MEASURED evidence/gaco_sib-O0.txt:15

- F04 intersect_segments of the finite horizontal cutter against the left box edge measured true. EV:MEASURED evidence/gaco_sib-O0.txt:16

- F05 Point2D::normalized of (5e-7, 0) measured 0 because is_zero(length) is true. closest_point_on_segment of query (0,1) onto (0,0)-(5e-7,0) measured x 0. EV:MEASURED evidence/gaco_sib-O0.txt:17 EV:SOURCE nscad/include/nscad/policy.hpp:126-127

## Findings

- FINDING F-1. F03 nscad::kernel::normalize_angle at 1e7 returns 2.7075436367120531. Sibling detail::reduce_large_angle at 1e7 returns 2.707543636322236, already in [0, 2*pi). The public mapper uses std::fmod with stored TWO_PI. CONTRACT=WRONG. EV:MEASURED evidence/gaco_sib-O0.txt:15 EV:MEASURED evidence/gaco_sib-O2.txt:15 EV:SOURCE nscad/src/geometry/Geometry.cpp:261 EV:SOURCE nscad/src/internal/angle_reduce.hpp:33-45 EV:SOURCE LES-MATH-001 EV:SOURCE LES-MATH-009

- FINDING F-2. F04 nscad::kernel::clip_line_to_box of (-1,5)-(11,5) against a Bounds2D with empty false and min_pt.x NaN returns intersects 1 and enter.x -1. The same box makes Bounds2D::contains and Bounds2D::intersects return false. A box with min_pt.x -Inf likewise returns clip intersects 1 while contains and intersects return false. The header requires false for non-finite input. CONTRACT=WRONG. EV:MEASURED evidence/gaco_sib-O0.txt:16 EV:MEASURED evidence/gaco_sib-O2.txt:16 EV:SOURCE nscad/src/geometry/Geometry.cpp:274-276 EV:SOURCE nscad/src/geometry/Bounds.cpp:63-80 EV:SOURCE nscad/include/nscad/geometry.hpp:510-511 EV:SOURCE LES-GEOMETRY-007

- FINDING F-3. F04 nscad::kernel::clip_line_to_box of (-DBL_MAX,0)-(DBL_MAX,0) against [-1,1]x[-1,1] returns intersects 1 with enter.x nan. The header requires false for overflowing output. Sibling intersect_segments rejects a non-finite hit. CONTRACT=WRONG. EV:MEASURED evidence/gaco_sib-O0.txt:16 EV:MEASURED evidence/gaco_sib-O2.txt:16 EV:SOURCE nscad/include/nscad/geometry.hpp:510-511 EV:SOURCE nscad/src/geometry/Geometry.cpp:309-317 EV:SOURCE nscad/src/geometry/Geometry.cpp:168-171

- FINDING F-4. F05 nscad::kernel::extend_segment of (0,0)-(DBL_MAX,0) with d1=d2=1 returns the original endpoints 0 and DBL_MAX after length overflows to +Inf. Sibling Point2D::normalized of (DBL_MAX,0) returns nan. CONTRACT=WRONG. EV:MEASURED evidence/gaco_sib-O0.txt:17 EV:MEASURED evidence/gaco_sib-O2.txt:17 EV:SOURCE nscad/src/geometry/Geometry.cpp:322-328 EV:SOURCE nscad/src/geometry/Point.cpp:23-27 EV:SOURCE LES-GEOMETRY-008

## Not defects

- F01 Geometry::signed_area returns nan for a NaN or Inf vertex, while Polygon2D::signed_area returns 0. Polygon2D documents the 0 sentinel. Geometry::signed_area has no matching header sentence, and LES-INTERNAL-002 prefers quiet NaN over a finite sentinel. bulge_ring_signed_area agrees with Geometry::signed_area on the NaN ring. EV:MEASURED evidence/gaco_sib-O0.txt:13 EV:SOURCE nscad/include/nscad/geometry.hpp:603-604 EV:SOURCE LES-INTERNAL-002

- F01 bulge_ring_signed_area of two points with a non-zero bulge is not required to equal Geometry::signed_area, because the ring sibling adds circular-segment area. EV:MEASURED evidence/gaco_sib-O0.txt:13 EV:SOURCE nscad/src/geometry/Geometry.cpp:474-483

- F02 angle of a plus-Inf from-point returns 3.1415926535897931, while normalize_angle(+Inf) returns nan. The two headers state different ranges and only normalize_angle documents NaN on non-finite input. EV:MEASURED evidence/gaco_sib-O0.txt:14 EV:SOURCE nscad/include/nscad/geometry.hpp:515-518

- F03 normalize_angle(-0) returns -0. The value compares equal to 0 and lies on the documented [0, 2*pi) boundary. EV:MEASURED evidence/gaco_sib-O0.txt:15 EV:SOURCE nscad/include/nscad/geometry.hpp:518

- F05 extend_segment treats length <= GEOMETRIC_EPS as degenerate and returns the input endpoints, while closest_point_on_segment uses length_sq <= 0. The two tests serve different degenerate cases: a missing direction versus a projection onto a short segment. EV:MEASURED evidence/gaco_sib-O0.txt:17 EV:SOURCE nscad/src/geometry/Geometry.cpp:324-325 EV:SOURCE nscad/src/geometry/Geometry.cpp:73-74 EV:SOURCE nscad/include/nscad/policy.hpp:126-127

- F06 offset_polygon_variable and offset_edges both ignore a NaN inset past the first n entries and both return empty when a NaN sits in the first n insets. EV:MEASURED evidence/gaco_sib-O0.txt:18 EV:SOURCE nscad/src/geometry/Geometry.cpp:338-341 EV:SOURCE nscad/src/polygon/PolygonOffset.cpp:966-970
