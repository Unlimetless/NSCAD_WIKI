---
type: entity
title: "Varlık: Point2D"
description: "nscad::kernel::Point2D (struct): 15 çekirdek modülünde referanslanan çapraz modül C++ tipi (nscad/include/nscad/geometry.hpp:293)."
resource: "nscad/include/nscad/geometry.hpp"
tags: [entity, geometry, point2d, core-type]
authored_by: "build_index.py"
created: "2026-12-13"
updated: "2026-12-13"
source_commit: "0730f1e"
human_approved: false
---

<!-- AUTO-GENERATED:START -->
# Varlık: `Point2D`

Üst dizin: [Ana İndeks](../../index.md) | Kaynak Modül: [mod-geometry](../sources/mod-geometry.md) | Sembol İndeksi: [symbol-index.md](../index/symbol-index.md)

## Özet

`nscad::kernel::Point2D` (`struct`), `nscad/include/nscad/geometry.hpp:293` konumunda tanımlanan ve `15` çekirdek modülü tarafından referanslanan bir C++ varlığıdır.

## Ana İddialar

- `nscad::kernel::Point2D` (`struct`) tipi `nscad/include/nscad/geometry.hpp:293` konumunda tanımlıdır ve `15` çekirdek modülü tarafından referanslanır.
- Tanım başlığı `nscad/include/nscad/geometry.hpp:1` toplam `56` çekirdek dosyası tarafından `#include` edilir.
- `nscad::kernel::Point2D::operator+` metodu (`nscad/include/nscad/geometry.hpp:297`) `45` doğrudan çağırana ve `7` doğrudan AST testine sahiptir.
- `nscad::kernel::Point2D::operator-` metodu (`nscad/include/nscad/geometry.hpp:298`) `74` doğrudan çağırana ve `11` doğrudan AST testine sahiptir.
- `nscad::kernel::Point2D::operator-` metodu (`nscad/include/nscad/geometry.hpp:299`) `3` doğrudan çağırana ve `1` doğrudan AST testine sahiptir.
- `nscad::kernel::Point2D::operator*` metodu (`nscad/include/nscad/geometry.hpp:300`) `45` doğrudan çağırana ve `5` doğrudan AST testine sahiptir.
- `nscad::kernel::Point2D::operator/` metodu (`nscad/include/nscad/geometry.hpp:302`) `18` doğrudan çağırana ve `3` doğrudan AST testine sahiptir.
- `nscad::kernel::Point2D::operator+=` metodu (`nscad/include/nscad/geometry.hpp:306`) `3` doğrudan çağırana ve `0` doğrudan AST testine sahiptir.
- `nscad::kernel::Point2D::operator-=` metodu (`nscad/include/nscad/geometry.hpp:307`) `0` doğrudan çağırana ve `0` doğrudan AST testine sahiptir.
- `nscad::kernel::Point2D::operator*=` metodu (`nscad/include/nscad/geometry.hpp:308`) `0` doğrudan çağırana ve `0` doğrudan AST testine sahiptir.
- `nscad::kernel::Point2D::operator/=` metodu (`nscad/include/nscad/geometry.hpp:309`) `0` doğrudan çağırana ve `1` doğrudan AST testine sahiptir.
- `nscad::kernel::Point2D::dot` metodu (`nscad/include/nscad/geometry.hpp:316`) `30` doğrudan çağırana ve `4` doğrudan AST testine sahiptir.
- `nscad::kernel::Point2D::cross` metodu (`nscad/include/nscad/geometry.hpp:317`) `21` doğrudan çağırana ve `7` doğrudan AST testine sahiptir.
- `nscad::kernel::Point2D::length_sq` metodu (`nscad/include/nscad/geometry.hpp:318`) `19` doğrudan çağırana ve `1` doğrudan AST testine sahiptir.
- `nscad::kernel::Point2D::length` metodu (`nscad/include/nscad/geometry.hpp:319`) `42` doğrudan çağırana ve `9` doğrudan AST testine sahiptir.
- `nscad::kernel::Point2D::exact_equal` metodu (`nscad/include/nscad/geometry.hpp:325`) `7` doğrudan çağırana ve `18` doğrudan AST testine sahiptir.
- `nscad::kernel::Point2D::perpendicular` metodu (`nscad/include/nscad/geometry.hpp:339`) `2` doğrudan çağırana ve `1` doğrudan AST testine sahiptir.

*(+1 ek metod; tam liste [symbol-index.md](../index/symbol-index.md) içinde.)*

## Kullanan Modüller

[mod-block](../sources/mod-block.md), [mod-boolean](../sources/mod-boolean.md), [mod-constraint](../sources/mod-constraint.md), [mod-database](../sources/mod-database.md), [mod-dimension](../sources/mod-dimension.md), [mod-edit](../sources/mod-edit.md), [mod-format](../sources/mod-format.md), [mod-geometry](../sources/mod-geometry.md), [mod-hatch](../sources/mod-hatch.md), [mod-polygon](../sources/mod-polygon.md), [mod-selection](../sources/mod-selection.md), [mod-snap](../sources/mod-snap.md), [mod-tables](../sources/mod-tables.md), [mod-text](../sources/mod-text.md), [mod-undo](../sources/mod-undo.md)

## İlişkili Kavramlar ve Varlıklar

- **Kavramlar**: [architecture-overview](../concepts/architecture-overview.md), [deterministic-math](../concepts/deterministic-math.md), [tolerance-policy](../concepts/tolerance-policy.md)
- **Aynı Başlıktaki Varlıklar**: [Bounds2D](bounds2d.md), [BulgeArc](bulge-arc.md), [BulgeKind](bulge-kind.md), [KernelError](kernel-error.md), [Polygon2D](polygon2d.md), [ResolveBudget](resolve-budget.md), [TextHAlign](text-halign.md), [TextVAlign](text-valign.md)

<!-- AUTO-GENERATED:END -->

## Sentez

- `Point2D` separates bit-exact `exact_equal` from tolerance `nearly_equals` instead of `operator==` under `-Wfloat-equal` (`nscad/include/nscad/geometry.hpp:325-336`, `nscad/CMakeLists.txt:53`).
- `operator/` and `operator/=` share `constexpr is_zero_divisor` (`s <= 0.0 && s >= 0.0`) and return `{+0,+0}` only for `+0` and `-0` divisors; `NaN` and `+/-Inf` divisors use IEEE division on both (`nscad/include/nscad/geometry.hpp:301-314`, `nscad/include/nscad/geometry.hpp:347-349`).
- `nearly_equals` rejects a non-finite tolerance or coordinate before the epsilon compare (`nscad/src/geometry/Point.cpp:12-20`).
- `normalized()` returns `{NaN,NaN}` when `length()` is non-finite; `{+0,+0}` stays only for finite `policy::is_zero(length())` (`nscad/src/geometry/Point.cpp:23-32`, `nscad/include/nscad/geometry.hpp:337-338`).
- Regression cases: `Point_DivideZeroSentinelAndIeeeSiblings`, `Point_NearlyEqualsRejectsNonFinite`, `Point_NormalizedNonFiniteLengthIsNaN` (`nscad/tests/geometry/geometry_primitives.cpp:704`, `:783`, `:807`).
