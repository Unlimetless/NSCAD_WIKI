# Fix Plan - `exact-predicates` (Phase 3: ACT-INTERNAL-001, 002, 003, 005, 006, 007, 008)

- **Target Repo:** Local twin `NSCAD_WIKI/nscad/` (`Unlimetless/nscad` untouched)
- **Audited Kernel Commit:** `9b40265` (`9b402654cf829dfa507929a97104536a0194d17a`, 2026-12-12)
- **Planned Against:** `nscad/` HEAD `9b40265` (`git log -1 -- nscad`). Repo HEAD `e77aec5`. `git status --short -- nscad` is empty. `actions/backlog.md`, `wiki/sources/mod-internal.md`, and untracked `audits/exact-predicates/` are outside this plan and are not reverted.
- **Source Archives:** [verdict.md](../audits/exact-predicates/9b40265/verdict.md), [verify.md](../audits/exact-predicates/9b40265/verify.md)
- **Backlog:** [backlog.md](backlog.md) rows `ACT-INTERNAL-001` (`:63`), `ACT-INTERNAL-002` (`:64`), `ACT-INTERNAL-003` (`:65`), `ACT-INTERNAL-005` (`:67`), `ACT-INTERNAL-006` (`:68`), `ACT-INTERNAL-007` (`:69`), `ACT-INTERNAL-008` (`:70`). Deferred: `ACT-INTERNAL-004` (`:66`) stays `OPEN`.
- **Module Card:** [mod-internal.md](../wiki/sources/mod-internal.md) (`source_commit: 9b40265`)
- **Index:** `python3 scripts/query_index.py` on `wiki/_generated/codebase_index.json` at `source_commit 9b40265`. Static AST is a lower bound. The tool reports a call on the enclosing function's definition line; call expressions below are the lines read in `nscad/`.
- **Plan Status:** `COMPLETED (e84897a)` (applied to local twin `NSCAD_WIKI/nscad/` by owner push, verified via `ctest` 10/10 + `kernel_tests` 1743/1743 + `build_index.py` + `lint_wiki.py --strict`)

Owner decisions applied here: fix `same_value` / `same_point` NaN semantics to IEEE equality without `operator==`; correct the bitwise comment; document the `exact_range_ok` precondition and debug-assert it inside `orient_sign` without changing the `int` return; keep `arc_angle_tol(0)` as `+Inf` and return quiet NaN for a negative, NaN, or infinite radius; on an empty `div_term_to_double` denominator, assert and return quiet NaN; add direct regression tests. `ACT-INTERNAL-004` (`PolygonBoolean.cpp` out-of-range fallback) is not edited.

Lessons applied from [lessons.md](../lessons.md): `LES-POLICY-003` (a deleted guard must fail a check), `LES-POLICY-008` (no new floating-point flag claim), `LES-POLICY-009` (each caller of a checked helper already has a failure behavior), `LES-POLICY-010` (envelope case is the measured det `+1` triple, not an identity that is zero by construction), `LES-POLICY-011` (no test keeps NaN-as-equal, silent `ANGLE_ABS`, or the empty-denominator `4.0`), `LES-POLICY-012` (the other `!(a < b) && !(b < a)` copies are residuals, not silent edits), `LES-POLICY-013` (backlog IDs `ACT-INTERNAL-*` are canonical; verdict items 3, 5, 7, 12, 18, 22 are sources, not a second numbering), `LES-MATH-004` (do not widen `orient_sign` to a NaN return), `LES-MATH-008` (the helpers are already headers, so the tests include them).

## Files Permitted to Edit in Phase 4

- `nscad/src/internal/exact_orient.hpp`
- `nscad/src/internal/exact_crossing.hpp`
- `nscad/src/internal/tolerance.hpp`
- `nscad/tests/internal/exact_predicates.cpp`
- `nscad/CMakeLists.txt`

Phase 4 edits no other file. In particular it leaves unchanged: `nscad/src/boolean/PolygonBoolean.cpp`, `nscad/src/polygon/OffsetRingsCheck.cpp`, `nscad/src/edit/EditTrim.cpp`, `nscad/src/edit/EditFillet.cpp`, `nscad/src/dimension/Dimension.cpp`, `nscad/tests/geometry/bulge_tessellation_endpoints.cpp`, `nscad/tests/boolean/eps_boundary_contract.cpp`, `nscad/tests/boolean/near_collinear_contract.cpp`, `actions/`, `audits/`, `wiki/`, and `Unlimetless/nscad`. It does not create `nscad/build/`.

`CMakeLists.txt` gains one `TEST_SOURCES` line. The new test is not added to `kernel_alloc_probe_tests`, `kernel_stack_tests`, or `kernel_ub_characterization`. No new `1e*` literal is added under `src/` (`nscad/cmake/check_tolerance_literals.cmake` scans `src/` only). `-Wfloat-equal` is an error (`nscad/CMakeLists.txt:53-54`), so production and tests compare doubles with `<`, `>`, `std::isnan`, `std::isinf`, or `std::bit_cast` bits, never `==` or `!=`.

---

## 1. Scope

| ID | Kind | Target at `9b40265` | Included? | Edit |
|---|---|---|---|---|
| `ACT-INTERNAL-001` | `DEFECT` | `exact_orient.hpp:106-108` | Yes | NaN is not equal to any value, including NaN. `+0` equals `-0`. |
| `ACT-INTERNAL-002` | `DEFECT` | `exact_orient.hpp:105` | Yes | Replace the bitwise comment. Same edit as `001`. |
| `ACT-INTERNAL-003` | `DESIGN_DECISION` | `exact_orient.hpp:56-94` | Yes | Document `exact_range_ok`. Debug `assert`. Return type stays `int`. |
| `ACT-INTERNAL-004` | `DESIGN_DECISION` | `PolygonBoolean.cpp:648-670` | No | Deferred `OPEN`. Polygon-boolean unit. No edit. |
| `ACT-INTERNAL-005` | `DESIGN_DECISION` | `tolerance.hpp:43-45` | Yes | `r == 0` stays `+Inf`. Negative, NaN, and Inf return quiet NaN. |
| `ACT-INTERNAL-006` | `DESIGN_DECISION` | `exact_crossing.hpp:238-289` | Yes | Empty denominator: `assert`, then quiet NaN. Not `4.0`. |
| `ACT-INTERNAL-007` | `TEST_GAP` | three internal headers | Yes | New `tests/internal/exact_predicates.cpp` calls the production symbols. |
| `ACT-INTERNAL-008` | `TEST_GAP` | `exact_orient.hpp:106-108` | Yes | `SameValue_NanIsNotEqual` pins Finding 1 after the fix. |

Kernel units stay metres. `MAX_COORDINATE = 1e8` (`policy.hpp:17`). `GEOMETRIC_EPS = 1e-6` (`policy.hpp:26`). `ANGLE_ABS = GEOMETRIC_EPS / MAX_COORDINATE` (`policy.hpp:32`).

---

## 2. Evidence base

- Item 5 is `DEFECT` (`verdict.md:125-144`, action row `verdict.md:485`). `same_value` is `!(a < b) && !(b < a)` (`exact_orient.hpp:107`). Measured at `-O2` with volatile inputs: `same_value(NaN, NaN) = 1`, `same_value(NaN, 1) = 1`, `same_value(1, NaN) = 1`, `same_point({NaN,0},{1,0}) = 1` (`verify.md:192-196`). `(NaN == 1)` is `0` (`verify.md:100`). Two NaN payloads compare equal in `same_value` while their bits differ (`verify.md:194-195`), so the function is not bitwise. `+0` equals `-0` (`verify.md:193`), and that result is `CORRECT` (`verdict.md:148-160`, item 6). This host raised no `FE_INVALID` on the ordered compare at `-O0` and `-O2` (`verify.md:200-201`). This plan does not add a flag assertion (`LES-POLICY-008`).
- Item 7 is a documentation `DEFECT` (`verdict.md:164-174`, `verdict.md:486`). The comment at `exact_orient.hpp:105` says "Bitwise-value equality". The body is an ordered compare (`verify.md:196-198`).
- Item 3 is `DESIGN_DECISION` (`verdict.md:79-96`, `verdict.md:487`). `orient_sign` does not call `exact_range_ok`. Volatile NaN and `+Inf` each returned `-1` (`verify.md:119`). The owner keeps the `int` return (`-1`, `0`, `+1`) and adds a debug assert. Release (`NDEBUG`) does not promise that `-1`. Do not lock it (`LES-POLICY-011`, `LES-MATH-004`).
- The in-range contract is measured. Points `(0,0)`, `(99999999, 1e8)`, `(99999998, 99999999)` have `__int128` determinant `+1`, a double determinant of `0`, filter bound `6.6613380145241798`, and `orient_sign` `+1` (`internal.md:78`, `verify.md:121`). The same triple scaled by `ldexp(..., -400)` is still in range and still `+1` (`verify.md:122`). `exact_range_ok` matches its 10-row table (`verify.md:123`).
- Item 12 is `DESIGN_DECISION` (`verdict.md:255-268`, `verdict.md:490`). Empty numerator returns `+0` even for a negative denominator (`verify.md:136`). A direct call with an empty denominator returns bits `4616189618054758400` (`4.0`) and does not trap (`verify.md:137`). `exact_proper_crossing` returns false before that call when `den.mag.limbs.empty()` (`exact_crossing.hpp:319-321`). Tie quotients are bit-exact (`verify.md:138`): `(2^53+1)/2^53` is `1`, `(2^53+3)/2^53` is `1 + 2^-51`, `(2^53+1)/2^52` is `2`, `(2^54+3)/2^54` is `nextafter(1)`.
- Item 18 is `DESIGN_DECISION` (`verdict.md:364-379`, `verdict.md:489`). `r = 0` is `+Inf` (bits `9218868437227405312`). `r = -1`, NaN, and `+Inf` are bit-identical to `ANGLE_ABS`. `denorm_min` is `+Inf` (`verify.md:155`). `angle_on_sweep` with `r = 0` treats every finite direction as on the sweep (`verify.md:156`).
- Item 22: per-symbol `--tests` is Direct `(0)` for all 31 audited symbols. `query_index.py --tests internal` reports 9 module tests, and none of those includes the three headers (`verify.md:186`, `verify.md:258-268`). No existing test pins Finding 1, the `4.0` quotient, or the silent `ANGLE_ABS` fallback.
- Item 15 (`verdict.md:308-323`, `verdict.md:488`) stays deferred. `proper_crossing` calls `exact_proper_crossing` only when all four endpoints pass `exact_range_ok`, otherwise it uses a double parameter intersection (`PolygonBoolean.cpp:650-670`).

### 2.1 Query maps

`python3 scripts/query_index.py --impact same_value` (production symbol only):

- Definition `nscad::kernel::detail::exact::same_value`, `exact_orient.hpp:106`, module `internal`. Signature `bool (double, double) noexcept`. Callees: 0. Indirect: self false, blast chain false.
- Affected modules: `boolean`, `edit`, `internal`, `polygon`.
- Direct callers (6): `same_point` `exact_orient.hpp:110`; `exact_proper_crossing` `exact_crossing.hpp:293`; `ring_is_ccw` `OffsetRingsCheck.cpp:139`; `same_side_of` `OffsetRingsCheck.cpp:151`; `ring_simple_exact` `OffsetRingsCheck.cpp:158`; `half_of` `OffsetRingsCheck.cpp:200`.
- Transitive callers (26): `offset_entity` `EditOffset.cpp:275`; `offset_rings` `OffsetRings.cpp:738`; `polygon_boolean` `PolygonBoolean.cpp:1835`; `region_union_polygon` `Region.cpp:164`; `inset_parts` `OffsetRings.cpp:452`; `union_piece` `OffsetRings.cpp:431`; `outset_parts` `OffsetRings.cpp:464`; `shrink_holes` `OffsetRings.cpp:402`; `subtract_piece` `OffsetRings.cpp:366`; `check_offset_rings` `OffsetRingsCheck.cpp:339`; `offset_rings_by_boolean` `OffsetRings.cpp:665`; `same_point`; `exact_proper_crossing`; `add_crossings` `PolygonBoolean.cpp:774`; `proper_crossing` `PolygonBoolean.cpp:648`; `build_arrangement` `PolygonBoolean.cpp:986`; `canonical_crossing` `PolygonBoolean.cpp:677`; `angle_less` `OffsetRingsCheck.cpp:205`; `ring_is_ccw`; `same_side_of`; `same_direction` `OffsetRingsCheck.cpp:214`; `interior_sector` `OffsetRingsCheck.cpp:231`; `ring_simple_exact`; `interiors_disjoint` `OffsetRingsCheck.cpp:258`; `half_of`; `rel_less` `OffsetRingsCheck.cpp:219`.
- Direct tests: 0. Transitive tests: 41, listed in section 2.2.
- A second AST `same_value` at `Dimension.cpp:458` is a different function. Its callers are only `same_fields` `Dimension.cpp:464` and the dimension measure functions. Direct tests: 0. It is a residual (section 11). Do not edit it.

`python3 scripts/query_index.py --impact same_point`:

- Definition `exact_orient.hpp:110`. Callee: `same_value`. Affected modules: `edit`, `polygon`.
- Direct callers (3): `interior_sector` `OffsetRingsCheck.cpp:231`; `ring_simple_exact` `OffsetRingsCheck.cpp:158`; `interiors_disjoint` `OffsetRingsCheck.cpp:258`.
- Transitive: `offset_entity`, `offset_rings`, `check_offset_rings`, `offset_rings_by_boolean`, plus those three.
- Direct tests: 0. Transitive tests: 13 (`edit_all_or_nothing.cpp`, `edit_guards_stretch_grip.cpp`, `operation_scope.cpp`, `edit_offset.cpp`, `concave_ortho_offset_closure.cpp`, `concave_ortho_offset_notch.cpp`, `concave_ortho_real_scale_offset.cpp`, `offset_rings.cpp`, `polygon_offset.cpp`, `edit_api_errors.cpp`, `semantic_field.cpp`, `test_determinism_audit.cpp`, `test_main.cpp`).

`python3 scripts/query_index.py --impact orient_sign` and `--callees orient_sign`:

- Definition `exact_orient.hpp:56`. Signature `int (const Point2D &, const Point2D &, const Point2D &) noexcept`. Callees: `grow` `:38`, `two_sum` `:24`, `two_prod` `:31`. Affected modules: `boolean`, `edit`, `internal`, `polygon`.
- Direct callers (9): `segments_meet` `exact_orient.hpp:123`; `exact_proper_crossing` `exact_crossing.hpp:293`; `angle_less` `:205`; `ring_is_ccw` `:139`; `point_in_ring` `OffsetRingsCheck.cpp:113`; `same_direction` `:214`; `interior_sector` `:231`; `ring_simple_exact` `:158`; `interiors_disjoint` `:258`.
- Transitive callers add `segment_segment_lower` `OffsetRingsCheck.cpp:92` and `rel_less` `:219`, plus the same boolean and offset chain as `same_value` (26 names in the impact printout).
- Direct tests: 0. Transitive tests: the 41 in section 2.2.
- Header: `exact_orient.hpp` includes `nscad/geometry.hpp`, `nscad/policy.hpp`, `<cmath>`, `<cstddef>`, `<limits>`.

`python3 scripts/query_index.py --callers exact_range_ok`:

- Callers (2): `check_offset_rings` `OffsetRingsCheck.cpp:339` (calls at `:342` and `:348`); `proper_crossing` `PolygonBoolean.cpp:648` (calls at `:650-651`). Direct tests: 0. Transitive tests: the 41 in section 2.2.

`python3 scripts/query_index.py --impact arc_angle_tol`:

- Definition `tolerance.hpp:43`. Signature `double (double) noexcept`. Callees: 0. Affected module: `edit`.
- Direct callers (3). The index line is the function definition; the call expressions are `angle_on_sweep` `EditTrim.cpp:139`, `fraction_on_sweep` `EditTrim.cpp:161`, and `trim_entity` `EditTrim.cpp:864`.
- Transitive: `extend_entity` `EditTrim.cpp:922`; `chain_hits` `:449`; `trim_chain` `:672`; `collect_hits` `:285`; `cut_by_round` `:229`; `hits_against` `:261`; `project_pick` `:539`; `push_arc_hit` `:199`; `pick_on_sweep` `:147`; `angle_on_sweep`; `cut_by_segment` `:210`; `fraction_on_sweep`; `trim_entity`.
- Direct tests: 0. Transitive tests (11): `edit_all_or_nothing.cpp`, `edit_guards_stretch_grip.cpp`, `edit_offset.cpp`, `edit_trim.cpp`, `concave_ortho_placement_locks.cpp`, `trim_span.cpp`, `allocation_failure_policy.cpp`, `test_math_migration_edit.cpp`, `arc_trim_cut_distance.cpp`, `extend_reach.cpp`, `trim_cut_distance.cpp`.
- Header: `tolerance.hpp` includes `nscad/policy.hpp`, `<algorithm>`, `<cmath>`.

`python3 scripts/query_index.py --impact div_term_to_double` and `--callees exact_proper_crossing`:

- `div_term_to_double` `exact_crossing.hpp:238`. Signature `double (const ExactTerm &, const ExactTerm &)`. Not `noexcept`. Callees: 0 in the index (the body calls `top_bit`, `shl_bits`, `cmp_abs`, `sub_abs`, `shr1_inplace`, which are the same header and are not all indexed as callees). Direct caller (1): `exact_proper_crossing` `:293`, call expressions `:327-328`.
- `exact_proper_crossing` callees (7): `same_value`, `orient_sign`, `term_from_double` `:162`, `div_term_to_double`, `add_term` `:213`, `mul_term` `:178`, `sub_term` `:229`. Direct caller (1): `proper_crossing` `PolygonBoolean.cpp:648`, call at `:652`.
- Affected modules for both: `boolean`, `edit`, `internal`, `polygon`. Transitive callers match the boolean and offset chain of `same_value` (15 names on `div_term_to_double`: the offset and boolean functions, not the `OffsetRingsCheck` anonymous helpers). Direct tests: 0. Transitive tests: the 41 in section 2.2.
- Header: `exact_crossing.hpp` includes `exact_orient.hpp`, `nscad/geometry.hpp`, `<algorithm>`, `<cmath>`, `<cstddef>`, `<cstdint>`, `<vector>`.

`python3 scripts/query_index.py --callers` for the tolerance predicates (definition line in the index, call line read in source):

- `param_inside` caller `trim_entity` `EditTrim.cpp:776`, call at `:901`. Direct tests: 0. Transitive tests (10): the arc list above without `extend_reach.cpp`.
- `param_before_start` and `param_after_end` caller `extend_entity` `EditTrim.cpp:922`, calls at `:977` and `:978`.
- `param_on_segment` callers: `chain_hits` `:449` (call `:458`), `add_line_hit` `:106` (call `:119`), `cut_by_segment` `:210` (call `:222`).
- `same_param` callers: `collect_hits` `:285` (call `:301`), `close_fraction_hits` `:728` (call `:735`).
- `length_reaches` caller `reach_error` `EditFillet.cpp:53`, call at `:57`. Direct tests: 0. Transitive tests (10): `edit_all_or_nothing.cpp`, `edit_guards_stretch_grip.cpp`, `operation_scope.cpp`, `edit_fillet.cpp`, `edit_offset.cpp`, `edit_trim.cpp`, `edit_api_errors.cpp`, `semantic_field.cpp`, `test_math_migration_edit.cpp`, `fillet_chamfer_reach.cpp`.

`python3 scripts/query_index.py --callers on_closed_segment` and `--callers segments_meet`:

- `on_closed_segment` callers: `segments_meet` `exact_orient.hpp:123` (calls `:136-137`); `point_in_ring` `:113`; `interior_sector` `:231`; `interiors_disjoint` `:258`.
- `segments_meet` callers: `ring_simple_exact` `:158`; `interiors_disjoint` `:258`; `segment_segment_lower` `:92`. All three are reached from `check_offset_rings` only after the range gate (`:354`, `:377`, `:392`).

`python3 scripts/query_index.py --tests internal` reports 9 direct module tests: `edit_guards_stretch_grip.cpp`, `eps_boundary_contract.cpp`, `edit_trim.cpp`, `boolean_holes.cpp`, `boolean_regularized_contracts.cpp`, `json_dom.cpp`, `test_math_migration_boolean.cpp`, `test_math_migration_geometry.cpp`, `chain_loops_characterization.cpp`. Those cover other internal headers. They do not include `exact_orient.hpp`, `exact_crossing.hpp`, or `internal/tolerance.hpp` (`verify.md:252-255`).

### 2.2 Transitive tests shared by `same_value`, `orient_sign`, `exact_range_ok`, `exact_proper_crossing`, and `div_term_to_double`

41 files. The impact printer shows the first 30 and then these 11: `input_gate/edit_api_errors.cpp`, `input_gate/operation_result_errors.cpp`, `input_gate/semantic_field.cpp`, `performance/allocation_failure_policy.cpp`, `test_determinism_audit.cpp`, `test_includes.cpp`, `test_main.cpp`, `test_math_migration_boolean.cpp`, `tolerance/boolean_chain_distance.cpp`, `tolerance/concave_ortho_near_tolerance.cpp`, `tools/bench/bench_scenarios.cpp`. The first 30 are the atomicity, boolean, concave-ortho, offset, and `region_basics.cpp` files printed by `--impact same_value`. None of them calls `same_value` by name (`verify.md:186`). Finite in-range geometry stays on the same side of the new NaN check, so those tests stay valid.

### 2.3 Caller gates (why the production edits do not retarget call sites)

- `check_offset_rings` rejects any vertex that fails `exact_range_ok` before `ring_simple_exact`, `segment_segment_lower`, or `interiors_disjoint` (`OffsetRingsCheck.cpp:341-352`, then `:354`, `:377`, `:392`). Every `same_value` and `orient_sign` user in that file sits behind that gate (`verify.md:104`, `verify.md:204-205`).
- `proper_crossing` calls `exact_proper_crossing` only when all four endpoints pass `exact_range_ok` (`PolygonBoolean.cpp:650-652`). NaN and `+Inf` endpoints return false with the hit unchanged, before the snap at `exact_crossing.hpp:329-332` (`verify.md:205-207`).
- `trim_entity` calls `edit_shape_error` before any arc use (`EditTrim.cpp:794-797`). For `Arc` and `Circle` that guard rejects a non-finite radius and any radius that is not `> 0` (`edit_guards.hpp:47`). Cutters that fail the same guard are skipped (`EditTrim.cpp:293`). `arc_query` is only called at `EditTrim.cpp:861`, after the guard. The three `arc_angle_tol` expressions therefore see only a finite radius `> 0` on every path that reaches them today. `extend_entity` does not call `arc_angle_tol` (its index hit is transitive through shared helpers). No `EditTrim.cpp` edit.

---

## 3. ACT-INTERNAL-001 - `same_value` / `same_point` NaN

### Q1. Impact map

Section 2.1. Production callers are the six direct callers. `same_point` forwards both coordinates. No callee. Headers: `exact_orient.hpp` only. Modules: `boolean`, `edit`, `internal`, `polygon`, plus the transitive boolean and offset chain. The dimension `same_value` is not this symbol.

### Q2. Breakage and contract risk

IEEE equality, not a bitwise compare and not an `isfinite` reject:

- NaN is unequal to every value, including a different NaN payload and the same NaN.
- `+0` equals `-0` (item 6 stays).
- `+Inf` equals `+Inf`, `-Inf` equals `-Inf`, `+Inf` does not equal `-Inf`. An `isfinite` guard would make the infinities unequal. That is a second behavior change. The backlog allows either IEEE or `isfinite`. This plan takes IEEE so the only new reject is NaN, which is the defect (`verdict.md:140-142`).
- Finite equals stay equals. Coordinates inside `exact_range_ok` are finite and at most `1e8` in magnitude, so every gated caller passes the new `isnan` check and then the same ordered compare. Boolean crossings, offset ring checks, and the axis snap (`exact_crossing.hpp:329-332`) do not change for in-range points.
- ABI: the signature stays `bool (double, double) noexcept`. No caller edit. Scale `1e-6 m` to `1e8 m` is unchanged because those values are finite.

Implementation, without `operator==` (`-Wfloat-equal`):

```cpp
if (std::isnan(a) || std::isnan(b)) {
    return false;
}
return !(a < b) && !(b < a);
```

`std::isnan` is true for every NaN payload, so the ordered compare is not evaluated on NaN. Do not claim a new `FE_INVALID` result.

### Q3. Existing tests

No test under `nscad/tests/` calls this `same_value` or includes `exact_orient.hpp` (`verify.md:186`). None locks `same_value(NaN, 1) == true`. `tests/geometry/bulge_tessellation_endpoints.cpp:15` has a file-local `same` of the same shape and only compares finite tessellation endpoints (`:21-29`). It does not lock Finding 1. Do not edit it. `eps_boundary_contract.cpp` and `near_collinear_contract.cpp` use private copies, not this function (`verify.md:179-181`). The 41 transitive tests stay as they are.

### Q4. New tests

`TEST_CASE(SameValue_NanIsNotEqual)` and `TEST_CASE(SameValue_SignedZeroAndInfinity)` in section 9. They assert the bool results. They do not assert bits of a NaN, and they do not assert `FE_INVALID`. Deleting the `isnan` guard restores Finding 1 and fails `SameValue_NanIsNotEqual` (`LES-POLICY-003`). The infinity case fails an `isfinite`-only rewrite, so the IEEE choice stays visible. Signed zero must stay true so item 6 does not regress.

### Q5. Edit specification

In `nscad/src/internal/exact_orient.hpp`, replace lines 105-112.

Current:

```cpp
// Bitwise-value equality of two doubles without -Wfloat-equal.
[[nodiscard]] inline bool same_value(double a, double b) noexcept {
    return !(a < b) && !(b < a);
}

[[nodiscard]] inline bool same_point(const Point2D& a, const Point2D& b) noexcept {
    return same_value(a.x, b.x) && same_value(a.y, b.y);
}
```

Replacement:

```cpp
// Ordered equality, not a bitwise compare. +0 equals -0. +Inf equals +Inf
// and -Inf equals -Inf. NaN is equal to no value, including another NaN.
// operator== is not used, so -Wfloat-equal stays quiet.
[[nodiscard]] inline bool same_value(double a, double b) noexcept {
    if (std::isnan(a) || std::isnan(b)) {
        return false;
    }
    return !(a < b) && !(b < a);
}

// A NaN in either coordinate is not the same point.
[[nodiscard]] inline bool same_point(const Point2D& a, const Point2D& b) noexcept {
    return same_value(a.x, b.x) && same_value(a.y, b.y);
}
```

`same_point`'s body is unchanged. The comment records the inherited contract. Tests are section 9. Verification is section 10.

---

## 4. ACT-INTERNAL-002 - bitwise comment

### Q1. Impact map

Same symbol as section 3. No caller, callee, or module beyond `001`. The comment is not a runtime dependency.

### Q2. Breakage and contract risk

Comment only, applied in the same replacement as `001`. Runtime risk is none beyond `001`. The new comment states ordered equality, `+0`/`-0`, infinity, and the NaN rule (`verdict.md:166-168`). It must not say "bitwise".

### Q3. Existing tests

No test locks the comment text. None needs a rewrite (`LES-POLICY-011` does not apply to a comment).

### Q4. New tests

No separate case. `SameValue_NanIsNotEqual` shows the comment is not a bitwise claim: two quiet NaNs with payloads `0x7ff8000000000001` and `0x7ff8000000000002` have different bits and `same_value` is false. That does not lock a payload.

### Q5. Edit specification

The replacement comment in section 3 Q5 is this item. Do not leave line 105 in place. After the edit, `grep -En 'Bitwise-value' nscad/src/internal/exact_orient.hpp` prints nothing.

---

## 5. ACT-INTERNAL-003 - `orient_sign` precondition

### Q1. Impact map

Section 2.1. Nine direct callers. Callees `two_sum`, `two_prod`, `grow`. `exact_range_ok` moves above `orient_sign` so the assert can call it; its two callers (`check_offset_rings`, `proper_crossing`) do not care about declaration order. Modules and the 41 transitive tests are unchanged. Header gain: `#include <cassert>`.

### Q2. Breakage and contract risk

- Return type stays `int`. Values on the `exact_range_ok` domain stay `-1`, `0`, and `+1`. No NaN or Inf sentinel (`LES-MATH-004`).
- Debug (`assert` enabled, `NDEBUG` unset): a point that fails `exact_range_ok` aborts before the filter. Release (`NDEBUG`, including `-DCMAKE_BUILD_TYPE=Release`): the assert is removed and the arithmetic is the current function. The historical NaN return of `-1` (`verify.md:119`) is not a contract.
- Every production caller already refuses or skips out-of-range points before `orient_sign` (section 2.3). In-range inputs, including the det `+1` triple at `1e8` and the `2^-400` floor, are unchanged. Existing boolean and offset tests do not call `orient_sign` with NaN, so they do not abort in a Debug build either.
- The assert calls `exact_range_ok`, which is `noexcept`. `orient_sign` stays `noexcept`. `assert` aborts; it does not throw. That matches `-fno-exceptions` (`nscad/CMakeLists.txt:424`).
- Scale: the precondition is the existing envelope (finite, `abs <= 1e8`, zero or `abs >= 2^-400`). The plan does not tighten or loosen it.

`exact_range_ok` is currently below `orient_sign` (`:96-103` after `:56-94`). Move it above `orient_sign`. Do not duplicate it.

A local probe of this assert-then-continue shape compiled with `-Wall -Wextra -Werror -Wunreachable-code -Wfloat-equal` at `-O0` and `-O2`, with and without `-DNDEBUG`, on this Apple clang. Both were exit 0. Keep `assert(...)` on the runtime `exact_range_ok` expression, not `assert(false)`.

### Q3. Existing tests

No test calls `orient_sign` (`verify.md:186`). None locks the NaN return `-1`. Do not add that lock. Transitive boolean and offset tests use gated in-range geometry and stay valid in Release and Debug.

### Q4. New tests

- `TEST_CASE(ExactRangeOk_Envelope)` locks the predicate the assert calls: zeros of both signs, both axes at `MAX_COORDINATE`, `ldexp(1, -400)`, `nextafter(MAX_COORDINATE, +Inf)`, `nextafter(ldexp(1, -400), 0)`, NaN, `+Inf`, `-Inf` (`verify.md:123`). Deleting the body of `exact_range_ok` fails this case. Deleting only the `assert` line does not.
- `TEST_CASE(OrientSign_EnvelopeAndCollinear)` calls `orient_sign` only on points that pass `exact_range_ok`: small CCW `+1`, small CW `-1`, collinear `0`, the det `+1` triple, and that triple scaled by `ldexp(1, -400)`. It does not assert the filter bound `6.6613380145241798`. It does not pass NaN (a Debug run would abort).
- The assert itself is the `/tmp` probe in section 10. Compiled without `-DNDEBUG`, a NaN point must abort (non-zero status). Compiled with `-DNDEBUG`, the same call must return and exit 0. The printed integer may be `-1`, `0`, or `+1`. Do not fail the probe for being `-1`, and do not copy that integer into `kernel_tests`. If the `assert` line is deleted, the non-`NDEBUG` probe exits 0 and section 10 fails (`LES-POLICY-003`).

### Q5. Edit specification

Add the include. Current lines 18-20:

```cpp
#include <cmath>
#include <cstddef>
#include <limits>
```

Replacement:

```cpp
#include <cassert>
#include <cmath>
#include <cstddef>
#include <limits>
```

Replace the precondition sentence in the file comment (lines 3-6). Current:

```cpp
// orient_sign(a, b, c) is the exact sign of (b - a) x (c - a) for finite
// doubles whose partial products neither overflow nor underflow: every
// coordinate within MAX_COORDINATE and every nonzero coordinate at least
// 2^-400 in magnitude (exact_range_ok; callers check it first). A floating filter with Shewchuk's ccwerrboundA decides
```

Replacement:

```cpp
// orient_sign(a, b, c) is the exact sign of (b - a) x (c - a) for finite
// doubles whose partial products neither overflow nor underflow: every
// coordinate within MAX_COORDINATE and every nonzero coordinate at least
// 2^-400 in magnitude. Precondition: exact_range_ok on a, b, and c.
// Debug builds assert that. The return is only -1, 0, or +1.
// A floating filter with Shewchuk's ccwerrboundA decides
```

Leave the following comment lines (`most calls; ...`) unchanged.

Replace lines 56-103 (current `orient_sign` plus the later `exact_range_ok`) with `exact_range_ok` first, then `orient_sign`. Current `orient_sign` opens at line 56 and `exact_range_ok` is lines 96-103. After this replacement, `exact_range_ok` must appear once.

`exact_range_ok` body stays byte-for-byte the current lines 97-102. Insert this comment and the assert in front of the current `orient_sign` body:

```cpp
// Precondition: exact_range_ok(a), exact_range_ok(b), and exact_range_ok(c).
// Debug builds assert it. There is no non-finite sentinel; the return is
// only -1, 0, or +1. A release build (NDEBUG) does not check.
[[nodiscard]] inline int orient_sign(const Point2D& a, const Point2D& b, const Point2D& c) noexcept {
    assert(exact_range_ok(a) && exact_range_ok(b) && exact_range_ok(c));
```

The rest of the function, from `const double eps = ...` through `return 0;`, stays the current lines 57-93. Do not change the filter (`>` against `ccwerrboundA`), the expansion, or the final `0`.

---

## 6. ACT-INTERNAL-005 - `arc_angle_tol`

### Q1. Impact map

Section 2.1. Three call expressions, all in `EditTrim.cpp`. Callees: 0. Module: `edit`. Header: `tolerance.hpp`. Transitive tests: the 11 arc and trim files. No callee header beyond `policy.hpp`.

### Q2. Breakage and contract risk

Decision:

| `r` | Today (`verify.md:155`) | After |
|---|---|---|
| `+0` and `-0` | `+0` is `+Inf`. `-0` falls through `std::max` and is `ANGLE_ABS`, because `GEOMETRIC_EPS / -0` is `-Inf`. | Both zeros are `+Inf`. |
| finite `r > 0`, including denormal and `r > MAX_COORDINATE` | `max(ANGLE_ABS, GEOMETRIC_EPS / r)` | unchanged |
| `r < 0`, NaN, `+Inf`, `-Inf` | `ANGLE_ABS` | quiet NaN |

`-0` changes from `ANGLE_ABS` to `+Inf`. `edit_shape_error` already rejects it (`!(r > 0)` at `edit_guards.hpp:47`), and no test calls `arc_angle_tol` (`verify.md:186`). Treating both zeros as the point-radius case is the owner rule "r == 0 -> +Inf". The zero test must run before `!(r > 0)`, or `-0` becomes NaN.

Valid radii stay bit-identical, so `angle_on_sweep`, `fraction_on_sweep`, and the arc interior test (`EditTrim.cpp:139`, `:161`, `:864-869`) do not change for any entity that passes `edit_shape_error`. Do not edit `EditTrim.cpp`. `arc_trim_cut_distance.cpp:25` uses radius `50` (`verify.md:185`); `arc_angle_tol(50)` stays `GEOMETRIC_EPS / 50`.

Quiet NaN, not `0.0`: `0.0` is a usable tight tolerance and would still be a silent numeric fallback. Quiet NaN is not an angle. Existing callers never pass an invalid radius (section 2.3), so neither sentinel changes today's trim results. A later caller that ignored `edit_shape_error` and passed NaN would see unordered compares (`d > sweep + NaN` is false) and would accept a finite direction. That path is not reachable through `trim_entity` today. Do not "fix" it by editing `EditTrim.cpp` in this unit.

`denorm_min` stays on the formula and overflows to `+Inf`. Do not classify a positive denormal as invalid. A finite radius above `MAX_COORDINATE` stays on the formula and returns `ANGLE_ABS`, because `GEOMETRIC_EPS / r < ANGLE_ABS`. `edit_shape_error` allows that finite value (`edit_guards.hpp:47` checks `> 0` and `isfinite` only). `radius_error` on store is a different function (`DatabaseValidation.cpp:44-48`) and is not this helper.

Scale: `ANGLE_ABS` remains `GEOMETRIC_EPS / MAX_COORDINATE` (`1e-14` rad). At radius `1e8` the floor is one micrometre along the arc. At radius `1` the tolerance stays `GEOMETRIC_EPS`.

### Q3. Existing tests

No test calls `arc_angle_tol` or includes `internal/tolerance.hpp` (`verify.md:186`). None asserts that a negative radius yields `ANGLE_ABS`. The 11 transitive tests use positive finite radii (the arc trim characterization uses `50`). They stay valid. No test rewrite outside the new file.

### Q4. New tests

`TEST_CASE(ArcAngleTol_ValidZeroAndInvalid)`:

- `r = MAX_COORDINATE`: bits equal `ANGLE_ABS`.
- `r = 1`: bits equal `GEOMETRIC_EPS`.
- `r = 50`: bits equal `GEOMETRIC_EPS / 50`.
- `r = nextafter(MAX_COORDINATE, +Inf)`: bits equal `ANGLE_ABS` (finite, still the formula).
- `+0` and `-0`: `+Inf` (`isinf` and `> 0`), not NaN and not `ANGLE_ABS`.
- `denorm_min`: first assert `fpclassify == FP_SUBNORMAL`, then `+Inf`. A flush-to-zero platform fails the classify assert instead of passing through the zero branch.
- `-1`, quiet NaN, `+Inf`, `-Inf`: `isnan`. Not bit-equal to `ANGLE_ABS`.

Deleting the invalid branch restores `ANGLE_ABS` and fails the `isnan` asserts (`LES-POLICY-003`). Deleting the zero branch makes `r == 0` hit `!(r > 0)` and return NaN, which fails the `+Inf` assert. The case does not construct a `CadEntity` and does not call `trim_entity`, so it does not lock trim placement.

### Q5. Edit specification

Add `#include <limits>` to `nscad/src/internal/tolerance.hpp` next to `<cmath>`.

Replace lines 41-45.

Current:

```cpp
// On an arc of radius r an angle is a distance once multiplied by
// r: two directions closer than this name the same point on the arc.
[[nodiscard]] inline double arc_angle_tol(double r) noexcept {
    return std::max(policy::ANGLE_ABS, policy::GEOMETRIC_EPS / r);
}
```

Replacement:

```cpp
// On an arc of radius r an angle is a distance once multiplied by
// r: two directions closer than this name the same point on the arc.
// Both signed zeros are a point and return +Inf. A negative, NaN, or
// infinite r is not a radius and returns quiet_NaN, not ANGLE_ABS.
// Any positive finite r, including a denormal and a value above
// MAX_COORDINATE, keeps max(ANGLE_ABS, GEOMETRIC_EPS / r).
[[nodiscard]] inline double arc_angle_tol(double r) noexcept {
    if (std::fpclassify(r) == FP_ZERO) {
        return std::numeric_limits<double>::infinity();
    }
    if (!(r > 0.0) || !std::isfinite(r)) {
        return std::numeric_limits<double>::quiet_NaN();
    }
    return std::max(policy::ANGLE_ABS, policy::GEOMETRIC_EPS / r);
}
```

No other function in this header changes.

---

## 7. ACT-INTERNAL-006 - empty denominator

### Q1. Impact map

Section 2.1. One direct caller, `exact_proper_crossing`, and only after `exact_crossing.hpp:319-321` has rejected an empty denominator. Transitive modules: `boolean`, `edit`, `internal`, `polygon`. The early return does not allocate and does not change the `noexcept` status (the function is not `noexcept` today, `verify.md:145`).

### Q2. Breakage and contract risk

- Empty denominator, including empty numerator and empty denominator: debug `assert(!den.mag.limbs.empty())`, then quiet NaN in every build. The measured misuse value `4.0` (bits `4616189618054758400`, `verify.md:137`) goes away.
- Empty numerator and a non-empty denominator, including a negative denominator: still `+0` (bits `0`, `verify.md:136`). Check the denominator first so this return is not skipped, and so `0/0` is the misuse path rather than `+0`.
- Defined quotients and the four tie cases stay bit-exact (`verify.md:138`). Do not change the shift, the round-to-even step, or the sign.
- `exact_proper_crossing` still returns false before the call when the denominator magnitude is empty (`:319-321`). In-range proper crossings still write the rounded point and still snap axis coordinates with `same_value` (`:329-332`). A NaN from this helper would also fail the existing `isfinite` test at `:333`, so a removed caller guard would fail closed. `0.0` could be a real origin. Quiet NaN cannot.
- No `PolygonBoolean.cpp` edit. Out-of-range endpoints still take the double fallback (`ACT-INTERNAL-004`).
- Scale: in-range crossings stay within half an ulp of the exact rational at `1e8` (`verify.md:144`). This item does not change that path.

Put `assert` before the `if`, on the runtime emptiness test, not `assert(false)`. The section 5 probe showed that shape is clean under `-Wunreachable-code` and `-Werror` with and without `NDEBUG`.

### Q3. Existing tests

No test calls `div_term_to_double` (`verify.md:186`). None asserts that an empty denominator is `4.0`. The private big-integer copies in `eps_boundary_contract.cpp` and `near_collinear_contract.cpp` are not this function (`verify.md:179-181`). Do not edit them. The 41 transitive boolean tests call `proper_crossing` with in-range points, which never enter the empty-denominator branch.

### Q4. New tests

- `TEST_CASE(DivTerm_TiesAndEmptyNumerator)` builds terms with `big_from_u64` and `pow2 = 0`. It asserts the four tie bit patterns and `+0` for an empty numerator over a negative denominator. It does not call the empty-denominator path.
- `TEST_CASE(DivTerm_EmptyDenominatorIsNan)` calls the production function with a non-empty numerator and an empty denominator. It asserts `std::isnan`. It does not lock a NaN payload. It also asserts the bits are not `4616189618054758400`, so a return of `4.0` fails even if a later edit mishandles `isnan`. Deleting the early return restores `4.0` and fails the case (`LES-POLICY-003`).
- Release `ctest` defines `NDEBUG`, so `assert` does not abort this case. A Debug `kernel_tests` run will abort inside this case; that is the debug contract. Section 10's non-`NDEBUG` probe is the check that the `assert` is present. Do not wrap the case in `#ifndef NDEBUG` and do not delete it to keep a Debug `ctest` green. The approved verification build is Release.

### Q5. Edit specification

Add includes to `nscad/src/internal/exact_crossing.hpp`. Current:

```cpp
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>
```

Replacement:

```cpp
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <vector>
```

Replace the comment and the opening of `div_term_to_double` (lines 236-241).

Current:

```cpp
// Computes num / den rounded once to nearest-even IEEE-754 double.
// Caller guarantees !den.mag.limbs.empty().
inline double div_term_to_double(const ExactTerm& num, const ExactTerm& den) {
    if (num.mag.limbs.empty()) {
        return 0.0;
    }
```

Replacement:

```cpp
// Computes num / den rounded once to nearest-even IEEE-754 double.
// Precondition: !den.mag.limbs.empty(). An empty denominator is misuse:
// debug builds assert, then every build returns quiet_NaN (not 4.0).
// An empty numerator with a non-empty denominator returns +0.
inline double div_term_to_double(const ExactTerm& num, const ExactTerm& den) {
    assert(!den.mag.limbs.empty());
    if (den.mag.limbs.empty()) {
        return std::numeric_limits<double>::quiet_NaN();
    }
    if (num.mag.limbs.empty()) {
        return 0.0;
    }
```

Leave the rest of the function, from `const bool neg = ...` through the final `return`, unchanged (current lines 242-288).

---

## 8. ACT-INTERNAL-007 - direct tests

### Q1. Impact map

The new file calls these production symbols. Their caller maps are section 2.1. Symbols and the tests that name them:

| Symbol | Case |
|---|---|
| `same_value`, `same_point` | `SameValue_NanIsNotEqual`, `SameValue_SignedZeroAndInfinity` |
| `exact_range_ok` | `ExactRangeOk_Envelope` |
| `orient_sign` | `OrientSign_EnvelopeAndCollinear` |
| `on_closed_segment`, `segments_meet` | `SegmentsMeet_ProperAndSeparated` |
| `exact_proper_crossing` | `ExactCrossing_RoundedHits` |
| `div_term_to_double`, `big_from_u64` | `DivTerm_TiesAndEmptyNumerator`, `DivTerm_EmptyDenominatorIsNan` |
| `arc_angle_tol` | `ArcAngleTol_ValidZeroAndInvalid` |
| `param_inside`, `param_before_start`, `param_after_end`, `param_on_segment`, `same_param` | `ParamBounds_StrictAndInclusive` |
| `length_reaches` | `LengthReaches_MaxCoordinate` |

`two_sum`, `two_prod`, and `grow` are callees of the det `+1` case, not direct test calls. `term_from_double`, `mul_term`, `add_term`, and `sub_term` run inside `exact_proper_crossing` and are not named by the test. After this plan their Direct count in the current index is still 0 until a later `build_index.py`. This plan does not run `build_index.py` (it writes `wiki/`).

`kernel_tests` already has `${CMAKE_CURRENT_SOURCE_DIR}/src` on the include path (`CMakeLists.txt:678-682`) and links `kernel`, which publishes `include/` and the generated `version.hpp`. The new file includes `internal/exact_orient.hpp`, `internal/exact_crossing.hpp`, and `internal/tolerance.hpp`. `exact_crossing.hpp` includes `exact_orient.hpp` from its own directory. No new include path.

### Q2. Breakage and contract risk

Tests only. They do not change signatures. They call the helpers with inputs inside the contracts being pinned:

- `orient_sign` and `segments_meet` get points that pass `exact_range_ok`, so the new debug assert does not fire.
- `exact_proper_crossing` gets in-range endpoints. Separating and parallel inputs return false and must leave the sentinel `{42, -7}` unchanged (`verify.md:139`). The test does not pass NaN endpoints (that would abort in Debug after `003`, and the false return is the caller's job in `proper_crossing`).
- Parameter cases use `len = 2 * MAX_COORDINATE` and `hypot` of that square, which are the measured lengths (`verify.md:149-153`). `param_after_end` at `t = 1 + GEOMETRIC_EPS / len` is true because `1 + eps` rounds. That is item 16 `CORRECT` (`verdict.md:344`). The test pins true. It does not pin the contradicted excess `4.859e-10` (`verify.md:213-216`). Diagonal `param_on_segment` one parameter ulp past the start edge stays true (`verify.md:153`, `K_phyp_on_out=1`). Do not invert that to false.
- `length_reaches` is not a code change. The case locks the verified inclusive threshold at `need = MAX_COORDINATE` (`verify.md:157`) by computing `need - GEOMETRIC_EPS` and `nextafter` toward 0. It does not hard-code `99999999.999999002`.

The tests do not lock unrelated behavior: no boolean topology, no trim entity placement, no `PolygonBoolean` fallback, no filter bound, no NaN payload, no `orient_sign` result on a non-finite point, no `-0` axis-snap bit (`verdict.md:289-301`, item 14, `INSUFFICIENT_EVIDENCE`).

### Q3. Existing tests

None of the existing tests is a direct call, so none locks the old NaN, `4.0`, or `ANGLE_ABS` results (`verify.md:186`). Do not delete or rewrite `eps_boundary_contract.cpp`, `near_collinear_contract.cpp`, `arc_trim_cut_distance.cpp`, `trim_cut_distance.cpp`, `extend_reach.cpp`, or `fillet_chamfer_reach.cpp`. Those remain the indirect characterization of the callers.

### Q4. New tests

The file in section 9. Case names:

- `SameValue_NanIsNotEqual` (also `008`)
- `SameValue_SignedZeroAndInfinity`
- `ExactRangeOk_Envelope`
- `OrientSign_EnvelopeAndCollinear`
- `SegmentsMeet_ProperAndSeparated`
- `ExactCrossing_RoundedHits`
- `DivTerm_TiesAndEmptyNumerator`
- `DivTerm_EmptyDenominatorIsNan` (also `006`)
- `ArcAngleTol_ValidZeroAndInvalid` (also `005`)
- `ParamBounds_StrictAndInclusive`
- `LengthReaches_MaxCoordinate`

`SegmentsMeet_ProperAndSeparated` uses the audited analytic cross `(0,0)-(4,2)` with `(0,1)-(4,1)` (`internal.md:88`) and a separated pair. `on_closed_segment` is checked on the collinear midpoint `(2,3)` of `(0,0)-(4,6)` and on `(6,9)` past that segment (`internal.md:86`). It does not assert the non-collinear inside-box case, so the collinearity precondition (item 9, `CORRECT`) is not locked as a feature.

`ExactCrossing_RoundedHits` pins two bit-exact hits from `verify.md:142`: vertical `x = 5` with horizontal `y = 7` is `(5, 7)`; `(0,0)-(MAX,0)` with `(0,1)-(MAX,-1)` is `(MAX/2, 0)`. `MAX` is `1e8`, which is an exact integer, and `MAX/2` is exact. A separating pair and a parallel pair return false and leave `{42, -7}` bit-identical.

### Q5. Edit specification

Create `nscad/tests/internal/exact_predicates.cpp` with the full source in section 9.

In `nscad/CMakeLists.txt`, replace the end of `TEST_SOURCES` (lines 669-670).

Current:

```cmake
        tests/test_determinism_audit.cpp
    )
```

Replacement:

```cmake
        tests/test_determinism_audit.cpp
        tests/internal/exact_predicates.cpp
    )
```

That list is expanded into `add_executable(kernel_tests ...)` at `CMakeLists.txt:672-674`. One insertion is enough.

---

## 9. ACT-INTERNAL-008 - Finding 1 regression pin

### Q1. Impact map

Same as `001`. The pin is a test of `same_value` and `same_point` only.

### Q2. Breakage and contract risk

The test requires the corrected contract: `same_value(NaN, 1)` is false, both argument orders, and `same_point({NaN,0},{1,0})` is false both ways (`verify.md:192-196`). It must fail on the current tree and pass after section 3. It does not document the defect as intentional. Volatile inputs stop the compiler from folding the call (`LES-POLICY-008`'s non-foldable-input rule). The test does not read `fenv`.

### Q3. Existing tests

None pins Finding 1 (`verify.md:186`, `verify.md:217`). No existing assertion is rewritten. The new case is the pin (`LES-POLICY-011`).

### Q4. New tests

`TEST_CASE(SameValue_NanIsNotEqual)` in section 9. Inputs: quiet NaN against itself, quiet NaN against `1` in both orders, `same_point` with NaN in x against `{1,0}` in both orders, `same_point` with NaN in both coordinates against itself, and two quiet payloads whose bits differ. Why it does not over-lock: it does not require a particular NaN bit pattern on output, does not require `+Inf` behavior (that is the other case), and does not call `orient_sign`.

### Q5. Edit specification

No production edit beyond section 3. The test body is `SameValue_NanIsNotEqual` in the new file below.

### 9.1 New file `nscad/tests/internal/exact_predicates.cpp`

```cpp
// Direct calls to production exact-predicate and tolerance helpers.
// ACT-INTERNAL-001, 002, 003, 005, 006, 007, 008.
#include "test_framework.h"
#include "internal/exact_orient.hpp"
#include "internal/exact_crossing.hpp"
#include "internal/tolerance.hpp"
#include "nscad/policy.hpp"

#include <bit>
#include <cmath>
#include <cstdint>
#include <limits>

using nscad::kernel::Point2D;
using nscad::kernel::policy::ANGLE_ABS;
using nscad::kernel::policy::GEOMETRIC_EPS;
using nscad::kernel::policy::MAX_COORDINATE;
namespace detail = nscad::kernel::detail;
namespace exact = nscad::kernel::detail::exact;

namespace {

std::uint64_t bits_of(double v) {
    return std::bit_cast<std::uint64_t>(v);
}

exact::ExactTerm term_from_u64(std::uint64_t mag, bool neg) {
    exact::ExactTerm t;
    t.mag = exact::big_from_u64(mag);
    t.mag.neg = neg && !t.mag.limbs.empty();
    t.pow2 = 0;
    return t;
}

} // namespace

TEST_CASE(SameValue_NanIsNotEqual) {
    volatile double nan = std::numeric_limits<double>::quiet_NaN();
    volatile double one = 1.0;
    ASSERT_FALSE(exact::same_value(nan, nan));
    ASSERT_FALSE(exact::same_value(nan, one));
    ASSERT_FALSE(exact::same_value(one, nan));

    const Point2D nan_x{nan, 0.0};
    const Point2D finite{1.0, 0.0};
    ASSERT_FALSE(exact::same_point(nan_x, finite));
    ASSERT_FALSE(exact::same_point(finite, nan_x));
    const Point2D both{nan, nan};
    ASSERT_FALSE(exact::same_point(both, both));

    const double n1 = std::bit_cast<double>(UINT64_C(0x7ff8000000000001));
    const double n2 = std::bit_cast<double>(UINT64_C(0x7ff8000000000002));
    ASSERT_TRUE(bits_of(n1) != bits_of(n2));
    ASSERT_FALSE(exact::same_value(n1, n2));
    return true;
}

TEST_CASE(SameValue_SignedZeroAndInfinity) {
    volatile double pos = 0.0;
    volatile double neg = -0.0;
    ASSERT_TRUE(exact::same_value(pos, neg));
    ASSERT_TRUE(exact::same_value(neg, pos));
    const Point2D zp{neg, neg};
    const Point2D zm{pos, pos};
    ASSERT_TRUE(exact::same_point(zp, zm));
    ASSERT_TRUE(exact::same_value(1.0, 1.0));
    ASSERT_FALSE(exact::same_value(1.0, 2.0));

    volatile double pinf = std::numeric_limits<double>::infinity();
    volatile double ninf = -std::numeric_limits<double>::infinity();
    volatile double one = 1.0;
    ASSERT_TRUE(exact::same_value(pinf, pinf));
    ASSERT_TRUE(exact::same_value(ninf, ninf));
    ASSERT_FALSE(exact::same_value(pinf, ninf));
    ASSERT_FALSE(exact::same_value(pinf, one));
    return true;
}

TEST_CASE(ExactRangeOk_Envelope) {
    const double hi = MAX_COORDINATE;
    const double tiny = std::ldexp(1.0, -400);
    ASSERT_TRUE(exact::exact_range_ok(Point2D{0.0, 0.0}));
    ASSERT_TRUE(exact::exact_range_ok(Point2D{-0.0, -0.0}));
    ASSERT_TRUE(exact::exact_range_ok(Point2D{hi, -hi}));
    ASSERT_TRUE(exact::exact_range_ok(Point2D{-hi, hi}));
    ASSERT_TRUE(exact::exact_range_ok(Point2D{tiny, 0.0}));
    ASSERT_FALSE(exact::exact_range_ok(
        Point2D{std::nextafter(hi, std::numeric_limits<double>::infinity()), 0.0}));
    ASSERT_FALSE(exact::exact_range_ok(Point2D{std::nextafter(tiny, 0.0), 0.0}));
    const double nan = std::numeric_limits<double>::quiet_NaN();
    ASSERT_FALSE(exact::exact_range_ok(Point2D{nan, 0.0}));
    ASSERT_FALSE(exact::exact_range_ok(
        Point2D{std::numeric_limits<double>::infinity(), 0.0}));
    ASSERT_FALSE(exact::exact_range_ok(
        Point2D{-std::numeric_limits<double>::infinity(), 0.0}));
    return true;
}

TEST_CASE(OrientSign_EnvelopeAndCollinear) {
    ASSERT_EQ(exact::orient_sign(Point2D{0.0, 0.0}, Point2D{1.0, 0.0}, Point2D{0.0, 1.0}), 1);
    ASSERT_EQ(exact::orient_sign(Point2D{0.0, 0.0}, Point2D{0.0, 1.0}, Point2D{1.0, 0.0}), -1);
    ASSERT_EQ(exact::orient_sign(Point2D{0.0, 0.0}, Point2D{1.0, 0.0}, Point2D{2.0, 0.0}), 0);

    const double hi = MAX_COORDINATE;
    const Point2D a{0.0, 0.0};
    const Point2D b{hi - 1.0, hi};
    const Point2D c{hi - 2.0, hi - 1.0};
    ASSERT_TRUE(exact::exact_range_ok(b));
    ASSERT_TRUE(exact::exact_range_ok(c));
    ASSERT_EQ(exact::orient_sign(a, b, c), 1);

    const double s = std::ldexp(1.0, -400);
    const Point2D bs{b.x * s, b.y * s};
    const Point2D cs{c.x * s, c.y * s};
    ASSERT_TRUE(exact::exact_range_ok(bs));
    ASSERT_TRUE(exact::exact_range_ok(cs));
    ASSERT_EQ(exact::orient_sign(Point2D{0.0, 0.0}, bs, cs), 1);
    return true;
}

TEST_CASE(SegmentsMeet_ProperAndSeparated) {
    ASSERT_TRUE(exact::on_closed_segment(Point2D{0.0, 0.0}, Point2D{4.0, 6.0}, Point2D{2.0, 3.0}));
    ASSERT_FALSE(exact::on_closed_segment(Point2D{0.0, 0.0}, Point2D{4.0, 6.0}, Point2D{6.0, 9.0}));
    ASSERT_TRUE(exact::segments_meet(Point2D{0.0, 0.0}, Point2D{4.0, 2.0},
                                     Point2D{0.0, 1.0}, Point2D{4.0, 1.0}));
    ASSERT_FALSE(exact::segments_meet(Point2D{0.0, 0.0}, Point2D{1.0, 0.0},
                                      Point2D{0.0, 2.0}, Point2D{1.0, 2.0}));
    return true;
}

TEST_CASE(ExactCrossing_RoundedHits) {
    Point2D hit{0.0, 0.0};
    ASSERT_TRUE(exact::exact_proper_crossing(Point2D{5.0, 0.0}, Point2D{5.0, 10.0},
                                             Point2D{0.0, 7.0}, Point2D{10.0, 7.0}, hit));
    ASSERT_EQ(bits_of(hit.x), bits_of(5.0));
    ASSERT_EQ(bits_of(hit.y), bits_of(7.0));

    const double hi = MAX_COORDINATE;
    ASSERT_TRUE(exact::exact_proper_crossing(Point2D{0.0, 0.0}, Point2D{hi, 0.0},
                                             Point2D{0.0, 1.0}, Point2D{hi, -1.0}, hit));
    ASSERT_EQ(bits_of(hit.x), bits_of(hi / 2.0));
    ASSERT_EQ(bits_of(hit.y), bits_of(0.0));

    Point2D sent{42.0, -7.0};
    ASSERT_FALSE(exact::exact_proper_crossing(Point2D{0.0, 0.0}, Point2D{1.0, 0.0},
                                              Point2D{3.0, 0.0}, Point2D{4.0, 0.0}, sent));
    ASSERT_EQ(bits_of(sent.x), bits_of(42.0));
    ASSERT_EQ(bits_of(sent.y), bits_of(-7.0));
    ASSERT_FALSE(exact::exact_proper_crossing(Point2D{0.0, 0.0}, Point2D{1.0, 0.0},
                                              Point2D{0.0, 1.0}, Point2D{1.0, 1.0}, sent));
    ASSERT_EQ(bits_of(sent.x), bits_of(42.0));
    ASSERT_EQ(bits_of(sent.y), bits_of(-7.0));
    return true;
}

TEST_CASE(DivTerm_TiesAndEmptyNumerator) {
    const std::uint64_t p52 = std::uint64_t{1} << 52;
    const std::uint64_t p53 = std::uint64_t{1} << 53;
    const std::uint64_t p54 = std::uint64_t{1} << 54;
    const double tie_even = exact::div_term_to_double(term_from_u64(p53 + 1u, false),
                                                      term_from_u64(p53, false));
    ASSERT_EQ(bits_of(tie_even), bits_of(1.0));
    const double tie_up = exact::div_term_to_double(term_from_u64(p53 + 3u, false),
                                                    term_from_u64(p53, false));
    ASSERT_EQ(bits_of(tie_up), bits_of(std::ldexp(1.0, -51) + 1.0));
    const double tie_two = exact::div_term_to_double(term_from_u64(p53 + 1u, false),
                                                     term_from_u64(p52, false));
    ASSERT_EQ(bits_of(tie_two), bits_of(2.0));
    const double tie_next = exact::div_term_to_double(term_from_u64(p54 + 3u, false),
                                                      term_from_u64(p54, false));
    ASSERT_EQ(bits_of(tie_next), bits_of(std::nextafter(1.0, 2.0)));

    exact::ExactTerm zero;
    const double pos0 = exact::div_term_to_double(zero, term_from_u64(1u, true));
    ASSERT_EQ(bits_of(pos0), std::uint64_t{0});
    return true;
}

TEST_CASE(DivTerm_EmptyDenominatorIsNan) {
    exact::ExactTerm empty;
    const double bad = exact::div_term_to_double(term_from_u64(1u, false), empty);
    ASSERT_TRUE(std::isnan(bad));
    // Old misuse value was 4.0 (verify.md bits 4616189618054758400).
    ASSERT_TRUE(bits_of(bad) != UINT64_C(4616189618054758400));
    return true;
}

TEST_CASE(ArcAngleTol_ValidZeroAndInvalid) {
    ASSERT_EQ(bits_of(detail::arc_angle_tol(MAX_COORDINATE)), bits_of(ANGLE_ABS));
    ASSERT_EQ(bits_of(detail::arc_angle_tol(1.0)), bits_of(GEOMETRIC_EPS));
    ASSERT_EQ(bits_of(detail::arc_angle_tol(50.0)), bits_of(GEOMETRIC_EPS / 50.0));
    const double over = std::nextafter(MAX_COORDINATE, std::numeric_limits<double>::infinity());
    ASSERT_EQ(bits_of(detail::arc_angle_tol(over)), bits_of(ANGLE_ABS));

    volatile double pos0 = 0.0;
    volatile double neg0 = -0.0;
    ASSERT_TRUE(std::isinf(detail::arc_angle_tol(pos0)) && detail::arc_angle_tol(pos0) > 0.0);
    ASSERT_TRUE(std::isinf(detail::arc_angle_tol(neg0)) && detail::arc_angle_tol(neg0) > 0.0);

    const double den = std::numeric_limits<double>::denorm_min();
    ASSERT_TRUE(std::fpclassify(den) == FP_SUBNORMAL);
    ASSERT_TRUE(std::isinf(detail::arc_angle_tol(den)) && detail::arc_angle_tol(den) > 0.0);

    volatile double neg = -1.0;
    volatile double nan = std::numeric_limits<double>::quiet_NaN();
    volatile double pinf = std::numeric_limits<double>::infinity();
    volatile double ninf = -std::numeric_limits<double>::infinity();
    ASSERT_TRUE(std::isnan(detail::arc_angle_tol(neg)));
    ASSERT_TRUE(std::isnan(detail::arc_angle_tol(nan)));
    ASSERT_TRUE(std::isnan(detail::arc_angle_tol(pinf)));
    ASSERT_TRUE(std::isnan(detail::arc_angle_tol(ninf)));
    ASSERT_TRUE(bits_of(detail::arc_angle_tol(neg)) != bits_of(ANGLE_ABS));
    return true;
}

TEST_CASE(ParamBounds_StrictAndInclusive) {
    const double len = 2.0 * MAX_COORDINATE;
    const double t_edge = GEOMETRIC_EPS / len;
    ASSERT_TRUE(detail::param_inside(0.5, len));
    ASSERT_FALSE(detail::param_inside(t_edge, len));
    ASSERT_FALSE(detail::param_inside(0.5, 0.0));
    ASSERT_FALSE(detail::param_inside(0.5, -1.0));
    ASSERT_FALSE(detail::param_before_start(-t_edge, len));
    // t = 1 + GEOMETRIC_EPS/len rounds, so the end product is above the
    // constant and param_after_end is true (verify.md:149). Do not invert it.
    ASSERT_TRUE(detail::param_after_end(1.0 + t_edge, len));
    ASSERT_TRUE(detail::param_on_segment(-t_edge, len));
    const double t_out = std::nextafter(-t_edge, -std::numeric_limits<double>::infinity());
    ASSERT_FALSE(detail::param_on_segment(t_out, len));
    const double hyp = std::hypot(len, len);
    const double t_hyp = -(GEOMETRIC_EPS / hyp);
    ASSERT_TRUE(detail::param_on_segment(t_hyp, hyp));
    const double t_hyp_out = std::nextafter(t_hyp, -std::numeric_limits<double>::infinity());
    ASSERT_TRUE(detail::param_on_segment(t_hyp_out, hyp));
    ASSERT_TRUE(detail::param_on_segment(0.5, 0.0));
    ASSERT_FALSE(detail::param_on_segment(0.5, -1.0));
    ASSERT_TRUE(detail::same_param(0.0, t_edge, len));
    ASSERT_TRUE(detail::same_param(0.0, 100.0, 0.0));
    volatile double nan = std::numeric_limits<double>::quiet_NaN();
    ASSERT_FALSE(detail::param_inside(nan, len));
    ASSERT_FALSE(detail::param_on_segment(nan, len));
    ASSERT_FALSE(detail::same_param(nan, 0.0, len));
    return true;
}

TEST_CASE(LengthReaches_MaxCoordinate) {
    const double need = MAX_COORDINATE;
    const double thr = need - GEOMETRIC_EPS;
    ASSERT_TRUE(detail::length_reaches(thr, need));
    ASSERT_FALSE(detail::length_reaches(std::nextafter(thr, 0.0), need));
    volatile double nan = std::numeric_limits<double>::quiet_NaN();
    ASSERT_FALSE(detail::length_reaches(nan, need));
    ASSERT_TRUE(detail::length_reaches(std::numeric_limits<double>::infinity(), need));
    return true;
}
```

---

## 10. Deferred ACT-INTERNAL-004

`OPEN`. Not in this plan. `proper_crossing` keeps the double parameter fallback when any endpoint fails `exact_range_ok` (`PolygonBoolean.cpp:650-670`, `verdict.md:308-323`, `verdict.md:488`). Phase 4 does not edit `PolygonBoolean.cpp`. The polygon-boolean unit owns that decision.

No other `ACT-INTERNAL` id exists. Items 13 (`term_from_double` on non-finite, `verdict.md:272-284`) and 14 (axis snap of `-0.0`, `verdict.md:289-301`) have no backlog row. Do not harden `term_from_double` and do not change the snap at `exact_crossing.hpp:329-332`.

---

## 11. Phase 4 verification

Run once after every permitted edit. Do not configure or build inside `nscad/`. Do not point `-S` at `Unlimetless/nscad`. Use POSIX `grep -En` (never `rg`). An `hc` shell may lack `rg` on `PATH`.

```text
mkdir -p /tmp/nscad-phase4-exact-predicates
BUILD=$(mktemp -d /tmp/nscad-phase4-exact-predicates/build.XXXXXX)
mkdir -p "$BUILD/tmp"
export TMPDIR="$BUILD/tmp"
cmake -S /Users/ibrahim/NSCAD_WIKI/nscad -B "$BUILD" -DCMAKE_BUILD_TYPE=Release -DNSCAD_BUILD_TESTS=ON
cmake --build "$BUILD"
ctest --test-dir "$BUILD" --output-on-failure
grep -En 'SameValue_NanIsNotEqual|SameValue_SignedZeroAndInfinity|ExactRangeOk_Envelope|OrientSign_EnvelopeAndCollinear|SegmentsMeet_ProperAndSeparated|ExactCrossing_RoundedHits|DivTerm_TiesAndEmptyNumerator|DivTerm_EmptyDenominatorIsNan|ArcAngleTol_ValidZeroAndInvalid|ParamBounds_StrictAndInclusive|LengthReaches_MaxCoordinate' "$BUILD/Testing/Temporary/LastTest.log"
```

`TMPDIR` is required because several tests call `std::filesystem::temp_directory_path()`. Keeping it under `/tmp/nscad-phase4-exact-predicates/` stops those files landing in the repo.

`ctest` includes `kernel_tests` (`CMakeLists.txt:771`) and `tolerance_literal_gate` (`:773`). The gate must pass. Record the `kernel_tests` pass count from `LastTest.log`. Do not invent a historical total. `kernel_alloc_probe_tests` runs in the same `ctest` when the build enables it. Record its result. This plan adds 11 `TEST_CASE`s to `kernel_tests`.

On the unmodified tree, `SameValue_NanIsNotEqual` fails (`same_value(NaN, 1)` is true, `verify.md:192`) and `DivTerm_EmptyDenominatorIsNan` fails (the value is `4.0`, `verify.md:137`) and `ArcAngleTol_ValidZeroAndInvalid` fails (`r = -1` is `ANGLE_ABS`, `verify.md:155`). Those cases do not exist yet. After the edits they pass, and the existing boolean, offset, and trim tests still pass.

Assert probes, header-only, after `cmake` has written `$BUILD/include/nscad/version.hpp`. Write the two sources with the editor under `/tmp/nscad-phase4-exact-predicates/`. Do not put them in the repo.

`probe_orient.cpp`: include `internal/exact_orient.hpp`, call `orient_sign` on `(0,0)`, `(1,0)`, and `(quiet_NaN, 0)`, print the `int`, return 0 when that int is `-1`, `0`, or `+1`, otherwise return 2.

`probe_div.cpp`: include `internal/exact_crossing.hpp`, call `div_term_to_double` with numerator `big_from_u64(1)` at `pow2` 0 and a default empty denominator, return 0 when `std::isnan` is true, otherwise return 2.

Compile each twice:

```text
c++ -std=c++20 -Wall -Wextra -Werror -Wunreachable-code -Wfloat-equal -ffp-contract=off \
  -I /Users/ibrahim/NSCAD_WIKI/nscad/include -I "$BUILD/include" -I /Users/ibrahim/NSCAD_WIKI/nscad/src \
  -o /tmp/nscad-phase4-exact-predicates/orient_dbg \
  /tmp/nscad-phase4-exact-predicates/probe_orient.cpp
c++ -std=c++20 -Wall -Wextra -Werror -Wunreachable-code -Wfloat-equal -ffp-contract=off -DNDEBUG -O2 \
  -I /Users/ibrahim/NSCAD_WIKI/nscad/include -I "$BUILD/include" -I /Users/ibrahim/NSCAD_WIKI/nscad/src \
  -o /tmp/nscad-phase4-exact-predicates/orient_rel \
  /tmp/nscad-phase4-exact-predicates/probe_orient.cpp
```

Use the same two flag sets for `probe_div.cpp`, outputs `div_dbg` and `div_rel`.

- `orient_dbg` and `div_dbg` must exit non-zero (abort). Exit 0 means the `assert` is missing.
- `orient_rel` must exit 0. Record the printed integer. Accept `-1`, `0`, or `+1`. Do not add it to `kernel_tests`.
- `div_rel` must exit 0 (`isnan`).

After `ctest` and the probes:

- `find /Users/ibrahim/NSCAD_WIKI/nscad -maxdepth 2 -name build -type d` prints nothing.
- `git -C /Users/ibrahim/NSCAD_WIKI status --short -- nscad` lists only the five permitted files.
- `grep -En 'Bitwise-value' nscad/src/internal/exact_orient.hpp` prints nothing.
- `grep -En 'assert\(exact_range_ok' nscad/src/internal/exact_orient.hpp` prints the new assert.
- `grep -En 'quiet_NaN' nscad/src/internal/tolerance.hpp nscad/src/internal/exact_crossing.hpp` prints both new returns.
- `grep -En 'tests/internal/exact_predicates.cpp' nscad/CMakeLists.txt` prints the new source line.

Do not report a 32-bit runtime result. These edits do not touch `size_t` paths. i386 is not required.

Cleanup of `/tmp/nscad-phase4-exact-predicates/` is Phase 4's job, after the log has been read. Do not `git commit` or `git push`.

---

## 12. Residuals left open

- `ACT-INTERNAL-004` stays `OPEN`. `PolygonBoolean.cpp:657-670` still falls back to a double parameter intersection when any endpoint fails `exact_range_ok`.
- `nscad/src/dimension/Dimension.cpp:458` is a different `same_value` with the same ordered compare. Its comment (`:456-457`) says NaN cannot occur because `validate()` refuses it (`verify.md:173`). Out of this unit. A NaN that reached it would still compare equal (`LES-POLICY-012`).
- `nscad/tests/geometry/bulge_tessellation_endpoints.cpp:15` is a file-local `same` used on finite endpoints. Not production. Not edited.
- Direct calls still absent after this plan, until a later index rebuild: `two_sum`, `two_prod`, `grow`, `BigInt::trim`, `cmp_abs`, `add_abs`, `sub_abs`, `add_signed`, `shl_bits`, `shr1_inplace`, `top_bit`, `term_from_double`, `mul_term`, `add_term`, `sub_term`. `big_from_u64` is called by the tie test. The approved parenthetical for `007` is the set section 8 names.
- `term_from_double` on NaN or Inf stays undefined for non-finite input (item 13, `verdict.md:272-284`). Production still reaches it only after `exact_range_ok`.
- Axis snap may copy a `-0.0` endpoint when `same_value(-0, +0)` is true (`exact_crossing.hpp:329-332`, item 14). `same_value` keeps that equality on purpose (item 6). Reachability stays `INSUFFICIENT_EVIDENCE`. No snap edit.
- `sub_abs(1, 2)` still wraps (`exact_crossing.hpp:75-90`). Callers still order the arguments (`verify.md:130`). Not in scope.
- Release `orient_sign` on a non-finite point is still whatever the current arithmetic returns. The debug assert is the contract. Do not document `-1` as required.
- `build_index.py` is not part of this plan. `query_index.py --tests` stays Direct `(0)` for these symbols until the index is rebuilt. The source calls are the closure for `007` and `008`.
