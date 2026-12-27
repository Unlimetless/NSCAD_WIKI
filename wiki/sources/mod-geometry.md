---
type: source
title: "Module: geometry (Geometry Primitives & Transform2D)"
description: "`Point2D`, `Bounds2D`, analytic geometry helpers, `KernelError` and `Transform2D`. (7 files, 2527 LOC)."
resource: "nscad/include/nscad/geometry.hpp"
tags: [module, geometry, nscad]
authored_by: "build_index.py"
created: "2026-12-27"
updated: "2026-12-27"
source_commit: "ccc7519"
human_approved: false
---

<!-- AUTO-GENERATED:START -->
# Module Source Card: `geometry` - Geometry Primitives & Transform2D

Parent: [Main Index](../../index.md) | Inventory: [codebase-inventory.md](../index/codebase-inventory.md) | Call Graph: [call-graph.md](../index/call-graph.md)

## Summary

`Point2D`, `Bounds2D`, analytic geometry helpers, `KernelError` and `Transform2D`.

## File & Symbol Inventory

- **Total Files**: 7 (`include/`: 2, `src/`: 5), total **2527** LOC (`nscad/include/nscad/geometry.hpp:1`).
- **Depends On Modules**: [database](mod-database.md), [dimension](mod-dimension.md), [internal](mod-internal.md), [math](mod-math.md), [policy](mod-policy.md), [polygon](mod-polygon.md), [text](mod-text.md)
- **Used By Modules**: [block](mod-block.md), [boolean](mod-boolean.md), [constraint](mod-constraint.md), [database](mod-database.md), [dimension](mod-dimension.md), [edit](mod-edit.md), [hatch](mod-hatch.md), [internal](mod-internal.md), [polygon](mod-polygon.md), [selection](mod-selection.md), [snap](mod-snap.md), [text](mod-text.md)

| Layer | File | Lines | SHA-256 |
|---|---|---|---|
| `include` | `nscad/include/nscad/geometry.hpp` | 710 | `79bc158cdd135fc6bb8430cfd11a3fdd05651efdb7f4abf33b5580c6c8b826a6` |
| `include` | `nscad/include/nscad/transform2d.hpp` | 189 | `5c5371aea2f1e279625942e0ff8debbac3f9691669830aed5ac6840c3e890eb3` |
| `src` | `nscad/src/geometry/Bounds.cpp` | 92 | `7e76c8d2b749e816222648e6e3d46b1a4512b332ca4ddb420574a400d7631fc5` |
| `src` | `nscad/src/geometry/Entity.cpp` | 310 | `7c12509a737d774e168ae4a2540bd1f08156c2fa7be8e99db6176e00cc500295` |
| `src` | `nscad/src/geometry/Geometry.cpp` | 953 | `c7b53ff11f0e144d40823c08c7f44509705dfd84712d137f08baa308641f5670` |
| `src` | `nscad/src/geometry/Point.cpp` | 45 | `fc23a2bd8c667eb4f5cef745476790f8bbd91b2613c16870d3a72d9813ebc83b` |
| `src` | `nscad/src/geometry/Transform2D.cpp` | 228 | `7be1b6718c42bbae859871a2ca5f823753d978daf9c72048e9218939f97858aa` |

## Main Claims

- `struct` `nscad::kernel::(anon)::ChordFrame` type is defined in this module (`nscad/src/geometry/Geometry.cpp:72`).
- `struct` `nscad::kernel::Bounds2D` type is defined in this module (`nscad/include/nscad/geometry.hpp:374`).
- `struct` `nscad::kernel::BulgeArc` type is defined in this module (`nscad/include/nscad/geometry.hpp:408`).
- `enum` `nscad::kernel::BulgeKind` type is defined in this module (`nscad/include/nscad/geometry.hpp:423`).
- `struct` `nscad::kernel::Geometry::ClipLineResult` type is defined in this module (`nscad/include/nscad/geometry.hpp:505`).
- `class` `nscad::kernel::Geometry` type is defined in this module (`nscad/include/nscad/geometry.hpp:427`).
- `enum` `nscad::kernel::KernelError` type is defined in this module (`nscad/include/nscad/geometry.hpp:58`).
- `struct` `nscad::kernel::Point2D` type is defined in this module (`nscad/include/nscad/geometry.hpp:293`).
- `class` `nscad::kernel::Polygon2D` type is defined in this module (`nscad/include/nscad/geometry.hpp:659`).
- `struct` `nscad::kernel::ResolveBudget` type is defined in this module (`nscad/include/nscad/geometry.hpp:44`).
- `enum` `nscad::kernel::TextHAlign` type is defined in this module (`nscad/include/nscad/geometry.hpp:278`).
- `enum` `nscad::kernel::TextVAlign` type is defined in this module (`nscad/include/nscad/geometry.hpp:284`).
- `class` `nscad::kernel::Transform2D` type is defined in this module (`nscad/include/nscad/transform2d.hpp:27`).
- `struct` `nscad::kernel::Vertex2D` type is defined in this module (`nscad/include/nscad/geometry.hpp:361`).
- `nscad::kernel::Transform2D::translation` API entry (`nscad/include/nscad/transform2d.hpp:48`) 2 direct callers / 3 transitive (including direct) and 7 direct tests.
- `nscad::kernel::Transform2D::scaling` API entry (`nscad/include/nscad/transform2d.hpp:59`) 0 direct callers / 0 transitive (including direct) and 4 direct tests.
- `nscad::kernel::Transform2D::identity` API entry (`nscad/include/nscad/transform2d.hpp:43`) 3 direct callers / 4 transitive (including direct) and 2 direct tests.
- `nscad::kernel::Transform2D::Transform2D` API entry (`nscad/include/nscad/transform2d.hpp:37`) 0 direct callers / 0 transitive (including direct) and 0 direct tests.
- `nscad::kernel::Transform2D::Transform2D` API entry (`nscad/include/nscad/transform2d.hpp:30`) 0 direct callers / 0 transitive (including direct) and 0 direct tests.
- `nscad::kernel::Transform2D::operator*=` API entry (`nscad/include/nscad/transform2d.hpp:148`) 0 direct callers / 0 transitive (including direct) and 0 direct tests.
- `nscad::kernel::ResolveBudget::try_consume` API entry (`nscad/include/nscad/geometry.hpp:49`) 2 direct callers / 18 transitive (including direct) and 0 direct tests.
- `nscad::kernel::Point2D::is_zero_divisor` API entry (`nscad/include/nscad/geometry.hpp:355`) 2 direct callers / 103 transitive (including direct) and 0 direct tests.
- `nscad::kernel::Point2D::operator/=` API entry (`nscad/include/nscad/geometry.hpp:309`) 0 direct callers / 0 transitive (including direct) and 1 direct tests.
- `nscad::kernel::Point2D::operator-=` API entry (`nscad/include/nscad/geometry.hpp:307`) 0 direct callers / 0 transitive (including direct) and 0 direct tests.
- `nscad::kernel::Point2D::operator*=` API entry (`nscad/include/nscad/geometry.hpp:308`) 0 direct callers / 0 transitive (including direct) and 0 direct tests.
- `nscad::kernel::Point2D::operator+=` API entry (`nscad/include/nscad/geometry.hpp:306`) 3 direct callers / 5 transitive (including direct) and 0 direct tests.
- `nscad::kernel::Bounds2D::reset` API entry (`nscad/include/nscad/geometry.hpp:393`) 3 direct callers / 17 transitive (including direct) and 0 direct tests.
- `nscad::kernel::Bounds2D::Bounds2D` API entry (`nscad/include/nscad/geometry.hpp:379`) 0 direct callers / 0 transitive (including direct) and 0 direct tests.
- `nscad::kernel::Geometry::deg_to_rad` API entry (`nscad/include/nscad/geometry.hpp:524`) 0 direct callers / 0 transitive (including direct) and 8 direct tests.
- `nscad::kernel::Geometry::rad_to_deg` API entry (`nscad/include/nscad/geometry.hpp:525`) 0 direct callers / 0 transitive (including direct) and 1 direct tests.
- `nscad::kernel::Polygon2D::add_vertex` API entry (`nscad/include/nscad/geometry.hpp:673`) 1 direct callers / 8 transitive (including direct) and 1 direct tests.
- `nscad::kernel::Polygon2D::Polygon2D` API entry (`nscad/include/nscad/geometry.hpp:665`) 0 direct callers / 0 transitive (including direct) and 0 direct tests.
- `nscad::kernel::Polygon2D::Polygon2D` API entry (`nscad/include/nscad/geometry.hpp:664`) 0 direct callers / 0 transitive (including direct) and 0 direct tests.
- `nscad::kernel::Polygon2D::Polygon2D` API entry (`nscad/include/nscad/geometry.hpp:663`) 0 direct callers / 0 transitive (including direct) and 0 direct tests.
- The module uses the `policy::ANGLE_EPS` constant directly at 3 points (e.g. `nscad/src/geometry/Entity.cpp:63`) and defines 1 aliases (e.g. `nscad/include/nscad/geometry.hpp:30`).
- The module uses the `policy::DET_EPS` constant at 1 points (e.g. `nscad/include/nscad/transform2d.hpp:114`).
- The module uses the `policy::GEOMETRIC_EPS` constant directly at 6 points (e.g. `nscad/src/geometry/Entity.cpp:260`) and defines 1 aliases (e.g. `nscad/include/nscad/geometry.hpp:31`).
- For the `policy::MAX_COORDINATE` constant, the module defines 1 aliases (e.g. `nscad/include/nscad/geometry.hpp:32`).
- The module uses the `policy::MIN_LEN_SQ` constant at 1 points (e.g. `nscad/src/geometry/Geometry.cpp:829`).
- The module uses the `policy::PARALLEL_REL_TOL` constant directly at 3 points (e.g. `nscad/src/geometry/Geometry.cpp:149`) and defines 1 aliases (e.g. `nscad/src/geometry/Geometry.cpp:62`).
- The module uses the `policy::TESSELLATION_CHORD_ERROR` constant at 2 points (e.g. `nscad/include/nscad/geometry.hpp:624`).
- The module uses the `policy::TEXT_WIDTH_FACTOR` constant at 2 points (e.g. `nscad/src/geometry/Entity.cpp:113`).
- Deterministic `math::acos` is called at 1 points (e.g. `nscad/src/geometry/Geometry.cpp:774`).
- Deterministic `math::atan` is called at 1 points (e.g. `nscad/src/geometry/Geometry.cpp:522`).
- Deterministic `math::atan2` is called at 8 points (e.g. `nscad/src/geometry/Entity.cpp:188`).
- Deterministic `math::sin` is called at 3 points (e.g. `nscad/src/geometry/Geometry.cpp:81`).
- Deterministic `math::sincos` is called at 3 points (e.g. `nscad/src/geometry/Entity.cpp:94`).
- Exact/angle helper `two_sum` is called at 8 points (e.g. `nscad/src/geometry/Geometry.cpp:28`).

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

<!-- LIVE-REFS-COMMIT: ccc7519 -->
## Synthesis

Phase 4 `transform2d` implementation was applied to the local twin `nscad/` at commit `3a57002` ([plan-transform2d.md](../../actions/plan-transform2d.md), [backlog.md](../../actions/backlog.md): `ACT-GEOMETRY-001` .. `ACT-GEOMETRY-011`).

- `policy::DET_EPS` is a dimensionless factor; `Transform2D::is_invertible` measures singularity with `abs(det) > DET_EPS * scale * scale`, not with an absolute determinant floor (`nscad/include/nscad/policy.hpp:36-40`, `nscad/include/nscad/transform2d.hpp:111-132`).
- When the determinant overflows or `is_invertible` fails, `inverse` returns the identity matrix with `ok=false`; `std::isfinite(det)` is checked before the cofactor division (`nscad/src/geometry/Transform2D.cpp:129-136`).
- `mirror(p1,p2)` rejects a zero-length axis with a quiet-NaN matrix; the `NORMALIZATION_EPS` branch was removed (`nscad/src/geometry/Transform2D.cpp:72-81`, `nscad/include/nscad/transform2d.hpp:67-70`).
- `Transform2D::nearly_equals` does not treat non-finite inputs as equal; `transform_bounds` does not produce a finite box with a non-finite corner (`nscad/src/geometry/Transform2D.cpp:176-191`, `nscad/src/geometry/Transform2D.cpp:209-221`).
- `transform_selection` enters only through `Transform2D::validate()` (there is no separate determinant gate) (`nscad/src/selection/Selection.cpp:619-627`).
- Regressions: `Transform2D_NearlyEqualsRejectsNonFinite` (`nscad/tests/geometry/transform2d_basics.cpp:345`), `Transform2D_UniformScaleInverseCloses` (`nscad/tests/geometry/transform2d_basics.cpp:360`), `Transform2D_OverflowDeterminantIsSingular` (`nscad/tests/geometry/transform2d_basics.cpp:385`), `Transform2D_NonFiniteCornerIsEmpty` (`nscad/tests/geometry/transform2d_basics.cpp:402`).

Phase 4 `geometry-primitives` landed on the local twin at `0730f1e` ([plan-geometry-primitives.md](../../actions/plan-geometry-primitives.md), [backlog.md](../../actions/backlog.md): `ACT-GEOMETRY-012` .. `ACT-GEOMETRY-018`).

- `Point2D::operator/` and `operator/=` share `is_zero_divisor`; `+0`/`-0` divisors return `{+0,+0}`, while `NaN` and `+/-Inf` divisors use IEEE division (`nscad/include/nscad/geometry.hpp:301-314`, `nscad/include/nscad/geometry.hpp:355-357`).
- `Point2D::nearly_equals` rejects a non-finite tolerance or coordinate before comparing (`nscad/src/geometry/Point.cpp:12-20`).
- `Point2D::normalized()` returns `{NaN,NaN}` for a non-finite `length()`; short vectors still map to `{+0,+0}` via `policy::is_zero` (`nscad/src/geometry/Point.cpp:23-32`).
- `Bounds2D::expand(Bounds)`, `intersects`, and `contains` fail closed when any corner is non-finite (`nscad/src/geometry/Bounds.cpp:48-51`, `nscad/src/geometry/Bounds.cpp:63-88`).
- Regression cases: `Point_DivideZeroSentinelAndIeeeSiblings`, `Point_NearlyEqualsRejectsNonFinite`, `Point_NormalizedNonFiniteLengthIsNaN` (`nscad/tests/geometry/geometry_primitives.cpp:704`, `:783`, `:807`); `Bounds_ExpandNaNBoxIntersectsNothing` (`nscad/tests/input_gate/bounds_non_finite.cpp:71`).

Phase 4 `ga-distance-intersect` batch 1 landed on the local twin at `335f131` ([plan-ga-distance-intersect-1.md](../../actions/plan-ga-distance-intersect-1.md), [backlog.md](../../actions/backlog.md): `ACT-GEOMETRY-019` .. `ACT-GEOMETRY-023`, `ACT-GEOMETRY-031`).

- `Geometry::distance`, `closest_point_on_segment`, and `distance_to_segment` document the `[-MAX_COORDINATE, MAX_COORDINATE]` unscaled envelope in `geometry.hpp`; unscaled arithmetic is kept inside that contract (`nscad/include/nscad/geometry.hpp:429-457`).
- `finite_pt` gates `closest_point_on_segment` and `distance_to_segment`; any non-finite coordinate returns `{NaN, NaN}` or quiet NaN instead of clamping or composing a finite distance (`nscad/src/geometry/Geometry.cpp:101-103`, `nscad/src/geometry/Geometry.cpp:126-128`, `nscad/include/nscad/geometry.hpp:437-450`).
- Regression cases: `ClosestPoint_NonFiniteReturnsNaN`, `DistanceToSegment_NonFiniteReturnsNaN` (`nscad/tests/input_gate/geometry_non_finite.cpp:200`, `:258`).

Phase 4 `ga-distance-intersect` batch 2 landed on the local twin at `0a2ff18` ([plan-ga-distance-intersect-2.md](../../actions/plan-ga-distance-intersect-2.md), [backlog.md](../../actions/backlog.md): `ACT-GEOMETRY-024` .. `ACT-GEOMETRY-030`; closes the unit).

- `intersect_lines` and `intersect_segments` compute the hit in a local `Point2D`, reject non-finite `det`, lengths, parameters, and hits with `std::isfinite`, use `!(std::abs(det) > PARALLEL_REL_TOL * len1 * len2)` for the parallel test, and write `out_intersection` only on success (`nscad/src/geometry/Geometry.cpp:133-214`, `nscad/include/nscad/geometry.hpp:461-492`).
- `intersect_segments` accepts crossings within `GEOMETRIC_EPS` of an endpoint via `detail::param_on_segment(t, len1) && detail::param_on_segment(u, len2)`, not a dimensionless band on `t` and `u` (`nscad/src/geometry/Geometry.cpp:203`, `nscad/src/internal/tolerance.hpp:33-34`).
- `intersect_segments` rejects zero-length segments; `segments_overlap` rejects `policy::is_zero` lengths and uses length-scaled interval slack `GEOMETRIC_TOLERANCE / len` on both axes (`nscad/src/geometry/Geometry.cpp:148-150`, `nscad/src/geometry/Geometry.cpp:186-188`, `nscad/src/geometry/Geometry.cpp:228-273`).
- `segments_overlap` gates all four endpoints with `finite_pt`, checks perpendicular distance of both segments against both supporting lines, and returns false when any intermediate length, distance, or parameter is non-finite (`nscad/src/geometry/Geometry.cpp:216-273`, `nscad/include/nscad/geometry.hpp:493-503`).
- Regression cases: `IntersectLines_PreserveOutputOnFailure`, `SegmentsOverlap_NonFiniteReturnsFalse`, `SegmentsOverlap_DmaxIntermediateRejected` (`nscad/tests/input_gate/geometry_non_finite.cpp:14`, `:38`, `:68`); `IntersectSegments_LengthScaledWindow`, `SegmentsOverlap_SwapSymmetric` (`nscad/tests/geometry/geometry_primitives.cpp:188`, `:217`); `Boolean_NearCollinear_PerpDistanceMatchesSegmentsOverlap` (`nscad/tests/boolean/near_collinear_contract.cpp:534`).

Phase 4 `ga-angle-clip-offset` batch 1 landed on the local twin at `be05970` ([plan-ga-angle-clip-offset-1.md](../../actions/plan-ga-angle-clip-offset-1.md), [backlog.md](../../actions/backlog.md): `ACT-GEOMETRY-044` .. `ACT-GEOMETRY-047`, `ACT-GEOMETRY-051`).

- `normalize_angle` maps into `[0, TWO_PI)` with `reduce_pio2` / `reduce_pio2_large` and folds only `out >= TWO_PI` to `0.0`; non-finite input returns quiet NaN (`nscad/src/geometry/Geometry.cpp:305-370`, `nscad/include/nscad/geometry.hpp:521-523`).
- `clip_line_to_box` rejects non-finite endpoints, any non-finite box corner, and non-finite clipped enter/exit before returning success (`nscad/src/geometry/Geometry.cpp:373-424`, `nscad/include/nscad/geometry.hpp:510-511`).
- `extend_segment` returns quiet NaN endpoints when `length()` is non-finite; at or below `GEOMETRIC_EPS` it returns `{p1, p2}` (`nscad/src/geometry/Geometry.cpp:427-439`, `nscad/include/nscad/geometry.hpp:512-516`).
- Regression cases: `NormalizeAngle_MinusTwoPi`, `NormalizeAngle_Large1e7` (`nscad/tests/geometry/normalize_angle_range.cpp:28`, `:75`); `ClipLine_NaNBoxRejected`, `ClipLine_DblMaxSpanRejected`, `ExtendSegment_OverflowNaN` (`nscad/tests/input_gate/geometry_non_finite.cpp:289`, `:299`, `:308`).

Phase 4 `ga-angle-clip-offset` batch 2 landed on the local twin at `5fbfe27` ([plan-ga-angle-clip-offset-2.md](../../actions/plan-ga-angle-clip-offset-2.md), [backlog.md](../../actions/backlog.md): `ACT-GEOMETRY-048` .. `ACT-GEOMETRY-050`, `ACT-GEOMETRY-053`; closes the unit).

- `angle` returns quiet NaN when either endpoint has a non-finite coordinate; coincident finite points still return `0` (`nscad/src/geometry/Geometry.cpp:298-302`, `nscad/include/nscad/geometry.hpp:518-520`).
- `signed_area` scans every vertex for finiteness first; any NaN or Inf vertex returns quiet NaN, while a finite span shorter than three vertices returns `0` (`nscad/src/geometry/Geometry.cpp:276-295`, `nscad/include/nscad/geometry.hpp:527-530`).
- `offset_polygon_variable` rejects any non-finite value anywhere in `edge_insets`, not only the first `n` entries (`nscad/src/geometry/Geometry.cpp:442-467`, `nscad/include/nscad/geometry.hpp:532-537`).
- Regression cases: `Angle_NonFiniteReturnsNaN`, `SignedArea_NonFiniteReturnsNaN`, `OffsetPolygonVariable_ExcessNaNRejected`, `OffsetPolygonVariable_ExcessInfRejected` (`nscad/tests/input_gate/geometry_non_finite.cpp:316`, `:338`, `:361`, `:372`).

Phase 4 `ga-bulge-arc` batch 1 landed on the local twin at `e633e43` ([plan-ga-bulge-arc-1.md](../../actions/plan-ga-bulge-arc-1.md), [backlog.md](../../actions/backlog.md): `ACT-GEOMETRY-060`, `ACT-GEOMETRY-061`, `ACT-GEOMETRY-073`, `ACT-GEOMETRY-074`).

- `bulge_kind` classifies from sagitta `0.5 * |bulge| * chord` against `GEOMETRIC_EPS`; non-finite endpoints or bulge return `Degenerate` (`nscad/src/geometry/Geometry.cpp:473-488`, `nscad/include/nscad/geometry.hpp:416-422`, `nscad/include/nscad/geometry.hpp:570-573`).
- `is_arc_bulge` is `bulge_kind == BulgeKind::Arc` only (`nscad/src/geometry/Geometry.cpp:491-492`, `nscad/include/nscad/geometry.hpp:575-576`).
- `bulge_midpoint` and `bulge_segment_length` reject NaN, Inf, overflowing chord, and Arc overflow with quiet NaN; finite Straight and finite short-chord Degenerate keep the chord midpoint and length unless `(p1 + p2) * 0.5` overflows (`nscad/src/geometry/Geometry.cpp:548-589`, `nscad/include/nscad/geometry.hpp:582-592`).
- Regression cases: `BulgeMidpointLength_InvalidInputsReturnNaN` (`nscad/tests/geometry/bulge_arc_math.cpp:508`), `Bulge_IsArcBulgeMatchesKind` (`nscad/tests/geometry/bulge.cpp:323`).

Phase 4 `ga-bulge-arc` batch 2 landed on the local twin at `6cc6630` ([plan-ga-bulge-arc-2.md](../../actions/plan-ga-bulge-arc-2.md), [backlog.md](../../actions/backlog.md): `ACT-GEOMETRY-062` .. `ACT-GEOMETRY-067`, `ACT-GEOMETRY-075`; closes the unit).

- `bulge_segment_area` matches the same invalid-input rule as length: quiet NaN on NaN, Inf, or overflow; area `0` only on finite Straight or finite short-chord Degenerate segments (`nscad/src/geometry/Geometry.cpp:592-625`, `nscad/include/nscad/geometry.hpp:594-599`).
- `bulge_ring_signed_area` scans every vertex and every bulge in the full span before `n < 2`; any non-finite coordinate or bulge, any non-finite shoelace or segment contribution, or overflow in accumulation returns quiet NaN (`nscad/src/geometry/Geometry.cpp:628-659`, `nscad/include/nscad/geometry.hpp:601-608`).
- Regression cases: `BulgeSegmentArea_InvalidInputsReturnNaN` (`nscad/tests/geometry/bulge_arc_math.cpp:578`), `BulgeRingSignedArea_InvalidInputsReturnNaN` (`nscad/tests/geometry/bulge_arc_math.cpp:618`).

## Approved Audits

- `6cc6630` (Phase 1 + Phase 2): [internal.md](../../audits/ga-tessellate-curves/6cc6630/internal.md) | [research.md](../../audits/ga-tessellate-curves/6cc6630/research.md) | [reproduce.md](../../audits/ga-tessellate-curves/6cc6630/reproduce.md) | [verify.md](../../audits/ga-tessellate-curves/6cc6630/verify.md) | [verdict.md](../../audits/ga-tessellate-curves/6cc6630/verdict.md)
- `5fbfe27` (Phase 1 + Phase 2): [internal.md](../../audits/ga-bulge-arc/5fbfe27/internal.md) | [research.md](../../audits/ga-bulge-arc/5fbfe27/research.md) | [reproduce.md](../../audits/ga-bulge-arc/5fbfe27/reproduce.md) | [verify.md](../../audits/ga-bulge-arc/5fbfe27/verify.md) | [verdict.md](../../audits/ga-bulge-arc/5fbfe27/verdict.md)
- `8fc33c5` (Phase 1 + Phase 2): [internal.md](../../audits/ga-angle-clip-offset/8fc33c5/internal.md) | [research.md](../../audits/ga-angle-clip-offset/8fc33c5/research.md) | [reproduce.md](../../audits/ga-angle-clip-offset/8fc33c5/reproduce.md) | [verify.md](../../audits/ga-angle-clip-offset/8fc33c5/verify.md) | [verdict.md](../../audits/ga-angle-clip-offset/8fc33c5/verdict.md)
- `0730f1e` (Phase 1 + Phase 2): [internal.md](../../audits/ga-distance-intersect/0730f1e/internal.md) | [research.md](../../audits/ga-distance-intersect/0730f1e/research.md) | [reproduce.md](../../audits/ga-distance-intersect/0730f1e/reproduce.md) | [verify.md](../../audits/ga-distance-intersect/0730f1e/verify.md) | [verdict.md](../../audits/ga-distance-intersect/0730f1e/verdict.md)
- `3a57002` (Phase 1 + Phase 2): [internal.md](../../audits/geometry-primitives/3a57002/internal.md) | [research.md](../../audits/geometry-primitives/3a57002/research.md) | [reproduce.md](../../audits/geometry-primitives/3a57002/reproduce.md) | [verify.md](../../audits/geometry-primitives/3a57002/verify.md) | [verdict.md](../../audits/geometry-primitives/3a57002/verdict.md)
- `e84897a` (Phase 1 + Phase 2): [internal.md](../../audits/transform2d/e84897a/internal.md) | [research.md](../../audits/transform2d/e84897a/research.md) | [reproduce.md](../../audits/transform2d/e84897a/reproduce.md) | [verify.md](../../audits/transform2d/e84897a/verify.md) | [verdict.md](../../audits/transform2d/e84897a/verdict.md)
