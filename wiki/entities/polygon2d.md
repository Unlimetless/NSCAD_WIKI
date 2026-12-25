---
type: entity
title: "Entity: Polygon2D"
description: "nscad::kernel::Polygon2D (class): referenced by 10 core modules, cross-module C++ type (nscad/include/nscad/geometry.hpp:611)."
resource: "nscad/include/nscad/geometry.hpp"
tags: [entity, geometry, polygon2d, core-type]
authored_by: "build_index.py"
created: "2026-12-25"
updated: "2026-12-25"
source_commit: "be05970"
human_approved: false
---

<!-- AUTO-GENERATED:START -->
# Entity: `Polygon2D`

Parent: [Main Index](../../index.md) | Source Module: [mod-geometry](../sources/mod-geometry.md) | Symbol Index: [symbol-index.md](../index/symbol-index.md)

## Summary

`nscad::kernel::Polygon2D` (`class`) is a C++ entity defined at `nscad/include/nscad/geometry.hpp:611` and referenced by `10` core modules.

## Main Claims

- `nscad::kernel::Polygon2D` (`class`) type is defined at `nscad/include/nscad/geometry.hpp:611` and is referenced by `10` core modules.
- The defining header `nscad/include/nscad/geometry.hpp:1` is `#include`d by `56` core files in total.
- `nscad::kernel::Polygon2D::Polygon2D` method (`nscad/include/nscad/geometry.hpp:615`) has `0` direct callers and `0` direct AST tests.
- `nscad::kernel::Polygon2D::Polygon2D` method (`nscad/include/nscad/geometry.hpp:616`) has `0` direct callers and `0` direct AST tests.
- `nscad::kernel::Polygon2D::Polygon2D` method (`nscad/include/nscad/geometry.hpp:617`) has `0` direct callers and `0` direct AST tests.
- `nscad::kernel::Polygon2D::size` method (`nscad/include/nscad/geometry.hpp:619`) has `12` direct callers and `15` direct AST tests.
- `nscad::kernel::Polygon2D::empty` method (`nscad/include/nscad/geometry.hpp:620`) has `5` direct callers and `10` direct AST tests.
- `nscad::kernel::Polygon2D::operator[]` method (`nscad/include/nscad/geometry.hpp:623`) has `10` direct callers and `10` direct AST tests.
- `nscad::kernel::Polygon2D::operator[]` method (`nscad/include/nscad/geometry.hpp:624`) has `3` direct callers and `1` direct AST tests.
- `nscad::kernel::Polygon2D::add_vertex` method (`nscad/include/nscad/geometry.hpp:625`) has `1` direct callers and `1` direct AST tests.

## Used By Modules

[mod-block](../sources/mod-block.md), [mod-boolean](../sources/mod-boolean.md), [mod-database](../sources/mod-database.md), [mod-edit](../sources/mod-edit.md), [mod-format](../sources/mod-format.md), [mod-geometry](../sources/mod-geometry.md), [mod-hatch](../sources/mod-hatch.md), [mod-polygon](../sources/mod-polygon.md), [mod-selection](../sources/mod-selection.md), [mod-undo](../sources/mod-undo.md)

## Related Concepts and Entities

- **Concepts**: [architecture-overview](../concepts/architecture-overview.md), [deterministic-math](../concepts/deterministic-math.md), [tolerance-policy](../concepts/tolerance-policy.md)
- **Entities in the Same Header**: [Bounds2D](bounds2d.md), [BulgeArc](bulge-arc.md), [BulgeKind](bulge-kind.md), [KernelError](kernel-error.md), [Point2D](point2d.md), [ResolveBudget](resolve-budget.md), [TextHAlign](text-halign.md), [TextVAlign](text-valign.md)

<!-- AUTO-GENERATED:END -->

## Synthesis

- `Polygon2D` bounds zero-length edges with the `policy::MIN_LEN_SQ` threshold (`nscad/src/polygon/PolygonValidate.cpp:81-84`) and `Polygon2D::validate()` rejects rings whose width stays below the `2*GEOMETRIC_EPS + 1 ulp` limit with `DegeneratePolygon` (`nscad/src/polygon/PolygonValidate.cpp:231-236`).
