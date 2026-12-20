---
type: source
title: "Module: hatch (Hatch Boundary & Pattern Engine)"
description: "Hatch boundary loops and scanline fill generation. (3 files, 719 LOC)."
resource: "nscad/include/nscad/hatch.hpp"
tags: [module, hatch, nscad]
authored_by: "build_index.py"
created: "2026-12-20"
updated: "2026-12-20"
source_commit: "335f131"
human_approved: false
---

<!-- AUTO-GENERATED:START -->
# Module Source Card: `hatch` - Hatch Boundary & Pattern Engine

Parent: [Main Index](../../index.md) | Inventory: [codebase-inventory.md](../index/codebase-inventory.md) | Call Graph: [call-graph.md](../index/call-graph.md)

## Summary

Hatch boundary loops and scanline fill generation.

## File & Symbol Inventory

- **Total Files**: 3 (`include/`: 1, `src/`: 2), total **719** LOC (`nscad/include/nscad/hatch.hpp:1`).
- **Depends On Modules**: [boolean](mod-boolean.md), [database](mod-database.md), [geometry](mod-geometry.md), [internal](mod-internal.md), [math](mod-math.md), [policy](mod-policy.md)
- **Used By Modules**: [database](mod-database.md)

| Layer | File | Lines | SHA-256 |
|---|---|---|---|
| `include` | `nscad/include/nscad/hatch.hpp` | 164 | `b626fc0497fb34fd3c77b7512fdc3dd69ea021f252a95056d9caac4c25ab07f6` |
| `src` | `nscad/src/hatch/HatchEngine.cpp` | 411 | `b529a2e3e3dd46de5b353ca04061f106de872f4db75e47f8aad4840dbe8a1894` |
| `src` | `nscad/src/hatch/HatchLoops.cpp` | 144 | `94dbd81b56684662cd01669317f767b0263a606a00953623de44b55d5c2b69a3` |

## Main Claims

- `using` `nscad::kernel::HatchFlags` type is defined in this module (`nscad/include/nscad/hatch.hpp:26`).
- `struct` `nscad::kernel::HatchKernel` type is defined in this module (`nscad/include/nscad/hatch.hpp:57`).
- `struct` `nscad::kernel::HatchLine` type is defined in this module (`nscad/include/nscad/hatch.hpp:40`).
- `struct` `nscad::kernel::HatchPattern` type is defined in this module (`nscad/include/nscad/hatch.hpp:48`).
- `enum` `nscad::kernel::HatchPatternType` type is defined in this module (`nscad/include/nscad/hatch.hpp:33`).
- `struct` `nscad::kernel::HatchResult` type is defined in this module (`nscad/include/nscad/hatch.hpp:114`).
- `enum` `nscad::kernel::HatchRule` type is defined in this module (`nscad/include/nscad/hatch.hpp:20`).
- `struct` `nscad::kernel::HatchSegment` type is defined in this module (`nscad/include/nscad/hatch.hpp:108`).
- `class` `nscad::kernel::PatternTable` type is defined in this module (`nscad/include/nscad/hatch.hpp:93`).
- `nscad::kernel::HatchKernel::is_associative` API entry (`nscad/include/nscad/hatch.hpp:84`) 4 direct callers / 24 transitive (including direct) and 8 direct tests.
- `nscad::kernel::HatchKernel::is_solid` API entry (`nscad/include/nscad/hatch.hpp:80`) 1 direct callers / 1 transitive (including direct) and 2 direct tests.
- `nscad::kernel::PatternTable::instance` API entry (`nscad/include/nscad/hatch.hpp:95`) 1 direct callers / 48 transitive (including direct) and 1 direct tests.
- The module uses the `policy::GEOMETRIC_EPS` constant at 10 points (e.g. `nscad/include/nscad/hatch.hpp:160`).
- The module uses the `policy::MAX_HATCH_EDGE_TESTS` constant at 1 points (e.g. `nscad/src/hatch/HatchEngine.cpp:313`).
- The module uses the `policy::MAX_HATCH_SCANLINES_PER_PATTERN_LINE` constant at 2 points (e.g. `nscad/src/hatch/HatchEngine.cpp:292`).
- The module uses the `policy::MAX_HATCH_SEGMENTS` constant at 1 points (e.g. `nscad/src/hatch/HatchEngine.cpp:359`).
- Deterministic `math::sincos` is called at 2 points (e.g. `nscad/src/hatch/HatchEngine.cpp:225`).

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
