# Fix Plan - `mod-math` (Phase 3: ACT-MATH-001 .. ACT-MATH-009)

- **Target Repo:** Local twin `NSCAD_WIKI/nscad/` (`Unlimetless/nscad` untouched)
- **Audited Kernel Commit:** `9106f00` (`9106f00c3c442b7bd5a34196b9bbe345cf9b9aaf`, 2026-12-12; archive `audits/math/9106f00/`)
- **Planned Against:** `nscad/` HEAD `9106f00` (`git log -1 -- nscad`). Repo HEAD `32c1860`. `git diff --stat HEAD -- nscad` is empty. Working tree clean.
- **Source Archives:** [verdict.md](../audits/math/9106f00/verdict.md), [verify.md](../audits/math/9106f00/verify.md)
- **Backlog:** [backlog.md](backlog.md) rows `ACT-MATH-001` (`:46`), `ACT-MATH-002` (`:47`), `ACT-MATH-003` (`:48`), `ACT-MATH-004` (`:49`), `ACT-MATH-005` (`:50`), `ACT-MATH-006` (`:51`), `ACT-MATH-007` (`:52`), `ACT-MATH-008` (`:53`), `ACT-MATH-009` (`:54`). No `mod-math` row is deferred.
- **Module Card:** [mod-math.md](../wiki/sources/mod-math.md) (`source_commit: 9106f00`)
- **Index:** `python3 scripts/query_index.py` on `wiki/_generated/codebase_index.json` at `source_commit 9106f00`. Static AST is a lower bound. Out-of-line definitions often report `callers=[]` while the header declaration holds the callers.
- **Plan Status:** `COMPLETED (9b40265)` (applied to local twin `NSCAD_WIKI/nscad/` by `uygulayici`, verified via `ctest` 10/10 + `kernel_tests` 1732/1732 + `build_index.py` + `lint_wiki.py --strict`)

Approved scope is Option A for `ACT-MATH-001/002/003/006/007`: delete the `std::fmod` branch, reduce large finite angles with a source-bundled Payne-Hanek `pi/2` remainder (`<= 1 ULP` on the sine and cosine that callers consume), and point every `reduce_large_angle` + `sincos` call at that path. `ACT-MATH-004` revises one comment. `ACT-MATH-005` documents the existing radian-versus-degree split and does not retarget 90-degree rotations. `ACT-MATH-008` guards `partial_bulge`. `ACT-MATH-009` extends the trig sweep.

Round 2 (`plan-review.md`, `VERDICT: REVISE`) and owner Round 3 line-range fixes. Option A and `ACT-MATH-001` .. `ACT-MATH-009` stay. Five Round 2 edit-spec corrections, and no other production change: negative-x sine references flip the sign bit; `sincos_reduced` is defined in `namespace nscad::kernel::detail` after `TrigSinCos.cpp:160`; the `just_over` and `neg_big` declarations are deleted with the `std::fmod` asserts; `edit_trim.cpp` defines `bits_of` next to the new case; the section 2 table is 0 ULP from platform libm except `cos(1000)` and `cos(1e8)`. Round 3: delete `kCases` `1e7` through line 62-68; delete `RangeGuard` fmod body through line 131-138 while keeping `TEST_CASE` at line 130; replace edit-test fmod locks at lines 235-236 and 242-243 and keep line 241 `isfinite`. The `<= 1` ULP allowance is unchanged.

## Files Permitted to Edit in Phase 4

Production:

- `nscad/src/math/TrigPayneHanek.hpp` (new header)
- `nscad/src/math/TrigReduce.hpp` (move `eval_quadrant` here; comment at `:67`)
- `nscad/src/math/TrigSinCos.cpp` (define `sincos_reduced`; call `detail::eval_quadrant`)
- `nscad/src/internal/angle_reduce.hpp`
- `nscad/src/internal/partial_bulge.hpp` (new header)
- `nscad/include/nscad/math.hpp` (comment only)
- `nscad/include/nscad/transform2d.hpp` (comment only)
- `nscad/src/geometry/Transform2D.cpp`
- `nscad/src/geometry/Entity.cpp` (five call sites, plus a comment on the cardinal `sincos`)
- `nscad/src/block/BlockMath.cpp`
- `nscad/src/edit/Grip.cpp`
- `nscad/src/snap/SnapEngine.cpp`
- `nscad/src/text/MText.cpp`
- `nscad/src/edit/EditTrim.cpp`

Tests:

- `nscad/tests/test_math_migration_geometry.cpp`
- `nscad/tests/test_math_migration_annotation.cpp`
- `nscad/tests/test_math_migration_edit.cpp`
- `nscad/tests/test_math_trig.cpp`
- `nscad/tests/edit/edit_trim.cpp`

Phase 4 edits no other file. In particular it leaves unchanged: `nscad/src/geometry/Geometry.cpp` (`normalize_angle` keeps `std::fmod`), `nscad/src/math/TrigTan.cpp`, `nscad/src/dimension/Dimension.cpp`, `nscad/src/hatch/HatchEngine.cpp`, `nscad/src/selection/Selection.cpp`, `actions/`, `audits/`, `wiki/`, and `Unlimetless/nscad`. It does not create `nscad/build/`. A new header under `src/` is not added to `KERNEL_HEADERS` (`nscad/CMakeLists.txt:344-347` globs only `include/nscad/*.hpp`). No `CMakeLists.txt` edit.

Land the production edits, then the tests, then run section 12 once.

---

## 1. Scope

| ID | Kind | Target at `9106f00` | Included? | Edit |
|---|---|---|---|---|
| `ACT-MATH-001` | `DEFECT` | `angle_reduce.hpp:18-22` | Yes | Replace `std::fmod(a, TWO_PI)` with the Payne-Hanek fold. Callers that need sin/cos use `sincos_reduced`. |
| `ACT-MATH-002` | `DEFECT` | 20 `reduce_large_angle` + `sincos` expressions | Yes | Each expression becomes `detail::sincos_reduced(...)`. |
| `ACT-MATH-003` | `DESIGN_DECISION` | `math.hpp` `MAX_RAD` vs `angle_reduce.hpp` | Yes | Public `sin`/`cos`/`tan`/`sincos` stay NaN for `\|x\| > 2^20`. The internal path reduces. |
| `ACT-MATH-004` | `DESIGN_DECISION` | `TrigReduce.hpp:67` | Yes | Revise the `[-pi/4, pi/4]` comment. Do not change `reduce_pio2`. |
| `ACT-MATH-005` | `DESIGN_DECISION` | Radian `sincos` vs `sin_deg`/`cos_deg` | Yes | Document only. Do not route rotations through `sincos_deg`. |
| `ACT-MATH-006` | `DESIGN_DECISION` | `angle_reduce.hpp` `std::fmod` | Yes | The large branch no longer calls libm `fmod`. Same edit as `001`. |
| `ACT-MATH-007` | `TEST_GAP` | `test_math_migration_geometry.cpp:63-67`, `:130-178` | Yes | Replace fmod locks. Same class of lock in the annotation and edit migration tests is updated too. |
| `ACT-MATH-008` | `TEST_GAP` | `EditTrim.cpp:633` | Yes | `\|sweep\| > 2^22` returns quiet NaN before `tan`. Direct test of that helper. |
| `ACT-MATH-009` | `TEST_GAP` | `test_math_trig.cpp` sweep | Yes | Oracle table through `2^20`, plus a libm sweep of `[-2^20, 2^20]` at the existing 2 ULP allowance. |

No `mod-math` backlog row remains `OPEN` without an edit in this plan. There is no tenth `ACT-MATH` id.

Kernel units stay metres. `MAX_COORDINATE = 1e8` (`policy.hpp:17`). `GEOMETRIC_EPS = 1e-6` (`policy.hpp:26`). `ANGLE_ABS = 1e-14` (`policy.hpp:32`). `PI` and `TWO_PI` (`geometry.hpp:33-34`) stay the correctly rounded doubles. Public trig domain stays `\|x\| <= 1048576` (`2^20`, `math.hpp:8-10`, `TrigReduce.hpp:21`).

`tolerance_literal_gate` (`nscad/CMakeLists.txt:773`, `cmake/check_tolerance_literals.cmake:21-22`) flags exponent forms (`1e-6`, `1.0e7`), hex floats, and decimals with a zero right after the point. It strips `//` comments before matching. New production literals in this plan are integer powers of two written as `1048576.0` and `4194304.0`, plus the integer Payne-Hanek tables. No new `1e*` literal is added under `src/`.

`kernel_tests` compiles with `NSCAD_BASE_STRICT_WARNING_FLAGS` (`nscad/CMakeLists.txt:46-54`) plus `-ffp-contract=off` and `-Werror`. `-Wfloat-equal` flags `==` and `!=` on floating values, not `<` or `>`. The integer reducer uses `std::countl_zero` (`<bit>`, C++20, already used via `std::bit_cast` in `TrigReduce.hpp`).

---

## 2. Evidence base

- Item 2 is `DEFECT` (`verdict.md:70-99`, action row `verdict.md:470`). `reduce_large_angle` is the identity for `\|a\| <= 1048576` and `std::fmod(a, TWO_PI)` above that (`angle_reduce.hpp:18-22`, `verify.md:267` V64, `verify.md:270` V67). Composed with `sincos`, absolute sine error is `3.858e-11` just above `2^20`, `3.537e-10` at `1e7` (6371143 ulps), and `1.417e-9` at `1e8` (`verify.md:272` V69). At radius `1e8` the direction error is `3.90e-9` rad, `0.390` length units, about `3.90e5 * ANGLE_ABS` (`verify.md:273` V70).
- Twenty call expressions, nine functions, every one of the form `math::sincos(detail::reduce_large_angle(...), ...)` (`verify.md:268-269` V65-V66). `query_index.py --callers reduce_large_angle` lists those nine. `--callees` lists 0 ( `std::fmod` is not a kernel symbol).
- Public `sincos` writes quiet NaN when the absolute-value bits exceed `MAX_RAD_BITS` (`TrigSinCos.cpp:50-54`, `verify.md:253` V50). A single double remainder fed back into `sincos` cannot carry the Payne-Hanek tail, so the 20 sites must stop composing the two calls. `kernel_sin` already consumes a tail (`TrigReduce.hpp:97-108`).
- Item 3 keeps the public `2^20` gate as a design choice (`verdict.md:105-120`). Option A does not widen `math::sin` / `cos` / `tan` / `sincos`.
- Item 4: the comment at `TrigReduce.hpp:67` overclaims. `509497` of `1335089` reductions exceed `fl(pi/4)`. Worst `\|r_hi\|` is `891814` ulps above `fl(pi/4)`, about `9.90e-11` rad. `internal.md:136` said `891302` ulps; that count is contradicted and the radian figure stands (`verify.md:330-350` F1). Outputs on the scored set stay `<= 1 ULP` (`verdict.md:130-153`). This plan revises the comment and does not change the reducer.
- Item 7: no kernel geometry caller uses `sin_deg` / `cos_deg` / `sincos_deg` (`verify.md:259` V56; `query_index.py --callers sin_deg` is 0; `--callers sincos_deg` is the two wrappers). A 90-degree rotation is `sincos` of `fl(pi/2)` with cosine bits `0x3c91a62633145c07`, locked at `test_math_migration_geometry.cpp:49-53`. At radius `1e8` that residual displaces a point by about `6.1e-9`, below `GEOMETRIC_EPS` (`verify.md:287` V79). Option A documents this and does not switch the call to `sincos_deg`.
- Item 11: the `std::fmod` branch is platform libm (`verify.md:404-407`). One Apple clang and the macOS libm were measured. Option A removes that branch from `angle_reduce.hpp`. `Geometry::normalize_angle` (`Geometry.cpp:200-206`) and `sincos_deg` (`TrigSinCos.cpp:93`) still call `std::fmod`. Those are outside this plan.
- Item 12: `partial_bulge` calls `tan((f1-f0)*sweep*0.25)` with no range check (`EditTrim.cpp:633`, `verify.md:289` V81). `\|sweep\| > 2^22` makes a full-fraction argument exceed the `tan` gate. `bulge_arc` sets `sweep = 4*atan(bulge)` (`Geometry.cpp:349`), which stays inside about `2*pi`, so the guard is not reachable from a finite bulge. The test calls the helper directly.
- Tests that lock the wrong fmod composition, confirmed by reading them: `test_math_migration_geometry.cpp:63-67` and `:130-178` (`verify.md:302` V89); `test_math_migration_annotation.cpp:148-202`; `test_math_migration_edit.cpp:193-256`. The bit table in `test_math_trig.cpp:50-95` locks `math::sincos` inside `2^20`, including `2^20` at `:85-86`. `MathTrig_AccuracySweep200k` (`:143-160`) stops at `[-100, 100]` against libm and allows 2 ULP. V97 (`verify.md:320`) says that libm comparison is not an independent truth.
- Reference bits below were computed in this planning session by an integer Machin evaluation of pi (fixed point, several thousand bits) and a Payne-Hanek reduction of the exact double, then a Taylor sine/cosine rounded to the nearest double. On this platform they match `std::sin` / `std::cos` at 0 ULP on every listed sample except two cosines: `std::cos(1000)` is `0x3fe1ff026793f1bc` (1 ULP above the table) and `std::cos(1e8)` is `0xbfd741b388a8c02a` (1 ULP above `0xbfd741b388a8c029`). Every listed sine, and every other listed cosine including `cos(1e7)`, matches libm at 0 ULP. They reproduce the audit's `1e7` error: old locked sine `0x3fdaea414a28fc0b` is `6371143` ulps and `3.537e-10` away from `0x3fdaea414a8a3352` (`verify.md:272`). The constants are the hexadecimal expansions of `2/pi` and `pi`. They were not copied from a libm source.
- `cos(1000)` in the existing bit table is `0x3fe1ff026793f1bc` (`test_math_trig.cpp:78`), the same bits as platform `std::cos(1000)`. The rounded truth is `0x3fe1ff026793f1bb`, the known 1 ULP kernel case (`verify.md:255` V52). New oracle asserts allow `<= 1` ULP so that case still passes. They do not allow the `1e7` fmod result. Do not replace the table cosine of `1000` or of `1e8` with the libm bits. The `<= 1` ULP allowance in section 3 and in `009` stays, and it covers the reducer result `cos(1e7)` at 1 ULP against this table.

Truth bits used by the new tests (positive x). A negative argument keeps the cosine bits and flips the sine sign bit (`XOR` `0x8000000000000000`). Do not set that bit with `OR`. `sin(10000)` is already negative (`0xbfd38f2fa75d9289`) and `sin(1000000)` is already negative (`0xbfd6664b2568d867`); `OR` leaves both patterns unchanged and would require `sin(-x) == sin(x)`. The flipped references are `0x3fd38f2fa75d9289` and `0x3fd6664b2568d867`. The kernel already locks that flip for `1e6`: positive sine `0xbfd6664b2568d867`, negative sine `0x3fd6664b2568d867`, cosine unchanged (`test_math_trig.cpp:83-84`). The odd/even sweep locks the same rule for every sample inside `2^20` (`test_math_trig.cpp:132-133`, `bits_of(sin(-x)) == bits_of(-sin(x))`).

| x | sin bits | cos bits |
|---|---|---|
| `1000` | `0x3fea75cc150a206b` | `0x3fe1ff026793f1bb` |
| `10000` | `0xbfd38f2fa75d9289` | `0xbfee780e88ec4409` |
| `65536` (`2^16`) | `0x3fe62566735b8513` | `0xbfe719453109288b` |
| `500000` | `0x3fc6c32c3d5d59f3` | `0xbfef7d6d81d1c85d` |
| `524288` (`2^19`) | `0x3fc57481ec90fde3` | `0x3fef8c1986ca67fa` |
| `1000000` | `0xbfd6664b2568d867` | `0x3fedf9df9906d32c` |
| `1048576` (`2^20`) | `0x3fd526ccb2fc8656` | `0x3fee33ada92fe2ae` |
| `nextafter(2^20, +inf)` (`0x4130000000000001`) | `0x3fd526ccb338edb1` | `0x3fee33ada9254f48` |
| `1e7` | `0x3fdaea414a8a3352` | `0xbfed085be7a8f4a1` |
| `1e7 + 0.5` | `0xbfb0df07f3299480` | `0xbfefee30d67f71df` |
| `1e7 + 1` | `0xbfe128b4404d1668` | `0xbfeb02b20ff99943` |
| `1e8` | `0x3fedcffca623a20b` | `0xbfd741b388a8c029` |

`ulp_distance` is the function at `test_math_trig.cpp:18-33`. Copy that body into any test file that does not already have it. Do not compare large-angle results to `std::sin` as the pass criterion (V97). The libm sweep in `009` is an extra platform cross-check with the existing 2 ULP cap.

---

## 3. ACT-MATH-001 - `reduce_large_angle` fmod

### Q1. Impact map

`python3 scripts/query_index.py --impact reduce_large_angle` and `--callers` / `--callees`:

- Definition `nscad::kernel::detail::reduce_large_angle`, `nscad/src/internal/angle_reduce.hpp:18`, module `internal`. Signature `double (double) noexcept`. Indirect: self false, blast chain false. Callees: none.
- Direct callers (9): `from_block_insert` `Transform2D.cpp:12` `[geometry]`; `rotation` `Transform2D.cpp:30`; `rotation` `Transform2D.cpp:38`; `grip_points` `Grip.cpp:18` `[edit]`; `explode` `MText.cpp:104` `[text]`; `detail::transform_entity` `BlockMath.cpp:109` `[block]`; `snap` `SnapEngine.cpp:225` `[snap]`; `bounds` `Entity.cpp:23` `[geometry]`; `(anon)::point_on_circle` `SnapEngine.cpp:594` `[snap]`.
- Affected modules on the direct set: `block`, `database`, `edit`, `geometry`, `selection`, `snap`, `text` (the index also folds transitive callers into that module list).
- Transitive callers (33), same query: `copy_selection` and `transform_selection` `Selection.cpp:505` and `:619`; `grip_points` `Grip.cpp:147`; `select_window` / `select_crossing` `Selection.cpp:88` and `:106`; `snap_tangent` `SnapEngine.cpp:638`; `emit_resolved` `BlockMath.cpp:286`; `snap` `SnapEngine.cpp:549`; `query_point` / `query_window` / `query_crossing` / `ensure_spatial_index` `CadDatabase.cpp:419`, `:424`, `:429`, `:400`; `visit_insert` / `explode_insert` / `explode_insert_all` / `expand_insert_bounds` / `resolve_walk` / `expand_block_corners` under `BlockResolve.cpp`; `selection_grips` `Selection.cpp:799`; `bounds` `DatabaseBounds.cpp:45` and `Selection.cpp:142`; `local_bounds` `BlockApi.cpp:59`; `apply_record_transform` `Selection.cpp:443`.
- Direct test: `nscad/tests/test_math_migration_geometry.cpp`. Transitive tests: 56 (the tool listed the first 30 and reported 26 further). Those cover atomicity, geometry (block, bulge, entity bounds, grips, hatch, selection, snap), and input-gate bounds. For `\|a\| <= 2^20` the new path is bit-identical to today's `sincos`, so those tests stay valid except the fmod locks named in `007`.
- Headers included with the symbol: `angle_reduce.hpp` includes `nscad/geometry.hpp` (`:13`) for `PI` / `TWO_PI`. Call sites include `internal/angle_reduce.hpp` (`Transform2D.cpp:6`, `BlockMath.cpp:8`, `Grip.cpp` via its includes, `SnapEngine.cpp`, `Entity.cpp`, `MText.cpp`). Phase 4 keeps that include.
- `math::sincos` (`TrigSinCos.cpp:47`) stays the `\|x\| <= 2^20` implementation. Its other callers are not retargeted: `snap_polar` `SnapEngine.cpp:624`, `compute_hatch_fill` `HatchEngine.cpp:130` (calls at `:225` and `:301`), `Dimension::calculate_angular` `Dimension.cpp:342`, `:345`, `:361`, cardinal `sincos` at `Entity.cpp:92` and `:236`, `project_pick` `EditTrim.cpp:567`, `decompose_insert_trs` `Selection.cpp:428`, and the `sin` / `cos` wrappers `TrigSinCos.cpp:71` and `:78`.

### Q2. Breakage and contract risk

`\|a\| <= 2^20`, including `-0` and NaN, stays the identity (`angle_reduce.hpp:19-20`). `std::abs(NaN) > 1048576` is false, so NaN still returns NaN. `sincos_reduced` on that domain calls `math::sincos`, so frozen bits at 30, 45, 90, and -135 degrees (`test_math_migration_geometry.cpp:34-61`) and at `2^20` (`:140-145`) stay. The 90-degree cosine residual stays (see `005`).

Above `2^20` the returned double is a folded angle in `(-pi, pi]`, not `std::fmod`. `+Inf` and `-Inf` return the quiet NaN `0x7ff8000000000000` (today `fmod(Inf, TWO_PI)` is NaN and `sincos` quiets it, `verify.md:267` V64). The signature `double(double) noexcept` is unchanged. The function is an inline private header (`angle_reduce.hpp:9`), not an installed ABI symbol (`math.hpp` has no `reduce_large_angle`).

A single double cannot guarantee `<= 1 ULP` after a second `sincos`: the public kernel is already allowed 1 ULP on its own argument (`math.hpp:20`), and rounding the tail away adds another ulp when `\|sin\|` or `\|cos\|` is near 1. Production callers therefore use `sincos_reduced`, which keeps `(r_hi, r_lo)` and calls `kernel_sin` / `kernel_cos` (`TrigReduce.hpp:97-132`) and `eval_quadrant` (`TrigSinCos.cpp:19-43`).

Reduction contract of `sincos_reduced` for finite `\|a\| > 2^20`:

- Quadrant is `round(a / (pi/2)) mod 4`, with the sign applied as `sincos` does today (`TrigSinCos.cpp:57-65`).
- Remainder absolute error is below `2^-120` rad. The fraction keeps 160 bits. The `2/pi` table is 1280 bits. Truncation of that table contributes less than `2^-171` to `a*(2/pi)` for every finite exponent up to 1023 (`error < 2^(53-160-64)`).
- `max(\|sin\|, \|cos\|) >= sqrt(2)/2`, so the large component is within a small fraction of 1 ULP. The small component stays within 1 ULP while its magnitude is above about `2^-100`. Closer approaches to a multiple of `pi/2` still have absolute error below `2^-120` rad. At radius `1e8` that is many orders under `GEOMETRIC_EPS` and under the measured `0.390` defect (`verify.md:273`).
- The test allowance is `<= 1` ULP against the table in section 2. Do not widen it.

`reduce_large_angle`'s folded double uses `PI` and `TWO_PI` and is not the 1 ULP path. Its absolute error is a few ulps of an O(1) angle, still far under `ANGLE_ABS` (`1e-14`). No production caller uses that double after `002`. Tests may check finiteness and `\|fold\| <= PI + 1e-9`. They must not bit-lock the fold.

Scale `1e-6` m to `1e8` m: a 1 ULP sine error (`~1e-16`) times `1e8` m is about `1e-8` m, below `GEOMETRIC_EPS`. The old `1e8` radian case moves by `0.390` m (`verify.md:273`). No struct layout changes. Public `sincos` still rejects `\|x\| > 2^20` (`003`).

`Geometry::normalize_angle` still uses `std::fmod` (`Geometry.cpp:200-206`). `Grip.cpp:75-77` builds `mid_ang` from that span. For `1e7` and `1e7+1` the two values share a `TWO_PI` bin, so the span stays `1` and `mid_ang` stays `1e7+0.5`, which `sincos_reduced` then evaluates. Fixing `normalize_angle` is not in this plan.

### Q3. Existing tests

These tests lock the incorrect fmod composition and are edited in `007`:

- `test_math_migration_geometry.cpp:63-67` locks `rotation(1e7)` at sine `0x3fdaea414a28fc0b` and cosine `0xbfed085be7bf7ca3`.
- `:131-138` requires `rotation(1e7)` bit-identical to `rotation(fmod(1e7, TWO_PI))`.
- `:170` and `:173` require `reduce_large_angle` bit-identical to `std::fmod` just above `2^20` and at `-1e9`.
- `test_math_migration_annotation.cpp:177-178` and `:200-201` require exploded geometry of angle `1e7` bit-identical to the fmod twin.
- `test_math_migration_edit.cpp:218-221`, `:235-236`, and `:242-243` require grip and snap points of angles `1e7` and `1e7+1` bit-identical to the fmod twin (`:241` is `std::isfinite` only).

These stay, and their assertions are not edited:

- `test_math_migration_geometry.cpp:34-61` (30, 45, 90, -135 degree matrix bits) and `:78-87` (45 degree pivot). All of those angles are inside `2^20`.
- `:91-127` small-angle `Geometry::angle` and arc/ellipse bounds.
- `:140-145` `rotation(2^20)` versus `math::sin` / `math::cos`.
- `:147-158` NaN and Inf rotations produce NaN linear entries and zero translation.
- `:163-167` identity of `reduce_large_angle` at `0`, `-0`, and `2^20`.
- `:175-177` NaN and both infinities still return NaN.
- `test_math_trig.cpp` bit table, identity sweep, `[-100, 100]` libm sweep, NaN rules, and degree table. Public `sincos` is unchanged.
- No test under `nscad/tests/` asserts the `0.390` length error as a value that must keep passing. The locks above assert the fmod bits instead.

### Q4. New tests

Owned by `007` and `009`. `001` adds no separate test file. The detector that fails on today's tree is `MathMigrationGeometry_LargeAngleTruth` in `007`: `ulp_distance` of `rotation(1e7)` against the section 2 bits is `6371143` for sine (`verify.md:272`), which is not `<= 1`.

### Q5. Edit specification

Edit 1. New file `nscad/src/math/TrigPayneHanek.hpp`. Same fp-contract prologue as `TrigReduce.hpp:1-5`.

```cpp
#if defined(_MSC_VER) && !defined(__clang__)
#  pragma fp_contract(off)
#elif defined(__clang__)
#  pragma STDC FP_CONTRACT OFF
#endif

// NSCAD 2D CAD Kernel - Payne-Hanek pi/2 reduction for finite |x| > 2^20.
// Integer arithmetic only. No libm fmod, sin, or cos.
#ifndef NSCAD_SRC_MATH_TRIG_PAYNE_HANEK_HPP
#define NSCAD_SRC_MATH_TRIG_PAYNE_HANEK_HPP

#include <bit>
#include <cstdint>

namespace nscad::kernel::math::detail {

// Top 1280 fraction bits of 2/pi, most significant limb first.
// Limb 0 bit 63 has weight 2^-1. Value is round((2/pi) * 2^1280).
inline constexpr std::uint64_t kTwoOverPi[20] = {
    UINT64_C(0xa2f9836e4e441529), UINT64_C(0xfc2757d1f534ddc0),
    UINT64_C(0xdb6295993c439041), UINT64_C(0xfe5163abdebbc561),
    UINT64_C(0xb7246e3a424dd2e0), UINT64_C(0x06492eea09d1921c),
    UINT64_C(0xfe1deb1cb129a73e), UINT64_C(0xe88235f52ebb4484),
    UINT64_C(0xe99c7026b45f7e41), UINT64_C(0x3991d639835339f4),
    UINT64_C(0x9c845f8bbdf9283b), UINT64_C(0x1ff897ffde05980f),
    UINT64_C(0xef2f118b5a0a6d1f), UINT64_C(0x6d367ecf27cb09b7),
    UINT64_C(0x4f463f669e5fea2d), UINT64_C(0x7527bac7ebe5f17b),
    UINT64_C(0x3d0739f78a5292ea), UINT64_C(0x6bfb5fb11f8d5d08),
    UINT64_C(0x56033046fc7b6bab), UINT64_C(0xf0cfbc209af4361d),
};

// Little-endian limbs of round(pi * 2^256). Limb 4 is the integer 3.
inline constexpr std::uint64_t kPi256[5] = {
    UINT64_C(0x082efa98ec4e6c89), UINT64_C(0xa4093822299f31d0),
    UINT64_C(0x13198a2e03707344), UINT64_C(0x243f6a8885a308d3),
    UINT64_C(0x0000000000000003),
};

inline void mul_wide(std::uint64_t a, std::uint64_t b,
                     std::uint64_t& hi, std::uint64_t& lo) noexcept {
    const std::uint64_t a0 = a & UINT64_C(0xffffffff);
    const std::uint64_t a1 = a >> 32;
    const std::uint64_t b0 = b & UINT64_C(0xffffffff);
    const std::uint64_t b1 = b >> 32;
    const std::uint64_t p0 = a0 * b0;
    const std::uint64_t p1 = a0 * b1;
    const std::uint64_t p2 = a1 * b0;
    const std::uint64_t p3 = a1 * b1;
    const std::uint64_t mid = (p0 >> 32) + (p1 & UINT64_C(0xffffffff)) + (p2 & UINT64_C(0xffffffff));
    lo = (p0 & UINT64_C(0xffffffff)) | (mid << 32);
    hi = p3 + (p1 >> 32) + (p2 >> 32) + (mid >> 32);
}

inline void add_at(std::uint64_t* p, int place, std::uint64_t lo, std::uint64_t hi) noexcept {
    const std::uint64_t s0 = p[place] + lo;
    const std::uint64_t c0 = (s0 < p[place]) ? UINT64_C(1) : UINT64_C(0);
    p[place] = s0;
    const std::uint64_t s1 = p[place + 1] + hi;
    const std::uint64_t c1 = (s1 < p[place + 1]) ? UINT64_C(1) : UINT64_C(0);
    const std::uint64_t s2 = s1 + c0;
    const std::uint64_t c2 = (s2 < s1) ? UINT64_C(1) : UINT64_C(0);
    p[place + 1] = s2;
    std::uint64_t carry = c1 + c2;
    for (int i = place + 2; carry != UINT64_C(0); ++i) {
        const std::uint64_t s = p[i] + carry;
        carry = (s < p[i]) ? UINT64_C(1) : UINT64_C(0);
        p[i] = s;
    }
}

inline std::uint64_t load_bits(const std::uint64_t* p, int nlimbs, int start, int count) noexcept {
    if (start < 0 || count <= 0 || count > 63) {
        return 0;
    }
    const int limb = start >> 6;
    if (limb >= nlimbs) {
        return 0;
    }
    const int off = start & 63;
    std::uint64_t w = p[limb] >> off;
    if (off != 0 && limb + 1 < nlimbs) {
        w |= p[limb + 1] << (64 - off);
    }
    if (count == 63) {
        return w & ((UINT64_C(1) << 63) - UINT64_C(1));
    }
    return w & ((UINT64_C(1) << count) - UINT64_C(1));
}

inline double pack_normal(std::uint64_t mant53, int exp_unb, bool neg) noexcept {
    if (mant53 == 0 || exp_unb > 1023 || exp_unb < -1022) {
        return 0.0;
    }
    const std::uint64_t frac = mant53 & ((UINT64_C(1) << 52) - UINT64_C(1));
    std::uint64_t bits = (static_cast<std::uint64_t>(exp_unb + 1023) << 52) | frac;
    if (neg) {
        bits |= UINT64_C(0x8000000000000000);
    }
    return std::bit_cast<double>(bits);
}

// Split value = integer / 2^scale into a high double and a same-sign tail.
inline void split_scaled(const std::uint64_t* limbs, int nlimbs, int scale,
                         bool neg, double& r_hi, double& r_lo) noexcept {
    int top = nlimbs - 1;
    while (top > 0 && limbs[top] == 0) {
        --top;
    }
    if (limbs[top] == 0) {
        r_hi = 0.0;
        r_lo = 0.0;
        return;
    }
    const int msb = top * 64 + (63 - std::countl_zero(limbs[top]));
    std::uint64_t hi_mant = 0;
    if (msb >= 52) {
        hi_mant = load_bits(limbs, nlimbs, msb - 52, 53);
    } else {
        hi_mant = load_bits(limbs, nlimbs, 0, msb + 1) << (52 - msb);
    }
    r_hi = pack_normal(hi_mant, msb - scale, neg);
    r_lo = 0.0;
    if (msb >= 105) {
        const std::uint64_t lo_mant = load_bits(limbs, nlimbs, msb - 105, 53);
        const int lo_msb_bit = msb - 105 + 52;
        r_lo = pack_normal(lo_mant, lo_msb_bit - scale, neg);
    }
}

// ax > 0, finite, and ax > 2^20 (normal, implicit bit set).
// Returns the quadrant in {0,1,2,3}. Writes a two-term remainder.
inline int reduce_pio2_large(double ax, double& r_hi, double& r_lo) noexcept {
    const std::uint64_t bits = std::bit_cast<std::uint64_t>(ax);
    const int exp = static_cast<int>((bits >> 52) & UINT64_C(0x7ff)) - 1023;
    const std::uint64_t mant =
        (bits & UINT64_C(0x000fffffffffffff)) | UINT64_C(0x0010000000000000);

    std::uint64_t prod[22] = {};
    for (int i = 0; i < 20; ++i) {
        std::uint64_t hi = 0;
        std::uint64_t lo = 0;
        mul_wide(mant, kTwoOverPi[i], hi, lo);
        add_at(prod, 19 - i, lo, hi);
    }

    // shift = 1280 - 160 - (exp - 52) = 1172 - exp.
    // Window bit 0 is the round bit of (ax * 2/pi * 2^160).
    const int start = (1172 - exp) - 1;
    const int limb = start >> 6;
    const int off = start & 63;
    std::uint64_t w0 = prod[limb] >> static_cast<unsigned>(off);
    std::uint64_t w1 = 0;
    std::uint64_t w2 = 0;
    std::uint64_t w3 = 0;
    if (off != 0) {
        w0 |= prod[limb + 1] << (64 - off);
        w1 = prod[limb + 1] >> static_cast<unsigned>(off);
        w1 |= prod[limb + 2] << (64 - off);
        w2 = prod[limb + 2] >> static_cast<unsigned>(off);
        w2 |= prod[limb + 3] << (64 - off);
        w3 = prod[limb + 3] >> static_cast<unsigned>(off);
    } else {
        w1 = prod[limb + 1];
        w2 = prod[limb + 2];
        w3 = prod[limb + 3];
    }
    const std::uint64_t round_bit = w0 & UINT64_C(1);
    std::uint64_t s0 = (w0 >> 1) | (w1 << 63);
    std::uint64_t s1 = (w1 >> 1) | (w2 << 63);
    std::uint64_t s2 = (w2 >> 1) | (w3 << 63);
    std::uint64_t s3 = w3 >> 1;
    if (round_bit != 0) {
        const std::uint64_t z0 = s0 + UINT64_C(1);
        const std::uint64_t c0 = (z0 == 0) ? UINT64_C(1) : UINT64_C(0);
        s0 = z0;
        const std::uint64_t z1 = s1 + c0;
        const std::uint64_t c1 = (c0 != 0 && z1 == 0) ? UINT64_C(1) : UINT64_C(0);
        s1 = z1;
        const std::uint64_t z2 = s2 + c1;
        const std::uint64_t c2 = (c1 != 0 && z2 == 0) ? UINT64_C(1) : UINT64_C(0);
        s2 = z2;
        s3 += c2;
    }

    // Bit 159 of the 160-bit fraction is the 0.5 place. It is s2 bit 31.
    const bool ge_half = (s2 & UINT64_C(0x80000000)) != 0;
    const std::uint64_t int_lo = (s2 >> 32) | (s3 << 32);
    unsigned q = static_cast<unsigned>(int_lo & UINT64_C(3));
    if (ge_half) {
        q = (q + 1u) & 3u;
    }

    std::uint64_t m0 = s0;
    std::uint64_t m1 = s1;
    std::uint64_t m2 = s2 & UINT64_C(0xffffffff);
    bool neg_r = false;
    if (ge_half) {
        m0 = ~s0;
        m1 = ~s1;
        m2 = (~s2) & UINT64_C(0xffffffff);
        const std::uint64_t z0 = m0 + UINT64_C(1);
        const std::uint64_t c0 = (z0 == 0) ? UINT64_C(1) : UINT64_C(0);
        m0 = z0;
        const std::uint64_t z1 = m1 + c0;
        const std::uint64_t c1 = (c0 != 0 && z1 == 0) ? UINT64_C(1) : UINT64_C(0);
        m1 = z1;
        m2 = (m2 + c1) & UINT64_C(0xffffffff);
        neg_r = true;
    }

    std::uint64_t acc[9] = {};
    const std::uint64_t mag[3] = {m0, m1, m2};
    for (int i = 0; i < 3; ++i) {
        if (mag[i] == 0) {
            continue;
        }
        for (int j = 0; j < 5; ++j) {
            std::uint64_t hi = 0;
            std::uint64_t lo = 0;
            mul_wide(mag[i], kPi256[j], hi, lo);
            add_at(acc, i + j, lo, hi);
        }
    }
    // r = mag * pi / 2^(160+1) = mag * kPi256 / 2^(256+160+1).
    split_scaled(acc, 9, 417, neg_r, r_hi, r_lo);
    return static_cast<int>(q);
}

} // namespace nscad::kernel::math::detail

#endif
```

`load_bits(..., 53)` asks for 53 bits. The helper above caps `count > 63` and uses a 63-bit mask branch only for `count == 63`. For 53, `(UINT64_C(1) << count) - 1` is the mask. 53 is in range. Do not pass `count == 64`.

`add_at` is only called with `place + 2` still inside the destination array (`prod[22]`, `acc[9]`). The highest `prod` place is `19`, so `place + 1` is `20` and a carry uses `21`. The highest `acc` place is `2+4 = 6`, plus the incoming high word, so index `7` is the last written slot and `8` holds a carry. Both arrays are sized for that.

Edit 2. `nscad/src/internal/angle_reduce.hpp`. Replace the whole file.

```cpp
#if defined(_MSC_VER) && !defined(__clang__)
#  pragma fp_contract(off)
#elif defined(__clang__)
#  pragma STDC FP_CONTRACT OFF
#endif

// NSCAD 2D CAD Kernel - INTERNAL large-angle reduction.
//
// math::sin, math::cos, math::sincos, and math::tan stay contracted to
// |x| <= 2^20 and still return quiet NaN past that bound.
// sincos_reduced evaluates stored angles. It calls math::sincos when
// |a| <= 2^20 (bit-identical, including -0 and NaN) and the Payne-Hanek
// reducer when |a| > 2^20. Neither branch calls libm fmod.
// reduce_large_angle is still the identity for |a| <= 2^20. Above that
// it returns one double in (-pi, pi]. That double is not the 1 ULP tail.
// Callers that need sin and cos use sincos_reduced.
//
// WARNING: PRIVATE HEADER. Not installed. Public API is in include/nscad/*.hpp.
#ifndef NSCAD_SRC_INTERNAL_ANGLE_REDUCE_HPP
#define NSCAD_SRC_INTERNAL_ANGLE_REDUCE_HPP

#include "nscad/geometry.hpp"
#include "math/TrigPayneHanek.hpp"

#include <bit>
#include <cmath>
#include <cstdint>

namespace nscad::kernel::detail {

void sincos_reduced(double a, double& out_sin, double& out_cos) noexcept;

[[nodiscard]] inline double reduce_large_angle(double a) noexcept {
    if (!(std::abs(a) > 1048576.0)) {
        return a;
    }
    if (!std::isfinite(a)) {
        return std::bit_cast<double>(UINT64_C(0x7ff8000000000000));
    }
    const std::uint64_t bits = std::bit_cast<std::uint64_t>(a);
    const double ax = std::bit_cast<double>(bits & UINT64_C(0x7fffffffffffffff));
    double r_hi = 0.0;
    double r_lo = 0.0;
    const int q = math::detail::reduce_pio2_large(ax, r_hi, r_lo);
    double folded = (static_cast<double>(q) * (PI * 0.5)) + (r_hi + r_lo);
    if (folded > PI) {
        folded -= TWO_PI;
    }
    if ((bits & UINT64_C(0x8000000000000000)) != 0) {
        folded = -folded;
    }
    return folded;
}

} // namespace nscad::kernel::detail

#endif
```

The identity test at `angle_reduce.hpp:19-20` is unchanged, including the `std::abs` condition that preserves `-0` and NaN.

Edit 3. Move `eval_quadrant` from the anonymous namespace in `TrigSinCos.cpp:17-45` into `namespace nscad::kernel::math::detail` at the end of `TrigReduce.hpp`, just before the closing namespace (before line 134). The function body is unchanged. It must be `inline`.

In `TrigSinCos.cpp`, delete the anonymous-namespace definition. Replace the call at line 65 and the call at line 143:

Current: `eval_quadrant(n, s, c, neg, out_sin, out_cos);` and `eval_quadrant(q, s, c, neg, out_sin, out_cos);`

Replacement: `detail::eval_quadrant(...)` with the same arguments.

Edit 4. After the closing brace of `namespace nscad::kernel::math` at `TrigSinCos.cpp:160`, at file scope, define `sincos_reduced` in `namespace nscad::kernel::detail`. That is the namespace of the declaration in Edit 2 (`nscad::kernel::detail::sincos_reduced`). Do not open a bare `namespace detail`. After line 160 the file is at global scope, so a bare `namespace detail` is `::detail` and `math` is undeclared. Before line 160 a bare `namespace detail` is `nscad::kernel::math::detail`, which is not the declared function. From inside `nscad::kernel::detail`, unqualified lookup of `math` finds `nscad::kernel::math` in the enclosing namespace `nscad::kernel` (`TrigSinCos.cpp:15`, `TrigReduce.hpp:15`). The `math::` and `math::detail::` names below then bind to `sincos`, `ABS_MASK`, `MAX_RAD_BITS`, `quiet_nan`, `SIGN_MASK`, `reduce_pio2_large`, `kernel_sin`, `kernel_cos`, and `eval_quadrant`.

```cpp
namespace nscad::kernel::detail {

void sincos_reduced(double a, double& out_sin, double& out_cos) noexcept {
    const std::uint64_t bits = std::bit_cast<std::uint64_t>(a);
    const std::uint64_t ux = bits & math::detail::ABS_MASK;
    if (!(ux > math::detail::MAX_RAD_BITS)) {
        math::sincos(a, out_sin, out_cos);
        return;
    }
    if ((ux >> 52) == UINT64_C(0x7ff)) {
        const double nan_val = math::detail::quiet_nan();
        out_sin = nan_val;
        out_cos = nan_val;
        return;
    }
    const bool neg = (bits & math::detail::SIGN_MASK) != 0;
    const double ax = std::bit_cast<double>(ux);
    double r_hi = 0.0;
    double r_lo = 0.0;
    const int q = math::detail::reduce_pio2_large(ax, r_hi, r_lo);
    const int iy = ((std::bit_cast<std::uint64_t>(r_lo) & math::detail::ABS_MASK) != 0) ? 1 : 0;
    const double s = math::detail::kernel_sin(r_hi, r_lo, iy);
    const double c = math::detail::kernel_cos(r_hi, r_lo);
    math::detail::eval_quadrant(static_cast<std::int64_t>(q), s, c, neg, out_sin, out_cos);
}

} // namespace nscad::kernel::detail
```

Include `math/TrigPayneHanek.hpp` next to the existing `math/TrigReduce.hpp` include (`TrigSinCos.cpp:9`). `ux > MAX_RAD_BITS` is false for every finite `\|a\| <= 2^20` and for `-0`, so those inputs hit `math::sincos` and stay bit-identical. NaN and Inf have exponent `0x7ff` and take the quiet-NaN branch. `std::fabs` is not used.

Worked check, not a production assert: `1e7` has unbiased exponent `23`, so `shift = 1172 - 23 = 1149`. `sincos_reduced(1e7)` must land within 1 ULP of sine `0x3fdaea414a8a3352` and cosine `0xbfed085be7a8f4a1`. If it does not, fix the reducer. Do not widen the test.

---

## 4. ACT-MATH-002 - twenty call sites

### Q1. Impact map

Same nine functions and the same transitive set as `001` Q1. The twenty expressions (`verify.md:269` V66), confirmed by reading the files:

| File | Lines | Argument |
|---|---|---|
| `nscad/src/geometry/Transform2D.cpp` | 15, 33, 41 | `ins.rotation_rad()`, `angle_rad`, `angle_rad` |
| `nscad/src/geometry/Entity.cpp` | 72, 78, 114, 210, 213 | `start_angle()`, `end_angle()`, `rotation_rad()`, `start_angle()`, `end_angle()` |
| `nscad/src/block/BlockMath.cpp` | 161, 164, 235, 238 | `sub.start_angle()`, `sub.end_angle()`, twice |
| `nscad/src/edit/Grip.cpp` | 68, 72, 80 | `e.start_angle()`, `e.end_angle()`, `mid_ang` |
| `nscad/src/snap/SnapEngine.cpp` | 338, 342, 355, 597 | `ent->start_angle()`, `ent->end_angle()`, `mid_ang`, `angle` |
| `nscad/src/text/MText.cpp` | 119 | `mtext.rotation_rad()` |

`Entity.cpp:92` and `:236` are cardinal `math::sincos(c, ...)` with `c` in `{0, pi/2, pi, 3*pi/2}`. They are not in the twenty. Leave the calls. A comment is added under `005`.

`query_index.py --impact sincos` lists 16 caller functions. After this edit the twenty sites no longer call `sincos` directly. `sincos_reduced` calls it only for `\|a\| <= 2^20`. The other `sincos` sites in `001` Q1 stay direct callers.

### Q2. Breakage and contract risk

For every input with `\|a\| <= 2^20`, `sincos_reduced` is bit-identical to today's `sincos(reduce_large_angle(a))`, because the reducer is the identity and `sincos_reduced` delegates. Matrices, bounds, grips, snaps, and text positions at ordinary angles do not change.

For `\|a\| > 2^20` the direction changes from "accurate sine of the wrong angle" (`verdict.md:92-93`) to a sine within 1 ULP of the stored double. At `1e7` the old sine is `6371143` ulps off (`verify.md:272`). At radius `1e8` the old point moves by `0.390` (`verify.md:273`). Callers that stored a cumulative angle and then rotated, bounded, or gripped it will see that correction. Callers that stored an angle already inside `2^20` will not.

`BlockMath.cpp:145-154` (uniform scale) still adds `atan2(m10, m00)` and runs `normalize_angle`. It does not use these four `sincos` sites. The non-uniform arc branch (`:161-164`) and the ellipse branch (`:235-238`) do. Their output angles change when `sub.start_angle()` or `sub.end_angle()` exceeds `2^20`.

`Grip.cpp:75-77` still forms `span` with `normalize_angle` (see `001` Q2). Endpoint directions follow `sincos_reduced`. The midpoint angle is `start + span/2` and then goes through `sincos_reduced`.

No signature of `Transform2D`, `bounds`, `grip_points`, `snap`, `explode`, or `transform_entity` changes.

### Q3. Existing tests

Same fmod locks as `001` Q3. They fail once the call sites change, which is why `007` edits them in the same phase. Small-angle frozen bits listed in `001` Q3 stay. No other test under `nscad/tests/` compares a `1e7` or `1e8` radian direction to `std::fmod`.

### Q4. New tests

The call-site detectors live in `007`:

- `rotation(1e7)` and `rotation(1e8)` matrix entries versus the section 2 bits (`Transform2D.cpp`).
- Grip start, mid, and end of an arc at `1e7` / `1e7+1` versus `center + radius * (ref_cos, ref_sin)` (`Grip.cpp`).
- Snap endpoint of that arc versus the same start point (`SnapEngine.cpp`).
- `MText::explode` first baseline versus the same sine (`MText.cpp`).
- Exploded non-uniform arc: start-angle bits of `1e7` differ from the fmod twin (`BlockMath.cpp:161`). End angle `1.0` stays bit-identical between the twins, because `1.0` never enters the large branch.

`Entity.cpp` bounds at large angles are covered by the same sine bits through `rotation` and by the grip point formula, which uses the same `sincos_reduced` call shape. A separate bounds bit-lock is not added: at radius 10 the position tolerance in `007` is already tighter than the old `3.5e-9` m error and looser than one ulp of a coordinate near `100`.

### Q5. Edit specification

Each of the twenty lines replaces the call wrapper and keeps the argument expression and the output variables.

Pattern:

```cpp
math::sincos(detail::reduce_large_angle(EXPR), S, C);
```

Replacement:

```cpp
detail::sincos_reduced(EXPR, S, C);
```

Exact lines:

- `Transform2D.cpp:15`: `EXPR` is `ins.rotation_rad()`, outputs `s`, `c`.
- `Transform2D.cpp:33` and `:41`: `EXPR` is `angle_rad`, outputs `s`, `c`.
- `Entity.cpp:72`: `start_angle()`, `sin_s`, `cos_s`.
- `Entity.cpp:78`: `end_angle()`, `sin_e`, `cos_e`.
- `Entity.cpp:114`: `rotation_rad()`, `sin_r`, `cos_r`.
- `Entity.cpp:210`: `start_angle()`, `sin_s`, `cos_s`.
- `Entity.cpp:213`: `end_angle()`, `sin_e`, `cos_e`.
- `BlockMath.cpp:161`: `sub.start_angle()`, `ss`, `cs`.
- `BlockMath.cpp:164`: `sub.end_angle()`, `se`, `ce`.
- `BlockMath.cpp:235`: `sub.start_angle()`, `ss`, `cs`.
- `BlockMath.cpp:238`: `sub.end_angle()`, `se`, `ce`.
- `Grip.cpp:68`: `e.start_angle()`, `s_sin`, `s_cos`.
- `Grip.cpp:72`: `e.end_angle()`, `e_sin`, `e_cos`.
- `Grip.cpp:80`: `mid_ang`, `m_sin`, `m_cos`.
- `SnapEngine.cpp:338`: `ent->start_angle()`, `s_sin`, `s_cos`.
- `SnapEngine.cpp:342`: `ent->end_angle()`, `e_sin`, `e_cos`.
- `SnapEngine.cpp:355`: `mid_ang`, `m_sin`, `m_cos`.
- `SnapEngine.cpp:597`: `angle`, `s`, `c`.
- `MText.cpp:119`: `mtext.rotation_rad()`, `s`, `c`.

Do not edit `SnapEngine.cpp:624`, `Entity.cpp:92`, `Entity.cpp:236`, `EditTrim.cpp:567`, `HatchEngine.cpp:225`, `HatchEngine.cpp:301`, `Dimension.cpp:342`, `Dimension.cpp:345`, `Dimension.cpp:361`, or `Selection.cpp:428`.

---

## 5. ACT-MATH-003 - public domain versus internal reduction

### Q1. Impact map

Public symbols, from `math.hpp` and `query_index.py --callers sincos` / the module card:

- `math::sincos`, `sin`, `cos`, `tan` stay gated at `MAX_RAD_BITS` (`TrigSinCos.cpp:50`, `TrigTan.cpp` uses the same gate, `verify.md:265` V62). Their callers are the set in `001` Q1 plus every geometry user of `sin`/`cos`/`tan` listed by `--tests math` (5 direct tests, 111 transitive). This plan does not change those functions' bodies except the `eval_quadrant` qualification in `001` Edit 3.
- `reduce_large_angle` and `sincos_reduced` are the internal side (`angle_reduce.hpp`). Impact is `001` Q1.
- `mod-math` is a leaf (`mod-math.md` "Bagimli Oldugu Moduller: yok"). Consumers are `block`, `boolean`, `dimension`, `edit`, `geometry`, `hatch`, `internal`, `selection`, `snap`, `text`.

### Q2. Breakage and contract risk

Decision, Option A: do not make `math::sin(1e7)` return a sine. It stays quiet NaN (`math.hpp:10-11`, `verdict.md:105-120`). Stored kernel angles that today survive only because `reduce_large_angle` called `fmod` now survive because `sincos_reduced` reduces them. A caller that bypasses `sincos_reduced` and calls `math::sincos` on a value above `2^20` still gets NaN. That includes the unchanged sites in `002` Q5, whose arguments are already inside the contract (`verify.md:278-288` V71-V80).

`\|x\| == 2^20` stays accepted on both paths (`verify.md:253` V50, `angle_reduce.hpp` identity). The next double takes Payne-Hanek in `sincos_reduced` and NaN in `math::sincos`.

No ABI change to `include/nscad/math.hpp` function signatures. Comments added in `005` do not change linkage, `noexcept`, or inlining (`verify.md:314` V96: the public functions are not inline and not `noexcept`).

### Q3. Existing tests

`test_math_trig.cpp:163-178` `MathTrig_NanAndRangeRules` requires NaN from `sin`/`cos`/`sincos` for `nextafter(2^20)`, both infinities, and NaN. That test must keep passing. It is not edited. `test_math_inverse.cpp` range checks on `tan` stay. No test requires `math::sin(1e7)` to be finite. The migration tests require `rotation(1e7)` to be finite, which goes through the internal path, not through public `sin`.

### Q4. New tests

No new public-domain test. `007` asserts both facts together: `math::sin(nextafter(2^20))` is NaN, and `sincos_reduced` of that input is within 1 ULP of the section 2 row. That fails if Phase 4 widens the public gate or if it leaves the internal path on `fmod`.

### Q5. Edit specification

No separate production edit. The behavior is Edit 2 and Edit 4 of `001`: the public functions are not given a Payne-Hanek branch, and `sincos_reduced` is. Header comments that state the split are in `005`.

---

## 6. ACT-MATH-004 - `reduce_pio2` comment

### Q1. Impact map

`query_index.py --callers reduce_pio2`: definition `TrigReduce.hpp:68`, module `math`. Direct callers: `tan` `TrigTan.cpp:102`, `sincos` `TrigSinCos.cpp:47`. Callees: `two_sum` `TrigReduce.hpp:60`. This plan does not change the function, so the caller set is unaffected. Transitive impact of `sincos` and `tan` is unchanged.

### Q2. Breakage and contract risk

Comment only. The overshoot of about `9.90e-11` rad stays (`verify.md:344-349`). Scored `sin`/`cos` stay `<= 1 ULP` (`verdict.md:149-153`). No ABI, no numeric change, no test change. Tightening the remainder bound is not in Option A.

### Q3. Existing tests

No test reads the comment. `test_math_trig.cpp` bit table and sweeps lock the outputs. None of them lock a false `[-pi/4, pi/4]` claim. No test under `nscad/tests/` fails because of this comment edit.

### Q4. New tests

None. A test that counted overshoots would lock a measurement sample, not a contract. The verdict says the outputs are already correct (`verdict.md:152-153`).

### Q5. Edit specification

`nscad/src/math/TrigReduce.hpp:66-67`.

Current:

```cpp
// 3-stage Cody-Waite range reduction for non-negative x <= 2^20.
// Returns quadrant n >= 0 and two-term remainder (r_hi, r_lo) in [-pi/4, pi/4].
```

Replacement:

```cpp
// 3-stage Cody-Waite range reduction for non-negative x <= 2^20.
// Returns quadrant n >= 0 and a two-term remainder (r_hi, r_lo).
// The remainder is not strictly inside [-fl(pi/4), fl(pi/4)].
// On the measured sample, 509497 of 1335089 reductions have |r_hi|
// above fl(pi/4). The worst exceeds it by 891814 ulps, about 9.90e-11 rad.
// kernel_sin and kernel_cos still meet <= 1 ULP on that set.
```

The `9.90e-11` token is inside a `//` comment. `check_tolerance_literals.cmake:41` strips comments before matching. Do not move that number into executable code.

---

## 7. ACT-MATH-005 - radian rotations versus the degree API

### Q1. Impact map

`query_index.py --callers sin_deg` prints 0. `--callers cos_deg` is the same pattern (only the wrapper). `--callers sincos_deg`: `sin_deg` `TrigSinCos.cpp:146` and `cos_deg` `TrigSinCos.cpp:153`. No geometry, edit, snap, or text function calls the degree API (`verify.md:259` V56).

Kernel rotations are `Transform2D::rotation` (`transform2d.hpp:52-53`, `Transform2D.cpp:30-45`) and `from_block_insert` (`Transform2D.cpp:15`). Cardinal ellipse bounds call radian `sincos` at `Entity.cpp:83-92`. Impact of leaving those calls on the radian path is the existing frozen bits, not a new caller set.

### Q2. Breakage and contract risk

Documentation only. `rotation(deg_to_rad(90))` keeps cosine bits `0x3c91a62633145c07` and sine bits `0x3ff0000000000000` (`test_math_migration_geometry.cpp:49-53`). Routing that call through `sincos_deg(90)` would make the cosine exact `0` and would fail that test. Option A does not do that. At radius `1e8` the residual moves a point by about `6.1e-9` m, below `GEOMETRIC_EPS` and below one ulp of a coordinate at `1e8` (`verify.md:287` V79).

`sin_deg(90)` and `cos_deg(90)` stay exact (`test_math_trig.cpp:199`, `:229`). Degree `fmod` at `TrigSinCos.cpp:93` stays.

### Q3. Existing tests

`test_math_migration_geometry.cpp:49-53` locks the residual on purpose. It must keep passing. `test_math_trig.cpp:193-232` locks exact degree cardinals. Neither test locks a false claim that kernel rotations are exact at 90 degrees. No test needs to change for `005`.

### Q4. New tests

None. Adding a test that `rotation(pi/2)` is exact `0`/`1` would contradict the decision. The existing two tests already separate the paths.

### Q5. Edit specification

Edit 1. `nscad/include/nscad/math.hpp`, insert after the `sincos` comment block (after line 23) and before `sin_deg`:

```cpp
// Kernel rotations and cardinal bounds call this radian entry (or
// detail::sincos_reduced, which delegates here for |x| <= 2^20).
// They do not call sincos_deg. A right angle is sincos(fl(pi/2)), whose
// cosine is the residual 0x3c91a62633145c07, not exact 0.
// sin_deg(90) and cos_deg(90) are exact 1 and 0.
```

Edit 2. `nscad/include/nscad/transform2d.hpp`, insert immediately above line 52:

```cpp
    // angle_rad is radians. The implementation calls detail::sincos_reduced,
    // which uses math::sincos inside 2^20. A 90-degree turn is not routed
    // through sin_deg/cos_deg, so cos(pi/2) keeps the radian residual above.
    // The degree API is the exact-cardinal path.
```

Edit 3. `nscad/src/geometry/Entity.cpp`, insert above the cardinal loop at line 82 (the comment that already says "Cardinal directions swept by the arc"):

```cpp
            // Cardinals use radian sincos of 0, pi/2, pi, and 3*pi/2.
            // cos(fl(pi/2)) is the residual 0x3c91a62633145c07, not exact 0.
```

Do not change the `math::sincos(c, ...)` call at line 92 or line 236.

---

## 8. ACT-MATH-006 - libm `fmod` on the large branch

### Q1. Impact map

Same symbol as `001`. The libm dependency is the `std::fmod` callee, which the AST does not list (`--callees` is empty, `verify.md:268` V65). `normalize_angle` is a different function: definition `Geometry.cpp:200` has 3 AST callers (`bulge_to_arc`, `is_angle_on_arc`, `bulge_arc`); the declaration `geometry.hpp:450` has 15 callers including `grip_points`, `transform_entity`, `bounds`, `compute_hatch_fill`, `trim_entity`, and `angle_on_ccw_arc`. This plan does not edit `normalize_angle`.

`sincos_deg`'s `std::fmod(deg, 360.0)` (`TrigSinCos.cpp:93`) has no geometry callers (`005` Q1).

### Q2. Breakage and contract risk

After Edit 2 of `001`, `angle_reduce.hpp` contains no `std::fmod`. The large branch is integer Payne-Hanek plus the double fold. Bit results of `sincos_reduced` do not depend on the host libm. `math::sincos` for `\|a\| <= 2^20` was already libm-free (`verify.md:270` V67).

What remains platform-libm, on purpose:

- `Geometry::normalize_angle` (`Geometry.cpp:201`).
- `sincos_deg` (`TrigSinCos.cpp:93`).
- The `009` libm sweep, which is a test oracle allowance, not a production path.

`verify.md:404-407` recorded that cross-platform `fmod` bits were not measured. This plan's production large-angle path no longer needs that measurement. Do not claim the whole kernel is bit-identical across libm implementations while `normalize_angle` and `sincos_deg` still call `fmod`.

### Q3. Existing tests

The fmod-equality asserts in `001` Q3 are the tests that lock the libm branch. They are removed in `007`. No test requires `reduce_large_angle(1e7) == std::fmod(1e7, TWO_PI)` after that edit. Tests of `normalize_angle` and degree helpers are unchanged and still exercise the remaining `fmod` calls.

### Q4. New tests

`007` does not compare the new result to `std::fmod`. A future libm change must not flip `MathMigrationGeometry_LargeAngleTruth`. The integer tables are `constexpr` in the header, so the bits are part of the source.

### Q5. Edit specification

No extra production edit beyond `001` Edit 1 and Edit 2. Phase 4 confirmation, from the build directory, with POSIX `grep`:

```text
grep -En 'fmod' /Users/ibrahim/NSCAD_WIKI/nscad/src/internal/angle_reduce.hpp /Users/ibrahim/NSCAD_WIKI/nscad/src/math/TrigPayneHanek.hpp
```

That command prints nothing. `grep -En 'fmod' nscad/src/geometry/Geometry.cpp nscad/src/math/TrigSinCos.cpp` still prints `Geometry.cpp:201` and `TrigSinCos.cpp:93`.

---

## 9. ACT-MATH-007 - tests that lock fmod

### Q1. Impact map

Direct AST test of `reduce_large_angle`: `test_math_migration_geometry.cpp` (`--impact` direct tests). The annotation and edit files are not AST-attributed as direct callers of the inline function; they call `explode_insert`, `MText::explode`, `grip_points`, and `snap`, which are in the transitive set of `001` Q1. `query_index.py --tests math` lists all three migration files among the transitive math tests.

### Q2. Breakage and contract risk

Replacing a bit-lock changes what the suite accepts. The new asserts accept any result within 1 ULP of the section 2 truth, which is the `math.hpp` contract, and reject the current fmod bits (millions of ulps). They do not require bit-identity with platform `sin`. Position checks use absolute tolerances that sit between the new error (about `1e-15` m at radius 10) and the old error (about `3.5e-9` m at radius 10, from `3.537e-10` rad times 10, `verify.md:272`).

`ASSERT_NEAR` uses `>` (`test_framework.h:108-116`), so a `0.0` epsilon is not a `-Wfloat-equal` hit. This plan does not use a `0.0` epsilon on large-angle positions, because one ulp of the kernel would fail it. Structural identities (`m11 == m00`, translation zeros) stay bit-exact because the matrix constructor writes them that way (`Transform2D.cpp:34-35`).

### Q3. Existing tests

Locks to remove, all confirmed by reading:

- `test_math_migration_geometry.cpp:63-67` the `1.0e7` row of `MathMigrationGeometry_RotationFrozenBits`.
- `:131-138` bit-identity of `rotation(1e7)` with `rotation(fmod(1e7, TWO_PI))`.
- `:170` and `:173` `reduce_large_angle` versus `std::fmod`.
- `test_math_migration_annotation.cpp:177-178` start and the start half of the end comparison for the `1e7` arc. Keep the end-angle comparison: both twins use end angle `1.0` (`:163`), which stays on `math::sincos`.
- `:200-201` MText insert bit-identity with the fmod twin.
- `test_math_migration_edit.cpp:218-221` grip index 1 and 3 versus the fmod twin.
- `:235-236` and `:242-243` snap point bit-identity. Keep `:241` `std::isfinite` checks.
- `:255` compares only the `snapped` flag of `snap_tangent`, not coordinates. Keep it. A `3.5e-10` rad move at radius 10 does not cross a 25-unit snap window.

No other file under `nscad/tests/` mentions `reduce_large_angle` or locks `rotation(1e7)` bits. `grep` of `1.0e7` in tests hits coordinate origins (`1e7` metres), not this angle, except the three migration files and comments in `coordinate_envelope.cpp` / `test_error_contract.cpp`. Those coordinate tests do not call `reduce_large_angle`.

### Q4. New tests

File `nscad/tests/test_math_migration_geometry.cpp`. Add `ulp_distance` by copying `test_math_trig.cpp:18-33`. Include `<cstdint>` (already included).

`TEST_CASE(MathMigrationGeometry_LargeAngleTruth)` after `MathMigrationGeometry_ReduceLargeAngle`:

1. `rotation(1e7)`: `ulp_distance(m00, cos_1e7) <= 1`, `ulp_distance(m10, sin_1e7) <= 1`, `m11` bits equal `m00`, `m01` bits equal the negation of `m10`, `m02` and `m12` are `+0`. Repeat for `-1e7`: sine bits are the `1e7` sine row XOR `0x8000000000000000` (`0xbfdaea414a8a3352`; that row is positive, so `OR` happens to match, and `OR` is still not the rule), cosine bits match the `1e7` cosine row. Repeat for `1e8` with its row, and for `-1e8` with the same XOR on the `1e8` sine row (`0x3fedcffca623a20b` becomes `0xbfedcffca623a20b`) and the same cosine bits. Then `dx = (m00 - cos_1e8) * 1e8`, `dy = (m10 - sin_1e8) * 1e8`, and `dx*dx + dy*dy < 1e-6`. The old defect is `0.390^2` (`verify.md:273`), so `1e-6` fails before the fix and passes a 1 ULP sine (`~1e-8` m, squared `~1e-16`). The `1e8` cosine reference stays `0xbfd741b388a8c029`, which is 1 ULP from platform `std::cos(1e8)`.
2. `sincos_reduced(nextafter(1048576.0, +infinity))` within 1 ULP of the `0x4130000000000001` row. `math::sin` of that same input is NaN (`003`). `reduce_large_angle` of that input is finite and `std::abs(folded) <= PI + 1e-9`.
3. Do not assert inequality with `std::fmod`. Do not bit-lock `reduce_large_angle` above `2^20`.

`TEST_CASE` names and the 1 ULP cap are the whole numeric contract of this case. The 30/45/90/-135 rows stay in `MathMigrationGeometry_RotationFrozenBits`.

File `nscad/tests/test_math_migration_edit.cpp`. In `MathMigrationEdit_RangeGuard`, replace the bit-identity of grips and endpoint snaps with:

- Start point `(100, 200) + 10 * (cos_1e7, sin_1e7)`, `ASSERT_NEAR` on x and y with tolerance `1e-12`.
- End point using the `1e7+1` row, same tolerance.
- Midpoint using the `1e7+0.5` row, same tolerance. `Grip.cpp:75-77` yields `mid_ang = 1e7 + 0.5` when the fmod span of these two inputs is `1` (same `TWO_PI` bin).
- Endpoint snap of the big arc versus that start point, tolerance `1e-9` (snap returns the computed endpoint; `1e-9` is still below the old `3.5e-9` miss and above 1 ULP times radius 10).
- Keep `std::isfinite` checks and the size `4` checks. Keep the tangent `snapped` flag comparison.

Old grip error at radius 10 is about `3.5e-9` m. Tolerance `1e-12` fails the fmod path and passes 1 ULP.

File `nscad/tests/test_math_migration_annotation.cpp`. Include `internal/angle_reduce.hpp` only if a direct `sincos_reduced` check is wanted; the position check does not need it.

- Keep `end_angle` bit-identity between the big and fmod-reduced explodes (`:178` end only).
- Replace start-angle bit-identity with `ASSERT_TRUE(bits differ)` plus `std::isfinite`. That fails on today's tree (the bits match) and fails if `BlockMath.cpp:161` is left on `fmod`. It does not by itself prove the angle is right; `MathMigrationGeometry_LargeAngleTruth` does.
- MText: width `0` leaves the two paragraphs `HELLO` and `WORLD` (`MText.cpp:70-80`). `n = 2`, middle valign, `first_down = 0` (`MText.cpp:111-112`). Line 0 width is `5 * 2 * 0.6 = 6`, center along `3`. Expected insert is `(100 + 3*cos_1e7, 200 + 3*sin_1e7)`. `ASSERT_NEAR` tolerance `1e-12`. Old error is about `3 * 3.5e-10 = 1.1e-9`. Keep the size comparison and the finite checks. Drop bit-identity with the fmod twin.

These tolerances do not lock `normalize_angle`, SVD, or text wrapping. They lock one direction at one angle.

### Q5. Edit specification

Edit 1. `test_math_migration_geometry.cpp:62-68`. Delete the entire `1.0e7` element of `kCases`, including the opening brace on line 62. Leave the four degree rows.

Edit 2. `test_math_migration_geometry.cpp:131-138`. Delete the `large` / `reduced` fmod pair and the bit-identity loop. Keep `TEST_CASE(MathMigrationGeometry_RangeGuard)` at line 130 and the closing brace at line 160. Keep `:140-159` (boundary, NaN, Inf) unchanged.

Edit 3. `test_math_migration_geometry.cpp:169-173`. Delete the two `std::fmod` assertions and the two declarations that exist only for them. `kernel_tests` builds with `-Wall -Werror` (`nscad/CMakeLists.txt:46-54`, applied at `:725-727`). Leaving `just_over` or `neg_big` unused is a compile error. Keep `:163-167` and `:175-177`.

Current (`:169-173`):

```cpp
    const double just_over = std::nextafter(bound, std::numeric_limits<double>::infinity());
    ASSERT_EQ(bits_of(nd::reduce_large_angle(just_over)), bits_of(std::fmod(just_over, TWO_PI)));

    const double neg_big = -1.0e9;
    ASSERT_EQ(bits_of(nd::reduce_large_angle(neg_big)), bits_of(std::fmod(neg_big, TWO_PI)));
```

Replacement: delete those four lines. The case goes from the `bound` identity assert at `:167` to the NaN asserts at `:175-177`. Edit 2 removes the other `std::fmod` call in this file (`:132`).

Edit 4. Append `MathMigrationGeometry_LargeAngleTruth` as specified in Q4. Use the bits in section 2. Copy `ulp_distance`.

Edit 5. `test_math_migration_annotation.cpp:177`. Replace start-angle `ASSERT_EQ` of the two explodes with `ASSERT_TRUE(bits_of(exp_big[0].start_angle()) != bits_of(exp_red[0].start_angle()))`. Leave the end-angle `ASSERT_EQ` at `:178`.

Edit 6. `test_math_migration_annotation.cpp:200-201`. Replace the insert bit-identity loop with `ASSERT_NEAR` of `mexp_big[0]` against `(100 + 3*cos, 200 + 3*sin)` at `1e-12`, using the `1e7` bits via `std::bit_cast`. Keep `ASSERT_EQ(mexp_big.size(), mexp_red.size())` and the finite checks.

Edit 7. `test_math_migration_edit.cpp:218-221`, `:235-236`, and `:242-243`. Replace fmod bit-identity with the three grip `ASSERT_NEAR`s and the endpoint-snap `ASSERT_NEAR` from Q4. Keep line 241 `std::isfinite` checks unchanged.

`-Wfloat-equal` does not apply to `bits_of(...) != bits_of(...)` (those are `uint64_t`).

---

## 10. ACT-MATH-008 - `partial_bulge` sweep guard

### Q1. Impact map

`python3 scripts/query_index.py --impact partial_bulge`:

- Definition `nscad::kernel::(anon)::partial_bulge`, `EditTrim.cpp:621`, module `edit`. Signature `double (const ChainEdge &, double, double) noexcept`. Callee: `math::tan`. Direct caller: `(anon)::piece_from` `EditTrim.cpp:636`. Transitive: `trim_chain` `EditTrim.cpp:671`, `trim_entity` `EditTrim.cpp:775`. Affected module: `edit`. Indirect false.
- Direct tests: none (the function is file-local). Transitive tests (10): `atomicity/edit_all_or_nothing.cpp`, `atomicity/edit_guards_stretch_grip.cpp`, `edit/edit_offset.cpp`, `edit/edit_trim.cpp`, `geometry/concave_ortho_placement_locks.cpp`, `geometry/trim_span.cpp`, `performance/allocation_failure_policy.cpp`, `test_math_migration_edit.cpp`, `tolerance/arc_trim_cut_distance.cpp`, `tolerance/trim_cut_distance.cpp`.
- `math::tan` callers (`--callers tan`): `fillet_lines` `EditFillet.cpp:97`, `(anon)::fillet_points` `EditFillet.cpp:63`, `partial_bulge`. The fillet sites pass `phi/2` after a clamp (`verify.md:285` V77) and are not edited.
- `build_chain` copies `BulgeArc::sweep` from `bulge_arc` (`EditTrim.cpp:378-380`, `Geometry.cpp:349`). That sweep is `4*atan(bulge)`, inside about `(-2*pi, 2*pi)` (`verify.md:284` V76).

### Q2. Breakage and contract risk

The guard is `std::abs(sweep) > 4194304.0` (`2^22` exactly). At equality, `(f1-f0) == 1` produces argument `2^20`, which `tan` accepts (`verify.md:265` V62). A larger sweep returns quiet NaN `0x7ff8000000000000` without calling `tan`. A smaller sweep, including every `bulge_arc` sweep, calls the same `math::tan` expression as today.

`piece_from` will store that NaN in a bulge slot if a sweep above `2^22` is ever presented (`EditTrim.cpp:650`). Today `tan` already returns quiet NaN for that argument (`verify.md:289` V81), so the stored value stays a NaN. The difference is that the failure no longer depends on the fraction: `\|sweep\| > 2^22` is NaN even when `(f1-f0)` is tiny. That is the guard the backlog asks for. It is stricter than the `tan` gate for a short fraction of a huge sweep. No finite bulge can construct such a sweep (`Geometry.cpp:349`), so trim of ordinary polylines does not change.

`partial_bulge` stays in the anonymous namespace. The predicate moves to an internal header so the test can call it. `EditTrim.cpp:633` calls that predicate. No public header changes. `ChainEdge` is not exposed.

The full-edge early return (`EditTrim.cpp:630-632`) still returns `e.bulge` and does not consult the guard.

### Q3. Existing tests

No test under `nscad/tests/` sets a sweep above `2^22` or expects `tan` of that argument to be a specific finite value. `trim_span.cpp` and `edit_trim.cpp` use ordinary bulges (quarter-circle and similar). Their `tan(sweep/4)` results stay on the unguarded side. None of them lock a NaN bulge as success. `test_math_migration_edit.cpp` does not call `partial_bulge`.

### Q4. New tests

File `nscad/tests/edit/edit_trim.cpp`. Include `internal/partial_bulge.hpp`, `<bit>`, and `<cstdint>`. `kernel_tests` already puts `src/` on the include path (`CMakeLists.txt:678-681`).

`TEST_CASE(PartialBulge_SweepAbove2To22IsNan)`:

1. `sweep = 4194304.0` (`2^22`), `f0 = 0`, `f1 = 1`. Result is finite. Do not bit-lock `tan(2^20)`.
2. `sweep = std::nextafter(4194304.0, 1e300)`, `f0 = 0`, `f1 = 1`. Result is NaN. Also NaN for the negative sweep. This is the case `tan` would reject (`verify.md:289`).
3. `sweep = PI / 2`, `f0 = 0`, `f1 = 0.5`. Argument is `PI/16`, which is inside the contract. `ASSERT_EQ` of `bits_of` the helper and `bits_of(math::tan(PI / 16))`. That locks the wiring, not a new polynomial. `PI/16` is far from `2^20`, so the guard does not apply. `edit_trim.cpp` has no `bits_of`. Its includes are `test_framework.h`, `kernel.h`, `<limits>`, and `<vector>` (`edit_trim.cpp:2-5`). Immediately before the new case, add the helper from `test_math_trig.cpp:14-16` in an anonymous namespace:

```cpp
namespace {
std::uint64_t bits_of(double v) {
    return std::bit_cast<std::uint64_t>(v);
}
} // namespace
```

`<bit>` and `<cstdint>` are added with the includes in this Q4. `PI` is `nscad::kernel::PI` (`geometry.hpp:33`). `math::tan` is declared at `math.hpp:11`. Both are visible through `kernel.h:20-21` and `using namespace nscad::kernel` (`edit_trim.cpp:7`).
4. Do not construct a `ChainEdge`. Do not assert a trim of a normal bulge changes.

`1e300` in the test file is outside `src/`, so the tolerance gate does not see it. `nextafter`'s direction only has to be positive and finite.

### Q5. Edit specification

Edit 1. New file `nscad/src/internal/partial_bulge.hpp`.

```cpp
#ifndef NSCAD_SRC_INTERNAL_PARTIAL_BULGE_HPP
#define NSCAD_SRC_INTERNAL_PARTIAL_BULGE_HPP

#include "nscad/math.hpp"

#include <bit>
#include <cmath>
#include <cstdint>

namespace nscad::kernel::detail {

// |sweep| > 2^22 makes (f1-f0)*sweep/4 exceed the tan domain when
// |f1-f0| == 1. 2^22 itself yields exactly 2^20, which tan accepts.
[[nodiscard]] inline double quarter_sweep_bulge(double sweep, double f0, double f1) noexcept {
    if (std::abs(sweep) > 4194304.0) {
        return std::bit_cast<double>(UINT64_C(0x7ff8000000000000));
    }
    return math::tan((f1 - f0) * sweep * 0.25);
}

} // namespace nscad::kernel::detail

#endif
```

`4194304.0` and `0.25` do not match `check_tolerance_literals.cmake:22` (no exponent, and `0.25` is not `0.` followed by a zero).

Edit 2. `EditTrim.cpp`. Include `internal/partial_bulge.hpp`. Replace line 633.

Current:

```cpp
    return math::tan((f1 - f0) * e.shape.sweep * 0.25);
```

Replacement:

```cpp
    return detail::quarter_sweep_bulge(e.shape.sweep, f0, f1);
```

Lines 621-632 stay, including the full-edge return of `e.bulge`.

Edit 3. Append `PartialBulge_SweepAbove2To22IsNan` to `nscad/tests/edit/edit_trim.cpp` as specified in Q4. The file currently ends at the `chamfer_lines` case (`edit_trim.cpp:238`). Immediately before the new case, add the anonymous-namespace `bits_of` from `test_math_trig.cpp:14-16`. Do not call `bits_of` in this file until that helper is present.

---

## 11. ACT-MATH-009 - sweep toward `MAX_RAD`

### Q1. Impact map

`query_index.py --tests math` direct tests include `nscad/tests/test_math_trig.cpp`. The sweep calls `math::sin` and `math::cos`, which call `sincos` (`TrigSinCos.cpp:68-79`), `reduce_pio2`, `kernel_sin`, and `kernel_cos`. This item does not change those functions. Extending the sweep cannot fail because of `001` unless a `\|x\| <= 2^20` delegation bug appears; the existing bit table already locks that domain at sparse points (`test_math_trig.cpp:76-86`).

### Q2. Breakage and contract risk

Two new tests, no production change. The oracle table allows 1 ULP, which is the public contract (`math.hpp:8-9`) and matches the measured worst case (`verify.md:255` V52, cosine of `1000` is already 1 ULP). A 0 ULP lock would fail today's kernel at `1000`.

The libm sweep allows 2 ULP, the same cap as `MathTrig_AccuracySweep200k` (`test_math_trig.cpp:157-159`). V53 measured max 1 ULP versus this platform's libm on `1535089` samples inside `[-2^20, 2^20]` (`verify.md:256`). V97 says libm is not an independent truth (`verify.md:320`). The embedded table is the independent check. The libm loop is a dense net with the existing portability allowance. It does not sample past `2^20`, because public `sin` is NaN there (`003`) and libm is not.

`100001` extra `sin`/`cos` evaluations are the same order as the existing `200000`-step sweep. No new production literal.

### Q3. Existing tests

`MathTrig_AccuracySweep200k` (`:143-160`) stays on `[-100, 100]`. It does not lock a wrong value; it never claimed to cover `(100, 2^20]`. The bit table already locks kernel bits at `1000`, `12345.678`, `1e5`, `1e6`, and `2^20` (`:78-86`). Those rows stay. They are kernel bits, not a dense sweep. No test under `nscad/tests/` forbids adding points between `100` and `2^20`. `MathTrig_NanAndRangeRules` still owns the outside of the domain.

### Q4. New tests

File `nscad/tests/test_math_trig.cpp`. Append both cases after `MathTrig_DegreeHelpers` (file ends at line 233).

`TEST_CASE(MathTrig_OracleSweepToMaxRad)`:

- Rows from section 2 whose `\|x\| <= 2^20`: `1000`, `10000`, `65536`, `500000`, `524288`, `1000000`, `1048576`, and the negations. Form every negative-x sine by flipping the sign bit (`XOR` `0x8000000000000000`) and leave the cosine bits unchanged. That includes `10000` and `1000000`, whose positive-x sine bits are already negative: `sin(-10000)` reference `0x3fd38f2fa75d9289` with cosine `0xbfee780e88ec4409`, and `sin(-1000000)` reference `0x3fd6664b2568d867` with cosine `0x3fedf9df9906d32c`. `OR` with the sign mask leaves those two sine patterns equal to `sin(x)`. Today's kernel does the opposite, `bits_of(sin(-x)) == bits_of(-sin(x))` (`test_math_trig.cpp:132`), so an `OR` oracle fails that kernel. The `-1e6` row already stored in the bit table is this XOR (`test_math_trig.cpp:83-84`).
- For each row, `ulp_distance(math::sin(x), ref_sin) <= 1` and the same for `cos`. Also `sincos` matches `sin` and `cos` by bits (that identity is already swept; repeating it on these points does not lock a new reduction).
- Do not include `nextafter(2^20)` here. That input is NaN on the public API and is covered by `007`.
- `1000`'s cosine reference is the truth `0x3fe1ff026793f1bb`, not the kernel bit `0x3fe1ff026793f1bc`. The `<= 1` allowance is why the current kernel passes.

`TEST_CASE(MathTrig_LibmSweepToMaxRad)`:

- `kSteps = 100001`, `kMax = 1048576.0`.
- `x = -kMax + 2*kMax*t` for `t = i/(kSteps-1)`, so the endpoints are exactly `-2^20` and `2^20` (both accepted).
- Track max `ulp_distance` against `std::sin` and `std::cos`. `ASSERT_TRUE(max_ulp <= 2U)`.
- Comment, same substance as `:157-158`: the reference is platform libm, which may itself be 1 ULP off; this is not the decimal oracle. The decimal oracle is `MathTrig_OracleSweepToMaxRad`.

Neither test bit-locks a large-angle `fmod` result. Neither test calls `reduce_large_angle`.

### Q5. Edit specification

Append the two `TEST_CASE`s in Q4 to `test_math_trig.cpp`. Reuse the file's `ulp_distance` and `bits_of`. No production edit.

---

## 12. Phase 4 verification

Run this once after every permitted edit. Do not configure or build inside `nscad/`. Do not point `-S` at `Unlimetless/nscad`. Use POSIX `grep -En` (never `rg`). An `hc` shell may lack `rg` on `PATH`.

```text
mkdir -p /tmp/nscad-phase4-math
BUILD=$(mktemp -d /tmp/nscad-phase4-math/build.XXXXXX)
mkdir -p "$BUILD/tmp"
export TMPDIR="$BUILD/tmp"
cmake -S /Users/ibrahim/NSCAD_WIKI/nscad -B "$BUILD" -DCMAKE_BUILD_TYPE=Release -DNSCAD_BUILD_TESTS=ON
cmake --build "$BUILD"
ctest --test-dir "$BUILD" --output-on-failure
grep -En 'MathMigrationGeometry_LargeAngleTruth|MathMigrationGeometry_RotationFrozenBits|MathTrig_OracleSweepToMaxRad|MathTrig_LibmSweepToMaxRad|MathTrig_NanAndRangeRules|PartialBulge_SweepAbove2To22IsNan|MathMigrationEdit_RangeGuard|MathMigrationAnnotation_RangeGuard' "$BUILD/Testing/Temporary/LastTest.log"
```

`TMPDIR` is required because several tests call `std::filesystem::temp_directory_path()`. Keeping it under `/tmp/nscad-phase4-math/` stops those files landing in the repo.

`ctest` includes `kernel_tests` (`CMakeLists.txt:771`) and `tolerance_literal_gate` (`:773`). The gate must pass. Record the `kernel_tests` pass count from `Testing/Temporary/LastTest.log`. This plan adds `TEST_CASE` bodies inside the existing `kernel_tests` binary. Do not invent a historical total. `kernel_alloc_probe_tests` (`CMakeLists.txt:795`) runs in the same `ctest` when the build enables it. Record its result.

On the unmodified tree, `MathMigrationGeometry_LargeAngleTruth` fails the 1 ULP check at `1e7` (`6371143` ulps, `verify.md:272`), and `PartialBulge_SweepAbove2To22IsNan` does not exist. After the edits, those cases pass and `MathTrig_NanAndRangeRules` still passes.

After `ctest`:

- `find /Users/ibrahim/NSCAD_WIKI/nscad -maxdepth 2 -name build -type d` prints nothing.
- `git -C /Users/ibrahim/NSCAD_WIKI status --short` lists only the files in "Files Permitted to Edit in Phase 4".
- `grep -En 'fmod' nscad/src/internal/angle_reduce.hpp nscad/src/math/TrigPayneHanek.hpp` prints nothing.
- `grep -c 'reduce_large_angle' nscad/src/geometry/Transform2D.cpp nscad/src/geometry/Entity.cpp nscad/src/block/BlockMath.cpp nscad/src/edit/Grip.cpp nscad/src/snap/SnapEngine.cpp nscad/src/text/MText.cpp` prints `0` for each file. `grep -c 'sincos_reduced'` prints `3`, `5`, `4`, `3`, `4`, and `1` in that file order (20 total).

These edits are integer tables plus double trig calls. They do not touch the 32-bit `size_t` paths. Do not report a 32-bit runtime result. i386 is not required to prove this fix.

Cleanup of `/tmp/nscad-phase4-math/` is Phase 4's job, after the log has been read.

---

## 13. Residuals left open

- No `ACT-MATH` row is left without an edit. There is no deferred `OPEN` item in this module.
- `Geometry::normalize_angle` still calls `std::fmod` (`Geometry.cpp:200-206`). Grip and snap spans still use it (`Grip.cpp:75`, `SnapEngine.cpp:350`). For two large angles in one `TWO_PI` bin the span equals their difference. A bin-edge pair can still take the libm remainder. Not in the approved twenty sites.
- `sincos_deg` still calls `std::fmod(deg, 360.0)` (`TrigSinCos.cpp:93`). No geometry caller (`verify.md:259` V56).
- Public `sin` / `cos` / `tan` / `sincos` still return quiet NaN for `\|x\| > 2^20` (`003`).
- `reduce_large_angle` above `2^20` returns one folded double. The `<= 1 ULP` path is `sincos_reduced`. A later caller that composes `math::sincos(reduce_large_angle(a))` gets the public kernel on that double, which is the right angle within a few ulps and is not the tail-preserving contract.
- `cos(fl(pi/2))` stays `0x3c91a62633145c07` (`005`).
- Payne-Hanek absolute error is below `2^-120` rad. Results closer to a multiple of `pi/2` than about `2^-100` can exceed 1 ULP on the tiny component. Absolute error at radius `1e8` stays far under `GEOMETRIC_EPS`. The section 2 samples, including `1e8`, matched a decimal sine at 0 ULP in planning and are tested at `<= 1` ULP.
- `009`'s libm sweep is not an independent truth (`verify.md:320` V97). The oracle table is.
