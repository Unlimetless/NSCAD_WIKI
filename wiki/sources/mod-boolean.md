---
type: source
title: "Modül: boolean (Polygon Boolean (2D CSG))"
description: "Düzlemsel düzenleme (planar arrangement) üzerinde `Union`, `Intersection`, `Difference` ve `Xor`. (2 dosya, 1974 LOC)."
resource: "nscad/include/nscad/polygon_boolean.hpp"
tags: [module, boolean, nscad]
authored_by: "build_index.py"
created: "2026-12-06"
updated: "2026-12-06"
source_commit: "8b747d5"
human_approved: false
---

<!-- AUTO-GENERATED:START -->
# Modül Kaynak Kartı: `boolean` — Polygon Boolean (2D CSG)

Üst dizin: [Ana İndeks](../../index.md) | Envanter: [codebase-inventory.md](../index/codebase-inventory.md) | Çağrı Grafiği: [call-graph.md](../index/call-graph.md)

## Özet

Düzlemsel düzenleme (planar arrangement) üzerinde `Union`, `Intersection`, `Difference` ve `Xor`.

## Dosya & Sembol Envanteri

- **Toplam Dosya**: 2 (`include/`: 1, `src/`: 1), toplam **1974** LOC (`nscad/include/nscad/polygon_boolean.hpp:1`).
- **Bağımlı Olduğu Modüller**: [geometry](mod-geometry.md), [internal](mod-internal.md), [math](mod-math.md), [policy](mod-policy.md), [polygon](mod-polygon.md)
- **Bu Modülü Kullanan Modüller**: [hatch](mod-hatch.md), [polygon](mod-polygon.md)

| Katman | Dosya | Satır | SHA-256 |
|---|---|---|---|
| `include` | `nscad/include/nscad/polygon_boolean.hpp` | 89 | `1a7bb1d99c8ef45f7bf6696b1bcf945b1b082522523f7c11726deb61ec6adc4c` |
| `src` | `nscad/src/boolean/PolygonBoolean.cpp` | 1885 | `db23e8e647dc4a398dcc95b46502cad9f6d82b2b86a5cdb3af419bffce41bb0d` |

## Ana İddialar

- `struct` `nscad::kernel::(anon)::Arrangement` tipi bu modülde tanımlıdır (`nscad/src/boolean/PolygonBoolean.cpp:338`).
- `struct` `nscad::kernel::(anon)::BoundaryEdge` tipi bu modülde tanımlıdır (`nscad/src/boolean/PolygonBoolean.cpp:1229`).
- `struct` `nscad::kernel::(anon)::Piece` tipi bu modülde tanımlıdır (`nscad/src/boolean/PolygonBoolean.cpp:1031`).
- `class` `nscad::kernel::(anon)::RayIndex` tipi bu modülde tanımlıdır (`nscad/src/boolean/PolygonBoolean.cpp:1117`).
- `struct` `nscad::kernel::(anon)::RingEdges` tipi bu modülde tanımlıdır (`nscad/src/boolean/PolygonBoolean.cpp:360`).
- `struct` `nscad::kernel::(anon)::Segment` tipi bu modülde tanımlıdır (`nscad/src/boolean/PolygonBoolean.cpp:1053`).
- `struct` `nscad::kernel::(anon)::Sides` tipi bu modülde tanımlıdır (`nscad/src/boolean/PolygonBoolean.cpp:1192`).
- `struct` `nscad::kernel::(anon)::Step` tipi bu modülde tanımlıdır (`nscad/src/boolean/PolygonBoolean.cpp:1330`).
- `struct` `nscad::kernel::PolyBoolResult` tipi bu modülde tanımlıdır (`nscad/include/nscad/polygon_boolean.hpp:26`).
- `enum` `nscad::kernel::PolygonBoolOp` tipi bu modülde tanımlıdır (`nscad/include/nscad/polygon_boolean.hpp:13`).
- `using` `nscad::kernel::PolygonWithHoles` tipi bu modülde tanımlıdır (`nscad/include/nscad/polygon_boolean.hpp:24`).
- `nscad::kernel::PolyBoolResult::piece_count` API girişi (`nscad/include/nscad/polygon_boolean.hpp:55`) 0 doğrudan çağıran / 0 geçişli (doğrudan dahil) ve 4 doğrudan teste bağlıdır.
- `nscad::kernel::PolyBoolResult::total_shape_area` API girişi (`nscad/include/nscad/polygon_boolean.hpp:62`) 0 doğrudan çağıran / 0 geçişli (doğrudan dahil) ve 15 doğrudan teste bağlıdır.
- `nscad::kernel::PolyBoolResult::empty` API girişi (`nscad/include/nscad/polygon_boolean.hpp:54`) 0 doğrudan çağıran / 0 geçişli (doğrudan dahil) ve 7 doğrudan teste bağlıdır.
- `nscad::kernel::PolyBoolResult::has_holes` API girişi (`nscad/include/nscad/polygon_boolean.hpp:56`) 2 doğrudan çağıran / 8 geçişli (doğrudan dahil) ve 1 doğrudan teste bağlıdır.
- Modül `policy::GEOMETRIC_EPS` sabitini 12 noktada kullanır (örn. `nscad/src/boolean/PolygonBoolean.cpp:316`).
- Deterministik `math::atan2` 1 noktada çağrılır (örn. `nscad/src/boolean/PolygonBoolean.cpp:1271`).
- Exact/açı yardımcısı `exact_proper_crossing` 1 noktada çağrılır (örn. `nscad/src/boolean/PolygonBoolean.cpp:652`).
- Exact/açı yardımcısı `exact_range_ok` 4 noktada çağrılır (örn. `nscad/src/boolean/PolygonBoolean.cpp:650`).
- Exact/açı yardımcısı `proper_crossing` 1 noktada çağrılır (örn. `nscad/src/boolean/PolygonBoolean.cpp:684`).

## Doğrudan AST Test Kapsamı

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
- *(+3 ek test; tam liste [test-coverage-map.md](../index/test-coverage-map.md) içinde)*

## İlişkili Varlıklar ve Kavramlar

- **Kavramlar**: [polygon-boolean-csg](../concepts/polygon-boolean-csg.md), [exact-predicates](../concepts/exact-predicates.md), [tolerance-policy](../concepts/tolerance-policy.md)
- **Varlıklar**: [KernelError](../entities/kernel-error.md), [Point2D](../entities/point2d.md), [PolyBoolResult](../entities/poly-bool-result.md), [Polygon2D](../entities/polygon2d.md), [PolygonBoolOp](../entities/polygon-bool-op.md), [Region](../entities/region.md)

<!-- AUTO-GENERATED:END -->

## Sentez

*(Henüz elle sentez notu eklenmedi.)*
