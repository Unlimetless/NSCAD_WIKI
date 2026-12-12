---
type: source
title: "Modül: edit (CAD Editing (Trim, Offset, Fillet, Grip))"
description: "`Line`/`Polyline`/`Arc`/`Circle` üzerinde Trim, Extend, Offset, Fillet, Chamfer ve Grip. (5 dosya, 2258 LOC)."
resource: "nscad/include/nscad/grip.hpp"
tags: [module, edit, nscad]
authored_by: "build_index.py"
created: "2026-12-11"
updated: "2026-12-11"
source_commit: "c1d496b"
human_approved: false
---

<!-- AUTO-GENERATED:START -->
# Modül Kaynak Kartı: `edit` — CAD Editing (Trim, Offset, Fillet, Grip)

Üst dizin: [Ana İndeks](../../index.md) | Envanter: [codebase-inventory.md](../index/codebase-inventory.md) | Çağrı Grafiği: [call-graph.md](../index/call-graph.md)

## Özet

`Line`/`Polyline`/`Arc`/`Circle` üzerinde Trim, Extend, Offset, Fillet, Chamfer ve Grip.

## Dosya & Sembol Envanteri

- **Toplam Dosya**: 5 (`include/`: 1, `src/`: 4), toplam **2258** LOC (`nscad/include/nscad/grip.hpp:1`).
- **Bağımlı Olduğu Modüller**: [database](mod-database.md), [dimension](mod-dimension.md), [geometry](mod-geometry.md), [internal](mod-internal.md), [math](mod-math.md), [policy](mod-policy.md), [polygon](mod-polygon.md), [undo](mod-undo.md)
- **Bu Modülü Kullanan Modüller**: [database](mod-database.md), [selection](mod-selection.md), [snap](mod-snap.md)

| Katman | Dosya | Satır | SHA-256 |
|---|---|---|---|
| `include` | `nscad/include/nscad/grip.hpp` | 83 | `3ac8f4e22b62668907b90d7583003d4a05b9a47bc05004e8303c2b5244d62284` |
| `src` | `nscad/src/edit/EditFillet.cpp` | 236 | `bab700b9bfb7f63df3d760adf346e8b98cfa962b2237e9e442534386cae7e5c2` |
| `src` | `nscad/src/edit/EditOffset.cpp` | 396 | `dadf9e54c2fb79cc9b65f79b0985aff94bd6092fba876e4891b1767fcd84b25a` |
| `src` | `nscad/src/edit/EditTrim.cpp` | 1002 | `8d84f23983513678a4c9660e9f8967b7d438b9d10ffe0376593f409cfc3a3dd3` |
| `src` | `nscad/src/edit/Grip.cpp` | 541 | `26f53703299c8d259caa0f6f8e30fe4ed8409a1383d3728b7f45f6b6c1905c7f` |

## Ana İddialar

- `struct` `nscad::kernel::(anon)::Bracket` tipi bu modülde tanımlıdır (`nscad/src/edit/EditTrim.cpp:342`).
- `struct` `nscad::kernel::(anon)::Chain` tipi bu modülde tanımlıdır (`nscad/src/edit/EditTrim.cpp:331`).
- `struct` `nscad::kernel::(anon)::ChainEdge` tipi bu modülde tanımlıdır (`nscad/src/edit/EditTrim.cpp:321`).
- `struct` `nscad::kernel::(anon)::Hit` tipi bu modülde tanımlıdır (`nscad/src/edit/EditTrim.cpp:88`).
- `struct` `nscad::kernel::(anon)::OpenCut` tipi bu modülde tanımlıdır (`nscad/src/edit/EditTrim.cpp:746`).
- `struct` `nscad::kernel::(anon)::OpenEdge` tipi bu modülde tanımlıdır (`nscad/src/edit/EditOffset.cpp:124`).
- `struct` `nscad::kernel::(anon)::OpenJoin` tipi bu modülde tanımlıdır (`nscad/src/edit/EditOffset.cpp:134`).
- `struct` `nscad::kernel::(anon)::Query` tipi bu modülde tanımlıdır (`nscad/src/edit/EditTrim.cpp:171`).
- `struct` `nscad::kernel::(anon)::Sample` tipi bu modülde tanımlıdır (`nscad/src/edit/EditTrim.cpp:357`).
- `struct` `nscad::kernel::(anon)::Written` tipi bu modülde tanımlıdır (`nscad/src/edit/EditTrim.cpp:349`).
- `struct` `nscad::kernel::GripPoint` tipi bu modülde tanımlıdır (`nscad/include/nscad/grip.hpp:42`).
- `enum` `nscad::kernel::GripRole` tipi bu modülde tanımlıdır (`nscad/include/nscad/grip.hpp:16`).
- `enum` `nscad::kernel::StretchResult` tipi bu modülde tanımlıdır (`nscad/include/nscad/grip.hpp:50`).
- `nscad::kernel::to_string` API girişi (`nscad/include/nscad/grip.hpp:63`) 0 doğrudan çağıran / 0 geçişli (doğrudan dahil) ve 0 doğrudan teste bağlıdır.
- `nscad::kernel::to_string` API girişi (`nscad/include/nscad/grip.hpp:27`) 0 doğrudan çağıran / 0 geçişli (doğrudan dahil) ve 0 doğrudan teste bağlıdır.
- Modül `policy::ANGLE_EPS` sabitini 2 noktada kullanır (örn. `nscad/src/edit/EditFillet.cpp:73`).
- Modül `policy::GEOMETRIC_EPS` sabitini 40 noktada kullanır (örn. `nscad/src/edit/EditOffset.cpp:43`).
- Modül `policy::MAX_COORDINATE` sabitini 1 noktada kullanır (örn. `nscad/src/edit/Grip.cpp:283`).
- Modül `policy::MIN_LEN_SQ` sabitini 4 noktada kullanır (örn. `nscad/src/edit/EditFillet.cpp:42`).
- Modül `policy::PARALLEL_REL_TOL` sabitini 1 noktada kullanır (örn. `nscad/src/edit/EditTrim.cpp:111`).
- Deterministik `math::acos` 1 noktada çağrılır (örn. `nscad/src/edit/EditFillet.cpp:71`).
- Deterministik `math::atan2` 8 noktada çağrılır (örn. `nscad/src/edit/EditFillet.cpp:132`).
- Deterministik `math::sin` 1 noktada çağrılır (örn. `nscad/src/edit/EditFillet.cpp:83`).
- Deterministik `math::sincos` 4 noktada çağrılır (örn. `nscad/src/edit/EditTrim.cpp:567`).
- Deterministik `math::tan` 4 noktada çağrılır (örn. `nscad/src/edit/EditFillet.cpp:76`).
- Exact/açı yardımcısı `reduce_large_angle` 3 noktada çağrılır (örn. `nscad/src/edit/Grip.cpp:68`).

## Doğrudan AST Test Kapsamı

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
- *(+18 ek test; tam liste [test-coverage-map.md](../index/test-coverage-map.md) içinde)*

## İlişkili Varlıklar ve Kavramlar

- **Kavramlar**: [cad-editing-and-spatial](../concepts/cad-editing-and-spatial.md), [tolerance-policy](../concepts/tolerance-policy.md), [deterministic-math](../concepts/deterministic-math.md)
- **Varlıklar**: [BulgeArc](../entities/bulge-arc.md), [CadBlock](../entities/cad-block.md), [CadDatabase](../entities/cad-database.md), [CadEntity](../entities/cad-entity.md), [CadLayer](../entities/cad-layer.md), [CadLinetype](../entities/cad-linetype.md), [CadTextStyle](../entities/cad-text-style.md), [Constraint](../entities/constraint.md), [DeltaOp](../entities/delta-op.md), [DimStyle](../entities/dim-style.md), [DimensionType](../entities/dimension-type.md), [EntityType](../entities/entity-type.md), [GripPoint](../entities/grip-point.md), [HatchKernel](../entities/hatch-kernel.md), [InverseDelta](../entities/inverse-delta.md), [KernelError](../entities/kernel-error.md), [OrdinateAxis](../entities/ordinate-axis.md), [Point2D](../entities/point2d.md), [Polygon2D](../entities/polygon2d.md), [Region](../entities/region.md), [SelectionSet](../entities/selection-set.md), [SemanticField](../entities/semantic-field.md), [TransactionGuard](../entities/transaction-guard.md)

<!-- AUTO-GENERATED:END -->

## Sentez

*(Henüz elle sentez notu eklenmedi.)*
