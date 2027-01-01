---
type: source
title: "Module: dimension (Dimensioning Engine)"
description: "Aligned, radius, diameter, angular and ordinate dimension geometry. (2 files, 1203 LOC)."
resource: "nscad/include/nscad/dimensions.hpp"
tags: [module, dimension, nscad]
authored_by: "build_index.py"
created: "2026-12-30"
updated: "2026-12-30"
source_commit: "002b303"
human_approved: false
---

<!-- AUTO-GENERATED:START -->
# Module Source Card: `dimension` - Dimensioning Engine

Parent: [Main Index](../../index.md) | Inventory: [codebase-inventory.md](../index/codebase-inventory.md) | Call Graph: [call-graph.md](../index/call-graph.md)

## Summary

Aligned, radius, diameter, angular and ordinate dimension geometry.

## File & Symbol Inventory

- **Total Files**: 2 (`include/`: 1, `src/`: 1), total **1203** LOC (`nscad/include/nscad/dimensions.hpp:1`).
- **Depends On Modules**: [database](mod-database.md), [geometry](mod-geometry.md), [internal](mod-internal.md), [math](mod-math.md), [policy](mod-policy.md), [text](mod-text.md)
- **Used By Modules**: [block](mod-block.md), [database](mod-database.md), [edit](mod-edit.md), [geometry](mod-geometry.md), [undo](mod-undo.md)

| Layer | File | Lines | SHA-256 |
|---|---|---|---|
| `include` | `nscad/include/nscad/dimensions.hpp` | 227 | `5d6b3e0be102b0d5cbd99e23540cca94b275c41a85758b75c7424df0c6780097` |
| `src` | `nscad/src/dimension/Dimension.cpp` | 976 | `8e3e24706f307805385d3dae9071c42f40b0be3c713282570effc7b0c8eb9318` |

## Main Claims

- `struct` `nscad::kernel::DimStyle` type is defined in this module (`nscad/include/nscad/dimensions.hpp:32`).
- `class` `nscad::kernel::Dimension` type is defined in this module (`nscad/include/nscad/dimensions.hpp:80`).
- `struct` `nscad::kernel::DimensionGeometry` type is defined in this module (`nscad/include/nscad/dimensions.hpp:57`).
- The module defines the `nscad::kernel::DIM_CHAIN_MERGE_DIST` constant (`nscad/include/nscad/dimensions.hpp:25`); with 1 direct uses across the kernel (e.g. `nscad/src/dimension/Dimension.cpp:772`).
- The module uses the `policy::GEOMETRIC_EPS` constant at 12 points (e.g. `nscad/src/dimension/Dimension.cpp:227`).
- The module defines the `nscad::kernel::INV_SQRT_2` constant (`nscad/include/nscad/dimensions.hpp:20`); with 3 direct uses across the kernel (e.g. `nscad/src/dimension/Dimension.cpp:160`).
- The module uses the `policy::MAX_COORDINATE` constant at 2 points (e.g. `nscad/src/dimension/Dimension.cpp:39`).
- The module defines the `nscad::kernel::MAX_DIM_PRECISION` constant (`nscad/include/nscad/dimensions.hpp:17`); with 3 direct uses across the kernel (e.g. `nscad/src/database/DatabaseValidation.cpp:604`).
- The module uses the `MText::TEXT_WIDTH_FACTOR` constant at 1 points (e.g. `nscad/src/dimension/Dimension.cpp:888`).
- Deterministic `math::atan2` is called at 5 points (e.g. `nscad/src/dimension/Dimension.cpp:171`).
- Deterministic `math::hypot` is called at 2 points (e.g. `nscad/src/dimension/Dimension.cpp:742`).
- Deterministic `math::sincos` is called at 3 points (e.g. `nscad/src/dimension/Dimension.cpp:343`).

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
