---
type: index
title: "AST Function Call Graph and Blast Radius"
description: "Clang AST based call graph summary and function change blast radius."
resource: "nscad/src/"
tags: [index, call-graph, ast, blast-radius]
authored_by: "build_index.py"
created: "2026-12-30"
updated: "2026-12-30"
source_commit: "002b303"
human_approved: false
---

# AST Function Call Graph & Blast Radius

Parent: [Main Index](../../index.md) | Symbol Index: [symbol-index.md](symbol-index.md)

> [!important] Static Analysis Limit (Lower Bound Rule)
> Call graph and blast radius are static AST lower bounds ('at least these are affected'); virtual calls, function pointers, std::function/callbacks, and uninstantiated templates may add runtime callers. For detailed impact queries use `python3 scripts/query_index.py --impact <symbol>`.

## Core Functions With the Largest Blast Radius (Top 50)

| Function | Module | Location | Direct Callers | Total Impact (N-Hop) | Covering Tests | Indirect Calls |
|---|---|---|---|---|---|---|
| `nscad::kernel::Point2D::operator-` | [geometry](../sources/mod-geometry.md) | `nscad/include/nscad/geometry.hpp:287` | 81 | 242 | 201 | no |
| `nscad::kernel::Point2D::length_sq` | [geometry](../sources/mod-geometry.md) | `nscad/include/nscad/geometry.hpp:307` | 19 | 196 | 200 | no |
| `nscad::kernel::Point2D::operator*` | [geometry](../sources/mod-geometry.md) | `nscad/include/nscad/geometry.hpp:289` | 46 | 178 | 194 | no |
| `nscad::kernel::Point2D::length` | [geometry](../sources/mod-geometry.md) | `nscad/include/nscad/geometry.hpp:315` | 49 | 177 | 199 | no |
| `nscad::kernel::Point2D::operator+` | [geometry](../sources/mod-geometry.md) | `nscad/include/nscad/geometry.hpp:286` | 46 | 172 | 194 | no |
| `nscad::kernel::Point2D::cross` | [geometry](../sources/mod-geometry.md) | `nscad/include/nscad/geometry.hpp:306` | 22 | 155 | 194 | no |
| `nscad::kernel::(anon)::finite_pt` | [geometry](../sources/mod-geometry.md) | `nscad/src/geometry/Geometry.cpp:25` | 20 | 153 | 194 | no |
| `nscad::kernel::math::detail::quiet_nan` | [math](../sources/mod-math.md) | `nscad/src/math/TrigReduce.hpp:27` | 9 | 153 | 198 | no |
| `nscad::kernel::Point2D::dot` | [geometry](../sources/mod-geometry.md) | `nscad/include/nscad/geometry.hpp:305` | 30 | 152 | 191 | no |
| `nscad::kernel::CadEntity::type` | [database](../sources/mod-database.md) | `nscad/include/nscad/entities.hpp:211` | 53 | 138 | 158 | no |
| `nscad::kernel::math::detail::two_sum` | [math](../sources/mod-math.md) | `nscad/src/math/TrigReduce.hpp:60` | 5 | 133 | 170 | no |
| `nscad::kernel::math::detail::reduce_pio2` | [math](../sources/mod-math.md) | `nscad/src/math/TrigReduce.hpp:72` | 3 | 129 | 170 | no |
| `nscad::kernel::math::atan` | [math](../sources/mod-math.md) | `nscad/src/math/TrigInverse.cpp:63` | 2 | 128 | 190 | no |
| `nscad::kernel::math::atan2` | [math](../sources/mod-math.md) | `nscad/src/math/TrigInverse.cpp:112` | 26 | 127 | 190 | no |
| `nscad::kernel::detail::to_ascii_upper` | [internal](../sources/mod-internal.md) | `nscad/src/internal/ascii_utils.hpp:21` | 3 | 121 | 153 | no |
| `nscad::kernel::math::detail::load_bits` | [math](../sources/mod-math.md) | `nscad/src/math/TrigPayneHanek.hpp:71` | 1 | 120 | 166 | no |
| `nscad::kernel::math::detail::pack_normal` | [math](../sources/mod-math.md) | `nscad/src/math/TrigPayneHanek.hpp:90` | 1 | 120 | 166 | no |
| `nscad::kernel::math::detail::add_at` | [math](../sources/mod-math.md) | `nscad/src/math/TrigPayneHanek.hpp:54` | 1 | 119 | 166 | no |
| `nscad::kernel::math::detail::mul_wide` | [math](../sources/mod-math.md) | `nscad/src/math/TrigPayneHanek.hpp:39` | 1 | 119 | 166 | no |
| `nscad::kernel::math::detail::split_scaled` | [math](../sources/mod-math.md) | `nscad/src/math/TrigPayneHanek.hpp:103` | 1 | 119 | 166 | no |
| `nscad::kernel::math::detail::reduce_pio2_large` | [math](../sources/mod-math.md) | `nscad/src/math/TrigPayneHanek.hpp:132` | 3 | 118 | 166 | no |
| `nscad::kernel::detail::ascii_equals_ci` | [internal](../sources/mod-internal.md) | `nscad/src/internal/ascii_utils.hpp:29` | 27 | 112 | 153 | no |
| `nscad::kernel::(anon)::add_chunk` | [geometry](../sources/mod-geometry.md) | `nscad/src/geometry/Geometry.cpp:27` | 1 | 112 | 164 | no |
| `nscad::kernel::nearly_equals` | [geometry](../sources/mod-geometry.md) | `nscad/src/geometry/Point.cpp:12` | 11 | 111 | 192 | no |
| `nscad::kernel::(anon)::add_pio2_q` | [geometry](../sources/mod-geometry.md) | `nscad/src/geometry/Geometry.cpp:35` | 1 | 111 | 164 | no |
| `nscad::kernel::(anon)::dd_negative` | [geometry](../sources/mod-geometry.md) | `nscad/src/geometry/Geometry.cpp:46` | 1 | 111 | 164 | no |
| `nscad::kernel::(anon)::dd_to_double` | [geometry](../sources/mod-geometry.md) | `nscad/src/geometry/Geometry.cpp:54` | 1 | 111 | 164 | no |
| `nscad::kernel::(anon)::dd_zero` | [geometry](../sources/mod-geometry.md) | `nscad/src/geometry/Geometry.cpp:50` | 1 | 111 | 164 | no |
| `nscad::kernel::normalize_angle` | [geometry](../sources/mod-geometry.md) | `nscad/src/geometry/Geometry.cpp:297` | 18 | 110 | 164 | no |
| `nscad::kernel::CadEntity::points` | [database](../sources/mod-database.md) | `nscad/include/nscad/entities.hpp:276` | 19 | 109 | 155 | no |
| `nscad::kernel::distance_to_sq` | [geometry](../sources/mod-geometry.md) | `nscad/src/geometry/Point.cpp:39` | 5 | 106 | 175 | no |
| `nscad::kernel::math::detail::eval_quadrant` | [math](../sources/mod-math.md) | `nscad/src/math/TrigReduce.hpp:138` | 3 | 106 | 165 | no |
| `nscad::kernel::math::detail::kernel_cos` | [math](../sources/mod-math.md) | `nscad/src/math/TrigReduce.hpp:116` | 3 | 106 | 165 | no |
| `nscad::kernel::math::detail::kernel_sin` | [math](../sources/mod-math.md) | `nscad/src/math/TrigReduce.hpp:101` | 3 | 106 | 165 | no |
| `nscad::kernel::CadEntity::hatch` | [database](../sources/mod-database.md) | `nscad/include/nscad/entities.hpp:423` | 16 | 105 | 155 | no |
| `nscad::kernel::Point2D::is_zero_divisor` | [geometry](../sources/mod-geometry.md) | `nscad/include/nscad/geometry.hpp:348` | 2 | 103 | 164 | no |
| `nscad::kernel::math::sincos` | [math](../sources/mod-math.md) | `nscad/src/math/TrigSinCos.cpp:18` | 9 | 102 | 165 | no |
| `nscad::kernel::CadEntity::one` | [database](../sources/mod-database.md) | `nscad/include/nscad/entities.hpp:487` | 1 | 102 | 155 | no |
| `nscad::kernel::Point2D::operator/` | [geometry](../sources/mod-geometry.md) | `nscad/include/nscad/geometry.hpp:291` | 18 | 101 | 164 | no |
| `nscad::kernel::distance_to` | [geometry](../sources/mod-geometry.md) | `nscad/src/geometry/Point.cpp:35` | 15 | 101 | 174 | no |
| `nscad::kernel::CadEntity::bulges` | [database](../sources/mod-database.md) | `nscad/include/nscad/entities.hpp:282` | 10 | 101 | 155 | no |
| `nscad::kernel::internal::all_finite` | [polygon](../sources/mod-polygon.md) | `nscad/src/polygon/Polygon.cpp:35` | 4 | 98 | 190 | no |
| `nscad::kernel::bulge_kind` | [geometry](../sources/mod-geometry.md) | `nscad/src/geometry/Geometry.cpp:465` | 9 | 96 | 155 | no |
| `nscad::kernel::CadEntity::one` | [database](../sources/mod-database.md) | `nscad/include/nscad/entities.hpp:487` | 2 | 96 | 153 | no |
| `nscad::kernel::CadEntity::is_closed` | [database](../sources/mod-database.md) | `nscad/include/nscad/entities.hpp:268` | 11 | 94 | 153 | no |
| `nscad::kernel::CadEntity::one` | [database](../sources/mod-database.md) | `nscad/include/nscad/entities.hpp:487` | 2 | 94 | 153 | no |
| `nscad::kernel::CadEntity::end_pt` | [database](../sources/mod-database.md) | `nscad/include/nscad/entities.hpp:266` | 18 | 92 | 153 | no |
| `nscad::kernel::CadEntity::start_pt` | [database](../sources/mod-database.md) | `nscad/include/nscad/entities.hpp:264` | 18 | 92 | 153 | no |
| `nscad::kernel::CadEntity::center_pt` | [database](../sources/mod-database.md) | `nscad/include/nscad/entities.hpp:289` | 16 | 92 | 153 | no |
| `nscad::kernel::detail::placement_ulp` | [internal](../sources/mod-internal.md) | `nscad/src/internal/loop_width.hpp:51` | 3 | 91 | 190 | no |

## Core Functions Containing Indirect Calls (`has_indirect_calls: true` - 18 items)

- `nscad::kernel::CadEntity::one` (`nscad/include/nscad/entities.hpp:482`)
- `nscad::kernel::CadEntity::one` (`nscad/include/nscad/entities.hpp:487`)
- `nscad::kernel::CadEntity::try_as` (`nscad/include/nscad/entities.hpp:257`)
- `nscad::kernel::CadEntity::try_as` (`nscad/include/nscad/entities.hpp:259`)
- `nscad::kernel::(anon)::edge_chain` (`nscad/src/boolean/PolygonBoolean.cpp:732`)
- `nscad::kernel::(anon)::same_name_index` (`nscad/src/format/Persistence.cpp:259`)
- `nscad::kernel::detail::(anon)::matched` (`nscad/src/hatch/HatchLoops.cpp:62`)
- `nscad::kernel::detail::checked_int_narrow` (`nscad/src/internal/json_dom.hpp:194`)
- `nscad::kernel::detail::block_graph_error` (`nscad/src/internal/refint.hpp:165`)
- `nscad::kernel::detail::block_nests` (`nscad/src/internal/refint.hpp:219`)
- `nscad::kernel::detail::block_table_error` (`nscad/src/internal/refint.hpp:190`)
- `nscad::kernel::detail::boundary_ids_error` (`nscad/src/internal/refint.hpp:56`)
- `nscad::kernel::detail::constraint_error` (`nscad/src/internal/refint.hpp:265`)
- `nscad::kernel::detail::orphan_value` (`nscad/src/internal/refint.hpp:229`)
- `nscad::kernel::detail::settle_loops` (`nscad/src/internal/refint.hpp:151`)
- `nscad::kernel::detail::reserve_buckets` (`nscad/src/internal/reserve.hpp:49`)
- `nscad::kernel::detail::reserve_extra` (`nscad/src/internal/reserve.hpp:32`)
- `nscad::kernel::(anon)::style_slot` (`nscad/src/tables/StyleTables.cpp:29`)
