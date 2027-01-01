---
okf_version: "0.3"
title: "NSCAD 2D CAD Kernel - LLM Wiki Main Index"
description: "Google OKF-compliant compiled knowledge base and Clang AST code index for the NSCAD C++20 2D CAD geometric kernel."
---

# NSCAD 2D CAD Kernel - LLM Wiki Main Index

This root catalog lists all technical indexes, module source cards, C++ entities and concept pages with one-line summaries, following the **progressive disclosure** (*gradual unfolding*) principle.

- **Overview & CI Reference Note**: [overview.md](overview.md) - The wiki's purpose, reading order and a summary of the original `v1.1.0` CI quality gate.
- **Schema & Rules**: [AGENTS.md](AGENTS.md) - Three-layer architecture, Google OKF identity card and `Ingest`/`Query`/`Lint` rules.
- **Operation Log**: [log.md](log.md) - Change log kept under ISO 8601 (`## YYYY-MM-DD`) date headings.
- **Open Questions & Lint Report**: [open-questions.md](open-questions.md) - Unanswered questions and the deterministic linter output.
- **Engineering Lessons**: [lessons.md](lessons.md) - Phase 5: pure ASCII English lessons with immutable ids (`LES-<MOD>-NNN`), distilled from the verified findings in `audits/` and `actions/` (for audit/plan agents and AI training).
- **Query Tool**: `python3 scripts/query_index.py --impact <symbol>` (zero-token blast radius query over `wiki/_generated/codebase_index.json`).

---

## Technical Code Indexes (`wiki/index/`)

- [codebase-inventory.md](wiki/index/codebase-inventory.md) - `nscad/` file inventory, line counts, SHA-256 digests and `compiled`/`disabled_by_option`/`uncompiled` states.
- [symbol-index.md](wiki/index/symbol-index.md) - Types, policy constants and function/method declarations extracted with the Clang AST.
- [dependency-graph.md](wiki/index/dependency-graph.md) - Inter-module `#include` dependency graph, fan-out table and header fan-in ranking.
- [call-graph.md](wiki/index/call-graph.md) - Clang AST based function call graph summary and the core functions with the highest blast radius.
- [tolerance-map.md](wiki/index/tolerance-map.md) - 3-layer tolerance map (`precision.hpp`, `checked_cast.hpp`, `limits.hpp`, `internal/tolerance.hpp`, `internal/arc_angle.hpp`, local numeric thresholds).
- [math-callsites.md](wiki/index/math-callsites.md) - Deterministic `math::*`, `detail::exact::*`, `std::*` calls and floating-point risk points.
- [invariants-and-contracts.md](wiki/index/invariants-and-contracts.md) - Matrix of mathematical invariants documented in code, tolerance bindings and contract tests.
- [test-coverage-map.md](wiki/index/test-coverage-map.md) - AST based `Public API -> Direct Test & Fuzz` coverage map.

---

## Core Concepts (`wiki/concepts/`)

- [architecture-overview.md](wiki/concepts/architecture-overview.md) - Pure 2D design, zero external dependencies, `-fno-exceptions/-fno-rtti`, 29-header DAG and DoS protections.
- [tolerance-policy.md](wiki/concepts/tolerance-policy.md) - `precision.hpp` / `checked_cast.hpp` / `limits.hpp` (`policy.hpp` umbrella) constants (`MAX_COORDINATE=1e8`, `GEOMETRIC_EPS=1e-6`), ULP analysis and scaled tolerance rules.
- [deterministic-math.md](wiki/concepts/deterministic-math.md) - `fdlibm` based `nscad::kernel::math`, the `<= 1 ULP` contract, `-ffp-contract=off` and `reduce_large_angle`.
- [exact-predicates.md](wiki/concepts/exact-predicates.md) - Shewchuk adaptive expansion (`exact_orient`), `BigInt` (`exact_crossing`) and the `exact_range_ok` bound.
- [polygon-boolean-csg.md](wiki/concepts/polygon-boolean-csg.md) - Planar arrangement based 2D CSG (`Union`, `Intersection`, `Difference`, `Xor`) and `Region`.
- [polygon-offset-and-rings.md](wiki/concepts/polygon-offset-and-rings.md) - Single-ring mitered `offset()`, multi-ring temporary boolean `offset_rings()` and `OffsetRingsCheck`.
- [constraint-solver.md](wiki/concepts/constraint-solver.md) - Closed-form 2D geometric constraint solver (`ConstraintSolver`) and the atomic update contract.
- [cad-editing-and-spatial.md](wiki/concepts/cad-editing-and-spatial.md) - Trim/Fillet/Grip, `HatchEngine` and `SnapEngine` limits, R-Tree `SpatialIndex` and `UndoStack`.

---

## Multi-Module Entities (`wiki/entities/`)

<!-- AUTO-ENTITIES:START -->
- [point2d.md](wiki/entities/point2d.md) - `Point2D` (`struct`): referenced in 15 modules (`nscad/include/nscad/geometry.hpp:282`).
- [kernel-error.md](wiki/entities/kernel-error.md) - `KernelError` (`enum`): referenced in 14 modules (`nscad/include/nscad/geometry.hpp:47`).
- [cad-entity.md](wiki/entities/cad-entity.md) - `CadEntity` (`struct`): referenced in 13 modules (`nscad/include/nscad/entities.hpp:176`).
- [entity-type.md](wiki/entities/entity-type.md) - `EntityType` (`enum`): referenced in 11 modules (`nscad/include/nscad/entities.hpp:29`).
- [cad-database.md](wiki/entities/cad-database.md) - `CadDatabase` (`class`): referenced in 10 modules (`nscad/include/nscad/database.hpp:78`).
- [polygon2d.md](wiki/entities/polygon2d.md) - `Polygon2D` (`class`): referenced in 10 modules (`nscad/include/nscad/geometry.hpp:658`).
- [region.md](wiki/entities/region.md) - `Region` (`struct`): referenced in 10 modules (`nscad/include/nscad/region.hpp:18`).
- [dim-style.md](wiki/entities/dim-style.md) - `DimStyle` (`struct`): referenced in 9 modules (`nscad/include/nscad/dimensions.hpp:32`).
- [cad-block.md](wiki/entities/cad-block.md) - `CadBlock` (`struct`): referenced in 8 modules (`nscad/include/nscad/entities.hpp:496`).
- [hatch-kernel.md](wiki/entities/hatch-kernel.md) - `HatchKernel` (`struct`): referenced in 8 modules (`nscad/include/nscad/hatch.hpp:58`).
- [bounds2d.md](wiki/entities/bounds2d.md) - `Bounds2D` (`struct`): referenced in 7 modules (`nscad/include/nscad/geometry.hpp:367`).
- [cad-layer.md](wiki/entities/cad-layer.md) - `CadLayer` (`struct`): referenced in 7 modules (`nscad/include/nscad/entities.hpp:86`).
- [cad-linetype.md](wiki/entities/cad-linetype.md) - `CadLinetype` (`struct`): referenced in 7 modules (`nscad/include/nscad/styles.hpp:14`).
- [cad-text-style.md](wiki/entities/cad-text-style.md) - `CadTextStyle` (`struct`): referenced in 7 modules (`nscad/include/nscad/styles.hpp:22`).
- [constraint.md](wiki/entities/constraint.md) - `Constraint` (`struct`): referenced in 7 modules (`nscad/include/nscad/constraint.hpp:46`).
- [dimension-type.md](wiki/entities/dimension-type.md) - `DimensionType` (`enum`): referenced in 7 modules (`nscad/include/nscad/entities.hpp:63`).
- [delta-op.md](wiki/entities/delta-op.md) - `DeltaOp` (`enum`): referenced in 6 modules (`nscad/include/nscad/transaction.hpp:22`).
- [inverse-delta.md](wiki/entities/inverse-delta.md) - `InverseDelta` (`struct`): referenced in 6 modules (`nscad/include/nscad/transaction.hpp:38`).
- [ordinate-axis.md](wiki/entities/ordinate-axis.md) - `OrdinateAxis` (`enum`): referenced in 6 modules (`nscad/include/nscad/entities.hpp:72`).
- [semantic-field.md](wiki/entities/semantic-field.md) - `SemanticField` (`struct`): referenced in 6 modules (`nscad/include/nscad/semantic.hpp:29`).
- [text-halign.md](wiki/entities/text-halign.md) - `TextHAlign` (`enum`): referenced in 6 modules (`nscad/include/nscad/geometry.hpp:267`).
- [text-valign.md](wiki/entities/text-valign.md) - `TextVAlign` (`enum`): referenced in 6 modules (`nscad/include/nscad/geometry.hpp:273`).
- [attribute-value.md](wiki/entities/attribute-value.md) - `AttributeValue` (`struct`): referenced in 4 modules (`nscad/include/nscad/attribute.hpp:49`).
- [block-name-less.md](wiki/entities/block-name-less.md) - `BlockNameLess` (`struct`): referenced in 4 modules (`nscad/include/nscad/entities.hpp:556`).
- [constraint-solver.md](wiki/entities/constraint-solver.md) - `ConstraintSolver` (`class`): referenced in 4 modules (`nscad/include/nscad/constraint.hpp:61`).
- [selection-set.md](wiki/entities/selection-set.md) - `SelectionSet` (`class`): referenced in 4 modules (`nscad/include/nscad/selection.hpp:24`).
- [transaction-guard.md](wiki/entities/transaction-guard.md) - `TransactionGuard` (`class`): referenced in 4 modules (`nscad/include/nscad/transaction.hpp:97`).
- [attribute-def.md](wiki/entities/attribute-def.md) - `AttributeDef` (`struct`): referenced in 3 modules (`nscad/include/nscad/attribute.hpp:29`).
- [bulge-arc.md](wiki/entities/bulge-arc.md) - `BulgeArc` (`struct`): referenced in 3 modules (`nscad/include/nscad/geometry.hpp:401`).
- [grip-point.md](wiki/entities/grip-point.md) - `GripPoint` (`struct`): referenced in 3 modules (`nscad/include/nscad/grip.hpp:42`).
- [hatch-rule.md](wiki/entities/hatch-rule.md) - `HatchRule` (`enum`): referenced in 3 modules (`nscad/include/nscad/hatch.hpp:21`).
- [transform2d.md](wiki/entities/transform2d.md) - `Transform2D` (`class`): referenced in 3 modules (`nscad/include/nscad/transform2d.hpp:27`).
- [bulge-kind.md](wiki/entities/bulge-kind.md) - `BulgeKind` (`enum`): referenced in 2 modules (`nscad/include/nscad/geometry.hpp:416`).
- [constraint-kind.md](wiki/entities/constraint-kind.md) - `ConstraintKind` (`enum`): referenced in 2 modules (`nscad/include/nscad/constraint.hpp:17`).
- [dimension-geometry.md](wiki/entities/dimension-geometry.md) - `DimensionGeometry` (`struct`): referenced in 2 modules (`nscad/include/nscad/dimensions.hpp:57`).
- [pattern-table.md](wiki/entities/pattern-table.md) - `PatternTable` (`class`): referenced in 2 modules (`nscad/include/nscad/hatch.hpp:94`).
- [poly-bool-result.md](wiki/entities/poly-bool-result.md) - `PolyBoolResult` (`struct`): referenced in 2 modules (`nscad/include/nscad/polygon_boolean.hpp:26`).
- [polygon-bool-op.md](wiki/entities/polygon-bool-op.md) - `PolygonBoolOp` (`enum`): referenced in 2 modules (`nscad/include/nscad/polygon_boolean.hpp:13`).
- [resolve-budget.md](wiki/entities/resolve-budget.md) - `ResolveBudget` (`struct`): referenced in 2 modules (`nscad/include/nscad/geometry.hpp:33`).
- [semantic-kind.md](wiki/entities/semantic-kind.md) - `SemanticKind` (`enum`): referenced in 2 modules (`nscad/include/nscad/semantic.hpp:12`).
- [semantic-value.md](wiki/entities/semantic-value.md) - `SemanticValue` (`struct`): referenced in 2 modules (`nscad/include/nscad/semantic.hpp:20`).
- [spatial-index.md](wiki/entities/spatial-index.md) - `SpatialIndex` (`class`): referenced in 2 modules (`nscad/include/nscad/spatial_index.hpp:16`).
- [undo-stack.md](wiki/entities/undo-stack.md) - `UndoStack` (`class`): referenced in 2 modules (`nscad/include/nscad/undo_stack.hpp:28`).
<!-- AUTO-ENTITIES:END -->

---

## Module Source Cards (`wiki/sources/mod-*.md`)

- [mod-policy.md](wiki/sources/mod-policy.md) - Central numeric contract (`precision.hpp`, `checked_cast.hpp`, `limits.hpp`, `policy.hpp` umbrella) and the `kernel.h` umbrella header.
- [mod-math.md](wiki/sources/mod-math.md) - Deterministic trigonometry, inverse trigonometry and `hypot` (`fdlibm`).
- [mod-geometry.md](wiki/sources/mod-geometry.md) - `Point2D`, `Bounds2D`, `Geometry`, `Polygon2D`, `KernelError` and `Transform2D`.
- [mod-polygon.md](wiki/sources/mod-polygon.md) - `Region`, `PolygonOffset`, `OffsetRings`, `OffsetRingsCheck`, `PolygonSlice`, `PolygonValidate`, `Simplify`.
- [mod-boolean.md](wiki/sources/mod-boolean.md) - Analytic 2D CSG (`PolygonBoolean.cpp`).
- [mod-edit.md](wiki/sources/mod-edit.md) - `EditTrim`, `EditOffset`, `EditFillet` and `Grip`.
- [mod-constraint.md](wiki/sources/mod-constraint.md) - Closed-form 2D `ConstraintSolver`.
- [mod-hatch.md](wiki/sources/mod-hatch.md) - `HatchEngine` and `HatchLoops`.
- [mod-snap.md](wiki/sources/mod-snap.md) - `SnapEngine` (OSNAP, intersection double limit, tangent/perpendicular).
- [mod-selection.md](wiki/sources/mod-selection.md) - `SelectionSet` and R-Tree `SpatialIndex`.
- [mod-dimension.md](wiki/sources/mod-dimension.md) - Aligned, radius, diameter, angular and ordinate dimensioning.
- [mod-block.md](wiki/sources/mod-block.md) - Block definitions, resolution (`BlockResolve`), transformation (`BlockMath`) and `Attribute`.
- [mod-text.md](wiki/sources/mod-text.md) - `Leader` and `MText` layout.
- [mod-database.md](wiki/sources/mod-database.md) - `CadDatabase` CRUD, layers, draw order, validation, limits and semantic fields.
- [mod-tables.md](wiki/sources/mod-tables.md) - Linetype, text and dimension style tables.
- [mod-undo.md](wiki/sources/mod-undo.md) - Reverse-delta `Transaction` and bounded `UndoStack`.
- [mod-format.md](wiki/sources/mod-format.md) - `.nscad` streaming JSON persistence and schema validation.
- [mod-internal.md](wiki/sources/mod-internal.md) - `exact_orient`, `exact_crossing`, `tolerance`, `angle_reduce`, `json_dom` and `refint` internal headers.

---

## Raw Sources & Synthesis Notes

- [raw/README.md](raw/README.md) - Immutable external article, note and attachment layer (Layer 1).
- [wiki/notes/README.md](wiki/notes/README.md) - Folder where multi-page query syntheses are saved.
