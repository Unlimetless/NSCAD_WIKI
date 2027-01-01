---
type: source
title: "Module: polygon (Polygon2D, Region, Offset & Simplify)"
description: "`Polygon2D` measurement/validation, single/multi-ring offset, slicing, `Region` and `Simplify`. (13 files, 3459 LOC)."
resource: "nscad/include/nscad/offset_rings.hpp"
tags: [module, polygon, nscad]
authored_by: "build_index.py"
created: "2026-12-30"
updated: "2026-12-30"
source_commit: "002b303"
human_approved: false
---

<!-- AUTO-GENERATED:START -->
# Module Source Card: `polygon` - Polygon2D, Region, Offset & Simplify

Parent: [Main Index](../../index.md) | Inventory: [codebase-inventory.md](../index/codebase-inventory.md) | Call Graph: [call-graph.md](../index/call-graph.md)

## Summary

`Polygon2D` measurement/validation, single/multi-ring offset, slicing, `Region` and `Simplify`.

## File & Symbol Inventory

- **Total Files**: 13 (`include/`: 5, `src/`: 8), total **3459** LOC (`nscad/include/nscad/offset_rings.hpp:1`).
- **Depends On Modules**: [boolean](mod-boolean.md), [geometry](mod-geometry.md), [internal](mod-internal.md), [policy](mod-policy.md)
- **Used By Modules**: [boolean](mod-boolean.md), [edit](mod-edit.md), [geometry](mod-geometry.md)

| Layer | File | Lines | SHA-256 |
|---|---|---|---|
| `include` | `nscad/include/nscad/offset_rings.hpp` | 74 | `bbafe8bb84411d962418a63d229be2e25ba49f1060cd58b974b4463a7d1deca2` |
| `include` | `nscad/include/nscad/polygon_offset.hpp` | 63 | `d4748e921be5dac406c654bc8438d5e9708ba01bd2aa8bcebf1d2732a991836b` |
| `include` | `nscad/include/nscad/polygon_slice.hpp` | 15 | `c43eacdbc07e5ba7a258c63a86afeb9cd1601203b86b379609fa1b678354cd2d` |
| `include` | `nscad/include/nscad/region.hpp` | 87 | `fa3923fdad66b9a860f6dbd4a1434f671066ca75c6e527a49dd8275bc732ba0b` |
| `include` | `nscad/include/nscad/simplify.hpp` | 69 | `7c424662964b3d02fcae7f2866884324d5b248c1e89a975dd1d9f070bdb27f74` |
| `src` | `nscad/src/polygon/OffsetRings.cpp` | 755 | `a5b8ca00f762555a79ce816a40e55db3126bf331ec4450374805f8fd1bcfa6a6` |
| `src` | `nscad/src/polygon/OffsetRingsCheck.cpp` | 400 | `6950952b230a406fe45c82923991dad12cccf1d23208703c54ce7c039f0b84fc` |
| `src` | `nscad/src/polygon/Polygon.cpp` | 192 | `bea181e8606f59407d81dda6b1c65e0d4ffcbf59dbbd2915a62a5bd002471663` |
| `src` | `nscad/src/polygon/PolygonOffset.cpp` | 1001 | `3993494c01b9a591ee3b2ed24c603027e9b0871c00c418e451b474ea538091cb` |
| `src` | `nscad/src/polygon/PolygonSlice.cpp` | 124 | `b76420d609be640a53f578040631a79a28fce8f67dc350534de5973878005d58` |
| `src` | `nscad/src/polygon/PolygonValidate.cpp` | 255 | `5096fb37f353869b2680d810fd0bad07f5ece82699b1171577bfe50adad9a5ce` |
| `src` | `nscad/src/polygon/Region.cpp` | 237 | `dd0330656419170a09a336a23ce579c77617055ec6c8c3474a8bb036a2343cf8` |
| `src` | `nscad/src/polygon/Simplify.cpp` | 187 | `61db180208f42d027fd440ebf0cf6a09368c09da1d7ebf3d3392312ef687c8ba` |

## Main Claims

- `struct` `nscad::kernel::(anon)::OffsetInput` type is defined in this module (`nscad/src/polygon/PolygonOffset.cpp:197`).
- `struct` `nscad::kernel::(anon)::RingState` type is defined in this module (`nscad/src/polygon/PolygonOffset.cpp:209`).
- `struct` `nscad::kernel::(anon)::ShiftedLine` type is defined in this module (`nscad/src/polygon/PolygonOffset.cpp:193`).
- `struct` `nscad::kernel::Region` type is defined in this module (`nscad/include/nscad/region.hpp:18`).
- `struct` `nscad::kernel::SimplifyResult` type is defined in this module (`nscad/include/nscad/simplify.hpp:33`).
- `struct` `nscad::kernel::detail::EdgeRun` type is defined in this module (`nscad/src/polygon/OffsetRings.cpp:246`).
- `struct` `nscad::kernel::detail::OffsetLine` type is defined in this module (`nscad/src/polygon/OffsetRings.cpp:61`).
- `struct` `nscad::kernel::detail::OnLine` type is defined in this module (`nscad/src/polygon/OffsetRings.cpp:508`).
- `struct` `nscad::kernel::detail::OutsetRegion` type is defined in this module (`nscad/src/polygon/OffsetRings.cpp:395`).
- `struct` `nscad::kernel::detail::RingOwner` type is defined in this module (`nscad/src/polygon/OffsetRings.cpp:548`).
- `struct` `nscad::kernel::detail::TaggedRing` type is defined in this module (`nscad/src/polygon/OffsetRings.cpp:614`).
- `nscad::kernel::Region::hole_count` API entry (`nscad/include/nscad/region.hpp:32`) 0 direct callers / 0 transitive (including direct) and 2 direct tests.
- `nscad::kernel::Region::area` API entry (`nscad/include/nscad/region.hpp:24`) 1 direct callers / 1 transitive (including direct) and 2 direct tests.
- `nscad::kernel::Region::empty` API entry (`nscad/include/nscad/region.hpp:31`) 0 direct callers / 0 transitive (including direct) and 0 direct tests.
- The module uses the `policy::DENOM_EPS` constant at 2 points (e.g. `nscad/src/polygon/PolygonSlice.cpp:80`).
- The module uses the `policy::GEOMETRIC_EPS` constant at 27 points (e.g. `nscad/include/nscad/region.hpp:44`).
- The module uses the `policy::MAX_COORDINATE` constant at 2 points (e.g. `nscad/src/polygon/PolygonOffset.cpp:918`).
- The module uses the `policy::MIN_LEN_SQ` constant at 8 points (e.g. `nscad/src/polygon/Polygon.cpp:80`).
- The module uses the `policy::PARALLEL_REL_TOL` constant at 2 points (e.g. `nscad/src/polygon/OffsetRings.cpp:523`).
- The module uses the `policy::REL_TOL` constant at 1 points (e.g. `nscad/src/polygon/PolygonOffset.cpp:70`).
- Exact/angle helper `exact_range_ok` is called at 2 points (e.g. `nscad/src/polygon/OffsetRingsCheck.cpp:342`).
- Exact/angle helper `on_closed_segment` is called at 7 points (e.g. `nscad/src/polygon/OffsetRingsCheck.cpp:120`).
- Exact/angle helper `orient_sign` is called at 11 points (e.g. `nscad/src/polygon/OffsetRingsCheck.cpp:119`).
- Exact/angle helper `segments_meet` is called at 3 points (e.g. `nscad/src/polygon/OffsetRingsCheck.cpp:94`).

## Direct AST Test Coverage

- `nscad/tests/boolean/coincidence_predicate_contract.cpp`
- `nscad/tests/boolean/eps_boundary_contract.cpp`
- `nscad/tests/geometry/boolean_basics.cpp`
- `nscad/tests/geometry/boolean_holes.cpp`
- `nscad/tests/geometry/boolean_pinch.cpp`
- `nscad/tests/geometry/concave_ortho_offset.cpp`
- `nscad/tests/geometry/concave_ortho_offset_closure.cpp`
- `nscad/tests/geometry/concave_ortho_offset_notch.cpp`
- `nscad/tests/geometry/concave_ortho_placement_locks.cpp`
- `nscad/tests/geometry/concave_ortho_real_scale_boolean.cpp`
- `nscad/tests/geometry/concave_ortho_real_scale_offset.cpp`
- `nscad/tests/geometry/concave_ortho_shapes.h`
- `nscad/tests/geometry/geometry_primitives.cpp`
- `nscad/tests/geometry/hatch.cpp`
- `nscad/tests/geometry/offset_rings.cpp`
- `nscad/tests/geometry/polygon_basics.cpp`
- `nscad/tests/geometry/polygon_offset.cpp`
- `nscad/tests/geometry/polygon_slice.cpp`
- `nscad/tests/geometry/polygon_validate.cpp`
- `nscad/tests/geometry/region_basics.cpp`
- *(+15 more tests; full list in [test-coverage-map.md](../index/test-coverage-map.md))*

## Related Entities and Concepts

- **Concepts**: [polygon-offset-and-rings](../concepts/polygon-offset-and-rings.md), [polygon-boolean-csg](../concepts/polygon-boolean-csg.md), [exact-predicates](../concepts/exact-predicates.md), [tolerance-policy](../concepts/tolerance-policy.md)
- **Entities**: [Bounds2D](../entities/bounds2d.md), [KernelError](../entities/kernel-error.md), [Point2D](../entities/point2d.md), [PolyBoolResult](../entities/poly-bool-result.md), [Polygon2D](../entities/polygon2d.md), [PolygonBoolOp](../entities/polygon-bool-op.md), [Region](../entities/region.md)

<!-- AUTO-GENERATED:END -->

## Synthesis

*(No manual synthesis note yet.)*
