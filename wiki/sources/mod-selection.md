---
type: source
title: "Modül: selection (SelectionSet & SpatialIndex (R-Tree))"
description: "Seçim kümeleri, toplu dönüşümler ve Guttman kuadratik R-Tree indeksi. (4 dosya, 1558 LOC)."
resource: "nscad/include/nscad/selection.hpp"
tags: [module, selection, nscad]
authored_by: "build_index.py"
created: "2026-12-11"
updated: "2026-12-11"
source_commit: "5de45e3"
human_approved: false
---

<!-- AUTO-GENERATED:START -->
# Modül Kaynak Kartı: `selection` — SelectionSet & SpatialIndex (R-Tree)

Üst dizin: [Ana İndeks](../../index.md) | Envanter: [codebase-inventory.md](../index/codebase-inventory.md) | Çağrı Grafiği: [call-graph.md](../index/call-graph.md)

## Özet

Seçim kümeleri, toplu dönüşümler ve Guttman kuadratik R-Tree indeksi.

## Dosya & Sembol Envanteri

- **Toplam Dosya**: 4 (`include/`: 2, `src/`: 2), toplam **1558** LOC (`nscad/include/nscad/selection.hpp:1`).
- **Bağımlı Olduğu Modüller**: [database](mod-database.md), [edit](mod-edit.md), [geometry](mod-geometry.md), [internal](mod-internal.md), [math](mod-math.md), [policy](mod-policy.md)
- **Bu Modülü Kullanan Modüller**: [database](mod-database.md)

| Katman | Dosya | Satır | SHA-256 |
|---|---|---|---|
| `include` | `nscad/include/nscad/selection.hpp` | 81 | `ef209960baae7e0b2c503a3d0bcf68dd24feb0da1e32983de878a473bc03a293` |
| `include` | `nscad/include/nscad/spatial_index.hpp` | 83 | `ba8216e1da0648e749084ac9b8a64ccac2c3544533e35730bc8bd31464fc3bb2` |
| `src` | `nscad/src/selection/Selection.cpp` | 808 | `26313e5d314ab05b9ebd61f202ca6d01b00467f0735f50a45f42181efec5ed88` |
| `src` | `nscad/src/selection/SpatialIndex.cpp` | 586 | `a34b0c65f5318a779ebc2b2d56f53fd6be4163d41e539b46493e599efe11179b` |

## Ana İddialar

- `struct` `nscad::kernel::(anon)::InvariantResult` tipi bu modülde tanımlıdır (`nscad/src/selection/SpatialIndex.cpp:451`).
- `enum` `nscad::kernel::(anon)::RemoveStatus` tipi bu modülde tanımlıdır (`nscad/src/selection/SpatialIndex.cpp:221`).
- `struct` `nscad::kernel::Node::Entry` tipi bu modülde tanımlıdır (`nscad/src/selection/SpatialIndex.cpp:36`).
- `struct` `nscad::kernel::Node` tipi bu modülde tanımlıdır (`nscad/src/selection/SpatialIndex.cpp:32`).
- `class` `nscad::kernel::SelectionSet` tipi bu modülde tanımlıdır (`nscad/include/nscad/selection.hpp:24`).
- `class` `nscad::kernel::SpatialIndex` tipi bu modülde tanımlıdır (`nscad/include/nscad/spatial_index.hpp:16`).
- `nscad::kernel::SelectionSet::SelectionSet` API girişi (`nscad/include/nscad/selection.hpp:26`) 0 doğrudan çağıran / 0 geçişli (doğrudan dahil) ve 0 doğrudan teste bağlıdır.
- `nscad::kernel::SpatialIndex::SpatialIndex` API girişi (`nscad/include/nscad/spatial_index.hpp:27`) 0 doğrudan çağıran / 0 geçişli (doğrudan dahil) ve 0 doğrudan teste bağlıdır.
- `nscad::kernel::SpatialIndex::operator=` API girişi (`nscad/include/nscad/spatial_index.hpp:28`) 0 doğrudan çağıran / 0 geçişli (doğrudan dahil) ve 0 doğrudan teste bağlıdır.
- `nscad::kernel::SelectionSet::size` API girişi (`nscad/include/nscad/selection.hpp:44`) 0 doğrudan çağıran / 0 geçişli (doğrudan dahil) ve 9 doğrudan teste bağlıdır.
- `nscad::kernel::SelectionSet::empty` API girişi (`nscad/include/nscad/selection.hpp:47`) 4 doğrudan çağıran / 4 geçişli (doğrudan dahil) ve 6 doğrudan teste bağlıdır.
- `nscad::kernel::SpatialIndex::size` API girişi (`nscad/include/nscad/spatial_index.hpp:50`) 0 doğrudan çağıran / 0 geçişli (doğrudan dahil) ve 2 doğrudan teste bağlıdır.
- `nscad::kernel::SpatialIndex::empty` API girişi (`nscad/include/nscad/spatial_index.hpp:53`) 0 doğrudan çağıran / 0 geçişli (doğrudan dahil) ve 2 doğrudan teste bağlıdır.
- Modül `policy::AREA_EPS` sabitini 2 noktada kullanır (örn. `nscad/src/selection/SpatialIndex.cpp:141`).
- Modül `policy::GEOMETRIC_EPS` sabitini 1 noktada kullanır (örn. `nscad/src/selection/Selection.cpp:693`).
- Modül `policy::MAX_COORDINATE` sabitini 6 noktada kullanır (örn. `nscad/src/selection/Selection.cpp:180`).
- Modül `policy::MIN_LEN_SQ` sabitini 1 noktada kullanır (örn. `nscad/src/selection/Selection.cpp:470`).
- Modül `policy::PARALLEL_REL_TOL` sabitini 1 noktada kullanır (örn. `nscad/src/selection/Selection.cpp:420`).
- Deterministik `math::atan2` 3 noktada çağrılır (örn. `nscad/src/selection/Selection.cpp:425`).
- Deterministik `math::hypot` 3 noktada çağrılır (örn. `nscad/src/selection/Selection.cpp:413`).
- Deterministik `math::sincos` 1 noktada çağrılır (örn. `nscad/src/selection/Selection.cpp:428`).

## Doğrudan AST Test Kapsamı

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
- *(+10 ek test; tam liste [test-coverage-map.md](../index/test-coverage-map.md) içinde)*

## İlişkili Varlıklar ve Kavramlar

- **Kavramlar**: [cad-editing-and-spatial](../concepts/cad-editing-and-spatial.md), [architecture-overview](../concepts/architecture-overview.md)
- **Varlıklar**: [Bounds2D](../entities/bounds2d.md), [CadDatabase](../entities/cad-database.md), [CadEntity](../entities/cad-entity.md), [DimensionType](../entities/dimension-type.md), [EntityType](../entities/entity-type.md), [GripPoint](../entities/grip-point.md), [HatchKernel](../entities/hatch-kernel.md), [KernelError](../entities/kernel-error.md), [Point2D](../entities/point2d.md), [Polygon2D](../entities/polygon2d.md), [Region](../entities/region.md), [SelectionSet](../entities/selection-set.md), [SemanticField](../entities/semantic-field.md), [SemanticKind](../entities/semantic-kind.md), [SemanticValue](../entities/semantic-value.md), [SpatialIndex](../entities/spatial-index.md), [TransactionGuard](../entities/transaction-guard.md), [Transform2D](../entities/transform2d.md)

<!-- AUTO-GENERATED:END -->

## Sentez

*(Henüz elle sentez notu eklenmedi.)*
