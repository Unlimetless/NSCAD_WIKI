---
type: concept
title: "Tam Geometrik Predikatlar (Shewchuk & Exact Crossing)"
description: "Felaketli iptali önlemek için uyarlamalı kayan nokta genişletmesi (exact_orient) ve kesin rasyonel kesişim (exact_crossing)."
resource: "nscad/src/internal/exact_orient.hpp"
tags: [concept, exact-predicates, shewchuk, fma]
authored_by: "setup"
created: "2026-12-07"
updated: "2026-12-07"
source_commit: "8b747d5"
human_approved: false
---

# Tam Geometrik Predikatlar (`detail::exact`)

Üst dizin: [Ana İndeks](../../index.md) | Modüller: [mod-internal](../sources/mod-internal.md), [mod-boolean](../sources/mod-boolean.md), [mod-polygon](../sources/mod-polygon.md)

## Özet

Kayan nokta çıkarma işlemlerinde oluşabilecek iptali (catastrophic cancellation) engellemek için yönelim ve kesişim testleri `src/internal/exact_orient.hpp` ve `src/internal/exact_crossing.hpp` içinde kesin genişletme aritmetiğiyle yürütülür.

## Ana İddialar

- `detail::exact::orient_sign(a, b, c)` önce Shewchuk'un `ccwerrboundA` tabanlı hızlı süzgecini dener; belirsiz durumda `two_sum` ve `std::fma` kullanan `two_prod` ile 16 terimi `grow()` genişletmesine toplar (`nscad/src/internal/exact_orient.hpp:31-75`).
- `exact_range_ok` ön koşulu tüm koordinatların `<= policy::MAX_COORDINATE` ve sıfır olmayan koordinatların `>= 2^-400` olmasını zorunlu kılar (`nscad/src/internal/exact_orient.hpp:4-6`, `nscad/src/internal/exact_orient.hpp:100`).
- `exact_crossing.hpp` dar açıyla kesişen uzun kenarlarda iptali önlemek için `BigInt` (32-bit `uint32_t` uzuvları) + `ExactTerm` genişletmesiyle kesişim noktasını tek seferde en yakın `double`'a (`<= 0.5 ulp`) yuvarlar (`nscad/src/internal/exact_crossing.hpp:3-7`, `nscad/src/internal/exact_crossing.hpp:20-32`).
- `orient_sign` çıktısı AST çağrı grafiğinde `OffsetRingsCheck` (`ring_is_ccw`, `ring_simple_exact`, `interiors_disjoint`) ile `exact_proper_crossing` üzerinden `PolygonBoolean`'a bağlanır (`nscad/src/polygon/OffsetRingsCheck.cpp:139-158`, `nscad/src/internal/exact_crossing.hpp:293`).

## İlişkili Modüller ve Varlıklar

- Modüller: [mod-internal](../sources/mod-internal.md), [mod-boolean](../sources/mod-boolean.md), [mod-polygon](../sources/mod-polygon.md)
- Varlıklar: [point2d.md](../entities/point2d.md)
- Kavramlar: [polygon-boolean-csg.md](polygon-boolean-csg.md), [polygon-offset-and-rings.md](polygon-offset-and-rings.md)

## Sentez

- `orient_sign` önce kayan nokta hata sınırı (`bound`) ile karar vermeyi dener; karar veremezse `two_sum` ve `std::fma` tabanlı `two_prod` genişletmesine geçer (`nscad/src/internal/exact_orient.hpp:31-34`, `nscad/src/internal/exact_orient.hpp:56-94`); tam kesişim hesabında `BigInt` kullanılır (`nscad/src/internal/exact_crossing.hpp:20-32`).
