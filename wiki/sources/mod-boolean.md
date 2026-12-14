---
type: source
title: "Module: boolean (Polygon Boolean (2D CSG))"
description: "On a planar arrangement of `Union`, `Intersection`, `Difference` and `Xor`. (2 files, 1974 LOC)."
resource: "nscad/include/nscad/polygon_boolean.hpp"
tags: [module, boolean, nscad]
authored_by: "build_index.py"
created: "2026-12-13"
updated: "2026-12-13"
source_commit: "0730f1e"
human_approved: false
---

<!-- AUTO-GENERATED:START -->
# Module Source Card: `boolean` - Polygon Boolean (2D CSG)

Parent: [Main Index](../../index.md) | Inventory: [codebase-inventory.md](../index/codebase-inventory.md) | Call Graph: [call-graph.md](../index/call-graph.md)

## Summary

On a planar arrangement of `Union`, `Intersection`, `Difference` and `Xor`.

## File & Symbol Inventory

- **Total Files**: 2 (`include/`: 1, `src/`: 1), total **1974** LOC (`nscad/include/nscad/polygon_boolean.hpp:1`).
- **Depends On Modules**: [geometry](mod-geometry.md), [internal](mod-internal.md), [math](mod-math.md), [policy](mod-policy.md), [polygon](mod-polygon.md)
- **Used By Modules**: [hatch](mod-hatch.md), [polygon](mod-polygon.md)

| Layer | File | Lines | SHA-256 |
|---|---|---|---|
| `include` | `nscad/include/nscad/polygon_boolean.hpp` | 89 | `1a7bb1d99c8ef45f7bf6696b1bcf945b1b082522523f7c11726deb61ec6adc4c` |
| `src` | `nscad/src/boolean/PolygonBoolean.cpp` | 1885 | `db23e8e647dc4a398dcc95b46502cad9f6d82b2b86a5cdb3af419bffce41bb0d` |

## Main Claims

- `struct` `nscad::kernel::(anon)::Arrangement` type is defined in this module (`nscad/src/boolean/PolygonBoolean.cpp:338`).
- `struct` `nscad::kernel::(anon)::BoundaryEdge` type is defined in this module (`nscad/src/boolean/PolygonBoolean.cpp:1229`).
- `struct` `nscad::kernel::(anon)::Piece` type is defined in this module (`nscad/src/boolean/PolygonBoolean.cpp:1031`).
- `class` `nscad::kernel::(anon)::RayIndex` type is defined in this module (`nscad/src/boolean/PolygonBoolean.cpp:1117`).
- `struct` `nscad::kernel::(anon)::RingEdges` type is defined in this module (`nscad/src/boolean/PolygonBoolean.cpp:360`).
- `struct` `nscad::kernel::(anon)::Segment` type is defined in this module (`nscad/src/boolean/PolygonBoolean.cpp:1053`).
- `struct` `nscad::kernel::(anon)::Sides` type is defined in this module (`nscad/src/boolean/PolygonBoolean.cpp:1192`).
- `struct` `nscad::kernel::(anon)::Step` type is defined in this module (`nscad/src/boolean/PolygonBoolean.cpp:1330`).
- `struct` `nscad::kernel::PolyBoolResult` type is defined in this module (`nscad/include/nscad/polygon_boolean.hpp:26`).
- `enum` `nscad::kernel::PolygonBoolOp` type is defined in this module (`nscad/include/nscad/polygon_boolean.hpp:13`).
- `using` `nscad::kernel::PolygonWithHoles` type is defined in this module (`nscad/include/nscad/polygon_boolean.hpp:24`).
- `nscad::kernel::PolyBoolResult::piece_count` API entry (`nscad/include/nscad/polygon_boolean.hpp:55`) 0 direct callers / 0 transitive (including direct) and 4 direct tests.
- `nscad::kernel::PolyBoolResult::total_shape_area` API entry (`nscad/include/nscad/polygon_boolean.hpp:62`) 0 direct callers / 0 transitive (including direct) and 15 direct tests.
- `nscad::kernel::PolyBoolResult::empty` API entry (`nscad/include/nscad/polygon_boolean.hpp:54`) 0 direct callers / 0 transitive (including direct) and 7 direct tests.
- `nscad::kernel::PolyBoolResult::has_holes` API entry (`nscad/include/nscad/polygon_boolean.hpp:56`) 2 direct callers / 8 transitive (including direct) and 1 direct tests.
- The module uses the `policy::GEOMETRIC_EPS` constant at 12 points (e.g. `nscad/src/boolean/PolygonBoolean.cpp:316`).
- Deterministic `math::atan2` is called at 1 points (e.g. `nscad/src/boolean/PolygonBoolean.cpp:1271`).
- Exact/angle helper `exact_proper_crossing` is called at 1 points (e.g. `nscad/src/boolean/PolygonBoolean.cpp:652`).
- Exact/angle helper `exact_range_ok` is called at 4 points (e.g. `nscad/src/boolean/PolygonBoolean.cpp:650`).
- Exact/angle helper `proper_crossing` is called at 1 points (e.g. `nscad/src/boolean/PolygonBoolean.cpp:684`).

## Direct AST Test Coverage

- `nscad/tests/boolean/coincidence_predicate_contract.cpp`
- `nscad/tests/boolean/eps_boundary_contract.cpp`
- `nscad/tests/boolean/near_collinear_contract.cpp`
- `nscad/tests/geometry/boolean_basics.cpp`
- `nscad/tests/geometry/boolean_characterization.cpp`
- `nscad/tests/geometry/boolean_coincident_touching.cpp`
- `nscad/tests/geometry/boolean_holes.cpp`
- `nscad/tests/geometry/boolean_opposite_shared_edge.cpp`
- `nscad/tests/geometry/boolean_pinch.cpp`
- `nscad/tests/geometry/boolean_regularized_contracts.cpp`
- `nscad/tests/geometry/boolean_self_intersection.cpp`
- `nscad/tests/geometry/boolean_xor.cpp`
- `nscad/tests/geometry/concave_ortho_boolean_placement.cpp`
- `nscad/tests/geometry/concave_ortho_real_scale_boolean.cpp`
- `nscad/tests/geometry/concave_ortho_shapes.h`
- `nscad/tests/input_gate/operation_result_errors.cpp`
- `nscad/tests/performance/allocation_failure_policy.cpp`
- `nscad/tests/test_includes.cpp`
- `nscad/tests/test_main.cpp`
- `nscad/tests/test_math_migration_boolean.cpp`
- *(+3 more tests; full list in [test-coverage-map.md](../index/test-coverage-map.md))*

## Related Entities and Concepts

- **Concepts**: [polygon-boolean-csg](../concepts/polygon-boolean-csg.md), [exact-predicates](../concepts/exact-predicates.md), [tolerance-policy](../concepts/tolerance-policy.md)
- **Entities**: [KernelError](../entities/kernel-error.md), [Point2D](../entities/point2d.md), [PolyBoolResult](../entities/poly-bool-result.md), [Polygon2D](../entities/polygon2d.md), [PolygonBoolOp](../entities/polygon-bool-op.md), [Region](../entities/region.md)

<!-- AUTO-GENERATED:END -->

## Synthesis

*(No manual synthesis note yet.)*
