---
type: source
title: "Module: edit (CAD Editing (Trim, Offset, Fillet, Grip))"
description: "`Line`/`Polyline`/`Arc`/`Circle` on Trim, Extend, Offset, Fillet, Chamfer and Grip. (5 files, 2259 LOC)."
resource: "nscad/include/nscad/grip.hpp"
tags: [module, edit, nscad]
authored_by: "build_index.py"
created: "2026-12-20"
updated: "2026-12-20"
source_commit: "8fc33c5"
human_approved: false
---

<!-- AUTO-GENERATED:START -->
# Module Source Card: `edit` - CAD Editing (Trim, Offset, Fillet, Grip)

Parent: [Main Index](../../index.md) | Inventory: [codebase-inventory.md](../index/codebase-inventory.md) | Call Graph: [call-graph.md](../index/call-graph.md)

## Summary

`Line`/`Polyline`/`Arc`/`Circle` on Trim, Extend, Offset, Fillet, Chamfer and Grip.

## File & Symbol Inventory

- **Total Files**: 5 (`include/`: 1, `src/`: 4), total **2259** LOC (`nscad/include/nscad/grip.hpp:1`).
- **Depends On Modules**: [database](mod-database.md), [dimension](mod-dimension.md), [geometry](mod-geometry.md), [internal](mod-internal.md), [math](mod-math.md), [policy](mod-policy.md), [polygon](mod-polygon.md), [undo](mod-undo.md)
- **Used By Modules**: [database](mod-database.md), [selection](mod-selection.md), [snap](mod-snap.md)

| Layer | File | Lines | SHA-256 |
|---|---|---|---|
| `include` | `nscad/include/nscad/grip.hpp` | 83 | `3ac8f4e22b62668907b90d7583003d4a05b9a47bc05004e8303c2b5244d62284` |
| `src` | `nscad/src/edit/EditFillet.cpp` | 236 | `bab700b9bfb7f63df3d760adf346e8b98cfa962b2237e9e442534386cae7e5c2` |
| `src` | `nscad/src/edit/EditOffset.cpp` | 396 | `dadf9e54c2fb79cc9b65f79b0985aff94bd6092fba876e4891b1767fcd84b25a` |
| `src` | `nscad/src/edit/EditTrim.cpp` | 1003 | `9e0a6e328cc6c5b63852778a4bdcc2276fdec3a803d60b1694527bf63a8ac4d7` |
| `src` | `nscad/src/edit/Grip.cpp` | 541 | `770d8cef77e175c23f35d676a9805e8437f3d20ad887ef1e7c4d0e6540c92834` |

## Main Claims

- `struct` `nscad::kernel::(anon)::Bracket` type is defined in this module (`nscad/src/edit/EditTrim.cpp:343`).
- `struct` `nscad::kernel::(anon)::Chain` type is defined in this module (`nscad/src/edit/EditTrim.cpp:332`).
- `struct` `nscad::kernel::(anon)::ChainEdge` type is defined in this module (`nscad/src/edit/EditTrim.cpp:322`).
- `struct` `nscad::kernel::(anon)::Hit` type is defined in this module (`nscad/src/edit/EditTrim.cpp:89`).
- `struct` `nscad::kernel::(anon)::OpenCut` type is defined in this module (`nscad/src/edit/EditTrim.cpp:747`).
- `struct` `nscad::kernel::(anon)::OpenEdge` type is defined in this module (`nscad/src/edit/EditOffset.cpp:124`).
- `struct` `nscad::kernel::(anon)::OpenJoin` type is defined in this module (`nscad/src/edit/EditOffset.cpp:134`).
- `struct` `nscad::kernel::(anon)::Query` type is defined in this module (`nscad/src/edit/EditTrim.cpp:172`).
- `struct` `nscad::kernel::(anon)::Sample` type is defined in this module (`nscad/src/edit/EditTrim.cpp:358`).
- `struct` `nscad::kernel::(anon)::Written` type is defined in this module (`nscad/src/edit/EditTrim.cpp:350`).
- `struct` `nscad::kernel::GripPoint` type is defined in this module (`nscad/include/nscad/grip.hpp:42`).
- `enum` `nscad::kernel::GripRole` type is defined in this module (`nscad/include/nscad/grip.hpp:16`).
- `enum` `nscad::kernel::StretchResult` type is defined in this module (`nscad/include/nscad/grip.hpp:50`).
- `nscad::kernel::to_string` API entry (`nscad/include/nscad/grip.hpp:63`) 0 direct callers / 0 transitive (including direct) and 0 direct tests.
- `nscad::kernel::to_string` API entry (`nscad/include/nscad/grip.hpp:27`) 0 direct callers / 0 transitive (including direct) and 0 direct tests.
- The module uses the `policy::ANGLE_EPS` constant at 2 points (e.g. `nscad/src/edit/EditFillet.cpp:73`).
- The module uses the `policy::GEOMETRIC_EPS` constant at 40 points (e.g. `nscad/src/edit/EditOffset.cpp:43`).
- The module uses the `policy::MAX_COORDINATE` constant at 1 points (e.g. `nscad/src/edit/Grip.cpp:283`).
- The module uses the `policy::MIN_LEN_SQ` constant at 4 points (e.g. `nscad/src/edit/EditFillet.cpp:42`).
- The module uses the `policy::PARALLEL_REL_TOL` constant at 1 points (e.g. `nscad/src/edit/EditTrim.cpp:112`).
- Deterministic `math::acos` is called at 1 points (e.g. `nscad/src/edit/EditFillet.cpp:71`).
- Deterministic `math::atan2` is called at 8 points (e.g. `nscad/src/edit/EditFillet.cpp:132`).
- Deterministic `math::sin` is called at 1 points (e.g. `nscad/src/edit/EditFillet.cpp:83`).
- Deterministic `math::sincos` is called at 1 points (e.g. `nscad/src/edit/EditTrim.cpp:568`).
- Deterministic `math::tan` is called at 3 points (e.g. `nscad/src/edit/EditFillet.cpp:76`).

## Direct AST Test Coverage

- `nscad/tests/atomicity/alloc_commit_undo_journal.cpp`
- `nscad/tests/atomicity/alloc_copy_selection.cpp`
- `nscad/tests/atomicity/alloc_register_entity_order.cpp`
- `nscad/tests/atomicity/alloc_undo_redo_apply.cpp`
- `nscad/tests/atomicity/edit_all_or_nothing.cpp`
- `nscad/tests/atomicity/edit_guards_stretch_grip.cpp`
- `nscad/tests/atomicity/journal_before_mutate.cpp`
- `nscad/tests/atomicity/nested_transaction.cpp`
- `nscad/tests/atomicity/operation_scope.cpp`
- `nscad/tests/atomicity/rollback_and_clear.cpp`
- `nscad/tests/atomicity/transaction.cpp`
- `nscad/tests/atomicity/undo_apply.cpp`
- `nscad/tests/atomicity/undo_ring.cpp`
- `nscad/tests/atomicity/undo_stack.cpp`
- `nscad/tests/edit/edit_fillet.cpp`
- `nscad/tests/edit/edit_offset.cpp`
- `nscad/tests/edit/edit_trim.cpp`
- `nscad/tests/geometry/bulge_arc_math.cpp`
- `nscad/tests/geometry/concave_ortho_offset_notch.cpp`
- `nscad/tests/geometry/concave_ortho_placement_locks.cpp`
- *(+18 more tests; full list in [test-coverage-map.md](../index/test-coverage-map.md))*

## Related Entities and Concepts

- **Concepts**: [cad-editing-and-spatial](../concepts/cad-editing-and-spatial.md), [tolerance-policy](../concepts/tolerance-policy.md), [deterministic-math](../concepts/deterministic-math.md)
- **Entities**: [BulgeArc](../entities/bulge-arc.md), [CadBlock](../entities/cad-block.md), [CadDatabase](../entities/cad-database.md), [CadEntity](../entities/cad-entity.md), [CadLayer](../entities/cad-layer.md), [CadLinetype](../entities/cad-linetype.md), [CadTextStyle](../entities/cad-text-style.md), [Constraint](../entities/constraint.md), [DeltaOp](../entities/delta-op.md), [DimStyle](../entities/dim-style.md), [DimensionType](../entities/dimension-type.md), [EntityType](../entities/entity-type.md), [GripPoint](../entities/grip-point.md), [HatchKernel](../entities/hatch-kernel.md), [InverseDelta](../entities/inverse-delta.md), [KernelError](../entities/kernel-error.md), [OrdinateAxis](../entities/ordinate-axis.md), [Point2D](../entities/point2d.md), [Polygon2D](../entities/polygon2d.md), [Region](../entities/region.md), [SelectionSet](../entities/selection-set.md), [SemanticField](../entities/semantic-field.md), [TransactionGuard](../entities/transaction-guard.md)

<!-- AUTO-GENERATED:END -->

## Synthesis

*(No manual synthesis note yet.)*
