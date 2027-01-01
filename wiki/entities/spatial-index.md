---
type: entity
title: "Entity: SpatialIndex"
description: "nscad::kernel::SpatialIndex (class): referenced by 2 core modules, cross-module C++ type (nscad/include/nscad/spatial_index.hpp:16)."
resource: "nscad/include/nscad/spatial_index.hpp"
tags: [entity, selection, spatial-index, core-type]
authored_by: "build_index.py"
created: "2026-12-30"
updated: "2026-12-30"
source_commit: "002b303"
human_approved: false
---

<!-- AUTO-GENERATED:START -->
# Entity: `SpatialIndex`

Parent: [Main Index](../../index.md) | Source Module: [mod-selection](../sources/mod-selection.md) | Symbol Index: [symbol-index.md](../index/symbol-index.md)

## Summary

`nscad::kernel::SpatialIndex` (`class`) is a C++ entity defined at `nscad/include/nscad/spatial_index.hpp:16` and referenced by `2` core modules.

## Main Claims

- `nscad::kernel::SpatialIndex` (`class`) type is defined at `nscad/include/nscad/spatial_index.hpp:16` and is referenced by `2` core modules.
- The defining header `nscad/include/nscad/spatial_index.hpp:1` is `#include`d by `3` core files in total.
- `nscad::kernel::SpatialIndex::SpatialIndex` method (`nscad/include/nscad/spatial_index.hpp:29`) has `0` direct callers and `0` direct AST tests.
- `nscad::kernel::SpatialIndex::operator=` method (`nscad/include/nscad/spatial_index.hpp:30`) has `0` direct callers and `0` direct AST tests.
- `nscad::kernel::SpatialIndex::size` method (`nscad/include/nscad/spatial_index.hpp:52`) has `0` direct callers and `2` direct AST tests.
- `nscad::kernel::SpatialIndex::empty` method (`nscad/include/nscad/spatial_index.hpp:55`) has `0` direct callers and `2` direct AST tests.

## Used By Modules

[mod-database](../sources/mod-database.md), [mod-selection](../sources/mod-selection.md)

## Related Concepts and Entities

- **Concepts**: [architecture-overview](../concepts/architecture-overview.md), [cad-editing-and-spatial](../concepts/cad-editing-and-spatial.md)
- **Entities in the Same Header**: *(none)*

<!-- AUTO-GENERATED:END -->

<!-- LIVE-REFS-COMMIT: 002b303 -->
## Synthesis

- `SpatialIndex` deletes (`= delete`) the copy constructor and assignment operator and hides the node definition behind an opaque `struct Node` kept in `SpatialIndex.cpp` via `std::unique_ptr<Node> root_` (`nscad/include/nscad/spatial_index.hpp:29-30`, `nscad/include/nscad/spatial_index.hpp:75-78`).
