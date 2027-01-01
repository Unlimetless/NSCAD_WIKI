---
type: source
title: "Module: hatch (Hatch Boundary & Pattern Engine)"
description: "Hatch boundary loops and scanline fill generation. (3 files, 714 LOC)."
resource: "nscad/include/nscad/hatch.hpp"
tags: [module, hatch, nscad]
authored_by: "build_index.py"
created: "2026-12-30"
updated: "2026-12-30"
source_commit: "002b303"
human_approved: false
---

<!-- AUTO-GENERATED:START -->
# Module Source Card: `hatch` - Hatch Boundary & Pattern Engine

Parent: [Main Index](../../index.md) | Inventory: [codebase-inventory.md](../index/codebase-inventory.md) | Call Graph: [call-graph.md](../index/call-graph.md)

## Summary

Hatch boundary loops and scanline fill generation.

## File & Symbol Inventory

- **Total Files**: 3 (`include/`: 1, `src/`: 2), total **714** LOC (`nscad/include/nscad/hatch.hpp:1`).
- **Depends On Modules**: [boolean](mod-boolean.md), [database](mod-database.md), [geometry](mod-geometry.md), [internal](mod-internal.md), [math](mod-math.md), [policy](mod-policy.md)
- **Used By Modules**: [database](mod-database.md)

| Layer | File | Lines | SHA-256 |
|---|---|---|---|
| `include` | `nscad/include/nscad/hatch.hpp` | 162 | `b40928a853e134fce36b2ffd3935b48745c55a99f0a957d730bbbc741d5f2fa4` |
| `src` | `nscad/src/hatch/HatchEngine.cpp` | 408 | `37d0e5fb5c1d7b4f6ce8306077c40579cb72c21d86e076c285a8491e09661db1` |
| `src` | `nscad/src/hatch/HatchLoops.cpp` | 144 | `6ba105bf79efae246a0b88cf312c1ab7bb4b856b04158628e59210d9c5374a4f` |

## Main Claims

- `using` `nscad::kernel::HatchFlags` type is defined in this module (`nscad/include/nscad/hatch.hpp:27`).
- `struct` `nscad::kernel::HatchKernel` type is defined in this module (`nscad/include/nscad/hatch.hpp:58`).
- `struct` `nscad::kernel::HatchLine` type is defined in this module (`nscad/include/nscad/hatch.hpp:41`).
- `struct` `nscad::kernel::HatchPattern` type is defined in this module (`nscad/include/nscad/hatch.hpp:49`).
- `enum` `nscad::kernel::HatchPatternType` type is defined in this module (`nscad/include/nscad/hatch.hpp:34`).
- `struct` `nscad::kernel::HatchResult` type is defined in this module (`nscad/include/nscad/hatch.hpp:115`).
- `enum` `nscad::kernel::HatchRule` type is defined in this module (`nscad/include/nscad/hatch.hpp:21`).
- `struct` `nscad::kernel::HatchSegment` type is defined in this module (`nscad/include/nscad/hatch.hpp:109`).
- `class` `nscad::kernel::PatternTable` type is defined in this module (`nscad/include/nscad/hatch.hpp:94`).
- `nscad::kernel::HatchKernel::is_associative` API entry (`nscad/include/nscad/hatch.hpp:85`) 4 direct callers / 24 transitive (including direct) and 8 direct tests.
- `nscad::kernel::HatchKernel::is_solid` API entry (`nscad/include/nscad/hatch.hpp:81`) 1 direct callers / 1 transitive (including direct) and 2 direct tests.
- The module uses the `policy::GEOMETRIC_EPS` constant at 8 points (e.g. `nscad/src/hatch/HatchEngine.cpp:216`).
- The module uses the `policy::MAX_HATCH_EDGE_TESTS` constant at 1 points (e.g. `nscad/src/hatch/HatchEngine.cpp:310`).
- The module uses the `policy::MAX_HATCH_SCANLINES_PER_PATTERN_LINE` constant at 2 points (e.g. `nscad/src/hatch/HatchEngine.cpp:289`).
- The module uses the `policy::MAX_HATCH_SEGMENTS` constant at 1 points (e.g. `nscad/src/hatch/HatchEngine.cpp:356`).
- Deterministic `math::sincos` is called at 2 points (e.g. `nscad/src/hatch/HatchEngine.cpp:222`).

## Direct AST Test Coverage

- `nscad/tests/geometry/concave_ortho_placement_locks.cpp`
- `nscad/tests/geometry/hatch.cpp`
- `nscad/tests/geometry/hatch_fill_rule.cpp`
- `nscad/tests/geometry/hatch_pattern_fill.cpp`
- `nscad/tests/geometry/hatch_solid_rule_loops.cpp`
- `nscad/tests/geometry/selection_set_transforms.cpp`
- `nscad/tests/hatch/pattern_table.cpp`
- `nscad/tests/input_gate/associative_hatch_loop_cap.cpp`
- `nscad/tests/input_gate/hatch_stored_loops.cpp`
- `nscad/tests/input_gate/operation_result_errors.cpp`
- `nscad/tests/performance/allocation_failure_policy.cpp`
- `nscad/tests/performance/hatch_output_cap.cpp`
- `nscad/tests/performance/hatch_scanline_cap.cpp`
- `nscad/tests/refint/copy_selection_hatch_ids.cpp`
- `nscad/tests/refint/edit.cpp`
- `nscad/tests/refint/format.cpp`
- `nscad/tests/refint/hatch_stretch_dissociates.cpp`
- `nscad/tests/refint/remove_selection.cpp`
- `nscad/tests/test_api_characterization.cpp`
- `nscad/tests/test_includes.cpp`
- *(+2 more tests; full list in [test-coverage-map.md](../index/test-coverage-map.md))*

## Related Entities and Concepts

- **Concepts**: [cad-editing-and-spatial](../concepts/cad-editing-and-spatial.md), [polygon-boolean-csg](../concepts/polygon-boolean-csg.md), [tolerance-policy](../concepts/tolerance-policy.md)
- **Entities**: [Bounds2D](../entities/bounds2d.md), [CadEntity](../entities/cad-entity.md), [HatchKernel](../entities/hatch-kernel.md), [HatchRule](../entities/hatch-rule.md), [KernelError](../entities/kernel-error.md), [PatternTable](../entities/pattern-table.md), [Point2D](../entities/point2d.md), [Polygon2D](../entities/polygon2d.md), [Region](../entities/region.md)

<!-- AUTO-GENERATED:END -->

## Synthesis

*(No manual synthesis note yet.)*
