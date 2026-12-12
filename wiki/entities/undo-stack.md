---
type: entity
title: "Varlık: UndoStack"
description: "nscad::kernel::UndoStack (class): 2 çekirdek modülünde referanslanan çapraz modül C++ tipi (nscad/include/nscad/undo_stack.hpp:28)."
resource: "nscad/include/nscad/undo_stack.hpp"
tags: [entity, undo, undo-stack, core-type]
authored_by: "build_index.py"
created: "2026-12-11"
updated: "2026-12-11"
source_commit: "c1d496b"
human_approved: false
---

<!-- AUTO-GENERATED:START -->
# Varlık: `UndoStack`

Üst dizin: [Ana İndeks](../../index.md) | Kaynak Modül: [mod-undo](../sources/mod-undo.md) | Sembol İndeksi: [symbol-index.md](../index/symbol-index.md)

## Özet

`nscad::kernel::UndoStack` (`class`), `nscad/include/nscad/undo_stack.hpp:28` konumunda tanımlanan ve `2` çekirdek modülü tarafından referanslanan bir C++ varlığıdır.

## Ana İddialar

- `nscad::kernel::UndoStack` (`class`) tipi `nscad/include/nscad/undo_stack.hpp:28` konumunda tanımlıdır ve `2` çekirdek modülü tarafından referanslanır.
- Tanım başlığı `nscad/include/nscad/undo_stack.hpp:1` toplam `3` çekirdek dosyası tarafından `#include` edilir.
- `nscad::kernel::UndoStack::UndoStack` metodu (`nscad/include/nscad/undo_stack.hpp:36`) `0` doğrudan çağırana ve `0` doğrudan AST testine sahiptir.
- `nscad::kernel::UndoStack::push` metodu (`nscad/include/nscad/undo_stack.hpp:45`) `1` doğrudan çağırana ve `3` doğrudan AST testine sahiptir.
- `nscad::kernel::UndoStack::push_redo` metodu (`nscad/include/nscad/undo_stack.hpp:54`) `1` doğrudan çağırana ve `1` doğrudan AST testine sahiptir.
- `nscad::kernel::UndoStack::push_undo` metodu (`nscad/include/nscad/undo_stack.hpp:62`) `1` doğrudan çağırana ve `1` doğrudan AST testine sahiptir.
- `nscad::kernel::UndoStack::pop_undo` metodu (`nscad/include/nscad/undo_stack.hpp:67`) `1` doğrudan çağırana ve `2` doğrudan AST testine sahiptir.
- `nscad::kernel::UndoStack::pop_redo` metodu (`nscad/include/nscad/undo_stack.hpp:72`) `1` doğrudan çağırana ve `1` doğrudan AST testine sahiptir.
- `nscad::kernel::UndoStack::peek_undo` metodu (`nscad/include/nscad/undo_stack.hpp:79`) `1` doğrudan çağırana ve `3` doğrudan AST testine sahiptir.
- `nscad::kernel::UndoStack::peek_redo` metodu (`nscad/include/nscad/undo_stack.hpp:85`) `1` doğrudan çağırana ve `1` doğrudan AST testine sahiptir.
- `nscad::kernel::UndoStack::clear_redo` metodu (`nscad/include/nscad/undo_stack.hpp:89`) `2` doğrudan çağırana ve `0` doğrudan AST testine sahiptir.
- `nscad::kernel::UndoStack::clear` metodu (`nscad/include/nscad/undo_stack.hpp:92`) `1` doğrudan çağırana ve `0` doğrudan AST testine sahiptir.
- `nscad::kernel::UndoStack::depth` metodu (`nscad/include/nscad/undo_stack.hpp:97`) `1` doğrudan çağırana ve `4` doğrudan AST testine sahiptir.
- `nscad::kernel::UndoStack::can_undo` metodu (`nscad/include/nscad/undo_stack.hpp:98`) `1` doğrudan çağırana ve `2` doğrudan AST testine sahiptir.
- `nscad::kernel::UndoStack::can_redo` metodu (`nscad/include/nscad/undo_stack.hpp:99`) `1` doğrudan çağırana ve `1` doğrudan AST testine sahiptir.
- `nscad::kernel::UndoStack::bytes` metodu (`nscad/include/nscad/undo_stack.hpp:101`) `1` doğrudan çağırana ve `2` doğrudan AST testine sahiptir.
- `nscad::kernel::UndoStack::max_bytes` metodu (`nscad/include/nscad/undo_stack.hpp:104`) `0` doğrudan çağırana ve `0` doğrudan AST testine sahiptir.

*(+20 ek metod; tam liste [symbol-index.md](../index/symbol-index.md) içinde.)*

## Kullanan Modüller

[mod-database](../sources/mod-database.md), [mod-undo](../sources/mod-undo.md)

## İlişkili Kavramlar ve Varlıklar

- **Kavramlar**: [architecture-overview](../concepts/architecture-overview.md), [cad-editing-and-spatial](../concepts/cad-editing-and-spatial.md)
- **Aynı Başlıktaki Varlıklar**: *(yok)*

<!-- AUTO-GENERATED:END -->

## Sentez

- `UndoStack`, her günlük için `MAX_DEPTH + 1` yuvalı sabit halka tampon kullanır (`nscad/include/nscad/undo_stack.hpp:7-10`, `nscad/include/nscad/undo_stack.hpp:30`); bütçeyi (`policy::MAX_UNDO_BYTES`) tek başına aşan işlemler günlüğe alınmaz ve geçmiş temizlenir (`nscad/include/nscad/undo_stack.hpp:36-45`).
