---
type: source
title: "Modül: polygon (Polygon2D, Region, Offset & Simplify)"
description: "`Polygon2D` ölçüm/doğrulama, tek/çoklu halka offset, kesme, `Region` ve `Simplify`. (13 dosya, 3441 LOC)."
resource: "nscad/include/nscad/offset_rings.hpp"
tags: [module, polygon, nscad]
authored_by: "build_index.py"
created: "2026-12-06"
updated: "2026-12-06"
source_commit: "8b747d5"
human_approved: false
---

<!-- AUTO-GENERATED:START -->
# Modül Kaynak Kartı: `polygon` — Polygon2D, Region, Offset & Simplify

Üst dizin: [Ana İndeks](../../index.md) | Envanter: [codebase-inventory.md](../index/codebase-inventory.md) | Çağrı Grafiği: [call-graph.md](../index/call-graph.md)

## Özet

`Polygon2D` ölçüm/doğrulama, tek/çoklu halka offset, kesme, `Region` ve `Simplify`.

## Dosya & Sembol Envanteri

- **Toplam Dosya**: 13 (`include/`: 5, `src/`: 8), toplam **3441** LOC (`nscad/include/nscad/offset_rings.hpp:1`).
- **Bağımlı Olduğu Modüller**: [boolean](mod-boolean.md), [geometry](mod-geometry.md), [internal](mod-internal.md), [policy](mod-policy.md)
- **Bu Modülü Kullanan Modüller**: [boolean](mod-boolean.md), [edit](mod-edit.md), [geometry](mod-geometry.md)

| Katman | Dosya | Satır | SHA-256 |
|---|---|---|---|
| `include` | `nscad/include/nscad/offset_rings.hpp` | 74 | `bbafe8bb84411d962418a63d229be2e25ba49f1060cd58b974b4463a7d1deca2` |
| `include` | `nscad/include/nscad/polygon_offset.hpp` | 63 | `d4748e921be5dac406c654bc8438d5e9708ba01bd2aa8bcebf1d2732a991836b` |
| `include` | `nscad/include/nscad/polygon_slice.hpp` | 15 | `c43eacdbc07e5ba7a258c63a86afeb9cd1601203b86b379609fa1b678354cd2d` |
| `include` | `nscad/include/nscad/region.hpp` | 85 | `5a97095227129fa6e5db251c8edc833de51b19ea02137d6caa2d5b2ac34c9825` |
| `include` | `nscad/include/nscad/simplify.hpp` | 69 | `7c424662964b3d02fcae7f2866884324d5b248c1e89a975dd1d9f070bdb27f74` |
| `src` | `nscad/src/polygon/OffsetRings.cpp` | 755 | `6089d482b8f8f64231d64ed5672339d2e1e80291e10f9aa3ade5a00bf329f46b` |
| `src` | `nscad/src/polygon/OffsetRingsCheck.cpp` | 400 | `04b0dbdb9f0dc779d52ef10809fedc5219c84eb5de1ac53a4168d7887d56d904` |
| `src` | `nscad/src/polygon/Polygon.cpp` | 182 | `7ab96a4be22ad4c07be086c86ab52fac9793097ee9f7a23464089b63a5f746dd` |
| `src` | `nscad/src/polygon/PolygonOffset.cpp` | 1000 | `3be1a496f96a108747146388df7aed130da9ccee4aed5aed7d1c378580847687` |
| `src` | `nscad/src/polygon/PolygonSlice.cpp` | 117 | `be87323ef5db9f9f2263d50530abe0348f7e0d373ec75453ab088b1c08ee05f2` |
| `src` | `nscad/src/polygon/PolygonValidate.cpp` | 254 | `9fc48e54c0ad5b412a55d07676a54f0a81fa8e4b08ff4d5b1fe2e40e612b9595` |
| `src` | `nscad/src/polygon/Region.cpp` | 240 | `251d0cebaac80d02bb708b0e5e688270e75750999f1332dc7df7292be5991ba3` |
| `src` | `nscad/src/polygon/Simplify.cpp` | 187 | `61db180208f42d027fd440ebf0cf6a09368c09da1d7ebf3d3392312ef687c8ba` |

## Ana İddialar

- `struct` `nscad::kernel::(anon)::OffsetInput` tipi bu modülde tanımlıdır (`nscad/src/polygon/PolygonOffset.cpp:200`).
- `struct` `nscad::kernel::(anon)::RingState` tipi bu modülde tanımlıdır (`nscad/src/polygon/PolygonOffset.cpp:212`).
- `struct` `nscad::kernel::(anon)::ShiftedLine` tipi bu modülde tanımlıdır (`nscad/src/polygon/PolygonOffset.cpp:196`).
- `struct` `nscad::kernel::Region` tipi bu modülde tanımlıdır (`nscad/include/nscad/region.hpp:17`).
- `struct` `nscad::kernel::SimplifyResult` tipi bu modülde tanımlıdır (`nscad/include/nscad/simplify.hpp:33`).
- `struct` `nscad::kernel::detail::EdgeRun` tipi bu modülde tanımlıdır (`nscad/src/polygon/OffsetRings.cpp:246`).
- `struct` `nscad::kernel::detail::OffsetLine` tipi bu modülde tanımlıdır (`nscad/src/polygon/OffsetRings.cpp:60`).
- `struct` `nscad::kernel::detail::OnLine` tipi bu modülde tanımlıdır (`nscad/src/polygon/OffsetRings.cpp:508`).
- `struct` `nscad::kernel::detail::OutsetRegion` tipi bu modülde tanımlıdır (`nscad/src/polygon/OffsetRings.cpp:395`).
- `struct` `nscad::kernel::detail::RingOwner` tipi bu modülde tanımlıdır (`nscad/src/polygon/OffsetRings.cpp:548`).
- `struct` `nscad::kernel::detail::TaggedRing` tipi bu modülde tanımlıdır (`nscad/src/polygon/OffsetRings.cpp:614`).
- `nscad::kernel::Region::hole_count` API girişi (`nscad/include/nscad/region.hpp:31`) 0 doğrudan çağıran / 0 geçişli (doğrudan dahil) ve 2 doğrudan teste bağlıdır.
- `nscad::kernel::Region::area` API girişi (`nscad/include/nscad/region.hpp:23`) 1 doğrudan çağıran / 1 geçişli (doğrudan dahil) ve 2 doğrudan teste bağlıdır.
- `nscad::kernel::Region::empty` API girişi (`nscad/include/nscad/region.hpp:30`) 0 doğrudan çağıran / 0 geçişli (doğrudan dahil) ve 0 doğrudan teste bağlıdır.
- Modül `policy::ANGLE_EPS` sabitini 3 noktada kullanır (örn. `nscad/src/polygon/OffsetRings.cpp:78`).
- Modül `policy::DENOM_EPS` sabitini 2 noktada kullanır (örn. `nscad/src/polygon/PolygonSlice.cpp:78`).
- Modül `policy::GEOMETRIC_EPS` sabitini 33 noktada kullanır (örn. `nscad/include/nscad/region.hpp:42`).
- Modül `policy::MAX_COORDINATE` sabitini 2 noktada kullanır (örn. `nscad/src/polygon/PolygonOffset.cpp:917`).
- Modül `policy::MIN_LEN_SQ` sabitini 4 noktada kullanır (örn. `nscad/src/polygon/PolygonOffset.cpp:523`).
- Modül `policy::PARALLEL_REL_TOL` sabitini 3 noktada kullanır (örn. `nscad/src/polygon/OffsetRings.cpp:523`).
- Exact/açı yardımcısı `exact_range_ok` 2 noktada çağrılır (örn. `nscad/src/polygon/OffsetRingsCheck.cpp:342`).
- Exact/açı yardımcısı `on_closed_segment` 7 noktada çağrılır (örn. `nscad/src/polygon/OffsetRingsCheck.cpp:120`).
- Exact/açı yardımcısı `orient_sign` 11 noktada çağrılır (örn. `nscad/src/polygon/OffsetRingsCheck.cpp:119`).
- Exact/açı yardımcısı `segments_meet` 3 noktada çağrılır (örn. `nscad/src/polygon/OffsetRingsCheck.cpp:94`).

## Doğrudan AST Test Kapsamı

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
- *(+15 ek test; tam liste [test-coverage-map.md](../index/test-coverage-map.md) içinde)*

## İlişkili Varlıklar ve Kavramlar

- **Kavramlar**: [polygon-offset-and-rings](../concepts/polygon-offset-and-rings.md), [polygon-boolean-csg](../concepts/polygon-boolean-csg.md), [exact-predicates](../concepts/exact-predicates.md), [tolerance-policy](../concepts/tolerance-policy.md)
- **Varlıklar**: [Bounds2D](../entities/bounds2d.md), [KernelError](../entities/kernel-error.md), [Point2D](../entities/point2d.md), [PolyBoolResult](../entities/poly-bool-result.md), [Polygon2D](../entities/polygon2d.md), [PolygonBoolOp](../entities/polygon-bool-op.md), [Region](../entities/region.md)

<!-- AUTO-GENERATED:END -->

## Sentez

*(Henüz elle sentez notu eklenmedi.)*
