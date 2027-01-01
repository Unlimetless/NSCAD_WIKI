---
type: concept
title: "Exact Geometric Predicates (Shewchuk and Exact Crossing)"
description: "Adaptive floating-point expansion (exact_orient) and exact rational crossing for catastrophic-cancellation-safe orientation and intersection."
resource: "nscad/src/internal/exact_orient.hpp"
tags: [concept, exact-predicates, shewchuk, fma]
authored_by: "setup"
created: "2026-12-07"
updated: "2026-12-30"
source_commit: "002b303"
human_approved: false
---

<!-- LIVE-REFS-COMMIT: 002b303 -->
# Exact Geometric Predicates (`detail::exact`)

Parent: [Main Index](../../index.md) | Modules: [mod-internal](../sources/mod-internal.md), [mod-boolean](../sources/mod-boolean.md), [mod-polygon](../sources/mod-polygon.md)

## Summary

Orientation and intersection tests in `src/internal/exact_orient.hpp` and `src/internal/exact_crossing.hpp` use exact expansion arithmetic to avoid catastrophic cancellation in floating-point subtraction.

## Main Claims

- `detail::exact::orient_sign(a, b, c)` first applies Shewchuk's `ccwerrboundA` filter (`nscad/src/internal/exact_orient.hpp:8`, `nscad/src/internal/exact_orient.hpp:73-83`); on ambiguity it accumulates sixteen `two_prod` terms into a `grow()` expansion via `two_sum` and `std::fma` (`nscad/src/internal/exact_orient.hpp:27-57`, `nscad/src/internal/exact_orient.hpp:71-110`).
- The `exact_range_ok` precondition requires every coordinate `<= policy::MAX_COORDINATE` and every nonzero coordinate `>= 2^-400`; `orient_sign` debug-asserts it and returns only `-1`, `0`, or `+1` (`nscad/src/internal/exact_orient.hpp:3-7`, `nscad/src/internal/exact_orient.hpp:59-72`).
- `same_value` and `same_point` use ordered equality; NaN is not equal to any value, including another NaN (`nscad/src/internal/exact_orient.hpp:112-125`).
- `exact_crossing.hpp` rounds the intersection once to the nearest `double` (`<= 0.5 ulp`) using `BigInt` limbs and `ExactTerm` expansion (`nscad/src/internal/exact_crossing.hpp:3-7`, `nscad/src/internal/exact_crossing.hpp:20-32`, `nscad/src/internal/exact_crossing.hpp:159-162`).
- An empty denominator in `div_term_to_double` is misuse: debug `assert`, then every build returns `quiet_NaN` (not the former `4.0` sentinel) (`nscad/src/internal/exact_crossing.hpp:238-246`).
- `orient_sign` feeds `OffsetRingsCheck` and `exact_proper_crossing`, which `PolygonBoolean` uses for proper crossings (`nscad/src/polygon/OffsetRingsCheck.cpp:139-158`, `nscad/src/internal/exact_crossing.hpp:301`).

## Related Modules and Entities

- Modules: [mod-internal](../sources/mod-internal.md), [mod-boolean](../sources/mod-boolean.md), [mod-polygon](../sources/mod-polygon.md)
- Entities: [point2d.md](../entities/point2d.md)
- Concepts: [polygon-boolean-csg.md](polygon-boolean-csg.md), [polygon-offset-and-rings.md](polygon-offset-and-rings.md)

## Synthesis

- `orient_sign` tries the floating filter (`bound`) first, then falls back to exact `two_prod` expansion (`nscad/src/internal/exact_orient.hpp:74-83`, `nscad/src/internal/exact_orient.hpp:84-110`); crossing uses `BigInt` (`nscad/src/internal/exact_crossing.hpp:20-32`).
- Direct regression lives in `nscad/tests/internal/exact_predicates.cpp` (`nscad/tests/internal/exact_predicates.cpp:1-2`, Phase 4 commit `e84897a`, [plan-exact-predicates.md](../../actions/plan-exact-predicates.md)).
