---
type: source
title: "Modül: math (Deterministic Math (fdlibm))"
description: "Platformdan bağımsız, `<= 1 ULP` deterministik trigonometri ve `hypot` motoru. (7 dosya, 922 LOC)."
resource: "nscad/include/nscad/math.hpp"
tags: [module, math, nscad]
authored_by: "build_index.py"
created: "2026-12-12"
updated: "2026-12-12"
source_commit: "9106f00"
human_approved: false
---

<!-- AUTO-GENERATED:START -->
# Modül Kaynak Kartı: `math` — Deterministic Math (fdlibm)

Üst dizin: [Ana İndeks](../../index.md) | Envanter: [codebase-inventory.md](../index/codebase-inventory.md) | Çağrı Grafiği: [call-graph.md](../index/call-graph.md)

## Özet

Platformdan bağımsız, `<= 1 ULP` deterministik trigonometri ve `hypot` motoru.

## Dosya & Sembol Envanteri

- **Toplam Dosya**: 7 (`include/`: 1, `src/`: 6), toplam **922** LOC (`nscad/include/nscad/math.hpp:1`).
- **Bağımlı Olduğu Modüller**: *(yok — yaprak modül)*
- **Bu Modülü Kullanan Modüller**: [block](mod-block.md), [boolean](mod-boolean.md), [dimension](mod-dimension.md), [edit](mod-edit.md), [geometry](mod-geometry.md), [hatch](mod-hatch.md), [internal](mod-internal.md), [selection](mod-selection.md), [snap](mod-snap.md), [text](mod-text.md)

| Katman | Dosya | Satır | SHA-256 |
|---|---|---|---|
| `include` | `nscad/include/nscad/math.hpp` | 82 | `1a6cd3dbf85cf8a1d3ae01e34ee3473d309dd179222be577d40d4070dce7cbc7` |
| `src` | `nscad/src/math/Hypot.cpp` | 105 | `1f49405e5696de4547e3542ec3047351863149d224c804e2f2dddae9c2a1dbb4` |
| `src` | `nscad/src/math/TrigArc.cpp` | 122 | `65d25ef99a05653fdac3cf825f2adac943406a0c7b49c046b3ac970c8bbc30a9` |
| `src` | `nscad/src/math/TrigInverse.cpp` | 198 | `b8465d9da218a644a916a79a0ee5153bd3ac8a1f18382b84141c31dd1dfd5ad4` |
| `src` | `nscad/src/math/TrigReduce.hpp` | 136 | `2da6e408fa240b4b8bdcb48fc8f9c3c27cf59fcff6a829798cb4264f382de72a` |
| `src` | `nscad/src/math/TrigSinCos.cpp` | 160 | `6ad37c5deffb33156a490271ee5a54c2394de981a7bc15d5aa6c1ee7e6fa20b2` |
| `src` | `nscad/src/math/TrigTan.cpp` | 119 | `2f722ad2a50a47c2c689f5d2ce78c27f1fb98f6d96576cca1571de0f12b165f7` |

## Ana İddialar

- Exact/açı yardımcısı `two_sum` 3 noktada çağrılır (örn. `nscad/src/math/TrigReduce.hpp:83`).

## Doğrudan AST Test Kapsamı

- `nscad/tests/test_includes.cpp`
- `nscad/tests/test_math_arc.cpp`
- `nscad/tests/test_math_inverse.cpp`
- `nscad/tests/test_math_migration_geometry.cpp`
- `nscad/tests/test_math_trig.cpp`

## İlişkili Varlıklar ve Kavramlar

- **Kavramlar**: [deterministic-math](../concepts/deterministic-math.md), [tolerance-policy](../concepts/tolerance-policy.md)
- **Varlıklar**: *(varlık sayfaları eklendikçe bağlanır)*

<!-- AUTO-GENERATED:END -->

## Sentez

*(Henüz elle sentez notu eklenmedi.)*

## Onaylı Denetimler

- `9106f00` (Faz 1 + Faz 2): [internal.md](../../audits/math/9106f00/internal.md) | [research.md](../../audits/math/9106f00/research.md) | [reproduce.md](../../audits/math/9106f00/reproduce.md) | [verify.md](../../audits/math/9106f00/verify.md) | [verdict.md](../../audits/math/9106f00/verdict.md)
