---
type: concept
title: "2B Poligon Boolean (CSG) ve Region"
description: "Düzlemsel düzenleme (planar arrangement) üzerinde Union, Intersection, Difference ve Xor işlemleri."
resource: "nscad/include/nscad/polygon_boolean.hpp"
tags: [concept, boolean, csg, topology, region]
authored_by: "setup"
created: "2026-12-07"
updated: "2026-12-07"
source_commit: "8b747d5"
human_approved: false
---

# 2B Poligon Boolean (CSG) ve `Region`

Üst dizin: [Ana İndeks](../../index.md) | Modüller: [mod-boolean](../sources/mod-boolean.md), [mod-polygon](../sources/mod-polygon.md)

## Özet

`polygon_boolean` dört 2B CSG işlemini (`Union`, `Intersection`, `Difference`, `Xor`) harici kütüphane olmadan tek bir düzlemsel düzenleme (`Arrangement`) boru hattında çözer ve sonuçları [Region](../entities/region.md) yapısında döndürür.

## Ana İddialar

- Kendi kendini kesen (`bow-tie`) girdiler reddedilir ve `PolyBoolResult::error` alanına `KernelError::SelfIntersectingPolygon` yazılır; topoloji hatalarında kısmi çıktı yerine `BooleanTopologyError` döndürülür (`nscad/include/nscad/polygon_boolean.hpp:41-52`, `nscad/include/nscad/polygon_boolean.hpp:74-81`).
- Her nokta-kenar çakışma kararı tek bir `internal::coincident(p, a, b)` (`<= GEOMETRIC_EPS`) predikatıyla verilir ve düğüm yerleştirme her girdi köşesinden en fazla `GEOMETRIC_EPS` sapacak şekilde kümelenir (`nscad/src/boolean/PolygonBoolean.cpp:68-90`).
- Kenarlar arası uygun kesişimler `canonical_crossing` / `proper_crossing` üzerinden hesaplanır (`nscad/src/boolean/PolygonBoolean.cpp:648-693`).
- `PolyBoolResult::polygons` dış sınırları (CCW) önce, delikleri (CW) sonra sıralar; `shapes` ise hiyerarşik `PolygonWithHoles` (`Region`) listesini tutar (`nscad/include/nscad/polygon_boolean.hpp:24-32`).
- `region_union_polygon(R, C)` `(O union C) \ union(H_i \ C)` bağıntısıyla bölge-poligon birleşimi kurar (`nscad/include/nscad/region.hpp:63-81`).

## İlişkili Modüller ve Varlıklar

- Modüller: [mod-boolean](../sources/mod-boolean.md), [mod-polygon](../sources/mod-polygon.md), [mod-hatch](../sources/mod-hatch.md)
- Varlıklar: [region.md](../entities/region.md), [polygon2d.md](../entities/polygon2d.md), [kernel-error.md](../entities/kernel-error.md)

## Sentez

- `polygon_boolean` fonksiyonu `Region` (`nscad/src/polygon/Region.cpp:174`, `nscad/src/polygon/Region.cpp:182`) ve `OffsetRings` (`nscad/src/polygon/OffsetRings.cpp:376`, `nscad/src/polygon/OffsetRings.cpp:412`, `nscad/src/polygon/OffsetRings.cpp:436`) tarafından doğrudan çağrılır.
