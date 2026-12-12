---
type: index
title: "AST Fonksiyon Çağrı Grafiği ve Etki Yarıçapı"
description: "Clang AST tabanlı çağrı grafiği özeti ve fonksiyon değişikliği etki yarıçapı (blast radius)."
resource: "nscad/src/"
tags: [index, call-graph, ast, blast-radius]
authored_by: "build_index.py"
created: "2026-12-12"
updated: "2026-12-12"
source_commit: "9106f00"
human_approved: false
---

# AST Fonksiyon Çağrı Grafiği & Etki Yarıçapı

Üst dizin: [Ana İndeks](../../index.md) | Sembol İndeksi: [symbol-index.md](symbol-index.md)

> [!important] Statik Analiz Sınırı (Alt Sınır Kuralı)
> Call graph and blast radius are static AST lower bounds ('en az bunlar etkilenir'); virtual calls, function pointers, std::function/callbacks, and uninstantiated templates may add runtime callers. Ayrıntılı etki sorguları için `python3 scripts/query_index.py --impact <sembol>` kullanın.

## En Yüksek Etki Yarıçapına Sahip Çekirdek Fonksiyonlar (İlk 50)

| Fonksiyon | Modül | Konum | Doğrudan Çağıran | Toplam Etki (N-Hop) | Kapsayan Test | Dolaylı Çağrı |
|---|---|---|---|---|---|---|
| `nscad::kernel::Point2D::operator-` | [geometry](../sources/mod-geometry.md) | `nscad/include/nscad/geometry.hpp:298` | 74 | 224 | 189 | hayır |
| `nscad::kernel::Point2D::length_sq` | [geometry](../sources/mod-geometry.md) | `nscad/include/nscad/geometry.hpp:324` | 19 | 176 | 188 | hayır |
| `nscad::kernel::Point2D::operator*` | [geometry](../sources/mod-geometry.md) | `nscad/include/nscad/geometry.hpp:300` | 45 | 163 | 181 | hayır |
| `nscad::kernel::Point2D::operator+` | [geometry](../sources/mod-geometry.md) | `nscad/include/nscad/geometry.hpp:297` | 45 | 157 | 182 | hayır |
| `nscad::kernel::Point2D::length` | [geometry](../sources/mod-geometry.md) | `nscad/include/nscad/geometry.hpp:325` | 42 | 155 | 187 | hayır |
| `nscad::kernel::Point2D::cross` | [geometry](../sources/mod-geometry.md) | `nscad/include/nscad/geometry.hpp:323` | 21 | 143 | 186 | hayır |
| `nscad::kernel::CadEntity::type` | [database](../sources/mod-database.md) | `nscad/include/nscad/entities.hpp:210` | 53 | 138 | 155 | hayır |
| `nscad::kernel::detail::to_ascii_upper` | [internal](../sources/mod-internal.md) | `nscad/src/internal/ascii_utils.hpp:21` | 3 | 119 | 149 | hayır |
| `nscad::kernel::detail::ascii_equals_ci` | [internal](../sources/mod-internal.md) | `nscad/src/internal/ascii_utils.hpp:29` | 27 | 110 | 149 | hayır |
| `nscad::kernel::nearly_equals` | [geometry](../sources/mod-geometry.md) | `nscad/src/geometry/Point.cpp:11` | 11 | 108 | 185 | hayır |
| `nscad::kernel::CadEntity::points` | [database](../sources/mod-database.md) | `nscad/include/nscad/entities.hpp:275` | 19 | 107 | 151 | hayır |
| `nscad::kernel::math::detail::quiet_nan` | [math](../sources/mod-math.md) | `nscad/src/math/TrigReduce.hpp:27` | 8 | 106 | 111 | hayır |
| `nscad::kernel::CadEntity::hatch` | [database](../sources/mod-database.md) | `nscad/include/nscad/entities.hpp:422` | 16 | 103 | 151 | hayır |
| `nscad::kernel::CadEntity::one` | [database](../sources/mod-database.md) | `nscad/include/nscad/entities.hpp:486` | 1 | 100 | 151 | hayır |
| `nscad::kernel::CadEntity::bulges` | [database](../sources/mod-database.md) | `nscad/include/nscad/entities.hpp:281` | 10 | 99 | 151 | hayır |
| `nscad::kernel::internal::all_finite` | [polygon](../sources/mod-polygon.md) | `nscad/src/polygon/Polygon.cpp:34` | 4 | 95 | 184 | hayır |
| `nscad::kernel::CadEntity::one` | [database](../sources/mod-database.md) | `nscad/include/nscad/entities.hpp:486` | 2 | 94 | 149 | hayır |
| `nscad::kernel::CadEntity::is_closed` | [database](../sources/mod-database.md) | `nscad/include/nscad/entities.hpp:267` | 11 | 92 | 149 | hayır |
| `nscad::kernel::CadEntity::one` | [database](../sources/mod-database.md) | `nscad/include/nscad/entities.hpp:486` | 2 | 92 | 149 | hayır |
| `nscad::kernel::Geometry::normalize_angle` | [geometry](../sources/mod-geometry.md) | `nscad/include/nscad/geometry.hpp:450` | 15 | 91 | 153 | hayır |
| `nscad::kernel::CadEntity::end_pt` | [database](../sources/mod-database.md) | `nscad/include/nscad/entities.hpp:265` | 18 | 90 | 149 | hayır |
| `nscad::kernel::CadEntity::start_pt` | [database](../sources/mod-database.md) | `nscad/include/nscad/entities.hpp:263` | 18 | 90 | 149 | hayır |
| `nscad::kernel::CadEntity::center_pt` | [database](../sources/mod-database.md) | `nscad/include/nscad/entities.hpp:288` | 16 | 90 | 149 | hayır |
| `nscad::kernel::CadEntity::one` | [database](../sources/mod-database.md) | `nscad/include/nscad/entities.hpp:486` | 1 | 89 | 149 | hayır |
| `nscad::kernel::CadEntity::block_name` | [database](../sources/mod-database.md) | `nscad/include/nscad/entities.hpp:403` | 14 | 88 | 149 | hayır |
| `nscad::kernel::CadEntity::radius` | [database](../sources/mod-database.md) | `nscad/include/nscad/entities.hpp:299` | 13 | 88 | 149 | hayır |
| `nscad::kernel::detail::placement_ulp` | [internal](../sources/mod-internal.md) | `nscad/src/internal/loop_width.hpp:51` | 3 | 88 | 183 | hayır |
| `nscad::kernel::detail::loop_width` | [internal](../sources/mod-internal.md) | `nscad/src/internal/loop_width.hpp:21` | 2 | 88 | 183 | hayır |
| `nscad::kernel::CadEntity::end_angle` | [database](../sources/mod-database.md) | `nscad/include/nscad/entities.hpp:319` | 11 | 86 | 149 | hayır |
| `nscad::kernel::CadEntity::start_angle` | [database](../sources/mod-database.md) | `nscad/include/nscad/entities.hpp:309` | 11 | 86 | 149 | hayır |
| `nscad::kernel::detail::thinner_than_width_cut` | [internal](../sources/mod-internal.md) | `nscad/src/internal/loop_width.hpp:64` | 2 | 86 | 183 | hayır |
| `nscad::kernel::CadEntity::one` | [database](../sources/mod-database.md) | `nscad/include/nscad/entities.hpp:486` | 1 | 86 | 151 | hayır |
| `nscad::kernel::CadEntity::leader_tips` | [database](../sources/mod-database.md) | `nscad/include/nscad/entities.hpp:413` | 8 | 85 | 151 | hayır |
| `nscad::kernel::CadEntity::one` | [database](../sources/mod-database.md) | `nscad/include/nscad/entities.hpp:486` | 5 | 85 | 150 | hayır |
| `nscad::kernel::distance_to_sq` | [geometry](../sources/mod-geometry.md) | `nscad/src/geometry/Point.cpp:27` | 5 | 85 | 155 | hayır |
| `nscad::kernel::CadEntity::insert_pt` | [database](../sources/mod-database.md) | `nscad/include/nscad/entities.hpp:330` | 15 | 82 | 150 | hayır |
| `nscad::kernel::policy::is_zero` | [policy](../sources/mod-policy.md) | `nscad/include/nscad/policy.hpp:122` | 14 | 82 | 154 | hayır |
| `nscad::kernel::CadEntity::text_value` | [database](../sources/mod-database.md) | `nscad/include/nscad/entities.hpp:342` | 6 | 82 | 150 | hayır |
| `nscad::kernel::validate` | [polygon](../sources/mod-polygon.md) | `nscad/src/polygon/PolygonValidate.cpp:195` | 14 | 81 | 183 | hayır |
| `nscad::kernel::CadEntity::one` | [database](../sources/mod-database.md) | `nscad/include/nscad/entities.hpp:486` | 1 | 81 | 149 | hayır |
| `nscad::kernel::CadEntity::dim_p1` | [database](../sources/mod-database.md) | `nscad/include/nscad/entities.hpp:431` | 8 | 80 | 149 | hayır |
| `nscad::kernel::CadEntity::dim_p2` | [database](../sources/mod-database.md) | `nscad/include/nscad/entities.hpp:433` | 8 | 80 | 149 | hayır |
| `nscad::kernel::CadEntity::origin1` | [database](../sources/mod-database.md) | `nscad/include/nscad/entities.hpp:427` | 8 | 80 | 150 | hayır |
| `nscad::kernel::CadEntity::origin2` | [database](../sources/mod-database.md) | `nscad/include/nscad/entities.hpp:429` | 8 | 80 | 150 | hayır |
| `nscad::kernel::CadEntity::text_pt` | [database](../sources/mod-database.md) | `nscad/include/nscad/entities.hpp:435` | 8 | 80 | 149 | hayır |
| `nscad::kernel::math::atan` | [math](../sources/mod-math.md) | `nscad/src/math/TrigInverse.cpp:63` | 2 | 80 | 102 | hayır |
| `nscad::kernel::CadEntity::one` | [database](../sources/mod-database.md) | `nscad/include/nscad/entities.hpp:486` | 1 | 80 | 149 | hayır |
| `nscad::kernel::Point2D::dot` | [geometry](../sources/mod-geometry.md) | `nscad/include/nscad/geometry.hpp:322` | 30 | 79 | 93 | hayır |
| `nscad::kernel::math::atan2` | [math](../sources/mod-math.md) | `nscad/src/math/TrigInverse.cpp:112` | 26 | 79 | 102 | hayır |
| `nscad::kernel::distance_to` | [geometry](../sources/mod-geometry.md) | `nscad/src/geometry/Point.cpp:23` | 16 | 79 | 154 | hayır |

## Dolaylı Çağrı İçeren Çekirdek Fonksiyonlar (`has_indirect_calls: true` — 18 adet)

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
