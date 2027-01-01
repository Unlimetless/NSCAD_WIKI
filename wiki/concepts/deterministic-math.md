---
type: concept
title: "Deterministic Math Engine (fdlibm)"
description: "Bit-identical trigonometry within <= 1 ULP without platform libm calls, hypot and the large-angle reduction architecture."
resource: "nscad/include/nscad/math.hpp"
tags: [concept, math, determinism, fdlibm, ieee754]
authored_by: "setup"
created: "2026-12-07"
updated: "2026-12-30"
source_commit: "002b303"
human_approved: false
---

<!-- LIVE-REFS-COMMIT: 002b303 -->
# Deterministic Math Engine (`nscad::kernel::math`)

Parent: [Main Index](../../index.md) | Call Map: [math-callsites.md](../index/math-callsites.md) | Module: [mod-math](../sources/mod-math.md)

## Summary

To produce bit-identical results on Linux, macOS, Windows and WebAssembly targets, NSCAD uses its own `fdlibm` based `nscad::kernel::math` core instead of the platform `libm` transcendental functions (`nscad/README.md:111-119`).

## Main Claims

- The functions `math::sin`, `math::cos`, `math::sincos` and `math::tan` have a `<= 1 ULP` accuracy contract in the range `|x| <= 2^20` (`1048576.0`) and return quiet `NaN` outside the range (`nscad/include/nscad/math.hpp:8-54`).
- `math::sin_deg`, `math::cos_deg` and `math::sincos_deg` work in the range `|deg| <= 1.0e9` and produce exact results at multiples of $90^\circ$ (`nscad/include/nscad/math.hpp:32-48`).
- `math::atan`, `math::atan2` and `math::hypot` provide `<= 1 ULP` accuracy on all finite pairs; `math::asin` and `math::acos` return quiet `NaN` for values outside `|x| <= 1.0` (`nscad/include/nscad/math.hpp:56-84`).
- FMA contraction is disabled with `-ffp-contract=off` on GNU/Clang, `/fp:precise` on MSVC and the `STDC FP_CONTRACT OFF` / `fp_contract(off)` pragmas at the top of `src/math/*.cpp` (`nscad/src/math/TrigSinCos.cpp:1-5`, `nscad/CMakeLists.txt:420`).
- Internal call sites that evaluate stored angles use `detail::sincos_reduced`; for `|a| <= 2^20` it is bit-identical to `math::sincos`, finite angles above `2^20` are reduced with Payne-Hanek `math::detail::reduce_pio2_large`, and for `+/-Inf` / `NaN` it makes both outputs quiet `NaN` (`nscad/src/math/TrigSinCos.cpp:135-157`).
- `reduce_pio2_large` uses only integer arithmetic; it calls no `libm` `fmod`, `sin` or `cos` and carries the 1280-bit fractional part of `2/pi` as an embedded table (`nscad/src/math/TrigPayneHanek.hpp:7-8`, `nscad/src/math/TrigPayneHanek.hpp:17-30`, `nscad/src/math/TrigPayneHanek.hpp:132`).
- `detail::reduce_large_angle` is the identity function for `|a| <= 2^20`; above that it returns a single `double` in the range `(-pi, pi]`, does not use `std::fmod`, and callers that want `sin`/`cos` use `sincos_reduced` (`nscad/src/internal/angle_reduce.hpp:11-16`, `nscad/src/internal/angle_reduce.hpp:33-53`).
- Core rotations and cardinal limits use the radian `sincos` path, not the `sincos_deg` path; therefore the cosine of `sincos(fl(pi/2))` is the residue `0x3c91a62633145c07`, not exactly `0`, and the exact cardinal result exists only in the degree API (`nscad/include/nscad/math.hpp:25-29`, `nscad/include/nscad/transform2d.hpp:52-55`).
- The `reduce_pio2` remainder is not strictly inside the interval `[-fl(pi/4), fl(pi/4)]`; in the measured set, `509497` of `1335089` reductions exceed `fl(pi/4)` and `kernel_sin` / `kernel_cos` still satisfy `<= 1 ULP` (`nscad/src/math/TrigReduce.hpp:66-71`).
- A partial bulge with `|sweep| > 2^22` returns `NaN` instead of leaving the `tan` domain (`nscad/src/internal/partial_bulge.hpp:12-19`, `nscad/src/edit/EditTrim.cpp:636`).

## Related Modules and Entities

- Modules: [mod-math](../sources/mod-math.md), [mod-internal](../sources/mod-internal.md), [mod-geometry](../sources/mod-geometry.md), [mod-edit](../sources/mod-edit.md)
- Concepts: [tolerance-policy.md](tolerance-policy.md)

## Synthesis

*(No manual synthesis note yet.)*
