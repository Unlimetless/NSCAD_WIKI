---
type: concept
title: "Polygon Offset and Multi-Ring (OffsetRings)"
description: "Single-ring mitered offset(), multi-ring provisional boolean offset_rings() and conservative OffsetRingsCheck verification."
resource: "nscad/include/nscad/offset_rings.hpp"
tags: [concept, offset, miter, polygon, verification]
authored_by: "setup"
created: "2026-12-07"
updated: "2026-12-30"
source_commit: "002b303"
human_approved: false
---

<!-- LIVE-REFS-COMMIT: 002b303 -->
# Polygon Offset and Multi-Ring (`offset` / `offset_rings`)

Parent: [Main Index](../../index.md) | Module: [mod-polygon](../sources/mod-polygon.md), [mod-boolean](../sources/mod-boolean.md)

## Summary

NSCAD offers a two-stage offsetting architecture: the fast `offset()`/`offset_edges()` that returns a single simple ring, and `offset_rings()` that produces the multiple rings that split in narrowing regions.

## Main Claims

- `offset()` and `offset_edges()` apply a positive distance along the left normal of a CCW ring; on `miter_limit < 1` or non-finite input they return an empty polygon without setting an error code (`nscad/include/nscad/polygon_offset.hpp:11-20`, `nscad/include/nscad/polygon_offset.hpp:52`, `nscad/include/nscad/polygon_offset.hpp:54-59`).
- When `offset()` returns empty, `offset_rings()` builds the multiple rings by merging/subtracting each edge's strip and the convex corner piece through the kernel's own `polygon_boolean` engine (`nscad/include/nscad/offset_rings.hpp:11-32`, `nscad/src/polygon/OffsetRings.cpp:738-752`).
- Since the multi-step boolean construction is considered provisional (`provisional`), every result list is verified against the original source with `check_offset_rings` in `OffsetRingsCheck.cpp` before it is returned (`nscad/include/nscad/offset_rings.hpp:49-60`, `nscad/src/polygon/OffsetRingsCheck.cpp:1-25`).
- `OffsetRingsCheck.cpp` checks exact simplicity/disjointness with `orient_sign` and the `|distance| - GEOMETRIC_EPS` clearance lower bound with the forward error margin `kSlack = 16.0 * kUnit` (`nscad/src/polygon/OffsetRingsCheck.cpp:49-50`, `nscad/src/polygon/OffsetRingsCheck.cpp:339-398`).

## Related Modules and Entities

- Modules: [mod-polygon](../sources/mod-polygon.md), [mod-boolean](../sources/mod-boolean.md), [mod-edit](../sources/mod-edit.md)
- Entities: [polygon2d.md](../entities/polygon2d.md)
- Concepts: [exact-predicates.md](exact-predicates.md), [polygon-boolean-csg.md](polygon-boolean-csg.md)

## Synthesis

- `OffsetRingsCheck` is a conservative gate that does not accept an erroneous list; if any verification fails, an empty vector is returned instead of a partial result (`nscad/include/nscad/offset_rings.hpp:58-66`, `nscad/src/polygon/OffsetRingsCheck.cpp:6-10`).
