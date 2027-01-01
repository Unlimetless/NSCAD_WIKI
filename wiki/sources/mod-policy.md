---
type: source
title: "Module: policy (Policy & Kernel Umbrella)"
description: "Central numeric tolerances (`precision.hpp`), checked conversions (`checked_cast.hpp`), resource caps (`limits.hpp`), `policy.hpp` umbrella and `kernel.h`. (5 files, 436 LOC)."
resource: "nscad/include/kernel.h"
tags: [module, policy, nscad]
authored_by: "build_index.py"
created: "2026-12-30"
updated: "2026-12-30"
source_commit: "002b303"
human_approved: false
---

<!-- AUTO-GENERATED:START -->
# Module Source Card: `policy` - Policy & Kernel Umbrella

Parent: [Main Index](../../index.md) | Inventory: [codebase-inventory.md](../index/codebase-inventory.md) | Call Graph: [call-graph.md](../index/call-graph.md)

## Summary

Central numeric tolerances (`precision.hpp`), checked conversions (`checked_cast.hpp`), resource caps (`limits.hpp`), `policy.hpp` umbrella and `kernel.h`.

## File & Symbol Inventory

- **Total Files**: 5 (`include/`: 5, `src/`: 0), total **436** LOC (`nscad/include/kernel.h:1`).
- **Depends On Modules**: *(none - leaf module)*
- **Used By Modules**: [block](mod-block.md), [boolean](mod-boolean.md), [constraint](mod-constraint.md), [database](mod-database.md), [dimension](mod-dimension.md), [edit](mod-edit.md), [format](mod-format.md), [geometry](mod-geometry.md), [hatch](mod-hatch.md), [internal](mod-internal.md), [polygon](mod-polygon.md), [selection](mod-selection.md), [snap](mod-snap.md), [tables](mod-tables.md), [text](mod-text.md), [undo](mod-undo.md)

| Layer | File | Lines | SHA-256 |
|---|---|---|---|
| `include` | `nscad/include/kernel.h` | 50 | `c8815a1cf86d16131ceff9d1cb284cd79768145caa4634357f1dd6e242b17e21` |
| `include` | `nscad/include/nscad/checked_cast.hpp` | 104 | `ad65ad8e522a939ce21bfdebf5d011b5c953a0e6edd6c292ec2ba8612dababae` |
| `include` | `nscad/include/nscad/limits.hpp` | 134 | `ca8c8cf31ed5af126e77c7e02f5fcb796cd4058b84e4d5631f32f14274c65a00` |
| `include` | `nscad/include/nscad/policy.hpp` | 18 | `697f4dc3af04504dfce7de72c5e47cb8d5cfef2030b60a296e70f4159dcf829a` |
| `include` | `nscad/include/nscad/precision.hpp` | 130 | `e3990f52da8b875feeca0269ff6b64f33c76c60de5d375416c04ee768dff7025` |

## Main Claims

- `nscad::kernel::policy::nearly_equal` API entry (`nscad/include/nscad/precision.hpp:111`) 2 direct callers / 12 transitive (including direct) and 3 direct tests.
- `nscad::kernel::policy::checked_stream_size` API entry (`nscad/include/nscad/checked_cast.hpp:93`) 1 direct callers / 2 transitive (including direct) and 1 direct tests.
- `nscad::kernel::policy::checked_ceil_to_size` API entry (`nscad/include/nscad/checked_cast.hpp:83`) 1 direct callers / 8 transitive (including direct) and 2 direct tests.
- `nscad::kernel::policy::checked_ceil_to_int64` API entry (`nscad/include/nscad/checked_cast.hpp:42`) 1 direct callers / 1 transitive (including direct) and 1 direct tests.
- `nscad::kernel::policy::checked_floor_to_size` API entry (`nscad/include/nscad/checked_cast.hpp:70`) 1 direct callers / 16 transitive (including direct) and 3 direct tests.
- `nscad::kernel::policy::checked_floor_to_int64` API entry (`nscad/include/nscad/checked_cast.hpp:31`) 1 direct callers / 1 transitive (including direct) and 1 direct tests.
- `nscad::kernel::policy::is_zero` API entry (`nscad/include/nscad/precision.hpp:123`) 14 direct callers / 82 transitive (including direct) and 2 direct tests.
- The module defines the `policy::ANGLE_ABS` constant (`nscad/include/nscad/precision.hpp:37`); with 3 direct uses across the kernel (e.g. `nscad/include/nscad/precision.hpp:91`).
- The module defines the `policy::ANGLE_EPS` constant (`nscad/include/nscad/precision.hpp:33`); with 9 direct uses across the kernel (e.g. `nscad/include/nscad/precision.hpp:91`).
- The module defines the `policy::CLEARANCE_SLACK` constant (`nscad/include/nscad/precision.hpp:54`); with 2 direct uses across the kernel (e.g. `nscad/include/nscad/precision.hpp:86`).
- The module defines the `policy::DEFAULT_RESOLVE_BUDGET` constant (`nscad/include/nscad/limits.hpp:130`); with 2 direct uses across the kernel (e.g. `nscad/include/nscad/database.hpp:863`).
- The module defines the `policy::DENOM_EPS` constant (`nscad/include/nscad/precision.hpp:66`); with 3 direct uses across the kernel (e.g. `nscad/include/nscad/precision.hpp:84`).
- The module defines the `policy::DET_EPS` constant (`nscad/include/nscad/precision.hpp:63`); with 2 direct uses across the kernel (e.g. `nscad/include/nscad/precision.hpp:99`).
- The module defines the `policy::GEOMETRIC_EPS` constant (`nscad/include/nscad/precision.hpp:31`); with 158 direct uses across the kernel (e.g. `nscad/include/nscad/geometry.hpp:336`).
- The module defines the `policy::MAX_CONSTRAINTS` constant (`nscad/include/nscad/limits.hpp:64`); with 2 direct uses across the kernel (e.g. `nscad/src/constraint/Constraint.cpp:531`).
- The module defines the `policy::MAX_COORDINATE` constant (`nscad/include/nscad/precision.hpp:26`); with 20 direct uses across the kernel (e.g. `nscad/include/nscad/precision.hpp:37`).
- The module defines the `policy::MAX_DOCUMENT_BYTES` constant (`nscad/include/nscad/limits.hpp:88`); with 3 direct uses across the kernel (e.g. `nscad/src/format/Persistence.cpp:382`).
- The module defines the `policy::MAX_ENTITIES` constant (`nscad/include/nscad/limits.hpp:61`); with 2 direct uses across the kernel (e.g. `nscad/include/nscad/database.hpp:898`).
- The module defines the `policy::MAX_ENTITY_ID` constant (`nscad/include/nscad/limits.hpp:104`); with 15 direct uses across the kernel (e.g. `nscad/src/block/Attribute.cpp:30`).
- The module defines the `policy::MAX_EXPLODE_DEPTH` constant (`nscad/include/nscad/limits.hpp:128`); with 1 direct uses across the kernel (e.g. `nscad/src/block/BlockResolve.cpp:177`).
- The module defines the `policy::MAX_HATCH_EDGE_TESTS` constant (`nscad/include/nscad/limits.hpp:32`); with 1 direct uses across the kernel (e.g. `nscad/src/hatch/HatchEngine.cpp:310`).
- The module defines the `policy::MAX_HATCH_SCANLINES_PER_PATTERN_LINE` constant (`nscad/include/nscad/limits.hpp:19`); with 2 direct uses across the kernel (e.g. `nscad/src/hatch/HatchEngine.cpp:289`).
- The module defines the `policy::MAX_HATCH_SEGMENTS` constant (`nscad/include/nscad/limits.hpp:31`); with 1 direct uses across the kernel (e.g. `nscad/src/hatch/HatchEngine.cpp:356`).
- The module defines the `policy::MAX_JSON_DEPTH` constant (`nscad/include/nscad/limits.hpp:83`); with 2 direct uses across the kernel (e.g. `nscad/src/internal/json_dom.hpp:431`).
- The module defines the `policy::MAX_JSON_VALUES` constant (`nscad/include/nscad/limits.hpp:95`); with 2 direct uses across the kernel (e.g. `nscad/src/format/Persistence.cpp:1010`).
- The module defines the `policy::MAX_RESOLVE_DEPTH` constant (`nscad/include/nscad/limits.hpp:129`); with 2 direct uses across the kernel (e.g. `nscad/src/block/BlockResolve.cpp:111`).
- The module defines the `policy::MAX_SAFE_INTEGRAL` constant (`nscad/include/nscad/checked_cast.hpp:26`); with 9 direct uses across the kernel (e.g. `nscad/include/nscad/checked_cast.hpp:34`).
- The module defines the `policy::MAX_SEMANTIC_BYTES` constant (`nscad/include/nscad/limits.hpp:114`); with 8 direct uses across the kernel (e.g. `nscad/src/internal/semantic_check.hpp:132`).
- The module defines the `policy::MAX_SEMANTIC_FIELDS` constant (`nscad/include/nscad/limits.hpp:113`); with 2 direct uses across the kernel (e.g. `nscad/src/internal/semantic_check.hpp:109`).
- The module defines the `policy::MAX_SEMANTIC_KEY_BYTES` constant (`nscad/include/nscad/limits.hpp:110`); with 1 direct uses across the kernel (e.g. `nscad/src/internal/semantic_check.hpp:19`).
- The module defines the `policy::MAX_SEMANTIC_LIST_ITEMS` constant (`nscad/include/nscad/limits.hpp:112`); with 2 direct uses across the kernel (e.g. `nscad/src/internal/semantic_check.hpp:113`).
- The module defines the `policy::MAX_SEMANTIC_TEXT_BYTES` constant (`nscad/include/nscad/limits.hpp:111`); with 1 direct uses across the kernel (e.g. `nscad/src/internal/semantic_check.hpp:34`).
- The module defines the `policy::MAX_SIMPLE_CHECK_VERTICES` constant (`nscad/include/nscad/limits.hpp:76`); with 1 direct uses across the kernel (e.g. `nscad/src/internal/refint.hpp:130`).
- The module defines the `policy::MAX_SIZE_FROM_DOUBLE` constant (`nscad/include/nscad/checked_cast.hpp:57`); with 4 direct uses across the kernel (e.g. `nscad/include/nscad/checked_cast.hpp:61`).
- The module defines the `policy::MAX_SNAP_PAIR_TESTS` constant (`nscad/include/nscad/limits.hpp:44`); with 1 direct uses across the kernel (e.g. `nscad/src/snap/SnapEngine.cpp:488`).
- The module defines the `policy::MAX_UNDO_BYTES` constant (`nscad/include/nscad/limits.hpp:52`); with 1 direct uses across the kernel (e.g. `nscad/include/nscad/undo_stack.hpp:36`).
- The module defines the `policy::MIN_LEN_SQ` constant (`nscad/include/nscad/precision.hpp:57`); with 19 direct uses across the kernel (e.g. `nscad/include/nscad/precision.hpp:90`).
- The module defines the `policy::PARALLEL_REL_TOL` constant (`nscad/include/nscad/precision.hpp:42`); with 7 direct uses across the kernel (e.g. `nscad/include/nscad/precision.hpp:93`).
- The module defines the `policy::REL_TOL` constant (`nscad/include/nscad/precision.hpp:46`); with 4 direct uses across the kernel (e.g. `nscad/include/nscad/precision.hpp:95`).
- The module defines the `policy::SCALE_EPS` constant (`nscad/include/nscad/precision.hpp:50`); with 3 direct uses across the kernel (e.g. `nscad/include/nscad/precision.hpp:97`).
- The module defines the `policy::TESSELLATION_CHORD_ERROR` constant (`nscad/include/nscad/precision.hpp:76`); with 3 direct uses across the kernel (e.g. `nscad/include/nscad/geometry.hpp:623`).
- The module defines the `policy::UNDERFLOW_EPS` constant (`nscad/include/nscad/precision.hpp:70`); with 2 direct uses across the kernel (e.g. `nscad/include/nscad/precision.hpp:101`).

## Direct AST Test Coverage

- `nscad/tests/geometry/constraint_solver.cpp`
- `nscad/tests/geometry/geometry_primitives.cpp`
- `nscad/tests/persistence/hostile_characterization.cpp`
- `nscad/tests/test_includes.cpp`
- `nscad/tests/test_r420_size_conversion.cpp`

## Related Entities and Concepts

- **Concepts**: [architecture-overview](../concepts/architecture-overview.md), [tolerance-policy](../concepts/tolerance-policy.md)
- **Entities**: *(linked as entity pages are added)*

<!-- AUTO-GENERATED:END -->

<!-- LIVE-REFS-COMMIT: 002b303 -->
## Synthesis

At commit `002b303` (12-stage policy split and hardening, `70d9c77` .. `002b303`; closure record [direct-policy-closure-002b303.md](../../actions/direct-policy-closure-002b303.md), [backlog.md](../../actions/backlog.md)), the central policy module is split by single responsibility into three leaf headers re-exported through the compatibility umbrella `policy.hpp` (`nscad/include/nscad/policy.hpp:1-18`):

- `nscad/include/nscad/precision.hpp:26-126`: coordinate envelope (`MAX_COORDINATE`), dimensioned geometric tolerances (`GEOMETRIC_EPS`, `ANGLE_EPS`, `ANGLE_ABS`, `PARALLEL_REL_TOL`, `REL_TOL`, `SCALE_EPS`, `CLEARANCE_SLACK`, `MIN_LEN_SQ`, `DET_EPS`, `DENOM_EPS`, `UNDERFLOW_EPS`, `TESSELLATION_CHORD_ERROR`), compile-time invariants (`precision.hpp:79-103`), and scalar helpers `nearly_equal` (`precision.hpp:111-114`) and `is_zero` (`precision.hpp:123-126`).
- `nscad/include/nscad/checked_cast.hpp:26-101`: `MAX_SAFE_INTEGRAL`, `MAX_SIZE_FROM_DOUBLE`, and fail-closed `checked_floor_to_int64`, `checked_ceil_to_int64`, `checked_floor_to_size`, `checked_ceil_to_size`, and `checked_stream_size`.
- `nscad/include/nscad/limits.hpp:19-130`: DoS and resource caps for hatch, snap, undo (`MAX_UNDO_BYTES`), document/entity/constraint counts, JSON depth/size/value caps, `MAX_ENTITY_ID`, semantic field caps, and unified block resolve rails (`MAX_EXPLODE_DEPTH`, `MAX_RESOLVE_DEPTH`, `DEFAULT_RESOLVE_BUDGET`).
- Domain-specific constants moved to their owning headers: `MText::TEXT_WIDTH_FACTOR` (`nscad/include/nscad/mtext.hpp:17`), `SpatialIndex::AREA_EPS` (`nscad/include/nscad/spatial_index.hpp:21`), and `MAX_DIM_PRECISION`, `INV_SQRT_2`, `DIM_CHAIN_MERGE_DIST` (`nscad/include/nscad/dimensions.hpp:17-25`).

## Approved Audits

- `c1d496b` (full audit + cross-check): [internal.md](../../audits/mod-policy/c1d496b/internal.md) | [research.md](../../audits/mod-policy/c1d496b/research.md) | [reproduce.md](../../audits/mod-policy/c1d496b/reproduce.md) | [verify.md](../../audits/mod-policy/c1d496b/verify.md) | [verdict.md](../../audits/mod-policy/c1d496b/verdict.md)
- `8b747d5-2` (full audit + cross-check): [internal.md](../../audits/mod-policy/8b747d5-2/internal.md) | [research.md](../../audits/mod-policy/8b747d5-2/research.md) | [reproduce.md](../../audits/mod-policy/8b747d5-2/reproduce.md) | [verify.md](../../audits/mod-policy/8b747d5-2/verify.md) | [verdict.md](../../audits/mod-policy/8b747d5-2/verdict.md)
- `8b747d5` (first pilot): [internal.md](../../audits/mod-policy/8b747d5/internal.md) | [research.md](../../audits/mod-policy/8b747d5/research.md) | [reproduce.md](../../audits/mod-policy/8b747d5/reproduce.md)
