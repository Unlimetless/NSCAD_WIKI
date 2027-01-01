---
type: entity
title: "Entity: KernelError"
description: "nscad::kernel::KernelError (enum): referenced by 14 core modules, cross-module C++ type (nscad/include/nscad/geometry.hpp:47)."
resource: "nscad/include/nscad/geometry.hpp"
tags: [entity, geometry, kernel-error, core-type]
authored_by: "build_index.py"
created: "2026-12-30"
updated: "2026-12-30"
source_commit: "002b303"
human_approved: false
---

<!-- AUTO-GENERATED:START -->
# Entity: `KernelError`

Parent: [Main Index](../../index.md) | Source Module: [mod-geometry](../sources/mod-geometry.md) | Symbol Index: [symbol-index.md](../index/symbol-index.md)

## Summary

`nscad::kernel::KernelError` (`enum`) is a C++ entity defined at `nscad/include/nscad/geometry.hpp:47` and referenced by `14` core modules.

## Main Claims

- `nscad::kernel::KernelError` (`enum`) type is defined at `nscad/include/nscad/geometry.hpp:47` and is referenced by `14` core modules.
- The defining header `nscad/include/nscad/geometry.hpp:1` is `#include`d by `57` core files in total.

## Used By Modules

[mod-block](../sources/mod-block.md), [mod-boolean](../sources/mod-boolean.md), [mod-constraint](../sources/mod-constraint.md), [mod-database](../sources/mod-database.md), [mod-dimension](../sources/mod-dimension.md), [mod-edit](../sources/mod-edit.md), [mod-format](../sources/mod-format.md), [mod-geometry](../sources/mod-geometry.md), [mod-hatch](../sources/mod-hatch.md), [mod-polygon](../sources/mod-polygon.md), [mod-selection](../sources/mod-selection.md), [mod-snap](../sources/mod-snap.md), [mod-tables](../sources/mod-tables.md), [mod-undo](../sources/mod-undo.md)

## Related Concepts and Entities

- **Concepts**: [architecture-overview](../concepts/architecture-overview.md), [deterministic-math](../concepts/deterministic-math.md), [tolerance-policy](../concepts/tolerance-policy.md)
- **Entities in the Same Header**: [Bounds2D](bounds2d.md), [BulgeArc](bulge-arc.md), [BulgeKind](bulge-kind.md), [Point2D](point2d.md), [Polygon2D](polygon2d.md), [ResolveBudget](resolve-budget.md), [TextHAlign](text-halign.md), [TextVAlign](text-valign.md)

<!-- AUTO-GENERATED:END -->

<!-- LIVE-REFS-COMMIT: 002b303 -->
## Synthesis

- `KernelError` is defined as an exception-free error channel based on `uint8_t` and new values are appended at the end (`nscad/include/nscad/geometry.hpp:45-47`); the default of the `NSCAD_ENABLE_EXCEPTIONS` option is `OFF` (`nscad/CMakeLists.txt:126`) and when it is off the kernel is compiled with `-fno-exceptions` on GCC/Clang (`nscad/CMakeLists.txt:426-428`).
