# Fix Plan - `mod-policy` (Phase 3: ACT-POLICY-005, 009, 010, 011, 014, 015)

- **Target Repo:** Local twin `NSCAD_WIKI/nscad/` (`Unlimetless/nscad` untouched)
- **Audited Kernel Commit:** `c1d496b` (`c1d496b04d4fe134bff69658ae3d849988e183a9`, 2026-12-11; archive `audits/mod-policy/c1d496b/`)
- **Planned Against:** `nscad/` HEAD `c1d496b` (`git log -1 -- nscad`). Repo HEAD `935b63a`. `git diff --stat c1d496b HEAD -- nscad` is empty. Working tree clean.
- **Source Archives:** [verdict.md](../audits/mod-policy/c1d496b/verdict.md), [verify.md](../audits/mod-policy/c1d496b/verify.md)
- **Backlog:** [backlog.md](backlog.md) rows `ACT-POLICY-005` (`:23`), `ACT-POLICY-009` (`:32`), `ACT-POLICY-010` (`:33`), `ACT-POLICY-011` (`:34`), `ACT-POLICY-014` (`:37`), `ACT-POLICY-015` (`:38`). Deferred rows `ACT-POLICY-003` (`:21`), `ACT-POLICY-004` (`:22`), `ACT-POLICY-006` (`:24`), `ACT-POLICY-012` (`:35`), `ACT-POLICY-013` (`:36`), `ACT-POLICY-016` (`:39`).
- **Module Card:** [mod-policy.md](../wiki/sources/mod-policy.md) (`source_commit: c1d496b`)
- **Index:** `python3 scripts/query_index.py` on `wiki/_generated/codebase_index.json` at `source_commit c1d496b`. Static AST is a lower bound. Out-of-line definitions often report `callers=[]` while the header declaration holds the callers. Out-of-line methods are indexed under the unqualified name (`inverse`, `normalized`, `is_ccw`, `centroid`, `ensure_ccw`, `slice`).
- **ID map:** The action table in `verdict.md:449-461` renumbers these findings. Use backlog IDs below. Verdict table `ACT-POLICY-001` is backlog `009` (C03). Verdict `002` is backlog `010` (C04). Verdict `003` is backlog `011` (C05). Verdict `004` is backlog `005` (C06). Verdict `005` is backlog `012` (C08, deferred). Verdict `006` is backlog `013` (C15, deferred). Verdict `007` is backlog `014` (C03 tests). Verdict `008` is backlog `015` (C04 tests). Verdict `009` is backlog `016` (C08 tests, deferred).
- **Plan Status:** `COMPLETED (9106f00)` (applied to local twin `NSCAD_WIKI/nscad/` by `uygulayici`, verified via `ctest` 10/10 + `kernel_tests` 1728/1728 + `build_index.py` + `lint_wiki.py --strict`)

## Files Permitted to Edit in Phase 4

Production:

- `nscad/include/nscad/policy.hpp`
- `nscad/include/nscad/geometry.hpp` (comment only)
- `nscad/src/geometry/Geometry.cpp`
- `nscad/src/geometry/Transform2D.cpp`
- `nscad/src/constraint/Constraint.cpp`
- `nscad/src/polygon/Polygon.cpp`
- `nscad/src/polygon/PolygonSlice.cpp`
- `nscad/src/polygon/PolygonOffset.cpp`

Tests:

- `nscad/tests/geometry/bulge.cpp`
- `nscad/tests/geometry/transform2d_basics.cpp`
- `nscad/tests/geometry/geometry_primitives.cpp`
- `nscad/tests/geometry/constraint_solver.cpp`
- `nscad/tests/geometry/polygon_basics.cpp`
- `nscad/tests/geometry/polygon_slice.cpp`
- `nscad/tests/test_r420_size_conversion.cpp` (comment only)
- `nscad/tests/input_gate/associative_hatch_loop_cap.cpp` (comment only)

Phase 4 edits no other file. In particular it leaves unchanged: `nscad/src/geometry/Point.cpp`, `nscad/src/polygon/PolygonValidate.cpp`, `nscad/src/database/DatabaseValidation.cpp`, `nscad/src/selection/SpatialIndex.cpp`, `nscad/tests/tolerance/polygon_degenerate_area.cpp`, `actions/`, `audits/`, `wiki/`, and `Unlimetless/nscad`. It does not create `nscad/build/`.

Every path in the two lists above exists at `c1d496b`, except `actions/`, `audits/`, and `wiki/` (repo root, not under `nscad/`) and `Unlimetless/nscad` (outside this repo). `nscad/tests/geometry/polygon_degenerate_area.cpp` does not exist. The width-cut fixture is `nscad/tests/tolerance/polygon_degenerate_area.cpp`.

Land these pairs together, then run section 9 once: `005` with its tessellation test, the `bulge.cpp:49-51` assertion update, and the two comment updates; `009` with `014`; `010` with `015`; `011` with its polygon tests.

---

## 1. Scope

| ID | Kind | Target at `c1d496b` | Included? | Edit |
|---|---|---|---|---|
| `ACT-POLICY-005` | `DEFECT` | `Geometry.cpp:521`, `policy.hpp:42`, `geometry.hpp:522-523` | Yes | Remove the `0.01 rad` floor so `max_chord_error` is enforced below the `[2, 256]` cap. |
| `ACT-POLICY-009` | `DEFECT` | `Transform2D.cpp:131`, `transform2d.hpp:104-106` | Yes | `inverse()` rejects through `is_invertible()`. |
| `ACT-POLICY-010` | `DEFECT` | `Constraint.cpp:163` and the three same-predicate copies `:437`, `:449`, `:457`; `PolygonSlice.cpp:95`; `Point.cpp:15-20` is the reference | Yes | Inclusive `<= MIN_LEN_SQ` on those predicates. `Point.cpp` unchanged. |
| `ACT-POLICY-011` | `DEFECT` | `Polygon.cpp:79`, `:83`, `:97`; `PolygonSlice.cpp:100`; `PolygonOffset.cpp:869` | Yes | Swap the area constant to `MIN_LEN_SQ`. Keep each operator. |
| `ACT-POLICY-014` | `TEST_GAP` | `transform2d_basics.cpp:159-186`, `:238-253` | Yes | New `DET_EPS` boundary test. Existing `det = 0` tests stay. |
| `ACT-POLICY-015` | `TEST_GAP` | `geometry_primitives.cpp:622-628`, `constraint_solver.cpp` FixedDistance | Yes | `1 um` `normalized` and `FixedDistance` tests. |
| `ACT-POLICY-003` | `DESIGN_DECISION` | `policy.hpp:119-121` | Deferred (`OPEN`) | `nearly_equal` rounded subtraction. No edit proposed. |
| `ACT-POLICY-004` | `DESIGN_DECISION` | `policy.hpp:194-203` | Deferred (`OPEN`) | `checked_ceil_to_size` rejects `(-1, 0)`. No edit proposed. |
| `ACT-POLICY-006` | `DESIGN_DECISION` | `policy.hpp:123-125` | Deferred (`OPEN`) | `is_zero` single default across quantities. No edit proposed. |
| `ACT-POLICY-012` | `DESIGN_DECISION` | `policy.hpp:37`, `PolygonSlice.cpp:78`, `:82` | Deferred (`OPEN`) | `DENOM_EPS` scale. No edit proposed. |
| `ACT-POLICY-013` | `DESIGN_DECISION` | `MText.cpp:69-80`, `:85` | Deferred (`OPEN`) | `max_bytes = 0` fallback. No edit proposed. |
| `ACT-POLICY-016` | `TEST_GAP` | `PolygonSlice.cpp:78`, `:82` | Deferred (`OPEN`) | Large-coordinate `DENOM_EPS` tests. No edit proposed. |

Already `FIXED` and out of scope: `ACT-POLICY-001`, `ACT-POLICY-002`, `ACT-POLICY-007` (`5de45e3`), `ACT-POLICY-008` (`c1d496b`).

Kernel units stay canonical SI metres. `GEOMETRIC_EPS = 1e-6` m (`policy.hpp:26`). `MAX_COORDINATE = 1e8` m. `MIN_LEN_SQ = 1e-12` (`policy.hpp:34`) is bit-identical to `GEOMETRIC_EPS * GEOMETRIC_EPS` (`verdict.md:120`, V14). `DET_EPS = 1e-12` (`policy.hpp:35`). `AREA_EPS = 1e-5` (`policy.hpp:36`) stays an R-tree tie-break (`SpatialIndex.cpp:141`, `:176`). `TESSELLATION_CHORD_ERROR = 0.01` m (`policy.hpp:45`).

`tolerance_literal_gate` (`nscad/CMakeLists.txt:773`) forbids new tolerance literals under `src/` outside `policy.hpp`. Every production edit uses an existing `policy::` constant or deletes one. No new constant is added.

---

## 2. Evidence base

- C03 `DEFECT`, `verdict.md:93-108`. `is_invertible` / `validate` / `transform_selection` require `abs(det) > DET_EPS`. `inverse` rejects only `abs(det) < DET_EPS`. At `det == DET_EPS`, `is_invertible = 0`, `validate = SingularTransform`, `inverse ok = 1`, `inv_m00 = 1e12`. `verify.md:155` (V40). Zero production callers of `inverse` (V05, `verdict.md:100`). `abs(NaN) < DET_EPS` does not reject; `!(abs(det) > DET_EPS)` does (`verdict.md:105`).
- C04 `DEFECT`, `verdict.md:112-130`. `v = (GEOMETRIC_EPS, 0)` has `length_sq() == MIN_LEN_SQ` and `length() == GEOMETRIC_EPS`. `normalized()` returns `(0, 0)`. `Constraint.cpp:163` uses strict `<`, so a `FixedDistance` of 5 m collapses to 0 m only at that boundary (`collapse_window_count = 1`, V41, `verify.md:156`). `PolygonSlice.cpp:91` drops equality; `:95` keeps it.
- C05 `DEFECT`, `verdict.md:134-152`. Trapezoid `(0,0)-(0.5,0)-(0.5,2e-6)-(0.25,2e-6)` has area `7.5e-7` m^2 and short-edge `h^2 = 4e-12 > MIN_LEN_SQ`. `is_ccw` returns false. `centroid` returns the vertex average `(5/16, h/2)` instead of `(11/36, 4h/9)`, x-error `1/144` m. Control height `4 um`, area `1.5e-6`, is correct (V42, `verify.md:157`). `AREA_EPS = 1e-5` does not fix this. Three further sites: `Polygon.cpp:83`, `PolygonSlice.cpp:100`, `PolygonOffset.cpp:869` (`verdict.md:141`).
- C06 `DEFECT`, `verdict.md:156-175`. The `0.01 rad` floor overrides `0.01` m chord error above `R = 800.001667` m even under the 256 cap. N2 (`verify.md:158-159`, `:190-196`): quarter circle `R = 1000` has 159 points and sagitta `0.01235` m; quarter `R = 1e8` has 159 points and sagitta `1235.477` m; sweep `0.0105` rad at `R = 1e8` has 3 points and sagitta `344.53` m. `geometry.hpp:522-523` documents the cap and does not document the floor.
- C07 `CORRECT`, `verdict.md:179-193`. The 257-point result (256 steps plus the repeated endpoints counted as `steps + 1`) is the documented cap. This plan keeps that cap.
- Tests use the in-tree `TEST_CASE` macro (`test_framework.h`), `ASSERT_NEAR`, `ASSERT_TRUE`, `ASSERT_EQ`, `ASSERT_FALSE`. Each `ASSERT_*` expands to `return false` on failure (`test_framework.h:83-116`). `PI` is `nscad/include/nscad/geometry.hpp:33`. `kernel.h:19` includes `policy.hpp`, so `policy::` is visible in tests that include `kernel.h` and `using namespace nscad::kernel`.
- `kernel_tests` compiles with `NSCAD_BASE_STRICT_WARNING_FLAGS` (`nscad/CMakeLists.txt:46-54`: `-Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Wshadow -Wfloat-equal -Werror`) plus `-ffp-contract=off` (`:727`) and `nscad_apply_strict_warnings` (`:730`). `-Wall` includes `-Wreturn-type`, so a missing return is `-Werror=return-type`. `-Wfloat-equal` warns on `==` and `!=` of floating values, not on `<` or `<=`.

---

## 3. ACT-POLICY-005 - `tessellate_bulge` chord error

### Q1. Impact map

Index rule: section header.

- Definition `nscad::kernel::tessellate_bulge`, `nscad/src/geometry/Geometry.cpp:491` `[geometry]`. Direct callers on the definition: none. Callees: `math::acos` `nscad/src/math/TrigArc.cpp:87` `[math]`; `policy::checked_ceil_to_size` `policy.hpp:197` `[policy]`; `bulge_arc` `Geometry.cpp:322` `[geometry]`; `(anon)::chord_frame` `Geometry.cpp:47`; `ChordFrame::at` `Geometry.cpp:41`. Direct tests on the definition: none.
- Declaration `Geometry::tessellate_bulge`, `geometry.hpp:524`. One direct caller: `tessellate_polyline` `Geometry.cpp:427` `[geometry]`. Affected module: `geometry`. Direct and transitive tests named by the index: `nscad/tests/geometry/bulge.cpp`, `bulge_arc_math.cpp`, `bulge_polyline_shapes.cpp`, `bulge_tessellation_endpoints.cpp`, `nscad/tests/test_r420_size_conversion.cpp`.
- `tessellate_polyline` definition `Geometry.cpp:427`: callers none on the definition. Callees: `is_arc_bulge` `Geometry.cpp:318`, `Geometry::tessellate_bulge` `geometry.hpp:524`.
- Declaration `Geometry::tessellate_polyline`, `geometry.hpp:507`. One direct caller: `detail::hatch_loops` `nscad/src/hatch/HatchLoops.cpp:75` `[hatch]`. Transitive callers: `copy_selection` `Selection.cpp:505` `[selection]`, `transform_selection` `Selection.cpp:619` `[selection]`, `settle_hatch_loops` `HatchLoops.cpp:131`, `loops_from_boundaries` `Selection.cpp:487`, `detail::settle_loops` `refint.hpp:150` `[internal]`. Affected modules: `hatch`, `internal`, `selection`. Indirect flag on that chain: true. Direct tests: `bulge.cpp`, `bulge_arc_math.cpp`, `nscad/tests/input_gate/associative_hatch_loop_cap.cpp`. The index reports 22 transitive tests across atomicity (alloc, edit, selection), geometry (`hatch`, `dimension_text_angle`, selection contracts), input_gate (`edit_api_errors`, `hatch_loop_simplicity`, `polyline_bulge_rule`, `semantic_field`), refint (`copy_selection_hatch_ids`, `edit`, `hatch`), `test_error_contract`, and `test_math_migration_edit`.
- `--tolerance MIN_ARC_STEP_RAD`: `policy.hpp:42` and `Geometry.cpp:521` only. `--tolerance TESSELLATION_CHORD_ERROR`: `geometry.hpp:510`, `geometry.hpp:526`, `policy.hpp:45`.

### Q2. Breakage and contract risk

`Geometry.cpp:514-521` sets `dtheta` from `2 * acos(1 - max_chord_error / radius)` when `radius > max_chord_error` and `cos_half` is strictly inside `(-1, 1)`, then forces `dtheta` up to `policy::MIN_ARC_STEP_RAD` (`0.01`). Steps are then `ceil(|sweep| / dtheta)` clamped to `[2, 256]` (`Geometry.cpp:526-532`).

The floor binds only when that acos result is below `0.01` rad, which the verdict places above `R = 800.001667` m for the default `0.01` m chord error (`verdict.md:164`). When `radius <= max_chord_error`, `dtheta` stays `PI / 16` (`Geometry.cpp:514`), which is already above `0.01`, so deleting the floor does not change that path. When `cos_half` is not strictly inside `(-1, 1)`, `dtheta` also stays `PI / 16`. For the default chord `0.01` m, `cos_half` flushes to `1` only for radii far above `MAX_COORDINATE` (`0.01 / 1e8 = 1e-10`, well above 1 ulp of `1.0`). No extra acos guard is added. `checked_ceil_to_size` failure still leaves `steps = 256` (`Geometry.cpp:526-529`).

A tighter `max_chord_error` binds the same floor on a flatter arc. `Bulge_SagittaAboveDistIsArc` passes `1e-9` on a radius of about `250000` m (Q3). That is the existing test this plan must update.

Behavior change: an arc whose chord-derived step count is still at most 256 gets a sagitta at most `max_chord_error` instead of the `0.01` rad floor. At the 256 cap, `max_chord_error` stays not guaranteed. That cap is already the contract in `geometry.hpp:522-523` and C07.

`MIN_ARC_STEP_RAD` is an `inline constexpr` (`policy.hpp:42`), not a data-member. Removing it changes no struct layout. It is a source break only for an out-of-tree name `policy::MIN_ARC_STEP_RAD`. After the `Geometry.cpp` deletion and the two comment edits, the in-tree name is gone. The function signature of `tessellate_bulge` is unchanged (`geometry.hpp:524-526`).

### Q3. Existing tests

No test under `nscad/tests/` asserts the incorrect large-radius sagitta (`0.01235` m at `R = 1000`, or `1235` m at `R = 1e8`) as a value that must keep passing. One test locks the floor on a flat arc and is edited in Q5.

`nscad/tests/geometry/bulge.cpp:40-55` `Bulge_SagittaAboveDistIsArc` calls `Geometry::tessellate_bulge({0, 0}, {2, 0}, 2e-6, 1e-9)` at line 49, then:

- line 50: `ASSERT_EQ(pts.size(), std::size_t{3});`
- line 51: `ASSERT_NEAR(pts[1].y, -2e-6, 1e-18);`

Those two lines lock the `MIN_ARC_STEP_RAD` clamp. Chord `2`, bulge `2e-6`: sagitta `2e-6` m, radius `chord * (1 + bulge^2) / (4 * bulge) = 250000.000001` m (`Geometry.cpp:346`), sweep `4 * atan(2e-6) = 7.999999999989334e-6` rad (`Geometry.cpp:349`). `max_chord_error / radius` is about `4.0e-15`, which is `18` ulps of `1.0` (`36 * 2^-53`), so `cos_half` is strictly below `1` (`Geometry.cpp:516-517`). `dtheta = 2 * acos(cos_half)` is about `1.788139e-7` rad. `ceil(sweep / dtheta) = ceil(44.739) = 45`, so `pts.size()` becomes `46`.

With the floor, `dtheta` is raised to `0.01`, the raw count is below 2, and the clamp at `Geometry.cpp:531` yields 2 steps. The single interior sample is the apex, `y = -2e-6`. The step sagitta is `2 * R * sin(sweep / 8)^2`, about `5.000e-7` m, 500 times the requested `1e-9` m. After the floor is removed, sample 1 is near `p1` (`ChordFrame::at`, `Geometry.cpp:41-44`), at about `y = -1.738e-7`, and the apex falls between samples `i = 22` and `i = 23`. Both line 50 and line 51 fail. Q5 replaces lines 49-51. Lines 43-48 and 52-54 (kind, arc, length, area, bounds) do not depend on the floor and stay.

These tests stay valid. Their assertions are not edited. Two comments name the removed constant and are updated in Q5:

- `nscad/tests/test_r420_size_conversion.cpp:138-159` `TessellateBulgeStepCountStaysCapped`. Asserts `size` in `[2, 257]` and `size == 257` for bulge `1e6`, chord `1`, tolerance `1e-9`. The cap remains, so the assertions hold. The comment at `:138-142` claims `dtheta >= MIN_ARC_STEP_RAD`.
- `nscad/tests/input_gate/associative_hatch_loop_cap.cpp:104` `AssociativeHatch_OverCapBulge_RefusedUnchanged`. Asserts ring size `4352` (`17 * 256`). Bulge `1` is a semicircle (sweep `pi`, `geometry.hpp:394-395`). Radius is `10000 * sin(pi / 17)`, about `1837.50` m (`:6-8`). Without the floor, `dtheta` is about `0.006598` rad and each semicircle asks for `ceil(pi / 0.006598) = 477` steps, still above 256, so the cap still yields 256 and the closed ring stays `17 * 256 = 4352`. The comment at `:6-11` attributes that 256 to the `0.01` rad floor.
- `nscad/tests/geometry/bulge.cpp:206-219` `Bulge_TessellationDefaultIsPolicyChordError`. Chord `10` m, bulge `0.5`, radius a few metres. The floor does not bind.
- `nscad/tests/geometry/bulge_arc_math.cpp` `TessellatePolyline_VerticesAndClosedRing` uses metre-scale bulges. The floor does not bind.
- `nscad/tests/geometry/bulge.cpp:124-143` `FlatArc_TessellatedPointsOnArc` loops three cases at line 130. Assertions are `pts.size() >= 3` (line 136) and a point-on-arc depth check (lines 137-140). Leave both unchanged. The floor does not treat the three cases the same way:
  - `{2e7, 1e-9, 1e-3}`: radius about `5e15` m. `max_chord_error / radius = 2e-19`, far below 1 ulp of `1.0` (about `2.22e-16`), so `1.0 - max_chord_error / radius` rounds to `1.0` and `cos_half < 1.0` fails. `dtheta` stays `PI / 16`. `chord / radius = 4e-9` does not underflow. `PI / 16 > 0.01`, so the floor does not change this case.
  - `{2.0, 2e-6, 1e-9}`: the same arc as `Bulge_SagittaAboveDistIsArc` (chord `2` m, bulge `2e-6`, tolerance `1e-9`), centered on the origin. The floor binds. Steps go from 2 to 45. `pts.size() >= 3` still holds, and the extra samples still lie on the arc.
  - `{2.0, 0.5, 1e-6}`: radius `1.25` m, sweep about `1.8546` rad. Chord-derived `dtheta` is about `0.002530` rad, below `0.01`, so the floor binds. Steps go from 186 to a raw count of 734, which the cap clamps to 256. `pts.size() >= 3` and the point-on-arc check still hold.

### Q4. New tests

File: `nscad/tests/geometry/bulge.cpp`. Insert `TEST_CASE(TessellateBulge_ChordErrorHoldsBelowStepCap)` after the closing brace of `Bulge_TessellationDefaultIsPolicyChordError` (line 220 before Edit 6; Edit 6 is earlier in the file and shifts later line numbers). The following test is `Bulge_OneVertexAndABrokenBulgeAreRefused`. Anchor on the test name.

Pass `policy::TESSELLATION_CHORD_ERROR` explicitly. The sagitta of one equal angular step of angle `delta = sweep / steps` is `radius * (1 - cos(delta / 2))`, with `steps = pts.size() - 1` and `sweep = 4 * atan(bulge)`. Write it as `2 * radius * sin(delta / 4)^2`. That identity is exact. The `1 - cos` form cancels: at `R = 1e8` and `sweep = 0.005` (177 steps) it disagrees with the sin form by about `4e-9` m, and one ulp of `1.0` times `1e8` is about `1.1e-8` m. The true sagitta there is about `0.009975` m, so the cancelled form would still sit under `0.01`, but the test uses the sin form so the compare does not depend on that margin. `bulge.cpp` already includes `<cmath>` (line 9).

The helper returns `double` on every path. It contains no `ASSERT_*` (those expand to `return false` and would make the lambda a `bool` function). `steps` is cast with `static_cast<double>` before the division. The compares are `<=`, which `-Wfloat-equal` does not flag. `pts.size() <= 256` matches the form already compiled under these flags at `nscad/tests/test_r420_size_conversion.cpp:152` and `bulge.cpp:136`. `ASSERT_TRUE` returns from the test before the helper runs, so `steps` is at least 2.

Place chords so both endpoints stay inside `+/- 1e8` m: half-chord `R / sqrt(2)` for a quarter circle, and `R * sin(sweep / 2)` for the short arc.

1. Quarter circle, `R = 1000` m, `sweep = PI / 2`, bulge `tan(sweep / 4)`, endpoints `(-half, 0)` and `(half, 0)`. `bulge_to_arc` radius within `1e-6` of `1000`. Assert `3 <= size <= 256` and sagitta `<= TESSELLATION_CHORD_ERROR + 1e-9`. Do not assert an exact point count (that would lock acos rounding). The chord-derived count is 176 steps (177 points) and the sin-form sagitta is about `0.009957` m. The old tree has 158 steps and sagitta about `0.01235` m (`verdict.md:164`), so the sagitta assert fails before the fix. The `+ 1e-9` slack is far below that `0.0024` m gap. The size bound passes on both trees; it only rejects a result that hits the 257-point cap.
2. Short arc, `R = 1e8` m, `sweep = 0.005` rad (under the cap; the N2 witness at `0.0105` rad was 3 points and `344.53` m). Endpoints near `+/- 2.5e5` m. `bulge_to_arc` radius within `1.0` of `1e8` (1 ulp at `1e8` is about `1.5e-8`). Same size and sagitta asserts. The chord-derived count is 177 steps (178 points) and the sin-form sagitta is about `0.009975` m. The old floor clamps this sweep to 2 steps, sagitta about `78` m.
3. Quarter circle, `R = 1e8` m, same centered chord (half-chord about `7.071e7` m, inside the envelope). Assert `size == 257`. Do not assert sagitta `<= 0.01`. The chord-derived count is far above 256, so the documented cap applies (`geometry.hpp:522-523`, C07). The old floor produces 159 points (`verdict.md:164`), so this assert fails before the fix and fails if Phase 4 deletes the cap.

Do not retest non-finite bulge or non-positive chord error (`Geometry.cpp:499-508` already returns `{p1, p2}`; existing tests cover that).

### Q5. Edit specification

Edit 1. `nscad/include/nscad/policy.hpp:40-45`.

Current:

```cpp
// Named numerical contracts (previously unnamed literals):
inline constexpr double INV_SQRT_2         = 0.70710678118654752440; // 1/sqrt(2): oblique dimension tick direction
inline constexpr double MIN_ARC_STEP_RAD   = 0.01;  // Bulge tessellation minimum angular step guard
// Default largest distance (metres) between a tessellated arc and
// its chords, for callers that do not pass one.
inline constexpr double TESSELLATION_CHORD_ERROR = 0.01;
```

Replacement (delete the `MIN_ARC_STEP_RAD` line only):

```cpp
// Named numerical contracts (previously unnamed literals):
inline constexpr double INV_SQRT_2         = 0.70710678118654752440; // 1/sqrt(2): oblique dimension tick direction
// Default largest distance (metres) between a tessellated arc and
// its chords, for callers that do not pass one.
inline constexpr double TESSELLATION_CHORD_ERROR = 0.01;
```

Edit 2. `nscad/src/geometry/Geometry.cpp:514-521`.

Current:

```cpp
    double dtheta = PI / 16.0;
    if (radius > max_chord_error) {
        const double cos_half = 1.0 - max_chord_error / radius;
        if (cos_half > -1.0 && cos_half < 1.0) {
            dtheta = 2.0 * math::acos(cos_half);
        }
    }
    if (dtheta < policy::MIN_ARC_STEP_RAD) dtheta = policy::MIN_ARC_STEP_RAD;
```

Replacement (delete the floor line; leave the `PI / 16` fallback and the acos path):

```cpp
    double dtheta = PI / 16.0;
    if (radius > max_chord_error) {
        const double cos_half = 1.0 - max_chord_error / radius;
        if (cos_half > -1.0 && cos_half < 1.0) {
            dtheta = 2.0 * math::acos(cos_half);
        }
    }
```

Leave `Geometry.cpp:526-532` (the `[2, 256]` clamp and the `checked_ceil_to_size` fallback) unchanged.

Edit 3. `nscad/include/nscad/geometry.hpp:522-523`.

Current:

```cpp
    /// The step count is clamped to [2, 256]; at the 256 cap max_chord_error is
    /// not guaranteed.
```

Replacement:

```cpp
    /// The step count is clamped to [2, 256]. Below that cap, max_chord_error
    /// is the sagitta bound. At the 256 cap, max_chord_error is not guaranteed.
```

Edit 4. `nscad/tests/test_r420_size_conversion.cpp:138-142`. Comment only. Assertions at `:143-159` stay.

Current:

```cpp
// Caller audit, Geometry::tessellate_bulge: the step count is
// |sweep| / dtheta with |sweep| < 2*pi and dtheta >= MIN_ARC_STEP_RAD, so it
// stays below 2*pi / 0.01 (about 629) and never reaches the conversion
// limit. It is then clamped to [2, 256]. Extreme radii and tolerances must
// stay inside that cap (at most 257 points).
```

Replacement:

```cpp
// Caller audit, Geometry::tessellate_bulge: the step count is
// ceil(|sweep| / dtheta), then clamped to [2, 256]. Extreme radii and
// tolerances must stay inside that cap (at most 257 points).
```

Edit 5. `nscad/tests/input_gate/associative_hatch_loop_cap.cpp:6-11`. Comment only. `ASSERT_EQ(ring.size(), 4352)` stays. Bulge `1` is a semicircle (`geometry.hpp:394-395`). Say "on each semicircle".

Current:

```cpp
// 17 vertices at radius 10000 with bulge 1 is 17 semicircles. The arc
// radius is 10000*sin(pi/17), about 1837. The chord error 0.01 then asks
// for a step below MIN_ARC_STEP_RAD (0.01), so the step is 0.01,
// ceil(pi/0.01) is 315, and the tessellator clamps that to 256. A closed
// ring keeps n*steps points: 17*256 = 4352, which is over 4096. The step
// chord is about 22, far above MIN_LEN_SQ, so the cap sees all 4352.
```

Replacement:

```cpp
// 17 vertices at radius 10000 with bulge 1 is 17 semicircles. The arc
// radius is 10000*sin(pi/17), about 1837. The chord error 0.01 asks for
// more than 256 steps on each semicircle (dtheta about 0.006598,
// ceil(pi / 0.006598) = 477), and the tessellator clamps the step count
// to 256. A closed ring keeps n*steps points: 17*256 = 4352, which is
// over 4096. The step chord is about 22, far above MIN_LEN_SQ, so the
// cap sees all 4352.
```

Edit 6. `nscad/tests/geometry/bulge.cpp:49-51`, inside `Bulge_SagittaAboveDistIsArc`. Replace only these three lines. Lines 43-48 and 52-54 stay. `arc` is the `BulgeArc` filled at lines 44-45. Use `arc.radius` and `arc.sweep` from that call (`Geometry.cpp:346`, `:349`). Do not recompute the sweep with a second `atan`.

Current:

```cpp
    const std::vector<Point2D> pts = Geometry::tessellate_bulge(p1, p2, 2e-6, 1e-9);
    ASSERT_EQ(pts.size(), std::size_t{3});
    ASSERT_NEAR(pts[1].y, -2e-6, 1e-18);
```

Replacement. The step sagitta must be `2 * arc.radius * sin(sweep / (4 * steps))^2`. Do not write `radius * (1 - cos(...))`. At this radius the `1 - cos` cancellation is about `3e-11` m, and the true 45-step sagitta (`9.877e-10` m) sits only `1.2e-11` m under `1e-9`, so the cancelled form can fail the fixed tree. The sin form's error is negligible next to that gap. `<=` is not a float equality, so `-Wfloat-equal` does not fire. `ASSERT_*` returns from the test function, so the loop and the division run only after `size >= 3`.

```cpp
    const double chord_error = 1e-9;
    const std::vector<Point2D> pts = Geometry::tessellate_bulge(p1, p2, 2e-6, chord_error);
    ASSERT_TRUE(pts.size() >= 3);
    ASSERT_TRUE(pts.size() <= 257);
    double min_y = pts[0].y;
    for (const Point2D& p : pts) {
        if (p.y < min_y) {
            min_y = p.y;
        }
    }
    // Deepest sample, not pts[1]. With 45 steps the apex is between samples.
    ASSERT_TRUE(min_y >= -2e-6 - 1e-18);
    ASSERT_TRUE(min_y <= -2e-6 + chord_error);
    const double steps = static_cast<double>(pts.size() - 1);
    const double s = std::sin(std::abs(arc.sweep) / (4.0 * steps));
    const double step_sagitta = 2.0 * arc.radius * s * s;
    ASSERT_TRUE(step_sagitta <= chord_error);
```

On the current tree this replacement fails at `step_sagitta <= chord_error` (`5.000e-7 > 1e-9`). Size `3` and apex `y = -2e-6` still satisfy the other two checks, so those checks are not the detector. After Edit 2, steps is 45, size is 46, the deepest sample is about `9.877e-10` m above the apex (inside the band), and the step sagitta is about `9.877e-10` m.

Edit 7. Insert this test in `nscad/tests/geometry/bulge.cpp` after `Bulge_TessellationDefaultIsPolicyChordError` (see Q4 for the anchor). `<cmath>` is already included.

```cpp
// Below the 256-step cap, tessellation sagitta stays within the chord error.
// At the cap (quarter circle, R = 1e8 m) the documented cap applies.
// Sagitta uses 2*R*sin(delta/4)^2 so a large radius does not cancel.
TEST_CASE(TessellateBulge_ChordErrorHoldsBelowStepCap) {
    const double chord_error = policy::TESSELLATION_CHORD_ERROR;
    auto sagitta = [](double radius, double sweep, std::size_t steps) {
        const double s = std::sin(sweep / (4.0 * static_cast<double>(steps)));
        return 2.0 * radius * s * s;
    };

    {
        const double radius = 1000.0;
        const double sweep = PI / 2.0;
        const double half = radius / std::sqrt(2.0);
        const Point2D p1{-half, 0.0};
        const Point2D p2{half, 0.0};
        const double bulge = std::tan(sweep / 4.0);
        Point2D center;
        double got_r = 0.0, a0 = 0.0, a1 = 0.0;
        ASSERT_TRUE(Geometry::bulge_to_arc(p1, p2, bulge, center, got_r, a0, a1));
        ASSERT_NEAR(got_r, radius, 1e-6);
        const auto pts = Geometry::tessellate_bulge(p1, p2, bulge, chord_error);
        ASSERT_TRUE(pts.size() >= 3);
        ASSERT_TRUE(pts.size() <= 256);
        ASSERT_TRUE(sagitta(got_r, sweep, pts.size() - 1) <= chord_error + 1e-9);
    }

    {
        const double radius = 1e8;
        const double sweep = 0.005;
        const double half = radius * std::sin(sweep / 2.0);
        const Point2D p1{-half, 0.0};
        const Point2D p2{half, 0.0};
        const double bulge = std::tan(sweep / 4.0);
        Point2D center;
        double got_r = 0.0, a0 = 0.0, a1 = 0.0;
        ASSERT_TRUE(Geometry::bulge_to_arc(p1, p2, bulge, center, got_r, a0, a1));
        ASSERT_NEAR(got_r, radius, 1.0);
        const auto pts = Geometry::tessellate_bulge(p1, p2, bulge, chord_error);
        ASSERT_TRUE(pts.size() >= 3);
        ASSERT_TRUE(pts.size() <= 256);
        ASSERT_TRUE(sagitta(got_r, sweep, pts.size() - 1) <= chord_error + 1e-9);
    }

    {
        const double radius = 1e8;
        const double sweep = PI / 2.0;
        const double half = radius / std::sqrt(2.0);
        const Point2D p1{-half, 0.0};
        const Point2D p2{half, 0.0};
        const double bulge = std::tan(sweep / 4.0);
        const auto pts = Geometry::tessellate_bulge(p1, p2, bulge, chord_error);
        ASSERT_EQ(pts.size(), std::size_t{257});
    }
    return true;
}
```

Verification for this item is section 9. The log check is:

```
grep -En 'Bulge_SagittaAboveDistIsArc|TessellateBulge_ChordErrorHoldsBelowStepCap' "$BUILD/Testing/Temporary/LastTest.log"
```

On the unmodified tree, `Bulge_SagittaAboveDistIsArc` fails the new step-sagitta assert, `TessellateBulge_ChordErrorHoldsBelowStepCap` cases 1 and 2 fail the sagitta assert, and case 3 fails `size == 257`. After edits 1, 2, 6, and 7 they pass. `TessellateBulgeStepCountStaysCapped`, `FlatArc_TessellatedPointsOnArc`, and `AssociativeHatch_OverCapBulge_RefusedUnchanged` still pass.

---

## 4. ACT-POLICY-009 - `Transform2D::inverse` and `DET_EPS`

### Q1. Impact map

- Definition `nscad::kernel::inverse`, `nscad/src/geometry/Transform2D.cpp:129`. Signature `Transform2D (bool*) const noexcept`. Direct callers: none (matches V05, `verdict.md:100`). Callees: `Transform2D::determinant` `transform2d.hpp:100`, `Transform2D::identity` `transform2d.hpp:43`. Direct test: `nscad/tests/geometry/transform2d_basics.cpp`. Affected modules on the definition: none.
- `Transform2D::is_invertible`, `transform2d.hpp:104`, inline, `bool (double) const noexcept`, default `eps = DET_EPS`. Callee: `determinant`. Direct callers: `transform_selection` `Selection.cpp:619` `[selection]`, `validate` `Transform2D.cpp:154` `[geometry]`. `validate` itself has no indexed callers, so the blast stops. Affected modules: `geometry`, `selection`. Direct test: `transform2d_basics.cpp`. Transitive tests include atomicity (`edit_all_or_nothing`, `operation_scope`, `selection_edit_step`), geometry (`bulge_arc_math`, `dimension_text_angle`, `hatch`, `selection_insert_contract`, `selection_set_transforms`, `transform2d_basics`), input_gate (`edit_api_errors`, `hatch_loop_simplicity`, `polyline_bulge_rule`, `transform_snap_errors`), refint (`copy_selection_hatch_ids`, `edit`), `test_error_contract`, `test_math_migration_edit`.
- `--tolerance DET_EPS`: `policy.hpp:35`, `transform2d.hpp:104` (default argument), `Transform2D.cpp:131`.

This item edits only `Transform2D.cpp:129-137`. `is_invertible`, `validate`, and `transform_selection` stay as they are.

### Q2. Breakage and contract risk

`is_invertible` is `abs(determinant()) > eps` (`transform2d.hpp:104-106`). `inverse` today rejects only `abs(det) < DET_EPS` (`Transform2D.cpp:131`) and then multiplies by `1/det`. At exact `|det| == DET_EPS` (`1e-12`), `validate` returns `KernelError::SingularTransform` (`geometry.hpp:86`, comment value 27) while `inverse` returns success and a factor of `1e12` (`verdict.md:100`, `verify.md:155`). Scaling a coordinate by `1e12` maps a `1e-3` m input outside `MAX_COORDINATE` (`verdict.md:106`).

The fix calls `is_invertible()` with its default `DET_EPS`. That rejects `abs(det) <= DET_EPS` and a NaN determinant (`abs(NaN) > eps` is false). Failure contract stays: `*ok = false` when `ok != nullptr`, return `identity()` (`Transform2D.cpp:132-133`). The signature stays `inverse(bool* ok = nullptr) const noexcept` (`transform2d.hpp:114`). No `eps` parameter is added. `+/- 1` ulp around `DET_EPS` does not change: `nextafter(DET_EPS, 0)` is already rejected; `nextafter(DET_EPS, +inf)` is already accepted. An infinite determinant still passes `abs(Inf) > eps`; C03 does not require rejecting infinity. `validate` still reports `InvalidCoordinates` (`geometry.hpp:60`) for a non-finite entry before it reports `SingularTransform` (`Transform2D.cpp:155-161`).

### Q3. Existing tests

No test locks the wrong boundary `abs(det) == DET_EPS`.

- `transform2d_basics.cpp:159` `Transform2D_InverseAndSingularity` covers a round-trip of an invertible matrix and a singular matrix with `det = 0` (`:179-186`). Both stay valid.
- `transform2d_basics.cpp:238` `Transform2D_MirrorOfAPointAndASingularInverse` covers `scaling(0, 1)`, `det = 0` (`:247-250`). Stays valid.
- N4 (`verify.md:200`) records that those tests cover `det = 0` only.

### Q4. New tests

Specified under `ACT-POLICY-014`. This item does not add a second test. The `014` case is the detection for this defect: exact `|det| == DET_EPS` and a NaN determinant must fail `inverse` on the current tree and pass after the edit below.

### Q5. Edit specification

`nscad/src/geometry/Transform2D.cpp:129-137`.

Current:

```cpp
Transform2D Transform2D::inverse(bool* ok) const noexcept {
    const double det = determinant();
    if (std::abs(det) < policy::DET_EPS) {
        if (ok) *ok = false;
        return identity();
    }

    if (ok) *ok = true;
    const double inv_det = 1.0 / det;
```

Replacement (the rest of the function, `Transform2D.cpp:139-151`, stays):

```cpp
Transform2D Transform2D::inverse(bool* ok) const noexcept {
    if (!is_invertible()) {
        if (ok) *ok = false;
        return identity();
    }

    if (ok) *ok = true;
    const double det = determinant();
    const double inv_det = 1.0 / det;
```

A second `determinant()` call on the success path is the verdict's preferred single predicate (`verdict.md:107`). Do not change `validate` (`Transform2D.cpp:154-164`) or `is_invertible`.

Verification: section 9, together with the `014` test. Log check:

```
grep -En 'Transform2D_DetEpsBoundary' "$BUILD/Testing/Temporary/LastTest.log"
```

---

## 5. ACT-POLICY-014 - `DET_EPS` tests

### Q1. Impact map

Same symbols as section 4 Q1. This item edits only `nscad/tests/geometry/transform2d_basics.cpp`. No production caller, callee, or header changes. The new case calls `is_invertible`, `validate`, `inverse`, and `is_identity` on matrices built by `Transform2D(double, double, double, double, double, double)` (`transform2d.hpp:37-40`), which stores `(m00, m01, m02, m10, m11, m12)`. `det = m00 * 1 - 0 * 0`.

### Q2. Breakage and contract risk

Test-only. The assertions lock the public agreement `is_invertible() == false` implies `inverse` fails, at the single boundary C03 measured. They do not lock the inverse formula, a round-trip, or the amplified `inv_m00 = 1e12` value (`verify.md:155`). They do not change `validate`'s order: a NaN entry is `InvalidCoordinates`, not `SingularTransform` (`Transform2D.cpp:155-161`). Existing `det = 0` cases stay, so a regression that accepts a zero determinant still fails.

The `rejected` helper is a lambda whose body uses `ASSERT_*`. Those macros expand to `return false` (`test_framework.h:83-106`), so the lambda's return type is `bool`. It needs `return true` on the success path or `-Wreturn-type` fails the `kernel_tests` build (`nscad/CMakeLists.txt:47`, `:54`, `:725-730`). Each call has to be `ASSERT_TRUE(rejected(...))`. A bare call discards the `bool`. An inner failure, including `det == +/- DET_EPS` on the current tree, would then leave `Transform2D_DetEpsBoundary` passing.

### Q3. Existing tests

Section 4 Q3. None of them lock `abs(det) == DET_EPS` or a NaN determinant. Do not rewrite `Transform2D_InverseAndSingularity` or `Transform2D_MirrorOfAPointAndASingularInverse`.

### Q4. New tests

File: `nscad/tests/geometry/transform2d_basics.cpp`. The file ends at line 302 (`Transform2D_AMoveEqualsTheSameMove`). Append `TEST_CASE(Transform2D_DetEpsBoundary)` after line 302.

`test_framework.h` includes `<cmath>` (line 6) and does not include `<limits>`. Add `#include <limits>` immediately after the existing `#include <cmath>` at `transform2d_basics.cpp:4`. `std::nextafter` is already visible through that `<cmath>`. `std::numeric_limits<double>::quiet_NaN()` needs `<limits>`.

- `Transform2D(policy::DET_EPS, 0, 0, 0, 1, 0)`. Assert `!is_invertible()`, `validate() == SingularTransform`, `inverse` ok false, result `is_identity()`. This fails on the current tree (`inverse ok = 1`, `verify.md:155`).
- `Transform2D(-policy::DET_EPS, 0, 0, 0, 1, 0)`. Same rejection.
- `m00 = std::nextafter(policy::DET_EPS, 0.0)`. Same rejection. Passes before and after. Locks the closed side of the predicate.
- `m00 = std::nextafter(policy::DET_EPS, 1.0)`. Assert `is_invertible()`, `validate() == None`, `inverse` ok true. Do not read the inverse entries and do not compose a round-trip. Passes before and after.
- `Transform2D(quiet_NaN, 0, 0, 0, 1, 0)`. Assert `!is_invertible()`, `validate() == InvalidCoordinates`, `inverse` ok false, result `is_identity()`. The `inverse` / `is_identity` asserts fail on the current tree because `abs(NaN) < DET_EPS` is false (`verdict.md:105`).

The case does not sample rotations, translations, or `det` near `1`. Those stay with the existing tests.

### Q5. Edit specification

No production edit. Production edit is section 4 Q5.

Include edit, `nscad/tests/geometry/transform2d_basics.cpp:1-4`.

Current:

```cpp
// NSCAD 2D CAD Kernel - Transform2D Unit Tests
#include "test_framework.h"
#include "kernel.h"
#include <cmath>
```

Replacement:

```cpp
// NSCAD 2D CAD Kernel - Transform2D Unit Tests
#include "test_framework.h"
#include "kernel.h"
#include <cmath>
#include <limits>
```

Append after line 302:

```cpp
TEST_CASE(Transform2D_DetEpsBoundary) {
    auto rejected = [](const Transform2D& t) {
        ASSERT_FALSE(t.is_invertible());
        ASSERT_EQ(t.validate(), KernelError::SingularTransform);
        bool ok = true;
        const Transform2D inv = t.inverse(&ok);
        ASSERT_FALSE(ok);
        ASSERT_TRUE(inv.is_identity());
        return true;
    };
    ASSERT_TRUE(rejected(Transform2D(policy::DET_EPS, 0.0, 0.0, 0.0, 1.0, 0.0)));
    ASSERT_TRUE(rejected(Transform2D(-policy::DET_EPS, 0.0, 0.0, 0.0, 1.0, 0.0)));
    ASSERT_TRUE(rejected(Transform2D(std::nextafter(policy::DET_EPS, 0.0), 0.0, 0.0, 0.0, 1.0, 0.0)));

    const Transform2D above(std::nextafter(policy::DET_EPS, 1.0), 0.0, 0.0, 0.0, 1.0, 0.0);
    ASSERT_TRUE(above.is_invertible());
    ASSERT_EQ(above.validate(), KernelError::None);
    bool ok = false;
    (void)above.inverse(&ok);
    ASSERT_TRUE(ok);

    const double nan = std::numeric_limits<double>::quiet_NaN();
    const Transform2D broken(nan, 0.0, 0.0, 0.0, 1.0, 0.0);
    ASSERT_FALSE(broken.is_invertible());
    ASSERT_EQ(broken.validate(), KernelError::InvalidCoordinates);
    bool nan_ok = true;
    const Transform2D nan_inv = broken.inverse(&nan_ok);
    ASSERT_FALSE(nan_ok);
    ASSERT_TRUE(nan_inv.is_identity());
    return true;
}
```

`return true` is the success path of `rejected`. The three `ASSERT_TRUE(rejected(...))` calls are what fail the test when an assert inside `rejected` fails. The NaN case stays outside `rejected` because `validate()` is `InvalidCoordinates`, not `SingularTransform`.

Verification: section 9. Log check:

```
grep -En 'Transform2D_DetEpsBoundary' "$BUILD/Testing/Temporary/LastTest.log"
```

---

## 6. ACT-POLICY-010 - `MIN_LEN_SQ` and `normalized`

### Q1. Impact map

- `nscad::kernel::normalized`, `nscad/src/geometry/Point.cpp:15`. Callees: `policy::is_zero` `policy.hpp:123`, `Point2D::length` `geometry.hpp:325` (`length_sq` at `geometry.hpp:324`). Direct callers: `solve` `Constraint.cpp:96` `[constraint]` (standalone), `solve` `Constraint.cpp:173` `[constraint]` (`solve(CadDatabase&)`), `(anon)::compute_corners` `PolygonOffset.cpp:293` `[polygon]`. Transitive: `offset_entity` `EditOffset.cpp:275` `[edit]`, `solve_constraints` `Constraint.cpp:562`, `offset_edges` `PolygonOffset.cpp:950`, `offset_rings` `OffsetRings.cpp:738`, `offset` `PolygonOffset.cpp:937`, `offset_polygon_variable` `Geometry.cpp:271` `[geometry]`, `build_ring` `PolygonOffset.cpp:823`, `try_candidates` `PolygonOffset.cpp:876`, `compute_corners`. Affected modules: `constraint`, `edit`, `geometry`, `polygon`. Direct test: `geometry_primitives.cpp`. Transitive tests include `constraint_solver.cpp`, `geometry_primitives.cpp`, the concave-ortho offset family, `offset_rings`, `polygon_offset`, `polygon_validation`, `edit_offset`, atomicity constraint/edit/solve, `refint/constraint.cpp`, `test_correctness`, `test_determinism_audit`, `test_main`, and `tools/bench/bench_scenarios.cpp`.
- This item does not edit `Point.cpp`. The inclusive `is_zero(length)` contract (`policy.hpp:123-125`, `return std::abs(a) <= eps`) is the reference (`verdict.md:120`).
- Edited callers are the four `FixedDistance` ternaries that use strict `<` and then call `normalized()`: `Constraint.cpp:163` (standalone `solve`, the V41 path), `:437` (database line), `:449` (database two non-line centers), `:457` (database `entity_a == 0` anchors).
- `slice` `PolygonSlice.cpp:22`. Indexed callers: none (public API, lower bound). Callees include `area` `Polygon.cpp:73`, `validate` `PolygonValidate.cpp:195`, `distance_to_sq` `Point.cpp:27`. Direct tests: `polygon_slice.cpp`, `polygon_validation.cpp`. The edited line is the closing-edge pop at `:95`. The push at `:91` already uses `distance_to_sq > MIN_LEN_SQ` (equality drops) and stays.
- `--tolerance MIN_LEN_SQ` also reports strict `<` sites that this item does not edit. Inside `Constraint.cpp` those are `:127`, `:143`, `:352`, `:366`, `:396`, `:410`. Each uses strict `<` and then calls `normalized()` on the surviving vector, so exact `MIN_LEN_SQ` falls through and collapses. Standalone anchors: Parallel `:127`, Perpendicular `:143`. Database entity directions: Parallel `:352`, Perpendicular `:396`. Database anchor branch (`entity_a == 0` or `entity_b == 0`): Parallel `:366`, Perpendicular `:410`. That residual is outside the backlog target lines. Leave it.

`PolygonSlice.cpp:78` and `:82` use `DENOM_EPS`. That is `ACT-POLICY-012`. Leave both lines unchanged.

### Q2. Breakage and contract risk

`is_zero` is inclusive (`policy.hpp:124`). For the axis vector `(GEOMETRIC_EPS, 0)`, `length_sq() == MIN_LEN_SQ` and `length() == GEOMETRIC_EPS` (`verdict.md:120`). `Constraint.cpp:163` uses `<`, takes the `normalized()` arm, and writes a zero direction, so `anchor_b` collapses onto `anchor_a` (`verdict.md:120`, V41). The same ternary is copied at `:437`, `:449`, and `:457`. Editing `:163` alone leaves the database solver broken.

Changing `<` to `<=` makes those four arms take `Point2D{1, 0}` at exact `MIN_LEN_SQ`, matching `normalized()`'s zero result, and then places `anchor_b` (or the moved endpoint / center) at `anchor + (1, 0) * distance`. Above the boundary, `normalized()` still supplies the direction. Off-axis, `sqrt(length_sq)` and a squared compare can disagree by 1 ulp. The verified singularity is the axis case (`collapse_window_count = 1`). Tests use `(GEOMETRIC_EPS, 0)` and do not lock off-axis ulp behavior. `normalized()` is not rewritten in terms of `length_sq`.

`DatabaseValidation.cpp:509-510` rejects a line whose endpoints `nearly_equals` within `GEOMETRIC_EPS` (Chebyshev, inclusive) as `DegenerateLine`. A vector with Euclidean length `<= GEOMETRIC_EPS` has both components `<=` that length, so it is `nearly_equals`. A stored line cannot sit on the exact `1 um` window. The `:437` operator change does not move any line `add_line` currently accepts. It is still required so the four copies cannot diverge. Circle centers (`:449`) and pure anchors (`:163`, `:457`) can be exactly `1 um` apart. Do not write a test that `add_line`s a `1 um` segment.

`PolygonSlice.cpp:95` today pops a closing duplicate only when `distance_to_sq < MIN_LEN_SQ`, so equality keeps a degenerate closing edge (`verdict.md:120`). Changing `<` to `<=` matches `:91`. No public slice fixture forces a closing edge of exactly `MIN_LEN_SQ` without also locking intersection rounding. This plan does not add that fixture. The `1 um` equality window is locked by the `015` tests.

ABI: comparison operators only. No signature or layout change. `MIN_LEN_SQ` and `GEOMETRIC_EPS` values stay.

### Q3. Existing tests

No test locks the collapse.

- `geometry_primitives.cpp:622-628` `Point_AZeroVectorHasNoDirection` covers `(0, 0)` only (V52, `verdict.md:120`). Stays valid. `normalized()` is not edited, so it still passes.
- `geometry_primitives.cpp:590-618` `Policy_IsZero_ContractAndBoundaries` already locks inclusive `is_zero` at `+/- GEOMETRIC_EPS` and one ulp past. Do not duplicate it.
- `constraint_solver.cpp:128` `Constraint_FixedDistance_PointsSetApart` uses a `(0,0)-(3,4)` line. Not the boundary.
- `constraint_solver.cpp:207` is `nearly_equal` on a disabled constraint (V56, `verify.md:176`), not a length lock.
- `constraint_solver.cpp:388-397` standalone `FixedDistance` of coincident anchors `(2,3)-(2,3)`, distance `4`, expects `(6,3)`. Length `0` already takes the fallback. Stays valid.
- `constraint_solver.cpp:399-401` negative distance already expects failure. Do not duplicate.
- `constraint_solver.cpp:551-580` `Constraint_FixedDistance_SetsALineLengthAndACircleGap` uses centers `(0,0)` and `(3,0)`, distance `10`. Not the `1 um` boundary. Stays valid. The new circle test follows this shape. The test's closing brace is line 581. The file continues; see section 7.
- `polygon_slice.cpp:9` `Polygon_SliceAcross` and `:28` `Polygon_ASliceRefusesABrokenCutter` use areas of `100` or reject a bad cutter. Neither locks `<` versus `<=` at `MIN_LEN_SQ`.

### Q4. New tests

Specified under `ACT-POLICY-015`. No additional slice test (Q2). An ordinary unit-square slice passes before and after and does not detect this fix.

### Q5. Edit specification

`Point.cpp:15-20` stays:

```cpp
Point2D Point2D::normalized() const noexcept {
    const double len = length();
    if (policy::is_zero(len)) {
        return {0.0, 0.0};
    }
    return {x / len, y / len};
}
```

`PolygonSlice.cpp:91` stays `distance_to_sq > policy::MIN_LEN_SQ`.

Edit 1. `nscad/src/polygon/PolygonSlice.cpp:95`.

Current:

```cpp
        if (cleaned.size() > 1 && cleaned.front().distance_to_sq(cleaned.back()) < policy::MIN_LEN_SQ) {
```

Replacement:

```cpp
        if (cleaned.size() > 1 && cleaned.front().distance_to_sq(cleaned.back()) <= policy::MIN_LEN_SQ) {
```

Edit 2. The same operator change in all four `FixedDistance` ternaries. Current token at `Constraint.cpp:163`, `:437`, `:449`, and `:457`:

```cpp
(v.length_sq() < policy::MIN_LEN_SQ) ? Point2D{1.0, 0.0} : v.normalized()
```

Replacement at each of those four lines only:

```cpp
(v.length_sq() <= policy::MIN_LEN_SQ) ? Point2D{1.0, 0.0} : v.normalized()
```

Leave `Constraint.cpp:127`, `:143`, `:352`, `:366`, `:396`, and `:410` unchanged. Leave other `MIN_LEN_SQ` uses unchanged.

Verification: section 9, together with section 7. The tests that fail on the current tree are `Constraint_FixedDistance_AtGeometricEpsKeepsLength` (first anchor pair) and `Constraint_FixedDistance_CircleGapAtGeometricEps`.

---

## 7. ACT-POLICY-015 - `1 um` `normalized` and `FixedDistance` tests

### Q1. Impact map

Same `normalized` and `solve` symbols as section 6 Q1. This item edits only:

- `nscad/tests/geometry/geometry_primitives.cpp`. No include edit. The file's includes are `test_framework.h` (line 1), `kernel.h` (line 2), `<cstdint>` (line 3), and `<limits>` (line 4). It does not include `<cmath>` itself. `std::nextafter` is already visible because `test_framework.h:6` includes `<cmath>`, and `geometry_primitives.cpp:598` already calls `std::nextafter`.
- `nscad/tests/geometry/constraint_solver.cpp`. No include edit. Lines 4-6 already include `nscad/policy.hpp`, `<cmath>`, and `<limits>`.

No production edit beyond section 6.

### Q2. Breakage and contract risk

Test-only. The `normalized` case passes before and after because `Point.cpp` is unchanged. It locks the inclusive contract so a later exclusive change fails. The `FixedDistance` cases fail before section 6 and pass after it. The control one ulp above `GEOMETRIC_EPS` passes before and after and shows the fix does not move the open side. Axis inputs only (section 6 Q2). The circle fixture uses `add_circle`, not `add_line`, because `DatabaseValidation.cpp:509` rejects a `1 um` line.

### Q3. Existing tests

Section 6 Q3. None lock `length == GEOMETRIC_EPS`. `Point_AZeroVectorHasNoDirection` stays. Do not retest `(0, 0)`.

### Q4. New tests

1. `geometry_primitives.cpp`, insert `TEST_CASE(Point_NormalizedAtGeometricEpsIsZero)` after `Point_AZeroVectorHasNoDirection` (that test ends at line 629). The next test, `Bounds_AnEmptyBoxHoldsNothing`, starts at line 633. The file has 650 lines (649 newlines; line 650 is the final closing brace without a trailing newline). This is a mid-file insertion. No include is added.
   - `Point2D{policy::GEOMETRIC_EPS, 0}` normalizes to `(0, 0)` with tolerance `0`.
   - `Point2D{std::nextafter(policy::GEOMETRIC_EPS, 1.0), 0}` normalizes to x near `1`, y near `0`, tolerance `1e-12`.
2. `constraint_solver.cpp`, insert `TEST_CASE(Constraint_FixedDistance_AtGeometricEpsKeepsLength)` immediately after line 581, the closing brace of `Constraint_FixedDistance_SetsALineLengthAndACircleGap`. The next test, `Constraint_SolveRefusesAMissingEntityAndALockedLayer`, starts at line 583. The file ends at line 1158. This is a mid-file insertion, not an append at end of file. Standalone `ConstraintSolver`, the V41 path (`Constraint.cpp:96` / `:163`).
   - Anchors `(0, 0)` and `(GEOMETRIC_EPS, 0)`, distance `5`. After the fix, `anchor_b` is `(5, 0)` and `anchor_a` stays. Before the fix, `normalized()` returns zero and `anchor_b` collapses to `(0, 0)` (`verdict.md:120`).
   - Control: `anchor_b = (nextafter(GEOMETRIC_EPS, 1.0), 0)`, distance `5`, still ends at `(5, 0)`. Passes before and after.
3. Same file, insert `TEST_CASE(Constraint_FixedDistance_CircleGapAtGeometricEps)` immediately after the test from item 2, still before line 583's test. Two `add_circle` calls, centers `(0, 0)` and `(GEOMETRIC_EPS, 0)`, radii `1`, `FixedDistance` `5` between them (`entity_a` / `entity_b`, then `solve_constraints()`, matching `:551-580`). After the fix the second center is `(5, 0)` and the first center stays. This is the `:449` path. Before the fix the second center collapses onto the first.

### Q5. Edit specification

Production edits are section 6 Q5. No include lines are added to either test file (Q1).

Insert this body in `geometry_primitives.cpp` after line 629:

```cpp
TEST_CASE(Point_NormalizedAtGeometricEpsIsZero) {
    const Point2D on{policy::GEOMETRIC_EPS, 0.0};
    const Point2D unit = on.normalized();
    ASSERT_NEAR(unit.x, 0.0, 0.0);
    ASSERT_NEAR(unit.y, 0.0, 0.0);

    const Point2D above{std::nextafter(policy::GEOMETRIC_EPS, 1.0), 0.0};
    const Point2D dir = above.normalized();
    ASSERT_NEAR(dir.x, 1.0, 1e-12);
    ASSERT_NEAR(dir.y, 0.0, 1e-12);
    return true;
}
```

Insert these two bodies in `constraint_solver.cpp` after line 581 (before the test that starts at line 583). The file's last line is 1158.

```cpp
TEST_CASE(Constraint_FixedDistance_AtGeometricEpsKeepsLength) {
    ConstraintSolver solver;
    Constraint c;
    c.kind = ConstraintKind::FixedDistance;
    c.distance = 5.0;
    c.anchor_a = {0.0, 0.0};
    c.anchor_b = {policy::GEOMETRIC_EPS, 0.0};
    ASSERT_TRUE(solver.add(c));
    ASSERT_TRUE(solver.solve());
    ASSERT_NEAR(solver.constraints()[0].anchor_a.x, 0.0, 1e-9);
    ASSERT_NEAR(solver.constraints()[0].anchor_b.x, 5.0, 1e-9);
    ASSERT_NEAR(solver.constraints()[0].anchor_b.y, 0.0, 1e-9);

    solver.clear();
    c.anchor_b = {std::nextafter(policy::GEOMETRIC_EPS, 1.0), 0.0};
    ASSERT_TRUE(solver.add(c));
    ASSERT_TRUE(solver.solve());
    ASSERT_NEAR(solver.constraints()[0].anchor_b.x, 5.0, 1e-9);
    ASSERT_NEAR(solver.constraints()[0].anchor_b.y, 0.0, 1e-9);
    return true;
}
```

```cpp
TEST_CASE(Constraint_FixedDistance_CircleGapAtGeometricEps) {
    CadDatabase db;
    const uint64_t a = db.add_circle({0.0, 0.0}, 1.0);
    const uint64_t b = db.add_circle({policy::GEOMETRIC_EPS, 0.0}, 1.0);
    ASSERT_TRUE(a > 0 && b > 0);

    Constraint gap;
    gap.kind = ConstraintKind::FixedDistance;
    gap.entity_a = a;
    gap.entity_b = b;
    gap.distance = 5.0;
    ASSERT_TRUE(db.add_constraint(gap));
    ASSERT_TRUE(db.solve_constraints());

    ASSERT_NEAR(db.get_entity(a)->center_pt().x, 0.0, 1e-9);
    ASSERT_NEAR(db.get_entity(a)->center_pt().y, 0.0, 1e-9);
    ASSERT_NEAR(db.get_entity(b)->center_pt().x, 5.0, 1e-9);
    ASSERT_NEAR(db.get_entity(b)->center_pt().y, 0.0, 1e-9);
    return true;
}
```

Verification: section 9. Log check:

```
grep -En 'Point_NormalizedAtGeometricEpsIsZero|Constraint_FixedDistance_AtGeometricEpsKeepsLength|Constraint_FixedDistance_CircleGapAtGeometricEps' "$BUILD/Testing/Temporary/LastTest.log"
```

---

## 8. ACT-POLICY-011 - area threshold

### Q1. Impact map

Chosen threshold: `policy::MIN_LEN_SQ` (`1e-12` m^2, `policy.hpp:34`). Not `AREA_EPS`. Not a new scale-aware helper. Not `Polygon2D::validate`'s width cut.

Five sites, operators kept, constant swapped:

- `Polygon2D::is_ccw` `Polygon.cpp:78-79`. Callee: `signed_area` `Polygon.cpp:65`. Direct callers: `offset_edges` `PolygonOffset.cpp:950`, `detail::construction_ring` `OffsetRings.cpp:85`, `detail::offset_rings_by_boolean` `OffsetRings.cpp:665`, `detail::ccw_ring` `OffsetRings.cpp:356`. Transitive includes `offset_entity` `EditOffset.cpp:275`, `offset_rings`, `inset_parts` `:452`, `union_piece` `:431`, `outset_parts` `:464`, `shrink_holes` `:402`, `subtract_piece` `:366`, `offset` `:937`, `offset_polygon_variable` `Geometry.cpp:271`. Affected modules: `edit`, `geometry`, `polygon`. Direct tests include concave-ortho offset/boolean/real-scale, `hatch`, `offset_rings`, `polygon_basics`, `polygon_offset`, `region_basics`, `hatch_stored_loops`.
- `Polygon2D::ensure_ccw` `Polygon.cpp:82-83`. Callee: `signed_area`. Direct callers: `offset_edges` `:950`, `hatch_loops` `HatchLoops.cpp:75` `[hatch]`, `construction_ring` `OffsetRings.cpp:85`, `ccw_ring` `:356`, `detail::(anon)::same_ring` `HatchLoops.cpp:48`. Affected modules: `edit`, `geometry`, `hatch`, `internal`, `polygon`, `selection`. Direct tests: `offset_rings.cpp`, `polygon_basics.cpp`. The index truncates transitive tests at 30 (`+5` more).
- `Polygon2D::centroid` `Polygon.cpp:88`, the `is_zero(sa)` call at `:97`. Indexed callers: none (lower bound). Callees include `is_zero` `policy.hpp:123`, `signed_area` `Polygon.cpp:65`, `internal::all_finite` `Polygon.cpp:34`. Direct tests: `concave_ortho_placement_locks.cpp`, `polygon_basics.cpp`, `input_gate/polygon_validation.cpp`.
- `Polygon2D::area` `Polygon.cpp:73` is not edited. Its caller `slice` uses `poly.area()` at `PolygonSlice.cpp:100`, which is edited. Other `area` callers (`Region::area` `region.hpp:23`, and transitively `PolyBoolResult::total_shape_area` `polygon_boolean.hpp:62`) keep calling `std::abs(signed_area())`. `Bounds2D::area` `geometry.hpp:375` is a different symbol.
- `(anon)::build_ring` `PolygonOffset.cpp:823`, area test at `:869`. Caller: `try_candidates` `PolygonOffset.cpp:876`. Callees include `signed_area`, `is_simple` `PolygonValidate.cpp:155`. Transitive: `offset_entity`, `offset_edges`, `offset_rings`, `offset`, `offset_polygon_variable`. Direct tests: none. Transitive tests are the offset family (`edit_offset`, concave-ortho offset, `offset_rings`, `polygon_offset`, `polygon_validation`, atomicity edit tests, `test_correctness`, `test_determinism_audit`, `test_main`, bench).

`signed_area` returns `0` for `n < 3` or a non-finite vertex (`Polygon.cpp:65-70`). `raw_signed_area` is a translation-invariant fan about vertex 0 (`Polygon.cpp:47-61`).

### Q2. Breakage and contract risk

`is_ccw`, `ensure_ccw`, and `centroid` compare a signed area in m^2 with `GEOMETRIC_EPS` in metres (`verdict.md:141`, `:148`). The V42 trapezoid has area `7.5e-7` m^2, which is below `1e-6` and above `1e-12`, with a non-collapsed short edge (`4e-12 > MIN_LEN_SQ`).

`MIN_LEN_SQ` is already m^2 and bit-identical to `GEOMETRIC_EPS * GEOMETRIC_EPS` (`verdict.md:120`). One-token replacement. It accepts the `7.5e-7` trapezoid. It does not newly reject a polygon whose area is already above `1e-6`. A scale-aware cut of `GEOMETRIC_EPS * longest_edge` would newly reject some polygons that pass today (a `1e8` m by `1e-6` m triangle has area `50` m^2, above `1e-6` and below a `100` m^2 scale-aware cut). Shoelace noise at extent `1e8` m is on the order of `1` m^2, which already exceeds the old `1e-6` threshold, so lowering the cut to `1e-12` does not start accepting that noise. Residual, unchanged by this plan: a fixed `1e-12` m^2 does not absorb about `1` m^2 of shoelace noise at `MAX_COORDINATE`. That gap exists under the old threshold too.

Keep each operator:

- `is_ccw`: `signed_area() > policy::MIN_LEN_SQ` (strict). Exact `MIN_LEN_SQ` stays not-CCW.
- `ensure_ccw`: `signed_area() < -policy::MIN_LEN_SQ` (strict). Exact `-MIN_LEN_SQ` is not reversed. A zero-area ring is not reversed.
- `centroid`: `policy::is_zero(sa, policy::MIN_LEN_SQ)`. Keeps inclusive `<=` and the NaN-false behavior of `is_zero` (`policy.hpp:124`). `ACT-POLICY-006` stays deferred.
- `PolygonSlice.cpp:100`: `poly.area() > policy::MIN_LEN_SQ`. `area()` is absolute (`Polygon.cpp:75`).
- `PolygonOffset.cpp:869`: `signed_area() <= policy::MIN_LEN_SQ`. Keep the signed compare. A negative area of any magnitude still fails `<=` and the ring is dropped. Do not switch this site to `std::abs`.

`AREA_EPS` stays. `validate()` (`PolygonValidate.cpp:234`, `thinner_than_width_cut`) is a separate width cut and is not edited. The V42 trapezoid is a valid orientation/centroid witness and is not a `validate()` fixture: a `2 um` height strip fails the width cut. Leave `nscad/tests/tolerance/polygon_degenerate_area.cpp` unchanged.

`slice` returns empty when `validate()` fails (`PolygonSlice.cpp:24`). The area check runs on clipped pieces only (`:100`). An unsplit polygon returns the original without that check (`:57-58`). The slice test therefore uses a parent tall enough to pass `validate()` and a cut that creates a thin piece afterwards.

Classification change is limited to polygons whose absolute area lies in `(1e-12, 1e-6]`. Existing metre-scale tests sit far above that band.

### Q3. Existing tests

No test locks the wrong area classification.

- `polygon_basics.cpp:7` `Polygon_ShoelaceAreaAndPerimeter` and `:31` `Polygon_OrientationAndEnsureCCW` use areas `200`, `75`, and `50`.
- `polygon_basics.cpp` `Polygon_AreaAndCentroidAtLargeOffsets` uses a `30 x 40` ring, area `1200`.
- `polygon_basics.cpp:86-92` `Polygon_AFlatRingAveragesItsVertices` is collinear, area `0`, centroid `(5, 0)`. It stays on the vertex-average path under `is_zero(sa, MIN_LEN_SQ)`.
- `polygon_slice.cpp` areas are `100` or a rejected cutter (section 6 Q3).
- `is_ccw` callers in tests are metre-scale or larger rings. None expect `is_ccw == false` for a polygon in `(1e-12, 1e-6]`.
- Offset tests use areas of order `1` m^2 or larger. None assert that a ring with area in `(1e-12, 1e-6]` is empty. `build_ring` is an anonymous function (`PolygonOffset.cpp:823`) with no direct test. This plan adds no offset test. The `:869` constant swap is still required so the fifth site matches the other four (`verdict.md:141`).

`nscad/tests/tolerance/polygon_degenerate_area.cpp` locks `validate()`'s width cut (height `2 * GEOMETRIC_EPS` degenerate, height `3 * GEOMETRIC_EPS` valid). Leave that file unchanged.

### Q4. New tests

1. `nscad/tests/geometry/polygon_basics.cpp`. Append `TEST_CASE(Polygon_ThinTrapezoidKeepsOrientationAndCentroid)` after `Polygon_AFlatRingAveragesItsVertices` (file ends at line 100). Vertices `(0,0), (0.5,0), (0.5,h), (0.25,h)` with `h = 2e-6`.
   - `is_ccw()` true. `signed_area` near `7.5e-7`, tolerance `1e-18`. Centroid x near `11.0/36.0`, tolerance `1e-12`. Centroid y near `4*h/9`, tolerance `1e-15`. Those tolerances are far tighter than the `1/144` m vertex-average error, so the old path fails (`verdict.md:141`).
   - `ensure_ccw()` on that CCW ring does not reverse: `vertices[0]` stays `(0, 0)` and `vertices[1].x` stays `0.5`.
   - CW copy, reverse vertex order. `is_ccw()` false before `ensure_ccw` (negative area is not `>` either threshold, so this assert passes before and after). After `ensure_ccw`, `is_ccw()` true and `vertices[0]` equals the pre-call last vertex. The old code does not flip because `-7.5e-7` is not `< -1e-6` (`Polygon.cpp:83`). This is the `ensure_ccw` witness.
   - Guard: collinear `(0,0), (5,0), (10,0)`, `ensure_ccw` does not reverse (`vertices[0]` stays `(0,0)`, `vertices[2].x` stays `10`). Passes before and after. Stops an accidental `signed_area() < 0` that would flip exact zeros. `Polygon_AFlatRingAveragesItsVertices` already locks the area-0 centroid.

2. `nscad/tests/geometry/polygon_slice.cpp`. Append `TEST_CASE(PolygonSlice_ThinPieceBelowLinearEpsIsKept)` after `Polygon_ASliceRefusesABrokenCutter` (file ends at line 35).
   - Parent `(0,0), (0.4,0), (0.4,1e-3), (0,1e-3)`. Height `1e-3` m passes `validate` (the width cut is about `2 um`). `ASSERT_EQ(rect.validate(), KernelError::None)`.
   - Cut on `y = 2e-6` from `(0, 2e-6)` to `(0.4, 2e-6)`. Thin piece `0.4` by `2e-6`, area `8e-7`, which is `< 1e-6` (old code drops it, `PolygonSlice.cpp:100`) and `> 1e-12` (new code keeps it). Short-edge `length_sq = 4e-12 > MIN_LEN_SQ`, so the vertex cleaner keeps the edge. Bottom vertices are `2e-6` from the cut, above `GEOMETRIC_EPS`, so they sit outside the on-line band (`PolygonSlice.cpp:71-72`).
   - Assert `pieces.size() == 2` and the smaller area is near `8e-7` with tolerance `1e-12`. Do not lock which index is the thin piece. `size != 2` is the old-bug detector.
   - Do not feed the `2 um` trapezoid to `slice`. `validate()` rejects that height before the area check (`PolygonSlice.cpp:24`).

### Q5. Edit specification

Edit 1. `nscad/src/polygon/Polygon.cpp:6-8` comments, so they match the predicates.

Current:

```cpp
//   Polygon2D::is_ccw          - true when signed area is positive
//   Polygon2D::ensure_ccw      - reverses vertices if signed area is negative
//   Polygon2D::centroid        - area-weighted centroid (or vertex average if zero-area)
```

Replacement:

```cpp
//   Polygon2D::is_ccw          - true when signed area is above MIN_LEN_SQ
//   Polygon2D::ensure_ccw      - reverses vertices when signed area is below -MIN_LEN_SQ
//   Polygon2D::centroid        - area-weighted centroid (or vertex average when abs(area) <= MIN_LEN_SQ)
```

Edit 2. `Polygon.cpp:79`.

Current: `return signed_area() > policy::GEOMETRIC_EPS;`

Replacement: `return signed_area() > policy::MIN_LEN_SQ;`

Edit 3. `Polygon.cpp:83`.

Current: `if (signed_area() < -policy::GEOMETRIC_EPS) {`

Replacement: `if (signed_area() < -policy::MIN_LEN_SQ) {`

Edit 4. `Polygon.cpp:97`.

Current: `if (policy::is_zero(sa)) {`

Replacement: `if (policy::is_zero(sa, policy::MIN_LEN_SQ)) {`

Edit 5. `PolygonSlice.cpp:100`.

Current: `if (poly.size() >= 3 && poly.area() > policy::GEOMETRIC_EPS) {`

Replacement: `if (poly.size() >= 3 && poly.area() > policy::MIN_LEN_SQ) {`

Edit 6. `PolygonOffset.cpp:869`.

Current: `if (state.result.signed_area() <= policy::GEOMETRIC_EPS || !state.result.is_simple()) {`

Replacement: `if (state.result.signed_area() <= policy::MIN_LEN_SQ || !state.result.is_simple()) {`

Edit 7. Append to `polygon_basics.cpp`:

```cpp
TEST_CASE(Polygon_ThinTrapezoidKeepsOrientationAndCentroid) {
    const double h = 2e-6;
    Polygon2D trap{{0.0, 0.0}, {0.5, 0.0}, {0.5, h}, {0.25, h}};
    ASSERT_TRUE(trap.is_ccw());
    ASSERT_NEAR(trap.signed_area(), 7.5e-7, 1e-18);
    const Point2D c = trap.centroid();
    ASSERT_NEAR(c.x, 11.0 / 36.0, 1e-12);
    ASSERT_NEAR(c.y, 4.0 * h / 9.0, 1e-15);

    trap.ensure_ccw();
    ASSERT_NEAR(trap.vertices[0].x, 0.0, 0.0);
    ASSERT_NEAR(trap.vertices[0].y, 0.0, 0.0);
    ASSERT_NEAR(trap.vertices[1].x, 0.5, 0.0);

    Polygon2D cw{{0.0, 0.0}, {0.25, h}, {0.5, h}, {0.5, 0.0}};
    ASSERT_FALSE(cw.is_ccw());
    const Point2D last = cw.vertices.back();
    cw.ensure_ccw();
    ASSERT_TRUE(cw.is_ccw());
    ASSERT_NEAR(cw.vertices[0].x, last.x, 0.0);
    ASSERT_NEAR(cw.vertices[0].y, last.y, 0.0);

    Polygon2D flat{{0.0, 0.0}, {5.0, 0.0}, {10.0, 0.0}};
    flat.ensure_ccw();
    ASSERT_NEAR(flat.vertices[0].x, 0.0, 0.0);
    ASSERT_NEAR(flat.vertices[2].x, 10.0, 0.0);
    return true;
}
```

The CW vertex order above is the reverse of `(0,0), (0.5,0), (0.5,h), (0.25,h)` written from the original first vertex the other way: `(0,0), (0.25,h), (0.5,h), (0.5,0)`. Signed area is `-7.5e-7`. After `std::reverse`, `vertices[0]` is the pre-call back vertex `(0.5, 0)`.

Edit 8. Append to `polygon_slice.cpp`:

```cpp
TEST_CASE(PolygonSlice_ThinPieceBelowLinearEpsIsKept) {
    Polygon2D rect{{0.0, 0.0}, {0.4, 0.0}, {0.4, 1e-3}, {0.0, 1e-3}};
    ASSERT_EQ(rect.validate(), KernelError::None);
    const auto pieces = slice(rect, Point2D{0.0, 2e-6}, Point2D{0.4, 2e-6});
    ASSERT_EQ(pieces.size(), std::size_t{2});
    const double a0 = pieces[0].area();
    const double a1 = pieces[1].area();
    const double small = a0 < a1 ? a0 : a1;
    ASSERT_NEAR(small, 8e-7, 1e-12);
    return true;
}
```

Verification: section 9. Log check:

```
grep -En 'Polygon_ThinTrapezoidKeepsOrientationAndCentroid|PolygonSlice_ThinPieceBelowLinearEpsIsKept' "$BUILD/Testing/Temporary/LastTest.log"
```

On the unmodified tree, `is_ccw` / centroid / CW `ensure_ccw` fail, and the slice returns fewer than 2 pieces. The collinear guard passes on both trees.

---

## 9. Phase 4 verification

Run this once after every permitted edit in sections 3-8. Do not configure or build inside `nscad/`. Do not point `-S` at `Unlimetless/nscad`. Use POSIX `grep -En` (never `rg`). An `hc` shell may lack `rg` on `PATH`.

```
mkdir -p /tmp/nscad-phase4-mod-policy
BUILD=$(mktemp -d /tmp/nscad-phase4-mod-policy/build.XXXXXX)
mkdir -p "$BUILD/tmp"
export TMPDIR="$BUILD/tmp"
cmake -S /Users/ibrahim/NSCAD_WIKI/nscad -B "$BUILD" -DCMAKE_BUILD_TYPE=Release -DNSCAD_BUILD_TESTS=ON
cmake --build "$BUILD"
ctest --test-dir "$BUILD" --output-on-failure
grep -En 'Bulge_SagittaAboveDistIsArc|TessellateBulge_ChordErrorHoldsBelowStepCap|Transform2D_DetEpsBoundary|Point_NormalizedAtGeometricEpsIsZero|Constraint_FixedDistance_AtGeometricEpsKeepsLength|Constraint_FixedDistance_CircleGapAtGeometricEps|Polygon_ThinTrapezoidKeepsOrientationAndCentroid|PolygonSlice_ThinPieceBelowLinearEpsIsKept' "$BUILD/Testing/Temporary/LastTest.log"
```

`TMPDIR` is required because several tests call `std::filesystem::temp_directory_path()` (`hostile_characterization.cpp`, `associative_hatch_loop_cap.cpp`, `save_error.cpp`, `save_load_limits.cpp`). Keeping it under `/tmp/nscad-phase4-mod-policy/` stops those files landing in the repo.

`ctest` includes `kernel_tests` (`CMakeLists.txt:771`) and `tolerance_literal_gate` (`:773`) plus the per-form gates. The gate must pass: this plan adds no numeric tolerance literal under `src/`. Record the `kernel_tests` pass count from `Testing/Temporary/LastTest.log`. Do not expect a historical count from `ACT-POLICY-008`; this plan adds `TEST_CASE` bodies inside the one `kernel_tests` binary. `kernel_alloc_probe_tests` (`CMakeLists.txt:876`) is part of the same `ctest` invocation when the build enables it. Record its result. Do not invent a total.

After `ctest`:

- `find /Users/ibrahim/NSCAD_WIKI/nscad -maxdepth 2 -name build -type d` prints nothing.
- `git -C /Users/ibrahim/NSCAD_WIKI status --short` lists only the files in "Files Permitted to Edit in Phase 4".
- Optional i386 check is `-fsyntax-only` only. This host SDK has no i386 slice, so linking an i386 binary fails. Emscripten is not installed. These edits are double comparisons and do not change the 32-bit `size_t` paths. Do not report a 32-bit runtime result. i386 is not required to prove the numeric fixes.

Cleanup of `/tmp/nscad-phase4-mod-policy/` is Phase 4's job, after the log has been read.

---

## 10. Residuals left open

- `ACT-POLICY-003`, `004`, `006`, `012`, `013`, `016`: deferred `OPEN`. No edit.
- Parallel and Perpendicular still call `normalized()` when `length_sq()` equals `MIN_LEN_SQ`, because the guard is strict `<` and equality falls through. Standalone solver: `Constraint.cpp:127` (Parallel) and `:143` (Perpendicular). Database anchor branch (`entity_a == 0` or `entity_b == 0`): `Constraint.cpp:366` (Parallel) and `:410` (Perpendicular). Same collapse class as C04, outside the listed `FixedDistance` lines (`:163`, `:437`, `:449`, `:457`). The entity-direction guards at `:352` (Parallel) and `:396` (Perpendicular) are the same strict `<` and are left unchanged.
- `PolygonOffset.cpp:869` still drops every negative signed area, including a large CW ring. The operator is unchanged on purpose.
- A fixed `1e-12` m^2 area cut does not absorb shoelace noise of about `1` m^2 at `MAX_COORDINATE`. The old `1e-6` cut did not absorb it either.
- At the 256-step cap, `max_chord_error` is still not guaranteed (`geometry.hpp:522-523` after the comment edit; C07).
- `inverse` still accepts an infinite determinant. C03 does not require rejecting it.
