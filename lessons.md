---
type: note
title: "NSCAD Engineering Lessons (Phase 5)"
description: "Verified engineering lessons with immutable IDs, distilled from audits/ and actions/ for audit agents, plan agents, and AI training."
resource: "lessons.md"
tags: [lessons, audits, actions, training-corpus]
authored_by: "phase5-executor"
created: "2026-12-12"
updated: "2026-12-30"
source_commit: "002b303"
human_approved: false
---

# NSCAD Engineering Lessons (Phase 5)

Up: [Main Index](index.md) | Rules: [AGENTS.md](AGENTS.md) | Backlog: [backlog.md](actions/backlog.md)

## Purpose

Distilled, verified engineering lessons for NSCAD kernel audits and fixes. Two readers: (1) the next audit and plan agents, which must apply these rules before opening a unit; (2) the future AI training corpus (fine-tuning, LoRA, MoE specialization), which needs consistent, noise-free records.

## Rules

- Only findings verified in `audits/` (verdict.md) and `actions/` (backlog.md, plan-*.md) are recorded. Nothing is inferred. Open items are marked OPEN and are not presented as rules beyond what the evidence supports.
- IDs are immutable: `LES-<MODULE>-NNN`, never renumbered, never reused. A wrong record is corrected by a new record that names the old ID in its Anti-Pattern field.
- This file is pure ASCII English (0 non-ASCII bytes), checked by `python3 scripts/lint_wiki.py --strict` (`[lessons-non-ascii]`).
- Every Source Evidence link must resolve (`[broken-links]`), and every `nscad/<path>:<line>` reference must be in range in the working tree (`[invalid-source-ref]`). nscad line numbers below are those of `nscad/` commit `002b303`. Historical lines of earlier commits are cited only through the linked audit or plan files.
- ACT-* IDs are backlog IDs from [backlog.md](actions/backlog.md). The numbering of the action table at the end of a verdict.md is local and differs (see LES-POLICY-013).
- Record format: one H3 per record, `<ID> - <title>`, then fields Category, Anti-Pattern, Verified Rule, Principle, Sweep, Source Evidence, Applies To. Principle is the general rule in one sentence, with no file path and no unit ID. Sweep is the search that finds every copy of the pattern (a `scripts/query_index.py` command and a text search over `nscad/`), or the words `Not a code search` plus the check that is applied instead; the search lists every hit, and Tree 3.2 decides which hits are fixed now. Applies To is a code pattern, not a unit ID: a new unit is covered by running the Sweep, not by being listed.
- `## Kernel Design Tree` is a compact, living contract map of cross-unit invariants grounded in `LES-*` records below; Phase 5 updates or revises a branch only when a closed unit adds or supersedes a cross-unit kernel contract.

## Kernel Design Tree

Living architectural contracts for the NSCAD CAD kernel. Each branch states an active cross-unit invariant grounded in verified `LES-*` records below; a later unit may revise a branch when proven by a newer `LES-*` record. Under each branch, a `Helper:` line names the shared helper that implements it in `nscad/` (with file and line), or says `none` and names what is written inline instead. A helper is named only if it was found in the code.

- **1. Numeric & Tolerance Foundation (`policy`, `math`)**
  - **1.1 Dimensioned Tolerances:** Every tolerance carries an explicit physical dimension (`m`, `m^2`, `rad`, or dimensionless); never compare area or length-squared against a linear epsilon (`LES-POLICY-005`).
    - Helper: `detail::is_degenerate_length_sq` (`nscad/src/internal/tolerance.hpp:79-83`) for squared-length degeneracy. Dimensioned constants: `GEOMETRIC_EPS` (`nscad/include/nscad/precision.hpp:31`, m), `ANGLE_EPS` (`nscad/include/nscad/precision.hpp:33`, rad), `MIN_LEN_SQ` (`nscad/include/nscad/precision.hpp:57`, m^2). `policy::nearly_equal` (`nscad/include/nscad/precision.hpp:111`) and `policy::is_zero` (`nscad/include/nscad/precision.hpp:123`) take one eps that defaults to `GEOMETRIC_EPS`, so an m^2 compare must pass `MIN_LEN_SQ` explicitly (as `nscad/src/polygon/Polygon.cpp:98` does).
  - **1.2 Scale-Relative Singularity & Envelope Proof:** Dimensionless singularity thresholds scale with linear magnitude squared (e.g. `abs(det) > DET_EPS * scale * scale`); absolute epsilons must be proved at `MAX_COORDINATE` with non-degenerate inputs (`LES-POLICY-010`, `LES-GEOMETRY-001`).
    - Helper: `Transform2D::is_invertible` (`nscad/include/nscad/transform2d.hpp:115`, default eps `policy::DET_EPS` at `nscad/include/nscad/precision.hpp:63`) is the only scale-relative singularity predicate; no generic scale-relative helper exists. The absolute `DENOM_EPS` guard that LES-POLICY-010 questions has no helper and is compared inline (`nscad/src/polygon/PolygonSlice.cpp:80-82`, `nscad/src/polygon/PolygonSlice.cpp:86-88`).
  - **1.3 Single Predicate & Boundary Convention:** Pick inclusive/exclusive boundary once and derive sibling predicates from one shared helper; never silently override a requested error bound with a hidden floor or cap (`LES-POLICY-004`, `LES-POLICY-006`, `LES-GEOMETRY-010`).
    - Helper: `detail::param_on_segment` (`nscad/src/internal/tolerance.hpp:39`) for the length-scaled segment-parameter window used by `Geometry::intersect_segments` (`nscad/src/geometry/Geometry.cpp:200`); `detail::length_reaches` (`nscad/src/internal/tolerance.hpp:64-68`) for the reach window in `intersect_line_circle` (`nscad/src/geometry/Geometry.cpp:837`) and `intersect_circle_circle` (`nscad/src/geometry/Geometry.cpp:877`, `nscad/src/geometry/Geometry.cpp:880`) (LES-GEOMETRY-026). Other shared predicates: `Point2D::is_zero_divisor` (`nscad/include/nscad/geometry.hpp:348`) and `Transform2D::is_invertible` (`nscad/include/nscad/transform2d.hpp:115`). The squared-length test against `MIN_LEN_SQ` uses `detail::is_degenerate_length_sq` (`nscad/src/internal/tolerance.hpp:79-83`) in the Parallel and Perpendicular branches (`nscad/src/constraint/Constraint.cpp:129`, `nscad/src/constraint/Constraint.cpp:145`, `nscad/src/constraint/Constraint.cpp:354`, `nscad/src/constraint/Constraint.cpp:368`, `nscad/src/constraint/Constraint.cpp:398`, `nscad/src/constraint/Constraint.cpp:412`) and inclusive `MIN_LEN_SQ` (`nscad/src/constraint/Constraint.cpp:165`, `nscad/src/constraint/Constraint.cpp:439`, `nscad/src/constraint/Constraint.cpp:451`, `nscad/src/constraint/Constraint.cpp:459`) in the FixedDistance branches (LES-POLICY-012).
  - **1.4 Deterministic Trig & Reduction:** Reduce large angles with high-precision `(hi, lo)` remainder pairs, never rounded `fmod(2*pi)`; list every surviving `libm` call as a determinism exception (`LES-MATH-001`, `LES-MATH-002`, `LES-MATH-009`, `LES-GEOMETRY-013`).
    - Helper: `detail::sincos_reduced` (`nscad/src/internal/angle_reduce.hpp:31`, defined at `nscad/src/math/TrigSinCos.cpp:135`) for every stored-angle sine and cosine. `Geometry::normalize_angle` (`nscad/src/geometry/Geometry.cpp:297-363`) uses `math::detail::reduce_pio2` and `reduce_pio2_large` for `[0, TWO_PI)` (LES-GEOMETRY-013). `detail::reduce_large_angle` (`nscad/src/internal/angle_reduce.hpp:33`) is only a fold into (-pi, pi], not the 1 ULP path (LES-MATH-002). The surviving libm calls are not behind a helper; they are the residual list of LES-MATH-009.
- **2. Failure, Invalid-Input & Non-Finite Channels (`exact-predicates`, `transform2d`)**
  - **2.1 NaN / Inf Rejection First:** Public gates, ordered equality, matrix and point `nearly_equals`, bounds query ops, segment closest-point and overlap predicates, line clip, segment extend, direction angle, shoelace area, variable polygon offset, bulge segment and ring metrics, and `inverse` reject non-finite inputs (`NaN`, `Inf`) before any numeric comparison or division (`LES-MATH-004`, `LES-INTERNAL-001`, `LES-GEOMETRY-002`, `LES-GEOMETRY-003`, `LES-GEOMETRY-006`, `LES-GEOMETRY-007`, `LES-GEOMETRY-012`, `LES-GEOMETRY-014`, `LES-GEOMETRY-015`, `LES-GEOMETRY-016`, `LES-GEOMETRY-017`, `LES-GEOMETRY-018`, `LES-GEOMETRY-019`, `LES-GEOMETRY-020`, `LES-GEOMETRY-021`).
    - Helper: `finite_pt` (`nscad/src/geometry/Geometry.cpp:25`) gates `closest_point_on_segment`, `distance_to_segment`, `intersect_lines`, `intersect_segments`, `segments_overlap`, `signed_area`, `angle`, `clip_line_to_box`, `offset_polygon_variable`, `bulge_kind`, `bulge_midpoint`, `bulge_segment_length`, `bulge_segment_area`, `bulge_ring_signed_area`, `tessellate_polyline`, `arc_segment_bounds`, `tessellate_bulge`, `intersect_line_circle`, `intersect_circle_circle`, and the inner line-circle step of `intersect_line_arc` (`nscad/src/geometry/Geometry.cpp:99`, `nscad/src/geometry/Geometry.cpp:123`, `nscad/src/geometry/Geometry.cpp:134`, `nscad/src/geometry/Geometry.cpp:171`, `nscad/src/geometry/Geometry.cpp:215`, `nscad/src/geometry/Geometry.cpp:270`, `nscad/src/geometry/Geometry.cpp:291`, `nscad/src/geometry/Geometry.cpp:367`, `nscad/src/geometry/Geometry.cpp:448`, `nscad/src/geometry/Geometry.cpp:466`, `nscad/src/geometry/Geometry.cpp:542`, `nscad/src/geometry/Geometry.cpp:568`, `nscad/src/geometry/Geometry.cpp:586`, `nscad/src/geometry/Geometry.cpp:623-629`, `nscad/src/geometry/Geometry.cpp:665-668`, `nscad/src/geometry/Geometry.cpp:701`, `nscad/src/geometry/Geometry.cpp:744-745`, `nscad/src/geometry/Geometry.cpp:823-824`, `nscad/src/geometry/Geometry.cpp:870`). `std::isfinite(bulge)` is checked inline beside `finite_pt` on bulge metrics (`nscad/src/geometry/Geometry.cpp:466`, `nscad/src/geometry/Geometry.cpp:542`, `nscad/src/geometry/Geometry.cpp:568`, `nscad/src/geometry/Geometry.cpp:586`, `nscad/src/geometry/Geometry.cpp:701`, `nscad/src/geometry/Geometry.cpp:744`). Other checks: `same_value` (`nscad/src/internal/exact_orient.hpp:115`), `corners_finite` (`nscad/src/geometry/Bounds.cpp:14`), inline `std::isfinite` in `Point2D::nearly_equals` (`nscad/src/geometry/Point.cpp:12`) and `Transform2D::nearly_equals` (`nscad/src/geometry/Transform2D.cpp:207`), `all_finite` (`nscad/src/internal/polygon_internal.hpp:18`, `nscad/src/polygon/Simplify.cpp:17`), `finite_point` (`nscad/src/snap/SnapEngine.cpp:111`).
  - **2.2 Explicit Failure Signals (No Silent Fallback):** Misuse and degenerate-input paths return `quiet_NaN` or fail-closed booleans (or empty `Bounds2D` when any mapped corner is non-finite, or an empty vertex list when tessellation input is invalid) rather than arbitrary finite sentinels such as `{+0,+0}` from a NaN divisor, clamping an `Inf` query onto a finite segment endpoint, a finite chord midpoint or length from a poisoned bulge, a finite chord tessellation from a poisoned bulge or vertex, area `0` masking NaN or overflow on a bulge segment, a finite direction from a non-finite `angle` endpoint, a successful line clip with NaN enter/exit, or silently dropping a segment extension when length overflows (`LES-INTERNAL-002`, `LES-GEOMETRY-004`, `LES-GEOMETRY-005`, `LES-GEOMETRY-008`, `LES-GEOMETRY-012`, `LES-GEOMETRY-014`, `LES-GEOMETRY-015`, `LES-GEOMETRY-016`, `LES-GEOMETRY-019`, `LES-GEOMETRY-020`, `LES-GEOMETRY-021`, `LES-GEOMETRY-023`, `LES-GEOMETRY-024`). Boolean out-parameters and multi-hit intersection outputs stay untouched on failure (`LES-GEOMETRY-009`, `LES-GEOMETRY-025`). Variable-offset failure returns an empty vertex list (`LES-GEOMETRY-017`).
    - Helper: none shared. Quiet NaN is produced inline with `std::numeric_limits<double>::quiet_NaN()` (for example `nscad/src/geometry/Point.cpp:26`, `nscad/src/geometry/Geometry.cpp:100`, `nscad/src/geometry/Geometry.cpp:292`, `nscad/src/geometry/Geometry.cpp:424`, `nscad/src/internal/tolerance.hpp:59`, `nscad/src/internal/exact_crossing.hpp:245`), and the empty `Bounds2D` for a non-finite mapped corner is returned inline in `nscad/src/geometry/Transform2D.cpp:186`. `intersect_lines` and `intersect_segments` write hits only after every finiteness check (`nscad/src/geometry/Geometry.cpp:163-164`, `nscad/src/geometry/Geometry.cpp:206-207`). `clip_line_to_box` returns `intersects=false` when enter or exit is non-finite (`nscad/src/geometry/Geometry.cpp:413-414`).
  - **2.3 Preconditions & Checked Conversions:** Every caller of a checked conversion defines its failure behavior; document and debug-assert preconditions instead of widening narrow integer return codes (`LES-POLICY-009`, `LES-INTERNAL-003`).
    - Helper: `policy::checked_floor_to_int64` (`nscad/include/nscad/checked_cast.hpp:31`), `policy::checked_ceil_to_int64` (`nscad/include/nscad/checked_cast.hpp:42`), `policy::checked_floor_to_size` (`nscad/include/nscad/checked_cast.hpp:70`), `policy::checked_ceil_to_size` (`nscad/include/nscad/checked_cast.hpp:83`) and `policy::checked_stream_size` (`nscad/include/nscad/checked_cast.hpp:93`); the precondition predicate is `exact::exact_range_ok` (`nscad/src/internal/exact_orient.hpp:59`), asserted at `nscad/src/internal/exact_orient.hpp:72`.
- **3. Sibling API Consistency & Zero-Debt Evolution (All Kernel Units)**
  - **3.1 Sibling Agreement:** Sibling methods on the same type (`validate`, `is_invertible`, `inverse`, `nearly_equals`, `is_identity`, `operator/` and `operator/=`) and bulge segment metrics (`bulge_midpoint`, `bulge_segment_length`, `bulge_segment_area` on the same endpoints) must agree on every valid, boundary, singular, and non-finite input (`LES-POLICY-004`, `LES-GEOMETRY-002`, `LES-GEOMETRY-003`, `LES-GEOMETRY-005`, `LES-GEOMETRY-019`, `LES-GEOMETRY-020`).
    - Helper: one per type, no single shared helper. `Point2D::operator/` (`nscad/include/nscad/geometry.hpp:292`) and `Point2D::operator/=` (`nscad/include/nscad/geometry.hpp:299`) both call `Point2D::is_zero_divisor` (`nscad/include/nscad/geometry.hpp:348`). `Transform2D::inverse` (`nscad/src/geometry/Transform2D.cpp:130`, `nscad/src/geometry/Transform2D.cpp:149`) delegates to `Transform2D::validate` (`nscad/src/geometry/Transform2D.cpp:164`), which calls `is_invertible` (`nscad/include/nscad/transform2d.hpp:115`). `Transform2D::nearly_equals` repeats its own `std::isfinite` loop (`nscad/src/geometry/Transform2D.cpp:212`) beside the one in `validate` (`nscad/src/geometry/Transform2D.cpp:160`); no helper is shared between them.
  - **3.2 Whole-Surface Sweeps:** When fixing a predicate or composition pattern, find and list every copy/callsite (each record's `Sweep` field gives the search) and rewrite tests that pin wrong behavior in the same step. A copy in the audited unit, in an already-audited shared header, in a direct caller, or in a test of the unit's behavior is fixed in the same step. A copy in a future unaudited unit is fixed now only if it is fixed mechanically through the same shared helper (Tree 1.3) without changing that unit's sibling methods, signatures or contract; if the branch names no shared helper, or there is any doubt, the copy is deferred and listed as an `Included?` = `No` row with a `PROPOSED:ACT-` id (`LES-POLICY-011`, `LES-POLICY-012`, `LES-MATH-003`).
    - Helper: none in kernel code; this branch is a process rule. Tools: `scripts/query_index.py` (`--tolerance`, `--callers`, `--impact`, `--tests`; its own note says the static call graph is a lower bound) plus a text search over `nscad/src`, `nscad/include` and `nscad/tests`.
- **4. Unit-Group Kernel Layers (units `#5`..`#44`; a group holds contracts only for units that are closed)**
  - **4.1 Primitive & Curve Geometry** (units `#5`..`#9`; the contracts are under 4.1.1)
    - **4.1.1 Closed, unit `#5` `geometry-primitives` (audited at `0730f1e`):** `Point2D` divide siblings share one zero-divisor predicate (only `+0` and `-0` give `{+0,+0}`); `Point2D::nearly_equals` and `Bounds2D` `intersects`/`contains`/`expand` reject non-finite state before any tolerance test; `Point2D::normalized()` returns `{NaN,NaN}` when the length is non-finite, not `{+0,+0}` (`LES-GEOMETRY-005`, `LES-GEOMETRY-006`, `LES-GEOMETRY-007`, `LES-GEOMETRY-008`).
      - Helper: `Point2D::is_zero_divisor` (`nscad/include/nscad/geometry.hpp:348`); `corners_finite` (`nscad/src/geometry/Bounds.cpp:14`, file-local); `Point2D::nearly_equals` (`nscad/src/geometry/Point.cpp:12`) and `Point2D::normalized` (`nscad/src/geometry/Point.cpp:23`) carry their own inline checks. The same contracts are also stated under 2.1, 2.2 and 3.1.
    - **4.1.2 Closed, unit `#6` `ga-distance-intersect` (audited at `0a2ff18`):** Unscaled distance, closest point, and intersection arithmetic stay inside `[-MAX_COORDINATE, MAX_COORDINATE]`; segment crossing uses `detail::param_on_segment`; intersection out-parameters are preserved on failure; `segments_overlap` is symmetric in the two segments (`LES-GEOMETRY-009`, `LES-GEOMETRY-010`, `LES-GEOMETRY-011`, `LES-GEOMETRY-012`).
      - Helper: `finite_pt` (`nscad/src/geometry/Geometry.cpp:25`); `detail::param_on_segment` (`nscad/src/internal/tolerance.hpp:39`); `detail::segment_parallel_tol` (`nscad/src/internal/tolerance.hpp:85-97`). `intersect_lines` (`nscad/src/geometry/Geometry.cpp:145-146`) and `segments_overlap` (`nscad/src/geometry/Geometry.cpp:230-231`, `nscad/src/geometry/Geometry.cpp:237-240`) use `PARALLEL_REL_TOL` and perpendicular-distance divides, while `intersect_segments` (`nscad/src/geometry/Geometry.cpp:183-184`) uses `detail::segment_parallel_tol`.
    - **4.1.3 Closed, unit `#7` `ga-angle-clip-offset` (audited at `5fbfe27`):** `normalize_angle` uses Payne-Hanek reduction into `[0, TWO_PI)`; `clip_line_to_box` and `offset_polygon_variable` fail closed like `Bounds2D`; `extend_segment` and `angle` reject non-finite length or coordinates before division or `atan2`; `Geometry::signed_area` documents quiet NaN for any non-finite vertex (`LES-GEOMETRY-013`, `LES-GEOMETRY-014`, `LES-GEOMETRY-015`, `LES-GEOMETRY-016`, `LES-GEOMETRY-017`, `LES-GEOMETRY-018`).
      - Helper: `finite_pt` (`nscad/src/geometry/Geometry.cpp:25`); `math::detail::reduce_pio2` and `reduce_pio2_large` inside `Geometry::normalize_angle` (`nscad/src/geometry/Geometry.cpp:316-320`). Clip and extend finiteness checks are inline at `nscad/src/geometry/Geometry.cpp:367-368` and `nscad/src/geometry/Geometry.cpp:423-426`.
    - **4.1.4 Closed, unit `#8` `ga-bulge-arc` (audited at `6cc6630`):** `bulge_kind` classifies from sagitta against `GEOMETRIC_EPS`; every consumer shares it; bulge midpoint, length, and area return quiet NaN on invalid input instead of finite chord sentinels; `bulge_ring_signed_area` scans every vertex and the full bulges span before `n < 2` (`LES-GEOMETRY-019`, `LES-GEOMETRY-020`, `LES-GEOMETRY-021`, `LES-GEOMETRY-022`).
      - Helper: `bulge_kind` (`nscad/src/geometry/Geometry.cpp:465`); `finite_pt` (`nscad/src/geometry/Geometry.cpp:25`) on every bulge metric; `bulge_arc` (`nscad/src/geometry/Geometry.cpp:487`) is the single arc conversion for midpoint, length, and area.
    - **4.1.5 Closed, unit `#9` `ga-tessellate-curves` (audited at `6f68c58`):** `tessellate_polyline` scans every vertex and the full bulges span and returns empty on invalid input while a finite Straight or finite short-chord Degenerate polyline keeps its finite vertices; `tessellate_bulge` tessellates a valid Arc and keeps the chord `{p1, p2}` on a finite Straight or finite short-chord Degenerate segment but returns empty on invalid input; `arc_segment_bounds` returns the arc box on a valid Arc, the finite chord box on a finite Straight or finite short-chord Degenerate segment, and empty `Bounds2D` otherwise; `intersect_line_circle`, `intersect_circle_circle`, and `intersect_line_arc` preserve distinct out-parameters on failure and reject aliased outputs (`LES-GEOMETRY-023`, `LES-GEOMETRY-024`, `LES-GEOMETRY-025`, `LES-GEOMETRY-026`).
      - Helper: `bulge_kind` (`nscad/src/geometry/Geometry.cpp:465`); `bulge_arc` (`nscad/src/geometry/Geometry.cpp:487`) is the arc conversion for tessellation and `arc_segment_bounds`; `chord_frame` (`nscad/src/geometry/Geometry.cpp:83`) expands arc boxes; `finite_pt` (`nscad/src/geometry/Geometry.cpp:25`) on tessellation, bounds, and circle intersections; `detail::length_reaches` (`nscad/src/internal/tolerance.hpp:64-68`) on circle reach tests.
  - **4.2 Polygon, Offset & Boolean Topology** (`#10`..`#12`) -- pending
  - **4.3 Editing, Snap, Selection & Constraints** (`#13`..`#23`) -- pending
  - **4.4 Document, Annotations, Blocks, Spatial Index & Persistence** (`#24`..`#44`) -- pending

## Summary

| ID | Category | Title |
|---|---|---|
| LES-POLICY-001 | DOC_ACCURACY | Recompute unit conversions quoted in constant comments |
| LES-POLICY-002 | HEADER_HYGIENE | Diff hand-written include lists against real includes |
| LES-POLICY-003 | TEST_HYGIENE | A guard test must fail when the guard is deleted |
| LES-POLICY-004 | NUMERIC_POLICY | One tolerance, one boundary convention, one shared predicate |
| LES-POLICY-005 | NUMERIC_POLICY | Tolerances carry a dimension (m versus m^2) |
| LES-POLICY-006 | NUMERIC_POLICY | A floor or cap must not silently override a requested error bound |
| LES-POLICY-007 | AUDIT_PROCESS | Trace the sole caller before reporting a count defect |
| LES-POLICY-008 | AUDIT_PROCESS | Reproduce floating-point flag and codegen claims at -O0 and -O2 |
| LES-POLICY-009 | API_CONTRACT | Every caller of a checked conversion must define its failure behavior |
| LES-POLICY-010 | NUMERIC_POLICY | Prove absolute epsilons at MAX_COORDINATE with non-degenerate inputs |
| LES-POLICY-011 | TEST_HYGIENE | Tests that pin a defect are rewritten in the same step as the fix |
| LES-POLICY-012 | CALLSITE_SWEEP | Fix every copy of a predicate and list unchanged same-class sites |
| LES-POLICY-013 | AUDIT_PROCESS | Backlog IDs are canonical; verdict table IDs are local |
| LES-MATH-001 | TRIG_REDUCTION | Never reduce a large angle by fmod with a rounded 2*pi |
| LES-MATH-002 | TRIG_REDUCTION | Evaluate sin and cos from the (hi, lo) remainder pair |
| LES-MATH-003 | CALLSITE_SWEEP | Fix all 20 composition sites at once and prove the count by grep |
| LES-MATH-004 | API_CONTRACT | Keep the public NaN gate; widen only inside an explicit internal path |
| LES-MATH-005 | DOC_ACCURACY | Numeric-bound comments must quote a measured maximum |
| LES-MATH-006 | API_CONTRACT | Document intentional radian residuals and pin them with frozen bits |
| LES-MATH-007 | TEST_HYGIENE | Use an independent oracle for accuracy tests; libm is a cross-check |
| LES-MATH-008 | CPP_BOUNDARY | Move guards of file-local numeric helpers into a testable private header |
| LES-MATH-009 | DETERMINISM | List every surviving libm call as a determinism exception |
| LES-INTERNAL-001 | NUMERIC_POLICY | Ordered equality must reject NaN before using !(a<b)&&!(b<a) |
| LES-INTERNAL-002 | API_CONTRACT | Misuse paths return quiet_NaN, not arbitrary finite sentinels |
| LES-INTERNAL-003 | API_CONTRACT | Document and debug-assert preconditions instead of widening int returns |
| LES-INTERNAL-004 | TEST_HYGIENE | Header-only exact predicates need direct production-symbol tests |
| LES-GEOMETRY-001 | NUMERIC_POLICY | Dimensionless DET_EPS scales with linear scale squared |
| LES-GEOMETRY-002 | API_CONTRACT | Test isfinite(det) before cofactor divide in matrix inverse |
| LES-GEOMETRY-003 | NUMERIC_POLICY | Matrix nearly_equals must reject non-finite entries before epsilon |
| LES-GEOMETRY-004 | API_CONTRACT | transform_bounds returns empty when any corner maps non-finitely |
| LES-GEOMETRY-005 | API_CONTRACT | Point2D divide siblings share is_zero_divisor; only +/-0 yield {+0,+0} |
| LES-GEOMETRY-006 | NUMERIC_POLICY | Point2D nearly_equals rejects non-finite tolerance and coordinates first |
| LES-GEOMETRY-007 | API_CONTRACT | Bounds2D query ops fail closed when any corner is non-finite |
| LES-GEOMETRY-008 | API_CONTRACT | Point2D normalized returns {NaN,NaN} when length is non-finite |
| LES-GEOMETRY-009 | API_CONTRACT | Intersection out-parameters unchanged on every failure path |
| LES-GEOMETRY-010 | NUMERIC_POLICY | Segment crossing window uses length-scaled param_on_segment |
| LES-GEOMETRY-011 | API_CONTRACT | Collinear overlap checks both segments on both supporting lines |
| LES-GEOMETRY-012 | API_CONTRACT | Segment closest-point APIs finite_pt-gate before projection clamp |
| LES-GEOMETRY-013 | TRIG_REDUCTION | normalize_angle maps to [0,TWO_PI) via reduce_pio2 not fmod |
| LES-GEOMETRY-014 | API_CONTRACT | clip_line_to_box rejects non-finite box corners and clipped endpoints |
| LES-GEOMETRY-015 | API_CONTRACT | extend_segment returns NaN endpoints when length is non-finite |
| LES-GEOMETRY-016 | API_CONTRACT | Geometry angle finite_pt-gates before atan2 |
| LES-GEOMETRY-017 | API_CONTRACT | Variable polygon offset scans every inset in the span |
| LES-GEOMETRY-018 | API_CONTRACT | Geometry signed_area documents NaN for non-finite vertices |
| LES-GEOMETRY-019 | API_CONTRACT | Bulge midpoint and length reject invalid input before chord fallback |
| LES-GEOMETRY-020 | API_CONTRACT | Bulge segment area uses quiet NaN not zero on non-finite input |
| LES-GEOMETRY-021 | API_CONTRACT | Bulge ring signed area scans full spans and propagates segment errors |
| LES-GEOMETRY-022 | NUMERIC_POLICY | Bulge_kind classifies from sagitta against GEOMETRIC_EPS |
| LES-GEOMETRY-023 | API_CONTRACT | Bulge tessellation returns empty on invalid input not finite chord |
| LES-GEOMETRY-024 | API_CONTRACT | Arc_segment_bounds keeps arc box Straight chord box else empty |
| LES-GEOMETRY-025 | API_CONTRACT | Circle intersection APIs preserve outputs and reject aliases |
| LES-GEOMETRY-026 | NUMERIC_POLICY | Circle intersection reach uses length_reaches not inline slack |

---

## Policy lessons (`policy`, closed at c1d496b / 9106f00)

### LES-POLICY-001 - Recompute unit conversions quoted in constant comments

- **Category**: `DOC_ACCURACY`
- **Anti-Pattern**: `ANGLE_EPS = 1e-9` rad carried the comment `~0.000057 deg`. The correct value is ~5.73e-8 deg, so the comment was ~995x too large. The archive itself also called the value a milliradian; the verdict contradicted that (the commented figure is microradian scale).
- **Verified Rule**: Recompute every unit conversion in a comment from the stored constant (rad to deg is value * 180 / pi) before archiving it as fact, including the unit prefix used in the audit text. A comment-only error is a documentation DEFECT and changes no runtime behavior.
- **Principle**: A figure in a comment that restates a constant in another unit is derived data: recompute it from the stored constant before it is written or archived.
- **Sweep**: Search: `grep -rnE 'constexpr (double|float).*(//|/\*).*[0-9]' nscad/include nscad/src`. Recompute every quoted conversion from the stored value.
- **Source Evidence**:
  - [verdict.md item 15](audits/mod-policy/8b747d5-2/verdict.md#L39) and [item 16](audits/mod-policy/8b747d5-2/verdict.md#L40)
  - [ACT-POLICY-001](actions/backlog.md#L22), FIXED (5de45e3)
  - `nscad/include/nscad/precision.hpp:33` (current comment states ~5.73e-8 deg)
- **Applies To**: an `inline constexpr double` constant whose comment quotes a converted value (rad to deg, m to um, ULP count)

### LES-POLICY-002 - Diff hand-written include lists against real includes

- **Category**: `HEADER_HYGIENE`
- **Anti-Pattern**: The prose list in the `kernel.h` header comment omitted 7 headers it actually includes (`policy.hpp`, `math.hpp`, `polygon_offset.hpp`, `offset_rings.hpp`, `polygon_slice.hpp`, `leader.hpp`, `mtext.hpp`). Separately, compiling `kernel.h` against only `-I nscad/include` fails because `nscad/version.hpp` is generated by CMake, not checked in.
- **Verified Rule**: Compare a hand-maintained header list with the actual `#include` lines mechanically. State headers reached only transitively as such (`semantic.hpp` is reached through `entities.hpp`). Audit compile checks must supply the generated `version.hpp` (CMake configure or a stub).
- **Principle**: A hand-written list of headers or contents is a second copy of the real include lines; compare the two mechanically.
- **Sweep**: Search: `grep -n '#include' nscad/include/kernel.h`; `grep -rnE '^//.*\.hpp' nscad/include`. Diff each comment list against the real `#include` lines of the same header.
- **Source Evidence**:
  - [verdict.md item 19](audits/mod-policy/8b747d5-2/verdict.md#L44)
  - [ACT-POLICY-002](actions/backlog.md#L23), FIXED (5de45e3)
  - [verdict.md C18](audits/mod-policy/c1d496b/verdict.md#L422)
  - `nscad/include/kernel.h:2-7` (current list), `nscad/include/nscad/entities.hpp:11`, `nscad/include/nscad/geometry.hpp:25`, `nscad/CMakeLists.txt:18-22`
- **Applies To**: a header comment that lists the headers it includes (`kernel.h` and any header with the same kind of list)

### LES-POLICY-003 - A guard test must fail when the guard is deleted

- **Category**: `TEST_HYGIENE`
- **Anti-Pattern**: `checked_stream_size` rejected negative sizes at its first guard, but the only negative test input (`-1`) reached that guard without detecting its removal, because another check would also have rejected the wrapped value. `LLONG_MIN` was never called. The 32-bit `SIZE_MAX` branch was compile-checked for i386 only and never executed.
- **Verified Rule**: For each guard, run a mutation probe (delete the guard, confirm a test fails) and choose inputs that isolate it (here a limit of `UINT64_MAX` with sizes `-1`, `LLONG_MIN + 1`, `LLONG_MIN`). Assert only the documented contract (false, output untouched). State compile-checked versus runtime-executed for width-dependent branches, and never claim 32-bit runtime coverage without a 32-bit run.
- **Principle**: A guard is tested only if deleting the guard makes a test fail; choose inputs that reach only that guard.
- **Sweep**: Search: `grep -rnE 'checked_(floor|ceil)_to_(int64|size)|checked_stream_size' nscad/include nscad/src`. For each guard run a delete-the-guard probe, then `grep -rn '<guard name>' nscad/tests` for an input that isolates it.
- **Source Evidence**:
  - [plan-mod-policy-2.md Q2](actions/plan-mod-policy-2.md#L169) and [Q4](actions/plan-mod-policy-2.md#L195)
  - [ACT-POLICY-008](actions/backlog.md#L29), FIXED (c1d496b)
  - verdict.md items [11](audits/mod-policy/8b747d5-2/verdict.md#L35), [34](audits/mod-policy/8b747d5-2/verdict.md#L65), [35](audits/mod-policy/8b747d5-2/verdict.md#L66)
  - `nscad/include/nscad/checked_cast.hpp:94` (negative guard), `nscad/include/nscad/checked_cast.hpp:97` (SIZE_MAX guard), `nscad/tests/persistence/hostile_characterization.cpp:490` (isolating test)
- **Applies To**: an input-rejecting guard (finite, sign or range check) in a checked conversion or size helper

### LES-POLICY-004 - One tolerance, one boundary convention, one shared predicate

- **Category**: `NUMERIC_POLICY`
- **Anti-Pattern**: The same threshold was applied with opposite operators at the boundary. `Transform2D::is_invertible` and `validate` required `abs(det) > DET_EPS` while `inverse` rejected only `abs(det) < DET_EPS`: at `det == 1e-12` `inverse` succeeded with a `1e12` factor and also accepted a NaN determinant. `Point2D::normalized()` treated length `<= GEOMETRIC_EPS` as zero while `Constraint.cpp` used strict `<` on `MIN_LEN_SQ`, so a 5 m `FixedDistance` collapsed to 0 m only at exactly `1e-6 m`. `PolygonSlice` kept equality in one place and dropped it in another.
- **Verified Rule**: Choose the inclusive or exclusive convention once. Derive secondary predicates from the primary one (`inverse` calls `is_invertible()`, which also rejects NaN). Unify squared-length tests with the inclusive `<= MIN_LEN_SQ` form used by `normalized()`. Add tests at the exact boundary and one ULP either side.
- **Principle**: One threshold has one boundary operator, and every sibling predicate is derived from the primary one instead of being re-spelled.
- **Sweep**: Search: `python3 scripts/query_index.py --tolerance MIN_LEN_SQ`; `python3 scripts/query_index.py --tolerance DET_EPS`; `grep -rnE 'policy::(MIN_LEN_SQ|DET_EPS|DENOM_EPS)' nscad/src nscad/include`. List the operator (`<`, `<=`, `>`, `>=`) at every hit; a threshold that appears with both an inclusive and an exclusive operator is a copy to unify.
- **Source Evidence**:
  - [verdict.md C03](audits/mod-policy/c1d496b/verdict.md#L93) and [C04](audits/mod-policy/c1d496b/verdict.md#L112)
  - [ACT-POLICY-009](actions/backlog.md#L35), [ACT-POLICY-010](actions/backlog.md#L36), [ACT-POLICY-014](actions/backlog.md#L40), [ACT-POLICY-015](actions/backlog.md#L41), all FIXED (9106f00)
  - [plan-mod-policy-3.md section 4](actions/plan-mod-policy-3.md#L366) and [section 6](actions/plan-mod-policy-3.md#L537)
  - `nscad/src/geometry/Transform2D.cpp:130`, `nscad/include/nscad/transform2d.hpp:115`, `nscad/src/constraint/Constraint.cpp:165`, `nscad/src/polygon/PolygonSlice.cpp:97`, `nscad/src/polygon/PolygonSlice.cpp:101`
  - Tests: `nscad/tests/geometry/transform2d_basics.cpp:312`, `nscad/tests/geometry/geometry_primitives.cpp:809`, `nscad/tests/geometry/constraint_solver.cpp:583`
- **Applies To**: a policy threshold (`DET_EPS`, `MIN_LEN_SQ`, `DENOM_EPS`) compared with `<` at one site and `<=` at another, or a sibling method that re-spells the primary predicate

### LES-POLICY-005 - Tolerances carry a dimension (m versus m^2)

- **Category**: `NUMERIC_POLICY`
- **Anti-Pattern**: The linear `GEOMETRIC_EPS` (1e-6 m) was compared with signed polygon area (m^2) at five sites. A valid thin trapezoid (height 2 um, area 7.5e-7 m^2, non-collapsed short edge) was classified not-CCW and its centroid fell back to the vertex average, an x error of 1/144 m (6.944 mm, 6944 times `GEOMETRIC_EPS`). `AREA_EPS = 1e-5` is a different quantity (R-tree tie-break) and would not have fixed it.
- **Verified Rule**: Every tolerance has a dimension. Compare areas with an m^2 constant (`MIN_LEN_SQ`), lengths with `GEOMETRIC_EPS`. Audit each use of a default-argument helper such as `is_zero` for the quantity being compared. Keep each operator when swapping constants. Residual: a fixed 1e-12 m^2 cut does not absorb shoelace noise of about 1 m^2 at `MAX_COORDINATE` (the old cut did not either).
- **Principle**: Every tolerance has a dimension: compare lengths with a length constant and squared quantities (area, `length_sq()`) with a squared constant.
- **Sweep**: Search: `python3 scripts/query_index.py --tolerance GEOMETRIC_EPS`; `grep -rnE 'policy::(is_zero|nearly_equal)\(' nscad/src nscad/include`. For each hit write down the compared quantity (m or m^2) and the constant used for it.
- **Source Evidence**:
  - [verdict.md C05](audits/mod-policy/c1d496b/verdict.md#L134)
  - [ACT-POLICY-011](actions/backlog.md#L37), FIXED (9106f00)
  - [plan-mod-policy-3.md section 8](actions/plan-mod-policy-3.md#L733) and [residuals](actions/plan-mod-policy-3.md#L936)
  - `nscad/src/polygon/Polygon.cpp:80`, `nscad/src/polygon/Polygon.cpp:84`, `nscad/src/polygon/Polygon.cpp:98`, `nscad/src/polygon/PolygonSlice.cpp:106-107`, `nscad/src/polygon/PolygonOffset.cpp:870`, test `nscad/tests/geometry/polygon_basics.cpp:104`
- **Applies To**: the default-argument `policy::is_zero` or `policy::nearly_equal` (or `GEOMETRIC_EPS`) applied to an area, signed area, cross product or `length_sq()`

### LES-POLICY-006 - A floor or cap must not silently override a requested error bound

- **Category**: `NUMERIC_POLICY`
- **Anti-Pattern**: `tessellate_bulge` clamped the angular step up to `MIN_ARC_STEP_RAD = 0.01 rad`, overriding `TESSELLATION_CHORD_ERROR = 0.01 m` for radii above 800.001667 m even below the 256-step cap. A quarter circle at R = 1e8 m had 159 points and a sagitta of 1235.477 m; a 0.0105 rad arc at R = 1e8 m had 3 points and 344.53 m. The header documented the 256-step cap but not the floor.
- **Verified Rule**: A clamp must not weaken a caller-supplied error bound. The bound holds below the documented step cap and is not guaranteed at the cap; document both. Test three regimes: below the cap (sagitta <= bound), a short arc at R = 1e8 m, and above the cap (257 points, no sagitta claim). Compute sagitta as `2 * R * sin(delta / 4)^2` (the `1 - cos` form cancels at large R).
- **Principle**: A floor, cap or clamp must never weaken a bound the caller asked for; document each cap and floor next to the bound it limits.
- **Sweep**: Search: `grep -rnE 'std::(max|min|clamp)\(|steps (<|>) ' nscad/src/geometry nscad/src/hatch`; `grep -rn 'TESSELLATION_CHORD_ERROR' nscad/src nscad/include`. Keep only hits that touch a caller-supplied tolerance, step or count, and test the regimes below, at and above the cap.
- **Source Evidence**:
  - [verdict.md C06](audits/mod-policy/c1d496b/verdict.md#L156)
  - [ACT-POLICY-005](actions/backlog.md#L26), FIXED (9106f00)
  - [plan-mod-policy-3.md section 3](actions/plan-mod-policy-3.md#L82) and [Q4](actions/plan-mod-policy-3.md#L130)
  - `nscad/src/geometry/Geometry.cpp:762-774` (no angular floor now), `nscad/src/geometry/Geometry.cpp:784-785` (step clamp), `nscad/include/nscad/geometry.hpp:641-645` (documented cap), test `nscad/tests/geometry/bulge.cpp:239`
- **Applies To**: a clamp (`std::max`, `std::min`, `std::clamp`, `if (steps > N)`) applied to a caller-supplied tolerance, step or error bound

### LES-POLICY-007 - Trace the sole caller before reporting a count defect

- **Category**: `AUDIT_PROCESS`
- **Anti-Pattern**: The internal audit reported an off-by-one (257 standalone points from `tessellate_bulge` versus a 256 comment) and four wrong comments in one header. Verification refuted both: the sole caller `tessellate_polyline` drops the shared start point of each arc and the closing point of a closed ring, so each arc adds at most 256 loop points, as documented.
- **Verified Rule**: Before logging a count or off-by-one defect, trace every caller transformation (deduplication of shared endpoints) and state the scope exactly: standalone function result versus per-loop accounting. Re-count 'N wrong comments' claims one by one; only two documentation defects were real.
- **Principle**: A count or off-by-one claim about a function result is valid only for the scope that was traced: the function alone, or the function plus what every caller does with the result.
- **Sweep**: Not a code search. Before logging such a claim, run `python3 scripts/query_index.py --callers <function>` and read every caller for deduplication or trimming of the result.
- **Source Evidence**:
  - [verdict.md C07](audits/mod-policy/c1d496b/verdict.md#L179)
  - verdict.md items [18](audits/mod-policy/8b747d5-2/verdict.md#L43) and [5b](audits/mod-policy/8b747d5-2/verdict.md#L29)
  - `nscad/src/geometry/Geometry.cpp:692-694`, `nscad/include/nscad/limits.hpp:74-75`
- **Applies To**: an audit claim of a count, off-by-one or comment-count defect on a function whose result a caller post-processes

### LES-POLICY-008 - Reproduce floating-point flag and codegen claims at -O0 and -O2

- **Category**: `AUDIT_PROCESS`
- **Anti-Pattern**: Three internal claims were contradicted by verification: `nearly_equal(+Inf, +Inf)` raising no `FE_INVALID` (it raises it at runtime; the zero flag came from `-O2` constant folding of literal infinities), `FE_INVALID` on `is_zero(sNaN)` attributed to `std::abs` (it comes from the ordered `<=` compare), and `std::floor` assumed to be a libm call (it lowers to the inline AArch64 `frintm`).
- **Verified Rule**: Reproduce exception-flag, intrinsic-lowering and codegen claims at `-O0` and `-O2` with non-foldable (volatile) inputs, and attribute the effect to an operation only after a flag probe or disassembly. Carry CONTRADICTED explanations forward as non-facts; the return-value results stay verified separately.
- **Principle**: A floating-point flag, intrinsic or codegen claim is a fact only when it is reproduced at -O0 and -O2 with non-foldable inputs.
- **Sweep**: Not a code search. Every audit claim that names `FE_*` flags, an intrinsic lowering or generated code gets a flag probe or disassembly at both optimization levels, with volatile inputs, before it is accepted.
- **Source Evidence**:
  - [verdict.md carry-forward](audits/mod-policy/c1d496b/verdict.md#L27) and [C01](audits/mod-policy/c1d496b/verdict.md#L39)
- **Applies To**: an audit claim about exception flags (`FE_INVALID`), `std::` intrinsics (`std::floor`, `std::abs`) or compiler codegen

### LES-POLICY-009 - Every caller of a checked conversion must define its failure behavior

- **Category**: `API_CONTRACT`
- **Anti-Pattern**: The policy conversion helpers always reject cleanly (false, output untouched), but three callers handle the failure differently: `tessellate_bulge` falls back to 256 steps, `HatchEngine` drops or clips pattern lines and counts them, and `MText::wrap` leaves `max_bytes = 0`, which means unbounded width, so an invalid or overflowing width silently disables wrapping.
- **Verified Rule**: Each call site of a checked conversion must choose and document one outcome: a bounded fallback, a counted and reported drop, or an error. A failure that silently changes semantics needs an owner decision. Closed via direct policy sync (`002b303`): ACT-POLICY-013 (`FIXED 0b77ecf`: `MText::wrap` performs lazy per-paragraph conversion and fails closed with empty lines on overflow) and ACT-POLICY-004 (`FIXED 70d9c77`: non-negative count-input contract kept and documented in `checked_cast.hpp:83-88`).
- **Principle**: Every call site of a checked conversion chooses and documents one failure outcome: a bounded fallback, a counted drop, or an error.
- **Sweep**: Search: `grep -rnE 'checked_(floor|ceil)_to_(int64|size)\(|checked_stream_size\(' nscad/src nscad/include`. For each hit read the branch taken when the call returns false and record which of the three outcomes it is.
- **Source Evidence**:
  - [verdict.md C15](audits/mod-policy/c1d496b/verdict.md#L343) and [C13](audits/mod-policy/c1d496b/verdict.md#L301)
  - [ACT-POLICY-013](actions/backlog.md#L39) FIXED (0b77ecf), [ACT-POLICY-004](actions/backlog.md#L25) FIXED (70d9c77)
  - `nscad/src/text/MText.cpp:68-137`, `nscad/src/hatch/HatchEngine.cpp:271-278`, `nscad/src/geometry/Geometry.cpp:779-785`
- **Applies To**: a call to `policy::checked_floor_to_int64`, `checked_ceil_to_int64`, `checked_floor_to_size`, `checked_ceil_to_size` or `checked_stream_size` whose false branch is undocumented or silently changes meaning

### LES-POLICY-010 - Prove absolute epsilons at MAX_COORDINATE with non-degenerate inputs

- **Category**: `NUMERIC_POLICY`
- **Anti-Pattern**: `DENOM_EPS = 1e-15` guards divide-by-zero, but 1 ULP at `MAX_COORDINATE = 1e8 m` is 1.49e-8, which is 1.49e7 times `DENOM_EPS`. A nearly parallel slice denominator with a 1-ULP rounding residue passes the guard and can divide by noise (no concrete `PolygonSlice` failure was reproduced). The archived algebraic identity checks were zero by construction and proved nothing, and no large-coordinate cancellation test was run.
- **Verified Rule**: Show the adequacy of an absolute epsilon with cancellation cases built from non-degenerate inputs near +/-1e8. Reject 'identity is zero by construction' as evidence. Contrast: `GEOMETRIC_EPS = 1e-6` is about 67 ULP at 1e8, which leaves headroom. Closed via direct policy sync (`002b303`): ACT-POLICY-012 and ACT-POLICY-016 (`FIXED 70d9c77`: `DENOM_EPS` remains a pure divide-by-zero guard while `PolygonSlice` clamps `t` into `[0, 1]` and pins `1e8` cancellation in `polygon_slice.cpp`).
- **Principle**: An absolute epsilon is adequate only when shown with non-degenerate cancellation inputs at the largest legal coordinate.
- **Sweep**: Search: `python3 scripts/query_index.py --tolerance DENOM_EPS`; `python3 scripts/query_index.py --tolerance UNDERFLOW_EPS`; `grep -rnE 'policy::(DENOM_EPS|UNDERFLOW_EPS)' nscad/src nscad/include`. Each hit needs an envelope proof at `MAX_COORDINATE` (1e8) built from non-degenerate inputs; an identity that is zero by construction is not a proof.
- **Source Evidence**:
  - [verdict.md C08](audits/mod-policy/c1d496b/verdict.md#L197)
  - [ACT-POLICY-012](actions/backlog.md#L38) FIXED (70d9c77), [ACT-POLICY-016](actions/backlog.md#L42) FIXED (70d9c77)
  - `nscad/include/nscad/precision.hpp:66`, `nscad/src/polygon/PolygonSlice.cpp:80-82`, `nscad/src/polygon/PolygonSlice.cpp:86-88`
- **Applies To**: an absolute (not scale-relative) epsilon guarding a divisor or determinant (`DENOM_EPS`, `UNDERFLOW_EPS`)

### LES-POLICY-011 - Tests that pin a defect are rewritten in the same step as the fix

- **Category**: `TEST_HYGIENE`
- **Anti-Pattern**: `Bulge_SagittaAboveDistIsArc` asserted exactly 3 points and an apex sample at `y = -2e-6` for a 2e-6 bulge with 1e-9 chord error, which locked the 0.01 rad floor (the step sagitta was about 500 times the requested bound). In the math module, tests pinned fmod-based sine and cosine bits at 1e7 and asserted bit-equality with an fmod twin.
- **Verified Rule**: List, per fix, every existing assertion that pins the defective value (file and line), and change them in the same step to range or truth-based assertions (point-count range, ULP distance to an oracle). Never keep a passing test that pins wrong behavior.
- **Principle**: A test that pins a defective value is changed in the same step as the fix to a range or truth-based assertion; a passing test is never kept for that reason.
- **Sweep**: Search: `python3 scripts/query_index.py --tests <function being fixed>`; `grep -rnF '<old value or constant>' nscad/tests`. Run both before the fix and list every assertion that pins the old value, with file and line.
- **Source Evidence**:
  - [plan-mod-policy-3.md Q3](actions/plan-mod-policy-3.md#L106)
  - [plan-math.md section 9](actions/plan-math.md#L779)
  - [ACT-MATH-007](actions/backlog.md#L56), FIXED (9b40265)
  - Current assertions: `nscad/tests/geometry/bulge.cpp:40` (point-count range), `nscad/tests/test_math_migration_geometry.cpp:180`, `nscad/tests/test_math_migration_edit.cpp:193`, `nscad/tests/test_math_migration_annotation.cpp:148`
- **Applies To**: an assertion in `nscad/tests` that asserts the exact defective value (point count, bits, apex sample) of the function being fixed

### LES-POLICY-012 - Fix every copy of a predicate and list unchanged same-class sites

- **Category**: `CALLSITE_SWEEP`
- **Anti-Pattern**: The `FixedDistance` ternary `length_sq < MIN_LEN_SQ` existed at four sites in `Constraint.cpp` (`:163`, `:437`, `:449`, `:457`); fixing only the line named in the backlog would have left the database solver broken. The same strict-`<` class remains in the Parallel and Perpendicular branches.
- **Verified Rule**: When a predicate class is fixed, grep every instance of the constant and operator pair, fix all copies in scope, and record each untouched same-class site as a residual with file and line. The next audit of the unit starts from that residual list. The six former strict-`<` residual sites in `Constraint.cpp` were unified to inclusive `detail::is_degenerate_length_sq` in `30d7c3e` (`nscad/src/constraint/Constraint.cpp:129`, `:145`, `:368`, `:412`, `:354`, `:398`).
- **Principle**: When a predicate class is fixed, every instance of the constant-and-operator pair is found and listed; Tree 3.2 decides which copies are fixed now and which are recorded as residuals with file and line.
- **Sweep**: Search: `python3 scripts/query_index.py --tolerance MIN_LEN_SQ`; `grep -rnE 'length_sq\(\) *(<|<=|>|>=) *policy::MIN_LEN_SQ' nscad/src nscad/include`. List every hit with its operator, then apply Tree 3.2 to each.
- **Source Evidence**:
  - [plan-mod-policy-3.md Q2 (section 6)](actions/plan-mod-policy-3.md#L549) and [residuals](actions/plan-mod-policy-3.md#L936)
  - `nscad/src/constraint/Constraint.cpp:129`, `nscad/src/constraint/Constraint.cpp:145`, `nscad/src/constraint/Constraint.cpp:354`, `nscad/src/constraint/Constraint.cpp:368`, `nscad/src/constraint/Constraint.cpp:398`, `nscad/src/constraint/Constraint.cpp:412`, fixed copies `nscad/src/constraint/Constraint.cpp:439`, `nscad/src/constraint/Constraint.cpp:451`, `nscad/src/constraint/Constraint.cpp:459`
- **Applies To**: the same constant-and-operator comparison (for example `length_sq() < policy::MIN_LEN_SQ`) repeated at several sites

### LES-POLICY-013 - Backlog IDs are canonical; verdict table IDs are local

- **Category**: `AUDIT_PROCESS`
- **Anti-Pattern**: The action table at the end of the `c1d496b` verdict numbers its rows `ACT-POLICY-001..009`, which collide with different backlog rows (for example verdict 001 is backlog 009, verdict 004 is backlog 005).
- **Verified Rule**: Cite backlog IDs only. Map any verdict-local numbering before planning: verdict 001 -> 009, 002 -> 010, 003 -> 011, 004 -> 005, 005 -> 012, 006 -> 013, 007 -> 014, 008 -> 015, 009 -> 016 (mapping stated in plan-mod-policy-3).
- **Principle**: A local id table in a verdict is not an identifier: cite backlog ids only and map any verdict-local numbering before planning.
- **Sweep**: Not a code search. Check every `ACT-` id used in a plan against `actions/backlog.md`; `grep -n 'ACT-' audits/*/*/verdict.md` hits in the final action table of a verdict are verdict-local.
- **Source Evidence**:
  - [plan-mod-policy-3.md ID map](actions/plan-mod-policy-3.md#L10)
  - [verdict.md action table](audits/mod-policy/c1d496b/verdict.md#L449)
  - [backlog.md](actions/backlog.md)
- **Applies To**: an `ACT-` id cited from the action table of a verdict instead of from `actions/backlog.md`

---

## Math lessons (`math`, closed at 9106f00 / 9b40265)

### LES-MATH-001 - Never reduce a large angle by fmod with a rounded 2*pi

- **Category**: `TRIG_REDUCTION`
- **Anti-Pattern**: `reduce_large_angle` returned `std::fmod(a, TWO_PI)` for |a| > 2^20 and callers fed it to an accurate `sincos`. The stored `TWO_PI` differs from the real 2*pi by 2.449e-16, so the phase error grows with turn count: the sine was 6371143 ULP (3.537e-10) wrong at 1e7, 1.417e-9 wrong at 1e8, the sign was wrong at 1e20, and the unit direction error of 3.90e-9 rad moved a point at radius 1e8 by 0.390 length units (about 3.90e5 times `ANGLE_ABS`).
- **Verified Rule**: Never reduce modulo a rounded double multiple of pi. Use multiword (Payne-Hanek) reduction whose cost does not depend on the exponent, and derive its error budget against the envelope (angle error times radius versus `GEOMETRIC_EPS`). The implemented reducer uses a 1280-bit 2/pi table and a 160-bit fraction, remainder error below 2^-120 rad.
- **Principle**: Never reduce an angle modulo a rounded double multiple of pi; use a reduction whose error budget is derived against the coordinate envelope.
- **Sweep**: Search: `grep -rnE 'std::fmod\(' nscad/src nscad/include`; `grep -rnE 'TWO_PI|reduce_large_angle' nscad/src nscad/include`. Every hit that reduces an angle is a copy.
- **Source Evidence**:
  - [verdict.md item 2](audits/math/9106f00/verdict.md#L70) and [item 8](audits/math/9106f00/verdict.md#L242)
  - [ACT-MATH-001](actions/backlog.md#L50), FIXED (9b40265)
  - [plan-math.md evidence](actions/plan-math.md#L73) and [section 3](actions/plan-math.md#L108)
  - `nscad/src/math/TrigPayneHanek.hpp:17-18` (table), `nscad/src/math/TrigPayneHanek.hpp:132` (reducer), `nscad/src/internal/angle_reduce.hpp:11-16`
- **Applies To**: an angle reduced with `fmod` or by subtracting a multiple of a double `TWO_PI`

### LES-MATH-002 - Evaluate sin and cos from the (hi, lo) remainder pair

- **Category**: `TRIG_REDUCTION`
- **Anti-Pattern**: Composing the public `sincos` with a helper that returns one reduced double cannot meet the 1 ULP contract: the tail is lost and the public kernel adds its own allowed 1 ULP.
- **Verified Rule**: For angles that can exceed 2^20, evaluate from the reduced pair with `kernel_sin` and `kernel_cos` (`sincos_reduced`). Inside 2^20 delegate to `math::sincos` bit-identically (including -0 and NaN) so frozen-bit tests do not change; +/-Inf and NaN give quiet NaN. `reduce_large_angle` is only a fold into (-pi, pi] and is not the 1 ULP path.
- **Principle**: Sine and cosine of an angle that can exceed 2^20 are evaluated from the (hi, lo) remainder pair, never from a single reduced double.
- **Sweep**: Search: `grep -rnE '(math::|std::)?(sincos|sin|cos)\(' nscad/src`; `python3 scripts/query_index.py --callers sincos_reduced`. Every hit whose argument is a stored or user-supplied angle must go through `detail::sincos_reduced`.
- **Source Evidence**:
  - [plan-math.md section 3 Q2](actions/plan-math.md#L108)
  - [ACT-MATH-003](actions/backlog.md#L52), FIXED (9b40265)
  - `nscad/src/math/TrigSinCos.cpp:135` (definition), `nscad/src/internal/angle_reduce.hpp:31` (declaration)
- **Applies To**: `sin`, `cos` or `sincos` of a stored or user-supplied angle that can exceed 2^20 rad

### LES-MATH-003 - Fix all 20 composition sites at once and prove the count by grep

- **Category**: `CALLSITE_SWEEP`
- **Anti-Pattern**: Twenty `sincos(reduce_large_angle(...))` expressions in nine functions (six files) shared the same defect. Fixing a subset would leave wrong geometry in rotation, bounds, grips, snaps, text and block explode.
- **Verified Rule**: Take the site set from the verifier's enumeration, replace every site in one step, and close with per-file grep counts: `reduce_large_angle` is 0 and `sincos_reduced` is 3, 5, 4, 3, 4, 1 (20 total) for `Transform2D.cpp`, `Entity.cpp`, `BlockMath.cpp`, `Grip.cpp`, `SnapEngine.cpp`, `MText.cpp`. Name similar sites left alone (cardinal `math::sincos` calls in `Entity.cpp`) and say why.
- **Principle**: A defect shared by a composition pattern is fixed at every site in one step, and the site count is proved by per-file search counts.
- **Sweep**: Search: `grep -rc 'reduce_large_angle' nscad/src | grep -v ':0$'`; `grep -rc 'sincos_reduced' nscad/src | grep -v ':0$'`. Closing counts: `reduce_large_angle` appears only in `nscad/src/internal/angle_reduce.hpp` (its definition and comment), and `sincos_reduced` is 3, 5, 4, 3, 4, 1 in `Transform2D.cpp`, `Entity.cpp`, `BlockMath.cpp`, `Grip.cpp`, `SnapEngine.cpp`, `MText.cpp` (20 sites).
- **Source Evidence**:
  - [ACT-MATH-002](actions/backlog.md#L51), FIXED (9b40265)
  - [plan-math.md section 4](actions/plan-math.md#L520) and [section 12](actions/plan-math.md#L1012)
  - `nscad/src/geometry/Transform2D.cpp:15`, `nscad/src/geometry/Entity.cpp:72`, `nscad/src/block/BlockMath.cpp:152`, `nscad/src/edit/Grip.cpp:68`, `nscad/src/snap/SnapEngine.cpp:386`, `nscad/src/text/MText.cpp:158`
- **Applies To**: a composition of two helpers whose combination loses the accuracy of one, such as `sincos(reduce_large_angle(x))`

### LES-MATH-004 - Keep the public NaN gate; widen only inside an explicit internal path

- **Category**: `API_CONTRACT`
- **Anti-Pattern**: Public `sin`, `cos`, `tan` and `sincos` return quiet NaN for |x| > 2^20, a valid design choice. The internal wrapper `reduce_large_angle` violated the assumption behind that gate by feeding large stored angles to the same functions.
- **Verified Rule**: When a public function rejects out-of-domain input with NaN, enumerate the internal wrappers whose callers can exceed the domain and resolve it inside the wrapper, not by widening the public contract. Document both contracts in the header.
- **Principle**: A public function keeps its rejection gate; an internal wrapper whose callers can exceed the domain handles it inside the wrapper.
- **Sweep**: Search: `grep -n 'NaN behavior' nscad/include/nscad/math.hpp`; `python3 scripts/query_index.py --callers sincos`. For each public function that returns NaN out of domain, read the internal callers for stored values that can exceed the domain.
- **Source Evidence**:
  - [verdict.md item 3](audits/math/9106f00/verdict.md#L105) and [item 9](audits/math/9106f00/verdict.md#L268)
  - [ACT-MATH-003](actions/backlog.md#L52), FIXED (9b40265)
  - [plan-math.md section 5](actions/plan-math.md#L609)
  - `nscad/include/nscad/math.hpp:20-29`
- **Applies To**: an internal wrapper that forwards stored values to a public function that returns NaN outside its domain (|x| > 2^20)

### LES-MATH-005 - Numeric-bound comments must quote a measured maximum

- **Category**: `DOC_ACCURACY`
- **Anti-Pattern**: The `reduce_pio2` comment claimed the remainder lies in [-pi/4, pi/4]. Measured: 509497 of 1335089 reductions exceed `fl(pi/4)`, the worst by 891814 ULP (about 9.90e-11 rad). The audit text first said 891302; that count was contradicted. Final sine and cosine stayed within 1 ULP, so no code defect existed.
- **Verified Rule**: Write bounds as measured (count, sample size, worst excess) and tie them to the output contract. Fix a false comment without touching a reducer whose outputs are verified. Recompute every count an audit quotes before archiving it.
- **Principle**: A numeric bound in a comment quotes a measured maximum with its sample size, and every count an audit quotes is recomputed before archiving.
- **Sweep**: Search: `grep -rnE 'lies in|within \[|in \[-' nscad/src/math nscad/include/nscad/math.hpp`. Check each stated range against a measurement.
- **Source Evidence**:
  - [verdict.md item 4](audits/math/9106f00/verdict.md#L130)
  - [ACT-MATH-004](actions/backlog.md#L53), FIXED (9b40265)
  - [plan-math.md section 6](actions/plan-math.md#L641)
  - `nscad/src/math/TrigReduce.hpp:68-71`
- **Applies To**: a comment that states a numeric range or bound for a computed value (the `reduce_pio2` remainder range)

### LES-MATH-006 - Document intentional radian residuals and pin them with frozen bits

- **Category**: `API_CONTRACT`
- **Anti-Pattern**: Kernel rotations use radian `sincos(fl(pi/2))`, whose cosine is the residual `0x3c91a62633145c07`, while `sin_deg` and `cos_deg` are exact at all 22,222,223 multiples of 90 in [-999999990, 999999990]. No geometry caller uses the degree API. The residual moves a point at radius 1e8 by about 6.1e-9 m, below `GEOMETRIC_EPS`.
- **Verified Rule**: Record an intentional inexactness at the API and pin it with a frozen-bit test. Do not reroute rotations through `sincos_deg` without an owner decision, because it changes frozen bits. The decision taken: document, do not reroute.
- **Principle**: An intentional inexactness is recorded at the API and pinned by a frozen-bit test; it is not rerouted without an owner decision.
- **Sweep**: Search: `python3 scripts/query_index.py --callers sin_deg`; `python3 scripts/query_index.py --callers cos_deg`; `python3 scripts/query_index.py --callers sincos_deg`; `grep -rn '0x3c91a62633145c07' nscad/tests`. Any caller of `sin_deg`, `cos_deg` or `sincos_deg` outside `nscad/src/math` is a reroute of rotations through the degree API and needs an owner decision.
- **Source Evidence**:
  - [verdict.md item 7](audits/math/9106f00/verdict.md#L206)
  - [ACT-MATH-005](actions/backlog.md#L54), FIXED (9b40265)
  - [plan-math.md section 7](actions/plan-math.md#L685)
  - `nscad/include/nscad/math.hpp:25-29`, `nscad/include/nscad/transform2d.hpp:52-55`, test `nscad/tests/test_math_migration_geometry.cpp:53`
- **Applies To**: an API with a knowingly inexact result (the radian `sincos(fl(pi/2))` residual) used where an exact variant exists

### LES-MATH-007 - Use an independent oracle for accuracy tests; libm is a cross-check

- **Category**: `TEST_HYGIENE`
- **Anti-Pattern**: The accuracy sweep stopped at [-100, 100] and compared with platform libm, which is not independent truth. Large-argument behavior up to 2^20 had no oracle, and tests pinned wrong fmod results.
- **Verified Rule**: Use an independently computed oracle table (integer Machin pi plus an exact Payne-Hanek reduction, rounded to nearest) with a `<= 1` ULP allowance. Build negative-x sine references by XOR of the sign bit, never OR (`sin(-10000)` and `sin(-1000000)` flip from negative to positive). Record known 1-ULP cases (`cos(1000)`, `cos(1e8)` differ from libm by 1 ULP). Add a libm sweep over [-2^20, 2^20] (100001 steps, 2 ULP) only as a platform cross-check.
- **Principle**: Accuracy tests use an independently computed oracle; the platform libm is only a cross-check.
- **Sweep**: Search: `grep -rnE 'std::(sin|cos|tan|fmod)\(' nscad/tests`. Keep hits that supply the expected value of an accuracy assertion.
- **Source Evidence**:
  - [ACT-MATH-009](actions/backlog.md#L58), FIXED (9b40265)
  - [plan-math.md evidence](actions/plan-math.md#L73) and [section 11](actions/plan-math.md#L968)
  - `nscad/tests/test_math_trig.cpp:235` (oracle), `nscad/tests/test_math_trig.cpp:270` (libm cross-check)
- **Applies To**: a test whose expected trig or reduction value is computed by the platform libm

### LES-MATH-008 - Move guards of file-local numeric helpers into a testable private header

- **Category**: `CPP_BOUNDARY`
- **Anti-Pattern**: `partial_bulge` (anonymous namespace in `EditTrim.cpp`) called `tan((f1 - f0) * sweep * 0.25)` with no range check, so |sweep| > 2^22 could exceed the `tan` domain (2^20). The case is unreachable from a finite bulge (sweep = 4*atan(bulge)), and the helper had no direct test.
- **Verified Rule**: Put the guard of a file-local numeric helper in a private header (`quarter_sweep_bulge`) so a unit test can call it. Derive the threshold from the callee domain (2^22 gives exactly 2^20, accepted) and test at equality and one ULP beyond, for both signs. A guard unreachable through public input is still a contract test of the caller gap.
- **Principle**: A guard of a file-local numeric helper lives in a private header so a unit test can call it; its threshold is derived from the callee domain.
- **Sweep**: Search: `grep -rnE '(std::|math::)?tan\(' nscad/src`; `ls nscad/src/internal`. For each call check the argument range against 2^20 and whether a test can reach the guard.
- **Source Evidence**:
  - [verdict.md item 12](audits/math/9106f00/verdict.md#L347)
  - [ACT-MATH-008](actions/backlog.md#L57), FIXED (9b40265)
  - [plan-math.md section 10](actions/plan-math.md#L868)
  - `nscad/src/internal/partial_bulge.hpp:12-19`, `nscad/src/edit/EditTrim.cpp:636`, test `nscad/tests/edit/edit_trim.cpp:250`
- **Applies To**: a file-local (anonymous namespace) numeric helper that calls `tan`, `sin`, `cos` or `sincos` with no range check

### LES-MATH-009 - List every surviving libm call as a determinism exception

- **Category**: `DETERMINISM`
- **Anti-Pattern**: The kernel trig sources are fixed, but libm `std::fmod` is platform dependent. Only one Apple clang and macOS libm were measured, so other platforms are INSUFFICIENT_EVIDENCE. After the math fix, `std::fmod` remained in `Geometry::normalize_angle` and `sincos_deg` (`Geometry::normalize_angle` later moved off `std::fmod` in `be05970`, see `LES-GEOMETRY-013`, leaving only `sincos_deg`).
- **Verified Rule**: Any libm call on a path that claims bit-identical output is a determinism exception and must be listed with file and line. Mark unmeasured platforms INSUFFICIENT_EVIDENCE. Kernel sources rely on `-ffp-contract=off` plus per-file pragmas. Residual list: `nscad/src/math/TrigSinCos.cpp:64` (`Geometry::normalize_angle` moved to `reduce_pio2` in `be05970`, `LES-GEOMETRY-013`).
- **Principle**: Any libm call on a path that claims bit-identical output is a determinism exception and is listed with file and line.
- **Sweep**: Search: `grep -rnE 'std::(fmod|sin|cos|tan|atan2?|sqrt|exp|log|pow|hypot)\(' nscad/src nscad/include`. Every hit on a path that claims bit-identical output goes into the residual list; unmeasured platforms stay INSUFFICIENT_EVIDENCE.
- **Source Evidence**:
  - [verdict.md item 10](audits/math/9106f00/verdict.md#L292) and [item 11](audits/math/9106f00/verdict.md#L319)
  - [ACT-MATH-006](actions/backlog.md#L55), FIXED (9b40265) for the large-angle branch only
  - [plan-math.md residuals](actions/plan-math.md#L1046)
  - `nscad/src/math/TrigSinCos.cpp:64`, `nscad/src/edit/Grip.cpp:75`, `nscad/CMakeLists.txt:420`
- **Applies To**: a libm call (`std::fmod`, `std::sin`, ...) on a path that promises bit-identical results across platforms

### LES-INTERNAL-001 - Ordered equality must reject NaN before using !(a<b)&&!(b<a)

- **Category**: `NUMERIC_POLICY`
- **Anti-Pattern**: `return !(a < b) && !(b < a);` without a NaN guard treats NaN as equal to finite values (IEEE ordered compare: both comparisons are false). `operator==` is avoided for `-Wfloat-equal` but the ordered form still needs an explicit `isnan` check.
- **Verified Rule**: `same_value` returns false when either operand is NaN; `same_point` delegates per coordinate. `+0` and `-0` remain equal via ordered compare on finite values.
- **Principle**: Ordered-compare equality written as `!(a < b) && !(b < a)` treats NaN as equal; reject NaN explicitly before using it.
- **Sweep**: Search: `grep -rnF '!(a < b) && !(b < a)' nscad/src nscad/include`; `grep -rnE '!\([A-Za-z_.]+ *< *[A-Za-z_.]+\) *&& *!\([A-Za-z_.]+ *< *[A-Za-z_.]+\)' nscad/src nscad/include`. List every copy and whether a NaN guard or an earlier `validate()` precedes it.
- **Source Evidence**:
  - [verdict.md item 5](audits/exact-predicates/9b40265/verdict.md#L460) (DEFECT)
  - [ACT-INTERNAL-001](actions/backlog.md#L64), [ACT-INTERNAL-008](actions/backlog.md#L71), FIXED (e84897a)
  - [plan-exact-predicates.md section 3](actions/plan-exact-predicates.md#L130)
  - `nscad/src/internal/exact_orient.hpp:112-120`
- **Applies To**: ordered-compare equality `!(a < b) && !(b < a)` with no NaN check before it

### LES-INTERNAL-002 - Misuse paths return quiet_NaN, not arbitrary finite sentinels

- **Category**: `API_CONTRACT`
- **Anti-Pattern**: Returning `4.0` on empty `BigInt` denominator or silently using `ANGLE_ABS` when `arc_angle_tol` receives a negative, NaN, or infinite radius hides caller bugs and poisons downstream geometry.
- **Verified Rule**: `div_term_to_double` asserts `!den.mag.limbs.empty()` in debug and returns `quiet_NaN` on empty denominator in all builds. `arc_angle_tol` keeps signed zero as `+Inf` radius semantics but returns `quiet_NaN` when `r` is not a positive finite radius.
- **Principle**: Misuse and out-of-domain paths return quiet NaN or a fail-closed result, never an arbitrary finite sentinel.
- **Sweep**: Search: `grep -rn 'quiet_NaN' nscad/src nscad/include`; `grep -rn 'assert(' nscad/src/internal`. In every function with a documented precondition, check that no branch returns a finite fallback constant.
- **Source Evidence**:
  - [verdict.md item 12](audits/exact-predicates/9b40265/verdict.md#L467) and [item 18](audits/exact-predicates/9b40265/verdict.md#L473)
  - [ACT-INTERNAL-005](actions/backlog.md#L68), [ACT-INTERNAL-006](actions/backlog.md#L69), FIXED (e84897a)
  - `nscad/src/internal/exact_crossing.hpp:238-246`, `nscad/src/internal/tolerance.hpp:54-62`
- **Applies To**: a function that returns a finite fallback constant (for example `4.0` or `ANGLE_ABS`) on empty, negative, NaN or infinite input

### LES-INTERNAL-003 - Document and debug-assert preconditions instead of widening int returns

- **Category**: `API_CONTRACT`
- **Anti-Pattern**: Changing `orient_sign` to return `NaN` or a fourth sentinel for out-of-range inputs breaks every `int` multiply/sign test at boolean and offset check call sites.
- **Verified Rule**: File-level and function comments state the `exact_range_ok` precondition; debug builds `assert` it at entry. Release builds do not check; callers must enforce range before calling. Return type stays `int` in `{-1, 0, +1}`.
- **Principle**: A precondition is documented in the header and asserted in debug builds; a narrow return type is not widened to carry an error.
- **Sweep**: Search: `grep -rn 'assert(' nscad/src/internal`; `python3 scripts/query_index.py --callers orient_sign`. Every caller of a predicate with a range precondition must enforce that range before the call.
- **Source Evidence**:
  - [verdict.md item 3](audits/exact-predicates/9b40265/verdict.md#L458) (DESIGN_DECISION)
  - [ACT-INTERNAL-003](actions/backlog.md#L66), FIXED (e84897a)
  - [plan-exact-predicates.md section 5](actions/plan-exact-predicates.md#L229)
  - `nscad/src/internal/exact_orient.hpp:3-7`, `nscad/src/internal/exact_orient.hpp:68-72`
- **Applies To**: a function that returns a small closed set (`int` in {-1, 0, +1}) and has an input-range precondition

### LES-INTERNAL-004 - Header-only exact predicates need direct production-symbol tests

- **Category**: `TEST_HYGIENE`
- **Anti-Pattern**: Relying only on transitive boolean/tolerance characterization tests leaves `orient_sign`, `same_value`, `arc_angle_tol`, and crossing helpers at Direct (0) AST coverage with no oracle pins for NaN, parameter boundaries, or tie cases.
- **Verified Rule**: Add `nscad/tests/internal/exact_predicates.cpp` calling production symbols in the three internal headers; register it in `kernel_tests` via `CMakeLists.txt`.
- **Principle**: A header-only predicate is called directly by a test of its production symbol; transitive tests do not count.
- **Sweep**: Search: `python3 scripts/query_index.py --tests orient_sign`; `ls nscad/src/internal nscad/tests/internal`. For each function in `nscad/src/internal/*.hpp` run `grep -rn '<name>' nscad/tests`; a function with no direct hit has no direct test.
- **Source Evidence**:
  - [verdict.md item 22](audits/exact-predicates/9b40265/verdict.md#L477) (TEST_GAP)
  - [ACT-INTERNAL-007](actions/backlog.md#L70), FIXED (e84897a)
  - [plan-exact-predicates.md section 8](actions/plan-exact-predicates.md#L483)
  - `nscad/tests/internal/exact_predicates.cpp:1`, `nscad/CMakeLists.txt:673`
- **Applies To**: an inline function in `nscad/src/internal/*.hpp` with no direct call in `nscad/tests`

## Geometry lessons (`transform2d`, closed at 3a57002)

### LES-GEOMETRY-001 - Dimensionless DET_EPS scales with linear scale squared

- **Category**: `NUMERIC_POLICY`
- **Anti-Pattern**: `Transform2D::is_invertible` compared `abs(det)` to an absolute `DET_EPS` floor. Uniform `scaling(1e6)` inside the coordinate envelope had `det = 1e12` and passed, but its inverse had `det = 1e-12`, failed the same absolute test, and broke edit round-trip through `transform_selection` even though both maps were well conditioned (see LES-POLICY-004, LES-POLICY-005, LES-POLICY-010).
- **Verified Rule**: Treat `DET_EPS` as a dimensionless factor on the linear part: singular when `abs(det)` is not strictly greater than `eps * scale * scale`, where `scale` is the largest absolute value among `m00`, `m01`, `m10`, `m11`. Document in `precision.hpp` that it is not an absolute determinant floor. Pin closure with uniform scale `1e6` and `1e8` forward-inverse round-trip tests inside the envelope.
- **Principle**: A dimensionless singularity threshold is applied to the scaled quantity (`abs(det)` against `eps * scale * scale`), not to the raw value.
- **Sweep**: Search: `python3 scripts/query_index.py --tolerance DET_EPS`; `grep -rnE 'abs\(.*det.*\)' nscad/src nscad/include`. Every determinant test against a fixed epsilon is a copy.
- **Source Evidence**:
  - [verdict.md item 8](audits/transform2d/e84897a/verdict.md#L232) and [item 18](audits/transform2d/e84897a/verdict.md#L482)
  - [ACT-GEOMETRY-002](actions/backlog.md#L78), [ACT-GEOMETRY-006](actions/backlog.md#L82), [ACT-GEOMETRY-010](actions/backlog.md#L86), FIXED (3a57002)
  - [plan-transform2d.md owner decision 2](actions/plan-transform2d.md#L17)
  - `nscad/include/nscad/precision.hpp:58-63`, `nscad/include/nscad/transform2d.hpp:111-137`, test `nscad/tests/geometry/transform2d_basics.cpp:360`
- **Applies To**: an `abs(det)` comparison against `DET_EPS` (or another fixed epsilon) without the squared linear-scale factor

### LES-GEOMETRY-002 - Test isfinite(det) before cofactor divide in matrix inverse

- **Category**: `API_CONTRACT`
- **Anti-Pattern**: `scaling(1e200)` produced a non-finite determinant after overflow, but `inverse` still divided cofactors by that value and returned `ok=true` with a zero matrix, letting callers multiply geometry by a broken map (see LES-POLICY-004 for the shared-predicate rule).
- **Verified Rule**: `inverse` checks `std::isfinite(det)` before any cofactor multiply or divide, then calls `is_invertible()`. On failure it returns identity with `ok=false`; `validate` and selection gates must agree. Test overflow scales that make `det` non-finite, not only exact zero determinants.
- **Principle**: An inverse, or a divide by any computed value, checks that the divisor is finite before the divide and then uses the same invertibility predicate as `validate`.
- **Sweep**: Search: `python3 scripts/query_index.py --callers is_invertible`; `grep -rnE 'determinant\(\)|1\.0 */ *det' nscad/src nscad/include`. Each cofactor or reciprocal divide needs `std::isfinite` on the divisor first.
- **Source Evidence**:
  - [verdict.md item 10](audits/transform2d/e84897a/verdict.md#L288)
  - [ACT-GEOMETRY-003](actions/backlog.md#L79), [ACT-GEOMETRY-011](actions/backlog.md#L87), FIXED (3a57002)
  - `nscad/src/geometry/Transform2D.cpp:129-155`, test `nscad/tests/geometry/transform2d_basics.cpp:385`
- **Applies To**: a divide by a determinant, length or other computed value with no `std::isfinite` check on that value first

### LES-GEOMETRY-003 - Matrix nearly_equals must reject non-finite entries before epsilon

- **Category**: `NUMERIC_POLICY`
- **Anti-Pattern**: `nearly_equals` compared only absolute entry differences to `eps` and returned true for `rotation(NaN)` against identity under default `GEOMETRIC_TOLERANCE`, contradicting `is_identity` and `validate`, which already reject non-finite maps (see LES-INTERNAL-001).
- **Verified Rule**: `nearly_equals` returns false when `eps` is non-finite or negative, or when any entry of either matrix is non-finite, before any difference test. Finite entries still match across `+0` and `-0` when within `eps`.
- **Principle**: A tolerance comparison over a composite value rejects a non-finite eps and non-finite entries before the difference test, and agrees with the sibling `validate`.
- **Sweep**: Search: `grep -rn 'nearly_equals' nscad/src nscad/include`. For each definition check that a non-finite or negative `eps` and non-finite entries return false before any difference test.
- **Source Evidence**:
  - [verdict.md item 9](audits/transform2d/e84897a/verdict.md#L259)
  - [ACT-GEOMETRY-001](actions/backlog.md#L77), [ACT-GEOMETRY-009](actions/backlog.md#L85), FIXED (3a57002)
  - `nscad/src/geometry/Transform2D.cpp:207-220`, test `nscad/tests/geometry/transform2d_basics.cpp:345`
- **Applies To**: `nearly_equals` (or another epsilon compare) over several numeric fields with no non-finite rejection

### LES-GEOMETRY-004 - transform_bounds returns empty when any corner maps non-finitely

- **Category**: `API_CONTRACT`
- **Anti-Pattern**: When a corner mapped to `Inf` or `NaN`, `transform_bounds` still built a finite axis-aligned box from the remaining corners, collapsing bounds width and hiding overflow in downstream spatial queries.
- **Verified Rule**: After mapping all four corners, return an empty `Bounds2D` if any mapped coordinate is not finite; do not shrink to a smaller finite hull. Empty input stays empty.
- **Principle**: A box built from mapped points is empty when any mapped point is non-finite; it never shrinks to the finite hull of the remaining points.
- **Sweep**: Search: `grep -rn '\.expand(' nscad/src`. `Bounds2D::expand(Point2D)` ignores non-finite points (`nscad/include/nscad/geometry.hpp:388`, `nscad/src/geometry/Bounds.cpp:34-47`), so every loop that expands a box with computed points needs its own non-finite test.
- **Source Evidence**:
  - [verdict.md item 12](audits/transform2d/e84897a/verdict.md#L343)
  - [ACT-GEOMETRY-005](actions/backlog.md#L81), [ACT-GEOMETRY-011](actions/backlog.md#L87), FIXED (3a57002)
  - `nscad/src/geometry/Transform2D.cpp:174-196`, test `nscad/tests/geometry/transform2d_basics.cpp:402`
- **Applies To**: a loop that builds a `Bounds2D` from computed (mapped, transformed, offset) points with `expand`

## Geometry lessons (`geometry-primitives`, closed at 0730f1e)

### LES-GEOMETRY-005 - Point2D divide siblings share is_zero_divisor; only +/-0 yield {+0,+0}

- **Category**: `API_CONTRACT`
- **Anti-Pattern**: `operator/` returned `{+0,+0}` for NaN and `+/-Inf` divisors via `!(s < 0 || s > 0)`, while `operator/=` used IEEE division for those divisors. Callers could see bit-different quotients and a NaN divisor was collapsed to the origin instead of `{NaN,NaN}` (see LES-POLICY-004, LES-INTERNAL-002).
- **Verified Rule**: Both operators call one `constexpr` helper `is_zero_divisor(s)` defined as `s <= 0.0 && s >= 0.0`, true only for `+0.0` and `-0.0`. Those divisors return `{+0,+0}` without dividing; every other divisor, including NaN and `+/-Inf`, uses IEEE `x/s` and `y/s` on both operators so results are bit-identical.
- **Principle**: Sibling operators that share a special case (divide by zero) call one helper for the predicate and otherwise use the same arithmetic.
- **Sweep**: Search: `grep -rnE 'operator/=?\(' nscad/include nscad/src`; `grep -rn 'is_zero_divisor' nscad/include nscad/src`. Every other divide operator or divide helper with its own zero test is a copy; compare results at +0, -0, NaN and Inf.
- **Source Evidence**:
  - [verdict.md item 2](audits/geometry-primitives/3a57002/verdict.md#L63) (GP-1)
  - [ACT-GEOMETRY-012](actions/backlog.md#L93), [ACT-GEOMETRY-016](actions/backlog.md#L97), FIXED (0730f1e)
  - [plan-geometry-primitives.md section 3](actions/plan-geometry-primitives.md#L67)
  - `nscad/include/nscad/geometry.hpp:290-303`, `nscad/include/nscad/geometry.hpp:348-350`, test `nscad/tests/geometry/geometry_primitives.cpp:880`
- **Applies To**: two or more operators or methods on one type that implement the same special case (divide by zero) with separate conditions

### LES-GEOMETRY-006 - Point2D nearly_equals rejects non-finite tolerance and coordinates first

- **Category**: `NUMERIC_POLICY`
- **Anti-Pattern**: `Point2D::nearly_equals` compared `abs(dx) <= tolerance` with no finiteness guard, so a finite point pair at tolerance `+Inf` was true and a non-finite coordinate could run `Inf - Inf` before the compare (Transform2D already rejected bad `eps` and entries; see LES-GEOMETRY-003).
- **Verified Rule**: Return false when `tolerance` is not finite or is negative, or when any coordinate of either point is non-finite, then keep the inclusive `abs(delta) <= tolerance` rule for finite inputs.
- **Principle**: A point or coordinate compare rejects a non-finite tolerance and non-finite coordinates first.
- **Sweep**: Search: `grep -rnE 'std::abs\(.*\) *<= *(tol|tolerance|eps)' nscad/src nscad/include`; `grep -rn 'nearly_equals' nscad/src nscad/include`. Check each hit for `std::isfinite` on the tolerance and on every coordinate before the compare.
- **Source Evidence**:
  - [verdict.md item 5](audits/geometry-primitives/3a57002/verdict.md#L141) (GP-2)
  - [ACT-GEOMETRY-013](actions/backlog.md#L94), [ACT-GEOMETRY-017](actions/backlog.md#L98), FIXED (0730f1e)
  - `nscad/src/geometry/Point.cpp:12-21`, test `nscad/tests/geometry/geometry_primitives.cpp:959`
- **Applies To**: `abs(delta) <= tolerance` on coordinates with no `std::isfinite` check on the tolerance or the coordinates

### LES-GEOMETRY-007 - Bounds2D query ops fail closed when any corner is non-finite

- **Category**: `API_CONTRACT`
- **Anti-Pattern**: A box with all-NaN corners had `empty == false`, every separation test failed, and `intersects` returned true against every finite box; `expand(const Bounds2D&)` could copy that poison onto an empty receiver (constructor and `expand(Point)` already refused non-finite input; see LES-GEOMETRY-004 for mapped corners).
- **Verified Rule**: `corners_finite` requires all four corner coordinates finite. `expand(const Bounds2D&)`, `intersects`, and both `contains` overloads return immediately (no merge, `intersects`/`contains` false) when either operand fails that test. Finite boxes keep the existing `policy::GEOMETRIC_EPS` separation logic.
- **Principle**: A query on a box with a non-finite corner fails closed (false, no merge) before any separation test.
- **Sweep**: Search: `grep -rn 'corners_finite' nscad/src`; `grep -rnE 'Bounds2D::(intersects|contains|expand)' nscad/src`. Any other function that compares `min_pt` and `max_pt` of a `Bounds2D` must reject a non-finite corner first.
- **Source Evidence**:
  - [verdict.md item 13](audits/geometry-primitives/3a57002/verdict.md#L338) (GP-3)
  - [ACT-GEOMETRY-014](actions/backlog.md#L95), [ACT-GEOMETRY-018](actions/backlog.md#L99), FIXED (0730f1e)
  - `nscad/src/geometry/Bounds.cpp:14-17`, `nscad/src/geometry/Bounds.cpp:49-60`, `nscad/src/geometry/Bounds.cpp:64-91`, test `nscad/tests/input_gate/bounds_non_finite.cpp:71`
- **Applies To**: a function that compares `Bounds2D` corners (`min_pt`, `max_pt`) with no finite-corner test

### LES-GEOMETRY-008 - Point2D normalized returns {NaN,NaN} when length is non-finite

- **Category**: `API_CONTRACT`
- **Anti-Pattern**: When `length_sq` overflow made `length()` `+Inf`, `normalized()` divided by `Inf` and returned `{+0,+0}`, conflating component overflow with the `{+0,+0}` short-vector sentinel from `policy::is_zero` (see LES-POLICY-004).
- **Verified Rule**: After `length()` is computed, if `!std::isfinite(len)` return `{quiet_NaN, quiet_NaN}` before `policy::is_zero(len)`. `{+0,+0}` remains only for finite length inside the `is_zero` branch. In-envelope vectors are unchanged because their length stays finite below overflow.
- **Principle**: A normalize or divide-by-length result tells overflow (non-finite length) apart from a short vector: overflow returns quiet NaN, not the short-vector sentinel.
- **Sweep**: Search: `python3 scripts/query_index.py --callers normalized`; `grep -rnE '/ *(len|length)( |;|\))' nscad/src nscad/include`. Each division by a computed length needs `std::isfinite(len)` before the `is_zero` test.
- **Source Evidence**:
  - [verdict.md item 8](audits/geometry-primitives/3a57002/verdict.md#L217) (GP-4, owner decision)
  - [ACT-GEOMETRY-015](actions/backlog.md#L96), FIXED (0730f1e)
  - [plan-geometry-primitives.md section 9](actions/plan-geometry-primitives.md#L619)
  - `nscad/src/geometry/Point.cpp:23-33`, `nscad/include/nscad/geometry.hpp:337-338`, test `nscad/tests/geometry/geometry_primitives.cpp:983`
- **Applies To**: a divide by a computed length where the length can overflow to infinity before the short-vector test

## Geometry distance and intersection lessons (`ga-distance-intersect`, closed at 0a2ff18)

### LES-GEOMETRY-009 - Intersection out-parameters unchanged on every failure path

- **Category**: `API_CONTRACT`
- **Anti-Pattern**: `Geometry::intersect_lines` and `Geometry::intersect_segments` wrote `out_intersection` before finiteness checks or after an overflow path, so a failure could leave a stale seed, a non-finite pair, or a hit from a parallel miss (`ov_preserved=0` on overflow in probe-matrix class 12).
- **Verified Rule**: Compute the candidate hit in a local `Point2D`; reject non-finite `det`, lengths, cross products, parameters, and the hit with `std::isfinite` and `finite_pt`; assign `out_intersection` only on success. The header documents that failures leave the out-parameter unchanged (`nscad/include/nscad/geometry.hpp:454-464`, `nscad/include/nscad/geometry.hpp:465-486`).
- **Principle**: A boolean geometry routine must not mutate out-parameters unless every success check has passed.
- **Sweep**: Search: `grep -rnE 'intersect_(lines|segments)|out_intersection' nscad/src nscad/include`. Each routine that fills an out `Point2D` on a false return needs a local-temp pattern.
- **Source Evidence**:
  - [verdict.md item 11](audits/ga-distance-intersect/0730f1e/verdict.md#L217) (Item 11), [item 12](audits/ga-distance-intersect/0730f1e/verdict.md#L234) (Item 12)
  - [ACT-GEOMETRY-024](actions/backlog.md#L110), [ACT-GEOMETRY-025](actions/backlog.md#L111), FIXED (0a2ff18)
  - EV:MEASURED audits/ga-distance-intersect/0730f1e/evidence/vf_gadi_nonfinite-O0.txt:30-37
  - EV:MEASURED audits/ga-distance-intersect/0730f1e/evidence/ga_b2_matrix-O0.txt:61
  - EV:MEASURED audits/ga-distance-intersect/0730f1e/evidence/ga_b3_matrix-O0.txt:42
  - EV:MEASURED audits/ga-distance-intersect/0730f1e/evidence/vf_gadi_scale-O0.txt:32-36
  - EV:MEASURED audits/ga-distance-intersect/0730f1e/evidence/ga_b2_scale-O0.txt:16-19
  - EV:MEASURED audits/ga-distance-intersect/0730f1e/evidence/ga_b3_scale-O0.txt:13-16
  - EV:SOURCE nscad/src/geometry/Geometry.cpp:159-164
  - EV:SOURCE nscad/src/geometry/Geometry.cpp:202-207
  - EV:SOURCE nscad/include/nscad/geometry.hpp:454-464
  - test `nscad/tests/input_gate/geometry_non_finite.cpp:14-36`
- **Applies To**: a function that returns `bool` and writes an intersection or hit into an out `Point2D` reference

### LES-GEOMETRY-010 - Segment crossing window uses length-scaled param_on_segment

- **Category**: `NUMERIC_POLICY`
- **Anti-Pattern**: `Geometry::intersect_segments` compared parameters `t` and `u` to `[-GEOMETRIC_EPS, 1 + GEOMETRIC_EPS]`, so a miss `0.5 m` beyond a `1e6 m` segment was accepted (`ok=1` while `param_on_segment=0`) while `0.5 um` misses on `0.1 m` segments were rejected (see LES-POLICY-005).
- **Verified Rule**: Accept a crossing only when `detail::param_on_segment(t, len1) && detail::param_on_segment(u, len2)`; clamp `t` into `[0, 1]` only after the window passes. Document the physical `GEOMETRIC_EPS` endpoint slack in the header.
- **Principle**: A segment-parameter tolerance is a distance only after it is multiplied by segment length; call the same length-scaled helper everywhere.
- **Sweep**: Search: `python3 scripts/query_index.py --tolerance GEOMETRIC_EPS`; `grep -rnE 'param_on_segment|GEOMETRIC_EPS.*[tu]|[- ]GEOMETRIC_EPS.*1\.0' nscad/src/geometry nscad/include`. List any compare on raw `t` or `u` without a length factor.
- **Source Evidence**:
  - [verdict.md item 13](audits/ga-distance-intersect/0730f1e/verdict.md#L253) (Item 13)
  - [ACT-GEOMETRY-026](actions/backlog.md#L112), FIXED (0a2ff18)
  - EV:MEASURED audits/ga-distance-intersect/0730f1e/evidence/vf_gadi_window-O0.txt:13-14
  - EV:MEASURED audits/ga-distance-intersect/0730f1e/evidence/vf_gadi_window-O0.txt:17-20
  - EV:MEASURED audits/ga-distance-intersect/0730f1e/evidence/vf_gadi_helpers-2-O0.txt:13
  - EV:MEASURED audits/ga-distance-intersect/0730f1e/evidence/ga_b3_scale-O0.txt:19
  - EV:SOURCE nscad/src/geometry/Geometry.cpp:199-200
  - EV:SOURCE nscad/src/internal/tolerance.hpp:39-40
  - EV:SOURCE LES-POLICY-005
  - test `nscad/tests/geometry/geometry_primitives.cpp:188-215`
- **Applies To**: an endpoint or on-segment test on a parameter `t` in `[0, 1]` without multiplying by segment length

### LES-GEOMETRY-011 - Collinear overlap checks both segments on both supporting lines

- **Category**: `API_CONTRACT`
- **Anti-Pattern**: `Geometry::segments_overlap` tested perpendicular distance of segment two against line one only, so swap of unequal near-collinear segments could return `true` forward and `false` swapped at `1e6 m` scale (`c8_forward_1e6 flag=1`, `c8_swapped_1e6 flag=0`).
- **Verified Rule**: After the parallel test, compute perpendicular distance of both endpoints of each segment against both supporting lines (`dist3`, `dist4` on line one; `dist1`, `dist2` on line two); reject when any distance exceeds `policy::GEOMETRIC_EPS` or is non-finite; then require 1D interval overlap on both axes via `detail::param_after_end` and `detail::param_before_start` (`nscad/src/geometry/Geometry.cpp:263-264`). The relation is symmetric in the two segments.
- **Principle**: A symmetric segment relation must apply the same geometric tests when the two segments are exchanged.
- **Sweep**: Search: `grep -rn 'segments_overlap\|segment.*overlap\|collinear' nscad/src nscad/include`. Each overlap predicate must pair perpendicular checks on both supporting lines.
- **Source Evidence**:
  - [verdict.md item 17](audits/ga-distance-intersect/0730f1e/verdict.md#L329) (Item 17)
  - [ACT-GEOMETRY-029](actions/backlog.md#L115), FIXED (0a2ff18)
  - EV:MEASURED audits/ga-distance-intersect/0730f1e/evidence/vf_gadi_symmetry-O0.txt:13-17
  - EV:MEASURED audits/ga-distance-intersect/0730f1e/evidence/vf_gadi_overlap_bool-O0.txt:20-21
  - EV:SOURCE nscad/src/geometry/Geometry.cpp:237-248
  - EV:SOURCE nscad/include/nscad/geometry.hpp:487-494
  - test `nscad/tests/geometry/geometry_primitives.cpp:240-258`
- **Applies To**: a boolean predicate on two segments that should be invariant under exchanging the two segments

### LES-GEOMETRY-012 - Segment closest-point APIs finite_pt-gate before projection clamp

- **Category**: `API_CONTRACT`
- **Anti-Pattern**: `Geometry::closest_point_on_segment` projected before finiteness checks, so `+/-Inf` query or endpoint coordinates clamped to finite segment endpoints (`pt=(10,0) finite=1` on `Inf` input) and `distance_to_segment` returned finite distances (`val=11.180339887498949 finite=1` on `Inf` endpoints; see LES-INTERNAL-002).
- **Verified Rule**: Gate `pt`, `seg_a`, and `seg_b` with `finite_pt` first; return `{quiet_NaN, quiet_NaN}` or quiet NaN before any dot-product clamp. Document the contract on both APIs in `geometry.hpp`.
- **Principle**: Segment projection must not turn non-finite input into a finite closest point or distance.
- **Sweep**: Search: `grep -rnE 'closest_point_on_segment|closest_on_segment|project_on_segment|distance_to_segment' nscad/src nscad/include`. Each copy needs the same `finite_pt` entry gate before `c1 <= 0` / `c1 >= c2` clamps.
- **Source Evidence**:
  - [verdict.md item 4](audits/ga-distance-intersect/0730f1e/verdict.md#L90) (Item 4), [item 7](audits/ga-distance-intersect/0730f1e/verdict.md#L147) (Item 7)
  - [ACT-GEOMETRY-020](actions/backlog.md#L106), [ACT-GEOMETRY-022](actions/backlog.md#L108), FIXED (335f131)
  - EV:MEASURED audits/ga-distance-intersect/0730f1e/evidence/vf_gadi_inf_cells-O0.txt:13-24
  - EV:MEASURED audits/ga-distance-intersect/0730f1e/evidence/vf_gadi_inf_cells-O0.txt:25-32
  - EV:MEASURED audits/ga-distance-intersect/0730f1e/evidence/vf_gadi_scale-O0.txt:29-30
  - EV:MEASURED audits/ga-distance-intersect/0730f1e/evidence/ga_b2_matrix-O0.txt:14
  - EV:SOURCE nscad/src/geometry/Geometry.cpp:99-100
  - EV:SOURCE nscad/src/geometry/Geometry.cpp:123-124
  - EV:SOURCE nscad/include/nscad/geometry.hpp:430-452
  - EV:SOURCE LES-INTERNAL-002
  - test `nscad/tests/input_gate/geometry_non_finite.cpp:200-256`
- **Applies To**: a closest-point-on-segment or point-to-segment distance helper with endpoint clamp branches

### LES-GEOMETRY-013 - normalize_angle maps to [0,TWO_PI) via reduce_pio2 not fmod

- **Category**: `TRIG_REDUCTION`
- **Anti-Pattern**: `Geometry::normalize_angle` used `std::fmod(rad, TWO_PI)` so at `1e7` rad the stored result was `2.7075436367120531` rad (ulp 877790 above the true `2*pi` remainder `2.707543636322236`) and at exact `TWO_PI` it returned `0` against remainder `6.283185307179586` (see LES-MATH-001).
- **Verified Rule**: Map into `[0, TWO_PI)` with `math::detail::reduce_pio2` / `reduce_pio2_large` and the local double-word helpers; fold only `out >= TWO_PI` to `0.0`; return quiet NaN for non-finite input. Document the interval on `geometry.hpp`.
- **Principle**: A public angle wrap into `[0, 2*pi)` uses the same Payne-Hanek remainder path as accurate trig, never `fmod` against a rounded `TWO_PI` constant.
- **Sweep**: Search: `grep -rnE 'normalize_angle|std::fmod\(' nscad/src/geometry nscad/include/nscad/geometry.hpp`; `python3 scripts/query_index.py --callers normalize_angle`. Every modulo reduction of a radian must use `reduce_pio2`.
- **Source Evidence**:
  - [verdict.md item 1](audits/ga-angle-clip-offset/8fc33c5/verdict.md#L18) (Item 1)
  - [ACT-GEOMETRY-044](actions/backlog.md#L144), FIXED (be05970)
  - EV:MEASURED audits/ga-angle-clip-offset/8fc33c5/evidence/vf_gaco_core-O0.txt:13
  - EV:MEASURED audits/ga-angle-clip-offset/8fc33c5/evidence/vf_gaco_callers-O0.txt:13-21
  - EV:SOURCE nscad/src/geometry/Geometry.cpp:297-363
  - EV:SOURCE nscad/include/nscad/geometry.hpp:516-518
  - EV:SOURCE LES-MATH-001
  - test `nscad/tests/geometry/normalize_angle_range.cpp:28-34`, `nscad/tests/geometry/normalize_angle_range.cpp:75-81`
- **Applies To**: a function that wraps a radian measure into `[0, TWO_PI)` for grip, snap, arc, or hatch logic

### LES-GEOMETRY-014 - clip_line_to_box rejects non-finite box corners and clipped endpoints

- **Category**: `API_CONTRACT`
- **Anti-Pattern**: `clip_line_to_box` returned `intersects=true` when a `Bounds2D` corner was NaN or `Inf` (`nan_minx hit=1` with finite enter/exit) or when a `DBL_MAX` span produced NaN enter/exit (`dmax_span hit=1 enter_x=nan`); `Bounds2D::contains` and `intersects` already fail closed on the same box (see LES-GEOMETRY-007).
- **Verified Rule**: Gate endpoints and both box corners with `finite_pt` before clipping; after computing enter/exit, return `intersects=false` unless both clipped points are finite. Document the reject rule on `geometry.hpp`.
- **Principle**: A line clip against an axis-aligned box must not report success when the box or the clipped segment endpoints are non-finite.
- **Sweep**: Search: `grep -rn 'clip_line_to_box\|ClipLineResult\|clip_edge' nscad/src nscad/include`. Each clipper must gate box corners and output finiteness before returning success.
- **Source Evidence**:
  - [verdict.md item 2](audits/ga-angle-clip-offset/8fc33c5/verdict.md#L40) (Item 2), [item 3](audits/ga-angle-clip-offset/8fc33c5/verdict.md#L60) (Item 3)
  - [ACT-GEOMETRY-045](actions/backlog.md#L145), [ACT-GEOMETRY-046](actions/backlog.md#L146), FIXED (be05970)
  - EV:MEASURED audits/ga-angle-clip-offset/8fc33c5/evidence/vf_gaco_core-O0.txt:15-28
  - EV:MEASURED audits/ga-angle-clip-offset/8fc33c5/evidence/vf_gaco_core-O0.txt:30-32
  - EV:MEASURED audits/ga-angle-clip-offset/8fc33c5/evidence/vf_gaco_sweep2-O0.txt:13
  - EV:MEASURED audits/ga-angle-clip-offset/8fc33c5/evidence/gaco_b1_extra-O0.txt:15-16
  - EV:SOURCE nscad/src/geometry/Geometry.cpp:365-417
  - EV:SOURCE nscad/include/nscad/geometry.hpp:505-506
  - EV:SOURCE LES-GEOMETRY-007
  - test `nscad/tests/input_gate/geometry_non_finite.cpp:289-306`
- **Applies To**: a Cohen-Sutherland or parametric line clip that returns a struct with an `intersects` flag

### LES-GEOMETRY-015 - extend_segment returns NaN endpoints when length is non-finite

- **Category**: `API_CONTRACT`
- **Anti-Pattern**: `extend_segment` on a `DBL_MAX` span kept the input endpoints (`dmax_out0x=0 dmax_out1x=1.7976931348623157e+308`) while `Point2D::normalized` returned NaN on the same vector (see LES-GEOMETRY-008).
- **Verified Rule**: If `v.length()` is not finite, return `{quiet_NaN, quiet_NaN}` for both endpoints before unit normalization. If `policy::is_zero(len)` on a finite segment, return `{p1, p2}` and document the sub-`GEOMETRIC_EPS` rule on `geometry.hpp`.
- **Principle**: Segment extension must not drop the requested extension when length overflows; non-finite length is an explicit NaN failure, not silent identity.
- **Sweep**: Search: `grep -rn 'extend_segment\|extend.*segment' nscad/src nscad/include`. Each copy needs `std::isfinite(len)` before divide and documents sub-eps behavior.
- **Source Evidence**:
  - [verdict.md item 5](audits/ga-angle-clip-offset/8fc33c5/verdict.md#L102), [verdict.md item 7](audits/ga-angle-clip-offset/8fc33c5/verdict.md#L144) (Items 5, 7)
  - [ACT-GEOMETRY-047](actions/backlog.md#L147), [ACT-GEOMETRY-051](actions/backlog.md#L151), FIXED (be05970)
  - EV:MEASURED audits/ga-angle-clip-offset/8fc33c5/evidence/vf_gaco_core-O0.txt:33
  - EV:MEASURED audits/ga-angle-clip-offset/8fc33c5/evidence/vf_gaco_sweep2-O0.txt:14
  - EV:SOURCE nscad/src/geometry/Geometry.cpp:419-432
  - EV:SOURCE nscad/include/nscad/geometry.hpp:507-511
  - EV:SOURCE LES-GEOMETRY-008
  - test `nscad/tests/input_gate/geometry_non_finite.cpp:308-314`
- **Applies To**: a helper that extends a segment along its direction by scalar distances

### LES-GEOMETRY-016 - Geometry angle finite_pt-gates before atan2

- **Category**: `API_CONTRACT`
- **Anti-Pattern**: `Geometry::angle` with a non-finite `from` coordinate returned finite directions (`pinf_x_out=3.1415926535897931` for `from=(+inf,0)`, `ninf_x_out=0` for `from=(-inf,0)`) while `is_angle_on_arc` fails closed on NaN angles.
- **Verified Rule**: Gate both endpoints with `finite_pt` and return quiet NaN before `math::atan2`; coincident finite endpoints still return `0`. Document the rule on `geometry.hpp`.
- **Principle**: A direction angle must not synthesize a finite bearing from a non-finite endpoint.
- **Sweep**: Search: `grep -rnE 'Geometry::angle|::angle\(.*Point2D' nscad/src nscad/include`. Each direction helper on points needs the same finiteness gate as arc predicates.
- **Source Evidence**:
  - [verdict.md item 13](audits/ga-angle-clip-offset/8fc33c5/verdict.md#L274) (Item 13)
  - [ACT-GEOMETRY-048](actions/backlog.md#L148), FIXED (5fbfe27)
  - EV:MEASURED audits/ga-angle-clip-offset/8fc33c5/evidence/vf_gaco_area2-O0.txt:14
  - EV:MEASURED audits/ga-angle-clip-offset/8fc33c5/evidence/gaco_b1_matrix-O0.txt:24-25
  - EV:SOURCE nscad/src/geometry/Geometry.cpp:290-295
  - EV:SOURCE nscad/include/nscad/geometry.hpp:513-515
  - test `nscad/tests/input_gate/geometry_non_finite.cpp:316-336`
- **Applies To**: a two-point direction or bearing function that feeds arc, snap, or dimension logic

### LES-GEOMETRY-017 - Variable polygon offset scans every inset in the span

- **Category**: `API_CONTRACT`
- **Anti-Pattern**: `offset_polygon_variable` validated only the first `n` inset distances, so an excess NaN past the vertex count still returned a four-vertex offset (`ov_nan_n=4` with a fifth NaN inset in the probe matrix).
- **Verified Rule**: Reject with an empty result when any entry in `edge_insets` is non-finite, including entries past the vertex count, before calling `offset_edges`. Document the full-span rule on `geometry.hpp`.
- **Principle**: A span-validated API must scan the entire span for non-finite scalars, not only the prefix used by the core algorithm.
- **Sweep**: Search: `grep -rn 'offset_polygon_variable\|offset_edges\|edge_insets' nscad/src nscad/include`. Each variable-offset entry point must loop all span elements for finiteness.
- **Source Evidence**:
  - [verdict.md item 9](audits/ga-angle-clip-offset/8fc33c5/verdict.md#L188) (Item 9)
  - [ACT-GEOMETRY-049](actions/backlog.md#L149), FIXED (5fbfe27)
  - EV:MEASURED audits/ga-angle-clip-offset/8fc33c5/evidence/vf_gaco_core-O0.txt:34
  - EV:MEASURED audits/ga-angle-clip-offset/8fc33c5/evidence/vf_gaco_core-O0.txt:40
  - EV:SOURCE nscad/src/geometry/Geometry.cpp:441-446
  - EV:SOURCE nscad/include/nscad/geometry.hpp:527-532
  - test `nscad/tests/input_gate/geometry_non_finite.cpp:361-379`
- **Applies To**: a function taking `std::span<const double>` distances that may be longer than the immediate vertex count

### LES-GEOMETRY-018 - Geometry signed_area documents NaN for non-finite vertices

- **Category**: `API_CONTRACT`
- **Anti-Pattern**: `Geometry::signed_area` returned NaN on non-finite vertices without a documented contract while `Polygon2D::signed_area` documents `0` for degenerate rings; callers could not rely on one rule.
- **Verified Rule**: Scan every vertex with `finite_pt` first; any NaN or Inf coordinate returns quiet NaN (including spans shorter than three). A finite span with fewer than three vertices still returns `0`. Document both rules on `geometry.hpp`; leave `Polygon2D::signed_area` unchanged.
- **Principle**: When two signed-area entry points differ on non-finite input, document the stricter rule explicitly instead of leaving it implicit.
- **Sweep**: Not a code search; read every `signed_area` declaration in `nscad/include/nscad/geometry.hpp` and `nscad/include/nscad/polygon.hpp` and confirm non-finite behavior is stated.
- **Source Evidence**:
  - [verdict.md item 11](audits/ga-angle-clip-offset/8fc33c5/verdict.md#L230) (Item 11)
  - [ACT-GEOMETRY-050](actions/backlog.md#L150), FIXED (5fbfe27)
  - EV:MEASURED audits/ga-angle-clip-offset/8fc33c5/evidence/vf_gaco_area2-O0.txt:13
  - EV:SOURCE nscad/src/geometry/Geometry.cpp:268-288
  - EV:SOURCE nscad/include/nscad/geometry.hpp:522-525
  - test `nscad/tests/input_gate/geometry_non_finite.cpp:338-359`
- **Applies To**: a free-function shoelace signed-area on a point span distinct from a polygon class method

### LES-GEOMETRY-019 - Bulge midpoint and length reject invalid input before chord fallback

- **Category**: `API_CONTRACT`
- **Anti-Pattern**: `bulge_midpoint` and `bulge_segment_length` returned the finite chord midpoint `(1, 0)` and length `2` on `(0, 0)-(2, 0)` with a NaN, `+Inf`, or `-Inf` bulge while `bulge_kind` was `Degenerate` and `bulge_arc` rejected the segment (`val_out_x=1 val_out=2 val_finite=1` on the NaN bulge drives; see LES-INTERNAL-002).
- **Verified Rule**: Gate endpoints with `finite_pt` and the bulge with `std::isfinite` first; call `bulge_arc` on `Arc` segments; on failure return quiet NaN unless the segment is finite Straight or finite short-chord Degenerate with a finite chord and a finite `(p1 + p2) * 0.5`. Document the contract on `geometry.hpp`.
- **Principle**: Bulge segment metrics must not publish finite chord values when classification already treated the bulge as invalid.
- **Sweep**: Search: `python3 scripts/query_index.py --callers bulge_midpoint`; `python3 scripts/query_index.py --callers bulge_segment_length`; `grep -rnE 'bulge_midpoint|bulge_segment_length' nscad/src nscad/include nscad/tests`. Every copy must match the `bulge_kind` / `bulge_arc` gate order of `Geometry.cpp`.
- **Source Evidence**:
  - [verdict.md item 7](audits/ga-bulge-arc/5fbfe27/verdict.md#L148) (Item 7), [item 8](audits/ga-bulge-arc/5fbfe27/verdict.md#L168) (Item 8)
  - [ACT-GEOMETRY-060](actions/backlog.md#L175), [ACT-GEOMETRY-061](actions/backlog.md#L176), FIXED (e633e43)
  - EV:MEASURED audits/ga-bulge-arc/5fbfe27/evidence/vf_gba_w1-O0.txt:13-16
  - EV:SOURCE nscad/src/geometry/Geometry.cpp:540-582
  - EV:SOURCE nscad/include/nscad/geometry.hpp:581-592
  - EV:SOURCE LES-INTERNAL-002
  - test `nscad/tests/geometry/bulge_arc_math.cpp:508-574`
- **Applies To**: a bulge segment helper that falls back to chord midpoint or chord length when `bulge_arc` fails

### LES-GEOMETRY-020 - Bulge segment area uses quiet NaN not zero on non-finite input

- **Category**: `API_CONTRACT`
- **Anti-Pattern**: `bulge_segment_area` returned the finite sentinel `0` on NaN or Inf coordinates or bulge while `bulge_midpoint` and `bulge_segment_length` on the same drives were quiet NaN or `+Inf`, and returned `0` on DBL_MAX or `1e300` overflow while `bulge_kind` still classified `Arc` (`nan_x_out=0`, `dmax_out=0`, `huge_kind=1`; see LES-INTERNAL-002, Tree-3.1).
- **Verified Rule**: Apply the same non-finite and overflow gates as `bulge_segment_length`; return area `0` only on finite Straight or finite short-chord Degenerate segments with no arc; return quiet NaN on any other invalid or overflowing input, including a non-finite computed circular-segment area.
- **Principle**: Zero area must not mask invalid bulge input when sibling segment metrics already signal failure.
- **Sweep**: Search: `python3 scripts/query_index.py --callers bulge_segment_area`; `grep -rn 'bulge_segment_area' nscad/src nscad/include nscad/tests`. Each callsite must propagate quiet NaN from the callee.
- **Source Evidence**:
  - [verdict.md item 9](audits/ga-bulge-arc/5fbfe27/verdict.md#L188) (Item 9), [item 10](audits/ga-bulge-arc/5fbfe27/verdict.md#L208) (Item 10)
  - [ACT-GEOMETRY-062](actions/backlog.md#L177), [ACT-GEOMETRY-063](actions/backlog.md#L178), FIXED (6cc6630)
  - EV:MEASURED audits/ga-bulge-arc/5fbfe27/evidence/vf_gba_w1-O0.txt:17-26
  - EV:MEASURED audits/ga-bulge-arc/5fbfe27/evidence/vf_gba_sign-O0.txt:14
  - EV:SOURCE nscad/src/geometry/Geometry.cpp:584-618
  - EV:SOURCE nscad/include/nscad/geometry.hpp:593-599
  - EV:SOURCE LES-INTERNAL-002
  - test `nscad/tests/geometry/bulge_arc_math.cpp:578-614`
- **Applies To**: a signed circular-segment area helper on a polyline bulge segment

### LES-GEOMETRY-021 - Bulge ring signed area scans full spans and propagates segment errors

- **Category**: `API_CONTRACT`
- **Anti-Pattern**: `bulge_ring_signed_area` absorbed a NaN or Inf bulge as segment area `0`, returned `0` on a one-point NaN span before scanning vertices, ignored excess poisoned bulges past the vertex count, and returned `0` when a `DBL_MAX` vertex or bulge overflowed (`nan_first_ring=4`, `ONENAN ring=0`, `over_nan_out=3.1415926535897931`, `dmax_out=0`; see LES-GEOMETRY-017, LES-GEOMETRY-018).
- **Verified Rule**: Scan every vertex with `finite_pt` and every bulge in the full span with `std::isfinite` before the `n < 2` return; accumulate shoelace area and each `bulge_segment_area`, returning quiet NaN when any intermediate value is non-finite. Document vertex scan, full bulges span, short-span `0`, and overflow on `geometry.hpp`.
- **Principle**: A ring aggregator must validate every parallel span element before early length returns and must not treat a failed segment as zero area.
- **Sweep**: Search: `python3 scripts/query_index.py --callers bulge_ring_signed_area`; `grep -rn 'bulge_ring_signed_area' nscad/src nscad/include nscad/tests`. Parallel-span APIs must scan the entire bulges span like `offset_polygon_variable` (LES-GEOMETRY-017).
- **Source Evidence**:
  - [verdict.md item 11](audits/ga-bulge-arc/5fbfe27/verdict.md#L228) (Item 11), [item 12](audits/ga-bulge-arc/5fbfe27/verdict.md#L248) (Item 12), [item 13](audits/ga-bulge-arc/5fbfe27/verdict.md#L268) (Item 13), [item 14](audits/ga-bulge-arc/5fbfe27/verdict.md#L288) (Item 14), [item 20](audits/ga-bulge-arc/5fbfe27/verdict.md#L408) (Item 20)
  - [ACT-GEOMETRY-064](actions/backlog.md#L179), [ACT-GEOMETRY-065](actions/backlog.md#L180), [ACT-GEOMETRY-066](actions/backlog.md#L181), [ACT-GEOMETRY-067](actions/backlog.md#L182), [ACT-GEOMETRY-075](actions/backlog.md#L190), FIXED (6cc6630)
  - EV:MEASURED audits/ga-bulge-arc/5fbfe27/evidence/vf_gba_w1-O0.txt:27-35
  - EV:SOURCE nscad/src/geometry/Geometry.cpp:620-652
  - EV:SOURCE nscad/include/nscad/geometry.hpp:600-609
  - EV:SOURCE LES-GEOMETRY-017
  - EV:SOURCE LES-GEOMETRY-018
  - test `nscad/tests/geometry/bulge_arc_math.cpp:618-660`
- **Applies To**: a signed ring area built from shoelace plus per-segment bulge corrections over parallel point and bulge spans

### LES-GEOMETRY-022 - Bulge_kind classifies from sagitta against GEOMETRIC_EPS

- **Category**: `NUMERIC_POLICY`
- **Anti-Pattern**: Comparing a raw bulge magnitude against a dimensionless epsilon in each consumer, so a small bulge on a long chord could be misclassified as straight or arc independently in different helpers.
- **Verified Rule**: Classify only in `bulge_kind`: reject non-finite input first; compute sagitta `0.5 * std::abs(bulge) * chord`; return `Straight` when sagitta is at most `GEOMETRIC_EPS`, `Degenerate` when the chord is at most `GEOMETRIC_EPS`, otherwise `Arc`. `is_arc_bulge` compares to `BulgeKind::Arc` only. Document the rule on `geometry.hpp`.
- **Principle**: One dimensioned sagitta test against `GEOMETRIC_EPS` decides whether a bulge segment is straight, arc, or degenerate for every consumer.
- **Sweep**: Search: `grep -rnE 'bulge_kind|is_arc_bulge|BULGE_EPS|GEOMETRIC_EPS.*bulge' nscad/src nscad/include`; `python3 scripts/query_index.py --callers bulge_kind`. No consumer may compare `|bulge|` to its own threshold instead of calling `bulge_kind`.
- **Source Evidence**:
  - [verdict.md item 1](audits/ga-bulge-arc/5fbfe27/verdict.md#L28) (Item 1), [item 2](audits/ga-bulge-arc/5fbfe27/verdict.md#L48) (Item 2)
  - EV:MEASURED audits/ga-bulge-arc/5fbfe27/evidence/vf_gba_w1-O0.txt:13-14
  - EV:MEASURED audits/ga-bulge-arc/5fbfe27/evidence/vf_gba_w1-O0.txt:36-39
  - EV:SOURCE nscad/src/geometry/Geometry.cpp:462-485
  - EV:SOURCE nscad/include/nscad/geometry.hpp:409-416
  - EV:SOURCE nscad/include/nscad/geometry.hpp:570-575
  - EV:SOURCE Tree-1.1
  - EV:SOURCE Tree-1.3
  - test `nscad/tests/geometry/bulge.cpp:352-383`
- **Applies To**: any polyline bulge consumer before calling `bulge_arc` or chord fallbacks

### LES-GEOMETRY-023 - Bulge tessellation returns empty on invalid input not finite chord

- **Category**: `API_CONTRACT`
- **Anti-Pattern**: `tessellate_polyline` copied poisoned vertices into a 2-point result and kept a 13- or 15-point semicircle when an excess NaN or Inf bulge was present; `tessellate_bulge` returned the finite chord `(0,0)-(2,0)` on a NaN, `+Inf`, or `-Inf` bulge while `bulge_midpoint` returned quiet NaN on the same drive (`tp_open_nan_v0 n=2 p0x=nan`, `fam_nan_bulge tb_n=2`; see LES-GEOMETRY-019, Tree-2.2, Tree-4.1.4).
- **Verified Rule**: Scan every vertex with `finite_pt`, every bulge in the full span with `std::isfinite`, and require finite `max_chord_error > 0` before tessellation; return empty on any invalid input, overflowing chord, or Arc overflow. A valid Arc tessellates; a finite Straight or finite short-chord Degenerate segment with valid tolerance keeps the chord `{p1, p2}` or the polyline finite vertices. Document both APIs on `geometry.hpp`.
- **Principle**: Tessellation must use the same invalid-input channel as bulge segment metrics and must not publish finite geometry built from poisoned vertices or bulges.
- **Sweep**: Search: `python3 scripts/query_index.py --callers tessellate_polyline`; `python3 scripts/query_index.py --callers tessellate_bulge`; `grep -rnE 'tessellate_polyline|tessellate_bulge' nscad/src nscad/include nscad/tests`. Every copy must scan parallel bulges spans like `bulge_ring_signed_area` (LES-GEOMETRY-021).
- **Source Evidence**:
  - [verdict.md item 1](audits/ga-tessellate-curves/6cc6630/verdict.md#L29) (Item 1), [item 2](audits/ga-tessellate-curves/6cc6630/verdict.md#L49) (Item 2), [item 3](audits/ga-tessellate-curves/6cc6630/verdict.md#L69) (Item 3), [item 4](audits/ga-tessellate-curves/6cc6630/verdict.md#L89) (Item 4)
  - [ACT-GEOMETRY-076](actions/backlog.md#L196), [ACT-GEOMETRY-077](actions/backlog.md#L197), [ACT-GEOMETRY-078](actions/backlog.md#L198), [ACT-GEOMETRY-079](actions/backlog.md#L199), [ACT-GEOMETRY-072](actions/backlog.md#L187), FIXED (1627967)
  - EV:MEASURED audits/ga-tessellate-curves/6cc6630/evidence/vf_gtc_core-O0.txt:15-19
  - EV:MEASURED audits/ga-tessellate-curves/6cc6630/evidence/vf_gtc_core-O0.txt:20-22
  - EV:MEASURED audits/ga-tessellate-curves/6cc6630/evidence/vf_gtc_core-O0.txt:28-31
  - EV:MEASURED audits/ga-tessellate-curves/6cc6630/evidence/vf_gtc_core-O0.txt:32-34
  - EV:MEASURED audits/ga-tessellate-curves/6cc6630/evidence/vf_gtc_core-O0.txt:36
  - EV:MEASURED audits/ga-tessellate-curves/6cc6630/evidence/vf_gtc_core-O0.txt:39-43
  - EV:MEASURED audits/ga-tessellate-curves/6cc6630/evidence/vf_gtc_cells-O0.txt:14-17
  - EV:MEASURED audits/ga-tessellate-curves/6cc6630/evidence/vf_gtc_cells-O0.txt:19-22
  - EV:MEASURED audits/ga-tessellate-curves/6cc6630/evidence/vf_gtc_cells-O0.txt:23-26
  - EV:SOURCE nscad/src/geometry/Geometry.cpp:654-697
  - EV:SOURCE nscad/src/geometry/Geometry.cpp:739-801
  - EV:SOURCE nscad/include/nscad/geometry.hpp:610-623
  - EV:SOURCE nscad/include/nscad/geometry.hpp:634-645
  - EV:SOURCE LES-GEOMETRY-021
  - EV:SOURCE Tree-4.1.4
  - test `nscad/tests/geometry/bulge_polyline_shapes.cpp:205-289`
- **Applies To**: a polyline or bulge-segment tessellation entry that consumes parallel point and bulge spans

### LES-GEOMETRY-024 - Arc_segment_bounds keeps arc box Straight chord box else empty

- **Category**: `API_CONTRACT`
- **Anti-Pattern**: `arc_segment_bounds` returned the non-empty chord box min `(0,0)` max `(2,0)` on a NaN, `+Inf`, or `-Inf` bulge and published max x `1.7976931348623157e+308` on a `DBL_MAX` endpoint while `bulge_kind` was Degenerate or `bulge_arc` failed (`box_nan_bulge empty=0 maxx=2`, `box_dmax_p2 empty=0`; see LES-GEOMETRY-019).
- **Verified Rule**: Gate `p1`, `p2`, and `bulge` with `finite_pt` and `std::isfinite` first; on a successful `bulge_arc` return the arc box; when `bulge_arc` fails, return the finite chord box only for a finite Straight or finite short-chord Degenerate segment and otherwise return empty `Bounds2D{}` on non-finite chord length or `BulgeKind::Arc` overflow. Document arc box, chord box, Straight, and short-chord Degenerate on `geometry.hpp`.
- **Principle**: A bulge bounding-box helper must expose the same keep classes as segment metrics and must not equate every degenerate failure with the chord box.
- **Sweep**: Search: `python3 scripts/query_index.py --callers arc_segment_bounds`; `grep -rn 'arc_segment_bounds' nscad/src nscad/include nscad/tests`. Every callsite inherits the `bulge_kind` / `bulge_arc` gate order of `Geometry.cpp`.
- **Source Evidence**:
  - [verdict.md item 5](audits/ga-tessellate-curves/6cc6630/verdict.md#L109) (Item 5), [item 6](audits/ga-tessellate-curves/6cc6630/verdict.md#L129) (Item 6)
  - [ACT-GEOMETRY-080](actions/backlog.md#L200), [ACT-GEOMETRY-081](actions/backlog.md#L201), [ACT-GEOMETRY-070](actions/backlog.md#L185), FIXED (ccc7519)
  - EV:MEASURED audits/ga-tessellate-curves/6cc6630/evidence/vf_gtc_core-O0.txt:14
  - EV:MEASURED audits/ga-tessellate-curves/6cc6630/evidence/vf_gtc_core-O0.txt:20
  - EV:MEASURED audits/ga-tessellate-curves/6cc6630/evidence/vf_gtc_core-O0.txt:20-22
  - EV:MEASURED audits/ga-tessellate-curves/6cc6630/evidence/vf_gtc_core-O0.txt:25
  - EV:MEASURED audits/ga-tessellate-curves/6cc6630/evidence/vf_gtc_core-O0.txt:23
  - EV:MEASURED audits/ga-tessellate-curves/6cc6630/evidence/vf_gtc_core-O0.txt:47-49
  - EV:MEASURED audits/ga-tessellate-curves/6cc6630/evidence/vf_gtc_core-O0.txt:50-51
  - EV:MEASURED audits/ga-tessellate-curves/6cc6630/evidence/vf_gtc_core-O0.txt:52
  - EV:MEASURED audits/ga-tessellate-curves/6cc6630/evidence/vf_gtc_cells-O0.txt:28-30
  - EV:MEASURED audits/ga-tessellate-curves/6cc6630/evidence/vf_gtc_callers-O0.txt:22-25
  - EV:SOURCE nscad/src/geometry/Geometry.cpp:699-737
  - EV:SOURCE nscad/include/nscad/geometry.hpp:629-633
  - EV:SOURCE LES-GEOMETRY-019
  - EV:SOURCE Tree-4.1.4
  - test `nscad/tests/input_gate/geometry_non_finite.cpp:383-420`
- **Applies To**: a bulge-segment axis-aligned bounds helper used by entity dispatch or validation

### LES-GEOMETRY-025 - Circle intersection APIs preserve outputs and reject aliases

- **Category**: `API_CONTRACT`
- **Anti-Pattern**: `intersect_line_circle` and `intersect_circle_circle` wrote `out_i1` as `(nan,nan)` on a `DBL_MAX` overflow miss while `out_i2` kept its seed (`lc_dmax i1x=nan`, `cc_dmax_radii i1x=nan`); aliasing `out_i1` with `out_i2` kept `out_count=2` while a single object held the second hit (`lc_alias_unit bothx=1`, `cc_alias_unit bothx=0.5`; extends LES-GEOMETRY-009).
- **Verified Rule**: If `&out_i1 == &out_i2`, set `out_count=0` and return false without modifying the aliased object. Otherwise compute hits in local temporaries, validate every hit with `finite_pt`, and assign `out_i1`, `out_i2`, and `out_count` only on success; failures leave the seeded out-parameters unchanged and set `out_count=0`. Document preservation and distinct objects on `geometry.hpp` for `intersect_line_circle`, `intersect_circle_circle`, and `intersect_line_arc`.
- **Principle**: Multi-hit intersection APIs must never mutate caller storage on a miss and must signal aliased outputs as failure.
- **Sweep**: Search: `python3 scripts/query_index.py --callers intersect_line_circle`; `python3 scripts/query_index.py --callers intersect_circle_circle`; `python3 scripts/query_index.py --callers intersect_line_arc`; `grep -rnE 'intersect_line_circle|intersect_circle_circle|intersect_line_arc' nscad/src nscad/include nscad/tests`. Callers must use distinct local hit objects before filtering (for example `intersect_line_arc` at `Geometry.cpp:925-927`).
- **Source Evidence**:
  - [verdict.md item 7](audits/ga-tessellate-curves/6cc6630/verdict.md#L149) (Item 7), [item 8](audits/ga-tessellate-curves/6cc6630/verdict.md#L169) (Item 8), [item 9](audits/ga-tessellate-curves/6cc6630/verdict.md#L189) (Item 9)
  - [ACT-GEOMETRY-082](actions/backlog.md#L202), [ACT-GEOMETRY-083](actions/backlog.md#L203), [ACT-GEOMETRY-084](actions/backlog.md#L204), [ACT-GEOMETRY-042](actions/backlog.md#L137), [ACT-GEOMETRY-043](actions/backlog.md#L138), FIXED (ccc7519), FIXED (1627967)
  - EV:MEASURED audits/ga-tessellate-curves/6cc6630/evidence/vf_gtc_core-O0.txt:54
  - EV:MEASURED audits/ga-tessellate-curves/6cc6630/evidence/vf_gtc_core-O0.txt:55-56
  - EV:MEASURED audits/ga-tessellate-curves/6cc6630/evidence/vf_gtc_core-O0.txt:57
  - EV:MEASURED audits/ga-tessellate-curves/6cc6630/evidence/vf_gtc_core-O0.txt:59
  - EV:MEASURED audits/ga-tessellate-curves/6cc6630/evidence/vf_gtc_core-O0.txt:71
  - EV:MEASURED audits/ga-tessellate-curves/6cc6630/evidence/vf_gtc_core-O0.txt:72
  - EV:MEASURED audits/ga-tessellate-curves/6cc6630/evidence/vf_gtc_core-O0.txt:73
  - EV:MEASURED audits/ga-tessellate-curves/6cc6630/evidence/vf_gtc_core-O0.txt:75
  - EV:MEASURED audits/ga-tessellate-curves/6cc6630/evidence/vf_gtc_core-O0.txt:78
  - EV:MEASURED audits/ga-tessellate-curves/6cc6630/evidence/vf_gtc_lines-O0.txt:15-16
  - EV:SOURCE nscad/src/geometry/Geometry.cpp:814-859
  - EV:SOURCE nscad/src/geometry/Geometry.cpp:861-914
  - EV:SOURCE nscad/src/geometry/Geometry.cpp:916-949
  - EV:SOURCE nscad/include/nscad/geometry.hpp:534-565
  - EV:SOURCE LES-GEOMETRY-009
  - test `nscad/tests/input_gate/geometry_non_finite.cpp:423-513`
- **Applies To**: a boolean intersection API that writes one or two hits through out-parameters

### LES-GEOMETRY-026 - Circle intersection reach uses length_reaches not inline slack

- **Category**: `NUMERIC_POLICY`
- **Anti-Pattern**: `intersect_line_circle` and `intersect_circle_circle` restated `far >= need - GEOMETRIC_EPS` inline at three sites instead of calling `detail::length_reaches`, inviting drift from the segment crossing helper (Tree-1.3, LES-POLICY-004).
- **Verified Rule**: Compare circle reach, external separation, and internal separation with `detail::length_reaches(far, need)` at `nscad/src/internal/tolerance.hpp:64-68`, preserving the measured touch windows verified against the helper.
- **Principle**: Length-scaled reach predicates share one helper so touch and miss windows stay aligned across intersection families.
- **Sweep**: Search: `grep -rn 'length_reaches' nscad/src nscad/include`; `grep -rnE 'GEOMETRIC_EPS' nscad/src/geometry/Geometry.cpp` on circle intersection paths. Replace any remaining inline `>= .* - .*GEOMETRIC_EPS` reach tests on circle APIs with `length_reaches` unless Tree-3.2 defers the site.
- **Source Evidence**:
  - [verdict.md item 10](audits/ga-tessellate-curves/6cc6630/verdict.md#L209) (Item 10)
  - [ACT-GEOMETRY-085](actions/backlog.md#L205), FIXED (ccc7519)
  - EV:MEASURED audits/ga-tessellate-curves/6cc6630/evidence/vf_gtc_core-O0.txt:61-63
  - EV:MEASURED audits/ga-tessellate-curves/6cc6630/evidence/vf_gtc_core-O0.txt:64-66
  - EV:MEASURED audits/ga-tessellate-curves/6cc6630/evidence/vf_gtc_core-O0.txt:67-69
  - EV:MEASURED audits/ga-tessellate-curves/6cc6630/evidence/gtc_helpers-O0.txt:13-25
  - EV:MEASURED audits/ga-tessellate-curves/6cc6630/evidence/gtc_les-O0.txt:23
  - EV:SOURCE nscad/src/geometry/Geometry.cpp:837
  - EV:SOURCE nscad/src/geometry/Geometry.cpp:877-880
  - EV:SOURCE nscad/src/internal/tolerance.hpp:64-68
  - EV:SOURCE LES-POLICY-004
  - EV:SOURCE Tree-1.3
  - test `nscad/tests/geometry/intersect_line_circle.cpp:42-55`
- **Applies To**: a circle-line or circle-circle intersection reach test written with a fixed `GEOMETRIC_EPS` slack on a length comparison

