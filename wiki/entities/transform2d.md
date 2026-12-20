---
type: entity
title: "Entity: Transform2D"
description: "nscad::kernel::Transform2D (class): referenced by 3 core modules, cross-module C++ type (nscad/include/nscad/transform2d.hpp:27)."
resource: "nscad/include/nscad/transform2d.hpp"
tags: [entity, geometry, transform2d, core-type]
authored_by: "build_index.py"
created: "2026-12-20"
updated: "2026-12-20"
source_commit: "8fc33c5"
human_approved: false
---

<!-- AUTO-GENERATED:START -->
# Entity: `Transform2D`

Parent: [Main Index](../../index.md) | Source Module: [mod-geometry](../sources/mod-geometry.md) | Symbol Index: [symbol-index.md](../index/symbol-index.md)

## Summary

`nscad::kernel::Transform2D` (`class`) is a C++ entity defined at `nscad/include/nscad/transform2d.hpp:27` and referenced by `3` core modules.

## Main Claims

- `nscad::kernel::Transform2D` (`class`) type is defined at `nscad/include/nscad/transform2d.hpp:27` and is referenced by `3` core modules.
- The defining header `nscad/include/nscad/transform2d.hpp:1` is `#include`d by `8` core files in total.
- `nscad::kernel::Transform2D::Transform2D` method (`nscad/include/nscad/transform2d.hpp:30`) has `0` direct callers and `0` direct AST tests.
- `nscad::kernel::Transform2D::Transform2D` method (`nscad/include/nscad/transform2d.hpp:37`) has `0` direct callers and `0` direct AST tests.
- `nscad::kernel::Transform2D::identity` method (`nscad/include/nscad/transform2d.hpp:43`) has `3` direct callers and `2` direct AST tests.
- `nscad::kernel::Transform2D::translation` method (`nscad/include/nscad/transform2d.hpp:47`) has `1` direct callers and `7` direct AST tests.
- `nscad::kernel::Transform2D::translation` method (`nscad/include/nscad/transform2d.hpp:48`) has `2` direct callers and `7` direct AST tests.
- `nscad::kernel::Transform2D::rotation` method (`nscad/include/nscad/transform2d.hpp:56`) has `1` direct callers and `7` direct AST tests.
- `nscad::kernel::Transform2D::rotation` method (`nscad/include/nscad/transform2d.hpp:57`) has `0` direct callers and `7` direct AST tests.
- `nscad::kernel::Transform2D::scaling` method (`nscad/include/nscad/transform2d.hpp:59`) has `0` direct callers and `4` direct AST tests.
- `nscad::kernel::Transform2D::scaling` method (`nscad/include/nscad/transform2d.hpp:62`) has `2` direct callers and `10` direct AST tests.
- `nscad::kernel::Transform2D::scaling` method (`nscad/include/nscad/transform2d.hpp:63`) has `0` direct callers and `2` direct AST tests.
- `nscad::kernel::Transform2D::mirror_x` method (`nscad/include/nscad/transform2d.hpp:65`) has `0` direct callers and `2` direct AST tests.
- `nscad::kernel::Transform2D::mirror_y` method (`nscad/include/nscad/transform2d.hpp:66`) has `0` direct callers and `1` direct AST tests.
- `nscad::kernel::Transform2D::mirror` method (`nscad/include/nscad/transform2d.hpp:70`) has `0` direct callers and `2` direct AST tests.
- `nscad::kernel::Transform2D::from_block_insert` method (`nscad/include/nscad/transform2d.hpp:81`) has `4` direct callers and `1` direct AST tests.
- `nscad::kernel::Transform2D::shear` method (`nscad/include/nscad/transform2d.hpp:83`) has `0` direct callers and `2` direct AST tests.

*(+17 more methods; full list in [symbol-index.md](../index/symbol-index.md).)*

## Used By Modules

[mod-block](../sources/mod-block.md), [mod-geometry](../sources/mod-geometry.md), [mod-selection](../sources/mod-selection.md)

## Related Concepts and Entities

- **Concepts**: [architecture-overview](../concepts/architecture-overview.md), [deterministic-math](../concepts/deterministic-math.md), [tolerance-policy](../concepts/tolerance-policy.md)
- **Entities in the Same Header**: *(none)*

<!-- AUTO-GENERATED:END -->

## Synthesis

- `Transform2D::from_block_insert` expects input validated by `valid_entity` and `add_block` as a precondition and does no additional validation itself (`nscad/include/nscad/transform2d.hpp:78-80`).
- `Transform2D::rotation(double angle_rad)` takes the angle in radians and calls `detail::sincos_reduced`; a 90-degree rotation is not routed to the `sin_deg` / `cos_deg` path, so `cos(pi/2)` keeps the radian residue (`nscad/include/nscad/transform2d.hpp:52-56`).
- `is_invertible` returns false on a non-finite determinant; otherwise it applies the test `abs(det) > eps * scale * scale` (`scale` is the largest absolute value of the linear inputs) (`nscad/include/nscad/transform2d.hpp:111-132`); `inverse` and `validate` share this precondition (`nscad/src/geometry/Transform2D.cpp:129-136`, `nscad/src/geometry/Transform2D.cpp:155-164`).
- A `mirror` axis with zero length or non-finite endpoints returns a quiet-NaN matrix; `validate` reports `InvalidCoordinates`, and there is no point-reflection fallback (`nscad/include/nscad/transform2d.hpp:67-70`, `nscad/src/geometry/Transform2D.cpp:72-81`).
- `nearly_equals` returns false with a negative or non-finite `eps`, or if any matrix entry is non-finite (`nscad/include/nscad/transform2d.hpp:175-179`, `nscad/src/geometry/Transform2D.cpp:209-221`).
- `transform_bounds` returns an empty box if any corner maps to a non-finite coordinate (`nscad/include/nscad/transform2d.hpp:169-171`, `nscad/src/geometry/Transform2D.cpp:176-191`).
