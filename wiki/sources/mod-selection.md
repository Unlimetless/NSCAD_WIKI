---
type: source
title: "Module: selection (SelectionSet & SpatialIndex (R-Tree))"
description: "Selection sets, batch transformations and Guttman quadratic R-Tree index. (4 files, 1556 LOC)."
resource: "nscad/include/nscad/selection.hpp"
tags: [module, selection, nscad]
authored_by: "build_index.py"
created: "2026-12-30"
updated: "2026-12-30"
source_commit: "002b303"
human_approved: false
---

<!-- AUTO-GENERATED:START -->
# Module Source Card: `selection` - SelectionSet & SpatialIndex (R-Tree)

Parent: [Main Index](../../index.md) | Inventory: [codebase-inventory.md](../index/codebase-inventory.md) | Call Graph: [call-graph.md](../index/call-graph.md)

## Summary

Selection sets, batch transformations and Guttman quadratic R-Tree index.

## File & Symbol Inventory

- **Total Files**: 4 (`include/`: 2, `src/`: 2), total **1556** LOC (`nscad/include/nscad/selection.hpp:1`).
- **Depends On Modules**: [database](mod-database.md), [edit](mod-edit.md), [geometry](mod-geometry.md), [internal](mod-internal.md), [math](mod-math.md), [policy](mod-policy.md)
- **Used By Modules**: [database](mod-database.md)

| Layer | File | Lines | SHA-256 |
|---|---|---|---|
| `include` | `nscad/include/nscad/selection.hpp` | 81 | `ef209960baae7e0b2c503a3d0bcf68dd24feb0da1e32983de878a473bc03a293` |
| `include` | `nscad/include/nscad/spatial_index.hpp` | 86 | `5d66e5ddb3d606fb25b894f6380521eb3aaf05a7c45a33089cb53f89e130cdd7` |
| `src` | `nscad/src/selection/Selection.cpp` | 800 | `9d03c80ef74e01ca1fa94ea615a953a72347f27b4372fb45df8a79e541496098` |
| `src` | `nscad/src/selection/SpatialIndex.cpp` | 589 | `c86023c1e0a8bce4d5a99ed51b9195c3407b8b8cd62d317dbd11191f693e6a7b` |

## Main Claims

- `struct` `nscad::kernel::(anon)::InvariantResult` type is defined in this module (`nscad/src/selection/SpatialIndex.cpp:452`).
- `enum` `nscad::kernel::(anon)::RemoveStatus` type is defined in this module (`nscad/src/selection/SpatialIndex.cpp:222`).
- `struct` `nscad::kernel::Node::Entry` type is defined in this module (`nscad/src/selection/SpatialIndex.cpp:37`).
- `struct` `nscad::kernel::Node` type is defined in this module (`nscad/src/selection/SpatialIndex.cpp:33`).
- `class` `nscad::kernel::SelectionSet` type is defined in this module (`nscad/include/nscad/selection.hpp:24`).
- `class` `nscad::kernel::SpatialIndex` type is defined in this module (`nscad/include/nscad/spatial_index.hpp:16`).
- `nscad::kernel::SelectionSet::SelectionSet` API entry (`nscad/include/nscad/selection.hpp:26`) 0 direct callers / 0 transitive (including direct) and 0 direct tests.
- `nscad::kernel::SpatialIndex::SpatialIndex` API entry (`nscad/include/nscad/spatial_index.hpp:29`) 0 direct callers / 0 transitive (including direct) and 0 direct tests.
- `nscad::kernel::SpatialIndex::operator=` API entry (`nscad/include/nscad/spatial_index.hpp:30`) 0 direct callers / 0 transitive (including direct) and 0 direct tests.
- `nscad::kernel::SelectionSet::size` API entry (`nscad/include/nscad/selection.hpp:44`) 0 direct callers / 0 transitive (including direct) and 9 direct tests.
- `nscad::kernel::SelectionSet::empty` API entry (`nscad/include/nscad/selection.hpp:47`) 4 direct callers / 4 transitive (including direct) and 6 direct tests.
- `nscad::kernel::SpatialIndex::size` API entry (`nscad/include/nscad/spatial_index.hpp:52`) 0 direct callers / 0 transitive (including direct) and 2 direct tests.
- `nscad::kernel::SpatialIndex::empty` API entry (`nscad/include/nscad/spatial_index.hpp:55`) 0 direct callers / 0 transitive (including direct) and 2 direct tests.
- The module defines the `SpatialIndex::AREA_EPS` constant (`nscad/include/nscad/spatial_index.hpp:21`); with 2 direct uses across the kernel (e.g. `nscad/src/selection/SpatialIndex.cpp:142`).
- The module uses the `policy::MAX_COORDINATE` constant at 6 points (e.g. `nscad/src/selection/Selection.cpp:180`).
- The module uses the `policy::MIN_LEN_SQ` constant at 1 points (e.g. `nscad/src/selection/Selection.cpp:465`).
- The module uses the `policy::PARALLEL_REL_TOL` constant at 1 points (e.g. `nscad/src/selection/Selection.cpp:415`).
- Deterministic `math::atan2` is called at 3 points (e.g. `nscad/src/selection/Selection.cpp:420`).
- Deterministic `math::hypot` is called at 3 points (e.g. `nscad/src/selection/Selection.cpp:408`).
- Deterministic `math::sincos` is called at 1 points (e.g. `nscad/src/selection/Selection.cpp:423`).

## Direct AST Test Coverage

- `nscad/tests/atomicity/alloc_copy_selection.cpp`
- `nscad/tests/atomicity/alloc_rollback_clear.cpp`
- `nscad/tests/atomicity/alloc_undo_redo_apply.cpp`
- `nscad/tests/atomicity/edit_all_or_nothing.cpp`
- `nscad/tests/atomicity/operation_scope.cpp`
- `nscad/tests/atomicity/rollback_and_clear.cpp`
- `nscad/tests/atomicity/selection_edit_step.cpp`
- `nscad/tests/atomicity/transaction.cpp`
- `nscad/tests/atomicity/transaction_characterization.cpp`
- `nscad/tests/geometry/bulge_arc_math.cpp`
- `nscad/tests/geometry/dimension_text_angle.cpp`
- `nscad/tests/geometry/hatch.cpp`
- `nscad/tests/geometry/selection_insert_contract.cpp`
- `nscad/tests/geometry/selection_set_transforms.cpp`
- `nscad/tests/geometry/spatial_index_queries.cpp`
- `nscad/tests/input_gate/edit_api_errors.cpp`
- `nscad/tests/input_gate/hatch_loop_simplicity.cpp`
- `nscad/tests/input_gate/polyline_bulge_rule.cpp`
- `nscad/tests/input_gate/semantic_field.cpp`
- `nscad/tests/performance/selection_membership.cpp`
- *(+10 more tests; full list in [test-coverage-map.md](../index/test-coverage-map.md))*

## Related Entities and Concepts

- **Concepts**: [cad-editing-and-spatial](../concepts/cad-editing-and-spatial.md), [architecture-overview](../concepts/architecture-overview.md)
- **Entities**: [Bounds2D](../entities/bounds2d.md), [CadDatabase](../entities/cad-database.md), [CadEntity](../entities/cad-entity.md), [DimensionType](../entities/dimension-type.md), [EntityType](../entities/entity-type.md), [GripPoint](../entities/grip-point.md), [HatchKernel](../entities/hatch-kernel.md), [KernelError](../entities/kernel-error.md), [Point2D](../entities/point2d.md), [Polygon2D](../entities/polygon2d.md), [Region](../entities/region.md), [SelectionSet](../entities/selection-set.md), [SemanticField](../entities/semantic-field.md), [SemanticKind](../entities/semantic-kind.md), [SemanticValue](../entities/semantic-value.md), [SpatialIndex](../entities/spatial-index.md), [TransactionGuard](../entities/transaction-guard.md), [Transform2D](../entities/transform2d.md)

<!-- AUTO-GENERATED:END -->

## Synthesis

*(No manual synthesis note yet.)*
