---
type: entity
title: "Entity: CadDatabase"
description: "nscad::kernel::CadDatabase (class): referenced by 10 core modules, cross-module C++ type (nscad/include/nscad/database.hpp:78)."
resource: "nscad/include/nscad/database.hpp"
tags: [entity, database, cad-database, core-type]
authored_by: "build_index.py"
created: "2026-12-30"
updated: "2026-12-30"
source_commit: "002b303"
human_approved: false
---

<!-- AUTO-GENERATED:START -->
# Entity: `CadDatabase`

Parent: [Main Index](../../index.md) | Source Module: [mod-database](../sources/mod-database.md) | Symbol Index: [symbol-index.md](../index/symbol-index.md)

## Summary

`nscad::kernel::CadDatabase` (`class`) is a C++ entity defined at `nscad/include/nscad/database.hpp:78` and referenced by `10` core modules.

## Main Claims

- `nscad::kernel::CadDatabase` (`class`) type is defined at `nscad/include/nscad/database.hpp:78` and is referenced by `10` core modules.
- The defining header `nscad/include/nscad/database.hpp:1` is `#include`d by `24` core files in total.
- `nscad::kernel::CadDatabase::layers` method (`nscad/include/nscad/database.hpp:111`) has `0` direct callers and `8` direct AST tests.
- `nscad::kernel::CadDatabase::linetypes` method (`nscad/include/nscad/database.hpp:148`) has `0` direct callers and `4` direct AST tests.
- `nscad::kernel::CadDatabase::text_styles` method (`nscad/include/nscad/database.hpp:155`) has `0` direct callers and `5` direct AST tests.
- `nscad::kernel::CadDatabase::dim_styles` method (`nscad/include/nscad/database.hpp:162`) has `0` direct callers and `6` direct AST tests.
- `nscad::kernel::CadDatabase::selection` method (`nscad/include/nscad/database.hpp:444`) has `0` direct callers and `9` direct AST tests.
- `nscad::kernel::CadDatabase::clear_selection` method (`nscad/include/nscad/database.hpp:451`) has `0` direct callers and `4` direct AST tests.
- `nscad::kernel::CadDatabase::in_transaction` method (`nscad/include/nscad/database.hpp:544`) has `2` direct callers and `10` direct AST tests.
- `nscad::kernel::CadDatabase::transaction_delta_count` method (`nscad/include/nscad/database.hpp:545`) has `0` direct callers and `33` direct AST tests.
- `nscad::kernel::CadDatabase::can_undo` method (`nscad/include/nscad/database.hpp:584`) has `0` direct callers and `14` direct AST tests.
- `nscad::kernel::CadDatabase::can_redo` method (`nscad/include/nscad/database.hpp:585`) has `0` direct callers and `19` direct AST tests.
- `nscad::kernel::CadDatabase::undo_depth` method (`nscad/include/nscad/database.hpp:586`) has `0` direct callers and `32` direct AST tests.
- `nscad::kernel::CadDatabase::history_dropped` method (`nscad/include/nscad/database.hpp:594`) has `0` direct callers and `4` direct AST tests.
- `nscad::kernel::CadDatabase::undo_bytes` method (`nscad/include/nscad/database.hpp:597`) has `0` direct callers and `6` direct AST tests.
- `nscad::kernel::CadDatabase::set_undo_byte_budget` method (`nscad/include/nscad/database.hpp:601`) has `0` direct callers and `4` direct AST tests.
- `nscad::kernel::CadDatabase::set_entity_limit` method (`nscad/include/nscad/database.hpp:608`) has `0` direct callers and `9` direct AST tests.

*(+11 more methods; full list in [symbol-index.md](../index/symbol-index.md).)*

## Used By Modules

[mod-block](../sources/mod-block.md), [mod-constraint](../sources/mod-constraint.md), [mod-database](../sources/mod-database.md), [mod-dimension](../sources/mod-dimension.md), [mod-edit](../sources/mod-edit.md), [mod-format](../sources/mod-format.md), [mod-selection](../sources/mod-selection.md), [mod-snap](../sources/mod-snap.md), [mod-tables](../sources/mod-tables.md), [mod-undo](../sources/mod-undo.md)

## Related Concepts and Entities

- **Concepts**: [architecture-overview](../concepts/architecture-overview.md), [cad-editing-and-spatial](../concepts/cad-editing-and-spatial.md), [tolerance-policy](../concepts/tolerance-policy.md)
- **Entities in the Same Header**: *(none)*

<!-- AUTO-GENERATED:END -->

<!-- LIVE-REFS-COMMIT: 002b303 -->
## Synthesis

- The `CadDatabase` contract requires that, on failed mutations other than allocation failure, the database state (entities, layers, blocks, indexes and the transaction log) stays unchanged (`nscad/include/nscad/database.hpp:40-47`).
