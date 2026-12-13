# Fix Plan - `transform2d` (Phase 3 revision: ACT-GEOMETRY-001 through ACT-GEOMETRY-011)

- **Target Repo:** Local twin `NSCAD_WIKI/nscad/` (`Unlimetless/nscad` untouched)
- **Audited Kernel Commit:** `e84897a` (`e84897a899f686519349b374aa08f7cecf18293f`, 2026-12-13)
- **Planned Against:** `nscad/` commit `e84897a` (`git log -1 -- nscad`). Repo HEAD `9e192f5`. `git status --short -- nscad` is empty. `nscad/build` is absent. This plan does not edit `actions/backlog.md`, `wiki/sources/mod-geometry.md`, or `audits/transform2d/`.
- **Source Archives:** [verdict.md](../audits/transform2d/e84897a/verdict.md), [verify.md](../audits/transform2d/e84897a/verify.md)
- **Backlog:** [backlog.md](backlog.md) rows `ACT-GEOMETRY-001` (`:77`) through `ACT-GEOMETRY-011` (`:87`). All eleven are in scope. None stay `OPEN`.
- **Module Card:** [mod-geometry.md](../wiki/sources/mod-geometry.md)
- **Index:** `python3 scripts/query_index.py` on `wiki/_generated/codebase_index.json` at `source_commit e84897a`. Static AST is a lower bound. The tool reports a call on the enclosing function's definition line; call expressions below are the lines read in `nscad/`. Unqualified names also match other overloads; only the `Transform2D` overload is in scope.
- **Plan Status:** `COMPLETED (3a57002)` (applied to local twin `NSCAD_WIKI/nscad/` by owner push, verified via `ctest` 10/10 + `kernel_tests` 1749/1749 + `build_index.py` + `lint_wiki.py --strict`)

This revision replaces the rejected draft that deferred `ACT-GEOMETRY-002`, `006`, `009`, `010`, and `011` and kept coincident-endpoint point reflection. Owner mandate for this file: zero `ACT-GEOMETRY` debt after Phase 4. Every row `001` through `011` is closable as `FIXED`.

Owner decisions applied here:

1. `std::isfinite(det)` fails `inverse()`, `is_invertible()`, and `validate()` together. `scaling(1e200)` returns `ok=false` and identity from `inverse`, and `is_invertible()` is false.
2. The absolute `DET_EPS` floor becomes a scale-relative test so `scaling(1e6)` and its inverse both validate inside the envelope. `policy.hpp`, `transform2d.hpp`, `Selection.cpp`, and the affected tests change in this same plan. Verification runs full `ctest`.
3. `mirror(p1, p2)` is line reflection only. A zero-length axis is rejected. The `NORMALIZATION_EPS` branch is removed. `transform2d_basics.cpp:240-246` is rewritten. No `mirror_point` factory: nothing calls point reflection.
4. `nearly_equals` returns false when any matrix entry is non-finite, and when `eps` is non-finite or negative.
5. `transform_bounds` returns an empty box when a mapped corner is non-finite. A failed `inverse` stays identity with `ok=false`.
6. Regression tests close `009`, `010`, and `011`. The closure table lists `001` through `011`.

Lessons applied from [lessons.md](../lessons.md): `LES-POLICY-003` (each new guard has a test that fails if that guard is deleted), `LES-POLICY-004` (one predicate, one boundary: `inverse` and `validate` call `is_invertible`), `LES-POLICY-005` (`DET_EPS` is dimensionless, compared with `scale * scale`), `LES-POLICY-008` (no floating-point flag assertion; NaN and overflow inputs are volatile), `LES-POLICY-011` (rewrite the test that pins the rejected behavior; keep the test that pins the chosen unit-scale boundary), `LES-POLICY-012` (the only `NORMALIZATION_EPS` use and the only `DET_EPS` compare are in this change), `LES-POLICY-013` (backlog IDs are canonical; verdict items 6 through 12 and 18 are sources), `LES-INTERNAL-001` (reject NaN before an ordered compare; `+0` and `-0` stay equal), `LES-INTERNAL-002` (a rejected mirror is a quiet-NaN matrix, which `validate` already reports as `InvalidCoordinates`), `LES-MATH-004` (the public failure channel stays `ok=false` plus identity; the predicate widens only by rejecting a non-finite determinant), `LES-MATH-009` (`std::sqrt` in the positive-length mirror stays; other platforms stay unmeasured).

`unit_backlog.py --unit transform2d` carries `ACT-GEOMETRY-002` (`policy.hpp` and `transform2d.hpp`). That row is fixed here.

## Files Permitted to Edit in Phase 4

- `nscad/include/nscad/policy.hpp`
- `nscad/include/nscad/transform2d.hpp`
- `nscad/src/geometry/Transform2D.cpp`
- `nscad/src/selection/Selection.cpp`
- `nscad/tests/geometry/transform2d_basics.cpp`
- `nscad/tests/geometry/selection_set_transforms.cpp`

Phase 4 edits no other file. In particular it leaves unchanged: `nscad/src/geometry/Bounds.cpp`, `nscad/src/geometry/Point.cpp`, `nscad/src/block/BlockApi.cpp`, `nscad/src/block/BlockResolve.cpp`, `nscad/src/block/BlockMath.cpp`, `nscad/tests/input_gate/transform_snap_errors.cpp`, `nscad/tests/atomicity/edit_all_or_nothing.cpp`, `nscad/tests/atomicity/operation_scope.cpp`, `nscad/tests/atomicity/selection_edit_step.cpp`, `nscad/CMakeLists.txt`, `actions/`, `audits/`, `wiki/`, and `Unlimetless/nscad`. It does not create `nscad/build/`. It does not add `mirror_point`.

`transform2d_basics.cpp` is already in `TEST_SOURCES` (`nscad/CMakeLists.txt:483`). `selection_set_transforms.cpp` is already a geometry test. No `CMakeLists.txt` line is added. No new `1e*` literal is added under `src/` (`nscad/cmake/check_tolerance_literals.cmake` scans `src/` only; comments are stripped before the match). `-Wfloat-equal` is an error (`nscad/CMakeLists.txt:53-54`), so production and tests compare doubles with `<`, `>`, `std::isfinite`, `std::isnan`, or `std::numeric_limits`, never `==` or `!=`.

Apply each production snippet once. `003` and `008` share the `inverse` function. `004` and `007` share the `mirror` function. `002` and `006` share the `is_invertible` predicate and the selection gate.

---

## 1. Scope

| ID | Kind | Target at `e84897a` | Included? | Edit |
|---|---|---|---|---|
| `ACT-GEOMETRY-001` | `DEFECT` | `Transform2D.cpp:203-209` | Yes | Non-finite entry, and non-finite or negative `eps`, return false. |
| `ACT-GEOMETRY-002` | `DEFECT` | `policy.hpp:35`, `transform2d.hpp:108-109` | Yes | Scale-relative invertibility. `scaling(1e6)` closes under `inverse`. |
| `ACT-GEOMETRY-003` | `DEFECT` | `Transform2D.cpp:129-150` | Yes | Non-finite determinant fails `inverse`, `is_invertible`, and `validate`. |
| `ACT-GEOMETRY-004` | `DEFECT` | `Transform2D.cpp:72-80`, `transform2d.hpp:67` | Yes | Positive finite length stays a line reflection. Zero length is rejected. |
| `ACT-GEOMETRY-005` | `DEFECT` | `Transform2D.cpp:175-191` | Yes | Non-finite corner yields an empty box. |
| `ACT-GEOMETRY-006` | `DESIGN_DECISION` | `policy.hpp:35`, `Selection.cpp:629` | Yes | Decision: scale-relative test. Selection calls `validate()`. |
| `ACT-GEOMETRY-007` | `DESIGN_DECISION` | `Transform2D.cpp:72-101` | Yes | Decision: reject a zero-length axis. Rewrite `:240-246`. |
| `ACT-GEOMETRY-008` | `DESIGN_DECISION` | `Transform2D.cpp:129-135` | Yes | Decision: failed `inverse` stays identity and `ok=false`. |
| `ACT-GEOMETRY-009` | `TEST_GAP` | `transform2d_basics.cpp` | Yes | `rotation(NaN).nearly_equals(identity)` is false. |
| `ACT-GEOMETRY-010` | `TEST_GAP` | `transform2d_basics.cpp` | Yes | `scaling(1e6)` forward and inverse both validate. |
| `ACT-GEOMETRY-011` | `TEST_GAP` | `transform2d_basics.cpp`, `selection_set_transforms.cpp` | Yes | Overflow determinant and collapsed bounds are asserted. |

Kernel units stay metres. `MAX_COORDINATE = 1e8` (`policy.hpp:17`). `GEOMETRIC_EPS = 1e-6` (`policy.hpp:26`). `DET_EPS` stays the value `1e-12` (`policy.hpp:35`) and changes role from an absolute determinant floor to the dimensionless factor in `abs(det) > DET_EPS * scale * scale`. `KernelError::None` is 0, `InvalidCoordinates` is 1, `SingularTransform` is 27 (`geometry.hpp:59-86`).

The backlog sentences that defer `002` and `006`, and the sentence on `:83` that keeps point reflection, are the previous draft. This plan follows the owner revision above. Phase 4 does not edit [backlog.md](backlog.md). Phase 4b is what writes `FIXED`.

---

## 2. Evidence base

- Item 9 is `DEFECT` (`verdict.md:259-284`, action row `verdict.md:523`). `nearly_equals` returns false only when `abs(diff) > eps` (`Transform2D.cpp:203-209`). A NaN difference does not fail that test. Measured: `rotation(NaN).nearly_equals(identity)` is 1, `is_identity` is 0, `operator==` is 0, `validate` is 1 (`internal.md:152`, `verify.md:131`). `rotation(Inf)` matches (`internal.md:153`). `translation(1e6, -1e6).nearly_equals(identity, NaN)` is 1 (`internal.md:155`). `identity.nearly_equals(identity, -1)` is 0 (`internal.md:156`). No test asserts `nearly_equals` on a NaN matrix (`verify.md:134`).
- Item 8 is `DEFECT` (`verdict.md:232-254`, action row `verdict.md:524`). `scaling(1e6)` forward `validate` is 0 (`None`). The inverse determinant equals `DET_EPS` and `validate` is 27. The second inverse is identity, so the coefficient gap is `1e6 - 1` (`internal.md:168-174`, `verify.md:136-144`). `scaling(1e5)` still closes. A uniform scale must stay strictly below `1e6` for the absolute floor to accept the inverse (`internal.md:179`).
- Item 6 is the absolute-floor decision (`verdict.md:173-201`, action row `verdict.md:528`). Item 18 is the selection consequence (`verdict.md:482-498`, `verify.md:144`). `transform_selection` calls default `is_invertible()` at `Selection.cpp:629`.
- Item 10 is `DEFECT` (`verdict.md:288-308`, action row `verdict.md:525`). `scaling(1e200)` has determinant `+Inf`, `is_invertible` 1, `validate` 0, `inverse` `ok=1`, and a zero matrix. Forward-then-inverse sends `(1e8, -1e8)` to the origin (`internal.md:189`, `verify.md:150`). Entries inside `[-1e8, 1e8]` cannot overflow the determinant (maximum about `2e16`, `internal.md:197`).
- Item 7 keeps identity and `ok=false` on a singular matrix (`verdict.md:205-228`, action row `verdict.md:530`, `verify.md:101`). Tests pin that sentinel (`transform2d_basics.cpp:185-187` and `:249-251`).
- Item 11 is `DEFECT` for the cutoff and the line-only header (`verdict.md:312-339`, action rows `verdict.md:526` and `verdict.md:529`). Below `NORMALIZATION_EPS`, `len_sq` takes the point reflection (determinant `+1`). At the cutoff the Householder determinant is about `-1` and the image moves about 2 m (`internal.md:204-209`). Identical points `(2, 3)` map `(0, 0)` to `(4, 6)` and are pinned (`transform2d_basics.cpp:240-246`, `verify.md:163`). Owner revision: reject that axis and rewrite the pin.
- Item 12 is `DEFECT` (`verdict.md:343-366`, action row `verdict.md:527`). `scaling(1e308, 1)` on `[0, 2] x [0, 1]` returns a non-empty box of width 0 because `Bounds2D::expand` drops the infinite corners (`internal.md:223-225`, `Bounds.cpp:24-26`). A hand-built non-empty box with a NaN corner is rebuilt from the finite corners (`internal.md:226-227`).
- `std::sqrt` at `Transform2D.cpp:83` matched at `-O0` and `-O2` on this Apple clang. Other platforms were not measured (`verify.md:166`, `verdict.md:442-457`). This plan does not add a flag or bit-identity claim.

`python3 scripts/query_index.py --tests geometry` reports 111 direct module tests and 201 transitive module tests. Symbol impact below is the blast radius of each edited function.

### 2.1 Scale-relative predicate

`scale` is the largest absolute value among `m00`, `m01`, `m10`, and `m11`. The matrix is invertible when `det` is finite and `abs(det) > eps * scale * scale`, with default `eps = DET_EPS`.

Worked rows at the current value `1e-12`. `scale` 1 makes the threshold equal `DET_EPS`, so `Transform2D_DetEpsBoundary` (`transform2d_basics.cpp:305-333`) keeps every assertion:

| Matrix | det | scale | threshold | Result |
|---|---|---|---|---|
| `diag(DET_EPS, 1)` | `1e-12` | `1` | `1e-12` | singular (`1e-12 > 1e-12` is false) |
| one ULP below that | `< 1e-12` | `1` | `1e-12` | singular |
| one ULP above that | `> 1e-12` | `1` | `1e-12` | invertible |
| `scaling(1e6)` | `1e12` | `1e6` | `1` | invertible |
| inverse, scale `1e-6` | `1e-12` | `1e-6` | `1e-24` | invertible |
| `scaling(1e8)` | `1e16` | `1e8` | `1e4` | invertible |
| inverse, scale `1e-8` | `1e-16` | `1e-8` | `1e-28` | invertible |
| `scaling(1e-7, 1)` | `1e-7` | `1` | `1e-12` | invertible |
| `scaling(1e200)` | `+Inf` | `1e200` | overflows | singular |

`abs(+Inf) > +Inf` is false, so a positive `eps` also rejects this row when `scale * scale` overflows. `abs(+Inf) > -Inf` is true, so `is_invertible(-1)` is the probe that fails if `isfinite(det)` is deleted (`LES-POLICY-003`). Section 7 asserts that probe.

`scaling(1e-7, 1)` must stay invertible. Three tests expect `DegenerateLine` after that gate, not `SingularTransform`: `edit_all_or_nothing.cpp:376-378`, `operation_scope.cpp:95-96`, `selection_edit_step.cpp:237-239`. `scaling(MAX_COORDINATE / 4)` and `scaling(MAX_COORDINATE / 2)` must stay invertible so `selection_set_transforms.cpp:598-599`, `:609-610`, and `:623-624` still report `CoordinateOutOfRange`.

A uniform scale whose `s * s` is finite and non-zero passes, because the comparison reduces to `1 > DET_EPS`. That includes `|s| >= 1e6`, which is where the absolute floor breaks closure (`internal.md:179`).

### 2.2 Query maps

`python3 scripts/query_index.py --impact nearly_equals` prints two functions. Edit only the first.

- `Transform2D::nearly_equals`, `Transform2D.cpp:203`. Signature `bool (const Transform2D &, double) const noexcept`. Callees: 0. Indirect: self false, blast chain false. Affected modules: none. Direct callers: 0. Transitive callers: 0. Direct and transitive tests: `nscad/tests/geometry/transform2d_basics.cpp` only.
- `Point2D::nearly_equals`, `Point.cpp:11`, is a different function (`abs(diff) <= tolerance`). Its 11 direct callers are not callers of the transform overload. Do not edit `Point.cpp`. That predicate already rejects NaN because `NaN <= tolerance` is false (`Point.cpp:12`).

Header: `transform2d.hpp` includes `geometry.hpp`, `policy.hpp`, `<array>`, `<cmath>`, `<vector>` (`transform2d.hpp:7-11`). `Transform2D.cpp` includes that header plus `entities.hpp`, `math.hpp`, `policy.hpp`, `internal/angle_reduce.hpp`, `<algorithm>`, `<cmath>` (`Transform2D.cpp:2-8`).

`python3 scripts/query_index.py --impact is_invertible` and `--callers is_invertible`:

- Definition `transform2d.hpp:108`. Signature `bool (double) const noexcept`. Affected modules: `geometry`, `selection`. Indirect: self false, blast chain false.
- Direct callers (3). The index line is the function definition; the call expressions are `inverse` `Transform2D.cpp:130`, `validate` `Transform2D.cpp:160`, `transform_selection` `Selection.cpp:629` (function `Selection.cpp:619`).
- Transitive callers: those same three.
- Direct tests: `transform2d_basics.cpp`. Transitive tests (17): `edit_all_or_nothing.cpp`, `operation_scope.cpp`, `selection_edit_step.cpp`, `bulge_arc_math.cpp`, `dimension_text_angle.cpp`, `hatch.cpp`, `selection_insert_contract.cpp`, `selection_set_transforms.cpp`, `transform2d_basics.cpp`, `edit_api_errors.cpp`, `hatch_loop_simplicity.cpp`, `polyline_bulge_rule.cpp`, `transform_snap_errors.cpp`, `copy_selection_hatch_ids.cpp`, `edit.cpp`, `test_error_contract.cpp`, `test_math_migration_edit.cpp`.

`python3 scripts/query_index.py --tolerance DET_EPS` reports two refs: the definition `policy.hpp:35` and the default argument `transform2d.hpp:108`. No other production compare.

`python3 scripts/query_index.py --callees inverse`: `determinant` `transform2d.hpp:104`, `is_invertible` `transform2d.hpp:108`, `identity` `transform2d.hpp:43`.

`python3 scripts/query_index.py --impact inverse`: definition `Transform2D.cpp:129`. Direct callers: 0. Direct and transitive tests: `transform2d_basics.cpp` only.

`python3 scripts/query_index.py --impact validate` prints several `validate` overloads. Edit only `Transform2D::validate` at `Transform2D.cpp:154`. Direct callers: 0. Direct tests: `transform2d_basics.cpp`, `transform_snap_errors.cpp`. The `Region` and `Dimension` and polygon overloads are different functions. Do not edit them.

`python3 scripts/query_index.py --impact mirror` prints the out-of-line definition `Transform2D.cpp:72` (0 tests; AST lower bound) and the declaration `transform2d.hpp:67`. Use the declaration: direct callers 0, direct tests `transform2d_basics.cpp` and `transform_snap_errors.cpp`. `grep` of `Transform2D::mirror(` under `nscad/` finds the definition and those two tests only. `BlockMath.cpp:125` negates bulges when `det < 0`. It does not call `mirror`.

`python3 scripts/query_index.py --tolerance NORMALIZATION_EPS` reports two refs: `policy.hpp:38` and `Transform2D.cpp:77`. No other use.

`python3 scripts/query_index.py --impact transform_bounds`:

- Definition `Transform2D.cpp:175`. Signature `Bounds2D (const Bounds2D &) const noexcept`. Affected modules: `block`, `database`, `geometry`, `selection`, `snap`.
- Direct callers (2), index line then call expression: `local_bounds` `BlockApi.cpp:59`, call `:84`; `expand_block_corners` `BlockResolve.cpp:106`, call `:134` only when `!lb.is_empty()` (`:133`).
- Transitive callers (14): `select_window` `Selection.cpp:88`, `select_crossing` `Selection.cpp:106`, `snap` `SnapEngine.cpp:549`, `query_point` `CadDatabase.cpp:419`, `query_window` `CadDatabase.cpp:424`, `query_crossing` `CadDatabase.cpp:429`, `ensure_spatial_index` `CadDatabase.cpp:400`, `expand_insert_bounds` `BlockResolve.cpp:194` and `:202`, `bounds` `DatabaseBounds.cpp:45`, `bounds` `Selection.cpp:142`, `local_bounds`, `bounds` `Entity.cpp:23`, `expand_block_corners`.
- Direct tests: `transform2d_basics.cpp`. Transitive tests (35): `edit_guards_stretch_grip.cpp`, `block_resolve_semantics.cpp`, `block_transform_parity.cpp`, `block_transform_shapes.cpp`, `bulge.cpp`, `bulge_arc_math.cpp`, `bulge_polyline_shapes.cpp`, `entity_bounds.cpp`, `grip_points_stretch.cpp`, `hatch_pattern_fill.cpp`, `selection_set_transforms.cpp`, `snap_engine.cpp`, `snap_pair_cap.cpp`, `spatial_index_queries.cpp`, `transform2d_basics.cpp`, `bounds_non_finite.cpp`, `polyline_bulge_rule.cpp`, `polyline_repeated_point.cpp`, `insert_bounds_budget.cpp`, `insert_resolve_budget_guards.cpp`, `resolve_budget_per_vertex.cpp`, `block_cycle_bounds.cpp`, `copy_selection_hatch_ids.cpp`, `entity_index_integrity.cpp`, `hatch_boundary_cycle.cpp`, `hatch_boundary_through_insert.cpp`, `test_api.cpp`, `test_block_api.cpp`, `test_correctness.cpp`, `test_database.cpp`, `test_determinism_corpus.cpp`, `test_math_migration_annotation.cpp`, `test_math_migration_edit.cpp`, `test_math_migration_geometry.cpp`, `test_stack_depth.cpp`.

`Bounds2D::expand(const Bounds2D&)` at `Bounds.cpp:39-41` returns immediately when `other.empty` is true. An empty result adds no corners at either call site. Do not edit `Bounds.cpp`.

`python3 scripts/query_index.py --impact determinant`: definition `transform2d.hpp:104`. Direct callers: `transform_entity` `BlockMath.cpp:109` (call `:114`), `is_invertible`, `inverse`. The determinant formula is unchanged. `BlockMath.cpp:125` still sees a negative determinant for a line reflection and a non-finite determinant for a rejected mirror. A non-finite determinant does not pass `det < 0.0`, so bulges are left unchanged on a rejected mirror. There is no production `mirror` caller, so that path is not a behavior change in `BlockMath.cpp`.

---

## 3. ACT-GEOMETRY-001 - `nearly_equals` rejects a non-finite entry and a bad `eps`

### Q1. Impact map

Section 2.2. Production callers: 0 (`verify.md:133`). Headers: `transform2d.hpp:150` (declaration), `Transform2D.cpp:203` (definition). Modules: `geometry` only. The `Point2D` overload is out of scope.

Call expressions read in tests: `transform2d_basics.cpp:156` (finite composition, `eps` `1e-12`) and `:257-258` (finite translations, `eps` `1e-6`).

### Q2. Breakage and contract risk

The defect is the default-eps result on a non-finite matrix (`internal.md:158`, `verdict.md:274-276`). `is_identity` already returns false for a NaN entry because `abs(NaN) <= eps` is false (`Transform2D.cpp:166-172`). `validate` returns `InvalidCoordinates` when any of the six entries is not finite (`Transform2D.cpp:155-158`).

Finite entries and a finite `eps >= 0` keep today's rule: a difference equal to `eps` still matches, because the test remains `abs(diff) > eps`. `+0` and `-0` still match. `operator==` stays array equality (`Transform2D.cpp:212-214`).

This revision also rejects a non-finite `eps` and a negative `eps`. Measured today: a NaN `eps` reports a match (`internal.md:155`), and `eps = -1` already returns false for identity versus itself (`internal.md:156`). After the edit, identity versus itself with `eps` NaN, `+Inf`, or `-1` is false. `eps` `+0` and `-0` stay allowed (`-0 < 0` is false). No production caller passes a custom `eps`.

Scale `1e-6` m to `1e8` m is untouched for finite entries. ABI is unchanged (same signature, still `noexcept`).

### Q3. Existing tests

No test locks the defective true result (`verify.md:134`). The finite assertions at `transform2d_basics.cpp:156` and `:257-258` stay. `Transform2D_DetEpsBoundary` (`:305-333`) locks NaN rejection on `inverse` and `validate`, which is a different function. Leave it.

### Q4. New test requirements

File: `nscad/tests/geometry/transform2d_basics.cpp`. Append `TEST_CASE(Transform2D_NearlyEqualsRejectsNonFinite)` after the closing brace of `Transform2D_DetEpsBoundary` (line 335). This case closes `ACT-GEOMETRY-009` as well as the guard lock for `001`.

Inputs:

- Volatile NaN angle: `rotation(nan).nearly_equals(identity())` is false. Deleting the entry `isfinite` guard makes this true (`internal.md:152`).
- Volatile `+Inf` angle: `rotation(inf).nearly_equals(identity())` is false (`internal.md:153`).
- Volatile `+Inf` translation compared with itself is false. `abs(Inf - Inf)` is NaN, so the old `>` test returns true. The guard must catch a stored infinity.
- Identity compared with itself at a volatile NaN `eps` is false (`internal.md:155`). Deleting only the `eps` guard makes this true.
- Identity compared with itself at `eps = +Inf` is false.
- Identity compared with itself at `eps = -1` is false (`internal.md:156`).
- Finite control: `translation(1, 0).nearly_equals(translation(1, 0))` is true. An implementation that always returns false fails here. This does not re-lock the `1e-6` boundary at `:257-258`.

The case does not assert `Point2D::nearly_equals`, and it does not assert `operator==` on NaN (NaN is already not equal to NaN).

### Q5. Edit specification

File: `nscad/src/geometry/Transform2D.cpp`, lines 203-209.

Current:

```cpp
bool Transform2D::nearly_equals(const Transform2D& rhs, double eps) const noexcept {
    for (std::size_t i = 0; i < 6; ++i) {
        if (std::abs(m_[i] - rhs.m_[i]) > eps) {
            return false;
        }
    }
    return true;
}
```

Replacement:

```cpp
bool Transform2D::nearly_equals(const Transform2D& rhs, double eps) const noexcept {
    if (!std::isfinite(eps) || eps < 0.0) {
        return false;
    }
    for (std::size_t i = 0; i < 6; ++i) {
        if (!std::isfinite(m_[i]) || !std::isfinite(rhs.m_[i])) {
            return false;
        }
        if (std::abs(m_[i] - rhs.m_[i]) > eps) {
            return false;
        }
    }
    return true;
}
```

File: `nscad/include/nscad/transform2d.hpp`, line 150.

Current:

```cpp
    [[nodiscard]] bool nearly_equals(const Transform2D& rhs, double eps = GEOMETRIC_TOLERANCE) const noexcept;
```

Replacement:

```cpp
    // False when eps is non-finite or negative, or when any entry of either
    // matrix is non-finite. Finite entries match when no absolute difference
    // is strictly greater than eps. +0 and -0 match.
    [[nodiscard]] bool nearly_equals(const Transform2D& rhs, double eps = GEOMETRIC_TOLERANCE) const noexcept;
```

Append this test at the end of `transform2d_basics.cpp`:

```cpp
TEST_CASE(Transform2D_NearlyEqualsRejectsNonFinite) {
    const Transform2D id = Transform2D::identity();
    volatile double nan = std::numeric_limits<double>::quiet_NaN();
    volatile double pos_inf = std::numeric_limits<double>::infinity();
    ASSERT_FALSE(Transform2D::rotation(nan).nearly_equals(id));
    ASSERT_FALSE(Transform2D::rotation(pos_inf).nearly_equals(id));
    const Transform2D inf_shift = Transform2D::translation(pos_inf, 0.0);
    ASSERT_FALSE(inf_shift.nearly_equals(inf_shift));
    ASSERT_FALSE(id.nearly_equals(id, nan));
    ASSERT_FALSE(id.nearly_equals(id, pos_inf));
    ASSERT_FALSE(id.nearly_equals(id, -1.0));
    ASSERT_TRUE(Transform2D::translation(1.0, 0.0).nearly_equals(Transform2D::translation(1.0, 0.0)));
    return true;
}
```

---

## 4. ACT-GEOMETRY-009 - regression for `nearly_equals` on `rotation(NaN)`

### Q1. Impact map

Same map as section 3. The gap is the missing assertion (`verdict.md:531`, `verify.md:134`), in `transform2d_basics.cpp` only.

### Q2. Breakage and contract risk

The new assertion observes the section 3 contract. It does not change production callers. A finite pair at the default `eps` stays a match.

### Q3. Existing tests

`transform2d_basics.cpp:156` and `:257-258` stay. They use finite matrices and do not lock the NaN result.

### Q4. New test requirements

`TEST_CASE(Transform2D_NearlyEqualsRejectsNonFinite)` in section 3 Q5. The `rotation(nan)` line is the `009` regression. The `eps` lines are the `001` extension the owner added. One case, so deleting the entry guard fails the rotation lines and deleting the `eps` guard fails the NaN-`eps` line (`LES-POLICY-003`).

### Q5. Edit specification

No production edit beyond section 3. The test snippet is in section 3 Q5. Do not add a second copy.

---

## 5. ACT-GEOMETRY-002 - scale-relative invertibility

### Q1. Impact map

Section 2.2 `is_invertible` callers: `inverse` (`Transform2D.cpp:130`), `validate` (`Transform2D.cpp:160`), `transform_selection` (`Selection.cpp:629`). `python3 scripts/query_index.py --tolerance DET_EPS`: `policy.hpp:35` and `transform2d.hpp:108` only. `determinant` callers include `transform_entity` (`BlockMath.cpp:114`); the formula at `transform2d.hpp:104-106` is unchanged, so bulge sign (`BlockMath.cpp:125`) is unchanged for every finite determinant.

After the selection edit in section 6, `transform_selection` calls `validate()`, and `validate` calls `is_invertible`. The blast radius stays the 17 transitive tests in section 2.2.

### Q2. Breakage and contract risk

Today `abs(det) > DET_EPS` (`transform2d.hpp:108-109`) accepts `scaling(1e6)` (det `1e12`) and rejects the inverse (det `1e-12`, `validate` 27) (`internal.md:171`, `verdict.md:245-251`). The replacement accepts both, and accepts `scaling(1e8)` and its inverse (section 2.1). That is the envelope closure item 8 asks for (`verdict.md:251`).

The unit-scale boundary stays: `diag(DET_EPS, 1)` is singular because `scale` is 1. `Transform2D_DetEpsBoundary` keeps its assertions (`LES-POLICY-011`: that test pins the chosen boundary, which is the relative test at scale 1).

Maps that stay invertible, so later errors do not flip to `SingularTransform`:

- `scaling(1e-7, 1)` (det `1e-7` > `1e-12`). `DegenerateLine` at `edit_all_or_nothing.cpp:378`, `operation_scope.cpp:96`, `selection_edit_step.cpp:239`.
- `scaling(2)` at `selection_set_transforms.cpp:592`.
- `scaling(MAX_COORDINATE / 4)` and `scaling(MAX_COORDINATE / 2)`, which remain invertible and still fail `CoordinateOutOfRange` at `selection_set_transforms.cpp:598-599`, `:609-610`, `:623-624`.

A finite determinant whose largest linear entry squares to infinity fails the comparison (`threshold` overflows). `scaling(1e308, 1)` is in that set. It is outside `[-1e8, 1e8]`. No current test requires that matrix to validate as `None`. `ACT-GEOMETRY-005` checks the empty box, which does not read `validate`.

`eps` on `is_invertible` stays a caller-supplied positive factor. The default is `DET_EPS`. Selection uses the default through `validate()`. ABI of `is_invertible(double)` is unchanged.

### Q3. Existing tests

`Transform2D_DetEpsBoundary` (`transform2d_basics.cpp:305-333`) stays, including equality, one ULP below, one ULP above, and the NaN-entry inverse. Add the scale-1 comment in Q5 so a later edit does not treat those lines as the absolute floor for every scale.

No test asserts `scaling(1e6)` inverse failure. `verify.md:136-141` is the audit driver, not a unit test. `ACT-GEOMETRY-010` adds the closure assertion.

`TransformZeroScaling_SingularTransform` (`transform_snap_errors.cpp:33-35`) and `selection_set_transforms.cpp:533-534` and `:722-723` still see `scaling(0, 1)` as singular (det 0, `scale` 1). Leave those files' zero-scale lines unchanged. `transform_snap_errors.cpp` is not in the permitted list.

### Q4. New test requirements

File: `nscad/tests/geometry/transform2d_basics.cpp`. Append `TEST_CASE(Transform2D_UniformScaleInverseCloses)`. This closes `ACT-GEOMETRY-010`.

Assert, for volatile scales `1e6` and `1e8`:

- `validate()` is `KernelError::None` and `is_invertible()` is true.
- `inverse` sets `ok` true, and that inverse also validates and is invertible.
- The second inverse validates, and `nearly_equals` the forward matrix within `policy::GEOMETRIC_EPS`. Identity fails that compare (the diagonal gap is about `|s| - 1`, measured `999999` at `s = 1e6`, `internal.md:174`).
- Point `(1e8, -4e7)` round-trips through inverse-then-forward within `policy::GEOMETRIC_EPS`. The measured error of the true inverse at `s = 1e6` is 0 (`internal.md:174`). The allowance is the geometric tolerance, so a 1 ULP miss passes and a return to the origin fails.

The case does not freeze inverse bits. `1/1e6` is not a binary integer. It does not assert `scaling(1e154)` or `scaling(1e308, 1)`.

### Q5. Edit specification

File: `nscad/include/nscad/policy.hpp`, replace the `DET_EPS` line at 35. Delete the `NORMALIZATION_EPS` line at 38 in the same edit (section 9). The `DET_EPS` replacement:

Current:

```cpp
inline constexpr double DET_EPS               = 1e-12;  // Transform determinant singularity threshold
```

Replacement:

```cpp
// Dimensionless factor for Transform2D::is_invertible. The linear part is
// singular when abs(det) is not strictly greater than DET_EPS * scale * scale,
// where scale is the largest absolute value of m00, m01, m10, and m11.
// It is not an absolute determinant floor. A uniform scale and its inverse
// both pass while their determinants stay finite.
inline constexpr double DET_EPS               = 1e-12;
```

File: `nscad/include/nscad/transform2d.hpp`, lines 108-110.

Current:

```cpp
    [[nodiscard]] bool is_invertible(double eps = policy::DET_EPS) const noexcept {
        return std::abs(determinant()) > eps;
    }
```

Replacement:

```cpp
    // False when det is non-finite. Otherwise singular when abs(det) is not
    // strictly greater than eps * scale * scale. scale is the largest absolute
    // linear entry. Default eps is policy::DET_EPS (dimensionless).
    [[nodiscard]] bool is_invertible(double eps = policy::DET_EPS) const noexcept {
        const double det = determinant();
        if (!std::isfinite(det)) {
            return false;
        }
        double scale = std::abs(m_[0]);
        const double e1 = std::abs(m_[1]);
        const double e3 = std::abs(m_[3]);
        const double e4 = std::abs(m_[4]);
        if (e1 > scale) {
            scale = e1;
        }
        if (e3 > scale) {
            scale = e3;
        }
        if (e4 > scale) {
            scale = e4;
        }
        return std::abs(det) > eps * scale * scale;
    }
```

`<cmath>` is already included (`transform2d.hpp:10`). No new header.

File: `nscad/tests/geometry/transform2d_basics.cpp`, insert this comment immediately above the first `rejected(...)` call at line 315. Do not change the four assertions at lines 315-324 or the NaN block at 326-333.

```cpp
    // m11 is 1, so scale is 1 and the relative threshold equals DET_EPS.
```

Append:

```cpp
TEST_CASE(Transform2D_UniformScaleInverseCloses) {
    const double scales[2] = {1e6, 1e8};
    const Point2D p{1e8, -4e7};
    for (double s : scales) {
        volatile double sv = s;
        const Transform2D forward = Transform2D::scaling(sv);
        ASSERT_TRUE(forward.is_invertible());
        ASSERT_EQ(forward.validate(), KernelError::None);
        bool ok1 = false;
        const Transform2D inv = forward.inverse(&ok1);
        ASSERT_TRUE(ok1);
        ASSERT_TRUE(inv.is_invertible());
        ASSERT_EQ(inv.validate(), KernelError::None);
        bool ok2 = false;
        const Transform2D back = inv.inverse(&ok2);
        ASSERT_TRUE(ok2);
        ASSERT_EQ(back.validate(), KernelError::None);
        ASSERT_TRUE(back.nearly_equals(forward, policy::GEOMETRIC_EPS));
        const Point2D round = forward * (inv * p);
        ASSERT_NEAR(round.x, p.x, policy::GEOMETRIC_EPS);
        ASSERT_NEAR(round.y, p.y, policy::GEOMETRIC_EPS);
    }
    return true;
}
```

The selection gate edit is section 6 Q5. Apply it in the same Phase 4 change.

---

## 6. ACT-GEOMETRY-006 - selection uses the scale-relative gate

### Q1. Impact map

`transform_selection` is `Selection.cpp:619`. Today it calls `finite_matrix` (`:307-310`, call `:624`) and `is_invertible` (call `:629`). `finite_matrix` has no other caller. `validate` (`Transform2D.cpp:154`) already returns `InvalidCoordinates` for a non-finite entry and `SingularTransform` when `is_invertible()` is false (`:160-162`). Transitive tests are the 17 in section 2.2, plus every test that calls `transform_selection`.

`python3 scripts/query_index.py --impact determinant` reaches `apply_record_transform` (`Selection.cpp:443`) through `transform_entity`. That function is unchanged. The shear decomposition (`:450-458`) still runs only after the gate accepts the matrix.

### Q2. Breakage and contract risk

Decision (`verdict.md:513-514`, owner revision): scale-relative singularity. `Selection.cpp:629` must use that predicate. Calling `validate()` does that, and it also rejects a non-finite determinant (`ACT-GEOMETRY-003`) before insert decomposition.

Error codes for the cases tests already lock:

- NaN translation: `InvalidCoordinates` (`selection_set_transforms.cpp:536-538`). `validate` checks entries first.
- `scaling(0, 1)`: `SingularTransform` (`:533-534`, `:722-723`, `edit_api_errors.cpp:91-92`).
- Finite shear `(1, 0.5, 0, 0, 1, 0)`: det is 1, `scale` is 1, gate passes, `InsertShear` remains (`selection_set_transforms.cpp:699-701`).
- `rotation(pi/4) * scaling(DBL_MAX, DBL_MAX)`: entries stay finite (`cos(pi/4) * DBL_MAX` is finite) and the determinant is `DBL_MAX * DBL_MAX`, which is `+Inf`. Today `is_invertible` is true (`abs(Inf) > DET_EPS`) and the test expects `InsertShear` (`:724-729`, `internal.md:198-199`). After `isfinite(det)`, the gate returns `SingularTransform` and the insert stays put. That expectation is the overflow bug. Rewrite it (`LES-POLICY-011`).

In-envelope uniform scales still pass the gate. `scaling(1e6)` of the segment `(0, 0)-(1, 0)` lands at x `1e6`, inside `MAX_COORDINATE`.

### Q3. Existing tests

Rewrite only `selection_set_transforms.cpp:729`, from `KernelError::InsertShear` to `KernelError::SingularTransform`. Keep `:701` (`InsertShear` on the finite shear) and `:722-723` (`SingularTransform` on zero scale). Keep the coordinate-limit tests cited in section 5 Q2. Keep the three `DegenerateLine` tests. Those files are not edited; full `ctest` is what shows they still pass.

### Q4. New test requirements

File: `nscad/tests/geometry/selection_set_transforms.cpp`. Append two cases after line 733.

`Selection_UniformScale1e6Applies`: one line `(0, 0)-(1, 0)`, `transform_selection(scaling(1e6))` returns 1, `last_error` is `None`, end x is `1e6` within `1e-6`. Deleting the relative formula and restoring `abs(det) > DET_EPS` does not fail this case (the forward det is `1e12`). The closure lock is `Transform2D_UniformScaleInverseCloses`. This case locks the selection gate against rejecting a well-conditioned in-envelope scale.

`Selection_OverflowScaleIsSingular`: the same line, volatile `scaling(1e200)`, returns 0, `last_error` is `SingularTransform`, end x stays `1`. This locks the gate result. A positive default `eps` also rejects an infinite determinant when `scale * scale` overflows, so this case alone does not prove the `isfinite(det)` line is present. That probe is `is_invertible(-1)` in section 7.

Neither case asserts hatch scale, bulge sign, or insert decomposition.

### Q5. Edit specification

File: `nscad/src/selection/Selection.cpp`, delete `finite_matrix` at lines 307-310 (the anonymous namespace and `point_in_range` stay).

Current:

```cpp
bool finite_matrix(const Transform2D& m) noexcept {
    return std::isfinite(m.m00()) && std::isfinite(m.m01()) && std::isfinite(m.m02()) &&
           std::isfinite(m.m10()) && std::isfinite(m.m11()) && std::isfinite(m.m12());
}
```

Replacement: delete those four lines.

File: `nscad/src/selection/Selection.cpp`, lines 624-632.

Current:

```cpp
    if (!finite_matrix(xform)) {
        last_error_ = KernelError::InvalidCoordinates;
        return 0;
    }
    // a singular matrix collapses geometry and cannot be undone
    if (!xform.is_invertible()) {
        last_error_ = KernelError::SingularTransform;
        return 0;
    }
```

Replacement:

```cpp
    // validate() rejects a non-finite entry (InvalidCoordinates), a non-finite
    // determinant, and a linear part that fails the scale-relative test
    // (SingularTransform).
    const KernelError gate = xform.validate();
    if (gate != KernelError::None) {
        last_error_ = gate;
        return 0;
    }
```

File: `nscad/tests/geometry/selection_set_transforms.cpp`, line 729.

Current:

```cpp
    ASSERT_EQ(db.last_error(), KernelError::InsertShear);
```

Replacement (this is the `DBL_MAX` assertion only; the shear assertion at line 701 stays `InsertShear`):

```cpp
    ASSERT_EQ(db.last_error(), KernelError::SingularTransform);
```

Append:

```cpp
TEST_CASE(Selection_UniformScale1e6Applies) {
    CadDatabase db;
    const uint64_t id = db.add_line({0.0, 0.0}, {1.0, 0.0});
    ASSERT_TRUE(id > 0);
    SelectionSet one;
    one.add(id);
    ASSERT_TRUE(db.set_selection(one));
    ASSERT_EQ(db.transform_selection(Transform2D::scaling(1e6)), std::size_t{1});
    ASSERT_EQ(db.last_error(), KernelError::None);
    ASSERT_NEAR(db.get_entity(id)->end_pt().x, 1e6, 1e-6);
    ASSERT_NEAR(db.get_entity(id)->end_pt().y, 0.0, 1e-6);
    return true;
}

TEST_CASE(Selection_OverflowScaleIsSingular) {
    CadDatabase db;
    const uint64_t id = db.add_line({0.0, 0.0}, {1.0, 0.0});
    ASSERT_TRUE(id > 0);
    SelectionSet one;
    one.add(id);
    ASSERT_TRUE(db.set_selection(one));
    volatile double big = 1e200;
    ASSERT_EQ(db.transform_selection(Transform2D::scaling(big)), std::size_t{0});
    ASSERT_EQ(db.last_error(), KernelError::SingularTransform);
    ASSERT_NEAR(db.get_entity(id)->end_pt().x, 1.0, 1e-9);
    return true;
}
```

---

## 7. ACT-GEOMETRY-003 - non-finite determinant fails all three queries

### Q1. Impact map

`inverse` has 0 production callers (section 2.2). `is_invertible` callers are `inverse`, `validate`, and `transform_selection`. `validate` of `Transform2D` has 0 production callers in the index; `transform_snap_errors.cpp` calls it, and after section 6 so does `transform_selection`. Callees of `inverse`: `determinant`, `is_invertible`, `identity`.

The `isfinite(det)` check lives in `is_invertible` (section 5), so `validate` (`Transform2D.cpp:160`) and `inverse` observe it. `inverse` repeats `isfinite(det)` on the value it divides (`Transform2D.cpp:136-137`), which is the overflow site in item 10 (`verdict.md:525`).

### Q2. Breakage and contract risk

Today `abs(Inf) > DET_EPS` is true, so `inverse` sets `ok=true` and returns a zero matrix (`Transform2D.cpp:135-137`, `internal.md:189`). The replacement returns identity and `ok=false` before the cofactor divide. `validate` returns `SingularTransform` because the six entries of `scaling(1e200)` are finite (`1e200` is finite) and the determinant is not. `InvalidCoordinates` stays reserved for a non-finite entry (`transform2d.hpp:112-115`).

A product of entries inside `MAX_COORDINATE` has determinant magnitude at most about `2e16` (`internal.md:197`) and stays finite. In-envelope maps do not take this branch.

`scaling(1e154)` has a finite determinant today and its inverse fails `validate` only because of the absolute floor (`internal.md:193`). The relative test accepts a uniform scale while `s * s` is finite. That closure is section 5. It is outside the `1e8` envelope. This plan does not add a `1e154` assertion.

ABI is unchanged. `inverse` stays `noexcept` and still writes `ok` only when the pointer is non-null.

### Q3. Existing tests

`transform2d_basics.cpp:185-187` and `:249-251` pin identity and `ok=false` for a zero determinant and for `scaling(0, 1)`. Leave both. They do not mention `1e200`.

`selection_set_transforms.cpp:724-729` pins `InsertShear` for an overflowing determinant. Section 6 Q5 rewrites line 729 to `SingularTransform`. That is the test that locks the wrong gate (`LES-POLICY-011`).

`Transform2D_DetEpsBoundary` NaN entry (`:326-333`) still expects `InvalidCoordinates` and identity. A NaN entry fails the entry loop before the determinant check. Leave it.

### Q4. New test requirements

File: `nscad/tests/geometry/transform2d_basics.cpp`. Append `TEST_CASE(Transform2D_OverflowDeterminantIsSingular)`. This is the `011` half for the overflow, shared with this row.

Volatile `scaling(1e200)`:

- `std::isfinite(determinant())` is false.
- `is_invertible()` is false.
- `validate()` is `KernelError::SingularTransform`.
- `inverse` sets `ok` false and `is_identity()` is true.
- `inverse * (1e8, -1e8)` is that same point, within tolerance 0. The old zero matrix sends it to the origin (`internal.md:189`).
- `is_invertible(-1.0)` is false. With the `isfinite(det)` line removed, `scale * scale` overflows and `abs(+Inf) > -Inf` is true, so this assertion fails (`LES-POLICY-003`). The default-eps calls stay false either way, because `abs(+Inf) > +Inf` is false.

`Selection_OverflowScaleIsSingular` (section 6 Q5) locks the selection error. The check in `inverse` sits on the dividend so the cofactor divide is not reached. `validate` repeats `isfinite(determinant())` before `is_invertible()`. Keep all three source checks. Do not assert `FE_OVERFLOW` (`LES-POLICY-008`).

### Q5. Edit specification

`is_invertible` already contains `if (!std::isfinite(det)) return false;` (section 5 Q5). Apply that once.

File: `nscad/src/geometry/Transform2D.cpp`, lines 129-151.

Current:

```cpp
Transform2D Transform2D::inverse(bool* ok) const noexcept {
    if (!is_invertible()) {
        if (ok) *ok = false;
        return identity();
    }

    if (ok) *ok = true;
    const double det = determinant();
    const double inv_det = 1.0 / det;

    const double a = m_[0], b = m_[1], tx = m_[2];
    const double c = m_[3], d = m_[4], ty = m_[5];

    return Transform2D(
         d * inv_det,
        -b * inv_det,
        (b * ty - d * tx) * inv_det,

        -c * inv_det,
         a * inv_det,
        (c * tx - a * ty) * inv_det
    );
}
```

Replacement:

```cpp
Transform2D Transform2D::inverse(bool* ok) const noexcept {
    const double det = determinant();
    // isfinite(det) runs before the cofactor divide. is_invertible() repeats
    // that check and applies the scale-relative test.
    if (!std::isfinite(det) || !is_invertible()) {
        if (ok) *ok = false;
        return identity();
    }

    const double inv_det = 1.0 / det;
    const double a = m_[0], b = m_[1], tx = m_[2];
    const double c = m_[3], d = m_[4], ty = m_[5];

    if (ok) *ok = true;
    return Transform2D(
         d * inv_det,
        -b * inv_det,
        (b * ty - d * tx) * inv_det,

        -c * inv_det,
         a * inv_det,
        (c * tx - a * ty) * inv_det
    );
}
```

File: `nscad/src/geometry/Transform2D.cpp`, lines 160-162.

Current:

```cpp
    if (!is_invertible()) {
        return KernelError::SingularTransform;
    }
```

Replacement:

```cpp
    if (!std::isfinite(determinant()) || !is_invertible()) {
        return KernelError::SingularTransform;
    }
```

File: `nscad/include/nscad/transform2d.hpp`, lines 112-116.

Current:

```cpp
    // Validates the matrix without changing it.
    // Returns KernelError::InvalidCoordinates if any of the six matrix entries
    // is not finite (NaN or infinity), KernelError::SingularTransform if the
    // matrix is not invertible, and KernelError::None when the matrix is usable.
    [[nodiscard]] KernelError validate() const noexcept;
```

Replacement:

```cpp
    // Validates the matrix without changing it.
    // Returns KernelError::InvalidCoordinates if any of the six matrix entries
    // is not finite (NaN or infinity), KernelError::SingularTransform if the
    // determinant is non-finite or is_invertible() is false, and
    // KernelError::None when the matrix is usable.
    [[nodiscard]] KernelError validate() const noexcept;
```

Append:

```cpp
TEST_CASE(Transform2D_OverflowDeterminantIsSingular) {
    volatile double big = 1e200;
    const Transform2D huge = Transform2D::scaling(big);
    ASSERT_FALSE(std::isfinite(huge.determinant()));
    ASSERT_FALSE(huge.is_invertible());
    ASSERT_FALSE(huge.is_invertible(-1.0));
    ASSERT_EQ(huge.validate(), KernelError::SingularTransform);
    bool ok = true;
    const Transform2D inv = huge.inverse(&ok);
    ASSERT_FALSE(ok);
    ASSERT_TRUE(inv.is_identity());
    const Point2D kept = inv * Point2D{1e8, -1e8};
    ASSERT_NEAR(kept.x, 1e8, 0.0);
    ASSERT_NEAR(kept.y, -1e8, 0.0);
    return true;
}
```

---

## 8. ACT-GEOMETRY-008 - failed inverse stays identity and `ok=false`

### Q1. Impact map

Same as `inverse` in section 7. Production callers: 0. The sentinel is the current body at `Transform2D.cpp:130-132` (`verify.md:101`, `verdict.md:530`).

### Q2. Breakage and contract risk

Decision: keep identity and `ok=false` on every failed inverse, including a non-finite determinant and a scale-relative rejection. Callers that ignore `ok` still receive identity, which the existing tests require. Do not leave the matrix unmodified. Do not return the zero matrix.

The success path (finite det, relative test passes) still returns the cofactor inverse. Ordinary round-trip tests (`transform2d_basics.cpp:160-178`) stay on that path.

### Q3. Existing tests

`transform2d_basics.cpp:185-187` and `:249-251` pin the sentinel for singular input. They stay, word for word, including `ASSERT_TRUE(inv_sing.is_identity())` and `ASSERT_TRUE(inv.is_identity())`. The overflow case in section 7 uses the same sentinel so a zero-matrix success fails `is_identity`.

### Q4. New test requirements

No separate case. `Transform2D_OverflowDeterminantIsSingular` asserts `ok=false` and `is_identity()` for the overflow the old sentinel did not cover. The singular pins at `:185-187` and `:249-251` cover det 0.

### Q5. Edit specification

The replacement in section 7 Q5 is this decision. Apply it once. Do not edit `:185-187` or `:249-251`.

---

## 9. ACT-GEOMETRY-004 - line reflection, no `NORMALIZATION_EPS` jump

### Q1. Impact map

Declaration `transform2d.hpp:67` (0 callers, tests `transform2d_basics.cpp` and `transform_snap_errors.cpp`). Definition `Transform2D.cpp:72`. `python3 scripts/query_index.py --tolerance NORMALIZATION_EPS`: `policy.hpp:38` and `Transform2D.cpp:77` only. `std::sqrt` remains on the positive-length path (`Transform2D.cpp:83`).

`transform_snap_errors.cpp:38-40` calls `mirror` on `(0, 0)-(1, 0)` and expects `validate() == None`. That axis has positive length. It stays valid. The file is not edited.

### Q2. Breakage and contract risk

Below `NORMALIZATION_EPS` (`1e-18`) the current branch returns the point reflection through `p1`, determinant `+1` (`Transform2D.cpp:77-80`). At the cutoff the Householder determinant is about `-1` and the image of `(1, 0.5)` jumps by about 2 m (`internal.md:204-209`, `verdict.md:332-336`).

After the edit every positive finite `len_sq` takes the Householder path, including `dx = 1e-12` (`len_sq = 1e-24`, which is below `1e-18`). The image of `(1, 0.5)` across the x-axis through the origin is `(1, -0.5)`, determinant `-1`.

A zero `len_sq`, a NaN `len_sq`, or an infinite `len_sq` returns a six-entry quiet-NaN matrix. `validate` reports `InvalidCoordinates` (code 1), which is the result already measured for NaN endpoints (`internal.md:215`). Identity would be a finite success. The point reflection would be a finite success with determinant `+1`. Both fail the new test.

`std::sqrt` stays for a positive finite length. This plan does not claim bit-identical `sqrt` on other platforms (`LES-MATH-009`, `verify.md:166`).

No production caller. `mirror_x` and `mirror_y` (`Transform2D.cpp:60-69`) are separate factories and stay.

The positive-length tests at `transform2d_basics.cpp:102-131` (diagonal and vertical axes, involution) stay. Their tolerances are `1e-9` and `1e-12`, wider than the measured 1 ULP residual (`internal.md:217`).

### Q3. Existing tests

`transform2d_basics.cpp:240-246` pins `(0, 0) -> (4, 6)` for identical endpoints `(2, 3)`. That is the rejected behavior. Section 10 rewrites it. `transform_snap_errors.cpp:39` stays. No other test calls `mirror` with a short or coincident axis.

### Q4. New test requirements

The rewrite in section 10 Q5 includes the short-axis assertion: volatile `dx = 1e-12`, `validate() == None`, `determinant() < 0`, image of `(1, 0.5)` within `1e-6` of `(1, -0.5)`. Deleting the length guard and restoring the point reflection makes `determinant() < 0` false and moves the image to `(-1, -0.5)`. The tolerance `1e-6` is `GEOMETRIC_EPS`. It does not lock `sqrt` bits.

The coincident-endpoint assertions are in section 10. They belong to `007` and also prove the jump is gone for `len_sq == 0`, which used to be the point-reflection side of the cutoff.

### Q5. Edit specification

File: `nscad/include/nscad/policy.hpp`, delete line 38.

Current:

```cpp
inline constexpr double NORMALIZATION_EPS     = 1e-18;  // Vector normalization and mirror axis squared length floor
```

Replacement: delete that line. The comment claims a mirror-axis floor. After `Transform2D.cpp:77` is gone the constant has no in-tree use. Leaving the comment would keep a false mirror rule (`LES-POLICY-001`).

File: `nscad/include/nscad/transform2d.hpp`, line 67.

Current:

```cpp
    [[nodiscard]] static Transform2D mirror(const Point2D& p1, const Point2D& p2) noexcept; // Reflect across line (p1, p2)
```

Replacement:

```cpp
    // Line reflection through p1 and p2. A zero-length axis, or a non-finite
    // endpoint, returns a non-finite matrix. validate() reports
    // InvalidCoordinates. There is no point-reflection fallback.
    [[nodiscard]] static Transform2D mirror(const Point2D& p1, const Point2D& p2) noexcept;
```

File: `nscad/src/geometry/Transform2D.cpp`, lines 72-101. Also add `#include <limits>` next to `<cmath>`, and delete `#include "nscad/policy.hpp"` (line 5). After this edit the cpp does not name `policy::`. `transform2d.hpp` still includes `policy.hpp`.

Current lines 72-81 (the rest of the function, the Householder from line 83 down, is copied into the replacement unchanged):

```cpp
Transform2D Transform2D::mirror(const Point2D& p1, const Point2D& p2) noexcept {
    const double dx = p2.x - p1.x;
    const double dy = p2.y - p1.y;
    const double len_sq = dx * dx + dy * dy;

    if (len_sq < policy::NORMALIZATION_EPS) {
        // Degenerate axis: point reflection across p1
        return Transform2D(-1.0,  0.0, 2.0 * p1.x,
                            0.0, -1.0, 2.0 * p1.y);
    }
```

Replacement of the whole function:

```cpp
Transform2D Transform2D::mirror(const Point2D& p1, const Point2D& p2) noexcept {
    const double dx = p2.x - p1.x;
    const double dy = p2.y - p1.y;
    const double len_sq = dx * dx + dy * dy;
    if (!(len_sq > 0.0) || !std::isfinite(len_sq) ||
        !std::isfinite(p1.x) || !std::isfinite(p1.y) ||
        !std::isfinite(p2.x) || !std::isfinite(p2.y)) {
        const double nan = std::numeric_limits<double>::quiet_NaN();
        return Transform2D(nan, nan, nan, nan, nan, nan);
    }

    const double inv_len = 1.0 / std::sqrt(len_sq);
    const double ux = dx * inv_len;
    const double uy = dy * inv_len;

    // Reflection across line through origin with unit direction (ux, uy):
    // R = [ ux^2 - uy^2    2*ux*uy    ]
    //     [ 2*ux*uy        uy^2 - ux^2 ]
    const double r00 = ux * ux - uy * uy;
    const double r01 = 2.0 * ux * uy;
    const double r10 = r01;
    const double r11 = uy * uy - ux * ux;

    // Shift to pivot p1: T(p1) * R * T(-p1)
    const double tx = p1.x - (r00 * p1.x + r01 * p1.y);
    const double ty = p1.y - (r10 * p1.x + r11 * p1.y);

    return Transform2D(r00, r01, tx,
                       r10, r11, ty);
}
```

No `mirror_point`. Section 10 records why.

---

## 10. ACT-GEOMETRY-007 - reject a zero-length axis

### Q1. Impact map

Same as section 9. The pinned test is `transform2d_basics.cpp:240-246` (`verdict.md:529`, `verify.md:163-164`). Core callers of `mirror`: 0 (`internal.md:213`).

### Q2. Breakage and contract risk

Owner decision for this revision: `mirror(p1, p2)` does not point-reflect coincident endpoints. The previous backlog sentence on [backlog.md](backlog.md) `:83` kept that image. This plan follows the revision.

`BlockMath.cpp:125` flips bulges only when `det < 0`. The point reflection has determinant `+1` and would not flip bulges (`internal.md:212`). There is no caller to update. A new `mirror_point` factory would have zero callers. Do not add it.

The quiet-NaN matrix matches the NaN-endpoint result already measured (`internal.md:215`, `LES-INTERNAL-002`). `validate` is `InvalidCoordinates`.

### Q3. Existing tests

`transform2d_basics.cpp:240-246` locks the wrong image. Rewrite those lines in the same step (`LES-POLICY-011`). Keep the singular-inverse block at `:248-254` and the finite `nearly_equals` block at `:256-258` in the same `TEST_CASE`.

### Q4. New test requirements

Inside the rewritten case:

- `mirror({2, 3}, {2, 3}).validate()` is `InvalidCoordinates`.
- `determinant()` of that matrix is non-finite.
- The image of `(0, 0)` is non-finite, so it is not `(4, 6)`.
- Short axis from section 9 Q4.

The case does not assert a NaN payload, and it does not assert `mirror_x` or the diagonal mirror (those stay at `:102-131`).

### Q5. Edit specification

The function replacement is section 9 Q5. Apply it once.

File: `nscad/tests/geometry/transform2d_basics.cpp`, replace lines 239-260.

Current:

```cpp
TEST_CASE(Transform2D_MirrorOfAPointAndASingularInverse) {
    const Transform2D point = Transform2D::mirror({2.0, 3.0}, {2.0, 3.0});
    const Point2D reflected = point * Point2D{0.0, 0.0};
    ASSERT_NEAR(reflected.x, 4.0, 1e-12);
    ASSERT_NEAR(reflected.y, 6.0, 1e-12);
    const Point2D fixed = point * Point2D{2.0, 3.0};
    ASSERT_NEAR(fixed.x, 2.0, 1e-12);
    ASSERT_NEAR(fixed.y, 3.0, 1e-12);

    bool ok = true;
    const Transform2D inv = Transform2D::scaling(0.0, 1.0).inverse(&ok);
    ASSERT_FALSE(ok);
    ASSERT_TRUE(inv.is_identity());
    const Point2D kept = inv * Point2D{5.0, 5.0};
    ASSERT_NEAR(kept.x, 5.0, 1e-12);
    ASSERT_NEAR(kept.y, 5.0, 1e-12);

    const Transform2D shift = Transform2D::translation(1.0, 0.0);
    ASSERT_TRUE(shift.nearly_equals(Transform2D::translation(1.0, 1e-9), 1e-6));
    ASSERT_FALSE(shift.nearly_equals(Transform2D::translation(1.0, 0.01), 1e-6));
    return true;
}
```

Replacement:

```cpp
TEST_CASE(Transform2D_ZeroAxisMirrorAndSingularInverse) {
    const Transform2D rejected = Transform2D::mirror({2.0, 3.0}, {2.0, 3.0});
    ASSERT_EQ(rejected.validate(), KernelError::InvalidCoordinates);
    ASSERT_FALSE(std::isfinite(rejected.determinant()));
    const Point2D image = rejected * Point2D{0.0, 0.0};
    ASSERT_FALSE(std::isfinite(image.x));
    ASSERT_FALSE(std::isfinite(image.y));

    volatile double dx = 1e-12;
    const Transform2D short_axis = Transform2D::mirror({0.0, 0.0}, {dx, 0.0});
    ASSERT_EQ(short_axis.validate(), KernelError::None);
    ASSERT_TRUE(short_axis.determinant() < 0.0);
    const Point2D flipped = short_axis * Point2D{1.0, 0.5};
    ASSERT_NEAR(flipped.x, 1.0, 1e-6);
    ASSERT_NEAR(flipped.y, -0.5, 1e-6);

    bool ok = true;
    const Transform2D inv = Transform2D::scaling(0.0, 1.0).inverse(&ok);
    ASSERT_FALSE(ok);
    ASSERT_TRUE(inv.is_identity());
    const Point2D kept = inv * Point2D{5.0, 5.0};
    ASSERT_NEAR(kept.x, 5.0, 1e-12);
    ASSERT_NEAR(kept.y, 5.0, 1e-12);

    const Transform2D shift = Transform2D::translation(1.0, 0.0);
    ASSERT_TRUE(shift.nearly_equals(Transform2D::translation(1.0, 1e-9), 1e-6));
    ASSERT_FALSE(shift.nearly_equals(Transform2D::translation(1.0, 0.01), 1e-6));
    return true;
}
```

---

## 11. ACT-GEOMETRY-005 - empty box when a corner is non-finite

### Q1. Impact map

Section 2.2 `transform_bounds`. Direct callers: `BlockApi.cpp:84`, `BlockResolve.cpp:134`. Both pass the result to `Bounds2D::expand`, which ignores an empty box (`Bounds.cpp:39-41`). Transitive tests: the 35 listed in section 2.2. In-envelope products stay finite (`internal.md:229`), so those tests stay on the finite path.

### Q2. Breakage and contract risk

`scaling(1e308, 1)` maps the `x = 2` corners to infinity. Today the box is non-empty, min `(0, 0)`, max `(0, 1)`, width 0 (`internal.md:223-225`). The replacement returns a default `Bounds2D` (`empty == true`, min and max at 0, `geometry.hpp:363-368`) when any mapped corner is non-finite. Both callers then add nothing. The finite edge is omitted together with the infinite corners. That is the empty sentinel in the backlog (`verdict.md:527`). The signature stays `Bounds2D` and `noexcept`. There is no `KernelError` channel on this function.

A hand-built box with `empty == false` and a NaN on `max_pt` also returns empty. Today `expand` restores a box from the finite corners (`internal.md:226-227`). The NaN is on `max_pt`, so a guard that only inspects `corners[0]` fails the test.

Finite boxes in `Transform2D_BoundsTransformation` (`transform2d_basics.cpp:191-215`) stay. Empty input stays empty (`:211-214`).

`width()` of an empty box is 0 (`geometry.hpp:373`). Callers that read `width()` without `is_empty()` cannot tell a collapsed box from an empty one. The contract they share with the constructor is the `empty` flag (`geometry.hpp:366`). The new test asserts `empty`, which is what `expand` reads.

### Q3. Existing tests

No test asserts the width-0 overflow box. `transform2d_basics.cpp:191-215` locks finite translation, a 90-degree rotation, and empty-in empty-out. Leave that case. Do not assert `validate() == None` on `scaling(1e308, 1)`: section 5 makes that matrix fail `is_invertible` because `scale * scale` overflows, and `ACT-GEOMETRY-005` is about the box.

### Q4. New test requirements

File: `nscad/tests/geometry/transform2d_basics.cpp`. Append `TEST_CASE(Transform2D_NonFiniteCornerIsEmpty)`. This is the bounds half of `ACT-GEOMETRY-011`.

- Volatile `scaling(1e308, 1)` on `[0, 2] x [0, 1]` returns `empty`. Deleting the corner guard restores the width-0 box (`internal.md:225`).
- Identity on a non-empty box whose `max_pt.x` is NaN returns `empty`. This fails a guard that only checks the first corner.

The case does not assert `width() == 0` on the empty box, and it does not change `Bounds.cpp`.

### Q5. Edit specification

File: `nscad/src/geometry/Transform2D.cpp`, lines 175-192.

Current:

```cpp
Bounds2D Transform2D::transform_bounds(const Bounds2D& box) const noexcept {
    if (box.empty) {
        return Bounds2D();
    }

    const Point2D corners[4] = {
        transform(Point2D{box.min_pt.x, box.min_pt.y}),
        transform(Point2D{box.max_pt.x, box.min_pt.y}),
        transform(Point2D{box.max_pt.x, box.max_pt.y}),
        transform(Point2D{box.min_pt.x, box.max_pt.y})
    };

    Bounds2D result(corners[0], corners[0]);
    result.expand(corners[1]);
    result.expand(corners[2]);
    result.expand(corners[3]);
    return result;
}
```

Replacement:

```cpp
Bounds2D Transform2D::transform_bounds(const Bounds2D& box) const noexcept {
    if (box.empty) {
        return Bounds2D();
    }

    const Point2D corners[4] = {
        transform(Point2D{box.min_pt.x, box.min_pt.y}),
        transform(Point2D{box.max_pt.x, box.min_pt.y}),
        transform(Point2D{box.max_pt.x, box.max_pt.y}),
        transform(Point2D{box.min_pt.x, box.max_pt.y})
    };
    for (const Point2D& corner : corners) {
        if (!std::isfinite(corner.x) || !std::isfinite(corner.y)) {
            return Bounds2D();
        }
    }

    Bounds2D result(corners[0], corners[0]);
    result.expand(corners[1]);
    result.expand(corners[2]);
    result.expand(corners[3]);
    return result;
}
```

File: `nscad/include/nscad/transform2d.hpp`, line 145.

Current:

```cpp
    [[nodiscard]] Bounds2D transform_bounds(const Bounds2D& box) const noexcept;
```

Replacement:

```cpp
    // Empty input stays empty. A non-finite mapped corner returns an empty box.
    // Finite corners are not used to fill a smaller box.
    [[nodiscard]] Bounds2D transform_bounds(const Bounds2D& box) const noexcept;
```

Append:

```cpp
TEST_CASE(Transform2D_NonFiniteCornerIsEmpty) {
    const Bounds2D box(Point2D{0.0, 0.0}, Point2D{2.0, 1.0});
    volatile double big = 1e308;
    const Bounds2D dropped = Transform2D::scaling(big, 1.0).transform_bounds(box);
    ASSERT_TRUE(dropped.empty);

    Bounds2D nan_box(Point2D{0.0, 0.0}, Point2D{1.0, 1.0});
    nan_box.empty = false;
    nan_box.max_pt.x = std::numeric_limits<double>::quiet_NaN();
    const Bounds2D nan_out = Transform2D::identity().transform_bounds(nan_box);
    ASSERT_TRUE(nan_out.empty);
    return true;
}
```

---

## 12. ACT-GEOMETRY-010 - `scaling(1e6)` closure test

### Q1. Impact map

The gap is the missing chain assertion (`verdict.md:532`, `verify.md:136-141`). The production edit is section 5. Tests: `transform2d_basics.cpp`. Selection acceptance of the forward map is `Selection_UniformScale1e6Applies` (section 6).

### Q2. Breakage and contract risk

The test encodes the owner outcome: forward and inverse both validate. It does not encode the old `validate == 27` on the inverse. Restoring the absolute floor fails `inv.validate()` and fails `back.nearly_equals(forward)`.

### Q3. Existing tests

No existing test locks the inverse failure. `Transform2D_DetEpsBoundary` locks the scale-1 boundary and stays.

### Q4. New test requirements

`TEST_CASE(Transform2D_UniformScaleInverseCloses)` in section 5 Q5. Scales `1e6` (the first uniform sample that fails today, `internal.md:171`) and `1e8` (envelope edge, same closure shape as `internal.md:176`).

### Q5. Edit specification

No production edit beyond section 5. The test snippet is in section 5 Q5.

---

## 13. ACT-GEOMETRY-011 - overflow inverse and bounds collapse

### Q1. Impact map

Backlog target is `transform2d_basics.cpp` or `selection_set_transforms.cpp` (`verdict.md:533`). This plan uses both: the matrix assertions in `transform2d_basics.cpp`, and the selection gate in `selection_set_transforms.cpp`. Production edits are sections 6, 7, and 11.

### Q2. Breakage and contract risk

`scaling(1e200)` fails `is_invertible`, `validate` (`SingularTransform`), and `inverse` (`ok=false`, identity) together. `transform_bounds` on `scaling(1e308, 1)` is empty. The selection gate reports `SingularTransform` for `scaling(1e200)` and for the `DBL_MAX` compose, and the stored geometry stays.

### Q3. Existing tests

The `DBL_MAX` line at `selection_set_transforms.cpp:729` is rewritten in section 6. No test currently asserts the zero inverse or the width-0 box.

### Q4. New test requirements

- `Transform2D_OverflowDeterminantIsSingular` (section 7 Q5).
- `Transform2D_NonFiniteCornerIsEmpty` (section 11 Q5).
- `Selection_OverflowScaleIsSingular` (section 6 Q5).

### Q5. Edit specification

Those three snippets, plus the `inverse` / `validate` / `transform_bounds` / selection-gate replacements they lock. Apply each once.

---

## 14. Phase 4 closure

After the edits and a full `ctest` exit 0, every row is closable as `FIXED`. Phase 4 does not write [backlog.md](backlog.md). No `ACT-GEOMETRY` row remains `OPEN`.

| ID | Closing evidence |
|---|---|
| `ACT-GEOMETRY-001` | `nearly_equals` entry and `eps` guards. `Transform2D_NearlyEqualsRejectsNonFinite`. |
| `ACT-GEOMETRY-002` | Scale-relative `is_invertible`. `Transform2D_UniformScaleInverseCloses` for `1e6` and `1e8`. |
| `ACT-GEOMETRY-003` | `isfinite(det)` in `is_invertible`, `inverse` (before the divide), and `validate`. `Transform2D_OverflowDeterminantIsSingular`. |
| `ACT-GEOMETRY-004` | `NORMALIZATION_EPS` branch and constant removed. Short-axis determinant stays negative. |
| `ACT-GEOMETRY-005` | Empty box on a non-finite corner. `Transform2D_NonFiniteCornerIsEmpty`. |
| `ACT-GEOMETRY-006` | Decision applied: scale-relative test. `transform_selection` calls `validate()`. `Selection_UniformScale1e6Applies`. |
| `ACT-GEOMETRY-007` | Decision applied: zero-length axis rejected. `Transform2D_ZeroAxisMirrorAndSingularInverse`. No `mirror_point`. |
| `ACT-GEOMETRY-008` | Decision applied: identity and `ok=false`. Existing pins at `transform2d_basics.cpp:185-187` and the singular block inside the rewritten case. Overflow test uses the same sentinel. |
| `ACT-GEOMETRY-009` | `rotation(NaN).nearly_equals(identity())` is false in `Transform2D_NearlyEqualsRejectsNonFinite`. |
| `ACT-GEOMETRY-010` | `Transform2D_UniformScaleInverseCloses`. |
| `ACT-GEOMETRY-011` | `Transform2D_OverflowDeterminantIsSingular`, `Transform2D_NonFiniteCornerIsEmpty`, `Selection_OverflowScaleIsSingular`, and the rewritten `DBL_MAX` error `SingularTransform`. |

### Residuals (not backlog rows)

- `std::sqrt` remains in `mirror` for a positive finite length (`Transform2D.cpp` Householder). One call. Other platforms were not measured (`verify.md:166`). No new libm call.
- `Point2D::nearly_equals` (`Point.cpp:11`) is a different predicate and stays.
- `MIN_LEN_SQ` length floors are a different constant. They are not copies of `NORMALIZATION_EPS`. They stay.
- A finite determinant whose largest linear entry squares to infinity is not invertible. `scaling(1e308, 1)` is in that set. Outside the `1e8` envelope.
- `BlockMath.cpp` is not edited. Bulge negation remains `det < 0` (`:125`).

---

## 15. Verification

Out-of-tree build against `/Users/ibrahim/NSCAD_WIKI/nscad`. Do not pass a `Unlimetless/nscad` path. Do not configure a build directory inside `nscad/`. Full `ctest` is required because `policy.hpp` and `Selection.cpp` are in the change.

Shell checks use `grep -En`, not `rg`. A missing pattern exits 1; that exit is the expected result where noted.

```sh
grep -En 'NORMALIZATION_EPS|mirror axis' nscad/include/nscad/policy.hpp nscad/src/geometry/Transform2D.cpp
```

Prints nothing. Exit 1.

```sh
grep -En 'finite_matrix' nscad/src/selection/Selection.cpp
```

Prints nothing. Exit 1.

```sh
grep -En 'std::isfinite\(det\)' nscad/include/nscad/transform2d.hpp nscad/src/geometry/Transform2D.cpp
grep -En 'eps \* scale \* scale' nscad/include/nscad/transform2d.hpp
grep -En 'std::sqrt' nscad/src/geometry/Transform2D.cpp
grep -En 'InsertShear' nscad/tests/geometry/selection_set_transforms.cpp
grep -En 'NearlyEqualsRejectsNonFinite|UniformScaleInverseCloses|OverflowDeterminantIsSingular|NonFiniteCornerIsEmpty|ZeroAxisMirrorAndSingularInverse' nscad/tests/geometry/transform2d_basics.cpp
grep -En 'UniformScale1e6Applies|OverflowScaleIsSingular' nscad/tests/geometry/selection_set_transforms.cpp
```

`std::sqrt` is one line. `InsertShear` remains on the finite-shear test. The five `transform2d_basics` names and the two selection names are present. `inv_sing.is_identity` and the `scaling(0.0, 1.0).inverse` identity pin are still present:

```sh
grep -En 'inv_sing.is_identity|scaling\(0.0, 1.0\).inverse' nscad/tests/geometry/transform2d_basics.cpp
```

Then:

```sh
mkdir -p /tmp/nscad-phase4-transform2d
BUILD=$(mktemp -d /tmp/nscad-phase4-transform2d/build.XXXXXX)
mkdir -p "$BUILD/tmp"
export TMPDIR="$BUILD/tmp"
cmake -S /Users/ibrahim/NSCAD_WIKI/nscad -B "$BUILD" -DCMAKE_BUILD_TYPE=Release -DNSCAD_BUILD_TESTS=ON
cmake --build "$BUILD"
ctest --test-dir "$BUILD" --output-on-failure
```

`TMPDIR` is required because several tests call `std::filesystem::temp_directory_path()`. Keeping it under `/tmp/nscad-phase4-transform2d/` stops those files landing in the repo.

`ctest` includes `kernel_tests` (`CMakeLists.txt:772`) and `tolerance_literal_gate` (`:774`). The gate must pass: the cpp edits add no `1e*` literal. Record the `kernel_tests` pass count from `$BUILD/Testing/Temporary/LastTest.log`. Do not invent a historical total.

New cases: `Transform2D_NearlyEqualsRejectsNonFinite`, `Transform2D_UniformScaleInverseCloses`, `Transform2D_OverflowDeterminantIsSingular`, `Transform2D_NonFiniteCornerIsEmpty`, `Transform2D_ZeroAxisMirrorAndSingularInverse` (replaces `Transform2D_MirrorOfAPointAndASingularInverse`), `Selection_UniformScale1e6Applies`, `Selection_OverflowScaleIsSingular`.

After `ctest` exits 0:

```sh
test ! -d /Users/ibrahim/NSCAD_WIKI/nscad/build
rm -rf "$BUILD"
```

Cleanup of `/tmp/nscad-phase4-transform2d/` is Phase 4's job, after the log has been read. Do not `git commit` or `git push`.
