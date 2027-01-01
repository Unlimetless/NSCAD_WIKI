---
type: source
title: "Module: text (Leader & MText Layout)"
description: "Arrow/line/note (`Leader`) and multi-line text wrapping (`MText`). (4 files, 333 LOC)."
resource: "nscad/include/nscad/leader.hpp"
tags: [module, text, nscad]
authored_by: "build_index.py"
created: "2026-12-30"
updated: "2026-12-30"
source_commit: "002b303"
human_approved: false
---

<!-- AUTO-GENERATED:START -->
# Module Source Card: `text` - Leader & MText Layout

Parent: [Main Index](../../index.md) | Inventory: [codebase-inventory.md](../index/codebase-inventory.md) | Call Graph: [call-graph.md](../index/call-graph.md)

## Summary

Arrow/line/note (`Leader`) and multi-line text wrapping (`MText`).

## File & Symbol Inventory

- **Total Files**: 4 (`include/`: 2, `src/`: 2), total **333** LOC (`nscad/include/nscad/leader.hpp:1`).
- **Depends On Modules**: [database](mod-database.md), [geometry](mod-geometry.md), [internal](mod-internal.md), [math](mod-math.md), [policy](mod-policy.md)
- **Used By Modules**: [database](mod-database.md), [dimension](mod-dimension.md), [format](mod-format.md), [geometry](mod-geometry.md)

| Layer | File | Lines | SHA-256 |
|---|---|---|---|
| `include` | `nscad/include/nscad/leader.hpp` | 22 | `5ff9686bc818e0c691dc103f5cad13cbc1d096887d244feec459bf7f8c92736a` |
| `include` | `nscad/include/nscad/mtext.hpp` | 36 | `cef308e7a564819a1b75b8ae96966ded8fbfa999c34418f70b7342545f7cb18f` |
| `src` | `nscad/src/text/Leader.cpp` | 88 | `8acf5cf48e59ae1a639ae62f602c3dc192aa15fc04dfef202ae53f5319612e22` |
| `src` | `nscad/src/text/MText.cpp` | 187 | `c8749f0680f73ba840222a446ad700452d00f2c67d0d21a4fc963be51ec20b73` |

## Main Claims

- `class` `nscad::kernel::Leader` type is defined in this module (`nscad/include/nscad/leader.hpp:10`).
- `class` `nscad::kernel::MText` type is defined in this module (`nscad/include/nscad/mtext.hpp:13`).
- The module uses the `policy::GEOMETRIC_EPS` constant at 5 points (e.g. `nscad/src/text/Leader.cpp:21`).
- The module defines the `MText::TEXT_WIDTH_FACTOR` constant (`nscad/include/nscad/mtext.hpp:17`); with 5 direct uses across the kernel (e.g. `nscad/src/dimension/Dimension.cpp:888`).
- Deterministic `math::atan2` is called at 1 points (e.g. `nscad/src/text/Leader.cpp:52`).

## Direct AST Test Coverage

- `nscad/tests/geometry/leader_layout.cpp`
- `nscad/tests/geometry/mtext_wrap_break_space.cpp`
- `nscad/tests/test_includes.cpp`
- `nscad/tests/test_math_migration_annotation.cpp`
- `nscad/tests/test_mtext.cpp`
- `nscad/tests/test_r420_size_conversion.cpp`
- `nscad/tests/tolerance/mtext_wrap_width.cpp`

## Related Entities and Concepts

- **Concepts**: [architecture-overview](../concepts/architecture-overview.md), [tolerance-policy](../concepts/tolerance-policy.md)
- **Entities**: [CadEntity](../entities/cad-entity.md), [EntityType](../entities/entity-type.md), [Point2D](../entities/point2d.md), [TextHAlign](../entities/text-halign.md), [TextVAlign](../entities/text-valign.md)

<!-- AUTO-GENERATED:END -->

## Synthesis

*(No manual synthesis note yet.)*
