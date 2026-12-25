---
type: entity
title: "Entity: UndoStack"
description: "nscad::kernel::UndoStack (class): referenced by 2 core modules, cross-module C++ type (nscad/include/nscad/undo_stack.hpp:28)."
resource: "nscad/include/nscad/undo_stack.hpp"
tags: [entity, undo, undo-stack, core-type]
authored_by: "build_index.py"
created: "2026-12-25"
updated: "2026-12-25"
source_commit: "be05970"
human_approved: false
---

<!-- AUTO-GENERATED:START -->
# Entity: `UndoStack`

Parent: [Main Index](../../index.md) | Source Module: [mod-undo](../sources/mod-undo.md) | Symbol Index: [symbol-index.md](../index/symbol-index.md)

## Summary

`nscad::kernel::UndoStack` (`class`) is a C++ entity defined at `nscad/include/nscad/undo_stack.hpp:28` and referenced by `2` core modules.

## Main Claims

- `nscad::kernel::UndoStack` (`class`) type is defined at `nscad/include/nscad/undo_stack.hpp:28` and is referenced by `2` core modules.
- The defining header `nscad/include/nscad/undo_stack.hpp:1` is `#include`d by `3` core files in total.
- `nscad::kernel::UndoStack::UndoStack` method (`nscad/include/nscad/undo_stack.hpp:36`) has `0` direct callers and `0` direct AST tests.
- `nscad::kernel::UndoStack::push` method (`nscad/include/nscad/undo_stack.hpp:45`) has `1` direct callers and `3` direct AST tests.
- `nscad::kernel::UndoStack::push_redo` method (`nscad/include/nscad/undo_stack.hpp:54`) has `1` direct callers and `1` direct AST tests.
- `nscad::kernel::UndoStack::push_undo` method (`nscad/include/nscad/undo_stack.hpp:62`) has `1` direct callers and `1` direct AST tests.
- `nscad::kernel::UndoStack::pop_undo` method (`nscad/include/nscad/undo_stack.hpp:67`) has `1` direct callers and `2` direct AST tests.
- `nscad::kernel::UndoStack::pop_redo` method (`nscad/include/nscad/undo_stack.hpp:72`) has `1` direct callers and `1` direct AST tests.
- `nscad::kernel::UndoStack::peek_undo` method (`nscad/include/nscad/undo_stack.hpp:79`) has `1` direct callers and `3` direct AST tests.
- `nscad::kernel::UndoStack::peek_redo` method (`nscad/include/nscad/undo_stack.hpp:85`) has `1` direct callers and `1` direct AST tests.
- `nscad::kernel::UndoStack::clear_redo` method (`nscad/include/nscad/undo_stack.hpp:89`) has `2` direct callers and `0` direct AST tests.
- `nscad::kernel::UndoStack::clear` method (`nscad/include/nscad/undo_stack.hpp:92`) has `1` direct callers and `0` direct AST tests.
- `nscad::kernel::UndoStack::depth` method (`nscad/include/nscad/undo_stack.hpp:97`) has `1` direct callers and `4` direct AST tests.
- `nscad::kernel::UndoStack::can_undo` method (`nscad/include/nscad/undo_stack.hpp:98`) has `1` direct callers and `2` direct AST tests.
- `nscad::kernel::UndoStack::can_redo` method (`nscad/include/nscad/undo_stack.hpp:99`) has `1` direct callers and `1` direct AST tests.
- `nscad::kernel::UndoStack::bytes` method (`nscad/include/nscad/undo_stack.hpp:101`) has `1` direct callers and `2` direct AST tests.
- `nscad::kernel::UndoStack::max_bytes` method (`nscad/include/nscad/undo_stack.hpp:104`) has `0` direct callers and `0` direct AST tests.

*(+20 more methods; full list in [symbol-index.md](../index/symbol-index.md).)*

## Used By Modules

[mod-database](../sources/mod-database.md), [mod-undo](../sources/mod-undo.md)

## Related Concepts and Entities

- **Concepts**: [architecture-overview](../concepts/architecture-overview.md), [cad-editing-and-spatial](../concepts/cad-editing-and-spatial.md)
- **Entities in the Same Header**: *(none)*

<!-- AUTO-GENERATED:END -->

## Synthesis

- `UndoStack` uses a fixed ring buffer with `MAX_DEPTH + 1` slots for each journal (`nscad/include/nscad/undo_stack.hpp:7-10`, `nscad/include/nscad/undo_stack.hpp:30`); operations that alone exceed the budget (`policy::MAX_UNDO_BYTES`) are not journaled and the history is cleared (`nscad/include/nscad/undo_stack.hpp:36-45`).
