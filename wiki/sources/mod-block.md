---
type: source
title: "Module: block (Blocks, Insert & Attributes)"
description: "Block definitions, hierarchical resolution (`BlockResolve`), transformation and attributes. (5 files, 1246 LOC)."
resource: "nscad/include/nscad/attribute.hpp"
tags: [module, block, nscad]
authored_by: "build_index.py"
created: "2026-12-25"
updated: "2026-12-25"
source_commit: "be05970"
human_approved: false
---

<!-- AUTO-GENERATED:START -->
# Module Source Card: `block` - Blocks, Insert & Attributes

Parent: [Main Index](../../index.md) | Inventory: [codebase-inventory.md](../index/codebase-inventory.md) | Call Graph: [call-graph.md](../index/call-graph.md)

## Summary

Block definitions, hierarchical resolution (`BlockResolve`), transformation and attributes.

## File & Symbol Inventory

- **Total Files**: 5 (`include/`: 1, `src/`: 4), total **1246** LOC (`nscad/include/nscad/attribute.hpp:1`).
- **Depends On Modules**: [database](mod-database.md), [dimension](mod-dimension.md), [geometry](mod-geometry.md), [internal](mod-internal.md), [math](mod-math.md), [policy](mod-policy.md), [undo](mod-undo.md)
- **Used By Modules**: [database](mod-database.md), [internal](mod-internal.md)

| Layer | File | Lines | SHA-256 |
|---|---|---|---|
| `include` | `nscad/include/nscad/attribute.hpp` | 75 | `491306ed9f1ccbdc6ad08eff723fc6331995afb687383bc8754d2fd89be6c2e0` |
| `src` | `nscad/src/block/Attribute.cpp` | 240 | `fda6ea63160f303fd6219269bd378f97519f753664ce402e8fee72ed15ea3e28` |
| `src` | `nscad/src/block/BlockApi.cpp` | 410 | `a1847b8e19447ab48f96df4b2d80977cffed7ef6f4af4713fe674cb66111b601` |
| `src` | `nscad/src/block/BlockMath.cpp` | 306 | `90a83d950c6fe8ae6209d30a2f41d6649d3ee8f4995de39d41db1a9120b676ba` |
| `src` | `nscad/src/block/BlockResolve.cpp` | 215 | `62037d30bb98ba088031d0d72190066f5b2f6559fadb3f0bc4d24c98da057349` |

## Main Claims

- `struct` `nscad::kernel::AttributeDef` type is defined in this module (`nscad/include/nscad/attribute.hpp:29`).
- `struct` `nscad::kernel::AttributeValue` type is defined in this module (`nscad/include/nscad/attribute.hpp:49`).
- `struct` `nscad::kernel::detail::Svd2D` type is defined in this module (`nscad/src/block/BlockMath.cpp:20`).
- The module uses the `policy::ANGLE_EPS` constant at 2 points (e.g. `nscad/src/block/BlockMath.cpp:193`).
- The module uses the `policy::GEOMETRIC_EPS` constant at 3 points (e.g. `nscad/src/block/BlockMath.cpp:59`).
- The module uses the `policy::MAX_ENTITY_ID` constant at 4 points (e.g. `nscad/src/block/Attribute.cpp:30`).
- The module uses the `policy::PARALLEL_REL_TOL` constant at 2 points (e.g. `nscad/src/block/BlockMath.cpp:79`).
- The module uses the `policy::UNDERFLOW_EPS` constant at 1 points (e.g. `nscad/src/block/BlockMath.cpp:53`).
- Deterministic `math::atan2` is called at 3 points (e.g. `nscad/src/block/BlockMath.cpp:106`).
- Deterministic `math::hypot` is called at 3 points (e.g. `nscad/src/block/BlockMath.cpp:64`).

## Direct AST Test Coverage

- `nscad/tests/atomicity/alloc_copy_selection.cpp`
- `nscad/tests/atomicity/alloc_redo_draw_order.cpp`
- `nscad/tests/atomicity/alloc_register_entity_order.cpp`
- `nscad/tests/atomicity/alloc_rollback_clear.cpp`
- `nscad/tests/atomicity/alloc_undo_redo_apply.cpp`
- `nscad/tests/atomicity/block_undo.cpp`
- `nscad/tests/atomicity/nested_transaction.cpp`
- `nscad/tests/atomicity/redo_draw_order.cpp`
- `nscad/tests/atomicity/rollback_and_clear.cpp`
- `nscad/tests/atomicity/selection_edit_step.cpp`
- `nscad/tests/atomicity/transaction.cpp`
- `nscad/tests/atomicity/transaction_characterization.cpp`
- `nscad/tests/atomicity/undo_apply.cpp`
- `nscad/tests/geometry/attribute_explode_metrics.cpp`
- `nscad/tests/geometry/attribute_explode_to_text.cpp`
- `nscad/tests/geometry/block_resolve_semantics.cpp`
- `nscad/tests/geometry/block_transform_parity.cpp`
- `nscad/tests/geometry/block_transform_shapes.cpp`
- `nscad/tests/geometry/bulge_arc_math.cpp`
- `nscad/tests/geometry/constraint_solver.cpp`
- *(+49 more tests; full list in [test-coverage-map.md](../index/test-coverage-map.md))*

## Related Entities and Concepts

- **Concepts**: [architecture-overview](../concepts/architecture-overview.md), [deterministic-math](../concepts/deterministic-math.md)
- **Entities**: [AttributeDef](../entities/attribute-def.md), [AttributeValue](../entities/attribute-value.md), [BlockNameLess](../entities/block-name-less.md), [Bounds2D](../entities/bounds2d.md), [CadBlock](../entities/cad-block.md), [CadDatabase](../entities/cad-database.md), [CadEntity](../entities/cad-entity.md), [CadLayer](../entities/cad-layer.md), [CadLinetype](../entities/cad-linetype.md), [CadTextStyle](../entities/cad-text-style.md), [Constraint](../entities/constraint.md), [DeltaOp](../entities/delta-op.md), [DimStyle](../entities/dim-style.md), [DimensionType](../entities/dimension-type.md), [EntityType](../entities/entity-type.md), [HatchKernel](../entities/hatch-kernel.md), [InverseDelta](../entities/inverse-delta.md), [KernelError](../entities/kernel-error.md), [OrdinateAxis](../entities/ordinate-axis.md), [Point2D](../entities/point2d.md), [Polygon2D](../entities/polygon2d.md), [Region](../entities/region.md), [ResolveBudget](../entities/resolve-budget.md), [SemanticField](../entities/semantic-field.md), [TextHAlign](../entities/text-halign.md), [TextVAlign](../entities/text-valign.md), [Transform2D](../entities/transform2d.md)

<!-- AUTO-GENERATED:END -->

## Synthesis

*(No manual synthesis note yet.)*
