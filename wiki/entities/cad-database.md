---
type: entity
title: "Varlık: CadDatabase"
description: "nscad::kernel::CadDatabase (class): 10 çekirdek modülünde referanslanan çapraz modül C++ tipi (nscad/include/nscad/database.hpp:77)."
resource: "nscad/include/nscad/database.hpp"
tags: [entity, database, cad-database, core-type]
authored_by: "build_index.py"
created: "2026-12-12"
updated: "2026-12-12"
source_commit: "9106f00"
human_approved: false
---

<!-- AUTO-GENERATED:START -->
# Varlık: `CadDatabase`

Üst dizin: [Ana İndeks](../../index.md) | Kaynak Modül: [mod-database](../sources/mod-database.md) | Sembol İndeksi: [symbol-index.md](../index/symbol-index.md)

## Özet

`nscad::kernel::CadDatabase` (`class`), `nscad/include/nscad/database.hpp:77` konumunda tanımlanan ve `10` çekirdek modülü tarafından referanslanan bir C++ varlığıdır.

## Ana İddialar

- `nscad::kernel::CadDatabase` (`class`) tipi `nscad/include/nscad/database.hpp:77` konumunda tanımlıdır ve `10` çekirdek modülü tarafından referanslanır.
- Tanım başlığı `nscad/include/nscad/database.hpp:1` toplam `24` çekirdek dosyası tarafından `#include` edilir.
- `nscad::kernel::CadDatabase::layers` metodu (`nscad/include/nscad/database.hpp:110`) `0` doğrudan çağırana ve `8` doğrudan AST testine sahiptir.
- `nscad::kernel::CadDatabase::linetypes` metodu (`nscad/include/nscad/database.hpp:147`) `0` doğrudan çağırana ve `4` doğrudan AST testine sahiptir.
- `nscad::kernel::CadDatabase::text_styles` metodu (`nscad/include/nscad/database.hpp:154`) `0` doğrudan çağırana ve `5` doğrudan AST testine sahiptir.
- `nscad::kernel::CadDatabase::dim_styles` metodu (`nscad/include/nscad/database.hpp:161`) `0` doğrudan çağırana ve `6` doğrudan AST testine sahiptir.
- `nscad::kernel::CadDatabase::selection` metodu (`nscad/include/nscad/database.hpp:443`) `0` doğrudan çağırana ve `9` doğrudan AST testine sahiptir.
- `nscad::kernel::CadDatabase::clear_selection` metodu (`nscad/include/nscad/database.hpp:450`) `0` doğrudan çağırana ve `4` doğrudan AST testine sahiptir.
- `nscad::kernel::CadDatabase::in_transaction` metodu (`nscad/include/nscad/database.hpp:543`) `2` doğrudan çağırana ve `10` doğrudan AST testine sahiptir.
- `nscad::kernel::CadDatabase::transaction_delta_count` metodu (`nscad/include/nscad/database.hpp:544`) `0` doğrudan çağırana ve `33` doğrudan AST testine sahiptir.
- `nscad::kernel::CadDatabase::can_undo` metodu (`nscad/include/nscad/database.hpp:583`) `0` doğrudan çağırana ve `14` doğrudan AST testine sahiptir.
- `nscad::kernel::CadDatabase::can_redo` metodu (`nscad/include/nscad/database.hpp:584`) `0` doğrudan çağırana ve `19` doğrudan AST testine sahiptir.
- `nscad::kernel::CadDatabase::undo_depth` metodu (`nscad/include/nscad/database.hpp:585`) `0` doğrudan çağırana ve `32` doğrudan AST testine sahiptir.
- `nscad::kernel::CadDatabase::history_dropped` metodu (`nscad/include/nscad/database.hpp:593`) `0` doğrudan çağırana ve `4` doğrudan AST testine sahiptir.
- `nscad::kernel::CadDatabase::undo_bytes` metodu (`nscad/include/nscad/database.hpp:596`) `0` doğrudan çağırana ve `6` doğrudan AST testine sahiptir.
- `nscad::kernel::CadDatabase::set_undo_byte_budget` metodu (`nscad/include/nscad/database.hpp:600`) `0` doğrudan çağırana ve `4` doğrudan AST testine sahiptir.
- `nscad::kernel::CadDatabase::set_entity_limit` metodu (`nscad/include/nscad/database.hpp:607`) `0` doğrudan çağırana ve `9` doğrudan AST testine sahiptir.

*(+13 ek metod; tam liste [symbol-index.md](../index/symbol-index.md) içinde.)*

## Kullanan Modüller

[mod-block](../sources/mod-block.md), [mod-constraint](../sources/mod-constraint.md), [mod-database](../sources/mod-database.md), [mod-dimension](../sources/mod-dimension.md), [mod-edit](../sources/mod-edit.md), [mod-format](../sources/mod-format.md), [mod-selection](../sources/mod-selection.md), [mod-snap](../sources/mod-snap.md), [mod-tables](../sources/mod-tables.md), [mod-undo](../sources/mod-undo.md)

## İlişkili Kavramlar ve Varlıklar

- **Kavramlar**: [architecture-overview](../concepts/architecture-overview.md), [cad-editing-and-spatial](../concepts/cad-editing-and-spatial.md), [tolerance-policy](../concepts/tolerance-policy.md)
- **Aynı Başlıktaki Varlıklar**: *(yok)*

<!-- AUTO-GENERATED:END -->

## Sentez

- `CadDatabase` sözleşmesi, bellek ayırma hatası dışındaki başarısız mutasyonlarda veritabanı durumunun (varlıklar, katmanlar, bloklar, indeksler ve işlem günlüğü) değişmeden kalmasını öngörür (`nscad/include/nscad/database.hpp:39-46`).
