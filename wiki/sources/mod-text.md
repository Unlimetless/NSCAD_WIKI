---
type: source
title: "Module: text (Leader & MText Layout)"
description: "Arrow/line/note (`Leader`) and multi-line text wrapping (`MText`). (4 files, 285 LOC)."
resource: "nscad/include/nscad/leader.hpp"
tags: [module, text, nscad]
authored_by: "build_index.py"
created: "2026-12-20"
updated: "2026-12-20"
source_commit: "8fc33c5"
human_approved: false
---

<!-- AUTO-GENERATED:START -->
# Module Source Card: `text` - Leader & MText Layout

Parent: [Main Index](../../index.md) | Inventory: [codebase-inventory.md](../index/codebase-inventory.md) | Call Graph: [call-graph.md](../index/call-graph.md)

## Summary

Arrow/line/note (`Leader`) and multi-line text wrapping (`MText`).

## File & Symbol Inventory

- **Total Files**: 4 (`include/`: 2, `src/`: 2), total **285** LOC (`nscad/include/nscad/leader.hpp:1`).
- **Depends On Modules**: [database](mod-database.md), [geometry](mod-geometry.md), [internal](mod-internal.md), [math](mod-math.md), [policy](mod-policy.md)
- **Used By Modules**: [database](mod-database.md), [format](mod-format.md), [geometry](mod-geometry.md)

| Layer | File | Lines | SHA-256 |
|---|---|---|---|
| `include` | `nscad/include/nscad/leader.hpp` | 22 | `5ff9686bc818e0c691dc103f5cad13cbc1d096887d244feec459bf7f8c92736a` |
| `include` | `nscad/include/nscad/mtext.hpp` | 27 | `444ca212dea6137717248e4e445bf65c877b37facaa0901be440edbca1d52f3c` |
| `src` | `nscad/src/text/Leader.cpp` | 88 | `144bfe821b30be7e2e5e1f01db65f4f367bcf8bd0775a75ec3cff9f2390b02c8` |
| `src` | `nscad/src/text/MText.cpp` | 148 | `0a40396a7812640a0d178e9d40c6cccabffcf390c8cba8a21bb6f59e0054b6d7` |

## Main Claims

- `class` `nscad::kernel::Leader` type is defined in this module (`nscad/include/nscad/leader.hpp:10`).
- `class` `nscad::kernel::MText` type is defined in this module (`nscad/include/nscad/mtext.hpp:13`).
- `nscad::kernel::Leader::explode` API entry (`nscad/include/nscad/leader.hpp:17`) 0 direct callers / 0 transitive (including direct) and 2 direct tests.
- `nscad::kernel::MText::wrap` API entry (`nscad/include/nscad/mtext.hpp:18`) 0 direct callers / 0 transitive (including direct) and 5 direct tests.
- `nscad::kernel::MText::explode` API entry (`nscad/include/nscad/mtext.hpp:22`) 1 direct callers / 14 transitive (including direct) and 2 direct tests.
- The module uses the `policy::ANGLE_EPS` constant at 3 points (e.g. `nscad/src/text/Leader.cpp:52`).
- The module uses the `policy::GEOMETRIC_EPS` constant at 4 points (e.g. `nscad/src/text/Leader.cpp:20`).
- The module uses the `policy::TEXT_WIDTH_FACTOR` constant at 2 points (e.g. `nscad/src/text/MText.cpp:68`).
- Deterministic `math::atan2` is called at 1 points (e.g. `nscad/src/text/Leader.cpp:51`).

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
