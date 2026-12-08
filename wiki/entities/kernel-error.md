---
type: entity
title: "Varlık: KernelError"
description: "nscad::kernel::KernelError (enum): 14 çekirdek modülünde referanslanan çapraz modül C++ tipi (nscad/include/nscad/geometry.hpp:58)."
resource: "nscad/include/nscad/geometry.hpp"
tags: [entity, geometry, kernel-error, core-type]
authored_by: "build_index.py"
created: "2026-12-06"
updated: "2026-12-06"
source_commit: "8b747d5"
human_approved: false
---

<!-- AUTO-GENERATED:START -->
# Varlık: `KernelError`

Üst dizin: [Ana İndeks](../../index.md) | Kaynak Modül: [mod-geometry](../sources/mod-geometry.md) | Sembol İndeksi: [symbol-index.md](../index/symbol-index.md)

## Özet

`nscad::kernel::KernelError` (`enum`), `nscad/include/nscad/geometry.hpp:58` konumunda tanımlanan ve `14` çekirdek modülü tarafından referanslanan bir C++ varlığıdır.

## Ana İddialar

- `nscad::kernel::KernelError` (`enum`) tipi `nscad/include/nscad/geometry.hpp:58` konumunda tanımlıdır ve `14` çekirdek modülü tarafından referanslanır.
- Tanım başlığı `nscad/include/nscad/geometry.hpp:1` toplam `56` çekirdek dosyası tarafından `#include` edilir.

## Kullanan Modüller

[mod-block](../sources/mod-block.md), [mod-boolean](../sources/mod-boolean.md), [mod-constraint](../sources/mod-constraint.md), [mod-database](../sources/mod-database.md), [mod-dimension](../sources/mod-dimension.md), [mod-edit](../sources/mod-edit.md), [mod-format](../sources/mod-format.md), [mod-geometry](../sources/mod-geometry.md), [mod-hatch](../sources/mod-hatch.md), [mod-polygon](../sources/mod-polygon.md), [mod-selection](../sources/mod-selection.md), [mod-snap](../sources/mod-snap.md), [mod-tables](../sources/mod-tables.md), [mod-undo](../sources/mod-undo.md)

## İlişkili Kavramlar ve Varlıklar

- **Kavramlar**: [architecture-overview](../concepts/architecture-overview.md), [deterministic-math](../concepts/deterministic-math.md), [tolerance-policy](../concepts/tolerance-policy.md)
- **Aynı Başlıktaki Varlıklar**: [Bounds2D](bounds2d.md), [BulgeArc](bulge-arc.md), [BulgeKind](bulge-kind.md), [Point2D](point2d.md), [Polygon2D](polygon2d.md), [ResolveBudget](resolve-budget.md), [TextHAlign](text-halign.md), [TextVAlign](text-valign.md)

<!-- AUTO-GENERATED:END -->

## Sentez

- `KernelError` istisnasız hata kanalı olarak `uint8_t` tabanlı tanımlıdır ve yeni değerler sona eklenir (`nscad/include/nscad/geometry.hpp:56-58`); `NSCAD_ENABLE_EXCEPTIONS` seçeneğinin varsayılanı `OFF` olup (`nscad/CMakeLists.txt:126`) kapalıyken çekirdek GCC/Clang'da `-fno-exceptions` ile derlenir (`nscad/CMakeLists.txt:423-425`).
