# Fix Plan - `geometry-primitives` (Phase 3: ACT-GEOMETRY-012 through ACT-GEOMETRY-018)

- **Target Repo:** Local twin `NSCAD_WIKI/nscad/` (`Unlimetless/nscad` untouched)
- **Audited Kernel Commit:** `3a57002` (`3a57002ab1f3bc195f50779bc01de57ead315260`, 2026-12-13)
- **Planned Against:** `nscad/` commit `3a57002` (`git log -1 -- nscad`). Repo HEAD `72d9270`. `git status --short -- nscad` is empty. `nscad/build` is absent. This plan does not edit `actions/backlog.md`, `wiki/sources/mod-geometry.md`, or `audits/geometry-primitives/`.
- **Source Archives:** [verdict.md](../audits/geometry-primitives/3a57002/verdict.md), [verify.md](../audits/geometry-primitives/3a57002/verify.md)
- **Backlog:** [backlog.md](backlog.md) rows `ACT-GEOMETRY-012` (`:93`) through `ACT-GEOMETRY-018` (`:99`). All seven are in scope. None stay `OPEN`.
- **Module Card:** [mod-geometry.md](../wiki/sources/mod-geometry.md)
- **Index:** `python3 scripts/query_index.py` on `wiki/_generated/codebase_index.json` at `source_commit 3a57002`. Static AST is a lower bound. The tool reports a call on the enclosing function's definition line; call expressions below are the lines read in `nscad/`. Unqualified names also match other overloads; each section names the overload that is in scope.
- **Plan Status:** `COMPLETED (0730f1e)` (applied to local twin `NSCAD_WIKI/nscad/` by owner push, verified via `ctest` 10/10 + `kernel_tests` 1753/1753 + `build_index.py` + `lint_wiki.py --strict`)

Owner decision applied here (autonomous `ACT-GEOMETRY-015`): `Point2D::normalized()` returns `{NaN,NaN}` when `length()` is non-finite, including component overflow. `{+0,+0}` stays reserved for `policy::is_zero(length())` inside the coordinate envelope.

Gate 1 revision (owner), `ACT-GEOMETRY-012` and `ACT-GEOMETRY-016` only: do not swallow a NaN or `+/-Inf` divisor as the finite sentinel `{+0,+0}` (Kernel Design Tree 2.1, 2.2, and 3.1, [lessons.md](../lessons.md) lines 42-46). Both operators share one `constexpr` helper, `is_zero_divisor`, true only for `+0.0` and `-0.0`. Those two divisors still return `{+0,+0}` on both operators (`verdict.md:94-115`, `geometry_primitives.cpp:125-127`). A NaN or `+/-Inf` divisor uses IEEE division (`x / s`, `y / s`) on both operators, so a NaN divisor is `{NaN,NaN}` on both. The earlier draft that copied the `operator/` swallow onto `operator/=` is retired. Sections 5 through 8 and section 10 are unchanged.

Lessons applied from [lessons.md](../lessons.md): `LES-POLICY-003` (each new guard has a test that fails if that guard is deleted), `LES-POLICY-004` (one predicate shared by sibling operators; the zero test is `s <= 0.0 && s >= 0.0`), `LES-POLICY-008` (no floating-point flag assertion; NaN and Inf inputs are loaded from a volatile), `LES-POLICY-011` (no test pins `operator/` of NaN or Inf as `{+0,+0}`; the zero-divisor pin stays; a pin of the retired swallow would be rewritten in this step), `LES-POLICY-012` (the only copy of this predicate is the shared helper; both operators call it), `LES-POLICY-013` (backlog IDs are canonical; verdict items 2, 5, 8, and 13 are sources), `LES-INTERNAL-002` (a NaN divisor is a NaN result, not the zero sentinel; overflow `normalized()` is quiet NaN), `LES-GEOMETRY-003` (`nearly_equals` rejects a non-finite tolerance before the difference, matching `Transform2D.cpp:209-212`), `LES-GEOMETRY-004` (a non-finite box is not merged and does not intersect). `LES-MATH-009`: `std::sqrt` in `length()` stays; other platforms stay unmeasured.

`python3 scripts/query_index.py --tests geometry` reports 111 direct module tests and 201 transitive module tests.

## Files Permitted to Edit in Phase 4

- `nscad/include/nscad/geometry.hpp`
- `nscad/src/geometry/Point.cpp`
- `nscad/src/geometry/Bounds.cpp`
- `nscad/tests/geometry/geometry_primitives.cpp`
- `nscad/tests/input_gate/bounds_non_finite.cpp`

Phase 4 edits no other file. In particular it leaves unchanged: `nscad/src/constraint/Constraint.cpp`, `nscad/src/polygon/PolygonOffset.cpp`, `nscad/src/geometry/Transform2D.cpp`, `nscad/src/selection/SpatialIndex.cpp`, `nscad/tests/input_gate/geometry_non_finite.cpp`, `nscad/CMakeLists.txt`, `actions/`, `audits/`, `wiki/`, and `Unlimetless/nscad`. It does not create `nscad/build/`.

`geometry_primitives.cpp` is already in `TEST_SOURCES` (`nscad/CMakeLists.txt:465`). `bounds_non_finite.cpp` is already registered (`nscad/CMakeLists.txt:519`). No `CMakeLists.txt` line is added. No new `1e*` literal is added under `src/` (`nscad/cmake/check_tolerance_literals.cmake` scans `src/` only; comments are stripped before the match). `-Wfloat-equal` is an error (`nscad/CMakeLists.txt:53-54`), so production and tests compare doubles with `<`, `>`, `std::isfinite`, `std::isnan`, `std::fpclassify`, or `std::numeric_limits`, never `==` or `!=` on floating values. `Point2D::exact_equal` remains the compare for finite values. The divide test uses `std::bit_cast` to `std::uint64_t` because `exact_equal` treats `-0` as `+0` and is false for NaN (`geometry.hpp:331-336`).

Match snippets by text. Apply the `geometry.hpp` hunks from the bottom of `Point2D` upward so the operator line numbers stay the pre-edit numbers. Do not insert the test append more than once.

---

## 1. Scope

| ID | Kind | Target at `3a57002` | Included? | Edit |
|---|---|---|---|---|
| `ACT-GEOMETRY-012` | `DEFECT` | `geometry.hpp:302-319` | Yes | Shared `is_zero_divisor`. `+0` and `-0` return `{+0,+0}`. NaN and `+/-Inf` use IEEE division on both operators. |
| `ACT-GEOMETRY-013` | `DEFECT` | `Point.cpp:11-13` | Yes | Non-finite or negative tolerance returns false. Inclusive finite `1e-6` stays. |
| `ACT-GEOMETRY-014` | `DEFECT` | `Bounds.cpp:39-80` | Yes | Non-finite corners are not merged. `intersects` and `contains` return false. |
| `ACT-GEOMETRY-015` | `DESIGN_DECISION` | `Point.cpp:15-21` | Yes | Non-finite `length()` returns `{NaN,NaN}`. `is_zero` still returns `{+0,+0}`. |
| `ACT-GEOMETRY-016` | `TEST_GAP` | `geometry_primitives.cpp` | Yes | Both operators: `+0`, `-0` are `{+0,+0}`; qNaN and sNaN are `{NaN,NaN}`; `+/-Inf` is the IEEE quotient. Siblings match bits. |
| `ACT-GEOMETRY-017` | `TEST_GAP` | `geometry_primitives.cpp` | Yes | `nearly_equals` at `+Inf`, NaN, and an Inf point versus itself. |
| `ACT-GEOMETRY-018` | `TEST_GAP` | `bounds_non_finite.cpp` | Yes | Public-field NaN box and `expand(Bounds)` do not intersect. |

Kernel units stay metres. `MAX_COORDINATE = 1e8` (`nscad/include/nscad/policy.hpp:17`). `GEOMETRIC_EPS = 1e-6` (`policy.hpp:26`), also exposed as `GEOMETRIC_TOLERANCE` (`nscad/include/nscad/geometry.hpp:31`). `policy::is_zero` is `abs(a) <= eps` (`policy.hpp:126-128`).

`ACT-GEOMETRY-001` through `ACT-GEOMETRY-011` are `FIXED (3a57002)` and are not reopened. No `OPEN` backlog row targets `geometry.hpp`, `Point.cpp`, or `Bounds.cpp`.

---

## 2. Evidence base

- Item 2 is `DEFECT` (`verdict.md:63-90`, action row `verdict.md:486`). Today `operator/` returns `{+0,+0}` for `+0`, `-0`, NaN, and `+/-Inf` (`geometry.hpp:302-309`). `operator/=` guards only `FP_ZERO`; NaN and Inf fall through to IEEE division (`geometry.hpp:313-319`). Measured on `(-3,4)`: `/= +Inf` is `{-0,+0}`, `/= -Inf` is `{+0,-0}`, `/= qNaN` is `{NaN,NaN}`, `/= sNaN` is `{NaN,NaN}`; `({+Inf,-4}) / +Inf` is `{+0,+0}` while `/=` is `{NaN,-0}` (`verify.md:262-270`). No production caller and no test use `operator/=` (`verify.md:275-278`). Backlog row `actions/backlog.md:93` allows narrowing `operator/` to the IEEE `/=` path. Gate 1 takes that alternative for NaN and `+/-Inf` only. `operator/=` results for those divisors stay the measured IEEE quotients. `operator/` changes to the same quotients. Both call `is_zero_divisor`.
- Item 3 keeps divide-by-zero as `{+0,+0}` (`verdict.md:94-115`). `geometry_primitives.cpp:125-127` pins `operator/` by `0.0`. That pin stays. `+0` and `-0` are still the sentinel. NaN and `+/-Inf` are not.
- Item 5 is `DEFECT` (`verdict.md:141-167`, action row `verdict.md:487`). `Point.cpp:11-13` has no finiteness guard. Origin versus `(1e8,-1e8)` at tolerance `+Inf` is true. An Inf point versus itself is already false and raises `FE_INVALID` (`verify.md:283-303`, `verify.md:506-518`). Negative, NaN, and `-Inf` tolerances are already false. `dx == 1e-6` is true and one ULP past is false (`verify.md:289`). `Transform2D::nearly_equals` already rejects a non-finite `eps` (`Transform2D.cpp:209-212`, `verify.md:302-303`).
- Item 8 is `DESIGN_DECISION` (`verdict.md:217-240`, action row `verdict.md:489`). For `|component| >= 2^512` on one axis, `length()` is `+Inf`, `is_zero(+Inf)` is false, and `x/Inf` returns `{+0,+0}` (`Point.cpp:15-21`, `verify.md:329-338`). One-axis first collapse is `0x1p+512`; the previous finite value is `0x1.fffffffffffffp+511`. Both components collapse one binade earlier, at `0x1.6a09e667f3bcdp+511` (`verify.md:459-463`). Inside the envelope, `length_sq(1e8,1e8)` is the finite value `2e16` (`verify.md:344-345`).
- Item 13 is `DEFECT` (`verdict.md:338-362`, action row `verdict.md:488`). A non-empty box whose corners are all NaN makes every separation test fail, so `intersects` returns true against every finite box (`Bounds.cpp:69-80`, `verify.md:305-318`). `expand(const Bounds2D&)` copies that box onto an empty receiver (`Bounds.cpp:43-45`). A single NaN coordinate still intersects the unit box and does not intersect a distant box (`verify.md:432-450`). `contains` is already false for a NaN box. The constructor (`Bounds.cpp:15-21`) and `expand(const Point2D&)` (`Bounds.cpp:24-26`) cannot create the state.
- Item 18 (stale `operator==` comment at `geometry.hpp:291-292`; file headers at `Point.cpp:1-3` and `Bounds.cpp:1-4`) was not escalated to an action (`verdict.md:448-464`). Those comments are not edited. The `operator/` comment at `geometry.hpp:301` and the `operator/=` comment at `geometry.hpp:314-317` are replaced because those bodies change.

No inspected test pins the defective `operator/=` result, `operator/` of NaN or `+/-Inf` as `{+0,+0}`, the `+Inf` tolerance, the overflow `{+0,+0}` from `normalized()`, or a non-empty NaN box (`verify.md:404-405`). The only point division by a literal under `nscad/tests/` is `geometry_primitives.cpp:126` (`a / 0.0`). `geometry_non_finite.cpp` has no `/`. The pins that stay are the correct ones: zero divisor (`geometry_primitives.cpp:125-127`), finite `nearly_equals` (`:119-123`), short-vector `normalized()` (`:621-642`), empty-box expand (`:644-662`), constructor emptiness (`bounds_non_finite.cpp:17-39`), and `expand(Point)` (`geometry_non_finite.cpp:121-133`).

---

## 3. ACT-GEOMETRY-012 - shared zero divisor, IEEE for NaN and Inf

### Q1. Impact map

`python3 scripts/query_index.py --impact 'operator/='`:

- `Point2D::operator/=`, `geometry.hpp:313`. Signature `Point2D &(double) noexcept`. Callees: 0. Indirect: self false, blast chain false. Affected modules: none. Direct callers: 0. Transitive callers: 0. Direct tests: 0. Transitive tests: 0.

`python3 scripts/query_index.py --impact 'operator/'` (NaN and `+/-Inf` results change; finite and zero results stay; re-run this revision):

- `Point2D::operator/`, `geometry.hpp:302`. Signature `Point2D (double) const noexcept`. Affected modules: `block`, `database`, `dimension`, `edit`, `geometry`, `polygon`, `selection`, `snap`, `text`.
- Direct callers (18), index line is the function definition: `fillet_lines` `EditFillet.cpp:97`, `corner_join` `OffsetRings.cpp:134`, `offset_lines` `OffsetRings.cpp:104`, `lines_under_edge` `OffsetRings.cpp:515`, `extend_segment` `Geometry.cpp:260`, `miter_cut_hits` `PolygonOffset.cpp:162`, `offset_corner_is_convex_side` `PolygonOffset.cpp:80`, `calculate_radial` `Dimension.cpp:209`, `calculate_diameter` `Dimension.cpp:256`, `snap` `SnapEngine.cpp:225`, `bounds` `Entity.cpp:23`, `centroid` `Polygon.cpp:88`, `corner_frame` `EditFillet.cpp:35`, `fillet_points` `EditFillet.cpp:63`, `chord_frame` `Geometry.cpp:47`, `compute_corners` `PolygonOffset.cpp:293`, `prepare_shifted_lines` `PolygonOffset.cpp:242`, `add_arrow` `Leader.cpp:29`.
- Transitive callers: 49. Direct tests: `geometry_primitives.cpp`, `offset_rings.cpp`, `selection_insert_contract.cpp`. Transitive tests: 59.
- Header: `geometry.hpp` includes `policy.hpp`, `<cmath>`, `<limits>` (`geometry.hpp:11-15`). `operator/` and `operator/=` are inline. There is no out-of-line callee.

The new private `is_zero_divisor` is called only by these two operators. `operator+=` (`Grip.cpp`, `Polygon.cpp`) is a different operator and is not edited (`verify.md:494-496`). `--callees` on both operators is 0. The helper is inline and is not a separate indexed symbol until this edit lands.

Index lines are the enclosing definitions. The `operator/` expressions read in `nscad/` are: `EditFillet.cpp:45-46` and `:83` and `:129`, `OffsetRings.cpp:111`, `:144-145`, `:153`, `:518`, `:522`, `Geometry.cpp:51` and `:267`, `PolygonOffset.cpp:90-91`, `:171`, `:254`, `:401`, `Dimension.cpp:232` and `:279`, `SnapEngine.cpp:325` and `:376`, `Entity.cpp:261`, `Polygon.cpp:103`, `Leader.cpp:34`.

### Q2. Breakage and contract risk

`is_zero_divisor(s)` is `s <= 0.0 && s >= 0.0`. That is true only for `+0.0` and `-0.0` (signed zeros compare equal). It is false for NaN, because every ordered compare with NaN is false. It is false for `+Inf` (`+Inf <= 0` is false) and for `-Inf` (`-Inf >= 0` is false). It is false for every non-zero finite value, including subnormals and `+/-DBL_MAX`.

Do not keep the current reject at `geometry.hpp:306-307`:

```text
!(s < 0.0 || s > 0.0) || s > max || s < -max
```

`!(s < 0.0 || s > 0.0)` is true for NaN. That is the swallow this revision removes. Do not "simplify" the new helper back to that form, and do not add an Inf reject. `std::fpclassify` and `std::isfinite` are not `constexpr` on MSVC before C++23 (`geometry.hpp:303-304`), and `-Wfloat-equal` forbids `s == 0.0` (`nscad/CMakeLists.txt:53-54`). The relational form is the shared `constexpr` predicate.

For `+0` or `-0`, both operators return `{+0.0,+0.0}` and do not divide. That preserves item 3 (`verdict.md:94-115`) and `geometry_primitives.cpp:125-127`, including `{0,0} / 0`, which IEEE would make NaN. For NaN or `+/-Inf`, both operators perform IEEE division. `operator/` returns `{x / s, y / s}`. `operator/=` does `x /= s; y /= s`. Same operations, so the two results are bit-identical. A NaN divisor is `{NaN,NaN}` on both. Measured IEEE quotients that `operator/` must now match (`verify.md:268-270`), point `(-3,4)`: `+Inf` is `{-0,+0}`, `-Inf` is `{+0,-0}`, qNaN and sNaN are `{NaN,NaN}`. `({+Inf,-4}) / +Inf` becomes `{NaN,-0}`, which `/=` already returns.

`operator/=` for `+0`, `-0`, NaN, and `+/-Inf` already has those results (`FP_ZERO` versus fall-through at `geometry.hpp:318-319`). Its stored values do not change. `operator/` changes only for NaN and `+/-Inf`. Finite non-zero divisors stay the current quotient on both operators. `operator/` stays `constexpr`. Do not add `constexpr` to `operator/=`. Signatures and `noexcept` stay `Point2D (double) const noexcept` and `Point2D &(double) noexcept`. The helper is a private static function, not a data member, so `Point2D{x, y}` aggregate initialization stays valid. No ABI field moves.

Caller effect is limited to a NaN or `+/-Inf` divisor. No caller file is edited. Fresh read of each expression:

- Divisor cannot be non-finite on the path that divides. Unchanged. `fillet_lines` `EditFillet.cpp:129` divides by `radius` after `radius > 0.0 && std::isfinite(radius)` at `:102`. `miter_cut_hits` `PolygonOffset.cpp:171` returns before the divide when `!std::isfinite(len)` (`:168`). `calculate_radial` `Dimension.cpp:232` and `calculate_diameter` `Dimension.cpp:279` run only after `check_dim_input` (`:213`, `:260`) and a `<= GEOMETRIC_EPS` return (`:226`, `:273`). `centroid` `Polygon.cpp:103` divides by `static_cast<double>(n)` with `n >= 3` after `all_finite` returns `{+0,+0}` at `:92`.
- A `>` compare rejects NaN and lets `+Inf` through, so only an Inf divisor changes. `offset_corner_is_convex_side` `PolygonOffset.cpp:90-91` (`length > GEOMETRIC_EPS` at `:87`). `prepare_shifted_lines` `PolygonOffset.cpp:254` (`:253`). `compute_corners` `PolygonOffset.cpp:401` (`clen > 0.0` at `:400`). `snap` `SnapEngine.cpp:325` and `:376` (`d > GEOMETRIC_EPS` at `:324` and `:365`).
- NaN and Inf both reach the divide, because `is_zero` and `<= eps` and `< MIN_LEN_SQ` are false for them. Zero still returns `{+0,+0}` or returns before the divide. `corner_frame` `EditFillet.cpp:45-46` (guard `:42`). `fillet_points` `EditFillet.cpp:83`. `offset_lines` `OffsetRings.cpp:111`. `corner_join` `OffsetRings.cpp:144-145` and `:153`. `lines_under_edge` `OffsetRings.cpp:518` and `:522`. `chord_frame` `Geometry.cpp:51`. `extend_segment` `Geometry.cpp:267` (`policy::is_zero` at `:264`, `policy.hpp:126-128`). `bounds` `Entity.cpp:261` (guard `:260`). `add_arrow` `Leader.cpp:34` (guard `:33`).

Inside the coordinate envelope a chord of two finite points in `[-1e8, 1e8]` has finite length (at most `2e8 * sqrt(2)`), far below the `2^512` overflow. Those quotients stay bit-identical, from `1e-6 m` up to `1e8 m`. A zero-length edge stays `{+0,+0}` instead of Inf. A NaN or Inf divisor means the vector was already non-finite or had overflowed. The result is then the IEEE quotient, not a point at the origin (`LES-INTERNAL-002`). `verify.md:280-281` left the 18-site sweep as `INSUFFICIENT_EVIDENCE`; the lines above close that for this plan. Full `ctest` is the regression net for the finite paths. There is no caller of `operator/=` (`verify.md:277-278`).

### Q3. Existing tests

None lock the defective `operator/=` result. A search of `nscad/` finds `operator/=` only at the definition (`verify.md:275-276`).

None lock `operator/` of NaN or `+/-Inf` as `{+0,+0}`. The only point division by a literal under `nscad/tests/` is `geometry_primitives.cpp:126`. `LES-POLICY-011` therefore adds no rewrite of an existing assertion. Do not delete or rewrite `:125-127`. That pin is the zero contract, and it still passes.

These pins stay:

- `geometry_primitives.cpp:125-127`: `a / 0.0` is `{+0,+0}` via `exact_equal`. `exact_equal` is `x == o.x && y == o.y` (`geometry.hpp:331-336`), so it treats `-0` as `+0` and does not compare NaN. The new case locks clear sign bits for the sentinel. `:125-127` does not.
- Finite `operator/` in `Point_ArithmeticAndVectorOps` (`geometry_primitives.cpp:8-38`) is unchanged.
- Direct tests `offset_rings.cpp` and `selection_insert_contract.cpp` reach `operator/` through finite callers. Finite non-zero quotients are unchanged, so those files are not edited.

### Q4. New test requirements

File: `nscad/tests/geometry/geometry_primitives.cpp`. Append `TEST_CASE(Point_DivideZeroSentinelAndIeeeSiblings)` once, as the first case of the shared append in section 9. That case is `ACT-GEOMETRY-016`. It is the mutation probe for this helper (`LES-POLICY-003`).

- Delete the `is_zero_divisor` branch. `{-3,4} / +0` becomes Inf, and `{0,0} / +0` becomes NaN. The positive-zero check fails.
- Restore the old NaN swallow, or reject Inf as well. qNaN and sNaN become `{+0,+0}` instead of `{NaN,NaN}`. `{-3,4} / +Inf` becomes `{+0,+0}` instead of `{-0,+0}` (`verify.md:269`); `std::signbit` on `x` stays clear, so the Inf row fails. `exact_equal` would not catch that sign.
- Change only one operator. qNaN siblings differ (`operator/` is `{+0,+0}` today, `operator/=` is `{NaN,NaN}`). `std::bit_cast` to `std::uint64_t` fails.
- Make the helper true for every finite `s`. `src / 2` becomes `{+0,+0}` instead of `{-1.5, 2}`.

The case does not pin a tiny-divisor overflow to Inf, does not pin a NaN sign or payload beyond bit agreement with the raw division of the same loaded divisor, and does not read `FE_INVALID` (`LES-POLICY-008`).

### Q5. Edit specification

File: `nscad/include/nscad/geometry.hpp`, lines 301-320.

Current:

```cpp
    // Zero-division guard: returns {0,0} instead of inf/NaN.
    constexpr Point2D operator/(double s) const noexcept {
        // Comparison-only test so the function stays constexpr on MSVC, where
        // std::fpclassify / std::isfinite are not constexpr before C++23.
        // Same result: +0.0, -0.0, NaN (all comparisons false) and +/-inf.
        if (!(s < 0.0 || s > 0.0) || s > std::numeric_limits<double>::max() ||
            s < -std::numeric_limits<double>::max()) { return {0.0, 0.0}; }
        return {x / s, y / s};
    }
    Point2D& operator+=(const Point2D& o) noexcept { x += o.x; y += o.y; return *this; }
    Point2D& operator-=(const Point2D& o) noexcept { x -= o.x; y -= o.y; return *this; }
    Point2D& operator*=(double s) noexcept { x *= s; y *= s; return *this; }
    Point2D& operator/=(double s) noexcept {
        // fpclassify zero check: gcc -Wfloat-equal-compliant
        // replacement for `s == 0.0` with bit-identical behavior (matches
        // +0.0 and -0.0 only; non-finite values still fall through to the
        // division, exactly as before).
        if (std::fpclassify(s) == FP_ZERO) { x = 0.0; y = 0.0; return *this; }
        x /= s; y /= s; return *this;
    }
```

Replacement:

```cpp
    // +0 and -0 return {+0,+0}. NaN and +/-Inf use IEEE division.
    constexpr Point2D operator/(double s) const noexcept {
        if (is_zero_divisor(s)) { return {0.0, 0.0}; }
        return {x / s, y / s};
    }
    Point2D& operator+=(const Point2D& o) noexcept { x += o.x; y += o.y; return *this; }
    Point2D& operator-=(const Point2D& o) noexcept { x -= o.x; y -= o.y; return *this; }
    Point2D& operator*=(double s) noexcept { x *= s; y *= s; return *this; }
    Point2D& operator/=(double s) noexcept {
        if (is_zero_divisor(s)) { x = 0.0; y = 0.0; return *this; }
        x /= s;
        y /= s;
        return *this;
    }
```

File: `nscad/include/nscad/geometry.hpp`, after `distance_to_sq` and before the closing brace of `Point2D` (current lines 346-347).

Current:

```cpp
    [[nodiscard]] double distance_to_sq(const Point2D& other) const noexcept;
};
```

Replacement:

```cpp
    [[nodiscard]] double distance_to_sq(const Point2D& other) const noexcept;

private:
    // True only for +0.0 and -0.0. False for NaN and +/-Inf.
    // Ordered compares: NaN fails both sides, so it is not treated as zero.
    // constexpr, and no == on a double (-Wfloat-equal).
    [[nodiscard]] static constexpr bool is_zero_divisor(double s) noexcept {
        return s <= 0.0 && s >= 0.0;
    }
};
```

`operator+=`, `operator-=`, and `operator*=` are copied unchanged so the replacement is unique. In-class member bodies see `is_zero_divisor` even though it is declared later in the class. Do not remove `#include <limits>` at `geometry.hpp:15` in this step. After the edit the header no longer names `std::numeric_limits`; other translation units may include `geometry.hpp` for that transitive header, and this plan does not audit that. The header comment must not contain the token `fpclassify`. Phase 4's grep on `geometry.hpp` requires that token to be absent.

---

## 4. ACT-GEOMETRY-016 - tests for both divide operators

### Q1. Impact map

Same symbol map as section 3. The new case calls `operator/` and `operator/=` directly. No production caller is added. Header under test: `geometry.hpp`. Module: `geometry`.

### Q2. Breakage and contract risk

The test reads return values only. It does not change production code. Each divisor is stored in a volatile and loaded once into an automatic `double`, then that value is used for `operator/`, `operator/=`, and the raw oracle. That keeps NaN and Inf from being folded as literals (`LES-POLICY-008`) and keeps a signaling NaN from being loaded twice. The assertions are values and sign bits, not `FE_INVALID`. On a platform that quiets a signaling NaN at that single load, both operators and the raw division still see the same quiet NaN, and both components are still NaN. Flag behavior on other libm implementations stays `INSUFFICIENT_EVIDENCE` (`verify.md:533-538`).

### Q3. Existing tests

No test locks a non-finite `operator/` or `operator/=` (`verify.md:275-276`, `verify.md:404-405`). `geometry_primitives.cpp:125-127` locks `operator/` by zero and must still pass. Do not edit it. The new case covers `operator/=` by `+0` and `-0`, and `operator/` by `-0`, which `:126` does not pass.

### Q4. New test requirements

`TEST_CASE(Point_DivideZeroSentinelAndIeeeSiblings)` in `nscad/tests/geometry/geometry_primitives.cpp`.

Source point `{-3, 4}`, the verifier point (`verify.md:268`). One volatile load per divisor.

- `+0.0` and `-0.0`: both operators return `{+0,+0}` (`fpclassify` is `FP_ZERO` and `!signbit` on both components), including `{0,0} / +0` and `{0,0} / -0`.
- qNaN and sNaN: both components are NaN, and `operator/` bits equal `operator/=` bits and the raw `{x / s, y / s}` bits.
- `+Inf`: IEEE quotient `{-0,+0}` (`signbit` on `x` only). `operator/` and `operator/=` bit-equal, and bit-equal to the raw quotient (`verify.md:269`).
- `-Inf`: IEEE quotient `{+0,-0}` (`signbit` on `y` only). Same sibling and raw checks (`verify.md:269`).
- Point `{+Inf, -4}` divided by `+Inf`: `{NaN, -0}` on both operators (`verify.md:270`). Divided by qNaN: `{NaN,NaN}` and the operators match.
- `src / 2` and `src /= 2` are `{-1.5, 2}` and bit-equal.
- `src / DBL_MAX` is finite, `x < 0`, `y > 0`, and bit-equal to the raw quotient and to `operator/=`. This fails a helper that rejects the largest finite divisor. It does not pin the tiny magnitude beyond that.

`exact_equal` is not used. It treats `-0` as `+0` and NaN as unequal (`geometry.hpp:331-336`). Bits go through `std::bit_cast` to `std::uint64_t`. The case does not assert flags, does not pin subnormal overflow, and does not mention `operator+=`.

### Q5. Edit specification

The case is the first test in the single append in section 9. Add `#include <bit>` and `#include <cmath>` next to the existing includes (current lines 1-4) so `std::bit_cast`, `std::signbit`, `std::fpclassify`, and `std::isnan` do not depend on a transitive include. `exact_predicates.cpp:9-12` is the existing `bit_cast` pattern.

Current:

```cpp
#include "test_framework.h"
#include "kernel.h"
#include <cstdint>
#include <limits>
```

Replacement:

```cpp
#include "test_framework.h"
#include "kernel.h"
#include <bit>
#include <cmath>
#include <cstdint>
#include <limits>
```

---

## 5. ACT-GEOMETRY-013 - `nearly_equals` rejects a non-finite tolerance

### Q1. Impact map

`python3 scripts/query_index.py --impact nearly_equals` prints two functions. Edit only `Point2D::nearly_equals`.

- `Point2D::nearly_equals`, `Point.cpp:11`. Signature `bool (const Point2D &, double) const noexcept`. Callees: 0 (the `std::abs` call is not an indexed callee). Indirect: self false, blast chain true. Affected modules: `block`, `boolean`, `constraint`, `database`, `dimension`, `edit`, `format`, `geometry`, `hatch`, `internal`, `polygon`, `selection`, `snap`, `undo`.
- Direct callers (11), index line then the call expression read in `nscad/`: `stretch_grip` `Grip.cpp:281` calls `:318` and `:461`; `slice` `PolygonSlice.cpp:22` calls `:33`; `edit_shape_error` `edit_guards.hpp:27` calls `:34`; `measure_ordinate` `Dimension.cpp:613` calls `:644`; `calculate_ordinate` `Dimension.cpp:368` calls `:385`; `explode` `Dimension.cpp:816` calls `:849`; `entity_error` `DatabaseValidation.cpp:475` calls `:509` and `:572`; `bounds` `Entity.cpp:23` calls `:161`; `validate` `PolygonValidate.cpp:195` calls `:218` and `:225`; `fewer_than_three_distinct` `PolygonBoolean.cpp:1458` calls `:1465` and `:1470`; `fewer_than_three_points` `DatabaseValidation.cpp:203` calls `:207` and `:212`.
- Every production call passes the default tolerance or `policy::GEOMETRIC_EPS`. Both are finite (`verify.md:296-300`).
- Transitive callers: 108. Direct tests: 22, including `geometry_primitives.cpp`. Transitive tests: 185.
- `Transform2D::nearly_equals` at `Transform2D.cpp:209` is the sibling pattern. Direct callers of that overload: 0. Direct tests: `transform2d_basics.cpp` only. Do not edit `Transform2D.cpp`.

Header declaration: `geometry.hpp:342`. `Point.cpp` includes `geometry.hpp`, `policy.hpp`, and `<cmath>` (`Point.cpp:5-7`).

### Q2. Breakage and contract risk

Boolean change is confined to a non-finite tolerance, and to the same early reject Transform2D already uses.

- Finite points at tolerance `+Inf` change from true to false. That is the defect (`verify.md:286-287`).
- Negative finite tolerance stays false. `-0.0 < 0.0` is false, so a tolerance of `-0` still accepts an exact point, matching `eps < 0.0` at `Transform2D.cpp:210`.
- NaN and `-Inf` tolerances stay false.
- A non-finite coordinate is rejected before the subtraction, matching `Transform2D.cpp:213-216`. For `Point2D` the existing `<=` compare is already false when the difference is NaN, so Inf-versus-itself is already false (`verify.md:287-288`). The early return stops the `Inf - Inf` invalid operation measured at `verify.md:512-518`. It does not change a finite-point result.
- `+0` and `-0` coordinates stay nearly equal at a finite non-negative tolerance, because both are finite and `abs(+0 - -0)` is `+0`.
- The inclusive boundary stays `abs(dx) <= tolerance` and `abs(dy) <= tolerance`. A difference of exactly `1e-6` at tolerance `1e-6` stays true.

No production caller passes a non-finite tolerance, so those call results stay the same. Layout, signature, and `noexcept` stay the same. Envelope points at `+/-1e8` with the default `1e-6` tolerance are unchanged.

### Q3. Existing tests

None pass a non-finite tolerance to `Point2D::nearly_equals` (`verify.md:292-295`). `transform2d_basics.cpp:353-355` targets the matrix overload and is not edited.

Pins that stay, all finite:

- `geometry_primitives.cpp:119-123`: default tolerance, `1e-3` rejection, `5e-7` inside `1e-6`, `5e-7` outside `1e-7`.
- Every other `nearly_equals` assertion found under `nscad/tests/` uses a finite tolerance (default, `0.0`, `1e-12`, `1e-9`, `1e-6`, or `policy::GEOMETRIC_EPS`).

Do not rewrite `:119-123`. They do not pin `+Inf`.

### Q4. New test requirements

`TEST_CASE(Point_NearlyEqualsRejectsNonFinite)` in the section 9 append. That case is `ACT-GEOMETRY-017`.

Rows, all volatile for NaN and Inf:

- `origin.nearly_equals(far, +Inf)` is false, with `far` at `(1e8, -1e8)`. Deleting the tolerance guard restores true (`verify.md:286`). This is the mutation probe.
- The same pair at `-Inf` and at NaN is false.
- `origin.nearly_equals(origin, NaN)` is false.
- `origin.nearly_equals(origin, -1)` is false.
- An Inf point versus itself, at the default tolerance and at `+Inf`, is false. An Inf point versus the origin at the default tolerance is false.
- `origin.nearly_equals({1e-6, -1e-6}, 1e-6)` is true, and one ULP past `1e-6` on `x` is false. Deleting the inclusive `<=` fails the exact `1e-6` row. This does not replace `:122-123`.

Do not assert `FE_INVALID`. The backlog marks that assertion optional (`backlog.md:98`). `LES-POLICY-008` forbids locking a flag that depends on constant folding and on one libm. The coordinate guard is what keeps the subtraction from running; the boolean contract is the assertion.

The case does not sweep unrelated magnitudes, does not call `Transform2D::nearly_equals`, and does not pin `-0` tolerance.

### Q5. Edit specification

File: `nscad/src/geometry/Point.cpp`, lines 11-13.

Current:

```cpp
bool Point2D::nearly_equals(const Point2D& rhs, double tolerance) const noexcept {
    return std::abs(x - rhs.x) <= tolerance && std::abs(y - rhs.y) <= tolerance;
}
```

Replacement:

```cpp
bool Point2D::nearly_equals(const Point2D& rhs, double tolerance) const noexcept {
    if (!std::isfinite(tolerance) || tolerance < 0.0) {
        return false;
    }
    if (!std::isfinite(x) || !std::isfinite(y) ||
        !std::isfinite(rhs.x) || !std::isfinite(rhs.y)) {
        return false;
    }
    return std::abs(x - rhs.x) <= tolerance && std::abs(y - rhs.y) <= tolerance;
}
```

The test case is the second case in the section 9 append.

---

## 6. ACT-GEOMETRY-017 - tests for `nearly_equals`

### Q1. Impact map

Same `Point2D::nearly_equals` map as section 5. The new case is a direct test. It does not add a production caller. The matrix overload in `transform2d_basics.cpp` is out of scope.

### Q2. Breakage and contract risk

Test-only. Finite assertions already in the file keep the inclusive boundary. The new rows use volatile NaN and Inf. No flag is cleared or asserted. A finite point at exactly `1e-6` is the boundary row; one ULP past it is the outside row. Nothing in the case requires a particular ULP distance at `1e8` beyond the point coordinates themselves.

### Q3. Existing tests

No test locks `nearly_equals` at `+Inf` as true. `:119-123` stay. The matrix cases at `transform2d_basics.cpp:345-357` stay.

### Q4. New test requirements

See section 5 Q4. The case name is `Point_NearlyEqualsRejectsNonFinite`. It asserts the three backlog rows (`+Inf` tolerance, NaN tolerance, Inf point versus itself) plus the negative tolerance and the exact `1e-6` boundary so the guard and the inclusive compare are each isolated.

### Q5. Edit specification

No production edit beyond section 5. Append the case once, as part of section 9. Do not insert a second copy.

---

## 7. ACT-GEOMETRY-014 - non-finite boxes fail closed

### Q1. Impact map

One local helper, `corners_finite`, in the anonymous namespace of `Bounds.cpp`. It is not a header symbol.

`python3 scripts/query_index.py --impact expand` prints two overloads. Edit `expand(const Bounds2D&)`. Do not change the body of `expand(const Point2D&)`.

- `expand(const Point2D&)`, `Bounds.cpp:24`. Signature `void (const Point2D &) noexcept`. Callees: 0. Affected modules: `block`, `database`, `edit`, `geometry`, `hatch`, `polygon`, `selection`, `snap`. Direct callers (10): `compute_hatch_fill` `HatchEngine.cpp:130`, `reach_bounds` `OffsetRings.cpp:346`, `expand(Bounds)` `Bounds.cpp:39` (calls `:47-48`), `arc_segment_bounds` `Geometry.cpp:457`, `expand_insert_bounds` `BlockResolve.cpp:202`, `transform_bounds` `Transform2D.cpp:176`, `local_bounds` `BlockApi.cpp:59`, `bounds` `Entity.cpp:23`, `bounds` `Polygon.cpp:173`, `expand_block_corners` `BlockResolve.cpp:106`. Direct tests: `bulge_arc_math.cpp`, `geometry_primitives.cpp`, `geometry_non_finite.cpp`. The point overload still ignores a non-finite point (`Bounds.cpp:26`). Its callers are unchanged.
- `expand(const Bounds2D&)`, `Bounds.cpp:39`. Signature `void (const Bounds2D &) noexcept`. Callees: `expand(const Point2D&)` at `Bounds.cpp:24`. Affected modules: `block`, `database`, `geometry`, `hatch`, `polygon`, `selection`, `snap`. Direct callers (12): `Node::recalculate_bounds` `SpatialIndex.cpp:44`, `region_bounds` `Region.cpp:115`, `compute_hatch_fill` `HatchEngine.cpp:130`, `bounds` `DatabaseBounds.cpp:45`, `bounds` `Selection.cpp:142`, `local_bounds` `BlockApi.cpp:59`, `bounds` `Entity.cpp:23`, `expand_block_corners` `BlockResolve.cpp:106`, `check_node` `SpatialIndex.cpp:460`, `split_node` `SpatialIndex.cpp:71`, `calc_enlargement` `SpatialIndex.cpp:23`, `insert_recursive` `SpatialIndex.cpp:161`. Transitive callers: 27. Direct tests: `block_transform_parity.cpp`, `geometry_primitives.cpp`, `spatial_index_remove.cpp`. Transitive tests: 49.

`python3 scripts/query_index.py --impact intersects`:

- `Bounds2D::intersects`, `Bounds.cpp:69`. Signature `bool (const Bounds2D &) const noexcept`. Callees: 0. Affected modules: `database`, `edit`, `polygon`, `selection`, `snap`.
- Direct callers (4), index line then call expression: `shrink_holes` `OffsetRings.cpp:402` calls `:408`; `subtract_piece` `OffsetRings.cpp:366` calls `:372`; `query_window_recursive` `SpatialIndex.cpp:351` calls `:352` and `:364`; `query_crossing_recursive` `SpatialIndex.cpp:331` calls `:332`, `:338`, and `:344`.
- Transitive callers: 19. Direct tests: `geometry_primitives.cpp`, `bounds_non_finite.cpp`, `spatial_index_remove.cpp`, `test_api.cpp`. Transitive tests: 27.

`python3 scripts/query_index.py --impact contains` prints three overloads. The `Selection::contains(uint64_t)` overload at `Selection.cpp:54` is a different function. Do not edit it.

- `Bounds2D::contains(const Point2D&)`, `Bounds.cpp:53`. Direct callers: 0. Direct tests: `geometry_primitives.cpp`, `region_basics.cpp`, `insert_bounds_budget.cpp`, `insert_resolve_budget_guards.cpp`, `test_api.cpp`, `test_database.cpp`.
- `Bounds2D::contains(const Bounds2D&)`, `Bounds.cpp:61`. Affected modules: `database`, `selection`. Direct callers (2): `find_and_remove_impl` `SpatialIndex.cpp:238` calls `:258`; `query_window_recursive` `SpatialIndex.cpp:351` calls `:358`. Transitive callers: 7. Direct tests: `geometry_primitives.cpp`, `spatial_index_remove.cpp`.

Header: `geometry.hpp:361-390` declares the public fields and the three functions. `min_pt`, `max_pt`, and `empty` stay public (`geometry.hpp:364-366`). `Bounds.cpp` includes `geometry.hpp`, `<algorithm>`, and `<cmath>` (`Bounds.cpp:5-7`).

### Q2. Breakage and contract risk

`corners_finite` is true when all four coordinates are finite. Empty boxes return before that test, as they do today.

`expand(const Bounds2D&)` returns immediately when `other.empty` is true or when `other` has a non-finite corner. A finite non-empty `other` still copies onto an empty receiver and still expands a finite receiver through `expand(const Point2D&)`. Production boxes come from the constructor or from `expand(Point)`, both of which already refuse non-finite input (`Bounds.cpp:15-21`, `:26`), so a finite merge is unchanged. The behavior change is a poisoned `other`: it is no longer copied onto an empty receiver, and a mixed box (one finite corner, one non-finite corner) is not partially merged. No test pins that partial merge.

`intersects` returns false when either box has a non-finite corner, before the separation tests. Finite boxes keep the current `GEOMETRIC_TOLERANCE` compares (`Bounds.cpp:73-78`). A fully NaN box changes from "intersects every finite box" to false (`verify.md:313-314`). A single NaN `max_pt.x` changes from `intersects(unit) == true` to false, and it was already false against a distant box (`verify.md:441-443`). An open interval from `-Inf` to `+Inf` changes from intersecting the unit box to false. Those states are not produced by the constructor.

`contains` gains the same corner check. For a NaN box the boolean is already false, because a NaN compare fails (`verify.md:314`). The check is not redundant for Inf: a box with both corners at `+Inf`, or a box spanning `-Inf` to `+Inf`, contains itself today (`+Inf >= +Inf` and `-Inf >= -Inf` are true). After the check, `contains` of a non-finite box is false. Finite containment, including the `1e-6` pad at `+/-1e8` (`verify.md:242-244`), is unchanged.

`width`, `height`, `area`, and `center` are inline and stay IEEE on a public-field poison box (`geometry.hpp:373-380`, `verify.md:529-532`). That is a residual, not an edit. Callers that only read those accessors on a well-formed box are unchanged.

Signatures and layout stay the same. No caller file is edited. Spatial queries of finite geometry stay on the finite path.

### Q3. Existing tests

None construct a non-empty NaN box (`verify.md:323-327`). Pins that stay:

- `bounds_non_finite.cpp:17-39`: the constructor of a NaN or Inf corner is empty, and that empty box does not intersect.
- `bounds_non_finite.cpp:41-67`: `CadDatabase` queries of constructor NaN and Inf boxes stay empty. The constructor path is unchanged, so these stay green.
- `geometry_non_finite.cpp:121-133`: `expand(Point)` ignores NaN and Inf. That function body is not edited.
- `geometry_primitives.cpp:644-662`: `expand(empty)` leaves the finite box. `other.empty` still returns first.

No test expects a NaN box to intersect, and no test expects an Inf box to contain itself.

### Q4. New test requirements

`TEST_CASE(Bounds_ExpandNaNBoxIntersectsNothing)` in `nscad/tests/input_gate/bounds_non_finite.cpp`. That case is `ACT-GEOMETRY-018`. The file already defines `NaN` and `Inf`.

Rows:

- Public-field box, `empty == false`, both corners NaN. `intersects(unit)` and `unit.intersects(poison)` are false. `intersects` of a finite box at `(1e8, 1e8)` is false both ways. `poison.contains(poison)` is false. Deleting the `intersects` guard restores `intersects(unit) == true` (`verify.md:313`).
- Empty receiver `expand(poison)` stays empty. Deleting the `expand(Bounds)` guard copies the poison (`verify.md:314-316`).
- Finite box `(0,0)-(2,3)` expanded by `poison` keeps those corners. This fails a guard that rejects every `expand(Bounds)`.
- Single NaN `max_pt.x` with finite `y`, `empty == false`, does not intersect the unit box. A guard that triggers only when all four coordinates are NaN fails this row (`verify.md:441`).
- Public-field box from `(-Inf,-Inf)` to `(+Inf,+Inf)` does not intersect the unit box and does not contain itself. NaN `contains(self)` is already false without the new `contains` guard, so this Inf row is the mutation probe for that guard (`LES-POLICY-003`).
- Finite merge `(0,0)-(1,1)` expanded by `(2,-1)-(4,3)` becomes `(0,-1)-(4,3)`, intersects the unit box, and contains it. This locks the finite path only. It does not pin the `1e-6` edge; existing tests do that.

The case does not assert `width()` of a poison box, does not call `CadDatabase`, and does not change `expand(Point)`.

### Q5. Edit specification

File: `nscad/src/geometry/Bounds.cpp`. Insert the helper immediately after the namespace opens (current line 9).

Current:

```cpp
namespace nscad::kernel {

Bounds2D::Bounds2D(const Point2D& p1, const Point2D& p2) noexcept
```

Replacement:

```cpp
namespace nscad::kernel {

namespace {

[[nodiscard]] bool corners_finite(const Bounds2D& box) noexcept {
    return std::isfinite(box.min_pt.x) && std::isfinite(box.min_pt.y) &&
           std::isfinite(box.max_pt.x) && std::isfinite(box.max_pt.y);
}

} // namespace

Bounds2D::Bounds2D(const Point2D& p1, const Point2D& p2) noexcept
```

File: `nscad/src/geometry/Bounds.cpp`, lines 39-49.

Current:

```cpp
void Bounds2D::expand(const Bounds2D& other) noexcept {
    if (other.empty) {
        return;
    }
    if (empty) {
        *this = other;
        return;
    }
    expand(other.min_pt);
    expand(other.max_pt);
}
```

Replacement:

```cpp
void Bounds2D::expand(const Bounds2D& other) noexcept {
    // Match the constructor: a non-finite corner is not a box and is not merged.
    if (other.empty || !corners_finite(other)) {
        return;
    }
    if (empty) {
        *this = other;
        return;
    }
    expand(other.min_pt);
    expand(other.max_pt);
}
```

File: `nscad/src/geometry/Bounds.cpp`, lines 53-59.

Current:

```cpp
bool Bounds2D::contains(const Point2D& pt) const noexcept {
    if (empty) {
        return false;
    }
    return pt.x >= min_pt.x - GEOMETRIC_TOLERANCE && pt.x <= max_pt.x + GEOMETRIC_TOLERANCE &&
           pt.y >= min_pt.y - GEOMETRIC_TOLERANCE && pt.y <= max_pt.y + GEOMETRIC_TOLERANCE;
}
```

Replacement:

```cpp
bool Bounds2D::contains(const Point2D& pt) const noexcept {
    if (empty || !corners_finite(*this)) {
        return false;
    }
    return pt.x >= min_pt.x - GEOMETRIC_TOLERANCE && pt.x <= max_pt.x + GEOMETRIC_TOLERANCE &&
           pt.y >= min_pt.y - GEOMETRIC_TOLERANCE && pt.y <= max_pt.y + GEOMETRIC_TOLERANCE;
}
```

File: `nscad/src/geometry/Bounds.cpp`, lines 61-67.

Current:

```cpp
bool Bounds2D::contains(const Bounds2D& other) const noexcept {
    if (empty || other.empty) {
        return false;
    }
    return other.min_pt.x >= min_pt.x - GEOMETRIC_TOLERANCE && other.max_pt.x <= max_pt.x + GEOMETRIC_TOLERANCE &&
           other.min_pt.y >= min_pt.y - GEOMETRIC_TOLERANCE && other.max_pt.y <= max_pt.y + GEOMETRIC_TOLERANCE;
}
```

Replacement:

```cpp
bool Bounds2D::contains(const Bounds2D& other) const noexcept {
    if (empty || other.empty || !corners_finite(*this) || !corners_finite(other)) {
        return false;
    }
    return other.min_pt.x >= min_pt.x - GEOMETRIC_TOLERANCE && other.max_pt.x <= max_pt.x + GEOMETRIC_TOLERANCE &&
           other.min_pt.y >= min_pt.y - GEOMETRIC_TOLERANCE && other.max_pt.y <= max_pt.y + GEOMETRIC_TOLERANCE;
}
```

File: `nscad/src/geometry/Bounds.cpp`, lines 69-80.

Current:

```cpp
bool Bounds2D::intersects(const Bounds2D& other) const noexcept {
    if (empty || other.empty) {
        return false;
    }
    if (max_pt.x < other.min_pt.x - GEOMETRIC_TOLERANCE || min_pt.x > other.max_pt.x + GEOMETRIC_TOLERANCE) {
        return false;
    }
    if (max_pt.y < other.min_pt.y - GEOMETRIC_TOLERANCE || min_pt.y > other.max_pt.y + GEOMETRIC_TOLERANCE) {
        return false;
    }
    return true;
}
```

Replacement:

```cpp
bool Bounds2D::intersects(const Bounds2D& other) const noexcept {
    if (empty || other.empty || !corners_finite(*this) || !corners_finite(other)) {
        return false;
    }
    if (max_pt.x < other.min_pt.x - GEOMETRIC_TOLERANCE || min_pt.x > other.max_pt.x + GEOMETRIC_TOLERANCE) {
        return false;
    }
    if (max_pt.y < other.min_pt.y - GEOMETRIC_TOLERANCE || min_pt.y > other.max_pt.y + GEOMETRIC_TOLERANCE) {
        return false;
    }
    return true;
}
```

The constructor and `expand(const Point2D&)` stay as they are. The tolerance expressions stay as they are.

---

## 8. ACT-GEOMETRY-018 - NaN-box regression

### Q1. Impact map

Same `expand(Bounds)`, `intersects`, and `contains(Bounds)` maps as section 7. The new case is a direct test in `bounds_non_finite.cpp`, which is already a direct test of `intersects`. No production caller is added.

### Q2. Breakage and contract risk

Test-only. The constructor cases above it stay on the empty-box path. The new case writes public fields and calls `expand(Bounds)`. It uses the file-scope `NaN` and `Inf` constants. It does not open a database.

### Q3. Existing tests

`Bounds_NaNBox_IntersectsNothing` (`bounds_non_finite.cpp:30-38`) builds the NaN box through the constructor, so `is_empty()` is true. It does not lock the public-field fail-open. Leave it in place. `geometry_non_finite.cpp:121-133` is not edited.

### Q4. New test requirements

See section 7 Q4. The case name is `Bounds_ExpandNaNBoxIntersectsNothing`. It covers both construction paths named in the backlog: public fields, and `expand(Bounds)` onto an empty receiver. `contains(self) == false` is asserted on the NaN box and on the Inf extent box.

### Q5. Edit specification

No production edit beyond section 7. Append the case in section 10 once, after `Query_Finite_Unchanged` (the current file ends at line 68).

---

## 9. ACT-GEOMETRY-015 - non-finite `normalized()` is `{NaN,NaN}`

### Q1. Impact map

`python3 scripts/query_index.py --impact normalized`:

- `Point2D::normalized`, `Point.cpp:15`. Signature `Point2D () const noexcept`. Callees: `policy::is_zero` `policy.hpp:126`, `Point2D::length` `geometry.hpp:325`. After this edit, `std::isfinite` is also called; it is not an indexed symbol. Indirect: self false, blast chain false. Affected modules: `constraint`, `edit`, `geometry`, `polygon`.
- Direct callers reported by the index (3), which is a lower bound (`verify.md:563-564`): `solve` `Constraint.cpp:96`, `solve` `Constraint.cpp:173`, `compute_corners` `PolygonOffset.cpp:293`.
- Call expressions read in `nscad/`: `Constraint.cpp:130`, `:146`, `:163` (inside `solve()` at `:96`); `Constraint.cpp:356`, `:370`, `:400`, `:414`, `:437`, `:449`, `:457` (inside `solve(CadDatabase&)` at `:173`); `PolygonOffset.cpp:438` (inside `compute_corners` at `:293`). `BlockMath.cpp:46-47` mentions `normalized()` in a comment and does not call it.
- Transitive callers (11): `offset_entity` `EditOffset.cpp:275`, `solve_constraints` `Constraint.cpp:562`, `offset_edges` `PolygonOffset.cpp:950`, `offset_rings` `OffsetRings.cpp:738`, both `solve` overloads, `offset` `PolygonOffset.cpp:937`, `offset_polygon_variable` `Geometry.cpp:271`, `build_ring` `PolygonOffset.cpp:823`, `try_candidates` `PolygonOffset.cpp:876`, `compute_corners`.
- Direct tests: `geometry_primitives.cpp` only. Transitive tests (23): `constraint_solve_all_or_nothing.cpp`, `edit_all_or_nothing.cpp`, `edit_guards_stretch_grip.cpp`, `operation_scope.cpp`, `solve.cpp`, `edit_offset.cpp`, `concave_ortho_offset.cpp`, `concave_ortho_offset_closure.cpp`, `concave_ortho_offset_notch.cpp`, `concave_ortho_real_scale_boolean.cpp`, `concave_ortho_real_scale_offset.cpp`, `constraint_solver.cpp`, `geometry_primitives.cpp`, `offset_rings.cpp`, `polygon_offset.cpp`, `edit_api_errors.cpp`, `polygon_validation.cpp`, `semantic_field.cpp`, `constraint.cpp`, `test_correctness.cpp`, `test_determinism_audit.cpp`, `test_main.cpp`, `tools/bench/bench_scenarios.cpp`.

`length()` remains `std::sqrt(length_sq())` (`geometry.hpp:324-325`). Do not edit `policy.hpp`.

### Q2. Breakage and contract risk

The new branch runs only when `length()` is not finite. `is_zero(+Inf)` and `is_zero(NaN)` are already false (`geometry_primitives.cpp:614-616`), so today those inputs fall through to the divide:

- Finite components whose squares overflow: `x/Inf` is `{+0,+0}`. This changes to `{NaN,NaN}`. That is the owner decision (`backlog.md:96`, `verdict.md:489`).
- `(+Inf, 0)`: today `{NaN, +0}` because `Inf/Inf` is NaN and `0/Inf` is `+0`. This changes to `{NaN,NaN}`. A finite zero component is no longer mixed into a non-finite length.
- A NaN component already divides to NaN. The early return keeps `{NaN,NaN}`.

`{+0,+0}` is returned only from the `policy::is_zero(len)` branch, which requires a finite length. The inclusive boundary stays: `length == GEOMETRIC_EPS` returns `{+0,+0}`, and one ULP above it returns a unit vector (`Point.cpp:17-20`, `geometry_primitives.cpp:631-641`).

Envelope: a difference of two coordinates inside `[-1e8, 1e8]` has magnitude at most `2e8`. `length_sq` is at most `8e16`, far below the `2^512` overflow. `length_sq(1e8, 1e8)` is the finite value `2e16` (`verify.md:344-345`). Callers that pass in-envelope vectors are unchanged. No caller file is edited.

`PolygonOffset.cpp:438` uses the result only in `d_avg * u_s.cross(run_chord) < 0.0` (`PolygonOffset.cpp:438-439`). Both `{+0,+0}` and `{NaN,NaN}` make that compare false, so even an overflowing chord does not take the branch either before or after. The constraint sites store the unit vector and scale it (`Constraint.cpp:130-138` and the later copies). An out-of-envelope anchor changes from a zero direction to a NaN direction. That is the quiet-NaN misuse signal (`LES-INTERNAL-002`). In-envelope anchors do not reach it.

`std::sqrt` remains the libm call on the finite path (`LES-MATH-009`). This plan adds no determinism claim for other platforms.

Signature and `noexcept` stay the same. The header comment on the declaration records the two sentinels so they are not conflated again.

### Q3. Existing tests

None pin overflow `normalized()` to `{+0,+0}` (`verify.md:404-405`). Pins that stay:

- `geometry_primitives.cpp:621-628`: `normalized({0,0})` is `{+0,+0}`. Length `0` is finite, so the new branch does not run.
- `geometry_primitives.cpp:631-641`: `GEOMETRIC_EPS` is zero; one ULP above it has `x` near `1`.
- `geometry_primitives.cpp:29`: `(3,4)` normalizes to length `1`.

Do not rewrite those cases.

### Q4. New test requirements

`TEST_CASE(Point_NormalizedNonFiniteLengthIsNaN)` in the section 9 append. There is no separate `TEST_GAP` row; this case closes the decision inside the same test file.

Rows:

- Volatile `0x1p+512` on one axis, both signs. Both components are NaN. Deleting the guard restores `{+0,+0}` (`verify.md:337-338`). `std::isnan` is the probe; do not use `exact_equal` on NaN.
- Volatile `0x1p+512` on both components. Both are NaN. This magnitude is past the both-components threshold `0x1.6a09e667f3bcdp+511` (`verify.md:461-463`). The test does not pin that exact binade.
- Volatile `(+Inf, 0)`. Both components are NaN, so `y` is not `FP_ZERO`. Deleting the guard leaves `y` as `+0` and this row fails. The one-axis overflow row does not catch that, because overflow already returns `{+0,+0}` for both components.
- Volatile `0x1.fffffffffffffp+511` on one axis (last non-collapsing value, `verify.md:460`). The result is finite, `x > 0.5`, and `y` is `FP_ZERO`. This fails a cutoff placed below the real overflow. It does not pin `sqrt` bits.
- `(MAX_COORDINATE, -MAX_COORDINATE)` is finite and its length is within `1e-9` of `1`. This fails a guard that treats envelope vectors as overflow. `1e-9` is the tolerance already used for `(3,4)` at `geometry_primitives.cpp:30`. It does not pin a 1 ULP oracle.

The short-vector rows stay in their existing cases. This case does not assert `FE_INVALID` and does not call `ConstraintSolver`.

### Q5. Edit specification

File: `nscad/src/geometry/Point.cpp`, lines 5-7, add `<limits>`.

Current:

```cpp
#include "nscad/geometry.hpp"
#include "nscad/policy.hpp"
#include <cmath>
```

Replacement:

```cpp
#include "nscad/geometry.hpp"
#include "nscad/policy.hpp"
#include <cmath>
#include <limits>
```

File: `nscad/src/geometry/Point.cpp`, lines 15-21.

Current:

```cpp
Point2D Point2D::normalized() const noexcept {
    const double len = length();
    if (policy::is_zero(len)) {
        return {0.0, 0.0};
    }
    return {x / len, y / len};
}
```

Replacement:

```cpp
Point2D Point2D::normalized() const noexcept {
    const double len = length();
    if (!std::isfinite(len)) {
        const double nan = std::numeric_limits<double>::quiet_NaN();
        return {nan, nan};
    }
    if (policy::is_zero(len)) {
        return {0.0, 0.0};
    }
    return {x / len, y / len};
}
```

File: `nscad/include/nscad/geometry.hpp`, line 343.

Current:

```cpp
    [[nodiscard]] Point2D normalized()        const noexcept;
```

Replacement:

```cpp
    // {+0,+0} only for policy::is_zero(length()). A non-finite length returns {NaN,NaN}.
    [[nodiscard]] Point2D normalized()        const noexcept;
```

Apply this declaration edit together with the `is_zero_divisor` insertion in section 3, matching text, after the operator replacement.

The test case is the third case in the append below. Append all three cases once, after `Bounds_AnEmptyBoxHoldsNothing` (current file ends at line 663).

```cpp
static std::uint64_t double_bits(double v) {
    return std::bit_cast<std::uint64_t>(v);
}

static bool same_point_bits(const Point2D& a, const Point2D& b) {
    return double_bits(a.x) == double_bits(b.x) && double_bits(a.y) == double_bits(b.y);
}

static double load_volatile(double s) {
    volatile double sink = s;
    return sink;
}

static bool positive_zero_point(const Point2D& p) {
    return std::fpclassify(p.x) == FP_ZERO && !std::signbit(p.x) &&
           std::fpclassify(p.y) == FP_ZERO && !std::signbit(p.y);
}

static bool zero_divisor_is_positive_zero(const Point2D& p, double s) {
    const double div = load_volatile(s);
    const Point2D quot = p / div;
    Point2D acc = p;
    acc /= div;
    return positive_zero_point(quot) && positive_zero_point(acc) && same_point_bits(quot, acc);
}

static bool siblings_match_ieee(const Point2D& p, double s) {
    const double div = load_volatile(s);
    const Point2D raw{p.x / div, p.y / div};
    const Point2D quot = p / div;
    Point2D acc = p;
    acc /= div;
    return same_point_bits(quot, acc) && same_point_bits(quot, raw);
}

// ACT-GEOMETRY-016. Zero divisors are {+0,+0}. NaN and Inf follow IEEE.
// exact_equal treats -0 as +0 and NaN as unequal, so bits are compared.
TEST_CASE(Point_DivideZeroSentinelAndIeeeSiblings) {
    const Point2D src{-3.0, 4.0};
    const Point2D zero{0.0, 0.0};
    volatile double pos_zero = 0.0;
    volatile double neg_zero = -0.0;
    volatile double qnan = std::numeric_limits<double>::quiet_NaN();
    volatile double snan = std::numeric_limits<double>::signaling_NaN();
    volatile double pos_inf = std::numeric_limits<double>::infinity();
    volatile double neg_inf = -std::numeric_limits<double>::infinity();

    ASSERT_TRUE(zero_divisor_is_positive_zero(src, pos_zero));
    ASSERT_TRUE(zero_divisor_is_positive_zero(src, neg_zero));
    ASSERT_TRUE(zero_divisor_is_positive_zero(zero, pos_zero));
    ASSERT_TRUE(zero_divisor_is_positive_zero(zero, neg_zero));

    ASSERT_TRUE(siblings_match_ieee(src, qnan));
    ASSERT_TRUE(siblings_match_ieee(src, snan));
    {
        const double div = load_volatile(qnan);
        const Point2D quot = src / div;
        ASSERT_TRUE(std::isnan(quot.x) && std::isnan(quot.y));
    }
    {
        const double div = load_volatile(snan);
        const Point2D quot = src / div;
        ASSERT_TRUE(std::isnan(quot.x) && std::isnan(quot.y));
    }

    ASSERT_TRUE(siblings_match_ieee(src, pos_inf));
    {
        const double div = load_volatile(pos_inf);
        const Point2D quot = src / div;
        ASSERT_TRUE(std::fpclassify(quot.x) == FP_ZERO && std::signbit(quot.x));
        ASSERT_TRUE(std::fpclassify(quot.y) == FP_ZERO && !std::signbit(quot.y));
    }
    ASSERT_TRUE(siblings_match_ieee(src, neg_inf));
    {
        const double div = load_volatile(neg_inf);
        const Point2D quot = src / div;
        ASSERT_TRUE(std::fpclassify(quot.x) == FP_ZERO && !std::signbit(quot.x));
        ASSERT_TRUE(std::fpclassify(quot.y) == FP_ZERO && std::signbit(quot.y));
    }

    volatile double inf_x = pos_inf;
    const Point2D inf_src{inf_x, -4.0};
    ASSERT_TRUE(siblings_match_ieee(inf_src, pos_inf));
    {
        const double div = load_volatile(pos_inf);
        const Point2D quot = inf_src / div;
        ASSERT_TRUE(std::isnan(quot.x));
        ASSERT_TRUE(std::fpclassify(quot.y) == FP_ZERO && std::signbit(quot.y));
    }
    ASSERT_TRUE(siblings_match_ieee(inf_src, qnan));
    {
        const double div = load_volatile(qnan);
        const Point2D quot = inf_src / div;
        ASSERT_TRUE(std::isnan(quot.x) && std::isnan(quot.y));
    }

    const Point2D half_quot = src / 2.0;
    Point2D half = src;
    half /= 2.0;
    ASSERT_TRUE(same_point_bits(half_quot, half));
    ASSERT_NEAR(half_quot.x, -1.5, 0.0);
    ASSERT_NEAR(half_quot.y, 2.0, 0.0);

    volatile double big = std::numeric_limits<double>::max();
    ASSERT_TRUE(siblings_match_ieee(src, big));
    {
        const double div = load_volatile(big);
        const Point2D at_max = src / div;
        ASSERT_TRUE(std::isfinite(at_max.x) && std::isfinite(at_max.y));
        ASSERT_TRUE(at_max.x < 0.0);
        ASSERT_TRUE(at_max.y > 0.0);
    }
    return true;
}

// ACT-GEOMETRY-017. +Inf tolerance on finite points is the guard probe.
TEST_CASE(Point_NearlyEqualsRejectsNonFinite) {
    const Point2D origin{0.0, 0.0};
    const Point2D far{1e8, -1e8};
    volatile double nan = std::numeric_limits<double>::quiet_NaN();
    volatile double pos_inf = std::numeric_limits<double>::infinity();
    volatile double neg_inf = -std::numeric_limits<double>::infinity();
    ASSERT_FALSE(origin.nearly_equals(far, pos_inf));
    ASSERT_FALSE(origin.nearly_equals(far, neg_inf));
    ASSERT_FALSE(origin.nearly_equals(far, nan));
    ASSERT_FALSE(origin.nearly_equals(origin, nan));
    ASSERT_FALSE(origin.nearly_equals(origin, -1.0));

    const Point2D inf_pt{pos_inf, -4.0};
    ASSERT_FALSE(inf_pt.nearly_equals(inf_pt));
    ASSERT_FALSE(inf_pt.nearly_equals(inf_pt, pos_inf));
    ASSERT_FALSE(inf_pt.nearly_equals(origin));

    ASSERT_TRUE(origin.nearly_equals(Point2D{1e-6, -1e-6}, 1e-6));
    const double past = std::nextafter(1e-6, 2.0);
    ASSERT_FALSE(origin.nearly_equals(Point2D{past, 0.0}, 1e-6));
    return true;
}

// ACT-GEOMETRY-015. 2^512 collapses; the last finite binade must not.
TEST_CASE(Point_NormalizedNonFiniteLengthIsNaN) {
    volatile double overflow = 0x1p+512;
    volatile double neg_overflow = -0x1p+512;
    volatile double finite_huge = 0x1.fffffffffffffp+511;
    const Point2D axis{overflow, 0.0};
    const Point2D axis_u = axis.normalized();
    ASSERT_TRUE(std::isnan(axis_u.x) && std::isnan(axis_u.y));
    const Point2D neg_axis{neg_overflow, 0.0};
    const Point2D neg_u = neg_axis.normalized();
    ASSERT_TRUE(std::isnan(neg_u.x) && std::isnan(neg_u.y));
    const Point2D both{overflow, neg_overflow};
    const Point2D both_u = both.normalized();
    ASSERT_TRUE(std::isnan(both_u.x) && std::isnan(both_u.y));

    volatile double pos_inf = std::numeric_limits<double>::infinity();
    const Point2D inf_axis{pos_inf, 0.0};
    const Point2D inf_u = inf_axis.normalized();
    ASSERT_TRUE(std::isnan(inf_u.x) && std::isnan(inf_u.y));

    const Point2D still{finite_huge, 0.0};
    const Point2D still_u = still.normalized();
    ASSERT_TRUE(std::isfinite(still_u.x) && std::isfinite(still_u.y));
    ASSERT_TRUE(still_u.x > 0.5);
    ASSERT_TRUE(std::fpclassify(still_u.y) == FP_ZERO);

    const Point2D env{MAX_COORDINATE, -MAX_COORDINATE};
    const Point2D env_u = env.normalized();
    ASSERT_TRUE(std::isfinite(env_u.x) && std::isfinite(env_u.y));
    ASSERT_NEAR(env_u.length(), 1.0, 1e-9);
    return true;
}
```

`same_point_bits` compares `std::bit_cast` to `std::uint64_t`. `positive_zero_point` compares `fpclassify` to `FP_ZERO` (an int) and reads `signbit`. Neither helper compares doubles with `==`.

---

## 10. ACT-GEOMETRY-018 test append

Append once, after the closing brace of `Query_Finite_Unchanged`.

```cpp
// ACT-GEOMETRY-018. Public-field NaN is the state expand(Bounds) must not copy.
TEST_CASE(Bounds_ExpandNaNBoxIntersectsNothing) {
    const Bounds2D unit({0.0, 0.0}, {1.0, 1.0});
    const Bounds2D far({1e8, 1e8}, {1e8, 1e8});

    Bounds2D poison;
    poison.empty = false;
    poison.min_pt = {NaN, NaN};
    poison.max_pt = {NaN, NaN};
    ASSERT_FALSE(poison.intersects(unit));
    ASSERT_FALSE(unit.intersects(poison));
    ASSERT_FALSE(poison.intersects(far));
    ASSERT_FALSE(far.intersects(poison));
    ASSERT_FALSE(poison.contains(poison));

    Bounds2D acc;
    acc.expand(poison);
    ASSERT_TRUE(acc.is_empty());

    Bounds2D kept({0.0, 0.0}, {2.0, 3.0});
    kept.expand(poison);
    ASSERT_FALSE(kept.is_empty());
    ASSERT_NEAR(kept.min_pt.x, 0.0, 0.0);
    ASSERT_NEAR(kept.min_pt.y, 0.0, 0.0);
    ASSERT_NEAR(kept.max_pt.x, 2.0, 0.0);
    ASSERT_NEAR(kept.max_pt.y, 3.0, 0.0);

    Bounds2D one_nan;
    one_nan.empty = false;
    one_nan.min_pt = {0.0, 0.0};
    one_nan.max_pt = {NaN, 1.0};
    ASSERT_FALSE(one_nan.intersects(unit));
    ASSERT_FALSE(one_nan.contains(one_nan));
    Bounds2D one_acc;
    one_acc.expand(one_nan);
    ASSERT_TRUE(one_acc.is_empty());

    Bounds2D wide;
    wide.empty = false;
    wide.min_pt = {-Inf, -Inf};
    wide.max_pt = {Inf, Inf};
    ASSERT_FALSE(wide.intersects(unit));
    ASSERT_FALSE(wide.contains(wide));

    Bounds2D box({0.0, 0.0}, {1.0, 1.0});
    box.expand(Bounds2D({2.0, -1.0}, {4.0, 3.0}));
    ASSERT_NEAR(box.min_pt.x, 0.0, 0.0);
    ASSERT_NEAR(box.min_pt.y, -1.0, 0.0);
    ASSERT_NEAR(box.max_pt.x, 4.0, 0.0);
    ASSERT_NEAR(box.max_pt.y, 3.0, 0.0);
    ASSERT_TRUE(box.intersects(unit));
    ASSERT_TRUE(box.contains(unit));
    return true;
}
```

---

## 11. Deferred

No `OPEN` backlog row targets this unit. Do not edit any of the following.

- `ACT-GEOMETRY-001` through `ACT-GEOMETRY-011` are `FIXED (3a57002)`.
- Verdict items 1, 3, 4, 6, 7, 9, 10, 11, 12, 14, 15, 16, and 17 are `CORRECT`. Item 3's `{+0,+0}` zero divisor stays (`geometry_primitives.cpp:125-127`). NaN and `+/-Inf` divisors are item 2, not item 3. Item 7's short-vector `{+0,+0}` is preserved.
- Verdict item 18 (`geometry.hpp:291-292`, `Point.cpp:1-3`, `Bounds.cpp:1-4`) has no ACT row. The file headers and the stale `operator==` comment stay. The `operator/` and `operator/=` comments change only as part of the section 3 replacement.
- `width`, `height`, `area`, and `center` on a public-field non-finite box stay IEEE (`geometry.hpp:373-380`). `intersects` and `contains` reject that box; the accessors do not.
- `Constraint.cpp` strict `<` versus `<=` on `MIN_LEN_SQ` remains the `LES-POLICY-012` residual. Those lines are not in this unit's edit set. `normalized()` results for in-envelope anchors are unchanged.
- `std::sqrt` at `geometry.hpp:325` and `Point.cpp:24` stays a libm determinism exception (`LES-MATH-009`).
- The 18 `operator/` call sites are classified in section 3. No caller file is edited. Finite and zero divisors stay bit-identical. NaN and `+/-Inf` divisors follow IEEE division.

---

## 12. Phase 4 closure

After the edits and a full `ctest` exit 0, every row `012` through `018` is closable as `FIXED`. Phase 4 does not write [backlog.md](backlog.md). No `OPEN` row remains for this unit.

| ID | Closes when |
|---|---|
| `ACT-GEOMETRY-012` | `operator/` and `operator/=` share `is_zero_divisor`. Zero divisors return `{+0,+0}`. NaN and `+/-Inf` use IEEE division. The section 9 divide case passes. |
| `ACT-GEOMETRY-013` | `nearly_equals` rejects a non-finite tolerance, and the section 9 predicate case passes. |
| `ACT-GEOMETRY-014` | `expand(Bounds)`, `contains`, and `intersects` use `corners_finite`, and the section 10 case passes. |
| `ACT-GEOMETRY-015` | Non-finite `length()` returns `{NaN,NaN}`, and the section 9 normalize case passes. |
| `ACT-GEOMETRY-016` | `Point_DivideZeroSentinelAndIeeeSiblings` passes. |
| `ACT-GEOMETRY-017` | `Point_NearlyEqualsRejectsNonFinite` passes. |
| `ACT-GEOMETRY-018` | `Bounds_ExpandNaNBoxIntersectsNothing` passes. |

---

## 13. Verification

Out-of-tree build against `/Users/ibrahim/NSCAD_WIKI/nscad`. Do not pass a `Unlimetless/nscad` path. Do not configure a build directory inside `nscad/`. Full `ctest` is required because `intersects` and `nearly_equals` sit on the spatial and entity paths. Use `grep -En`. Do not use `rg`.

Before the build, confirm the snippets landed:

```sh
grep -En 'fpclassify' nscad/include/nscad/geometry.hpp
grep -En 'is_zero_divisor' nscad/include/nscad/geometry.hpp
grep -En 'isfinite\(tolerance\)' nscad/src/geometry/Point.cpp
grep -En 'isfinite\(len\)' nscad/src/geometry/Point.cpp
grep -En 'corners_finite' nscad/src/geometry/Bounds.cpp
grep -En 'Point_DivideZeroSentinelAndIeeeSiblings|Point_NearlyEqualsRejectsNonFinite|Point_NormalizedNonFiniteLengthIsNaN' nscad/tests/geometry/geometry_primitives.cpp
grep -En 'Bounds_ExpandNaNBoxIntersectsNothing' nscad/tests/input_gate/bounds_non_finite.cpp
```

`fpclassify` in `geometry.hpp` must print no line. `is_zero_divisor` must print the definition and both call sites. `corners_finite` must print the helper and the `expand(Bounds)`, both `contains` overloads, and `intersects`.

```sh
mkdir -p /tmp/nscad-phase4-geometry-primitives
BUILD=$(mktemp -d /tmp/nscad-phase4-geometry-primitives/build.XXXXXX)
mkdir -p "$BUILD/tmp"
export TMPDIR="$BUILD/tmp"
cmake -S /Users/ibrahim/NSCAD_WIKI/nscad -B "$BUILD" -DCMAKE_BUILD_TYPE=Release -DNSCAD_BUILD_TESTS=ON
cmake --build "$BUILD"
ctest --test-dir "$BUILD" --output-on-failure
```

`TMPDIR` is required because several tests call `std::filesystem::temp_directory_path()`. Keeping it under `/tmp/nscad-phase4-geometry-primitives/` stops those files landing in the repo.

`ctest` includes `kernel_tests` (`nscad/CMakeLists.txt:772`) and `tolerance_literal_gate` (`:774`). The gate must pass: the `src/` edits add no `1e*` literal. Record the `kernel_tests` pass count from `$BUILD/Testing/Temporary/LastTest.log` with `grep -En`. Do not invent a historical total.

```sh
grep -En 'tests passed|ALL TESTS PASSED|Point_DivideZeroSentinel|Point_NearlyEquals|Point_Normalized|Bounds_ExpandNaN' "$BUILD/Testing/Temporary/LastTest.log"
```

After `ctest` exits 0, remove the build directory and confirm the tree is clean:

```sh
rm -rf "$BUILD"
test ! -d /Users/ibrahim/NSCAD_WIKI/nscad/build
```

Cleanup of `/tmp/nscad-phase4-geometry-primitives/` is Phase 4's job, after the log has been read. Do not `git commit` or `git push`.
