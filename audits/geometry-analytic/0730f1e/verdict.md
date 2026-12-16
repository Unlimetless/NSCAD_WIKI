# Cross-comparator verdict: geometry-analytic (source_commit 0730f1e)

Role: Phase 2 cross-comparison of verified NSCAD analytic geometry functions in
`nscad/src/geometry/Geometry.cpp` (commit `0730f1e`) against external 2D CAD systems and
geometric kernels documented in `research.md`, and against the non-pending branches of the
Kernel Design Tree and `LES-*` records in `lessons.md`.
Inputs: `audits/geometry-analytic/0730f1e/internal.md`,
`audits/geometry-analytic/0730f1e/research.md`,
`audits/geometry-analytic/0730f1e/verify.md`.
Output: `audits/geometry-analytic/0730f1e/verdict.md` (no other file written; `NSCAD_WIKI`
and `nscad/` stayed read-only; no probes executed).

## Verification carry-forward

From `verify.md` (independent reproduction of `internal.md` across 13 verifier probes
`gv_*`, all `EXIT 0` and `IDENTICAL` at `-O0` and `-O2`, plus two `ref_oracle.py` runs
`gv_ref` and `gv_angles`; `verify.md:27-55`):

- **VERIFIED findings:** F1 through F12 are independently verified on the base commit
  `0730f1e`, plus additional verifier finding F12b showing the `tessellate_bulge`
  `1 - err/r == 1` collapse on a shorter `2500 m` chord at `R = 4e7 m` (`verify.md:89-140`).
  Coverage sweep filled two gaps in `internal.md`: `p2` across 8 bulge functions and 16
  argument classes wrongly marked `N/A` (`verify.md:270-360`).
- **CONTRADICTED claims from `internal.md` (4; carried forward explicitly, never treated as
  established fact):**
  1. `verify.md:102, 368-370` (F4 overshoot distance): `internal.md:161, 348` stated the
     accepted angle `1e-8 + 0.5*ANGLE_EPS` on `[0, 1e-8]` lies `1.05 m` past the arc end at
     `r = 1e8 m`. That figure is `CONTRADICTED`: `1.05 m` is the arc distance from the start
     (`1.05e-8 * 1e8`), while the verified overshoot past the end is `0.5 * ANGLE_EPS * 1e8 =
     0.049999999999999954 m` (`~0.05 m`, still `50,000 * GEOMETRIC_EPS`).
  2. `verify.md:156, 371-372` (`bulge_ring_signed_area` minimum vertex count):
     `internal.md:189` stated `bulge_ring_signed_area` returns `0` for fewer than `3` points.
     That claim is `CONTRADICTED`: `nscad/src/geometry/Geometry.cpp:417` guards `n < 2`, and a
     2-point ring with two semicircle bulges returns `0.78539816339744828` (`pi/4`), or
     `0.39269908169872414` (`pi/8`) with one bulge.
  3. `verify.md:249, 373-375` (F1 copy sweep): `internal.md:372` classified the
     `PARALLEL_REL_TOL` product in `add_line_hit` (`nscad/src/edit/EditTrim.cpp:112`) as
     unreachable because it sits in an anonymous namespace. That claim is `CONTRADICTED`:
     `add_line_hit` is called at `nscad/src/edit/EditTrim.cpp:213` and is live production code.
  4. `verify.md:261, 373-375` (F4 copy sweep): `internal.md:385` classified `angle_on_ccw_arc`
     (`nscad/src/snap/SnapEngine.cpp:583-591`) as unreachable because it sits in an anonymous
     namespace. That claim is `CONTRADICTED`: `angle_on_ccw_arc` is called at
     `nscad/src/snap/SnapEngine.cpp:655` and `nscad/src/snap/SnapEngine.cpp:677` and is live
     production code.
  - Two minor source-line citation offsets in `internal.md` (`Geometry.cpp:674` vs `:675` at
    `internal.md:444`; `Geometry.cpp:457-458` vs `:459-461` at `internal.md:191`) have no
    effect on behavioral claims (`verify.md:376-379`).
- **INSUFFICIENT_EVIDENCE / Not verified claims (carried forward explicitly under Item 18):**
  1. `verify.md:134, 383-384`: The specific internal F12 short-arc numbers (`R = 100000000.0625`,
     `error = 0.01`, `5` points, sagitta `0.0078125` at `internal.md:364`) were not reproduced
     (`INSUFFICIENT_EVIDENCE`); the verifier instead confirmed the same regime on its own short
     arc (`R = 40000000.009765632`, `3` points, deviation `0.0048828125 m`).
  2. `verify.md:385-386`: The out-of-unit claim (`internal.md:164`) that boolean-module
     `closest_on_segment` (`nscad/src/internal/polygon_boolean_internal.hpp:48`) returns
     `(nan, 0)` on a NaN query was not re-measured.
  3. `verify.md:387-389`: Per-argument checklist cells in `internal.md:202-257` not tied to
     findings or gaps (including `deg_to_rad`/`rad_to_deg` header inlines, already covered in
     `geometry-primitives`, and write-then-check overflow paths) were checked structurally, not
     re-measured cell by cell.
  4. Non-Apple-clang platforms for surviving libm calls (`std::fmod` and `std::sqrt`) are
     unmeasured (`reproduce.md:5`, `LES-MATH-009`).
- **Pending Tree branch notice:** `Tree-4.1.2` (`geometry-analytic` and `entity-bounds`) is
  marked pending in `lessons.md` and carries no contract; it is never cited below.
- **External scope:** `verify.md` did not read `research.md` (`verify.md:11`). Every external
  system statement below comes solely from `research.md` and its cited URLs.

Difference categories: `clear_defect`, `design_choice`, `cleaner_in_nscad`.
Final verdicts: `CORRECT`, `DEFECT`, `DESIGN_DECISION`, `INSUFFICIENT_EVIDENCE`.
Five fixed criteria: (C1) mathematical correctness, (C2) numerical stability and determinism,
(C3) 2D CAD scale (`1e-6 m` to `1e8 m` coordinate envelope), (C4) kernel simplicity,
(C5) Kernel Design Tree consistency.

---

## Item 1 - `intersect_lines` and `intersect_segments` `PARALLEL_REL_TOL` rejects genuine in-segment crossings at `MAX_COORDINATE` (F1)

**NSCAD (verified):** Both `Geometry::intersect_lines` (`nscad/src/geometry/Geometry.cpp:99`)
and `Geometry::intersect_segments` (`nscad/src/geometry/Geometry.cpp:125`) reject inputs when
`std::abs(det) <= PARALLEL_REL_TOL * d1.length() * d2.length()`, with
`PARALLEL_REL_TOL = policy::PARALLEL_REL_TOL = 1e-7` (`nscad/include/nscad/policy.hpp:33`,
`nscad/src/geometry/Geometry.cpp:23`). On the non-degenerate shallow pair `(0,0)-(1e8,0)` and
`(0,1)-(1e8,-1)` (a 2 m vertical cross whose exact intersection is `(50000000, 0)` at
`t = u = 0.5`, angle `~2e-8 rad`), both functions return `false` and leave the sentinel
`(7.25, -7.25)` (`internal.md:342`, `verify.md:89-93`). A 20 m rise on the same base is
accepted at `(50000000, 0)` to 0 ULP, and a true 1 m parallel offset is rejected (`verify.md:91-92`).
Copy-sweep carry-forward (`CONTRADICTED` at `verify.md:249, 373-375`): `internal.md:372`
called the identical `PARALLEL_REL_TOL` test in `add_line_hit` (`nscad/src/edit/EditTrim.cpp:112`)
unreachable, but `add_line_hit` is live production code called at
`nscad/src/edit/EditTrim.cpp:213`. `Geometry_ParallelDetectionAtLargeCoordinates`
(`nscad/tests/geometry/geometry_primitives.cpp:166-185`) pins a `~1e-9 rad` slope over 100 m
at `4.5e7` and does not pin an in-segment 2 m crossing at `1e8` (`verify.md:216`).

**External (`research.md`):** `ezdxf.math.intersection_line_line_2d` exposes a configurable
tolerance defaulting to `abs_tol=1e-10` (`research.md:117-126, 852-858`,
https://ezdxf.readthedocs.io/en/stable/math/core.html). CGAL separates exact geometric
predicates from constructions in `CGAL::Exact_predicates_inexact_constructions_kernel` and
`CGAL::Exact_predicates_exact_constructions_kernel` (`research.md:867-875`,
https://doc.cgal.org/latest/Kernel_23/classCGAL_1_1Exact__predicates__inexact__constructions__kernel.html,
https://doc.cgal.org/latest/Kernel_23/group__kernel__predef.html). JTS
`LineSegment::lineIntersection`/`intersection` (`research.md:128-134, 159-164`,
https://locationtech.github.io/jts/javadoc/org/locationtech/jts/geom/LineSegment.html) and Rust
`geo::algorithm::line_intersection` (`research.md:136-144, 166-175`,
https://docs.rs/geo/latest/geo/algorithm/line_intersection/fn.line_intersection.html) classify
single-point intersections versus collinear lines without rejecting a 2 m crossing inside a
segment.

**Difference:** `clear_defect` -- undocumented contract: neither `nscad/include/nscad/geometry.hpp:417-418`
nor `nscad/include/nscad/geometry.hpp:429-436` nor `nscad/include/nscad/policy.hpp:33` states that non-degenerate crossings up to `1e-7 rad`
(up to 10 m end separation across `1e8 m`) are rejected, and `Geometry.cpp:21-22` claims the
gate flags "only truly parallel directions" within `MAX_COORDINATE`.

| C1 (Math) | C2 (Stability) | C3 (2D CAD scale 1e-6..1e8 m) | C4 (Simplicity) | C5 (Kernel Design Tree) |
|---|---|---|---|---|
| Fail: rejects exact crossing at `t = u = 0.5` with 2 m rise | Stable on accepted inputs; threshold itself is too coarse | Fail: `1e-7 * 1e8 = 10 m` (`1e7 * GEOMETRIC_EPS`) blind zone | Same coarse gate duplicated in `EditTrim.cpp:112` | Contradicts `Tree-1.2` (`LES-POLICY-010`, `LES-GEOMETRY-001`: envelope proof at `MAX_COORDINATE` with non-degenerate inputs) and `Tree-3.2` (`LES-POLICY-012`: live copy at `EditTrim.cpp:112`) |

**Verdict:** DEFECT

**Evidence:** EV:MEASURED evidence/gv_cross-O0.txt:13-18 EV:MEASURED evidence/gv_cross-O2.txt:13-18 EV:REFERENCE evidence/gv_ref.ref.txt:39-51 EV:SOURCE nscad/src/geometry/Geometry.cpp:20-23 EV:SOURCE nscad/src/geometry/Geometry.cpp:99 EV:SOURCE nscad/src/geometry/Geometry.cpp:125 EV:SOURCE nscad/src/edit/EditTrim.cpp:112 EV:SOURCE nscad/src/edit/EditTrim.cpp:213 EV:SOURCE nscad/include/nscad/policy.hpp:33 EV:SOURCE nscad/tests/geometry/geometry_primitives.cpp:166-185 EV:SOURCE Tree-1.2 EV:SOURCE Tree-3.2 EV:SOURCE LES-POLICY-010 EV:SOURCE LES-POLICY-012 EV:SOURCE LES-GEOMETRY-001

**Sources:** internal.md:342, 370-372, 425; verify.md:89-93, 216, 249, 373-375; research.md:117-144, 159-175, 852-858, 867-875.

---

## Item 2 - `intersect_segments` dimensionless `GEOMETRIC_EPS` parameter window and endpoint clamping (F2)

**NSCAD (verified):** `Geometry::intersect_segments` (`nscad/src/geometry/Geometry.cpp:133-136`)
tests dimensionless parameters `t` and `u` against `[-policy::GEOMETRIC_EPS, 1.0 + policy::GEOMETRIC_EPS]`
(where `GEOMETRIC_EPS = 1e-6 m` at `nscad/include/nscad/policy.hpp:26`) and clamps `t` into
`[0, 1]`. Measured at `-O0` and `-O2`: on a `1e8 m` segment, a crossing `50 m` past the end
(`t = 1.0000005000000001`, oracle `cross_outside` at `x = 100000050`) is accepted and clamped
to `(100000000, 0)` (50 m error), while `detail::param_on_segment` (`nscad/src/internal/tolerance.hpp:33`)
returns `false` (`internal.md:344`, `verify.md:94, 96`). Conversely, on a `0.015625 m` segment,
a crossing `9.5367431640625e-7 m` (`< 1 um`) past the end (`t = 1.00006103515625`, oracle
`cross_outside`) is rejected, while `detail::param_on_segment` returns `true` (`verify.md:95-96`).
`Geometry.cpp:133-134` is the sole `1.0 + GEOMETRIC_EPS` segment-parameter window in the
codebase; `EditTrim.cpp:119, :222, :458` already use `detail::param_on_segment` (`verify.md:255-256`).

**External (`research.md`):** JTS `LineSegment::intersection` (`research.md:159-164`,
https://locationtech.github.io/jts/javadoc/org/locationtech/jts/geom/LineSegment.html), Rust
`geo::algorithm::line_intersection` (`research.md:166-175`,
https://docs.rs/geo/latest/geo/algorithm/line_intersection/enum.LineIntersection.html), CGAL
2D Circular Kernel `CGAL::intersection` (`research.md:177-184`,
https://doc.cgal.org/latest/Kernel_23/group__intersection__circular__grp.html), and `ezdxf`
(`research.md:186-191`, https://ezdxf.readthedocs.io/en/stable/math/core.html) compute segment
intersections without multiplying a length-unit tolerance by segment length.

**Difference:** `clear_defect` -- undocumented contract: `nscad/include/nscad/geometry.hpp:433-436`
states no dimensionless `1e-6` overshoot tolerance and no endpoint clamping of 50 m misses.

| C1 (Math) | C2 (Stability) | C3 (2D CAD scale 1e-6..1e8 m) | C4 (Simplicity) | C5 (Kernel Design Tree) |
|---|---|---|---|---|
| Fail: compares dimensionless ratio against metres; fabricates endpoint hit 50 m away | Deterministic but wrong by 50 m | Fail: `100 m` acceptance band at `1e8 m`, sub-um rejection on short segments | Fails to reuse existing `detail::param_on_segment` | Contradicts `Tree-1.1` (`LES-POLICY-005`: dimensioned tolerances), `Tree-1.3` (`LES-POLICY-004`: single shared predicate), and `Tree-3.1` (`EditTrim` uses `param_on_segment`) |

**Verdict:** DEFECT

**Evidence:** EV:MEASURED evidence/gv_cross-O0.txt:19-22 EV:MEASURED evidence/gv_cross-O2.txt:19-22 EV:REFERENCE evidence/gv_ref.ref.txt:52-64 EV:SOURCE nscad/src/geometry/Geometry.cpp:133-136 EV:SOURCE nscad/src/internal/tolerance.hpp:33-35 EV:SOURCE nscad/include/nscad/policy.hpp:26 EV:SOURCE nscad/include/nscad/geometry.hpp:433-436 EV:SOURCE Tree-1.1 EV:SOURCE Tree-1.3 EV:SOURCE Tree-3.1 EV:SOURCE LES-POLICY-004 EV:SOURCE LES-POLICY-005

**Sources:** internal.md:77-78, 160, 344, 379-380; verify.md:94-96, 180, 255-256; research.md:159-191.

---

## Item 3 - `intersect_circle_circle` catastrophic cancellation in `r1*r1 - a*a` half-chord (F3)

**NSCAD (verified):** `Geometry::intersect_circle_circle` (`nscad/src/geometry/Geometry.cpp:623-629`)
computes `a = (r1*r1 - r2*r2 + dist*dist) / (2*dist)` and `h2 = r1*r1 - a*a` before taking
`std::sqrt(std::max(0.0, h2))`, whereas sibling `Geometry::intersect_line_circle`
(`nscad/src/geometry/Geometry.cpp:583`) computes the factored form
`std::sqrt((radius - h) * (radius + h))`. Measured at `-O0` and `-O2`:
- Near-tangent `c1 = (0,0)`, `c2 = (nextafter(2e8, 0), 0)`, `r1 = r2 = 1e8`: returns
  `count = 1`, `i1 = (100000000, 0)` (sentinel kept on `i2`), while the exact oracle reports
  `count = 2` (`MISMATCH`) and half-chord `h = 1.7263349150062195 m` (`left_y` error
  `1.72633 m`, `OUTSIDE`). On the matching chord line, `intersect_line_circle` returns
  `count = 2` with `y = +/-1.7263349150062195` (`internal.md:346`, `verify.md:97-99`).
- Separated pair `d = 199999999`, `r1 = r2 = 1e8`: returns `count = 2` with `y = +/-10000`
  versus exact oracle `+/-9999.9999875`, error `1.25000e-5 m` (`6871948 ULP`,
  `12.5 * GEOMETRIC_EPS`, `OUTSIDE`) (`verify.md:100`).
- Unit circles `(0,0)` and `(1,0)`, `r = 1`: `count = 2`, both points match oracle to `0 ULP`
  (`verify.md:205`). `Geometry.cpp:624` is the sole `r1*r1 - a*a` copy (`verify.md:258`).

**External (`research.md`):** CGAL 2D Circular Kernel `CGAL::intersection` returns exact
multiplicity-tagged intersection points for `Circle_2` against `Circle_2`
(`research.md:704-711`,
https://doc.cgal.org/latest/Kernel_23/group__intersection__circular__grp.html). Rust
`planar_geo` treats circular arcs as first-class primitives with intersections "as exact as
possible within the limits of float precision" (`research.md:713-718`,
https://docs.rs/planar_geo/latest/planar_geo/). (`research.md:932` notes two verified 2D
CAD/kernel precedents for circle-circle intersection.)

**Difference:** `clear_defect` -- undocumented contract: `nscad/include/nscad/geometry.hpp:468-472`
does not document loss of 2-point hits or `> 1 um` half-chord error inside `MAX_COORDINATE`,
and sibling `intersect_line_circle` already avoids the cancellation.

| C1 (Math) | C2 (Stability) | C3 (2D CAD scale 1e-6..1e8 m) | C4 (Simplicity) | C5 (Kernel Design Tree) |
|---|---|---|---|---|
| Fail: wrong hit count (1 vs 2) and `1.726 m` / `1.25e-5 m` errors | Fail: catastrophic cancellation in `r1*r1 - a*a` (and `r1*r1 - r2*r2`) | Fail: breaks inside `MAX_COORDINATE` by `1.7e6 * GEOMETRIC_EPS` and `12.5 * GEOMETRIC_EPS` | Factored `(r1 - a)*(r1 + a)` is equally simple | Contradicts `Tree-3.1` (sibling `intersect_line_circle` at `Geometry.cpp:583` uses the stable factored form and succeeds on the same near-tangent) |

**Verdict:** DEFECT

**Evidence:** EV:MEASURED evidence/gv_circle-O0.txt:13-16 EV:MEASURED evidence/gv_circle-O2.txt:13-16 EV:REFERENCE evidence/gv_ref.ref.txt:98-152 EV:SOURCE nscad/src/geometry/Geometry.cpp:583 EV:SOURCE nscad/src/geometry/Geometry.cpp:623-629 EV:SOURCE nscad/include/nscad/geometry.hpp:468-472 EV:SOURCE Tree-3.1

**Sources:** internal.md:300-306, 346, 382-383; verify.md:97-100, 205, 258-259; research.md:704-726, 932.

---

## Item 4 - `is_angle_on_arc` fixed `ANGLE_EPS` slack and before-start wrap wedge (F4)

**NSCAD (verified, with two `CONTRADICTED` carry-forwards):** `Geometry::is_angle_on_arc`
(`nscad/src/geometry/Geometry.cpp:549-558`) tests
`cur <= span + policy::ANGLE_EPS || cur >= TWO_PI - policy::ANGLE_EPS` with fixed
`ANGLE_EPS = 1e-9 rad` and no radius argument. Header `nscad/include/nscad/geometry.hpp:478`
explicitly documents `"CCW arc test with ANGLE_EPS slack. start == end is treated as a full
circle"`. Measured at `-O0` and `-O2`:
- On arc `[0, 1e-8]`, `1e-8 + 0.5*ANGLE_EPS` (`5e-10 rad` past end) is accepted (`verify.md:101`).
  **CONTRADICTED carry-forward (`verify.md:102, 368-370`):** `internal.md:161, 348` misstated
  the linear overshoot past the arc end at `r = 1e8 m` as `1.05 m`; the verified overshoot past
  the end is `0.049999999999999954 m` (`~0.05 m`, `50,000 * GEOMETRIC_EPS`), whereas `1.05 m`
  is the total arc distance from the start.
- `detail::arc_angle_tol(1e8)` (`nscad/src/internal/tolerance.hpp:48-56`) is `1e-14 rad`
  (`50,000x` smaller) and rejects the overshoot (`verify.md:103`).
- Angle `-0.5*ANGLE_EPS` before start is accepted by `cur >= TWO_PI - policy::ANGLE_EPS`, giving
  `0.050000000000000003 m` past the start at `r = 1e8 m` (`verify.md:104`).
- `intersect_line_arc` (`nscad/src/geometry/Geometry.cpp:669, 675`) has `radius` in scope yet
  calls radius-less `is_angle_on_arc`, and `EditTrim.cpp:253` calls `is_angle_on_arc` while
  `EditTrim.cpp:139` uses `detail::arc_angle_tol(r)` without a before-start wrap clause
  (`verify.md:229, 262`).
- **CONTRADICTED copy-sweep carry-forward (`verify.md:261, 373-375`):** `internal.md:385`
  classified `angle_on_ccw_arc` (`nscad/src/snap/SnapEngine.cpp:583-591`, fixed `ANGLE_EPS`,
  no before-start wrap clause) as unreachable; it is live production code called at
  `nscad/src/snap/SnapEngine.cpp:655` and `nscad/src/snap/SnapEngine.cpp:677` (where
  `entity.radius()` is available).

**External (`research.md`):** CGAL `Direction_2::counterclockwise_in_between` tests exact CCW
angular ordering (`research.md:622-628`,
https://doc.cgal.org/latest/Kernel_23/classCGAL_1_1Direction__2.html), and `Circular_arc_2`
treats equal source/target as a full circle (`research.md:647-653`,
https://doc.cgal.org/latest/Circular_kernel_2/classCGAL_1_1Circular__arc__2.html). `ezdxf`
`arc_angle_span_deg`/`rad` computes CCW span in `[0, 360]` with explicit full-circle handling
(`research.md:630-636`, https://ezdxf.mozman.at/docs/math/core.html), and
`ConstructionArc.intersect_line` takes an explicit tolerance `abs_tol` (`research.md:732-739`,
https://ezdxf.readthedocs.io/en/stable/math/core.html). (`research.md:940` notes two verified
2D CAD/kernel precedents for arc angle membership.)

**Difference:** `design_choice` -- undocumented contract for the before-start
`TWO_PI - ANGLE_EPS` wrap clause, the `0.05 m` linear overshoot at `r = 1e8 m`, and
`intersect_line_arc` / `SnapEngine.cpp:583-591` dropping available `radius`; while the 3-arg
`is_angle_on_arc` signature explicitly documents `ANGLE_EPS` slack at `geometry.hpp:478`,
evolving it requires an owner API decision (add a radius/tol overload using `arc_angle_tol(r)`
and migrate `intersect_line_arc`, `EditTrim.cpp:253`, and `SnapEngine.cpp:583-591`, or tighten
the 3-arg slack to `ANGLE_ABS`, plus unify before-start wrap slack).

**Design source:** EV:SOURCE nscad/include/nscad/geometry.hpp:478

| C1 (Math) | C2 (Stability) | C3 (2D CAD scale 1e-6..1e8 m) | C4 (Simplicity) | C5 (Kernel Design Tree) |
|---|---|---|---|---|
| Mixed: matches `geometry.hpp:478` in `rad`, but breaks `1 um` spatial arc membership when radius is ignored | Deterministic modulo `normalize_angle` (Item 6) | Fail at large/small `r`: `0.05 m` overshoot at `r = 1e8` (`0.5*ANGLE_EPS`, up to `0.1 m` at full `ANGLE_EPS`); `1e-13 m` at `r = 1e-4` | Three divergent arc-angle checks (`Geometry.cpp:557`, `EditTrim.cpp:139`, `SnapEngine.cpp:591`) | Conflicts with `Tree-1.3` (`LES-POLICY-004`: shared `arc_angle_tol` predicate and single boundary convention) and `Tree-3.2` (`SnapEngine.cpp:583-591` live copy); not grounded in `Tree-1.3` (design source is `geometry.hpp:478` alone) |

**Verdict:** DESIGN_DECISION

**Evidence:** EV:MEASURED evidence/gv_arc-O0.txt:13-15 EV:MEASURED evidence/gv_arc-O2.txt:13-15 EV:SOURCE nscad/include/nscad/geometry.hpp:478-479 EV:SOURCE nscad/src/geometry/Geometry.cpp:549-558 EV:SOURCE nscad/src/geometry/Geometry.cpp:669 EV:SOURCE nscad/src/geometry/Geometry.cpp:675 EV:SOURCE nscad/src/internal/tolerance.hpp:48-56 EV:SOURCE nscad/include/nscad/policy.hpp:27-32 EV:SOURCE nscad/src/edit/EditTrim.cpp:139 EV:SOURCE nscad/src/edit/EditTrim.cpp:253 EV:SOURCE nscad/src/snap/SnapEngine.cpp:583-591 EV:SOURCE nscad/src/snap/SnapEngine.cpp:655 EV:SOURCE nscad/src/snap/SnapEngine.cpp:677 EV:SOURCE Tree-1.3 EV:SOURCE Tree-3.2 EV:SOURCE LES-POLICY-004

**Sources:** internal.md:77, 161, 348, 384-386, 444; verify.md:101-104, 229, 260-262, 368-370, 373-375; research.md:622-660, 732-739, 940.

---

## Item 5 - `bulge_to_arc` emits unswapped CW angles for negative bulge, contradicting CCW arc convention (F5)

**NSCAD (verified):** For chord `(0,0)-(1,0)` and `bulge = -1` (clockwise semicircle whose
verified midpoint is `(0.5, 0.5)` above the chord, matching exact oracle `direction = cw` and
`arc_mid = (0.5, 0.5)`), `Geometry::bulge_to_arc` (`nscad/src/geometry/Geometry.cpp:361-373`)
returns `center = (0.5, 0)`, `radius = 0.5`, `start = pi`, `end = 0` -- identical to
`bulge = +1` (whose midpoint is `(0.5, -0.5)` below the chord) (`internal.md:350`,
`verify.md:105-106`). Passing those angles to `is_angle_on_arc` returns `0` for the true top
midpoint (`pi/2`) and `1` for the opposite bottom point (`-pi/2`), and `intersect_line_arc`
returns `(0.5, -0.5)` on the wrong side of the circle (`verify.md:107-108`). The same defect
reproduces on a non-semicircle negative quarter-circle bulge `-(sqrt(2)-1)`: midpoint
`(0.5, 0.20710678118654757)` at angle `pi/2` yields `start = 2.3561944901923448`,
`end = 0.78539816339744783`, and `is_angle_on_arc(pi/2, start, end)` returns `0`
(`verify.md:109`). NSCAD's documented arc convention is CCW from `start_angle` to `end_angle`
(`nscad/include/nscad/geometry.hpp:478`, `nscad/tests/geometry/arc_ccw_angle_order.cpp:11`,
`verify.md:110`). `bulge_to_arc` has 0 production callers (`verify.md:233`).

**External (`research.md`):** `ezdxf.math.bulge_to_arc` explicitly swaps angles for negative
bulge (`research.md:526-535`, https://ezdxf.readthedocs.io/en/stable/math/core.html:
`"Important The return values always describe a counter-clockwise oriented arc, so for
clockwise arcs (negative bulge values) the start and end angles are swapped and the arc starts
at the end_point and ends at the start_point"`). `ezdxf.math.ConstructionArc` likewise swaps
start and end when `is_counter_clockwise` is `False` (`research.md:546-553`, same URL). CGAL
`Circular_arc_2` defines arcs strictly CCW from source to target (`research.md:564-572`,
https://doc.cgal.org/latest/Circular_kernel_2/classCGAL_1_1Circular__arc__2.html). Rust
`planar_geo::ArcSegment` retains an explicit signed sweep rather than discarding sign into
`(start, end)` (`research.md:555-562`, https://docs.rs/planar_geo/latest/planar_geo/).

**Difference:** `clear_defect` -- undocumented contract: `nscad/include/nscad/geometry.hpp:514-518`
does not state that negative bulges emit unswapped CW-traversal angles that drop orientation
and select the complementary arc under CCW arc predicates.

| C1 (Math) | C2 (Stability) | C3 (2D CAD scale 1e-6..1e8 m) | C4 (Simplicity) | C5 (Kernel Design Tree) |
|---|---|---|---|---|
| Fail: discards CW sign and selects the complementary arc | Deterministic wrong side | Fails at every scale for every `bulge < 0` | Swapping `start`/`end` when `bulge < 0` is 2 lines and aligns with `ezdxf` | Contradicts `Tree-3.1` (sibling `bulge_to_arc` disagrees with `bulge_midpoint`, `arc_segment_bounds`, `is_angle_on_arc`, and `intersect_line_arc`) |

**Verdict:** DEFECT

**Evidence:** EV:MEASURED evidence/gv_arc-O0.txt:16-24 EV:MEASURED evidence/gv_arc-O2.txt:16-24 EV:REFERENCE evidence/gv_ref.ref.txt:186-196 EV:SOURCE nscad/src/geometry/Geometry.cpp:361-373 EV:SOURCE nscad/include/nscad/geometry.hpp:478 EV:SOURCE nscad/include/nscad/geometry.hpp:514-518 EV:SOURCE nscad/tests/geometry/arc_ccw_angle_order.cpp:11 EV:SOURCE Tree-3.1

**Sources:** internal.md:338, 350, 387, 427, 448; verify.md:105-110, 217, 233, 263; research.md:526-572.

---

## Item 6 - `normalize_angle` uses `std::fmod` against rounded `TWO_PI` and introduces a libm determinism exception (F6)

**NSCAD (verified):** `Geometry::normalize_angle` (`nscad/src/geometry/Geometry.cpp:200-207`)
reduces via `std::fmod(rad, TWO_PI)` using the rounded double `TWO_PI`
(`nscad/include/nscad/geometry.hpp:34`). Measured at `-O0` and `-O2`:
- At `rad = 1e7`: returns `2.7075436367120531`, matching `mod_double_2pi` to `0 ULP` but
  differing from true `1e7 mod (2*pi)` (`2.7075436363222360...`) by `3.89817e-10 rad`
  (`877790 ULP`, `OUTSIDE` tolerance `1e-14 rad`) (`internal.md:352`, `verify.md:111-113`).
  At `r = 1e8 m`, that angle drift displaces a point by `~0.039 m` (`38,982 * GEOMETRIC_EPS`).
- In-range `0` and `1` are exact (`0 ULP`), `-1` is `5.2831853071795862` (`abs 2.44929e-16`,
  `0 ULP`), `-0` stays `-0` (which compares equal to `0` in `[0, 2*pi)`, `verify.md:151, 209`),
  and `NaN`, `+Inf`, `-Inf` return `NaN` (`verify.md:114`).
- `normalize_angle` has 15 production callers (`verify.md:230`), is the only radian `std::fmod`
  site (`verify.md:264`), and is listed in `LES-MATH-009` as a surviving libm determinism
  exception (non-Apple-clang platforms remain unmeasured; Item 18).
- `normalize_angle_range.cpp` (`nscad/tests/geometry/normalize_angle_range.cpp:1-63`) pins
  multiples of rounded `TWO_PI` and `Inf -> NaN`, but does not test true `2*pi` reduction at
  `1e7` (`verify.md:218`).

**External (`research.md`):** `ezdxf.math.arc_angle_span_deg`/`rad` documents normalized spans
in `[0, 360]` (`research.md:314-320`, https://ezdxf.mozman.at/docs/math/core.html);
Boost.Geometry `azimuth` documents radians and notes PostGIS range differences
(`research.md:322-328`,
https://www.boost.org/doc/libs/latest/libs/geometry/doc/html/geometry/reference/algorithms/azimuth/azimuth_2.html).
General-purpose Rust crates `angular` (`research.md:330-335`,
https://docs.rs/angular/latest/angular/enum.Angle.html) and `angular-units`
(`research.md:337-342`,
https://docs.rs/angular-units/latest/angular_units/trait.Angle.html) normalize into `[0, 2*pi)`
(general-purpose angle libraries, not 2D CAD/kernel precedents; `research.md:930` notes fewer
than three CAD/kernel precedents).

**Difference:** `clear_defect` -- undocumented contract: `nscad/include/nscad/geometry.hpp:452`
states `"Returns rad mapped into [0, 2*pi). Non-finite input returns NaN"` without stating
phase drift from rounded `double TWO_PI` or platform libm `std::fmod` dependence.

| C1 (Math) | C2 (Stability) | C3 (2D CAD scale 1e-6..1e8 m) | C4 (Simplicity) | C5 (Kernel Design Tree) |
|---|---|---|---|---|
| Fail: `3.90e-10 rad` phase error at `1e7`, linear growth with turn count | Fail: platform libm `std::fmod` exception (`LES-MATH-009`) | Fail: `0.039 m` (`3.9e4 * GEOMETRIC_EPS`) arc displacement at `r = 1e8 m` | Payne-Hanek reducer (`TrigPayneHanek.hpp`) already exists in kernel | Directly contradicts `Tree-1.4` (`LES-MATH-001`, `LES-MATH-009`: never reduce large angles with rounded `fmod(2*pi)`) |

**Verdict:** DEFECT

**Evidence:** EV:MEASURED evidence/gv_arc-O0.txt:25-32 EV:MEASURED evidence/gv_arc-O2.txt:25-32 EV:REFERENCE evidence/gv_ref.ref.txt:230-249 EV:SOURCE nscad/src/geometry/Geometry.cpp:200-207 EV:SOURCE nscad/include/nscad/geometry.hpp:34 EV:SOURCE nscad/include/nscad/geometry.hpp:452-453 EV:SOURCE nscad/tests/geometry/normalize_angle_range.cpp:1-63 EV:SOURCE Tree-1.4 EV:SOURCE LES-MATH-001 EV:SOURCE LES-MATH-009

**Sources:** internal.md:86, 88, 162, 177, 352, 388, 419, 429, 445, 464; verify.md:111-114, 151, 209, 218, 230, 239, 264; research.md:314-342, 930.

---

## Item 7 - `clip_line_to_box` accepts `NaN` and `+Inf` box corners as intersecting (F7)

**NSCAD (verified):** `Geometry::clip_line_to_box` (`nscad/src/geometry/Geometry.cpp:209-258`,
Liang-Barsky parametric clipper) checks `finite_pt(p1)`, `finite_pt(p2)`, and `box.is_empty()`,
but does not check finiteness of `box.min_pt` or `box.max_pt` (unlike file-local
`corners_finite` in `nscad/src/geometry/Bounds.cpp:13-16`). Measured at `-O0` and `-O2`:
- `box.max_pt.x = NaN` returns `intersects = 1`, `enter = (0, 0.5)`, `exit = (2, 0.5)` (the
  unclipped finite line end); `box.min_pt.x = NaN` returns `intersects = 1`, `enter = (0, 0.5)`,
  `exit = (1, 0.5)` (`internal.md:354`, `verify.md:115, 118`).
- `box.max_pt.x = +Inf` returns `intersects = 1`, `enter = (0, 0.5)`, `exit = (2, 0.5)`;
  `box.max_pt.x = -Inf` returns `intersects = 0`, `(0,0)-(0,0)` (`verify.md:116`).
- Finite box clips cleanly to `(0, 0.5)-(1, 0.5)`, empty box and non-finite line points return
  `intersects = 0` at origin (`verify.md:117`).
- `geometry_non_finite.cpp` (`nscad/tests/input_gate/geometry_non_finite.cpp:14-25`) does not
  construct a NaN box (`verify.md:220`).

**External (`research.md`):** Clipper2 (`clipper2-rs`, `research.md:807-815`,
https://crates.io/crates/clipper2-rs/0.3.1) rejects non-finite coordinates as an explicit
error rather than a successful geometry result. The QWT technical report on polygon clipping
(general-purpose research report, not a 2D CAD/kernel precedent; `research.md:826-832`,
https://czyt1988.github.io/QWT/tech-report/polygon-clipping/) documents that NaN comparisons
evaluate false and leak invalid clipped output. General-purpose graphics references describe
Liang-Barsky (`research.md:379-386`, https://en.wikipedia.org/wiki/Liang%E2%80%93Barsky),
Cohen-Sutherland (`research.md:350-359`,
https://en.wikipedia.org/wiki/Cohen%E2%80%93Sutherland_algorithm), and `mapbox/lineclip`
(`research.md:361-369`, https://raw.githubusercontent.com/mapbox/lineclip/master/index.js);
`research.md:936` notes no 2D CAD/kernel precedent with documented Cohen-Sutherland clipping
was verified.

**Difference:** `clear_defect` -- directly violates the documented header contract at
`nscad/include/nscad/geometry.hpp:445` (`"Returns false (no result) for non-finite input or
overflowing output"`), the file-local contract at `nscad/src/geometry/Geometry.cpp:16-17`,
and `Bounds2D` fail-closed box-query behavior (`LES-GEOMETRY-007`).

| C1 (Math) | C2 (Stability) | C3 (2D CAD scale 1e-6..1e8 m) | C4 (Simplicity) | C5 (Kernel Design Tree) |
|---|---|---|---|---|
| Fail: reports finite clipped intersection against a `NaN` or `+Inf` box | Deterministic fail-open bug | Finite boxes OK; fails on corrupted bounds | One 2-call `finite_pt(box.min_pt) && finite_pt(box.max_pt)` guard | Directly contradicts `Tree-2.1`, `Tree-3.1`, and `Tree-4.1.1` (`LES-GEOMETRY-007`: fail closed when any box corner is non-finite) |

**Verdict:** DEFECT

**Evidence:** EV:MEASURED evidence/gv_gate-O0.txt:13-19 EV:MEASURED evidence/gv_gate-O2.txt:13-19 EV:SOURCE nscad/include/nscad/geometry.hpp:445-446 EV:SOURCE nscad/src/geometry/Geometry.cpp:16-18 EV:SOURCE nscad/src/geometry/Geometry.cpp:209-216 EV:SOURCE nscad/src/geometry/Bounds.cpp:13-16 EV:SOURCE nscad/tests/input_gate/geometry_non_finite.cpp:14-25 EV:SOURCE Tree-2.1 EV:SOURCE Tree-3.1 EV:SOURCE Tree-4.1.1 EV:SOURCE LES-GEOMETRY-007

**Sources:** internal.md:93, 156, 179, 354, 390-391, 433; verify.md:115-118, 152, 220, 265; research.md:350-386, 807-815, 826-832, 936.

---

## Item 8 - `segments_overlap` lacks finite-input gate and returns `true` for `NaN`/`Inf` endpoints (F8)

**NSCAD (verified):** `Geometry::segments_overlap` (`nscad/src/geometry/Geometry.cpp:146-177`)
contains no `finite_pt` gate. Because `policy::is_zero` returns `false` on `NaN`/`Inf`,
`std::abs(cross) > ...` and `dist > GEOMETRIC_TOLERANCE` evaluate `false` on `NaN`, and
`std::min(t3, t4)` / `std::max(t3, t4)` drop a `NaN` second argument (`Geometry.cpp:173-174`).
Measured at `-O0` and `-O2` on base `(0,0)-(10,0)` with `(4,0)-(12,0)`: `p4 = NaN`, `p4 = +Inf`,
`p4 = -Inf`, and `p3 = -Inf` all return `true` (`1`); `p3 = NaN/+Inf` and `p1`/`p2` `NaN`/`+Inf`
return `false` (`internal.md:356`, `verify.md:119-120`). Finite overlap (`true`), gapped
(`false`), and 1 m offset (`false`) match the exact oracle (`verify.md:121`). `segments_overlap`
has 0 production callers (`verify.md:233`).

**External (`research.md`):** Clipper2 (`clipper2-rs`, `research.md:807-815`,
https://crates.io/crates/clipper2-rs/0.3.1) rejects non-finite coordinates as an error, never
a successful overlap. Boost.Geometry (`research.md:817-824`,
https://www.boost.org/doc/libs/1_74_0/libs/geometry/doc/html/geometry/release_notes.html)
treats `NaN`/`Infinity` points as invalid. CGAL `Segment_2::collinear_has_on`
(`research.md:221-226`, https://doc.cgal.org/latest/Kernel_23/classCGAL_1_1Segment__2.html)
and Rust `geo::algorithm::line_intersection::LineIntersection::Collinear`
(`research.md:197-203`,
https://docs.rs/geo/latest/geo/algorithm/line_intersection/enum.LineIntersection.html) model
collinear segment overlap on valid finite segments.

**Difference:** `clear_defect` -- undocumented contract: `nscad/include/nscad/geometry.hpp:437-438`
has no doc comment, and returning `true` for `NaN`/`Inf` endpoints contradicts `Geometry.cpp:16-17`
and sibling `intersect_lines`/`intersect_segments`.

| C1 (Math) | C2 (Stability) | C3 (2D CAD scale 1e-6..1e8 m) | C4 (Simplicity) | C5 (Kernel Design Tree) |
|---|---|---|---|---|
| Fail: non-finite segment classified as overlapping | Fail: divides by non-finite `len1` and relies on `std::min`/`std::max` NaN dropping | Finite cases match oracle; fails on non-finite inputs | One 4-point `finite_pt` gate plus `std::isfinite(len1/len2)` | Directly contradicts `Tree-2.1`, `Tree-2.2`, `Tree-3.1`, and `LES-GEOMETRY-002` (dividing by unchecked computed length) |

**Verdict:** DEFECT

**Evidence:** EV:MEASURED evidence/gv_gate-O0.txt:20-30 EV:MEASURED evidence/gv_gate-O2.txt:20-30 EV:MEASURED evidence/gv_base-O0.txt:23-25 EV:MEASURED evidence/gv_base-O2.txt:23-25 EV:REFERENCE evidence/gv_ref.ref.txt:250-273 EV:SOURCE nscad/src/geometry/Geometry.cpp:16-18 EV:SOURCE nscad/src/geometry/Geometry.cpp:146-177 EV:SOURCE nscad/include/nscad/geometry.hpp:437-438 EV:SOURCE Tree-2.1 EV:SOURCE Tree-2.2 EV:SOURCE Tree-3.1 EV:SOURCE LES-GEOMETRY-002

**Sources:** internal.md:89, 92, 174, 356, 392, 448; verify.md:119-121, 190, 193, 233, 266; research.md:197-226, 807-824.

---

## Item 9 - `closest_point_on_segment` maps `+/-Inf` queries to finite segment endpoints (F9)

**NSCAD (verified):** `Geometry::closest_point_on_segment` (`nscad/src/geometry/Geometry.cpp:62-80`)
has no `finite_pt` gate. Measured at `-O0` and `-O2` on `(0,0)-(1,0)`: query `(+Inf, 0)` returns
finite `(1, 0)`, query `(-Inf, 0)` returns finite `(0, 0)`, and query `(NaN, 0)` returns
`(nan, nan)` (`internal.md:358`, `verify.md:122, 147`). Caller `distance_to_segment`
(`Geometry.cpp:82-85`) returns `inf` for `+Inf` and `nan` for `NaN` (`verify.md:123`);
production caller `EditTrim::project_pick` (`nscad/src/edit/EditTrim.cpp:539`, `verify.md:231`)
receives a valid-looking finite point on `+/-Inf` queries. (Out-of-unit claim at
`internal.md:164` about `closest_on_segment` in `polygon_boolean_internal.hpp:48` was not
re-measured and is carried forward in Item 18; `verify.md:385-386`.)

**External (`research.md`):** JTS `LineSegment::closestPoint` (`research.md:74-81`,
https://locationtech.github.io/jts/javadoc/org/locationtech/jts/geom/LineSegment.html),
Boost.Geometry `closest_points` (`research.md:83-91`,
https://www.boost.org/latest/libs/geometry/doc/html/geometry/reference/algorithms/closest_points/closest_points_3.html),
Rust `geo` `ClosestPoint` (`research.md:93-104, 843-848`,
https://docs.rs/geo/0.30.0/src/geo/algorithm/closest_point.rs.html), and `ezdxf.math.closest_point`
(`research.md:106-111`, https://ezdxf.readthedocs.io/en/stable/math/core.html) define closest
projection for finite segments; Clipper2 (`clipper2-rs`, `research.md:807-815`,
https://crates.io/crates/clipper2-rs/0.3.1) and Boost.Geometry (`research.md:817-824`,
https://www.boost.org/doc/libs/1_74_0/libs/geometry/doc/html/geometry/release_notes.html)
treat `NaN`/`Infinity` coordinates as invalid rather than silently clamping them to finite
geometry.

**Difference:** `clear_defect` -- undocumented contract: `nscad/include/nscad/geometry.hpp:422-427`
has no doc comment on non-finite inputs, and mapping `+/-Inf` to finite endpoints violates
`Geometry.cpp:16-17` and hides upstream overflow as a valid projected point.

| C1 (Math) | C2 (Stability) | C3 (2D CAD scale 1e-6..1e8 m) | C4 (Simplicity) | C5 (Kernel Design Tree) |
|---|---|---|---|---|
| Fail: `+/-Inf` query silently becomes finite endpoint `(1, 0)` or `(0, 0)` | Deterministic silent fallback | Finite envelope OK; corrupts non-finite error propagation | One 3-point `finite_pt` check returning `{quiet_NaN, quiet_NaN}` | Directly contradicts `Tree-2.1` and `Tree-2.2` (`LES-INTERNAL-002`: return `quiet_NaN`, never a finite sentinel on invalid input) |

**Verdict:** DEFECT

**Evidence:** EV:MEASURED evidence/gv_gate-O0.txt:31-35 EV:MEASURED evidence/gv_gate-O2.txt:31-35 EV:SOURCE nscad/src/geometry/Geometry.cpp:16-18 EV:SOURCE nscad/src/geometry/Geometry.cpp:62-85 EV:SOURCE nscad/include/nscad/geometry.hpp:422-427 EV:SOURCE nscad/src/edit/EditTrim.cpp:539 EV:SOURCE Tree-2.1 EV:SOURCE Tree-2.2 EV:SOURCE LES-INTERNAL-002

**Sources:** internal.md:90, 170-171, 322, 358, 393, 446; verify.md:122-123, 147, 191, 231, 235, 267, 385-386; research.md:74-111, 807-824, 843-848, 944.

---

## Item 10 - `angle` returns `-pi` for `(+0, +0)` to `(-0, +0)` and finite `pi`/`0` for `+/-Inf` inputs (F10)

**NSCAD (verified):** `Geometry::angle` (`nscad/src/geometry/Geometry.cpp:196-198`) calls
`math::atan2(to.y - from.y, to.x - from.x)` with no finite-input or coincidence guard.
Header `nscad/include/nscad/geometry.hpp:450` states: `"Direction from 'from' to 'to' in
(-pi, pi]. Returns 0 when the points coincide (direction undefined)."` Measured at `-O0` and
`-O2`:
- `angle({+0, +0}, {+0, +0})` returns `0`, but `angle({+0, +0}, {-0, +0})` returns
  `-3.1415926535897931` (`-pi`), violating both the coincident-0 rule (`+0 == -0`) and the
  half-open range `(-pi, pi]` (`internal.md:360`, `verify.md:124, 126`).
- `angle({+Inf, 0}, {1, 0})` returns finite `3.1415926535897931` (`+pi`), and
  `angle({-Inf, 0}, {1, 0})` returns finite `0` (`verify.md:125`,
  `evidence/gv_gate-O0.txt:38-39`). `NaN` returns `nan` (`evidence/gv_gate-O0.txt:40`).
- `angle` has 0 production callers (`verify.md:233`).

**External (`research.md`):** JTS `LineSegment::angle()` (`research.md:287-292`,
https://locationtech.github.io/jts/javadoc/org/locationtech/jts/geom/LineSegment.html) and
Boost.Geometry `azimuth` (`research.md:274-285`,
https://www.boost.org/doc/libs/latest/libs/geometry/doc/html/geometry/reference/algorithms/azimuth/azimuth_2.html)
define directional angles in `(-pi, pi]` (from X-axis or Y-axis); CGAL `Direction_2` avoids
trig normalization (`research.md:294-300`,
https://doc.cgal.org/latest/Kernel_23/classCGAL_1_1Direction__2.html). Clipper2 (`clipper2-rs`,
`research.md:807-815`, https://crates.io/crates/clipper2-rs/0.3.1) and Boost.Geometry
(`research.md:817-824`,
https://www.boost.org/doc/libs/1_74_0/libs/geometry/doc/html/geometry/release_notes.html)
reject non-finite coordinates instead of producing finite angles.

**Difference:** `clear_defect` -- undocumented contract for non-finite inputs (returning finite
`pi` / `0` on `+/-Inf`), and direct violation of the documented coincident-0 and `(-pi, pi]`
contract at `nscad/include/nscad/geometry.hpp:450` on signed zero.

| C1 (Math) | C2 (Stability) | C3 (2D CAD scale 1e-6..1e8 m) | C4 (Simplicity) | C5 (Kernel Design Tree) |
|---|---|---|---|---|
| Fail: coincident `(+0, +0)` and `(-0, +0)` yield `-pi` outside `(-pi, pi]`; `+/-Inf` yields finite angle | Deterministic `atan2(-0, -0)` / `atan2(0, -Inf)` leak | Finite non-coincident inputs OK; signed zero arises routinely from reflections/negations | Two-line guard (`finite_pt` -> `quiet_NaN`, coincident -> `0.0`) | Non-finite part contradicts `Tree-2.1` and `Tree-2.2` (`LES-INTERNAL-002`); signed-zero part contradicts `geometry.hpp:450` (Tree: none - no non-pending Tree branch covers signed-zero `atan2` coincidence) |

**Verdict:** DEFECT

**Evidence:** EV:MEASURED evidence/gv_gate-O0.txt:36-40 EV:MEASURED evidence/gv_gate-O2.txt:36-40 EV:SOURCE nscad/include/nscad/geometry.hpp:450-451 EV:SOURCE nscad/src/geometry/Geometry.cpp:16-18 EV:SOURCE nscad/src/geometry/Geometry.cpp:196-198 EV:SOURCE Tree-2.1 EV:SOURCE Tree-2.2 EV:SOURCE LES-INTERNAL-002

**Sources:** internal.md:176, 360, 395, 448; verify.md:124-126, 233, 268; research.md:274-300, 807-824.

---

## Item 11 - `extend_segment` silently returns input points on overflowing segment length (F11)

**NSCAD (verified):** `Geometry::extend_segment` (`nscad/src/geometry/Geometry.cpp:260-269`)
computes `len = (p2 - p1).length()`, returns `{p1, p2}` when `policy::is_zero(len)`, and
otherwise computes `u = v / len` and `{p1 - u * d1, p2 + u * d2}`. Measured at `-O0` and `-O2`:
for `(0,0)` to `(1e200, 1e200)` extended by `(1, 1)`, `len` overflows to `+Inf`, `is_zero(+Inf)`
is `false`, `u = v / +Inf = (0, 0)`, and `extend_segment` silently returns the unchanged input
pair `(0,0)` and `(1e200, 1e200)`, indistinguishable from the zero-length fallback (`internal.md:362`,
`verify.md:127-129, 153`). Normal extend of `(0,0)-(1,0)` by `(1, 2)` returns `(-1, 0)` and
`(3, 0)`; `NaN` distance returns four `NaN`s (`verify.md:128`). Sibling `Point2D::normalized`
(`nscad/src/geometry/Point.cpp:23-32`) already checks `!std::isfinite(len)` before `is_zero(len)`
and returns `{quiet_NaN, quiet_NaN}` (`LES-GEOMETRY-008`). `extend_segment` has 0 production
callers (`verify.md:233`).

**External (`research.md`):** AutoCAD `EXTEND` (`research.md:392-401`,
https://help.autodesk.com/view/ACD/2026/ENU/?guid=GUID-89DD7B0F-F4F1-410D-9A3A-5847CA5F8744),
QCAD Trim/Extend (`research.md:403-418`,
https://www.qcad.org/en/manual/scripts/pro/modify/trimpro/doc/trimpro/), and LibreCAD
Lengthen/Trim (`research.md:420-428`, https://docs.librecad.org/en/latest/ref/tools.html)
define boundary-based entity extension; Clipper2 (`clipper2-rs`, `research.md:807-815, 894-899`,
https://crates.io/crates/clipper2-rs/0.3.1) rejects out-of-range/overflowing coordinates with
an explicit error instead of a silent no-op.

**Difference:** `clear_defect` -- undocumented contract: `nscad/include/nscad/geometry.hpp:447-448`
has no doc comment, and returning unchanged finite inputs on length overflow silently masks
overflow behind the zero-length fallback, contradicting `Point2D::normalized`.

| C1 (Math) | C2 (Stability) | C3 (2D CAD scale 1e-6..1e8 m) | C4 (Simplicity) | C5 (Kernel Design Tree) |
|---|---|---|---|---|
| Fail: conflates `+Inf` length overflow with zero-length segment | Deterministic silent no-op | In-envelope lengths stay finite; fails immediately on out-of-envelope overflow | One `if (!std::isfinite(len))` guard (or delegate unit vector to `v.normalized()`) | Directly contradicts `Tree-2.2`, `Tree-3.1`, and `Tree-4.1.1` (`LES-GEOMETRY-008`: overflow divide-by-length returns `quiet_NaN`, not the short-vector sentinel) |

**Verdict:** DEFECT

**Evidence:** EV:MEASURED evidence/gv_gate-O0.txt:41-44 EV:MEASURED evidence/gv_gate-O2.txt:41-44 EV:SOURCE nscad/src/geometry/Geometry.cpp:260-269 EV:SOURCE nscad/src/geometry/Point.cpp:23-32 EV:SOURCE nscad/include/nscad/geometry.hpp:447-448 EV:SOURCE Tree-2.2 EV:SOURCE Tree-3.1 EV:SOURCE Tree-4.1.1 EV:SOURCE LES-GEOMETRY-008

**Sources:** internal.md:90, 94, 180, 362, 396, 448; verify.md:127-129, 153, 191, 195, 233, 268; research.md:392-428, 807-815, 894-899.

---

## Item 12 - `tessellate_bulge` and `tessellate_polyline` collapse `dtheta` to `PI/16` when `1 - err/r` rounds to `1.0` (F12, F12b)

**NSCAD (verified, with one `INSUFFICIENT_EVIDENCE` sub-example carried forward):**
`Geometry::tessellate_bulge` (`nscad/src/geometry/Geometry.cpp:514-520`) sets
`double dtheta = PI / 16.0;` and updates it only when `cos_half = 1.0 - max_chord_error / radius`
satisfies `cos_half > -1.0 && cos_half < 1.0`. Whenever `max_chord_error / radius < 2^-53`,
`cos_half` rounds to `1.0`, `cos_half < 1.0` is `false`, and `dtheta` remains stuck at
`PI / 16.0` instead of shrinking or reaching the documented 256-step cap. Measured at `-O0` and
`-O2`:
- **F12 (`verify.md:130-133`):** Chord `(0,0)-(2e8,0)`, `bulge = 1` (`R = 1e8 m`),
  `max_chord_error = 1e-9 m`: returns `17` points (far below the 256-step cap) with measured
  chord deviation `481527.33278031647 m` (`~481 km` vs `1 nm` requested!), whereas looser
  `max_chord_error = 0.01 m` returns `257` points (at the cap) with deviation
  `1882.4717398881912 m`. Caller `tessellate_polyline` returns the exact same collapsed 17-point
  output (`internal.md:364`, `verify.md:130-132`).
- **F12b (verifier finding, `verify.md:140`):** Chord `2500 m`, `bulge = 1.5625e-5`
  (`R = 40000000.009765632 m`), `max_chord_error = 1e-9 m`: collapses to `3` points with chord
  deviation `0.0048828125 m` (`4.88e6x` the requested `1e-9 m` bound, far below the 256 cap),
  while `max_chord_error = 0.01 m` on the same arc returns `3` points honoring `0.0048828125 <= 0.01`
  (`verify.md:140, 181`).
- **Header contract (`verify.md:133`):** `nscad/include/nscad/geometry.hpp:525-526` explicitly
  promises `"The step count is clamped to [2, 256]. Below that cap, max_chord_error is the
  sagitta bound. At the 256 cap, max_chord_error is not guaranteed."`
- **Carry-forward `INSUFFICIENT_EVIDENCE` (`verify.md:134, 383-384`):** The exact internal
  short-arc numbers (`R = 100000000.0625`, `error = 0.01`, `5` points, sagitta `0.0078125` at
  `internal.md:364`) were not reproduced by `verify.md` (Item 18); the verifier confirmed the
  same short-arc `error = 0.01` regime on its own `R = 4e7 m` arc instead.
- `bulge.cpp` (`nscad/tests/geometry/bulge.cpp:236-260`) tests `error = 0.01` and does not
  cover `1 - err/r == 1.0` (`verify.md:219`).

**External (`research.md`):** `ezdxf.math.arc_segment_count(radius, angle, sagitta)` computes
the required segment count for a given maximum sagitta, and `ezdxf.path.Path.flattening`
subdivides to a maximum chord distance (`research.md:578-600`,
https://ezdxf.readthedocs.io/en/stable/math/core.html,
https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/path/path.py). Clipper2
`ArcTolerance` controls chord approximation of arcs (`research.md:602-616`,
https://github.com/PolyClipping/Clipper2/wiki/ClipperOffset-ArcTolerance). (`research.md:938`
notes two verified 2D CAD/kernel precedents for bulge tessellation.)

**Difference:** `clear_defect` -- directly violates the documented header contract at
`nscad/include/nscad/geometry.hpp:525-526`: requesting a tighter chord error produces 15x fewer
points and 255x larger sagitta below the 256-step cap.

| C1 (Math) | C2 (Stability) | C3 (2D CAD scale 1e-6..1e8 m) | C4 (Simplicity) | C5 (Kernel Design Tree) |
|---|---|---|---|---|
| Fail: non-monotonic error bound; violates `sagitta <= max_chord_error` below cap by `4.8e14x` | Fail: catastrophic cancellation in `1 - err/r` and `acos` near `1` | Fail: fires inside `MAX_COORDINATE` at `R = 4e7..1e8` with `err = 1e-9` | `4 * math::asin(std::sqrt(err / (2 * r)))` is a 1-line half-angle identity | Directly contradicts `Tree-1.3` (`LES-POLICY-006`: never silently override a caller-requested error bound with a hidden floor) |

**Verdict:** DEFECT

**Evidence:** EV:MEASURED evidence/gv_tess-O0.txt:13-14 EV:MEASURED evidence/gv_tess-O2.txt:13-14 EV:MEASURED evidence/gv_tess-O0.txt:22 EV:MEASURED evidence/gv_tess-O2.txt:22 EV:MEASURED evidence/gv_dev-O0.txt:13-14 EV:MEASURED evidence/gv_dev-O2.txt:13-14 EV:MEASURED evidence/gv_dev-O0.txt:18 EV:MEASURED evidence/gv_dev-O2.txt:18 EV:MEASURED evidence/gv_dev2-O0.txt:13-14 EV:MEASURED evidence/gv_dev2-O2.txt:13-14 EV:SOURCE nscad/src/geometry/Geometry.cpp:514-520 EV:SOURCE nscad/include/nscad/geometry.hpp:525-526 EV:SOURCE nscad/tests/geometry/bulge.cpp:236-260 EV:SOURCE Tree-1.3 EV:SOURCE LES-POLICY-006

**Sources:** internal.md:79, 82, 192, 324, 364, 397, 431; verify.md:130-134, 140, 181, 184, 219, 268, 383-384; research.md:578-616, 938.

---

## Item 13 - `bulge_segment_area` and `bulge_ring_signed_area` return finite `0` / straight-edge area on non-finite endpoints or bulges

**NSCAD (verified):** `Geometry::bulge_segment_area` (`nscad/src/geometry/Geometry.cpp:391-395`)
returns `0.0` whenever `bulge_arc` returns `false`, which covers both `BulgeKind::Straight` and
`BulgeKind::Degenerate` (non-finite `p1`, `p2`, or `bulge`). Measured at `-O0` and `-O2` in
the verifier's coverage sweep:
- `bulge_segment_area((0,0), (NaN, NaN), 1.0)` and `p2 = +/-Inf` return finite `0`
  (`verify.md:286, 294`), whereas `bulge_segment_length` propagates `nan`/`inf`
  (`verify.md:285, 293`) and `signed_area` returns `nan` on a `NaN` vertex (`verify.md:150`).
- `bulge_ring_signed_area` (`nscad/src/geometry/Geometry.cpp:414-425`) on a unit triangle with
  a `NaN` bulge returns finite `0.5` (silently reading the `NaN` bulge as a straight edge,
  `verify.md:157`), whereas a `NaN` or `+/-Inf` vertex returns `nan` (`verify.md:347-348`).
- Header `nscad/include/nscad/geometry.hpp:498-501` states `bulge_segment_area` returns `"0
  when the segment has no arc"`, and `geometry.hpp:489-490` defines "has no arc" as
  `bulge_kind != Arc` (which includes `Degenerate`). Header `geometry.hpp:502-506` states for
  `bulge_ring_signed_area` that `"a missing value reads as 0"`, without stating that a `NaN` or
  `Inf` bulge reads as `0`.

**External (`research.md`):** Clipper2 (`clipper2-rs`, `research.md:807-815`,
https://crates.io/crates/clipper2-rs/0.3.1) rejects non-finite coordinates and parameters as an
error rather than returning a valid area. Clipper2 `Area` (`research.md:232-243`,
https://github.com/PolyClipping/Clipper2/wiki/Area) and Rust `planar_geo` (`research.md:263-268`,
https://docs.rs/planar_geo/latest/planar_geo/) compute signed contour areas on valid finite
contours.

**Difference:** `design_choice` -- undocumented contract for treating a `NaN` bulge as `0` in
`bulge_ring_signed_area`, and a cross-sibling tension between `geometry.hpp:500` ("0 when the
segment has no arc", matching `tessellate_bulge` chord fallback at `geometry.hpp:522-524`) and
`Tree-2.2` / `signed_area` (which propagate `NaN` on non-finite vertices); owner decision is
needed on whether non-finite `p1`/`p2`/`bulge` in `bulge_segment_area` and non-finite `bulge`
in `bulge_ring_signed_area` should return `quiet_NaN` or remain `0`.

**Design source:** EV:SOURCE nscad/include/nscad/geometry.hpp:498-506

| C1 (Math) | C2 (Stability) | C3 (2D CAD scale 1e-6..1e8 m) | C4 (Simplicity) | C5 (Kernel Design Tree) |
|---|---|---|---|---|
| Mixed: consistent with `geometry.hpp:500`, but silent `0` on `NaN` endpoint/bulge hides corruption | Deterministic | Finite inputs exact (`verify.md:310, 326, 334, 350-351`) | One `isfinite` check distinguishes `Degenerate` from `Straight` | In tension with `Tree-2.2` (`LES-INTERNAL-002`: return `quiet_NaN` rather than finite sentinels) and `Tree-3.1` (`bulge_ring_signed_area` returns `NaN` for `NaN` vertex vs `0.5` for `NaN` bulge); not grounded in `Tree-2.2` (design source is `geometry.hpp:498-506`) |

**Verdict:** DESIGN_DECISION

**Evidence:** EV:MEASURED evidence/gv_gap-O0.txt:16 EV:MEASURED evidence/gv_gap-O2.txt:16 EV:MEASURED evidence/gv_gap-O0.txt:24 EV:MEASURED evidence/gv_gap-O2.txt:24 EV:MEASURED evidence/gv_gap-O0.txt:32 EV:MEASURED evidence/gv_gap-O2.txt:32 EV:MEASURED evidence/gv_gap-O0.txt:103-104 EV:MEASURED evidence/gv_gap-O2.txt:103-104 EV:MEASURED evidence/gv_gap2-O0.txt:13-14 EV:MEASURED evidence/gv_gap2-O2.txt:13-14 EV:SOURCE nscad/src/geometry/Geometry.cpp:391-425 EV:SOURCE nscad/include/nscad/geometry.hpp:489-490 EV:SOURCE nscad/include/nscad/geometry.hpp:498-506 EV:SOURCE Tree-2.2 EV:SOURCE Tree-3.1 EV:SOURCE LES-INTERNAL-002

**Sources:** internal.md:188-189, 266, 276-277; verify.md:157, 286, 294, 347-348; research.md:232-243, 263-268, 807-815.

---

## Item 14 - `distance` and `signed_area` baseline precision and translation invariance at `MAX_COORDINATE`

**NSCAD (verified):** `Geometry::distance` (`nscad/src/geometry/Geometry.cpp:58-60`) delegates
to `Point2D::distance_to`, returning `5` exact (`0 ULP`) for a 3-4-5 triangle both at the
origin and translated to `(1e8, 1e8)` (`internal.md:401`, `verify.md:146, 201`).
`Geometry::signed_area` (`nscad/src/geometry/Geometry.cpp:179-194`) uses a translation-invariant
shoelace fan anchored at `pts[0]`, returning `0 ULP` exact values for the CCW unit square (`1`),
CW square (`-1`), 3-4-5 triangle (`6`), and unit square at `(1e8, 1e8)` (`1`), returning `0`
for `n < 3`, and propagating `nan` for a `NaN` vertex (`internal.md:175, 403`,
`verify.md:150, 202`).

**External (`research.md`):** JTS `LineSegment::distance` (`research.md:36-43`,
https://locationtech.github.io/jts/javadoc/org/locationtech/jts/geom/LineSegment.html) and
Boost.Geometry `distance` (`research.md:45-51`,
https://www.boost.org/latest/libs/geometry/doc/html/geometry/reference/algorithms/distance/distance_2.html)
define Euclidean distance. Clipper2 `Area` (`research.md:232-243`,
https://github.com/PolyClipping/Clipper2/wiki/Area) and Boost.Geometry `area`
(`research.md:245-253`,
https://docs.rs/boost_geometry/latest/boost_geometry/algorithm/index.html) compute signed
shoelace area (CCW positive, CW negative in standard Cartesian Y-up coordinates).

**Difference:** `cleaner_in_nscad` -- translation-invariant fan around `pts[0]` (documented at
`Geometry.cpp:185-187`) preserves full double accuracy at `1e8` without global shoelace
cancellation, matching external CCW-positive sign conventions.

| C1 (Math) | C2 (Stability) | C3 (2D CAD scale 1e-6..1e8 m) | C4 (Simplicity) | C5 (Kernel Design Tree) |
|---|---|---|---|---|
| Pass: 0 ULP vs exact rational oracle on all verified cases | Translation-invariant fan avoids `1e16` cancellation | Pass at `MAX_COORDINATE` (`0 ULP` at `(1e8, 1e8)`) | Compact 15-line shoelace and 1-line delegate | Tree: none - no non-pending Tree branch governs Euclidean `distance` or polygon `signed_area` formulas; `NaN` vertex propagation is consistent with `Tree-2.2` |

**Verdict:** CORRECT

**Evidence:** EV:MEASURED evidence/gv_base-O0.txt:13-18 EV:MEASURED evidence/gv_base-O2.txt:13-18 EV:MEASURED evidence/gv_base-O0.txt:44-47 EV:MEASURED evidence/gv_base-O2.txt:44-47 EV:REFERENCE evidence/gv_ref.ref.txt:7-24 EV:SOURCE nscad/src/geometry/Geometry.cpp:58-60 EV:SOURCE nscad/src/geometry/Geometry.cpp:179-194 EV:SOURCE Tree-2.2

**Sources:** internal.md:169, 175, 328-329, 401, 403; verify.md:146, 150, 201-202; research.md:36-51, 232-261.

---

## Item 15 - `offset_polygon_variable` miter accuracy and non-finite input/output gating

**NSCAD (verified):** `Geometry::offset_polygon_variable` (`nscad/src/geometry/Geometry.cpp:271-295`)
rejects `n < 3`, short inset spans, any non-finite vertex or inset (`Geometry.cpp:275-286`),
delegates to `offset_edges` (`nscad/src/polygon/PolygonOffset.cpp`), and returns empty if any
computed output vertex is non-finite (`Geometry.cpp:288-293`). Measured at `-O0` and `-O2`:
unit square with `0.1` inset returns 4 vertices matching the exact `offset_edges_miter` oracle
within `2 ULP` (`verify.md:207`); `Inf` and `NaN` insets return `0` vertices (`verify.md:344`);
`+/-0` and negative polygon coordinates return 4 valid offset vertices (`verify.md:345-346`).
Miter/offset internals belong to the `polygon-offset` unit (`audits/units.json`).

**External (`research.md`):** Clipper2 `ClipperOffset` supports variable per-vertex offsets via
`DeltaCallback64` (`research.md:434-451`,
https://github.com/PolyClipping/Clipper2/wiki/ClipperOffset-Execute,
https://raw.githubusercontent.com/AngusJohnson/Clipper2/master/CPP/Clipper2Lib/include/clipper2/clipper.offset.h)
and rejects NaN/Inf deltas (`research.md:809`, https://crates.io/crates/clipper2-rs/0.3.1).
ClipperLib 6.4 (`research.md:462-469`,
http://www.angusj.com/delphi/clipper/documentation/Docs/Units/ClipperLib/Classes/ClipperOffset/Methods/AddPath.htm),
AutoCAD `OFFSET` (`research.md:471-480`,
https://help.autodesk.com/view/ACD/2026/ENU/?guid=GUID-C0E4246D-C420-42BD-A6FC-8B1852EFD005),
and `svgpathtools` (`research.md:482-488`, https://pypi.org/project/svgpathtools/) take a
single scalar offset distance (`research.md:934` notes Clipper2 is the sole verified precedent
for per-element variable offset).

**Difference:** `design_choice` -- undocumented contract in `nscad/include/nscad/geometry.hpp:459-461`
(no header doc comment for empty return on non-finite/short-span inputs, documented inline at
`Geometry.cpp:278`); wrapper validation conforms cleanly to `Tree-2.1` and `Tree-2.2`, and no
defect was measured in this unit.

| C1 (Math) | C2 (Stability) | C3 (2D CAD scale 1e-6..1e8 m) | C4 (Simplicity) | C5 (Kernel Design Tree) |
|---|---|---|---|---|
| Pass: within `2 ULP` of exact miter oracle on unit square | Non-finite inputs and outputs both fail closed to empty | Wrapper delegates envelope offset math to `offset_edges` (`polygon-offset` unit) | Thin 25-line validated wrapper | Consistent with `Tree-2.1` and `Tree-2.2` (rejects non-finite inputs and outputs before returning geometry) |

**Verdict:** CORRECT

**Evidence:** EV:MEASURED evidence/gv_base-O0.txt:39-43 EV:MEASURED evidence/gv_base-O2.txt:39-43 EV:MEASURED evidence/gv_gap-O0.txt:101-102 EV:MEASURED evidence/gv_gap-O2.txt:101-102 EV:MEASURED evidence/gv_gap2-O0.txt:27-28 EV:MEASURED evidence/gv_gap2-O2.txt:27-28 EV:REFERENCE evidence/gv_ref.ref.txt:274-313 EV:SOURCE nscad/src/geometry/Geometry.cpp:271-295 EV:SOURCE Tree-2.1 EV:SOURCE Tree-2.2

**Sources:** internal.md:181, 239-240, 336, 413, 456; verify.md:207, 236, 344-346; research.md:434-488, 807-815, 934.

---

## Item 16 - `intersect_line_circle` stable factored half-chord and early-reject output-parameter contract

**NSCAD (verified):** `Geometry::intersect_line_circle` (`nscad/src/geometry/Geometry.cpp:560-601`)
computes the half-chord via the factored form `std::sqrt((radius - h) * (radius + h))`
(`Geometry.cpp:583`) and returns the exact `2` intersection points (`y = +/-1.7263349150062195`)
on the near-tangent `r = 1e8` geometry where `intersect_circle_circle` collapses (`verify.md:99`).
Negative, `NaN`, and `+Inf` radius and `NaN` line endpoints all return `false`, clear
`out_count = 0`, and preserve `out_i1`/`out_i2` sentinels (`verify.md:160, 172`). Across all
output-parameter functions in `Geometry.cpp`, early rejects preserve point/struct sentinels:
`intersect_lines`, `intersect_segments`, `bulge_arc`, and `bulge_to_arc` leave all out
parameters untouched (`verify.md:168-171`), while `intersect_line_circle`,
`intersect_circle_circle`, and `intersect_line_arc` clear `out_count = 0` on entry and leave
unwritten point out-parameters untouched (`verify.md:160-162, 172-174`).

**External (`research.md`):** `ezdxf` `ConstructionCircle.intersect_line` and
`ConstructionArc.intersect_line` return sequences of 0, 1 (tangent/touching), or 2 points with
a tolerance parameter (`research.md:666-674, 732-739`,
https://ezdxf.readthedocs.io/en/stable/math/core.html). CGAL 2D Circular Kernel
`CGAL::intersection` emits multiplicity-tagged points to an output iterator
(`research.md:676-691, 741-748`,
https://doc.cgal.org/latest/Kernel_23/group__intersection__circular__grp.html). Rust
`planar_geo` computes circle-line and arc-line intersections directly (`research.md:693-698, 750-755`,
https://docs.rs/planar_geo/latest/planar_geo/). (`research.md:942` notes two verified 2D
CAD/kernel precedents with documented line-circle count contracts.)

**Difference:** `cleaner_in_nscad` -- factored `(radius - h)*(radius + h)` eliminates
near-tangent cancellation, and clearing `out_count = 0` unconditionally prevents uninitialized
hit-count reads in `-fno-exceptions` callers while preserving point sentinels on early reject
(undocumented contract in `geometry.hpp:429-436, 463-477` for early-reject out-parameter
preservation vs `out_count = 0` clearing; inline-documented at `Geometry.cpp:572-576`).

| C1 (Math) | C2 (Stability) | C3 (2D CAD scale 1e-6..1e8 m) | C4 (Simplicity) | C5 (Kernel Design Tree) |
|---|---|---|---|---|
| Pass: exact 2-point near-tangent result and clean early rejects | Factored half-chord avoids `r^2 - h^2` cancellation | Pass at `R = 1e8 m` (`nextafter(2e8, 0)` near-tangent) | Distance-based formulation independent of `p1-p2` segment length | Consistent with `Tree-2.1` and `Tree-2.2` (rejects non-finite points and negative/non-finite radius with `false` and `out_count = 0`) |

**Verdict:** CORRECT

**Evidence:** EV:MEASURED evidence/gv_circle-O0.txt:15 EV:MEASURED evidence/gv_circle-O2.txt:15 EV:MEASURED evidence/gv_circle-O0.txt:17-19 EV:MEASURED evidence/gv_circle-O2.txt:17-19 EV:MEASURED evidence/gv_out-O0.txt:13-17 EV:MEASURED evidence/gv_out-O2.txt:13-17 EV:MEASURED evidence/gv_cross-O0.txt:17 EV:MEASURED evidence/gv_cross-O2.txt:17 EV:MEASURED evidence/gv_cross-O0.txt:23-24 EV:MEASURED evidence/gv_cross-O2.txt:23-24 EV:SOURCE nscad/src/geometry/Geometry.cpp:560-601 EV:SOURCE nscad/include/nscad/geometry.hpp:463-467 EV:SOURCE Tree-2.1 EV:SOURCE Tree-2.2

**Sources:** internal.md:194-196, 287-296, 300-304, 409, 411; verify.md:99, 148-149, 160-162, 168-174, 206, 259; research.md:666-698, 732-755, 942, 946.

---

## Item 17 - Core bulge geometry, 2-point `bulge_ring_signed_area`, and `tessellate_polyline` closed-ring deduplication and 256-step cap

**NSCAD (verified, with one `CONTRADICTED` carry-forward):** Outside the specific defects in
Items 5, 12, and 13, the core bulge geometry and tessellation contracts are verified at `-O0`
and `-O2`:
- Positive bulge (`+1`) curves right of `p1 -> p2` (CCW, midpoint `(0.5, -0.5)`, `sweep = +pi`);
  negative bulge (`-1`) curves left (CW, midpoint `(0.5, 0.5)`, `sweep = -pi`). Center, radius,
  midpoint, arc length, and sweep magnitude match the exact/256-bit oracle to `0 ULP` on unit
  semicircles (the single `OUTSIDE` in `gv_angles.ref.txt:38` reflects only the oracle's
  unsigned `+pi` convention vs NSCAD's signed `-pi`, while `direction = cw` and midpoint match;
  `verify.md:204, 210`). Flat bulge `1e-6` on chord `1000 m` (`R = 2.5e8 m`) matches within
  `1 ULP` (`verify.md:204`), and `ChordFrame` (`Geometry.cpp:25-55`) avoids center-offset error
  at large radii (`LES-MATH-002` does not require `sincos_reduced` because `phi` stays inside
  `[-half, half]`; `verify.md:188`).
- Coverage sweep on `p2` across 8 bulge functions (`verify.md:283-338`): non-finite `p2` fails
  closed on `is_arc_bulge` (`0`), `bulge_arc`/`bulge_to_arc` (`false`, out preserved), and
  `arc_segment_bounds` (empty box), and propagates `nan`/`inf` on `bulge_midpoint` and
  `bulge_segment_length`.
- **CONTRADICTED carry-forward (`verify.md:156, 371-372`):** `internal.md:189` claimed
  `bulge_ring_signed_area` returns `0` for `n < 3`. In fact `Geometry.cpp:417` guards `n < 2`:
  a 2-point closed ring with two semicircle bulges returns `0.78539816339744828` (`pi/4`, exact
  circle area) and one bulge returns `0.39269908169872414` (`pi/8`), while `n < 2` and flat
  2-point rings return `0` (`evidence/gv_ring-O0.txt:13-18`).
- `tessellate_bulge` enforces the documented `[2, 256]` cap (`257` points at cap,
  `geometry.hpp:525-526`), returns `{p1, p2}` for `max_chord_error <= 0` or `NaN` or `NaN`
  bulge (`geometry.hpp:522-524`, `verify.md:159, 208`), and honors `error = 0.01` on unit and
  short large-radius arcs (`verify.md:181`, confirming the old `0.01 rad` floor from
  `LES-POLICY-006` is removed). `tessellate_polyline` drops `arc.front()` and the closing
  duplicate on closed rings (`Geometry.cpp:450-452`, `geometry.hpp:508-509`, `verify.md:182`,
  `LES-POLICY-007`).

**External (`research.md`):** DXF `LWPOLYLINE` group code 42 (`research.md:515-520`,
https://help.autodesk.com/cloudhelp/2023/ENU/AutoCAD-DXF/files/GUID-748FC305-F3F2-4F74-825A-61F04D757A50.htm)
and `ezdxf` LWPolyline tutorial (`research.md:494-501`,
https://ezdxf.readthedocs.io/en/stable/tutorials/lwpolyline.html) define identical sagitta/half-chord
bulge magnitude and right-for-positive / left-for-negative sign conventions. Rust `planar_geo`
notes exact arc contours (`research.md:263-268`, https://docs.rs/planar_geo/latest/planar_geo/),
supporting 2-vertex circular/lens loops. `ezdxf.path.Path.flattening` (`research.md:761-769`,
https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/path/path.py) raises
`ValueError` on `distance == 0.0`, whereas NSCAD uses a documented `-fno-exceptions` chord
fallback (`geometry.hpp:522-524`).

**Difference:** `cleaner_in_nscad` -- matches DXF/`ezdxf` bulge conventions, adds `ChordFrame`
large-radius accuracy, supports 2-point circular bulge rings cleanly, and documents its
`-fno-exceptions` cap and chord fallback (`geometry.hpp:408-415,482-526`).

| C1 (Math) | C2 (Stability) | C3 (2D CAD scale 1e-6..1e8 m) | C4 (Simplicity) | C5 (Kernel Design Tree) |
|---|---|---|---|---|
| Pass: 0-1 ULP on semicircle and flat bulge; exact 2-vertex circle area `pi/4` | `ChordFrame` avoids center-offset cancellation; series avoids `t - sin(t)` cancellation | Pass on flat bulge `R = 2.5e8 m` within `1 ULP` | Single `bulge_kind`/`bulge_arc` source of truth | Consistent with `Tree-1.4` (`LES-MATH-002` not triggered in `ChordFrame::at`), `Tree-2.1` (fail-closed `p2` gates), `LES-POLICY-007` (closed-ring drop), and `LES-POLICY-009` (256 fallback) |

**Verdict:** CORRECT

**Evidence:** EV:MEASURED evidence/gv_base-O0.txt:30-38 EV:MEASURED evidence/gv_base-O2.txt:30-38 EV:MEASURED evidence/gv_sweep-O0.txt:13-26 EV:MEASURED evidence/gv_sweep-O2.txt:13-26 EV:MEASURED evidence/gv_ring-O0.txt:13-18 EV:MEASURED evidence/gv_ring-O2.txt:13-18 EV:MEASURED evidence/gv_tess-O0.txt:14-24 EV:MEASURED evidence/gv_tess-O2.txt:14-24 EV:MEASURED evidence/gv_gap-O0.txt:13-100 EV:MEASURED evidence/gv_gap-O2.txt:13-100 EV:REFERENCE evidence/gv_ref.ref.txt:153-229 EV:REFERENCE evidence/gv_angles.ref.txt:7-62 EV:SOURCE nscad/include/nscad/geometry.hpp:408-415 EV:SOURCE nscad/include/nscad/geometry.hpp:482-526 EV:SOURCE nscad/src/geometry/Geometry.cpp:25-55 EV:SOURCE nscad/src/geometry/Geometry.cpp:414-425 EV:SOURCE nscad/src/geometry/Geometry.cpp:449-453 EV:SOURCE Tree-1.4 EV:SOURCE Tree-2.1 EV:SOURCE LES-POLICY-007 EV:SOURCE LES-POLICY-009 EV:SOURCE LES-MATH-002

**Sources:** internal.md:80, 87, 182-192, 407, 415-421; verify.md:154-159, 181-182, 188, 204, 208, 210, 283-338, 371-372; research.md:263-268, 494-520, 761-799.

---

## Item 18 - Unverified internal claims, out-of-unit sibling behavior, and non-Apple-clang libm determinism

**NSCAD (not verified):** Four areas remain unverified in `verify.md` and are carried forward
explicitly without asserting them as established facts or opening Action Items from them:
1. The exact internal F12 short-arc numbers (`R = 100000000.0625`, `error = 0.01`, `5` points,
   sagitta `0.0078125` at `internal.md:364`) were not reproduced by `verify.md` (`verify.md:134, 383-384`).
2. The out-of-unit claim (`internal.md:164`) that `closest_on_segment` in
   `nscad/src/internal/polygon_boolean_internal.hpp:48` returns `(nan, 0)` on a NaN query was
   not re-measured (`verify.md:385-386`; belongs to the `polygon-boolean` unit).
3. Non-finding per-argument checklist cells in `internal.md:202-257` (including header-inline
   `deg_to_rad`/`rad_to_deg` at `nscad/include/nscad/geometry.hpp:454-455`, already audited in
   `geometry-primitives`, and write-then-check overflow paths in `intersect_lines`/
   `intersect_segments`/`intersect_line_circle`/`intersect_circle_circle`) were inspected
   structurally rather than re-measured cell by cell (`verify.md:387-389`).
4. Cross-platform bit-identity of surviving libm calls (`std::fmod` at `Geometry.cpp:201` and
   `std::sqrt` at `Geometry.cpp:342, 577, 583, 629`) on platforms other than Apple clang 21.0.0
   arm64 macOS is unmeasured (`reproduce.md:5`, `LES-MATH-009`, `verify.md:189, 239-240`).

**External (`research.md`):** Boost.Geometry (`research.md:817-824`,
https://www.boost.org/doc/libs/1_74_0/libs/geometry/doc/html/geometry/release_notes.html) and
CGAL (`research.md:867-875`,
https://doc.cgal.org/latest/Kernel_23/group__kernel__predef.html) document platform/kernel
precision boundaries separately from individual analytic routines.

**Difference:** `design_choice` -- no verified difference is established for these unmeasured
items; they are preserved as explicit verification boundaries and generate no Action Items.

| C1 (Math) | C2 (Stability) | C3 (2D CAD scale 1e-6..1e8 m) | C4 (Simplicity) | C5 (Kernel Design Tree) |
|---|---|---|---|---|
| Unverified | Non-Apple libm unmeasured (`LES-MATH-009`) | Unverified for exact `R = 100000000.0625` case | N/A | Consistent with `Tree-1.4` (`LES-MATH-009`: unmeasured platforms stay `INSUFFICIENT_EVIDENCE`) |

**Verdict:** INSUFFICIENT_EVIDENCE

**Evidence:** EV:SOURCE Tree-1.4 EV:SOURCE LES-MATH-009 EV:SOURCE nscad/src/geometry/Geometry.cpp:201 EV:SOURCE nscad/src/geometry/Geometry.cpp:342 EV:SOURCE nscad/src/geometry/Geometry.cpp:577 EV:SOURCE nscad/src/geometry/Geometry.cpp:583 EV:SOURCE nscad/src/geometry/Geometry.cpp:629 EV:SOURCE nscad/src/internal/polygon_boolean_internal.hpp:48 EV:SOURCE nscad/include/nscad/geometry.hpp:454-455

**Sources:** internal.md:88, 164, 178, 202-257, 364, 433, 464-466; verify.md:134, 189, 239-240, 381-389; research.md:817-824, 867-875.

---

## Summary

| Final verdict | Count | Items |
|---|---|---|
| DEFECT | 11 | 1 (F1), 2 (F2), 3 (F3), 5 (F5), 6 (F6), 7 (F7), 8 (F8), 9 (F9), 10 (F10), 11 (F11), 12 (F12, F12b) |
| DESIGN_DECISION | 2 | 4 (F4), 13 (`bulge_segment_area` / `bulge_ring_signed_area` non-finite fallback) |
| CORRECT | 4 | 14 (`distance` / `signed_area`), 15 (`offset_polygon_variable`), 16 (`intersect_line_circle` & output params), 17 (core bulge geometry, 2-pt ring, polyline dedup & 256-cap) |
| INSUFFICIENT_EVIDENCE | 1 | 18 (unverified internal claims, out-of-unit sibling, non-Apple libm determinism) |

## Action Items

| ID | Kind | Target | Summary | Source |
|---|---|---|---|---|
| ACT-GEOMETRY-019 | DEFECT | nscad/src/geometry/Geometry.cpp:99, nscad/src/geometry/Geometry.cpp:125 | `intersect_lines` and `intersect_segments` reject genuine shallow in-segment crossings at `MAX_COORDINATE` (2 m rise over `1e8 m` at `t=u=0.5`) because `PARALLEL_REL_TOL` (`1e-7`) creates a 10 m blind zone (undocumented contract); calibrate or replace the parallelism gate so non-degenerate crossings inside the envelope succeed while truly parallel lines remain rejected. | Item 1, verify.md:89-93 |
| ACT-GEOMETRY-020 | DEFECT | nscad/src/geometry/Geometry.cpp:133-136 | `intersect_segments` compares dimensionless `t` and `u` against `policy::GEOMETRIC_EPS` (metres) and clamps `t`, accepting a 50 m overshoot on a `1e8 m` segment and rejecting a `9.54e-7 m` overshoot on a `0.015625 m` segment (undocumented contract); switch to `detail::param_on_segment` (`nscad/src/internal/tolerance.hpp:33`) using segment lengths. | Item 2, verify.md:94-96 |
| ACT-GEOMETRY-021 | DEFECT | nscad/src/geometry/Geometry.cpp:623-629 | `intersect_circle_circle` computes `r1*r1 - a*a`, causing catastrophic cancellation at `MAX_COORDINATE` (near-tangent `nextafter(2e8, 0)` collapses 2 hits with `h = 1.72633 m` to 1 hit at `y = 0`; `d = 199999999` has `1.25e-5 m` error, 6871948 ULP) (undocumented contract); use factored `(r1 - a) * (r1 + a)` matching `intersect_line_circle` and avoid `r1*r1 - r2*r2` cancellation in `a`. | Item 3, verify.md:97-100 |
| ACT-GEOMETRY-022 | DEFECT | nscad/src/geometry/Geometry.cpp:361-373 | `bulge_to_arc` emits unswapped CW-traversal `(start, end)` angles for negative bulges while dropping sweep sign, causing `is_angle_on_arc` and `intersect_line_arc` to select the complementary arc (undocumented contract); swap start and end angles for negative bulges to match NSCAD CCW arc convention and `ezdxf.math.bulge_to_arc`. | Item 5, verify.md:105-110 |
| ACT-GEOMETRY-023 | DEFECT | nscad/src/geometry/Geometry.cpp:200-207 | `normalize_angle` uses libm `std::fmod(rad, TWO_PI)` against rounded `double TWO_PI`, causing `3.89817e-10 rad` (`877790 ULP`, `~0.039 m` at `r = 1e8 m`) drift at `1e7` and keeping a platform libm determinism exception (`LES-MATH-009`) (undocumented contract); replace with deterministic Payne-Hanek / high-precision modular reduction into `[0, 2*pi)`. | Item 6, verify.md:111-114 |
| ACT-GEOMETRY-024 | DEFECT | nscad/src/geometry/Geometry.cpp:209-216 | `clip_line_to_box` checks line endpoints and `box.is_empty()` but not box-corner finiteness, returning `intersects = true` with unclipped finite output for `NaN` or `+Inf` corners in violation of `geometry.hpp:445` and `LES-GEOMETRY-007`; reject non-finite box corners before clipping. | Item 7, verify.md:115-118 |
| ACT-GEOMETRY-025 | DEFECT | nscad/src/geometry/Geometry.cpp:146-177 | `segments_overlap` lacks a `finite_pt` gate and drops `NaN` in `std::min`/`std::max`, returning `true` when `p4` is `NaN`/`+Inf`/`-Inf` or `p3` is `-Inf` (undocumented contract); reject non-finite `p1..p4` and non-finite intermediate lengths at entry. | Item 8, verify.md:119-121 |
| ACT-GEOMETRY-026 | DEFECT | nscad/src/geometry/Geometry.cpp:62-80 | `closest_point_on_segment` lacks a `finite_pt` gate and maps `+/-Inf` queries to finite endpoints `(1, 0)` / `(0, 0)` (undocumented contract); return `{quiet_NaN, quiet_NaN}` when `pt`, `seg_a`, or `seg_b` is non-finite per `Tree-2.1` and `Tree-2.2`. | Item 9, verify.md:122-123 |
| ACT-GEOMETRY-027 | DEFECT | nscad/src/geometry/Geometry.cpp:196-198 | `angle` returns `-pi` for coincident `(+0, +0)` to `(-0, +0)` (violating `geometry.hpp:450` range `(-pi, pi]` and coincident-0 rule) and finite `pi`/`0` for `+/-Inf` inputs (undocumented contract); return `quiet_NaN` for non-finite inputs and `0.0` for coincident points including signed zero. | Item 10, verify.md:124-126 |
| ACT-GEOMETRY-028 | DEFECT | nscad/src/geometry/Geometry.cpp:260-269 | `extend_segment` divides by overflowing `+Inf` length without `std::isfinite(len)`, silently returning unchanged input points indistinguishable from a zero-length segment (undocumented contract); check `std::isfinite(len)` and input finiteness before `is_zero(len)` and return quiet-NaN endpoints per `LES-GEOMETRY-008`. | Item 11, verify.md:127-129 |
| ACT-GEOMETRY-029 | DEFECT | nscad/src/geometry/Geometry.cpp:514-520 | `tessellate_bulge` (and caller `tessellate_polyline`) leaves `dtheta = PI/16` when `1 - max_chord_error / radius` rounds to `1.0`, returning 17 points (`481527 m` deviation at `R = 1e8`, `err = 1e-9`) or 3 points (`0.00488 m` deviation at `R = 4e7`, `err = 1e-9`) below the 256-step cap in violation of `geometry.hpp:525-526` and `LES-POLICY-006`; compute `dtheta` with `4 * math::asin(std::sqrt(err / (2 * r)))` without `1 - err/r` cancellation. | Item 12, verify.md:130-140 |
| ACT-GEOMETRY-030 | DESIGN_DECISION | nscad/src/geometry/Geometry.cpp:549-558, nscad/src/geometry/Geometry.cpp:669, nscad/src/geometry/Geometry.cpp:675 | Owner: `is_angle_on_arc` documents fixed `ANGLE_EPS` slack (`geometry.hpp:478`), causing `0.05 m` overshoot at `r = 1e8 m` (`0.5 * ANGLE_EPS`) and adding a before-start `TWO_PI - ANGLE_EPS` wrap clause absent from `EditTrim.cpp:139` and `SnapEngine.cpp:591`, while `intersect_line_arc` drops available `radius` (undocumented contract); decide whether to add a radius/tol overload using `detail::arc_angle_tol(r)` and migrate `intersect_line_arc` (and standardize before-start slack) or tighten the 3-arg default to `ANGLE_ABS`. | Item 4, verify.md:101-104 |
| ACT-GEOMETRY-031 | DESIGN_DECISION | nscad/src/geometry/Geometry.cpp:391-425 | Owner: `bulge_segment_area` returns finite `0.0` on non-finite `p2` (`geometry.hpp:500` "no arc") and `bulge_ring_signed_area` silently treats a `NaN` bulge as `0` returning finite `0.5` while returning `NaN` for a `NaN`/`Inf` vertex (undocumented contract); decide whether non-finite endpoints/bulges in `bulge_segment_area` and `bulge_ring_signed_area` should return `quiet_NaN` per `Tree-2.2` or preserve the `"no arc -> 0"` fallback. | Item 13, verify.md:157 |
| ACT-GEOMETRY-032 | DEFECT | nscad/src/edit/EditTrim.cpp:112 | Live copy of the F1 `PARALLEL_REL_TOL * d1.length() * d2.length()` parallelism gate in `add_line_hit` (called at `EditTrim.cpp:213`, contradicting `internal.md:372` unreachable claim) rejects genuine shallow crossings at `MAX_COORDINATE` (undocumented contract); align with the resolved F1 parallelism gate in `edit-trim` or via a shared helper per `Tree-3.2`. | Item 1, verify.md:249 |
| ACT-GEOMETRY-033 | DESIGN_DECISION | nscad/src/snap/SnapEngine.cpp:583-591 | Live copy of fixed-`ANGLE_EPS` arc angle membership in `angle_on_ccw_arc` (called at `SnapEngine.cpp:655, 677` with `entity.radius()` in scope, contradicting `internal.md:385` unreachable claim, and lacking the before-start wrap clause of `is_angle_on_arc`) (undocumented contract); align with `ACT-GEOMETRY-030` and `detail::arc_angle_tol(entity.radius())` in `snap-engine` per `Tree-3.2`. | Item 4, verify.md:261 |
| ACT-GEOMETRY-034 | TEST_GAP | nscad/tests/geometry/geometry_primitives.cpp:166-185 | Add regression tests for `Geometry.cpp` F1 shallow crossing at `MAX_COORDINATE` (`(0,0)-(1e8,0)` vs `(0,1)-(1e8,-1)`), F2 dimensioned `intersect_segments` endpoint window (`50 m` overshoot rejected at `1e8`, `9.54e-7 m` accepted at `0.015625`), and F3 near-tangent and `d = 199999999` `intersect_circle_circle` at `R = 1e8` (undocumented contract). | Item 1, Item 2, Item 3, verify.md:89-100 |
| ACT-GEOMETRY-035 | TEST_GAP | nscad/tests/geometry/arc_ccw_angle_order.cpp:11-53 | Add regression tests for `Geometry.cpp` F5 negative-bulge `bulge_to_arc` composed with `is_angle_on_arc` and `intersect_line_arc` (semicircle and quarter-circle CW bulges) and F4 arc-angle tolerance at `R = 1e8` (undocumented contract). | Item 4, Item 5, verify.md:101-110 |
| ACT-GEOMETRY-036 | TEST_GAP | nscad/tests/geometry/normalize_angle_range.cpp:1-72 | Add oracle-backed regression tests for `Geometry.cpp` F6 `normalize_angle(1e7)` against true `2*pi` (not rounded `TWO_PI`) and F10 `angle({+0,+0}, {-0,+0}) == 0` plus `angle` on `+/-Inf` returning `NaN` (undocumented contract). | Item 6, Item 10, verify.md:111-114 |
| ACT-GEOMETRY-037 | TEST_GAP | nscad/tests/input_gate/geometry_non_finite.cpp:14-60 | Add non-finite and overflow regression tests for `Geometry.cpp` F7 (`clip_line_to_box` with `NaN`/`+Inf` corners), F8 (`segments_overlap` with `NaN`/`+/-Inf` `p3`/`p4`), F9 (`closest_point_on_segment` with `+/-Inf` query), and F11 (`extend_segment` with overflowing `(1e200, 1e200)` length) (undocumented contract). | Item 7, Item 8, Item 9, Item 11, verify.md:115-129 |
| ACT-GEOMETRY-038 | TEST_GAP | nscad/tests/geometry/bulge.cpp:236-260 | Add `Geometry.cpp` F12 / F12b regression tests for `tessellate_bulge` and `tessellate_polyline` where `1 - max_chord_error / radius == 1.0` (`R = 1e8` and `R = 4e7` with `err = 1e-9`) checking actual chord deviation below the 256-step cap, plus 2-point `bulge_ring_signed_area` and non-finite bulge/endpoint area tests (undocumented contract). | Item 12, Item 13, verify.md:130-140 |
