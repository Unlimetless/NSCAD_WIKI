# Fix Plan - ga-tessellate-curves batch 3 (ACT-GEOMETRY-089)

- **Plan Format:** `plan-v2-schema`
- **Plan Status:** `COMPLETED (6f68c58)` (applied to local twin `NSCAD_WIKI/nscad/` by owner push, verified via `ctest` 10/10 + `kernel_tests` 1782/1782 + `build_index.py` + `lint_wiki.py --strict`)
- **Unit:** `ga-tessellate-curves` (`wiki/sources/mod-geometry.md`)
- **Batch:** `3`
- **Base commit:** `ccc7519`
- **Source Archives:** [verdict.md](../audits/ga-tessellate-curves/6cc6630/verdict.md), [verify.md](../audits/ga-tessellate-curves/6cc6630/verify.md)
- **Backlog:** [backlog.md](../actions/backlog.md)
- **Module Card:** [mod-geometry.md](../wiki/sources/mod-geometry.md)
- **Commands:** `python3 scripts/run_probe.py --driver /tmp/nscad-scratch/ga-tessellate-curves-3-pln/gtc_b3_base.cpp --evidence-dir plan-ga-tessellate-curves-3-history/evidence --name gtc_b3_base`; `python3 scripts/ref_oracle.py --spec /tmp/nscad-scratch/ga-tessellate-curves-3-pln/gtc_b3_oracle.json --evidence-dir plan-ga-tessellate-curves-3-history/evidence --name gtc_b3_oracle`; `python3 scripts/run_red_test.py --expect-green --overlay nscad/tests/geometry/bulge_polyline_shapes.cpp=/tmp/nscad-scratch/ga-tessellate-curves-3-pln/bulge_polyline_shapes_overlay.cpp --overlay nscad/tests/input_gate/geometry_non_finite.cpp=/tmp/nscad-scratch/ga-tessellate-curves-3-pln/geometry_non_finite_overlay.cpp --evidence-dir plan-ga-tessellate-curves-3-history/evidence --test TessellatePolyline_NegativeAndInfToleranceReturnEmpty --test IntersectLineCircle_InfReturnsFalse --test IntersectCircleCircle_InfAndPreserveOutputs --test IntersectLineArc_NonFiniteOverflowAndPreserve --name gtc_b3_green`. `-O0` and `-O2` probe bodies are IDENTICAL (`evidence/gtc_b3_base.compare.txt`). Q5 edits only `nscad/tests/`, so `run_probe.py --plan` cannot build a Q5-patched kernel; the live `ccc7519` kernel is the post-fix kernel and the cited base probe is the post-fix measurement.

## Files Permitted to Edit in Phase 4

- `nscad/tests/geometry/bulge_polyline_shapes.cpp`
- `nscad/tests/input_gate/geometry_non_finite.cpp`

## 1. Scope

| ID | Kind | Target | Included? | Edit |
|---|---|---|---|---|
| `ACT-GEOMETRY-089` | `TEST_GAP` | `nscad/tests/input_gate/geometry_non_finite.cpp:119-124` | Yes | Append `TessellatePolyline_NegativeAndInfToleranceReturnEmpty` in `nscad/tests/geometry/bulge_polyline_shapes.cpp` and append `IntersectLineCircle_InfReturnsFalse`, `IntersectCircleCircle_InfAndPreserveOutputs` and `IntersectLineArc_NonFiniteOverflowAndPreserve` in `nscad/tests/input_gate/geometry_non_finite.cpp`. Kernel sources stay untouched. |

### Later Batches (APPROVED, not deferred)

- (none)

### Existing OPEN Rows in This Unit

- `ACT-GEOMETRY-087` (`DEFECT`) `nscad/src/hatch/HatchLoops.cpp:80-83` (`OPEN`)
- `ACT-GEOMETRY-088` (`DEFECT`) `nscad/src/geometry/Entity.cpp:31-43` (`OPEN`)

### Policy Constants Summary

- This batch names 0 policy constants (`tolerance_refs_count` is 0).

## 2. Batch Callers and Existing Tests

### Q1. Impact map

- This TEST_GAP batch changes no kernel function. The live already-fixed definitions stay `tessellate_polyline` (`nscad/src/geometry/Geometry.cpp:662-705`), `arc_segment_bounds` (`nscad/src/geometry/Geometry.cpp:707-745`), `tessellate_bulge` (`nscad/src/geometry/Geometry.cpp:747-803`), `intersect_line_circle` (`nscad/src/geometry/Geometry.cpp:816-861`), `intersect_circle_circle` (`nscad/src/geometry/Geometry.cpp:863-916`) and `intersect_line_arc` (`nscad/src/geometry/Geometry.cpp:918-951`). EV:SOURCE nscad/src/geometry/Geometry.cpp:662-705 EV:SOURCE nscad/src/geometry/Geometry.cpp:707-745 EV:SOURCE nscad/src/geometry/Geometry.cpp:747-803 EV:SOURCE nscad/src/geometry/Geometry.cpp:816-861 EV:SOURCE nscad/src/geometry/Geometry.cpp:863-916 EV:SOURCE nscad/src/geometry/Geometry.cpp:918-951
- No external caller files are in this batch. Production callers keep the already-fixed empty, preserved-seed and alias-reject contracts. EV:SOURCE nscad/include/nscad/geometry.hpp:539-566 EV:SOURCE nscad/include/nscad/geometry.hpp:611-634 EV:MEASURED evidence/gtc_b3_base-O0.txt:13 EV:MEASURED evidence/gtc_b3_base-O0.txt:44 EV:MEASURED evidence/gtc_b3_base-O0.txt:52

### Q3. Existing tests

- `nscad/tests/geometry/arc_ccw_angle_order.cpp`: unaffected. The lower-semicircle line-arc case asserts count 2. EV:SOURCE nscad/tests/geometry/arc_ccw_angle_order.cpp:50-51 EV:MEASURED evidence/gtc_b3_base-O0.txt:64
- `nscad/tests/geometry/bulge.cpp`: unaffected. The cited case asserts tessellate_bulge size 2 and arc_segment_bounds min x 0 max x 2 for bulge 1e-6. EV:SOURCE nscad/tests/geometry/bulge.cpp:28-35
- `nscad/tests/geometry/bulge_arc_math.cpp`: unaffected. The cited case asserts the unit semicircle box min (0,-1) max (2,0). EV:SOURCE nscad/tests/geometry/bulge_arc_math.cpp:165-166 EV:MEASURED evidence/gtc_b3_base-O0.txt:38 EV:REFERENCE evidence/gtc_b3_oracle.ref.txt:12-16
- `nscad/tests/geometry/bulge_polyline_shapes.cpp`: existing cases stay; a new negative and Inf tolerance case is appended. Finite Straight empty-bulge tessellation stays 4 points, finite short-chord Degenerate stays 2 points, and the finite semicircle ring stays 15 points. EV:SOURCE nscad/tests/geometry/bulge_polyline_shapes.cpp:281-287 EV:MEASURED evidence/gtc_b3_base-O0.txt:24 EV:MEASURED evidence/gtc_b3_base-O0.txt:25 EV:MEASURED evidence/gtc_b3_base-O0.txt:26
- `nscad/tests/geometry/bulge_tessellation_endpoints.cpp`: unaffected. The cited case asserts tessellate_bulge endpoints (0.1,0.7) and (3.3,-2.9) for bulge 0.37. EV:SOURCE nscad/tests/geometry/bulge_tessellation_endpoints.cpp:21-30
- `nscad/tests/geometry/intersect_circle_circle.cpp`: unaffected. DBL_MAX radii and a NaN center still return false and keep seeds (7,7) and (8,8). EV:SOURCE nscad/tests/geometry/intersect_circle_circle.cpp:78-89 EV:MEASURED evidence/gtc_b3_base-O0.txt:52 EV:MEASURED evidence/gtc_b3_base-O0.txt:53
- `nscad/tests/geometry/intersect_line_circle.cpp`: unaffected. The short line through the small circle still asserts count 2. EV:SOURCE nscad/tests/geometry/intersect_line_circle.cpp:24-26 EV:MEASURED evidence/gtc_b3_base-O0.txt:46
- `nscad/tests/input_gate/associative_hatch_loop_cap.cpp`: unaffected. The cited case asserts tessellate_polyline size 4352 for the 17-vertex ring with bulge 1.0. EV:SOURCE nscad/tests/input_gate/associative_hatch_loop_cap.cpp:107-110
- `nscad/tests/input_gate/geometry_non_finite.cpp`: existing cases stay; three new Inf, preservation and line-arc cases are appended. A NaN center still returns false with count 0, and a finite pair still asserts count 2. EV:SOURCE nscad/tests/input_gate/geometry_non_finite.cpp:119-124 EV:MEASURED evidence/gtc_b3_base-O0.txt:45 EV:MEASURED evidence/gtc_b3_base-O0.txt:46
- `nscad/tests/refint/hatch.cpp`: unaffected. The cited lines compare the stored outer vertices with `tessellate_polyline` of the same finite `pts` and `bulges`. EV:SOURCE nscad/tests/refint/hatch.cpp:241-244
- `nscad/tests/test_r420_size_conversion.cpp`: unaffected. The cited case asserts tessellate_bulge size at least 2 and at most 257, and the finest case size 257. EV:SOURCE nscad/tests/test_r420_size_conversion.cpp:148-156

## 3. ACT-GEOMETRY-089 - TEST_GAP (`nscad/tests/input_gate/geometry_non_finite.cpp:119-124`)

### Q2. Breakage and contract risk

- Kernel sources stay untouched. `tessellate_polyline` returns empty when `max_chord_error` is not finite and positive. EV:SOURCE nscad/src/geometry/Geometry.cpp:670-672 EV:SOURCE nscad/include/nscad/geometry.hpp:617-618
- Negative tolerance -1.0 and -0.01, +Inf tolerance and -Inf tolerance each return n=0. Zero and NaN tolerance already return n=0. EV:MEASURED evidence/gtc_b3_base-O0.txt:13 EV:MEASURED evidence/gtc_b3_base-O0.txt:14 EV:MEASURED evidence/gtc_b3_base-O0.txt:15 EV:MEASURED evidence/gtc_b3_base-O0.txt:16 EV:MEASURED evidence/gtc_b3_base-O0.txt:17 EV:MEASURED evidence/gtc_b3_base-O0.txt:18
- A NaN vertex, a NaN bulge, an excess NaN bulge, a DBL_MAX endpoint and a 1e300 bulge each return n=0. Finite Straight empty-bulge tessellation stays n=4. Finite short-chord Degenerate stays n=2 with last x 9.9999999999999995e-07. The finite semicircle ring stays n=15. The 1e8 envelope semicircle stays n=13 from x 100000000 to x 100000002. EV:MEASURED evidence/gtc_b3_base-O0.txt:19 EV:MEASURED evidence/gtc_b3_base-O0.txt:20 EV:MEASURED evidence/gtc_b3_base-O0.txt:21 EV:MEASURED evidence/gtc_b3_base-O0.txt:22 EV:MEASURED evidence/gtc_b3_base-O0.txt:23 EV:MEASURED evidence/gtc_b3_base-O0.txt:24 EV:MEASURED evidence/gtc_b3_base-O0.txt:25 EV:MEASURED evidence/gtc_b3_base-O0.txt:26 EV:MEASURED evidence/gtc_b3_base-O0.txt:27
- `tessellate_bulge` keeps {p1, p2} on finite Straight bulge 0 and on finite short-chord Degenerate (0,0)-(1e-6,0) bulge 3. The unit semicircle stays n=13. A NaN p1, a negative tolerance and an Inf tolerance each return n=0. EV:MEASURED evidence/gtc_b3_base-O0.txt:28 EV:MEASURED evidence/gtc_b3_base-O0.txt:29 EV:MEASURED evidence/gtc_b3_base-O0.txt:30 EV:MEASURED evidence/gtc_b3_base-O0.txt:31 EV:MEASURED evidence/gtc_b3_base-O0.txt:32 EV:MEASURED evidence/gtc_b3_base-O0.txt:33 EV:SOURCE nscad/include/nscad/geometry.hpp:637-641
- `arc_segment_bounds` returns empty on a NaN bulge and on a DBL_MAX p2. Finite Straight bulge 0 keeps min (0,0) max (2,0). Finite short-chord Degenerate keeps max x 9.9999999999999995e-07. The unit semicircle stays min (0,-1) max (2,0). The 1e8 envelope semicircle stays min (100000000,-1) max (100000002,0). EV:MEASURED evidence/gtc_b3_base-O0.txt:34 EV:MEASURED evidence/gtc_b3_base-O0.txt:35 EV:MEASURED evidence/gtc_b3_base-O0.txt:36 EV:MEASURED evidence/gtc_b3_base-O0.txt:37 EV:MEASURED evidence/gtc_b3_base-O0.txt:38 EV:MEASURED evidence/gtc_b3_base-O0.txt:39 EV:SOURCE nscad/include/nscad/geometry.hpp:630-633 EV:REFERENCE evidence/gtc_b3_oracle.ref.txt:12-16
- `intersect_line_circle` returns false and keeps seeds (7,7) and (8,8) on Inf p1, -Inf p2, Inf center, Inf radius, DBL_MAX span and NaN p1. The unit line still returns count 2 with hits (-1,0) and (1,0). An alias returns false and leaves (7,7). The 1e8 envelope line still returns count 2 with hits (-1,100000000) and (1,100000000). NaN and Inf have no oracle reference. EV:MEASURED evidence/gtc_b3_base-O0.txt:40 EV:MEASURED evidence/gtc_b3_base-O0.txt:41 EV:MEASURED evidence/gtc_b3_base-O0.txt:42 EV:MEASURED evidence/gtc_b3_base-O0.txt:43 EV:MEASURED evidence/gtc_b3_base-O0.txt:44 EV:MEASURED evidence/gtc_b3_base-O0.txt:45 EV:MEASURED evidence/gtc_b3_base-O0.txt:46 EV:MEASURED evidence/gtc_b3_base-O0.txt:47 EV:MEASURED evidence/gtc_b3_base-O0.txt:48 EV:SOURCE nscad/include/nscad/geometry.hpp:539-543
- `intersect_circle_circle` returns false and keeps seeds (7,7) and (8,8) on Inf c1, -Inf c2, Inf r1, DBL_MAX radii and NaN c1. The unit pair returns count 2 with hits (0.5,0.8660254037844386) and (0.5,-0.8660254037844386), matching the oracle at 0 ULP. An alias returns false and leaves (7,7). The 1e8 envelope pair returns count 2 with hits (100000000.5,0.8660254037844386) and (100000000.5,-0.8660254037844386), matching the oracle at 0 ULP. EV:MEASURED evidence/gtc_b3_base-O0.txt:49 EV:MEASURED evidence/gtc_b3_base-O0.txt:50 EV:MEASURED evidence/gtc_b3_base-O0.txt:51 EV:MEASURED evidence/gtc_b3_base-O0.txt:52 EV:MEASURED evidence/gtc_b3_base-O0.txt:53 EV:MEASURED evidence/gtc_b3_base-O0.txt:54 EV:MEASURED evidence/gtc_b3_base-O0.txt:55 EV:MEASURED evidence/gtc_b3_base-O0.txt:56 EV:REFERENCE evidence/gtc_b3_oracle.ref.txt:24-27 EV:REFERENCE evidence/gtc_b3_oracle.ref.txt:35-38 EV:SOURCE nscad/include/nscad/geometry.hpp:548-552
- `intersect_line_arc` returns false and keeps seeds (7,7) and (8,8) on NaN p1, NaN center, Inf p1, -Inf p2, Inf radius, DBL_MAX span, 1e300 radius and NaN start angle. The unit lower-semicircle line returns count 2 with hits (-0.8660254037844386,-0.5) and (0.8660254037844386,-0.5). An alias returns false and leaves (7,7). The 1e8 envelope line-arc returns count 2 with hits (-0.8660254037844386,99999999.5) and (0.8660254037844386,99999999.5). EV:MEASURED evidence/gtc_b3_base-O0.txt:57 EV:MEASURED evidence/gtc_b3_base-O0.txt:58 EV:MEASURED evidence/gtc_b3_base-O0.txt:59 EV:MEASURED evidence/gtc_b3_base-O0.txt:60 EV:MEASURED evidence/gtc_b3_base-O0.txt:61 EV:MEASURED evidence/gtc_b3_base-O0.txt:62 EV:MEASURED evidence/gtc_b3_base-O0.txt:63 EV:MEASURED evidence/gtc_b3_base-O0.txt:64 EV:MEASURED evidence/gtc_b3_base-O0.txt:65 EV:MEASURED evidence/gtc_b3_base-O0.txt:66 EV:MEASURED evidence/gtc_b3_base-O0.txt:67 EV:SOURCE nscad/include/nscad/geometry.hpp:557-561 EV:SOURCE nscad/src/geometry/Geometry.cpp:923-930
- LES-POLICY-011 and Tree-3.2 require a driving test for each already-fixed failure channel. The four new cases pin the remaining live gaps: negative and Inf polyline tolerance, Inf line-circle and circle-circle inputs, circle-circle overflow and NaN preservation in the named decision file, and line-arc NaN, Inf, overflow and preservation. EV:SOURCE LES-POLICY-011 EV:SOURCE Tree-3.2 EV:SOURCE nscad/tests/geometry/bulge_polyline_shapes.cpp:274-275 EV:SOURCE nscad/tests/input_gate/geometry_non_finite.cpp:116-138 EV:SOURCE nscad/tests/input_gate/geometry_non_finite.cpp:515-535

### Q4. New test requirements

- TEST_CASE(TessellatePolyline_NegativeAndInfToleranceReturnEmpty) EV:MEASURED evidence/gtc_b3_green.result.txt:11
- TEST_CASE(IntersectLineCircle_InfReturnsFalse) EV:MEASURED evidence/gtc_b3_green.result.txt:12
- TEST_CASE(IntersectCircleCircle_InfAndPreserveOutputs) EV:MEASURED evidence/gtc_b3_green.result.txt:13
- TEST_CASE(IntersectLineArc_NonFiniteOverflowAndPreserve) EV:MEASURED evidence/gtc_b3_green.result.txt:14

### Q5. Edit specification

#### OP: APPEND
- **FILE:** `nscad/tests/geometry/bulge_polyline_shapes.cpp`
- **CONTENT:**
```cpp

// Negative and +/-Inf max_chord_error return empty. Finite Straight,
// finite short-chord Degenerate and a finite semicircle still tessellate.
TEST_CASE(TessellatePolyline_NegativeAndInfToleranceReturnEmpty) {
    const double inf = std::numeric_limits<double>::infinity();
    const std::vector<Point2D> open{{0.0, 0.0}, {2.0, 0.0}};
    const std::vector<Point2D> square{{0.0, 0.0}, {2.0, 0.0}, {2.0, 2.0}, {0.0, 2.0}};

    ASSERT_TRUE(Geometry::tessellate_polyline(open, std::vector<double>{1.0}, false, -1.0).empty());
    ASSERT_TRUE(Geometry::tessellate_polyline(open, std::vector<double>{1.0}, false, -0.01).empty());
    ASSERT_TRUE(Geometry::tessellate_polyline(open, std::vector<double>{1.0}, false, inf).empty());
    ASSERT_TRUE(Geometry::tessellate_polyline(open, std::vector<double>{1.0}, false, -inf).empty());

    const auto straight = Geometry::tessellate_polyline(square, std::vector<double>{}, true, 0.01);
    ASSERT_EQ(straight.size(), std::size_t{4});
    const auto short_deg = Geometry::tessellate_polyline(
        std::vector<Point2D>{{0.0, 0.0}, {1e-6, 0.0}}, std::vector<double>{3.0}, false, 0.01);
    ASSERT_EQ(short_deg.size(), std::size_t{2});
    const auto semi = Geometry::tessellate_polyline(square, std::vector<double>{1.0, 0.0, 0.0, 0.0}, true, 0.01);
    ASSERT_EQ(semi.size(), std::size_t{15});
    return true;
}
```

#### OP: APPEND
- **FILE:** `nscad/tests/input_gate/geometry_non_finite.cpp`
- **CONTENT:**
```cpp

// Inf and -Inf inputs return false and leave the seeded out-parameters.
TEST_CASE(IntersectLineCircle_InfReturnsFalse) {
    const double ninf = -Inf;
    Point2D i1{7.0, 7.0};
    Point2D i2{8.0, 8.0};
    int count = 9;
    ASSERT_FALSE(Geometry::intersect_line_circle(Point2D{Inf, 0.0}, Point2D{2.0, 0.0},
                                                 Point2D{0.0, 0.0}, 1.0, i1, i2, count));
    ASSERT_EQ(count, 0);
    ASSERT_TRUE(i1.exact_equal(Point2D{7.0, 7.0}));
    ASSERT_TRUE(i2.exact_equal(Point2D{8.0, 8.0}));

    i1 = Point2D{7.0, 7.0};
    i2 = Point2D{8.0, 8.0};
    count = 9;
    ASSERT_FALSE(Geometry::intersect_line_circle(Point2D{-2.0, 0.0}, Point2D{ninf, 0.0},
                                                 Point2D{0.0, 0.0}, 1.0, i1, i2, count));
    ASSERT_EQ(count, 0);
    ASSERT_TRUE(i1.exact_equal(Point2D{7.0, 7.0}));
    ASSERT_TRUE(i2.exact_equal(Point2D{8.0, 8.0}));

    i1 = Point2D{7.0, 7.0};
    i2 = Point2D{8.0, 8.0};
    count = 9;
    ASSERT_FALSE(Geometry::intersect_line_circle(Point2D{-2.0, 0.0}, Point2D{2.0, 0.0},
                                                 Point2D{Inf, 0.0}, 1.0, i1, i2, count));
    ASSERT_EQ(count, 0);
    ASSERT_TRUE(i1.exact_equal(Point2D{7.0, 7.0}));
    ASSERT_TRUE(i2.exact_equal(Point2D{8.0, 8.0}));

    i1 = Point2D{7.0, 7.0};
    i2 = Point2D{8.0, 8.0};
    count = 9;
    ASSERT_FALSE(Geometry::intersect_line_circle(Point2D{-2.0, 0.0}, Point2D{2.0, 0.0},
                                                 Point2D{0.0, 0.0}, Inf, i1, i2, count));
    ASSERT_EQ(count, 0);
    ASSERT_TRUE(i1.exact_equal(Point2D{7.0, 7.0}));
    ASSERT_TRUE(i2.exact_equal(Point2D{8.0, 8.0}));

    i1 = Point2D{7.0, 7.0};
    i2 = Point2D{8.0, 8.0};
    count = 9;
    ASSERT_TRUE(Geometry::intersect_line_circle(Point2D{-2.0, 0.0}, Point2D{2.0, 0.0},
                                                Point2D{0.0, 0.0}, 1.0, i1, i2, count));
    ASSERT_EQ(count, 2);
    ASSERT_NEAR(i1.x, -1.0, 0.0);
    ASSERT_NEAR(i1.y, 0.0, 0.0);
    ASSERT_NEAR(i2.x, 1.0, 0.0);
    ASSERT_NEAR(i2.y, 0.0, 0.0);
    return true;
}

// Inf inputs, DBL_MAX overflow and NaN leave the seeded out-parameters.
TEST_CASE(IntersectCircleCircle_InfAndPreserveOutputs) {
    const double dmax = std::numeric_limits<double>::max();
    const double ninf = -Inf;
    Point2D i1{7.0, 7.0};
    Point2D i2{8.0, 8.0};
    int count = 9;
    ASSERT_FALSE(Geometry::intersect_circle_circle(Point2D{Inf, 0.0}, 1.0,
                                                   Point2D{1.0, 0.0}, 1.0, i1, i2, count));
    ASSERT_EQ(count, 0);
    ASSERT_TRUE(i1.exact_equal(Point2D{7.0, 7.0}));
    ASSERT_TRUE(i2.exact_equal(Point2D{8.0, 8.0}));

    i1 = Point2D{7.0, 7.0};
    i2 = Point2D{8.0, 8.0};
    count = 9;
    ASSERT_FALSE(Geometry::intersect_circle_circle(Point2D{0.0, 0.0}, 1.0,
                                                   Point2D{ninf, 0.0}, 1.0, i1, i2, count));
    ASSERT_EQ(count, 0);
    ASSERT_TRUE(i1.exact_equal(Point2D{7.0, 7.0}));
    ASSERT_TRUE(i2.exact_equal(Point2D{8.0, 8.0}));

    i1 = Point2D{7.0, 7.0};
    i2 = Point2D{8.0, 8.0};
    count = 9;
    ASSERT_FALSE(Geometry::intersect_circle_circle(Point2D{0.0, 0.0}, Inf,
                                                   Point2D{1.0, 0.0}, 1.0, i1, i2, count));
    ASSERT_EQ(count, 0);
    ASSERT_TRUE(i1.exact_equal(Point2D{7.0, 7.0}));
    ASSERT_TRUE(i2.exact_equal(Point2D{8.0, 8.0}));

    i1 = Point2D{7.0, 7.0};
    i2 = Point2D{8.0, 8.0};
    count = 9;
    ASSERT_FALSE(Geometry::intersect_circle_circle(Point2D{0.0, 0.0}, dmax,
                                                   Point2D{1.0, 0.0}, dmax, i1, i2, count));
    ASSERT_EQ(count, 0);
    ASSERT_TRUE(i1.exact_equal(Point2D{7.0, 7.0}));
    ASSERT_TRUE(i2.exact_equal(Point2D{8.0, 8.0}));

    i1 = Point2D{7.0, 7.0};
    i2 = Point2D{8.0, 8.0};
    count = 9;
    ASSERT_FALSE(Geometry::intersect_circle_circle(Point2D{NaN, 0.0}, 1.0,
                                                   Point2D{1.0, 0.0}, 1.0, i1, i2, count));
    ASSERT_EQ(count, 0);
    ASSERT_TRUE(i1.exact_equal(Point2D{7.0, 7.0}));
    ASSERT_TRUE(i2.exact_equal(Point2D{8.0, 8.0}));

    i1 = Point2D{7.0, 7.0};
    i2 = Point2D{8.0, 8.0};
    count = 9;
    ASSERT_TRUE(Geometry::intersect_circle_circle(Point2D{0.0, 0.0}, 1.0,
                                                  Point2D{1.0, 0.0}, 1.0, i1, i2, count));
    ASSERT_EQ(count, 2);
    ASSERT_NEAR(i1.x, 0.5, 1e-12);
    ASSERT_NEAR(i1.y, 0.8660254037844386, 1e-12);
    ASSERT_NEAR(i2.x, 0.5, 1e-12);
    ASSERT_NEAR(i2.y, -0.8660254037844386, 1e-12);
    return true;
}

// NaN, Inf, DBL_MAX and 1e300 inputs return false and leave the seeds.
TEST_CASE(IntersectLineArc_NonFiniteOverflowAndPreserve) {
    const double ninf = -Inf;
    const double dmax = std::numeric_limits<double>::max();
    Point2D i1{7.0, 7.0};
    Point2D i2{8.0, 8.0};
    int count = 9;
    ASSERT_FALSE(Geometry::intersect_line_arc(Point2D{NaN, -0.5}, Point2D{2.0, -0.5},
                                              Point2D{0.0, 0.0}, 1.0, PI / 2.0, 0.0,
                                              i1, i2, count));
    ASSERT_EQ(count, 0);
    ASSERT_TRUE(i1.exact_equal(Point2D{7.0, 7.0}));
    ASSERT_TRUE(i2.exact_equal(Point2D{8.0, 8.0}));

    i1 = Point2D{7.0, 7.0};
    i2 = Point2D{8.0, 8.0};
    count = 9;
    ASSERT_FALSE(Geometry::intersect_line_arc(Point2D{-2.0, -0.5}, Point2D{2.0, -0.5},
                                              Point2D{NaN, 0.0}, 1.0, PI / 2.0, 0.0,
                                              i1, i2, count));
    ASSERT_EQ(count, 0);
    ASSERT_TRUE(i1.exact_equal(Point2D{7.0, 7.0}));
    ASSERT_TRUE(i2.exact_equal(Point2D{8.0, 8.0}));

    i1 = Point2D{7.0, 7.0};
    i2 = Point2D{8.0, 8.0};
    count = 9;
    ASSERT_FALSE(Geometry::intersect_line_arc(Point2D{Inf, -0.5}, Point2D{2.0, -0.5},
                                              Point2D{0.0, 0.0}, 1.0, PI / 2.0, 0.0,
                                              i1, i2, count));
    ASSERT_EQ(count, 0);
    ASSERT_TRUE(i1.exact_equal(Point2D{7.0, 7.0}));
    ASSERT_TRUE(i2.exact_equal(Point2D{8.0, 8.0}));

    i1 = Point2D{7.0, 7.0};
    i2 = Point2D{8.0, 8.0};
    count = 9;
    ASSERT_FALSE(Geometry::intersect_line_arc(Point2D{-2.0, -0.5}, Point2D{ninf, -0.5},
                                              Point2D{0.0, 0.0}, 1.0, PI / 2.0, 0.0,
                                              i1, i2, count));
    ASSERT_EQ(count, 0);
    ASSERT_TRUE(i1.exact_equal(Point2D{7.0, 7.0}));
    ASSERT_TRUE(i2.exact_equal(Point2D{8.0, 8.0}));

    i1 = Point2D{7.0, 7.0};
    i2 = Point2D{8.0, 8.0};
    count = 9;
    ASSERT_FALSE(Geometry::intersect_line_arc(Point2D{-2.0, -0.5}, Point2D{2.0, -0.5},
                                              Point2D{0.0, 0.0}, Inf, PI / 2.0, 0.0,
                                              i1, i2, count));
    ASSERT_EQ(count, 0);
    ASSERT_TRUE(i1.exact_equal(Point2D{7.0, 7.0}));
    ASSERT_TRUE(i2.exact_equal(Point2D{8.0, 8.0}));

    i1 = Point2D{7.0, 7.0};
    i2 = Point2D{8.0, 8.0};
    count = 9;
    ASSERT_FALSE(Geometry::intersect_line_arc(Point2D{-dmax, -0.5}, Point2D{dmax, -0.5},
                                              Point2D{0.0, 0.0}, 1.0, PI / 2.0, 0.0,
                                              i1, i2, count));
    ASSERT_EQ(count, 0);
    ASSERT_TRUE(i1.exact_equal(Point2D{7.0, 7.0}));
    ASSERT_TRUE(i2.exact_equal(Point2D{8.0, 8.0}));

    i1 = Point2D{7.0, 7.0};
    i2 = Point2D{8.0, 8.0};
    count = 9;
    ASSERT_FALSE(Geometry::intersect_line_arc(Point2D{-2.0, -0.5}, Point2D{2.0, -0.5},
                                              Point2D{0.0, 0.0}, 1e300, PI / 2.0, 0.0,
                                              i1, i2, count));
    ASSERT_EQ(count, 0);
    ASSERT_TRUE(i1.exact_equal(Point2D{7.0, 7.0}));
    ASSERT_TRUE(i2.exact_equal(Point2D{8.0, 8.0}));

    i1 = Point2D{7.0, 7.0};
    i2 = Point2D{8.0, 8.0};
    count = 9;
    ASSERT_TRUE(Geometry::intersect_line_arc(Point2D{-2.0, -0.5}, Point2D{2.0, -0.5},
                                             Point2D{0.0, 0.0}, 1.0, PI / 2.0, 0.0,
                                             i1, i2, count));
    ASSERT_EQ(count, 2);
    ASSERT_NEAR(i1.x, -0.8660254037844386, 1e-12);
    ASSERT_NEAR(i1.y, -0.5, 1e-12);
    ASSERT_NEAR(i2.x, 0.8660254037844386, 1e-12);
    ASSERT_NEAR(i2.y, -0.5, 1e-12);
    return true;
}
```

## Proposed Backlog Additions

Next free proposed ACT ID: `PROPOSED:ACT-GEOMETRY-091`.

- none

## Phase 4 verification

- Apply only the two test-file APPEND ops. Build out of tree under `/tmp/nscad-phase4-ga-tessellate-curves/` with `TMPDIR` inside that directory. Run Release `ctest`. Confirm `nscad/tests/geometry/bulge_polyline_shapes.cpp` and `nscad/tests/input_gate/geometry_non_finite.cpp` contain the four new `TEST_CASE` names with POSIX `grep -En`.

## Plan History

`actions/plan-ga-tessellate-curves-3-history/` is an unchanged copy of the Phase 3 plan folder (plan versions, reviews, evidence); each review binds its plan by PLAN-SHA256.

- [plan-v1.md](plan-ga-tessellate-curves-3-history/plan-v1.md) sha256 `5be16ccb8f2aa4fa2ef3da425cf936a6ed6edc0040ca6984ca20117b0f4ccf11`, review [plan-review-v1.md](plan-ga-tessellate-curves-3-history/plan-review-v1.md) (`PASS`)
- evidence: `plan-ga-tessellate-curves-3-history/evidence/` (23 file(s))
- prep: [plan-prep.md](plan-ga-tessellate-curves-3-history/plan-prep.md)
- q5-scan: [plan-prep-q5-v1.md](plan-ga-tessellate-curves-3-history/plan-prep-q5-v1.md)
- verdicts: `plan-ga-tessellate-curves-3-history/verdicts-v1.json` (1 file(s))
- dry-run: `plan-ga-tessellate-curves-3-history/dryrun/` (5 file(s))
