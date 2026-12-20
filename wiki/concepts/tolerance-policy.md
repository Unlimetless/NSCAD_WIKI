---
type: concept
title: "Tolerance Policy and Numeric Contract"
description: "policy.hpp constants (MAX_COORDINATE=1e8, GEOMETRIC_EPS=1e-6), ULP analysis and internal/tolerance.hpp scaled rules."
resource: "nscad/include/nscad/policy.hpp"
tags: [concept, tolerance, floating-point, policy]
authored_by: "setup"
created: "2026-12-07"
updated: "2026-12-20"
source_commit: "0a2ff18"
human_approved: false
---

# Tolerance Policy and Numeric Contract

Parent: [Main Index](../../index.md) | Map: [tolerance-map.md](../index/tolerance-map.md) | Module: [mod-policy](../sources/mod-policy.md), [mod-internal](../sources/mod-internal.md)

## Summary

The NSCAD kernel forbids magic numeric thresholds; all constant tolerances are collected in `policy.hpp`, and the scaled thresholds that depend on segment length and arc radius are collected in `src/internal/tolerance.hpp`.

## Main Claims

- The coordinate envelope is defined as `policy::MAX_COORDINATE = 1e8`; in the range $10^8 \in [2^{26}, 2^{27})$, 1 ULP $= 2^{-26} \approx 1.49 \times 10^{-8}$, which is below `policy::GEOMETRIC_EPS` ($10^{-6}$) (`nscad/include/nscad/policy.hpp:17`, `nscad/include/nscad/policy.hpp:26`).
- While the angular resolution is `ANGLE_EPS = 1e-9`, for large-radius arcs the lower bound is derived as `ANGLE_ABS = GEOMETRIC_EPS / MAX_COORDINATE` ($10^{-14}$) (`nscad/include/nscad/policy.hpp:27-32`).
- Parallelism is set by `PARALLEL_REL_TOL = 1e-7`, the collapsed-edge square by `MIN_LEN_SQ = 1e-12`, the dimensionless matrix singularity factor by `DET_EPS = 1e-12` (for `Transform2D::is_invertible`, `abs(det) > DET_EPS * scale * scale`, not an absolute determinant floor), the polygon area by `AREA_EPS = 1e-5`, the clipping denominator by `DENOM_EPS = 1e-15` and the underflow by `UNDERFLOW_EPS = 1e-300` (`nscad/include/nscad/policy.hpp:33-43`).
- `src/internal/tolerance.hpp` applies the physical distance rule $t \cdot L$ (`param_inside`, `param_on_segment`, `same_param`) instead of a constant `1e-6` for the segment parameter $t \in [0, 1]$, and the formula `arc_angle_tol(r)` on arcs; an invalid radius returns `quiet_NaN` (`nscad/src/internal/tolerance.hpp:18-55`).
- The `MAX_SAFE_INTEGRAL = 2^53` (`9007199254740992.0`) and `MAX_SIZE_FROM_DOUBLE` limits prevent `double -> int` undefined behavior with `checked_floor_to_int64` and `checked_floor_to_size` (`nscad/include/nscad/policy.hpp:143-192`).

## Related Modules and Entities

- Modules: [mod-policy](../sources/mod-policy.md), [mod-internal](../sources/mod-internal.md), [mod-geometry](../sources/mod-geometry.md)
- Entities: [point2d.md](../entities/point2d.md), [bounds2d.md](../entities/bounds2d.md), [transform2d.md](../entities/transform2d.md)

## Synthesis

- The parametric segment checks (`param_inside`, `param_before_start`, `param_after_end`, `param_on_segment`, `same_param`) multiply the parameter difference by the segment length `len` and compare it with `policy::GEOMETRIC_EPS` (`nscad/src/internal/tolerance.hpp:17-39`); `Geometry::intersect_segments` uses `detail::param_on_segment` on both segment parameters (`nscad/src/geometry/Geometry.cpp:165-166`); the coordinate upper bound is defined as `policy::MAX_COORDINATE = 1e8` (`nscad/include/nscad/policy.hpp:17`).
