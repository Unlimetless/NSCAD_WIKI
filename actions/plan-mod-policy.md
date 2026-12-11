# Fix Plan — `mod-policy` (Phase 3)

- **Target Repo:** Local twin `NSCAD_WIKI/nscad/` (`Unlimetless/nscad` untouched)
- **Audited Kernel Commit:** `8b747d5`
- **Source Archives:** [verdict.md](../audits/mod-policy/8b747d5-2/verdict.md), [verify.md](../audits/mod-policy/8b747d5-2/verify.md)
- **Backlog:** [backlog.md](backlog.md)
- **Module Card:** [mod-policy.md](../wiki/sources/mod-policy.md)
- **Plan Status:** `COMPLETED (5de45e3)` (applied to local twin `NSCAD_WIKI/nscad/`, verified via `ctest` + `build_index.py` + `lint_wiki.py --strict`)

---

## 1. Scope

| ID | Kind | Target | Included? | Notes |
|---|---|---|---|---|
| `ACT-POLICY-001` | `DEFECT` | `include/nscad/policy.hpp:27` | Yes | Fix ~995x wrong degree comment on `ANGLE_EPS`. |
| `ACT-POLICY-002` | `DEFECT` | `include/kernel.h:2-5` | Yes | List all 26 directly included headers in the umbrella prose list. |
| `ACT-POLICY-007` | `TEST_GAP` | `tests/geometry/geometry_primitives.cpp` | Yes | Add direct unit tests for `policy::is_zero` boundary, tolerance, and non-finite behavior. |
| `ACT-POLICY-003`..`006` | `DESIGN_DECISION` | `include/nscad/policy.hpp` | Deferred (`OPEN`) | Keep open until caller/consumer modules (`mod-math`, `mod-geometry`, `mod-polygon`, `mod-hatch`, `mod-edit`, `mod-database`) are audited. |
| `ACT-POLICY-008` | `TEST_GAP` | `include/nscad/policy.hpp:236-243` | Deferred (`OPEN`) | `LLONG_MIN` and 32-bit `SIZE_MAX` test coverage remains `OPEN`. |

---

## 2. Planned Edits on Local Twin (`NSCAD_WIKI/nscad/`)

### Edit 1 — `ACT-POLICY-001` (`include/nscad/policy.hpp:27`)

- **Current line 27:**
```cpp
inline constexpr double ANGLE_EPS            = 1e-9;   // ~0.000057 deg angular resolution
```

- **Replacement line 27:**
```cpp
inline constexpr double ANGLE_EPS            = 1e-9;   // ~5.73e-8 deg (~0.000000057 deg) angular resolution
```

- **Risk:** Comment only; zero runtime, value, or ABI change.

---

### Edit 2 — `ACT-POLICY-002` (`include/kernel.h:2-5`)

- **Current lines 2–5:**
```cpp
// All content lives in the SRP-aligned modular headers under nscad/
// (geometry, entities, dimensions, database, transform2d, spatial_index,
// snap_engine, polygon_boolean, region, simplify, attribute, styles, grip,
// hatch, selection, transaction, undo_stack, constraint, persistence).
```

- **Replacement lines (matches all 26 directly included headers in lines 18–43 in include order):**
```cpp
// All content lives in the SRP-aligned modular headers under nscad/
// (policy, math, geometry, polygon_offset, offset_rings, polygon_slice,
// transform2d, spatial_index, snap_engine, polygon_boolean, region, simplify,
// attribute, entities, styles, dimensions, leader, mtext, grip, hatch,
// selection, transaction, undo_stack, constraint, persistence, database).
```

- **Risk:** Comment only; zero `#include`, symbol, or ABI change.

---

### Edit 3 — `ACT-POLICY-007` (`tests/geometry/geometry_primitives.cpp`, after line 588)

`tests/geometry/geometry_primitives.cpp` is already compiled into `kernel_tests` (`CMakeLists.txt:465`), already includes `"test_framework.h"`, `"kernel.h"`, and `<limits>`, and already uses `std::nextafter` and `TEST_CASE(...)` auto-registration. Insert immediately after `Policy_CheckedFloatToInt_NormalValuesRoundCorrectly` (line 588):

```cpp
TEST_CASE(Policy_IsZero_ContractAndBoundaries) {
    // Signed zeros are accepted under default tolerance (GEOMETRIC_EPS = 1e-6).
    ASSERT_TRUE(policy::is_zero(0.0));
    ASSERT_TRUE(policy::is_zero(-0.0));

    // Inclusive boundary at +/- GEOMETRIC_EPS; one ULP past fails.
    ASSERT_TRUE(policy::is_zero(policy::GEOMETRIC_EPS));
    ASSERT_TRUE(policy::is_zero(-policy::GEOMETRIC_EPS));
    const double past_default = std::nextafter(policy::GEOMETRIC_EPS, 2.0);
    ASSERT_FALSE(policy::is_zero(past_default));
    ASSERT_FALSE(policy::is_zero(-past_default));

    // Custom tolerances: exact zero, signed zero, negative tolerance, explicit epsilon.
    ASSERT_TRUE(policy::is_zero(0.0, 0.0));
    ASSERT_TRUE(policy::is_zero(-0.0, 0.0));
    ASSERT_FALSE(policy::is_zero(std::numeric_limits<double>::denorm_min(), 0.0));
    ASSERT_TRUE(policy::is_zero(0.0, -0.0));
    ASSERT_FALSE(policy::is_zero(0.0, -1.0));
    ASSERT_TRUE(policy::is_zero(1e-3, 1e-3));
    ASSERT_FALSE(policy::is_zero(std::nextafter(1e-3, 2.0), 1e-3));

    // Non-finite values and NaN epsilon return false.
    const double qnan = std::numeric_limits<double>::quiet_NaN();
    const double inf  = std::numeric_limits<double>::infinity();
    ASSERT_FALSE(policy::is_zero(qnan));
    ASSERT_FALSE(policy::is_zero(inf));
    ASSERT_FALSE(policy::is_zero(-inf));
    ASSERT_FALSE(policy::is_zero(0.0, qnan));
    return true;
}
```

- **Risk:** Adds unit test coverage only; zero kernel code change.

---

## 3. Out-of-Tree Build and Test Verification Commands (`/tmp/nscad-phase4-build`)

Run from `/Users/ibrahim/NSCAD_WIKI` after applying Edits 1–3 (never leave a `build/` folder inside `nscad/`):

```sh
cmake -S nscad -B /tmp/nscad-phase4-build -DNSCAD_BUILD_TESTS=ON
cmake --build /tmp/nscad-phase4-build --target kernel_tests -j 4
ctest --test-dir /tmp/nscad-phase4-build --output-on-failure
```

Expected: clean compile with 0 warnings on the edited files, `Policy_IsZero_ContractAndBoundaries` passes, and all existing `kernel_tests` pass. Delete `/tmp/nscad-phase4-build` afterward.

---

## 4. Phase 4 Split, Sync, and Closure Checklist (`NSCAD_WIKI`)

1. Owner reviews and approves this plan -> update `ACT-POLICY-001`, `ACT-POLICY-002`, and `ACT-POLICY-007` in [backlog.md](backlog.md) from `OPEN` to `APPROVED`.
2. **Phase 4a:** Apply Edits 1–3 directly to `NSCAD_WIKI/nscad/`, build and run `kernel_tests` / `ctest` under `/tmp/nscad-phase4-build`, and delete `/tmp/nscad-phase4-build`.
3. **Commit:** Owner commits the `nscad/` changes via GitHub Desktop so a real `<new_commit>` hash is created before rebuilding the index.
4. **Phase 4b:** Run `python3 scripts/build_index.py` under `<new_commit>`, run `python3 scripts/lint_wiki.py --strict` (`0 ERROR | 0 WARNING`), verify `wiki/sources/mod-policy.md` shows `policy::is_zero` with `1` direct AST test, and mark `ACT-POLICY-001`, `ACT-POLICY-002`, `ACT-POLICY-007` as `FIXED (<new_commit>)` in [backlog.md](backlog.md). (Optional final re-audit/cross-examination on `<new_commit>` can be archived under `audits/mod-policy/<new_commit>/` and linked in [mod-policy.md](../wiki/sources/mod-policy.md).)
