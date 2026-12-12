# NSCAD Kernel Action Backlog

Centralized action list distilled from approved cross-examination verdicts under `audits/<module>/<commit>/verdict.md`. Phase 4 fixes are applied directly to the local twin `NSCAD_WIKI/nscad/` (the upstream `Unlimetless/nscad` repo is not touched; `nscad/` remains read-only for audit and cross-examination agents), verified under `/tmp/`, committed, and re-indexed under the new `nscad/` commit.

Status lifecycle: `OPEN` -> `APPROVED` -> `FIXED (<commit>)` or `WONTFIX`.

## Summary

| Module | Source Commit | DEFECT | DESIGN_DECISION | TEST_GAP | Card | Verdict |
|---|---|---|---|---|---|---|
| `mod-policy` | `8b747d5-2` | 0 (2 fixed) | 4 | 0 (2 fixed) | [mod-policy.md](../wiki/sources/mod-policy.md) | [verdict.md](../audits/mod-policy/8b747d5-2/verdict.md) |

## Items

### `mod-policy` (`8b747d5-2`)

| ID | Kind | Target | Summary | Source | Status |
|---|---|---|---|---|---|
| `ACT-POLICY-001` | `DEFECT` | `nscad/include/nscad/policy.hpp:27` | `ANGLE_EPS` degree comment says `~0.000057 deg` (~995x too large; actual value is `~5.73e-8 deg`). | [verdict.md](../audits/mod-policy/8b747d5-2/verdict.md#L39) (item 15), [verify.md](../audits/mod-policy/8b747d5-2/verify.md#L136) | `FIXED (5de45e3)` |
| `ACT-POLICY-002` | `DEFECT` | `nscad/include/kernel.h:3-5` | Umbrella header prose list omits 7 included headers (`policy.hpp`, `math.hpp`, `polygon_offset.hpp`, `offset_rings.hpp`, `polygon_slice.hpp`, `leader.hpp`, `mtext.hpp`). | [verdict.md](../audits/mod-policy/8b747d5-2/verdict.md#L44) (item 19), [verify.md](../audits/mod-policy/8b747d5-2/verify.md#L141) | `FIXED (5de45e3)` |
| `ACT-POLICY-003` | `DESIGN_DECISION` | `nscad/include/nscad/policy.hpp:119-121` | `nearly_equal` uses rounded subtraction (`std::abs(a - b) <= eps`), allows same-sign and opposite-sign boundary over-acceptance up to ~0.5 ULP, and returns `false` for `(+Inf, +Inf)` / `(-Inf, -Inf)`; decide whether to keep the fast absolute rounded contract. | [verdict.md](../audits/mod-policy/8b747d5-2/verdict.md#L28) (items 5a, 22, 25b), [verify.md](../audits/mod-policy/8b747d5-2/verify.md#L148) | `OPEN` |
| `ACT-POLICY-004` | `DESIGN_DECISION` | `nscad/include/nscad/policy.hpp:194-203` | `checked_ceil_to_size` rejects all `v < 0` including `(-1, 0)` where mathematical ceil is `0` (locked by `geometry_primitives.cpp:541-546`); decide whether to keep the non-negative count-input contract. | [verdict.md](../audits/mod-policy/8b747d5-2/verdict.md#L30) (items 6, 31, C4), [verify.md](../audits/mod-policy/8b747d5-2/verify.md#L154) | `OPEN` |
| `ACT-POLICY-005` | `DESIGN_DECISION` | `nscad/include/nscad/policy.hpp:42-45` | `MIN_ARC_STEP_RAD = 0.01`, `TESSELLATION_CHORD_ERROR = 0.01`, and the 256-segment cap cannot guarantee `0.01 m` chord error on large radii (e.g., `R = 5e5 m` semicircle has `~9.41 m` sagitta); decide whether to keep the fixed segment budget and document the bound explicitly. | [verdict.md](../audits/mod-policy/8b747d5-2/verdict.md#L86) (items T8, 33), [verify.md](../audits/mod-policy/8b747d5-2/verify.md#L140) | `OPEN` |
| `ACT-POLICY-006` | `DESIGN_DECISION` | `nscad/include/nscad/policy.hpp:123-125` | `is_zero` applies default `1e-6` across heterogeneous caller quantities (lengths, area, scale factors) and returns `false` on `NaN`; decide whether to keep the single scalar helper with caller-side unit/`isfinite` responsibility or split/document contracts. | [verdict.md](../audits/mod-policy/8b747d5-2/verdict.md#L59) (item 28), [verify.md](../audits/mod-policy/8b747d5-2/verify.md#L151) | `OPEN` |
| `ACT-POLICY-007` | `TEST_GAP` | `nscad/include/nscad/policy.hpp:123-125` | `is_zero` has 0 direct AST tests in `nscad/tests/` (only transitive coverage such as `test_correctness.cpp:226-249`); decide whether to add direct boundary/NaN/Inf tests. | [verdict.md](../audits/mod-policy/8b747d5-2/verdict.md#L70) (item 38), [verify.md](../audits/mod-policy/8b747d5-2/verify.md#L162) | `FIXED (5de45e3)` |
| `ACT-POLICY-008` | `TEST_GAP` | `nscad/include/nscad/policy.hpp:236-243` | `checked_stream_size` tests (`hostile_characterization.cpp:435-479`) do not explicitly test `LLONG_MIN`, and 32-bit `SIZE_MAX` branches (`policy.hpp:174-176`, `:240`) were not executed on 64-bit host (LLONG_MIN negative-guard isolation added in c1d496b; 32-bit SIZE_MAX branches compile-checked for i386, not runtime-executed on this 64-bit host). | [verdict.md](../audits/mod-policy/8b747d5-2/verdict.md#L66) (items 11, 34, 35), [verify.md](../audits/mod-policy/8b747d5-2/verify.md#L158) | `FIXED (c1d496b)` |
