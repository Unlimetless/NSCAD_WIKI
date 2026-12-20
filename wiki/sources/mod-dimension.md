---
type: source
title: "Module: dimension (Dimensioning Engine)"
description: "Aligned, radius, diameter, angular and ordinate dimension geometry. (2 files, 1189 LOC)."
resource: "nscad/include/nscad/dimensions.hpp"
tags: [module, dimension, nscad]
authored_by: "build_index.py"
created: "2026-12-20"
updated: "2026-12-20"
source_commit: "0a2ff18"
human_approved: false
---

<!-- AUTO-GENERATED:START -->
# Module Source Card: `dimension` - Dimensioning Engine

Parent: [Main Index](../../index.md) | Inventory: [codebase-inventory.md](../index/codebase-inventory.md) | Call Graph: [call-graph.md](../index/call-graph.md)

## Summary

Aligned, radius, diameter, angular and ordinate dimension geometry.

## File & Symbol Inventory

- **Total Files**: 2 (`include/`: 1, `src/`: 1), total **1189** LOC (`nscad/include/nscad/dimensions.hpp:1`).
- **Depends On Modules**: [database](mod-database.md), [geometry](mod-geometry.md), [internal](mod-internal.md), [math](mod-math.md), [policy](mod-policy.md)
- **Used By Modules**: [block](mod-block.md), [database](mod-database.md), [edit](mod-edit.md), [geometry](mod-geometry.md), [undo](mod-undo.md)

| Layer | File | Lines | SHA-256 |
|---|---|---|---|
| `include` | `nscad/include/nscad/dimensions.hpp` | 214 | `094e49d5cbb15626359a8262e9ed6daca0ea5be2b14a4006a472b638bde47cb5` |
| `src` | `nscad/src/dimension/Dimension.cpp` | 975 | `d0bf16ad6e62f1f1f71321debc39aa51b768de9ec0a7044366c79aa6052a18ca` |

## Main Claims

- `struct` `nscad::kernel::DimStyle` type is defined in this module (`nscad/include/nscad/dimensions.hpp:19`).
- `class` `nscad::kernel::Dimension` type is defined in this module (`nscad/include/nscad/dimensions.hpp:67`).
- `struct` `nscad::kernel::DimensionGeometry` type is defined in this module (`nscad/include/nscad/dimensions.hpp:44`).
- `nscad::kernel::Dimension::insert_all` API entry (`nscad/include/nscad/dimensions.hpp:208`) 1 direct callers / 3 transitive (including direct) and 0 direct tests.
- `nscad::kernel::Dimension::format_length` API entry (`nscad/include/nscad/dimensions.hpp:188`) 1 direct callers / 1 transitive (including direct) and 4 direct tests.
- `nscad::kernel::Dimension::measure_chain` API entry (`nscad/include/nscad/dimensions.hpp:151`) 0 direct callers / 0 transitive (including direct) and 4 direct tests.
- `nscad::kernel::Dimension::measure_points` API entry (`nscad/include/nscad/dimensions.hpp:108`) 0 direct callers / 0 transitive (including direct) and 4 direct tests.
- `nscad::kernel::Dimension::measure_segment` API entry (`nscad/include/nscad/dimensions.hpp:95`) 0 direct callers / 0 transitive (including direct) and 15 direct tests.
- `nscad::kernel::Dimension::calculate_radial` API entry (`nscad/include/nscad/dimensions.hpp:75`) 0 direct callers / 0 transitive (including direct) and 4 direct tests.
- `nscad::kernel::Dimension::format_auto_text` API entry (`nscad/include/nscad/dimensions.hpp:137`) 2 direct callers / 10 transitive (including direct) and 1 direct tests.
- `nscad::kernel::Dimension::measure_diameter` API entry (`nscad/include/nscad/dimensions.hpp:120`) 0 direct callers / 0 transitive (including direct) and 4 direct tests.
- `nscad::kernel::Dimension::measure_ordinate` API entry (`nscad/include/nscad/dimensions.hpp:131`) 0 direct callers / 0 transitive (including direct) and 6 direct tests.
- `nscad::kernel::Dimension::calculate_angular` API entry (`nscad/include/nscad/dimensions.hpp:79`) 0 direct callers / 0 transitive (including direct) and 3 direct tests.
- `nscad::kernel::Dimension::calculate_diameter` API entry (`nscad/include/nscad/dimensions.hpp:77`) 0 direct callers / 0 transitive (including direct) and 3 direct tests.
- `nscad::kernel::Dimension::calculate_ordinate` API entry (`nscad/include/nscad/dimensions.hpp:84`) 0 direct callers / 0 transitive (including direct) and 3 direct tests.
- `nscad::kernel::Dimension::measure_stacked_tiers` API entry (`nscad/include/nscad/dimensions.hpp:177`) 0 direct callers / 0 transitive (including direct) and 7 direct tests.
- `nscad::kernel::Dimension::explode` API entry (`nscad/include/nscad/dimensions.hpp:195`) 0 direct callers / 0 transitive (including direct) and 5 direct tests.
- `nscad::kernel::Dimension::calculate` API entry (`nscad/include/nscad/dimensions.hpp:72`) 1 direct callers / 14 transitive (including direct) and 3 direct tests.
- `nscad::kernel::Dimension::calculate` API entry (`nscad/include/nscad/dimensions.hpp:69`) 0 direct callers / 0 transitive (including direct) and 7 direct tests.
- The module uses the `policy::DIM_CHAIN_MERGE_DIST` constant at 1 points (e.g. `nscad/src/dimension/Dimension.cpp:771`).
- The module uses the `policy::GEOMETRIC_EPS` constant at 12 points (e.g. `nscad/src/dimension/Dimension.cpp:226`).
- The module uses the `policy::INV_SQRT_2` constant at 3 points (e.g. `nscad/src/dimension/Dimension.cpp:159`).
- The module uses the `policy::MAX_COORDINATE` constant at 2 points (e.g. `nscad/src/dimension/Dimension.cpp:38`).
- The module uses the `policy::MAX_DIM_PRECISION` constant at 2 points (e.g. `nscad/src/dimension/Dimension.cpp:71`).
- The module uses the `policy::TEXT_WIDTH_FACTOR` constant at 1 points (e.g. `nscad/src/dimension/Dimension.cpp:887`).
- Deterministic `math::atan2` is called at 5 points (e.g. `nscad/src/dimension/Dimension.cpp:170`).
- Deterministic `math::hypot` is called at 2 points (e.g. `nscad/src/dimension/Dimension.cpp:741`).
- Deterministic `math::sincos` is called at 3 points (e.g. `nscad/src/dimension/Dimension.cpp:342`).

## Direct AST Test Coverage

- `nscad/tests/atomicity/measure_chain_all_or_nothing.cpp`
- `nscad/tests/atomicity/measure_refusal.cpp`
- `nscad/tests/atomicity/measure_style_conflict_refusal.cpp`
- `nscad/tests/edit/edit_offset.cpp`
- `nscad/tests/geometry/dimension_entities.cpp`
- `nscad/tests/geometry/dimension_negative_zero_text.cpp`
- `nscad/tests/geometry/dimension_stacked_partition.cpp`
- `nscad/tests/geometry/dimension_text_angle.cpp`
- `nscad/tests/geometry/selection_insert_contract.cpp`
- `nscad/tests/geometry/selection_set_transforms.cpp`
- `nscad/tests/input_gate/coordinate_envelope.cpp`
- `nscad/tests/input_gate/dimension_calculate_errors.cpp`
- `nscad/tests/input_gate/dimension_entity_fields.cpp`
- `nscad/tests/input_gate/dimension_style_contract.cpp`
- `nscad/tests/input_gate/dimension_style_fields.cpp`
- `nscad/tests/input_gate/measure_input.cpp`
- `nscad/tests/input_gate/style_tables_measure_errors.cpp`
- `nscad/tests/performance/allocation_failure_policy.cpp`
- `nscad/tests/persistence/load_unknown_keys.cpp`
- `nscad/tests/persistence/round_trip.cpp`
- *(+5 more tests; full list in [test-coverage-map.md](../index/test-coverage-map.md))*

## Related Entities and Concepts

- **Concepts**: [deterministic-math](../concepts/deterministic-math.md), [tolerance-policy](../concepts/tolerance-policy.md)
- **Entities**: [CadDatabase](../entities/cad-database.md), [CadEntity](../entities/cad-entity.md), [DimStyle](../entities/dim-style.md), [DimensionGeometry](../entities/dimension-geometry.md), [DimensionType](../entities/dimension-type.md), [EntityType](../entities/entity-type.md), [KernelError](../entities/kernel-error.md), [OrdinateAxis](../entities/ordinate-axis.md), [Point2D](../entities/point2d.md), [TextHAlign](../entities/text-halign.md), [TextVAlign](../entities/text-valign.md)

<!-- AUTO-GENERATED:END -->

## Synthesis

*(No manual synthesis note yet.)*
