---
type: entity
title: "Entity: CadEntity"
description: "nscad::kernel::CadEntity (struct): referenced by 13 core modules, cross-module C++ type (nscad/include/nscad/entities.hpp:176)."
resource: "nscad/include/nscad/entities.hpp"
tags: [entity, database, cad-entity, core-type]
authored_by: "build_index.py"
created: "2026-12-30"
updated: "2026-12-30"
source_commit: "002b303"
human_approved: false
---

<!-- AUTO-GENERATED:START -->
# Entity: `CadEntity`

Parent: [Main Index](../../index.md) | Source Module: [mod-database](../sources/mod-database.md) | Symbol Index: [symbol-index.md](../index/symbol-index.md)

## Summary

`nscad::kernel::CadEntity` (`struct`) is a C++ entity defined at `nscad/include/nscad/entities.hpp:176` and referenced by `13` core modules.

## Main Claims

- `nscad::kernel::CadEntity` (`struct`) type is defined at `nscad/include/nscad/entities.hpp:176` and is referenced by `13` core modules.
- The defining header `nscad/include/nscad/entities.hpp:1` is `#include`d by `32` core files in total.
- `nscad::kernel::CadEntity::type` method (`nscad/include/nscad/entities.hpp:211`) has `53` direct callers and `34` direct AST tests.
- `nscad::kernel::CadEntity::become` method (`nscad/include/nscad/entities.hpp:219`) has `27` direct callers and `84` direct AST tests.
- `nscad::kernel::CadEntity::try_as` method (`nscad/include/nscad/entities.hpp:257`) has `0` direct callers and `0` direct AST tests.
- `nscad::kernel::CadEntity::try_as` method (`nscad/include/nscad/entities.hpp:259`) has `0` direct callers and `0` direct AST tests.
- `nscad::kernel::CadEntity::start_pt` method (`nscad/include/nscad/entities.hpp:263`) has `13` direct callers and `52` direct AST tests.
- `nscad::kernel::CadEntity::start_pt` method (`nscad/include/nscad/entities.hpp:264`) has `18` direct callers and `31` direct AST tests.
- `nscad::kernel::CadEntity::end_pt` method (`nscad/include/nscad/entities.hpp:265`) has `13` direct callers and `62` direct AST tests.
- `nscad::kernel::CadEntity::end_pt` method (`nscad/include/nscad/entities.hpp:266`) has `18` direct callers and `24` direct AST tests.
- `nscad::kernel::CadEntity::is_closed` method (`nscad/include/nscad/entities.hpp:267`) has `6` direct callers and `13` direct AST tests.
- `nscad::kernel::CadEntity::is_closed` method (`nscad/include/nscad/entities.hpp:268`) has `11` direct callers and `8` direct AST tests.
- `nscad::kernel::CadEntity::fill` method (`nscad/include/nscad/entities.hpp:269`) has `4` direct callers and `5` direct AST tests.
- `nscad::kernel::CadEntity::fill` method (`nscad/include/nscad/entities.hpp:270`) has `2` direct callers and `6` direct AST tests.
- `nscad::kernel::CadEntity::points` method (`nscad/include/nscad/entities.hpp:271`) has `13` direct callers and `25` direct AST tests.
- `nscad::kernel::CadEntity::points` method (`nscad/include/nscad/entities.hpp:276`) has `19` direct callers and `21` direct AST tests.
- `nscad::kernel::CadEntity::bulges` method (`nscad/include/nscad/entities.hpp:281`) has `7` direct callers and `8` direct AST tests.

*(+109 more methods; full list in [symbol-index.md](../index/symbol-index.md).)*

## Used By Modules

[mod-block](../sources/mod-block.md), [mod-constraint](../sources/mod-constraint.md), [mod-database](../sources/mod-database.md), [mod-dimension](../sources/mod-dimension.md), [mod-edit](../sources/mod-edit.md), [mod-format](../sources/mod-format.md), [mod-geometry](../sources/mod-geometry.md), [mod-hatch](../sources/mod-hatch.md), [mod-selection](../sources/mod-selection.md), [mod-snap](../sources/mod-snap.md), [mod-tables](../sources/mod-tables.md), [mod-text](../sources/mod-text.md), [mod-undo](../sources/mod-undo.md)

## Related Concepts and Entities

- **Concepts**: [architecture-overview](../concepts/architecture-overview.md), [cad-editing-and-spatial](../concepts/cad-editing-and-spatial.md), [tolerance-policy](../concepts/tolerance-policy.md)
- **Entities in the Same Header**: [BlockNameLess](block-name-less.md), [CadBlock](cad-block.md), [CadLayer](cad-layer.md), [DimensionType](dimension-type.md), [EntityType](entity-type.md), [OrdinateAxis](ordinate-axis.md)

<!-- AUTO-GENERATED:END -->

<!-- LIVE-REFS-COMMIT: 002b303 -->
## Synthesis

- `CadEntity::Payload` ties its 11 alternatives to the `EntityType` indexes with `std::variant` and `static_assert`, and `type()` returns `payload.index()` (`nscad/include/nscad/entities.hpp:177-202`, `nscad/include/nscad/entities.hpp:211-213`); the default of the `NSCAD_ENABLE_RTTI` option is `OFF` (`nscad/CMakeLists.txt:127`) and when it is off the kernel is compiled with `-fno-rtti` on GCC/Clang (`nscad/CMakeLists.txt:429-431`).
