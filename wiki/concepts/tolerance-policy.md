---
type: concept
title: "Tolerance Policy and Numeric Contract"
description: "Central policy headers (precision.hpp, checked_cast.hpp, limits.hpp; MAX_COORDINATE=1e8, GEOMETRIC_EPS=1e-6), ULP analysis and internal/tolerance.hpp scaled rules."
resource: "nscad/include/nscad/precision.hpp"
tags: [concept, tolerance, floating-point, policy]
authored_by: "setup"
created: "2026-12-07"
updated: "2026-12-30"
source_commit: "002b303"
human_approved: false
---

<!-- LIVE-REFS-COMMIT: 002b303 -->
# Tolerance Policy and Numeric Contract

Parent: [Main Index](../../index.md) | Map: [tolerance-map.md](../index/tolerance-map.md) | Module: [mod-policy](../sources/mod-policy.md), [mod-internal](../sources/mod-internal.md)

## Summary

The NSCAD kernel forbids magic numeric thresholds; central policy constants are split by responsibility across `precision.hpp` (numeric tolerances and helpers), `checked_cast.hpp` (safe float-to-integral conversions), and `limits.hpp` (DoS and resource caps), re-exported through the `policy.hpp` compatibility umbrella; domain constants live in their owning headers (`SpatialIndex::AREA_EPS`, `MText::TEXT_WIDTH_FACTOR`, `dimensions.hpp`), and scale-sensitive helpers live in `src/internal/tolerance.hpp` and `src/internal/arc_angle.hpp`.

## Main Claims

- The coordinate envelope is defined as `policy::MAX_COORDINATE = 1e8`; in the range $10^8 \in [2^{26}, 2^{27})$, 1 ULP $= 2^{-26} \approx 1.49 \times 10^{-8}$, which is below `policy::GEOMETRIC_EPS` ($10^{-6}$) (`nscad/include/nscad/precision.hpp:26`, `nscad/include/nscad/precision.hpp:31`).
- While the angular resolution is `ANGLE_EPS = 1e-9`, for large-radius arcs the lower bound is derived as `ANGLE_ABS = GEOMETRIC_EPS / MAX_COORDINATE` ($10^{-14}$) (`nscad/include/nscad/precision.hpp:33-37`).
- Parallelism is set by `PARALLEL_REL_TOL = 1e-7`, general relative comparisons by `REL_TOL = 1e-7`, insert scale floor by `SCALE_EPS = 1e-6`, drawing-scale clearance slack by `CLEARANCE_SLACK = 1e-9`, the collapsed-edge and polygon-area floor by `MIN_LEN_SQ = 1e-12`, the dimensionless matrix singularity factor by `DET_EPS = 1e-12` (for `Transform2D::is_invertible`, `abs(det) > DET_EPS * scale * scale`, not an absolute determinant floor), the clipping denominator by `DENOM_EPS = 1e-15`, the underflow guard by `UNDERFLOW_EPS = 1e-300`, and the R-tree bounding-box enlargement tie-breaker by `SpatialIndex::AREA_EPS = 1e-5` (`nscad/include/nscad/precision.hpp:42-70`, `nscad/include/nscad/spatial_index.hpp:21`).
- `src/internal/tolerance.hpp` applies the physical distance rule $t \cdot L$ (`param_inside`, `param_on_segment`, `same_param`) instead of a constant `1e-6` for the segment parameter $t \in [0, 1]$, and the formula `arc_angle_tol(r)` on arcs; an invalid radius returns `quiet_NaN` (`nscad/src/internal/tolerance.hpp:24-62`).
- The `MAX_SAFE_INTEGRAL = 2^53` (`9007199254740992.0`) and `MAX_SIZE_FROM_DOUBLE` limits prevent `double -> int` undefined behavior with `checked_floor_to_int64` and `checked_floor_to_size` (`nscad/include/nscad/checked_cast.hpp:26-76`).

## Related Modules and Entities

- Modules: [mod-policy](../sources/mod-policy.md), [mod-internal](../sources/mod-internal.md), [mod-geometry](../sources/mod-geometry.md)
- Entities: [point2d.md](../entities/point2d.md), [bounds2d.md](../entities/bounds2d.md), [transform2d.md](../entities/transform2d.md)

## Synthesis

- The parametric segment checks (`param_inside`, `param_before_start`, `param_after_end`, `param_on_segment`, `same_param`) multiply the parameter difference by the segment length `len` and compare it with `policy::GEOMETRIC_EPS` (`nscad/src/internal/tolerance.hpp:23-45`); `Geometry::intersect_segments` uses `detail::param_on_segment` on both segment parameters (`nscad/src/geometry/Geometry.cpp:200`); the coordinate upper bound is defined as `policy::MAX_COORDINATE = 1e8` (`nscad/include/nscad/precision.hpp:26`).
