---
type: source
title: "Modül: database (CadDatabase, Entities & Layers)"
description: "Ana veritabanı CRUD, katman kuralları, çizim sırası, doğrulama ve semantik alanlar. (9 dosya, 3620 LOC)."
resource: "nscad/include/nscad/database.hpp"
tags: [module, database, nscad]
authored_by: "build_index.py"
created: "2026-12-06"
updated: "2026-12-06"
source_commit: "8b747d5"
human_approved: false
---

<!-- AUTO-GENERATED:START -->
# Modül Kaynak Kartı: `database` — CadDatabase, Entities & Layers

Üst dizin: [Ana İndeks](../../index.md) | Envanter: [codebase-inventory.md](../index/codebase-inventory.md) | Çağrı Grafiği: [call-graph.md](../index/call-graph.md)

## Özet

Ana veritabanı CRUD, katman kuralları, çizim sırası, doğrulama ve semantik alanlar.

## Dosya & Sembol Envanteri

- **Toplam Dosya**: 9 (`include/`: 3, `src/`: 6), toplam **3620** LOC (`nscad/include/nscad/database.hpp:1`).
- **Bağımlı Olduğu Modüller**: [block](mod-block.md), [constraint](mod-constraint.md), [dimension](mod-dimension.md), [edit](mod-edit.md), [geometry](mod-geometry.md), [hatch](mod-hatch.md), [internal](mod-internal.md), [policy](mod-policy.md), [selection](mod-selection.md), [tables](mod-tables.md), [text](mod-text.md), [undo](mod-undo.md)
- **Bu Modülü Kullanan Modüller**: [block](mod-block.md), [constraint](mod-constraint.md), [dimension](mod-dimension.md), [edit](mod-edit.md), [format](mod-format.md), [geometry](mod-geometry.md), [hatch](mod-hatch.md), [internal](mod-internal.md), [selection](mod-selection.md), [snap](mod-snap.md), [tables](mod-tables.md), [text](mod-text.md), [undo](mod-undo.md)

| Katman | Dosya | Satır | SHA-256 |
|---|---|---|---|
| `include` | `nscad/include/nscad/database.hpp` | 960 | `f5aa2f85d92d37351f73e3d3b8b6ff7c73872d4c2a19ecb7761f1ae80fc8c617` |
| `include` | `nscad/include/nscad/entities.hpp` | 563 | `b409b7c98d9d2e80f91b26227820beb35afd3ac1cc4960903a2be3fa22687ccc` |
| `include` | `nscad/include/nscad/semantic.hpp` | 52 | `21eee61272e30651e7dcd6325c45d60f1ddd16dcafce2e659d9be5a72e722598` |
| `src` | `nscad/src/database/CadDatabase.cpp` | 434 | `69336fcdc1420d35e229322e1d3790f3459cc893503550cec552604b4b9b0628` |
| `src` | `nscad/src/database/DatabaseBounds.cpp` | 72 | `88b8b2ccf595da0d0ecdb01fb3604ae4b0618c035441e080cfbb7d5cb03236ef` |
| `src` | `nscad/src/database/DatabaseCrud.cpp` | 320 | `8024ad5191360beef2c800c7fb4b61bd690a2ef329224b72454164a42be31030` |
| `src` | `nscad/src/database/DatabaseDrawOrder.cpp` | 149 | `c3bdebb84fc1e87f4bfc2c238d0db4457d8e96e993c89d80674e721c22905edb` |
| `src` | `nscad/src/database/DatabaseLayers.cpp` | 285 | `82bea4afd907ac69940592b6443afd577fe8bc8f1ce0b363c7280bb82c5ee603` |
| `src` | `nscad/src/database/DatabaseValidation.cpp` | 785 | `9edb05991c34f8b0ec62e558c4aac41d4972b42935cc8f2f88b8147f3ba646a8` |

## Ana İddialar

- `struct` `nscad::kernel::(anon)::HatchBake` tipi bu modülde tanımlıdır (`nscad/src/database/CadDatabase.cpp:200`).
- `struct` `nscad::kernel::(anon)::PlannedRemoval` tipi bu modülde tanımlıdır (`nscad/src/database/CadDatabase.cpp:206`).
- `struct` `nscad::kernel::ArcData` tipi bu modülde tanımlıdır (`nscad/include/nscad/entities.hpp:110`).
- `struct` `nscad::kernel::BlockNameLess` tipi bu modülde tanımlıdır (`nscad/include/nscad/entities.hpp:555`).
- `using` `nscad::kernel::BlockTable` tipi bu modülde tanımlıdır (`nscad/include/nscad/entities.hpp:559`).
- `struct` `nscad::kernel::CadBlock` tipi bu modülde tanımlıdır (`nscad/include/nscad/entities.hpp:495`).
- `struct` `nscad::kernel::CadDatabase::DefaultTables` tipi bu modülde tanımlıdır (`nscad/include/nscad/database.hpp:948`).
- `using` `nscad::kernel::CadDatabase::EntityVisitor` tipi bu modülde tanımlıdır (`nscad/include/nscad/database.hpp:721`).
- `class` `nscad::kernel::CadDatabase` tipi bu modülde tanımlıdır (`nscad/include/nscad/database.hpp:77`).
- `using` `nscad::kernel::CadEntity::Payload` tipi bu modülde tanımlıdır (`nscad/include/nscad/entities.hpp:176`).
- `struct` `nscad::kernel::CadEntity` tipi bu modülde tanımlıdır (`nscad/include/nscad/entities.hpp:175`).
- `struct` `nscad::kernel::CadLayer` tipi bu modülde tanımlıdır (`nscad/include/nscad/entities.hpp:85`).
- `struct` `nscad::kernel::CircleData` tipi bu modülde tanımlıdır (`nscad/include/nscad/entities.hpp:116`).
- `struct` `nscad::kernel::DimensionData` tipi bu modülde tanımlıdır (`nscad/include/nscad/entities.hpp:134`).
- `enum` `nscad::kernel::DimensionType` tipi bu modülde tanımlıdır (`nscad/include/nscad/entities.hpp:62`).
- `nscad::kernel::CadDatabase::clear_selection` API girişi (`nscad/include/nscad/database.hpp:450`) 0 doğrudan çağıran / 0 geçişli (doğrudan dahil) ve 4 doğrudan teste bağlıdır.
- `nscad::kernel::CadDatabase::set_entity_limit` API girişi (`nscad/include/nscad/database.hpp:607`) 0 doğrudan çağıran / 0 geçişli (doğrudan dahil) ve 9 doğrudan teste bağlıdır.
- `nscad::kernel::CadDatabase::set_resolve_budget` API girişi (`nscad/include/nscad/database.hpp:734`) 0 doğrudan çağıran / 0 geçişli (doğrudan dahil) ve 5 doğrudan teste bağlıdır.
- `nscad::kernel::CadDatabase::set_undo_byte_budget` API girişi (`nscad/include/nscad/database.hpp:600`) 0 doğrudan çağıran / 0 geçişli (doğrudan dahil) ve 4 doğrudan teste bağlıdır.
- `nscad::kernel::ordinate_value` API girişi (`nscad/include/nscad/entities.hpp:76`) 3 doğrudan çağıran / 13 geçişli (doğrudan dahil) ve 0 doğrudan teste bağlıdır.
- `nscad::kernel::line_weight_is_byblock` API girişi (`nscad/include/nscad/entities.hpp:55`) 4 doğrudan çağıran / 57 geçişli (doğrudan dahil) ve 0 doğrudan teste bağlıdır.
- `nscad::kernel::line_weight_is_bylayer` API girişi (`nscad/include/nscad/entities.hpp:52`) 2 doğrudan çağıran / 51 geçişli (doğrudan dahil) ve 0 doğrudan teste bağlıdır.
- `nscad::kernel::CadBlock::invalidate_bounds` API girişi (`nscad/include/nscad/entities.hpp:544`) 3 doğrudan çağıran / 22 geçişli (doğrudan dahil) ve 0 doğrudan teste bağlıdır.
- `nscad::kernel::CadEntity::arrow_size` API girişi (`nscad/include/nscad/entities.hpp:416`) 3 doğrudan çağıran / 16 geçişli (doğrudan dahil) ve 5 doğrudan teste bağlıdır.
- `nscad::kernel::CadEntity::axis_ratio` API girişi (`nscad/include/nscad/entities.hpp:400`) 4 doğrudan çağıran / 16 geçişli (doğrudan dahil) ve 5 doğrudan teste bağlıdır.
- `nscad::kernel::CadEntity::block_name` API girişi (`nscad/include/nscad/entities.hpp:402`) 2 doğrudan çağıran / 6 geçişli (doğrudan dahil) ve 21 doğrudan teste bağlıdır.
- `nscad::kernel::CadEntity::major_axis` API girişi (`nscad/include/nscad/entities.hpp:398`) 4 doğrudan çağıran / 16 geçişli (doğrudan dahil) ve 6 doğrudan teste bağlıdır.
- `nscad::kernel::CadEntity::text_value` API girişi (`nscad/include/nscad/entities.hpp:336`) 8 doğrudan çağıran / 18 geçişli (doğrudan dahil) ve 8 doğrudan teste bağlıdır.
- `nscad::kernel::CadEntity::leader_tips` API girişi (`nscad/include/nscad/entities.hpp:412`) 5 doğrudan çağıran / 18 geçişli (doğrudan dahil) ve 2 doğrudan teste bağlıdır.
- `nscad::kernel::CadEntity::mtext_width` API girişi (`nscad/include/nscad/entities.hpp:396`) 3 doğrudan çağıran / 15 geçişli (doğrudan dahil) ve 3 doğrudan teste bağlıdır.
- `nscad::kernel::CadEntity::start_angle` API girişi (`nscad/include/nscad/entities.hpp:304`) 7 doğrudan çağıran / 19 geçişli (doğrudan dahil) ve 11 doğrudan teste bağlıdır.
- `nscad::kernel::CadEntity::text_halign` API girişi (`nscad/include/nscad/entities.hpp:376`) 7 doğrudan çağıran / 16 geçişli (doğrudan dahil) ve 4 doğrudan teste bağlıdır.
- `nscad::kernel::CadEntity::text_height` API girişi (`nscad/include/nscad/entities.hpp:348`) 12 doğrudan çağıran / 31 geçişli (doğrudan dahil) ve 11 doğrudan teste bağlıdır.
- `nscad::kernel::CadEntity::text_valign` API girişi (`nscad/include/nscad/entities.hpp:386`) 7 doğrudan çağıran / 16 geçişli (doğrudan dahil) ve 4 doğrudan teste bağlıdır.
- `nscad::kernel::CadEntity::rotation_rad` API girişi (`nscad/include/nscad/entities.hpp:362`) 12 doğrudan çağıran / 29 geçişli (doğrudan dahil) ve 10 doğrudan teste bağlıdır.
- Modül `policy::ANGLE_EPS` sabitini 1 noktada kullanır (örn. `nscad/src/database/DatabaseValidation.cpp:72`).
- Modül `policy::GEOMETRIC_EPS` sabitini 4 noktada kullanır (örn. `nscad/src/database/DatabaseValidation.cpp:207`).
- Modül `policy::MAX_COORDINATE` sabitini 4 noktada kullanır (örn. `nscad/src/database/DatabaseValidation.cpp:38`).
- Modül `policy::MAX_DIM_PRECISION` sabitini 1 noktada kullanır (örn. `nscad/src/database/DatabaseValidation.cpp:601`).
- Modül `policy::MAX_ENTITIES` sabitini 1 noktada kullanır (örn. `nscad/include/nscad/database.hpp:896`).
- Modül `policy::MAX_ENTITY_ID` sabitini 5 noktada kullanır (örn. `nscad/src/database/DatabaseValidation.cpp:338`).
- Modül `policy::MIN_LEN_SQ` sabitini 1 noktada kullanır (örn. `nscad/src/database/DatabaseValidation.cpp:193`).

## Doğrudan AST Test Kapsamı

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
- *(+137 ek test; tam liste [test-coverage-map.md](../index/test-coverage-map.md) içinde)*

## İlişkili Varlıklar ve Kavramlar

- **Kavramlar**: [architecture-overview](../concepts/architecture-overview.md), [tolerance-policy](../concepts/tolerance-policy.md), [cad-editing-and-spatial](../concepts/cad-editing-and-spatial.md)
- **Varlıklar**: [AttributeValue](../entities/attribute-value.md), [BlockNameLess](../entities/block-name-less.md), [Bounds2D](../entities/bounds2d.md), [BulgeArc](../entities/bulge-arc.md), [BulgeKind](../entities/bulge-kind.md), [CadBlock](../entities/cad-block.md), [CadDatabase](../entities/cad-database.md), [CadEntity](../entities/cad-entity.md), [CadLayer](../entities/cad-layer.md), [CadLinetype](../entities/cad-linetype.md), [CadTextStyle](../entities/cad-text-style.md), [Constraint](../entities/constraint.md), [ConstraintSolver](../entities/constraint-solver.md), [DeltaOp](../entities/delta-op.md), [DimStyle](../entities/dim-style.md), [DimensionType](../entities/dimension-type.md), [EntityType](../entities/entity-type.md), [HatchKernel](../entities/hatch-kernel.md), [HatchRule](../entities/hatch-rule.md), [InverseDelta](../entities/inverse-delta.md), [KernelError](../entities/kernel-error.md), [OrdinateAxis](../entities/ordinate-axis.md), [PatternTable](../entities/pattern-table.md), [Point2D](../entities/point2d.md), [Polygon2D](../entities/polygon2d.md), [Region](../entities/region.md), [ResolveBudget](../entities/resolve-budget.md), [SelectionSet](../entities/selection-set.md), [SemanticField](../entities/semantic-field.md), [SemanticKind](../entities/semantic-kind.md), [SemanticValue](../entities/semantic-value.md), [SpatialIndex](../entities/spatial-index.md), [TextHAlign](../entities/text-halign.md), [TextVAlign](../entities/text-valign.md), [UndoStack](../entities/undo-stack.md)

<!-- AUTO-GENERATED:END -->

## Sentez

*(Henüz elle sentez notu eklenmedi.)*
