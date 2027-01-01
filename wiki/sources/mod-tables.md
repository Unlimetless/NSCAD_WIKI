---
type: source
title: "Module: tables (Style Tables)"
description: "Linetype, text style and dimension style symbol tables. (2 files, 303 LOC)."
resource: "nscad/include/nscad/styles.hpp"
tags: [module, tables, nscad]
authored_by: "build_index.py"
created: "2026-12-30"
updated: "2026-12-30"
source_commit: "002b303"
human_approved: false
---

<!-- AUTO-GENERATED:START -->
# Module Source Card: `tables` - Style Tables

Parent: [Main Index](../../index.md) | Inventory: [codebase-inventory.md](../index/codebase-inventory.md) | Call Graph: [call-graph.md](../index/call-graph.md)

## Summary

Linetype, text style and dimension style symbol tables.

## File & Symbol Inventory

- **Total Files**: 2 (`include/`: 1, `src/`: 1), total **303** LOC (`nscad/include/nscad/styles.hpp:1`).
- **Depends On Modules**: [database](mod-database.md), [internal](mod-internal.md), [policy](mod-policy.md)
- **Used By Modules**: [database](mod-database.md), [undo](mod-undo.md)

| Layer | File | Lines | SHA-256 |
|---|---|---|---|
| `include` | `nscad/include/nscad/styles.hpp` | 35 | `6d2e6fd7d0bd205180c45e3a1e746caeaf4c51187cec7e5155858b6f92db114b` |
| `src` | `nscad/src/tables/StyleTables.cpp` | 268 | `a11ff8bb1a328579b108378183c95c7d3b463327bdc738e49d8e6e73a072c40e` |

## Main Claims

- `struct` `nscad::kernel::CadLinetype` type is defined in this module (`nscad/include/nscad/styles.hpp:14`).
- `struct` `nscad::kernel::CadTextStyle` type is defined in this module (`nscad/include/nscad/styles.hpp:22`).

## Direct AST Test Coverage

- `nscad/tests/atomicity/alloc_register_entity_order.cpp`
- `nscad/tests/atomicity/edit_all_or_nothing.cpp`
- `nscad/tests/atomicity/measure_chain_all_or_nothing.cpp`
- `nscad/tests/atomicity/measure_refusal.cpp`
- `nscad/tests/atomicity/measure_style_conflict_refusal.cpp`
- `nscad/tests/atomicity/nested_transaction.cpp`
- `nscad/tests/atomicity/rollback_and_clear.cpp`
- `nscad/tests/atomicity/transaction.cpp`
- `nscad/tests/atomicity/undo_apply.cpp`
- `nscad/tests/geometry/dimension_entities.cpp`
- `nscad/tests/input_gate/dimension_style_contract.cpp`
- `nscad/tests/input_gate/dimension_style_fields.cpp`
- `nscad/tests/input_gate/semantic_field.cpp`
- `nscad/tests/input_gate/style_name_rule.cpp`
- `nscad/tests/input_gate/style_tables_measure_errors.cpp`
- `nscad/tests/input_gate/table_name_control_chars.cpp`
- `nscad/tests/persistence/load_corrupt_style.cpp`
- `nscad/tests/persistence/load_duplicate_names.cpp`
- `nscad/tests/persistence/load_no_drop_tables.cpp`
- `nscad/tests/persistence/load_symbol_names.cpp`
- *(+5 more tests; full list in [test-coverage-map.md](../index/test-coverage-map.md))*

## Related Entities and Concepts

- **Concepts**: [architecture-overview](../concepts/architecture-overview.md)
- **Entities**: [CadBlock](../entities/cad-block.md), [CadDatabase](../entities/cad-database.md), [CadEntity](../entities/cad-entity.md), [CadLayer](../entities/cad-layer.md), [CadLinetype](../entities/cad-linetype.md), [CadTextStyle](../entities/cad-text-style.md), [Constraint](../entities/constraint.md), [DeltaOp](../entities/delta-op.md), [DimStyle](../entities/dim-style.md), [InverseDelta](../entities/inverse-delta.md), [KernelError](../entities/kernel-error.md), [Point2D](../entities/point2d.md)

<!-- AUTO-GENERATED:END -->

## Synthesis

*(No manual synthesis note yet.)*
