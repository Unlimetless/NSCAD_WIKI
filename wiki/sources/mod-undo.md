---
type: source
title: "Modül: undo (Transactions & Undo/Redo Stack)"
description: "Ters-delta işlem günlüğü ve sınırlı geri alma yığını (`UndoStack`). (4 dosya, 1463 LOC)."
resource: "nscad/include/nscad/transaction.hpp"
tags: [module, undo, nscad]
authored_by: "build_index.py"
created: "2026-12-11"
updated: "2026-12-11"
source_commit: "5de45e3"
human_approved: false
---

<!-- AUTO-GENERATED:START -->
# Modül Kaynak Kartı: `undo` — Transactions & Undo/Redo Stack

Üst dizin: [Ana İndeks](../../index.md) | Envanter: [codebase-inventory.md](../index/codebase-inventory.md) | Çağrı Grafiği: [call-graph.md](../index/call-graph.md)

## Özet

Ters-delta işlem günlüğü ve sınırlı geri alma yığını (`UndoStack`).

## Dosya & Sembol Envanteri

- **Toplam Dosya**: 4 (`include/`: 2, `src/`: 2), toplam **1463** LOC (`nscad/include/nscad/transaction.hpp:1`).
- **Bağımlı Olduğu Modüller**: [constraint](mod-constraint.md), [database](mod-database.md), [dimension](mod-dimension.md), [internal](mod-internal.md), [policy](mod-policy.md), [tables](mod-tables.md)
- **Bu Modülü Kullanan Modüller**: [block](mod-block.md), [database](mod-database.md), [edit](mod-edit.md)

| Katman | Dosya | Satır | SHA-256 |
|---|---|---|---|
| `include` | `nscad/include/nscad/transaction.hpp` | 125 | `40f5de80a5427bfca1a3e7456df6a41f8345869a98f9ca7c5285c94f8f941672` |
| `include` | `nscad/include/nscad/undo_stack.hpp` | 227 | `0d8ad5d815b7ebf7f575a06b0094ae718df3ccbe1c48c4af44477cdc73d378a4` |
| `src` | `nscad/src/undo/Transaction.cpp` | 445 | `0e86183ff9285f2e09b94f6f673142459bec6915ca8e50e606ac65e3381fdbcc` |
| `src` | `nscad/src/undo/Undo.cpp` | 666 | `daef3aa6f80f4b18741d2e4a3a5f754f19403258d14f2f0f8b0092e4df53c3a2` |

## Ana İddialar

- `struct` `nscad::kernel::CadTransaction` tipi bu modülde tanımlıdır (`nscad/include/nscad/transaction.hpp:69`).
- `enum` `nscad::kernel::DeltaOp` tipi bu modülde tanımlıdır (`nscad/include/nscad/transaction.hpp:22`).
- `struct` `nscad::kernel::InverseDelta` tipi bu modülde tanımlıdır (`nscad/include/nscad/transaction.hpp:38`).
- `struct` `nscad::kernel::ReplayPlan::Step` tipi bu modülde tanımlıdır (`nscad/src/undo/Undo.cpp:133`).
- `struct` `nscad::kernel::ReplayPlan` tipi bu modülde tanımlıdır (`nscad/src/undo/Undo.cpp:132`).
- `class` `nscad::kernel::TransactionGuard` tipi bu modülde tanımlıdır (`nscad/include/nscad/transaction.hpp:97`).
- `struct` `nscad::kernel::UndoStack::Entry` tipi bu modülde tanımlıdır (`nscad/include/nscad/undo_stack.hpp:107`).
- `class` `nscad::kernel::UndoStack::Ring` tipi bu modülde tanımlıdır (`nscad/include/nscad/undo_stack.hpp:116`).
- `class` `nscad::kernel::UndoStack` tipi bu modülde tanımlıdır (`nscad/include/nscad/undo_stack.hpp:28`).
- `nscad::kernel::TransactionGuard::TransactionGuard` API girişi (`nscad/include/nscad/transaction.hpp:107`) 0 doğrudan çağıran / 0 geçişli (doğrudan dahil) ve 0 doğrudan teste bağlıdır.
- `nscad::kernel::TransactionGuard::TransactionGuard` API girişi (`nscad/include/nscad/transaction.hpp:105`) 0 doğrudan çağıran / 0 geçişli (doğrudan dahil) ve 0 doğrudan teste bağlıdır.
- `nscad::kernel::TransactionGuard::operator=` API girişi (`nscad/include/nscad/transaction.hpp:108`) 0 doğrudan çağıran / 0 geçişli (doğrudan dahil) ve 0 doğrudan teste bağlıdır.
- `nscad::kernel::TransactionGuard::operator=` API girişi (`nscad/include/nscad/transaction.hpp:106`) 0 doğrudan çağıran / 0 geçişli (doğrudan dahil) ve 0 doğrudan teste bağlıdır.
- `nscad::kernel::UndoStack::clear_redo` API girişi (`nscad/include/nscad/undo_stack.hpp:89`) 2 doğrudan çağıran / 17 geçişli (doğrudan dahil) ve 0 doğrudan teste bağlıdır.
- `nscad::kernel::UndoStack::Ring::reset_counts` API girişi (`nscad/include/nscad/undo_stack.hpp:181`) 4 doğrudan çağıran / 28 geçişli (doğrudan dahil) ve 0 doğrudan teste bağlıdır.
- `nscad::kernel::UndoStack::Ring::back` API girişi (`nscad/include/nscad/undo_stack.hpp:152`) 1 doğrudan çağıran / 6 geçişli (doğrudan dahil) ve 0 doğrudan teste bağlıdır.
- `nscad::kernel::UndoStack::Ring::clear` API girişi (`nscad/include/nscad/undo_stack.hpp:168`) 3 doğrudan çağıran / 24 geçişli (doğrudan dahil) ve 0 doğrudan teste bağlıdır.
- `nscad::kernel::UndoStack::Ring::front` API girişi (`nscad/include/nscad/undo_stack.hpp:151`) 1 doğrudan çağıran / 21 geçişli (doğrudan dahil) ve 0 doğrudan teste bağlıdır.
- `nscad::kernel::UndoStack::Ring::prepare` API girişi (`nscad/include/nscad/undo_stack.hpp:142`) 1 doğrudan çağıran / 21 geçişli (doğrudan dahil) ve 0 doğrudan teste bağlıdır.
- `nscad::kernel::UndoStack::Ring::pop_back` API girişi (`nscad/include/nscad/undo_stack.hpp:164`) 2 doğrudan çağıran / 28 geçişli (doğrudan dahil) ve 0 doğrudan teste bağlıdır.
- `nscad::kernel::UndoStack::Ring::pop_front` API girişi (`nscad/include/nscad/undo_stack.hpp:159`) 1 doğrudan çağıran / 21 geçişli (doğrudan dahil) ve 0 doğrudan teste bağlıdır.
- `nscad::kernel::UndoStack::Ring::push_back` API girişi (`nscad/include/nscad/undo_stack.hpp:155`) 1 doğrudan çağıran / 21 geçişli (doğrudan dahil) ve 0 doğrudan teste bağlıdır.
- `nscad::kernel::UndoStack::Ring::Ring` API girişi (`nscad/include/nscad/undo_stack.hpp:123`) 0 doğrudan çağıran / 0 geçişli (doğrudan dahil) ve 0 doğrudan teste bağlıdır.
- `nscad::kernel::UndoStack::Ring::Ring` API girişi (`nscad/include/nscad/undo_stack.hpp:121`) 0 doğrudan çağıran / 0 geçişli (doğrudan dahil) ve 0 doğrudan teste bağlıdır.
- `nscad::kernel::UndoStack::Ring::Ring` API girişi (`nscad/include/nscad/undo_stack.hpp:120`) 0 doğrudan çağıran / 0 geçişli (doğrudan dahil) ve 0 doğrudan teste bağlıdır.
- `nscad::kernel::UndoStack::Ring::~Ring` API girişi (`nscad/include/nscad/undo_stack.hpp:140`) 0 doğrudan çağıran / 0 geçişli (doğrudan dahil) ve 0 doğrudan teste bağlıdır.
- `nscad::kernel::UndoStack::Ring::operator=` API girişi (`nscad/include/nscad/undo_stack.hpp:130`) 0 doğrudan çağıran / 0 geçişli (doğrudan dahil) ve 0 doğrudan teste bağlıdır.
- `nscad::kernel::UndoStack::Ring::operator=` API girişi (`nscad/include/nscad/undo_stack.hpp:122`) 0 doğrudan çağıran / 0 geçişli (doğrudan dahil) ve 0 doğrudan teste bağlıdır.
- `nscad::kernel::UndoStack::push` API girişi (`nscad/include/nscad/undo_stack.hpp:45`) 1 doğrudan çağıran / 14 geçişli (doğrudan dahil) ve 3 doğrudan teste bağlıdır.
- Modül `policy::MAX_ENTITY_ID` sabitini 1 noktada kullanır (örn. `nscad/src/undo/Undo.cpp:478`).
- Modül `policy::MAX_UNDO_BYTES` sabitini 1 noktada kullanır (örn. `nscad/include/nscad/undo_stack.hpp:36`).

## Doğrudan AST Test Kapsamı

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
- `nscad/tests/atomicity/measure_refusal.cpp`
- `nscad/tests/atomicity/measure_style_conflict_refusal.cpp`
- `nscad/tests/atomicity/nested_transaction.cpp`
- `nscad/tests/atomicity/operation_scope.cpp`
- `nscad/tests/atomicity/redo_draw_order.cpp`
- `nscad/tests/atomicity/register_entity_ids.cpp`
- `nscad/tests/atomicity/rollback_and_clear.cpp`
- `nscad/tests/atomicity/selection_edit_step.cpp`
- *(+46 ek test; tam liste [test-coverage-map.md](../index/test-coverage-map.md) içinde)*

## İlişkili Varlıklar ve Kavramlar

- **Kavramlar**: [cad-editing-and-spatial](../concepts/cad-editing-and-spatial.md), [architecture-overview](../concepts/architecture-overview.md)
- **Varlıklar**: [AttributeDef](../entities/attribute-def.md), [AttributeValue](../entities/attribute-value.md), [BlockNameLess](../entities/block-name-less.md), [CadBlock](../entities/cad-block.md), [CadDatabase](../entities/cad-database.md), [CadEntity](../entities/cad-entity.md), [CadLayer](../entities/cad-layer.md), [CadLinetype](../entities/cad-linetype.md), [CadTextStyle](../entities/cad-text-style.md), [Constraint](../entities/constraint.md), [ConstraintSolver](../entities/constraint-solver.md), [DeltaOp](../entities/delta-op.md), [DimStyle](../entities/dim-style.md), [EntityType](../entities/entity-type.md), [HatchKernel](../entities/hatch-kernel.md), [InverseDelta](../entities/inverse-delta.md), [KernelError](../entities/kernel-error.md), [Point2D](../entities/point2d.md), [Polygon2D](../entities/polygon2d.md), [Region](../entities/region.md), [SelectionSet](../entities/selection-set.md), [SemanticField](../entities/semantic-field.md), [TransactionGuard](../entities/transaction-guard.md), [UndoStack](../entities/undo-stack.md)

<!-- AUTO-GENERATED:END -->

## Sentez

*(Henüz elle sentez notu eklenmedi.)*
