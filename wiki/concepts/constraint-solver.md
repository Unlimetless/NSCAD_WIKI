---
type: concept
title: "Closed-Form 2D Geometric Constraint Solver"
description: "ConstraintSolver that atomically solves Coincident, Horizontal, Vertical, Parallel, Perpendicular and FixedDistance constraints."
resource: "nscad/include/nscad/constraint.hpp"
tags: [concept, constraint, solver, geometry]
authored_by: "setup"
created: "2026-12-07"
updated: "2026-12-30"
source_commit: "002b303"
human_approved: false
---

<!-- LIVE-REFS-COMMIT: 002b303 -->
# Closed-Form 2D Geometric Constraint Solver

Parent: [Main Index](../../index.md) | Module: [mod-constraint](../sources/mod-constraint.md), [mod-database](../sources/mod-database.md)

## Summary

Instead of iterative numerical optimization, `ConstraintSolver` solves the 6 geometric constraint types (`Coincident`, `Horizontal`, `Vertical`, `Parallel`, `Perpendicular`, `FixedDistance`) in closed form (`nscad/include/nscad/constraint.hpp:17-24`).

## Main Claims

- `ConstraintSolver` holds no database pointer; the target `CadDatabase` is given only in the `solve(CadDatabase& db)` call (`nscad/include/nscad/constraint.hpp:63-65`, `nscad/include/nscad/constraint.hpp:92`).
- `ConstraintSolver::add` rejects a negative/non-finite distance, a non-finite anchor/target point or an unknown constraint type (`nscad/include/nscad/constraint.hpp:67-71`).
- `solve(db)` applies all mutations through `CadDatabase::update_entity` and, on error, leaves the document and the constraints completely unchanged (`nscad/include/nscad/constraint.hpp:87-92`).
- The constraint count is subject to the `policy::MAX_CONSTRAINTS = policy::MAX_ENTITIES` ($10^6$) limit (`nscad/include/nscad/limits.hpp:64`).

## Related Modules and Entities

- Modules: [mod-constraint](../sources/mod-constraint.md), [mod-database](../sources/mod-database.md)
- Entities: [cad-database.md](../entities/cad-database.md), [cad-entity.md](../entities/cad-entity.md), [point2d.md](../entities/point2d.md)

## Synthesis

- Making the `Constraint::target_point` field a `std::optional<Point2D>` allows the world origin `{0, 0}` target to be distinguished from the "no target specified" state (`nscad/include/nscad/constraint.hpp:52-55`).
