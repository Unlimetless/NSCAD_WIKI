---
type: entity
title: "Entity: BulgeKind"
description: "nscad::kernel::BulgeKind (enum): referenced by 2 core modules, cross-module C++ type (nscad/include/nscad/geometry.hpp:416)."
resource: "nscad/include/nscad/geometry.hpp"
tags: [entity, geometry, bulge-kind, core-type]
authored_by: "build_index.py"
created: "2026-12-30"
updated: "2026-12-30"
source_commit: "002b303"
human_approved: false
---

<!-- AUTO-GENERATED:START -->
# Entity: `BulgeKind`

Parent: [Main Index](../../index.md) | Source Module: [mod-geometry](../sources/mod-geometry.md) | Symbol Index: [symbol-index.md](../index/symbol-index.md)

## Summary

`nscad::kernel::BulgeKind` (`enum`) is a C++ entity defined at `nscad/include/nscad/geometry.hpp:416` and referenced by `2` core modules.

## Main Claims

- `nscad::kernel::BulgeKind` (`enum`) type is defined at `nscad/include/nscad/geometry.hpp:416` and is referenced by `2` core modules.
- The defining header `nscad/include/nscad/geometry.hpp:1` is `#include`d by `57` core files in total.

## Used By Modules

[mod-database](../sources/mod-database.md), [mod-geometry](../sources/mod-geometry.md)

## Related Concepts and Entities

- **Concepts**: [architecture-overview](../concepts/architecture-overview.md), [deterministic-math](../concepts/deterministic-math.md), [tolerance-policy](../concepts/tolerance-policy.md)
- **Entities in the Same Header**: [Bounds2D](bounds2d.md), [BulgeArc](bulge-arc.md), [KernelError](kernel-error.md), [Point2D](point2d.md), [Polygon2D](polygon2d.md), [ResolveBudget](resolve-budget.md), [TextHAlign](text-halign.md), [TextVAlign](text-valign.md)

<!-- AUTO-GENERATED:END -->

<!-- LIVE-REFS-COMMIT: 002b303 -->
## Synthesis

## Main Claims

- `BulgeKind` is `Straight`, `Arc`, or `Degenerate`; every bulge consumer asks `bulge_kind` and none compares a raw bulge against its own threshold (`nscad/include/nscad/geometry.hpp:409-416`, `nscad/include/nscad/geometry.hpp:570-573`, `nscad/src/geometry/Geometry.cpp:462-481`).
- Classification uses sagitta `0.5 * std::abs(bulge) * chord` against `policy::GEOMETRIC_EPS`; non-finite endpoints, bulge, or chord length returns `Degenerate` (`nscad/src/geometry/Geometry.cpp:465-481`, `nscad/include/nscad/precision.hpp:31`).
