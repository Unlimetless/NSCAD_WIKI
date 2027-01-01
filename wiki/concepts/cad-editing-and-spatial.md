---
type: concept
title: "CAD Editing, Hatching, Snapping, Spatial Index and Undo"
description: "Trim/Fillet/Grip editing, Hatch/Snap DoS limits, R-Tree SpatialIndex and UndoStack architecture."
resource: "nscad/include/nscad/snap_engine.hpp"
tags: [concept, edit, hatch, snap, spatial-index, undo]
authored_by: "setup"
created: "2026-12-07"
updated: "2026-12-30"
source_commit: "002b303"
human_approved: false
---

<!-- LIVE-REFS-COMMIT: 002b303 -->
# CAD Editing, Hatching, Snapping, Spatial Index and Undo

Parent: [Main Index](../../index.md) | Modules: [mod-edit](../sources/mod-edit.md), [mod-hatch](../sources/mod-hatch.md), [mod-snap](../sources/mod-snap.md), [mod-selection](../sources/mod-selection.md), [mod-undo](../sources/mod-undo.md)

## Summary

The kernel's interactive CAD subsystems combine editing (Trim/Offset/Fillet/Grip), hatching (Hatch), object snapping (OSNAP), R-Tree spatial queries and memory-bounded undo/redo (Undo/Redo) with runtime protection limits.

## Main Claims

- `HatchKernel` natively supports the `SOLID`, `ANSI31`, `ANSI32`, `ANSI37` and `GRID` patterns (`nscad/include/nscad/hatch.hpp:90-94`), and boundary loops are limited by `MAX_SIMPLE_CHECK_VERTICES = 4096` (`nscad/include/nscad/hatch.hpp:71-74`, `nscad/include/nscad/limits.hpp:76`).
- When the hatch fill algorithm reaches the limits `MAX_HATCH_SCANLINES_PER_PATTERN_LINE = 10000`, `MAX_HATCH_SEGMENTS = 1000000` and `MAX_HATCH_EDGE_TESTS = 100000000`, it reports the interruption instead of staying silent (`nscad/include/nscad/limits.hpp:19-32`).
- `SnapEngine::snap` sorts the intersection pair tests by cursor-to-box distance, stops at the `MAX_SNAP_PAIR_TESTS = 1000000` limit and sets the `SnapResult::truncated` flag (`nscad/include/nscad/limits.hpp:34-44`, `nscad/include/nscad/snap_engine.hpp:80-85`).
- `SpatialIndex` (`MIN_CHILDREN = 4`, `MAX_CHILDREN = 16`) provides point, blue window (`query_window`) and green crossing (`query_crossing`) queries (`nscad/include/nscad/spatial_index.hpp:18-73`).
- `UndoStack` limits both the depth (`MAX_DEPTH = 100`) and the memory budget (`MAX_UNDO_BYTES = 256 MiB`) and allocates no extra memory during push/pop (`nscad/include/nscad/undo_stack.hpp:7-49`, `nscad/include/nscad/limits.hpp:52`).

## Related Modules and Entities

- Modules: [mod-edit](../sources/mod-edit.md), [mod-hatch](../sources/mod-hatch.md), [mod-snap](../sources/mod-snap.md), [mod-selection](../sources/mod-selection.md), [mod-undo](../sources/mod-undo.md)
- Entities: [spatial-index.md](../entities/spatial-index.md), [undo-stack.md](../entities/undo-stack.md), [cad-database.md](../entities/cad-database.md)

## Synthesis

- The upper limits of Hatch (`MAX_HATCH_SCANLINES_PER_PATTERN_LINE=10000`, `MAX_HATCH_SEGMENTS=1000000`, `MAX_HATCH_EDGE_TESTS=100000000`), Snap (`MAX_SNAP_PAIR_TESTS=1000000`) and Undo (`MAX_UNDO_BYTES=256 MiB`, `MAX_DEPTH=100`) are defined as constants (`nscad/include/nscad/limits.hpp:19`, `nscad/include/nscad/limits.hpp:31-32`, `nscad/include/nscad/limits.hpp:44`, `nscad/include/nscad/limits.hpp:52`, `nscad/include/nscad/undo_stack.hpp:30`).
