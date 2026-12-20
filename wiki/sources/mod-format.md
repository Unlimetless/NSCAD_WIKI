---
type: source
title: "Module: format (Native .nscad JSON Persistence)"
description: "Streaming `.nscad` JSON save/load and schema validation. (4 files, 2112 LOC)."
resource: "nscad/include/nscad/persistence.hpp"
tags: [module, format, nscad]
authored_by: "build_index.py"
created: "2026-12-20"
updated: "2026-12-20"
source_commit: "8fc33c5"
human_approved: false
---

<!-- AUTO-GENERATED:START -->
# Module Source Card: `format` - Native .nscad JSON Persistence

Parent: [Main Index](../../index.md) | Inventory: [codebase-inventory.md](../index/codebase-inventory.md) | Call Graph: [call-graph.md](../index/call-graph.md)

## Summary

Streaming `.nscad` JSON save/load and schema validation.

## File & Symbol Inventory

- **Total Files**: 4 (`include/`: 1, `src/`: 3), total **2112** LOC (`nscad/include/nscad/persistence.hpp:1`).
- **Depends On Modules**: [database](mod-database.md), [internal](mod-internal.md), [policy](mod-policy.md), [text](mod-text.md)
- **Used By Modules**: *(none)*

| Layer | File | Lines | SHA-256 |
|---|---|---|---|
| `include` | `nscad/include/nscad/persistence.hpp` | 151 | `dd291e56ef95f4ea712fe02bfc8559730053da665f558824cf60624bf6df4a11` |
| `src` | `nscad/src/format/AttributePersistence.cpp` | 205 | `959898175198eabbf9147e1ed38bf5c83dd4bd65b5ea7dcb2204679b763720c8` |
| `src` | `nscad/src/format/Persistence.cpp` | 1139 | `5064d63e330ad97e758a026283b55acbf1b3514e40ca6f63f430d461ffd9b02f` |
| `src` | `nscad/src/format/PersistenceEntity.cpp` | 617 | `27294f23739a6a5adb5c67985506d5994fbddb292b5bf891f75f03f7cd5bb766` |

## Main Claims

- `enum` `nscad::kernel::PersistenceError` type is defined in this module (`nscad/include/nscad/persistence.hpp:14`).
- `struct` `nscad::kernel::PersistenceResult` type is defined in this module (`nscad/include/nscad/persistence.hpp:70`).
- `nscad::kernel::PersistenceResult::operator bool` API entry (`nscad/include/nscad/persistence.hpp:75`) 0 direct callers / 0 transitive (including direct) and 0 direct tests.
- The module uses the `policy::MAX_CONSTRAINTS` constant at 1 points (e.g. `nscad/src/format/Persistence.cpp:935`).
- The module uses the `policy::MAX_DOCUMENT_BYTES` constant at 3 points (e.g. `nscad/src/format/Persistence.cpp:381`).
- The module uses the `policy::MAX_ENTITY_ID` constant at 4 points (e.g. `nscad/src/format/Persistence.cpp:338`).
- The module uses the `policy::MAX_JSON_VALUES` constant at 1 points (e.g. `nscad/src/format/Persistence.cpp:1009`).

## Direct AST Test Coverage

- `nscad/tests/alloc_probe.h`
- `nscad/tests/atomicity/alloc_copy_selection.cpp`
- `nscad/tests/atomicity/alloc_register_entity_order.cpp`
- `nscad/tests/atomicity/alloc_undo_redo_apply.cpp`
- `nscad/tests/atomicity/edit_all_or_nothing.cpp`
- `nscad/tests/atomicity/edit_guards_stretch_grip.cpp`
- `nscad/tests/atomicity/journal_before_mutate.cpp`
- `nscad/tests/atomicity/measure_refusal.cpp`
- `nscad/tests/atomicity/measure_style_conflict_refusal.cpp`
- `nscad/tests/atomicity/nested_transaction.cpp`
- `nscad/tests/atomicity/operation_scope.cpp`
- `nscad/tests/atomicity/redo_draw_order.cpp`
- `nscad/tests/atomicity/rollback_and_clear.cpp`
- `nscad/tests/atomicity/selection_edit_step.cpp`
- `nscad/tests/atomicity/solve.cpp`
- `nscad/tests/atomicity/transaction_characterization.cpp`
- `nscad/tests/atomicity/undo_apply.cpp`
- `nscad/tests/atomicity/undo_empty_history.cpp`
- `nscad/tests/geometry/dimension_entities.cpp`
- `nscad/tests/geometry/trim_span.cpp`
- *(+63 more tests; full list in [test-coverage-map.md](../index/test-coverage-map.md))*

## Related Entities and Concepts

- **Concepts**: [architecture-overview](../concepts/architecture-overview.md), [tolerance-policy](../concepts/tolerance-policy.md)
- **Entities**: [AttributeDef](../entities/attribute-def.md), [AttributeValue](../entities/attribute-value.md), [BlockNameLess](../entities/block-name-less.md), [CadBlock](../entities/cad-block.md), [CadDatabase](../entities/cad-database.md), [CadEntity](../entities/cad-entity.md), [CadLayer](../entities/cad-layer.md), [CadLinetype](../entities/cad-linetype.md), [CadTextStyle](../entities/cad-text-style.md), [Constraint](../entities/constraint.md), [ConstraintKind](../entities/constraint-kind.md), [ConstraintSolver](../entities/constraint-solver.md), [DimStyle](../entities/dim-style.md), [DimensionType](../entities/dimension-type.md), [EntityType](../entities/entity-type.md), [HatchKernel](../entities/hatch-kernel.md), [HatchRule](../entities/hatch-rule.md), [KernelError](../entities/kernel-error.md), [OrdinateAxis](../entities/ordinate-axis.md), [Point2D](../entities/point2d.md), [Polygon2D](../entities/polygon2d.md), [Region](../entities/region.md), [SemanticField](../entities/semantic-field.md), [TextHAlign](../entities/text-halign.md), [TextVAlign](../entities/text-valign.md)

<!-- AUTO-GENERATED:END -->

## Synthesis

*(No manual synthesis note yet.)*
