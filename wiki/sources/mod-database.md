---
type: source
title: "Module: database (CadDatabase, Entities & Layers)"
description: "Main database CRUD, layer rules, draw order, validation and semantic fields. (9 files, 3627 LOC)."
resource: "nscad/include/nscad/database.hpp"
tags: [module, database, nscad]
authored_by: "build_index.py"
created: "2026-12-30"
updated: "2026-12-30"
source_commit: "002b303"
human_approved: false
---

<!-- AUTO-GENERATED:START -->
# Module Source Card: `database` - CadDatabase, Entities & Layers

Parent: [Main Index](../../index.md) | Inventory: [codebase-inventory.md](../index/codebase-inventory.md) | Call Graph: [call-graph.md](../index/call-graph.md)

## Summary

Main database CRUD, layer rules, draw order, validation and semantic fields.

## File & Symbol Inventory

- **Total Files**: 9 (`include/`: 3, `src/`: 6), total **3627** LOC (`nscad/include/nscad/database.hpp:1`).
- **Depends On Modules**: [block](mod-block.md), [constraint](mod-constraint.md), [dimension](mod-dimension.md), [edit](mod-edit.md), [geometry](mod-geometry.md), [hatch](mod-hatch.md), [internal](mod-internal.md), [policy](mod-policy.md), [selection](mod-selection.md), [tables](mod-tables.md), [text](mod-text.md), [undo](mod-undo.md)
- **Used By Modules**: [block](mod-block.md), [constraint](mod-constraint.md), [dimension](mod-dimension.md), [edit](mod-edit.md), [format](mod-format.md), [geometry](mod-geometry.md), [hatch](mod-hatch.md), [internal](mod-internal.md), [selection](mod-selection.md), [snap](mod-snap.md), [tables](mod-tables.md), [text](mod-text.md), [undo](mod-undo.md)

| Layer | File | Lines | SHA-256 |
|---|---|---|---|
| `include` | `nscad/include/nscad/database.hpp` | 962 | `ffd3b5a2e049c902d32311999d1e1ff5b0dacdf7b1278de946bb5995c9a60552` |
| `include` | `nscad/include/nscad/entities.hpp` | 564 | `21d0a2819eea94f66a035ba116fb6195b73f2e261890c2d089d4cf729a9838eb` |
| `include` | `nscad/include/nscad/semantic.hpp` | 52 | `21eee61272e30651e7dcd6325c45d60f1ddd16dcafce2e659d9be5a72e722598` |
| `src` | `nscad/src/database/CadDatabase.cpp` | 434 | `69336fcdc1420d35e229322e1d3790f3459cc893503550cec552604b4b9b0628` |
| `src` | `nscad/src/database/DatabaseBounds.cpp` | 72 | `88b8b2ccf595da0d0ecdb01fb3604ae4b0618c035441e080cfbb7d5cb03236ef` |
| `src` | `nscad/src/database/DatabaseCrud.cpp` | 320 | `8024ad5191360beef2c800c7fb4b61bd690a2ef329224b72454164a42be31030` |
| `src` | `nscad/src/database/DatabaseDrawOrder.cpp` | 149 | `c3bdebb84fc1e87f4bfc2c238d0db4457d8e96e993c89d80674e721c22905edb` |
| `src` | `nscad/src/database/DatabaseLayers.cpp` | 285 | `82bea4afd907ac69940592b6443afd577fe8bc8f1ce0b363c7280bb82c5ee603` |
| `src` | `nscad/src/database/DatabaseValidation.cpp` | 789 | `df09df8dc6ea6cde5a6c72cba26908e1397d9a438c0d4f7078b7f8f80f8203fc` |

## Main Claims

- `struct` `nscad::kernel::(anon)::HatchBake` type is defined in this module (`nscad/src/database/CadDatabase.cpp:200`).
- `struct` `nscad::kernel::(anon)::PlannedRemoval` type is defined in this module (`nscad/src/database/CadDatabase.cpp:206`).
- `struct` `nscad::kernel::ArcData` type is defined in this module (`nscad/include/nscad/entities.hpp:111`).
- `struct` `nscad::kernel::BlockNameLess` type is defined in this module (`nscad/include/nscad/entities.hpp:556`).
- `using` `nscad::kernel::BlockTable` type is defined in this module (`nscad/include/nscad/entities.hpp:560`).
- `struct` `nscad::kernel::CadBlock` type is defined in this module (`nscad/include/nscad/entities.hpp:496`).
- `struct` `nscad::kernel::CadDatabase::DefaultTables` type is defined in this module (`nscad/include/nscad/database.hpp:950`).
- `using` `nscad::kernel::CadDatabase::EntityVisitor` type is defined in this module (`nscad/include/nscad/database.hpp:723`).
- `class` `nscad::kernel::CadDatabase` type is defined in this module (`nscad/include/nscad/database.hpp:78`).
- `using` `nscad::kernel::CadEntity::Payload` type is defined in this module (`nscad/include/nscad/entities.hpp:177`).
- `struct` `nscad::kernel::CadEntity` type is defined in this module (`nscad/include/nscad/entities.hpp:176`).
- `struct` `nscad::kernel::CadLayer` type is defined in this module (`nscad/include/nscad/entities.hpp:86`).
- `struct` `nscad::kernel::CircleData` type is defined in this module (`nscad/include/nscad/entities.hpp:117`).
- `struct` `nscad::kernel::DimensionData` type is defined in this module (`nscad/include/nscad/entities.hpp:135`).
- `enum` `nscad::kernel::DimensionType` type is defined in this module (`nscad/include/nscad/entities.hpp:63`).
- `nscad::kernel::CadDatabase::clear_selection` API entry (`nscad/include/nscad/database.hpp:451`) 0 direct callers / 0 transitive (including direct) and 4 direct tests.
- `nscad::kernel::CadDatabase::set_entity_limit` API entry (`nscad/include/nscad/database.hpp:608`) 0 direct callers / 0 transitive (including direct) and 9 direct tests.
- `nscad::kernel::CadDatabase::set_resolve_budget` API entry (`nscad/include/nscad/database.hpp:736`) 0 direct callers / 0 transitive (including direct) and 5 direct tests.
- `nscad::kernel::CadDatabase::set_undo_byte_budget` API entry (`nscad/include/nscad/database.hpp:601`) 0 direct callers / 0 transitive (including direct) and 4 direct tests.
- `nscad::kernel::ordinate_value` API entry (`nscad/include/nscad/entities.hpp:77`) 3 direct callers / 13 transitive (including direct) and 0 direct tests.
- `nscad::kernel::line_weight_is_byblock` API entry (`nscad/include/nscad/entities.hpp:56`) 4 direct callers / 59 transitive (including direct) and 0 direct tests.
- `nscad::kernel::line_weight_is_bylayer` API entry (`nscad/include/nscad/entities.hpp:53`) 2 direct callers / 53 transitive (including direct) and 0 direct tests.
- `nscad::kernel::CadBlock::invalidate_bounds` API entry (`nscad/include/nscad/entities.hpp:545`) 3 direct callers / 22 transitive (including direct) and 0 direct tests.
- `nscad::kernel::CadEntity::arrow_size` API entry (`nscad/include/nscad/entities.hpp:417`) 3 direct callers / 16 transitive (including direct) and 5 direct tests.
- `nscad::kernel::CadEntity::axis_ratio` API entry (`nscad/include/nscad/entities.hpp:401`) 4 direct callers / 16 transitive (including direct) and 5 direct tests.
- `nscad::kernel::CadEntity::block_name` API entry (`nscad/include/nscad/entities.hpp:403`) 2 direct callers / 6 transitive (including direct) and 21 direct tests.
- `nscad::kernel::CadEntity::major_axis` API entry (`nscad/include/nscad/entities.hpp:399`) 4 direct callers / 16 transitive (including direct) and 6 direct tests.
- `nscad::kernel::CadEntity::text_value` API entry (`nscad/include/nscad/entities.hpp:337`) 8 direct callers / 32 transitive (including direct) and 8 direct tests.
- `nscad::kernel::CadEntity::leader_tips` API entry (`nscad/include/nscad/entities.hpp:413`) 5 direct callers / 20 transitive (including direct) and 2 direct tests.
- `nscad::kernel::CadEntity::mtext_width` API entry (`nscad/include/nscad/entities.hpp:397`) 3 direct callers / 15 transitive (including direct) and 3 direct tests.
- `nscad::kernel::CadEntity::start_angle` API entry (`nscad/include/nscad/entities.hpp:305`) 7 direct callers / 19 transitive (including direct) and 11 direct tests.
- `nscad::kernel::CadEntity::text_halign` API entry (`nscad/include/nscad/entities.hpp:377`) 7 direct callers / 30 transitive (including direct) and 4 direct tests.
- `nscad::kernel::CadEntity::text_height` API entry (`nscad/include/nscad/entities.hpp:349`) 12 direct callers / 45 transitive (including direct) and 11 direct tests.
- `nscad::kernel::CadEntity::text_valign` API entry (`nscad/include/nscad/entities.hpp:387`) 7 direct callers / 30 transitive (including direct) and 4 direct tests.
- `nscad::kernel::CadEntity::rotation_rad` API entry (`nscad/include/nscad/entities.hpp:363`) 12 direct callers / 43 transitive (including direct) and 10 direct tests.
- The module uses the `policy::ANGLE_EPS` constant at 1 points (e.g. `nscad/src/database/DatabaseValidation.cpp:75`).
- The module uses the `policy::DEFAULT_RESOLVE_BUDGET` constant at 1 points (e.g. `nscad/include/nscad/database.hpp:863`).
- The module uses the `policy::GEOMETRIC_EPS` constant at 4 points (e.g. `nscad/src/database/DatabaseValidation.cpp:210`).
- The module uses the `policy::MAX_COORDINATE` constant at 4 points (e.g. `nscad/src/database/DatabaseValidation.cpp:41`).
- The module uses the `nscad::kernel::MAX_DIM_PRECISION` constant at 1 points (e.g. `nscad/src/database/DatabaseValidation.cpp:604`).
- The module uses the `policy::MAX_ENTITIES` constant at 1 points (e.g. `nscad/include/nscad/database.hpp:898`).
- The module uses the `policy::MAX_ENTITY_ID` constant at 5 points (e.g. `nscad/src/database/DatabaseValidation.cpp:341`).
- The module uses the `policy::SCALE_EPS` constant at 2 points (e.g. `nscad/src/database/DatabaseValidation.cpp:636`).

## Direct AST Test Coverage

- `nscad/tests/alloc_probe.h`
- `nscad/tests/atomicity/alloc_commit_undo_journal.cpp`
- `nscad/tests/atomicity/alloc_copy_selection.cpp`
- `nscad/tests/atomicity/alloc_redo_draw_order.cpp`
- `nscad/tests/atomicity/alloc_register_entity_order.cpp`
- `nscad/tests/atomicity/alloc_rollback_clear.cpp`
- `nscad/tests/atomicity/alloc_undo_redo_apply.cpp`
- `nscad/tests/atomicity/block_undo.cpp`
- `nscad/tests/atomicity/clear_history.cpp`
- `nscad/tests/atomicity/constraint_solve_all_or_nothing.cpp`
- `nscad/tests/atomicity/edit_all_or_nothing.cpp`
- `nscad/tests/atomicity/edit_guards_stretch_grip.cpp`
- `nscad/tests/atomicity/journal_before_mutate.cpp`
- `nscad/tests/atomicity/measure_chain_all_or_nothing.cpp`
- `nscad/tests/atomicity/measure_refusal.cpp`
- `nscad/tests/atomicity/measure_style_conflict_refusal.cpp`
- `nscad/tests/atomicity/nested_transaction.cpp`
- `nscad/tests/atomicity/operation_scope.cpp`
- `nscad/tests/atomicity/redo_draw_order.cpp`
- `nscad/tests/atomicity/register_entity_ids.cpp`
- *(+138 more tests; full list in [test-coverage-map.md](../index/test-coverage-map.md))*

## Related Entities and Concepts

- **Concepts**: [architecture-overview](../concepts/architecture-overview.md), [tolerance-policy](../concepts/tolerance-policy.md), [cad-editing-and-spatial](../concepts/cad-editing-and-spatial.md)
- **Entities**: [AttributeValue](../entities/attribute-value.md), [BlockNameLess](../entities/block-name-less.md), [Bounds2D](../entities/bounds2d.md), [BulgeArc](../entities/bulge-arc.md), [BulgeKind](../entities/bulge-kind.md), [CadBlock](../entities/cad-block.md), [CadDatabase](../entities/cad-database.md), [CadEntity](../entities/cad-entity.md), [CadLayer](../entities/cad-layer.md), [CadLinetype](../entities/cad-linetype.md), [CadTextStyle](../entities/cad-text-style.md), [Constraint](../entities/constraint.md), [ConstraintSolver](../entities/constraint-solver.md), [DeltaOp](../entities/delta-op.md), [DimStyle](../entities/dim-style.md), [DimensionType](../entities/dimension-type.md), [EntityType](../entities/entity-type.md), [HatchKernel](../entities/hatch-kernel.md), [HatchRule](../entities/hatch-rule.md), [InverseDelta](../entities/inverse-delta.md), [KernelError](../entities/kernel-error.md), [OrdinateAxis](../entities/ordinate-axis.md), [PatternTable](../entities/pattern-table.md), [Point2D](../entities/point2d.md), [Polygon2D](../entities/polygon2d.md), [Region](../entities/region.md), [ResolveBudget](../entities/resolve-budget.md), [SelectionSet](../entities/selection-set.md), [SemanticField](../entities/semantic-field.md), [SemanticKind](../entities/semantic-kind.md), [SemanticValue](../entities/semantic-value.md), [SpatialIndex](../entities/spatial-index.md), [TextHAlign](../entities/text-halign.md), [TextVAlign](../entities/text-valign.md), [UndoStack](../entities/undo-stack.md)

<!-- AUTO-GENERATED:END -->

## Synthesis

*(No manual synthesis note yet.)*
