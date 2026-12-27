---
type: entity
title: "Entity: BulgeArc"
description: "nscad::kernel::BulgeArc (struct): referenced by 3 core modules, cross-module C++ type (nscad/include/nscad/geometry.hpp:408)."
resource: "nscad/include/nscad/geometry.hpp"
tags: [entity, geometry, bulge-arc, core-type]
authored_by: "build_index.py"
created: "2026-12-27"
updated: "2026-12-27"
source_commit: "ccc7519"
human_approved: false
---

<!-- AUTO-GENERATED:START -->
# Entity: `BulgeArc`

Parent: [Main Index](../../index.md) | Source Module: [mod-geometry](../sources/mod-geometry.md) | Symbol Index: [symbol-index.md](../index/symbol-index.md)

## Summary

`nscad::kernel::BulgeArc` (`struct`) is a C++ entity defined at `nscad/include/nscad/geometry.hpp:408` and referenced by `3` core modules.

## Main Claims

- `nscad::kernel::BulgeArc` (`struct`) type is defined at `nscad/include/nscad/geometry.hpp:408` and is referenced by `3` core modules.
- The defining header `nscad/include/nscad/geometry.hpp:1` is `#include`d by `56` core files in total.

## Used By Modules

[mod-database](../sources/mod-database.md), [mod-edit](../sources/mod-edit.md), [mod-geometry](../sources/mod-geometry.md)

## Related Concepts and Entities

- **Concepts**: [architecture-overview](../concepts/architecture-overview.md), [deterministic-math](../concepts/deterministic-math.md), [tolerance-policy](../concepts/tolerance-policy.md)
- **Entities in the Same Header**: [Bounds2D](bounds2d.md), [BulgeKind](bulge-kind.md), [KernelError](kernel-error.md), [Point2D](point2d.md), [Polygon2D](polygon2d.md), [ResolveBudget](resolve-budget.md), [TextHAlign](text-halign.md), [TextVAlign](text-valign.md)

<!-- AUTO-GENERATED:END -->

<!-- LIVE-REFS-COMMIT: ccc7519 -->
## Synthesis

## Main Claims

- `bulge_arc` is the single conversion from DXF bulge to centre, radius, signed sweep, and arc midpoint; it returns `false` when `bulge_kind` is not `Arc` or when any computed field is non-finite (`nscad/include/nscad/geometry.hpp:403-414`, `nscad/include/nscad/geometry.hpp:577-581`, `nscad/src/geometry/Geometry.cpp:495-531`).
- `bulge_midpoint`, `bulge_segment_length`, and `bulge_segment_area` call `bulge_arc` on `Arc` segments and fall back to chord metrics only for finite Straight or finite short-chord Degenerate segments; invalid input returns quiet NaN (`nscad/src/geometry/Geometry.cpp:548-625`, `nscad/include/nscad/geometry.hpp:582-599`).
