---
type: source
title: "Module: constraint (Closed-Form Geometric Constraint Solver)"
description: "Closed-form 2D geometric constraint solver. (2 files, 681 LOC)."
resource: "nscad/include/nscad/constraint.hpp"
tags: [module, constraint, nscad]
authored_by: "build_index.py"
created: "2026-12-20"
updated: "2026-12-20"
source_commit: "8fc33c5"
human_approved: false
---

<!-- AUTO-GENERATED:START -->
# Module Source Card: `constraint` - Closed-Form Geometric Constraint Solver

Parent: [Main Index](../../index.md) | Inventory: [codebase-inventory.md](../index/codebase-inventory.md) | Call Graph: [call-graph.md](../index/call-graph.md)

## Summary

Closed-form 2D geometric constraint solver.

## File & Symbol Inventory

- **Total Files**: 2 (`include/`: 1, `src/`: 1), total **681** LOC (`nscad/include/nscad/constraint.hpp:1`).
- **Depends On Modules**: [database](mod-database.md), [geometry](mod-geometry.md), [internal](mod-internal.md), [policy](mod-policy.md)
- **Used By Modules**: [database](mod-database.md), [undo](mod-undo.md)

| Layer | File | Lines | SHA-256 |
|---|---|---|---|
| `include` | `nscad/include/nscad/constraint.hpp` | 115 | `479c5b06d61f4666d1ca4668d540fb0ed498adca21d43df98a9a26f32a0c0e1a` |
| `src` | `nscad/src/constraint/Constraint.cpp` | 566 | `42c9a3a6c0dde7ac1207f9e57c04dc5d3c67452986a61a6e7a89c067818d3053` |

## Main Claims

- `struct` `nscad::kernel::Constraint` type is defined in this module (`nscad/include/nscad/constraint.hpp:46`).
- `enum` `nscad::kernel::ConstraintAnchor` type is defined in this module (`nscad/include/nscad/constraint.hpp:39`).
- `enum` `nscad::kernel::ConstraintKind` type is defined in this module (`nscad/include/nscad/constraint.hpp:17`).
- `class` `nscad::kernel::ConstraintSolver` type is defined in this module (`nscad/include/nscad/constraint.hpp:61`).
- `nscad::kernel::ConstraintSolver::constraints` API entry (`nscad/include/nscad/constraint.hpp:107`) 7 direct callers / 31 transitive (including direct) and 1 direct tests.
- `nscad::kernel::ConstraintSolver::clear` API entry (`nscad/include/nscad/constraint.hpp:95`) 2 direct callers / 2 transitive (including direct) and 1 direct tests.
- `nscad::kernel::ConstraintSolver::ConstraintSolver` API entry (`nscad/include/nscad/constraint.hpp:65`) 0 direct callers / 0 transitive (including direct) and 0 direct tests.
- `nscad::kernel::to_string` API entry (`nscad/include/nscad/constraint.hpp:26`) 2 direct callers / 9 transitive (including direct) and 0 direct tests.
- `nscad::kernel::ConstraintSolver::constraints` API entry (`nscad/include/nscad/constraint.hpp:104`) 2 direct callers / 8 transitive (including direct) and 3 direct tests.
- `nscad::kernel::ConstraintSolver::size` API entry (`nscad/include/nscad/constraint.hpp:98`) 2 direct callers / 2 transitive (including direct) and 9 direct tests.
- `nscad::kernel::ConstraintSolver::empty` API entry (`nscad/include/nscad/constraint.hpp:101`) 0 direct callers / 0 transitive (including direct) and 2 direct tests.
- The module uses the `policy::GEOMETRIC_EPS` constant at 6 points (e.g. `nscad/src/constraint/Constraint.cpp:132`).
- The module uses the `policy::MAX_CONSTRAINTS` constant at 1 points (e.g. `nscad/src/constraint/Constraint.cpp:529`).
- The module uses the `policy::MIN_LEN_SQ` constant at 10 points (e.g. `nscad/src/constraint/Constraint.cpp:127`).

## Direct AST Test Coverage

- `nscad/tests/atomicity/constraint_solve_all_or_nothing.cpp`
- `nscad/tests/atomicity/solve.cpp`
- `nscad/tests/atomicity/transaction.cpp`
- `nscad/tests/atomicity/transaction_characterization.cpp`
- `nscad/tests/atomicity/undo_constraint_table.cpp`
- `nscad/tests/geometry/constraint_solver.cpp`
- `nscad/tests/input_gate/semantic_field.cpp`
- `nscad/tests/persistence/constraint_table.cpp`
- `nscad/tests/persistence/load_contract.cpp`
- `nscad/tests/refint/constraint.cpp`

## Related Entities and Concepts

- **Concepts**: [constraint-solver](../concepts/constraint-solver.md), [tolerance-policy](../concepts/tolerance-policy.md)
- **Entities**: [CadBlock](../entities/cad-block.md), [CadDatabase](../entities/cad-database.md), [CadEntity](../entities/cad-entity.md), [CadLayer](../entities/cad-layer.md), [CadLinetype](../entities/cad-linetype.md), [CadTextStyle](../entities/cad-text-style.md), [Constraint](../entities/constraint.md), [ConstraintKind](../entities/constraint-kind.md), [ConstraintSolver](../entities/constraint-solver.md), [DeltaOp](../entities/delta-op.md), [DimStyle](../entities/dim-style.md), [EntityType](../entities/entity-type.md), [InverseDelta](../entities/inverse-delta.md), [KernelError](../entities/kernel-error.md), [Point2D](../entities/point2d.md), [TransactionGuard](../entities/transaction-guard.md)

<!-- AUTO-GENERATED:END -->

## Synthesis

*(No manual synthesis note yet.)*
