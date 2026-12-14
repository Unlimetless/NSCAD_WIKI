---
type: concept
title: "NSCAD Architecture Overview"
description: "Pure 2D design, zero external dependencies, -fno-exceptions/-fno-rtti, 28-header DAG and DoS protections."
resource: "nscad/README.md"
tags: [concept, architecture, c++20, dag, nscad]
authored_by: "setup"
created: "2026-12-07"
updated: "2026-12-07"
source_commit: "8b747d5"
human_approved: false
---

# NSCAD Architecture Overview

Parent: [Main Index](../../index.md) | Overview: [overview.md](../../overview.md) | Dependency Graph: [dependency-graph.md](../index/dependency-graph.md)

## Summary

NSCAD (`nscad::kernel`) is a deterministic 2D planar CAD geometric kernel that runs with zero external dependencies beyond the C++20 standard library and uses neither exceptions nor RTTI (`nscad/README.md:3-5`).

## Main Claims

- The kernel models only 2D points, curves and regions in a single plane; it contains no 3D solids or scene graph (`nscad/README.md:34-36`).
- `CMakeLists.txt` has no third-party `find_package` dependency and builds by default with `-fno-exceptions -fno-rtti` (`/EHs-c- /GR-`) (`nscad/README.md:38-40`, `nscad/CMakeLists.txt:126-127`).
- All failures are reported through [KernelError](../entities/kernel-error.md) (`nscad/include/nscad/geometry.hpp:58`) or `CadDatabase::last_error()` instead of exceptions (`nscad/include/nscad/database.hpp:36-38`).
- The kernel is domain-neutral and contains no application terms (`nscad/README.md:42-44`); this rule is enforced by `nscad/tools/lint_domain_neutrality.sh:1`.
- Clients can compile independently with the `kernel.h` umbrella header or with any of the modular headers under `nscad/` (`nscad/README.md:82-110`, `nscad/include/kernel.h:1-14`).
- The document entity count is protected by `policy::MAX_ENTITIES = 1000000`, the block resolution depth by `MAX_RESOLVE_DEPTH = 64` / `DEFAULT_RESOLVE_BUDGET = 1'000'000` and the JSON depth by `MAX_JSON_DEPTH = 128` (`nscad/include/nscad/policy.hpp:101`, `nscad/include/nscad/geometry.hpp:41-42`, `nscad/include/nscad/policy.hpp:207`).

## Related Modules and Entities

- Modules: [mod-policy](../sources/mod-policy.md), [mod-database](../sources/mod-database.md), [mod-geometry](../sources/mod-geometry.md), [mod-format](../sources/mod-format.md)
- Entities: [cad-database.md](../entities/cad-database.md), [cad-entity.md](../entities/cad-entity.md), [kernel-error.md](../entities/kernel-error.md)

## Synthesis

- The main header include chain runs one way from leaf to top: `policy.hpp` (`nscad/include/nscad/policy.hpp:5-7`) and `styles.hpp` (`nscad/include/nscad/styles.hpp:6-8`) contain only the STL; the links go `geometry.hpp` -> `policy.hpp` (`nscad/include/nscad/geometry.hpp:11`), `entities.hpp` -> `geometry.hpp` (`nscad/include/nscad/entities.hpp:7`), `database.hpp` -> `entities.hpp` (`nscad/include/nscad/database.hpp:7`) and `persistence.hpp` -> `database.hpp` (`nscad/include/nscad/persistence.hpp:6`).
