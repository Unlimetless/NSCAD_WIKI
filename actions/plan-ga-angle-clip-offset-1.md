# Fix Plan - ga-angle-clip-offset batch 1 (ACT-GEOMETRY-044, ACT-GEOMETRY-045, ACT-GEOMETRY-046, ACT-GEOMETRY-047, ACT-GEOMETRY-051)

- **Plan Format:** `plan-v2-schema`
- **Plan Status:** `COMPLETED (be05970)` (applied to local twin `NSCAD_WIKI/nscad/` by owner push, verified via `ctest` 10/10 + `kernel_tests` 1764/1764 + `build_index.py` + `lint_wiki.py --strict`)
- **Unit:** `ga-angle-clip-offset` (`wiki/sources/mod-geometry.md`)
- **Batch:** `1`
- **Base commit:** `8fc33c5`
- **Source Archives:** [verdict.md](../audits/ga-angle-clip-offset/8fc33c5/verdict.md), [verify.md](../audits/ga-angle-clip-offset/8fc33c5/verify.md)
- **Backlog:** [backlog.md](../actions/backlog.md) rows `ACT-GEOMETRY-044` (`:144`) through `ACT-GEOMETRY-047` (`:147`) and `ACT-GEOMETRY-051` (`:151`)
- **Module Card:** [mod-geometry.md](../wiki/sources/mod-geometry.md)

Evidence commands against commit `8fc33c5`:

```text
python3 scripts/run_probe.py --driver /tmp/nscad-scratch/ga-angle-clip-offset-1-pln/gaco_b1_measure.cpp --evidence-dir plan-ga-angle-clip-offset-1-history/evidence --name gaco_b1_measure
python3 scripts/ref_oracle.py --spec /tmp/nscad-scratch/ga-angle-clip-offset-1-pln/gaco_b1_oracle.json --evidence-dir plan-ga-angle-clip-offset-1-history/evidence --name gaco_b1_oracle
python3 scripts/run_red_test.py --overlay nscad/tests/geometry/normalize_angle_range.cpp=/tmp/nscad-scratch/ga-angle-clip-offset-1-pln/normalize_angle_range_overlay.cpp --overlay nscad/tests/input_gate/geometry_non_finite.cpp=/tmp/nscad-scratch/ga-angle-clip-offset-1-pln/geometry_non_finite_overlay.cpp --evidence-dir plan-ga-angle-clip-offset-1-history/evidence --name gaco_b1_red2 --test NormalizeAngle_MinusTwoPi --test NormalizeAngle_Large1e7 --test ClipLine_NaNBoxRejected --test ClipLine_DblMaxSpanRejected --test ExtendSegment_OverflowNaN
```

`gaco_b1_measure` printed IDENTICAL output at `-O0` and `-O2`. Cited probe lines below are from `evidence/gaco_b1_measure-O0.txt`.

## Files Permitted to Edit in Phase 4

- `nscad/src/geometry/Geometry.cpp`
- `nscad/include/nscad/geometry.hpp`
- `nscad/tests/geometry/normalize_angle_range.cpp`
- `nscad/tests/input_gate/geometry_non_finite.cpp`

## 1. Scope

| ACT ID | Kind | Target | Included? | Edit |
|---|---|---|---|---|
| `ACT-GEOMETRY-044` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:261` | Yes | Replace `std::fmod` reduction with `reduce_pio2` / `reduce_pio2_large`, fold only `r >= TWO_PI` to `0.0`, document `[0, TWO_PI)` on `geometry.hpp:517-518`, rewrite `NormalizeAngle_MinusTwoPi`, add `NormalizeAngle_Large1e7`. |
| `ACT-GEOMETRY-045` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:274-276` | Yes | Reject a box with any non-finite corner before clipping; document that reject on `geometry.hpp:510`. |
| `ACT-GEOMETRY-046` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:309-317` | Yes | Return false when enter or exit is non-finite. |
| `ACT-GEOMETRY-047` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:320-328` | Yes | Return quiet NaN endpoints when the segment length is non-finite. |
| `ACT-GEOMETRY-051` | `DESIGN_DECISION` | `nscad/src/geometry/Geometry.cpp:324` | Yes | Keep `policy::is_zero(len)` returning `{p1, p2}` and document that rule on `geometry.hpp:512-513`. |
| `ACT-GEOMETRY-048` | `DEFECT` | batch 2 | No | `APPROVED (batch 2)` |
| `ACT-GEOMETRY-049` | `DEFECT` | batch 2 | No | `APPROVED (batch 2)` |
| `ACT-GEOMETRY-050` | `DEFECT` | batch 2 | No | `APPROVED (batch 2)` |
| `ACT-GEOMETRY-053` | `DEFECT` | batch 2 | No | `APPROVED (batch 2)` |
| `PROPOSED:ACT-GEOMETRY-054` | `DEFECT` | `nscad/src/geometry/Entity.cpp:261` | No | Divide by a computed length with no `std::isfinite` reject; future unit `entity-bounds`. |
| `PROPOSED:ACT-GEOMETRY-055` | `DEFECT` | `nscad/src/internal/loop_width.hpp:35` | No | Divide by a computed length with no `std::isfinite` reject; future unit `offset-rings`. |
| `PROPOSED:ACT-GEOMETRY-056` | `DEFECT` | `nscad/src/polygon/OffsetRingsCheck.cpp:87` | No | Divide by a computed length with no `std::isfinite` reject; future unit `offset-rings`. |
| `PROPOSED:ACT-GEOMETRY-057` | `DEFECT` | `nscad/src/polygon/PolygonOffset.cpp:254` | No | Divide by a computed length after only `len > GEOMETRIC_EPS`; future unit `polygon-offset`. |
| `PROPOSED:ACT-GEOMETRY-058` | `DEFECT` | `nscad/src/text/Leader.cpp:34` | No | Divide by a computed length with no `std::isfinite` reject; future unit `text-leader-mtext`. |

### Later Batches (APPROVED, not deferred)

- `ACT-GEOMETRY-048`: `APPROVED (batch 2)`
- `ACT-GEOMETRY-049`: `APPROVED (batch 2)`
- `ACT-GEOMETRY-050`: `APPROVED (batch 2)`
- `ACT-GEOMETRY-053`: `APPROVED (batch 2)`

### Existing OPEN Rows in This Unit

- (none)

### Policy Constants Summary

- `ANGLE_EPS` has 20 refs across src and include (10 test hits).
- `GEOMETRIC_EPS` has 158 refs across src and include (161 test hits).
- `MAX_COORDINATE` has 19 refs across src and include (40 test hits).

## 2. Batch Callers and Existing Tests

### Q1. Impact map

- Changed functions: `normalize_angle`, `clip_line_to_box`, `extend_segment`. `clip_line_to_box` and `extend_segment` have 0 production callers in the prep index. EV:SOURCE nscad/include/nscad/geometry.hpp:510-513
- `nscad/include/nscad/geometry.hpp`: declarations of the three changed functions; comments are updated and signatures stay. EV:SOURCE nscad/include/nscad/geometry.hpp:510-518
- `nscad/src/block/BlockMath.cpp`: calls `normalize_angle` on stored arc, text, and hatch angles. Degree samples 20, 30, 45, 110 and the sums 20+45 and 110+45 keep the same bits after the proposed reduction. EV:MEASURED evidence/gaco_b1_measure-O0.txt:30-37
- `nscad/src/database/DatabaseValidation.cpp`: normalizes stored arc start and end angles. In-range degree samples keep the same bits. EV:MEASURED evidence/gaco_b1_measure-O0.txt:30-35
- `nscad/src/edit/EditFillet.cpp`: `normalize_angle(a2 - a1)` at the sweep step. A raw `atan2` branch-cut difference equals `-TWO_PI` and the base function returns `-0`; the proposed function returns `2.4492935982947064e-16`. EV:MEASURED evidence/gaco_b1_measure-O0.txt:75 EV:REFERENCE evidence/gaco_b1_oracle.ref.txt:14
- `nscad/src/edit/EditFillet.cpp`: the phi gate and the earlier `intersect_lines` parallel reject keep every measured fillet difference away from `-TWO_PI`. Angle `2*ANGLE_EPS` does not intersect. Phi `1e-6` gives `a2-a1 = -3.1415916530720471`. Phi `PI-1e-6` gives `a2-a1 = -1.0000444490287919e-06`. The 90, 45, and 135 degree corners give `4.7123889803846888`, `3.9269908169872414`, and `-0.78539816339744828`. EV:MEASURED evidence/gaco_b1_measure-O0.txt:64-74 EV:SOURCE nscad/src/edit/EditFillet.cpp:73-74 EV:SOURCE nscad/src/geometry/Geometry.cpp:111-113
- `nscad/src/edit/EditTrim.cpp`: normalizes arc start, end, and pick angles. The in-range quarter-turn sample keeps the same bits. `normalize_angle(4*PI + PI/4)` changes from `0.78539816339744917` to `0.78539816339744872`. EV:MEASURED evidence/gaco_b1_measure-O0.txt:38-39
- `nscad/src/edit/Grip.cpp`: normalizes stored arc start and end angles before the span. Degree samples 30 and 137 keep the same bits. EV:MEASURED evidence/gaco_b1_measure-O0.txt:31-35
- `nscad/src/geometry/Entity.cpp`: normalizes arc and ellipse angles for bounds and containment. In-range degree samples keep the same bits. EV:MEASURED evidence/gaco_b1_measure-O0.txt:30-35
- `nscad/src/geometry/Geometry.cpp`: `bulge_to_arc`, `is_angle_on_arc`, and the three changed definitions live here. The semicircle bulge end angle stays `0`. EV:MEASURED evidence/gaco_b1_measure-O0.txt:40 EV:SOURCE nscad/src/geometry/Geometry.cpp:410-431
- `nscad/src/hatch/HatchEngine.cpp`: normalizes hatch line angles. Degree samples 30 and 45 keep the same bits. EV:MEASURED evidence/gaco_b1_measure-O0.txt:31-32
- `nscad/src/selection/Selection.cpp`: normalizes a hatch angle after rotation. Degree samples 30 and 45 keep the same bits. EV:MEASURED evidence/gaco_b1_measure-O0.txt:31-32
- `nscad/src/snap/SnapEngine.cpp`: normalizes arc start, end, and query angles. Degree samples 30 and 137 keep the same bits. EV:MEASURED evidence/gaco_b1_measure-O0.txt:31-35

### Q3. Existing tests

- `nscad/tests/geometry/block_transform_shapes.cpp`: unaffected. The directed-span path uses `normalize_angle` on stored ellipse angles; the measured degree samples keep the same bits. EV:MEASURED evidence/gaco_b1_measure-O0.txt:30-35
- `nscad/tests/geometry/geometry_primitives.cpp`: unaffected. `normalize_angle(2.5*PI)` moves from `1.5707963267948966` to `1.5707963267948963`, which stays inside the existing `1e-12` check against `0.5*PI`. Clip and extend finite cases stay on the measured finite path. EV:MEASURED evidence/gaco_b1_measure-O0.txt:23 EV:MEASURED evidence/gaco_b1_measure-O0.txt:54 EV:MEASURED evidence/gaco_b1_measure-O0.txt:61 EV:REFERENCE evidence/gaco_b1_oracle.ref.txt:35
- `nscad/tests/geometry/normalize_angle_range.cpp`: `NormalizeAngle_MinusTwoPi` is rewritten. `NormalizeAngle_TwoPi`, `NormalizeAngle_FourPi`, and `NormalizeAngle_TinyNegative` stay and still see `0`. EV:MEASURED evidence/gaco_b1_measure-O0.txt:13-16
- `nscad/tests/geometry/trim_span.cpp`: unaffected. `normalize_angle(PI/4)` keeps the same bits, and `normalize_angle(4*PI + PI/4)` stays within `1e-12` of `PI/4`. EV:MEASURED evidence/gaco_b1_measure-O0.txt:38-39
- `nscad/tests/input_gate/geometry_non_finite.cpp`: existing `ClipLine` stays. New clip and extend cases are appended. A NaN endpoint already returns false. EV:MEASURED evidence/gaco_b1_measure-O0.txt:56
- `nscad/tests/test_math_migration_annotation.cpp`: FrozenBits pins stay. Hatch 30/45 degree samples and the 20+45 / 110+45 explode sums keep the same bits. EV:MEASURED evidence/gaco_b1_measure-O0.txt:31-37
- `nscad/tests/test_math_migration_edit.cpp`: FrozenBits pins stay. Trim, fillet, grip, and snap samples at 30, 45, and 137 degrees keep the same bits. EV:MEASURED evidence/gaco_b1_measure-O0.txt:31-35
- `nscad/tests/test_math_migration_geometry.cpp`: FrozenBits pins stay. `Geometry::angle` is not changed, and the 30/135 degree arc samples keep the same `normalize_angle` bits. EV:MEASURED evidence/gaco_b1_measure-O0.txt:31-34

## 3. ACT-GEOMETRY-044 - DEFECT (`nscad/src/geometry/Geometry.cpp:261`)

### Q2. Breakage and contract risk

- Base `normalize_angle(1e7)` returns `2.7075436367120531`; the proposed reduction returns `2.707543636322236`, ulp 0 against the true `2*pi` remainder. EV:MEASURED evidence/gaco_b1_measure-O0.txt:17 EV:REFERENCE evidence/gaco_b1_oracle.ref.txt:20
- Base `normalize_angle(-TWO_PI)` returns `-0`; the proposed reduction returns `2.4492935982947064e-16`, ulp 0. EV:MEASURED evidence/gaco_b1_measure-O0.txt:15 EV:REFERENCE evidence/gaco_b1_oracle.ref.txt:14
- `TWO_PI`, `2*TWO_PI`, and `-1e-17` stay `0` under the owner wrap. The true remainders of `TWO_PI` and `2*TWO_PI` are the stored full turn, so those two owner wraps are the only OUTSIDE oracle rows. EV:MEASURED evidence/gaco_b1_measure-O0.txt:13-16 EV:REFERENCE evidence/gaco_b1_oracle.ref.txt:8 EV:REFERENCE evidence/gaco_b1_oracle.ref.txt:11
- `-1e8` returns `4.3404901726755716` and `1e8` returns `1.9426951345040144`, both ulp 0. `-2*TWO_PI` returns `4.8985871965894128e-16`, ulp 0. `3*TWO_PI` returns `6.2831853071795853`, ulp 0, and is not folded to 0. EV:MEASURED evidence/gaco_b1_measure-O0.txt:18-22 EV:REFERENCE evidence/gaco_b1_oracle.ref.txt:17 EV:REFERENCE evidence/gaco_b1_oracle.ref.txt:26 EV:REFERENCE evidence/gaco_b1_oracle.ref.txt:29 EV:REFERENCE evidence/gaco_b1_oracle.ref.txt:32
- NaN, `+Inf`, and `-Inf` stay NaN. EV:MEASURED evidence/gaco_b1_measure-O0.txt:27-29 EV:SOURCE nscad/include/nscad/geometry.hpp:517-518
- Span and store callers are not edited. The fillet path cannot feed `a2-a1 == -TWO_PI` into `EditFillet.cpp:134-135` on the measured corners. EV:MEASURED evidence/gaco_b1_measure-O0.txt:64-75 EV:SOURCE nscad/src/edit/EditFillet.cpp:134-135
- The semicircle bulge end angle stays `0`, matching the kept `bulge_polyline_shapes.cpp:21` expectation. EV:MEASURED evidence/gaco_b1_measure-O0.txt:40 EV:SOURCE nscad/src/geometry/Geometry.cpp:431
- The reduction uses `reduce_pio2` for `|x| <= 2^20` and `reduce_pio2_large` above that, and carries the `pi/2` tail through `two_sum`. `LES-MATH-001` forbids `fmod` against a rounded `TWO_PI`. EV:SOURCE LES-MATH-001 EV:SOURCE nscad/src/math/TrigReduce.hpp:72-97 EV:SOURCE nscad/src/math/TrigPayneHanek.hpp:132

### Q4. New test requirements

- REWRITE-TEST: NormalizeAngle_MinusTwoPi EV:MEASURED evidence/gaco_b1_red2.result.txt:10
- TEST_CASE(NormalizeAngle_Large1e7) EV:MEASURED evidence/gaco_b1_red2.result.txt:11

### Q5. Edit specification

#### OP: INSERT_AFTER
- **FILE:** `nscad/src/geometry/Geometry.cpp`
- **LINES:** `13`
- **ANCHOR:**
```cpp
#include <limits>
```
- **CONTENT:**
```cpp
#include "math/TrigPayneHanek.hpp"
#include "math/TrigReduce.hpp"
#include <cstdint>
```

#### OP: INSERT_AFTER
- **FILE:** `nscad/src/geometry/Geometry.cpp`
- **LINES:** `20`
- **ANCHOR:**
```cpp
[[nodiscard]] bool finite_pt(const Point2D& p) noexcept { return std::isfinite(p.x) && std::isfinite(p.y); }
```
- **CONTENT:**
```cpp

void add_chunk(double& hi, double& lo, double c) noexcept {
    double s = 0.0;
    double e = 0.0;
    math::detail::two_sum(hi, c, s, e);
    hi = s;
    lo += e;
}

void add_pio2_q(int q, double r_hi, double r_lo, double& hi, double& lo) noexcept {
    hi = r_hi;
    lo = r_lo;
    const double qn = static_cast<double>(q);
    add_chunk(hi, lo, qn * math::detail::PIO2_1);
    add_chunk(hi, lo, qn * math::detail::PIO2_2);
    add_chunk(hi, lo, qn * math::detail::PIO2_3);
    add_chunk(hi, lo, qn * math::detail::PIO2_3T);
    math::detail::two_sum(hi, lo, hi, lo);
}

[[nodiscard]] bool dd_negative(double hi, double lo) noexcept {
    return hi < 0.0 || (hi <= 0.0 && lo < 0.0);
}

[[nodiscard]] bool dd_zero(double hi, double lo) noexcept {
    return !(hi > 0.0 || lo > 0.0 || hi < 0.0 || lo < 0.0);
}

[[nodiscard]] double dd_to_double(double hi, double lo) noexcept {
    double s = 0.0;
    double e = 0.0;
    math::detail::two_sum(hi, lo, s, e);
    return s + e;
}
```

#### OP: REPLACE
- **FILE:** `nscad/src/geometry/Geometry.cpp`
- **LINES:** `260-267`
- **REPLACEMENT:**
```cpp
double Geometry::normalize_angle(double rad) noexcept {
    if (!std::isfinite(rad)) {
        return std::numeric_limits<double>::quiet_NaN();
    }
    if (rad >= 0.0 && rad < TWO_PI) {
        return rad;
    }
    if (rad < 0.0 && rad > -TWO_PI) {
        double r = rad + TWO_PI;
        if (r >= TWO_PI) {
            r = 0.0;
        }
        return r;
    }
    const bool neg = rad < 0.0;
    const double ax = std::fabs(rad);
    double r_hi = 0.0;
    double r_lo = 0.0;
    std::int64_t n = 0;
    if (ax > 1048576.0) {
        n = static_cast<std::int64_t>(math::detail::reduce_pio2_large(ax, r_hi, r_lo));
    } else {
        n = math::detail::reduce_pio2(ax, r_hi, r_lo);
    }
    const int q = static_cast<int>(n % 4);
    double hi = 0.0;
    double lo = 0.0;
    add_pio2_q(q, r_hi, r_lo, hi, lo);
    double out = 0.0;
    if (!neg) {
        if (dd_negative(hi, lo)) {
            add_pio2_q(4, hi, lo, hi, lo);
        }
        out = dd_to_double(hi, lo);
    } else if (dd_zero(hi, lo)) {
        out = 0.0;
    } else if (dd_negative(hi, lo)) {
        double nhi = 0.0;
        double nlo = 0.0;
        math::detail::two_sum(-hi, -lo, nhi, nlo);
        out = dd_to_double(nhi, nlo);
    } else {
        double thi = 0.0;
        double tlo = 0.0;
        add_pio2_q(4, 0.0, 0.0, thi, tlo);
        double s1 = 0.0;
        double e1 = 0.0;
        math::detail::two_sum(thi, -hi, s1, e1);
        double s2 = 0.0;
        double e2 = 0.0;
        math::detail::two_sum(tlo, -lo, s2, e2);
        double s3 = 0.0;
        double e3 = 0.0;
        math::detail::two_sum(s1, s2, s3, e3);
        double mhi = 0.0;
        double mlo = 0.0;
        math::detail::two_sum(s3, e1 + e2 + e3, mhi, mlo);
        out = dd_to_double(mhi, mlo);
    }
    if (out >= TWO_PI) {
        out = 0.0;
    }
    if (out < 0.0) {
        out = 0.0;
    }
    return out;
}
```

#### OP: REPLACE
- **FILE:** `nscad/include/nscad/geometry.hpp`
- **LINES:** `517-518`
- **REPLACEMENT:**
```cpp
    /// Returns rad mapped into [0, TWO_PI). A value already in [0, TWO_PI) is unchanged.
    /// A result that rounds to TWO_PI is folded to 0. Non-finite input returns NaN.
    [[nodiscard]] static double normalize_angle(double rad) noexcept;
```

#### OP: REPLACE
- **FILE:** `nscad/tests/geometry/normalize_angle_range.cpp`
- **LINES:** `28-33`
- **REPLACEMENT:**
```cpp
TEST_CASE(NormalizeAngle_MinusTwoPi) {
    const double r = Geometry::normalize_angle(-TWO_PI);
    ASSERT_TRUE(in_range(r));
    ASSERT_NEAR(r, 2.4492935982947064e-16, 0.0);

    return true;
}
```

#### OP: APPEND
- **FILE:** `nscad/tests/geometry/normalize_angle_range.cpp`
- **CONTENT:**
```cpp

TEST_CASE(NormalizeAngle_Large1e7) {
    const double r = Geometry::normalize_angle(1e7);
    ASSERT_TRUE(in_range(r));
    ASSERT_NEAR(r, 2.707543636322236, 0.0);

    return true;
}
```

## 4. ACT-GEOMETRY-045 - DEFECT (`nscad/src/geometry/Geometry.cpp:274-276`)

### Q2. Breakage and contract risk

- A box with a NaN corner currently reports a hit on each of the four corners; the proposed clip returns false on each. EV:MEASURED evidence/gaco_b1_measure-O0.txt:41-44
- Inf corners are mixed on the base path: `+Inf` min.x misses, `-Inf` min.x hits, `+Inf` min.y misses, `-Inf` min.y hits, `+Inf` max.x hits, `-Inf` max.x misses, `+Inf` max.y hits, `-Inf` max.y misses. The proposed clip returns false on all eight. EV:MEASURED evidence/gaco_b1_measure-O0.txt:45-52
- The header already requires false for non-finite input. `LES-GEOMETRY-007` requires a box query with a non-finite corner to fail closed. EV:SOURCE nscad/include/nscad/geometry.hpp:510 EV:SOURCE LES-GEOMETRY-007
- A finite clip of `(-2,0)-(2,0)` against `[-1,1]^2` still hits enter `(-1,0)` and exit x `1`. The `MAX_COORDINATE` clip still hits enter x `-1e8` and exit x `1e8`. EV:MEASURED evidence/gaco_b1_measure-O0.txt:54-55

### Q4. New test requirements

- TEST_CASE(ClipLine_NaNBoxRejected) EV:MEASURED evidence/gaco_b1_red2.result.txt:12

### Q5. Edit specification

#### OP: REPLACE
- **FILE:** `nscad/src/geometry/Geometry.cpp`
- **LINES:** `271`
- **REPLACEMENT:**
```cpp
    if (!finite_pt(p1) || !finite_pt(p2) || !finite_pt(box.min_pt) || !finite_pt(box.max_pt)) {
```

#### OP: REPLACE
- **FILE:** `nscad/include/nscad/geometry.hpp`
- **LINES:** `510`
- **REPLACEMENT:**
```cpp
    /// Returns false (no result) for non-finite input, a box with a non-finite corner, or overflowing output.
```

#### OP: APPEND
- **FILE:** `nscad/tests/input_gate/geometry_non_finite.cpp`
- **CONTENT:**
```cpp

TEST_CASE(ClipLine_NaNBoxRejected) {
    Bounds2D box(Point2D{0.0, 0.0}, Point2D{10.0, 10.0});
    box.empty = false;
    box.min_pt.x = NaN;
    const Geometry::ClipLineResult res =
        Geometry::clip_line_to_box(Point2D{-1.0, 5.0}, Point2D{11.0, 5.0}, box);
    ASSERT_FALSE(res.intersects);
    return true;
}
```

## 5. ACT-GEOMETRY-046 - DEFECT (`nscad/src/geometry/Geometry.cpp:309-317`)

### Q2. Breakage and contract risk

- Base clip of `(-DBL_MAX,0)-(DBL_MAX,0)` against `[-1,1]^2` returns hit `1` with NaN enter.x. The proposed clip returns false. EV:MEASURED evidence/gaco_b1_measure-O0.txt:53
- The header requires false for overflowing output. `LES-GEOMETRY-009` requires a boolean geometry routine to publish a hit only after every success check. EV:SOURCE nscad/include/nscad/geometry.hpp:510 EV:SOURCE LES-GEOMETRY-009
- Finite envelope clips stay hits with finite enter and exit. EV:MEASURED evidence/gaco_b1_measure-O0.txt:54-55

### Q4. New test requirements

- TEST_CASE(ClipLine_DblMaxSpanRejected) EV:MEASURED evidence/gaco_b1_red2.result.txt:13

### Q5. Edit specification

#### OP: REPLACE
- **FILE:** `nscad/src/geometry/Geometry.cpp`
- **LINES:** `317`
- **REPLACEMENT:**
```cpp
    if (!finite_pt(enter) || !finite_pt(exit)) {
        return ClipLineResult{false, {0.0, 0.0}, {0.0, 0.0}};
    }
    return ClipLineResult{true, enter, exit};
```

#### OP: APPEND
- **FILE:** `nscad/tests/input_gate/geometry_non_finite.cpp`
- **CONTENT:**
```cpp

TEST_CASE(ClipLine_DblMaxSpanRejected) {
    const double dmax = std::numeric_limits<double>::max();
    const Bounds2D box(Point2D{-1.0, -1.0}, Point2D{1.0, 1.0});
    const Geometry::ClipLineResult res =
        Geometry::clip_line_to_box(Point2D{-dmax, 0.0}, Point2D{dmax, 0.0}, box);
    ASSERT_FALSE(res.intersects);
    return true;
}
```

## 6. ACT-GEOMETRY-047 - DEFECT (`nscad/src/geometry/Geometry.cpp:320-328`)

### Q2. Breakage and contract risk

- Undocumented contract: CHANGE for Item 5 (extend_segment drops the requested extension when the length overflows). EV:SOURCE nscad/include/nscad/geometry.hpp:512-513
- Base `extend_segment((0,0),(DBL_MAX,0),1,1)` returns `(0,0)` and `(DBL_MAX,0)`. The proposed function returns NaN endpoints, matching `Point2D::normalized()` of `(DBL_MAX,0)`. EV:MEASURED evidence/gaco_b1_measure-O0.txt:57
- A NaN first point and an Inf second point also return NaN endpoints. EV:MEASURED evidence/gaco_b1_measure-O0.txt:63
- A finite length just above `1e-6` still extends: `(0,0)-(10,0)` by `1` and `2` becomes `(-1,0)` and `(12,0)`. The `1e8` segment becomes `(-1,0)` and `(1e8+1,0)`. EV:MEASURED evidence/gaco_b1_measure-O0.txt:60-62
- `LES-GEOMETRY-008` requires quiet NaN when the length is non-finite, before the short-vector test. EV:SOURCE LES-GEOMETRY-008 EV:SOURCE nscad/src/geometry/Point.cpp:23-32

### Q4. New test requirements

- TEST_CASE(ExtendSegment_OverflowNaN) EV:MEASURED evidence/gaco_b1_red2.result.txt:14

### Q5. Edit specification

#### OP: REPLACE
- **FILE:** `nscad/src/geometry/Geometry.cpp`
- **LINES:** `320-329`
- **REPLACEMENT:**
```cpp
std::pair<Point2D, Point2D> Geometry::extend_segment(const Point2D& p1, const Point2D& p2,
                                                     double d1, double d2) noexcept {
    const Point2D v = p2 - p1;
    const double len = v.length();
    if (!std::isfinite(len)) {
        const double nan = std::numeric_limits<double>::quiet_NaN();
        return {Point2D{nan, nan}, Point2D{nan, nan}};
    }
    if (policy::is_zero(len)) {
        return {p1, p2};
    }
    const Point2D u = v / len;
    return {p1 - u * d1, p2 + u * d2};
}
```

#### OP: APPEND
- **FILE:** `nscad/tests/input_gate/geometry_non_finite.cpp`
- **CONTENT:**
```cpp

TEST_CASE(ExtendSegment_OverflowNaN) {
    const double dmax = std::numeric_limits<double>::max();
    const auto ext = Geometry::extend_segment(Point2D{0.0, 0.0}, Point2D{dmax, 0.0}, 1.0, 1.0);
    ASSERT_TRUE(std::isnan(ext.first.x) && std::isnan(ext.first.y));
    ASSERT_TRUE(std::isnan(ext.second.x) && std::isnan(ext.second.y));
    return true;
}
```

## 7. ACT-GEOMETRY-051 - DESIGN_DECISION (`nscad/src/geometry/Geometry.cpp:324`)

### Q2. Breakage and contract risk

- Undocumented contract: DOCUMENT for Item 7 (extend_segment treats a length below GEOMETRIC_EPS as degenerate). EV:SOURCE nscad/include/nscad/geometry.hpp:512-513
- A finite segment of length `5e-7` returns the input endpoints, and `Point2D::normalized()` of that vector returns `{0, 0}`. EV:MEASURED evidence/gaco_b1_measure-O0.txt:58
- A finite segment of length `1e-6` also returns the input endpoints, and `normalized()` returns `{0, 0}`. EV:MEASURED evidence/gaco_b1_measure-O0.txt:59
- A finite segment just above `1e-6` extends to x `-1` and `1.0000009999999999`. EV:MEASURED evidence/gaco_b1_measure-O0.txt:60
- The owner decision keeps `policy::is_zero(len)` and leaves DBL_MAX overflow to ACT-GEOMETRY-047. EV:SOURCE nscad/include/nscad/policy.hpp:126-127 EV:SOURCE nscad/src/geometry/Geometry.cpp:324-326

### Q4. New test requirements

- No new test. The kept `5e-7` and `1e-6` results are already the base results, so a new test of that gate would be GREEN on the base commit. EV:MEASURED evidence/gaco_b1_measure-O0.txt:58-59

### Q5. Edit specification

#### OP: REPLACE
- **FILE:** `nscad/include/nscad/geometry.hpp`
- **LINES:** `512-513`
- **REPLACEMENT:**
```cpp
    /// Extends p1 backward by d1 and p2 forward by d2. A finite length at or below
    /// GEOMETRIC_EPS returns {p1, p2}, matching Point2D::normalized() returning {0, 0}.
    /// A non-finite length returns quiet NaN endpoints.
    [[nodiscard]] static std::pair<Point2D, Point2D> extend_segment(const Point2D& p1, const Point2D& p2,
                                                                   double d1, double d2) noexcept;
```

## Proposed Backlog Additions

Next free proposed ACT ID after this list: `PROPOSED:ACT-GEOMETRY-059`.

| ID | Target | Summary |
|---|---|---|
| `PROPOSED:ACT-GEOMETRY-054` | `nscad/src/geometry/Entity.cpp:261` | `delta / len` has no `std::isfinite(len)` reject; defer to unit `entity-bounds`. |
| `PROPOSED:ACT-GEOMETRY-055` | `nscad/src/internal/loop_width.hpp:35` | Distance divide by `len` has no `std::isfinite(len)` reject; defer to unit `offset-rings`. |
| `PROPOSED:ACT-GEOMETRY-056` | `nscad/src/polygon/OffsetRingsCheck.cpp:87` | `num / len` has no `std::isfinite(len)` reject; defer to unit `offset-rings`. |
| `PROPOSED:ACT-GEOMETRY-057` | `nscad/src/polygon/PolygonOffset.cpp:254` | `edge / len` runs when `len > GEOMETRIC_EPS`, which an overflowed Inf length satisfies; defer to unit `polygon-offset`. |
| `PROPOSED:ACT-GEOMETRY-058` | `nscad/src/text/Leader.cpp:34` | `delta / len` has no `std::isfinite(len)` reject; defer to unit `text-leader-mtext`. |

## Plan History

`actions/plan-ga-angle-clip-offset-1-history/` is an unchanged copy of the Phase 3 plan folder (plan versions, reviews, evidence); each review binds its plan by PLAN-SHA256.

- [plan-v1.md](plan-ga-angle-clip-offset-1-history/plan-v1.md) sha256 `7b6cfe2d22faed0e2779901ab03919790df7a499abb8a0ea0e98d644d1c3f2e6`, review [plan-review-v1.md](plan-ga-angle-clip-offset-1-history/plan-review-v1.md) (`PASS`)
- evidence: `plan-ga-angle-clip-offset-1-history/evidence/` (26 file(s))
- prep: [plan-prep.md](plan-ga-angle-clip-offset-1-history/plan-prep.md)
- verdicts: `plan-ga-angle-clip-offset-1-history/verdicts-v1.json` (1 file(s))
- dry-run: `plan-ga-angle-clip-offset-1-history/dryrun/` (5 file(s))
