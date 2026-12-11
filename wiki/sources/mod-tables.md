---
type: source
title: "Modül: tables (Style Tables)"
description: "Çizgi tipleri, metin stilleri ve ölçülendirme stilleri sembol tabloları. (2 dosya, 302 LOC)."
resource: "nscad/include/nscad/styles.hpp"
tags: [module, tables, nscad]
authored_by: "build_index.py"
created: "2026-12-11"
updated: "2026-12-11"
source_commit: "5de45e3"
human_approved: false
---

<!-- AUTO-GENERATED:START -->
# Modül Kaynak Kartı: `tables` — Style Tables

Üst dizin: [Ana İndeks](../../index.md) | Envanter: [codebase-inventory.md](../index/codebase-inventory.md) | Çağrı Grafiği: [call-graph.md](../index/call-graph.md)

## Özet

Çizgi tipleri, metin stilleri ve ölçülendirme stilleri sembol tabloları.

## Dosya & Sembol Envanteri

- **Toplam Dosya**: 2 (`include/`: 1, `src/`: 1), toplam **302** LOC (`nscad/include/nscad/styles.hpp:1`).
- **Bağımlı Olduğu Modüller**: [database](mod-database.md), [internal](mod-internal.md)
- **Bu Modülü Kullanan Modüller**: [database](mod-database.md), [undo](mod-undo.md)

| Katman | Dosya | Satır | SHA-256 |
|---|---|---|---|
| `include` | `nscad/include/nscad/styles.hpp` | 35 | `6d2e6fd7d0bd205180c45e3a1e746caeaf4c51187cec7e5155858b6f92db114b` |
| `src` | `nscad/src/tables/StyleTables.cpp` | 267 | `fc0a1942652c81a40444d451991d03ad04510c50cdcf2e50626b1a6c4bdd9859` |

## Ana İddialar

- `struct` `nscad::kernel::CadLinetype` tipi bu modülde tanımlıdır (`nscad/include/nscad/styles.hpp:14`).
- `struct` `nscad::kernel::CadTextStyle` tipi bu modülde tanımlıdır (`nscad/include/nscad/styles.hpp:22`).

## Doğrudan AST Test Kapsamı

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
- *(+5 ek test; tam liste [test-coverage-map.md](../index/test-coverage-map.md) içinde)*

## İlişkili Varlıklar ve Kavramlar

- **Kavramlar**: [architecture-overview](../concepts/architecture-overview.md)
- **Varlıklar**: [CadBlock](../entities/cad-block.md), [CadDatabase](../entities/cad-database.md), [CadEntity](../entities/cad-entity.md), [CadLayer](../entities/cad-layer.md), [CadLinetype](../entities/cad-linetype.md), [CadTextStyle](../entities/cad-text-style.md), [Constraint](../entities/constraint.md), [DeltaOp](../entities/delta-op.md), [DimStyle](../entities/dim-style.md), [InverseDelta](../entities/inverse-delta.md), [KernelError](../entities/kernel-error.md), [Point2D](../entities/point2d.md)

<!-- AUTO-GENERATED:END -->

## Sentez

*(Henüz elle sentez notu eklenmedi.)*
