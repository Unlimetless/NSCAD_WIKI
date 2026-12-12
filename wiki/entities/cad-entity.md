---
type: entity
title: "Varlık: CadEntity"
description: "nscad::kernel::CadEntity (struct): 13 çekirdek modülünde referanslanan çapraz modül C++ tipi (nscad/include/nscad/entities.hpp:175)."
resource: "nscad/include/nscad/entities.hpp"
tags: [entity, database, cad-entity, core-type]
authored_by: "build_index.py"
created: "2026-12-11"
updated: "2026-12-11"
source_commit: "c1d496b"
human_approved: false
---

<!-- AUTO-GENERATED:START -->
# Varlık: `CadEntity`

Üst dizin: [Ana İndeks](../../index.md) | Kaynak Modül: [mod-database](../sources/mod-database.md) | Sembol İndeksi: [symbol-index.md](../index/symbol-index.md)

## Özet

`nscad::kernel::CadEntity` (`struct`), `nscad/include/nscad/entities.hpp:175` konumunda tanımlanan ve `13` çekirdek modülü tarafından referanslanan bir C++ varlığıdır.

## Ana İddialar

- `nscad::kernel::CadEntity` (`struct`) tipi `nscad/include/nscad/entities.hpp:175` konumunda tanımlıdır ve `13` çekirdek modülü tarafından referanslanır.
- Tanım başlığı `nscad/include/nscad/entities.hpp:1` toplam `32` çekirdek dosyası tarafından `#include` edilir.
- `nscad::kernel::CadEntity::type` metodu (`nscad/include/nscad/entities.hpp:210`) `53` doğrudan çağırana ve `34` doğrudan AST testine sahiptir.
- `nscad::kernel::CadEntity::become` metodu (`nscad/include/nscad/entities.hpp:218`) `27` doğrudan çağırana ve `84` doğrudan AST testine sahiptir.
- `nscad::kernel::CadEntity::try_as` metodu (`nscad/include/nscad/entities.hpp:256`) `0` doğrudan çağırana ve `0` doğrudan AST testine sahiptir.
- `nscad::kernel::CadEntity::try_as` metodu (`nscad/include/nscad/entities.hpp:258`) `0` doğrudan çağırana ve `0` doğrudan AST testine sahiptir.
- `nscad::kernel::CadEntity::start_pt` metodu (`nscad/include/nscad/entities.hpp:262`) `13` doğrudan çağırana ve `52` doğrudan AST testine sahiptir.
- `nscad::kernel::CadEntity::start_pt` metodu (`nscad/include/nscad/entities.hpp:263`) `18` doğrudan çağırana ve `31` doğrudan AST testine sahiptir.
- `nscad::kernel::CadEntity::end_pt` metodu (`nscad/include/nscad/entities.hpp:264`) `13` doğrudan çağırana ve `62` doğrudan AST testine sahiptir.
- `nscad::kernel::CadEntity::end_pt` metodu (`nscad/include/nscad/entities.hpp:265`) `18` doğrudan çağırana ve `24` doğrudan AST testine sahiptir.
- `nscad::kernel::CadEntity::is_closed` metodu (`nscad/include/nscad/entities.hpp:266`) `6` doğrudan çağırana ve `13` doğrudan AST testine sahiptir.
- `nscad::kernel::CadEntity::is_closed` metodu (`nscad/include/nscad/entities.hpp:267`) `11` doğrudan çağırana ve `8` doğrudan AST testine sahiptir.
- `nscad::kernel::CadEntity::fill` metodu (`nscad/include/nscad/entities.hpp:268`) `4` doğrudan çağırana ve `5` doğrudan AST testine sahiptir.
- `nscad::kernel::CadEntity::fill` metodu (`nscad/include/nscad/entities.hpp:269`) `2` doğrudan çağırana ve `6` doğrudan AST testine sahiptir.
- `nscad::kernel::CadEntity::points` metodu (`nscad/include/nscad/entities.hpp:270`) `13` doğrudan çağırana ve `25` doğrudan AST testine sahiptir.
- `nscad::kernel::CadEntity::points` metodu (`nscad/include/nscad/entities.hpp:275`) `19` doğrudan çağırana ve `21` doğrudan AST testine sahiptir.
- `nscad::kernel::CadEntity::bulges` metodu (`nscad/include/nscad/entities.hpp:280`) `7` doğrudan çağırana ve `8` doğrudan AST testine sahiptir.

*(+109 ek metod; tam liste [symbol-index.md](../index/symbol-index.md) içinde.)*

## Kullanan Modüller

[mod-block](../sources/mod-block.md), [mod-constraint](../sources/mod-constraint.md), [mod-database](../sources/mod-database.md), [mod-dimension](../sources/mod-dimension.md), [mod-edit](../sources/mod-edit.md), [mod-format](../sources/mod-format.md), [mod-geometry](../sources/mod-geometry.md), [mod-hatch](../sources/mod-hatch.md), [mod-selection](../sources/mod-selection.md), [mod-snap](../sources/mod-snap.md), [mod-tables](../sources/mod-tables.md), [mod-text](../sources/mod-text.md), [mod-undo](../sources/mod-undo.md)

## İlişkili Kavramlar ve Varlıklar

- **Kavramlar**: [architecture-overview](../concepts/architecture-overview.md), [cad-editing-and-spatial](../concepts/cad-editing-and-spatial.md), [tolerance-policy](../concepts/tolerance-policy.md)
- **Aynı Başlıktaki Varlıklar**: [BlockNameLess](block-name-less.md), [CadBlock](cad-block.md), [CadLayer](cad-layer.md), [DimensionType](dimension-type.md), [EntityType](entity-type.md), [OrdinateAxis](ordinate-axis.md)

<!-- AUTO-GENERATED:END -->

## Sentez

- `CadEntity::Payload` 11 alternatifi `std::variant` ve `static_assert` ile `EntityType` indekslerine bağlar, `type()` ise `payload.index()` döndürür (`nscad/include/nscad/entities.hpp:176-201`, `nscad/include/nscad/entities.hpp:210-212`); `NSCAD_ENABLE_RTTI` seçeneğinin varsayılanı `OFF` olup (`nscad/CMakeLists.txt:127`) kapalıyken çekirdek GCC/Clang'da `-fno-rtti` ile derlenir (`nscad/CMakeLists.txt:426-428`).
