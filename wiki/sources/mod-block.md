---
type: source
title: "Modül: block (Blocks, Insert & Attributes)"
description: "Blok tanımları, hiyerarşik çözümleme (`BlockResolve`), dönüşüm ve öznitelikler. (5 dosya, 1246 LOC)."
resource: "nscad/include/nscad/attribute.hpp"
tags: [module, block, nscad]
authored_by: "build_index.py"
created: "2026-12-06"
updated: "2026-12-06"
source_commit: "8b747d5"
human_approved: false
---

<!-- AUTO-GENERATED:START -->
# Modül Kaynak Kartı: `block` — Blocks, Insert & Attributes

Üst dizin: [Ana İndeks](../../index.md) | Envanter: [codebase-inventory.md](../index/codebase-inventory.md) | Çağrı Grafiği: [call-graph.md](../index/call-graph.md)

## Özet

Blok tanımları, hiyerarşik çözümleme (`BlockResolve`), dönüşüm ve öznitelikler.

## Dosya & Sembol Envanteri

- **Toplam Dosya**: 5 (`include/`: 1, `src/`: 4), toplam **1246** LOC (`nscad/include/nscad/attribute.hpp:1`).
- **Bağımlı Olduğu Modüller**: [database](mod-database.md), [dimension](mod-dimension.md), [geometry](mod-geometry.md), [internal](mod-internal.md), [math](mod-math.md), [policy](mod-policy.md), [undo](mod-undo.md)
- **Bu Modülü Kullanan Modüller**: [database](mod-database.md), [internal](mod-internal.md)

| Katman | Dosya | Satır | SHA-256 |
|---|---|---|---|
| `include` | `nscad/include/nscad/attribute.hpp` | 75 | `491306ed9f1ccbdc6ad08eff723fc6331995afb687383bc8754d2fd89be6c2e0` |
| `src` | `nscad/src/block/Attribute.cpp` | 240 | `fda6ea63160f303fd6219269bd378f97519f753664ce402e8fee72ed15ea3e28` |
| `src` | `nscad/src/block/BlockApi.cpp` | 410 | `a1847b8e19447ab48f96df4b2d80977cffed7ef6f4af4713fe674cb66111b601` |
| `src` | `nscad/src/block/BlockMath.cpp` | 306 | `f197eae8f761b4a7086a4efb39c45e0c6b34caef39c9efb341473ca7c1b8f9fb` |
| `src` | `nscad/src/block/BlockResolve.cpp` | 215 | `62037d30bb98ba088031d0d72190066f5b2f6559fadb3f0bc4d24c98da057349` |

## Ana İddialar

- `struct` `nscad::kernel::AttributeDef` tipi bu modülde tanımlıdır (`nscad/include/nscad/attribute.hpp:29`).
- `struct` `nscad::kernel::AttributeValue` tipi bu modülde tanımlıdır (`nscad/include/nscad/attribute.hpp:49`).
- `struct` `nscad::kernel::detail::Svd2D` tipi bu modülde tanımlıdır (`nscad/src/block/BlockMath.cpp:20`).
- Modül `policy::ANGLE_EPS` sabitini 2 noktada kullanır (örn. `nscad/src/block/BlockMath.cpp:193`).
- Modül `policy::GEOMETRIC_EPS` sabitini 3 noktada kullanır (örn. `nscad/src/block/BlockMath.cpp:59`).
- Modül `policy::MAX_ENTITY_ID` sabitini 4 noktada kullanır (örn. `nscad/src/block/Attribute.cpp:30`).
- Modül `policy::PARALLEL_REL_TOL` sabitini 2 noktada kullanır (örn. `nscad/src/block/BlockMath.cpp:79`).
- Modül `policy::UNDERFLOW_EPS` sabitini 1 noktada kullanır (örn. `nscad/src/block/BlockMath.cpp:53`).
- Deterministik `math::atan2` 3 noktada çağrılır (örn. `nscad/src/block/BlockMath.cpp:106`).
- Deterministik `math::hypot` 3 noktada çağrılır (örn. `nscad/src/block/BlockMath.cpp:64`).
- Deterministik `math::sincos` 4 noktada çağrılır (örn. `nscad/src/block/BlockMath.cpp:161`).
- Exact/açı yardımcısı `reduce_large_angle` 4 noktada çağrılır (örn. `nscad/src/block/BlockMath.cpp:161`).

## Doğrudan AST Test Kapsamı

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
- *(+49 ek test; tam liste [test-coverage-map.md](../index/test-coverage-map.md) içinde)*

## İlişkili Varlıklar ve Kavramlar

- **Kavramlar**: [architecture-overview](../concepts/architecture-overview.md), [deterministic-math](../concepts/deterministic-math.md)
- **Varlıklar**: [AttributeDef](../entities/attribute-def.md), [AttributeValue](../entities/attribute-value.md), [BlockNameLess](../entities/block-name-less.md), [Bounds2D](../entities/bounds2d.md), [CadBlock](../entities/cad-block.md), [CadDatabase](../entities/cad-database.md), [CadEntity](../entities/cad-entity.md), [CadLayer](../entities/cad-layer.md), [CadLinetype](../entities/cad-linetype.md), [CadTextStyle](../entities/cad-text-style.md), [Constraint](../entities/constraint.md), [DeltaOp](../entities/delta-op.md), [DimStyle](../entities/dim-style.md), [DimensionType](../entities/dimension-type.md), [EntityType](../entities/entity-type.md), [HatchKernel](../entities/hatch-kernel.md), [InverseDelta](../entities/inverse-delta.md), [KernelError](../entities/kernel-error.md), [OrdinateAxis](../entities/ordinate-axis.md), [Point2D](../entities/point2d.md), [Polygon2D](../entities/polygon2d.md), [Region](../entities/region.md), [ResolveBudget](../entities/resolve-budget.md), [SemanticField](../entities/semantic-field.md), [TextHAlign](../entities/text-halign.md), [TextVAlign](../entities/text-valign.md), [Transform2D](../entities/transform2d.md)

<!-- AUTO-GENERATED:END -->

## Sentez

*(Henüz elle sentez notu eklenmedi.)*
