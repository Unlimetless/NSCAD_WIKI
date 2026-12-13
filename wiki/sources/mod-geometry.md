---
type: source
title: "Modül: geometry (Geometry Primitives & Transform2D)"
description: "`Point2D`, `Bounds2D`, analitik geometri yardımcıları, `KernelError` ve `Transform2D`. (7 dosya, 2118 LOC)."
resource: "nscad/include/nscad/geometry.hpp"
tags: [module, geometry, nscad]
authored_by: "build_index.py"
created: "2026-12-13"
updated: "2026-12-13"
source_commit: "3a57002"
human_approved: false
---

<!-- AUTO-GENERATED:START -->
# Modül Kaynak Kartı: `geometry` — Geometry Primitives & Transform2D

Üst dizin: [Ana İndeks](../../index.md) | Envanter: [codebase-inventory.md](../index/codebase-inventory.md) | Çağrı Grafiği: [call-graph.md](../index/call-graph.md)

## Özet

`Point2D`, `Bounds2D`, analitik geometri yardımcıları, `KernelError` ve `Transform2D`.

## Dosya & Sembol Envanteri

- **Toplam Dosya**: 7 (`include/`: 2, `src/`: 5), toplam **2118** LOC (`nscad/include/nscad/geometry.hpp:1`).
- **Bağımlı Olduğu Modüller**: [database](mod-database.md), [dimension](mod-dimension.md), [internal](mod-internal.md), [math](mod-math.md), [policy](mod-policy.md), [polygon](mod-polygon.md), [text](mod-text.md)
- **Bu Modülü Kullanan Modüller**: [block](mod-block.md), [boolean](mod-boolean.md), [constraint](mod-constraint.md), [database](mod-database.md), [dimension](mod-dimension.md), [edit](mod-edit.md), [hatch](mod-hatch.md), [internal](mod-internal.md), [polygon](mod-polygon.md), [selection](mod-selection.md), [snap](mod-snap.md), [text](mod-text.md)

| Katman | Dosya | Satır | SHA-256 |
|---|---|---|---|
| `include` | `nscad/include/nscad/geometry.hpp` | 590 | `74b0932fdc2e145008a506288b37b456cf1ed01deb551c1db090f100336a1cb0` |
| `include` | `nscad/include/nscad/transform2d.hpp` | 189 | `5c5371aea2f1e279625942e0ff8debbac3f9691669830aed5ac6840c3e890eb3` |
| `src` | `nscad/src/geometry/Bounds.cpp` | 82 | `87aae94ad13075eab9cac047cb4f592c5eb736f989bc75ed29fb0c072dcda631` |
| `src` | `nscad/src/geometry/Entity.cpp` | 310 | `7c12509a737d774e168ae4a2540bd1f08156c2fa7be8e99db6176e00cc500295` |
| `src` | `nscad/src/geometry/Geometry.cpp` | 686 | `31bf7ee2f0223d6516123c2c31a9009afea28945ea6c4d78b73853903bbfb6a0` |
| `src` | `nscad/src/geometry/Point.cpp` | 33 | `1c8359cd8fb7f07bff3c8d4de12e882ade9a4d731f0373b1b0fdac6f0d646845` |
| `src` | `nscad/src/geometry/Transform2D.cpp` | 228 | `7be1b6718c42bbae859871a2ca5f823753d978daf9c72048e9218939f97858aa` |

## Ana İddialar

- `struct` `nscad::kernel::(anon)::ChordFrame` tipi bu modülde tanımlıdır (`nscad/src/geometry/Geometry.cpp:33`).
- `struct` `nscad::kernel::Bounds2D` tipi bu modülde tanımlıdır (`nscad/include/nscad/geometry.hpp:363`).
- `struct` `nscad::kernel::BulgeArc` tipi bu modülde tanımlıdır (`nscad/include/nscad/geometry.hpp:397`).
- `enum` `nscad::kernel::BulgeKind` tipi bu modülde tanımlıdır (`nscad/include/nscad/geometry.hpp:412`).
- `struct` `nscad::kernel::Geometry::ClipLineResult` tipi bu modülde tanımlıdır (`nscad/include/nscad/geometry.hpp:437`).
- `class` `nscad::kernel::Geometry` tipi bu modülde tanımlıdır (`nscad/include/nscad/geometry.hpp:416`).
- `enum` `nscad::kernel::KernelError` tipi bu modülde tanımlıdır (`nscad/include/nscad/geometry.hpp:58`).
- `struct` `nscad::kernel::Point2D` tipi bu modülde tanımlıdır (`nscad/include/nscad/geometry.hpp:293`).
- `class` `nscad::kernel::Polygon2D` tipi bu modülde tanımlıdır (`nscad/include/nscad/geometry.hpp:539`).
- `struct` `nscad::kernel::ResolveBudget` tipi bu modülde tanımlıdır (`nscad/include/nscad/geometry.hpp:44`).
- `enum` `nscad::kernel::TextHAlign` tipi bu modülde tanımlıdır (`nscad/include/nscad/geometry.hpp:278`).
- `enum` `nscad::kernel::TextVAlign` tipi bu modülde tanımlıdır (`nscad/include/nscad/geometry.hpp:284`).
- `class` `nscad::kernel::Transform2D` tipi bu modülde tanımlıdır (`nscad/include/nscad/transform2d.hpp:27`).
- `struct` `nscad::kernel::Vertex2D` tipi bu modülde tanımlıdır (`nscad/include/nscad/geometry.hpp:350`).
- `nscad::kernel::Transform2D::Transform2D` API girişi (`nscad/include/nscad/transform2d.hpp:37`) 0 doğrudan çağıran / 0 geçişli (doğrudan dahil) ve 0 doğrudan teste bağlıdır.
- `nscad::kernel::Transform2D::Transform2D` API girişi (`nscad/include/nscad/transform2d.hpp:30`) 0 doğrudan çağıran / 0 geçişli (doğrudan dahil) ve 0 doğrudan teste bağlıdır.
- `nscad::kernel::Transform2D::operator*=` API girişi (`nscad/include/nscad/transform2d.hpp:148`) 0 doğrudan çağıran / 0 geçişli (doğrudan dahil) ve 0 doğrudan teste bağlıdır.
- `nscad::kernel::ResolveBudget::try_consume` API girişi (`nscad/include/nscad/geometry.hpp:49`) 2 doğrudan çağıran / 18 geçişli (doğrudan dahil) ve 0 doğrudan teste bağlıdır.
- `nscad::kernel::Point2D::operator/=` API girişi (`nscad/include/nscad/geometry.hpp:313`) 0 doğrudan çağıran / 0 geçişli (doğrudan dahil) ve 0 doğrudan teste bağlıdır.
- `nscad::kernel::Point2D::operator-=` API girişi (`nscad/include/nscad/geometry.hpp:311`) 0 doğrudan çağıran / 0 geçişli (doğrudan dahil) ve 0 doğrudan teste bağlıdır.
- `nscad::kernel::Point2D::operator*=` API girişi (`nscad/include/nscad/geometry.hpp:312`) 0 doğrudan çağıran / 0 geçişli (doğrudan dahil) ve 0 doğrudan teste bağlıdır.
- `nscad::kernel::Point2D::operator+=` API girişi (`nscad/include/nscad/geometry.hpp:310`) 3 doğrudan çağıran / 3 geçişli (doğrudan dahil) ve 0 doğrudan teste bağlıdır.
- `nscad::kernel::Bounds2D::reset` API girişi (`nscad/include/nscad/geometry.hpp:382`) 3 doğrudan çağıran / 17 geçişli (doğrudan dahil) ve 0 doğrudan teste bağlıdır.
- `nscad::kernel::Bounds2D::Bounds2D` API girişi (`nscad/include/nscad/geometry.hpp:368`) 0 doğrudan çağıran / 0 geçişli (doğrudan dahil) ve 0 doğrudan teste bağlıdır.
- `nscad::kernel::Polygon2D::add_vertex` API girişi (`nscad/include/nscad/geometry.hpp:553`) 1 doğrudan çağıran / 8 geçişli (doğrudan dahil) ve 1 doğrudan teste bağlıdır.
- `nscad::kernel::Polygon2D::Polygon2D` API girişi (`nscad/include/nscad/geometry.hpp:545`) 0 doğrudan çağıran / 0 geçişli (doğrudan dahil) ve 0 doğrudan teste bağlıdır.
- `nscad::kernel::Polygon2D::Polygon2D` API girişi (`nscad/include/nscad/geometry.hpp:544`) 0 doğrudan çağıran / 0 geçişli (doğrudan dahil) ve 0 doğrudan teste bağlıdır.
- `nscad::kernel::Polygon2D::Polygon2D` API girişi (`nscad/include/nscad/geometry.hpp:543`) 0 doğrudan çağıran / 0 geçişli (doğrudan dahil) ve 0 doğrudan teste bağlıdır.
- `nscad::kernel::Polygon2D::operator[]` API girişi (`nscad/include/nscad/geometry.hpp:552`) 3 doğrudan çağıran / 11 geçişli (doğrudan dahil) ve 1 doğrudan teste bağlıdır.
- `nscad::kernel::to_string` API girişi (`nscad/include/nscad/geometry.hpp:178`) 2 doğrudan çağıran / 5 geçişli (doğrudan dahil) ve 22 doğrudan teste bağlıdır.
- `nscad::kernel::operator*` API girişi (`nscad/include/nscad/geometry.hpp:357`) 0 doğrudan çağıran / 0 geçişli (doğrudan dahil) ve 1 doğrudan teste bağlıdır.
- `nscad::kernel::Transform2D::determinant` API girişi (`nscad/include/nscad/transform2d.hpp:107`) 4 doğrudan çağıran / 12 geçişli (doğrudan dahil) ve 2 doğrudan teste bağlıdır.
- `nscad::kernel::Transform2D::is_invertible` API girişi (`nscad/include/nscad/transform2d.hpp:114`) 2 doğrudan çağıran / 3 geçişli (doğrudan dahil) ve 1 doğrudan teste bağlıdır.
- `nscad::kernel::Transform2D::transform_vector` API girişi (`nscad/include/nscad/transform2d.hpp:164`) 2 doğrudan çağıran / 11 geçişli (doğrudan dahil) ve 1 doğrudan teste bağlıdır.
- Modül `policy::ANGLE_EPS` sabitini 3 noktada doğrudan kullanır (örn. `nscad/src/geometry/Entity.cpp:63`) ve 1 takma ad tanımlar (örn. `nscad/include/nscad/geometry.hpp:30`).
- Modül `policy::DET_EPS` sabitini 1 noktada kullanır (örn. `nscad/include/nscad/transform2d.hpp:114`).
- Modül `policy::GEOMETRIC_EPS` sabitini 11 noktada doğrudan kullanır (örn. `nscad/src/geometry/Entity.cpp:260`) ve 1 takma ad tanımlar (örn. `nscad/include/nscad/geometry.hpp:31`).
- Modül `policy::MAX_COORDINATE` sabiti için 1 takma ad tanımlar (örn. `nscad/include/nscad/geometry.hpp:32`).
- Modül `policy::MIN_LEN_SQ` sabitini 1 noktada kullanır (örn. `nscad/src/geometry/Geometry.cpp:570`).
- Modül `policy::PARALLEL_REL_TOL` sabitini 3 noktada doğrudan kullanır (örn. `nscad/src/geometry/Geometry.cpp:99`) ve 1 takma ad tanımlar (örn. `nscad/src/geometry/Geometry.cpp:23`).
- Modül `policy::TESSELLATION_CHORD_ERROR` sabitini 2 noktada kullanır (örn. `nscad/include/nscad/geometry.hpp:510`).
- Modül `policy::TEXT_WIDTH_FACTOR` sabitini 2 noktada kullanır (örn. `nscad/src/geometry/Entity.cpp:113`).
- Deterministik `math::acos` 1 noktada çağrılır (örn. `nscad/src/geometry/Geometry.cpp:518`).
- Deterministik `math::atan` 1 noktada çağrılır (örn. `nscad/src/geometry/Geometry.cpp:349`).
- Deterministik `math::atan2` 8 noktada çağrılır (örn. `nscad/src/geometry/Entity.cpp:188`).
- Deterministik `math::sin` 3 noktada çağrılır (örn. `nscad/src/geometry/Geometry.cpp:42`).
- Deterministik `math::sincos` 3 noktada çağrılır (örn. `nscad/src/geometry/Entity.cpp:94`).

## Doğrudan AST Test Kapsamı

- `nscad/tests/atomicity/block_undo.cpp`
- `nscad/tests/atomicity/edit_all_or_nothing.cpp`
- `nscad/tests/atomicity/edit_guards_stretch_grip.cpp`
- `nscad/tests/atomicity/journal_before_mutate.cpp`
- `nscad/tests/atomicity/measure_style_conflict_refusal.cpp`
- `nscad/tests/atomicity/operation_scope.cpp`
- `nscad/tests/atomicity/selection_edit_step.cpp`
- `nscad/tests/atomicity/undo_empty_history.cpp`
- `nscad/tests/boolean/coincidence_predicate_contract.cpp`
- `nscad/tests/boolean/eps_boundary_contract.cpp`
- `nscad/tests/boolean/near_collinear_contract.cpp`
- `nscad/tests/edit/edit_fillet.cpp`
- `nscad/tests/edit/edit_offset.cpp`
- `nscad/tests/edit/edit_trim.cpp`
- `nscad/tests/geometry/arc_ccw_angle_order.cpp`
- `nscad/tests/geometry/block_insert_transform.cpp`
- `nscad/tests/geometry/block_resolve_semantics.cpp`
- `nscad/tests/geometry/block_transform_parity.cpp`
- `nscad/tests/geometry/block_transform_shapes.cpp`
- `nscad/tests/geometry/boolean_characterization.cpp`
- *(+91 ek test; tam liste [test-coverage-map.md](../index/test-coverage-map.md) içinde)*

## İlişkili Varlıklar ve Kavramlar

- **Kavramlar**: [architecture-overview](../concepts/architecture-overview.md), [tolerance-policy](../concepts/tolerance-policy.md), [deterministic-math](../concepts/deterministic-math.md)
- **Varlıklar**: [Bounds2D](../entities/bounds2d.md), [BulgeArc](../entities/bulge-arc.md), [BulgeKind](../entities/bulge-kind.md), [CadBlock](../entities/cad-block.md), [CadEntity](../entities/cad-entity.md), [DimStyle](../entities/dim-style.md), [DimensionGeometry](../entities/dimension-geometry.md), [DimensionType](../entities/dimension-type.md), [EntityType](../entities/entity-type.md), [HatchKernel](../entities/hatch-kernel.md), [KernelError](../entities/kernel-error.md), [OrdinateAxis](../entities/ordinate-axis.md), [Point2D](../entities/point2d.md), [Polygon2D](../entities/polygon2d.md), [Region](../entities/region.md), [ResolveBudget](../entities/resolve-budget.md), [TextHAlign](../entities/text-halign.md), [TextVAlign](../entities/text-valign.md), [Transform2D](../entities/transform2d.md)

<!-- AUTO-GENERATED:END -->

## Sentez

Faz 4 uygulaması `3a57002` commit'inde yerel ikiz `nscad/` üzerine uygulandı ([plan-transform2d.md](../../actions/plan-transform2d.md), [backlog.md](../../actions/backlog.md): `ACT-GEOMETRY-001` .. `ACT-GEOMETRY-011`).

- `policy::DET_EPS` boyutsuz bir çarpandır; `Transform2D::is_invertible` tekilliği `abs(det) > DET_EPS * scale * scale` ile ölçer, mutlak determinant tabanı değildir (`nscad/include/nscad/policy.hpp:36-40`, `nscad/include/nscad/transform2d.hpp:111-132`).
- `inverse` determinant overflow veya `is_invertible` başarısızlığında `ok=false` ile kimlik matrisi döndürür; cofactor bölmesinden önce `std::isfinite(det)` kontrol edilir (`nscad/src/geometry/Transform2D.cpp:129-136`).
- `mirror(p1,p2)` sıfır uzunluklu ekseni quiet-NaN matrisle reddeder; `NORMALIZATION_EPS` dalı kaldırıldı (`nscad/src/geometry/Transform2D.cpp:72-81`, `nscad/include/nscad/transform2d.hpp:67-70`).
- `nearly_equals` sonlu olmayan girdileri eşit saymaz; `transform_bounds` sonlu olmayan köşeli sonlu bir kutu üretmez (`nscad/src/geometry/Transform2D.cpp:176-191`, `nscad/src/geometry/Transform2D.cpp:209-221`).
- `transform_selection` tek girişi `Transform2D::validate()` üzerinden yapar (ayrık determinant kapısı yoktur) (`nscad/src/selection/Selection.cpp:619-627`).
- Yeni regresyonlar: `Transform2D_NearlyEqualsRejectsNonFinite` (`nscad/tests/geometry/transform2d_basics.cpp:345`), `Transform2D_UniformScaleInverseCloses` (`nscad/tests/geometry/transform2d_basics.cpp:360`), `Transform2D_OverflowDeterminantIsSingular` (`nscad/tests/geometry/transform2d_basics.cpp:385`), `Transform2D_NonFiniteCornerIsEmpty` (`nscad/tests/geometry/transform2d_basics.cpp:402`).

## Onaylı Denetimler

- `3a57002` (Faz 1 + Faz 2): [internal.md](../../audits/geometry-primitives/3a57002/internal.md) | [research.md](../../audits/geometry-primitives/3a57002/research.md) | [reproduce.md](../../audits/geometry-primitives/3a57002/reproduce.md) | [verify.md](../../audits/geometry-primitives/3a57002/verify.md) | [verdict.md](../../audits/geometry-primitives/3a57002/verdict.md)
- `e84897a` (Faz 1 + Faz 2): [internal.md](../../audits/transform2d/e84897a/internal.md) | [research.md](../../audits/transform2d/e84897a/research.md) | [reproduce.md](../../audits/transform2d/e84897a/reproduce.md) | [verify.md](../../audits/transform2d/e84897a/verify.md) | [verdict.md](../../audits/transform2d/e84897a/verdict.md)
