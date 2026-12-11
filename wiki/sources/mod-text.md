---
type: source
title: "Modül: text (Leader & MText Layout)"
description: "Ok/çizgi/not (`Leader`) ve çok satırlı metin sarmalama (`MText`). (4 dosya, 285 LOC)."
resource: "nscad/include/nscad/leader.hpp"
tags: [module, text, nscad]
authored_by: "build_index.py"
created: "2026-12-11"
updated: "2026-12-11"
source_commit: "5de45e3"
human_approved: false
---

<!-- AUTO-GENERATED:START -->
# Modül Kaynak Kartı: `text` — Leader & MText Layout

Üst dizin: [Ana İndeks](../../index.md) | Envanter: [codebase-inventory.md](../index/codebase-inventory.md) | Çağrı Grafiği: [call-graph.md](../index/call-graph.md)

## Özet

Ok/çizgi/not (`Leader`) ve çok satırlı metin sarmalama (`MText`).

## Dosya & Sembol Envanteri

- **Toplam Dosya**: 4 (`include/`: 2, `src/`: 2), toplam **285** LOC (`nscad/include/nscad/leader.hpp:1`).
- **Bağımlı Olduğu Modüller**: [database](mod-database.md), [geometry](mod-geometry.md), [internal](mod-internal.md), [math](mod-math.md), [policy](mod-policy.md)
- **Bu Modülü Kullanan Modüller**: [database](mod-database.md), [format](mod-format.md), [geometry](mod-geometry.md)

| Katman | Dosya | Satır | SHA-256 |
|---|---|---|---|
| `include` | `nscad/include/nscad/leader.hpp` | 22 | `5ff9686bc818e0c691dc103f5cad13cbc1d096887d244feec459bf7f8c92736a` |
| `include` | `nscad/include/nscad/mtext.hpp` | 27 | `444ca212dea6137717248e4e445bf65c877b37facaa0901be440edbca1d52f3c` |
| `src` | `nscad/src/text/Leader.cpp` | 88 | `144bfe821b30be7e2e5e1f01db65f4f367bcf8bd0775a75ec3cff9f2390b02c8` |
| `src` | `nscad/src/text/MText.cpp` | 148 | `dbd5c52870923b098f1e902ca517988895500691fa504e64c72d2bf47a778eac` |

## Ana İddialar

- `class` `nscad::kernel::Leader` tipi bu modülde tanımlıdır (`nscad/include/nscad/leader.hpp:10`).
- `class` `nscad::kernel::MText` tipi bu modülde tanımlıdır (`nscad/include/nscad/mtext.hpp:13`).
- `nscad::kernel::Leader::explode` API girişi (`nscad/include/nscad/leader.hpp:17`) 0 doğrudan çağıran / 0 geçişli (doğrudan dahil) ve 2 doğrudan teste bağlıdır.
- `nscad::kernel::MText::wrap` API girişi (`nscad/include/nscad/mtext.hpp:18`) 0 doğrudan çağıran / 0 geçişli (doğrudan dahil) ve 5 doğrudan teste bağlıdır.
- `nscad::kernel::MText::explode` API girişi (`nscad/include/nscad/mtext.hpp:22`) 1 doğrudan çağıran / 14 geçişli (doğrudan dahil) ve 2 doğrudan teste bağlıdır.
- Modül `policy::ANGLE_EPS` sabitini 3 noktada kullanır (örn. `nscad/src/text/Leader.cpp:52`).
- Modül `policy::GEOMETRIC_EPS` sabitini 4 noktada kullanır (örn. `nscad/src/text/Leader.cpp:20`).
- Modül `policy::TEXT_WIDTH_FACTOR` sabitini 2 noktada kullanır (örn. `nscad/src/text/MText.cpp:68`).
- Deterministik `math::atan2` 1 noktada çağrılır (örn. `nscad/src/text/Leader.cpp:51`).
- Deterministik `math::sincos` 1 noktada çağrılır (örn. `nscad/src/text/MText.cpp:119`).
- Exact/açı yardımcısı `reduce_large_angle` 1 noktada çağrılır (örn. `nscad/src/text/MText.cpp:119`).

## Doğrudan AST Test Kapsamı

- `nscad/tests/geometry/leader_layout.cpp`
- `nscad/tests/geometry/mtext_wrap_break_space.cpp`
- `nscad/tests/test_includes.cpp`
- `nscad/tests/test_math_migration_annotation.cpp`
- `nscad/tests/test_mtext.cpp`
- `nscad/tests/test_r420_size_conversion.cpp`
- `nscad/tests/tolerance/mtext_wrap_width.cpp`

## İlişkili Varlıklar ve Kavramlar

- **Kavramlar**: [architecture-overview](../concepts/architecture-overview.md), [tolerance-policy](../concepts/tolerance-policy.md)
- **Varlıklar**: [CadEntity](../entities/cad-entity.md), [EntityType](../entities/entity-type.md), [Point2D](../entities/point2d.md), [TextHAlign](../entities/text-halign.md), [TextVAlign](../entities/text-valign.md)

<!-- AUTO-GENERATED:END -->

## Sentez

*(Henüz elle sentez notu eklenmedi.)*
