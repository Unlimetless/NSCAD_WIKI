---
type: entity
title: "Varlık: Region"
description: "nscad::kernel::Region (struct): 10 çekirdek modülünde referanslanan çapraz modül C++ tipi (nscad/include/nscad/region.hpp:17)."
resource: "nscad/include/nscad/region.hpp"
tags: [entity, polygon, region, core-type]
authored_by: "build_index.py"
created: "2026-12-06"
updated: "2026-12-06"
source_commit: "8b747d5"
human_approved: false
---

<!-- AUTO-GENERATED:START -->
# Varlık: `Region`

Üst dizin: [Ana İndeks](../../index.md) | Kaynak Modül: [mod-polygon](../sources/mod-polygon.md) | Sembol İndeksi: [symbol-index.md](../index/symbol-index.md)

## Özet

`nscad::kernel::Region` (`struct`), `nscad/include/nscad/region.hpp:17` konumunda tanımlanan ve `10` çekirdek modülü tarafından referanslanan bir C++ varlığıdır.

## Ana İddialar

- `nscad::kernel::Region` (`struct`) tipi `nscad/include/nscad/region.hpp:17` konumunda tanımlıdır ve `10` çekirdek modülü tarafından referanslanır.
- Tanım başlığı `nscad/include/nscad/region.hpp:1` toplam `3` çekirdek dosyası tarafından `#include` edilir.
- `nscad::kernel::Region::area` metodu (`nscad/include/nscad/region.hpp:23`) `1` doğrudan çağırana ve `2` doğrudan AST testine sahiptir.
- `nscad::kernel::Region::empty` metodu (`nscad/include/nscad/region.hpp:30`) `0` doğrudan çağırana ve `0` doğrudan AST testine sahiptir.
- `nscad::kernel::Region::hole_count` metodu (`nscad/include/nscad/region.hpp:31`) `0` doğrudan çağırana ve `2` doğrudan AST testine sahiptir.

## Kullanan Modüller

[mod-block](../sources/mod-block.md), [mod-boolean](../sources/mod-boolean.md), [mod-database](../sources/mod-database.md), [mod-edit](../sources/mod-edit.md), [mod-format](../sources/mod-format.md), [mod-geometry](../sources/mod-geometry.md), [mod-hatch](../sources/mod-hatch.md), [mod-polygon](../sources/mod-polygon.md), [mod-selection](../sources/mod-selection.md), [mod-undo](../sources/mod-undo.md)

## İlişkili Kavramlar ve Varlıklar

- **Kavramlar**: [exact-predicates](../concepts/exact-predicates.md), [polygon-boolean-csg](../concepts/polygon-boolean-csg.md), [polygon-offset-and-rings](../concepts/polygon-offset-and-rings.md), [tolerance-policy](../concepts/tolerance-policy.md)
- **Aynı Başlıktaki Varlıklar**: *(yok)*

<!-- AUTO-GENERATED:END -->

## Sentez

- `PolygonWithHoles`, `Region` tipinin doğrudan takma adı olarak tanımlıdır (`nscad/include/nscad/polygon_boolean.hpp:24`); tarama sınır döngüleri `HatchKernel::boundary_loops` alanında bu takma adı kullanır (`nscad/include/nscad/hatch.hpp:73`).
