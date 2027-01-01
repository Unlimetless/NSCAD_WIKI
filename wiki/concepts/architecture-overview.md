---
type: concept
title: "NSCAD Architecture Overview"
description: "Pure 2D design, zero external dependencies, -fno-exceptions/-fno-rtti, 29-header DAG and DoS protections."
resource: "nscad/README.md"
tags: [concept, architecture, c++20, dag, nscad]
authored_by: "setup"
created: "2026-12-07"
updated: "2026-12-30"
source_commit: "002b303"
human_approved: false
---

<!-- LIVE-REFS-COMMIT: 002b303 -->
# NSCAD Architecture Overview

Parent: [Main Index](../../index.md) | Overview: [overview.md](../../overview.md) | Dependency Graph: [dependency-graph.md](../index/dependency-graph.md)

## Summary

NSCAD (`nscad::kernel`) is a deterministic 2D planar CAD geometric kernel that runs with zero external dependencies beyond the C++20 standard library and uses neither exceptions nor RTTI (`nscad/README.md:3-5`, `nscad/README.md:38-40`).

## Main Claims

- The kernel models only 2D points, curves and regions in a single plane; it contains no 3D solids or scene graph (`nscad/README.md:34-36`).
- `CMakeLists.txt` has no third-party `find_package` dependency and builds by default with `-fno-exceptions -fno-rtti` (`/EHs-c- /GR-`) (`nscad/README.md:38-40`, `nscad/CMakeLists.txt:126-127`).
- All failures are reported through [KernelError](../entities/kernel-error.md) (`nscad/include/nscad/geometry.hpp:47`) or `CadDatabase::last_error()` instead of exceptions (`nscad/include/nscad/database.hpp:37-39`).
- The kernel is domain-neutral and contains no application terms (`nscad/README.md:42-44`); this rule is enforced by `nscad/tools/lint_domain_neutrality.sh:1`.
- Clients can compile independently with the `kernel.h` umbrella header or with any of the modular headers under `nscad/` (`nscad/README.md:123-161`, `nscad/include/kernel.h:1-15`).
- The document entity count is protected by `policy::MAX_ENTITIES = 1000000`, the block resolution depth by `policy::MAX_RESOLVE_DEPTH = 64` / `policy::DEFAULT_RESOLVE_BUDGET = 1'000'000` and the JSON depth by `policy::MAX_JSON_DEPTH = 128` (`nscad/include/nscad/limits.hpp:61`, `nscad/include/nscad/limits.hpp:129-130`, `nscad/include/nscad/limits.hpp:83`).

## Related Modules and Entities

- Modules: [mod-policy](../sources/mod-policy.md), [mod-database](../sources/mod-database.md), [mod-geometry](../sources/mod-geometry.md), [mod-format](../sources/mod-format.md)
- Entities: [cad-database.md](../entities/cad-database.md), [cad-entity.md](../entities/cad-entity.md), [kernel-error.md](../entities/kernel-error.md)

## Synthesis

- The main header include chain runs one way from leaf to top: `precision.hpp`, `checked_cast.hpp`, `limits.hpp` (`nscad/include/nscad/precision.hpp:15-16`, `nscad/include/nscad/checked_cast.hpp:7-9`, `nscad/include/nscad/limits.hpp:7-8`) and `styles.hpp` (`nscad/include/nscad/styles.hpp:6-8`) contain only the STL; the links go `geometry.hpp` -> `precision.hpp` + `limits.hpp` (`nscad/include/nscad/geometry.hpp:10-11`), `entities.hpp` -> `geometry.hpp` (`nscad/include/nscad/entities.hpp:7`), `database.hpp` -> `entities.hpp` (`nscad/include/nscad/database.hpp:7`) and `persistence.hpp` -> `database.hpp` (`nscad/include/nscad/persistence.hpp:6`).
