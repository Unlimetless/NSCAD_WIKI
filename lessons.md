---
type: note
title: "NSCAD Engineering Lessons (Phase 5)"
description: "Verified engineering lessons with immutable IDs, distilled from audits/ and actions/ for audit agents, plan agents, and AI training."
resource: "lessons.md"
tags: [lessons, audits, actions, training-corpus]
authored_by: "phase5-executor"
created: "2026-12-12"
updated: "2026-12-13"
source_commit: "0730f1e"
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
- Every Source Evidence link must resolve (`[broken-links]`), and every `nscad/<path>:<line>` reference must be in range in the working tree (`[invalid-source-ref]`). nscad line numbers below are those of `nscad/` commit `0730f1e`. Historical lines of earlier commits are cited only through the linked audit or plan files.
- ACT-* IDs are backlog IDs from [backlog.md](actions/backlog.md). The numbering of the action table at the end of a verdict.md is local and differs (see LES-POLICY-013).
- Record format: one H3 per record, `<ID> - <title>`, then fields Category, Anti-Pattern, Verified Rule, Source Evidence, Applies To. Applies To names unit IDs from [units.json](audits/units.json).
- `## Kernel Design Tree` is a compact, living contract map of cross-unit invariants grounded in `LES-*` records below; Phase 5 updates or revises a branch only when a closed unit adds or supersedes a cross-unit kernel contract.

## Kernel Design Tree

Living architectural contracts for the NSCAD CAD kernel. Each branch states an active cross-unit invariant grounded in verified `LES-*` records below; a later unit may revise a branch when proven by a newer `LES-*` record.

- **1. Numeric & Tolerance Foundation (`policy`, `math`)**
  - **1.1 Dimensioned Tolerances:** Every tolerance carries an explicit physical dimension (`m`, `m^2`, `rad`, or dimensionless); never compare area or length-squared against a linear epsilon (`LES-POLICY-005`).
  - **1.2 Scale-Relative Singularity & Envelope Proof:** Dimensionless singularity thresholds scale with linear magnitude squared (e.g. `abs(det) > DET_EPS * scale * scale`); absolute epsilons must be proved at `MAX_COORDINATE` with non-degenerate inputs (`LES-POLICY-010`, `LES-GEOMETRY-001`).
  - **1.3 Single Predicate & Boundary Convention:** Pick inclusive/exclusive boundary once and derive sibling predicates from one shared helper; never silently override a requested error bound with a hidden floor or cap (`LES-POLICY-004`, `LES-POLICY-006`).
  - **1.4 Deterministic Trig & Reduction:** Reduce large angles with high-precision `(hi, lo)` remainder pairs, never rounded `fmod(2*pi)`; list every surviving `libm` call as a determinism exception (`LES-MATH-001`, `LES-MATH-002`, `LES-MATH-009`).
- **2. Failure, Invalid-Input & Non-Finite Channels (`exact-predicates`, `transform2d`)**
  - **2.1 NaN / Inf Rejection First:** Public gates, ordered equality, matrix and point `nearly_equals`, bounds query ops, and `inverse` reject non-finite inputs (`NaN`, `Inf`) before any numeric comparison or division (`LES-MATH-004`, `LES-INTERNAL-001`, `LES-GEOMETRY-002`, `LES-GEOMETRY-003`, `LES-GEOMETRY-006`, `LES-GEOMETRY-007`).
  - **2.2 Explicit Failure Signals (No Silent Fallback):** Misuse and degenerate-input paths return `quiet_NaN` or fail-closed booleans (or empty `Bounds2D` when any mapped corner is non-finite) rather than arbitrary finite sentinels such as `{+0,+0}` from a NaN divisor or overflow divide (`LES-INTERNAL-002`, `LES-GEOMETRY-004`, `LES-GEOMETRY-005`, `LES-GEOMETRY-008`).
  - **2.3 Preconditions & Checked Conversions:** Every caller of a checked conversion defines its failure behavior; document and debug-assert preconditions instead of widening narrow integer return codes (`LES-POLICY-009`, `LES-INTERNAL-003`).
- **3. Sibling API Consistency & Zero-Debt Evolution (All Kernel Units)**
  - **3.1 Sibling Agreement:** Sibling methods on the same type (`validate`, `is_invertible`, `inverse`, `nearly_equals`, `is_identity`, `operator/` and `operator/=`) must agree on every valid, boundary, singular, and non-finite input (`LES-POLICY-004`, `LES-GEOMETRY-002`, `LES-GEOMETRY-003`, `LES-GEOMETRY-005`).
  - **3.2 Whole-Surface Sweeps:** When fixing a predicate or composition pattern, sweep every copy/callsite at once and rewrite tests that pin wrong behavior in the same step (`LES-POLICY-011`, `LES-POLICY-012`, `LES-MATH-003`).
- **4. Upcoming Kernel Layers (populated as units `#5`..`#44` close)**
  - **4.1 Primitive & Curve Geometry** (`#5`..`#7`): divide siblings share one zero-divisor predicate; point `nearly_equals` and bounds `intersects`/`contains` reject non-finite state before tolerance tests; overflow `normalized()` is quiet NaN, not `{+0,+0}` (`LES-GEOMETRY-005`..`008`); analytic curves pending
  - **4.2 Polygon, Offset & Boolean Topology** (`#8`..`#12`) -- pending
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

---

## Policy lessons (`policy`, closed at c1d496b / 9106f00)

### LES-POLICY-001 - Recompute unit conversions quoted in constant comments

- **Category**: `DOC_ACCURACY`
- **Anti-Pattern**: `ANGLE_EPS = 1e-9` rad carried the comment `~0.000057 deg`. The correct value is ~5.73e-8 deg, so the comment was ~995x too large. The archive itself also called the value a milliradian; the verdict contradicted that (the commented figure is microradian scale).
- **Verified Rule**: Recompute every unit conversion in a comment from the stored constant (rad to deg is value * 180 / pi) before archiving it as fact, including the unit prefix used in the audit text. A comment-only error is a documentation DEFECT and changes no runtime behavior.
- **Source Evidence**:
  - [verdict.md item 15](audits/mod-policy/8b747d5-2/verdict.md#L39) and [item 16](audits/mod-policy/8b747d5-2/verdict.md#L40)
  - [ACT-POLICY-001](actions/backlog.md#L20), FIXED (5de45e3)
  - `nscad/include/nscad/policy.hpp:27` (current comment states ~5.73e-8 deg)
- **Applies To**: `policy`, `x-tolerance-consistency`

### LES-POLICY-002 - Diff hand-written include lists against real includes

- **Category**: `HEADER_HYGIENE`
- **Anti-Pattern**: The prose list in the `kernel.h` header comment omitted 7 headers it actually includes (`policy.hpp`, `math.hpp`, `polygon_offset.hpp`, `offset_rings.hpp`, `polygon_slice.hpp`, `leader.hpp`, `mtext.hpp`). Separately, compiling `kernel.h` against only `-I nscad/include` fails because `nscad/version.hpp` is generated by CMake, not checked in.
- **Verified Rule**: Compare a hand-maintained header list with the actual `#include` lines mechanically. State headers reached only transitively as such (`semantic.hpp` is reached through `entities.hpp`). Audit compile checks must supply the generated `version.hpp` (CMake configure or a stub).
- **Source Evidence**:
  - [verdict.md item 19](audits/mod-policy/8b747d5-2/verdict.md#L44)
  - [ACT-POLICY-002](actions/backlog.md#L21), FIXED (5de45e3)
  - [verdict.md C18](audits/mod-policy/c1d496b/verdict.md#L422)
  - `nscad/include/kernel.h:2-6` (current list), `nscad/include/nscad/entities.hpp:10`, `nscad/include/nscad/geometry.hpp:25`, `nscad/CMakeLists.txt:18-22`
- **Applies To**: `policy`, `entities-semantic`

### LES-POLICY-003 - A guard test must fail when the guard is deleted

- **Category**: `TEST_HYGIENE`
- **Anti-Pattern**: `checked_stream_size` rejected negative sizes at its first guard, but the only negative test input (`-1`) reached that guard without detecting its removal, because another check would also have rejected the wrapped value. `LLONG_MIN` was never called. The 32-bit `SIZE_MAX` branch was compile-checked for i386 only and never executed.
- **Verified Rule**: For each guard, run a mutation probe (delete the guard, confirm a test fails) and choose inputs that isolate it (here a limit of `UINT64_MAX` with sizes `-1`, `LLONG_MIN + 1`, `LLONG_MIN`). Assert only the documented contract (false, output untouched). State compile-checked versus runtime-executed for width-dependent branches, and never claim 32-bit runtime coverage without a 32-bit run.
- **Source Evidence**:
  - [plan-mod-policy-2.md Q2](actions/plan-mod-policy-2.md#L169) and [Q4](actions/plan-mod-policy-2.md#L195)
  - [ACT-POLICY-008](actions/backlog.md#L27), FIXED (c1d496b)
  - verdict.md items [11](audits/mod-policy/8b747d5-2/verdict.md#L35), [34](audits/mod-policy/8b747d5-2/verdict.md#L65), [35](audits/mod-policy/8b747d5-2/verdict.md#L66)
  - `nscad/include/nscad/policy.hpp:236` (negative guard), `nscad/include/nscad/policy.hpp:239` (SIZE_MAX guard), `nscad/tests/persistence/hostile_characterization.cpp:489` (isolating test)
- **Applies To**: `policy`, `persistence-core`, `x-dos-resource-caps`

### LES-POLICY-004 - One tolerance, one boundary convention, one shared predicate

- **Category**: `NUMERIC_POLICY`
- **Anti-Pattern**: The same threshold was applied with opposite operators at the boundary. `Transform2D::is_invertible` and `validate` required `abs(det) > DET_EPS` while `inverse` rejected only `abs(det) < DET_EPS`: at `det == 1e-12` `inverse` succeeded with a `1e12` factor and also accepted a NaN determinant. `Point2D::normalized()` treated length `<= GEOMETRIC_EPS` as zero while `Constraint.cpp` used strict `<` on `MIN_LEN_SQ`, so a 5 m `FixedDistance` collapsed to 0 m only at exactly `1e-6 m`. `PolygonSlice` kept equality in one place and dropped it in another.
- **Verified Rule**: Choose the inclusive or exclusive convention once. Derive secondary predicates from the primary one (`inverse` calls `is_invertible()`, which also rejects NaN). Unify squared-length tests with the inclusive `<= MIN_LEN_SQ` form used by `normalized()`. Add tests at the exact boundary and one ULP either side.
- **Source Evidence**:
  - [verdict.md C03](audits/mod-policy/c1d496b/verdict.md#L93) and [C04](audits/mod-policy/c1d496b/verdict.md#L112)
  - [ACT-POLICY-009](actions/backlog.md#L33), [ACT-POLICY-010](actions/backlog.md#L34), [ACT-POLICY-014](actions/backlog.md#L38), [ACT-POLICY-015](actions/backlog.md#L39), all FIXED (9106f00)
  - [plan-mod-policy-3.md section 4](actions/plan-mod-policy-3.md#L366) and [section 6](actions/plan-mod-policy-3.md#L537)
  - `nscad/src/geometry/Transform2D.cpp:130`, `nscad/include/nscad/transform2d.hpp:108`, `nscad/src/constraint/Constraint.cpp:163`, `nscad/src/polygon/PolygonSlice.cpp:91`, `nscad/src/polygon/PolygonSlice.cpp:95`
  - Tests: `nscad/tests/geometry/transform2d_basics.cpp:305`, `nscad/tests/geometry/geometry_primitives.cpp:631`, `nscad/tests/geometry/constraint_solver.cpp:583`
- **Applies To**: `transform2d`, `constraint-solver`, `polygon-core-slice`, `geometry-primitives`, `x-tolerance-consistency`, `l3-transform-roundtrip`

### LES-POLICY-005 - Tolerances carry a dimension (m versus m^2)

- **Category**: `NUMERIC_POLICY`
- **Anti-Pattern**: The linear `GEOMETRIC_EPS` (1e-6 m) was compared with signed polygon area (m^2) at five sites. A valid thin trapezoid (height 2 um, area 7.5e-7 m^2, non-collapsed short edge) was classified not-CCW and its centroid fell back to the vertex average, an x error of 1/144 m (6.944 mm, 6944 times `GEOMETRIC_EPS`). `AREA_EPS = 1e-5` is a different quantity (R-tree tie-break) and would not have fixed it.
- **Verified Rule**: Every tolerance has a dimension. Compare areas with an m^2 constant (`MIN_LEN_SQ`), lengths with `GEOMETRIC_EPS`. Audit each use of a default-argument helper such as `is_zero` for the quantity being compared. Keep each operator when swapping constants. Residual: a fixed 1e-12 m^2 cut does not absorb shoelace noise of about 1 m^2 at `MAX_COORDINATE` (the old cut did not either).
- **Source Evidence**:
  - [verdict.md C05](audits/mod-policy/c1d496b/verdict.md#L134)
  - [ACT-POLICY-011](actions/backlog.md#L35), FIXED (9106f00)
  - [plan-mod-policy-3.md section 8](actions/plan-mod-policy-3.md#L733) and [residuals](actions/plan-mod-policy-3.md#L936)
  - `nscad/src/polygon/Polygon.cpp:79`, `nscad/src/polygon/Polygon.cpp:83`, `nscad/src/polygon/Polygon.cpp:97`, `nscad/src/polygon/PolygonSlice.cpp:100`, `nscad/src/polygon/PolygonOffset.cpp:869`, test `nscad/tests/geometry/polygon_basics.cpp:102`
- **Applies To**: `polygon-core-slice`, `polygon-offset`, `offset-rings`, `region-simplify`, `x-tolerance-consistency`

### LES-POLICY-006 - A floor or cap must not silently override a requested error bound

- **Category**: `NUMERIC_POLICY`
- **Anti-Pattern**: `tessellate_bulge` clamped the angular step up to `MIN_ARC_STEP_RAD = 0.01 rad`, overriding `TESSELLATION_CHORD_ERROR = 0.01 m` for radii above 800.001667 m even below the 256-step cap. A quarter circle at R = 1e8 m had 159 points and a sagitta of 1235.477 m; a 0.0105 rad arc at R = 1e8 m had 3 points and 344.53 m. The header documented the 256-step cap but not the floor.
- **Verified Rule**: A clamp must not weaken a caller-supplied error bound. The bound holds below the documented step cap and is not guaranteed at the cap; document both. Test three regimes: below the cap (sagitta <= bound), a short arc at R = 1e8 m, and above the cap (257 points, no sagitta claim). Compute sagitta as `2 * R * sin(delta / 4)^2` (the `1 - cos` form cancels at large R).
- **Source Evidence**:
  - [verdict.md C06](audits/mod-policy/c1d496b/verdict.md#L156)
  - [ACT-POLICY-005](actions/backlog.md#L24), FIXED (9106f00)
  - [plan-mod-policy-3.md section 3](actions/plan-mod-policy-3.md#L82) and [Q4](actions/plan-mod-policy-3.md#L130)
  - `nscad/src/geometry/Geometry.cpp:514-518` (no angular floor now), `nscad/src/geometry/Geometry.cpp:530-531` (step clamp), `nscad/include/nscad/geometry.hpp:522-523` (documented cap), test `nscad/tests/geometry/bulge.cpp:239`
- **Applies To**: `geometry-analytic`, `hatch`, `x-tolerance-consistency`, `x-dos-resource-caps`

### LES-POLICY-007 - Trace the sole caller before reporting a count defect

- **Category**: `AUDIT_PROCESS`
- **Anti-Pattern**: The internal audit reported an off-by-one (257 standalone points from `tessellate_bulge` versus a 256 comment) and four wrong comments in one header. Verification refuted both: the sole caller `tessellate_polyline` drops the shared start point of each arc and the closing point of a closed ring, so each arc adds at most 256 loop points, as documented.
- **Verified Rule**: Before logging a count or off-by-one defect, trace every caller transformation (deduplication of shared endpoints) and state the scope exactly: standalone function result versus per-loop accounting. Re-count 'N wrong comments' claims one by one; only two documentation defects were real.
- **Source Evidence**:
  - [verdict.md C07](audits/mod-policy/c1d496b/verdict.md#L179)
  - verdict.md items [18](audits/mod-policy/8b747d5-2/verdict.md#L43) and [5b](audits/mod-policy/8b747d5-2/verdict.md#L29)
  - `nscad/src/geometry/Geometry.cpp:450-452`, `nscad/include/nscad/policy.hpp:112-115`
- **Applies To**: `geometry-analytic`, `hatch`, `policy`

### LES-POLICY-008 - Reproduce floating-point flag and codegen claims at -O0 and -O2

- **Category**: `AUDIT_PROCESS`
- **Anti-Pattern**: Three internal claims were contradicted by verification: `nearly_equal(+Inf, +Inf)` raising no `FE_INVALID` (it raises it at runtime; the zero flag came from `-O2` constant folding of literal infinities), `FE_INVALID` on `is_zero(sNaN)` attributed to `std::abs` (it comes from the ordered `<=` compare), and `std::floor` assumed to be a libm call (it lowers to the inline AArch64 `frintm`).
- **Verified Rule**: Reproduce exception-flag, intrinsic-lowering and codegen claims at `-O0` and `-O2` with non-foldable (volatile) inputs, and attribute the effect to an operation only after a flag probe or disassembly. Carry CONTRADICTED explanations forward as non-facts; the return-value results stay verified separately.
- **Source Evidence**:
  - [verdict.md carry-forward](audits/mod-policy/c1d496b/verdict.md#L27) and [C01](audits/mod-policy/c1d496b/verdict.md#L39)
- **Applies To**: `policy`, `exact-predicates`, `x-determinism-math`, `x-input-gates-envelope`

### LES-POLICY-009 - Every caller of a checked conversion must define its failure behavior

- **Category**: `API_CONTRACT`
- **Anti-Pattern**: The policy conversion helpers always reject cleanly (false, output untouched), but three callers handle the failure differently: `tessellate_bulge` falls back to 256 steps, `HatchEngine` drops or clips pattern lines and counts them, and `MText::wrap` leaves `max_bytes = 0`, which means unbounded width, so an invalid or overflowing width silently disables wrapping.
- **Verified Rule**: Each call site of a checked conversion must choose and document one outcome: a bounded fallback, a counted and reported drop, or an error. A failure that silently changes semantics needs an owner decision. Open: ACT-POLICY-013 (`MText` fallback) and ACT-POLICY-004 (`checked_ceil_to_size` rejects (-1, 0) by contract).
- **Source Evidence**:
  - [verdict.md C15](audits/mod-policy/c1d496b/verdict.md#L343) and [C13](audits/mod-policy/c1d496b/verdict.md#L301)
  - [ACT-POLICY-013](actions/backlog.md#L37) OPEN, [ACT-POLICY-004](actions/backlog.md#L23) OPEN
  - `nscad/src/text/MText.cpp:69-80`, `nscad/src/hatch/HatchEngine.cpp:278`, `nscad/src/hatch/HatchEngine.cpp:296`, `nscad/src/geometry/Geometry.cpp:525-529`
- **Applies To**: `text-leader-mtext`, `hatch`, `geometry-analytic`, `x-dos-resource-caps`

### LES-POLICY-010 - Prove absolute epsilons at MAX_COORDINATE with non-degenerate inputs

- **Category**: `NUMERIC_POLICY`
- **Anti-Pattern**: `DENOM_EPS = 1e-15` guards divide-by-zero, but 1 ULP at `MAX_COORDINATE = 1e8 m` is 1.49e-8, which is 1.49e7 times `DENOM_EPS`. A nearly parallel slice denominator with a 1-ULP rounding residue passes the guard and can divide by noise (no concrete `PolygonSlice` failure was reproduced). The archived algebraic identity checks were zero by construction and proved nothing, and no large-coordinate cancellation test was run.
- **Verified Rule**: Show the adequacy of an absolute epsilon with cancellation cases built from non-degenerate inputs near +/-1e8. Reject 'identity is zero by construction' as evidence. Contrast: `GEOMETRIC_EPS = 1e-6` is about 67 ULP at 1e8, which leaves headroom. Open: ACT-POLICY-012 (design decision) and ACT-POLICY-016 (tests).
- **Source Evidence**:
  - [verdict.md C08](audits/mod-policy/c1d496b/verdict.md#L197)
  - [ACT-POLICY-012](actions/backlog.md#L36) OPEN, [ACT-POLICY-016](actions/backlog.md#L40) OPEN
  - `nscad/include/nscad/policy.hpp:37`, `nscad/src/polygon/PolygonSlice.cpp:78`, `nscad/src/polygon/PolygonSlice.cpp:82`
- **Applies To**: `polygon-core-slice`, `exact-predicates`, `x-tolerance-consistency`

### LES-POLICY-011 - Tests that pin a defect are rewritten in the same step as the fix

- **Category**: `TEST_HYGIENE`
- **Anti-Pattern**: `Bulge_SagittaAboveDistIsArc` asserted exactly 3 points and an apex sample at `y = -2e-6` for a 2e-6 bulge with 1e-9 chord error, which locked the 0.01 rad floor (the step sagitta was about 500 times the requested bound). In the math module, tests pinned fmod-based sine and cosine bits at 1e7 and asserted bit-equality with an fmod twin.
- **Verified Rule**: List, per fix, every existing assertion that pins the defective value (file and line), and change them in the same step to range or truth-based assertions (point-count range, ULP distance to an oracle). Never keep a passing test that pins wrong behavior.
- **Source Evidence**:
  - [plan-mod-policy-3.md Q3](actions/plan-mod-policy-3.md#L106)
  - [plan-math.md section 9](actions/plan-math.md#L779)
  - [ACT-MATH-007](actions/backlog.md#L54), FIXED (9b40265)
  - Current assertions: `nscad/tests/geometry/bulge.cpp:40` (point-count range), `nscad/tests/test_math_migration_geometry.cpp:180`, `nscad/tests/test_math_migration_edit.cpp:193`, `nscad/tests/test_math_migration_annotation.cpp:148`
- **Applies To**: all pending units (every Phase 3 plan)

### LES-POLICY-012 - Fix every copy of a predicate and list unchanged same-class sites

- **Category**: `CALLSITE_SWEEP`
- **Anti-Pattern**: The `FixedDistance` ternary `length_sq < MIN_LEN_SQ` existed at four sites in `Constraint.cpp` (`:163`, `:437`, `:449`, `:457`); fixing only the line named in the backlog would have left the database solver broken. The same strict-`<` class remains in the Parallel and Perpendicular branches.
- **Verified Rule**: When a predicate class is fixed, grep every instance of the constant and operator pair, fix all copies in scope, and record each untouched same-class site as a residual with file and line. The next audit of the unit starts from that residual list. Current residuals: strict `<` at `nscad/src/constraint/Constraint.cpp:127`, `:143` (standalone Parallel and Perpendicular), `:366`, `:410` (database anchor branches), `:352`, `:396` (entity-direction guards).
- **Source Evidence**:
  - [plan-mod-policy-3.md Q2 (section 6)](actions/plan-mod-policy-3.md#L549) and [residuals](actions/plan-mod-policy-3.md#L936)
  - `nscad/src/constraint/Constraint.cpp:127`, `nscad/src/constraint/Constraint.cpp:143`, `nscad/src/constraint/Constraint.cpp:352`, `nscad/src/constraint/Constraint.cpp:366`, `nscad/src/constraint/Constraint.cpp:396`, `nscad/src/constraint/Constraint.cpp:410`, fixed copies `nscad/src/constraint/Constraint.cpp:437`, `nscad/src/constraint/Constraint.cpp:449`, `nscad/src/constraint/Constraint.cpp:457`
- **Applies To**: `constraint-solver`, `x-tolerance-consistency`

### LES-POLICY-013 - Backlog IDs are canonical; verdict table IDs are local

- **Category**: `AUDIT_PROCESS`
- **Anti-Pattern**: The action table at the end of the `c1d496b` verdict numbers its rows `ACT-POLICY-001..009`, which collide with different backlog rows (for example verdict 001 is backlog 009, verdict 004 is backlog 005).
- **Verified Rule**: Cite backlog IDs only. Map any verdict-local numbering before planning: verdict 001 -> 009, 002 -> 010, 003 -> 011, 004 -> 005, 005 -> 012, 006 -> 013, 007 -> 014, 008 -> 015, 009 -> 016 (mapping stated in plan-mod-policy-3).
- **Source Evidence**:
  - [plan-mod-policy-3.md ID map](actions/plan-mod-policy-3.md#L10)
  - [verdict.md action table](audits/mod-policy/c1d496b/verdict.md#L449)
  - [backlog.md](actions/backlog.md)
- **Applies To**: all pending units

---

## Math lessons (`math`, closed at 9106f00 / 9b40265)

### LES-MATH-001 - Never reduce a large angle by fmod with a rounded 2*pi

- **Category**: `TRIG_REDUCTION`
- **Anti-Pattern**: `reduce_large_angle` returned `std::fmod(a, TWO_PI)` for |a| > 2^20 and callers fed it to an accurate `sincos`. The stored `TWO_PI` differs from the real 2*pi by 2.449e-16, so the phase error grows with turn count: the sine was 6371143 ULP (3.537e-10) wrong at 1e7, 1.417e-9 wrong at 1e8, the sign was wrong at 1e20, and the unit direction error of 3.90e-9 rad moved a point at radius 1e8 by 0.390 length units (about 3.90e5 times `ANGLE_ABS`).
- **Verified Rule**: Never reduce modulo a rounded double multiple of pi. Use multiword (Payne-Hanek) reduction whose cost does not depend on the exponent, and derive its error budget against the envelope (angle error times radius versus `GEOMETRIC_EPS`). The implemented reducer uses a 1280-bit 2/pi table and a 160-bit fraction, remainder error below 2^-120 rad.
- **Source Evidence**:
  - [verdict.md item 2](audits/math/9106f00/verdict.md#L70) and [item 8](audits/math/9106f00/verdict.md#L242)
  - [ACT-MATH-001](actions/backlog.md#L48), FIXED (9b40265)
  - [plan-math.md evidence](actions/plan-math.md#L73) and [section 3](actions/plan-math.md#L108)
  - `nscad/src/math/TrigPayneHanek.hpp:17-18` (table), `nscad/src/math/TrigPayneHanek.hpp:132` (reducer), `nscad/src/internal/angle_reduce.hpp:11-16`
- **Applies To**: `math`, `transform2d`, `entity-bounds`, `edit-grip`, `snap-engine`, `text-leader-mtext`, `block-resolve-math`, `x-determinism-math`

### LES-MATH-002 - Evaluate sin and cos from the (hi, lo) remainder pair

- **Category**: `TRIG_REDUCTION`
- **Anti-Pattern**: Composing the public `sincos` with a helper that returns one reduced double cannot meet the 1 ULP contract: the tail is lost and the public kernel adds its own allowed 1 ULP.
- **Verified Rule**: For angles that can exceed 2^20, evaluate from the reduced pair with `kernel_sin` and `kernel_cos` (`sincos_reduced`). Inside 2^20 delegate to `math::sincos` bit-identically (including -0 and NaN) so frozen-bit tests do not change; +/-Inf and NaN give quiet NaN. `reduce_large_angle` is only a fold into (-pi, pi] and is not the 1 ULP path.
- **Source Evidence**:
  - [plan-math.md section 3 Q2](actions/plan-math.md#L108)
  - [ACT-MATH-003](actions/backlog.md#L50), FIXED (9b40265)
  - `nscad/src/math/TrigSinCos.cpp:135` (definition), `nscad/src/internal/angle_reduce.hpp:31` (declaration)
- **Applies To**: `math`, `x-determinism-math`

### LES-MATH-003 - Fix all 20 composition sites at once and prove the count by grep

- **Category**: `CALLSITE_SWEEP`
- **Anti-Pattern**: Twenty `sincos(reduce_large_angle(...))` expressions in nine functions (six files) shared the same defect. Fixing a subset would leave wrong geometry in rotation, bounds, grips, snaps, text and block explode.
- **Verified Rule**: Take the site set from the verifier's enumeration, replace every site in one step, and close with per-file grep counts: `reduce_large_angle` is 0 and `sincos_reduced` is 3, 5, 4, 3, 4, 1 (20 total) for `Transform2D.cpp`, `Entity.cpp`, `BlockMath.cpp`, `Grip.cpp`, `SnapEngine.cpp`, `MText.cpp`. Name similar sites left alone (cardinal `math::sincos` calls in `Entity.cpp`) and say why.
- **Source Evidence**:
  - [ACT-MATH-002](actions/backlog.md#L49), FIXED (9b40265)
  - [plan-math.md section 4](actions/plan-math.md#L520) and [section 12](actions/plan-math.md#L1012)
  - `nscad/src/geometry/Transform2D.cpp:15`, `nscad/src/geometry/Entity.cpp:72`, `nscad/src/block/BlockMath.cpp:161`, `nscad/src/edit/Grip.cpp:68`, `nscad/src/snap/SnapEngine.cpp:338`, `nscad/src/text/MText.cpp:119`
- **Applies To**: `transform2d`, `entity-bounds`, `block-resolve-math`, `edit-grip`, `snap-engine`, `text-leader-mtext`

### LES-MATH-004 - Keep the public NaN gate; widen only inside an explicit internal path

- **Category**: `API_CONTRACT`
- **Anti-Pattern**: Public `sin`, `cos`, `tan` and `sincos` return quiet NaN for |x| > 2^20, a valid design choice. The internal wrapper `reduce_large_angle` violated the assumption behind that gate by feeding large stored angles to the same functions.
- **Verified Rule**: When a public function rejects out-of-domain input with NaN, enumerate the internal wrappers whose callers can exceed the domain and resolve it inside the wrapper, not by widening the public contract. Document both contracts in the header.
- **Source Evidence**:
  - [verdict.md item 3](audits/math/9106f00/verdict.md#L105) and [item 9](audits/math/9106f00/verdict.md#L268)
  - [ACT-MATH-003](actions/backlog.md#L50), FIXED (9b40265)
  - [plan-math.md section 5](actions/plan-math.md#L609)
  - `nscad/include/nscad/math.hpp:20-29`
- **Applies To**: `math`, `x-input-gates-envelope`

### LES-MATH-005 - Numeric-bound comments must quote a measured maximum

- **Category**: `DOC_ACCURACY`
- **Anti-Pattern**: The `reduce_pio2` comment claimed the remainder lies in [-pi/4, pi/4]. Measured: 509497 of 1335089 reductions exceed `fl(pi/4)`, the worst by 891814 ULP (about 9.90e-11 rad). The audit text first said 891302; that count was contradicted. Final sine and cosine stayed within 1 ULP, so no code defect existed.
- **Verified Rule**: Write bounds as measured (count, sample size, worst excess) and tie them to the output contract. Fix a false comment without touching a reducer whose outputs are verified. Recompute every count an audit quotes before archiving it.
- **Source Evidence**:
  - [verdict.md item 4](audits/math/9106f00/verdict.md#L130)
  - [ACT-MATH-004](actions/backlog.md#L51), FIXED (9b40265)
  - [plan-math.md section 6](actions/plan-math.md#L641)
  - `nscad/src/math/TrigReduce.hpp:68-71`
- **Applies To**: `math`, `x-determinism-math`

### LES-MATH-006 - Document intentional radian residuals and pin them with frozen bits

- **Category**: `API_CONTRACT`
- **Anti-Pattern**: Kernel rotations use radian `sincos(fl(pi/2))`, whose cosine is the residual `0x3c91a62633145c07`, while `sin_deg` and `cos_deg` are exact at all 22,222,223 multiples of 90 in [-999999990, 999999990]. No geometry caller uses the degree API. The residual moves a point at radius 1e8 by about 6.1e-9 m, below `GEOMETRIC_EPS`.
- **Verified Rule**: Record an intentional inexactness at the API and pin it with a frozen-bit test. Do not reroute rotations through `sincos_deg` without an owner decision, because it changes frozen bits. The decision taken: document, do not reroute.
- **Source Evidence**:
  - [verdict.md item 7](audits/math/9106f00/verdict.md#L206)
  - [ACT-MATH-005](actions/backlog.md#L52), FIXED (9b40265)
  - [plan-math.md section 7](actions/plan-math.md#L685)
  - `nscad/include/nscad/math.hpp:25-29`, `nscad/include/nscad/transform2d.hpp:52-55`, test `nscad/tests/test_math_migration_geometry.cpp:53`
- **Applies To**: `math`, `transform2d`, `x-determinism-math`

### LES-MATH-007 - Use an independent oracle for accuracy tests; libm is a cross-check

- **Category**: `TEST_HYGIENE`
- **Anti-Pattern**: The accuracy sweep stopped at [-100, 100] and compared with platform libm, which is not independent truth. Large-argument behavior up to 2^20 had no oracle, and tests pinned wrong fmod results.
- **Verified Rule**: Use an independently computed oracle table (integer Machin pi plus an exact Payne-Hanek reduction, rounded to nearest) with a `<= 1` ULP allowance. Build negative-x sine references by XOR of the sign bit, never OR (`sin(-10000)` and `sin(-1000000)` flip from negative to positive). Record known 1-ULP cases (`cos(1000)`, `cos(1e8)` differ from libm by 1 ULP). Add a libm sweep over [-2^20, 2^20] (100001 steps, 2 ULP) only as a platform cross-check.
- **Source Evidence**:
  - [ACT-MATH-009](actions/backlog.md#L56), FIXED (9b40265)
  - [plan-math.md evidence](actions/plan-math.md#L73) and [section 11](actions/plan-math.md#L968)
  - `nscad/tests/test_math_trig.cpp:235` (oracle), `nscad/tests/test_math_trig.cpp:270` (libm cross-check)
- **Applies To**: `math`, `x-determinism-math`

### LES-MATH-008 - Move guards of file-local numeric helpers into a testable private header

- **Category**: `CPP_BOUNDARY`
- **Anti-Pattern**: `partial_bulge` (anonymous namespace in `EditTrim.cpp`) called `tan((f1 - f0) * sweep * 0.25)` with no range check, so |sweep| > 2^22 could exceed the `tan` domain (2^20). The case is unreachable from a finite bulge (sweep = 4*atan(bulge)), and the helper had no direct test.
- **Verified Rule**: Put the guard of a file-local numeric helper in a private header (`quarter_sweep_bulge`) so a unit test can call it. Derive the threshold from the callee domain (2^22 gives exactly 2^20, accepted) and test at equality and one ULP beyond, for both signs. A guard unreachable through public input is still a contract test of the caller gap.
- **Source Evidence**:
  - [verdict.md item 12](audits/math/9106f00/verdict.md#L347)
  - [ACT-MATH-008](actions/backlog.md#L55), FIXED (9b40265)
  - [plan-math.md section 10](actions/plan-math.md#L868)
  - `nscad/src/internal/partial_bulge.hpp:12-19`, `nscad/src/edit/EditTrim.cpp:634`, test `nscad/tests/edit/edit_trim.cpp:250`
- **Applies To**: `edit-trim`, `edit-fillet-offset`, `math`

### LES-MATH-009 - List every surviving libm call as a determinism exception

- **Category**: `DETERMINISM`
- **Anti-Pattern**: The kernel trig sources are fixed, but libm `std::fmod` is platform dependent. Only one Apple clang and macOS libm were measured, so other platforms are INSUFFICIENT_EVIDENCE. After the fix, `std::fmod` remains in `Geometry::normalize_angle` and `sincos_deg`; grip and snap spans use `normalize_angle`.
- **Verified Rule**: Any libm call on a path that claims bit-identical output is a determinism exception and must be listed with file and line. Mark unmeasured platforms INSUFFICIENT_EVIDENCE. Kernel sources rely on `-ffp-contract=off` plus per-file pragmas. Residual list: `nscad/src/geometry/Geometry.cpp:201`, `nscad/src/math/TrigSinCos.cpp:64`.
- **Source Evidence**:
  - [verdict.md item 10](audits/math/9106f00/verdict.md#L292) and [item 11](audits/math/9106f00/verdict.md#L319)
  - [ACT-MATH-006](actions/backlog.md#L53), FIXED (9b40265) for the large-angle branch only
  - [plan-math.md residuals](actions/plan-math.md#L1046)
  - `nscad/src/geometry/Geometry.cpp:201`, `nscad/src/math/TrigSinCos.cpp:64`, `nscad/src/edit/Grip.cpp:75`, `nscad/CMakeLists.txt:727`
- **Applies To**: `x-determinism-math`, `geometry-analytic`, `edit-grip`, `snap-engine`, `math`

### LES-INTERNAL-001 - Ordered equality must reject NaN before using !(a<b)&&!(b<a)

- **Category**: `NUMERIC_POLICY`
- **Anti-Pattern**: `return !(a < b) && !(b < a);` without a NaN guard treats NaN as equal to finite values (IEEE ordered compare: both comparisons are false). `operator==` is avoided for `-Wfloat-equal` but the ordered form still needs an explicit `isnan` check.
- **Verified Rule**: `same_value` returns false when either operand is NaN; `same_point` delegates per coordinate. `+0` and `-0` remain equal via ordered compare on finite values.
- **Source Evidence**:
  - [verdict.md item 5](audits/exact-predicates/9b40265/verdict.md#L460) (DEFECT)
  - [ACT-INTERNAL-001](actions/backlog.md#L63), [ACT-INTERNAL-008](actions/backlog.md#L70), FIXED (e84897a)
  - [plan-exact-predicates.md section 3](actions/plan-exact-predicates.md#L130)
  - `nscad/src/internal/exact_orient.hpp:112-120`
- **Applies To**: `exact-predicates`, `json-dom`, `tables-styles` (same-class `!(a < b)` copies listed as residuals in plan)

### LES-INTERNAL-002 - Misuse paths return quiet_NaN, not arbitrary finite sentinels

- **Category**: `API_CONTRACT`
- **Anti-Pattern**: Returning `4.0` on empty `BigInt` denominator or silently using `ANGLE_ABS` when `arc_angle_tol` receives a negative, NaN, or infinite radius hides caller bugs and poisons downstream geometry.
- **Verified Rule**: `div_term_to_double` asserts `!den.mag.limbs.empty()` in debug and returns `quiet_NaN` on empty denominator in all builds. `arc_angle_tol` keeps signed zero as `+Inf` radius semantics but returns `quiet_NaN` when `r` is not a positive finite radius.
- **Source Evidence**:
  - [verdict.md items 12 and 18](audits/exact-predicates/9b40265/verdict.md#L467) and [L473](audits/exact-predicates/9b40265/verdict.md#L473)
  - [ACT-INTERNAL-005](actions/backlog.md#L67), [ACT-INTERNAL-006](actions/backlog.md#L68), FIXED (e84897a)
  - `nscad/src/internal/exact_crossing.hpp:238-246`, `nscad/src/internal/tolerance.hpp:48-55`
- **Applies To**: `exact-predicates`, `edit-trim`, `edit-fillet-offset`, `dimension`

### LES-INTERNAL-003 - Document and debug-assert preconditions instead of widening int returns

- **Category**: `API_CONTRACT`
- **Anti-Pattern**: Changing `orient_sign` to return `NaN` or a fourth sentinel for out-of-range inputs breaks every `int` multiply/sign test at boolean and offset check call sites.
- **Verified Rule**: File-level and function comments state the `exact_range_ok` precondition; debug builds `assert` it at entry. Release builds do not check; callers must enforce range before calling. Return type stays `int` in `{-1, 0, +1}`.
- **Source Evidence**:
  - [verdict.md item 3](audits/exact-predicates/9b40265/verdict.md#L458) (DESIGN_DECISION)
  - [ACT-INTERNAL-003](actions/backlog.md#L65), FIXED (e84897a)
  - [plan-exact-predicates.md section 5](actions/plan-exact-predicates.md#L229)
  - `nscad/src/internal/exact_orient.hpp:3-7`, `nscad/src/internal/exact_orient.hpp:68-72`
- **Applies To**: `exact-predicates`, `polygon-boolean`, `offset-rings`, `polygon-core-slice`

### LES-INTERNAL-004 - Header-only exact predicates need direct production-symbol tests

- **Category**: `TEST_HYGIENE`
- **Anti-Pattern**: Relying only on transitive boolean/tolerance characterization tests leaves `orient_sign`, `same_value`, `arc_angle_tol`, and crossing helpers at Direct (0) AST coverage with no oracle pins for NaN, parameter boundaries, or tie cases.
- **Verified Rule**: Add `nscad/tests/internal/exact_predicates.cpp` calling production symbols in the three internal headers; register it in `kernel_tests` via `CMakeLists.txt`.
- **Source Evidence**:
  - [verdict.md item 22](audits/exact-predicates/9b40265/verdict.md#L477) (TEST_GAP)
  - [ACT-INTERNAL-007](actions/backlog.md#L69), FIXED (e84897a)
  - [plan-exact-predicates.md section 8](actions/plan-exact-predicates.md#L483)
  - `nscad/tests/internal/exact_predicates.cpp:1`, `nscad/CMakeLists.txt:670`
- **Applies To**: `exact-predicates`

## Geometry lessons (`transform2d`, closed at 3a57002)

### LES-GEOMETRY-001 - Dimensionless DET_EPS scales with linear scale squared

- **Category**: `NUMERIC_POLICY`
- **Anti-Pattern**: `Transform2D::is_invertible` compared `abs(det)` to an absolute `DET_EPS` floor. Uniform `scaling(1e6)` inside the coordinate envelope had `det = 1e12` and passed, but its inverse had `det = 1e-12`, failed the same absolute test, and broke edit round-trip through `transform_selection` even though both maps were well conditioned (see LES-POLICY-004, LES-POLICY-005, LES-POLICY-010).
- **Verified Rule**: Treat `DET_EPS` as a dimensionless factor on the linear part: singular when `abs(det)` is not strictly greater than `eps * scale * scale`, where `scale` is the largest absolute value among `m00`, `m01`, `m10`, `m11`. Document in `policy.hpp` that it is not an absolute determinant floor. Pin closure with uniform scale `1e6` and `1e8` forward-inverse round-trip tests inside the envelope.
- **Source Evidence**:
  - [verdict.md item 8](audits/transform2d/e84897a/verdict.md#L524) and [item 18](audits/transform2d/e84897a/verdict.md#L533)
  - [ACT-GEOMETRY-002](actions/backlog.md#L78), [ACT-GEOMETRY-006](actions/backlog.md#L82), [ACT-GEOMETRY-010](actions/backlog.md#L86), FIXED (3a57002)
  - [plan-transform2d.md owner decision 2](actions/plan-transform2d.md#L17)
  - `nscad/include/nscad/policy.hpp:36-40`, `nscad/include/nscad/transform2d.hpp:111-132`, test `nscad/tests/geometry/transform2d_basics.cpp:360`
- **Applies To**: `transform2d`, `selection`, `policy`, `x-tolerance-consistency`, `l3-transform-roundtrip`

### LES-GEOMETRY-002 - Test isfinite(det) before cofactor divide in matrix inverse

- **Category**: `API_CONTRACT`
- **Anti-Pattern**: `scaling(1e200)` produced a non-finite determinant after overflow, but `inverse` still divided cofactors by that value and returned `ok=true` with a zero matrix, letting callers multiply geometry by a broken map (see LES-POLICY-004 for the shared-predicate rule).
- **Verified Rule**: `inverse` checks `std::isfinite(det)` before any cofactor multiply or divide, then calls `is_invertible()`. On failure it returns identity with `ok=false`; `validate` and selection gates must agree. Test overflow scales that make `det` non-finite, not only exact zero determinants.
- **Source Evidence**:
  - [verdict.md item 10](audits/transform2d/e84897a/verdict.md#L525)
  - [ACT-GEOMETRY-003](actions/backlog.md#L79), [ACT-GEOMETRY-011](actions/backlog.md#L87), FIXED (3a57002)
  - `nscad/src/geometry/Transform2D.cpp:129-136`, test `nscad/tests/geometry/transform2d_basics.cpp:385`
- **Applies To**: `transform2d`, `selection`, `l3-transform-roundtrip`, `x-input-gates-envelope`

### LES-GEOMETRY-003 - Matrix nearly_equals must reject non-finite entries before epsilon

- **Category**: `NUMERIC_POLICY`
- **Anti-Pattern**: `nearly_equals` compared only absolute entry differences to `eps` and returned true for `rotation(NaN)` against identity under default `GEOMETRIC_TOLERANCE`, contradicting `is_identity` and `validate`, which already reject non-finite maps (see LES-INTERNAL-001).
- **Verified Rule**: `nearly_equals` returns false when `eps` is non-finite or negative, or when any entry of either matrix is non-finite, before any difference test. Finite entries still match across `+0` and `-0` when within `eps`.
- **Source Evidence**:
  - [verdict.md item 9](audits/transform2d/e84897a/verdict.md#L523)
  - [ACT-GEOMETRY-001](actions/backlog.md#L77), [ACT-GEOMETRY-009](actions/backlog.md#L85), FIXED (3a57002)
  - `nscad/src/geometry/Transform2D.cpp:209-221`, test `nscad/tests/geometry/transform2d_basics.cpp:345`
- **Applies To**: `transform2d`, `x-input-gates-envelope`

### LES-GEOMETRY-004 - transform_bounds returns empty when any corner maps non-finitely

- **Category**: `API_CONTRACT`
- **Anti-Pattern**: When a corner mapped to `Inf` or `NaN`, `transform_bounds` still built a finite axis-aligned box from the remaining corners, collapsing bounds width and hiding overflow in downstream spatial queries.
- **Verified Rule**: After mapping all four corners, return an empty `Bounds2D` if any mapped coordinate is not finite; do not shrink to a smaller finite hull. Empty input stays empty.
- **Source Evidence**:
  - [verdict.md item 12](audits/transform2d/e84897a/verdict.md#L527)
  - [ACT-GEOMETRY-005](actions/backlog.md#L81), [ACT-GEOMETRY-011](actions/backlog.md#L87), FIXED (3a57002)
  - `nscad/src/geometry/Transform2D.cpp:176-191`, test `nscad/tests/geometry/transform2d_basics.cpp:402`
- **Applies To**: `transform2d`, `entity-bounds`, `block-resolve-math`, `spatial-index`

## Geometry lessons (`geometry-primitives`, closed at 0730f1e)

### LES-GEOMETRY-005 - Point2D divide siblings share is_zero_divisor; only +/-0 yield {+0,+0}

- **Category**: `API_CONTRACT`
- **Anti-Pattern**: `operator/` returned `{+0,+0}` for NaN and `+/-Inf` divisors via `!(s < 0 || s > 0)`, while `operator/=` used IEEE division for those divisors. Callers could see bit-different quotients and a NaN divisor was collapsed to the origin instead of `{NaN,NaN}` (see LES-POLICY-004, LES-INTERNAL-002).
- **Verified Rule**: Both operators call one `constexpr` helper `is_zero_divisor(s)` defined as `s <= 0.0 && s >= 0.0`, true only for `+0.0` and `-0.0`. Those divisors return `{+0,+0}` without dividing; every other divisor, including NaN and `+/-Inf`, uses IEEE `x/s` and `y/s` on both operators so results are bit-identical.
- **Source Evidence**:
  - [verdict.md item 2](audits/geometry-primitives/3a57002/verdict.md#L486) (GP-1)
  - [ACT-GEOMETRY-012](actions/backlog.md#L93), [ACT-GEOMETRY-016](actions/backlog.md#L97), FIXED (0730f1e)
  - [plan-geometry-primitives.md section 3](actions/plan-geometry-primitives.md#L67)
  - `nscad/include/nscad/geometry.hpp:301-314`, `nscad/include/nscad/geometry.hpp:347-349`, test `nscad/tests/geometry/geometry_primitives.cpp:704`
- **Applies To**: `geometry-primitives`, `edit-fillet-offset`, `polygon-offset`, `offset-rings`, `x-input-gates-envelope`

### LES-GEOMETRY-006 - Point2D nearly_equals rejects non-finite tolerance and coordinates first

- **Category**: `NUMERIC_POLICY`
- **Anti-Pattern**: `Point2D::nearly_equals` compared `abs(dx) <= tolerance` with no finiteness guard, so a finite point pair at tolerance `+Inf` was true and a non-finite coordinate could run `Inf - Inf` before the compare (Transform2D already rejected bad `eps` and entries; see LES-GEOMETRY-003).
- **Verified Rule**: Return false when `tolerance` is not finite or is negative, or when any coordinate of either point is non-finite, then keep the inclusive `abs(delta) <= tolerance` rule for finite inputs.
- **Source Evidence**:
  - [verdict.md item 5](audits/geometry-primitives/3a57002/verdict.md#L487) (GP-2)
  - [ACT-GEOMETRY-013](actions/backlog.md#L94), [ACT-GEOMETRY-017](actions/backlog.md#L98), FIXED (0730f1e)
  - `nscad/src/geometry/Point.cpp:12-20`, test `nscad/tests/geometry/geometry_primitives.cpp:783`
- **Applies To**: `geometry-primitives`, `constraint-solver`, `polygon-core-slice`, `x-input-gates-envelope`

### LES-GEOMETRY-007 - Bounds2D query ops fail closed when any corner is non-finite

- **Category**: `API_CONTRACT`
- **Anti-Pattern**: A box with all-NaN corners had `empty == false`, every separation test failed, and `intersects` returned true against every finite box; `expand(const Bounds2D&)` could copy that poison onto an empty receiver (constructor and `expand(Point)` already refused non-finite input; see LES-GEOMETRY-004 for mapped corners).
- **Verified Rule**: `corners_finite` requires all four corner coordinates finite. `expand(const Bounds2D&)`, `intersects`, and both `contains` overloads return immediately (no merge, `intersects`/`contains` false) when either operand fails that test. Finite boxes keep the existing `GEOMETRIC_TOLERANCE` separation logic.
- **Source Evidence**:
  - [verdict.md item 13](audits/geometry-primitives/3a57002/verdict.md#L488) (GP-3)
  - [ACT-GEOMETRY-014](actions/backlog.md#L95), [ACT-GEOMETRY-018](actions/backlog.md#L99), FIXED (0730f1e)
  - `nscad/src/geometry/Bounds.cpp:13-16`, `nscad/src/geometry/Bounds.cpp:48-51`, `nscad/src/geometry/Bounds.cpp:63-88`, test `nscad/tests/input_gate/bounds_non_finite.cpp:71`
- **Applies To**: `geometry-primitives`, `spatial-index`, `selection`, `entity-bounds`, `x-input-gates-envelope`

### LES-GEOMETRY-008 - Point2D normalized returns {NaN,NaN} when length is non-finite

- **Category**: `API_CONTRACT`
- **Anti-Pattern**: When `length_sq` overflow made `length()` `+Inf`, `normalized()` divided by `Inf` and returned `{+0,+0}`, conflating component overflow with the `{+0,+0}` short-vector sentinel from `policy::is_zero` (see LES-POLICY-004).
- **Verified Rule**: After `length()` is computed, if `!std::isfinite(len)` return `{quiet_NaN, quiet_NaN}` before `policy::is_zero(len)`. `{+0,+0}` remains only for finite length inside the `is_zero` branch. In-envelope vectors are unchanged because their length stays finite below overflow.
- **Source Evidence**:
  - [verdict.md item 8](audits/geometry-primitives/3a57002/verdict.md#L489) (GP-4, owner decision)
  - [ACT-GEOMETRY-015](actions/backlog.md#L96), FIXED (0730f1e)
  - [plan-geometry-primitives.md section 9](actions/plan-geometry-primitives.md#L619)
  - `nscad/src/geometry/Point.cpp:23-32`, `nscad/include/nscad/geometry.hpp:337-338`, test `nscad/tests/geometry/geometry_primitives.cpp:807`
- **Applies To**: `geometry-primitives`, `constraint-solver`, `polygon-offset`, `x-input-gates-envelope`

