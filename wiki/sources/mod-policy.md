---
type: source
title: "Module: policy (Policy & Kernel Umbrella)"
description: "Central numeric tolerance contract (`policy.hpp`) and `kernel.h` umbrella header. (2 files, 296 LOC)."
resource: "nscad/include/kernel.h"
tags: [module, policy, nscad]
authored_by: "build_index.py"
created: "2026-12-25"
updated: "2026-12-25"
source_commit: "5fbfe27"
human_approved: false
---

<!-- AUTO-GENERATED:START -->
# Module Source Card: `policy` - Policy & Kernel Umbrella

Parent: [Main Index](../../index.md) | Inventory: [codebase-inventory.md](../index/codebase-inventory.md) | Call Graph: [call-graph.md](../index/call-graph.md)

## Summary

Central numeric tolerance contract (`policy.hpp`) and `kernel.h` umbrella header.

## File & Symbol Inventory

- **Total Files**: 2 (`include/`: 2, `src/`: 0), total **296** LOC (`nscad/include/kernel.h:1`).
- **Depends On Modules**: *(none - leaf module)*
- **Used By Modules**: [block](mod-block.md), [boolean](mod-boolean.md), [constraint](mod-constraint.md), [database](mod-database.md), [dimension](mod-dimension.md), [edit](mod-edit.md), [format](mod-format.md), [geometry](mod-geometry.md), [hatch](mod-hatch.md), [internal](mod-internal.md), [polygon](mod-polygon.md), [selection](mod-selection.md), [snap](mod-snap.md), [text](mod-text.md), [undo](mod-undo.md)

| Layer | File | Lines | SHA-256 |
|---|---|---|---|
| `include` | `nscad/include/kernel.h` | 46 | `ec02f02ed28405a0aa3d5fabf9798491de40caad714743a934e2fcf165800030` |
| `include` | `nscad/include/nscad/policy.hpp` | 250 | `19be26ba9f9828f81f01e4efb18afbda892f3b22320ea69b8f352b696077c7a9` |

## Main Claims

- `nscad::kernel::policy::nearly_equal` API entry (`nscad/include/nscad/policy.hpp:122`) 2 direct callers / 12 transitive (including direct) and 1 direct tests.
- `nscad::kernel::policy::checked_stream_size` API entry (`nscad/include/nscad/policy.hpp:239`) 1 direct callers / 2 transitive (including direct) and 1 direct tests.
- `nscad::kernel::policy::checked_ceil_to_size` API entry (`nscad/include/nscad/policy.hpp:200`) 1 direct callers / 8 transitive (including direct) and 2 direct tests.
- `nscad::kernel::policy::checked_ceil_to_int64` API entry (`nscad/include/nscad/policy.hpp:162`) 1 direct callers / 1 transitive (including direct) and 1 direct tests.
- `nscad::kernel::policy::checked_floor_to_size` API entry (`nscad/include/nscad/policy.hpp:189`) 1 direct callers / 16 transitive (including direct) and 2 direct tests.
- `nscad::kernel::policy::checked_floor_to_int64` API entry (`nscad/include/nscad/policy.hpp:151`) 1 direct callers / 1 transitive (including direct) and 1 direct tests.
- `nscad::kernel::policy::is_zero` API entry (`nscad/include/nscad/policy.hpp:126`) 14 direct callers / 82 transitive (including direct) and 1 direct tests.
- The module defines the `policy::ANGLE_ABS` constant (`nscad/include/nscad/policy.hpp:32`); with 1 direct uses across the kernel (e.g. `nscad/src/internal/tolerance.hpp:55`).
- The module defines the `policy::ANGLE_EPS` constant (`nscad/include/nscad/policy.hpp:27`); with 18 direct uses across the kernel (e.g. `nscad/src/block/BlockMath.cpp:193`) and 1 aliases (e.g. `nscad/include/nscad/geometry.hpp:30`).
- The module defines the `policy::AREA_EPS` constant (`nscad/include/nscad/policy.hpp:41`); with 2 direct uses across the kernel (e.g. `nscad/src/selection/SpatialIndex.cpp:141`).
- The module defines the `policy::DENOM_EPS` constant (`nscad/include/nscad/policy.hpp:42`); with 2 direct uses across the kernel (e.g. `nscad/src/polygon/PolygonSlice.cpp:78`).
- The module defines the `policy::DET_EPS` constant (`nscad/include/nscad/policy.hpp:40`); with 1 direct uses across the kernel (e.g. `nscad/include/nscad/transform2d.hpp:114`).
- The module defines the `policy::DIM_CHAIN_MERGE_DIST` constant (`nscad/include/nscad/policy.hpp:53`); with 1 direct uses across the kernel (e.g. `nscad/src/dimension/Dimension.cpp:771`).
- The module defines the `policy::GEOMETRIC_EPS` constant (`nscad/include/nscad/policy.hpp:26`); with 156 direct uses across the kernel (e.g. `nscad/include/nscad/hatch.hpp:160`) and 1 aliases (e.g. `nscad/include/nscad/geometry.hpp:31`).
- The module defines the `policy::INV_SQRT_2` constant (`nscad/include/nscad/policy.hpp:45`); with 3 direct uses across the kernel (e.g. `nscad/src/dimension/Dimension.cpp:159`).
- The module defines the `policy::MAX_CONSTRAINTS` constant (`nscad/include/nscad/policy.hpp:107`); with 2 direct uses across the kernel (e.g. `nscad/src/constraint/Constraint.cpp:529`).
- The module defines the `policy::MAX_COORDINATE` constant (`nscad/include/nscad/policy.hpp:17`); with 17 direct uses across the kernel (e.g. `nscad/include/nscad/policy.hpp:32`) and 1 aliases (e.g. `nscad/include/nscad/geometry.hpp:32`).
- The module defines the `policy::MAX_DIM_PRECISION` constant (`nscad/include/nscad/policy.hpp:22`); with 3 direct uses across the kernel (e.g. `nscad/src/database/DatabaseValidation.cpp:601`).
- The module defines the `policy::MAX_DOCUMENT_BYTES` constant (`nscad/include/nscad/policy.hpp:213`); with 3 direct uses across the kernel (e.g. `nscad/src/format/Persistence.cpp:381`).
- The module defines the `policy::MAX_ENTITIES` constant (`nscad/include/nscad/policy.hpp:104`); with 2 direct uses across the kernel (e.g. `nscad/include/nscad/database.hpp:896`).
- The module defines the `policy::MAX_ENTITY_ID` constant (`nscad/include/nscad/policy.hpp:227`); with 15 direct uses across the kernel (e.g. `nscad/src/block/Attribute.cpp:30`).
- The module defines the `policy::MAX_HATCH_EDGE_TESTS` constant (`nscad/include/nscad/policy.hpp:75`); with 1 direct uses across the kernel (e.g. `nscad/src/hatch/HatchEngine.cpp:313`).
- The module defines the `policy::MAX_HATCH_SCANLINES_PER_PATTERN_LINE` constant (`nscad/include/nscad/policy.hpp:62`); with 2 direct uses across the kernel (e.g. `nscad/src/hatch/HatchEngine.cpp:292`).
- The module defines the `policy::MAX_HATCH_SEGMENTS` constant (`nscad/include/nscad/policy.hpp:74`); with 1 direct uses across the kernel (e.g. `nscad/src/hatch/HatchEngine.cpp:359`).
- The module defines the `policy::MAX_JSON_DEPTH` constant (`nscad/include/nscad/policy.hpp:210`); with 2 direct uses across the kernel (e.g. `nscad/src/internal/json_dom.hpp:430`).
- The module defines the `policy::MAX_JSON_VALUES` constant (`nscad/include/nscad/policy.hpp:218`); with 2 direct uses across the kernel (e.g. `nscad/src/format/Persistence.cpp:1009`).
- The module defines the `policy::MAX_SAFE_INTEGRAL` constant (`nscad/include/nscad/policy.hpp:146`); with 9 direct uses across the kernel (e.g. `nscad/include/nscad/policy.hpp:154`).
- The module defines the `policy::MAX_SEMANTIC_BYTES` constant (`nscad/include/nscad/policy.hpp:235`); with 8 direct uses across the kernel (e.g. `nscad/src/internal/semantic_check.hpp:131`).
- The module defines the `policy::MAX_SEMANTIC_FIELDS` constant (`nscad/include/nscad/policy.hpp:234`); with 2 direct uses across the kernel (e.g. `nscad/src/internal/semantic_check.hpp:108`).
- The module defines the `policy::MAX_SEMANTIC_KEY_BYTES` constant (`nscad/include/nscad/policy.hpp:231`); with 1 direct uses across the kernel (e.g. `nscad/src/internal/semantic_check.hpp:18`).
- The module defines the `policy::MAX_SEMANTIC_LIST_ITEMS` constant (`nscad/include/nscad/policy.hpp:233`); with 2 direct uses across the kernel (e.g. `nscad/src/internal/semantic_check.hpp:112`).
- The module defines the `policy::MAX_SEMANTIC_TEXT_BYTES` constant (`nscad/include/nscad/policy.hpp:232`); with 1 direct uses across the kernel (e.g. `nscad/src/internal/semantic_check.hpp:33`).
- The module defines the `policy::MAX_SIMPLE_CHECK_VERTICES` constant (`nscad/include/nscad/policy.hpp:119`); with 1 direct uses across the kernel (e.g. `nscad/src/internal/refint.hpp:129`).
- The module defines the `policy::MAX_SNAP_PAIR_TESTS` constant (`nscad/include/nscad/policy.hpp:87`); with 1 direct uses across the kernel (e.g. `nscad/src/snap/SnapEngine.cpp:440`).
- The module defines the `policy::MAX_UNDO_BYTES` constant (`nscad/include/nscad/policy.hpp:95`); with 1 direct uses across the kernel (e.g. `nscad/include/nscad/undo_stack.hpp:36`).
- The module defines the `policy::MIN_LEN_SQ` constant (`nscad/include/nscad/policy.hpp:34`); with 27 direct uses across the kernel (e.g. `nscad/src/constraint/Constraint.cpp:127`).
- The module defines the `policy::PARALLEL_REL_TOL` constant (`nscad/include/nscad/policy.hpp:33`); with 10 direct uses across the kernel (e.g. `nscad/src/block/BlockMath.cpp:79`) and 1 aliases (e.g. `nscad/src/geometry/Geometry.cpp:62`).
- The module defines the `policy::TESSELLATION_CHORD_ERROR` constant (`nscad/include/nscad/policy.hpp:48`); with 2 direct uses across the kernel (e.g. `nscad/include/nscad/geometry.hpp:589`).
- The module defines the `policy::TEXT_WIDTH_FACTOR` constant (`nscad/include/nscad/policy.hpp:49`); with 5 direct uses across the kernel (e.g. `nscad/src/dimension/Dimension.cpp:887`).
- The module defines the `policy::UNDERFLOW_EPS` constant (`nscad/include/nscad/policy.hpp:43`); with 1 direct uses across the kernel (e.g. `nscad/src/block/BlockMath.cpp:53`).

## Direct AST Test Coverage

- `nscad/tests/geometry/constraint_solver.cpp`
- `nscad/tests/geometry/geometry_primitives.cpp`
- `nscad/tests/persistence/hostile_characterization.cpp`
- `nscad/tests/test_r420_size_conversion.cpp`

## Related Entities and Concepts

- **Concepts**: [architecture-overview](../concepts/architecture-overview.md), [tolerance-policy](../concepts/tolerance-policy.md)
- **Entities**: *(linked as entity pages are added)*

<!-- AUTO-GENERATED:END -->

## Synthesis

*(No manual synthesis note yet.)*

## Approved Audits

- `c1d496b` (full audit + cross-check): [internal.md](../../audits/mod-policy/c1d496b/internal.md) | [research.md](../../audits/mod-policy/c1d496b/research.md) | [reproduce.md](../../audits/mod-policy/c1d496b/reproduce.md) | [verify.md](../../audits/mod-policy/c1d496b/verify.md) | [verdict.md](../../audits/mod-policy/c1d496b/verdict.md)
- `8b747d5-2` (full audit + cross-check): [internal.md](../../audits/mod-policy/8b747d5-2/internal.md) | [research.md](../../audits/mod-policy/8b747d5-2/research.md) | [reproduce.md](../../audits/mod-policy/8b747d5-2/reproduce.md) | [verify.md](../../audits/mod-policy/8b747d5-2/verify.md) | [verdict.md](../../audits/mod-policy/8b747d5-2/verdict.md)
- `8b747d5` (first pilot): [internal.md](../../audits/mod-policy/8b747d5/internal.md) | [research.md](../../audits/mod-policy/8b747d5/research.md) | [reproduce.md](../../audits/mod-policy/8b747d5/reproduce.md)
