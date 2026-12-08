---
type: entity
title: "Varlık: SpatialIndex"
description: "nscad::kernel::SpatialIndex (class): 2 çekirdek modülünde referanslanan çapraz modül C++ tipi (nscad/include/nscad/spatial_index.hpp:16)."
resource: "nscad/include/nscad/spatial_index.hpp"
tags: [entity, selection, spatial-index, core-type]
authored_by: "build_index.py"
created: "2026-12-06"
updated: "2026-12-06"
source_commit: "8b747d5"
human_approved: false
---

<!-- AUTO-GENERATED:START -->
# Varlık: `SpatialIndex`

Üst dizin: [Ana İndeks](../../index.md) | Kaynak Modül: [mod-selection](../sources/mod-selection.md) | Sembol İndeksi: [symbol-index.md](../index/symbol-index.md)

## Özet

`nscad::kernel::SpatialIndex` (`class`), `nscad/include/nscad/spatial_index.hpp:16` konumunda tanımlanan ve `2` çekirdek modülü tarafından referanslanan bir C++ varlığıdır.

## Ana İddialar

- `nscad::kernel::SpatialIndex` (`class`) tipi `nscad/include/nscad/spatial_index.hpp:16` konumunda tanımlıdır ve `2` çekirdek modülü tarafından referanslanır.
- Tanım başlığı `nscad/include/nscad/spatial_index.hpp:1` toplam `3` çekirdek dosyası tarafından `#include` edilir.
- `nscad::kernel::SpatialIndex::SpatialIndex` metodu (`nscad/include/nscad/spatial_index.hpp:27`) `0` doğrudan çağırana ve `0` doğrudan AST testine sahiptir.
- `nscad::kernel::SpatialIndex::operator=` metodu (`nscad/include/nscad/spatial_index.hpp:28`) `0` doğrudan çağırana ve `0` doğrudan AST testine sahiptir.
- `nscad::kernel::SpatialIndex::size` metodu (`nscad/include/nscad/spatial_index.hpp:50`) `0` doğrudan çağırana ve `2` doğrudan AST testine sahiptir.
- `nscad::kernel::SpatialIndex::empty` metodu (`nscad/include/nscad/spatial_index.hpp:53`) `0` doğrudan çağırana ve `2` doğrudan AST testine sahiptir.

## Kullanan Modüller

[mod-database](../sources/mod-database.md), [mod-selection](../sources/mod-selection.md)

## İlişkili Kavramlar ve Varlıklar

- **Kavramlar**: [architecture-overview](../concepts/architecture-overview.md), [cad-editing-and-spatial](../concepts/cad-editing-and-spatial.md)
- **Aynı Başlıktaki Varlıklar**: *(yok)*

<!-- AUTO-GENERATED:END -->

## Sentez

- `SpatialIndex` kopyalama kurucusu ve atama operatörünü siler (`= delete`) ve düğüm tanımını `SpatialIndex.cpp` içinde tutulan opak `struct Node` ile `std::unique_ptr<Node> root_` üzerinden gizler (`nscad/include/nscad/spatial_index.hpp:27-28`, `nscad/include/nscad/spatial_index.hpp:72-75`).
