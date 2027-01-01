---
type: source
title: "Module: geometry (Geometry Primitives & Transform2D)"
description: "`Point2D`, `Bounds2D`, analytic geometry helpers, `KernelError` and `Transform2D`. (7 files, 2532 LOC)."
resource: "nscad/include/nscad/geometry.hpp"
tags: [module, geometry, nscad]
authored_by: "build_index.py"
created: "2026-12-30"
updated: "2026-12-30"
source_commit: "002b303"
human_approved: false
---

<!-- AUTO-GENERATED:START -->
# Module Source Card: `geometry` - Geometry Primitives & Transform2D

Parent: [Main Index](../../index.md) | Inventory: [codebase-inventory.md](../index/codebase-inventory.md) | Call Graph: [call-graph.md](../index/call-graph.md)

## Summary

`Point2D`, `Bounds2D`, analytic geometry helpers, `KernelError` and `Transform2D`.

## File & Symbol Inventory

- **Total Files**: 7 (`include/`: 2, `src/`: 5), total **2532** LOC (`nscad/include/nscad/geometry.hpp:1`).
- **Depends On Modules**: [database](mod-database.md), [dimension](mod-dimension.md), [internal](mod-internal.md), [math](mod-math.md), [policy](mod-policy.md), [polygon](mod-polygon.md), [text](mod-text.md)
- **Used By Modules**: [block](mod-block.md), [boolean](mod-boolean.md), [constraint](mod-constraint.md), [database](mod-database.md), [dimension](mod-dimension.md), [edit](mod-edit.md), [hatch](mod-hatch.md), [internal](mod-internal.md), [polygon](mod-polygon.md), [selection](mod-selection.md), [snap](mod-snap.md), [text](mod-text.md)

| Layer | File | Lines | SHA-256 |
|---|---|---|---|
| `include` | `nscad/include/nscad/geometry.hpp` | 709 | `cfbc3389db14ea1b40d1c78b386e6c4605b920197628016206dd73da713e0a96` |
| `include` | `nscad/include/nscad/transform2d.hpp` | 198 | `5c7bf4afda1689cbb4aa987895e4b30534909b14bc67b71f9789c6708b31f98d` |
| `src` | `nscad/src/geometry/Bounds.cpp` | 93 | `1b8213813bed409ee6ae9cd580cddfe3152cd34dfa95fdfff796fcd5ada2d5ba` |
| `src` | `nscad/src/geometry/Entity.cpp` | 310 | `0de8366c8abf6012f4886799f96ae19936f22aaac4d5688c111c7db72b29c7c5` |
| `src` | `nscad/src/geometry/Geometry.cpp` | 951 | `3e42a21b7cdd52b008fc2c00bf4777ddfc85ad43a811ec182604beb0b8a5554d` |
| `src` | `nscad/src/geometry/Point.cpp` | 45 | `4582d6ea6f2071f3d8d06d90c100d10722f0942a63fd8e6e52687d31543f8a33` |
| `src` | `nscad/src/geometry/Transform2D.cpp` | 226 | `fc1b48b8671367d3172df8c0e3b3271409431e633d8d304e48ad77bf2153c474` |

## Main Claims

- `struct` `nscad::kernel::(anon)::ChordFrame` type is defined in this module (`nscad/src/geometry/Geometry.cpp:69`).
- `struct` `nscad::kernel::Bounds2D` type is defined in this module (`nscad/include/nscad/geometry.hpp:367`).
- `struct` `nscad::kernel::BulgeArc` type is defined in this module (`nscad/include/nscad/geometry.hpp:401`).
- `enum` `nscad::kernel::BulgeKind` type is defined in this module (`nscad/include/nscad/geometry.hpp:416`).
- `struct` `nscad::kernel::Geometry::ClipLineResult` type is defined in this module (`nscad/include/nscad/geometry.hpp:500`).
- `class` `nscad::kernel::Geometry` type is defined in this module (`nscad/include/nscad/geometry.hpp:420`).
- `enum` `nscad::kernel::KernelError` type is defined in this module (`nscad/include/nscad/geometry.hpp:47`).
- `struct` `nscad::kernel::Point2D` type is defined in this module (`nscad/include/nscad/geometry.hpp:282`).
- `class` `nscad::kernel::Polygon2D` type is defined in this module (`nscad/include/nscad/geometry.hpp:658`).
- `struct` `nscad::kernel::ResolveBudget` type is defined in this module (`nscad/include/nscad/geometry.hpp:33`).
- `enum` `nscad::kernel::TextHAlign` type is defined in this module (`nscad/include/nscad/geometry.hpp:267`).
- `enum` `nscad::kernel::TextVAlign` type is defined in this module (`nscad/include/nscad/geometry.hpp:273`).
- `class` `nscad::kernel::Transform2D` type is defined in this module (`nscad/include/nscad/transform2d.hpp:27`).
- `struct` `nscad::kernel::Vertex2D` type is defined in this module (`nscad/include/nscad/geometry.hpp:354`).
- `nscad::kernel::Transform2D::translation` API entry (`nscad/include/nscad/transform2d.hpp:48`) 2 direct callers / 3 transitive (including direct) and 7 direct tests.
- `nscad::kernel::Transform2D::scaling` API entry (`nscad/include/nscad/transform2d.hpp:59`) 0 direct callers / 0 transitive (including direct) and 4 direct tests.
- `nscad::kernel::Transform2D::identity` API entry (`nscad/include/nscad/transform2d.hpp:43`) 4 direct callers / 5 transitive (including direct) and 2 direct tests.
- `nscad::kernel::Transform2D::Transform2D` API entry (`nscad/include/nscad/transform2d.hpp:37`) 0 direct callers / 0 transitive (including direct) and 0 direct tests.
- `nscad::kernel::Transform2D::Transform2D` API entry (`nscad/include/nscad/transform2d.hpp:30`) 0 direct callers / 0 transitive (including direct) and 0 direct tests.
- `nscad::kernel::Transform2D::operator*=` API entry (`nscad/include/nscad/transform2d.hpp:157`) 0 direct callers / 0 transitive (including direct) and 0 direct tests.
- `nscad::kernel::ResolveBudget::try_consume` API entry (`nscad/include/nscad/geometry.hpp:38`) 2 direct callers / 18 transitive (including direct) and 0 direct tests.
- `nscad::kernel::Point2D::is_zero_divisor` API entry (`nscad/include/nscad/geometry.hpp:348`) 2 direct callers / 103 transitive (including direct) and 0 direct tests.
- `nscad::kernel::Point2D::operator/=` API entry (`nscad/include/nscad/geometry.hpp:298`) 0 direct callers / 0 transitive (including direct) and 1 direct tests.
- `nscad::kernel::Point2D::operator-=` API entry (`nscad/include/nscad/geometry.hpp:296`) 0 direct callers / 0 transitive (including direct) and 0 direct tests.
- `nscad::kernel::Point2D::operator*=` API entry (`nscad/include/nscad/geometry.hpp:297`) 0 direct callers / 0 transitive (including direct) and 0 direct tests.
- `nscad::kernel::Point2D::operator+=` API entry (`nscad/include/nscad/geometry.hpp:295`) 3 direct callers / 5 transitive (including direct) and 0 direct tests.
- `nscad::kernel::Bounds2D::reset` API entry (`nscad/include/nscad/geometry.hpp:386`) 3 direct callers / 17 transitive (including direct) and 0 direct tests.
- `nscad::kernel::Bounds2D::Bounds2D` API entry (`nscad/include/nscad/geometry.hpp:372`) 0 direct callers / 0 transitive (including direct) and 0 direct tests.
- `nscad::kernel::Geometry::deg_to_rad` API entry (`nscad/include/nscad/geometry.hpp:519`) 0 direct callers / 0 transitive (including direct) and 8 direct tests.
- `nscad::kernel::Geometry::rad_to_deg` API entry (`nscad/include/nscad/geometry.hpp:520`) 0 direct callers / 0 transitive (including direct) and 1 direct tests.
- `nscad::kernel::Polygon2D::add_vertex` API entry (`nscad/include/nscad/geometry.hpp:672`) 1 direct callers / 8 transitive (including direct) and 1 direct tests.
- `nscad::kernel::Polygon2D::Polygon2D` API entry (`nscad/include/nscad/geometry.hpp:664`) 0 direct callers / 0 transitive (including direct) and 0 direct tests.
- `nscad::kernel::Polygon2D::Polygon2D` API entry (`nscad/include/nscad/geometry.hpp:663`) 0 direct callers / 0 transitive (including direct) and 0 direct tests.
- `nscad::kernel::Polygon2D::Polygon2D` API entry (`nscad/include/nscad/geometry.hpp:662`) 0 direct callers / 0 transitive (including direct) and 0 direct tests.
- The module uses the `policy::ANGLE_EPS` constant at 3 points (e.g. `nscad/src/geometry/Entity.cpp:63`).
- The module uses the `policy::DEFAULT_RESOLVE_BUDGET` constant at 1 points (e.g. `nscad/include/nscad/geometry.hpp:34`).
- The module uses the `policy::DET_EPS` constant at 1 points (e.g. `nscad/include/nscad/transform2d.hpp:115`).
- The module uses the `policy::GEOMETRIC_EPS` constant at 17 points (e.g. `nscad/include/nscad/geometry.hpp:336`).
- The module uses the `policy::PARALLEL_REL_TOL` constant at 2 points (e.g. `nscad/src/geometry/Geometry.cpp:146`).
- The module uses the `policy::TESSELLATION_CHORD_ERROR` constant at 2 points (e.g. `nscad/include/nscad/geometry.hpp:623`).
- The module uses the `MText::TEXT_WIDTH_FACTOR` constant at 2 points (e.g. `nscad/src/geometry/Entity.cpp:113`).
- Deterministic `math::asin` is called at 1 points (e.g. `nscad/src/geometry/Geometry.cpp:768`).
- Deterministic `math::atan` is called at 1 points (e.g. `nscad/src/geometry/Geometry.cpp:514`).
- Deterministic `math::atan2` is called at 8 points (e.g. `nscad/src/geometry/Entity.cpp:188`).
- Deterministic `math::sin` is called at 3 points (e.g. `nscad/src/geometry/Geometry.cpp:78`).
- Deterministic `math::sincos` is called at 3 points (e.g. `nscad/src/geometry/Entity.cpp:94`).
- Exact/angle helper `two_sum` is called at 8 points (e.g. `nscad/src/geometry/Geometry.cpp:30`).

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
- *(+92 more tests; full list in [test-coverage-map.md](../index/test-coverage-map.md))*

## Related Entities and Concepts

- **Concepts**: [architecture-overview](../concepts/architecture-overview.md), [tolerance-policy](../concepts/tolerance-policy.md), [deterministic-math](../concepts/deterministic-math.md)
- **Entities**: [Bounds2D](../entities/bounds2d.md), [BulgeArc](../entities/bulge-arc.md), [BulgeKind](../entities/bulge-kind.md), [CadBlock](../entities/cad-block.md), [CadEntity](../entities/cad-entity.md), [DimStyle](../entities/dim-style.md), [DimensionGeometry](../entities/dimension-geometry.md), [DimensionType](../entities/dimension-type.md), [EntityType](../entities/entity-type.md), [HatchKernel](../entities/hatch-kernel.md), [KernelError](../entities/kernel-error.md), [OrdinateAxis](../entities/ordinate-axis.md), [Point2D](../entities/point2d.md), [Polygon2D](../entities/polygon2d.md), [Region](../entities/region.md), [ResolveBudget](../entities/resolve-budget.md), [TextHAlign](../entities/text-halign.md), [TextVAlign](../entities/text-valign.md), [Transform2D](../entities/transform2d.md)

<!-- AUTO-GENERATED:END -->

<!-- LIVE-REFS-COMMIT: 002b303 -->
## Synthesis

Phase 4 `transform2d` implementation was applied to the local twin `nscad/` at commit `3a57002` ([plan-transform2d.md](../../actions/plan-transform2d.md), [backlog.md](../../actions/backlog.md): `ACT-GEOMETRY-001` .. `ACT-GEOMETRY-011`).

- `policy::DET_EPS` is a dimensionless factor; `Transform2D::is_invertible` measures singularity with `abs(det) > DET_EPS * scale * scale`, not with an absolute determinant floor (`nscad/include/nscad/precision.hpp:58-63`, `nscad/include/nscad/transform2d.hpp:111-137`).
- When the determinant overflows or `is_invertible` fails, `inverse` returns the identity matrix with `ok=false`; `std::isfinite(det)` is checked before the cofactor division (`nscad/src/geometry/Transform2D.cpp:129-155`).
- `mirror(p1,p2)` rejects a zero-length axis with a quiet-NaN matrix; the `NORMALIZATION_EPS` branch was removed (`nscad/src/geometry/Transform2D.cpp:72-81`, `nscad/include/nscad/transform2d.hpp:67-70`).
- `Transform2D::nearly_equals` does not treat non-finite inputs as equal; `transform_bounds` does not produce a finite box with a non-finite corner (`nscad/src/geometry/Transform2D.cpp:174-196`, `nscad/src/geometry/Transform2D.cpp:207-220`).
- `transform_selection` enters only through `Transform2D::validate()` (there is no separate determinant gate) (`nscad/src/selection/Selection.cpp:619-627`).
- Regressions: `Transform2D_NearlyEqualsRejectsNonFinite` (`nscad/tests/geometry/transform2d_basics.cpp:345`), `Transform2D_UniformScaleInverseCloses` (`nscad/tests/geometry/transform2d_basics.cpp:360`), `Transform2D_OverflowDeterminantIsSingular` (`nscad/tests/geometry/transform2d_basics.cpp:385`), `Transform2D_NonFiniteCornerIsEmpty` (`nscad/tests/geometry/transform2d_basics.cpp:402`).

Phase 4 `geometry-primitives` landed on the local twin at `0730f1e` ([plan-geometry-primitives.md](../../actions/plan-geometry-primitives.md), [backlog.md](../../actions/backlog.md): `ACT-GEOMETRY-012` .. `ACT-GEOMETRY-018`).

- `Point2D::operator/` and `operator/=` share `is_zero_divisor`; `+0`/`-0` divisors return `{+0,+0}`, while `NaN` and `+/-Inf` divisors use IEEE division (`nscad/include/nscad/geometry.hpp:290-303`, `nscad/include/nscad/geometry.hpp:348-350`).
- `Point2D::nearly_equals` rejects a non-finite tolerance or coordinate before comparing (`nscad/src/geometry/Point.cpp:12-21`).
- `Point2D::normalized()` returns `{NaN,NaN}` for a non-finite `length()`; short vectors still map to `{+0,+0}` via `policy::is_zero` (`nscad/src/geometry/Point.cpp:23-33`).
- `Bounds2D::expand(Bounds)`, `intersects`, and `contains` fail closed when any corner is non-finite (`nscad/src/geometry/Bounds.cpp:49-60`, `nscad/src/geometry/Bounds.cpp:64-91`).
- Regression cases: `Point_DivideZeroSentinelAndIeeeSiblings`, `Point_NearlyEqualsRejectsNonFinite`, `Point_NormalizedNonFiniteLengthIsNaN` (`nscad/tests/geometry/geometry_primitives.cpp:880`, `:959`, `:983`); `Bounds_ExpandNaNBoxIntersectsNothing` (`nscad/tests/input_gate/bounds_non_finite.cpp:71`).

Phase 4 `ga-distance-intersect` batch 1 landed on the local twin at `335f131` ([plan-ga-distance-intersect-1.md](../../actions/plan-ga-distance-intersect-1.md), [backlog.md](../../actions/backlog.md): `ACT-GEOMETRY-019` .. `ACT-GEOMETRY-023`, `ACT-GEOMETRY-031`).

- `Geometry::distance`, `closest_point_on_segment`, and `distance_to_segment` document the `[-MAX_COORDINATE, MAX_COORDINATE]` unscaled envelope in `geometry.hpp`; unscaled arithmetic is kept inside that contract (`nscad/include/nscad/geometry.hpp:422-452`).
- `finite_pt` gates `closest_point_on_segment` and `distance_to_segment`; any non-finite coordinate returns `{NaN, NaN}` or quiet NaN instead of clamping or composing a finite distance (`nscad/src/geometry/Geometry.cpp:98-100`, `nscad/src/geometry/Geometry.cpp:123-125`, `nscad/include/nscad/geometry.hpp:430-452`).
- Regression cases: `ClosestPoint_NonFiniteReturnsNaN`, `DistanceToSegment_NonFiniteReturnsNaN` (`nscad/tests/input_gate/geometry_non_finite.cpp:200`, `:258`).

Phase 4 `ga-distance-intersect` batch 2 landed on the local twin at `0a2ff18` ([plan-ga-distance-intersect-2.md](../../actions/plan-ga-distance-intersect-2.md), [backlog.md](../../actions/backlog.md): `ACT-GEOMETRY-024` .. `ACT-GEOMETRY-030`; closes the unit).

- `intersect_lines` and `intersect_segments` compute the hit in a local `Point2D`, reject non-finite `det`, lengths, parameters, and hits with `std::isfinite`, use `!(std::abs(det) > PARALLEL_REL_TOL * len1 * len2)` in `intersect_lines` and `!(std::abs(det) > detail::segment_parallel_tol(len1, len2) * len1 * len2)` in `intersect_segments`, and write `out_intersection` only on success (`nscad/src/geometry/Geometry.cpp:130-211`, `nscad/include/nscad/geometry.hpp:454-486`, `nscad/src/internal/tolerance.hpp:85-97`).
- `intersect_segments` accepts crossings within `GEOMETRIC_EPS` of an endpoint via `detail::param_on_segment(t, len1) && detail::param_on_segment(u, len2)`, not a dimensionless band on `t` and `u` (`nscad/src/geometry/Geometry.cpp:200`, `nscad/src/internal/tolerance.hpp:39-41`).
- `intersect_segments` rejects zero-length segments; `segments_overlap` rejects `policy::is_zero` lengths and uses length-scaled interval slack via `detail::param_after_end` / `detail::param_before_start` on both axes (`nscad/src/geometry/Geometry.cpp:181-186`, `nscad/src/geometry/Geometry.cpp:225-227`, `nscad/src/geometry/Geometry.cpp:263-266`).
- `segments_overlap` gates all four endpoints with `finite_pt`, checks perpendicular distance of both segments against both supporting lines, and returns false when any intermediate length, distance, or parameter is non-finite (`nscad/src/geometry/Geometry.cpp:213-266`, `nscad/include/nscad/geometry.hpp:487-498`).
- Regression cases: `IntersectLines_PreserveOutputOnFailure`, `SegmentsOverlap_NonFiniteReturnsFalse`, `SegmentsOverlap_DmaxIntermediateRejected` (`nscad/tests/input_gate/geometry_non_finite.cpp:14`, `:38`, `:68`); `IntersectSegments_LengthScaledWindow`, `SegmentsOverlap_SwapSymmetric` (`nscad/tests/geometry/geometry_primitives.cpp:188`, `:240`); `Boolean_NearCollinear_PerpDistanceMatchesSegmentsOverlap` (`nscad/tests/boolean/near_collinear_contract.cpp:534`).

Phase 4 `ga-angle-clip-offset` batch 1 landed on the local twin at `be05970` ([plan-ga-angle-clip-offset-1.md](../../actions/plan-ga-angle-clip-offset-1.md), [backlog.md](../../actions/backlog.md): `ACT-GEOMETRY-044` .. `ACT-GEOMETRY-047`, `ACT-GEOMETRY-051`).

- `normalize_angle` maps into `[0, TWO_PI)` with `reduce_pio2` / `reduce_pio2_large` and folds only `out >= TWO_PI` to `0.0`; non-finite input returns quiet NaN (`nscad/src/geometry/Geometry.cpp:297-363`, `nscad/include/nscad/geometry.hpp:516-518`).
- `clip_line_to_box` rejects non-finite endpoints, any non-finite box corner, and non-finite clipped enter/exit before returning success (`nscad/src/geometry/Geometry.cpp:365-417`, `nscad/include/nscad/geometry.hpp:505-506`).
- `extend_segment` returns quiet NaN endpoints when `length()` is non-finite; at or below `GEOMETRIC_EPS` it returns `{p1, p2}` (`nscad/src/geometry/Geometry.cpp:419-432`, `nscad/include/nscad/geometry.hpp:507-511`).
- Regression cases: `NormalizeAngle_MinusTwoPi`, `NormalizeAngle_Large1e7` (`nscad/tests/geometry/normalize_angle_range.cpp:28`, `:75`); `ClipLine_NaNBoxRejected`, `ClipLine_DblMaxSpanRejected`, `ExtendSegment_OverflowNaN` (`nscad/tests/input_gate/geometry_non_finite.cpp:289`, `:299`, `:308`).

Phase 4 `ga-angle-clip-offset` batch 2 landed on the local twin at `5fbfe27` ([plan-ga-angle-clip-offset-2.md](../../actions/plan-ga-angle-clip-offset-2.md), [backlog.md](../../actions/backlog.md): `ACT-GEOMETRY-048` .. `ACT-GEOMETRY-050`, `ACT-GEOMETRY-053`; closes the unit).

- `angle` returns quiet NaN when either endpoint has a non-finite coordinate; coincident finite points still return `0` (`nscad/src/geometry/Geometry.cpp:290-295`, `nscad/include/nscad/geometry.hpp:513-515`).
- `signed_area` scans every vertex for finiteness first; any NaN or Inf vertex returns quiet NaN, while a finite span shorter than three vertices returns `0` (`nscad/src/geometry/Geometry.cpp:268-288`, `nscad/include/nscad/geometry.hpp:522-525`).
- `offset_polygon_variable` rejects any non-finite value anywhere in `edge_insets`, not only the first `n` entries (`nscad/src/geometry/Geometry.cpp:434-460`, `nscad/include/nscad/geometry.hpp:527-532`).
- Regression cases: `Angle_NonFiniteReturnsNaN`, `SignedArea_NonFiniteReturnsNaN`, `OffsetPolygonVariable_ExcessNaNRejected`, `OffsetPolygonVariable_ExcessInfRejected` (`nscad/tests/input_gate/geometry_non_finite.cpp:316`, `:338`, `:361`, `:372`).

Phase 4 `ga-bulge-arc` batch 1 landed on the local twin at `e633e43` ([plan-ga-bulge-arc-1.md](../../actions/plan-ga-bulge-arc-1.md), [backlog.md](../../actions/backlog.md): `ACT-GEOMETRY-060`, `ACT-GEOMETRY-061`, `ACT-GEOMETRY-073`, `ACT-GEOMETRY-074`).

- `bulge_kind` classifies from sagitta `0.5 * |bulge| * chord` against `GEOMETRIC_EPS`; non-finite endpoints or bulge return `Degenerate` (`nscad/src/geometry/Geometry.cpp:465-481`, `nscad/include/nscad/geometry.hpp:409-416`, `nscad/include/nscad/geometry.hpp:570-573`).
- `is_arc_bulge` is `bulge_kind == BulgeKind::Arc` only (`nscad/src/geometry/Geometry.cpp:483-485`, `nscad/include/nscad/geometry.hpp:574-575`).
- `bulge_midpoint` and `bulge_segment_length` reject NaN, Inf, overflowing chord, and Arc overflow with quiet NaN; finite Straight and finite short-chord Degenerate keep the chord midpoint and length unless `(p1 + p2) * 0.5` overflows (`nscad/src/geometry/Geometry.cpp:540-582`, `nscad/include/nscad/geometry.hpp:581-592`).
- Regression cases: `BulgeMidpointLength_InvalidInputsReturnNaN` (`nscad/tests/geometry/bulge_arc_math.cpp:508`), `Bulge_IsArcBulgeMatchesKind` (`nscad/tests/geometry/bulge.cpp:352`).

Phase 4 `ga-bulge-arc` batch 2 landed on the local twin at `6cc6630` ([plan-ga-bulge-arc-2.md](../../actions/plan-ga-bulge-arc-2.md), [backlog.md](../../actions/backlog.md): `ACT-GEOMETRY-062` .. `ACT-GEOMETRY-067`, `ACT-GEOMETRY-075`; closes the unit).

- `bulge_segment_area` matches the same invalid-input rule as length: quiet NaN on NaN, Inf, or overflow; area `0` only on finite Straight or finite short-chord Degenerate segments (`nscad/src/geometry/Geometry.cpp:584-618`, `nscad/include/nscad/geometry.hpp:593-599`).
- `bulge_ring_signed_area` scans every vertex and every bulge in the full span before `n < 2`; any non-finite coordinate or bulge, any non-finite shoelace or segment contribution, or overflow in accumulation returns quiet NaN (`nscad/src/geometry/Geometry.cpp:620-652`, `nscad/include/nscad/geometry.hpp:600-609`).
- Regression cases: `BulgeSegmentArea_InvalidInputsReturnNaN` (`nscad/tests/geometry/bulge_arc_math.cpp:578`), `BulgeRingSignedArea_InvalidInputsReturnNaN` (`nscad/tests/geometry/bulge_arc_math.cpp:618`).

Phase 4 `ga-tessellate-curves` batch 1 landed on the local twin at `1627967` ([plan-ga-tessellate-curves-1.md](../../actions/plan-ga-tessellate-curves-1.md), [backlog.md](../../actions/backlog.md): `ACT-GEOMETRY-072`, `ACT-GEOMETRY-043`, `ACT-GEOMETRY-076` .. `ACT-GEOMETRY-079`, `ACT-GEOMETRY-083`).

- `tessellate_polyline` scans every vertex, the full bulges span, and a finite positive `max_chord_error` before tessellating; invalid input returns empty while a finite Straight or finite short-chord Degenerate polyline keeps its finite vertices (`nscad/src/geometry/Geometry.cpp:654-697`, `nscad/include/nscad/geometry.hpp:610-623`).
- `tessellate_bulge` returns empty on non-finite endpoints, bulge, or chord error; a valid Arc tessellates to endpoints `p1` and `p2`; a finite Straight or finite short-chord Degenerate segment keeps the chord `{p1, p2}` (`nscad/src/geometry/Geometry.cpp:739-801`, `nscad/include/nscad/geometry.hpp:634-645`).
- `intersect_circle_circle` computes hits in local temporaries and writes `out_i1`/`out_i2` only after `finite_pt` succeeds (`nscad/src/geometry/Geometry.cpp:861-914`, `nscad/include/nscad/geometry.hpp:543-551`).
- Regression cases: `TessellatePolyline_InvalidInputsReturnEmpty` (`nscad/tests/geometry/bulge_polyline_shapes.cpp:252`), `Bulge_TessellateBulgeDegenerateInputReturnsTwoPoints` (`nscad/tests/geometry/bulge_polyline_shapes.cpp:205`), `IntersectCircleCircle_PreserveOutputsOnFailure` (`nscad/tests/geometry/intersect_circle_circle.cpp:73`).

Phase 4 `ga-tessellate-curves` batch 2 landed on the local twin at `ccc7519` ([plan-ga-tessellate-curves-2.md](../../actions/plan-ga-tessellate-curves-2.md), [backlog.md](../../actions/backlog.md): `ACT-GEOMETRY-042`, `ACT-GEOMETRY-070`, `ACT-GEOMETRY-080` .. `ACT-GEOMETRY-085`).

- `arc_segment_bounds` returns the arc box on a valid Arc, the finite chord box on a finite Straight or finite short-chord Degenerate segment, and empty `Bounds2D` on non-finite input or overflow (`nscad/src/geometry/Geometry.cpp:699-737`, `nscad/include/nscad/geometry.hpp:629-633`).
- `intersect_line_circle`, `intersect_circle_circle`, and `intersect_line_arc` leave `out_i1` and `out_i2` unchanged on failure, require distinct out-parameter objects, and use `detail::length_reaches` for the `GEOMETRIC_EPS` reach window (`nscad/src/geometry/Geometry.cpp:814-949`, `nscad/include/nscad/geometry.hpp:534-565`, `nscad/src/internal/tolerance.hpp:64-68`).
- Regression cases: `ArcSegmentBounds_InvalidAndOverflowReturnEmpty` (`nscad/tests/input_gate/geometry_non_finite.cpp:383`), `IntersectLineCircle_PreserveOutputsAliasAndReach` (`nscad/tests/input_gate/geometry_non_finite.cpp:423`), `IntersectCircleCircle_AliasRejected` (`nscad/tests/input_gate/geometry_non_finite.cpp:474`), `IntersectLineArc_AliasRejected` (`nscad/tests/input_gate/geometry_non_finite.cpp:515`).

Phase 4 `ga-tessellate-curves` batch 3 landed on the local twin at `6f68c58` ([plan-ga-tessellate-curves-3.md](../../actions/plan-ga-tessellate-curves-3.md), [backlog.md](../../actions/backlog.md): `ACT-GEOMETRY-089`; closes the unit).

- Regression pins for negative and Inf `max_chord_error`, Inf circle intersection inputs, and line-arc non-finite paths: `TessellatePolyline_NegativeAndInfToleranceReturnEmpty` (`nscad/tests/geometry/bulge_polyline_shapes.cpp:293`), `IntersectLineCircle_InfReturnsFalse` (`nscad/tests/input_gate/geometry_non_finite.cpp:539`), `IntersectCircleCircle_InfAndPreserveOutputs` (`nscad/tests/input_gate/geometry_non_finite.cpp:591`), `IntersectLineArc_NonFiniteOverflowAndPreserve` (`nscad/tests/input_gate/geometry_non_finite.cpp:653`).

## Approved Audits

- `6cc6630` (Phase 1 + Phase 2): [internal.md](../../audits/ga-tessellate-curves/6cc6630/internal.md) | [research.md](../../audits/ga-tessellate-curves/6cc6630/research.md) | [reproduce.md](../../audits/ga-tessellate-curves/6cc6630/reproduce.md) | [verify.md](../../audits/ga-tessellate-curves/6cc6630/verify.md) | [verdict.md](../../audits/ga-tessellate-curves/6cc6630/verdict.md)
- `5fbfe27` (Phase 1 + Phase 2): [internal.md](../../audits/ga-bulge-arc/5fbfe27/internal.md) | [research.md](../../audits/ga-bulge-arc/5fbfe27/research.md) | [reproduce.md](../../audits/ga-bulge-arc/5fbfe27/reproduce.md) | [verify.md](../../audits/ga-bulge-arc/5fbfe27/verify.md) | [verdict.md](../../audits/ga-bulge-arc/5fbfe27/verdict.md)
- `8fc33c5` (Phase 1 + Phase 2): [internal.md](../../audits/ga-angle-clip-offset/8fc33c5/internal.md) | [research.md](../../audits/ga-angle-clip-offset/8fc33c5/research.md) | [reproduce.md](../../audits/ga-angle-clip-offset/8fc33c5/reproduce.md) | [verify.md](../../audits/ga-angle-clip-offset/8fc33c5/verify.md) | [verdict.md](../../audits/ga-angle-clip-offset/8fc33c5/verdict.md)
- `0730f1e` (Phase 1 + Phase 2): [internal.md](../../audits/ga-distance-intersect/0730f1e/internal.md) | [research.md](../../audits/ga-distance-intersect/0730f1e/research.md) | [reproduce.md](../../audits/ga-distance-intersect/0730f1e/reproduce.md) | [verify.md](../../audits/ga-distance-intersect/0730f1e/verify.md) | [verdict.md](../../audits/ga-distance-intersect/0730f1e/verdict.md)
  - Pass artifacts: [na-justified.md](../../audits/ga-distance-intersect/0730f1e/na-justified.md) | [wave1-summary.md](../../audits/ga-distance-intersect/0730f1e/wave1-summary.md) | [caller-impact](../../audits/ga-distance-intersect/0730f1e/passes/caller-impact/report.md) | [copy-sweep](../../audits/ga-distance-intersect/0730f1e/passes/copy-sweep/report.md) | [existing-tests](../../audits/ga-distance-intersect/0730f1e/passes/existing-tests/report.md) | [helpers](../../audits/ga-distance-intersect/0730f1e/passes/helpers/report.md) | [lessons](../../audits/ga-distance-intersect/0730f1e/passes/lessons/report.md) | [oracle-math](../../audits/ga-distance-intersect/0730f1e/passes/oracle-math/report.md) | [probe-matrix/b1](../../audits/ga-distance-intersect/0730f1e/passes/probe-matrix/b1/cells.md) | [b2](../../audits/ga-distance-intersect/0730f1e/passes/probe-matrix/b2/cells.md) | [b3](../../audits/ga-distance-intersect/0730f1e/passes/probe-matrix/b3/cells.md) | [b4](../../audits/ga-distance-intersect/0730f1e/passes/probe-matrix/b4/cells.md) | [siblings](../../audits/ga-distance-intersect/0730f1e/passes/siblings/report.md)
- `3a57002` (Phase 1 + Phase 2): [internal.md](../../audits/geometry-primitives/3a57002/internal.md) | [research.md](../../audits/geometry-primitives/3a57002/research.md) | [reproduce.md](../../audits/geometry-primitives/3a57002/reproduce.md) | [verify.md](../../audits/geometry-primitives/3a57002/verify.md) | [verdict.md](../../audits/geometry-primitives/3a57002/verdict.md)
- `e84897a` (Phase 1 + Phase 2): [internal.md](../../audits/transform2d/e84897a/internal.md) | [research.md](../../audits/transform2d/e84897a/research.md) | [reproduce.md](../../audits/transform2d/e84897a/reproduce.md) | [verify.md](../../audits/transform2d/e84897a/verify.md) | [verdict.md](../../audits/transform2d/e84897a/verdict.md)
