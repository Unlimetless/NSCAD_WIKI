# Cross-Comparison Verdict: ga-distance-intersect

- **Unit:** `ga-distance-intersect` (`audits/units.json`: `nscad/src/geometry/Geometry.cpp` functions `finite_pt`, `distance`, `closest_point_on_segment`, `distance_to_segment`, `intersect_lines`, `intersect_segments`, `segments_overlap`)
- **Source commit:** `0730f1e` (`0730f1edb77cc13ee421e13155bc304918eae9c5`)
- **Inputs:** `internal.md` (641 lines), `research.md` (1173 lines), `verify.md` (138 lines), `na-justified.md` (4 lines), `lessons.md` (574 lines)
- **Verification carry-forward:** In `verify.md`, every reviewed runtime finding (`F-1`..`F-13`, sibling `F-1`..`F-2`, helper `F-1`..`F-5`), every oracle-math contract, every non-defect split, and every source-inspected test-gap claim was `VERIFIED` (`verify.md:138`). No claim in `verify.md` was `CONTRADICTED` or `INSUFFICIENT_EVIDENCE`. All 32 `-O0` vs `-O2` probe comparisons in `evidence/*.compare.txt` were `IDENTICAL`. Out-of-unit `copy-sweep` (`internal.md:592-617`) and `caller-impact` (`internal.md:619-641`) rows were not independently re-verified in `verify.md` and are carried forward explicitly as `INSUFFICIENT_EVIDENCE` in Item 21 (no Action Items are derived from Item 21).
- **Kernel Design Tree scope:** Non-pending branches `Tree-1.1`..`1.4`, `Tree-2.1`..`2.3`, `Tree-3.1`..`3.2`, and `Tree-4.1.1` from `lessons.md` are applied. Pending branches (`Tree-4.1.2`, `Tree-4.2`, `Tree-4.3`, `Tree-4.4`) carry no contract and are never cited as one.

## Summary of Verdicts

| Item | Function / Area | Category | Verdict | Action ID |
|---|---|---|---|---|
| Item 1 | `finite_pt` predicate and NaN/Inf gating split | `cleaner_in_nscad` | `CORRECT` | -- |
| Item 2 | `distance` finite-envelope accuracy, symmetry, NaN/Inf | `design_choice` | `CORRECT` | -- |
| Item 3 | `distance` overflow at `DBL_MAX` and underflow at `DBL_MIN` | `design_choice` | `DESIGN_DECISION` | `ACT-GEOMETRY-019` |
| Item 4 | `closest_point_on_segment` silent finite clamp on `+/-Inf` | `clear_defect` | `DEFECT` | `ACT-GEOMETRY-020` |
| Item 5 | `closest_point_on_segment` finite projection, NaN, zero-length | `cleaner_in_nscad` | `CORRECT` | -- |
| Item 6 | `closest_point_on_segment` `c2` underflow on `DBL_MIN` segment | `design_choice` | `DESIGN_DECISION` | `ACT-GEOMETRY-021` |
| Item 7 | `distance_to_segment` silent finite distance on `+/-Inf` endpoints | `clear_defect` | `DEFECT` | `ACT-GEOMETRY-022` |
| Item 8 | `distance_to_segment` finite-envelope composition and symmetry | `design_choice` | `CORRECT` | -- |
| Item 9 | `distance_to_segment` overflow at `DBL_MAX` and underflow at `DBL_MIN` | `design_choice` | `DESIGN_DECISION` | `ACT-GEOMETRY-023` |
| Item 10 | `intersect_lines` finite-envelope crossing, gating, aliasing | `design_choice` | `CORRECT` | -- |
| Item 11 | `intersect_lines` clobbers `out_intersection` on overflow failure | `clear_defect` | `DEFECT` | `ACT-GEOMETRY-024` |
| Item 12 | `intersect_lines` / `intersect_segments` `DBL_MAX` intermediate overflow | `design_choice` | `DESIGN_DECISION` | `ACT-GEOMETRY-025` |
| Item 13 | `intersect_segments` dimensionless `GEOMETRIC_EPS` on `t` and `u` | `clear_defect` | `DEFECT` | `ACT-GEOMETRY-026` |
| Item 14 | `intersect_segments` zero-length and short-segment degeneracy contract | `design_choice` | `DESIGN_DECISION` | `ACT-GEOMETRY-027` |
| Item 15 | `intersect_segments` finite crossing and separation from exact helpers | `design_choice` | `CORRECT` | -- |
| Item 16 | `segments_overlap` returns `true` on NaN/Inf `p4` and `+/-Inf` `p3` | `clear_defect` | `DEFECT` | `ACT-GEOMETRY-028` |
| Item 17 | `segments_overlap` asymmetric under segment swap `(p1,p2) <-> (p3,p4)` | `clear_defect` | `DEFECT` | `ACT-GEOMETRY-029` |
| Item 18 | `segments_overlap` `DBL_MAX` intermediate overflow and `t4` NaN path | `design_choice` | `DESIGN_DECISION` | `ACT-GEOMETRY-030` |
| Item 19 | `segments_overlap` finite-envelope overlap and length-scaled slack | `cleaner_in_nscad` | `CORRECT` | -- |
| Item 20 | Missing direct unit tests for verified `ga-distance-intersect` defects | `clear_defect` | `DEFECT` | `ACT-GEOMETRY-031` |
| Item 21 | Out-of-unit `copy-sweep` and `caller-impact` observations | -- | `INSUFFICIENT_EVIDENCE` | -- |

---

## Item 1 - `finite_pt` predicate and non-finite gating split across unit functions

**Verdict:** CORRECT

- **Verification status:** `VERIFIED` (`internal.md:17-29`, `internal.md:251`, `internal.md:271`, `internal.md:293`, `internal.md:321-322`; `verify.md:73`, `verify.md:85`, `verify.md:102`, `verify.md:114`).
- **Observed NSCAD behavior:** File-local `finite_pt(p)` returns `std::isfinite(p.x) && std::isfinite(p.y)` (`EV:SOURCE nscad/src/geometry/Geometry.cpp:16-18`), rejecting qNaN, sNaN, +Inf, and -Inf on either coordinate and accepting +/-0, negative values, `MAX_COORDINATE`, `DBL_MAX`, `DBL_MIN`, and `denorm_min`. `intersect_lines` and `intersect_segments` gate every input point through `finite_pt`, returning `false` and leaving `out_intersection` untouched (`EV:MEASURED evidence/vf_gadi_contracts-O0.txt:13-15`, `EV:MEASURED evidence/vf_gadi_contracts-O2.txt:13-15`, `EV:MEASURED evidence/vf_gadi_sib-O0.txt:13-15`, `EV:MEASURED evidence/vf_gadi_sib-O2.txt:13-15`, `EV:MEASURED evidence/ga_b1_matrix-O0.txt:13-21`, `EV:MEASURED evidence/ga_b1_matrix-O2.txt:13-21`). Numeric-return siblings (`distance`, `closest_point_on_segment`, `distance_to_segment`) omit `finite_pt` and propagate NaN (`EV:MEASURED evidence/vf_gadi_helpers-2-O0.txt:20`, `EV:MEASURED evidence/vf_gadi_helpers-2-O2.txt:20`); the missing `finite_pt` gate on `segments_overlap` and the `Inf` clamping on `closest_point_on_segment`/`distance_to_segment` are evaluated separately as defects in Items 4, 7, and 16.
- **External comparison:** Rust `geo` / `geo-types` requires valid non-NaN ordinates on `Coord` (`research.md:22-26`, `https://docs.rs/geo/latest/geo/geometry/struct.Coord.html`) and uses internal `is_finite` guards (`research.md:30-41`, `https://raw.githubusercontent.com/georust/geo/master/geo/src/algorithm/closest_point.rs`). JTS exposes `Coordinate.isValid()` (`research.md:61-65`, `https://locationtech.github.io/jts/javadoc/org/locationtech/jts/geom/Coordinate.html`). Boost.Geometry exposes geometry-level `is_valid` (`research.md:74-78`, `https://www.boost.org/doc/libs/latest/libs/geometry/doc/html/geometry/reference/algorithms/is_valid/is_valid_1.html`). Shapely returns `nan` from `distance` on empty or absent geometries (`research.md:94-101`, `https://shapely.readthedocs.io/en/latest/reference/shapely.distance.html`). `research.md:1075-1084` notes fewer than two public per-point finiteness predicates among surveyed systems.
- **Difference:** `cleaner_in_nscad` -- `finite_pt` is a minimal, zero-overhead predicate that enforces fail-closed non-finite rejection on boolean intersection predicates while allowing numeric-return siblings to propagate NaN cleanly.
- **Five criteria:**
  1. *Mathematical correctness:* Exact predicate for finiteness of both coordinates in R^2.
  2. *Numerical stability and determinism:* Uses `std::isfinite` only; bit-identical at `-O0` and `-O2` with no rounding.
  3. *2D CAD scale (`1e-6 m` to `1e8 m`):* Accepts all coordinates in the CAD envelope and up to `DBL_MAX`.
  4. *Kernel simplicity:* Single inline helper shared by `Geometry.cpp` predicates.
  5. *Kernel Design Tree consistency:* Consistent with `EV:SOURCE Tree-2.1` (non-finite rejection before numeric work on boolean predicates) and `EV:SOURCE Tree-2.2` (NaN propagation on numeric return types, fail-closed `false` on boolean return types).

---

## Item 2 - `Geometry::distance` finite-envelope accuracy, symmetry, and NaN/Inf propagation

**Verdict:** CORRECT

- **Verification status:** `VERIFIED` (`internal.md:30-49`, `internal.md:253`, `internal.md:273`, `internal.md:513`; `verify.md:60`, `verify.md:74`, `verify.md:86`).
- **Observed NSCAD behavior:** `Geometry::distance(a, b)` delegates to `a.distance_to(b)` (`EV:SOURCE nscad/src/geometry/Geometry.cpp:58-60`, `EV:SOURCE nscad/src/geometry/Point.cpp:35-43`), computing `std::sqrt(dx*dx + dy*dy)`. Across finite inputs in `[-MAX_COORDINATE, MAX_COORDINATE]`, results match the exact-rational oracle to `0` ULP: `(0,0)-(3,4) = 5`, `(1.5,-2.5)-(4.5,1.5) = 5`, `(0,0)-(1e8,0) = 1e8`, `(-1e8,0)-(1e8,0) = 2e8`, and envelope diagonal `(-1e8,-1e8)-(1e8,1e8) = 282842712.47461903` (`abs 2.119e-8`, `rel 7.49e-17`, `0 ULP`) (`EV:MEASURED evidence/vf_gadi_contracts-O0.txt:16-21`, `EV:MEASURED evidence/vf_gadi_contracts-O2.txt:16-21`, `EV:MEASURED evidence/vf_gadi_sib-O0.txt:18-21`, `EV:MEASURED evidence/vf_gadi_sib-O2.txt:18-21`, `EV:REFERENCE evidence/vf_ref_contracts.ref.txt:8`, `EV:REFERENCE evidence/vf_ref_contracts.ref.txt:10`, `EV:REFERENCE evidence/vf_ref_contracts.ref.txt:12`, `EV:REFERENCE evidence/ga_b1_oracle.ref.txt:22`). Swap symmetry, sign/reflection invariance, signed-zero equality (`0.0`), NaN propagation (`nan`), and Inf propagation (`+inf`) hold at both `-O0` and `-O2` (`EV:MEASURED evidence/ga_b1_matrix-O0.txt:22-35`, `EV:MEASURED evidence/ga_b1_matrix-O2.txt:22-35`).
- **External comparison:** Matches Boost.Geometry `pythagoras` strategy (`research.md:123-155`, `https://www.boost.org/doc/libs/master/boost/geometry/strategies/cartesian/distance_pythagoras.hpp`), Shapely `distance` (`research.md:201-211`, `https://shapely.readthedocs.io/en/latest/reference/shapely.distance.html`), and PostGIS `ST_Distance` (`research.md:215-222`, `https://www.postgis.net/docs/ST_Distance.html`). Differs in algorithm from Rust `geo` `hypot` (`research.md:169-178`, `https://raw.githubusercontent.com/georust/geo/master/geo/src/algorithm/line_measures/metric_spaces/euclidean/distance.rs`), whose scale-end consequence is evaluated in Item 3.
- **Difference:** `design_choice` -- direct `std::sqrt(dx*dx + dy*dy)` matches Boost.Geometry `pythagoras` and achieves 0-ULP accuracy across the entire 2D CAD coordinate envelope.
- **Five criteria:**
  1. *Mathematical correctness:* Exact Euclidean metric on all finite pairs inside the envelope.
  2. *Numerical stability and determinism:* Correctly rounded IEEE `std::sqrt`; `-O0` and `-O2` identical; `std::sqrt` is noted as a surviving `std::` call per `EV:SOURCE LES-MATH-009`.
  3. *2D CAD scale (`1e-6 m` to `1e8 m`):* Squared deltas lie in `[1e-12, 8e16]`, far from double overflow (`~1.8e308`) and underflow (`~2.2e-308`).
  4. *Kernel simplicity:* Single delegation to `Point2D::distance_to`.
  5. *Kernel Design Tree consistency:* Consistent with `EV:SOURCE Tree-2.2` (NaN propagates) and `EV:SOURCE Tree-1.4` / `EV:SOURCE LES-MATH-009`.

---

## Item 3 - `Geometry::distance` overflows to `+Inf` at `DBL_MAX` and underflows to `0` at `DBL_MIN`/`denorm_min` (Probe-matrix F-1)

**Verdict:** DESIGN_DECISION

**Design source:** External reference in `research.md:126-155` (Boost.Geometry `pythagoras` unscaled squared accumulation, `https://www.boost.org/doc/libs/master/boost/geometry/strategies/cartesian/distance_pythagoras.hpp`).

- **Verification status:** `VERIFIED` (`internal.md:34`, `internal.md:41`, `internal.md:545-546`, `internal.md:607-608`; `verify.md:104`).
- **Observed NSCAD behavior:** On coordinates far outside the CAD envelope, `Geometry::distance({DBL_MAX, 0}, {0, 0})` and `Geometry::distance({0, 0}, {DBL_MAX, 0})` overflow `dx*dx` and return `+Inf` while the exact reference is `1.7976931348623157e+308` (`OUTSIDE`); `Geometry::distance({DBL_MIN, 0}, {0, 0})` and `Geometry::distance({denorm_min, 0}, {0, 0})` underflow `dx*dx` and return `0.0` while the exact references are `2.2250738585072014e-308` (`rel 1.0`, `ulp 4503599627370496`) and `4.94066e-324` (`EV:MEASURED evidence/vf_gadi_scale-O0.txt:13-16`, `EV:MEASURED evidence/vf_gadi_scale-O2.txt:13-16`, `EV:REFERENCE evidence/vf_ref_scale.ref.txt:8`, `EV:REFERENCE evidence/vf_ref_scale.ref.txt:10`, `EV:REFERENCE evidence/ga_b1_oracle.ref.txt:14`, `EV:REFERENCE evidence/ga_b1_oracle.ref.txt:16`, `EV:REFERENCE evidence/ga_b1_oracle.ref.txt:18`). `nscad/include/nscad/geometry.hpp:421` carries no doc comment stating an envelope precondition or overflow/underflow limits (`EV:SOURCE nscad/include/nscad/geometry.hpp:421`, `EV:SOURCE nscad/src/geometry/Geometry.cpp:58-60`, `EV:SOURCE nscad/src/geometry/Point.cpp:35-43`).
- **External comparison:** Boost.Geometry `pythagoras` (`research.md:126-155`, `https://www.boost.org/doc/libs/master/boost/geometry/strategies/cartesian/distance_pythagoras.hpp`) performs unscaled `d * d` accumulation with the same overflow/underflow range. CGAL (`research.md:86-88`, `https://doc.cgal.org/latest/Kernel_23/index.html`) notes that built-in `double` can compute incorrect results due to overflow. In contrast, Rust `geo` (`research.md:173-178`, `https://raw.githubusercontent.com/georust/geo/master/geo/src/algorithm/line_measures/metric_spaces/euclidean/distance.rs`) uses `delta.x.hypot(delta.y)`, avoiding intermediate squaring overflow and underflow across the full finite `f64` range.
- **Difference:** `design_choice` -- undocumented contract: NSCAD uses unscaled `std::sqrt(dx*dx + dy*dy)` (matching Boost.Geometry) without documenting its finite-envelope precondition in `geometry.hpp:421`. Owner must decide between (A) routing `Geometry::distance` through scaled `hypot` (Rust `geo` style, full `double` range) or (B) keeping unscaled `std::sqrt(dx*dx + dy*dy)` for speed inside `[-MAX_COORDINATE, MAX_COORDINATE]` and documenting the overflow/underflow envelope precondition in `geometry.hpp:421`.
- **Five criteria:**
  1. *Mathematical correctness:* Wrong (`+Inf` or `0`) beyond `|delta| > ~1.34e154` or `< ~1.49e-154`; exact across `[1e-150, 1e150]`.
  2. *Numerical stability and determinism:* Deterministic at `-O0` and `-O2`; intermediate squaring is not scale-safe at IEEE extremes.
  3. *2D CAD scale (`1e-6 m` to `1e8 m`):* Fully unaffected inside the CAD envelope (`MAX_COORDINATE = 1e8` gives max `dx^2 + dy^2 = 8e16`).
  4. *Kernel simplicity:* Retaining `a.distance_to(b)` with a documented precondition is simplest; using kernel `hypot` adds a single helper call.
  5. *Kernel Design Tree consistency:* Tree: none - no non-pending branch requires scaling Euclidean distance beyond `[-MAX_COORDINATE, MAX_COORDINATE]`; `EV:SOURCE Tree-2.3` requires documenting input preconditions if raw squaring is kept.

---

## Item 4 - `Geometry::closest_point_on_segment` silently returns finite segment endpoints on `+/-Inf` inputs (Probe-matrix F-2)

**Verdict:** DEFECT

- **Verification status:** `VERIFIED` (`internal.md:51`, `internal.md:58`, `internal.md:65`, `internal.md:547-548`, `internal.md:550`; `verify.md:104`).
- **Observed NSCAD behavior:** `Geometry::closest_point_on_segment` has no `finite_pt` guard (`EV:SOURCE nscad/src/geometry/Geometry.cpp:62-80`, `EV:SOURCE nscad/include/nscad/geometry.hpp:422-424`). On segment `(0,0)-(10,0)` with query `(5,10)`:
  - `pt = (+Inf, 0)` returns finite `(10, 0)` and `pt = (-Inf, 0)` returns finite `(0, 0)`, whereas `pt = (0, +/-Inf)` returns `(nan, nan)` (`EV:MEASURED evidence/vf_gadi_inf_cells-O0.txt:13-16`, `EV:MEASURED evidence/vf_gadi_inf_cells-O2.txt:13-16`).
  - `seg_a = (+/-Inf, 0)` and `seg_a = (0, +/-Inf)` all return finite `(10, 0)` (`EV:MEASURED evidence/vf_gadi_inf_cells-O0.txt:17-20`, `EV:MEASURED evidence/vf_gadi_inf_cells-O2.txt:17-20`).
  - `seg_b = (-Inf, 0)` and `seg_b = (10, -Inf)` return finite `(0, 0)`, while `seg_b = (+Inf, 0)` returns `(+inf, 0)` and `seg_b = (10, +Inf)` returns `(10, +inf)` (`EV:MEASURED evidence/vf_gadi_inf_cells-O0.txt:21-24`, `EV:MEASURED evidence/vf_gadi_inf_cells-O2.txt:21-24`).
  - Thus 10 of 12 tested `Inf` inputs silently fabricate a finite point on the segment (`c1 <= 0.0` or `c1 >= c2` with `+Inf >= +Inf` evaluating true) instead of signaling non-finite failure.
- **External comparison:** Boost.Geometry `compute_closest_point_to_segment` (`research.md:298-311`, `https://www.boost.org/doc/libs/master/boost/geometry/strategies/cartesian/closest_points_pt_seg.hpp`) uses the same unguarded `c1 <= 0` / `c2 <= c1` tests with no documented non-finite contract (`research.md:1061`). Rust `geo` (`research.md:34-40`, `research.md:394-405`, `https://raw.githubusercontent.com/georust/geo/master/geo/src/algorithm/closest_point.rs`) checks `is_finite(self.start) && is_finite(self.end) && is_finite(p.0)` before scaling and documents coordinate finiteness on `Coord` (`research.md:25-26`, `https://docs.rs/geo/latest/geo/geometry/struct.Coord.html`).
- **Difference:** `clear_defect` -- undocumented contract: neither `geometry.hpp:422-424` nor any comment states that `+/-Inf` coordinates silently clamp to finite endpoints, and returning finite `{0, 0}` or `{10, 0}` from infinite inputs silently hides corrupted geometry and breaks downstream `distance_to_segment` (Item 7).
- **Five criteria:**
  1. *Mathematical correctness:* An infinite query or infinite segment endpoint has no well-defined finite closest point; axis-dependent switching between `{10,0}`, `{0,0}`, `{inf,0}`, and `{nan,nan}` is mathematically inconsistent.
  2. *Numerical stability and determinism:* Deterministic at `-O0` and `-O2`, but silently converts non-finite inputs into finite coordinates.
  3. *2D CAD scale (`1e-6 m` to `1e8 m`):* Infinite values arise from upstream overflow or hostile input and must be rejected, not masked as valid coordinates.
  4. *Kernel simplicity:* A single entry guard `if (!finite_pt(pt) || !finite_pt(seg_a) || !finite_pt(seg_b)) return {qnan, qnan};` eliminates all 12 inconsistent paths cleanly.
  5. *Kernel Design Tree consistency:* Directly contradicts `EV:SOURCE Tree-2.1` (non-finite rejection before numeric comparison) and `EV:SOURCE Tree-2.2` (`EV:SOURCE LES-INTERNAL-002`, `EV:SOURCE LES-GEOMETRY-008`: misuse/non-finite numeric paths return `quiet_NaN`, never finite sentinels).

---

## Item 5 - `Geometry::closest_point_on_segment` finite-envelope projection, NaN query propagation, and zero-length endpoint return

**Verdict:** CORRECT

- **Verification status:** `VERIFIED` (`internal.md:50`, `internal.md:52-54`, `internal.md:57`, `internal.md:59-60`, `internal.md:64`, `internal.md:66-67`, `internal.md:71-76`, `internal.md:255`, `internal.md:275`, `internal.md:318-320`; `verify.md:62`, `verify.md:75`, `verify.md:87`, `verify.md:101`).
- **Observed NSCAD behavior:** On finite inputs inside `[-MAX_COORDINATE, MAX_COORDINATE]`, `Geometry::closest_point_on_segment` returns exact clamped projections: `(2,3)->(0,0)-(4,0) = (2,0)`, `(-1,5) -> (0,0)`, `(9,9)` on degenerate `(0,0)-(0,0) -> (0,0)`, vertical `(0,4)`, endpoint-swap invariant (`(4,0)`), reflection invariant, and `1e-7 m` segment interior `(5e-8, 0)` (`EV:MEASURED evidence/vf_gadi_contracts-O0.txt:22-25`, `EV:MEASURED evidence/vf_gadi_contracts-O2.txt:22-25`, `EV:MEASURED evidence/vf_gadi_sib-O0.txt:22-24`, `EV:MEASURED evidence/vf_gadi_sib-O2.txt:22-24`, `EV:MEASURED evidence/vf_gadi_extra-O0.txt:15-16`, `EV:MEASURED evidence/vf_gadi_extra-O2.txt:15-16`, `EV:SOURCE nscad/src/geometry/Geometry.cpp:62-80`). On a NaN query `(NaN, 0)` against horizontal `(0,0)-(1,0)`, `Geometry::closest_point_on_segment` returns `{NaN, NaN}` (both coordinates non-finite), whereas out-of-unit helper `internal::closest_on_segment` (`EV:SOURCE nscad/src/internal/polygon_boolean_internal.hpp:48-71`, owned by future unit `polygon-boolean`) takes its axis-parallel branch and returns half-finite `{NaN, 0}` (`EV:MEASURED evidence/vf_gadi_helpers-2-O0.txt:16-19`, `EV:MEASURED evidence/vf_gadi_helpers-2-O2.txt:16-19`). Note: that out-of-unit `{NaN, 0}` behavior in `polygon_boolean_internal.hpp:48-71` is recorded here for the future `polygon-boolean` audit per `Tree-3.2` and is not a defect of `Geometry::closest_point_on_segment`.
- **External comparison:** Matches Boost.Geometry `compute_closest_point_to_segment` (`research.md:258-321`, `https://www.boost.org/doc/libs/master/boost/geometry/strategies/cartesian/closest_points_pt_seg.hpp`), which returns `p1` for a zero-length segment via `c1 <= 0`. Differs from Rust `geo` (`research.md:385-389`, `https://raw.githubusercontent.com/georust/geo/master/geo/src/algorithm/closest_point.rs`), which returns `Closest::Indeterminate` for a zero-length segment. Matches Shapely `shortest_line` and PostGIS `ST_ClosestPoint` for interior/endpoint projection (`research.md:437-460`, `https://shapely.readthedocs.io/en/latest/reference/shapely.shortest_line.html`, `https://www.postgis.net/docs/manual-3.3/ST_ClosestPoint.html`).
- **Difference:** `cleaner_in_nscad` -- returning the unique stored endpoint `seg_a` for a zero-length segment `[a, a]` is mathematically exact and avoids an enum wrapper (unlike Rust `geo` `Closest::Indeterminate`), and returning `{NaN, NaN}` on a NaN query is cleaner than `internal::closest_on_segment`'s half-finite `{NaN, 0}`.
- **Five criteria:**
  1. *Mathematical correctness:* Unique Euclidean minimizer on closed segment `[seg_a, seg_b]`, including the singleton `{seg_a}` when `seg_a == seg_b`.
  2. *Numerical stability and determinism:* Exact stored endpoints on clamped branches (`c1 <= 0`, `c1 >= c2`); `-O0` and `-O2` identical.
  3. *2D CAD scale (`1e-6 m` to `1e8 m`):* Accurate across the entire envelope including `1e-7 m` segments and `1e8 m` spans.
  4. *Kernel simplicity:* Direct 15-line projection returning `Point2D` without wrapper types.
  5. *Kernel Design Tree consistency:* Consistent with `EV:SOURCE Tree-2.2` on NaN queries (`{NaN, NaN}` rather than half-finite `{NaN, 0}`) and `EV:SOURCE Tree-3.2` (deferring out-of-unit `polygon_boolean_internal.hpp` to `polygon-boolean`).

---

## Item 6 - `Geometry::closest_point_on_segment` underflows squared segment length `c2` on `DBL_MIN` segments (Probe-matrix F-3)

**Verdict:** DESIGN_DECISION

**Design source:** External reference in `research.md:258-321` (Boost.Geometry `compute_closest_point_to_segment` unscaled dot products `c1` and `c2`, `https://www.boost.org/doc/libs/master/boost/geometry/strategies/cartesian/closest_points_pt_seg.hpp`).

- **Verification status:** `VERIFIED` (`internal.md:61`, `internal.md:68`, `internal.md:549`, `internal.md:551`; `verify.md:104`).
- **Observed NSCAD behavior:** On segment `(0,0)-(2*DBL_MIN, 0)` with query `(DBL_MIN, 1.0)` (exact midpoint foot `(DBL_MIN, 0)`), `c2 = v.dot(v)` underflows to `0.0`, taking the `c2 <= 0.0` degenerate branch and returning `(0, 0)` (same for `2*denorm_min`) (`EV:MEASURED evidence/vf_gadi_scale-O0.txt:19-20`, `EV:MEASURED evidence/vf_gadi_scale-O2.txt:19-20`, `EV:MEASURED evidence/ga_b1_f03_scale-O0.txt:14-15`, `EV:MEASURED evidence/ga_b1_f03_scale-O2.txt:14-15`, `EV:REFERENCE evidence/ga_b1_oracle_tiny.ref.txt:8`, `EV:SOURCE nscad/src/geometry/Geometry.cpp:66-69`). `nscad/include/nscad/geometry.hpp:422-424` carries no doc comment stating the coordinate/length precondition (`EV:SOURCE nscad/include/nscad/geometry.hpp:422-424`).
- **External comparison:** Boost.Geometry `compute_closest_point_to_segment` (`research.md:298-315`, `https://www.boost.org/doc/libs/master/boost/geometry/strategies/cartesian/closest_points_pt_seg.hpp`) uses unscaled dot products with the same underflow/overflow range. Rust `geo` `ClosestPoint::closest_point` (`research.md:394-406`, `https://raw.githubusercontent.com/georust/geo/master/geo/src/algorithm/closest_point.rs`) detects `!(squared_length.is_normal() && numerator.is_finite())` and falls back to `scaled_projection`.
- **Difference:** `design_choice` -- undocumented contract: `geometry.hpp:422-424` does not state the unscaled-dot-product range precondition. Owner must decide between (A) adding a Rust `geo`-style scaled fallback when `c2` underflows/overflows or `c1` overflows, or (B) keeping unscaled dot products for speed inside the CAD envelope and documenting the range precondition in `geometry.hpp:422-424`.
- **Five criteria:**
  1. *Mathematical correctness:* Collapses segments shorter than `~1.5e-154 m` to `seg_a`; exact on all segments with `|v| >= ~1e-150 m`.
  2. *Numerical stability and determinism:* Deterministic at `-O0` and `-O2`; unscaled squaring underflows/overflows at extreme exponents.
  3. *2D CAD scale (`1e-6 m` to `1e8 m`):* Inside the CAD envelope, `c2` is in `[1e-12, 8e16]`, 146+ orders of magnitude from double limits.
  4. *Kernel simplicity:* Unscaled dot product is simpler; a cold scaled fallback adds ~15 lines.
  5. *Kernel Design Tree consistency:* Tree: none - no non-pending branch requires sub-`1e-154 m` projection outside the CAD scale; `EV:SOURCE Tree-2.3` requires documenting input preconditions if unscaled dot products are retained.

---

## Item 7 - `Geometry::distance_to_segment` silently returns finite distances on `+/-Inf` segment endpoints (Probe-matrix F-4)

**Verdict:** DEFECT

- **Verification status:** `VERIFIED` (`internal.md:85`, `internal.md:92`, `internal.md:99`, `internal.md:553-554`; `verify.md:105`).
- **Observed NSCAD behavior:** `Geometry::distance_to_segment` calls `closest_point_on_segment` then `distance` with no non-finite gate (`EV:SOURCE nscad/src/geometry/Geometry.cpp:82-85`, `EV:SOURCE nscad/include/nscad/geometry.hpp:425-427`). Because `closest_point_on_segment` clamps infinite endpoints to finite endpoints (Item 4), `distance_to_segment({5, 10}, seg_a, seg_b)` silently returns finite `11.180339887498949` (`sqrt(125)`) for all four `seg_a = (+/-Inf, 0)` / `(0, +/-Inf)` inputs and for `seg_b = (-Inf, 0)` and `(10, -Inf)`, while returning `+Inf` for `seg_b = (+Inf, 0)` and `(10, +Inf)` (`EV:MEASURED evidence/vf_gadi_inf_cells-O0.txt:25-32`, `EV:MEASURED evidence/vf_gadi_inf_cells-O2.txt:25-32`, `EV:MEASURED evidence/vf_gadi_scale-O0.txt:29-30`, `EV:MEASURED evidence/vf_gadi_scale-O2.txt:29-30`). Similarly, `pt = (+Inf, 0)` returns `+Inf` while `pt = (0, +Inf)` returns `NaN` (`EV:MEASURED evidence/ga_b2_matrix-O0.txt:14`, `EV:MEASURED evidence/ga_b2_matrix-O2.txt:14`).
- **External comparison:** Boost.Geometry `projected_point` (`research.md:484-497`, `https://www.boost.org/doc/libs/master/boost/geometry/strategies/cartesian/distance_projected_point.hpp`) composes closest-point + distance without documented non-finite guards (`research.md:1061`). Rust `geo-types` `line_segment_distance` (`research.md:510-539`, `https://raw.githubusercontent.com/georust/geo/master/geo-types/src/private_utils.rs`) routes non-finite `d_squared` to `scaled_line_segment_distance` rather than returning a fabricated finite distance to the other endpoint. `research.md:1086-1091` notes no surveyed system documents a finite distance on Inf coordinates.
- **Difference:** `clear_defect` -- undocumented contract: `geometry.hpp:425-427` has no doc comment, and returning finite `11.18034 m` from a segment with an `Inf` endpoint silently fabricates a plausible finite distance and poisons downstream selection, snap, or clearance checks.
- **Five criteria:**
  1. *Mathematical correctness:* A segment with an infinite endpoint has no finite well-defined distance in R^2; returning `11.18034` for `-Inf` and `+Inf` for `+Inf` is mathematically broken.
  2. *Numerical stability and determinism:* Deterministic at `-O0` and `-O2`, but masks non-finite corruption as a finite scalar.
  3. *2D CAD scale (`1e-6 m` to `1e8 m`):* Infinite endpoints represent invalid/overflowed state and must never produce a finite distance inside CAD thresholds.
  4. *Kernel simplicity:* Fixing Item 4 (`closest_point_on_segment` returning `{NaN, NaN}` on any non-finite input) or guarding `distance_to_segment` with `finite_pt` makes all NaN/Inf inputs return `NaN` uniformly.
  5. *Kernel Design Tree consistency:* Directly contradicts `EV:SOURCE Tree-2.1` and `EV:SOURCE Tree-2.2` (`EV:SOURCE LES-INTERNAL-002`: return `quiet_NaN`, never arbitrary finite values).

---

## Item 8 - `Geometry::distance_to_segment` finite-envelope composition accuracy and symmetry

**Verdict:** CORRECT

- **Verification status:** `VERIFIED` (`internal.md:84`, `internal.md:86-87`, `internal.md:91`, `internal.md:93-95`, `internal.md:98`, `internal.md:100-110`, `internal.md:257`, `internal.md:277`; `verify.md:76`, `verify.md:88`).
- **Observed NSCAD behavior:** On finite inputs inside `[-MAX_COORDINATE, MAX_COORDINATE]`, `Geometry::distance_to_segment` equals `distance(pt, closest_point_on_segment(pt, seg_a, seg_b))`, matching exact references on interior `(2,3)->(0,0)-(4,0) = 3`, endpoint `(-3,4)->(0,0)-(4,0) = 5`, on-segment `= 0`, degenerate zero-length segment `= 5`, `1e-7 m` segment `= 1`, endpoint-swap symmetry, sign/reflection invariance, and `MAX_COORDINATE` spans, while propagating NaN (`EV:MEASURED evidence/vf_gadi_contracts-O0.txt:26-28`, `EV:MEASURED evidence/vf_gadi_contracts-O2.txt:26-28`, `EV:MEASURED evidence/vf_gadi_sib-O0.txt:25-28`, `EV:MEASURED evidence/vf_gadi_sib-O2.txt:25-28`, `EV:MEASURED evidence/vf_gadi_extra-O0.txt:14`, `EV:MEASURED evidence/vf_gadi_extra-O2.txt:14`, `EV:MEASURED evidence/vf_gadi_extra-O0.txt:17`, `EV:MEASURED evidence/vf_gadi_extra-O2.txt:17`, `EV:SOURCE nscad/src/geometry/Geometry.cpp:82-85`).
- **External comparison:** Directly matches Boost.Geometry `projected_point` strategy (`research.md:484-497`, `https://www.boost.org/doc/libs/master/boost/geometry/strategies/cartesian/distance_projected_point.hpp`), Shapely `distance` (`research.md:594-600`, `https://shapely.readthedocs.io/en/latest/reference/shapely.distance.html`), and PostGIS `ST_Distance` (`research.md:604-608`, `https://www.postgis.net/docs/ST_Distance.html`).
- **Difference:** `design_choice` -- composing `closest_point_on_segment` and `distance` matches Boost.Geometry `projected_point` and guarantees exact consistency between the returned foot and distance.
- **Five criteria:**
  1. *Mathematical correctness:* Exact Euclidean point-to-segment distance across the finite envelope.
  2. *Numerical stability and determinism:* `-O0` and `-O2` identical; agrees with `distance(pt, closest)`.
  3. *2D CAD scale (`1e-6 m` to `1e8 m`):* Accurate across the entire envelope.
  4. *Kernel simplicity:* Two-line composition reusing unit siblings.
  5. *Kernel Design Tree consistency:* Consistent with `EV:SOURCE Tree-2.2` on NaN and `EV:SOURCE Tree-3.1` (sibling agreement with `closest_point_on_segment` and `distance`).

---

## Item 9 - `Geometry::distance_to_segment` overflows at `DBL_MAX` and underflows at `DBL_MIN` (Probe-matrix F-5)

**Verdict:** DESIGN_DECISION

**Design source:** External reference in `research.md:484-497` (Boost.Geometry `projected_point` strategy composing unscaled closest-point and `pythagoras`, `https://www.boost.org/doc/libs/master/boost/geometry/strategies/cartesian/distance_projected_point.hpp`).

- **Verification status:** `VERIFIED` (`internal.md:88`, `internal.md:552`; `verify.md:105`).
- **Observed NSCAD behavior:** Inheriting `distance` squaring (Item 3), `distance_to_segment({DBL_MAX, 0}, {0,0}, {1,0})` returns `+Inf` (exact ref `DBL_MAX - 1`), and `distance_to_segment({DBL_MIN, DBL_MIN}, {0,0}, {1,0})` returns `0.0` (exact ref `DBL_MIN = 2.2250738585072014e-308`, `rel 1.0`, `ulp 4503599627370496`) (`EV:MEASURED evidence/vf_gadi_scale-O0.txt:27`, `EV:MEASURED evidence/vf_gadi_scale-O2.txt:27`, `EV:MEASURED evidence/ga_b2_scale-O0.txt:13`, `EV:MEASURED evidence/ga_b2_scale-O2.txt:13`, `EV:REFERENCE evidence/ga_b2_oracle_dmax.ref.txt:26`, `EV:SOURCE nscad/src/geometry/Geometry.cpp:82-85`). `nscad/include/nscad/geometry.hpp:425-427` has no doc comment stating the envelope or overflow/underflow precondition (`EV:SOURCE nscad/include/nscad/geometry.hpp:425-427`).
- **External comparison:** Boost.Geometry `projected_point` (`research.md:484-497`, `https://www.boost.org/doc/libs/master/boost/geometry/strategies/cartesian/distance_projected_point.hpp`) composes unscaled closest-point + `pythagoras`. Rust `geo-types` `line_segment_distance` (`research.md:510-557`, `https://raw.githubusercontent.com/georust/geo/master/geo-types/src/private_utils.rs`) checks `!(d_squared.is_finite() && d_squared >= T::min_positive_value())` and calls `scaled_line_segment_distance` plus `hypot` for endpoint lengths.
- **Difference:** `design_choice` -- undocumented contract: `geometry.hpp:425-427` omits the coordinate-envelope / overflow-underflow precondition. Decision couples with Items 3 and 6: (A) adopt scaled `hypot` / scaled projection (Rust `geo-types` style) so `distance_to_segment` inherits full `double` range, or (B) keep unscaled composition for speed inside `[-MAX_COORDINATE, MAX_COORDINATE]` and document the precondition in `geometry.hpp:425-427`.
- **Five criteria:**
  1. *Mathematical correctness:* Wrong (`+Inf` or `0`) only at `DBL_MAX`/`DBL_MIN` scale extremes; exact across the CAD envelope.
  2. *Numerical stability and determinism:* Deterministic at `-O0` and `-O2`; inherits Item 3 and Item 6 scaling choice.
  3. *2D CAD scale (`1e-6 m` to `1e8 m`):* Fully unaffected inside `[-1e8, 1e8]`.
  4. *Kernel simplicity:* Automatically inherits the decision of Items 3 and 6 with zero extra logic.
  5. *Kernel Design Tree consistency:* Tree: none - no non-pending branch requires scaling beyond `[-MAX_COORDINATE, MAX_COORDINATE]`; `EV:SOURCE Tree-2.3` requires documenting input preconditions if unscaled arithmetic is retained.

---

## Item 10 - `Geometry::intersect_lines` finite-envelope infinite-line intersection, gating, and aliasing

**Verdict:** CORRECT

- **Verification status:** `VERIFIED` (`internal.md:111-151`, `internal.md:259`, `internal.md:279`, `internal.md:295`; `verify.md:77`, `verify.md:89`, `verify.md:115`).
- **Observed NSCAD behavior:** On finite inputs inside `[-MAX_COORDINATE, MAX_COORDINATE]`, `Geometry::intersect_lines` rejects NaN and +/-Inf on all four endpoints via `finite_pt` (preserving `out_intersection`), rejects parallel, coincident, and zero-length lines via `std::abs(det) <= PARALLEL_REL_TOL * d1.length() * d2.length()`, and computes exact infinite-line hits on interior diagonals `(1,1)`, extensions `(2,0)`, near-parallel offset hits (`x = -9999999.9941613283`), and `[-1e8, 1e8]` envelope diagonals `(0,0)` (`EV:MEASURED evidence/vf_gadi_contracts-O0.txt:29-31`, `EV:MEASURED evidence/vf_gadi_contracts-O2.txt:29-31`, `EV:MEASURED evidence/vf_gadi_sib-O0.txt:29`, `EV:MEASURED evidence/vf_gadi_sib-O2.txt:29`, `EV:MEASURED evidence/vf_gadi_scale-O0.txt:34`, `EV:MEASURED evidence/vf_gadi_scale-O2.txt:34`, `EV:MEASURED evidence/vf_gadi_symmetry-O0.txt:23-24`, `EV:MEASURED evidence/vf_gadi_symmetry-O2.txt:23-24`, `EV:REFERENCE evidence/vf_ref_contracts.ref.txt:15-16`, `EV:REFERENCE evidence/vf_ref_contracts.ref.txt:21-22`, `EV:SOURCE nscad/include/nscad/geometry.hpp:417-418`, `EV:SOURCE nscad/include/nscad/geometry.hpp:429-432`, `EV:SOURCE nscad/src/geometry/Geometry.cpp:87-110`). Line swap, endpoint reversal, reflection, and `out_intersection` aliasing with any input point all match exact references (`EV:MEASURED evidence/ga_b2_matrix-O0.txt:57-62`, `EV:MEASURED evidence/ga_b2_matrix-O2.txt:57-62`).
- **External comparison:** Matches JTS `LineSegment.lineIntersection` (`research.md:765`, `https://locationtech.github.io/jts/javadoc/org/locationtech/jts/geom/LineSegment.html`) in separating infinite-line intersection from finite-segment intersection (`research.md:878`). Relative parallelism tolerance `PARALLEL_REL_TOL = 1e-7` is documented at `nscad/include/nscad/geometry.hpp:417-418` and `nscad/include/nscad/policy.hpp:33` (`research.md:1103-1108` notes no surveyed system documents a numeric epsilon for line intersection).
- **Difference:** `design_choice` -- dedicated infinite-line intersection with scale-relative parallelism test and `finite_pt` gate fits 2D CAD construction geometry (extensions, trims, snaps).
- **Five criteria:**
  1. *Mathematical correctness:* Exact Cramer-rule solution of two infinite lines; `0` ULP on oracle cases.
  2. *Numerical stability and determinism:* Scale-relative parallelism threshold avoids coordinate-magnitude breakdown at `1e8 m`; `-O0` and `-O2` identical.
  3. *2D CAD scale (`1e-6 m` to `1e8 m`):* Calibrated and verified across the full `[-1e8, 1e8]` envelope.
  4. *Kernel simplicity:* Compact, allocation-free, aliasing-safe implementation.
  5. *Kernel Design Tree consistency:* Consistent with `EV:SOURCE Tree-1.2` (scale-relative singularity threshold), `EV:SOURCE Tree-2.1` (`finite_pt` gate first), and `EV:SOURCE Tree-3.1` (shares `finite_pt` and `PARALLEL_REL_TOL` with `intersect_segments`).

---

## Item 11 - `Geometry::intersect_lines` overwrites `out_intersection` with non-finite values on overflow failure (Probe-matrix F-7)

**Verdict:** DEFECT

- **Verification status:** `VERIFIED` (`internal.md:150`, `internal.md:559`; `verify.md:106`).
- **Observed NSCAD behavior:** `Geometry::intersect_lines` assigns `out_intersection = p1 + d1 * t;` BEFORE testing `if (!finite_pt(out_intersection)) return false;` (`EV:SOURCE nscad/src/geometry/Geometry.cpp:99-109`). On `intersect_lines({1e308, 0}, {1.7e308, 1e308}, {0, 0}, {0, 0}, out)` with `out = {7, 7}`, `d1.length()` overflows to `+Inf`, `d2.length()` is `0.0`, `PARALLEL_REL_TOL * (+Inf) * 0.0` evaluates to `NaN`, bypassing the `<=` parallel check; `t = 0/0 = NaN` then overwrites `out` with `(nan, nan)` before returning `false` (`EV:MEASURED evidence/vf_gadi_nonfinite-O0.txt:34`, `EV:MEASURED evidence/vf_gadi_nonfinite-O2.txt:34`). On `intersect_lines({1e308, 0}, {1e308, 1}, {0, 0}, {1, 2}, out)` with `out = {7, 7}`, `out` is overwritten with `(nan, +inf)` (`ov_preserved=0`) before returning `false` (`EV:MEASURED evidence/ga_b2_matrix-O0.txt:61`, `EV:MEASURED evidence/ga_b2_matrix-O2.txt:61`). By contrast, every other failure path of `intersect_lines` (non-finite, parallel, normal-scale zero-length) and all tested failure paths of sibling `intersect_segments` preserve `out_intersection` (`EV:MEASURED evidence/vf_gadi_nonfinite-O0.txt:30-37`, `EV:MEASURED evidence/vf_gadi_nonfinite-O2.txt:30-37`). Note: `Geometry::intersect_segments` has the same write-before-check order at `nscad/src/geometry/Geometry.cpp:136-139` (not triggered on tested inputs because non-finite `t`/`u` failed line 133 first, but writing to a local temporary before the `finite_pt` check in both functions prevents any latent clobber).
- **External comparison:** Rust `geo` `line_intersection` returns `Option<LineIntersection>` (`research.md:680`, `https://raw.githubusercontent.com/georust/geo/master/geo/src/algorithm/line_intersection.rs`) so failure (`None`) cannot mutate caller state; JTS `lineIntersection` returns a `Coordinate` or `null` (`research.md:765`, `https://locationtech.github.io/jts/javadoc/org/locationtech/jts/geom/LineSegment.html`); Boost.Geometry `intersection` writes only found intersections to `geometry_out` (`research.md:798-807`, `https://www.boost.org/doc/libs/latest/libs/geometry/doc/html/geometry/reference/algorithms/intersection/intersection_3.html`).
- **Difference:** `clear_defect` -- undocumented contract: `nscad/include/nscad/geometry.hpp:429` says "Returns false (no result) for non-finite input or overflowing output" without specifying `out_intersection` preservation, yet mutating `out_intersection` to `(nan, +inf)` or `(nan, nan)` on a `false` return breaks output preservation on failure and violates sibling agreement; additionally, `std::abs(det) <= PARALLEL_REL_TOL * d1.length() * d2.length()` fails to reject when either side is `NaN` (`+Inf * 0.0`).
- **Five criteria:**
  1. *Mathematical correctness:* Returning `false` ("no result") while writing `(nan, nan)` or `(nan, +inf)` into `out_intersection` violates postcondition integrity; a zero-length second line must be rejected regardless of `d1.length()` overflow.
  2. *Numerical stability and determinism:* Deterministic at `-O0` and `-O2`, but IEEE `NaN` in `<=` lets degenerate inputs bypass the guard and poison `out_intersection`.
  3. *2D CAD scale (`1e-6 m` to `1e8 m`):* Occurs on overflowing outputs and extreme-scale inputs; computing into a local `Point2D hit` and checking `!(std::abs(det) > ...)` or `std::isfinite` has zero cost in the envelope.
  4. *Kernel simplicity:* Assigning `const Point2D hit = p1 + d1 * t; if (!finite_pt(hit)) return false; out_intersection = hit;` and guarding `!std::isfinite(rhs)` / `!(std::abs(det) > rhs)` is a 3-line fix.
  5. *Kernel Design Tree consistency:* Contradicts `EV:SOURCE Tree-2.1` (NaN in `<=` bypasses guard), `EV:SOURCE Tree-2.2` (explicit failure with no partial corruption), `EV:SOURCE Tree-3.1` (sibling agreement across failure paths), and `EV:SOURCE LES-POLICY-003` (false return leaves output untouched).

---

## Item 12 - `Geometry::intersect_lines` and `Geometry::intersect_segments` reject valid `DBL_MAX` crossings due to intermediate overflow (Probe-matrix F-6 and F-8)

**Verdict:** DESIGN_DECISION

**Design source:** Header contract `EV:SOURCE nscad/include/nscad/policy.hpp:11-17` (coordinate envelope `|x|, |y| <= MAX_COORDINATE = 1e8 m`).

- **Verification status:** `VERIFIED` (`internal.md:115`, `internal.md:122`, `internal.md:129`, `internal.md:136`, `internal.md:163`, `internal.md:170`, `internal.md:177`, `internal.md:184`, `internal.md:555-558`, `internal.md:560-563`; `verify.md:106-107`).
- **Observed NSCAD behavior:** On perpendicular lines/segments whose true crossing is `(0, 0)` (well inside finite range) but whose endpoints lie at `+/-DBL_MAX` -- such as `(-DBL_MAX, 0)-(DBL_MAX, 0)` vs `(0, -1)-(0, 1)` or `(-1, 0)-(DBL_MAX, 0)` vs `(0, -1)-(0, 1)` or `(0, 0)-(1, 0)` vs `(2, 0)-(2, DBL_MAX)` -- intermediate `d1 = p2 - p1`, `d1.length()`, `d2.length()`, or `det` overflows to `+Inf`, so both `intersect_lines` and `intersect_segments` return `false` (`out` untouched) (`EV:MEASURED evidence/vf_gadi_scale-O0.txt:32-36`, `EV:MEASURED evidence/vf_gadi_scale-O2.txt:32-36`, `EV:MEASURED evidence/ga_b2_scale-O0.txt:16-19`, `EV:MEASURED evidence/ga_b2_scale-O2.txt:16-19`, `EV:MEASURED evidence/ga_b3_scale-O0.txt:13-16`, `EV:MEASURED evidence/ga_b3_scale-O2.txt:13-16`, `EV:REFERENCE evidence/ga_b2_oracle_dmax.ref.txt:9-10`, `EV:REFERENCE evidence/ga_b2_oracle_dmax.ref.txt:15-16`, `EV:REFERENCE evidence/ga_b2_oracle_dmax.ref.txt:21-22`, `EV:REFERENCE evidence/ga_b3_ref.ref.txt:84-86`, `EV:REFERENCE evidence/ga_b3_ref.ref.txt:90-92`, `EV:REFERENCE evidence/ga_b3_ref.ref.txt:96-98`). Inside `[-MAX_COORDINATE, MAX_COORDINATE]`, envelope crossings succeed exactly at `(0, 0)` (`EV:MEASURED evidence/vf_gadi_scale-O0.txt:34-35`, `EV:MEASURED evidence/vf_gadi_scale-O2.txt:34-35`, `EV:REFERENCE evidence/ga_b3_ref.ref.txt:21-22`). `nscad/include/nscad/geometry.hpp:429` and `:433` state only "Returns false (no result) for non-finite input or overflowing output", without stating that intermediate overflow on coordinates outside `MAX_COORDINATE` also returns `false` (`EV:SOURCE nscad/include/nscad/geometry.hpp:429-436`, `EV:SOURCE nscad/src/geometry/Geometry.cpp:20-23`, `EV:SOURCE nscad/src/geometry/Geometry.cpp:94-101`, `EV:SOURCE nscad/src/geometry/Geometry.cpp:120-127`).
- **External comparison:** CGAL (`research.md:86-88`, `https://doc.cgal.org/latest/Kernel_23/index.html`) explicitly documents that built-in `double` can compute incorrect results due to overflow unless an arbitrary-precision type is selected. Rust `geo` (`research.md:688-738`, `https://raw.githubusercontent.com/georust/geo/master/geo/src/algorithm/line_intersection.rs`) uses `RobustKernel::orient2d` and homogeneous coordinates with a `nearest_endpoint` fallback on ill-conditioned/overflowing cases.
- **Difference:** `design_choice` -- undocumented contract: `geometry.hpp:429-436` documents only "overflowing output", not intermediate overflow on finite inputs outside `[-MAX_COORDINATE, MAX_COORDINATE]`. Owner must decide between (A) keeping unscaled `double` arithmetic for speed inside `[-MAX_COORDINATE, MAX_COORDINATE]` and documenting the intermediate-overflow / coordinate-envelope contract in `geometry.hpp:429-436`, or (B) normalizing/scaling difference vectors `d1`, `d2`, `d31` (or using `hypot`) so crossings with `DBL_MAX` endpoints succeed.
- **Five criteria:**
  1. *Mathematical correctness:* Returns false negative (`false`) when `|coord| > ~1.34e154` overflows `d1.length()` or `p2 - p1`, even when the true intersection is `(0, 0)`; exact across the CAD envelope.
  2. *Numerical stability and determinism:* Deterministic at `-O0` and `-O2`; safe fail-closed `false` (once Item 11 is fixed).
  3. *2D CAD scale (`1e-6 m` to `1e8 m`):* Max intermediate magnitude inside `[-1e8, 1e8]` is `8e16 << 1.8e308`, with >290 orders of magnitude headroom.
  4. *Kernel simplicity:* Documenting the envelope precondition keeps `intersect_lines` / `intersect_segments` minimal; scaling adds extra exponent handling.
  5. *Kernel Design Tree consistency:* Tree: none - no non-pending branch requires scaling intersection intermediates beyond `[-MAX_COORDINATE, MAX_COORDINATE]`; `EV:SOURCE Tree-1.2` is met across the CAD envelope, and `EV:SOURCE Tree-2.3` requires documenting the envelope/intermediate-overflow precondition if unscaled arithmetic is kept.

---

## Item 13 - `Geometry::intersect_segments` uses dimensionless `GEOMETRIC_EPS` on parameters `t` and `u` instead of length-scaled distance (Probe-matrix F-10, Siblings F-2, Helpers F-1)

**Verdict:** DEFECT

- **Verification status:** `VERIFIED` (`internal.md:197`, `internal.md:281`, `internal.md:289`, `internal.md:312-315`, `internal.md:489`, `internal.md:505`, `internal.md:565`, `internal.md:572`, `internal.md:575-579`, `internal.md:591`; `verify.md:55-56`, `verify.md:90`, `verify.md:98-99`, `verify.md:107`).
- **Observed NSCAD behavior:** `Geometry::intersect_segments` checks `t >= -policy::GEOMETRIC_EPS && t <= 1.0 + policy::GEOMETRIC_EPS && u >= -policy::GEOMETRIC_EPS && u <= 1.0 + policy::GEOMETRIC_EPS` (`EV:SOURCE nscad/src/geometry/Geometry.cpp:133-136`). Because `GEOMETRIC_EPS = 1e-6` is a distance in metres (`EV:SOURCE nscad/include/nscad/policy.hpp:26`), comparing it directly against dimensionless parameters `t` and `u` scales the physical tolerance linearly with segment length `L`:
  - **Long-segment false positive (inside CAD envelope):** On `(0,0)-(1e6,0)` with vertical cutter at `x = -0.5` (`0.5 m` past start, `t = -5e-7`), `intersect_segments` returns `true` and clamps output to `(0, 0)` while exact oracle is `cross_outside` at `x = -0.5` (`abs 0.5 m`, `500000x GEOMETRIC_EPS`, `OUTSIDE`) and `detail::param_on_segment(-5e-7, 1e6)` returns `false` (`EV:MEASURED evidence/vf_gadi_window-O0.txt:13-14`, `EV:MEASURED evidence/vf_gadi_window-O2.txt:13-14`, `EV:REFERENCE evidence/vf_ref_window.ref.txt:9`). The same `0.5 m` miss past the end (`x = 1000000.5`) returns `true` clamped to `(1000000, 0)` (`EV:MEASURED evidence/vf_gadi_window-O0.txt:19-20`, `EV:MEASURED evidence/vf_gadi_window-O2.txt:19-20`, `EV:REFERENCE evidence/vf_ref_window.ref.txt:21`). On a `10000 m` segment, a `5 mm` miss returns `true` while `param_on_segment` returns `false` (`EV:MEASURED evidence/vf_gadi_helpers-2-O0.txt:13`, `EV:MEASURED evidence/vf_gadi_helpers-2-O2.txt:13`). On a `2e8 m` envelope segment (`[-1e8, 1e8]`), a `0.5 m` miss returns `true` clamped to `(1e8, 0)` (the dimensionless window expands to `200 m` at full envelope span!) (`EV:MEASURED evidence/ga_b3_scale-O0.txt:19`, `EV:MEASURED evidence/ga_b3_scale-O2.txt:19`, `EV:REFERENCE evidence/ga_b3_ref.ref.txt:119`).
  - **Short-segment false negative (inside CAD envelope):** On a `0.1 m` segment `(0,0)-(0.1,0)`, a `0.5 um` miss (`< GEOMETRIC_EPS = 1 um`, `t = 1.000005`) returns `false` (`EV:MEASURED evidence/ga_b3_scale-O0.txt:19`, `EV:MEASURED evidence/ga_b3_scale-O2.txt:19`, `EV:REFERENCE evidence/ga_b3_ref.ref.txt:72`).
  - Meanwhile, the kernel already defines `detail::param_on_segment(s, len)` specifically to enforce the physical `GEOMETRIC_EPS` distance rule (`EV:SOURCE nscad/src/internal/tolerance.hpp:3-7`, `EV:SOURCE nscad/src/internal/tolerance.hpp:32-35`), and sibling `segments_overlap` already length-scales its interval tolerance by `len1` (`EV:SOURCE nscad/src/geometry/Geometry.cpp:175-176`).
- **External comparison:** Rust `geo` `line_intersection` (`research.md:684-712`, `https://raw.githubusercontent.com/georust/geo/master/geo/src/algorithm/line_intersection.rs`) uses bounding-box rejection and exact `RobustKernel::orient2d` predicates (never accepting a `0.5 m` or `200 m` miss). `research.md:1103-1108` confirms no surveyed CAD/geometry kernel documents a dimensionless parameter tolerance for segment intersection.
- **Difference:** `clear_defect` -- undocumented contract: `nscad/include/nscad/geometry.hpp:433-436` states no parameter tolerance; applying `GEOMETRIC_EPS` (metres) to dimensionless `t` and `u` causes a 500,000x physical tolerance blow-up (`0.5 m` at `1e6 m`, up to `200 m` at `2e8 m`) and a 10x shrinkage on `0.1 m` segments, right inside the normal 2D CAD envelope.
- **Five criteria:**
  1. *Mathematical correctness:* Dimensionally invalid (`m` compared to dimensionless ratio); creates gross false positives on long segments and false negatives on short segments.
  2. *Numerical stability and determinism:* Deterministic at `-O0` and `-O2`, but physically inconsistent across lengths; `d1.length()` and `d2.length()` are ALREADY computed on line 125, so replacing line 133-134 with `detail::param_on_segment(t, len1) && detail::param_on_segment(u, len2)` costs zero extra `sqrt` calls.
  3. *2D CAD scale (`1e-6 m` to `1e8 m`):* Severe failure inside the legal CAD envelope: `5 mm` error at `10 km`, `0.5 m` error at `1000 km`, up to `200 m` error at `MAX_COORDINATE = 1e8 m`.
  4. *Kernel simplicity:* Calling `detail::param_on_segment(t, len1) && detail::param_on_segment(u, len2)` eliminates an inline duplicate and reuses the single audited tolerance helper.
  5. *Kernel Design Tree consistency:* Directly contradicts `EV:SOURCE Tree-1.1` (`EV:SOURCE LES-POLICY-005`: tolerances carry a physical dimension), `EV:SOURCE Tree-1.3` (derive sibling predicates from one shared helper), and `EV:SOURCE Tree-3.1` (sibling `segments_overlap` scales by length).

---

## Item 14 - `Geometry::intersect_segments` zero-length rejection and degeneracy-threshold split with `segments_overlap` (Probe-matrix F-9, Not-defect `internal.md:297, 299`)

**Verdict:** DESIGN_DECISION

**Design source:** External reference in `research.md:1017-1018` (CGAL `Segment_2::is_degenerate` treating equal source and target as degenerate, `https://doc.cgal.org/latest/Kernel_23/classCGAL_1_1Segment__2.html`).

- **Verification status:** `VERIFIED` (`internal.md:196`, `internal.md:281`, `internal.md:297`, `internal.md:299`, `internal.md:564`; `verify.md:107`, `verify.md:116-117`).
- **Observed NSCAD behavior:**
  - Zero-length segment lying on another segment (`{1,1}-{1,1}` on `{0,0}-{2,2}`, `{2,0}-{2,0}` on `{0,0}-{4,0}`, or `{4,0}-{4,0}` at endpoint `{4,0}`): `intersect_segments` returns `false` (`out` untouched) via `std::abs(det) <= PARALLEL_REL_TOL * len1 * len2` (`0 <= 0`), while T-junctions and non-degenerate endpoint touches return `true` (`EV:MEASURED evidence/vf_gadi_f07-O0.txt:39-42`, `EV:MEASURED evidence/vf_gadi_f07-O2.txt:39-42`, `EV:MEASURED evidence/ga_b3_scale-O0.txt:17`, `EV:MEASURED evidence/ga_b3_scale-O2.txt:17`, `EV:REFERENCE evidence/ga_b3_ref.ref.txt:114`).
  - Collinear overlapping segments (`(0,0)-(10,0)` with `(2,0)-(8,0)`): `intersect_segments` returns `false` (parallel) because its single `Point2D&` output cannot represent an overlap interval, whereas `segments_overlap` returns `true` (`EV:MEASURED evidence/vf_gadi_sib-O0.txt:33`, `EV:MEASURED evidence/vf_gadi_sib-O2.txt:33`, `EV:MEASURED evidence/vf_gadi_contracts-O0.txt:34`, `EV:MEASURED evidence/vf_gadi_contracts-O2.txt:34`).
  - Short non-zero segment (`5e-7 m <= GEOMETRIC_EPS`): `intersect_segments` intersects `(0,0)-(5e-7,0)` with `(2.5e-7,-1)-(2.5e-7,1)` at `(2.5e-7, 0)`, whereas `segments_overlap` rejects segments with `len <= GEOMETRIC_EPS` via `policy::is_zero(len1) || policy::is_zero(len2)` (`EV:MEASURED evidence/vf_gadi_window-O0.txt:24-25`, `EV:MEASURED evidence/vf_gadi_window-O2.txt:24-25`, `EV:MEASURED evidence/vf_gadi_overlap_bool-O0.txt:19`, `EV:MEASURED evidence/vf_gadi_overlap_bool-O2.txt:19`, `EV:REFERENCE evidence/vf_ref_window.ref.txt:27`, `EV:SOURCE nscad/src/geometry/Geometry.cpp:125-127`, `EV:SOURCE nscad/src/geometry/Geometry.cpp:152-154`, `EV:SOURCE nscad/include/nscad/geometry.hpp:433-438`).
- **External comparison:** CGAL `Segment_2::is_degenerate()` defines a zero-length segment (`source == target`) as degenerate (`research.md:1017-1018`, `https://doc.cgal.org/latest/Kernel_23/classCGAL_1_1Segment__2.html`). Rust `geo` `line_intersection` (`research.md:638-670`, `research.md:689-712`, `research.md:949-983`, `https://raw.githubusercontent.com/georust/geo/master/geo/src/algorithm/line_intersection.rs`) returns `LineIntersection::SinglePoint { is_proper: false }` or `LineIntersection::Collinear` for zero-length segments on another segment and for collinear overlaps.
- **Difference:** `design_choice` -- undocumented contract: `nscad/include/nscad/geometry.hpp:433-438` does not state whether `intersect_segments` rejects degenerate/zero-length segments or collinear overlaps, nor why `segments_overlap` rejects `len <= GEOMETRIC_EPS` while `intersect_segments` accepts `5e-7 m` crossings. Owner must decide between (A) keeping degenerate/zero-length and collinear-overlap rejection in `intersect_segments` (matching CGAL degeneracy and sibling `intersect_lines`/`segments_overlap` separation) and documenting the exact degeneracy contracts for both functions in `geometry.hpp:433-438`, or (B) handling zero-length point-on-segment contact in `intersect_segments` (Rust `geo` style) and/or aligning the `<= GEOMETRIC_EPS` degeneracy threshold across `intersect_segments` and `segments_overlap`.
- **Five criteria:**
  1. *Mathematical correctness:* Set-theoretically a degenerate point on a segment shares one point, while collinear overlap shares infinitely many points; rejecting degenerate segments uniformly is coherent if stated as a precondition.
  2. *Numerical stability and determinism:* Deterministic at `-O0` and `-O2`; `segments_overlap` requires `len > GEOMETRIC_EPS` because perpendicular distance divides by `len1`, whereas a 90-degree crossing of a `5e-7 m` segment is well-conditioned.
  3. *2D CAD scale (`1e-6 m` to `1e8 m`):* Segments shorter than `GEOMETRIC_EPS = 1e-6 m` are below the 1 um same-point resolution (`policy.hpp:26`).
  4. *Kernel simplicity:* Keeping zero-length rejection and documenting both contracts is minimal; adding point-on-segment fallback branches complicates `intersect_segments`.
  5. *Kernel Design Tree consistency:* Consistent with `EV:SOURCE Tree-3.1` if the sibling degeneracy split (`len == 0` vs `len <= GEOMETRIC_EPS`) is either unified or explicitly documented as distinct contracts per `EV:SOURCE Tree-2.3`.

---

## Item 15 - `Geometry::intersect_segments` finite-envelope crossings, symmetry, aliasing, and separation from exact boolean primitives (Helpers F-5)

**Verdict:** CORRECT

- **Verification status:** `VERIFIED` (`internal.md:159-199`, `internal.md:261`, `internal.md:323`, `internal.md:351`, `internal.md:360`, `internal.md:587-589`; `verify.md:78`, `verify.md:103`).
- **Observed NSCAD behavior:** On finite crossings inside `[-MAX_COORDINATE, MAX_COORDINATE]` (excluding the parameter-window defect in Item 13 and extreme `DBL_MAX` in Item 12), `Geometry::intersect_segments` rejects NaN/Inf on all four endpoints (`out` untouched), matches the exact-rational oracle on interior crossings `(1,1)`, endpoint touch `(2,0)`, T-junction `(5,0)`, and envelope diagonals `(0,0)`, rejects outside hits and collinear disjoint pairs (`out` untouched), and preserves swap/reverse symmetry, reflection handedness, and `out_intersection` aliasing with `p1..p4` (`EV:MEASURED evidence/vf_gadi_contracts-O0.txt:32-34`, `EV:MEASURED evidence/vf_gadi_contracts-O2.txt:32-34`, `EV:MEASURED evidence/vf_gadi_nonfinite-O0.txt:31`, `EV:MEASURED evidence/vf_gadi_nonfinite-O2.txt:31`, `EV:MEASURED evidence/vf_gadi_nonfinite-O0.txt:33`, `EV:MEASURED evidence/vf_gadi_nonfinite-O2.txt:33`, `EV:MEASURED evidence/vf_gadi_nonfinite-O0.txt:38`, `EV:MEASURED evidence/vf_gadi_nonfinite-O2.txt:38`, `EV:MEASURED evidence/vf_gadi_symmetry-O0.txt:21-22`, `EV:MEASURED evidence/vf_gadi_symmetry-O2.txt:21-22`, `EV:MEASURED evidence/vf_gadi_symmetry-O0.txt:25-26`, `EV:MEASURED evidence/vf_gadi_symmetry-O2.txt:25-26`, `EV:REFERENCE evidence/vf_ref_contracts.ref.txt:27-28`, `EV:REFERENCE evidence/vf_ref_contracts.ref.txt:32`). It intentionally does not call `detail::exact::segments_meet` or `detail::exact::exact_proper_crossing` (`EV:SOURCE nscad/src/geometry/Geometry.cpp:112-143`, `EV:SOURCE nscad/src/internal/exact_orient.hpp:135-151`, `EV:SOURCE nscad/src/internal/exact_crossing.hpp:299-301`), which require `exact_range_ok` preconditions and zero-tolerance arrangement semantics.
- **External comparison:** Matches CGAL's architectural separation between fast `double` arithmetic and exact-predicate kernels (`research.md:86-88`, `research.md:1062`, `https://doc.cgal.org/latest/Kernel_23/index.html`) and JTS `LineSegment.intersection` (`research.md:878`, `https://locationtech.github.io/jts/javadoc/org/locationtech/jts/geom/LineSegment.html`). Differs from Rust `geo`, which routes all `line_intersection` calls through `RobustKernel::orient2d` (`research.md:688-712`, `https://raw.githubusercontent.com/georust/geo/master/geo/src/algorithm/line_intersection.rs`).
- **Difference:** `design_choice` -- keeping tolerance-aware public `Geometry::intersect_segments` separate from zero-tolerance `exact_orient`/`exact_crossing` arrangement primitives avoids imposing `exact_range_ok` preconditions on general CAD queries (once its window is fixed to `detail::param_on_segment` in Item 13).
- **Five criteria:**
  1. *Mathematical correctness:* Exact on finite interior crossings, endpoint touches, and T-junctions inside the CAD envelope.
  2. *Numerical stability and determinism:* `-O0` and `-O2` identical; aliasing-safe and output-preserving on tested failure paths.
  3. *2D CAD scale (`1e-6 m` to `1e8 m`):* Accurate across `[-1e8, 1e8]` once Item 13 is fixed.
  4. *Kernel simplicity:* Fast floating-point helper without BigInt allocation overhead.
  5. *Kernel Design Tree consistency:* Consistent with `EV:SOURCE Tree-2.1` (`finite_pt` gate) and `EV:SOURCE Tree-2.3` (`EV:SOURCE LES-INTERNAL-003`: exact helpers keep their `exact_range_ok` internal precondition).

---

## Item 16 - `Geometry::segments_overlap` returns `true` on `NaN` and `+/-Inf` `p4` and on `+/-Inf` `p3` (Probe-matrix F-11, Siblings F-1)

**Verdict:** DEFECT

- **Verification status:** `VERIFIED` (`internal.md:222`, `internal.md:228-229`, `internal.md:283`, `internal.md:287`, `internal.md:321-322`, `internal.md:568-570`, `internal.md:573-574`; `verify.md:61`, `verify.md:63`, `verify.md:91`, `verify.md:97`, `verify.md:108`).
- **Observed NSCAD behavior:** `Geometry::segments_overlap` omits `finite_pt` on all four inputs (`EV:SOURCE nscad/src/geometry/Geometry.cpp:146-177`, `EV:SOURCE nscad/include/nscad/geometry.hpp:437-438`). When `p1..p3` lie on an overlapping segment pair such as `(0,0)-(4,0)` with `p3 = (2,0)`, passing `p4 = (NaN, 0)`, `(0, NaN)`, `(+Inf, 0)`, or `(-Inf, 0)` causes `is_zero(len2)`, `|cross| > PARALLEL_REL_TOL * len1 * len2`, and `dist4 > GEOMETRIC_TOLERANCE` to evaluate false on `NaN`/`Inf`, and `std::min(t3, NaN)` / `std::max(t3, NaN)` both return `t3 = 0.5`, so `segments_overlap` returns **`true`** (`EV:MEASURED evidence/vf_gadi_nonfinite-O0.txt:13-16`, `EV:MEASURED evidence/vf_gadi_nonfinite-O2.txt:13-16`, `EV:MEASURED evidence/vf_gadi_overlap_bool-O0.txt:22`, `EV:MEASURED evidence/vf_gadi_overlap_bool-O2.txt:22`). Likewise, on `(0,0)-(4,0)` with `p4 = (3,0)`, passing `p3 = (+Inf, 0)` or `p3 = (-Inf, 0)` produces `NaN` cross products (bypassing `>`), `t4 = 0.75`, and `t3 = +/-Inf`, so `segments_overlap` returns **`true`** (`EV:MEASURED evidence/vf_gadi_f07-O0.txt:21-22`, `EV:MEASURED evidence/vf_gadi_f07-O2.txt:21-22`). Siblings `intersect_lines` and `intersect_segments` reject the same non-finite `p4` with `false` (`EV:MEASURED evidence/vf_gadi_nonfinite-O0.txt:30-33`, `EV:MEASURED evidence/vf_gadi_nonfinite-O2.txt:30-33`).
- **External comparison:** Rust `geo` requires finite non-NaN coordinates (`research.md:25-26`, `https://docs.rs/geo/latest/geo/geometry/struct.Coord.html`) and checks `orient2d` across both segments (`research.md:689-712`, `https://raw.githubusercontent.com/georust/geo/master/geo/src/algorithm/line_intersection.rs`). JTS exposes `Coordinate.isValid()` (`research.md:61-65`, `https://locationtech.github.io/jts/javadoc/org/locationtech/jts/geom/Coordinate.html`). No surveyed kernel treats a segment with a `NaN` or `Inf` endpoint as overlapping a finite segment.
- **Difference:** `clear_defect` -- undocumented contract: `nscad/include/nscad/geometry.hpp:437-438` has no doc comment, and returning `true` for a segment containing `NaN` or `+/-Inf` violates fail-closed boolean semantics and breaks sibling agreement with `intersect_lines` and `intersect_segments`.
- **Five criteria:**
  1. *Mathematical correctness:* A segment with a `NaN` or `+/-Inf` endpoint is not a valid finite segment and can never overlap another segment.
  2. *Numerical stability and determinism:* Deterministic at `-O0` and `-O2`, but relies on undefined/accidental `std::min`/`std::max` NaN swallowing and IEEE `NaN > tol == false`.
  3. *2D CAD scale (`1e-6 m` to `1e8 m`):* Non-finite inputs must be rejected at entry before any geometry check.
  4. *Kernel simplicity:* Adding `if (!finite_pt(p1) || !finite_pt(p2) || !finite_pt(p3) || !finite_pt(p4)) return false;` at entry matches `intersect_lines` and `intersect_segments` in one line.
  5. *Kernel Design Tree consistency:* Directly contradicts `EV:SOURCE Tree-2.1` (NaN/Inf rejection first), `EV:SOURCE Tree-2.2` (fail-closed booleans), and `EV:SOURCE Tree-3.1` (sibling agreement with `intersect_lines` and `intersect_segments`).

---

## Item 17 - `Geometry::segments_overlap` is asymmetric under segment swap `(p1, p2) <-> (p3, p4)` on unequal-length near-collinear segments (Probe-matrix F-12)

**Verdict:** DEFECT

- **Verification status:** `VERIFIED` (`internal.md:235`, `internal.md:571`; `verify.md:54`, `verify.md:108`).
- **Observed NSCAD behavior:** `Geometry::segments_overlap` tests perpendicular distance ONLY from `p3` and `p4` to the supporting line of `(p1, p2)` (`dist3`, `dist4 <= GEOMETRIC_TOLERANCE`) and never tests `p1` and `p2` against the supporting line of `(p3, p4)` (`EV:SOURCE nscad/src/geometry/Geometry.cpp:161-177`). On valid, in-envelope segments `A = (0,0)-(100,0)` and `B = (0,0)-(1, 5e-8)` (angle `5e-8 rad <= PARALLEL_REL_TOL = 1e-7`):
  - `segments_overlap(A, B)` returns **`true`** (`dist3 = 0`, `dist4 = 5e-8 <= 1e-6`), while exact oracle is `collinear=false, overlap=false` (`MISMATCH`).
  - `segments_overlap(B, A)` returns **`false`** (`dist4 = 4.999999999999994e-6 > 1e-6`, `MATCH`) (`EV:MEASURED evidence/vf_gadi_symmetry-O0.txt:13-14`, `EV:MEASURED evidence/vf_gadi_symmetry-O2.txt:13-14`, `EV:MEASURED evidence/vf_gadi_overlap_bool-O0.txt:20-21`, `EV:MEASURED evidence/vf_gadi_overlap_bool-O2.txt:20-21`, `EV:REFERENCE evidence/vf_ref_overlap.ref.txt:64-65`, `EV:REFERENCE evidence/vf_ref_overlap.ref.txt:72-73`).
  - At `1e6 m` (`A = (0,0)-(1e6,0)`, `B = (0,0)-(1, 5e-8)`), `segments_overlap(A, B)` returns **`true`** even though `(1e6, 0)` lies `0.05 m` (`50,000x GEOMETRIC_EPS`) off `B`'s supporting line, while `segments_overlap(B, A)` returns **`false`** (`EV:MEASURED evidence/vf_gadi_symmetry-O0.txt:15-16`, `EV:MEASURED evidence/vf_gadi_symmetry-O2.txt:15-16`).
  - Note: existing test `Boolean_NearCollinear_PerpDistanceMatchesSegmentsOverlap` (`EV:SOURCE nscad/tests/boolean/near_collinear_contract.cpp:534-564`) explicitly calls `segments_overlap` in both orders to work around this one-way test and asserts one-way agreement on a 10 m pair (`LES-POLICY-011` applies when fixing).
- **External comparison:** Rust `geo` `line_intersection` / `collinear_intersection` (`research.md:689-712`, `research.md:949-983`, `https://raw.githubusercontent.com/georust/geo/master/geo/src/algorithm/line_intersection.rs`) checks all four `orient2d` predicates and both bounding boxes symmetrically. Boost.Geometry set-theoretic `intersection` (`research.md:998-1007`, `https://www.boost.org/doc/libs/latest/libs/geometry/doc/html/geometry/reference/algorithms/intersection/intersection_3.html`) is symmetric in its two inputs.
- **Difference:** `clear_defect` -- undocumented contract: `nscad/include/nscad/geometry.hpp:437-438` has no doc comment, and segment overlap is a symmetric binary relation (`segments_overlap(A, B) == segments_overlap(B, A)`); evaluating collinearity only against the first segment's line produces opposite answers depending on argument order inside the legal CAD envelope.
- **Five criteria:**
  1. *Mathematical correctness:* Violates symmetry of overlap (`overlap(A, B) != overlap(B, A)`), and accepts pairs whose endpoints diverge by centimetres (`0.05 m` at `1e6 m`, up to `5 m` at `1e8 m`).
  2. *Numerical stability and determinism:* Deterministic at `-O0` and `-O2`, but result depends arbitrarily on which segment is passed first.
  3. *2D CAD scale (`1e-6 m` to `1e8 m`):* Fails right inside the normal CAD scale (100 m + 1 m, and `1e6 m` + 1 m).
  4. *Kernel simplicity:* Adding symmetric checks `dist1`, `dist2 <= GEOMETRIC_TOLERANCE` against `(p3, p4)` (and symmetric interval check) takes 4 lines and reuses `len2` already computed at line 151.
  5. *Kernel Design Tree consistency:* Contradicts `EV:SOURCE Tree-1.3` (`EV:SOURCE LES-POLICY-004`: one consistent predicate convention) and the symmetry invariant of segment overlap.

---

## Item 18 - `Geometry::segments_overlap` overflows intermediates at `DBL_MAX` spans and relies on `NaN` in `t4` (Probe-matrix F-13)

**Verdict:** DESIGN_DECISION

**Design source:** Header contract `EV:SOURCE nscad/include/nscad/policy.hpp:11-17` (coordinate envelope `|x|, |y| <= MAX_COORDINATE = 1e8 m`).

- **Verification status:** `VERIFIED` (`internal.md:211`, `internal.md:218`, `internal.md:566-567`; `verify.md:108`).
- **Observed NSCAD behavior:** On coordinates far outside `MAX_COORDINATE`:
  - `(-DBL_MAX, 0)-(DBL_MAX, 0)` with `(-1, 0)-(1, 0)` (`opp_dmax`) overflows `d1 = p2 - p1` to `(+Inf, 0)` and returns `false` (`EV:MEASURED evidence/ga_b4_scale-O0.txt:13`, `EV:MEASURED evidence/ga_b4_scale-O2.txt:13`).
  - `(-1, 0)-(DBL_MAX, 0)` with `(0.5*DBL_MAX, 0)-(0.5*DBL_MAX + 1, 0)` (`dmax_far`) overflows `len1*len1` and `dot` to `+Inf`, giving `t3 = t4 = NaN` and returning `false` (`EV:MEASURED evidence/ga_b4_scale-O0.txt:14`, `EV:MEASURED evidence/ga_b4_scale-O2.txt:14`).
  - Conversely, `(-1, 0)-(DBL_MAX, 0)` with `(0, 0)-(0.5, 0)` (`dmax_end`) returns `true` (`EV:MEASURED evidence/vf_gadi_f07-O0.txt:31`, `EV:MEASURED evidence/vf_gadi_f07-O2.txt:31`, `EV:MEASURED evidence/ga_b4_scale-O0.txt:14`, `EV:MEASURED evidence/ga_b4_scale-O2.txt:14`, `EV:REFERENCE evidence/ga_b4_ref.ref.txt:163`), despite `len1 = +Inf` causing `t4 = (+Inf)/(+Inf) = NaN` which `std::min`/`std::max` swallow!
  - Inside `[-MAX_COORDINATE, MAX_COORDINATE]`, all envelope overlap tests match the exact oracle (`EV:MEASURED evidence/vf_gadi_f07-O0.txt:25`, `EV:MEASURED evidence/vf_gadi_f07-O2.txt:25`, `EV:MEASURED evidence/ga_b4_scale-O0.txt:13-16`, `EV:MEASURED evidence/ga_b4_scale-O2.txt:13-16`, `EV:REFERENCE evidence/ga_b4_ref.ref.txt:139`, `EV:REFERENCE evidence/ga_b4_ref.ref.txt:147`, `EV:SOURCE nscad/src/geometry/Geometry.cpp:148-176`).
- **External comparison:** CGAL (`research.md:86-88`, `https://doc.cgal.org/latest/Kernel_23/index.html`) notes that built-in `double` arithmetic can overflow on extreme ranges unless arbitrary-precision types or scaled arithmetic are used. Rust `geo` uses `RobustKernel::orient2d` and bounding-box tests (`research.md:689-712`, `research.md:961-982`, `https://raw.githubusercontent.com/georust/geo/master/geo/src/algorithm/line_intersection.rs`).
- **Difference:** `design_choice` -- undocumented contract: `nscad/include/nscad/geometry.hpp:437-438` has no doc comment stating the `[-MAX_COORDINATE, MAX_COORDINATE]` coordinate envelope or overflow behavior. Owner must decide between (A) keeping unscaled `double` arithmetic inside `[-MAX_COORDINATE, MAX_COORDINATE]`, adding explicit `!std::isfinite(...)` checks on intermediate `len1`/`len2`/`t3`/`t4` so overflow fails closed cleanly (never via `std::min/max` NaN swallowing), and documenting the envelope precondition in `geometry.hpp:437-438`, or (B) scaling differences to support full-`double` coordinates up to `DBL_MAX`.
- **Five criteria:**
  1. *Mathematical correctness:* Returns `false` on `DBL_MAX` overlapping spans (`opp_dmax`, `dmax_far`) and accidentally returns `true` via NaN swallowing on `dmax_end`; exact inside the CAD envelope.
  2. *Numerical stability and determinism:* Deterministic at `-O0` and `-O2`; intermediate finiteness checks remove the accidental NaN path.
  3. *2D CAD scale (`1e-6 m` to `1e8 m`):* Inside `[-1e8, 1e8]`, `len1 * len1 <= 8e16 << 1.8e308`.
  4. *Kernel simplicity:* Keeping unscaled arithmetic with intermediate finiteness guards and a documented envelope precondition is minimal.
  5. *Kernel Design Tree consistency:* Tree: none - no non-pending branch requires scaling overlap intermediates beyond `[-MAX_COORDINATE, MAX_COORDINATE]`; `EV:SOURCE Tree-2.1` and `EV:SOURCE Tree-2.2` require rejecting non-finite intermediates cleanly rather than swallowing NaN, and `EV:SOURCE Tree-2.3` requires documenting the envelope precondition.

---

## Item 19 - `Geometry::segments_overlap` finite-envelope collinear overlap and length-scaled interval slack (Helpers F-2)

**Verdict:** CORRECT

- **Verification status:** `VERIFIED` (`internal.md:207-240`, `internal.md:263`, `internal.md:283`, `internal.md:316-317`, `internal.md:489`, `internal.md:580-581`, `internal.md:591`; `verify.md:79`, `verify.md:100`).
- **Observed NSCAD behavior:** On finite collinear/parallel pairs inside `[-MAX_COORDINATE, MAX_COORDINATE]` (excluding the non-finite defect in Item 16 and the unequal-length asymmetry defect in Item 17), `Geometry::segments_overlap` matches the exact oracle on overlap, disjoint, endpoint touch, containment, reversal, reflection, and `[-1e8, 1e8]` spans (`EV:MEASURED evidence/vf_gadi_contracts-O0.txt:35-37`, `EV:MEASURED evidence/vf_gadi_contracts-O2.txt:35-37`, `EV:MEASURED evidence/vf_gadi_sib-O0.txt:30-37`, `EV:MEASURED evidence/vf_gadi_sib-O2.txt:30-37`, `EV:REFERENCE evidence/vf_ref_overlap.ref.txt:9`, `EV:REFERENCE evidence/vf_ref_overlap.ref.txt:17`, `EV:REFERENCE evidence/vf_ref_overlap.ref.txt:25`). Crucially, its 1D interval overlap slack `tol = GEOMETRIC_TOLERANCE / len1` (`EV:SOURCE nscad/src/geometry/Geometry.cpp:175-176`) IS physically length-scaled: on a `10000 m` segment, a `5 mm` gap and a `2 um` gap return `false`, while a `0.5 um` gap (`<= GEOMETRIC_EPS = 1 um`) returns `true` (`EV:MEASURED evidence/vf_gadi_window-O0.txt:21-23`, `EV:MEASURED evidence/vf_gadi_window-O2.txt:21-23`, `EV:MEASURED evidence/vf_gadi_overlap_bool-O0.txt:16-18`, `EV:MEASURED evidence/vf_gadi_overlap_bool-O2.txt:16-18`, `EV:REFERENCE evidence/vf_ref_overlap.ref.txt:37`, `EV:REFERENCE evidence/vf_ref_overlap.ref.txt:46`, `EV:REFERENCE evidence/vf_ref_overlap.ref.txt:55`). Regarding Helpers F-2 (`internal.md:316-317`): `detail::param_on_segment` (`EV:SOURCE nscad/src/internal/tolerance.hpp:32-35`) tests a single parameter `s` inside `[0, 1]`, which alone would fail containment (`tlo < 0` and `thi > 1`); `segments_overlap` tests interval overlap `tlo <= 1 + tol && thi >= -tol`, which is algebraically equivalent to `!detail::param_after_end(tlo, len1) && !detail::param_before_start(thi, len1)` (`EV:SOURCE nscad/src/internal/tolerance.hpp:22-30`) without a division.
- **External comparison:** Rust `geo` exposes `LineIntersection::Collinear` (`research.md:949-994`, `https://raw.githubusercontent.com/georust/geo/master/geo/src/algorithm/line_intersection.rs`); Boost.Geometry produces overlap via set-theoretic `intersection` with a `Linestring` output (`research.md:998-1007`, `https://www.boost.org/doc/libs/latest/libs/geometry/doc/html/geometry/reference/algorithms/intersection/intersection_3.html`); `research.md:1093-1101` notes fewer than two surveyed systems offer a dedicated collinear overlap predicate.
- **Difference:** `cleaner_in_nscad` -- dedicated boolean collinear-overlap predicate with physically dimensioned (`m`) interval slack works consistently from `2 um` to `1e8 m` segments without allocating a result geometry (and can optionally reuse `!param_after_end` / `!param_before_start` from `tolerance.hpp` during Phase 4 cleanup).
- **Five criteria:**
  1. *Mathematical correctness:* Dimensionally valid interval-overlap slack (`GEOMETRIC_TOLERANCE` in metres).
  2. *Numerical stability and determinism:* `-O0` and `-O2` identical across `[-1e8, 1e8]`.
  3. *2D CAD scale (`1e-6 m` to `1e8 m`):* Verified on `10000 m` and `2e8 m` spans with `0.5 um` / `2 um` / `5 mm` gaps.
  4. *Kernel simplicity:* Compact O(1) predicate returning `bool`.
  5. *Kernel Design Tree consistency:* Consistent with `EV:SOURCE Tree-1.1` (`EV:SOURCE LES-POLICY-005`: length-dimensioned tolerance).

---

## Item 20 - Missing direct unit tests for verified `ga-distance-intersect` defect paths

**Verdict:** DEFECT

- **Verification status:** `VERIFIED` (`internal.md:515-541`; `verify.md:119-127`, plus independent runtime measurements of the untested defect paths in `verify.md:90-91`, `verify.md:97-99`, `verify.md:104-108`).
- **Observed NSCAD behavior:** Direct unit tests exist in `nscad/tests/geometry/geometry_primitives.cpp:76-194` and `nscad/tests/input_gate/geometry_non_finite.cpp:14-48` (`EV:SOURCE nscad/tests/geometry/geometry_primitives.cpp:76-194`, `EV:SOURCE nscad/tests/input_gate/geometry_non_finite.cpp:14-48`), while `tables/passes/existing-tests.json` was empty. None of these tests assert:
  1. `closest_point_on_segment` and `distance_to_segment` rejecting `+/-Inf` inputs instead of clamping to finite endpoints (`EV:MEASURED evidence/vf_gadi_inf_cells-O0.txt:13-32`, `EV:MEASURED evidence/vf_gadi_inf_cells-O2.txt:13-32`).
  2. `intersect_lines` preserving `out_intersection` on overflow failure (`EV:MEASURED evidence/vf_gadi_nonfinite-O0.txt:34`, `EV:MEASURED evidence/vf_gadi_nonfinite-O2.txt:34`).
  3. `intersect_segments` rejecting `0.5 m` misses past `1e6 m` / `1e8 m` segments and accepting `0.5 um` misses past `0.1 m` segments (`EV:MEASURED evidence/vf_gadi_window-O0.txt:13-20`, `EV:MEASURED evidence/vf_gadi_window-O2.txt:13-20`, `EV:MEASURED evidence/ga_b3_scale-O0.txt:19`, `EV:MEASURED evidence/ga_b3_scale-O2.txt:19`).
  4. `segments_overlap` rejecting non-finite `p1..p4`, specifically `NaN`/`Inf` on `p4` and `+/-Inf` on `p3` (`EV:MEASURED evidence/vf_gadi_nonfinite-O0.txt:13-16`, `EV:MEASURED evidence/vf_gadi_nonfinite-O2.txt:13-16`, `EV:MEASURED evidence/vf_gadi_f07-O0.txt:21-22`, `EV:MEASURED evidence/vf_gadi_f07-O2.txt:21-22`).
  5. `segments_overlap` argument-swap symmetry on unequal-length near-collinear segments (`EV:MEASURED evidence/vf_gadi_symmetry-O0.txt:13-16`, `EV:MEASURED evidence/vf_gadi_symmetry-O2.txt:13-16`).
- **External comparison:** `research.md:1058-1066` catalogs edge-case contracts (NaN/Inf, zero-length, parallel/collinear, scale overflow) across Rust `geo`, Boost.Geometry, CGAL, JTS, Shapely, PostGIS, and Turf.js (`https://raw.githubusercontent.com/georust/geo/master/geo/src/algorithm/line_intersection.rs`, `https://www.boost.org/doc/libs/master/boost/geometry/strategies/cartesian/closest_points_pt_seg.hpp`). Every verified defect in Items 4, 7, 11, 13, 16, and 17 slipped through because direct tests exercised only basic finite cases and `intersect_lines`/`intersect_segments` NaN gates.
- **Difference:** `clear_defect` -- direct regression tests are absent for all six verified runtime defects in `ga-distance-intersect` (Items 4, 7, 11, 13, 16, and 17, grouped into the five coverage areas above).
- **Five criteria:**
  1. *Mathematical correctness:* Untested boundary, symmetry, and non-finite invariants allowed six runtime defects (Items 4, 7, 11, 13, 16, and 17) to ship undetected.
  2. *Numerical stability and determinism:* Direct tests pin `-O0` and `-O2` behavior at both scale ends (`0.1 m` and `1e8 m`) and non-finite gates.
  3. *2D CAD scale (`1e-6 m` to `1e8 m`):* Must test both `0.1 m` short segments and `1e6 m` / `1e8 m` long segments inside the envelope.
  4. *Kernel simplicity:* Adding targeted `TEST_CASE` entries to `geometry_primitives.cpp` and `geometry_non_finite.cpp` follows the existing test layout.
  5. *Kernel Design Tree consistency:* Required by `EV:SOURCE Tree-3.2` (`EV:SOURCE LES-POLICY-003` guard isolation and `EV:SOURCE LES-POLICY-011` rewriting any test such as `near_collinear_contract.cpp:560` that pins one-way `segments_overlap` behavior).

---

## Item 21 - Out-of-unit `copy-sweep` candidates and `caller-impact` observations (not independently re-verified)

**Verdict:** INSUFFICIENT_EVIDENCE

- **Verification status:** NOT independently re-verified in `verify.md`. `internal.md:592-641` reported internal probes (`ga_di_copy`, `ga_di_copy2`, `ga_di_copy3`, `ga_caller_impact`) covering out-of-unit copies (`EditTrim.cpp:add_line_hit`, `Simplify.cpp:chord_distance`, `SnapEngine.cpp:closest_on_segment/project_on_segment/point_on_segment/snap`, `PolygonOffset.cpp:edges_parallel`, `PolygonBoolean.cpp:snapped_position`, `internal::coincident`, `Dimension.cpp:calculate/measure_points/measure_stacked_tiers`) and 7 out-of-unit `Geometry.cpp` callers of `finite_pt` (`clip_line_to_box`, `bulge_kind`, `arc_segment_bounds`, `intersect_line_circle`, `intersect_circle_circle`, `offset_polygon_variable`, `bulge_arc`), while `verify.md` did not independently re-measure those out-of-unit functions.
- **External comparison:** Not applicable until each owning unit is independently audited and verified; external precedents in `research.md:117-1051` apply per operation when those units run (`https://raw.githubusercontent.com/georust/geo/master/geo-types/src/private_utils.rs`, `https://www.boost.org/doc/libs/master/boost/geometry/strategies/cartesian/distance_pythagoras.hpp`).
- **Difference:** Carried forward explicitly as `INSUFFICIENT_EVIDENCE` per verification rules; no Action Items are derived from this item. Under `Tree-3.2`, those out-of-unit functions belong to their respective pending audit units (`region-simplify`, `snap-engine`, `dimension`, `edit-trim`, `polygon-offset`, `polygon-boolean`, `ga-angle-clip-offset`, `ga-bulge-arc`, `ga-tessellate-curves`).
- **Five criteria:**
  1. *Mathematical correctness:* Unverified by Phase 2 independent probes; not treated as established fact here.
  2. *Numerical stability and determinism:* Unverified by Phase 2 independent probes.
  3. *2D CAD scale (`1e-6 m` to `1e8 m`):* Deferred to each owning unit's audit.
  4. *Kernel simplicity:* Out of `ga-distance-intersect` scope.
  5. *Kernel Design Tree consistency:* Follows `EV:SOURCE Tree-3.2` (defer out-of-unit copies in future unaudited units rather than claiming unverified cross-unit findings).

---

## NA_JUSTIFIED cells

# NA_JUSTIFIED cells: ga-distance-intersect

| cell_id | pass | file |
|---|---|---|

Verifier decision (`verify.md:48`): `na-justified.md` lists no cell ids (header only). 0 `NA_JUSTIFIED` cells to accept or reject; 0 rejected coverage gaps.

---

## Action Items

| ID | Kind | Target | Summary | Source |
|---|---|---|---|---|
| ACT-GEOMETRY-019 | DESIGN_DECISION | `nscad/src/geometry/Geometry.cpp:58-60` | Decide whether `Geometry::distance` should switch to scaled `hypot` (avoiding `DBL_MAX` overflow to `+Inf` and `DBL_MIN`/`denorm_min` underflow to `0`) or keep unscaled `std::sqrt(dx^2 + dy^2)` inside `[-MAX_COORDINATE, MAX_COORDINATE]` and document the range precondition in `geometry.hpp:421` (undocumented contract). | Item 3, verify.md:104 |
| ACT-GEOMETRY-020 | DEFECT | `nscad/src/geometry/Geometry.cpp:62-80` | Guard `Geometry::closest_point_on_segment` with `finite_pt` on `pt`, `seg_a`, and `seg_b` and return `{quiet_NaN, quiet_NaN}` on any non-finite input instead of silently clamping `+/-Inf` inputs to finite endpoints `{0,0}` or `{10,0}`, and document the contract in `geometry.hpp:422-424` (undocumented contract). | Item 4, verify.md:104 |
| ACT-GEOMETRY-021 | DESIGN_DECISION | `nscad/src/geometry/Geometry.cpp:62-80` | Decide whether `Geometry::closest_point_on_segment` should add a scaled projection fallback when `c2 = v.dot(v)` underflows/overflows (avoiding `DBL_MIN` segment collapse to `seg_a`) or keep unscaled dot products inside `[-MAX_COORDINATE, MAX_COORDINATE]` and document the range precondition in `geometry.hpp:422-424` (undocumented contract). | Item 6, verify.md:104 |
| ACT-GEOMETRY-022 | DEFECT | `nscad/src/geometry/Geometry.cpp:82-85` | Ensure `Geometry::distance_to_segment` returns `quiet_NaN` for any non-finite `pt`, `seg_a`, or `seg_b` instead of silently returning finite distances (e.g. `11.18034`) for `+/-Inf` endpoints, and document the contract in `geometry.hpp:425-427` (undocumented contract). | Item 7, verify.md:105 |
| ACT-GEOMETRY-023 | DESIGN_DECISION | `nscad/src/geometry/Geometry.cpp:82-85` | Decide whether `Geometry::distance_to_segment` should inherit scaled `hypot`/projection for full-`double` range (`DBL_MAX`/`DBL_MIN`) or keep unscaled composition inside `[-MAX_COORDINATE, MAX_COORDINATE]` and document the range precondition in `geometry.hpp:425-427` (undocumented contract). | Item 9, verify.md:105 |
| ACT-GEOMETRY-024 | DEFECT | `nscad/src/geometry/Geometry.cpp:99-109` | Preserve `out_intersection` on every failure path of `Geometry::intersect_lines` (compute into a local `Point2D` before `finite_pt` check, and reject non-finite `det`/`rhs` so `PARALLEL_REL_TOL * (+Inf) * 0.0` `NaN` cannot bypass the parallel/zero-length guard); document output preservation in `geometry.hpp:429` and apply the same local-temp pattern defensively in `intersect_segments` (undocumented contract). | Item 11, verify.md:106 |
| ACT-GEOMETRY-025 | DESIGN_DECISION | `nscad/src/geometry/Geometry.cpp:94-104`, `nscad/src/geometry/Geometry.cpp:120-131` | Decide whether `Geometry::intersect_lines` and `Geometry::intersect_segments` should scale difference vectors for valid `DBL_MAX` crossings or keep unscaled arithmetic inside `[-MAX_COORDINATE, MAX_COORDINATE]` and document the intermediate-overflow / envelope precondition in `geometry.hpp:429-436` (undocumented contract). | Item 12, verify.md:106-107 |
| ACT-GEOMETRY-026 | DEFECT | `nscad/src/geometry/Geometry.cpp:133-136` | Replace the dimensionless `t, u` `[-GEOMETRIC_EPS, 1 + GEOMETRIC_EPS]` check in `Geometry::intersect_segments` with length-scaled `detail::param_on_segment(t, len1) && detail::param_on_segment(u, len2)` so `0.5 m` misses on `1e6 m` / `1e8 m` segments are rejected and `0.5 um` misses on `0.1 m` segments are accepted, and document the physical `GEOMETRIC_EPS` tolerance in `geometry.hpp:433-436` (undocumented contract). | Item 13, verify.md:90 |
| ACT-GEOMETRY-027 | DESIGN_DECISION | `nscad/src/geometry/Geometry.cpp:125-127`, `nscad/src/geometry/Geometry.cpp:152-154` | Decide whether `Geometry::intersect_segments` should keep rejecting zero-length segments (and collinear overlaps) while accepting sub-`GEOMETRIC_EPS` non-zero crossings (vs `segments_overlap` rejecting `len <= GEOMETRIC_EPS`), or align degeneracy handling across siblings, and document both contracts in `geometry.hpp:433-438` (undocumented contract). | Item 14, verify.md:107 |
| ACT-GEOMETRY-028 | DEFECT | `nscad/src/geometry/Geometry.cpp:146-177` | Add `finite_pt` gate on `p1`, `p2`, `p3`, and `p4` at entry to `Geometry::segments_overlap` so `NaN`/`+/-Inf` inputs always return `false` instead of returning `true` on non-finite `p4` or `+/-Inf` `p3`, and document the contract in `geometry.hpp:437-438` (undocumented contract). | Item 16, verify.md:97 |
| ACT-GEOMETRY-029 | DEFECT | `nscad/src/geometry/Geometry.cpp:161-177` | Make `Geometry::segments_overlap` symmetric under `(p1, p2) <-> (p3, p4)` by checking perpendicular distance of both segments' endpoints against both supporting lines (and consistent 1D interval overlap), updating `near_collinear_contract.cpp:560` if needed per `LES-POLICY-011`, and document the contract in `geometry.hpp:437-438` (undocumented contract). | Item 17, verify.md:108 |
| ACT-GEOMETRY-030 | DESIGN_DECISION | `nscad/src/geometry/Geometry.cpp:148-176` | Decide whether `Geometry::segments_overlap` should scale difference vectors for `DBL_MAX` spans or keep unscaled arithmetic inside `[-MAX_COORDINATE, MAX_COORDINATE]` with explicit `std::isfinite` rejection of overflowing intermediates (`len1`, `len2`, `t3`, `t4`) to eliminate `std::min`/`std::max` NaN swallowing, and document the envelope precondition in `geometry.hpp:437-438` (undocumented contract). | Item 18, verify.md:108 |
| ACT-GEOMETRY-031 | TEST_GAP | `nscad/src/geometry/Geometry.cpp:62-177`, `nscad/tests/geometry/geometry_primitives.cpp:76-194`, `nscad/tests/input_gate/geometry_non_finite.cpp:14-48` | Add direct unit tests covering `closest_point_on_segment` and `distance_to_segment` on NaN/`+/-Inf` inputs, `intersect_lines` output preservation on overflow failure, `intersect_segments` length-scaled window on `0.1 m`, `1e6 m`, and `1e8 m` segments, `segments_overlap` on NaN/`+/-Inf` `p1..p4`, and `segments_overlap` swap symmetry on unequal-length near-collinear pairs. | Item 20, verify.md:127 |
