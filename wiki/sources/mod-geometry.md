---
type: source
title: "Module: geometry (Geometry Primitives & Transform2D)"
description: "`Point2D`, `Bounds2D`, analytic geometry helpers, `KernelError` and `Transform2D`. (7 files, 2183 LOC)."
resource: "nscad/include/nscad/geometry.hpp"
tags: [module, geometry, nscad]
authored_by: "build_index.py"
created: "2026-12-20"
updated: "2026-12-20"
source_commit: "335f131"
human_approved: false
---

<!-- AUTO-GENERATED:START -->
# Module Source Card: `geometry` - Geometry Primitives & Transform2D

Parent: [Main Index](../../index.md) | Inventory: [codebase-inventory.md](../index/codebase-inventory.md) | Call Graph: [call-graph.md](../index/call-graph.md)

## Summary

`Point2D`, `Bounds2D`, analytic geometry helpers, `KernelError` and `Transform2D`.

## File & Symbol Inventory

- **Total Files**: 7 (`include/`: 2, `src/`: 5), total **2183** LOC (`nscad/include/nscad/geometry.hpp:1`).
- **Depends On Modules**: [database](mod-database.md), [dimension](mod-dimension.md), [internal](mod-internal.md), [math](mod-math.md), [policy](mod-policy.md), [polygon](mod-polygon.md), [text](mod-text.md)
- **Used By Modules**: [block](mod-block.md), [boolean](mod-boolean.md), [constraint](mod-constraint.md), [database](mod-database.md), [dimension](mod-dimension.md), [edit](mod-edit.md), [hatch](mod-hatch.md), [internal](mod-internal.md), [polygon](mod-polygon.md), [selection](mod-selection.md), [snap](mod-snap.md), [text](mod-text.md)

| Layer | File | Lines | SHA-256 |
|---|---|---|---|
| `include` | `nscad/include/nscad/geometry.hpp` | 625 | `2e6c2eac2519206cdd3d98f7fdf490ccff53f7e5161791fe8e699fa9256b6bee` |
| `include` | `nscad/include/nscad/transform2d.hpp` | 189 | `5c5371aea2f1e279625942e0ff8debbac3f9691669830aed5ac6840c3e890eb3` |
| `src` | `nscad/src/geometry/Bounds.cpp` | 92 | `7e76c8d2b749e816222648e6e3d46b1a4512b332ca4ddb420574a400d7631fc5` |
| `src` | `nscad/src/geometry/Entity.cpp` | 310 | `7c12509a737d774e168ae4a2540bd1f08156c2fa7be8e99db6176e00cc500295` |
| `src` | `nscad/src/geometry/Geometry.cpp` | 694 | `c5fffdc713907811a6c4f3f664c7aeda120cfa99676c18b07e06cd841de9aad5` |
| `src` | `nscad/src/geometry/Point.cpp` | 45 | `fc23a2bd8c667eb4f5cef745476790f8bbd91b2613c16870d3a72d9813ebc83b` |
| `src` | `nscad/src/geometry/Transform2D.cpp` | 228 | `7be1b6718c42bbae859871a2ca5f823753d978daf9c72048e9218939f97858aa` |

## Main Claims

- `struct` `nscad::kernel::(anon)::ChordFrame` type is defined in this module (`nscad/src/geometry/Geometry.cpp:34`).
- `struct` `nscad::kernel::Bounds2D` type is defined in this module (`nscad/include/nscad/geometry.hpp:374`).
- `struct` `nscad::kernel::BulgeArc` type is defined in this module (`nscad/include/nscad/geometry.hpp:408`).
- `enum` `nscad::kernel::BulgeKind` type is defined in this module (`nscad/include/nscad/geometry.hpp:423`).
- `struct` `nscad::kernel::Geometry::ClipLineResult` type is defined in this module (`nscad/include/nscad/geometry.hpp:472`).
- `class` `nscad::kernel::Geometry` type is defined in this module (`nscad/include/nscad/geometry.hpp:427`).
- `enum` `nscad::kernel::KernelError` type is defined in this module (`nscad/include/nscad/geometry.hpp:58`).
- `struct` `nscad::kernel::Point2D` type is defined in this module (`nscad/include/nscad/geometry.hpp:293`).
- `class` `nscad::kernel::Polygon2D` type is defined in this module (`nscad/include/nscad/geometry.hpp:574`).
- `struct` `nscad::kernel::ResolveBudget` type is defined in this module (`nscad/include/nscad/geometry.hpp:44`).
- `enum` `nscad::kernel::TextHAlign` type is defined in this module (`nscad/include/nscad/geometry.hpp:278`).
- `enum` `nscad::kernel::TextVAlign` type is defined in this module (`nscad/include/nscad/geometry.hpp:284`).
- `class` `nscad::kernel::Transform2D` type is defined in this module (`nscad/include/nscad/transform2d.hpp:27`).
- `struct` `nscad::kernel::Vertex2D` type is defined in this module (`nscad/include/nscad/geometry.hpp:361`).
- `nscad::kernel::Transform2D::Transform2D` API entry (`nscad/include/nscad/transform2d.hpp:37`) 0 direct callers / 0 transitive (including direct) and 0 direct tests.
- `nscad::kernel::Transform2D::Transform2D` API entry (`nscad/include/nscad/transform2d.hpp:30`) 0 direct callers / 0 transitive (including direct) and 0 direct tests.
- `nscad::kernel::Transform2D::operator*=` API entry (`nscad/include/nscad/transform2d.hpp:148`) 0 direct callers / 0 transitive (including direct) and 0 direct tests.
- `nscad::kernel::ResolveBudget::try_consume` API entry (`nscad/include/nscad/geometry.hpp:49`) 2 direct callers / 18 transitive (including direct) and 0 direct tests.
- `nscad::kernel::Point2D::operator/=` API entry (`nscad/include/nscad/geometry.hpp:309`) 0 direct callers / 0 transitive (including direct) and 1 direct tests.
- `nscad::kernel::Point2D::operator-=` API entry (`nscad/include/nscad/geometry.hpp:307`) 0 direct callers / 0 transitive (including direct) and 0 direct tests.
- `nscad::kernel::Point2D::operator*=` API entry (`nscad/include/nscad/geometry.hpp:308`) 0 direct callers / 0 transitive (including direct) and 0 direct tests.
- `nscad::kernel::Point2D::operator+=` API entry (`nscad/include/nscad/geometry.hpp:306`) 3 direct callers / 3 transitive (including direct) and 0 direct tests.
- `nscad::kernel::Bounds2D::reset` API entry (`nscad/include/nscad/geometry.hpp:393`) 3 direct callers / 17 transitive (including direct) and 0 direct tests.
- `nscad::kernel::Bounds2D::Bounds2D` API entry (`nscad/include/nscad/geometry.hpp:379`) 0 direct callers / 0 transitive (including direct) and 0 direct tests.
- `nscad::kernel::Polygon2D::add_vertex` API entry (`nscad/include/nscad/geometry.hpp:588`) 1 direct callers / 8 transitive (including direct) and 1 direct tests.
- `nscad::kernel::Polygon2D::Polygon2D` API entry (`nscad/include/nscad/geometry.hpp:580`) 0 direct callers / 0 transitive (including direct) and 0 direct tests.
- `nscad::kernel::Polygon2D::Polygon2D` API entry (`nscad/include/nscad/geometry.hpp:579`) 0 direct callers / 0 transitive (including direct) and 0 direct tests.
- `nscad::kernel::Polygon2D::Polygon2D` API entry (`nscad/include/nscad/geometry.hpp:578`) 0 direct callers / 0 transitive (including direct) and 0 direct tests.
- `nscad::kernel::Polygon2D::operator[]` API entry (`nscad/include/nscad/geometry.hpp:587`) 3 direct callers / 11 transitive (including direct) and 1 direct tests.
- `nscad::kernel::to_string` API entry (`nscad/include/nscad/geometry.hpp:178`) 2 direct callers / 5 transitive (including direct) and 22 direct tests.
- `nscad::kernel::operator*` API entry (`nscad/include/nscad/geometry.hpp:368`) 0 direct callers / 0 transitive (including direct) and 1 direct tests.
- `nscad::kernel::Transform2D::determinant` API entry (`nscad/include/nscad/transform2d.hpp:107`) 4 direct callers / 12 transitive (including direct) and 2 direct tests.
- `nscad::kernel::Transform2D::is_invertible` API entry (`nscad/include/nscad/transform2d.hpp:114`) 2 direct callers / 3 transitive (including direct) and 1 direct tests.
- `nscad::kernel::Transform2D::transform_vector` API entry (`nscad/include/nscad/transform2d.hpp:164`) 2 direct callers / 11 transitive (including direct) and 1 direct tests.
- The module uses the `policy::ANGLE_EPS` constant directly at 3 points (e.g. `nscad/src/geometry/Entity.cpp:63`) and defines 1 aliases (e.g. `nscad/include/nscad/geometry.hpp:30`).
- The module uses the `policy::DET_EPS` constant at 1 points (e.g. `nscad/include/nscad/transform2d.hpp:114`).
- The module uses the `policy::GEOMETRIC_EPS` constant directly at 11 points (e.g. `nscad/src/geometry/Entity.cpp:260`) and defines 1 aliases (e.g. `nscad/include/nscad/geometry.hpp:31`).
- For the `policy::MAX_COORDINATE` constant, the module defines 1 aliases (e.g. `nscad/include/nscad/geometry.hpp:32`).
- The module uses the `policy::MIN_LEN_SQ` constant at 1 points (e.g. `nscad/src/geometry/Geometry.cpp:578`).
- The module uses the `policy::PARALLEL_REL_TOL` constant directly at 3 points (e.g. `nscad/src/geometry/Geometry.cpp:107`) and defines 1 aliases (e.g. `nscad/src/geometry/Geometry.cpp:24`).
- The module uses the `policy::TESSELLATION_CHORD_ERROR` constant at 2 points (e.g. `nscad/include/nscad/geometry.hpp:545`).
- The module uses the `policy::TEXT_WIDTH_FACTOR` constant at 2 points (e.g. `nscad/src/geometry/Entity.cpp:113`).
- Deterministic `math::acos` is called at 1 points (e.g. `nscad/src/geometry/Geometry.cpp:526`).
- Deterministic `math::atan` is called at 1 points (e.g. `nscad/src/geometry/Geometry.cpp:357`).
- Deterministic `math::atan2` is called at 8 points (e.g. `nscad/src/geometry/Entity.cpp:188`).
- Deterministic `math::sin` is called at 3 points (e.g. `nscad/src/geometry/Geometry.cpp:43`).
- Deterministic `math::sincos` is called at 3 points (e.g. `nscad/src/geometry/Entity.cpp:94`).

## Direct AST Test Coverage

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
- *(+91 more tests; full list in [test-coverage-map.md](../index/test-coverage-map.md))*

## Related Entities and Concepts

- **Concepts**: [architecture-overview](../concepts/architecture-overview.md), [tolerance-policy](../concepts/tolerance-policy.md), [deterministic-math](../concepts/deterministic-math.md)
- **Entities**: [Bounds2D](../entities/bounds2d.md), [BulgeArc](../entities/bulge-arc.md), [BulgeKind](../entities/bulge-kind.md), [CadBlock](../entities/cad-block.md), [CadEntity](../entities/cad-entity.md), [DimStyle](../entities/dim-style.md), [DimensionGeometry](../entities/dimension-geometry.md), [DimensionType](../entities/dimension-type.md), [EntityType](../entities/entity-type.md), [HatchKernel](../entities/hatch-kernel.md), [KernelError](../entities/kernel-error.md), [OrdinateAxis](../entities/ordinate-axis.md), [Point2D](../entities/point2d.md), [Polygon2D](../entities/polygon2d.md), [Region](../entities/region.md), [ResolveBudget](../entities/resolve-budget.md), [TextHAlign](../entities/text-halign.md), [TextVAlign](../entities/text-valign.md), [Transform2D](../entities/transform2d.md)

<!-- AUTO-GENERATED:END -->

## Synthesis

Phase 4 `transform2d` implementation was applied to the local twin `nscad/` at commit `3a57002` ([plan-transform2d.md](../../actions/plan-transform2d.md), [backlog.md](../../actions/backlog.md): `ACT-GEOMETRY-001` .. `ACT-GEOMETRY-011`).

- `policy::DET_EPS` is a dimensionless factor; `Transform2D::is_invertible` measures singularity with `abs(det) > DET_EPS * scale * scale`, not with an absolute determinant floor (`nscad/include/nscad/policy.hpp:36-40`, `nscad/include/nscad/transform2d.hpp:111-132`).
- When the determinant overflows or `is_invertible` fails, `inverse` returns the identity matrix with `ok=false`; `std::isfinite(det)` is checked before the cofactor division (`nscad/src/geometry/Transform2D.cpp:129-136`).
- `mirror(p1,p2)` rejects a zero-length axis with a quiet-NaN matrix; the `NORMALIZATION_EPS` branch was removed (`nscad/src/geometry/Transform2D.cpp:72-81`, `nscad/include/nscad/transform2d.hpp:67-70`).
- `Transform2D::nearly_equals` does not treat non-finite inputs as equal; `transform_bounds` does not produce a finite box with a non-finite corner (`nscad/src/geometry/Transform2D.cpp:176-191`, `nscad/src/geometry/Transform2D.cpp:209-221`).
- `transform_selection` enters only through `Transform2D::validate()` (there is no separate determinant gate) (`nscad/src/selection/Selection.cpp:619-627`).
- Regressions: `Transform2D_NearlyEqualsRejectsNonFinite` (`nscad/tests/geometry/transform2d_basics.cpp:345`), `Transform2D_UniformScaleInverseCloses` (`nscad/tests/geometry/transform2d_basics.cpp:360`), `Transform2D_OverflowDeterminantIsSingular` (`nscad/tests/geometry/transform2d_basics.cpp:385`), `Transform2D_NonFiniteCornerIsEmpty` (`nscad/tests/geometry/transform2d_basics.cpp:402`).

Phase 4 `geometry-primitives` landed on the local twin at `0730f1e` ([plan-geometry-primitives.md](../../actions/plan-geometry-primitives.md), [backlog.md](../../actions/backlog.md): `ACT-GEOMETRY-012` .. `ACT-GEOMETRY-018`).

- `Point2D::operator/` and `operator/=` share `is_zero_divisor`; `+0`/`-0` divisors return `{+0,+0}`, while `NaN` and `+/-Inf` divisors use IEEE division (`nscad/include/nscad/geometry.hpp:301-314`, `nscad/include/nscad/geometry.hpp:347-349`).
- `Point2D::nearly_equals` rejects a non-finite tolerance or coordinate before comparing (`nscad/src/geometry/Point.cpp:12-20`).
- `Point2D::normalized()` returns `{NaN,NaN}` for a non-finite `length()`; short vectors still map to `{+0,+0}` via `policy::is_zero` (`nscad/src/geometry/Point.cpp:23-32`).
- `Bounds2D::expand(Bounds)`, `intersects`, and `contains` fail closed when any corner is non-finite (`nscad/src/geometry/Bounds.cpp:48-51`, `nscad/src/geometry/Bounds.cpp:63-88`).
- Regression cases: `Point_DivideZeroSentinelAndIeeeSiblings`, `Point_NearlyEqualsRejectsNonFinite`, `Point_NormalizedNonFiniteLengthIsNaN` (`nscad/tests/geometry/geometry_primitives.cpp:704`, `:783`, `:807`); `Bounds_ExpandNaNBoxIntersectsNothing` (`nscad/tests/input_gate/bounds_non_finite.cpp:71`).

## Approved Audits

- `0730f1e` (Phase 1 + Phase 2): [internal.md](../../audits/ga-distance-intersect/0730f1e/internal.md) | [research.md](../../audits/ga-distance-intersect/0730f1e/research.md) | [reproduce.md](../../audits/ga-distance-intersect/0730f1e/reproduce.md) | [verify.md](../../audits/ga-distance-intersect/0730f1e/verify.md) | [verdict.md](../../audits/ga-distance-intersect/0730f1e/verdict.md)
- `3a57002` (Phase 1 + Phase 2): [internal.md](../../audits/geometry-primitives/3a57002/internal.md) | [research.md](../../audits/geometry-primitives/3a57002/research.md) | [reproduce.md](../../audits/geometry-primitives/3a57002/reproduce.md) | [verify.md](../../audits/geometry-primitives/3a57002/verify.md) | [verdict.md](../../audits/geometry-primitives/3a57002/verdict.md)
- `e84897a` (Phase 1 + Phase 2): [internal.md](../../audits/transform2d/e84897a/internal.md) | [research.md](../../audits/transform2d/e84897a/research.md) | [reproduce.md](../../audits/transform2d/e84897a/reproduce.md) | [verify.md](../../audits/transform2d/e84897a/verify.md) | [verdict.md](../../audits/transform2d/e84897a/verdict.md)
