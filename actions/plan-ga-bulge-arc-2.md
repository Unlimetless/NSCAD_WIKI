# Fix Plan - ga-bulge-arc batch 2 (ACT-GEOMETRY-062, ACT-GEOMETRY-063, ACT-GEOMETRY-064, ACT-GEOMETRY-065, ACT-GEOMETRY-066, ACT-GEOMETRY-067, ACT-GEOMETRY-075)

- **Plan Format:** `plan-v2-schema`
- **Plan Status:** `COMPLETED (6cc6630)` (applied to local twin `NSCAD_WIKI/nscad/` by owner push, verified via `ctest` 10/10 + `kernel_tests` 1772/1772 + `build_index.py` + `lint_wiki.py --strict`)
- **Unit:** `ga-bulge-arc` (`wiki/sources/mod-geometry.md`)
- **Batch:** `2`
- **Base commit:** `e633e43`
- **Source Archives:** [verdict.md](../audits/ga-bulge-arc/5fbfe27/verdict.md), [verify.md](../audits/ga-bulge-arc/5fbfe27/verify.md)
- **Backlog:** [backlog.md](../actions/backlog.md)
- **Module Card:** [mod-geometry.md](../wiki/sources/mod-geometry.md)
- **Commands:** `python3 scripts/run_probe.py --driver /tmp/nscad-scratch/ga-bulge-arc-2-pln/gba_b2_q5.cpp --evidence-dir plan-ga-bulge-arc-2-history/evidence --name gba_b2_base`; `python3 scripts/run_probe.py --driver /tmp/nscad-scratch/ga-bulge-arc-2-pln/gba_b2_q5.cpp --plan plan-ga-bulge-arc-2.md --evidence-dir plan-ga-bulge-arc-2-history/evidence --name gba_b2_q5`; `python3 scripts/ref_oracle.py --spec /tmp/nscad-scratch/ga-bulge-arc-2-pln/gba_b2_oracle.json --evidence-dir plan-ga-bulge-arc-2-history/evidence --name gba_b2_oracle`; `python3 scripts/run_red_test.py --overlay nscad/tests/geometry/bulge_arc_math.cpp=/tmp/nscad-scratch/ga-bulge-arc-2-pln/bulge_arc_math_overlay.cpp --evidence-dir plan-ga-bulge-arc-2-history/evidence --test BulgeSegmentArea_InvalidInputsReturnNaN --test BulgeRingSignedArea_InvalidInputsReturnNaN --name gba_b2_red`. `-O0` and `-O2` probe bodies are IDENTICAL (`evidence/gba_b2_base.compare.txt`, `evidence/gba_b2_q5.compare.txt`).

## Files Permitted to Edit in Phase 4

- `nscad/src/geometry/Geometry.cpp`
- `nscad/include/nscad/geometry.hpp`
- `nscad/tests/geometry/bulge_arc_math.cpp`

## 1. Scope

| ID | Kind | Target | Included? | Edit |
|---|---|---|---|---|
| `ACT-GEOMETRY-062` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:592-613` | Yes | Return quiet NaN from `bulge_segment_area` on NaN, Inf, overflowing chord, or Arc overflow; keep area 0 on every finite Straight and finite short-chord Degenerate segment. |
| `ACT-GEOMETRY-063` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:592-613` | Yes | Return quiet NaN from `bulge_segment_area` when a DBL_MAX or 1e300 input overflows the chord or the Arc formula. |
| `ACT-GEOMETRY-064` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:615-626` | Yes | Scan every bulge in the full span; a NaN or Inf bulge returns quiet NaN instead of a zero segment. |
| `ACT-GEOMETRY-065` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:615-626` | Yes | Scan every vertex with `finite_pt` before `n < 2`; a one-point NaN or Inf span returns quiet NaN. |
| `ACT-GEOMETRY-066` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:615-626` | Yes | Scan the full bulges span, including entries past the vertex count; an excess NaN or Inf bulge returns quiet NaN. |
| `ACT-GEOMETRY-067` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:615-626` | Yes | Return quiet NaN when a two-point ring overflows a DBL_MAX vertex. |
| `ACT-GEOMETRY-075` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:615-626` | Yes | Return quiet NaN when a two-point ring absorbs a DBL_MAX bulge as overflow. |

### Later Batches (APPROVED, not deferred)

- (none)

### Existing OPEN Rows in This Unit

- `ACT-GEOMETRY-068` (`DEFECT`) `nscad/src/edit/Grip.cpp:47-48` (`OPEN`)
- `ACT-GEOMETRY-069` (`DEFECT`) `nscad/src/snap/SnapEngine.cpp:295-296` (`OPEN`)
- `ACT-GEOMETRY-071` (`DEFECT`) `nscad/src/geometry/Entity.cpp:36-42` (`OPEN`)

### Policy Constants Summary

- `MAX_COORDINATE` has 19 refs across src and include (40 test hits).

## 2. Batch Callers and Existing Tests

### Q1. Impact map

- Changed functions: `bulge_segment_area` (`nscad/src/geometry/Geometry.cpp:592-613`) and `bulge_ring_signed_area` (`nscad/src/geometry/Geometry.cpp:615-626`). EV:SOURCE nscad/src/geometry/Geometry.cpp:592-613 EV:SOURCE nscad/src/geometry/Geometry.cpp:615-626
- `nscad/include/nscad/geometry.hpp`: declarations stay; comments on lines 581-589 are rewritten to the quiet-NaN invalid-input contract. EV:SOURCE nscad/include/nscad/geometry.hpp:581-589
- `nscad/src/geometry/Geometry.cpp` is the only production caller file. EV:SOURCE nscad/src/geometry/Geometry.cpp:623
- `bulge_ring_signed_area` (`nscad/src/geometry/Geometry.cpp:615`): call site `nscad/src/geometry/Geometry.cpp:623` adds `bulge_segment_area(pts[i], pts[(i + 1) % n], bulges[i])`. After the ring rewrite the call is reached only for a finite vertex span and a finite full bulges span. A finite Straight or short-chord Degenerate segment still adds 0. An overflowing chord or Arc overflow now returns quiet NaN from the callee, and the caller returns that quiet NaN (error) instead of adding 0. The call is not dropped and the ring is not reclassified. `bulge_ring_signed_area` has 0 production callers, so the public ring API is the remaining reachability path. Base two-point DBL_MAX vertex ring returns 0; after the fix it returns quiet NaN. EV:SOURCE nscad/src/geometry/Geometry.cpp:623 EV:MEASURED evidence/gba_b2_base-O0.txt:235 EV:MEASURED evidence/gba_b2_q5-O0.txt:237

### Q3. Existing tests

- `nscad/tests/geometry/bulge.cpp`: unaffected. Finite Straight area stays 0 and finite 2e-6 area stays 2.6666666666687997e-06. EV:MEASURED evidence/gba_b2_q5-O0.txt:17 EV:MEASURED evidence/gba_b2_q5-O0.txt:32
- `nscad/tests/geometry/bulge_arc_math.cpp`: unaffected except the appended invalid-input cases. Finite bulge-0 area stays 0, the two-semicircle ring stays 3.1415926535897931, the one-point finite ring stays 0, and the finite square signed area stays 4. EV:MEASURED evidence/gba_b2_q5-O0.txt:17 EV:MEASURED evidence/gba_b2_q5-O0.txt:165 EV:MEASURED evidence/gba_b2_q5-O0.txt:219 EV:MEASURED evidence/gba_b2_q5-O0.txt:205 EV:REFERENCE evidence/gba_b2_oracle.ref.txt:60
- `nscad/tests/refint/hatch.cpp`: unaffected. The finite two-semicircle ring stays 3.1415926535897931. The quiet_NaN hatch angle hit is unrelated to bulge area. EV:MEASURED evidence/gba_b2_q5-O0.txt:165 EV:SOURCE nscad/tests/refint/hatch.cpp:319

## 3. ACT-GEOMETRY-062 - DEFECT (`nscad/src/geometry/Geometry.cpp:592-613`)

### Q2. Breakage and contract risk

- Undocumented contract: CHANGE for Item 9 (bulge_segment_area returns the finite sentinel 0 on NaN or Inf input). EV:SOURCE nscad/include/nscad/geometry.hpp:581-584
- Base `bulge_segment_area((0,0),(2,0), NaN)` returns 0 while the sibling length is nan. After the fix the area is quiet NaN. NaN has no oracle reference. EV:MEASURED evidence/gba_b2_base-O0.txt:121-122 EV:MEASURED evidence/gba_b2_q5-O0.txt:123 EV:SOURCE LES-INTERNAL-002 EV:SOURCE Tree-2.2
- Base NaN `p1.x`, NaN `p1.y`, NaN `p2.x`, NaN `p2.y`, `+Inf` `p1.x`, `-Inf` `p1.x`, `+Inf` `p2.y`, `-Inf` `p2.y`, `+Inf` bulge and `-Inf` bulge all return area 0. After the fix each of those inputs returns quiet NaN. EV:MEASURED evidence/gba_b2_base-O0.txt:81 EV:MEASURED evidence/gba_b2_q5-O0.txt:83 EV:MEASURED evidence/gba_b2_base-O0.txt:86 EV:MEASURED evidence/gba_b2_q5-O0.txt:88 EV:MEASURED evidence/gba_b2_base-O0.txt:91 EV:MEASURED evidence/gba_b2_q5-O0.txt:93 EV:MEASURED evidence/gba_b2_base-O0.txt:96 EV:MEASURED evidence/gba_b2_q5-O0.txt:98 EV:MEASURED evidence/gba_b2_base-O0.txt:101 EV:MEASURED evidence/gba_b2_q5-O0.txt:103 EV:MEASURED evidence/gba_b2_base-O0.txt:106 EV:MEASURED evidence/gba_b2_q5-O0.txt:108 EV:MEASURED evidence/gba_b2_base-O0.txt:111 EV:MEASURED evidence/gba_b2_q5-O0.txt:113 EV:MEASURED evidence/gba_b2_base-O0.txt:116 EV:MEASURED evidence/gba_b2_q5-O0.txt:118 EV:MEASURED evidence/gba_b2_base-O0.txt:126 EV:MEASURED evidence/gba_b2_q5-O0.txt:128 EV:MEASURED evidence/gba_b2_base-O0.txt:131 EV:MEASURED evidence/gba_b2_q5-O0.txt:133
- Finite Straight bulge 0 keeps area 0. Finite short-chord Degenerate `(0,0)`-`(1e-6,0)` bulge 3 keeps area 0. Finite Straight `(1.5e308,0)`-`(1.5e308,0)` keeps area 0 even though the midpoint sum overflows. Finite semicircle area stays 1.5707963267948966. The matching bulge_arc midpoint x is 1 with abs 0. EV:MEASURED evidence/gba_b2_q5-O0.txt:17 EV:MEASURED evidence/gba_b2_q5-O0.txt:57 EV:MEASURED evidence/gba_b2_q5-O0.txt:72 EV:MEASURED evidence/gba_b2_q5-O0.txt:42 EV:REFERENCE evidence/gba_b2_oracle.ref.txt:16
- Non-finite check stays first, matching `bulge_kind` and the sibling length. EV:SOURCE nscad/src/geometry/Geometry.cpp:474-476 EV:SOURCE nscad/src/geometry/Geometry.cpp:576-578 EV:SOURCE LES-INTERNAL-002

### Q4. New test requirements

- TEST_CASE(BulgeSegmentArea_InvalidInputsReturnNaN) EV:MEASURED evidence/gba_b2_red.result.txt:9

### Q5. Edit specification

#### OP: REPLACE
- **FILE:** `nscad/include/nscad/geometry.hpp`
- **LINES:** `581-584`
- **REPLACEMENT:**
```cpp
    /// The signed area between the chord and the arc: positive for a
    /// positive bulge (the arc lies to the right of p1 to p2, outside a
    /// counter-clockwise ring), 0 when the finite segment is Straight or
    /// short-chord Degenerate. A non-finite point or bulge, an overflowing
    /// chord, or an Arc whose formula or computed area overflows returns
    /// quiet NaN.
    [[nodiscard]] static double bulge_segment_area(const Point2D& p1, const Point2D& p2, double bulge) noexcept;
```

#### OP: REPLACE
- **FILE:** `nscad/src/geometry/Geometry.cpp`
- **LINES:** `592-613`
- **REPLACEMENT:**
```cpp
double Geometry::bulge_segment_area(const Point2D& p1, const Point2D& p2, double bulge) noexcept {
    // Non-finite input stays first: a NaN or Inf coordinate or bulge is not a chord.
    if (!finite_pt(p1) || !finite_pt(p2) || !std::isfinite(bulge)) {
        return std::numeric_limits<double>::quiet_NaN();
    }
    BulgeArc arc;
    if (!bulge_arc(p1, p2, bulge, arc)) {
        const double chord = (p2 - p1).length();
        // Overflowing chord, or an Arc whose formula overflowed: quiet NaN.
        // Finite Straight and finite short-chord Degenerate keep area 0.
        if (!std::isfinite(chord) || bulge_kind(p1, p2, bulge) == BulgeKind::Arc) {
            return std::numeric_limits<double>::quiet_NaN();
        }
        return 0.0;
    }
    // Circular segment r^2 (t - sin t) / 2 with t the included angle. For a
    // small t the difference cancels, so its series is used there.
    // Below the switch the series (terms to t^9) is cut at the
    // t^11 term, a relative error t^8 / 6652800, 1.5e-23 at t = 0.01; the
    // direct difference loses about 6 u / t^2 relative (u the unit roundoff),
    // 6.7e-12 at t = 0.01 and falling as t grows. The switch picks the
    // method; it is not a tolerance.
    constexpr double kSegmentSeriesMaxAngle = 1e-2;
    const double t = std::abs(arc.sweep);
    double t_minus_sin = t - math::sin(t);
    if (t < kSegmentSeriesMaxAngle) {
        const double t2 = t * t;
        t_minus_sin = t * t2 / 6.0 * (1.0 - t2 / 20.0 * (1.0 - t2 / 42.0 * (1.0 - t2 / 72.0)));
    }
    const double area = 0.5 * arc.radius * arc.radius * t_minus_sin;
    if (!std::isfinite(area)) {
        return std::numeric_limits<double>::quiet_NaN();
    }
    return (bulge > 0.0) ? area : -area;
}
```

#### OP: APPEND
- **FILE:** `nscad/tests/geometry/bulge_arc_math.cpp`
- **CONTENT:**
```cpp

// Invalid NaN, Inf, overflowing chord and Arc overflow return quiet NaN.
// Finite Straight and finite short-chord Degenerate keep area 0.
TEST_CASE(BulgeSegmentArea_InvalidInputsReturnNaN) {
    const Point2D p1{0.0, 0.0};
    const Point2D p2{2.0, 0.0};
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double inf = std::numeric_limits<double>::infinity();
    const double ninf = -inf;
    const double dmax = std::numeric_limits<double>::max();

    ASSERT_TRUE(std::isnan(Geometry::bulge_segment_area(p1, p2, nan)));
    ASSERT_TRUE(std::isnan(Geometry::bulge_segment_area(p1, p2, inf)));
    ASSERT_TRUE(std::isnan(Geometry::bulge_segment_area(p1, p2, ninf)));
    ASSERT_TRUE(std::isnan(Geometry::bulge_segment_area(Point2D{nan, 0.0}, p2, 1.0)));
    ASSERT_TRUE(std::isnan(Geometry::bulge_segment_area(Point2D{0.0, nan}, p2, 1.0)));
    ASSERT_TRUE(std::isnan(Geometry::bulge_segment_area(p1, Point2D{nan, 0.0}, 1.0)));
    ASSERT_TRUE(std::isnan(Geometry::bulge_segment_area(p1, Point2D{2.0, nan}, 1.0)));
    ASSERT_TRUE(std::isnan(Geometry::bulge_segment_area(Point2D{inf, 0.0}, p2, 1.0)));
    ASSERT_TRUE(std::isnan(Geometry::bulge_segment_area(Point2D{ninf, 0.0}, p2, 1.0)));
    ASSERT_TRUE(std::isnan(Geometry::bulge_segment_area(p1, Point2D{2.0, inf}, 1.0)));
    ASSERT_TRUE(std::isnan(Geometry::bulge_segment_area(p1, Point2D{2.0, ninf}, 1.0)));

    ASSERT_TRUE(std::isnan(Geometry::bulge_segment_area(Point2D{dmax, 0.0}, p2, 1.0)));
    ASSERT_TRUE(std::isnan(Geometry::bulge_segment_area(p1, Point2D{dmax, 0.0}, 1.0)));
    ASSERT_TRUE(std::isnan(Geometry::bulge_segment_area(p1, p2, dmax)));
    ASSERT_TRUE(std::isnan(Geometry::bulge_segment_area(p1, p2, 1e300)));
    ASSERT_TRUE(std::isnan(Geometry::bulge_segment_area(Point2D{1.0e308, 0.0}, Point2D{-1.0e308, 0.0}, 1.0)));

    ASSERT_NEAR(Geometry::bulge_segment_area(p1, p2, 0.0), 0.0, 0.0);
    ASSERT_NEAR(Geometry::bulge_segment_area(p1, p2, 1e-6), 0.0, 0.0);
    ASSERT_NEAR(Geometry::bulge_segment_area(p1, p2, 2e-6), 8.0 / 3.0 * 1e-6 * (1.0 + 8e-13), 1e-19);
    ASSERT_TRUE(Geometry::bulge_kind(Point2D{0.0, 0.0}, Point2D{1e-6, 0.0}, 3.0) == BulgeKind::Degenerate);
    ASSERT_NEAR(Geometry::bulge_segment_area({0.0, 0.0}, {1e-6, 0.0}, 3.0), 0.0, 0.0);
    ASSERT_NEAR(Geometry::bulge_segment_area(p1, p2, 1.0), 1.5707963267948966, 1e-15);
    ASSERT_NEAR(Geometry::bulge_segment_area(p1, p2, -1.0), -1.5707963267948966, 1e-15);
    ASSERT_NEAR(Geometry::bulge_segment_area({-1e8, 0.0}, {1e8, 0.0}, 1.0), 15707963267948966.0, 1.0);
    ASSERT_NEAR(Geometry::bulge_segment_area(Point2D{1.5e308, 0.0}, Point2D{1.5e308, 0.0}, 0.0), 0.0, 0.0);
    return true;
}

// Ring scans every finite vertex and the full bulges span before n < 2.
// Invalid NaN, Inf, overflowing chord and Arc overflow return quiet NaN.
TEST_CASE(BulgeRingSignedArea_InvalidInputsReturnNaN) {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double inf = std::numeric_limits<double>::infinity();
    const double ninf = -inf;
    const double dmax = std::numeric_limits<double>::max();
    const std::vector<Point2D> donut{{0.0, 0.0}, {2.0, 0.0}};
    const std::vector<Point2D> square{{0.0, 0.0}, {2.0, 0.0}, {2.0, 2.0}, {0.0, 2.0}};

    ASSERT_TRUE(std::isnan(Geometry::bulge_ring_signed_area(donut, std::vector<double>{nan, 1.0})));
    ASSERT_TRUE(std::isnan(Geometry::bulge_ring_signed_area(donut, std::vector<double>{1.0, nan})));
    ASSERT_TRUE(std::isnan(Geometry::bulge_ring_signed_area(donut, std::vector<double>{inf, 1.0})));
    ASSERT_TRUE(std::isnan(Geometry::bulge_ring_signed_area(donut, std::vector<double>{ninf, 1.0})));
    ASSERT_TRUE(std::isnan(Geometry::bulge_ring_signed_area(donut, std::vector<double>{1.0, inf})));
    ASSERT_TRUE(std::isnan(Geometry::bulge_ring_signed_area(donut, std::vector<double>{1.0, ninf})));
    ASSERT_TRUE(std::isnan(Geometry::bulge_ring_signed_area(square, std::vector<double>{nan, 0.0, 0.0, 0.0})));

    ASSERT_TRUE(std::isnan(Geometry::bulge_ring_signed_area(std::vector<Point2D>{{nan, 4.0}}, std::vector<double>{1.0})));
    ASSERT_TRUE(std::isnan(Geometry::bulge_ring_signed_area(std::vector<Point2D>{{3.0, nan}}, std::vector<double>{1.0})));
    ASSERT_TRUE(std::isnan(Geometry::bulge_ring_signed_area(std::vector<Point2D>{{inf, 4.0}}, std::vector<double>{1.0})));
    ASSERT_TRUE(std::isnan(Geometry::signed_area(std::vector<Point2D>{{nan, 4.0}})));

    ASSERT_TRUE(std::isnan(Geometry::bulge_ring_signed_area(donut, std::vector<double>{1.0, 1.0, nan})));
    ASSERT_TRUE(std::isnan(Geometry::bulge_ring_signed_area(donut, std::vector<double>{1.0, 1.0, inf})));
    ASSERT_TRUE(std::isnan(Geometry::bulge_ring_signed_area(donut, std::vector<double>{1.0, 1.0, ninf})));
    ASSERT_TRUE(std::isnan(Geometry::bulge_ring_signed_area(square, std::vector<double>{1.0, 0.0, 0.0, 0.0, nan})));

    ASSERT_TRUE(std::isnan(Geometry::bulge_ring_signed_area(std::vector<Point2D>{{0.0, 0.0}, {dmax, 0.0}},
                                                           std::vector<double>{1.0, 1.0})));
    ASSERT_TRUE(std::isnan(Geometry::bulge_ring_signed_area(donut, std::vector<double>{dmax, 1.0})));

    ASSERT_NEAR(Geometry::bulge_ring_signed_area(donut, std::vector<double>{1.0, 1.0}), 3.1415926535897931, 1e-15);
    ASSERT_NEAR(Geometry::bulge_ring_signed_area(square, std::vector<double>{0.0, 0.0, 0.0, 0.0}), 4.0, 0.0);
    ASSERT_NEAR(Geometry::bulge_ring_signed_area(square, std::vector<double>{}), 4.0, 0.0);
    ASSERT_NEAR(Geometry::bulge_ring_signed_area(std::vector<Point2D>{{3.0, 4.0}}, std::vector<double>{1.0}), 0.0, 0.0);
    ASSERT_NEAR(Geometry::bulge_ring_signed_area(std::vector<Point2D>{}, std::vector<double>{}), 0.0, 0.0);
    ASSERT_NEAR(Geometry::bulge_ring_signed_area(donut, std::vector<double>{1.0, 1.0, 0.5}), 3.1415926535897931, 1e-15);
    ASSERT_NEAR(Geometry::bulge_ring_signed_area(std::vector<Point2D>{{-1e8, 0.0}, {1e8, 0.0}},
                                                std::vector<double>{1.0, 1.0}),
                31415926535897932.0, 1.0);
    ASSERT_NEAR(Geometry::bulge_ring_signed_area(donut, std::vector<double>{MAX_COORDINATE, 1.0}),
                7853981633974485.0, 1.0);
    return true;
}
```

## 4. ACT-GEOMETRY-063 - DEFECT (`nscad/src/geometry/Geometry.cpp:592-613`)

### Q2. Breakage and contract risk

- Undocumented contract: CHANGE for Item 10 (bulge_segment_area returns 0 when a DBL_MAX or 1e300 input overflows the arc). EV:SOURCE nscad/include/nscad/geometry.hpp:581-584
- Base DBL_MAX `p1.x` returns area 0 while the sibling length is nan. Base DBL_MAX `p2.x`, DBL_MAX bulge, 1e300 bulge and overflowing chord `(1e308,0)`-`(-1e308,0)` all return area 0. After the fix each of those inputs returns quiet NaN. EV:MEASURED evidence/gba_b2_base-O0.txt:137 EV:MEASURED evidence/gba_b2_q5-O0.txt:139 EV:MEASURED evidence/gba_b2_base-O0.txt:142 EV:MEASURED evidence/gba_b2_q5-O0.txt:144 EV:MEASURED evidence/gba_b2_base-O0.txt:147 EV:MEASURED evidence/gba_b2_q5-O0.txt:149 EV:MEASURED evidence/gba_b2_base-O0.txt:152 EV:MEASURED evidence/gba_b2_q5-O0.txt:154 EV:MEASURED evidence/gba_b2_base-O0.txt:157 EV:MEASURED evidence/gba_b2_q5-O0.txt:159 EV:SOURCE LES-GEOMETRY-008 EV:SOURCE Tree-2.2
- Base 1e300 bulge is still classified Arc (`kind=1`) and `bulge_arc` fails (`arc_ok=0`). After the fix that Arc overflow returns quiet NaN. EV:MEASURED evidence/gba_b2_base-O0.txt:151-152 EV:MEASURED evidence/gba_b2_q5-O0.txt:153-154
- Envelope semicircle `(-1e8,0)`-`(1e8,0)` stays 15707963267948966. The matching bulge_arc midpoint is (0, -100000000) with abs 0. Finite semicircle stays 1.5707963267948966. EV:MEASURED evidence/gba_b2_q5-O0.txt:62 EV:MEASURED evidence/gba_b2_q5-O0.txt:42 EV:REFERENCE evidence/gba_b2_oracle.ref.txt:38 EV:REFERENCE evidence/gba_b2_oracle.ref.txt:50

### Q4. New test requirements

- TEST_CASE(BulgeSegmentArea_InvalidInputsReturnNaN) EV:MEASURED evidence/gba_b2_red.result.txt:9

### Q5. Edit specification

- **NO-OP:** The `bulge_segment_area` body and header rewrite are specified under ACT-GEOMETRY-062.

## 5. ACT-GEOMETRY-064 - DEFECT (`nscad/src/geometry/Geometry.cpp:615-626`)

### Q2. Breakage and contract risk

- Undocumented contract: CHANGE for Item 11 (bulge_ring_signed_area absorbs a NaN or Inf bulge as a zero segment). EV:SOURCE nscad/include/nscad/geometry.hpp:585-589
- Base two-point ring with bulges `(nan,1)` or `(1,nan)` returns 1.5707963267948966. The same holds for `+Inf` and `-Inf` in either slot. After the fix each of those rings returns quiet NaN. EV:MEASURED evidence/gba_b2_base-O0.txt:166 EV:MEASURED evidence/gba_b2_q5-O0.txt:168 EV:MEASURED evidence/gba_b2_base-O0.txt:169 EV:MEASURED evidence/gba_b2_q5-O0.txt:171 EV:MEASURED evidence/gba_b2_base-O0.txt:172 EV:MEASURED evidence/gba_b2_q5-O0.txt:174 EV:MEASURED evidence/gba_b2_base-O0.txt:175 EV:MEASURED evidence/gba_b2_q5-O0.txt:177 EV:MEASURED evidence/gba_b2_base-O0.txt:178 EV:MEASURED evidence/gba_b2_q5-O0.txt:180 EV:MEASURED evidence/gba_b2_base-O0.txt:181 EV:MEASURED evidence/gba_b2_q5-O0.txt:183 EV:SOURCE LES-INTERNAL-002 EV:SOURCE Tree-2.1 EV:SOURCE Tree-2.2
- Base unit square with a NaN first bulge returns 4, equal to the zero-bulge ring. After the fix that ring returns quiet NaN. EV:MEASURED evidence/gba_b2_base-O0.txt:208 EV:MEASURED evidence/gba_b2_q5-O0.txt:210 EV:MEASURED evidence/gba_b2_base-O0.txt:202
- Finite two-semicircle ring stays 3.1415926535897931. Finite square with empty bulges stays 4. EV:MEASURED evidence/gba_b2_q5-O0.txt:165 EV:MEASURED evidence/gba_b2_q5-O0.txt:207 EV:REFERENCE evidence/gba_b2_oracle.ref.txt:60

### Q4. New test requirements

- TEST_CASE(BulgeRingSignedArea_InvalidInputsReturnNaN) EV:MEASURED evidence/gba_b2_red.result.txt:10

### Q5. Edit specification

#### OP: REPLACE
- **FILE:** `nscad/include/nscad/geometry.hpp`
- **LINES:** `585-589`
- **REPLACEMENT:**
```cpp
    /// The signed area of the closed ring pts with its bulges, positive when
    /// counter-clockwise. bulges is empty or has one value per point; a
    /// missing value reads as 0. Every vertex is scanned first: any NaN or
    /// Inf coordinate returns quiet NaN, including a span shorter than 2.
    /// Every bulge in the full span is scanned: any NaN or Inf bulge
    /// returns quiet NaN, including entries past the vertex count. A finite
    /// span shorter than 2 returns 0. An overflowing chord, Arc overflow,
    /// or a non-finite accumulated area returns quiet NaN.
    [[nodiscard]] static double bulge_ring_signed_area(std::span<const Point2D> pts,
                                                       std::span<const double> bulges) noexcept;
```

#### OP: REPLACE
- **FILE:** `nscad/src/geometry/Geometry.cpp`
- **LINES:** `615-626`
- **REPLACEMENT:**
```cpp
double Geometry::bulge_ring_signed_area(std::span<const Point2D> pts,
                                        std::span<const double> bulges) noexcept {
    // Scan every vertex and the full bulges span before the n < 2 return.
    for (const Point2D& p : pts) {
        if (!finite_pt(p)) {
            return std::numeric_limits<double>::quiet_NaN();
        }
    }
    for (const double b : bulges) {
        if (!std::isfinite(b)) {
            return std::numeric_limits<double>::quiet_NaN();
        }
    }
    const std::size_t n = pts.size();
    if (n < 2) {
        return 0.0;
    }
    double area = signed_area(pts);
    if (!std::isfinite(area)) {
        return std::numeric_limits<double>::quiet_NaN();
    }
    for (std::size_t i = 0; i < n && i < bulges.size(); ++i) {
        const double seg = bulge_segment_area(pts[i], pts[(i + 1) % n], bulges[i]);
        if (!std::isfinite(seg)) {
            return std::numeric_limits<double>::quiet_NaN();
        }
        area += seg;
        if (!std::isfinite(area)) {
            return std::numeric_limits<double>::quiet_NaN();
        }
    }
    return area;
}
```

## 6. ACT-GEOMETRY-065 - DEFECT (`nscad/src/geometry/Geometry.cpp:615-626`)

### Q2. Breakage and contract risk

- Undocumented contract: CHANGE for Item 12 (a one-point NaN span returns ring area 0 while signed_area returns NaN). EV:SOURCE nscad/include/nscad/geometry.hpp:585-589 EV:SOURCE nscad/include/nscad/geometry.hpp:527-530
- Base one-point NaN `x` span returns ring 0 while `signed_area` returns nan. Base one-point NaN `y` and one-point `+Inf` `x` also return ring 0. After the fix each of those spans returns quiet NaN. EV:MEASURED evidence/gba_b2_base-O0.txt:220-221 EV:MEASURED evidence/gba_b2_q5-O0.txt:222-223 EV:MEASURED evidence/gba_b2_base-O0.txt:223-224 EV:MEASURED evidence/gba_b2_q5-O0.txt:225-226 EV:MEASURED evidence/gba_b2_base-O0.txt:226-227 EV:MEASURED evidence/gba_b2_q5-O0.txt:228-229 EV:SOURCE LES-GEOMETRY-018 EV:SOURCE Tree-2.1
- Finite one-point span stays 0. Finite empty span stays 0. Two-point NaN vertex already returns nan on the base ring and stays nan after the fix. EV:MEASURED evidence/gba_b2_q5-O0.txt:219 EV:MEASURED evidence/gba_b2_q5-O0.txt:231 EV:MEASURED evidence/gba_b2_base-O0.txt:232 EV:MEASURED evidence/gba_b2_q5-O0.txt:234

### Q4. New test requirements

- TEST_CASE(BulgeRingSignedArea_InvalidInputsReturnNaN) EV:MEASURED evidence/gba_b2_red.result.txt:10

### Q5. Edit specification

- **NO-OP:** The `bulge_ring_signed_area` body and header rewrite are specified under ACT-GEOMETRY-064.

## 7. ACT-GEOMETRY-066 - DEFECT (`nscad/src/geometry/Geometry.cpp:615-626`)

### Q2. Breakage and contract risk

- Undocumented contract: CHANGE for Item 13 (bulge_ring_signed_area ignores an excess NaN or Inf bulge past the vertex count). EV:SOURCE nscad/include/nscad/geometry.hpp:585-589
- Base two-point ring with an excess NaN, `+Inf` or `-Inf` bulge stays 3.1415926535897931. After the fix each of those rings returns quiet NaN. EV:MEASURED evidence/gba_b2_base-O0.txt:190 EV:MEASURED evidence/gba_b2_q5-O0.txt:192 EV:MEASURED evidence/gba_b2_base-O0.txt:193 EV:MEASURED evidence/gba_b2_q5-O0.txt:195 EV:MEASURED evidence/gba_b2_base-O0.txt:196 EV:MEASURED evidence/gba_b2_q5-O0.txt:198 EV:SOURCE LES-GEOMETRY-017 EV:SOURCE Tree-2.1
- Base square semicircle ring with an excess NaN stays 5.5707963267948966. After the fix that ring returns quiet NaN. EV:MEASURED evidence/gba_b2_base-O0.txt:214 EV:MEASURED evidence/gba_b2_q5-O0.txt:216
- A finite excess bulge 0.5 on the two-semicircle ring stays 3.1415926535897931 after the full-span finiteness scan. EV:MEASURED evidence/gba_b2_q5-O0.txt:201

### Q4. New test requirements

- TEST_CASE(BulgeRingSignedArea_InvalidInputsReturnNaN) EV:MEASURED evidence/gba_b2_red.result.txt:10

### Q5. Edit specification

- **NO-OP:** The `bulge_ring_signed_area` body and header rewrite are specified under ACT-GEOMETRY-064.

## 8. ACT-GEOMETRY-067 - DEFECT (`nscad/src/geometry/Geometry.cpp:615-626`)

### Q2. Breakage and contract risk

- Undocumented contract: CHANGE for Item 14 (a two-point ring with a DBL_MAX vertex returns 0). EV:SOURCE nscad/include/nscad/geometry.hpp:585-589
- Base two-point ring with bulges `(1,1)` and a DBL_MAX second vertex returns 0. After the fix that ring returns quiet NaN. EV:MEASURED evidence/gba_b2_base-O0.txt:235 EV:MEASURED evidence/gba_b2_q5-O0.txt:237 EV:SOURCE LES-GEOMETRY-008 EV:SOURCE Tree-2.2
- The same cell at MAX_COORDINATE stays 7853981633974483. The envelope two-point ring `(-1e8,0)`-`(1e8,0)` stays 31415926535897932. EV:MEASURED evidence/gba_b2_q5-O0.txt:240 EV:MEASURED evidence/gba_b2_q5-O0.txt:243

### Q4. New test requirements

- TEST_CASE(BulgeRingSignedArea_InvalidInputsReturnNaN) EV:MEASURED evidence/gba_b2_red.result.txt:10

### Q5. Edit specification

- **NO-OP:** The `bulge_ring_signed_area` body and header rewrite are specified under ACT-GEOMETRY-064.

## 9. ACT-GEOMETRY-075 - DEFECT (`nscad/src/geometry/Geometry.cpp:615-626`)

### Q2. Breakage and contract risk

- Undocumented contract: CHANGE for Item 20 (a two-point ring absorbs a DBL_MAX bulge as a zero segment). EV:SOURCE nscad/include/nscad/geometry.hpp:585-589
- Base two-point ring `(0,0)`-`(2,0)` with bulges `(DBL_MAX, 1)` returns 1.5707963267948966. After the fix that ring returns quiet NaN. EV:MEASURED evidence/gba_b2_base-O0.txt:184 EV:MEASURED evidence/gba_b2_q5-O0.txt:186 EV:SOURCE LES-GEOMETRY-008 EV:SOURCE Tree-2.2
- The same ring with a MAX_COORDINATE first bulge stays 7853981633974485. EV:MEASURED evidence/gba_b2_q5-O0.txt:189

### Q4. New test requirements

- TEST_CASE(BulgeRingSignedArea_InvalidInputsReturnNaN) EV:MEASURED evidence/gba_b2_red.result.txt:10

### Q5. Edit specification

- **NO-OP:** The `bulge_ring_signed_area` body and header rewrite are specified under ACT-GEOMETRY-064.

## Proposed Backlog Additions

Next free proposed ACT ID: `PROPOSED:ACT-GEOMETRY-076`.

| ID | Target | Summary |
|---|---|---|
| (none) | (none) | No new backlog row is proposed. |

## Plan History

`actions/plan-ga-bulge-arc-2-history/` is an unchanged copy of the Phase 3 plan folder (plan versions, reviews, evidence); each review binds its plan by PLAN-SHA256.

- [plan-v1.md](plan-ga-bulge-arc-2-history/plan-v1.md) sha256 `48cac65fa66a1fb4ccd26516ac6f9eb3cf8bb728b2f5ad959b5b3442d2987cb7`, review [plan-review-v1.md](plan-ga-bulge-arc-2-history/plan-review-v1.md) (`PASS`)
- evidence: `plan-ga-bulge-arc-2-history/evidence/` (24 file(s))
- prep: [plan-prep.md](plan-ga-bulge-arc-2-history/plan-prep.md)
- q5-scan: [plan-prep-q5-v1.md](plan-ga-bulge-arc-2-history/plan-prep-q5-v1.md)
- verdicts: `plan-ga-bulge-arc-2-history/verdicts-v1.json` (1 file(s))
- dry-run: `plan-ga-bulge-arc-2-history/dryrun/` (5 file(s))
