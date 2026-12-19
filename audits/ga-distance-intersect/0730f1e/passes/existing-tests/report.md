# Existing tests: ga-distance-intersect

- tables/passes/existing-tests.json is empty, so lists.tsv has no TESTS rows. Direct tests of the unit functions still exist in nscad/tests and are listed below from query_index.py --tests. EV:SOURCE nscad/src/geometry/Geometry.cpp:58 EV:SOURCE nscad/include/nscad/geometry.hpp:421-438

- Geometry::distance is called from fill_length, which sums Geometry::distance(s.p1, s.p2) over hatch fill segments. That test does not pin a distance value of a named endpoint pair. EV:SOURCE nscad/tests/geometry/hatch.cpp:37-41 EV:SOURCE nscad/src/geometry/Geometry.cpp:58-60

- TEST_CASE Geometry_SegmentAndLineIntersections asserts a perpendicular segment crossing at (5, 5), a miss of intersect_segments whose lines still cross at (5, 5), parallel lines returning false, closest_point_on_segment of (5, 10) on (0, 0)-(10, 0) at (5, 0), and distance_to_segment 10.0. EV:SOURCE nscad/tests/geometry/geometry_primitives.cpp:76-107 EV:SOURCE nscad/src/geometry/Geometry.cpp:62-84 EV:SOURCE nscad/src/geometry/Geometry.cpp:87-144

- TEST_CASE Geometry_CollinearOverlapDetection asserts overlapping collinear segments true, disjoint collinear false, parallel offset false, and endpoint touch true. EV:SOURCE nscad/tests/geometry/geometry_primitives.cpp:147-156 EV:SOURCE nscad/src/geometry/Geometry.cpp:146-177

- TEST_CASE Geometry_ACornerAndAPointAreNotAnOverlap asserts a corner and a zero-length segment are not an overlap. EV:SOURCE nscad/tests/geometry/geometry_primitives.cpp:160-163 EV:SOURCE nscad/src/geometry/Geometry.cpp:146-177

- TEST_CASE Geometry_ParallelDetectionAtLargeCoordinates asserts nearly parallel lines at 8-digit coordinates return false, and a clear crossing at those coordinates hits (45000050, 5000000). EV:SOURCE nscad/tests/geometry/geometry_primitives.cpp:166-185 EV:SOURCE nscad/src/geometry/Geometry.cpp:87-110

- TEST_CASE Geometry_ClosestPointOnDegenerateSegment asserts the closest point on a zero-length segment is the stored endpoint. EV:SOURCE nscad/tests/geometry/geometry_primitives.cpp:188-194 EV:SOURCE nscad/src/geometry/Geometry.cpp:66-68

- TEST_CASE IntersectLines asserts NaN p1 and Inf p4 return false, and a finite diagonal crossing hits (1, 1). EV:SOURCE nscad/tests/input_gate/geometry_non_finite.cpp:14-24 EV:SOURCE nscad/src/geometry/Geometry.cpp:87-110 EV:SOURCE nscad/include/nscad/geometry.hpp:429-432

- TEST_CASE IntersectSegments asserts NaN p1 returns false and a finite diagonal crossing hits (1, 1). EV:SOURCE nscad/tests/input_gate/geometry_non_finite.cpp:27-35 EV:SOURCE nscad/src/geometry/Geometry.cpp:112-144 EV:SOURCE nscad/include/nscad/geometry.hpp:433-436

- TEST_CASE IntersectSegments_TheOtherPoints asserts NaN on p2, p3 or p4 returns false and leaves the output at (7, 7). EV:SOURCE nscad/tests/input_gate/geometry_non_finite.cpp:38-48 EV:SOURCE nscad/src/geometry/Geometry.cpp:112-144

- CONTRACT_TEST Boolean_NearCollinear_PerpDistanceMatchesSegmentsOverlap calls Geometry::segments_overlap in both argument orders on a 10 m near-collinear pair and compares the result with a one-way perpendicular-distance oracle. EV:SOURCE nscad/tests/boolean/near_collinear_contract.cpp:534-561 EV:SOURCE nscad/src/geometry/Geometry.cpp:146-177

- No direct test in these files asserts segments_overlap on a non-finite p4, or intersect_segments on a 0.5 m miss past a 1e6 m segment. Those gaps are recorded from the test sources, not from a runtime run. EV:SOURCE nscad/tests/geometry/geometry_primitives.cpp:76-194 EV:SOURCE nscad/tests/input_gate/geometry_non_finite.cpp:14-48 EV:SOURCE nscad/src/geometry/Geometry.cpp:112-177
