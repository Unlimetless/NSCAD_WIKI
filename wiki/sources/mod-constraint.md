---
type: source
title: "Modül: constraint (Closed-Form Geometric Constraint Solver)"
description: "Kapalı form (closed-form) 2B geometrik kısıt çözücü. (2 dosya, 681 LOC)."
resource: "nscad/include/nscad/constraint.hpp"
tags: [module, constraint, nscad]
authored_by: "build_index.py"
created: "2026-12-06"
updated: "2026-12-06"
source_commit: "8b747d5"
human_approved: false
---

<!-- AUTO-GENERATED:START -->
# Modül Kaynak Kartı: `constraint` — Closed-Form Geometric Constraint Solver

Üst dizin: [Ana İndeks](../../index.md) | Envanter: [codebase-inventory.md](../index/codebase-inventory.md) | Çağrı Grafiği: [call-graph.md](../index/call-graph.md)

## Özet

Kapalı form (closed-form) 2B geometrik kısıt çözücü.

## Dosya & Sembol Envanteri

- **Toplam Dosya**: 2 (`include/`: 1, `src/`: 1), toplam **681** LOC (`nscad/include/nscad/constraint.hpp:1`).
- **Bağımlı Olduğu Modüller**: [database](mod-database.md), [geometry](mod-geometry.md), [internal](mod-internal.md), [policy](mod-policy.md)
- **Bu Modülü Kullanan Modüller**: [database](mod-database.md), [undo](mod-undo.md)

| Katman | Dosya | Satır | SHA-256 |
|---|---|---|---|
| `include` | `nscad/include/nscad/constraint.hpp` | 115 | `479c5b06d61f4666d1ca4668d540fb0ed498adca21d43df98a9a26f32a0c0e1a` |
| `src` | `nscad/src/constraint/Constraint.cpp` | 566 | `e04545041d1fcddf991da96423d9195e67d5d3d53e8320a89e35425d7a267038` |

## Ana İddialar

- `struct` `nscad::kernel::Constraint` tipi bu modülde tanımlıdır (`nscad/include/nscad/constraint.hpp:46`).
- `enum` `nscad::kernel::ConstraintAnchor` tipi bu modülde tanımlıdır (`nscad/include/nscad/constraint.hpp:39`).
- `enum` `nscad::kernel::ConstraintKind` tipi bu modülde tanımlıdır (`nscad/include/nscad/constraint.hpp:17`).
- `class` `nscad::kernel::ConstraintSolver` tipi bu modülde tanımlıdır (`nscad/include/nscad/constraint.hpp:61`).
- `nscad::kernel::ConstraintSolver::constraints` API girişi (`nscad/include/nscad/constraint.hpp:107`) 7 doğrudan çağıran / 31 geçişli (doğrudan dahil) ve 1 doğrudan teste bağlıdır.
- `nscad::kernel::ConstraintSolver::clear` API girişi (`nscad/include/nscad/constraint.hpp:95`) 2 doğrudan çağıran / 2 geçişli (doğrudan dahil) ve 1 doğrudan teste bağlıdır.
- `nscad::kernel::ConstraintSolver::ConstraintSolver` API girişi (`nscad/include/nscad/constraint.hpp:65`) 0 doğrudan çağıran / 0 geçişli (doğrudan dahil) ve 0 doğrudan teste bağlıdır.
- `nscad::kernel::to_string` API girişi (`nscad/include/nscad/constraint.hpp:26`) 2 doğrudan çağıran / 9 geçişli (doğrudan dahil) ve 0 doğrudan teste bağlıdır.
- `nscad::kernel::ConstraintSolver::constraints` API girişi (`nscad/include/nscad/constraint.hpp:104`) 2 doğrudan çağıran / 8 geçişli (doğrudan dahil) ve 3 doğrudan teste bağlıdır.
- `nscad::kernel::ConstraintSolver::size` API girişi (`nscad/include/nscad/constraint.hpp:98`) 2 doğrudan çağıran / 2 geçişli (doğrudan dahil) ve 9 doğrudan teste bağlıdır.
- `nscad::kernel::ConstraintSolver::empty` API girişi (`nscad/include/nscad/constraint.hpp:101`) 0 doğrudan çağıran / 0 geçişli (doğrudan dahil) ve 2 doğrudan teste bağlıdır.
- Modül `policy::GEOMETRIC_EPS` sabitini 6 noktada kullanır (örn. `nscad/src/constraint/Constraint.cpp:132`).
- Modül `policy::MAX_CONSTRAINTS` sabitini 1 noktada kullanır (örn. `nscad/src/constraint/Constraint.cpp:529`).
- Modül `policy::MIN_LEN_SQ` sabitini 10 noktada kullanır (örn. `nscad/src/constraint/Constraint.cpp:127`).

## Doğrudan AST Test Kapsamı

- `nscad/tests/atomicity/constraint_solve_all_or_nothing.cpp`
- `nscad/tests/atomicity/solve.cpp`
- `nscad/tests/atomicity/transaction.cpp`
- `nscad/tests/atomicity/transaction_characterization.cpp`
- `nscad/tests/atomicity/undo_constraint_table.cpp`
- `nscad/tests/geometry/constraint_solver.cpp`
- `nscad/tests/input_gate/semantic_field.cpp`
- `nscad/tests/persistence/constraint_table.cpp`
- `nscad/tests/persistence/load_contract.cpp`
- `nscad/tests/refint/constraint.cpp`

## İlişkili Varlıklar ve Kavramlar

- **Kavramlar**: [constraint-solver](../concepts/constraint-solver.md), [tolerance-policy](../concepts/tolerance-policy.md)
- **Varlıklar**: [CadBlock](../entities/cad-block.md), [CadDatabase](../entities/cad-database.md), [CadEntity](../entities/cad-entity.md), [CadLayer](../entities/cad-layer.md), [CadLinetype](../entities/cad-linetype.md), [CadTextStyle](../entities/cad-text-style.md), [Constraint](../entities/constraint.md), [ConstraintKind](../entities/constraint-kind.md), [ConstraintSolver](../entities/constraint-solver.md), [DeltaOp](../entities/delta-op.md), [DimStyle](../entities/dim-style.md), [EntityType](../entities/entity-type.md), [InverseDelta](../entities/inverse-delta.md), [KernelError](../entities/kernel-error.md), [Point2D](../entities/point2d.md), [TransactionGuard](../entities/transaction-guard.md)

<!-- AUTO-GENERATED:END -->

## Sentez

*(Henüz elle sentez notu eklenmedi.)*
