---
type: concept
title: "2D Polygon Boolean (CSG) and Region"
description: "Union, Intersection, Difference and Xor operations on a planar arrangement."
resource: "nscad/include/nscad/polygon_boolean.hpp"
tags: [concept, boolean, csg, topology, region]
authored_by: "setup"
created: "2026-12-07"
updated: "2026-12-30"
source_commit: "002b303"
human_approved: false
---

<!-- LIVE-REFS-COMMIT: 002b303 -->
# 2D Polygon Boolean (CSG) and `Region`

Parent: [Main Index](../../index.md) | Modules: [mod-boolean](../sources/mod-boolean.md), [mod-polygon](../sources/mod-polygon.md)

## Summary

`polygon_boolean` solves the four 2D CSG operations (`Union`, `Intersection`, `Difference`, `Xor`) in a single planar arrangement (`Arrangement`) pipeline without an external library and returns the results in the [Region](../entities/region.md) structure.

## Main Claims

- Self-intersecting (`bow-tie`) inputs are rejected and `KernelError::SelfIntersectingPolygon` is written to the `PolyBoolResult::error` field; on topology errors `BooleanTopologyError` is returned instead of partial output (`nscad/include/nscad/polygon_boolean.hpp:41-52`, `nscad/include/nscad/polygon_boolean.hpp:74-85`).
- Every point-edge coincidence decision is made by a single `internal::coincident(p, a, b)` (`<= GEOMETRIC_EPS`) predicate, and node placement is clustered so that it deviates from each input vertex by at most `GEOMETRIC_EPS` (`nscad/src/boolean/PolygonBoolean.cpp:68-90`).
- Proper intersections between edges are computed via `proper_crossing` / `canonical_crossing` (`nscad/src/boolean/PolygonBoolean.cpp:648-671`, `nscad/src/boolean/PolygonBoolean.cpp:677-685`).
- `PolyBoolResult::polygons` orders the outer boundaries (CCW) first and the holes (CW) after; `shapes` holds the hierarchical `PolygonWithHoles` (`Region`) list (`nscad/include/nscad/polygon_boolean.hpp:24-32`).
- `region_union_polygon(R, C)` builds the region-polygon union with the relation `(O union C) \ union(H_i \ C)` (`nscad/include/nscad/region.hpp:65-83`).

## Related Modules and Entities

- Modules: [mod-boolean](../sources/mod-boolean.md), [mod-polygon](../sources/mod-polygon.md), [mod-hatch](../sources/mod-hatch.md)
- Entities: [region.md](../entities/region.md), [polygon2d.md](../entities/polygon2d.md), [kernel-error.md](../entities/kernel-error.md)

## Synthesis

- The `polygon_boolean` function is called directly by `Region` (`nscad/src/polygon/Region.cpp:171`, `nscad/src/polygon/Region.cpp:179`) and `OffsetRings` (`nscad/src/polygon/OffsetRings.cpp:376`, `nscad/src/polygon/OffsetRings.cpp:412`, `nscad/src/polygon/OffsetRings.cpp:436`).
