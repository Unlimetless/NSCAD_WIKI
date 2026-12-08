---
type: entity
title: "Varlık: Polygon2D"
description: "nscad::kernel::Polygon2D (class): 10 çekirdek modülünde referanslanan çapraz modül C++ tipi (nscad/include/nscad/geometry.hpp:539)."
resource: "nscad/include/nscad/geometry.hpp"
tags: [entity, geometry, polygon2d, core-type]
authored_by: "build_index.py"
created: "2026-12-06"
updated: "2026-12-06"
source_commit: "8b747d5"
human_approved: false
---

<!-- AUTO-GENERATED:START -->
# Varlık: `Polygon2D`

Üst dizin: [Ana İndeks](../../index.md) | Kaynak Modül: [mod-geometry](../sources/mod-geometry.md) | Sembol İndeksi: [symbol-index.md](../index/symbol-index.md)

## Özet

`nscad::kernel::Polygon2D` (`class`), `nscad/include/nscad/geometry.hpp:539` konumunda tanımlanan ve `10` çekirdek modülü tarafından referanslanan bir C++ varlığıdır.

## Ana İddialar

- `nscad::kernel::Polygon2D` (`class`) tipi `nscad/include/nscad/geometry.hpp:539` konumunda tanımlıdır ve `10` çekirdek modülü tarafından referanslanır.
- Tanım başlığı `nscad/include/nscad/geometry.hpp:1` toplam `56` çekirdek dosyası tarafından `#include` edilir.
- `nscad::kernel::Polygon2D::Polygon2D` metodu (`nscad/include/nscad/geometry.hpp:543`) `0` doğrudan çağırana ve `0` doğrudan AST testine sahiptir.
- `nscad::kernel::Polygon2D::Polygon2D` metodu (`nscad/include/nscad/geometry.hpp:544`) `0` doğrudan çağırana ve `0` doğrudan AST testine sahiptir.
- `nscad::kernel::Polygon2D::Polygon2D` metodu (`nscad/include/nscad/geometry.hpp:545`) `0` doğrudan çağırana ve `0` doğrudan AST testine sahiptir.
- `nscad::kernel::Polygon2D::size` metodu (`nscad/include/nscad/geometry.hpp:547`) `12` doğrudan çağırana ve `15` doğrudan AST testine sahiptir.
- `nscad::kernel::Polygon2D::empty` metodu (`nscad/include/nscad/geometry.hpp:548`) `5` doğrudan çağırana ve `10` doğrudan AST testine sahiptir.
- `nscad::kernel::Polygon2D::operator[]` metodu (`nscad/include/nscad/geometry.hpp:551`) `10` doğrudan çağırana ve `10` doğrudan AST testine sahiptir.
- `nscad::kernel::Polygon2D::operator[]` metodu (`nscad/include/nscad/geometry.hpp:552`) `3` doğrudan çağırana ve `1` doğrudan AST testine sahiptir.
- `nscad::kernel::Polygon2D::add_vertex` metodu (`nscad/include/nscad/geometry.hpp:553`) `1` doğrudan çağırana ve `1` doğrudan AST testine sahiptir.

## Kullanan Modüller

[mod-block](../sources/mod-block.md), [mod-boolean](../sources/mod-boolean.md), [mod-database](../sources/mod-database.md), [mod-edit](../sources/mod-edit.md), [mod-format](../sources/mod-format.md), [mod-geometry](../sources/mod-geometry.md), [mod-hatch](../sources/mod-hatch.md), [mod-polygon](../sources/mod-polygon.md), [mod-selection](../sources/mod-selection.md), [mod-undo](../sources/mod-undo.md)

## İlişkili Kavramlar ve Varlıklar

- **Kavramlar**: [architecture-overview](../concepts/architecture-overview.md), [deterministic-math](../concepts/deterministic-math.md), [tolerance-policy](../concepts/tolerance-policy.md)
- **Aynı Başlıktaki Varlıklar**: [Bounds2D](bounds2d.md), [BulgeArc](bulge-arc.md), [BulgeKind](bulge-kind.md), [KernelError](kernel-error.md), [Point2D](point2d.md), [ResolveBudget](resolve-budget.md), [TextHAlign](text-halign.md), [TextVAlign](text-valign.md)

<!-- AUTO-GENERATED:END -->

## Sentez

- `Polygon2D` sıfır uzunluklu kenarları `policy::MIN_LEN_SQ` eşiğiyle sınar (`nscad/src/polygon/PolygonValidate.cpp:81-84`) ve `Polygon2D::validate()` genişliği `2*GEOMETRIC_EPS + 1 ulp` sınırının altında kalan halkaları `DegeneratePolygon` ile reddeder (`nscad/src/polygon/PolygonValidate.cpp:231-236`).
