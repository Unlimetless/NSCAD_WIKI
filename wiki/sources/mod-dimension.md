---
type: source
title: "Modül: dimension (Dimensioning Engine)"
description: "Hizalı, yarıçap, çap, açısal ve ordinat ölçülendirme geometrisi. (2 dosya, 1189 LOC)."
resource: "nscad/include/nscad/dimensions.hpp"
tags: [module, dimension, nscad]
authored_by: "build_index.py"
created: "2026-12-11"
updated: "2026-12-11"
source_commit: "c1d496b"
human_approved: false
---

<!-- AUTO-GENERATED:START -->
# Modül Kaynak Kartı: `dimension` — Dimensioning Engine

Üst dizin: [Ana İndeks](../../index.md) | Envanter: [codebase-inventory.md](../index/codebase-inventory.md) | Çağrı Grafiği: [call-graph.md](../index/call-graph.md)

## Özet

Hizalı, yarıçap, çap, açısal ve ordinat ölçülendirme geometrisi.

## Dosya & Sembol Envanteri

- **Toplam Dosya**: 2 (`include/`: 1, `src/`: 1), toplam **1189** LOC (`nscad/include/nscad/dimensions.hpp:1`).
- **Bağımlı Olduğu Modüller**: [database](mod-database.md), [geometry](mod-geometry.md), [internal](mod-internal.md), [math](mod-math.md), [policy](mod-policy.md)
- **Bu Modülü Kullanan Modüller**: [block](mod-block.md), [database](mod-database.md), [edit](mod-edit.md), [geometry](mod-geometry.md), [undo](mod-undo.md)

| Katman | Dosya | Satır | SHA-256 |
|---|---|---|---|
| `include` | `nscad/include/nscad/dimensions.hpp` | 214 | `094e49d5cbb15626359a8262e9ed6daca0ea5be2b14a4006a472b638bde47cb5` |
| `src` | `nscad/src/dimension/Dimension.cpp` | 975 | `d0bf16ad6e62f1f1f71321debc39aa51b768de9ec0a7044366c79aa6052a18ca` |

## Ana İddialar

- `struct` `nscad::kernel::DimStyle` tipi bu modülde tanımlıdır (`nscad/include/nscad/dimensions.hpp:19`).
- `class` `nscad::kernel::Dimension` tipi bu modülde tanımlıdır (`nscad/include/nscad/dimensions.hpp:67`).
- `struct` `nscad::kernel::DimensionGeometry` tipi bu modülde tanımlıdır (`nscad/include/nscad/dimensions.hpp:44`).
- `nscad::kernel::Dimension::insert_all` API girişi (`nscad/include/nscad/dimensions.hpp:208`) 1 doğrudan çağıran / 3 geçişli (doğrudan dahil) ve 0 doğrudan teste bağlıdır.
- `nscad::kernel::Dimension::format_length` API girişi (`nscad/include/nscad/dimensions.hpp:188`) 1 doğrudan çağıran / 1 geçişli (doğrudan dahil) ve 4 doğrudan teste bağlıdır.
- `nscad::kernel::Dimension::measure_chain` API girişi (`nscad/include/nscad/dimensions.hpp:151`) 0 doğrudan çağıran / 0 geçişli (doğrudan dahil) ve 4 doğrudan teste bağlıdır.
- `nscad::kernel::Dimension::measure_points` API girişi (`nscad/include/nscad/dimensions.hpp:108`) 0 doğrudan çağıran / 0 geçişli (doğrudan dahil) ve 4 doğrudan teste bağlıdır.
- `nscad::kernel::Dimension::measure_segment` API girişi (`nscad/include/nscad/dimensions.hpp:95`) 0 doğrudan çağıran / 0 geçişli (doğrudan dahil) ve 15 doğrudan teste bağlıdır.
- `nscad::kernel::Dimension::calculate_radial` API girişi (`nscad/include/nscad/dimensions.hpp:75`) 0 doğrudan çağıran / 0 geçişli (doğrudan dahil) ve 4 doğrudan teste bağlıdır.
- `nscad::kernel::Dimension::format_auto_text` API girişi (`nscad/include/nscad/dimensions.hpp:137`) 2 doğrudan çağıran / 10 geçişli (doğrudan dahil) ve 1 doğrudan teste bağlıdır.
- `nscad::kernel::Dimension::measure_diameter` API girişi (`nscad/include/nscad/dimensions.hpp:120`) 0 doğrudan çağıran / 0 geçişli (doğrudan dahil) ve 4 doğrudan teste bağlıdır.
- `nscad::kernel::Dimension::measure_ordinate` API girişi (`nscad/include/nscad/dimensions.hpp:131`) 0 doğrudan çağıran / 0 geçişli (doğrudan dahil) ve 6 doğrudan teste bağlıdır.
- `nscad::kernel::Dimension::calculate_angular` API girişi (`nscad/include/nscad/dimensions.hpp:79`) 0 doğrudan çağıran / 0 geçişli (doğrudan dahil) ve 3 doğrudan teste bağlıdır.
- `nscad::kernel::Dimension::calculate_diameter` API girişi (`nscad/include/nscad/dimensions.hpp:77`) 0 doğrudan çağıran / 0 geçişli (doğrudan dahil) ve 3 doğrudan teste bağlıdır.
- `nscad::kernel::Dimension::calculate_ordinate` API girişi (`nscad/include/nscad/dimensions.hpp:84`) 0 doğrudan çağıran / 0 geçişli (doğrudan dahil) ve 3 doğrudan teste bağlıdır.
- `nscad::kernel::Dimension::measure_stacked_tiers` API girişi (`nscad/include/nscad/dimensions.hpp:177`) 0 doğrudan çağıran / 0 geçişli (doğrudan dahil) ve 7 doğrudan teste bağlıdır.
- `nscad::kernel::Dimension::explode` API girişi (`nscad/include/nscad/dimensions.hpp:195`) 0 doğrudan çağıran / 0 geçişli (doğrudan dahil) ve 5 doğrudan teste bağlıdır.
- `nscad::kernel::Dimension::calculate` API girişi (`nscad/include/nscad/dimensions.hpp:72`) 1 doğrudan çağıran / 14 geçişli (doğrudan dahil) ve 3 doğrudan teste bağlıdır.
- `nscad::kernel::Dimension::calculate` API girişi (`nscad/include/nscad/dimensions.hpp:69`) 0 doğrudan çağıran / 0 geçişli (doğrudan dahil) ve 7 doğrudan teste bağlıdır.
- Modül `policy::DIM_CHAIN_MERGE_DIST` sabitini 1 noktada kullanır (örn. `nscad/src/dimension/Dimension.cpp:771`).
- Modül `policy::GEOMETRIC_EPS` sabitini 12 noktada kullanır (örn. `nscad/src/dimension/Dimension.cpp:226`).
- Modül `policy::INV_SQRT_2` sabitini 3 noktada kullanır (örn. `nscad/src/dimension/Dimension.cpp:159`).
- Modül `policy::MAX_COORDINATE` sabitini 2 noktada kullanır (örn. `nscad/src/dimension/Dimension.cpp:38`).
- Modül `policy::MAX_DIM_PRECISION` sabitini 2 noktada kullanır (örn. `nscad/src/dimension/Dimension.cpp:71`).
- Modül `policy::TEXT_WIDTH_FACTOR` sabitini 1 noktada kullanır (örn. `nscad/src/dimension/Dimension.cpp:887`).
- Deterministik `math::atan2` 5 noktada çağrılır (örn. `nscad/src/dimension/Dimension.cpp:170`).
- Deterministik `math::hypot` 2 noktada çağrılır (örn. `nscad/src/dimension/Dimension.cpp:741`).
- Deterministik `math::sincos` 3 noktada çağrılır (örn. `nscad/src/dimension/Dimension.cpp:342`).

## Doğrudan AST Test Kapsamı

- `nscad/tests/atomicity/measure_chain_all_or_nothing.cpp`
- `nscad/tests/atomicity/measure_refusal.cpp`
- `nscad/tests/atomicity/measure_style_conflict_refusal.cpp`
- `nscad/tests/edit/edit_offset.cpp`
- `nscad/tests/geometry/dimension_entities.cpp`
- `nscad/tests/geometry/dimension_negative_zero_text.cpp`
- `nscad/tests/geometry/dimension_stacked_partition.cpp`
- `nscad/tests/geometry/dimension_text_angle.cpp`
- `nscad/tests/geometry/selection_insert_contract.cpp`
- `nscad/tests/geometry/selection_set_transforms.cpp`
- `nscad/tests/input_gate/coordinate_envelope.cpp`
- `nscad/tests/input_gate/dimension_calculate_errors.cpp`
- `nscad/tests/input_gate/dimension_entity_fields.cpp`
- `nscad/tests/input_gate/dimension_style_contract.cpp`
- `nscad/tests/input_gate/dimension_style_fields.cpp`
- `nscad/tests/input_gate/measure_input.cpp`
- `nscad/tests/input_gate/style_tables_measure_errors.cpp`
- `nscad/tests/performance/allocation_failure_policy.cpp`
- `nscad/tests/persistence/load_unknown_keys.cpp`
- `nscad/tests/persistence/round_trip.cpp`
- *(+5 ek test; tam liste [test-coverage-map.md](../index/test-coverage-map.md) içinde)*

## İlişkili Varlıklar ve Kavramlar

- **Kavramlar**: [deterministic-math](../concepts/deterministic-math.md), [tolerance-policy](../concepts/tolerance-policy.md)
- **Varlıklar**: [CadDatabase](../entities/cad-database.md), [CadEntity](../entities/cad-entity.md), [DimStyle](../entities/dim-style.md), [DimensionGeometry](../entities/dimension-geometry.md), [DimensionType](../entities/dimension-type.md), [EntityType](../entities/entity-type.md), [KernelError](../entities/kernel-error.md), [OrdinateAxis](../entities/ordinate-axis.md), [Point2D](../entities/point2d.md), [TextHAlign](../entities/text-halign.md), [TextVAlign](../entities/text-valign.md)

<!-- AUTO-GENERATED:END -->

## Sentez

*(Henüz elle sentez notu eklenmedi.)*
