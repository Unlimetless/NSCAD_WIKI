---
type: index
title: "Include & Module Dependency Graph"
description: "Inter-module #include dependencies, fan-out table and header fan-in ranking."
resource: "nscad/include/kernel.h"
tags: [index, dependencies, dag]
authored_by: "build_index.py"
created: "2026-12-30"
updated: "2026-12-30"
source_commit: "002b303"
human_approved: false
---

# Dependency Graph (`include/` & `src/`)

Parent: [Main Index](../../index.md) | Architecture: [architecture-overview](../concepts/architecture-overview.md)

## Inter-Module Dependency Diagram

```mermaid
flowchart LR
    block --> database
    block --> dimension
    block --> geometry
    block --> internal
    block --> math
    block --> policy
    block --> undo
    boolean --> geometry
    boolean --> internal
    boolean --> math
    boolean --> policy
    boolean --> polygon
    constraint --> database
    constraint --> geometry
    constraint --> internal
    constraint --> policy
    database --> block
    database --> constraint
    database --> dimension
    database --> edit
    database --> geometry
    database --> hatch
    database --> internal
    database --> policy
    database --> selection
    database --> tables
    database --> text
    database --> undo
    dimension --> database
    dimension --> geometry
    dimension --> internal
    dimension --> math
    dimension --> policy
    dimension --> text
    edit --> database
    edit --> dimension
    edit --> geometry
    edit --> internal
    edit --> math
    edit --> policy
    edit --> polygon
    edit --> undo
    format --> database
    format --> internal
    format --> policy
    format --> text
    geometry --> database
    geometry --> dimension
    geometry --> internal
    geometry --> math
    geometry --> policy
    geometry --> polygon
    geometry --> text
    hatch --> boolean
    hatch --> database
    hatch --> geometry
    hatch --> internal
    hatch --> math
    hatch --> policy
    internal --> block
    internal --> database
    internal --> geometry
    internal --> math
    internal --> policy
    polygon --> boolean
    polygon --> geometry
    polygon --> internal
    polygon --> policy
    selection --> database
    selection --> edit
    selection --> geometry
    selection --> internal
    selection --> math
    selection --> policy
    snap --> database
    snap --> edit
    snap --> geometry
    snap --> internal
    snap --> math
    snap --> policy
    tables --> database
    tables --> internal
    tables --> policy
    text --> database
    text --> geometry
    text --> internal
    text --> math
    text --> policy
    undo --> constraint
    undo --> database
    undo --> dimension
    undo --> internal
    undo --> policy
    undo --> tables
```

## Module Fan-Out Table

| Module | Depends On Modules |
|---|---|
| [block](../sources/mod-block.md) | [database](../sources/mod-database.md), [dimension](../sources/mod-dimension.md), [geometry](../sources/mod-geometry.md), [internal](../sources/mod-internal.md), [math](../sources/mod-math.md), [policy](../sources/mod-policy.md), [undo](../sources/mod-undo.md) |
| [boolean](../sources/mod-boolean.md) | [geometry](../sources/mod-geometry.md), [internal](../sources/mod-internal.md), [math](../sources/mod-math.md), [policy](../sources/mod-policy.md), [polygon](../sources/mod-polygon.md) |
| [constraint](../sources/mod-constraint.md) | [database](../sources/mod-database.md), [geometry](../sources/mod-geometry.md), [internal](../sources/mod-internal.md), [policy](../sources/mod-policy.md) |
| [database](../sources/mod-database.md) | [block](../sources/mod-block.md), [constraint](../sources/mod-constraint.md), [dimension](../sources/mod-dimension.md), [edit](../sources/mod-edit.md), [geometry](../sources/mod-geometry.md), [hatch](../sources/mod-hatch.md), [internal](../sources/mod-internal.md), [policy](../sources/mod-policy.md), [selection](../sources/mod-selection.md), [tables](../sources/mod-tables.md), [text](../sources/mod-text.md), [undo](../sources/mod-undo.md) |
| [dimension](../sources/mod-dimension.md) | [database](../sources/mod-database.md), [geometry](../sources/mod-geometry.md), [internal](../sources/mod-internal.md), [math](../sources/mod-math.md), [policy](../sources/mod-policy.md), [text](../sources/mod-text.md) |
| [edit](../sources/mod-edit.md) | [database](../sources/mod-database.md), [dimension](../sources/mod-dimension.md), [geometry](../sources/mod-geometry.md), [internal](../sources/mod-internal.md), [math](../sources/mod-math.md), [policy](../sources/mod-policy.md), [polygon](../sources/mod-polygon.md), [undo](../sources/mod-undo.md) |
| [format](../sources/mod-format.md) | [database](../sources/mod-database.md), [internal](../sources/mod-internal.md), [policy](../sources/mod-policy.md), [text](../sources/mod-text.md) |
| [geometry](../sources/mod-geometry.md) | [database](../sources/mod-database.md), [dimension](../sources/mod-dimension.md), [internal](../sources/mod-internal.md), [math](../sources/mod-math.md), [policy](../sources/mod-policy.md), [polygon](../sources/mod-polygon.md), [text](../sources/mod-text.md) |
| [hatch](../sources/mod-hatch.md) | [boolean](../sources/mod-boolean.md), [database](../sources/mod-database.md), [geometry](../sources/mod-geometry.md), [internal](../sources/mod-internal.md), [math](../sources/mod-math.md), [policy](../sources/mod-policy.md) |
| [internal](../sources/mod-internal.md) | [block](../sources/mod-block.md), [database](../sources/mod-database.md), [geometry](../sources/mod-geometry.md), [math](../sources/mod-math.md), [policy](../sources/mod-policy.md) |
| [math](../sources/mod-math.md) | *(none - leaf module)* |
| [policy](../sources/mod-policy.md) | *(none - leaf module)* |
| [polygon](../sources/mod-polygon.md) | [boolean](../sources/mod-boolean.md), [geometry](../sources/mod-geometry.md), [internal](../sources/mod-internal.md), [policy](../sources/mod-policy.md) |
| [selection](../sources/mod-selection.md) | [database](../sources/mod-database.md), [edit](../sources/mod-edit.md), [geometry](../sources/mod-geometry.md), [internal](../sources/mod-internal.md), [math](../sources/mod-math.md), [policy](../sources/mod-policy.md) |
| [snap](../sources/mod-snap.md) | [database](../sources/mod-database.md), [edit](../sources/mod-edit.md), [geometry](../sources/mod-geometry.md), [internal](../sources/mod-internal.md), [math](../sources/mod-math.md), [policy](../sources/mod-policy.md) |
| [tables](../sources/mod-tables.md) | [database](../sources/mod-database.md), [internal](../sources/mod-internal.md), [policy](../sources/mod-policy.md) |
| [text](../sources/mod-text.md) | [database](../sources/mod-database.md), [geometry](../sources/mod-geometry.md), [internal](../sources/mod-internal.md), [math](../sources/mod-math.md), [policy](../sources/mod-policy.md) |
| [undo](../sources/mod-undo.md) | [constraint](../sources/mod-constraint.md), [database](../sources/mod-database.md), [dimension](../sources/mod-dimension.md), [internal](../sources/mod-internal.md), [policy](../sources/mod-policy.md), [tables](../sources/mod-tables.md) |

## Header Fan-In Ranking

| Header File | Fan-In | Sample Includers |
|---|---|---|
| `nscad/include/nscad/geometry.hpp` | 57 | `include/kernel.h`, `include/nscad/attribute.hpp`, `include/nscad/constraint.hpp`, `include/nscad/database.hpp`, `include/nscad/entities.hpp` *(+52)* |
| `nscad/include/nscad/precision.hpp` | 38 | `include/kernel.h`, `include/nscad/geometry.hpp`, `include/nscad/policy.hpp`, `include/nscad/region.hpp`, `include/nscad/transform2d.hpp` *(+33)* |
| `nscad/include/nscad/entities.hpp` | 32 | `include/kernel.h`, `include/nscad/database.hpp`, `include/nscad/dimensions.hpp`, `include/nscad/grip.hpp`, `include/nscad/leader.hpp` *(+27)* |
| `nscad/include/nscad/database.hpp` | 24 | `include/kernel.h`, `include/nscad/persistence.hpp`, `src/block/BlockApi.cpp`, `src/block/BlockResolve.cpp`, `src/constraint/Constraint.cpp` *(+19)* |
| `nscad/include/nscad/math.hpp` | 22 | `include/kernel.h`, `src/block/BlockMath.cpp`, `src/boolean/PolygonBoolean.cpp`, `src/dimension/Dimension.cpp`, `src/edit/EditFillet.cpp` *(+17)* |
| `nscad/include/nscad/limits.hpp` | 20 | `include/kernel.h`, `include/nscad/database.hpp`, `include/nscad/entities.hpp`, `include/nscad/geometry.hpp`, `include/nscad/hatch.hpp` *(+15)* |
| `nscad/src/internal/tolerance.hpp` | 12 | `src/constraint/Constraint.cpp`, `src/database/DatabaseValidation.cpp`, `src/edit/EditFillet.cpp`, `src/edit/EditOffset.cpp`, `src/edit/EditTrim.cpp` *(+7)* |
| `nscad/include/nscad/transaction.hpp` | 10 | `include/kernel.h`, `include/nscad/database.hpp`, `include/nscad/undo_stack.hpp`, `src/block/BlockApi.cpp`, `src/database/CadDatabase.cpp` *(+5)* |
| `nscad/src/internal/ascii_utils.hpp` | 10 | `src/block/Attribute.cpp`, `src/block/BlockApi.cpp`, `src/database/CadDatabase.cpp`, `src/database/DatabaseLayers.cpp`, `src/database/DatabaseValidation.cpp` *(+5)* |
| `nscad/src/internal/refint.hpp` | 10 | `src/block/BlockApi.cpp`, `src/constraint/Constraint.cpp`, `src/database/CadDatabase.cpp`, `src/database/DatabaseCrud.cpp`, `src/database/DatabaseValidation.cpp` *(+5)* |
| `nscad/include/nscad/checked_cast.hpp` | 8 | `include/kernel.h`, `include/nscad/policy.hpp`, `src/format/Persistence.cpp`, `src/geometry/Geometry.cpp`, `src/hatch/HatchEngine.cpp` *(+3)* |
| `nscad/include/nscad/dimensions.hpp` | 8 | `include/kernel.h`, `include/nscad/database.hpp`, `include/nscad/transaction.hpp`, `src/block/BlockMath.cpp`, `src/database/DatabaseValidation.cpp` *(+3)* |
| `nscad/include/nscad/transform2d.hpp` | 8 | `include/kernel.h`, `include/nscad/database.hpp`, `src/block/BlockApi.cpp`, `src/block/BlockMath.cpp`, `src/block/BlockResolve.cpp` *(+3)* |
| `nscad/src/internal/reserve.hpp` | 8 | `src/block/BlockApi.cpp`, `src/constraint/Constraint.cpp`, `src/database/CadDatabase.cpp`, `src/database/DatabaseLayers.cpp`, `src/database/DatabaseValidation.cpp` *(+3)* |
| `nscad/include/nscad/attribute.hpp` | 7 | `include/kernel.h`, `include/nscad/entities.hpp`, `src/block/Attribute.cpp`, `src/block/BlockApi.cpp`, `src/block/BlockResolve.cpp` *(+2)* |
| `nscad/include/nscad/hatch.hpp` | 6 | `include/kernel.h`, `include/nscad/database.hpp`, `include/nscad/entities.hpp`, `src/database/DatabaseCrud.cpp`, `src/database/DatabaseValidation.cpp` *(+1)* |
| `nscad/include/nscad/mtext.hpp` | 6 | `include/kernel.h`, `src/database/DatabaseCrud.cpp`, `src/dimension/Dimension.cpp`, `src/format/PersistenceEntity.cpp`, `src/geometry/Entity.cpp` *(+1)* |
| `nscad/include/nscad/polygon_boolean.hpp` | 6 | `include/kernel.h`, `include/nscad/hatch.hpp`, `src/boolean/PolygonBoolean.cpp`, `src/hatch/HatchLoops.cpp`, `src/polygon/OffsetRings.cpp` *(+1)* |
| `nscad/src/internal/angle_reduce.hpp` | 6 | `src/block/BlockMath.cpp`, `src/edit/Grip.cpp`, `src/geometry/Entity.cpp`, `src/geometry/Transform2D.cpp`, `src/snap/SnapEngine.cpp` *(+1)* |
| `nscad/src/internal/polygon_internal.hpp` | 6 | `src/edit/EditOffset.cpp`, `src/polygon/OffsetRings.cpp`, `src/polygon/Polygon.cpp`, `src/polygon/PolygonOffset.cpp`, `src/polygon/PolygonValidate.cpp` *(+1)* |
| `nscad/src/math/TrigReduce.hpp` | 6 | `src/geometry/Geometry.cpp`, `src/math/Hypot.cpp`, `src/math/TrigArc.cpp`, `src/math/TrigInverse.cpp`, `src/math/TrigSinCos.cpp` *(+1)* |
| `nscad/include/nscad/constraint.hpp` | 5 | `include/kernel.h`, `include/nscad/database.hpp`, `include/nscad/transaction.hpp`, `src/constraint/Constraint.cpp`, `src/database/CadDatabase.cpp` |
| `nscad/include/nscad/grip.hpp` | 5 | `include/kernel.h`, `include/nscad/database.hpp`, `src/edit/Grip.cpp`, `src/selection/Selection.cpp`, `src/snap/SnapEngine.cpp` |
| `nscad/src/internal/name_checks.hpp` | 5 | `src/block/Attribute.cpp`, `src/block/BlockApi.cpp`, `src/database/DatabaseValidation.cpp`, `src/dimension/Dimension.cpp`, `src/tables/StyleTables.cpp` |
| `nscad/src/internal/polygon_boolean_internal.hpp` | 5 | `src/boolean/PolygonBoolean.cpp`, `src/polygon/OffsetRings.cpp`, `src/polygon/PolygonOffset.cpp`, `src/polygon/PolygonValidate.cpp`, `src/polygon/Region.cpp` |
| `nscad/include/nscad/leader.hpp` | 4 | `include/kernel.h`, `src/database/DatabaseCrud.cpp`, `src/format/PersistenceEntity.cpp`, `src/text/Leader.cpp` |
| `nscad/include/nscad/polygon_offset.hpp` | 4 | `include/kernel.h`, `src/geometry/Geometry.cpp`, `src/polygon/OffsetRings.cpp`, `src/polygon/PolygonOffset.cpp` |
| `nscad/src/internal/json_dom.hpp` | 4 | `src/format/Persistence.cpp`, `src/internal/attribute_persistence.hpp`, `src/internal/persistence_entities.hpp`, `src/internal/semantic_persistence.hpp` |
| `nscad/src/internal/layer_rules.hpp` | 4 | `src/database/CadDatabase.cpp`, `src/database/DatabaseLayers.cpp`, `src/database/DatabaseValidation.cpp`, `src/format/Persistence.cpp` |
| `nscad/src/internal/loop_width.hpp` | 4 | `src/boolean/PolygonBoolean.cpp`, `src/polygon/PolygonOffset.cpp`, `src/polygon/PolygonSlice.cpp`, `src/polygon/PolygonValidate.cpp` |
| `nscad/src/internal/semantic_check.hpp` | 4 | `src/block/BlockApi.cpp`, `src/database/DatabaseValidation.cpp`, `src/format/Persistence.cpp`, `src/undo/Transaction.cpp` |
| `nscad/src/internal/text_angle.hpp` | 4 | `src/block/BlockMath.cpp`, `src/dimension/Dimension.cpp`, `src/selection/Selection.cpp`, `src/text/Leader.cpp` |
| `nscad/include/nscad/offset_rings.hpp` | 3 | `include/kernel.h`, `src/edit/EditOffset.cpp`, `src/polygon/OffsetRings.cpp` |
| `nscad/include/nscad/region.hpp` | 3 | `include/kernel.h`, `include/nscad/polygon_boolean.hpp`, `src/polygon/Region.cpp` |
| `nscad/include/nscad/selection.hpp` | 3 | `include/kernel.h`, `include/nscad/database.hpp`, `src/selection/Selection.cpp` |
| `nscad/include/nscad/semantic.hpp` | 3 | `include/nscad/entities.hpp`, `src/internal/semantic_check.hpp`, `src/internal/semantic_persistence.hpp` |
| `nscad/include/nscad/spatial_index.hpp` | 3 | `include/kernel.h`, `include/nscad/database.hpp`, `src/selection/SpatialIndex.cpp` |
| `nscad/include/nscad/styles.hpp` | 3 | `include/kernel.h`, `include/nscad/database.hpp`, `include/nscad/transaction.hpp` |
| `nscad/include/nscad/undo_stack.hpp` | 3 | `include/kernel.h`, `include/nscad/database.hpp`, `src/undo/Undo.cpp` |
| `nscad/src/internal/arc_angle.hpp` | 3 | `src/edit/EditTrim.cpp`, `src/geometry/Geometry.cpp`, `src/snap/SnapEngine.cpp` |
| `nscad/src/internal/attribute_ids.hpp` | 3 | `src/block/Attribute.cpp`, `src/block/BlockApi.cpp`, `src/format/Persistence.cpp` |
| `nscad/src/internal/attribute_persistence.hpp` | 3 | `src/format/AttributePersistence.cpp`, `src/format/Persistence.cpp`, `src/format/PersistenceEntity.cpp` |
| `nscad/src/internal/edit_guards.hpp` | 3 | `src/edit/EditFillet.cpp`, `src/edit/EditOffset.cpp`, `src/edit/EditTrim.cpp` |
| `nscad/src/internal/edit_internal.hpp` | 3 | `src/edit/EditFillet.cpp`, `src/edit/EditOffset.cpp`, `src/edit/EditTrim.cpp` |
| `nscad/src/math/TrigPayneHanek.hpp` | 3 | `src/geometry/Geometry.cpp`, `src/internal/angle_reduce.hpp`, `src/math/TrigSinCos.cpp` |
| `nscad/include/nscad/persistence.hpp` | 2 | `include/kernel.h`, `src/format/Persistence.cpp` |
| `nscad/include/nscad/polygon_slice.hpp` | 2 | `include/kernel.h`, `src/polygon/PolygonSlice.cpp` |
| `nscad/include/nscad/simplify.hpp` | 2 | `include/kernel.h`, `src/polygon/Simplify.cpp` |
| `nscad/include/nscad/snap_engine.hpp` | 2 | `include/kernel.h`, `src/snap/SnapEngine.cpp` |
| `nscad/src/internal/block_resolve.hpp` | 2 | `src/block/BlockMath.cpp`, `src/block/BlockResolve.cpp` |
| `nscad/src/internal/exact_orient.hpp` | 2 | `src/internal/exact_crossing.hpp`, `src/polygon/OffsetRingsCheck.cpp` |
| `nscad/src/internal/offset_construction.hpp` | 2 | `src/polygon/OffsetRings.cpp`, `src/polygon/OffsetRingsCheck.cpp` |
| `nscad/src/internal/persistence_entities.hpp` | 2 | `src/format/Persistence.cpp`, `src/format/PersistenceEntity.cpp` |
| `nscad/src/internal/semantic_persistence.hpp` | 2 | `src/format/Persistence.cpp`, `src/format/PersistenceEntity.cpp` |
| `nscad/include/nscad/policy.hpp` | 1 | `include/kernel.h` |
| `nscad/include/nscad/version.hpp (generated)` | 1 | `include/nscad/geometry.hpp` |
| `nscad/src/internal/exact_crossing.hpp` | 1 | `src/boolean/PolygonBoolean.cpp` |
| `nscad/src/internal/partial_bulge.hpp` | 1 | `src/edit/EditTrim.cpp` |
