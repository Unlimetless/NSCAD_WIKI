---
type: source
title: "Module: polygon (Polygon2D, Region, Offset & Simplify)"
description: "`Polygon2D` measurement/validation, single/multi-ring offset, slicing, `Region` and `Simplify`. (13 files, 3441 LOC)."
resource: "nscad/include/nscad/offset_rings.hpp"
tags: [module, polygon, nscad]
authored_by: "build_index.py"
created: "2026-12-20"
updated: "2026-12-20"
source_commit: "0a2ff18"
human_approved: false
---

<!-- AUTO-GENERATED:START -->
# Module Source Card: `polygon` - Polygon2D, Region, Offset & Simplify

Parent: [Main Index](../../index.md) | Inventory: [codebase-inventory.md](../index/codebase-inventory.md) | Call Graph: [call-graph.md](../index/call-graph.md)

## Summary

`Polygon2D` measurement/validation, single/multi-ring offset, slicing, `Region` and `Simplify`.

## File & Symbol Inventory

- **Total Files**: 13 (`include/`: 5, `src/`: 8), total **3441** LOC (`nscad/include/nscad/offset_rings.hpp:1`).
- **Depends On Modules**: [boolean](mod-boolean.md), [geometry](mod-geometry.md), [internal](mod-internal.md), [policy](mod-policy.md)
- **Used By Modules**: [boolean](mod-boolean.md), [edit](mod-edit.md), [geometry](mod-geometry.md)

| Layer | File | Lines | SHA-256 |
|---|---|---|---|
| `include` | `nscad/include/nscad/offset_rings.hpp` | 74 | `bbafe8bb84411d962418a63d229be2e25ba49f1060cd58b974b4463a7d1deca2` |
| `include` | `nscad/include/nscad/polygon_offset.hpp` | 63 | `d4748e921be5dac406c654bc8438d5e9708ba01bd2aa8bcebf1d2732a991836b` |
| `include` | `nscad/include/nscad/polygon_slice.hpp` | 15 | `c43eacdbc07e5ba7a258c63a86afeb9cd1601203b86b379609fa1b678354cd2d` |
| `include` | `nscad/include/nscad/region.hpp` | 85 | `5a97095227129fa6e5db251c8edc833de51b19ea02137d6caa2d5b2ac34c9825` |
| `include` | `nscad/include/nscad/simplify.hpp` | 69 | `7c424662964b3d02fcae7f2866884324d5b248c1e89a975dd1d9f070bdb27f74` |
| `src` | `nscad/src/polygon/OffsetRings.cpp` | 755 | `6089d482b8f8f64231d64ed5672339d2e1e80291e10f9aa3ade5a00bf329f46b` |
| `src` | `nscad/src/polygon/OffsetRingsCheck.cpp` | 400 | `04b0dbdb9f0dc779d52ef10809fedc5219c84eb5de1ac53a4168d7887d56d904` |
| `src` | `nscad/src/polygon/Polygon.cpp` | 182 | `22b0eea6b2b47d5bae146cd59f55311b9e63b6c3df9663b263e95e5f3f695901` |
| `src` | `nscad/src/polygon/PolygonOffset.cpp` | 1000 | `111e35ca02e5440e51e8f38e333034c4a751442fe00c86b9c3f399b0b774abe9` |
| `src` | `nscad/src/polygon/PolygonSlice.cpp` | 117 | `b3f584e48f251fab69ad12273b30d639c0e11a83ea97165d39392e00a7d17188` |
| `src` | `nscad/src/polygon/PolygonValidate.cpp` | 254 | `9fc48e54c0ad5b412a55d07676a54f0a81fa8e4b08ff4d5b1fe2e40e612b9595` |
| `src` | `nscad/src/polygon/Region.cpp` | 240 | `251d0cebaac80d02bb708b0e5e688270e75750999f1332dc7df7292be5991ba3` |
| `src` | `nscad/src/polygon/Simplify.cpp` | 187 | `61db180208f42d027fd440ebf0cf6a09368c09da1d7ebf3d3392312ef687c8ba` |

## Main Claims

- `struct` `nscad::kernel::(anon)::OffsetInput` type is defined in this module (`nscad/src/polygon/PolygonOffset.cpp:200`).
- `struct` `nscad::kernel::(anon)::RingState` type is defined in this module (`nscad/src/polygon/PolygonOffset.cpp:212`).
- `struct` `nscad::kernel::(anon)::ShiftedLine` type is defined in this module (`nscad/src/polygon/PolygonOffset.cpp:196`).
- `struct` `nscad::kernel::Region` type is defined in this module (`nscad/include/nscad/region.hpp:17`).
- `struct` `nscad::kernel::SimplifyResult` type is defined in this module (`nscad/include/nscad/simplify.hpp:33`).
- `struct` `nscad::kernel::detail::EdgeRun` type is defined in this module (`nscad/src/polygon/OffsetRings.cpp:246`).
- `struct` `nscad::kernel::detail::OffsetLine` type is defined in this module (`nscad/src/polygon/OffsetRings.cpp:60`).
- `struct` `nscad::kernel::detail::OnLine` type is defined in this module (`nscad/src/polygon/OffsetRings.cpp:508`).
- `struct` `nscad::kernel::detail::OutsetRegion` type is defined in this module (`nscad/src/polygon/OffsetRings.cpp:395`).
- `struct` `nscad::kernel::detail::RingOwner` type is defined in this module (`nscad/src/polygon/OffsetRings.cpp:548`).
- `struct` `nscad::kernel::detail::TaggedRing` type is defined in this module (`nscad/src/polygon/OffsetRings.cpp:614`).
- `nscad::kernel::Region::hole_count` API entry (`nscad/include/nscad/region.hpp:31`) 0 direct callers / 0 transitive (including direct) and 2 direct tests.
- `nscad::kernel::Region::area` API entry (`nscad/include/nscad/region.hpp:23`) 1 direct callers / 1 transitive (including direct) and 2 direct tests.
- `nscad::kernel::Region::empty` API entry (`nscad/include/nscad/region.hpp:30`) 0 direct callers / 0 transitive (including direct) and 0 direct tests.
- The module uses the `policy::ANGLE_EPS` constant at 3 points (e.g. `nscad/src/polygon/OffsetRings.cpp:78`).
- The module uses the `policy::DENOM_EPS` constant at 2 points (e.g. `nscad/src/polygon/PolygonSlice.cpp:78`).
- The module uses the `policy::GEOMETRIC_EPS` constant at 29 points (e.g. `nscad/include/nscad/region.hpp:42`).
- The module uses the `policy::MAX_COORDINATE` constant at 2 points (e.g. `nscad/src/polygon/PolygonOffset.cpp:917`).
- The module uses the `policy::MIN_LEN_SQ` constant at 9 points (e.g. `nscad/src/polygon/Polygon.cpp:79`).
- The module uses the `policy::PARALLEL_REL_TOL` constant at 3 points (e.g. `nscad/src/polygon/OffsetRings.cpp:523`).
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
