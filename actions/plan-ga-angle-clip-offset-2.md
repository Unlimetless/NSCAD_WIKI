# Fix Plan - ga-angle-clip-offset batch 2 (ACT-GEOMETRY-048, ACT-GEOMETRY-049, ACT-GEOMETRY-050, ACT-GEOMETRY-053)

- **Plan Format:** `plan-v2-schema`
- **Plan Status:** `COMPLETED (5fbfe27)` (applied to local twin `NSCAD_WIKI/nscad/` by owner push, verified via `ctest` 10/10 + `kernel_tests` 1768/1768 + `build_index.py` + `lint_wiki.py --strict`)
- **Unit:** `ga-angle-clip-offset` (`wiki/sources/mod-geometry.md`)
- **Batch:** `2`
- **Base commit:** `be05970`
- **Source Archives:** [verdict.md](../audits/ga-angle-clip-offset/8fc33c5/verdict.md), [verify.md](../audits/ga-angle-clip-offset/8fc33c5/verify.md)
- **Backlog:** [backlog.md](../actions/backlog.md) rows `ACT-GEOMETRY-048` (`:148`), `ACT-GEOMETRY-049` (`:149`), `ACT-GEOMETRY-050` (`:150`) and `ACT-GEOMETRY-053` (`:153`)
- **Module Card:** [mod-geometry.md](../wiki/sources/mod-geometry.md)

Evidence commands against commit `be05970`:

```text
python3 scripts/run_probe.py --driver /tmp/nscad-scratch/ga-angle-clip-offset-2-pln/gaco_b2_base.cpp --evidence-dir plan-ga-angle-clip-offset-2-history/evidence --name gaco_b2_base
python3 scripts/run_probe.py --driver /tmp/nscad-scratch/ga-angle-clip-offset-2-pln/gaco_b2_base.cpp --plan plan-ga-angle-clip-offset-2.md --evidence-dir plan-ga-angle-clip-offset-2-history/evidence --name gaco_b2_post
python3 scripts/ref_oracle.py --spec /tmp/nscad-scratch/ga-angle-clip-offset-2-pln/gaco_b2_oracle.json --evidence-dir plan-ga-angle-clip-offset-2-history/evidence --name gaco_b2_oracle
python3 scripts/run_red_test.py --overlay nscad/tests/input_gate/geometry_non_finite.cpp=/tmp/nscad-scratch/ga-angle-clip-offset-2-pln/geometry_non_finite_overlay.cpp --evidence-dir plan-ga-angle-clip-offset-2-history/evidence --name gaco_b2_red --test Angle_NonFiniteReturnsNaN --test SignedArea_NonFiniteReturnsNaN --test OffsetPolygonVariable_ExcessNaNRejected --test OffsetPolygonVariable_ExcessInfRejected
```

`gaco_b2_base` and `gaco_b2_post` printed IDENTICAL output at `-O0` and `-O2`. Cited base probe lines are from `evidence/gaco_b2_base-O0.txt`. Cited post-fix probe lines are from `evidence/gaco_b2_post-O0.txt`.

## Files Permitted to Edit in Phase 4

- `nscad/src/geometry/Geometry.cpp`
- `nscad/include/nscad/geometry.hpp`
- `nscad/tests/input_gate/geometry_non_finite.cpp`

## 1. Scope

| ID | Kind | Target | Included? | Edit |
|---|---|---|---|---|
| `ACT-GEOMETRY-048` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:293-295` | Yes | Gate `Geometry::angle` on finite `from` and `to`; return quiet NaN for any non-finite coordinate; document the rule on `geometry.hpp:518-519`; add `Angle_NonFiniteReturnsNaN`. |
| `ACT-GEOMETRY-049` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:434-458` | Yes | Scan every `edge_insets` entry, including entries past the vertex count; return empty on any non-finite inset; document the full-span rule on `geometry.hpp:528-530`; add excess NaN and Inf tests. |
| `ACT-GEOMETRY-050` | `DESIGN_DECISION` | `nscad/src/geometry/Geometry.cpp:276-291` | Yes | Reject any NaN or Inf vertex with quiet NaN before the `n<3` check; keep finite `n<3` returning 0; document both rules on `geometry.hpp:526`; leave `Polygon2D::signed_area` documented 0 unchanged. |
| `ACT-GEOMETRY-053` | `TEST_GAP` | `nscad/tests/input_gate/geometry_non_finite.cpp:161-181` | Yes | Pin the batch 2 defect paths in `geometry_non_finite.cpp`. Batch 1 already added `ClipLine_NaNBoxRejected`, `ClipLine_DblMaxSpanRejected` and `ExtendSegment_OverflowNaN`. |
| `PROPOSED:ACT-GEOMETRY-059` | `DEFECT` | `nscad/src/polygon/PolygonOffset.cpp:966-969` | No | Twin of ACT-GEOMETRY-049: `offset_edges` validates only the first n distances, so an excess NaN inset still returns a 4-vertex ring. Future unit `polygon-offset`. |

### Later Batches (APPROVED, not deferred)

- (none)

### Existing OPEN Rows in This Unit

- (none)

### Policy Constants Summary

- This batch has 0 policy constants in `plan-prep.json` (`policy_constants` count 0). No `tolerance_refs_count` summary is required.

## 2. Batch Callers and Existing Tests

### Q1. Impact map

- Changed functions: `signed_area` (`nscad/src/geometry/Geometry.cpp:276-291`), `angle` (`nscad/src/geometry/Geometry.cpp:293-295`), `offset_polygon_variable` (`nscad/src/geometry/Geometry.cpp:434-458`). `angle` and `offset_polygon_variable` have 0 production callers in the prep index. EV:SOURCE nscad/src/geometry/Geometry.cpp:276-291 EV:SOURCE nscad/src/geometry/Geometry.cpp:293-295 EV:SOURCE nscad/src/geometry/Geometry.cpp:434-458
- `nscad/include/nscad/geometry.hpp`: declarations of the three changed functions at lines 518-519, 526 and 528-530; comments are updated and signatures stay. `Polygon2D::signed_area` at line 627 stays the documented 0 for a non-finite vertex. EV:SOURCE nscad/include/nscad/geometry.hpp:518-519 EV:SOURCE nscad/include/nscad/geometry.hpp:526 EV:SOURCE nscad/include/nscad/geometry.hpp:528-530 EV:SOURCE nscad/include/nscad/geometry.hpp:603-608
- `nscad/include/nscad/region.hpp`: `signed_area(const Region&)` is a different function that calls `Polygon2D::signed_area`, not `Geometry::signed_area`. EV:SOURCE nscad/include/nscad/region.hpp:48-51
- `trace_loops` (`nscad/src/boolean/PolygonBoolean.cpp:1668`): keeps a loop only when `std::abs(Geometry::signed_area(loop)) > 0.0`. A finite 10x10 CCW square measures area 100 and the predicate is true. A NaN vertex already yields NaN, and `abs(NaN) > 0.0` is false, so the loop is dropped. An Inf vertex currently yields Inf and `abs(Inf) > 0.0` is true; after the fix that Inf ring returns NaN and the loop is dropped. Upstream `nodes.size() < 3` already drops short loops. Boolean arrangement nodes are finite in the listed tests. EV:SOURCE nscad/src/boolean/PolygonBoolean.cpp:1668 EV:MEASURED evidence/gaco_b2_base-O0.txt:36 EV:MEASURED evidence/gaco_b2_base-O0.txt:42-43 EV:MEASURED evidence/gaco_b2_base-O0.txt:50-51 EV:MEASURED evidence/gaco_b2_post-O0.txt:45 EV:MEASURED evidence/gaco_b2_post-O0.txt:52
- `as_clockwise` (`nscad/src/boolean/PolygonBoolean.cpp:1682`): reverses when `Geometry::signed_area(out) > 0.0`. A finite CCW square measures 100 and reverses. A NaN area is not `> 0.0`, so the copy stays unreversed. An Inf area currently is `> 0.0` and would reverse; after the fix that Inf ring returns NaN and stays unreversed. The function has no size gate of its own. EV:SOURCE nscad/src/boolean/PolygonBoolean.cpp:1682 EV:MEASURED evidence/gaco_b2_base-O0.txt:36 EV:MEASURED evidence/gaco_b2_base-O0.txt:42-43 EV:MEASURED evidence/gaco_b2_base-O0.txt:50-51 EV:MEASURED evidence/gaco_b2_post-O0.txt:45 EV:MEASURED evidence/gaco_b2_post-O0.txt:52
- `loops_to_result` (`nscad/src/boolean/PolygonBoolean.cpp:1770`, `nscad/src/boolean/PolygonBoolean.cpp:1796`): classifies a loop as outer when `signed_area > 0.0`, else as a hole, then ranks containing outers by `std::abs(signed_area)`. A finite CCW square measures 100 and takes the outer branch. A NaN area takes the else/hole branch, and `abs(NaN)` is not a finite rank. An Inf CCW area currently takes the outer branch; after the fix that Inf ring returns NaN and takes the else/hole branch. `drop_thin_loop` runs before these calls. EV:SOURCE nscad/src/boolean/PolygonBoolean.cpp:1770 EV:SOURCE nscad/src/boolean/PolygonBoolean.cpp:1796 EV:MEASURED evidence/gaco_b2_base-O0.txt:36 EV:MEASURED evidence/gaco_b2_base-O0.txt:42-43 EV:MEASURED evidence/gaco_b2_base-O0.txt:50-51 EV:MEASURED evidence/gaco_b2_post-O0.txt:45 EV:MEASURED evidence/gaco_b2_post-O0.txt:52
- `bulge_ring_signed_area` (`nscad/src/geometry/Geometry.cpp:583`): adds `signed_area(pts)` to the bulge segment areas. A finite square with empty bulges measures 100. A 2-vertex NaN span currently measures 0 because `signed_area` returns 0 for `n<3`; after the fix that span measures NaN. A 4-vertex NaN ring already measures NaN. The caller returns 0 for `n<2` before the call. EV:SOURCE nscad/src/geometry/Geometry.cpp:583 EV:MEASURED evidence/gaco_b2_base-O0.txt:52-54 EV:MEASURED evidence/gaco_b2_post-O0.txt:54-56
- `normalize_ccw` (`nscad/src/internal/polygon_boolean_internal.hpp:25`): reverses when `Geometry::signed_area(pts) < 0.0`. A finite CCW square measures 100 and stays unreversed. A NaN area is not `< 0.0`, so the copy stays unreversed. A -Inf area currently is `< 0.0` and would reverse; after the fix that -Inf ring returns NaN and stays unreversed. EV:SOURCE nscad/src/internal/polygon_boolean_internal.hpp:25 EV:MEASURED evidence/gaco_b2_base-O0.txt:36 EV:MEASURED evidence/gaco_b2_base-O0.txt:42 EV:MEASURED evidence/gaco_b2_base-O0.txt:44 EV:MEASURED evidence/gaco_b2_base-O0.txt:51 EV:MEASURED evidence/gaco_b2_post-O0.txt:46 EV:MEASURED evidence/gaco_b2_post-O0.txt:52
- `split_repeated_vertices` (`nscad/src/internal/polygon_boolean_internal.hpp:133`, `nscad/src/internal/polygon_boolean_internal.hpp:159`): keeps a loop only when `size >= 3` and `std::abs(Geometry::signed_area(...)) > 0.0`. A finite square measures 100 and is kept. A NaN area fails the `abs > 0` test and is dropped. An Inf area currently passes `abs > 0`; after the fix that Inf ring returns NaN and is dropped. The `size >= 3` gate runs first. EV:SOURCE nscad/src/internal/polygon_boolean_internal.hpp:133 EV:SOURCE nscad/src/internal/polygon_boolean_internal.hpp:159 EV:MEASURED evidence/gaco_b2_base-O0.txt:36 EV:MEASURED evidence/gaco_b2_base-O0.txt:42-43 EV:MEASURED evidence/gaco_b2_base-O0.txt:50-51 EV:MEASURED evidence/gaco_b2_post-O0.txt:45 EV:MEASURED evidence/gaco_b2_post-O0.txt:52
- `chain_loops` (`nscad/src/internal/polygon_boolean_internal.hpp:242`): keeps a closed loop only when `size >= 3` and `std::abs(Geometry::signed_area(loop)) > 0.0`. A finite square measures 100 and is kept. A NaN area is dropped. An Inf area currently is kept; after the fix that Inf ring returns NaN and is dropped. `closed && loop.size() >= 3` runs before the call. EV:SOURCE nscad/src/internal/polygon_boolean_internal.hpp:242 EV:MEASURED evidence/gaco_b2_base-O0.txt:36 EV:MEASURED evidence/gaco_b2_base-O0.txt:42-43 EV:MEASURED evidence/gaco_b2_base-O0.txt:50-51 EV:MEASURED evidence/gaco_b2_post-O0.txt:45 EV:MEASURED evidence/gaco_b2_post-O0.txt:52
- `nscad/src/polygon/Polygon.cpp`: lines 75, 79, 83 and 96 call `Polygon2D::signed_area()`, which already returns the documented 0 for a non-finite vertex. EV:SOURCE nscad/src/polygon/Polygon.cpp:65-70 EV:MEASURED evidence/gaco_b2_base-O0.txt:48-49
- `nscad/src/polygon/Region.cpp`: `signed_area(const Region&)` calls `Polygon2D::signed_area` on the outer ring and holes after `validate`. EV:SOURCE nscad/src/polygon/Region.cpp:123-132 EV:SOURCE nscad/include/nscad/region.hpp:48-51

### Q3. Existing tests

- `nscad/tests/geometry/boolean_characterization.cpp`: unaffected. Finite boolean polygons keep the measured square area 100. EV:MEASURED evidence/gaco_b2_base-O0.txt:36
- `nscad/tests/geometry/boolean_coincident_touching.cpp`: unaffected. Hole winding still uses a finite negative `signed_area`. EV:MEASURED evidence/gaco_b2_base-O0.txt:37
- `nscad/tests/geometry/boolean_holes.cpp`: unaffected. The clockwise square still measures -100. EV:MEASURED evidence/gaco_b2_base-O0.txt:37
- `nscad/tests/geometry/boolean_regularized_contracts.cpp`: unaffected. Finite loop areas stay on the measured finite path. EV:MEASURED evidence/gaco_b2_base-O0.txt:36-37
- `nscad/tests/geometry/bulge_arc_math.cpp`: unaffected. Finite `bulge_ring_signed_area` of the unit square with empty bulges stays 100, and the one-point ring stays 0 because `n<2` returns before `signed_area`. EV:MEASURED evidence/gaco_b2_base-O0.txt:52 EV:SOURCE nscad/src/geometry/Geometry.cpp:580-582
- `nscad/tests/geometry/concave_ortho_offset.cpp`: unaffected. Finite uniform insets still return a 4-vertex offset of the 10x10 square at `(1,1)`. EV:MEASURED evidence/gaco_b2_base-O0.txt:55-57
- `nscad/tests/geometry/concave_ortho_offset_notch.cpp`: unaffected. Finite negative insets stay on the measured finite offset path. EV:MEASURED evidence/gaco_b2_base-O0.txt:55-57
- `nscad/tests/geometry/concave_ortho_shapes.h`: unaffected. Finite loop `signed_area` still has `abs > 0` and the measured CCW sign. EV:MEASURED evidence/gaco_b2_base-O0.txt:36 EV:MEASURED evidence/gaco_b2_base-O0.txt:51
- `nscad/tests/geometry/geometry_primitives.cpp`: unaffected. Finite `angle` of `(0,0)` to `(10,0)` stays 0 and to `(0,10)` stays `1.5707963267948966`. In-span NaN insets already return empty. EV:MEASURED evidence/gaco_b2_base-O0.txt:13-14 EV:MEASURED evidence/gaco_b2_base-O0.txt:70
- `nscad/tests/geometry/normalize_angle_range.cpp`: unaffected. Coincident finite points still measure angle 0. EV:MEASURED evidence/gaco_b2_base-O0.txt:15
- `nscad/tests/input_gate/geometry_non_finite.cpp`: existing `OffsetPolygonVariable` stays. New angle, signed-area and excess-inset cases are appended. A NaN polygon vertex already returns empty. EV:MEASURED evidence/gaco_b2_base-O0.txt:70 EV:SOURCE nscad/tests/input_gate/geometry_non_finite.cpp:169-183
- `nscad/tests/install_consumer/main.cpp`: unaffected. The disjoint 10x10 union still sums finite `signed_area` values. EV:MEASURED evidence/gaco_b2_base-O0.txt:36
- `nscad/tests/test_math_migration_geometry.cpp`: FrozenBits pins stay. The four finite `Geometry::angle` samples keep bits `0x3fedac670561bb4f`, `0x4003fc176b7a8560`, `0xbffe47df3d0dd4d1` and `0xbfe4978fa3269ee1`. EV:MEASURED evidence/gaco_b2_base-O0.txt:32-35 EV:MEASURED evidence/gaco_b2_post-O0.txt:34-37
- `nscad/tests/test_math_migration_boolean.cpp`: FrozenBits pins stay. Finite boolean loops keep the measured signed-area sign and magnitude. EV:MEASURED evidence/gaco_b2_base-O0.txt:36-37

## 3. ACT-GEOMETRY-048 - DEFECT (`nscad/src/geometry/Geometry.cpp:293-295`)

### Q2. Breakage and contract risk

- Undocumented contract: CHANGE for Item 13 (angle of a non-finite from-point returns a finite direction). The current header states only the range and the coincident rule. The fix returns quiet NaN for a non-finite `from` or `to`. EV:SOURCE nscad/include/nscad/geometry.hpp:518-519 EV:SOURCE LES-INTERNAL-002 EV:SOURCE Tree-2.2
- Base `angle({+Inf,0},{0,0})` returns `3.1415926535897931` and `angle({-Inf,0},{0,0})` returns `0`. Base `angle({0,+Inf},{0,0})` returns `-1.5707963267948966` and `angle({0,-Inf},{0,0})` returns `1.5707963267948966`. EV:MEASURED evidence/gaco_b2_base-O0.txt:18-21
- Base `angle({0,0},{+Inf,0})` returns `0`, `angle({0,0},{-Inf,0})` returns `3.1415926535897931`, `angle({0,0},{0,+Inf})` returns `1.5707963267948966` and `angle({0,0},{0,-Inf})` returns `-1.5707963267948966`. EV:MEASURED evidence/gaco_b2_base-O0.txt:24-27
- Base NaN coordinates already return NaN. Finite coincident points return 0. Finite axis samples return 0 and `1.5707963267948966`. The envelope sample from `(-1e8,-1e8)` to `(1e8,1e8)` returns `0.78539816339744828`. `angle({0,0},{DBL_MAX,0})` returns 0. EV:MEASURED evidence/gaco_b2_base-O0.txt:13-17 EV:MEASURED evidence/gaco_b2_base-O0.txt:22-23 EV:MEASURED evidence/gaco_b2_base-O0.txt:28-29
- After the fix every measured NaN and Inf `from` or `to` coordinate returns NaN. Finite axis, coincident, envelope and DBL_MAX samples keep the same values. EV:MEASURED evidence/gaco_b2_post-O0.txt:15-33
- `is_angle_on_arc(NaN, 0, 1)` already returns false. EV:MEASURED evidence/gaco_b2_base-O0.txt:77 EV:SOURCE nscad/src/geometry/Geometry.cpp:712-720
- `nscad/README.md` has no `angle` contract; the header is the documented surface. EV:SOURCE nscad/include/nscad/geometry.hpp:518-519

### Q4. New test requirements

- TEST_CASE(Angle_NonFiniteReturnsNaN) EV:MEASURED evidence/gaco_b2_red.result.txt:9

### Q5. Edit specification

#### OP: REPLACE
- **FILE:** `nscad/src/geometry/Geometry.cpp`
- **LINES:** `293-295`
- **REPLACEMENT:**
```cpp
double Geometry::angle(const Point2D& from, const Point2D& to) noexcept {
    if (!finite_pt(from) || !finite_pt(to)) {
        return std::numeric_limits<double>::quiet_NaN();
    }
    return math::atan2(to.y - from.y, to.x - from.x);
}
```

#### OP: REPLACE
- **FILE:** `nscad/include/nscad/geometry.hpp`
- **LINES:** `518-519`
- **REPLACEMENT:**
```cpp
    /// Direction from 'from' to 'to' in (-pi, pi]. Returns 0 when the points coincide (direction undefined).
    /// A non-finite from or to coordinate returns quiet NaN.
    [[nodiscard]] static double angle(const Point2D& from, const Point2D& to) noexcept;
```

## 4. ACT-GEOMETRY-049 - DEFECT (`nscad/src/geometry/Geometry.cpp:434-458`)

### Q2. Breakage and contract risk

- Undocumented contract: CHANGE for Item 9 (offset_polygon_variable validates only the first n insets). Any non-finite inset in the full span returns empty. EV:SOURCE nscad/src/geometry/Geometry.cpp:441 EV:SOURCE Tree-2.1 EV:SOURCE Tree-2.2
- Base excess NaN, +Inf and -Inf insets on a 10x10 square with insets `[1,1,1,1]` return 4 vertices starting at `(1,1)`. An in-span NaN or Inf already returns empty. A short span returns empty. An extra finite inset `2` still returns 4 vertices. EV:MEASURED evidence/gaco_b2_base-O0.txt:55-72
- After the fix the excess NaN, +Inf and -Inf spans return empty. The finite inset-1 square still returns 4 vertices at `(1,1)` and `(9,1)`, ulp 0 against the miter oracle. The extra finite inset still returns 4 vertices. EV:MEASURED evidence/gaco_b2_post-O0.txt:57-65 EV:REFERENCE evidence/gaco_b2_oracle.ref.txt:18-19
- The envelope rectangle at `+/-1e8` with inset 1 returns 4 vertices starting at `(-99999999,-99999999)`, ulp 0 against the miter oracle, and the post-fix kernel keeps that result. EV:MEASURED evidence/gaco_b2_base-O0.txt:73-75 EV:MEASURED evidence/gaco_b2_post-O0.txt:69-71 EV:REFERENCE evidence/gaco_b2_oracle.ref.txt:28-29
- The twin `offset_edges` also returns 4 vertices for the same excess NaN span. That copy is listed as an excluded proposed row in Scope and is not edited in this unit. EV:MEASURED evidence/gaco_b2_base-O0.txt:76 EV:SOURCE nscad/src/polygon/PolygonOffset.cpp:966-969 EV:SOURCE Tree-3.2
- `polygon_offset.hpp:54-58` states only the short-span rule for `offset_edges`. EV:SOURCE nscad/include/nscad/polygon_offset.hpp:54-58

### Q4. New test requirements

- TEST_CASE(OffsetPolygonVariable_ExcessNaNRejected) EV:MEASURED evidence/gaco_b2_red.result.txt:11
- TEST_CASE(OffsetPolygonVariable_ExcessInfRejected) EV:MEASURED evidence/gaco_b2_red.result.txt:12

### Q5. Edit specification

#### OP: REPLACE
- **FILE:** `nscad/src/geometry/Geometry.cpp`
- **LINES:** `434-458`
- **REPLACEMENT:**
```cpp
std::vector<Point2D> Geometry::offset_polygon_variable(
    const std::vector<Point2D>& polygon,
    std::span<const double> edge_insets) noexcept {
    const std::size_t n = polygon.size();
    if (n < 3 || edge_insets.size() < n) {
        return {};
    }
    // non-finite input or overflow -> failure, never a NaN success
    for (const double inset : edge_insets) {
        if (!std::isfinite(inset)) {
            return {};
        }
    }
    for (std::size_t i = 0; i < n; ++i) {
        if (!finite_pt(polygon[i])) {
            return {};
        }
    }
    Polygon2D poly(polygon);
    Polygon2D result = offset_edges(poly, edge_insets);
    for (const Point2D& v : result.vertices) {
        if (!finite_pt(v)) {
            return {};
        }
    }
    return result.vertices;
}
```

#### OP: REPLACE
- **FILE:** `nscad/include/nscad/geometry.hpp`
- **LINES:** `528-530`
- **REPLACEMENT:**
```cpp
    /// Variable-inset offset of polygon. A span shorter than the vertex count,
    /// n < 3, a non-finite vertex, or any non-finite inset in the full span
    /// returns empty.
    [[nodiscard]] static std::vector<Point2D> offset_polygon_variable(
        const std::vector<Point2D>& polygon,
        std::span<const double> edge_insets) noexcept;
```

## 5. ACT-GEOMETRY-050 - DESIGN_DECISION (`nscad/src/geometry/Geometry.cpp:276-291`)

### Q2. Breakage and contract risk

- Undocumented contract: CHANGE for Item 11 (signed_area of a ring with a non-finite vertex). The current `Geometry::signed_area` declaration states no NaN rule. Owner decision: reject any NaN or Inf vertex with quiet NaN before the `n<3` check; keep finite `n<3` returning 0; leave `Polygon2D::signed_area` documented 0 unchanged. EV:SOURCE nscad/include/nscad/geometry.hpp:526 EV:SOURCE nscad/include/nscad/geometry.hpp:603-608 EV:SOURCE Tree-2.2 EV:SOURCE LES-INTERNAL-002
- Base finite 10x10 CCW square measures 100 and the CW square measures -100, both ulp 0. Finite `n<3` and the empty span measure 0. The post-fix kernel keeps those finite values. EV:MEASURED evidence/gaco_b2_base-O0.txt:36-39 EV:MEASURED evidence/gaco_b2_post-O0.txt:38-41 EV:REFERENCE evidence/gaco_b2_oracle.ref.txt:9 EV:REFERENCE evidence/gaco_b2_oracle.ref.txt:12
- Base 2-vertex NaN and Inf spans measure 0. A 4-vertex NaN ring measures NaN. A 4-vertex +Inf ring measures Inf and a -Inf ring measures -Inf. After the fix every measured NaN or Inf vertex returns NaN, including the 2-vertex spans. EV:MEASURED evidence/gaco_b2_base-O0.txt:40-45 EV:MEASURED evidence/gaco_b2_post-O0.txt:42-47
- `Polygon2D::signed_area` of the NaN square and the 2-vertex NaN span measures 0. EV:MEASURED evidence/gaco_b2_base-O0.txt:48-49
- The envelope square at `+/-1e8` measures `40000000000000000`, ulp 0, and the post-fix kernel keeps that value. A DBL_MAX finite square currently overflows to Inf; that overflow is outside the owner vertex-reject rule and stays Inf after the fix. EV:MEASURED evidence/gaco_b2_base-O0.txt:46-47 EV:MEASURED evidence/gaco_b2_post-O0.txt:48-49 EV:REFERENCE evidence/gaco_b2_oracle.ref.txt:15
- `nscad/README.md` has no `signed_area` contract. EV:SOURCE nscad/include/nscad/geometry.hpp:526

### Q4. New test requirements

- TEST_CASE(SignedArea_NonFiniteReturnsNaN) EV:MEASURED evidence/gaco_b2_red.result.txt:10

### Q5. Edit specification

#### OP: REPLACE
- **FILE:** `nscad/src/geometry/Geometry.cpp`
- **LINES:** `276-291`
- **REPLACEMENT:**
```cpp
double Geometry::signed_area(std::span<const Point2D> pts) noexcept {
    for (const Point2D& p : pts) {
        if (!finite_pt(p)) {
            return std::numeric_limits<double>::quiet_NaN();
        }
    }
    const std::size_t n = pts.size();
    if (n < 3) {
        return 0.0;
    }

    // Translation-invariant shoelace (fan around vertex 0): subtracting the
    // anchor keeps intermediate magnitudes at the polygon EXTENT scale, so
    // accuracy is preserved even at large coordinate magnitudes inside the envelope.
    const Point2D& o = pts[0];
    double sum = 0.0;
    for (std::size_t i = 1; i + 1 < n; ++i) {
        sum += (pts[i] - o).cross(pts[i + 1] - o);
    }
    return 0.5 * sum;
}
```

#### OP: REPLACE
- **FILE:** `nscad/include/nscad/geometry.hpp`
- **LINES:** `526`
- **REPLACEMENT:**
```cpp
    /// Signed shoelace area of pts, positive when counter-clockwise.
    /// Any NaN or Inf vertex returns quiet NaN, including a span shorter than 3.
    /// A finite span shorter than 3 returns 0.
    [[nodiscard]] static double signed_area(std::span<const Point2D> pts) noexcept;
```

## 6. ACT-GEOMETRY-053 - TEST_GAP (`nscad/tests/input_gate/geometry_non_finite.cpp:161-181`)

### Q2. Breakage and contract risk

- The listed input-gate file currently drives a NaN polygon vertex and a finite offset, and does not drive a non-finite `angle`, a non-finite `signed_area`, or an excess NaN or Inf inset. EV:SOURCE nscad/tests/input_gate/geometry_non_finite.cpp:169-183 EV:MEASURED evidence/gaco_b2_base-O0.txt:18 EV:MEASURED evidence/gaco_b2_base-O0.txt:40 EV:MEASURED evidence/gaco_b2_base-O0.txt:58-60
- Batch 1 already pinned the clip NaN box, the DBL_MAX clip span and the DBL_MAX extend overflow in the same file. EV:SOURCE nscad/tests/input_gate/geometry_non_finite.cpp:289-313
- Tree-3.2 requires the whole surface of a fix to be swept, including a driving test. EV:SOURCE Tree-3.2 EV:SOURCE LES-POLICY-011

### Q4. New test requirements

- TEST_CASE(Angle_NonFiniteReturnsNaN) EV:MEASURED evidence/gaco_b2_red.result.txt:9
- TEST_CASE(SignedArea_NonFiniteReturnsNaN) EV:MEASURED evidence/gaco_b2_red.result.txt:10
- TEST_CASE(OffsetPolygonVariable_ExcessNaNRejected) EV:MEASURED evidence/gaco_b2_red.result.txt:11
- TEST_CASE(OffsetPolygonVariable_ExcessInfRejected) EV:MEASURED evidence/gaco_b2_red.result.txt:12

### Q5. Edit specification

#### OP: APPEND
- **FILE:** `nscad/tests/input_gate/geometry_non_finite.cpp`
- **CONTENT:**
```cpp

TEST_CASE(Angle_NonFiniteReturnsNaN) {
    const Point2D origin{0.0, 0.0};
    const Point2D axis{10.0, 0.0};
    ASSERT_NEAR(Geometry::angle(origin, axis), 0.0, 0.0);
    ASSERT_NEAR(Geometry::angle(Point2D{1.0, 1.0}, Point2D{1.0, 1.0}), 0.0, 0.0);

    ASSERT_TRUE(std::isnan(Geometry::angle(Point2D{NaN, 0.0}, axis)));
    ASSERT_TRUE(std::isnan(Geometry::angle(Point2D{0.0, NaN}, axis)));
    ASSERT_TRUE(std::isnan(Geometry::angle(origin, Point2D{NaN, 0.0})));
    ASSERT_TRUE(std::isnan(Geometry::angle(origin, Point2D{0.0, NaN})));

    ASSERT_TRUE(std::isnan(Geometry::angle(Point2D{Inf, 0.0}, origin)));
    ASSERT_TRUE(std::isnan(Geometry::angle(Point2D{-Inf, 0.0}, origin)));
    ASSERT_TRUE(std::isnan(Geometry::angle(Point2D{0.0, Inf}, origin)));
    ASSERT_TRUE(std::isnan(Geometry::angle(Point2D{0.0, -Inf}, origin)));
    ASSERT_TRUE(std::isnan(Geometry::angle(origin, Point2D{Inf, 0.0})));
    ASSERT_TRUE(std::isnan(Geometry::angle(origin, Point2D{-Inf, 0.0})));
    ASSERT_TRUE(std::isnan(Geometry::angle(origin, Point2D{0.0, Inf})));
    ASSERT_TRUE(std::isnan(Geometry::angle(origin, Point2D{0.0, -Inf})));
    return true;
}

TEST_CASE(SignedArea_NonFiniteReturnsNaN) {
    const std::vector<Point2D> square{{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}};
    ASSERT_NEAR(Geometry::signed_area(square), 100.0, 0.0);

    const std::vector<Point2D> two{{0.0, 0.0}, {1.0, 0.0}};
    ASSERT_NEAR(Geometry::signed_area(two), 0.0, 0.0);

    const std::vector<Point2D> two_nan{{0.0, 0.0}, {NaN, 0.0}};
    ASSERT_TRUE(std::isnan(Geometry::signed_area(two_nan)));
    const std::vector<Point2D> two_inf{{0.0, 0.0}, {Inf, 0.0}};
    ASSERT_TRUE(std::isnan(Geometry::signed_area(two_inf)));

    const std::vector<Point2D> nan_sq{{0.0, 0.0}, {NaN, 0.0}, {10.0, 10.0}, {0.0, 10.0}};
    ASSERT_TRUE(std::isnan(Geometry::signed_area(nan_sq)));
    const std::vector<Point2D> inf_sq{{0.0, 0.0}, {Inf, 0.0}, {10.0, 10.0}, {0.0, 10.0}};
    ASSERT_TRUE(std::isnan(Geometry::signed_area(inf_sq)));
    const std::vector<Point2D> ninf_sq{{0.0, 0.0}, {-Inf, 0.0}, {10.0, 10.0}, {0.0, 10.0}};
    ASSERT_TRUE(std::isnan(Geometry::signed_area(ninf_sq)));
    const std::vector<Point2D> nan_y{{0.0, 0.0}, {10.0, NaN}, {10.0, 10.0}, {0.0, 10.0}};
    ASSERT_TRUE(std::isnan(Geometry::signed_area(nan_y)));
    return true;
}

TEST_CASE(OffsetPolygonVariable_ExcessNaNRejected) {
    const std::vector<Point2D> rect{{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}};
    const std::vector<double> insets{1.0, 1.0, 1.0, 1.0};
    const std::vector<Point2D> ok = Geometry::offset_polygon_variable(rect, insets);
    ASSERT_EQ(ok.size(), static_cast<std::size_t>(4));

    const std::vector<double> excess_nan{1.0, 1.0, 1.0, 1.0, NaN};
    ASSERT_TRUE(Geometry::offset_polygon_variable(rect, excess_nan).empty());
    return true;
}

TEST_CASE(OffsetPolygonVariable_ExcessInfRejected) {
    const std::vector<Point2D> rect{{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}};
    const std::vector<double> excess_pinf{1.0, 1.0, 1.0, 1.0, Inf};
    const std::vector<double> excess_ninf{1.0, 1.0, 1.0, 1.0, -Inf};
    ASSERT_TRUE(Geometry::offset_polygon_variable(rect, excess_pinf).empty());
    ASSERT_TRUE(Geometry::offset_polygon_variable(rect, excess_ninf).empty());
    return true;
}
```

## Proposed Backlog Additions

Next free proposed ACT ID: `PROPOSED:ACT-GEOMETRY-059`.

| ID | Target | Summary |
|---|---|---|
| `PROPOSED:ACT-GEOMETRY-059` | `nscad/src/polygon/PolygonOffset.cpp:966-969` | `offset_edges` validates only the first n distances; an excess NaN inset returns a 4-vertex ring. Future unit `polygon-offset`. |

## Phase 4 verification

Phase 4 applies this plan to the local twin `NSCAD_WIKI/nscad/` and builds outside the repository:

```text
mkdir -p /tmp/nscad-phase4-ga-angle-clip-offset
export TMPDIR=/tmp/nscad-phase4-ga-angle-clip-offset
cmake -S nscad -B /tmp/nscad-phase4-ga-angle-clip-offset/build -DCMAKE_BUILD_TYPE=Release
cmake --build /tmp/nscad-phase4-ga-angle-clip-offset/build
ctest --test-dir /tmp/nscad-phase4-ga-angle-clip-offset/build --output-on-failure
grep -En 'finite_pt\(from\)|finite_pt\(to\)' nscad/src/geometry/Geometry.cpp
grep -En 'for \(const double inset : edge_insets\)' nscad/src/geometry/Geometry.cpp
grep -En 'Any NaN or Inf vertex returns quiet NaN' nscad/include/nscad/geometry.hpp
```

## Plan History

`actions/plan-ga-angle-clip-offset-2-history/` is an unchanged copy of the Phase 3 plan folder (plan versions, reviews, evidence); each review binds its plan by PLAN-SHA256.

- [plan-v1.md](plan-ga-angle-clip-offset-2-history/plan-v1.md) sha256 `503e7516c9cb855527d4642ded036658ea69044f178c16475f21a9c6bdbf4324`, review [plan-review-v1.md](plan-ga-angle-clip-offset-2-history/plan-review-v1.md) (`PASS`)
- evidence: `plan-ga-angle-clip-offset-2-history/evidence/` (29 file(s))
- prep: [plan-prep.md](plan-ga-angle-clip-offset-2-history/plan-prep.md)
- q5-scan: [plan-prep-q5-v1.md](plan-ga-angle-clip-offset-2-history/plan-prep-q5-v1.md)
- verdicts: `plan-ga-angle-clip-offset-2-history/verdicts-v1.json` (1 file(s))
- review-fixes: `plan-ga-angle-clip-offset-2-history/review-fixes-v1.json` (1 file(s))
- dry-run: `plan-ga-angle-clip-offset-2-history/dryrun/` (5 file(s))
