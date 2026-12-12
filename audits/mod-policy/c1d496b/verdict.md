# Cross-Comparison Verdict: mod-policy (Stage 2)

Module: `mod-policy` (`nscad/include/nscad/policy.hpp`, `nscad/include/kernel.h`, and direct policy call sites)
Source commit: `c1d496b04d4fe134bff69658ae3d849988e183a9` (`c1d496b`)
Inputs:
- `audits/mod-policy/c1d496b/internal.md`
- `audits/mod-policy/c1d496b/verify.md`
- `audits/mod-policy/c1d496b/research.md`
Direct `nscad/` inspection (limited to `CONTRADICTED` items from `verify.md`): `nscad/include/nscad/policy.hpp:110-165`, `nscad/src/geometry/Geometry.cpp:425-460`, `nscad/src/hatch/HatchLoops.cpp:75-95`, `nscad/tests/test_r420_size_conversion.cpp:140-160`.

## 1. Executive Summary

| Final Verdict | Count | Items |
| --- | --- | --- |
| `CORRECT` | 11 | C01, C02, C07, C09, C11, C12, C13, C14, C16, C17, C18 |
| `DEFECT` | 4 | C03, C04, C05, C06 |
| `DESIGN_DECISION` | 2 | C08, C15 |
| `INSUFFICIENT_EVIDENCE` | 1 | C10 |
| Total | 18 | C01-C18 |

| Difference Classification | Count | Items |
| --- | --- | --- |
| `clear_defect` | 4 | C03, C04, C05, C06 |
| `design_choice` | 9 | C01, C07, C08, C09, C10, C11, C15, C16, C18 |
| `cleaner_in_nscad` | 5 | C02, C12, C13, C14, C17 |

### Stage 1 Verification Status Carry-Forward (`CONTRADICTED` and `INSUFFICIENT_EVIDENCE`)

No `CONTRADICTED` or `INSUFFICIENT_EVIDENCE` item from `verify.md` is treated as established fact:

1. `CONTRADICTED` (V27, `verify.md:20, :137`; `internal.md:132`): `nearly_equal(+Inf, +Inf)` raises `FE_INVALID` at runtime (`-O0` and `-O2` with volatile inputs); the zero-flag reading in `internal.md` was `-O2` constant folding of literal infinities. The return value `false` is `VERIFIED`. Carried into C01.
2. `CONTRADICTED` (V31, `verify.md:21, :141`; `internal.md:151`): `is_zero(sNaN)` raises `FE_INVALID` from the ordered `<=` comparison (`fcmp`), not from `std::abs` (`fabs` is a sign-bit operation on AArch64 and does not quiet sNaN). Carried into C01.
3. `CONTRADICTED` (V35, `verify.md:22, :145`; `internal.md:170`): `std::floor` in `checked_floor_to_int64` is lowered to the inline AArch64 `frintm` instruction at `-O0` and `-O2`, not a `libm` call. The zero `FE_INEXACT` observation is `VERIFIED` (V34). Carried into C12.
4. `CONTRADICTED` (V46, V55, V61, `verify.md:19, :161, :175, :181`; `internal.md:260-265, :288, :298`): Internal Defect 5 is refuted. `Geometry::tessellate_bulge` returns at most 257 standalone points (V45), but its sole caller `Geometry::tessellate_polyline` drops `arc.front()` on every segment (`nscad/src/geometry/Geometry.cpp:450-452`) and the closing duplicate on closed rings. Each arc therefore adds at most 256 points to a loop, matching `nscad/include/nscad/policy.hpp:114-115`. Carried into C07.
5. `INSUFFICIENT_EVIDENCE` (V19, `verify.md:24, :124`; `internal.md:97`): The critique that `policy.hpp:39` ("Subnormal underflow guard") has wrong wording is unsubstantiated because the phrase admits "a guard against subnormal underflow", which predicts a normal threshold above `DBL_MIN`. Carried into C10.

## 2. Item-by-Item Cross-Comparison

### C01. Floating-point equality and zero predicates (`nearly_equal`, `is_zero`)

- **Verification status**: `VERIFIED` for predicate semantics and return values (V25, V26, V28, V29, V30; `verify.md:135-136, :138-140`), with `CONTRADICTED` audit explanations carried forward for V27 (`verify.md:137`) and V31 (`verify.md:141`).
- **Citations**: `internal.md:118-153`, `verify.md:135-141`, `research.md:22-191`.
- **External URLs**:
  - `https://raw.githubusercontent.com/google/skia/main/include/core/SkScalar.h`
  - `https://raw.githubusercontent.com/google/skia/main/include/private/SkFloatingPoint.h`
  - `https://raw.githubusercontent.com/boostorg/geometry/develop/include/boost/geometry/util/math.hpp`
  - `https://docs.rs/approx/latest/approx/trait.AbsDiffEq.html`
  - `https://docs.rs/approx/latest/approx/trait.RelativeEq.html`
  - `https://docs.rs/approx/latest/approx/trait.UlpsEq.html`
  - `https://docs.rs/approx/latest/approx/`
  - `https://www.boost.org/doc/libs/latest/libs/math/doc/html/math_toolkit/next_float/float_distance.html`
  - `https://dev.opencascade.org/doc/refman/html/class_precision.html`
- **NSCAD verified behavior**: `nearly_equal(a, b, eps = GEOMETRIC_EPS)` returns `std::abs(a - b) <= eps` and `is_zero(a, eps = GEOMETRIC_EPS)` returns `std::abs(a) <= eps` (`nscad/include/nscad/policy.hpp:119-125`). Both are `inline noexcept`, inclusive (`<=`), treat `+0.0` and `-0.0` identically, return `false` on NaN, Inf, or negative `eps`, and have no error channel. At `MAX_COORDINATE = 1e8`, `(1e8 + 1e-6) - 1e8 = 9.9837779998779297e-07` (~67 ULPs), which remains inside the inclusive test. Per V27 and V31, runtime `nearly_equal(+Inf, +Inf)` raises `FE_INVALID` from `+Inf - +Inf`, and `is_zero(sNaN)` raises `FE_INVALID` from `<=` (`fcmp`), not `std::abs`.
- **External comparison**:
  - Skia `SkScalarNearlyZero` / `SkScalarNearlyEqual` (`research.md:22-50`) use the exact same inclusive absolute `<=` formula with a shared default tolerance, plus `SkASSERT(tolerance >= 0)` (NSCAD returns `false` without asserting). Skia also provides a separate ULP double comparator (`sk_doubles_nearly_equal_ulps`, default 16 ULPs, where equal infinities return `true`, `research.md:52-69`).
  - Boost.Geometry `equals` (`research.md:71-122`) short-circuits `a == b`, guards finiteness (so `+Inf == +Inf` returns `true` without raising `FE_INVALID`), and scales machine epsilon by `max(|a|, |b|, 1)`.
  - Rust `approx` (`research.md:124-165`) exposes separate absolute, hybrid absolute-or-relative, and ULP traits, noting pure relative comparison degenerates near zero.
  - Open CASCADE `Precision` (`research.md:175-191`) explicitly separates geometric `Confusion() = 1e-7` from `Computational() = DBL_EPSILON` and instructs callers not to use machine epsilon for geometric distances.
- **Difference classification**: `design_choice`
- **Four-criteria evaluation**:
  1. *Mathematical correctness*: Inclusive absolute `<=` defines a translation-invariant tolerance ball across coordinates. Returning `false` on `Inf == Inf` avoids treating non-finite coordinates as coincident points.
  2. *Numerical stability and determinism*: Deterministic across inputs; `GEOMETRIC_EPS = 1e-6` is ~67.11 ULPs at `MAX_COORDINATE = 1e8` (V16, V26), leaving adequate headroom above 1 ULP (`2^-26`). Runtime `FE_INVALID` on `nearly_equal(+Inf, +Inf)` differs from Boost.Geometry's finiteness guard, but NSCAD's geometric domain excludes non-finite coordinates.
  3. *2D CAD scale (`1e-6 m` to `1e8 m`)*: Fixed absolute `1e-6 m` preserves uniform physical coincidence tolerance across the entire envelope; scaling a geometric tolerance by coordinate magnitude would degrade physical coincidence at `1e8 m`.
  4. *Kernel simplicity*: One-line branchless `noexcept` predicates with zero extra policy templates.
- **Final verdict**: `CORRECT`

---

### C02. Coordinate envelope and base linear/angular/parallel constants (`MAX_COORDINATE`, `GEOMETRIC_EPS`, `ANGLE_EPS`, `ANGLE_ABS`, `PARALLEL_REL_TOL`, `MAX_DIM_PRECISION`, `INV_SQRT_2`, `TEXT_WIDTH_FACTOR`, `DIM_CHAIN_MERGE_DIST`)

- **Verification status**: `VERIFIED` (V12, V13, V15, V16, V17, V21, V49, V50; `verify.md:117-122, :126, :169-170`).
- **Citations**: `internal.md:66-99, :272-274`, `verify.md:117-122, :126, :169-170`, `research.md:22-50, :175-337, :400-405`.
- **External URLs**:
  - `https://dev.opencascade.org/doc/refman/html/class_precision.html`
  - `https://dev.opencascade.org/doc/refman/html/classgp___vec.html`
  - `https://raw.githubusercontent.com/AngusJohnson/Clipper2/main/CPP/Clipper2Lib/include/clipper2/clipper.core.h`
  - `https://raw.githubusercontent.com/google/skia/main/include/core/SkScalar.h`
- **NSCAD verified behavior**: Every decimal constant is 0 ULP from exact round-to-nearest-even conversion (`MAX_COORDINATE = 1e8`, `GEOMETRIC_EPS = 1e-6`, `ANGLE_EPS = 1e-9` ~= `5.73e-8 deg`, `ANGLE_ABS = 1e-14 == GEOMETRIC_EPS / MAX_COORDINATE` at 0 ULP, `PARALLEL_REL_TOL = 1e-7`, `INV_SQRT_2` at 0 ULP, `TEXT_WIDTH_FACTOR = 0.6`, `DIM_CHAIN_MERGE_DIST = 1e-3`). ULP at `1e8` is exactly `2^-26 ~= 1.49e-8 m`, so `GEOMETRIC_EPS` is ~67.11 ULPs. `GEOMETRIC_EPS / PARALLEL_REL_TOL == 10.0` exactly (lateral offset equals `1 um` at length `10 m`). `MAX_DIM_PRECISION = 6` places the 6th decimal on `GEOMETRIC_EPS` and drops sub-micrometre 7th digits. `arc_angle_tol = max(ANGLE_ABS, GEOMETRIC_EPS / r)` is monotone in `r`, so `ANGLE_ABS` never exceeds `GEOMETRIC_EPS / r` for `r in (0, 1e8]` and acts as a defensive floor above `MAX_COORDINATE`.
- **External comparison**:
  - Open CASCADE `Precision` (`research.md:231-305`) uses `Confusion() = 1e-7`, `Angular() = 1e-12`, `Approximation() = 1e-6`, `Intersection() = 1e-9`, `IsInfinite() = 1e100`, and warns callers that linear confusion depends on application unit choice. `gp_Vec` (`research.md:320-337`) tests parallelism via angular tolerance with null-magnitude checks.
  - Clipper2 (`research.md:193-225`) bounds coordinates via integer `MAX_COORD = INT64_MAX >> 2` and clamps decimal precision at `CLIPPER2_MAX_DEC_PRECISION = 8`.
  - Skia (`research.md:22-50, :400-405`) separates linear (`SK_ScalarNearlyZero`) and trig (`SK_ScalarSinCosNearlyZero`) tolerances.
- **Difference classification**: `cleaner_in_nscad`
- **Four-criteria evaluation**:
  1. *Mathematical correctness*: All constants are 0 ULP exact; `ANGLE_ABS == GEOMETRIC_EPS / MAX_COORDINATE` holds to 0 ULP; `PARALLEL_REL_TOL` calibration is exact.
  2. *Numerical stability and determinism*: Explicit `1e8 m` envelope ensures `GEOMETRIC_EPS` stays ~67 ULPs above machine rounding across the full working domain.
  3. *2D CAD scale (`1e-6 m` to `1e8 m`)*: Directly designed around SI metres from `1e-6 m` to `1e8 m`, eliminating Open CASCADE's unit-ambiguity caveat and Clipper2's integer-scaling clamp.
  4. *Kernel simplicity*: Flat, compile-time `constexpr` hierarchy in a single header.
- **Final verdict**: `CORRECT`

---

### C03. Determinant singularity boundary split (`is_invertible` `> DET_EPS` vs `inverse` `< DET_EPS`)

- **Verification status**: `VERIFIED` (V05, V40, N4; `verify.md:105, :155, :200`).
- **Citations**: `internal.md:202-212`, `verify.md:105, :155, :200`, `research.md:306-337, :826-829`.
- **External URLs**:
  - `https://dev.opencascade.org/doc/refman/html/classgp___dir.html`
  - `https://dev.opencascade.org/doc/refman/html/classgp___vec.html`
- **NSCAD verified behavior**: `Transform2D::is_invertible` (`nscad/include/nscad/transform2d.hpp:104-106`), `Transform2D::validate` (`Transform2D.cpp:160`), and `transform_selection` (`Selection.cpp:629-631`) require `std::abs(det) > DET_EPS` (rejecting exact equality). `Transform2D::inverse` (`nscad/src/geometry/Transform2D.cpp:131`) rejects `std::abs(det) < DET_EPS` (accepting exact equality). End-to-end verification (V40) confirmed that for `det == DET_EPS` (`1e-12`), `is_invertible()` returns `0` and `validate()` returns `SingularTransform`, while `inverse()` returns `ok = 1` with `inv_m00 = 1e12`. There are 0 production callers of `inverse()` (V05), and `transform2d_basics.cpp:179-186, :247-250` tests only `det = 0`, leaving `|det| == DET_EPS` untested (N4).
- **External comparison**: `research.md:826-829` notes no external 2D CAD precedent for a separate named `DET_EPS` constant. However, Open CASCADE `gp_Dir` and `gp_Vec` (`research.md:306-337`) apply one consistent boundary inequality (`<= Resolution`) across both construction and query operations.
- **Difference classification**: `clear_defect`
- **Four-criteria evaluation**:
  1. *Mathematical correctness*: Breaks the public API invariant `t.is_invertible() == inverse_succeeds(t)` at exact `|det| == DET_EPS`.
  2. *Numerical stability and determinism*: Deterministic, but `inverse()` accepts a transform classified as singular by `validate()` and divides by `1e-12` (amplification factor `1e12`). Also note `std::abs(det) < DET_EPS` fails to reject a NaN determinant (whereas `!(std::abs(det) > DET_EPS)` rejects NaN).
  3. *2D CAD scale (`1e-6 m` to `1e8 m`)*: Scaling coordinates by `1e12` maps even `1e-3 m` inputs outside `MAX_COORDINATE = 1e8 m`.
  4. *Kernel simplicity*: Calling `is_invertible()` (or `!(std::abs(det) > policy::DET_EPS)`) inside `Transform2D::inverse()` removes duplicate boundary logic.
- **Final verdict**: `DEFECT`

---

### C04. Squared-length vs `normalized()` boundary split at `1e-6 m` (`MIN_LEN_SQ` vs `is_zero(length)`)

- **Verification status**: `VERIFIED` (V14, V41, V52; `verify.md:119, :156, :172`).
- **Citations**: `internal.md:89, :213-232, :284`, `verify.md:119, :156, :172`, `research.md:281-286, :306-337, :824-825`.
- **External URLs**:
  - `https://dev.opencascade.org/doc/refman/html/class_precision.html`
  - `https://dev.opencascade.org/doc/refman/html/classgp___dir.html`
  - `https://dev.opencascade.org/doc/refman/html/classgp___vec.html`
- **NSCAD verified behavior**: `GEOMETRIC_EPS * GEOMETRIC_EPS` is bit-identical to `MIN_LEN_SQ = 1e-12` (V14). For `v = (GEOMETRIC_EPS, 0)`, `v.length_sq() == MIN_LEN_SQ` and `v.length() == GEOMETRIC_EPS`. `Point2D::normalized()` (`nscad/src/geometry/Point.cpp:15-20`) checks `is_zero(len)` (inclusive `<= GEOMETRIC_EPS`) and returns `(0, 0)`. `Constraint.cpp:163` checks strict `v.length_sq() < policy::MIN_LEN_SQ ? Point2D{1.0, 0.0} : v.normalized()`, so at exact `1e-6 m` the fallback is bypassed and `normalized()` returns `(0, 0)`, collapsing `anchor_b` onto `anchor_a` (verified end-to-end through `ConstraintSolver::solve` in V41: target distance 5 m collapses to 0 m only at `x == GEOMETRIC_EPS`). Additionally, `PolygonSlice.cpp:91` keeps points only for `distance_sq > MIN_LEN_SQ` (equality drops) while `PolygonSlice.cpp:95` pops the closing duplicate only for `distance_sq < MIN_LEN_SQ` (equality keeps). `Point_AZeroVectorHasNoDirection` (`nscad/tests/geometry/geometry_primitives.cpp:622-628`) covers only `(0, 0)` (V52).
- **External comparison**:
  - Open CASCADE `Precision::SquareConfusion()` (`research.md:281-286`) provides a squared linear tolerance specifically for consistent squared-length tests.
  - Open CASCADE `gp_Dir` and `gp_Vec` (`research.md:306-337`) uniformly treat `Magnitude() <= Resolution` (inclusive) as degenerate across direction construction and vector predicates.
- **Difference classification**: `clear_defect`
- **Four-criteria evaluation**:
  1. *Mathematical correctness*: A `FixedDistance` constraint of 5 m silently collapses `anchor_b` to distance 0 m at `|v| == 1e-6 m`; `PolygonSlice` applies contradictory `>` and `<` rules at the same squared-length threshold.
  2. *Numerical stability and determinism*: Deterministic, but creates an isolated 1-ULP singularity (`collapse_window_count = 1` in V41).
  3. *2D CAD scale (`1e-6 m` to `1e8 m`)*: Occurs directly at the kernel's `1e-6 m` resolution boundary.
  4. *Kernel simplicity*: Standardizing null-vector/coincident-point squared tests to inclusive `<= MIN_LEN_SQ` (matching `is_zero`'s `<= GEOMETRIC_EPS`) eliminates the three-way boundary split.
- **Final verdict**: `DEFECT`

---

### C05. Dimensional mismatch: linear `GEOMETRIC_EPS` (`1e-6 m`) applied to signed polygon area (`m^2`)

- **Verification status**: `VERIFIED` (V42, N1; `verify.md:157, :185-188`).
- **Citations**: `internal.md:76, :234-249`, `verify.md:157, :185-188`, `research.md:231-287, :400-405, :826-829`.
- **External URLs**:
  - `https://dev.opencascade.org/doc/refman/html/class_precision.html`
  - `https://raw.githubusercontent.com/google/skia/main/include/core/SkScalar.h`
- **NSCAD verified behavior**: `Polygon2D::centroid` (`nscad/src/polygon/Polygon.cpp:96-104`) falls back to the vertex average when `is_zero(signed_area())` (using default `GEOMETRIC_EPS = 1e-6`, a length), and `Polygon2D::is_ccw` (`Polygon.cpp:78-80`) tests `signed_area() > GEOMETRIC_EPS`. `verify.md` N1 documents three more sites with the same pattern: `Polygon.cpp:83` (`ensure_ccw`: `signed_area() < -GEOMETRIC_EPS`), `PolygonSlice.cpp:100` (`poly.area() > GEOMETRIC_EPS`), and `PolygonOffset.cpp:869` (`signed_area() <= GEOMETRIC_EPS`). `AREA_EPS = 1e-5` (`policy.hpp:36`) is used only for R-tree enlargement tie-breaking (`SpatialIndex.cpp:141, :176`) and is larger than `GEOMETRIC_EPS`, so substituting `AREA_EPS` would not fix this case. End-to-end verification (V42) confirmed that the non-collapsed trapezoid `(0,0)-(0.5,0)-(0.5,2e-6)-(0.25,2e-6)` has height `2 um` (nonzero), short edge `h^2 = 4e-12 > MIN_LEN_SQ`, and area `7.5e-7 m^2`, yet `is_ccw()` returns `false` and `centroid()` returns vertex average `(5/16, h/2)` instead of `(11/36, 4h/9)`, an exact x-error of `1/144 m` (~6.944 mm, 6944x `GEOMETRIC_EPS`).
- **External comparison**:
  - Open CASCADE `Precision` (`research.md:231-287`) explicitly separates linear (`Confusion`), squared (`SquareConfusion`), angular (`Angular`), and parametric (`Parametric`) tolerances by dimension.
  - Skia (`research.md:400-405`) separates tolerance constants per quantity class.
  - `research.md:826-829` notes no external 2D CAD precedent for a separate named `AREA_EPS` constant.
- **Difference classification**: `clear_defect`
- **Four-criteria evaluation**:
  1. *Mathematical correctness*: Comparing an area (`m^2`) against a linear tolerance (`m`) is dimensionally invalid; it misclassifies a valid CCW polygon as non-CCW and introduces a `1/144 m` centroid error.
  2. *Numerical stability and determinism*: Deterministic, with an unphysical discontinuity between `h = 2 um` (area `7.5e-7`, `is_ccw = 0`, wrong centroid) and `h = 4 um` (area `1.5e-6`, `is_ccw = 1`, exact centroid, V42).
  3. *2D CAD scale (`1e-6 m` to `1e8 m`)*: Fails on valid thin features well above `1e-6 m` minimum edge length (e.g., `2 um x 0.5 m`). Using `MIN_LEN_SQ = 1e-12 m^2` (or a perimeter-scaled area threshold to handle large coordinates) restores dimensional consistency across all five polygon sites while leaving `AREA_EPS = 1e-5` for R-tree heuristics.
  4. *Kernel simplicity*: Applying one dimensionally consistent area threshold across the five polygon call sites is simple and eliminates the hidden default-argument misuse of `is_zero`.
- **Final verdict**: `DEFECT`

---

### C06. `MIN_ARC_STEP_RAD = 0.01 rad` overrides `TESSELLATION_CHORD_ERROR = 0.01 m` at large radii

- **Verification status**: `VERIFIED` (V43, V44, V60, N2; `verify.md:158-159, :180, :190-196`).
- **Citations**: `internal.md:80-81, :250-259, :298`, `verify.md:158-159, :180, :190-196`, `research.md:339-398, :830-832`.
- **External URLs**:
  - `https://raw.githubusercontent.com/AngusJohnson/Clipper2/main/CPP/Clipper2Lib/src/clipper.offset.cpp`
  - `https://raw.githubusercontent.com/AngusJohnson/Clipper2/main/CPP/Clipper2Lib/include/clipper2/clipper.offset.h`
  - `https://dev.opencascade.org/doc/refman/html/class_g_c_pnts___tangential_deflection.html`
- **NSCAD verified behavior**: `Geometry::tessellate_bulge` (`nscad/src/geometry/Geometry.cpp:515-521`) computes `dtheta = 2 * acos(1 - chord / radius)` and clamps `if (dtheta < MIN_ARC_STEP_RAD) dtheta = MIN_ARC_STEP_RAD`, then sets `steps = ceil(|sweep| / dtheta)` clamped to `[2, 256]`. Above `R = 800.001667 m`, the `0.01 rad` angular floor overrides `TESSELLATION_CHORD_ERROR = 0.01 m` even when `steps` is far below 256 (V43, V44, N2). Measured end-to-end sagitta (N2): quarter circle (`159` points < `257` cap) gives `0.01235 m` at `R = 1000 m` and `1235.477 m` at `R = 1e8 m` (per-step bound at exact `0.01 rad` is `1249.997 m`); short arc `sweep = 0.0105 rad` at `R = 1e8 m` gives `3` points and `344.53 m` sagitta. Sweeps above `2.56 rad` also hit the 256-step cap (`6866.38 m` at `sweep = 6 rad`, `R = 1e8 m`). `nscad/include/nscad/geometry.hpp:522-523` documents the 256-step cap caveat but does not document the `MIN_ARC_STEP_RAD` floor (N2).
- **External comparison**:
  - Clipper2 `clipper.offset.cpp` (`research.md:339-376`) computes steps from `acos(1 - arcTol / abs_delta)` (default `arcTol = abs_delta / 500`) and caps full-turn steps by `abs_delta * PI` (preventing sub-unit segment lengths, not imposing a fixed angular floor that enlarges chord error at large radii).
  - Open CASCADE `GCPnts_TangentialDeflection` (`research.md:378-398`) takes angular deflection (an upper bound, not a floor relaxing chord accuracy), curvature/chord deflection, `theMinimumOfPoints = 2`, `theUTol = 1e-9`, and `theMinLen = 1e-7`.
  - `research.md:830-832` notes no external 2D CAD precedent for a `MIN_ARC_STEP_RAD` lower floor.
- **Difference classification**: `clear_defect`
- **Four-criteria evaluation**:
  1. *Mathematical correctness*: Clamping `dtheta` upward to `0.01 rad` forces sagitta `R * (1 - cos(dtheta / 2)) ~= 1.25e-5 * R`, violating the requested `max_chord_error` by up to `1.24e5x` even when step counts are far below the 256-step cap.
  2. *Numerical stability and determinism*: Deterministic; while a tiny guard against `acos` cancellation near `1 - chord / R == 1` is numerically sound, `0.01 rad` is orders of magnitude too coarse and redundant with the `[2, 256]` step cap.
  3. *2D CAD scale (`1e-6 m` to `1e8 m`)*: Breaks `TESSELLATION_CHORD_ERROR` across radii from `800 m` to `1e8 m`, even for short arcs that only need a few dozen points to meet `0.01 m` accuracy.
  4. *Kernel simplicity*: Removing `MIN_ARC_STEP_RAD` (or replacing it with a small numerical guard while letting `max_chord_error` and the documented `[2, 256]` cap govern) simplifies the tessellator and matches `geometry.hpp:522-523`.
- **Final verdict**: `DEFECT`

---

### C07. `policy.hpp:115` loop-point comment ("up to 256 loop points") vs `tessellate_bulge` standalone 257-point cap

- **Verification status**: `CONTRADICTED` as an alleged defect (V46, V55, V61; `verify.md:19, :161, :175, :181`); underlying point counts `VERIFIED` (V45, V54; `verify.md:160, :174`).
- **Citations**: `internal.md:260-265, :288, :298`, `verify.md:19, :160-161, :174-175, :181`, `research.md:599-606, :820-821`.
- **External URLs**:
  - `https://docs.unity3d.com/ScriptReference/Unity.U2D.Physics.PolygonGeometry.html`
- **NSCAD verified behavior**: Direct inspection confirms `Geometry::tessellate_bulge` clamps `steps` to `[2, 256]` and returns `steps + 1 <= 257` points (`nscad/tests/test_r420_size_conversion.cpp:140-159`). Its sole production caller `Geometry::tessellate_polyline` (`nscad/src/geometry/Geometry.cpp:427-455`) drops `arc.front()` on every segment (`arc.begin() + 1`, line 452) and drops the closing vertex on the last segment of a closed ring (line 451). `HatchLoops.cpp:82, :87` builds hatch rings via `tessellate_polyline` and enforces `MAX_SIMPLE_CHECK_VERTICES = 4096`. Thus each arc adds at most 256 points to a loop, exactly as `nscad/include/nscad/policy.hpp:114-115` states. Internal Defect 5 is refuted.
- **External comparison**: Unity 2D Physics (`research.md:599-606`) defines a fixed `MaxPolygonVertices` cap (physics engine, not CAD); `research.md:820-821` notes no verified 2D CAD kernel precedent for polygon simplicity vertex caps.
- **Difference classification**: `design_choice`
- **Four-criteria evaluation**:
  1. *Mathematical correctness*: Closed-ring vertex accounting (`257 - 1 = 256` added points per arc) is exact; no consecutive duplicate points are emitted (V46).
  2. *Numerical stability and determinism*: Deterministic step cap prevents unbounded tessellation output.
  3. *2D CAD scale (`1e-6 m` to `1e8 m`)*: Bounded loop size keeps `O(N^2)` simplicity checks tractable across the coordinate envelope.
  4. *Kernel simplicity*: Documentation, caller deduplication, and unit test (`test_r420_size_conversion.cpp`) are mutually consistent.
- **Final verdict**: `CORRECT`

---

### C08. `DENOM_EPS = 1e-15` denominator guard vs `1 ULP` at `MAX_COORDINATE = 1e8 m`

- **Verification status**: `VERIFIED` for constant value, ULP ratio, and `PolygonSlice.cpp:78, :82` usage (V12, V48; `verify.md:117, :168`), with `verify.md:168` explicitly noting that the four algebraic identity checks in `internal.md:270` were zero by construction and do not prove a false nonzero cannot occur.
- **Citations**: `internal.md:77, :270`, `verify.md:117, :168`, `research.md:71-122, :184-225, :343, :826-829`.
- **External URLs**:
  - `https://dev.opencascade.org/doc/refman/html/class_precision.html`
  - `https://raw.githubusercontent.com/boostorg/geometry/develop/include/boost/geometry/util/math.hpp`
  - `https://raw.githubusercontent.com/AngusJohnson/Clipper2/main/CPP/Clipper2Lib/include/clipper2/clipper.core.h`
  - `https://raw.githubusercontent.com/AngusJohnson/Clipper2/main/CPP/Clipper2Lib/src/clipper.offset.cpp`
- **NSCAD verified behavior**: `DENOM_EPS = 1e-15` (`policy.hpp:37`). At `MAX_COORDINATE = 1e8 m`, `1 ULP = 2^-26 ~= 1.49e-8 m`, which is `1.4901161e7` times `DENOM_EPS`. `PolygonSlice.cpp:78, :82` substitutes parameter `0.5` when `|denom| <= DENOM_EPS`. No concrete `PolygonSlice` failure was reproduced, but no real large-coordinate cancellation test was run either (V48).
- **External comparison**:
  - Open CASCADE `Precision::Computational()` (`research.md:184-191`) is `DBL_EPSILON ~= 2.22e-16` and explicitly warns not to use it for geometric comparisons.
  - Boost.Geometry (`research.md:71-122`) scales `DBL_EPSILON` by `max(|a|, |b|, 1)`.
  - Clipper2 (`research.md:193-225, :343`) performs clipping in exact `int64_t` coordinates and uses `1e-12` as a floating-point guard in offset trigonometry.
- **Difference classification**: `design_choice`
- **Four-criteria evaluation**:
  1. *Mathematical correctness*: Safely guards exact zero division (`0 / 0`, `x / 0`), but cannot absorb a 1-ULP subtraction residue near `1e8 m`.
  2. *Numerical stability and determinism*: Deterministic; at large coordinates, a nearly parallel slice denominator with `1e-8` rounding residue passes `|denom| > 1e-15` and divides by noise unless upstream callers clamp the parameter or use a scale-aware tolerance.
  3. *2D CAD scale (`1e-6 m` to `1e8 m`)*: `1 ULP / DENOM_EPS = 1.49e7` at `1e8 m` exposes a scale gap that has not been tested in `PolygonSlice`.
  4. *Kernel simplicity*: Fixed `1e-15` is minimal if strictly documented as a divide-by-zero guard; scale-aware denominator checks add minor arithmetic.
- **Final verdict**: `DESIGN_DECISION`

---

### C09. `UNDERFLOW_EPS = 1e-300` numeric threshold and `BlockMath.cpp:53` guard

- **Verification status**: `VERIFIED` (V12, V18, V20; `verify.md:117, :123, :125`).
- **Citations**: `internal.md:79, :97`, `verify.md:117, :123, :125`, `research.md:826-829`.
- **External URLs**: None (`research.md:826-829` reports no external 2D CAD precedent for a named underflow epsilon).
- **NSCAD verified behavior**: `UNDERFLOW_EPS = 1e-300` (`policy.hpp:39`) is a 0-ULP normal double (`~4.494e7 * DBL_MIN`). `BlockMath.cpp:53` tests `!(std::abs(e12) > policy::UNDERFLOW_EPS)` so values smaller than `1e-300` (including all subnormals and NaN) take the axis fallback branch instead of entering a normalize path.
- **External comparison**: `research.md:826-829` documents no external 2D CAD kernel precedent for a separate named `UNDERFLOW_EPS` constant.
- **Difference classification**: `design_choice`
- **Four-criteria evaluation**:
  1. *Mathematical correctness*: Diverting components `<= 1e-300` (or NaN) to the axis branch prevents division by subnormals/zero in eigen/axis extraction.
  2. *Numerical stability and determinism*: Keeping the guard in the normal double range (`1e-300 >> DBL_MIN ~= 2.225e-308`) avoids subnormal underflow and prevents cross-platform divergence if a host runs with flush-to-zero (FTZ/DAZ).
  3. *2D CAD scale (`1e-6 m` to `1e8 m`)*: Far below any physical geometry scale (`1e-300 << 1e-6`), so it never interferes with valid CAD geometry.
  4. *Kernel simplicity*: Single named constant and single negated `>` test (which also catches NaN).
- **Final verdict**: `CORRECT`

---

### C10. `UNDERFLOW_EPS` comment wording ("Subnormal underflow guard" at `policy.hpp:39`)

- **Verification status**: `INSUFFICIENT_EVIDENCE` (V19; `verify.md:24, :124`).
- **Citations**: `internal.md:97`, `verify.md:24, :124`, `research.md:826-829`.
- **External URLs**: None (`research.md:826-829` reports no external precedent).
- **NSCAD verified behavior**: `internal.md:97` claimed "The wording is wrong" because `1e-300` is normal rather than subnormal. `verify.md:124` (V19) assigned `INSUFFICIENT_EVIDENCE` because "Subnormal underflow guard" reasonably reads as "a guard against subnormal underflow", which predicts a normal threshold above `DBL_MIN`, and nothing in `nscad/` states the constant itself is intended to be subnormal.
- **External comparison**: No external precedent applies to an internal comment phrasing dispute.
- **Difference classification**: `design_choice`
- **Four-criteria evaluation**:
  1. *Mathematical correctness*: Not a mathematical behavior claim; numeric value is verified in C09.
  2. *Numerical stability and determinism*: No runtime effect.
  3. *2D CAD scale (`1e-6 m` to `1e8 m`)*: No scale impact.
  4. *Kernel simplicity*: Comment is concise; V19 shows the critique in `internal.md` is not established.
- **Final verdict**: `INSUFFICIENT_EVIDENCE`

---

### C11. `NORMALIZATION_EPS = 1e-18` constant

- **Verification status**: `VERIFIED` (V12; `verify.md:117`).
- **Citations**: `internal.md:78`, `verify.md:117`, `research.md:306-318, :826-829`.
- **External URLs**:
  - `https://dev.opencascade.org/doc/refman/html/classgp___dir.html`
- **NSCAD verified behavior**: `NORMALIZATION_EPS = 1e-18` (`policy.hpp:38`) is 0 ULP from exact decimal rounding. No defect was identified at its call sites in `internal.md` or `verify.md`.
- **External comparison**: Open CASCADE `gp_Dir` (`research.md:306-318`) uses `gp::Resolution()` for direction normalization; `research.md:826-829` notes no external 2D CAD precedent for a separate named `NORMALIZATION_EPS` constant.
- **Difference classification**: `design_choice`
- **Four-criteria evaluation**:
  1. *Mathematical correctness*: Exact 0-ULP constant, well separated from zero for dimensionless vector normalization guards.
  2. *Numerical stability and determinism*: Safely above underflow (`1e-18 >> DBL_MIN`) and below linear squared tolerance (`1e-12`).
  3. *2D CAD scale (`1e-6 m` to `1e8 m`)*: Appropriate for dimensionless/normalized vector magnitudes.
  4. *Kernel simplicity*: Single named constant in `policy.hpp`.
- **Final verdict**: `CORRECT`

---

### C12. Checked signed conversions (`checked_floor_to_int64`, `checked_ceil_to_int64`)

- **Verification status**: `VERIFIED` (V25, V32, V33, V34, V57, V58; `verify.md:135, :142-144, :177-178`), with `CONTRADICTED` audit detail carried forward for V35 (`verify.md:145`: `std::floor` lowers to inline AArch64 `frintm`, not a `libm` call).
- **Citations**: `internal.md:155-171, :284, :296`, `verify.md:135, :142-145, :172, :177-178`, `research.md:411-526`.
- **External URLs**:
  - `https://en.cppreference.com/w/cpp/language/implicit_conversion`
  - `https://en.cppreference.com/w/cpp/numeric/math/round`
  - `https://en.cppreference.com/w/cpp/types/numeric_limits/digits`
  - `https://www.boost.org/latest/libs/numeric/conversion/doc/html/boost_numericconversion/improved_numeric_cast__.html`
  - `https://www.boost.org/doc/libs/1_31_0/libs/conversion/cast.htm`
  - `https://raw.githubusercontent.com/google/skia/main/include/private/SkFloatingPoint.h`
  - `https://doc.rust-lang.org/reference/expressions/operator-expr.html`
- **NSCAD verified behavior**: Both functions (`nscad/include/nscad/policy.hpp:148-165`) are `inline noexcept`, reject non-finite values via `std::isfinite` (including sNaN without raising `FE_INVALID`, V33), round via `std::floor` / `std::ceil`, reject rounded results outside inclusive `[-MAX_SAFE_INTEGRAL, MAX_SAFE_INTEGRAL]` (`+/- 2^53`), preserve `out` untouched on failure, and return `bool`. Verified against an independent integer IEEE oracle over 1,776 test cases with 0 mismatches (V32) and full `kernel_tests` pass (`1721/1721`, `verify.md:76`).
- **External comparison**:
  - Raw C++ float-to-int cast is UB on out-of-range values (`research.md:411-419`); `std::lround`/`std::llround` return implementation-defined values on domain/range error (`research.md:421-428`).
  - `std::numeric_limits<double>::digits == 53` (`research.md:430-441`) confirms `+/- 2^53` as the exact consecutive integer bound.
  - Boost `numeric_cast` (`research.md:443-467`) checks range but throws `bad_numeric_cast` (incompatible with `-fno-exceptions`).
  - Skia `sk_float_floor2int` / `sk_float_ceil2int` (`research.md:469-514`) saturate to max representable float-integer and map NaN to max; Rust `as` (`research.md:516-526`) saturates Inf/overflow and maps NaN to `0`.
- **Difference classification**: `cleaner_in_nscad`
- **Four-criteria evaluation**:
  1. *Mathematical correctness*: Exact floor/ceil across all 1,776 oracle samples; no silent clamping or fabricated NaN values.
  2. *Numerical stability and determinism*: Total, UB-free, `-fno-exceptions`-safe, and preserves `out` on failure; `std::isfinite` gates `sNaN` before rounding.
  3. *2D CAD scale (`1e-6 m` to `1e8 m`)*: `2^53 ~= 9.0e15` easily covers all integer scanline/step indices over the `1e8 m` envelope (`1e8 / 1e-6 = 1e14 < 2^53`).
  4. *Kernel simplicity*: Compact 6-line `inline noexcept` helpers.
- **Final verdict**: `CORRECT`

---

### C13. Checked unsigned size conversions (`checked_floor_to_size`, `checked_ceil_to_size`, `MAX_SIZE_FROM_DOUBLE`)

- **Verification status**: `VERIFIED` (V10, V24, V25, V36, V37, V52, V54, V58; `verify.md:110, :129, :135, :146-147, :172, :174, :178`). Note: ILP32 (`i386`) was verified via `-fsyntax-only` `static_assert` (`4294967295`), not executed (V10, V24). Citation correction V37: `floor(-0.5)` is at `geometry_primitives.cpp:541` and `ceil(-0.5)` at `:542`.
- **Citations**: `internal.md:116, :173-185, :284, :288`, `verify.md:110, :129, :135, :146-147, :172, :174, :178`, `research.md:411-526`.
- **External URLs**:
  - `https://en.cppreference.com/w/cpp/language/implicit_conversion`
  - `https://en.cppreference.com/w/cpp/types/numeric_limits/digits`
  - `https://www.boost.org/latest/libs/numeric/conversion/doc/html/boost_numericconversion/improved_numeric_cast__.html`
  - `https://raw.githubusercontent.com/google/skia/main/include/private/SkFloatingPoint.h`
  - `https://doc.rust-lang.org/reference/expressions/operator-expr.html`
- **NSCAD verified behavior**: `policy.hpp:174-203` defines `MAX_SIZE_FROM_DOUBLE = min(MAX_SAFE_INTEGRAL, static_cast<double>(SIZE_MAX))` (`2^53` on LP64, `4294967295` on ILP32), rejects non-finite values, rejects `v < 0.0` before rounding (so `(-inf, 0)` including `-0.5` and negative subnormals is rejected for both `floor` and `ceil`, while `-0.0` is accepted as `0`), rejects rounded values above `MAX_SIZE_FROM_DOUBLE`, and preserves `out` on failure. Locked by `geometry_primitives.cpp:541-542` and `test_r420_size_conversion.cpp:58-67`.
- **External comparison**: Unlike raw C++ float-to-unsigned cast (UB even for unsigned targets, `research.md:416-419`), Skia's saturating casts (`research.md:469-514`), or Rust's saturating `as` (`research.md:516-526`), NSCAD rejects negative inputs and overflow without UB, exceptions, or silent clamping.
- **Difference classification**: `cleaner_in_nscad`
- **Four-criteria evaluation**:
  1. *Mathematical correctness*: Deliberately rejecting `v < 0.0` before `ceil` prevents invalid negative lengths/widths in `(-1, 0)` from silently converting to valid size `0`.
  2. *Numerical stability and determinism*: Portable across 32-bit and 64-bit `size_t` via `MAX_SIZE_FROM_DOUBLE`; UB-free and `noexcept`.
  3. *2D CAD scale (`1e-6 m` to `1e8 m`)*: Covers all valid allocation/step counts while preventing hostile float-to-size wraparound.
  4. *Kernel simplicity*: Reuses the exact same `bool` / untouched-`out` pattern as the `int64_t` helpers.
- **Final verdict**: `CORRECT`

---

### C14. Checked stream-size conversion (`checked_stream_size`) and `load_database` integration

- **Verification status**: `VERIFIED` (V25, V38, V39, V53; `verify.md:135, :148-149, :173`).
- **Citations**: `internal.md:187-198, :286`, `verify.md:135, :148-149, :173`, `research.md:443-467, :528-538, :833-835`.
- **External URLs**:
  - `https://en.cppreference.com/w/cpp/io/streamsize`
  - `https://www.boost.org/latest/libs/numeric/conversion/doc/html/boost_numericconversion/improved_numeric_cast__.html`
  - `https://www.boost.org/doc/libs/1_31_0/libs/conversion/cast.htm`
- **NSCAD verified behavior**: `checked_stream_size(size, max_bytes, out)` (`policy.hpp:236-243`) returns `false` (leaving `out` unchanged) when `size < 0`, `uint64_t(size) > max_bytes`, or `uint64_t(size) > SIZE_MAX`. `size == 0` and `size == max_bytes` succeed (including `0, 0`). `LLONG_MIN` is blocked by the negative check before unsigned conversion. On LP64 (`LLONG_MAX < SIZE_MAX`), the `SIZE_MAX` check is unreachable but serves as a 32-bit portability guard. `load_database` (`Persistence.cpp:1067-1076`) checks `end_pos < 0` first (`FileReadError`) and maps `checked_stream_size` failure to `DocumentTooLarge`. Covered by `hostile_characterization.cpp:430-497`.
- **External comparison**: Aligns with the `std::streamsize` signed contract (`research.md:528-538`, negative values never valid) and provides a `-fno-exceptions` alternative to Boost `numeric_cast` (`research.md:443-467`) combined with a DoS byte cap (`research.md:833-835` notes no 2D CAD precedent).
- **Difference classification**: `cleaner_in_nscad`
- **Four-criteria evaluation**:
  1. *Mathematical correctness*: Eliminates signed-to-unsigned wraparound and narrowing truncation across 32-bit and 64-bit targets.
  2. *Numerical stability and determinism*: Total, `noexcept`, deterministic, and preserves `out` on failure.
  3. *2D CAD scale (`1e-6 m` to `1e8 m`)*: Directly protects persistence against oversized or corrupted stream positions.
  4. *Kernel simplicity*: Concise 8-line helper centralized in `policy.hpp`.
- **Final verdict**: `CORRECT`

---

### C15. Caller failure-handling contracts for checked conversions (`Geometry`, `HatchEngine`, `MText`)

- **Verification status**: `VERIFIED` (V47; `verify.md:162`).
- **Citations**: `internal.md:266`, `verify.md:162`, `research.md:205-225, :611-665`.
- **External URLs**:
  - `https://raw.githubusercontent.com/AngusJohnson/Clipper2/main/CPP/Clipper2Lib/include/clipper2/clipper.core.h`
  - `https://github.com/FasterXML/jackson-core/wiki/StreamReadConstraints`
  - `https://simdjson.github.io/simdjson/md_doc_2dom.html`
- **NSCAD verified behavior**: While the policy conversion helpers always reject cleanly, callers handle `false` differently (V47):
  - `Geometry::tessellate_bulge` (`Geometry.cpp:523-530`) silently falls back to `steps = 256`.
  - `HatchEngine` (`HatchEngine.cpp:274-279, :292-296`) drops or clips pattern lines and increments explicit counters (`dropped_pattern_lines`, `clipped_pattern_lines`).
  - `MText` (`MText.cpp:69-80, :85`) leaves `max_bytes = 0` when `checked_floor_to_size` fails, which the code treats as unbounded width.
- **External comparison**:
  - Clipper2 (`research.md:205-225`) records explicit non-fatal error bitmasks when clamping out-of-range parameters.
  - Jackson `StreamReadConstraints` and simdjson (`research.md:611-665`) fail explicitly with constraint errors rather than silently switching to unbounded behavior.
- **Difference classification**: `design_choice`
- **Four-criteria evaluation**:
  1. *Mathematical correctness*: `Geometry`'s fallback to `256` steps stays bounded; `HatchEngine`'s counters report truncation explicitly; `MText`'s silent conversion of an invalid/overflow width into unbounded wrapping (`max_bytes = 0`) alters layout semantics silently.
  2. *Numerical stability and determinism*: Deterministic and UB-free across all three sites.
  3. *2D CAD scale (`1e-6 m` to `1e8 m`)*: Large or invalid `MText` box widths silently disable wrapping instead of capping or failing.
  4. *Kernel simplicity*: Delegating recovery to callers keeps `policy.hpp` pure, but `MText`'s silent-unbounded fallback should be explicitly confirmed or changed by the owner.
- **Final verdict**: `DESIGN_DECISION`

---

### C16. Hatch and polygon simplicity resource caps (`MAX_HATCH_SCANLINES_PER_PATTERN_LINE`, `MAX_HATCH_SEGMENTS`, `MAX_HATCH_EDGE_TESTS`, `MAX_SIMPLE_CHECK_VERTICES`)

- **Verification status**: `VERIFIED` (V22, V23, V46; `verify.md:127-128, :161`).
- **Citations**: `internal.md:108-114`, `verify.md:127-128, :161`, `research.md:544-558, :599-606, :818-821`.
- **External URLs**:
  - `https://help.autodesk.com/view/ACD/2027/ENU/?guid=GUID-27C104F2-B687-4025-B50B-A58E37329832`
  - `https://help.autodesk.com/view/ACD/2025/ENU/index.html?guid=GUID-0DE22398-D77D-40C6-83CA-06A24581539A`
  - `https://docs.unity3d.com/ScriptReference/Unity.U2D.Physics.PolygonGeometry.html`
- **NSCAD verified behavior**: `MAX_HATCH_SCANLINES_PER_PATTERN_LINE = 10000`, `MAX_HATCH_SEGMENTS = 1000000` (`HatchSegment` is 32 bytes, yielding `32,000,000` bytes / `~32 MB` at `policy.hpp:67`), `MAX_HATCH_EDGE_TESTS = 100000000`, and `MAX_SIMPLE_CHECK_VERTICES = 4096`. Scanline index differences inside `+/- 2^53` fit `int64_t` (`2^54 < INT64_MAX`), and `HatchEngine.cpp:292-293` clips inclusively (`k_end = k_start + MAX - 1`).
- **External comparison**:
  - AutoCAD `HPMAXLINES` (`research.md:544-558`) caps hatch lines (default `100,000`, user-configurable `100` to `10,000,000`) to prevent memory/performance problems.
  - Unity 2D Physics (`research.md:599-606`) uses a fixed compile-time `MaxPolygonVertices` cap (physics engine, not CAD).
  - `research.md:818-821` notes no verified external CAD precedent for per-scanline, per-edge-test, or simplicity-check vertex caps.
- **Difference classification**: `design_choice`
- **Four-criteria evaluation**:
  1. *Mathematical correctness*: Byte-cap arithmetic, `int64_t` span safety, and inclusive clip indexing are all exact (V23).
  2. *Numerical stability and determinism*: Fixed compile-time caps ensure identical deterministic limits across environments without mutable global settings.
  3. *2D CAD scale (`1e-6 m` to `1e8 m`)*: Essential DoS protection when small hatch spacings meet large boundaries inside the `1e8 m` envelope.
  4. *Kernel simplicity*: Centralized constants avoid AutoCAD-style global registry state.
- **Final verdict**: `CORRECT`

---

### C17. Document, JSON, undo, entity, and semantic caps (`MAX_UNDO_BYTES`, `MAX_ENTITIES`, `MAX_JSON_DEPTH`, `MAX_DOCUMENT_BYTES`, `MAX_JSON_VALUES`, `MAX_ENTITY_ID`, `MAX_SEMANTIC_BYTES`)

- **Verification status**: `VERIFIED` (V22, V38, V39, V53; `verify.md:127, :148-149, :173`).
- **Citations**: `internal.md:101-112, :191-198, :286`, `verify.md:127, :148-149, :173`, `research.md:560-597, :608-721, :812-823`.
- **External URLs**:
  - `https://www.progesoft.com/products/progecad-professional/manual?mp=system-variables/propobjlimit`
  - `https://www.progesoft.com/products/progecad-professional/manual?mp=system-variables/propselobjlimit`
  - `https://docs.blender.org/manual/en/4.5/editors/preferences/system.html`
  - `https://wiki.freecad.org/Preferences_Editor/en`
  - `https://github.com/FasterXML/jackson-core/wiki/StreamReadConstraints`
  - `https://simdjson.github.io/simdjson/md_doc_2dom.html`
  - `https://json.nlohmann.me/features/parsing/parser_callbacks/`
  - `https://json.nlohmann.me/api/macros/json_recursion_depth_limit/`
  - `https://raw.githubusercontent.com/Tencent/rapidjson/master/doc/dom.md`
  - `https://raw.githubusercontent.com/Tencent/rapidjson/master/include/rapidjson/reader.h`
- **NSCAD verified behavior**: All integer caps match their expressions exactly (V22): `MAX_UNDO_BYTES = 256 MiB`, `MAX_DOCUMENT_BYTES = 256 MiB`, `MAX_JSON_VALUES = 4,194,304`, `MAX_JSON_DEPTH = 128`, `MAX_ENTITY_ID = 2^53 - 1`, `MAX_SEMANTIC_BYTES = 8192`, `MAX_ENTITIES = 1,000,000`. Hostile stream-size bounds are locked by `hostile_characterization.cpp:430-497` (V53).
- **External comparison**:
  - Undo: Blender (`research.md:584-592`) offers both undo steps and a memory limit in MB; FreeCAD (`research.md:594-597`) caps undo steps only.
  - Entity limits: progeCAD (`research.md:560-582`) caps UI Properties selection tracking (`0..32767`), not kernel entities.
  - JSON/document caps (`research.md:608-721`): Jackson defaults to nesting depth `1000` with unlimited document length and token count; simdjson defaults to `max_depth = 1024` (`DEPTH_ERROR`) with configurable `set_max_capacity`; nlohmann/json has no built-in parse-depth rejection (and uses stack depth `128` before heap fallback); RapidJSON has no nesting-depth error in its published error table (guarding exponent overflow only).
  - `research.md:812-817` notes no verified external CAD precedent for constraint caps, entity ID caps, or snap pair caps.
- **Difference classification**: `cleaner_in_nscad`
- **Four-criteria evaluation**:
  1. *Mathematical correctness*: `MAX_ENTITY_ID = 2^53 - 1` matches the exact positive IEEE-754 double / JSON integer space; byte caps are exact powers of two.
  2. *Numerical stability and determinism*: Enforcing hard bounds on depth (`128`), bytes (`256 MiB`), and value count (`4M`) without exceptions eliminates stack-overflow and memory-exhaustion vectors left open by nlohmann/json and RapidJSON.
  3. *2D CAD scale (`1e-6 m` to `1e8 m`)*: `1,000,000` entities and `256 MiB` document/undo budgets accommodate large 2D drawings while bounding worst-case resource consumption.
  4. *Kernel simplicity*: All resource limits live together as compile-time constants in `policy.hpp`.
- **Final verdict**: `CORRECT`

---

### C18. Public umbrella header (`kernel.h`), modular headers, and CMake-generated `nscad/version.hpp`

- **Verification status**: `VERIFIED` (V06, V08, V09, V51; `verify.md:106, :108-109, :171`).
- **Citations**: `internal.md:23-25, :39-55, :276-278`, `verify.md:106, :108-109, :171`, `research.md:724-804`.
- **External URLs**:
  - `https://raw.githubusercontent.com/AngusJohnson/Clipper2/main/CPP/Clipper2Lib/include/clipper2/clipper.h`
  - `https://raw.githubusercontent.com/AngusJohnson/Clipper2/main/CPP/Clipper2Lib/include/clipper2/clipper.offset.h`
  - `https://raw.githubusercontent.com/boostorg/geometry/develop/include/boost/geometry.hpp`
  - `https://libeigen.gitlab.io/eigen/docs-nightly/GettingStarted.html`
  - `https://doc.cgal.org/latest/Manual/usage.html`
  - `https://json.nlohmann.me/integration/`
  - `https://raw.githubusercontent.com/google/skia/main/include/core/SkScalar.h`
  - `https://en.cppreference.com/w/cpp/language/modules`
- **NSCAD verified behavior**: `nscad/include/kernel.h:19-44` includes 26 public headers, and `semantic.hpp` is reached transitively via `nscad/include/nscad/entities.hpp:10`, so all 27 `nscad/include/nscad/*.hpp` headers are reachable (V51). The header comment at `kernel.h:2-6` lists those 26 headers and omits `semantic.hpp`. `nscad/include/nscad/geometry.hpp:25` includes `nscad/version.hpp`, which is generated by CMake (`nscad/CMakeLists.txt:18-22`, `VERSION 1.1.0`) into the build tree rather than checked in, so compiling `kernel.h` against only `-I nscad/include` fails without a CMake configure or version stub (V06, V09).
- **External comparison**:
  - Clipper2, Boost.Geometry, and Eigen (`research.md:727-767`) pair modular self-guarded headers with a convenience umbrella header, matching NSCAD's split.
  - CGAL and nlohmann/json (`research.md:769-784`) allow direct header inclusion without running a build step; Skia (`research.md:786-794`) uses modular headers without a public scalar umbrella; C++20 modules (`research.md:796-803`) are a language-level alternative.
- **Difference classification**: `design_choice`
- **Four-criteria evaluation**:
  1. *Mathematical correctness*: Not applicable (header structure).
  2. *Numerical stability and determinism*: CMake `configure_file` guarantees version macros stay synchronized with `CMakeLists.txt:4` (verified by diff against stub in V06).
  3. *2D CAD scale (`1e-6 m` to `1e8 m`)*: Not applicable (packaging).
  4. *Kernel simplicity*: Convenience umbrella `kernel.h` over 27 modular headers matches established C++ geometry kernels (Clipper2, Boost.Geometry, Eigen). Requiring CMake configure for `version.hpp` is a standard CMake trade-off; the `kernel.h:2-6` comment omitting transitively included `semantic.hpp` is benign.
- **Final verdict**: `CORRECT`

---

## Action Items

| ID | Kind | Target | Summary | Source |
| --- | --- | --- | --- | --- |
| ACT-POLICY-001 | DEFECT | nscad/src/geometry/Transform2D.cpp:131, nscad/include/nscad/transform2d.hpp:104-106 | Align Transform2D::inverse() determinant check with is_invertible() so abs(det) <= DET_EPS (and NaN) is consistently rejected. | C03, verify.md:155 |
| ACT-POLICY-002 | DEFECT | nscad/src/constraint/Constraint.cpp:163, nscad/src/geometry/Point.cpp:15-20, nscad/src/polygon/PolygonSlice.cpp:91, nscad/src/polygon/PolygonSlice.cpp:95 | Unify MIN_LEN_SQ boundary predicates with Point2D::normalized() (inclusive <= GEOMETRIC_EPS) so exact 1 um vectors do not collapse FixedDistance anchors and PolygonSlice uses one consistent threshold rule. | C04, verify.md:156 |
| ACT-POLICY-003 | DEFECT | nscad/src/polygon/Polygon.cpp:78-80, nscad/src/polygon/Polygon.cpp:83, nscad/src/polygon/Polygon.cpp:96-104, nscad/src/polygon/PolygonSlice.cpp:100, nscad/src/polygon/PolygonOffset.cpp:869 | Replace linear GEOMETRIC_EPS (1e-6 m) applied to signed polygon area (m^2) with a dimensionally consistent area degeneracy threshold (e.g., MIN_LEN_SQ or a scale-aware area tolerance) across all five polygon sites. | C05, verify.md:157, verify.md:185-188 |
| ACT-POLICY-004 | DEFECT | nscad/src/geometry/Geometry.cpp:515-521, nscad/include/nscad/policy.hpp:42, nscad/include/nscad/geometry.hpp:522-523 | Remove or narrow the MIN_ARC_STEP_RAD (0.01 rad) floor in tessellate_bulge so TESSELLATION_CHORD_ERROR is honored for radii above 800 m up to the documented 256-step cap (or explicitly document any retained angular floor). | C06, verify.md:158-159, verify.md:190-196 |
| ACT-POLICY-005 | DESIGN_DECISION | nscad/include/nscad/policy.hpp:37, nscad/src/polygon/PolygonSlice.cpp:78, nscad/src/polygon/PolygonSlice.cpp:82 | Decide whether DENOM_EPS (1e-15) remains a pure divide-by-zero guard or should become a coordinate-scale-aware denominator tolerance given 1 ULP at MAX_COORDINATE is 1.49e7 * DENOM_EPS. | C08, verify.md:168 |
| ACT-POLICY-006 | DESIGN_DECISION | nscad/src/text/MText.cpp:69-80, nscad/src/text/MText.cpp:85 | Decide whether MText should keep silently falling back to max_bytes = 0 (unbounded width) on checked_floor_to_size failure, or return an error / explicit cap. | C15, verify.md:162 |
| ACT-POLICY-007 | TEST_GAP | nscad/tests/geometry/transform2d_basics.cpp:179-186, nscad/tests/geometry/transform2d_basics.cpp:247-250 | Add unit tests for Transform2D::is_invertible(), validate(), and inverse() at exact abs(det) == DET_EPS and +/- 1 ULP. | C03, verify.md:155, verify.md:200 |
| ACT-POLICY-008 | TEST_GAP | nscad/tests/geometry/geometry_primitives.cpp:622-628, nscad/tests/geometry/constraint_solver.cpp:207 | Add unit tests for Point2D::normalized() and ConstraintSolver FixedDistance at exact length(v) == GEOMETRIC_EPS (1e-6 m). | C04, verify.md:156, verify.md:172 |
| ACT-POLICY-009 | TEST_GAP | nscad/src/polygon/PolygonSlice.cpp:78, nscad/src/polygon/PolygonSlice.cpp:82 | Add large-coordinate (~MAX_COORDINATE) cancellation tests for PolygonSlice denominator handling under DENOM_EPS, since archived algebraic identities were zero by construction. | C08, verify.md:168 |
