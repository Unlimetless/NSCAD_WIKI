---
type: index
title: "AST Function Call Graph and Blast Radius"
description: "Clang AST based call graph summary and function change blast radius."
resource: "nscad/src/"
tags: [index, call-graph, ast, blast-radius]
authored_by: "build_index.py"
created: "2026-12-20"
updated: "2026-12-20"
source_commit: "8fc33c5"
human_approved: false
---

# AST Function Call Graph & Blast Radius

Parent: [Main Index](../../index.md) | Symbol Index: [symbol-index.md](symbol-index.md)

> [!important] Static Analysis Limit (Lower Bound Rule)
> Call graph and blast radius are static AST lower bounds ('at least these are affected'); virtual calls, function pointers, std::function/callbacks, and uninstantiated templates may add runtime callers. For detailed impact queries use `python3 scripts/query_index.py --impact <symbol>`.

## Core Functions With the Largest Blast Radius (Top 50)

| Function | Module | Location | Direct Callers | Total Impact (N-Hop) | Covering Tests | Indirect Calls |
|---|---|---|---|---|---|---|
| `nscad::kernel::Point2D::operator-` | [geometry](../sources/mod-geometry.md) | `nscad/include/nscad/geometry.hpp:298` | 74 | 240 | 201 | no |
| `nscad::kernel::Point2D::length_sq` | [geometry](../sources/mod-geometry.md) | `nscad/include/nscad/geometry.hpp:318` | 19 | 194 | 200 | no |
| `nscad::kernel::Point2D::operator*` | [geometry](../sources/mod-geometry.md) | `nscad/include/nscad/geometry.hpp:300` | 45 | 176 | 194 | no |
| `nscad::kernel::Point2D::length` | [geometry](../sources/mod-geometry.md) | `nscad/include/nscad/geometry.hpp:326` | 42 | 174 | 199 | no |
| `nscad::kernel::Point2D::operator+` | [geometry](../sources/mod-geometry.md) | `nscad/include/nscad/geometry.hpp:297` | 45 | 170 | 194 | no |
| `nscad::kernel::Point2D::cross` | [geometry](../sources/mod-geometry.md) | `nscad/include/nscad/geometry.hpp:317` | 21 | 153 | 194 | no |
| `nscad::kernel::math::detail::quiet_nan` | [math](../sources/mod-math.md) | `nscad/src/math/TrigReduce.hpp:27` | 9 | 153 | 197 | no |
| `nscad::kernel::Point2D::dot` | [geometry](../sources/mod-geometry.md) | `nscad/include/nscad/geometry.hpp:316` | 30 | 151 | 191 | no |
| `nscad::kernel::CadEntity::type` | [database](../sources/mod-database.md) | `nscad/include/nscad/entities.hpp:210` | 53 | 138 | 157 | no |
| `nscad::kernel::(anon)::finite_pt` | [geometry](../sources/mod-geometry.md) | `nscad/src/geometry/Geometry.cpp:20` | 12 | 138 | 180 | no |
| `nscad::kernel::math::atan` | [math](../sources/mod-math.md) | `nscad/src/math/TrigInverse.cpp:63` | 2 | 128 | 189 | no |
| `nscad::kernel::math::atan2` | [math](../sources/mod-math.md) | `nscad/src/math/TrigInverse.cpp:112` | 26 | 127 | 189 | no |
| `nscad::kernel::detail::to_ascii_upper` | [internal](../sources/mod-internal.md) | `nscad/src/internal/ascii_utils.hpp:21` | 3 | 121 | 152 | no |
| `nscad::kernel::detail::ascii_equals_ci` | [internal](../sources/mod-internal.md) | `nscad/src/internal/ascii_utils.hpp:29` | 27 | 112 | 152 | no |
| `nscad::kernel::normalize_angle` | [geometry](../sources/mod-geometry.md) | `nscad/src/geometry/Geometry.cpp:260` | 18 | 110 | 162 | no |
| `nscad::kernel::nearly_equals` | [geometry](../sources/mod-geometry.md) | `nscad/src/geometry/Point.cpp:12` | 11 | 110 | 192 | no |
| `nscad::kernel::CadEntity::points` | [database](../sources/mod-database.md) | `nscad/include/nscad/entities.hpp:275` | 19 | 109 | 154 | no |
| `nscad::kernel::math::detail::two_sum` | [math](../sources/mod-math.md) | `nscad/src/math/TrigReduce.hpp:60` | 1 | 108 | 165 | no |
| `nscad::kernel::math::detail::reduce_pio2` | [math](../sources/mod-math.md) | `nscad/src/math/TrigReduce.hpp:72` | 2 | 107 | 165 | no |
| `nscad::kernel::distance_to_sq` | [geometry](../sources/mod-geometry.md) | `nscad/src/geometry/Point.cpp:39` | 5 | 106 | 175 | no |
| `nscad::kernel::math::detail::eval_quadrant` | [math](../sources/mod-math.md) | `nscad/src/math/TrigReduce.hpp:138` | 3 | 106 | 164 | no |
| `nscad::kernel::math::detail::kernel_cos` | [math](../sources/mod-math.md) | `nscad/src/math/TrigReduce.hpp:116` | 3 | 106 | 164 | no |
| `nscad::kernel::math::detail::kernel_sin` | [math](../sources/mod-math.md) | `nscad/src/math/TrigReduce.hpp:101` | 3 | 106 | 164 | no |
| `nscad::kernel::CadEntity::hatch` | [database](../sources/mod-database.md) | `nscad/include/nscad/entities.hpp:422` | 16 | 105 | 154 | no |
| `nscad::kernel::Point2D::is_zero_divisor` | [geometry](../sources/mod-geometry.md) | `nscad/include/nscad/geometry.hpp:355` | 2 | 103 | 163 | no |
| `nscad::kernel::math::sincos` | [math](../sources/mod-math.md) | `nscad/src/math/TrigSinCos.cpp:18` | 9 | 102 | 164 | no |
| `nscad::kernel::CadEntity::one` | [database](../sources/mod-database.md) | `nscad/include/nscad/entities.hpp:486` | 1 | 102 | 154 | no |
| `nscad::kernel::Point2D::operator/` | [geometry](../sources/mod-geometry.md) | `nscad/include/nscad/geometry.hpp:302` | 18 | 101 | 163 | no |
| `nscad::kernel::distance_to` | [geometry](../sources/mod-geometry.md) | `nscad/src/geometry/Point.cpp:35` | 16 | 101 | 174 | no |
| `nscad::kernel::CadEntity::bulges` | [database](../sources/mod-database.md) | `nscad/include/nscad/entities.hpp:281` | 10 | 101 | 154 | no |
| `nscad::kernel::internal::all_finite` | [polygon](../sources/mod-polygon.md) | `nscad/src/polygon/Polygon.cpp:34` | 4 | 97 | 190 | no |
| `nscad::kernel::bulge_kind` | [geometry](../sources/mod-geometry.md) | `nscad/src/geometry/Geometry.cpp:360` | 4 | 96 | 154 | no |
| `nscad::kernel::CadEntity::one` | [database](../sources/mod-database.md) | `nscad/include/nscad/entities.hpp:486` | 2 | 96 | 152 | no |
| `nscad::kernel::CadEntity::is_closed` | [database](../sources/mod-database.md) | `nscad/include/nscad/entities.hpp:267` | 11 | 94 | 152 | no |
| `nscad::kernel::CadEntity::one` | [database](../sources/mod-database.md) | `nscad/include/nscad/entities.hpp:486` | 2 | 94 | 152 | no |
| `nscad::kernel::CadEntity::end_pt` | [database](../sources/mod-database.md) | `nscad/include/nscad/entities.hpp:265` | 18 | 92 | 152 | no |
| `nscad::kernel::CadEntity::start_pt` | [database](../sources/mod-database.md) | `nscad/include/nscad/entities.hpp:263` | 18 | 92 | 152 | no |
| `nscad::kernel::CadEntity::center_pt` | [database](../sources/mod-database.md) | `nscad/include/nscad/entities.hpp:288` | 16 | 92 | 152 | no |
| `nscad::kernel::CadEntity::one` | [database](../sources/mod-database.md) | `nscad/include/nscad/entities.hpp:486` | 1 | 91 | 152 | no |
| `nscad::kernel::CadEntity::block_name` | [database](../sources/mod-database.md) | `nscad/include/nscad/entities.hpp:403` | 14 | 90 | 152 | no |
| `nscad::kernel::CadEntity::radius` | [database](../sources/mod-database.md) | `nscad/include/nscad/entities.hpp:299` | 13 | 90 | 152 | no |
| `nscad::kernel::expand` | [geometry](../sources/mod-geometry.md) | `nscad/src/geometry/Bounds.cpp:33` | 10 | 90 | 163 | no |
| `nscad::kernel::detail::placement_ulp` | [internal](../sources/mod-internal.md) | `nscad/src/internal/loop_width.hpp:51` | 3 | 90 | 190 | no |
| `nscad::kernel::detail::loop_width` | [internal](../sources/mod-internal.md) | `nscad/src/internal/loop_width.hpp:21` | 2 | 90 | 190 | no |
| `nscad::kernel::detail::is_control_char` | [internal](../sources/mod-internal.md) | `nscad/src/internal/name_checks.hpp:42` | 1 | 89 | 153 | no |
| `nscad::kernel::CadEntity::end_angle` | [database](../sources/mod-database.md) | `nscad/include/nscad/entities.hpp:319` | 11 | 88 | 152 | no |
| `nscad::kernel::CadEntity::start_angle` | [database](../sources/mod-database.md) | `nscad/include/nscad/entities.hpp:309` | 11 | 88 | 152 | no |
| `nscad::kernel::detail::has_control_chars` | [internal](../sources/mod-internal.md) | `nscad/src/internal/name_checks.hpp:48` | 4 | 88 | 153 | no |
| `nscad::kernel::detail::thinner_than_width_cut` | [internal](../sources/mod-internal.md) | `nscad/src/internal/loop_width.hpp:64` | 2 | 88 | 190 | no |
| `nscad::kernel::CadEntity::one` | [database](../sources/mod-database.md) | `nscad/include/nscad/entities.hpp:486` | 1 | 88 | 154 | no |

## Core Functions Containing Indirect Calls (`has_indirect_calls: true` - 18 items)

- `nscad::kernel::CadEntity::one` (`nscad/include/nscad/entities.hpp:481`)
- `nscad::kernel::CadEntity::one` (`nscad/include/nscad/entities.hpp:486`)
- `nscad::kernel::CadEntity::try_as` (`nscad/include/nscad/entities.hpp:256`)
- `nscad::kernel::CadEntity::try_as` (`nscad/include/nscad/entities.hpp:258`)
- `nscad::kernel::(anon)::edge_chain` (`nscad/src/boolean/PolygonBoolean.cpp:732`)
- `nscad::kernel::(anon)::same_name_index` (`nscad/src/format/Persistence.cpp:258`)
- `nscad::kernel::detail::(anon)::matched` (`nscad/src/hatch/HatchLoops.cpp:62`)
- `nscad::kernel::detail::checked_int_narrow` (`nscad/src/internal/json_dom.hpp:193`)
- `nscad::kernel::detail::block_graph_error` (`nscad/src/internal/refint.hpp:164`)
- `nscad::kernel::detail::block_nests` (`nscad/src/internal/refint.hpp:218`)
- `nscad::kernel::detail::block_table_error` (`nscad/src/internal/refint.hpp:189`)
- `nscad::kernel::detail::boundary_ids_error` (`nscad/src/internal/refint.hpp:55`)
- `nscad::kernel::detail::constraint_error` (`nscad/src/internal/refint.hpp:264`)
- `nscad::kernel::detail::orphan_value` (`nscad/src/internal/refint.hpp:228`)
- `nscad::kernel::detail::settle_loops` (`nscad/src/internal/refint.hpp:150`)
- `nscad::kernel::detail::reserve_buckets` (`nscad/src/internal/reserve.hpp:49`)
- `nscad::kernel::detail::reserve_extra` (`nscad/src/internal/reserve.hpp:32`)
- `nscad::kernel::(anon)::style_slot` (`nscad/src/tables/StyleTables.cpp:28`)
