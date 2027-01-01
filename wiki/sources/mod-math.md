---
type: source
title: "Module: math (Deterministic Math (fdlibm))"
description: "Platform-independent, `<= 1 ULP` deterministic trigonometry and `hypot` engine. (8 files, 1188 LOC)."
resource: "nscad/include/nscad/math.hpp"
tags: [module, math, nscad]
authored_by: "build_index.py"
created: "2026-12-30"
updated: "2026-12-30"
source_commit: "002b303"
human_approved: false
---

<!-- AUTO-GENERATED:START -->
# Module Source Card: `math` - Deterministic Math (fdlibm)

Parent: [Main Index](../../index.md) | Inventory: [codebase-inventory.md](../index/codebase-inventory.md) | Call Graph: [call-graph.md](../index/call-graph.md)

## Summary

Platform-independent, `<= 1 ULP` deterministic trigonometry and `hypot` engine.

## File & Symbol Inventory

- **Total Files**: 8 (`include/`: 1, `src/`: 7), total **1188** LOC (`nscad/include/nscad/math.hpp:1`).
- **Depends On Modules**: *(none - leaf module)*
- **Used By Modules**: [block](mod-block.md), [boolean](mod-boolean.md), [dimension](mod-dimension.md), [edit](mod-edit.md), [geometry](mod-geometry.md), [hatch](mod-hatch.md), [internal](mod-internal.md), [selection](mod-selection.md), [snap](mod-snap.md), [text](mod-text.md)

| Layer | File | Lines | SHA-256 |
|---|---|---|---|
| `include` | `nscad/include/nscad/math.hpp` | 88 | `9c09470e5dff6e0848fa885397bfde6a9d50e58ccf5cbe368cb796ce7869e1e9` |
| `src` | `nscad/src/math/Hypot.cpp` | 105 | `1f49405e5696de4547e3542ec3047351863149d224c804e2f2dddae9c2a1dbb4` |
| `src` | `nscad/src/math/TrigArc.cpp` | 122 | `65d25ef99a05653fdac3cf825f2adac943406a0c7b49c046b3ac970c8bbc30a9` |
| `src` | `nscad/src/math/TrigInverse.cpp` | 198 | `b8465d9da218a644a916a79a0ee5153bd3ac8a1f18382b84141c31dd1dfd5ad4` |
| `src` | `nscad/src/math/TrigPayneHanek.hpp` | 231 | `07298a2761ab16321a2fcef3232fd7710081bef25dd433592c90372c66307d3f` |
| `src` | `nscad/src/math/TrigReduce.hpp` | 166 | `d7759b8eba8912253ad163270974a2d9884053caba15ca58b8d914599952d3d3` |
| `src` | `nscad/src/math/TrigSinCos.cpp` | 159 | `fab5e89cfc0e4aa72a2ed9a0f61de89a3dad1ebe591aa0720185154ed0a89705` |
| `src` | `nscad/src/math/TrigTan.cpp` | 119 | `2f722ad2a50a47c2c689f5d2ce78c27f1fb98f6d96576cca1571de0f12b165f7` |

## Main Claims

- Deterministic `math::sincos` is called at 1 points (e.g. `nscad/src/math/TrigSinCos.cpp:139`).
- Exact/angle helper `two_sum` is called at 3 points (e.g. `nscad/src/math/TrigReduce.hpp:87`).

## Direct AST Test Coverage

- `nscad/tests/edit/edit_trim.cpp`
- `nscad/tests/test_includes.cpp`
- `nscad/tests/test_math_arc.cpp`
- `nscad/tests/test_math_inverse.cpp`
- `nscad/tests/test_math_migration_geometry.cpp`
- `nscad/tests/test_math_trig.cpp`

## Related Entities and Concepts

- **Concepts**: [deterministic-math](../concepts/deterministic-math.md), [tolerance-policy](../concepts/tolerance-policy.md)
- **Entities**: *(linked as entity pages are added)*

<!-- AUTO-GENERATED:END -->

<!-- LIVE-REFS-COMMIT: 002b303 -->
## Synthesis

Phase 4 implementation was applied to the local twin `nscad/` at commit `9b40265` ([plan-math.md](../../actions/plan-math.md), [backlog.md](../../actions/backlog.md): `ACT-MATH-001` .. `ACT-MATH-009`).

- Finite angles above `2^20` are handled by the Payne-Hanek `pi/2` reduction packaged in the source; the header uses only integer arithmetic and does not call `libm` `fmod`, `sin`, `cos` (`nscad/src/math/TrigPayneHanek.hpp:7-8`, `reduce_pio2_large` `nscad/src/math/TrigPayneHanek.hpp:132`, `2/pi` table `nscad/src/math/TrigPayneHanek.hpp:17-30`).
- `detail::sincos_reduced` calls `math::sincos` for `|a| <= 2^20` and makes both outputs quiet `NaN` for `+/-Inf` / `NaN`; above `2^20` it runs the chain `reduce_pio2_large`, `kernel_sin`, `kernel_cos` and `eval_quadrant` (`nscad/src/math/TrigSinCos.cpp:135-157`).
- `eval_quadrant` was moved from the anonymous namespace in `TrigSinCos.cpp` into `math::detail` and is shared by `sincos`, `sincos_deg` and `sincos_reduced` (`nscad/src/math/TrigReduce.hpp:138`, `nscad/src/math/TrigSinCos.cpp:36`, `nscad/src/math/TrigSinCos.cpp:114`, `nscad/src/math/TrigSinCos.cpp:156`).
- `detail::reduce_large_angle` does not use `std::fmod`; it is the identity for `|a| <= 2^20` and above that returns a single `double` in the range `(-pi, pi]` (`nscad/src/internal/angle_reduce.hpp:33-53`).
- The `reduce_pio2` comment was corrected: the remainder is not strictly inside `[-fl(pi/4), fl(pi/4)]`, and `509497` of the measured `1335089` reductions exceed the bound (`nscad/src/math/TrigReduce.hpp:66-71`).
- The radian/degree distinction was documented: core rotations use the radian `sincos` path, and `sin_deg` / `cos_deg` give the exact cardinal result only in the degree API (`nscad/include/nscad/math.hpp:25-29`, `nscad/include/nscad/transform2d.hpp:52-55`).
- A partial bulge with `|sweep| > 2^22` returns `NaN` and `EditTrim` calls this helper (`nscad/src/internal/partial_bulge.hpp:14-19`, `nscad/src/edit/EditTrim.cpp:636`).
- New test coverage: `MathTrig_OracleSweepToMaxRad` and `MathTrig_LibmSweepToMaxRad` (`nscad/tests/test_math_trig.cpp:235`, `nscad/tests/test_math_trig.cpp:270`), `MathMigrationGeometry_LargeAngleTruth` (`nscad/tests/test_math_migration_geometry.cpp:180`) and `PartialBulge_SweepAbove2To22IsNan` (`nscad/tests/edit/edit_trim.cpp:250`).

## Approved Audits

- `9106f00` (Phase 1 + Phase 2): [internal.md](../../audits/math/9106f00/internal.md) | [research.md](../../audits/math/9106f00/research.md) | [reproduce.md](../../audits/math/9106f00/reproduce.md) | [verify.md](../../audits/math/9106f00/verify.md) | [verdict.md](../../audits/math/9106f00/verdict.md)
