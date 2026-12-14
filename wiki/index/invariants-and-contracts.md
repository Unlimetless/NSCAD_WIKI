---
type: index
title: "Invariants and Contracts Matrix (Invariants & Contracts)"
description: "Mathematical invariants of the NSCAD kernel documented in code, pre/post-conditions, tolerance bindings and contract tests."
resource: "nscad/include/nscad/policy.hpp"
tags: [invariants, contracts, math, tolerances, index]
authored_by: "setup"
created: "2026-12-07"
updated: "2026-12-13"
source_commit: "e84897a"
human_approved: false
---

# Invariants and Contracts Matrix (`invariants-and-contracts`)

Parent: [Main Index](../../index.md) | Related: [Tolerance Map](tolerance-map.md), [Math Call Sites Map](math-callsites.md), [Call Graph](call-graph.md)

This table maps the **numeric and topological invariants documented in code** that must not be silently broken when a change is made to the kernel to the relevant symbol, source line and contract test.

| Invariant / Contract | Rule and Mathematical Bound | Enforcing Symbol & Source | Related Test / Verification |
|---|---|---|---|
| **Coordinate Envelope (`MAX_COORDINATE`)** | All finite coordinates stay in the range `\|x\| <= 1e8`, `\|y\| <= 1e8`; at magnitude $10^8$, 1 ULP $= 2^{-26} < \text{GEOMETRIC\_EPS}$ (`1e-6`). | `policy::MAX_COORDINATE` (`nscad/include/nscad/policy.hpp:17`) | `nscad/tests/geometry/concave_ortho_real_scale_boolean.cpp`, `nscad/tests/geometry/concave_ortho_real_scale_offset.cpp` |
| **Never Return a Wrong Result** | In edge/singular cases partial or erroneous geometry is not returned; an empty polygon/list or a `KernelError` is returned. | `polygon_boolean` (`nscad/include/nscad/polygon_boolean.hpp:82`), `offset_rings` (`nscad/include/nscad/offset_rings.hpp:70`) | `nscad/tests/geometry/boolean_regularized_contracts.cpp` |
| **Deterministic Trigonometry (`<= 1 ULP`)** | All transcendental functions use the internal `fdlibm` core; for `sin`/`cos`/`sincos`/`tan`, `\|x\| <= 2^20`, quiet NaN outside; stored large angles go through Payne-Hanek reduction via `sincos_reduced` (no `fmod`). | `nscad::kernel::math` (`nscad/include/nscad/math.hpp:11-84`), `detail::sincos_reduced` (`nscad/src/math/TrigSinCos.cpp:135`), `detail::reduce_large_angle` (`nscad/src/internal/angle_reduce.hpp:33`) | `nscad/tests/test_math_trig.cpp`, `nscad/tests/test_math_inverse.cpp`, `nscad/tests/test_determinism_audit.cpp` |
| **FMA Contraction Disabled** | For bit-identical results across platforms, `-ffp-contract=off` (`/fp:precise`) and `STDC FP_CONTRACT OFF` are applied. | `CMakeLists.txt` (`nscad/CMakeLists.txt:1048`), `TrigSinCos.cpp` (`nscad/src/math/TrigSinCos.cpp:1-5`) | `nscad/tests/test_determinism_corpus.cpp` |
| **Exact Orientation & Crossing (`exact_range_ok`)** | `orient_sign` and `exact_proper_crossing` are exact in the region where all finite coordinates are `<= MAX_COORDINATE` and nonzero ones are `>= 2^-400`; the return value of `orient_sign` is only `-1`, `0`, `+1` (debug `exact_range_ok` assert). | `detail::exact::orient_sign` (`nscad/src/internal/exact_orient.hpp:71`), `exact_range_ok` (`nscad/src/internal/exact_orient.hpp:59`) | `nscad/tests/internal/exact_predicates.cpp`, `nscad/tests/tolerance/boolean_chain_distance.cpp` |
| **Single Coincidence Predicate (`PolygonBoolean`)** | The node merge distance deviates from the input vertices by at most `GEOMETRIC_EPS`; no two nodes can be within `GEOMETRIC_EPS` of each other. | `polygon_boolean` (`nscad/src/boolean/PolygonBoolean.cpp:87-90`, `nscad/src/boolean/PolygonBoolean.cpp:1835`) | `nscad/tests/boolean/coincidence_predicate_contract.cpp`, `nscad/tests/boolean/eps_boundary_contract.cpp` |
| **`Region` Orientation Convention** | The outer boundary (`outer`) is counter-clockwise (**CCW**), the holes (`holes`) are clockwise (**CW**). | `Region` (`nscad/include/nscad/region.hpp:17`), `ensure_winding` (`nscad/include/nscad/region.hpp:54`) | `nscad/tests/geometry/region_basics.cpp` |
| **`offset_rings` Clearance Guarantee** | The output of the provisional boolean chain is verified with `OffsetRingsCheck`; each ring is `>= \|distance\| - GEOMETRIC_EPS` away from the source edges and their interiors stay disjoint. | `offset_rings` (`nscad/include/nscad/offset_rings.hpp:40-60`), `check_offset_rings` (`nscad/src/polygon/OffsetRingsCheck.cpp:339`) | `nscad/tests/geometry/offset_rings.cpp`, `nscad/tools/fuzz_polygon_invariant.cpp` |
| **Safe `float -> int` Conversions** | To prevent raw float-to-int UB, conversions are limited by `MAX_SAFE_INTEGRAL` ($2^{53}$) and `MAX_SIZE_FROM_DOUBLE`. | `checked_floor_to_int64` (`nscad/include/nscad/policy.hpp:148`), `checked_floor_to_size` (`nscad/include/nscad/policy.hpp:186`) | `nscad/tests/test_r420_size_conversion.cpp` |
| **Strong Mutation & Undo Budget** | `CadDatabase` mutations do not change the document on error; `UndoStack` is limited to at most `MAX_DEPTH = 100` and `MAX_UNDO_BYTES = 256 MiB`. | `CadDatabase` (`nscad/include/nscad/database.hpp:39`), `UndoStack` (`nscad/include/nscad/undo_stack.hpp:30-48`) | `nscad/tests/atomicity/edit_all_or_nothing.cpp` |
| **Scaled Parameter Tolerance** | The segment parameter $t \in [0, 1]$ is multiplied by the physical length ($t \cdot L$) and compared with `GEOMETRIC_EPS`; for arcs, `r=0` -> `+Inf`, invalid radius -> `quiet_NaN`, for finite `r>0` `max(ANGLE_ABS, GEOMETRIC_EPS / r)`. | `detail::param_inside` (`nscad/src/internal/tolerance.hpp:18`), `detail::arc_angle_tol` (`nscad/src/internal/tolerance.hpp:48`) | `nscad/tests/internal/exact_predicates.cpp`, `nscad/tests/tolerance/concave_ortho_near_tolerance.cpp` |
| **Double ID and JSON Safety** | `MAX_ENTITY_ID = 2^53 - 1`, `MAX_JSON_DEPTH = 128`, `MAX_DOCUMENT_BYTES = 256 MiB`, `MAX_JSON_VALUES = 4M`. | `policy::MAX_ENTITY_ID` (`nscad/include/nscad/policy.hpp:224`), `policy::MAX_JSON_DEPTH` (`nscad/include/nscad/policy.hpp:207`) | `nscad/tools/fuzz_json_mutation.cpp`, `nscad/tests/persistence/` |
