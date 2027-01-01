# Fix Plan - ga-bulge-arc batch 1 (ACT-GEOMETRY-060, ACT-GEOMETRY-061, ACT-GEOMETRY-073, ACT-GEOMETRY-074)

- **Plan Format:** `plan-v2-schema`
- **Plan Status:** `COMPLETED (e633e43)` (applied to local twin `NSCAD_WIKI/nscad/` by owner push, verified via `ctest` 10/10 + `kernel_tests` 1770/1770 + `build_index.py` + `lint_wiki.py --strict`)
- **Unit:** `ga-bulge-arc` (`wiki/sources/mod-geometry.md`)
- **Batch:** `1`
- **Base commit:** `5fbfe27`
- **Source Archives:** [verdict.md](../audits/ga-bulge-arc/5fbfe27/verdict.md), [verify.md](../audits/ga-bulge-arc/5fbfe27/verify.md)
- **Backlog:** [backlog.md](../actions/backlog.md)
- **Module Card:** [mod-geometry.md](../wiki/sources/mod-geometry.md)
- **Commands:** `python3 scripts/run_probe.py --driver /tmp/nscad-scratch/ga-bulge-arc-1-pln/gba_b1_q5v3.cpp --evidence-dir plan-ga-bulge-arc-1-history/evidence --name gba_b1_q5basev3`; `python3 scripts/run_probe.py --driver /tmp/nscad-scratch/ga-bulge-arc-1-pln/gba_b1_q5v3.cpp --plan plan-ga-bulge-arc-1.md --evidence-dir plan-ga-bulge-arc-1-history/evidence --name gba_b1_q5v3`; `python3 scripts/run_red_test.py --overlay nscad/tests/geometry/bulge_arc_math.cpp=/tmp/nscad-scratch/ga-bulge-arc-1-pln/bulge_arc_math_overlay.cpp --overlay nscad/tests/geometry/bulge.cpp=/tmp/nscad-scratch/ga-bulge-arc-1-pln/bulge_overlay.cpp --evidence-dir plan-ga-bulge-arc-1-history/evidence --test BulgeMidpointLength_InvalidInputsReturnNaN --name gba_b1_redv3`. `-O0` and `-O2` probe bodies are IDENTICAL (`evidence/gba_b1_q5basev3.compare.txt`, `evidence/gba_b1_q5v3.compare.txt`). Unchanged prior-revision measurements remain in `evidence/gba_b1_q5v2-O0.txt`, `evidence/gba_b1_q5basev2-O0.txt`, `evidence/gba_b1_oraclev2.ref.txt`, `evidence/gba_b1_q5base-O0.txt` and `evidence/gba_b1_red.result.txt`.

## Files Permitted to Edit in Phase 4

- `nscad/src/geometry/Geometry.cpp`
- `nscad/include/nscad/geometry.hpp`
- `nscad/tests/geometry/bulge.cpp`
- `nscad/tests/geometry/bulge_arc_math.cpp`

## 1. Scope

| ID | Kind | Target | Included? | Edit |
|---|---|---|---|---|
| `ACT-GEOMETRY-060` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:548-554` | Yes | Return quiet NaN from `bulge_midpoint` on NaN, Inf, overflowing chord, Arc overflow, or a finite Straight or short-chord Degenerate segment whose `(p1 + p2) * 0.5` overflows; keep the finite chord midpoint on every other finite Straight and short-chord Degenerate segment. |
| `ACT-GEOMETRY-061` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:556-562` | Yes | Return quiet NaN from `bulge_segment_length` on NaN, Inf, overflowing chord, and Arc overflow (`nscad/src/geometry/Geometry.cpp:556-562`); keep the finite chord length on Straight and short-chord Degenerate, including a finite Straight or short-chord Degenerate segment whose `(p1 + p2) * 0.5` overflows. |
| `ACT-GEOMETRY-073` | `TEST_GAP` | `nscad/tests/geometry/bulge_arc_math.cpp:309-324` | Yes | Rewrite `BulgeArc_NoArcCases` and add `BulgeMidpointLength_InvalidInputsReturnNaN`. |
| `ACT-GEOMETRY-074` | `TEST_GAP` | `nscad/tests/geometry/bulge.cpp:22-23` | Yes | Add `Bulge_IsArcBulgeMatchesKind`. |
| `ACT-GEOMETRY-062` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:564-567` | No | `APPROVED (batch 2)` |
| `ACT-GEOMETRY-063` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:564-567` | No | `APPROVED (batch 2)` |
| `ACT-GEOMETRY-064` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:587-596` | No | `APPROVED (batch 2)` |
| `ACT-GEOMETRY-065` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:589-591` | No | `APPROVED (batch 2)` |
| `ACT-GEOMETRY-066` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:594-596` | No | `APPROVED (batch 2)` |
| `ACT-GEOMETRY-067` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:587-596` | No | `APPROVED (batch 2)` |
| `ACT-GEOMETRY-075` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:587-596` | No | `APPROVED (batch 2)` |

### Later Batches (APPROVED, not deferred)

- `ACT-GEOMETRY-062`: `APPROVED (batch 2)`
- `ACT-GEOMETRY-063`: `APPROVED (batch 2)`
- `ACT-GEOMETRY-064`: `APPROVED (batch 2)`
- `ACT-GEOMETRY-065`: `APPROVED (batch 2)`
- `ACT-GEOMETRY-066`: `APPROVED (batch 2)`
- `ACT-GEOMETRY-067`: `APPROVED (batch 2)`
- `ACT-GEOMETRY-075`: `APPROVED (batch 2)`

### Existing OPEN Rows in This Unit

- `ACT-GEOMETRY-068` (`DEFECT`) `nscad/src/edit/Grip.cpp:47-48` (`OPEN`)
- `ACT-GEOMETRY-069` (`DEFECT`) `nscad/src/snap/SnapEngine.cpp:295-296` (`OPEN`)
- `ACT-GEOMETRY-071` (`DEFECT`) `nscad/src/geometry/Entity.cpp:36-42` (`OPEN`)

### Policy Constants Summary

- The prep policy-constants list is empty: this batch names no `tolerance_refs_count`.

## 2. Batch Callers and Existing Tests

### Q1. Impact map

- Changed functions: `bulge_midpoint` (`nscad/src/geometry/Geometry.cpp:548-554`) and `bulge_segment_length` (`nscad/src/geometry/Geometry.cpp:556-562`). `bulge_segment_length` has 0 production callers. EV:SOURCE nscad/src/geometry/Geometry.cpp:548-554 EV:SOURCE nscad/src/geometry/Geometry.cpp:556-562
- `nscad/include/nscad/geometry.hpp`: declarations stay; comments on lines 569-573 are rewritten to the quiet-NaN invalid-input contract, including a finite Straight or short-chord Degenerate segment whose `(p1 + p2) * 0.5` overflows. EV:SOURCE nscad/include/nscad/geometry.hpp:569-573
- `nscad/src/edit/Grip.cpp` and `nscad/src/snap/SnapEngine.cpp` are the production caller files. EV:SOURCE nscad/src/edit/Grip.cpp:48 EV:SOURCE nscad/src/edit/Grip.cpp:350 EV:SOURCE nscad/src/snap/SnapEngine.cpp:296
- `grip_points` (`nscad/src/edit/Grip.cpp:18`): call site `nscad/src/edit/Grip.cpp:48` publishes the midpoint grip. On an in-memory NaN-bulge polyline the base grip is finite `(1, 0)`; after the fix that grip is quiet NaN and is not dropped. Stored polylines cannot carry a NaN bulge (`add_polyline` rejects, `err=1`). Finite semicircle grips stay `(1, -1)`. The remaining in-memory publish is OPEN `ACT-GEOMETRY-068`. EV:SOURCE nscad/src/edit/Grip.cpp:48 EV:MEASURED evidence/gba_b1_q5base-O0.txt:87-92 EV:MEASURED evidence/gba_b1_q5v2-O0.txt:89-94 EV:MEASURED evidence/gba_b1_q5v2-O0.txt:107
- `stretch_grip` (`nscad/src/edit/Grip.cpp:281`): call site `nscad/src/edit/Grip.cpp:350` requires a stored polyline. A stored semicircle midpoint grip stays `(1, -1)` and a same-position stretch leaves points `(0, 0)` and `(2, 0)`. A NaN bulge cannot be stored, so the invalid path is unreachable from this caller. EV:SOURCE nscad/src/edit/Grip.cpp:350 EV:MEASURED evidence/gba_b1_q5base-O0.txt:99-104 EV:MEASURED evidence/gba_b1_q5v2-O0.txt:101-106 EV:MEASURED evidence/gba_b1_q5v2-O0.txt:107
- `snap` (`nscad/src/snap/SnapEngine.cpp:225`): call site `nscad/src/snap/SnapEngine.cpp:296` feeds `test_candidate_point`. On an in-memory NaN-bulge polyline the base snap is finite `(1, 0)`; after the fix `snapped=1` to a quiet-NaN point and the candidate is not dropped. Stored polylines cannot carry a NaN bulge. Finite semicircle snap stays `(1, -1)`. The remaining in-memory snap is OPEN `ACT-GEOMETRY-069`. EV:SOURCE nscad/src/snap/SnapEngine.cpp:296 EV:SOURCE nscad/src/snap/SnapEngine.cpp:35-43 EV:MEASURED evidence/gba_b1_q5base-O0.txt:93-98 EV:MEASURED evidence/gba_b1_q5v2-O0.txt:95-100

### Q3. Existing tests

- `nscad/tests/geometry/bulge.cpp`: rewritten only by appending `Bulge_IsArcBulgeMatchesKind`. Finite Straight length `2` and midpoint `(1, 0)` stay. EV:MEASURED evidence/gba_b1_q5v2-O0.txt:43-44 EV:MEASURED evidence/gba_b1_q5v2-O0.txt:49-50
- `nscad/tests/geometry/bulge_arc_math.cpp`: `BulgeArc_NoArcCases` is rewritten. Finite `1e-13` chord midpoint `(1, 2)` and semicircle midpoint `(1, -1)` stay. EV:MEASURED evidence/gba_b1_q5v2-O0.txt:46 EV:MEASURED evidence/gba_b1_q5v2-O0.txt:73 EV:REFERENCE evidence/gba_b1_oraclev2.ref.txt:16-17
- `nscad/tests/geometry/grip_points_stretch.cpp`: unaffected. The finite semicircle midpoint grip stays `(1, -1)`. EV:MEASURED evidence/gba_b1_q5v2-O0.txt:93-94
- `nscad/tests/test_math_migration_edit.cpp`: FrozenBits pins stay. The finite bulge-0.5 midpoint of the FrozenBits polyline stays `(41234577, 4567885)` and the length stays `23.182380450040306`. EV:MEASURED evidence/gba_b1_q5v2-O0.txt:87-88

## 3. ACT-GEOMETRY-060 - DEFECT (`nscad/src/geometry/Geometry.cpp:548-554`)

### Q2. Breakage and contract risk

- Undocumented contract: CHANGE for Item 7 (bulge_midpoint returns the finite chord midpoint on a NaN or Inf bulge). EV:SOURCE nscad/include/nscad/geometry.hpp:569-571
- Base `bulge_midpoint((0,0),(2,0), NaN)` returns `(1, 0)`. `+Inf` and `-Inf` return the same finite midpoint. After the fix all three return a quiet-NaN point. NaN and Inf have no oracle reference. EV:MEASURED evidence/gba_b1_q5base-O0.txt:14-20 EV:MEASURED evidence/gba_b1_q5v2-O0.txt:16-22 EV:SOURCE LES-INTERNAL-002 EV:SOURCE Tree-2.2
- Base NaN `p1.x` returns `(nan, 0)`, NaN `p1.y` returns `(1, nan)`, NaN `p2.x` returns `(nan, 0)`, NaN `p2.y` returns `(1, nan)`, `+Inf` `p1.x` returns `(inf, 0)`, and `-Inf` `p2.y` returns `(1, -inf)`. After the fix each of those inputs returns a quiet-NaN point. EV:MEASURED evidence/gba_b1_q5base-O0.txt:23-38 EV:MEASURED evidence/gba_b1_q5v2-O0.txt:25-40
- Base overflowing chord `(1e308,0)` to `(-1e308,0)` returns midpoint `(0, 0)`. Base bulge `1e300` and `DBL_MAX` on chord 2 return `(1, 0)` while `bulge_kind` is Arc and `bulge_arc` fails. Base `p2.x = DBL_MAX` returns midpoint `8.9884656743115785e+307`. After the fix each of those inputs returns a quiet-NaN point. EV:MEASURED evidence/gba_b1_q5base-O0.txt:55-65 EV:MEASURED evidence/gba_b1_q5v2-O0.txt:57-67
- Base finite Straight `(1.5e308, 0)` to `(1.5e308, 0)` bulge `0` is Straight and returns midpoint `(inf, 0)` because `(p1 + p2) * 0.5` overflows; the chord length stays `0`. Base finite short-chord Degenerate `(1.5e308, 0)` to `(1.5e308, 5e-7)` bulge `5` returns midpoint `(inf, 2.4999999999999999e-07)` and length `4.9999999999999998e-07`. After the fix both midpoints are quiet-NaN points; the Straight length stays `0` and the Degenerate length stays `4.9999999999999998e-07`. The `!finite_pt(mid)` branch stays. EV:MEASURED evidence/gba_b1_q5basev2-O0.txt:106-111 EV:MEASURED evidence/gba_b1_q5v2-O0.txt:108-113 EV:MEASURED evidence/gba_b1_q5basev3-O0.txt:13-16 EV:MEASURED evidence/gba_b1_q5v3-O0.txt:15-18 EV:SOURCE nscad/src/geometry/Geometry.cpp:548-554 EV:SOURCE Tree-3.1
- Finite Straight bulge `0` keeps midpoint `(1, 0)`. Finite `1e-13` on `(0,0)`-`(2,4)` keeps `(1, 2)`. Finite short-chord Degenerate `(0,0)`-`(1e-6,0)` bulge `3` keeps `(5e-7, 0)`. EV:MEASURED evidence/gba_b1_q5v2-O0.txt:43 EV:MEASURED evidence/gba_b1_q5v2-O0.txt:46 EV:MEASURED evidence/gba_b1_q5v2-O0.txt:52
- Finite semicircle midpoint stays `(1, -1)` (oracle abs 0). Envelope semicircle `(-1e8,0)`-`(1e8,0)` stays `(0, -1e8)` (oracle abs 0). EV:MEASURED evidence/gba_b1_q5v2-O0.txt:70 EV:MEASURED evidence/gba_b1_q5v2-O0.txt:73 EV:REFERENCE evidence/gba_b1_oraclev2.ref.txt:16-17 EV:REFERENCE evidence/gba_b1_oraclev2.ref.txt:38-39
- Non-finite check stays first, matching `bulge_kind`. EV:SOURCE nscad/src/geometry/Geometry.cpp:474-476 EV:SOURCE LES-INTERNAL-002

### Q4. New test requirements

- REWRITE-TEST: BulgeArc_NoArcCases EV:MEASURED evidence/gba_b1_red.result.txt:10
- TEST_CASE(BulgeMidpointLength_InvalidInputsReturnNaN) EV:MEASURED evidence/gba_b1_redv3.result.txt:10

### Q5. Edit specification

#### OP: REPLACE
- **FILE:** `nscad/include/nscad/geometry.hpp`
- **LINES:** `569-571`
- **REPLACEMENT:**
```cpp
    /// The point halfway along the segment: the arc midpoint, or the chord
    /// midpoint when the finite segment is Straight or short-chord Degenerate
    /// and (p1 + p2) * 0.5 stays finite. A non-finite point or bulge, an
    /// overflowing chord, an Arc whose formula overflows, or a finite Straight
    /// or short-chord Degenerate segment whose (p1 + p2) * 0.5 overflows
    /// returns a quiet NaN point.
    [[nodiscard]] static Point2D bulge_midpoint(const Point2D& p1, const Point2D& p2, double bulge) noexcept;
```

#### OP: REPLACE
- **FILE:** `nscad/src/geometry/Geometry.cpp`
- **LINES:** `548-554`
- **REPLACEMENT:**
```cpp
Point2D Geometry::bulge_midpoint(const Point2D& p1, const Point2D& p2, double bulge) noexcept {
    // Non-finite input stays first: a NaN or Inf coordinate or bulge is not a chord.
    if (!finite_pt(p1) || !finite_pt(p2) || !std::isfinite(bulge)) {
        const double nan = std::numeric_limits<double>::quiet_NaN();
        return {nan, nan};
    }
    BulgeArc arc;
    if (bulge_arc(p1, p2, bulge, arc)) {
        return arc.midpoint;
    }
    const double chord = (p2 - p1).length();
    // Overflowing chord, or an Arc whose formula overflowed: quiet NaN.
    // Finite Straight and finite short-chord Degenerate keep the chord midpoint
    // unless (p1 + p2) * 0.5 itself overflows.
    if (!std::isfinite(chord) || bulge_kind(p1, p2, bulge) == BulgeKind::Arc) {
        const double nan = std::numeric_limits<double>::quiet_NaN();
        return {nan, nan};
    }
    const Point2D mid = (p1 + p2) * 0.5;
    if (!finite_pt(mid)) {
        const double nan = std::numeric_limits<double>::quiet_NaN();
        return {nan, nan};
    }
    return mid;
}
```

## 4. ACT-GEOMETRY-061 - DEFECT (`nscad/src/geometry/Geometry.cpp:556-562`)

### Q2. Breakage and contract risk

- Undocumented contract: CHANGE for Item 8 (bulge_segment_length returns the finite chord length on a NaN or Inf bulge). EV:SOURCE nscad/include/nscad/geometry.hpp:572-573
- Base `bulge_segment_length((0,0),(2,0), NaN)` returns `2`. `+Inf` and `-Inf` also return `2`. After the fix all three return quiet NaN. NaN and Inf have no oracle reference. EV:MEASURED evidence/gba_b1_q5base-O0.txt:15-21 EV:MEASURED evidence/gba_b1_q5v2-O0.txt:17-23 EV:SOURCE LES-INTERNAL-002 EV:SOURCE Tree-2.2
- Base NaN point coordinates already return NaN length. Base `+Inf` `p1.x` and `-Inf` `p2.y` return Inf length. After the fix those Inf inputs return quiet NaN. EV:MEASURED evidence/gba_b1_q5base-O0.txt:24-39 EV:MEASURED evidence/gba_b1_q5v2-O0.txt:26-41
- Base overflowing chord length is `Inf`. Base bulge `1e300` and `DBL_MAX` return length `2`. Base `p2.x = DBL_MAX` returns Inf. After the fix each of those inputs returns quiet NaN. EV:MEASURED evidence/gba_b1_q5base-O0.txt:57-66 EV:MEASURED evidence/gba_b1_q5v2-O0.txt:59-68
- Finite Straight length stays `2` (oracle abs 0). Finite short-chord Degenerate length stays `9.9999999999999995e-07` (oracle abs 0). Finite `1e-13` diagonal chord length stays `4.4721359549995796` (oracle abs 2.17285e-16, ulp 0). EV:MEASURED evidence/gba_b1_q5v2-O0.txt:44 EV:MEASURED evidence/gba_b1_q5v2-O0.txt:47 EV:MEASURED evidence/gba_b1_q5v2-O0.txt:53 EV:REFERENCE evidence/gba_b1_oraclev2.ref.txt:63 EV:REFERENCE evidence/gba_b1_oraclev2.ref.txt:66 EV:REFERENCE evidence/gba_b1_oraclev2.ref.txt:69
- Finite semicircle length stays `3.1415926535897931` (oracle abs 1.22465e-16, ulp 0). Envelope semicircle length stays `314159265.35897928` (oracle abs 3.90829e-8, ulp 1). EV:MEASURED evidence/gba_b1_q5v2-O0.txt:71 EV:MEASURED evidence/gba_b1_q5v2-O0.txt:74 EV:REFERENCE evidence/gba_b1_oraclev2.ref.txt:46 EV:REFERENCE evidence/gba_b1_oraclev2.ref.txt:60

### Q4. New test requirements

- REWRITE-TEST: BulgeArc_NoArcCases EV:MEASURED evidence/gba_b1_red.result.txt:10
- TEST_CASE(BulgeMidpointLength_InvalidInputsReturnNaN) EV:MEASURED evidence/gba_b1_redv3.result.txt:10

### Q5. Edit specification

#### OP: REPLACE
- **FILE:** `nscad/include/nscad/geometry.hpp`
- **LINES:** `572-573`
- **REPLACEMENT:**
```cpp
    /// The length along the segment: the arc length, or the chord length when
    /// the finite segment is Straight or short-chord Degenerate. A non-finite
    /// point or bulge, an overflowing chord, or an Arc whose formula overflows
    /// returns quiet NaN.
    [[nodiscard]] static double bulge_segment_length(const Point2D& p1, const Point2D& p2, double bulge) noexcept;
```

#### OP: REPLACE
- **FILE:** `nscad/src/geometry/Geometry.cpp`
- **LINES:** `556-562`
- **REPLACEMENT:**
```cpp
double Geometry::bulge_segment_length(const Point2D& p1, const Point2D& p2, double bulge) noexcept {
    // Non-finite input stays first: a NaN or Inf coordinate or bulge is not a chord.
    if (!finite_pt(p1) || !finite_pt(p2) || !std::isfinite(bulge)) {
        return std::numeric_limits<double>::quiet_NaN();
    }
    BulgeArc arc;
    if (bulge_arc(p1, p2, bulge, arc)) {
        return arc.radius * std::abs(arc.sweep);
    }
    const double chord = (p2 - p1).length();
    // Overflowing chord, or an Arc whose formula overflowed: quiet NaN.
    // Finite Straight and finite short-chord Degenerate keep the chord length.
    if (!std::isfinite(chord) || bulge_kind(p1, p2, bulge) == BulgeKind::Arc) {
        return std::numeric_limits<double>::quiet_NaN();
    }
    return chord;
}
```

## 5. ACT-GEOMETRY-073 - TEST_GAP (`nscad/tests/geometry/bulge_arc_math.cpp:309-324`)

### Q2. Breakage and contract risk

- `BulgeArc_NoArcCases` currently comments that a non-finite value makes the midpoint the chord midpoint, and it does not assert that path. EV:SOURCE nscad/tests/geometry/bulge_arc_math.cpp:309-324
- The rewritten case keeps the finite `1e-13` chord midpoint `(1, 2)` and adds NaN-bulge quiet-NaN asserts that fail on the base commit. Base NaN midpoint is `(1, 0)` and base NaN length is `2`. EV:MEASURED evidence/gba_b1_q5base-O0.txt:14-15 EV:MEASURED evidence/gba_b1_q5base-O0.txt:44 EV:MEASURED evidence/gba_b1_q5v2-O0.txt:16-17 EV:MEASURED evidence/gba_b1_q5v2-O0.txt:46
- LES-POLICY-011 requires the pinning comment and the missing drives to change in the same step as the fix. EV:SOURCE LES-POLICY-011

### Q4. New test requirements

- REWRITE-TEST: BulgeArc_NoArcCases EV:MEASURED evidence/gba_b1_red.result.txt:10
- TEST_CASE(BulgeMidpointLength_InvalidInputsReturnNaN) EV:MEASURED evidence/gba_b1_redv3.result.txt:10

### Q5. Edit specification

#### OP: INSERT_AFTER
- **FILE:** `nscad/tests/geometry/bulge_arc_math.cpp`
- **ANCHOR:**
```cpp
#include <initializer_list>
```
- **CONTENT:**
```cpp
#include <limits>
```

#### OP: REPLACE
- **FILE:** `nscad/tests/geometry/bulge_arc_math.cpp`
- **LINES:** `309-324`
- **REPLACEMENT:**
```cpp
// No arc: no bulge, a sagitta of at most 1e-6, or a zero chord. A finite
// Straight segment keeps the chord midpoint. A NaN bulge is not a finite
// chord fallback: the midpoint and the length are quiet NaN.
TEST_CASE(BulgeArc_NoArcCases) {
    BulgeArc arc;
    arc.radius = 7.0;
    ASSERT_FALSE(Geometry::bulge_arc({0.0, 0.0}, {2.0, 0.0}, 0.0, arc));
    ASSERT_FALSE(Geometry::bulge_arc({0.0, 0.0}, {2.0, 0.0}, 1e-13, arc));
    ASSERT_FALSE(Geometry::bulge_arc({1.0, 1.0}, {1.0, 1.0}, 1.0, arc));
    ASSERT_FALSE(Geometry::bulge_arc({0.0, 0.0}, {2.0, 0.0}, 1e300, arc));
    ASSERT_FALSE(Geometry::bulge_arc({0.0, 0.0}, {2.0, 0.0}, std::nan(""), arc));
    ASSERT_NEAR(arc.radius, 7.0, 0.0);
    ASSERT_TRUE(near_pt(Geometry::bulge_midpoint({0.0, 0.0}, {2.0, 4.0}, 1e-13), {1.0, 2.0}, 0.0));
    ASSERT_NEAR(Geometry::bulge_segment_area({0.0, 0.0}, {2.0, 0.0}, 0.0), 0.0, 0.0);
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const Point2D nan_mid = Geometry::bulge_midpoint({0.0, 0.0}, {2.0, 0.0}, nan);
    ASSERT_TRUE(std::isnan(nan_mid.x) && std::isnan(nan_mid.y));
    ASSERT_TRUE(std::isnan(Geometry::bulge_segment_length({0.0, 0.0}, {2.0, 0.0}, nan)));
    return true;
}
```

#### OP: APPEND
- **FILE:** `nscad/tests/geometry/bulge_arc_math.cpp`
- **CONTENT:**
```cpp

// Invalid NaN, Inf, overflowing chord and Arc overflow return quiet NaN.
// Finite Straight and finite short-chord Degenerate keep the chord midpoint
// and the chord length, except when (p1 + p2) * 0.5 overflows.
TEST_CASE(BulgeMidpointLength_InvalidInputsReturnNaN) {
    const Point2D p1{0.0, 0.0};
    const Point2D p2{2.0, 0.0};
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double inf = std::numeric_limits<double>::infinity();
    const double ninf = -inf;
    const double dmax = std::numeric_limits<double>::max();

    const Point2D nan_mid = Geometry::bulge_midpoint(p1, p2, nan);
    ASSERT_TRUE(std::isnan(nan_mid.x) && std::isnan(nan_mid.y));
    ASSERT_TRUE(std::isnan(Geometry::bulge_segment_length(p1, p2, nan)));
    const Point2D pinf_mid = Geometry::bulge_midpoint(p1, p2, inf);
    ASSERT_TRUE(std::isnan(pinf_mid.x) && std::isnan(pinf_mid.y));
    ASSERT_TRUE(std::isnan(Geometry::bulge_segment_length(p1, p2, inf)));
    const Point2D ninf_mid = Geometry::bulge_midpoint(p1, p2, ninf);
    ASSERT_TRUE(std::isnan(ninf_mid.x) && std::isnan(ninf_mid.y));
    ASSERT_TRUE(std::isnan(Geometry::bulge_segment_length(p1, p2, ninf)));

    const Point2D nan_p1 = Geometry::bulge_midpoint(Point2D{nan, 0.0}, p2, 1.0);
    ASSERT_TRUE(std::isnan(nan_p1.x) && std::isnan(nan_p1.y));
    ASSERT_TRUE(std::isnan(Geometry::bulge_segment_length(Point2D{nan, 0.0}, p2, 1.0)));
    const Point2D inf_p1 = Geometry::bulge_midpoint(Point2D{inf, 0.0}, p2, 1.0);
    ASSERT_TRUE(std::isnan(inf_p1.x) && std::isnan(inf_p1.y));
    ASSERT_TRUE(std::isnan(Geometry::bulge_segment_length(Point2D{inf, 0.0}, p2, 1.0)));

    const Point2D west{1.0e308, 0.0};
    const Point2D east{-1.0e308, 0.0};
    const Point2D ovf_mid = Geometry::bulge_midpoint(west, east, 1.0);
    ASSERT_TRUE(std::isnan(ovf_mid.x) && std::isnan(ovf_mid.y));
    ASSERT_TRUE(std::isnan(Geometry::bulge_segment_length(west, east, 1.0)));

    const Point2D arc_ovf = Geometry::bulge_midpoint(p1, p2, 1e300);
    ASSERT_TRUE(std::isnan(arc_ovf.x) && std::isnan(arc_ovf.y));
    ASSERT_TRUE(std::isnan(Geometry::bulge_segment_length(p1, p2, 1e300)));
    const Point2D dmax_mid = Geometry::bulge_midpoint(p1, p2, dmax);
    ASSERT_TRUE(std::isnan(dmax_mid.x) && std::isnan(dmax_mid.y));
    ASSERT_TRUE(std::isnan(Geometry::bulge_segment_length(p1, p2, dmax)));
    const Point2D dmax_pt = Geometry::bulge_midpoint(p1, Point2D{dmax, 0.0}, 1.0);
    ASSERT_TRUE(std::isnan(dmax_pt.x) && std::isnan(dmax_pt.y));
    ASSERT_TRUE(std::isnan(Geometry::bulge_segment_length(p1, Point2D{dmax, 0.0}, 1.0)));

    ASSERT_TRUE(near_pt(Geometry::bulge_midpoint(p1, p2, 0.0), {1.0, 0.0}, 0.0));
    ASSERT_NEAR(Geometry::bulge_segment_length(p1, p2, 0.0), 2.0, 0.0);
    ASSERT_TRUE(Geometry::bulge_kind(Point2D{0.0, 0.0}, Point2D{1e-6, 0.0}, 3.0) == BulgeKind::Degenerate);
    ASSERT_TRUE(near_pt(Geometry::bulge_midpoint({0.0, 0.0}, {1e-6, 0.0}, 3.0), {5e-7, 0.0}, 0.0));
    ASSERT_NEAR(Geometry::bulge_segment_length({0.0, 0.0}, {1e-6, 0.0}, 3.0), 1e-6, 0.0);

    ASSERT_TRUE(near_pt(Geometry::bulge_midpoint(p1, p2, 1.0), {1.0, -1.0}, 0.0));
    ASSERT_NEAR(Geometry::bulge_segment_length(p1, p2, 1.0), PI, 1e-15);
    ASSERT_TRUE(near_pt(Geometry::bulge_midpoint({-1e8, 0.0}, {1e8, 0.0}, 1.0), {0.0, -1e8}, 0.0));
    ASSERT_NEAR(Geometry::bulge_segment_length({-1e8, 0.0}, {1e8, 0.0}, 1.0), PI * 1e8, 1e-6);

    const Point2D sum_a{1.5e308, 0.0};
    const Point2D sum_b{1.5e308, 0.0};
    ASSERT_TRUE(Geometry::bulge_kind(sum_a, sum_b, 0.0) == BulgeKind::Straight);
    const Point2D sum_mid = Geometry::bulge_midpoint(sum_a, sum_b, 0.0);
    ASSERT_TRUE(std::isnan(sum_mid.x) && std::isnan(sum_mid.y));
    ASSERT_NEAR(Geometry::bulge_segment_length(sum_a, sum_b, 0.0), 0.0, 0.0);

    const Point2D deg_sum_a{1.5e308, 0.0};
    const Point2D deg_sum_b{1.5e308, 5e-7};
    ASSERT_TRUE(Geometry::bulge_kind(deg_sum_a, deg_sum_b, 5.0) == BulgeKind::Degenerate);
    const Point2D deg_sum_mid = Geometry::bulge_midpoint(deg_sum_a, deg_sum_b, 5.0);
    ASSERT_TRUE(std::isnan(deg_sum_mid.x) && std::isnan(deg_sum_mid.y));
    ASSERT_NEAR(Geometry::bulge_segment_length(deg_sum_a, deg_sum_b, 5.0), 5e-7, 0.0);
    return true;
}
```

## 6. ACT-GEOMETRY-074 - TEST_GAP (`nscad/tests/geometry/bulge.cpp:22-23`)

### Q2. Breakage and contract risk

- `is_arc_bulge` has no call in `nscad/tests`. The boolean contract is `bulge_kind(...) == BulgeKind::Arc`. EV:SOURCE nscad/include/nscad/geometry.hpp:562-563 EV:SOURCE nscad/src/geometry/Geometry.cpp:491-492
- Base `is_arc_bulge` is `0` on a NaN bulge, matching `bulge_kind` Degenerate. After the fix that boolean stays `0`. EV:MEASURED evidence/gba_b1_q5base-O0.txt:13 EV:MEASURED evidence/gba_b1_q5v2-O0.txt:15
- The new test also asserts the post-fix NaN midpoint, so it is RED on the base commit. Base NaN midpoint is `(1, 0)`. EV:MEASURED evidence/gba_b1_q5base-O0.txt:14 EV:MEASURED evidence/gba_b1_red.result.txt:12

### Q4. New test requirements

- TEST_CASE(Bulge_IsArcBulgeMatchesKind) EV:MEASURED evidence/gba_b1_red.result.txt:12

### Q5. Edit specification

#### OP: APPEND
- **FILE:** `nscad/tests/geometry/bulge.cpp`
- **CONTENT:**
```cpp

// is_arc_bulge is true only when bulge_kind is Arc. A NaN bulge is not an
// arc, and the midpoint of that input is quiet NaN.
TEST_CASE(Bulge_IsArcBulgeMatchesKind) {
    const Point2D p1{0.0, 0.0};
    const Point2D p2{2.0, 0.0};
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double inf = std::numeric_limits<double>::infinity();

    ASSERT_FALSE(Geometry::is_arc_bulge(p1, p2, 0.0));
    ASSERT_TRUE(Geometry::bulge_kind(p1, p2, 0.0) == BulgeKind::Straight);
    ASSERT_FALSE(Geometry::is_arc_bulge(p1, p2, 1e-6));
    ASSERT_TRUE(Geometry::bulge_kind(p1, p2, 1e-6) == BulgeKind::Straight);
    ASSERT_TRUE(Geometry::is_arc_bulge(p1, p2, 1.0));
    ASSERT_TRUE(Geometry::bulge_kind(p1, p2, 1.0) == BulgeKind::Arc);
    ASSERT_TRUE(Geometry::is_arc_bulge(p1, p2, -1.0));
    ASSERT_TRUE(Geometry::is_arc_bulge(p1, p2, 2e-6));

    ASSERT_FALSE(Geometry::is_arc_bulge(Point2D{0.0, 0.0}, Point2D{1e-6, 0.0}, 3.0));
    ASSERT_TRUE(Geometry::bulge_kind(Point2D{0.0, 0.0}, Point2D{1e-6, 0.0}, 3.0) == BulgeKind::Degenerate);
    ASSERT_FALSE(Geometry::is_arc_bulge(Point2D{1.0e308, 0.0}, Point2D{-1.0e308, 0.0}, 1.0));
    ASSERT_TRUE(Geometry::bulge_kind(Point2D{1.0e308, 0.0}, Point2D{-1.0e308, 0.0}, 1.0) == BulgeKind::Degenerate);

    ASSERT_FALSE(Geometry::is_arc_bulge(p1, p2, nan));
    ASSERT_TRUE(Geometry::bulge_kind(p1, p2, nan) == BulgeKind::Degenerate);
    ASSERT_FALSE(Geometry::is_arc_bulge(p1, p2, inf));
    ASSERT_FALSE(Geometry::is_arc_bulge(p1, p2, -inf));
    ASSERT_FALSE(Geometry::is_arc_bulge(Point2D{nan, 0.0}, p2, 1.0));
    ASSERT_FALSE(Geometry::is_arc_bulge(p1, Point2D{2.0, inf}, 1.0));

    const Point2D nan_mid = Geometry::bulge_midpoint(p1, p2, nan);
    ASSERT_TRUE(std::isnan(nan_mid.x) && std::isnan(nan_mid.y));
    ASSERT_TRUE(std::isnan(Geometry::bulge_segment_length(p1, p2, nan)));
    return true;
}
```

## Proposed Backlog Additions

Next free proposed ACT ID: `PROPOSED:ACT-GEOMETRY-076`.

| ID | Target | Summary |
|---|---|---|
| (none) | | No new proposed row. OPEN `ACT-GEOMETRY-068` and `ACT-GEOMETRY-069` already cover the in-memory caller publish. |

## Additional Sweep Commands

ROUND1-SWEEP: `grep -En 'bulge_midpoint|bulge_segment_length' nscad/src nscad/include nscad/tests`

ROUND1-SWEEP: `grep -En 'is_arc_bulge' nscad/src nscad/include nscad/tests`

## Residue grep

Changed or removed from the prior revision: the Scope clause that treated length as sharing the midpoint invalid-input set; the Scope clause that kept every finite Straight and short-chord Degenerate length without naming the endpoint-sum overflow exception; the prior-revision plan file named by the Q5 probe command and by the residue commands; the prior-revision red-run citation of the invalid-inputs test; and the invalid-inputs test body that omitted the short-chord Degenerate endpoint-sum overflow drive. The first-round residue patterns stay listed so those superseded names remain absent.

```text
grep -En 'gba_b1_q[5]-' plan-ga-bulge-arc-1.md
0 stale hits

grep -En 'gba_b1_oracl[e]-2' plan-ga-bulge-arc-1.md
0 stale hits

grep -En 'plan-v[1]\.md' plan-ga-bulge-arc-1.md
0 stale hits

grep -En 'plan-v\[1\]\.md' plan-ga-bulge-arc-1.md
0 stale hits

grep -En 'plan-v[2]\.md' plan-ga-bulge-arc-1.md
0 stale hits

grep -En 'gba_b1_re[d]\.result\.txt:1[1]' plan-ga-bulge-arc-1.md
0 stale hits

grep -En 'gba_b1_redv[2]\.result\.txt' plan-ga-bulge-arc-1.md
0 stale hits

grep -En 'on the same invalid input[s]' plan-ga-bulge-arc-1.md
0 stale hits

grep -En 'keep the finite chord length on Straight and short-chord Degenerate[.]' plan-ga-bulge-arc-1.md
0 stale hits

grep -En 'midpoint when the finite segment is Straight or short-chord Degenerate[.]' plan-ga-bulge-arc-1.md
0 stale hits

grep -En 'keep the finite chord midpoint on Straight and short-chord Degenerate[.]' plan-ga-bulge-arc-1.md
0 stale hits

grep -En 'and the chord length[.]' plan-ga-bulge-arc-1.md
0 stale hits
```

## Phase 4 Verification

```text
mkdir -p /tmp/nscad-phase4-ga-bulge-arc
export TMPDIR=/tmp/nscad-phase4-ga-bulge-arc
cmake -S nscad -B /tmp/nscad-phase4-ga-bulge-arc/build -DCMAKE_BUILD_TYPE=Release
cmake --build /tmp/nscad-phase4-ga-bulge-arc/build
ctest --test-dir /tmp/nscad-phase4-ga-bulge-arc/build --output-on-failure
grep -En 'bulge_midpoint|bulge_segment_length' nscad/src nscad/include nscad/tests
```

## Plan History

`actions/plan-ga-bulge-arc-1-history/` is an unchanged copy of the Phase 3 plan folder (plan versions, reviews, evidence); each review binds its plan by PLAN-SHA256.

- [plan-v1.md](plan-ga-bulge-arc-1-history/plan-v1.md) sha256 `3abc8f52a5c7b493bbe9ad1dcc099a35d429f6c3aeda58c16ab5f98e48f6c889`, review [plan-review-v1.md](plan-ga-bulge-arc-1-history/plan-review-v1.md) (`REVISE`)
- [plan-v2.md](plan-ga-bulge-arc-1-history/plan-v2.md) sha256 `6913df46b3ac7c3990d399df2be5573864b7dc7ccb787681a8d3385255f4ac7b`, review [plan-review-v2.md](plan-ga-bulge-arc-1-history/plan-review-v2.md) (`REVISE`)
- [plan-v3.md](plan-ga-bulge-arc-1-history/plan-v3.md) sha256 `a5303d153c3ab6b3e38180ad8b5b85452fa3c8cc430ec7e0e47412eb526efcca`, review [plan-review-v3.md](plan-ga-bulge-arc-1-history/plan-review-v3.md) (`PASS`)
- evidence: `plan-ga-bulge-arc-1-history/evidence/` (90 file(s))
- prep: [plan-prep.md](plan-ga-bulge-arc-1-history/plan-prep.md)
- prep: [plan-prep-frozen.md](plan-ga-bulge-arc-1-history/plan-prep-frozen.md)
- q5-scan: [plan-prep-q5-v1.md](plan-ga-bulge-arc-1-history/plan-prep-q5-v1.md)
- q5-scan: [plan-prep-q5-v2.md](plan-ga-bulge-arc-1-history/plan-prep-q5-v2.md)
- q5-scan: [plan-prep-q5-v3.md](plan-ga-bulge-arc-1-history/plan-prep-q5-v3.md)
- verdicts: `plan-ga-bulge-arc-1-history/verdicts-v1.json`, `plan-ga-bulge-arc-1-history/verdicts-v2.json`, `plan-ga-bulge-arc-1-history/verdicts-v3.json` (3 file(s))
- review-fixes: `plan-ga-bulge-arc-1-history/review-fixes-v1.json`, `plan-ga-bulge-arc-1-history/review-fixes-v2.json` (2 file(s))
- dry-run: `plan-ga-bulge-arc-1-history/dryrun/` (15 file(s))
