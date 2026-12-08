---
type: concept
title: "Poligon Offset ve Çoklu Halka (OffsetRings)"
description: "Tek halka mitered offset(), çoklu halka geçici boolean offset_rings() ve konservatif OffsetRingsCheck doğrulaması."
resource: "nscad/include/nscad/offset_rings.hpp"
tags: [concept, offset, miter, polygon, verification]
authored_by: "setup"
created: "2026-12-07"
updated: "2026-12-07"
source_commit: "8b747d5"
human_approved: false
---

# Poligon Offset ve Çoklu Halka (`offset` / `offset_rings`)

Üst dizin: [Ana İndeks](../../index.md) | Modül: [mod-polygon](../sources/mod-polygon.md), [mod-boolean](../sources/mod-boolean.md)

## Özet

NSCAD, tek basit halka döndüren hızlı `offset()`/`offset_edges()` ve daralan bölgelerde bölünen çoklu halkaları üreten `offset_rings()` olmak üzere iki aşamalı bir öteleme mimarisi sunar.

## Ana İddialar

- `offset()` ve `offset_edges()` pozitif mesafeyi CCW halkanın sol normali boyunca uygular; `miter_limit < 1` veya sonlu olmayan girdide hata kodu ayarlamadan boş poligon döndürür (`nscad/include/nscad/polygon_offset.hpp:11-20`, `nscad/include/nscad/polygon_offset.hpp:52-59`).
- `offset()` boş döndüğünde `offset_rings()` her kenarın şeridi ile dışbükey köşe parçasını çekirdeğin kendi `polygon_boolean` motoru üzerinden birleştirip/çıkararak çoklu halkaları inşa eder (`nscad/include/nscad/offset_rings.hpp:11-32`, `nscad/src/polygon/OffsetRings.cpp:738-752`).
- Çok adımlı boolean inşası geçici (`provisional`) kabul edildiğinden, her sonuç listesi döndürülmeden önce `OffsetRingsCheck.cpp` içindeki `check_offset_rings` ile orijinal kaynağa karşı doğrulanır (`nscad/include/nscad/offset_rings.hpp:49-60`, `nscad/src/polygon/OffsetRingsCheck.cpp:1-25`).
- `OffsetRingsCheck.cpp`, `orient_sign` ile kesin basitlik/ayrıklık ve `kSlack = 16.0 * kUnit` ileri hata payıyla `|distance| - GEOMETRIC_EPS` açıklık alt sınırını denetler (`nscad/src/polygon/OffsetRingsCheck.cpp:49-50`, `nscad/src/polygon/OffsetRingsCheck.cpp:353-398`).

## İlişkili Modüller ve Varlıklar

- Modüller: [mod-polygon](../sources/mod-polygon.md), [mod-boolean](../sources/mod-boolean.md), [mod-edit](../sources/mod-edit.md)
- Varlıklar: [polygon2d.md](../entities/polygon2d.md)
- Kavramlar: [exact-predicates.md](exact-predicates.md), [polygon-boolean-csg.md](polygon-boolean-csg.md)

## Sentez

- `OffsetRingsCheck` hatalı bir listeyi kabul etmeyen konservatif bir kapıdır; herhangi bir doğrulama başarısız olursa kısmi sonuç yerine boş vektör döndürülür (`nscad/include/nscad/offset_rings.hpp:58-66`, `nscad/src/polygon/OffsetRingsCheck.cpp:6-10`).
