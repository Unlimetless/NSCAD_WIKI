---
type: entity
title: "Varlık: Bounds2D"
description: "nscad::kernel::Bounds2D (struct): 7 çekirdek modülünde referanslanan çapraz modül C++ tipi (nscad/include/nscad/geometry.hpp:366)."
resource: "nscad/include/nscad/geometry.hpp"
tags: [entity, geometry, bounds2d, core-type]
authored_by: "build_index.py"
created: "2026-12-13"
updated: "2026-12-13"
source_commit: "0730f1e"
human_approved: false
---

<!-- AUTO-GENERATED:START -->
# Varlık: `Bounds2D`

Üst dizin: [Ana İndeks](../../index.md) | Kaynak Modül: [mod-geometry](../sources/mod-geometry.md) | Sembol İndeksi: [symbol-index.md](../index/symbol-index.md)

## Özet

`nscad::kernel::Bounds2D` (`struct`), `nscad/include/nscad/geometry.hpp:366` konumunda tanımlanan ve `7` çekirdek modülü tarafından referanslanan bir C++ varlığıdır.

## Ana İddialar

- `nscad::kernel::Bounds2D` (`struct`) tipi `nscad/include/nscad/geometry.hpp:366` konumunda tanımlıdır ve `7` çekirdek modülü tarafından referanslanır.
- Tanım başlığı `nscad/include/nscad/geometry.hpp:1` toplam `56` çekirdek dosyası tarafından `#include` edilir.
- `nscad::kernel::Bounds2D::Bounds2D` metodu (`nscad/include/nscad/geometry.hpp:371`) `0` doğrudan çağırana ve `0` doğrudan AST testine sahiptir.
- `nscad::kernel::Bounds2D::is_empty` metodu (`nscad/include/nscad/geometry.hpp:375`) `4` doğrudan çağırana ve `18` doğrudan AST testine sahiptir.
- `nscad::kernel::Bounds2D::width` metodu (`nscad/include/nscad/geometry.hpp:376`) `0` doğrudan çağırana ve `5` doğrudan AST testine sahiptir.
- `nscad::kernel::Bounds2D::height` metodu (`nscad/include/nscad/geometry.hpp:377`) `0` doğrudan çağırana ve `5` doğrudan AST testine sahiptir.
- `nscad::kernel::Bounds2D::area` metodu (`nscad/include/nscad/geometry.hpp:378`) `0` doğrudan çağırana ve `1` doğrudan AST testine sahiptir.
- `nscad::kernel::Bounds2D::center` metodu (`nscad/include/nscad/geometry.hpp:381`) `0` doğrudan çağırana ve `1` doğrudan AST testine sahiptir.
- `nscad::kernel::Bounds2D::reset` metodu (`nscad/include/nscad/geometry.hpp:385`) `3` doğrudan çağırana ve `0` doğrudan AST testine sahiptir.

## Kullanan Modüller

[mod-block](../sources/mod-block.md), [mod-database](../sources/mod-database.md), [mod-geometry](../sources/mod-geometry.md), [mod-hatch](../sources/mod-hatch.md), [mod-polygon](../sources/mod-polygon.md), [mod-selection](../sources/mod-selection.md), [mod-snap](../sources/mod-snap.md)

## İlişkili Kavramlar ve Varlıklar

- **Kavramlar**: [architecture-overview](../concepts/architecture-overview.md), [deterministic-math](../concepts/deterministic-math.md), [tolerance-policy](../concepts/tolerance-policy.md)
- **Aynı Başlıktaki Varlıklar**: [BulgeArc](bulge-arc.md), [BulgeKind](bulge-kind.md), [KernelError](kernel-error.md), [Point2D](point2d.md), [Polygon2D](polygon2d.md), [ResolveBudget](resolve-budget.md), [TextHAlign](text-halign.md), [TextVAlign](text-valign.md)

<!-- AUTO-GENERATED:END -->

## Sentez

- The `Bounds2D` constructor and `expand(const Point2D&)` ignore non-finite coordinates or yield an empty box (`nscad/src/geometry/Bounds.cpp:20-30`, `nscad/src/geometry/Bounds.cpp:33-35`; header contract `nscad/include/nscad/geometry.hpp:372-373`, `nscad/include/nscad/geometry.hpp:383-384`).
- `expand(const Bounds2D&)`, `intersects`, and both `contains` overloads fail closed when any corner is non-finite (`nscad/src/geometry/Bounds.cpp:48-51`, `nscad/src/geometry/Bounds.cpp:63-88`); `SpatialIndex::insert` rejects empty boxes (`nscad/include/nscad/spatial_index.hpp:32-36`).
- Regression: `Bounds_ExpandNaNBoxIntersectsNothing` (`nscad/tests/input_gate/bounds_non_finite.cpp:71`).
