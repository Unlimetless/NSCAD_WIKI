---
type: source
title: "Module: snap (Object Snap Engine)"
description: "Object snap (`SnapEngine`), orthogonal/polar/grid and intersection pair limit. (2 files, 848 LOC)."
resource: "nscad/include/nscad/snap_engine.hpp"
tags: [module, snap, nscad]
authored_by: "build_index.py"
created: "2026-12-20"
updated: "2026-12-20"
source_commit: "0a2ff18"
human_approved: false
---

<!-- AUTO-GENERATED:START -->
# Module Source Card: `snap` - Object Snap Engine

Parent: [Main Index](../../index.md) | Inventory: [codebase-inventory.md](../index/codebase-inventory.md) | Call Graph: [call-graph.md](../index/call-graph.md)

## Summary

Object snap (`SnapEngine`), orthogonal/polar/grid and intersection pair limit.

## File & Symbol Inventory

- **Total Files**: 2 (`include/`: 1, `src/`: 1), total **848** LOC (`nscad/include/nscad/snap_engine.hpp:1`).
- **Depends On Modules**: [database](mod-database.md), [edit](mod-edit.md), [geometry](mod-geometry.md), [internal](mod-internal.md), [math](mod-math.md), [policy](mod-policy.md)
- **Used By Modules**: *(none)*

| Layer | File | Lines | SHA-256 |
|---|---|---|---|
| `include` | `nscad/include/nscad/snap_engine.hpp` | 151 | `7122628247e4dd01ba10154b06fbbc7ada6ccd185ad454f29f8d906d35288216` |
| `src` | `nscad/src/snap/SnapEngine.cpp` | 697 | `d04e0b48015690279ebe1c12ee95ec1a1a75cc82ecc0ce744f447142e806026f` |

## Main Claims

- `struct` `nscad::kernel::(anon)::NearCandidate` type is defined in this module (`nscad/src/snap/SnapEngine.cpp:181`).
- `class` `nscad::kernel::SnapEngine` type is defined in this module (`nscad/include/nscad/snap_engine.hpp:91`).
- `using` `nscad::kernel::SnapFlags` type is defined in this module (`nscad/include/nscad/snap_engine.hpp:29`).
- `enum` `nscad::kernel::SnapMode` type is defined in this module (`nscad/include/nscad/snap_engine.hpp:17`).
- `struct` `nscad::kernel::SnapResult` type is defined in this module (`nscad/include/nscad/snap_engine.hpp:68`).
- `nscad::kernel::SnapEngine::set_tolerance` API entry (`nscad/include/nscad/snap_engine.hpp:107`) 0 direct callers / 0 transitive (including direct) and 0 direct tests.
- `nscad::kernel::SnapEngine::set_active_modes` API entry (`nscad/include/nscad/snap_engine.hpp:103`) 0 direct callers / 0 transitive (including direct) and 1 direct tests.
- `nscad::kernel::SnapEngine::SnapEngine` API entry (`nscad/include/nscad/snap_engine.hpp:95`) 0 direct callers / 0 transitive (including direct) and 0 direct tests.
- `nscad::kernel::snap_supports` API entry (`nscad/include/nscad/snap_engine.hpp:42`) 1 direct callers / 1 transitive (including direct) and 1 direct tests.
- `nscad::kernel::SnapEngine::active_modes` API entry (`nscad/include/nscad/snap_engine.hpp:104`) 0 direct callers / 0 transitive (including direct) and 1 direct tests.
- `nscad::kernel::SnapEngine::tolerance` API entry (`nscad/include/nscad/snap_engine.hpp:110`) 0 direct callers / 0 transitive (including direct) and 1 direct tests.
- `nscad::kernel::SnapEngine::supports` API entry (`nscad/include/nscad/snap_engine.hpp:99`) 0 direct callers / 0 transitive (including direct) and 1 direct tests.
- The module uses the `policy::ANGLE_EPS` constant at 2 points (e.g. `nscad/src/snap/SnapEngine.cpp:591`).
- The module uses the `policy::GEOMETRIC_EPS` constant at 11 points (e.g. `nscad/src/snap/SnapEngine.cpp:74`).
- The module uses the `policy::MAX_SNAP_PAIR_TESTS` constant at 1 points (e.g. `nscad/src/snap/SnapEngine.cpp:440`).
- The module uses the `policy::MIN_LEN_SQ` constant at 1 points (e.g. `nscad/src/snap/SnapEngine.cpp:92`).
- Deterministic `math::acos` is called at 1 points (e.g. `nscad/src/snap/SnapEngine.cpp:668`).
- Deterministic `math::atan2` is called at 10 points (e.g. `nscad/src/snap/SnapEngine.cpp:366`).
- Deterministic `math::sincos` is called at 1 points (e.g. `nscad/src/snap/SnapEngine.cpp:624`).

## Direct AST Test Coverage

- `nscad/tests/geometry/bulge_arc_math.cpp`
- `nscad/tests/geometry/concave_ortho_placement_locks.cpp`
- `nscad/tests/geometry/grip_points_stretch.cpp`
- `nscad/tests/geometry/snap_engine.cpp`
- `nscad/tests/geometry/snap_intersection.cpp`
- `nscad/tests/geometry/snap_pair_cap.cpp`
- `nscad/tests/input_gate/transform_snap_errors.cpp`
- `nscad/tests/test_includes.cpp`
- `nscad/tests/test_math_migration_edit.cpp`

## Related Entities and Concepts

- **Concepts**: [cad-editing-and-spatial](../concepts/cad-editing-and-spatial.md), [tolerance-policy](../concepts/tolerance-policy.md)
- **Entities**: [Bounds2D](../entities/bounds2d.md), [CadDatabase](../entities/cad-database.md), [CadEntity](../entities/cad-entity.md), [EntityType](../entities/entity-type.md), [GripPoint](../entities/grip-point.md), [KernelError](../entities/kernel-error.md), [Point2D](../entities/point2d.md)

<!-- AUTO-GENERATED:END -->

## Synthesis

*(No manual synthesis note yet.)*
