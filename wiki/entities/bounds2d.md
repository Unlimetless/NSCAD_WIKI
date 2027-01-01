---
type: entity
title: "Entity: Bounds2D"
description: "nscad::kernel::Bounds2D (struct): referenced by 7 core modules, cross-module C++ type (nscad/include/nscad/geometry.hpp:367)."
resource: "nscad/include/nscad/geometry.hpp"
tags: [entity, geometry, bounds2d, core-type]
authored_by: "build_index.py"
created: "2026-12-30"
updated: "2026-12-30"
source_commit: "002b303"
human_approved: false
---

<!-- AUTO-GENERATED:START -->
# Entity: `Bounds2D`

Parent: [Main Index](../../index.md) | Source Module: [mod-geometry](../sources/mod-geometry.md) | Symbol Index: [symbol-index.md](../index/symbol-index.md)

## Summary

`nscad::kernel::Bounds2D` (`struct`) is a C++ entity defined at `nscad/include/nscad/geometry.hpp:367` and referenced by `7` core modules.

## Main Claims

- `nscad::kernel::Bounds2D` (`struct`) type is defined at `nscad/include/nscad/geometry.hpp:367` and is referenced by `7` core modules.
- The defining header `nscad/include/nscad/geometry.hpp:1` is `#include`d by `57` core files in total.
- `nscad::kernel::Bounds2D::Bounds2D` method (`nscad/include/nscad/geometry.hpp:372`) has `0` direct callers and `0` direct AST tests.
- `nscad::kernel::Bounds2D::is_empty` method (`nscad/include/nscad/geometry.hpp:376`) has `4` direct callers and `19` direct AST tests.
- `nscad::kernel::Bounds2D::width` method (`nscad/include/nscad/geometry.hpp:377`) has `0` direct callers and `5` direct AST tests.
- `nscad::kernel::Bounds2D::height` method (`nscad/include/nscad/geometry.hpp:378`) has `0` direct callers and `5` direct AST tests.
- `nscad::kernel::Bounds2D::area` method (`nscad/include/nscad/geometry.hpp:379`) has `0` direct callers and `1` direct AST tests.
- `nscad::kernel::Bounds2D::center` method (`nscad/include/nscad/geometry.hpp:382`) has `0` direct callers and `1` direct AST tests.
- `nscad::kernel::Bounds2D::reset` method (`nscad/include/nscad/geometry.hpp:386`) has `3` direct callers and `0` direct AST tests.

## Used By Modules

[mod-block](../sources/mod-block.md), [mod-database](../sources/mod-database.md), [mod-geometry](../sources/mod-geometry.md), [mod-hatch](../sources/mod-hatch.md), [mod-polygon](../sources/mod-polygon.md), [mod-selection](../sources/mod-selection.md), [mod-snap](../sources/mod-snap.md)

## Related Concepts and Entities

- **Concepts**: [architecture-overview](../concepts/architecture-overview.md), [deterministic-math](../concepts/deterministic-math.md), [tolerance-policy](../concepts/tolerance-policy.md)
- **Entities in the Same Header**: [BulgeArc](bulge-arc.md), [BulgeKind](bulge-kind.md), [KernelError](kernel-error.md), [Point2D](point2d.md), [Polygon2D](polygon2d.md), [ResolveBudget](resolve-budget.md), [TextHAlign](text-halign.md), [TextVAlign](text-valign.md)

<!-- AUTO-GENERATED:END -->

<!-- LIVE-REFS-COMMIT: 002b303 -->
## Synthesis

- The `Bounds2D` constructor and `expand(const Point2D&)` ignore non-finite coordinates or yield an empty box (`nscad/src/geometry/Bounds.cpp:21-32`, `nscad/src/geometry/Bounds.cpp:34-47`; header contract `nscad/include/nscad/geometry.hpp:373-374`, `nscad/include/nscad/geometry.hpp:387-389`).
- `expand(const Bounds2D&)`, `intersects`, and both `contains` overloads fail closed when any corner is non-finite (`nscad/src/geometry/Bounds.cpp:49-60`, `nscad/src/geometry/Bounds.cpp:64-91`); `SpatialIndex::insert` rejects empty boxes (`nscad/include/nscad/spatial_index.hpp:32-38`).
- Regression: `Bounds_ExpandNaNBoxIntersectsNothing` (`nscad/tests/input_gate/bounds_non_finite.cpp:71`).
