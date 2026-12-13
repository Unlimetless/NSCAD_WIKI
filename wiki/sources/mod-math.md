---
type: source
title: "Modül: math (Deterministic Math (fdlibm))"
description: "Platformdan bağımsız, `<= 1 ULP` deterministik trigonometri ve `hypot` motoru. (8 dosya, 1188 LOC)."
resource: "nscad/include/nscad/math.hpp"
tags: [module, math, nscad]
authored_by: "build_index.py"
created: "2026-12-13"
updated: "2026-12-13"
source_commit: "0730f1e"
human_approved: false
---

<!-- AUTO-GENERATED:START -->
# Modül Kaynak Kartı: `math` — Deterministic Math (fdlibm)

Üst dizin: [Ana İndeks](../../index.md) | Envanter: [codebase-inventory.md](../index/codebase-inventory.md) | Çağrı Grafiği: [call-graph.md](../index/call-graph.md)

## Özet

Platformdan bağımsız, `<= 1 ULP` deterministik trigonometri ve `hypot` motoru.

## Dosya & Sembol Envanteri

- **Toplam Dosya**: 8 (`include/`: 1, `src/`: 7), toplam **1188** LOC (`nscad/include/nscad/math.hpp:1`).
- **Bağımlı Olduğu Modüller**: *(yok — yaprak modül)*
- **Bu Modülü Kullanan Modüller**: [block](mod-block.md), [boolean](mod-boolean.md), [dimension](mod-dimension.md), [edit](mod-edit.md), [geometry](mod-geometry.md), [hatch](mod-hatch.md), [internal](mod-internal.md), [selection](mod-selection.md), [snap](mod-snap.md), [text](mod-text.md)

| Katman | Dosya | Satır | SHA-256 |
|---|---|---|---|
| `include` | `nscad/include/nscad/math.hpp` | 88 | `9c09470e5dff6e0848fa885397bfde6a9d50e58ccf5cbe368cb796ce7869e1e9` |
| `src` | `nscad/src/math/Hypot.cpp` | 105 | `1f49405e5696de4547e3542ec3047351863149d224c804e2f2dddae9c2a1dbb4` |
| `src` | `nscad/src/math/TrigArc.cpp` | 122 | `65d25ef99a05653fdac3cf825f2adac943406a0c7b49c046b3ac970c8bbc30a9` |
| `src` | `nscad/src/math/TrigInverse.cpp` | 198 | `b8465d9da218a644a916a79a0ee5153bd3ac8a1f18382b84141c31dd1dfd5ad4` |
| `src` | `nscad/src/math/TrigPayneHanek.hpp` | 231 | `07298a2761ab16321a2fcef3232fd7710081bef25dd433592c90372c66307d3f` |
| `src` | `nscad/src/math/TrigReduce.hpp` | 166 | `d7759b8eba8912253ad163270974a2d9884053caba15ca58b8d914599952d3d3` |
| `src` | `nscad/src/math/TrigSinCos.cpp` | 159 | `fab5e89cfc0e4aa72a2ed9a0f61de89a3dad1ebe591aa0720185154ed0a89705` |
| `src` | `nscad/src/math/TrigTan.cpp` | 119 | `2f722ad2a50a47c2c689f5d2ce78c27f1fb98f6d96576cca1571de0f12b165f7` |

## Ana İddialar

- Deterministik `math::sincos` 1 noktada çağrılır (örn. `nscad/src/math/TrigSinCos.cpp:139`).
- Exact/açı yardımcısı `two_sum` 3 noktada çağrılır (örn. `nscad/src/math/TrigReduce.hpp:87`).

## Doğrudan AST Test Kapsamı

- `nscad/tests/edit/edit_trim.cpp`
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

Faz 4 uygulaması `9b40265` commit'inde yerel ikiz `nscad/` üzerine uygulandı ([plan-math.md](../../actions/plan-math.md), [backlog.md](../../actions/backlog.md): `ACT-MATH-001` .. `ACT-MATH-009`).

- `2^20` üstündeki sonlu açılar kaynak içinde paketlenmiş Payne-Hanek `pi/2` indirgemesiyle işlenir; başlık yalnızca tamsayı aritmetiği kullanır ve `libm` `fmod`, `sin`, `cos` çağırmaz (`nscad/src/math/TrigPayneHanek.hpp:7-8`, `reduce_pio2_large` `nscad/src/math/TrigPayneHanek.hpp:132`, `2/pi` tablosu `nscad/src/math/TrigPayneHanek.hpp:17-30`).
- `detail::sincos_reduced`, `|a| <= 2^20` için `math::sincos` çağırır ve `+/-Inf` / `NaN` için iki çıktıyı da quiet `NaN` yapar; `2^20` üstünde `reduce_pio2_large`, `kernel_sin`, `kernel_cos` ve `eval_quadrant` zincirini çalıştırır (`nscad/src/math/TrigSinCos.cpp:135-157`).
- `eval_quadrant` `TrigSinCos.cpp` içindeki anonim isim alanından `math::detail` içine taşındı ve `sincos`, `sincos_deg` ile `sincos_reduced` tarafından paylaşılır (`nscad/src/math/TrigReduce.hpp:138`, `nscad/src/math/TrigSinCos.cpp:36`, `nscad/src/math/TrigSinCos.cpp:114`, `nscad/src/math/TrigSinCos.cpp:156`).
- `detail::reduce_large_angle` `std::fmod` kullanmaz; `|a| <= 2^20` için özdeşliktir, üstünde `(-pi, pi]` aralığında tek bir `double` döndürür (`nscad/src/internal/angle_reduce.hpp:33-53`).
- `reduce_pio2` yorumu düzeltildi: kalan `[-fl(pi/4), fl(pi/4)]` içinde kesin değildir, ölçülen `1335089` indirgemenin `509497` tanesi sınırı aşar (`nscad/src/math/TrigReduce.hpp:66-71`).
- Radyan ve derece ayrımı belgelendi: çekirdek dönmeleri radyan `sincos` yolunu kullanır, `sin_deg` / `cos_deg` yalnızca derece API'sinde tam kardinal sonuç verir (`nscad/include/nscad/math.hpp:25-29`, `nscad/include/nscad/transform2d.hpp:52-55`).
- `|sweep| > 2^22` olan kısmi bulge `NaN` döndürür ve `EditTrim` bu yardımcıyı çağırır (`nscad/src/internal/partial_bulge.hpp:14-19`, `nscad/src/edit/EditTrim.cpp:634`).
- Yeni test kapsamı: `MathTrig_OracleSweepToMaxRad` ve `MathTrig_LibmSweepToMaxRad` (`nscad/tests/test_math_trig.cpp:235`, `nscad/tests/test_math_trig.cpp:270`), `MathMigrationGeometry_LargeAngleTruth` (`nscad/tests/test_math_migration_geometry.cpp:180`) ve `PartialBulge_SweepAbove2To22IsNan` (`nscad/tests/edit/edit_trim.cpp:250`).

## Onaylı Denetimler

- `9106f00` (Faz 1 + Faz 2): [internal.md](../../audits/math/9106f00/internal.md) | [research.md](../../audits/math/9106f00/research.md) | [reproduce.md](../../audits/math/9106f00/reproduce.md) | [verify.md](../../audits/math/9106f00/verify.md) | [verdict.md](../../audits/math/9106f00/verdict.md)
