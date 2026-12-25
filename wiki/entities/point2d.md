---
type: entity
title: "Entity: Point2D"
description: "nscad::kernel::Point2D (struct): referenced by 15 core modules, cross-module C++ type (nscad/include/nscad/geometry.hpp:293)."
resource: "nscad/include/nscad/geometry.hpp"
tags: [entity, geometry, point2d, core-type]
authored_by: "build_index.py"
created: "2026-12-25"
updated: "2026-12-25"
source_commit: "5fbfe27"
human_approved: false
---

<!-- AUTO-GENERATED:START -->
# Entity: `Point2D`

Parent: [Main Index](../../index.md) | Source Module: [mod-geometry](../sources/mod-geometry.md) | Symbol Index: [symbol-index.md](../index/symbol-index.md)

## Summary

`nscad::kernel::Point2D` (`struct`) is a C++ entity defined at `nscad/include/nscad/geometry.hpp:293` and referenced by `15` core modules.

## Main Claims

- `nscad::kernel::Point2D` (`struct`) type is defined at `nscad/include/nscad/geometry.hpp:293` and is referenced by `15` core modules.
- The defining header `nscad/include/nscad/geometry.hpp:1` is `#include`d by `56` core files in total.
- `nscad::kernel::Point2D::operator+` method (`nscad/include/nscad/geometry.hpp:297`) has `45` direct callers and `7` direct AST tests.
- `nscad::kernel::Point2D::operator-` method (`nscad/include/nscad/geometry.hpp:298`) has `74` direct callers and `11` direct AST tests.
- `nscad::kernel::Point2D::operator-` method (`nscad/include/nscad/geometry.hpp:299`) has `3` direct callers and `1` direct AST tests.
- `nscad::kernel::Point2D::operator*` method (`nscad/include/nscad/geometry.hpp:300`) has `45` direct callers and `5` direct AST tests.
- `nscad::kernel::Point2D::operator/` method (`nscad/include/nscad/geometry.hpp:302`) has `18` direct callers and `3` direct AST tests.
- `nscad::kernel::Point2D::operator+=` method (`nscad/include/nscad/geometry.hpp:306`) has `3` direct callers and `0` direct AST tests.
- `nscad::kernel::Point2D::operator-=` method (`nscad/include/nscad/geometry.hpp:307`) has `0` direct callers and `0` direct AST tests.
- `nscad::kernel::Point2D::operator*=` method (`nscad/include/nscad/geometry.hpp:308`) has `0` direct callers and `0` direct AST tests.
- `nscad::kernel::Point2D::operator/=` method (`nscad/include/nscad/geometry.hpp:309`) has `0` direct callers and `1` direct AST tests.
- `nscad::kernel::Point2D::dot` method (`nscad/include/nscad/geometry.hpp:316`) has `30` direct callers and `4` direct AST tests.
- `nscad::kernel::Point2D::cross` method (`nscad/include/nscad/geometry.hpp:317`) has `21` direct callers and `7` direct AST tests.
- `nscad::kernel::Point2D::length_sq` method (`nscad/include/nscad/geometry.hpp:318`) has `19` direct callers and `1` direct AST tests.
- `nscad::kernel::Point2D::length` method (`nscad/include/nscad/geometry.hpp:326`) has `42` direct callers and `10` direct AST tests.
- `nscad::kernel::Point2D::exact_equal` method (`nscad/include/nscad/geometry.hpp:332`) has `7` direct callers and `18` direct AST tests.
- `nscad::kernel::Point2D::perpendicular` method (`nscad/include/nscad/geometry.hpp:346`) has `2` direct callers and `1` direct AST tests.

*(+1 more methods; full list in [symbol-index.md](../index/symbol-index.md).)*

## Used By Modules

[mod-block](../sources/mod-block.md), [mod-boolean](../sources/mod-boolean.md), [mod-constraint](../sources/mod-constraint.md), [mod-database](../sources/mod-database.md), [mod-dimension](../sources/mod-dimension.md), [mod-edit](../sources/mod-edit.md), [mod-format](../sources/mod-format.md), [mod-geometry](../sources/mod-geometry.md), [mod-hatch](../sources/mod-hatch.md), [mod-polygon](../sources/mod-polygon.md), [mod-selection](../sources/mod-selection.md), [mod-snap](../sources/mod-snap.md), [mod-tables](../sources/mod-tables.md), [mod-text](../sources/mod-text.md), [mod-undo](../sources/mod-undo.md)

## Related Concepts and Entities

- **Concepts**: [architecture-overview](../concepts/architecture-overview.md), [deterministic-math](../concepts/deterministic-math.md), [tolerance-policy](../concepts/tolerance-policy.md)
- **Entities in the Same Header**: [Bounds2D](bounds2d.md), [BulgeArc](bulge-arc.md), [BulgeKind](bulge-kind.md), [KernelError](kernel-error.md), [Polygon2D](polygon2d.md), [ResolveBudget](resolve-budget.md), [TextHAlign](text-halign.md), [TextVAlign](text-valign.md)

<!-- AUTO-GENERATED:END -->

## Synthesis

- `Point2D` separates bit-exact `exact_equal` from tolerance `nearly_equals` instead of `operator==` under `-Wfloat-equal` (`nscad/include/nscad/geometry.hpp:325-336`, `nscad/CMakeLists.txt:53`).
- `operator/` and `operator/=` share `constexpr is_zero_divisor` (`s <= 0.0 && s >= 0.0`) and return `{+0,+0}` only for `+0` and `-0` divisors; `NaN` and `+/-Inf` divisors use IEEE division on both (`nscad/include/nscad/geometry.hpp:301-314`, `nscad/include/nscad/geometry.hpp:347-349`).
- `nearly_equals` rejects a non-finite tolerance or coordinate before the epsilon compare (`nscad/src/geometry/Point.cpp:12-20`).
- `normalized()` returns `{NaN,NaN}` when `length()` is non-finite; `{+0,+0}` stays only for finite `policy::is_zero(length())` (`nscad/src/geometry/Point.cpp:23-32`, `nscad/include/nscad/geometry.hpp:337-338`).
- Regression cases: `Point_DivideZeroSentinelAndIeeeSiblings`, `Point_NearlyEqualsRejectsNonFinite`, `Point_NormalizedNonFiniteLengthIsNaN` (`nscad/tests/geometry/geometry_primitives.cpp:704`, `:783`, `:807`).
