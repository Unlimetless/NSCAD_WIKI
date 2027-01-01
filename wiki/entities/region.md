---
type: entity
title: "Entity: Region"
description: "nscad::kernel::Region (struct): referenced by 10 core modules, cross-module C++ type (nscad/include/nscad/region.hpp:18)."
resource: "nscad/include/nscad/region.hpp"
tags: [entity, polygon, region, core-type]
authored_by: "build_index.py"
created: "2026-12-30"
updated: "2026-12-30"
source_commit: "002b303"
human_approved: false
---

<!-- AUTO-GENERATED:START -->
# Entity: `Region`

Parent: [Main Index](../../index.md) | Source Module: [mod-polygon](../sources/mod-polygon.md) | Symbol Index: [symbol-index.md](../index/symbol-index.md)

## Summary

`nscad::kernel::Region` (`struct`) is a C++ entity defined at `nscad/include/nscad/region.hpp:18` and referenced by `10` core modules.

## Main Claims

- `nscad::kernel::Region` (`struct`) type is defined at `nscad/include/nscad/region.hpp:18` and is referenced by `10` core modules.
- The defining header `nscad/include/nscad/region.hpp:1` is `#include`d by `3` core files in total.
- `nscad::kernel::Region::area` method (`nscad/include/nscad/region.hpp:24`) has `1` direct callers and `2` direct AST tests.
- `nscad::kernel::Region::empty` method (`nscad/include/nscad/region.hpp:31`) has `0` direct callers and `0` direct AST tests.
- `nscad::kernel::Region::hole_count` method (`nscad/include/nscad/region.hpp:32`) has `0` direct callers and `2` direct AST tests.

## Used By Modules

[mod-block](../sources/mod-block.md), [mod-boolean](../sources/mod-boolean.md), [mod-database](../sources/mod-database.md), [mod-edit](../sources/mod-edit.md), [mod-format](../sources/mod-format.md), [mod-geometry](../sources/mod-geometry.md), [mod-hatch](../sources/mod-hatch.md), [mod-polygon](../sources/mod-polygon.md), [mod-selection](../sources/mod-selection.md), [mod-undo](../sources/mod-undo.md)

## Related Concepts and Entities

- **Concepts**: [exact-predicates](../concepts/exact-predicates.md), [polygon-boolean-csg](../concepts/polygon-boolean-csg.md), [polygon-offset-and-rings](../concepts/polygon-offset-and-rings.md), [tolerance-policy](../concepts/tolerance-policy.md)
- **Entities in the Same Header**: *(none)*

<!-- AUTO-GENERATED:END -->

<!-- LIVE-REFS-COMMIT: 002b303 -->
## Synthesis

- `PolygonWithHoles` is defined as a direct alias of the `Region` type (`nscad/include/nscad/polygon_boolean.hpp:24`); the hatch boundary loops use this alias in `HatchKernel::boundary_loops` (`nscad/include/nscad/hatch.hpp:74`).
