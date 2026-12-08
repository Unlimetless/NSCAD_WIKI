---
type: concept
title: "CAD Düzenleme, Tarama, Yakalama, Uzamsal İndeks ve Undo"
description: "Trim/Fillet/Grip düzenleme, Hatch/Snap DoS sınırları, R-Tree SpatialIndex ve UndoStack mimarisi."
resource: "nscad/include/nscad/snap_engine.hpp"
tags: [concept, edit, hatch, snap, spatial-index, undo]
authored_by: "setup"
created: "2026-12-07"
updated: "2026-12-07"
source_commit: "8b747d5"
human_approved: false
---

# CAD Düzenleme, Tarama, Yakalama, Uzamsal İndeks ve Undo

Üst dizin: [Ana İndeks](../../index.md) | Modüller: [mod-edit](../sources/mod-edit.md), [mod-hatch](../sources/mod-hatch.md), [mod-snap](../sources/mod-snap.md), [mod-selection](../sources/mod-selection.md), [mod-undo](../sources/mod-undo.md)

## Özet

Çekirdeğin etkileşimli CAD alt sistemleri, düzenleme (Trim/Offset/Fillet/Grip), tarama (Hatch), nesne yakalama (OSNAP), R-Tree uzamsal sorgular ve bellek sınırlı geri alma (Undo/Redo) işlemlerini çalışma zamanı koruma limitleriyle birleştirir.

## Ana İddialar

- `HatchKernel` yerleşik olarak `SOLID`, `ANSI31`, `ANSI32`, `ANSI37` ve `GRID` desenlerini destekler ve sınır döngüleri `MAX_SIMPLE_CHECK_VERTICES = 4096` ile sınırlanır (`nscad/include/nscad/hatch.hpp:89-93`, `nscad/include/nscad/policy.hpp:116`).
- Tarama doldurma algoritması `MAX_HATCH_SCANLINES_PER_PATTERN_LINE = 10000`, `MAX_HATCH_SEGMENTS = 1000000` ve `MAX_HATCH_EDGE_TESTS = 100000000` sınırlarına ulaştığında kesintiyi sessiz kalmadan raporlar (`nscad/include/nscad/policy.hpp:59-72`).
- `SnapEngine::snap` kesişim çift testlerini imleçten kutuya mesafeye göre sıraladıktan sonra `MAX_SNAP_PAIR_TESTS = 1000000` sınırında durdurur ve `SnapResult::truncated` bayrağını işaretler (`nscad/include/nscad/policy.hpp:74-84`, `nscad/include/nscad/snap_engine.hpp:79-80`).
- `SpatialIndex` (`MIN_CHILDREN = 4`, `MAX_CHILDREN = 16`) nokta, mavi pencere (`query_window`) ve yeşil kesişme (`query_crossing`) sorgularını sağlar (`nscad/include/nscad/spatial_index.hpp:18-70`).
- `UndoStack` hem derinliği (`MAX_DEPTH = 100`) hem de bellek bütçesini (`MAX_UNDO_BYTES = 256 MiB`) sınırlar ve push/pop sırasında ek bellek ayırmaz (`nscad/include/nscad/undo_stack.hpp:7-48`, `nscad/include/nscad/policy.hpp:92`).

## İlişkili Modüller ve Varlıklar

- Modüller: [mod-edit](../sources/mod-edit.md), [mod-hatch](../sources/mod-hatch.md), [mod-snap](../sources/mod-snap.md), [mod-selection](../sources/mod-selection.md), [mod-undo](../sources/mod-undo.md)
- Varlıklar: [spatial-index.md](../entities/spatial-index.md), [undo-stack.md](../entities/undo-stack.md), [cad-database.md](../entities/cad-database.md)

## Sentez

- Hatch (`MAX_HATCH_SCANLINES_PER_PATTERN_LINE=10000`, `MAX_HATCH_SEGMENTS=1000000`, `MAX_HATCH_EDGE_TESTS=100000000`), Snap (`MAX_SNAP_PAIR_TESTS=1000000`) ve Undo (`MAX_UNDO_BYTES=256 MiB`, `MAX_DEPTH=100`) üst sınırları sabit olarak tanımlıdır (`nscad/include/nscad/policy.hpp:59`, `nscad/include/nscad/policy.hpp:71-72`, `nscad/include/nscad/policy.hpp:84`, `nscad/include/nscad/policy.hpp:92`, `nscad/include/nscad/undo_stack.hpp:30`).
