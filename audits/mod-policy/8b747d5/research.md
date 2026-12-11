# Blind Web Research — `mod-policy`
## Centralized Numerical Tolerance Policy, Safe Float-to-Integer Conversions, and Resource/DoS Limits in a 2D Geometric CAD Kernel

**Researcher role:** NSCAD_WIKI web researcher (blind research).
**Access date for every source below:** 2026-12-10.
**Method:** topic- and function-name-driven web research only. `nscad/` and `wiki/` were **not** read, opened, listed, or searched at any point. No repository file was modified; the only file written is this report.

### License compliance (copyleft rule)

| Source | Software license | What was read |
|---|---|---|
| OpenCASCADE `Precision` | LGPL-2.1 (copyleft) | **Official reference manual page only** (no source) |
| CGAL 2D Snap Rounding | GPL-3.0 (copyleft) | **Official documentation pages only** (no source) |
| OpenSCAD | GPL-2.0+ (copyleft) | **Official user manual only** (no source) |
| AutoCAD / DXF | Proprietary | **Official Autodesk help/DXF reference only** |
| Clipper2 | Boost Software License 1.0 (permissive) | Source headers read |
| Skia | BSD-3-Clause (permissive) | Source file read |
| ezdxf | MIT (permissive) | Source modules read |
| GoogleTest | BSD-3-Clause (permissive) | Official docs read |
| Boost.Math / Boost.NumericConversion | BSL-1.0 (permissive) | Official docs read |
| serde_json, Go `encoding/json`, Jackson core, num-traits, `robust` | MIT/Apache-2.0/BSD-3 (permissive) | Source read |
| Python, .NET, MDN, Rust, cppreference, simdjson, Shapely | Docs of permissive/standard projects | Official docs read |

No GPL/LGPL/AGPL source code was downloaded, cloned, or read.

---

## 1. Floating-point comparison and zero checks
*(nearly_equal, is_zero — absolute vs relative vs ULP tolerance, NaN/Inf/-0.0, symmetry, scale dependence)*

### 1.1 Python `math.isclose` — the canonical mixed abs+rel policy, and its zero-check trap

Source: <https://docs.python.org/3/library/math.html> (accessed 2026-12-10)

> "Whether or not two values are considered close is determined according to given absolute and relative tolerances. If no errors occur, the result will be: `abs(a-b) <= max(rel_tol * max(abs(a), abs(b)), abs_tol)`."

> "rel_tol is the relative tolerance – it is the maximum allowed difference between a and b, relative to the larger absolute value of a or b. For example, to set a tolerance of 5%, pass `rel_tol=0.05`. The default tolerance is `1e-09`, which assures that the two values are the same within about 9 decimal digits. rel_tol must be nonnegative and less than `1.0`."

> "abs_tol is the absolute tolerance; it defaults to `0.0` and it must be nonnegative. When comparing `x` to `0.0`, `isclose(x, 0)` is computed as `abs(x) <= rel_tol * abs(x)`, which is `False` for any nonzero `x` and rel_tol less than `1.0`. So add an appropriate positive abs_tol argument to the call."

> "The IEEE 754 special values of `NaN`, `inf`, and `-inf` will be handled according to IEEE rules. Specifically, `NaN` is not considered close to any other value, including `NaN`. `inf` and `-inf` are only considered close to themselves."

**Observations that follow directly from the quoted formula (my own derivation, not a claim about any vendor):**
- The formula is **symmetric** in `a` and `b` because it normalises by `max(abs(a), abs(b))`, not by `min` or by one operand.
- The relative term alone **cannot** express "close to zero"; a pure-relative `is_zero` is unsatisfiable for nonzero `x`. A zero check therefore needs a dedicated absolute epsilon, not `isclose(x, 0.0)` with default tolerances.
- NaN is not close to itself — an `is_zero`/`nearly_equal` that must be reflexive has to special-case NaN explicitly.

### 1.2 Boost.Math — three distinct comparison models, with explicit guidance on when each is wrong

Source: <https://www.boost.org/doc/libs/1_86_0/libs/math/doc/html/math_toolkit/float_comparison.html> (accessed 2026-12-10)

> "Absolute difference/error: the absolute difference between two values a and b is simply `fabs(a-b)`. This is the only meaningful comparison to make if we know that the result may have cancellation error (see below)."

> "The edit distance between the two values: i.e. how many (binary) floating-point values are between two values a and b? This is provided by the function Boost.Math float_distance, but is probably only useful when you know that the distance should be very small. This function is somewhat difficult to compute, and doesn't scale to values that are very far apart. In other words, use with care."

> "The relative distance/error between two values. This is quick and easy to compute, and is generally the method of choice when checking that your results are "tolerably close" to one another. However, it is not as exact as the edit distance when dealing with small differences, and due to the way floating-point values are encoded can "wobble" by a factor of 2 compared to the "true" edit distance."

> "The function `relative_difference` returns the relative distance/error E between two values as defined by: > E = fabs((a - b) / min(a,b))"

> "The function `epsilon_difference` is a convenience function that returns `relative_difference(a, b) / eps` where `eps` is the machine epsilon for the result type."

> "If either of a or b is a NaN, then returns the largest representable value for T: for example for type `double`, this is `std::numeric_limits<double>::max()` which is the same as `DBL_MAX` or `1.7976931348623157e+308`."

**Key contrast with Python:** Boost's `relative_difference` normalises by `min(a,b)`, i.e. it is **not** symmetric in the same way as Python's `max(abs(a),abs(b))` normalisation, and Boost makes the NaN behaviour a *saturating sentinel* ("largest representable value") rather than a boolean false. A kernel that must return a boolean therefore has to decide which of these two contracts it wants.

### 1.3 GoogleTest — ULP-based default bounds, and the warning that the user must choose

Source: <https://google.github.io/googletest/reference/assertions.html> (accessed 2026-12-10)

> "In general, for floating-point comparison to make sense, the user needs to carefully choose the error bound."

> "GoogleTest also provides assertions that use a default error bound based on Units in the Last Place (ULPs)."

> "Verifies that the two `float` values `val1` and `val2` are approximately equal, to within 4 ULPs from each other. Infinity and the largest finite float value are considered to be one ULP apart."

> "Verifies that the two `double` values `val1` and `val2` are approximately equal, to within 4 ULPs from each other. Infinity and the largest finite double value are considered to be one ULP apart."

**Note:** the ULP model needs an explicit rule for the `±inf` / largest-finite boundary; GoogleTest states it (one ULP apart) rather than leaving it to `nextafter` behaviour.

### 1.4 Skia — a production ULP comparison and a *relative* zero test, side by side

Source (permissive BSD-3 source, read): <https://chromium.googlesource.com/skia/+/07105bbcbe9840f4e797bd914bef8a90c2cd21f9/src/core/SkPath.cpp> (accessed 2026-12-10)

> `static bool almost_equal(SkScalar compA,SkScalar compB){`
> `// The error epsilon was empirically derived; worse case round rects`
> `// with a mid point outset by 2x float epsilon in tests had an error`
> `// of 12.`
> `const int epsilon =16;`
> `if(!SkScalarIsFinite(compA)||!SkScalarIsFinite(compB)){`
> `return false;`
> `}`
> `// no need to check for small numbers because SkPath::Iter has removed degenerate values`
> `int aBits =SkFloatAs2sCompliment(compA);`
> `int bBits =SkFloatAs2sCompliment(compB);`
> `return aBits < bBits + epsilon && bBits < aBits + epsilon;`
> `}`

> `static bool approximately_zero_when_compared_to(double x,double y){`
> `return x ==0|| fabs(x)< fabs(y * FLT_EPSILON);`
> `}`

**Observations:**
- The ULP variant is implemented on the **2's-complement integer image** of the float, with a **non-finite guard that returns false** (so NaN/Inf never compare "nearly equal").
- The zero test is **scale-dependent**: it compares `x` against `y * FLT_EPSILON`, i.e. a *relative* threshold anchored on a reference magnitude `y`, with an exact-zero fast path. This is a different contract from a fixed `GEOMETRIC_EPS`.

Source (Skia public API reference): <https://api.skia.org/SkScalar_8h.html> (accessed 2026-12-10)

> "#define SK_ScalarNearlyZero(SK_Scalar1 / (1 << 12))"

> "#define SK_ScalarSinCosNearlyZero(SK_Scalar1 / (1 << 16))"

> "static bool SkScalarNearlyEqual(SkScalar x, SkScalar y, SkScalar tolerance = SK_ScalarNearlyZero)"

**Observation:** Skia keeps **separate** near-zero thresholds for the general scalar case (`1/4096`) and for sin/cos results (`1/65536`) — i.e. tolerance is per-quantity-domain, not one global constant. The tolerance is also a *call parameter with a default*, not a hard-coded constant inside the comparison.

### 1.5 Machine epsilon, as the reference point for any epsilon family

Source: <https://en.cppreference.com/w/cpp/types/numeric_limits/epsilon> (accessed 2026-12-10)

> "Returns the machine epsilon, that is, the difference between 1.0 and the next value representable by the floating-point type T. It is only meaningful if std::numeric_limits<T>::is_integer == false."

Source: <https://docs.oracle.com/cd/E19957-01/806-3568/ncg_goldberg.html> (Goldberg, "What Every Computer Scientist Should Know About Floating-Point Arithmetic"; accessed 2026-12-10)

> "Therefore the result of a floating-point calculation must often be rounded in order to fit back into its finite representation. This rounding error is the characteristic feature of floating-point computation."

> "Since rounding error is inherent in floating-point computation, it is important to have a way to measure this error."

> "If the result of a floating-point computation is 3.12 × 10-2, and the answer when computed to infinite precision is .0314, it is clear that this is in error by 2 units in the last place."

**Relevance to "scale dependence near large coordinates":** the quoted text establishes that error is measured in *units in the last place*, i.e. the absolute size of one representable step grows with the magnitude of the value. A fixed absolute epsilon that is safe at coordinates near 1.0 therefore represents a shrinking number of ULPs as coordinates grow. (The scale-dependence consequence is my own inference from the quoted definition; I did not find a vendor document that states a numeric `MAX_COORDINATE`-dependent tolerance rule.)

---

## 2. Safe float-to-integer / size conversions
*(checked_floor_to_int64, checked_ceil_to_int64, checked_floor_to_size, checked_ceil_to_size, checked_stream_size — 2^53 / MAX_SAFE_INTEGRAL, NaN/Inf, negatives, overflow, stream/size bounds)*

### 2.1 The C++ baseline is *undefined behaviour*, not a trap

Source: <https://en.cppreference.com/w/cpp/language/implicit_conversion> (accessed 2026-12-10)

> "A prvalue of floating-point type can be converted to a prvalue of any integer type. The fractional part is truncated, that is, the fractional part is discarded."

> "If the truncated value cannot fit into the destination type, the behavior is undefined (even when the destination type is unsigned, modulo arithmetic does not apply)."

Source: <https://en.cppreference.com/w/cpp/numeric/math/round> (accessed 2026-12-10)

> "If the result of `std::lround` or `std::llround` is outside the range representable by the return type, a domain error or a range error may occur."

> "If the result of the rounding is outside the range of the return type, FE_INVALID is raised and an implementation-defined value is returned."

> "If `num` is NaN, FE_INVALID is raised and an implementation-defined value is returned."

> "If `num` is ±∞, FE_INVALID is raised and an implementation-defined value is returned."

**Consequence for a checked conversion API:** `std::floor`/`std::ceil` do **not** check anything; and even `std::lround`/`std::llround` only raise a floating-point flag and return an *implementation-defined* value. A `checked_*` wrapper must therefore validate **before** converting (range + finiteness), not after.

### 2.2 Rust — saturating semantics defined for every case, including NaN

Source: <https://doc.rust-lang.org/reference/expressions/operator-expr.html> (accessed 2026-12-10)

> "Casting from a float to an integer will round the float towards zero"

> "NaN will return `0`"

> "Values larger than the maximum integer value, including `INFINITY`, will saturate to the maximum value of the integer type."

> "Values smaller than the minimum integer value, including `NEG_INFINITY`, will saturate to the minimum value of the integer type."

> `assert_eq!(std::f32::NAN as i32, 0);`
> `assert_eq!(1_000_000_000_000_000f32 as i32, 0x7fffffffi32);`
> `assert_eq!(std::f32::NEG_INFINITY as i32, -0x80000000i32);`

**Observation:** Rust chose *total* semantics (NaN→0, ±Inf→clamp). That is a silent-failure design: NaN and Inf are indistinguishable from legitimate values 0 / MAX / MIN. A `checked_*` function that wants to surface the error must reject NaN/Inf explicitly rather than inherit this.

### 2.3 Rust `num-traits` — the fallible, `Option`-returning contract

Source (permissive MIT/Apache-2.0 source, read): <https://raw.githubusercontent.com/rust-num/num-traits/master/src/cast.rs> (accessed 2026-12-10)

> "Converts the value of `self` to an `isize`. If the value cannot be represented by an `isize`, then `None` is returned."

> "Converts the value of `self` to an `i64`. If the value cannot be represented by an `i64`, then `None` is returned."

(The same doc comment pattern is repeated for `i8`, `i16`, `i32`, `u8`, `u16`, `u32`, `u64`, `usize`, `f32`, `f64`; see also the rendered API docs at <https://docs.rs/num-traits/latest/num_traits/cast/trait.ToPrimitive.html>, accessed 2026-12-10.)

**Observation:** the whole family is *uniformly* fallible — every narrowing target returns `Option`, so callers cannot accidentally use an unchecked conversion in one place and a checked one in another.

### 2.4 Boost.NumericConversion — checked conversion as an explicit, exception-throwing library

Source: <https://www.boost.org/doc/libs/latest/libs/numeric/conversion/doc/html/boost_numericconversion/improved_numeric_cast__.html> (accessed 2026-12-10)

> "The lack of preservation of range makes conversions between numeric types error prone. This is true for both implicit conversions and explicit conversions (through `static_cast`). `numeric_cast` detects loss of range when a numeric type is converted, and throws an exception if the range cannot be preserved."

> "There are several situations where conversions are unsafe: Conversions from an integral type with a wider range than the target integral type. Conversions from unsigned to signed (and vice versa) integral types. Conversions from floating point types to integral types."

> "The C++ Standard does not specify the behavior when a numeric type is assigned a value that cannot be represented by the type, except for unsigned integral types [3.9.1.4], which must obey the laws of arithmetic modulo 2n (this implies that the result will be reduced modulo the number that is one greater than the largest value that can be represented). The fact that the behavior for overflow is undefined for all conversions (except the aforementioned unsigned to unsigned) makes any code that may produce positive or negative overflows exposed to portabi…"

(the last sentence is truncated in the fetched page text)

**Observation:** Boost explicitly names *float→integral* as one of the three unsafe conversion classes, and the default overflow policy is **throw** (`bad_numeric_cast` / `negative_overflow` / `positive_overflow`), not clamp.

### 2.5 `std::in_range` — the standard's own range predicate (integer-only)

Source: <https://en.cppreference.com/w/cpp/utility/in_range> (accessed 2026-12-10)

> "Returns true if the value of t is in the range of values that can be represented in R, that is, if t can be converted to R in a value-preserving manner."

> "It is a compile-time error if either T or U is a non-integer type, a character type, or bool."

**Observation:** `std::in_range` deliberately does **not** accept floating-point sources — so a `checked_floor_to_*` cannot be built by chaining `std::floor` and `std::in_range`; the range test on the truncated/floored double must be hand-written.

### 2.6 The 2^53 / safe-integer boundary

Source: <https://developer.mozilla.org/en-US/docs/Web/JavaScript/Reference/Global_Objects/Number/MAX_SAFE_INTEGER> (accessed 2026-12-10)

> "`9007199254740991` (9,007,199,254,740,991, or ~9 quadrillion)."

> "Double precision floating point format only has 52 bits to represent the mantissa, so it can only safely represent integers between -(2 53 – 1) and 2 53 – 1."

(Superscript markup for the exponent was lost in the page-text extraction; the underlying values are 2^53 − 1 = 9007199254740991.)

Source: <https://en.cppreference.com/w/cpp/types/numeric_limits> (accessed 2026-12-10) — the double row of the limits table maps `digits` to `DBL_MANT_DIG`, `epsilon()` to `DBL_EPSILON`, `min()` to `DBL_MIN` and `denorm_min()` to `DBL_TRUE_MIN`:

> "| `double` | DBL_TRUE_MIN | DBL_MIN | -DBL_MAX | DBL_MAX | DBL_EPSILON | DBL_MANT_DIG | DBL_DIG |"

**Relevance to `MAX_SAFE_INTEGRAL`:** this is the standard place a kernel would anchor a "largest exactly-representable integer" constant; the `std::numeric_limits<double>::digits` member is the C++ way to derive it, and MDN documents the resulting human-facing bound.

### 2.7 Stream and size bounds

Source: <https://en.cppreference.com/w/cpp/io/streamoff> (accessed 2026-12-10)

> "The type std::streamoff is an implementation-defined signed integral type of sufficient size to represent the maximum possible file size supported by the operating system. Typically, this is an alias for long long."

> "A std::streamoff value constructed from -1 is also used to represent error conditions by some of the I/O library functions."

> "the difference between two std::fpos objects is a value of type std::streamoff"

Source: <https://en.cppreference.com/w/cpp/types/size_t> (accessed 2026-12-10)

> "std::size_t is the unsigned integer type of the result of the following operators: sizeof"

> "The bit width of std::size_t is not less than 16."

**Observations for `checked_stream_size` / `checked_floor_to_size`:**
- `std::streamoff` is **signed**, and `-1` is a **reserved error sentinel** — a checked conversion into a stream position type must not be allowed to produce `-1` legitimately.
- `std::size_t` is **unsigned**, so a `checked_floor_to_size` must reject negatives explicitly (there is no implicit "negative wraps" safety).
- Neither type is guaranteed to be as wide as `int64_t`/`uint64_t`, so the bound check must be against `std::numeric_limits<T>::max()` of the *target*, not against a hard-coded constant.

---

## 3. Centralized 2D geometric tolerance and limit policy

### 3.1 OpenCASCADE — a single class that centralises the whole tolerance family

Source (LGPL software; **official reference manual only**, no source read): <https://occt3d.com/dev/doc/refman/html/class_precision.html> (Open CASCADE Technology Reference Manual, `Precision` Class Reference; accessed 2026-12-10)

> "Returns the recommended precision value when checking the equality of two angles (given in radians)."

> "The tolerance of angular equality may be used to check the parallelism of two vectors"

> "The tolerance of angular equality is equal to 1.e-12. Note : The tolerance of angular equality can be used when working with scalar products or cross products since sines and angles are equivalent for small angles."

> "Returns the recommended precision value when checking coincidence of two points in real space. The tolerance of confusion is used for testing a 3D distance"

> "Two points are considered to be coincident if their distance is smaller than the tolerance of confusion."

> "A vector is considered to be null if it has a null length"

> "Returns square of Confusion. Created for speed and convenience."

> "Returns a precision value at machine epsilon level, used for low-level numerical computations and floating-point comparisons. Unlike the geometric tolerances (Confusion, Intersection, Approximation) which are application-level values for modeling operations, this value represents the fundamental limit of floating-point arithmetic precision."

> "Returns square of Computational. Created for speed and convenience when comparing squared values."

> "In order to force the intersection algorithm to continue the iteration process until a correct point is found on the tangent objects, the tolerance of intersection must be smaller than the tolerance of confusion. On the other hand, the tolerance of intersection must be large enough to minimize the time required by the process to converge to a solution. The tolerance of intersection is equal to : Precision::Confusion() / 100. (that is, 1.e-9)."

> "Returns the precision value in real space, frequently used by approximation algorithms. This function provides an acceptable level of precision for an approximation process to define adjustment limits. The tolerance of approximation is designed to ensure an acceptable computation time when performing an approximation process. That is why the tolerance of approximation is greater than the tolerance of confusion."

**Why this is the most directly relevant precedent for a "centralized tolerance policy" module:**
- One class owns **every** tolerance, and each tolerance is *named after the question it answers* (coincidence / angle / intersection / approximation / low-level computation), not after a magnitude.
- It separates **application-level geometric tolerances** from a **machine-epsilon-level computational tolerance** — exactly the `GEOMETRIC_EPS` vs `UNDERFLOW_EPS`/denormal split.
- It ships **squared variants** (`SquareConfusion`, `SquareComputational`) "for speed and convenience" — a direct precedent for a `MIN_LEN_SQ` style squared constant.
- It documents the **ordering constraints between tolerances** as design rationale (intersection < confusion < approximation), not just the numbers.
- `Precision::Angular()` is explicitly reused for **parallelism** and **perpendicularity** tests — a direct precedent for an `ANGLE_EPS`/`PARALLEL_REL_TOL` pair.

### 3.2 ezdxf — a module-level tolerance triple in a 2D DXF library

Source (permissive MIT source, read): <https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/_construct.py> (accessed 2026-12-10)

> `TOLERANCE = 1e-10`
> `RAD_ABS_TOL = 1e-15`
> `DEG_ABS_TOL = 1e-13`

> `def intersection_line_line_2d(`
> `    line1: Sequence[Vec2],`
> `    line2: Sequence[Vec2],`
> `    virtual=True,`
> `    abs_tol=TOLERANCE,`
> `) -> Optional[Vec2]:`

Source (permissive MIT source, read): <https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/_vector.py> (accessed 2026-12-10)

> `ABS_TOL = 1e-12`
> `isclose = partial(math.isclose, abs_tol=ABS_TOL)`

Source (official docs): <https://ezdxf.readthedocs.io/en/stable/math/core.html> (accessed 2026-12-10)

> "**abs_tol** – absolute tolerance for comparisons"

> "**ezdxf.math.is_point_in_polygon_2d(point: Vec2, polygon: list[Vec2], abs_tol=1e-10) → int**"

**Observations:**
- ezdxf keeps **two different absolute tolerances** in two different modules (`1e-10` for 2D construction predicates, `1e-12` for vector equality) — an example of tolerance policy that is *not* fully centralised, and of the drift risk that creates.
- It ships **separate radian and degree angular tolerances** (`RAD_ABS_TOL = 1e-15`, `DEG_ABS_TOL = 1e-13`) — a direct precedent for an `ANGLE_EPS` (radians) plus a distinct degree-domain constant, and for documenting *why* they differ (unit scale).
- `isclose` is created once via `functools.partial` over `math.isclose` with a fixed `abs_tol`, i.e. a **named, centrally-bound comparison function** rather than scattered `abs(a-b) < eps` expressions.
- Predicates expose `abs_tol` as a **keyword argument with a default**, so a caller can override per call without editing the constant.

### 3.3 Clipper2 — coordinate bounds, precision range checks, and an umbrella header

Source (permissive BSL-1.0 source, read): <https://raw.githubusercontent.com/AngusJohnson/Clipper2/main/CPP/Clipper2Lib/include/clipper2/clipper.core.h> (accessed 2026-12-10)

> `const int CLIPPER2_MAX_DEC_PRECISION = 8; // see Discussions #564`

> `static const int64_t MAX_COORD = INT64_MAX >> 2;`
> `static const int64_t MIN_COORD = -MAX_COORD;`
> `static const int64_t INVALID = INT64_MAX;`
> `const double max_coord = static_cast<double>(MAX_COORD);`
> `const double min_coord = static_cast<double>(MIN_COORD);`

> `inline void CheckPrecisionRange(int& precision, int& error_code)`
> `{`
> `  if (precision >= -CLIPPER2_MAX_DEC_PRECISION &&`
> `    precision <= CLIPPER2_MAX_DEC_PRECISION) return;`
> `  error_code |= precision_error_i; // non-fatal error`
> `  DoError(precision_error_i);      // does nothing when exceptions are disabled`
> `  precision = precision > 0 ? CLIPPER2_MAX_DEC_PRECISION : -CLIPPER2_MAX_DEC_PRECISION;`
> `}`

Source (permissive BSL-1.0 source, read): <https://raw.githubusercontent.com/AngusJohnson/Clipper2/main/CPP/Clipper2Lib/include/clipper2/clipper.h> (accessed 2026-12-10)

> `License   :  https://www.boost.org/LICENSE_1_0.txt`
> `#ifndef CLIPPER_H`
> `#define CLIPPER_H`
> `#include "clipper2/clipper.core.h"`
> `#include "clipper2/clipper.engine.h"`
> `#include "clipper2/clipper.offset.h"`
> `#include "clipper2/clipper.rectclip.h"`
> `#include "clipper2/clipper.minkowski.h"`
> `#include "clipper2/clipper.triangulation.h"`

Source (permissive BSL-1.0 source, read): <https://raw.githubusercontent.com/AngusJohnson/Clipper2/main/CPP/Clipper2Lib/include/clipper2/clipper.offset.h> (accessed 2026-12-10)

> `double miter_limit_ = 0.0;`
> `double arc_tolerance_ = 0.0;`

> `explicit ClipperOffset(double miter_limit = 2.0,`
> `  double arc_tolerance = 0.0,`
> `  bool preserve_collinear = false,`
> `  bool reverse_solution = false) :`

**Observations:**
- `MAX_COORD` is derived from the integer type, not chosen as a round decimal (`INT64_MAX >> 2`) — leaving headroom for intermediate arithmetic. `INVALID = INT64_MAX` is a reserved sentinel that must stay **outside** the valid coordinate range.
- Out-of-range precision is handled by **clamping plus a non-fatal error code**, with an explicit "does nothing when exceptions are disabled" fallback — a *policy* decision documented in code, not an abort.
- The umbrella header is a plain include list plus a license banner, with all the policy constants living in `clipper.core.h` — i.e. the umbrella header is thin, and the policy is centralised in one leaf header.
- Arc tessellation is exposed as a **per-instance parameter** (`arc_tolerance_`) with a constructor default, alongside a `miter_limit`.

### 3.4 CGAL 2D Snap Rounding — the tolerance-as-grid model

Source (GPL software; **official documentation only**, no source read): <https://doc.cgal.org/latest/Snap_rounding_2/group__PkgSnapRounding2Ref.html> (accessed 2026-12-10)

> "Snap Rounding is a well-known method for converting arbitrary-precision arrangements of segments into a fixed-precision representation. In the study of robust geometric computing, it can be classified as a finite precision approximation technique. Iterated Snap Rounding is a modification of Snap Rounding in which each vertex is at least half-the-width-of-a-pixel away from any non-incident edge. This package supports both methods."

> "pixel_size The fourth parameter denotes the pixel size `w`. The plane will be tiled with square pixels of width `w` such that the origin is the center of a pixel. `pixel_size` must have a positive value."

> "do_isr The fifth parameter determines whether to apply ISR or SR."

Source: <https://doc.cgal.org/latest/Snap_rounding_2/index.html> (accessed 2026-12-10)

> "Iterated Snap Rounding (ISR, for short) is a modification of SR in which each vertex is at least half-the-width-of-a-pixel away from any non-incident edge."

**Observation:** the policy is expressed as a **positive grid width** `w` (`pixel_size` must be positive) with a documented origin convention ("the origin is the center of a pixel"), plus a **quality/robustness trade-off flag** (`do_isr`). A `SNAP_*` bound expressed as a grid width is an alternative to a raw epsilon, and it is validated as *positive* at the API boundary.

### 3.5 Shapely / GEOS — precision grid, arc-segment counts, segment length caps

Source: <https://shapely.readthedocs.io/en/stable/reference/shapely.set_precision.html> (accessed 2026-12-10)

> "Return geometry with the precision set to a precision grid size."

> "By default, geometries use double precision coordinates (grid_size = 0)."

Source: <https://shapely.readthedocs.io/en/stable/reference/shapely.buffer.html> (accessed 2026-12-10)

> "**quad_segs** int, default 8 — Specifies the number of linear segments in a quarter circle in the approximation of circular arcs."

> "**mitre_limit** float, default 5.0"

Source: <https://shapely.readthedocs.io/en/stable/reference/shapely.segmentize.html> (accessed 2026-12-10)

> "Add vertices to line segments based on maximum segment length."

> "Additional vertices will be added to every line segment in an input geometry so that segments are no longer than the provided maximum segment length."

**Observations for `TESSELLATION_CHORD_ERROR` / `MIN_ARC_STEP_RAD`:**
- Shapely expresses arc approximation as a **segment count per quarter circle** (`quad_segs=8`), not as a chord error in model units — a discretisation bound, not a geometric error bound.
- `set_precision` explicitly documents that `grid_size = 0` means **unlimited/double precision**, i.e. the "no snapping" state is a distinguished value, not an absent parameter.
- `segmentize` bounds subdivision by **maximum segment length**, an absolute length cap — the closest published analogue of a `MIN_ARC_STEP_RAD`/chord-error pair in a 2D library.

### 3.6 OpenSCAD — arc tessellation policy with hard minimums and a floor on segment count

Source (GPL software; **official user manual only**, no source read): <https://en.wikibooks.org/wiki/OpenSCAD_User_Manual/Other_Language_Features> (accessed 2026-12-10)

> "The $fa, $fs, and $fn special variables control the number of segments used to generate an arc:"

> "$fa is the minimum angle for a line segment. Even a huge circle does not have more line segments than 360 divided by this number. The default value is 12 (i.e. 30 line segments for a full circle). The minimum allowed value is 0.01. Attempting to set a lower value causes a warning."

> "$fs is the minimum size of a line segment. The default value is 2 so very small circles have a smaller number of line segments than specified using $fa. The minimum allowed value is 0.01. Attempting to set a lower value causes a warning."

> "When $fa and $fs are used to determine the number of line segments for a circle OpenSCAD never uses fewer than 5 line segments."

**Why this matters for `MIN_ARC_STEP_RAD`:** OpenSCAD documents all three of the mechanisms a kernel needs — (a) an **angular** step bound (`$fa`, with the explicit rule "no more segments than 360/`$fa`"), (b) a **length** step bound (`$fs`), (c) a **hard floor** on the segment count ("never uses fewer than 5") so that tiny arcs never degenerate to zero segments — plus **input validation with a documented minimum allowed value (0.01) and a warning**, rather than silent acceptance.

### 3.7 Determinant-sign predicates instead of determinant epsilons

Source (permissive MIT/Apache-2.0 docs): <https://docs.rs/robust/latest/robust/> (accessed 2026-12-10)

> "orient2d — Returns a positive value if the coordinates `pa`, `pb`, and `pc` occur in counterclockwise order (`pc` lies to the **left** of the directed line defined by coordinates `pa` and `pb`). Returns a negative value if they occur in clockwise order (`pc` lies to the **right** of the directed line `pa, pb`). Returns `0` if they are **collinear**."

**Relevance to `DET_EPS` / `AREA_EPS`:** this is the published alternative to comparing a determinant against an epsilon — return the exact *sign* (positive / negative / zero) rather than thresholding the magnitude. Skia's `approximately_zero_when_compared_to` (quoted in §1.4) is the epsilon-based counterpart.

### 3.8 Coordinate bounds and drawing limits in a commercial 2D CAD system

Source (official Autodesk DXF reference): <https://help.autodesk.com/cloudhelp/2024/ENU/AutoCAD-DXF/files/GUID-A85E8E67-27CD-4C59-BE61-4DC9FADBE74A.htm> (accessed 2026-12-10)

> "| $LIMCHECK | 70 | Nonzero if limits checking is on |"

> "| $LIMMAX | 10, 20 | *XY* drawing limits upper-right corner (in WCS) |"

> "| $LIMMIN | 10, 20 | *XY* drawing limits lower-left corner (in WCS) |"

> "| $EXTMAX | 10, 20, 30 | *X*, *Y*, and *Z* drawing extents upper-right corner (in WCS) |"

> "| $EXTMIN | 10, 20, 30 | *X*, *Y*, and *Z* drawing extents lower-left corner (in WCS) |"

> "| $MAXACTVP | 70 | Sets maximum number of viewports to be regenerated |"

> "| $EXTNAMES | 290 | Controls symbol table naming: 0 = AutoCAD Release 14 compatibility. Limits names to 31 characters in length. Names can include the letters A to Z, the numerals 0 to 9, and the special characters dollar sign ($), underscore (_), and hyphen (-). 1 = AutoCAD 2000. Names can be up to 255 characters in length, and can include the letters A to Z, the numerals 0 to 9, spaces, and any special characters not used for other purposes by Microsoft Windows and AutoCAD |"

Source (official Autodesk help): <https://help.autodesk.com/view/ACD/2025/ENU/index.html?guid=GUID-6CF82FC7-E1BC-4A8C-A23D-4396E3D99632> (accessed 2026-12-10)

> "Sets an invisible rectangular boundary in the drawing area that can limit the grid display and limit clicking or entering point locations."

> "Turns on limits checking. When limits checking is on, you cannot enter points outside the grid limits. Because limits checking tests only points that you enter, portions of objects such as circles can extend outside the grid limits."

**Observations:**
- The DXF header separates **limits** (`$LIMMIN`/`$LIMMAX`, an enforced rectangle) from **extents** (`$EXTMIN`/`$EXTMAX`, a descriptive bounding box) — two different bounds with different semantics, plus an **enforcement switch** (`$LIMCHECK`).
- The documented limitation "portions of objects such as circles can extend outside the grid limits" shows that a limits check is an *input-side* gate, not a geometry clamp.
- `$MAXACTVP` is a **resource cap stored in the file header** ("maximum number of viewports to be regenerated") — a precedent for a persisted, per-document resource bound.
- `$EXTNAMES` documents **length caps on identifiers** (31 vs 255 characters), i.e. DoS-relevant input bounds are part of the format specification, not an implementation detail.

### 3.9 Undo/resource caps in a commercial 2D CAD system

Source (official Autodesk help): <https://help.autodesk.com/cloudhelp/2023/ENU/AutoCAD-Core/files/GUID-2729A466-B199-4840-B92B-4D8A38A8ADB8.htm> (accessed 2026-12-10)

> "Number of operations to undo — Reverses the specified number of preceding operations. The effect is the same as entering **u**multiple times."

> "Control — Limits or turns off UNDO."

> "None — Turns off the U and UNDO commands and discards any UNDO command information saved earlier in the editing session."

> "One — Limits UNDO to a single operation."

> "Note: UNDO has no effect on some commands and system variables, including those that open, close, or save a window or a drawing, display information, change the graphics display, regenerate the drawing, or export the drawing in a different format."

Source (official Autodesk help): <https://help.autodesk.com/view/ACD/2026/ENU/?caas=caas/documentation/ACDLT/2014/ENU/files/GUID-A28ACE3A-D8BB-4933-8FFC-3AF0F7BA0330-htm.html> (accessed 2026-12-10)

> "Displays the options used in the UNDO command."

**Observations for an `undo` cap:** AutoCAD exposes undo depth as **discrete policy states** (`None` / `One` / `All`), and explicitly documents that turning undo off **discards** the retained history ("discards any UNDO command information saved earlier in the editing session") — i.e. the resource is reclaimed, not merely hidden. The state is observable through a dedicated read-only system variable (`UNDOCTL`).

### 3.10 JSON parsing caps — the strongest published DoS-limit precedents

**Jackson (Apache-2.0), `StreamReadConstraints`** — source read: <https://raw.githubusercontent.com/FasterXML/jackson-core/2.17/src/main/java/com/fasterxml/jackson/core/StreamReadConstraints.java> (accessed 2026-12-10)

> "Currently constrained aspects, with default settings, are:"

> "Maximum Number value length: default 1000 (see DEFAULT_MAX_NUM_LEN)"

> "Maximum String value length: default 20_000_000 (see DEFAULT_MAX_STRING_LEN)"

> "Maximum Property name length: default 50_000 (see DEFAULT_MAX_NAME_LEN)"

> "Maximum Nesting depth: default 1000 (see DEFAULT_MAX_DEPTH)"

> "Maximum Document length: default unlimited (coded as -1, (see DEFAULT_MAX_DOC_LEN))"

**Go `encoding/json` (BSD-3)** — source read: <https://raw.githubusercontent.com/golang/go/master/src/encoding/json/scanner.go> (accessed 2026-12-10)

> "// This limits the max nesting depth to prevent stack overflow."
> "// This is permitted by https://tools.ietf.org/html/rfc7159#section-9"
> "const maxNestingDepth = 10000"

**simdjson (Apache-2.0)** — official docs: <https://simdjson.github.io/simdjson/md_doc_2dom.html> (accessed 2026-12-10)

> "JSON documents can be nested arbitrarily deeply (`[[[[[[ ... ]]]]]]`). The simdjson library parses such documents iteratively: however deep the document is, parsing it costs the library no stack space."

> "Code that walks the result is another matter. A recursive function applied to a document nested a thousand levels deep needs a thousand stack frames. Running out of stack is not a recoverable error: there is no exception and no error code, just a crash. A hostile input of a few kilobytes (`[[[[[[...`) is enough to cause one."

> "So decide how deeply nested a document you are willing to accept, and tell the parser. The DOM parser refuses to parse a document nested more deeply than its `max_depth`, and reports `DEPTH_ERROR`"

> "The first argument to `allocate` is a capacity to reserve up front, not a limit: passing zero is fine, and the parser still grows its buffers by itself as documents are passed to it."

> "To put a hard limit on the document size, use `parser.set_max_capacity(1024 * 1024)`."

> "The default depth limit is 1024 (`simdjson::DEFAULT_MAX_DEPTH`). Real-world JSON is rarely nested more than a handful of levels, so a limit like 30 is generous, and it keeps a recursive traversal to a few tens of kilobytes of stack."

**serde_json (MIT/Apache-2.0)** — source read: <https://raw.githubusercontent.com/serde-rs/json/master/src/de.rs> (accessed 2026-12-10)

> `remaining_depth: 128,`

> `#[cfg(feature = "unbounded_depth")]`
> `disable_recursion_limit: bool,`

**.NET `System.Text.Json`** — official docs: <https://learn.microsoft.com/en-us/dotnet/api/system.text.json.jsonserializeroptions.maxdepth> (accessed 2026-12-10)

> "Gets or sets the maximum depth allowed when serializing or deserializing JSON, with the default value of 0 indicating a maximum depth of 64."

**Observations (the reusable pattern across five independent implementations):**
- Every one of them bounds **more than one dimension**: nesting depth *and* element length *and* document size (Jackson: number length, string length, property-name length, nesting depth, document length; simdjson: depth + capacity).
- Limits are **named constants with documented defaults** (`DEFAULT_MAX_DEPTH`, `maxNestingDepth`, `remaining_depth: 128`), not magic numbers inline.
- Violations are **typed errors, not silent truncation** (`DEPTH_ERROR`; a parse error).
- Two of them explicitly document an **opt-out** for users who need more (`unbounded_depth` feature in serde_json; `set_max_capacity` / custom `max_depth` in simdjson).
- simdjson distinguishes a **reservation hint** (`allocate` capacity, "not a limit") from a **hard limit** (`set_max_capacity`) — a distinction worth copying for any "reserve vs cap" pair.
- Go's comment cites the **normative reason** the limit is permitted (RFC 7159 §9), which is the model for documenting *why* a cap exists.

---

## 4. Cross-cutting synthesis

### 4.1 What the evidence supports

1. **A single policy surface with per-question named tolerances is the industry norm, not an over-engineering.** OpenCASCADE's `Precision` class centralises coincidence / angular / intersection / approximation / machine-epsilon tolerances, ships squared variants, and documents the ordering constraints between them. ezdxf centralises a `TOLERANCE`/`RAD_ABS_TOL`/`DEG_ABS_TOL` triple; Clipper2 centralises `MAX_COORD`/`MIN_COORD`/`CLIPPER2_MAX_DEC_PRECISION` in one leaf header behind a thin umbrella header.
2. **Tolerance constants should be paired with the *question* they answer, and several of them must be squared or scaled variants.** Precedents: `SquareConfusion` / `SquareComputational` (OCCT), `RAD_ABS_TOL` vs `DEG_ABS_TOL` (ezdxf), `SK_ScalarNearlyZero` vs `SK_ScalarSinCosNearlyZero` (Skia), `MAX_COORD` vs `max_coord` (Clipper2, an `int64` and a `double` projection of the same bound).
3. **A relative tolerance alone cannot implement `is_zero`; a machine-epsilon/absolute floor is required.** Python documents the trap explicitly; Skia's `approximately_zero_when_compared_to` implements an exact-zero fast path plus a *relative* threshold anchored on a reference magnitude.
4. **A pure-relative comparison and a ULP comparison have different failure modes, and production code ships both.** Boost.Math documents that ULP distance "doesn't scale to values that are very far apart" and that relative distance "can wobble by a factor of 2"; Skia ships a ULP (`almost_equal`, epsilon 16, 2's-complement bit image) *and* an epsilon-scaled zero test in the same file.
5. **NaN/Inf must be decided explicitly at the API boundary, because every substrate makes a different choice.** Python: NaN is close to nothing; Boost: NaN yields `DBL_MAX`; Skia: non-finite ⇒ `false`; GoogleTest: ±Inf is one ULP from the largest finite value; Rust `as`: NaN ⇒ 0, ±Inf ⇒ saturate; `std::lround`: `FE_INVALID` + implementation-defined value.
6. **Float→integer conversion in C++ is UB out of range and implementation-defined through `lround`/`llround`, so `checked_*` must validate *before* converting.** The available checked precedents are: exception (`boost::numeric_cast`), `Option` (`num-traits`), and range predicate (`std::in_range`, which is integer-only and therefore cannot be chained after `floor`/`ceil`).
7. **The `2^53` boundary is the natural anchor for `MAX_SAFE_INTEGRAL`,** derived from `std::numeric_limits<double>::digits` / `DBL_MANT_DIG`; MDN states the resulting bound.
8. **Stream and size targets impose their own invariants:** `std::streamoff` is signed with `-1` reserved as an error sentinel; `std::size_t` is unsigned, so negative inputs must be rejected explicitly; neither is guaranteed to be 64-bit.
9. **Arc tessellation needs three separate controls plus a floor:** an angular step bound, a length/chord bound, and a hard minimum segment count — OpenSCAD documents all three (`$fa`, `$fs`, "never uses fewer than 5 line segments") and validates inputs with a documented minimum and a warning. Shapely exposes the count form (`quad_segs=8`) and a length form (`segmentize`); Clipper2 exposes `arc_tolerance` and `miter_limit` as per-instance parameters.
10. **Resource/DoS caps in parsers are multi-dimensional, named, documented with defaults, and fail with a typed error.** Jackson (5 constrained dimensions with named defaults), Go (`maxNestingDepth = 10000` with the RFC justification), simdjson (`max_depth` default 1024 + `set_max_capacity`), serde_json (`remaining_depth: 128` + opt-out feature), .NET (`MaxDepth`, default 0 ⇒ 64).
11. **CAD-specific resource caps are persisted in the document header, not just in code.** AutoCAD's `$LIMMIN`/`$LIMMAX`/`$LIMCHECK` (enforced limits + switch), `$EXTMIN`/`$EXTMAX` (descriptive extents), `$MAXACTVP` (a resource cap in the header), `$EXTNAMES` (identifier length caps 31/255). Undo depth is a discrete policy state whose "off" position *discards* retained history.
12. **Robust 2D kernels often replace a determinant epsilon with an exact sign predicate.** `robust::orient2d` returns positive / negative / exactly zero ("collinear") rather than thresholding a determinant; CGAL's 2D Snap Rounding replaces an epsilon with a validated **positive grid width** `pixel_size`.

### 4.2 What I could **not** verify (explicitly unresolved)

- **No published `MAX_COORDINATE` for a mainstream 2D CAD kernel as a double.** The verified coordinate-bound precedents are Clipper2's integer `MAX_COORD = INT64_MAX >> 2` and AutoCAD's *user-settable* `$LIMMIN`/`$LIMMAX`. I found no authoritative document stating a hard double-precision coordinate limit in AutoCAD, QCAD, LibreCAD, SolveSpace, or ezdxf. **Unverified.**
- **No vendor document stating a tolerance rule that scales with coordinate magnitude.** The scale-dependence argument in §1.5 is my own inference from the ULP definition, not a quoted vendor policy. **Unverified as an industry practice.**
- **No authoritative numeric values for `GEOMETRIC_EPS`, `PARALLEL_REL_TOL`, `MIN_LEN_SQ`, `DET_EPS`, `AREA_EPS`, `DENOM_EPS`, `NORMALIZATION_EPS`, `UNDERFLOW_EPS` under those names.** The nearest verified analogues are OCCT `Precision::Angular() = 1.e-12`, `Precision::Intersection() = Confusion()/100 = 1.e-9`, ezdxf `TOLERANCE = 1e-10` / `ABS_TOL = 1e-12` / `RAD_ABS_TOL = 1e-15` / `DEG_ABS_TOL = 1e-13`, Skia `SK_ScalarNearlyZero = 1/4096`. The numeric value of OCCT `Precision::Confusion()` itself (commonly cited as 1e-7) did **not** appear verbatim on the reference page I fetched; only its derived value `Confusion()/100 = 1.e-9` and the qualitative ordering statements are verified. **Partially unverified.**
- **No entity / constraint / hatch / snap count caps found in official documentation** for AutoCAD, FreeCAD Sketcher, QCAD, LibreCAD, or ezdxf. The only verified CAD-side resource caps are `$MAXACTVP` (viewports), identifier length caps (`$EXTNAMES`), undo policy states, and the JSON/parser caps in §3.10. A FreeCAD forum thread asserted "There is no limits to the number of constraints you can have other than the sketcher's performance" — that is a forum post, **not** authoritative documentation, so I am not treating it as a verified claim.
- **Clipper2's `floating_point_tolerance` and `default_arc_tolerance` namespace constants** appear in a third-party generated namespace listing (fossies.org doxygen for SAGA), but I could **not** locate them in the Clipper2 headers I fetched (`clipper.core.h`, `clipper.engine.h`, `clipper.offset.h`, `clipper.h`). **Not verified — do not rely on those values.**
- **`checked_stream_size` has no single published precedent.** The verified building blocks are `std::streamoff` (signed, `-1` sentinel), `std::size_t` (unsigned, ≥16 bits), `boost::numeric_cast`, `num-traits::ToPrimitive`, and `std::in_range` (integer-only). A combined "float → streamsize with bounds" helper is a synthesis, not an industry-standard function.
- **`std::numeric_limits<double>::digits` == 53** is implied by the cppreference table mapping it to `DBL_MANT_DIG`, but I did not fetch a page that prints the numeric value 53 for `double` verbatim. **Implicitly verified only.**
- **License note:** the `Precision` reference manual I read is hosted at `occt3d.com` (a mirror of the Open CASCADE Technology Reference Manual), not at `dev.opencascade.org`, which failed to fetch. The page identifies itself as "Open CASCADE Technology Reference Manual" / `Precision` Class Reference; the version string shown in search metadata was 8.0.2. This is official *documentation* (not source), so the copyleft rule is respected, but the host is a mirror.

---

## 5. Source list (all accessed 2026-12-10)

| # | Source | URL |
|---|---|---|
| 1 | Python `math` module (isclose, isfinite, isnormal) | https://docs.python.org/3/library/math.html |
| 2 | Boost.Math float comparison | https://www.boost.org/doc/libs/1_86_0/libs/math/doc/html/math_toolkit/float_comparison.html |
| 3 | GoogleTest assertions (ULP, EXPECT_FLOAT_EQ/DOUBLE_EQ/NEAR) | https://google.github.io/googletest/reference/assertions.html |
| 4 | Skia `SkPath.cpp` (BSD-3 source) | https://chromium.googlesource.com/skia/+/07105bbcbe9840f4e797bd914bef8a90c2cd21f9/src/core/SkPath.cpp |
| 5 | Skia `SkScalar.h` API reference | https://api.skia.org/SkScalar_8h.html |
| 6 | cppreference `std::numeric_limits::epsilon` | https://en.cppreference.com/w/cpp/types/numeric_limits/epsilon |
| 7 | cppreference `std::numeric_limits` (limits table) | https://en.cppreference.com/w/cpp/types/numeric_limits |
| 8 | Goldberg, "What Every Computer Scientist Should Know About Floating-Point Arithmetic" | https://docs.oracle.com/cd/E19957-01/806-3568/ncg_goldberg.html |
| 9 | cppreference implicit conversions (float→int UB) | https://en.cppreference.com/w/cpp/language/implicit_conversion |
| 10 | cppreference `std::round` / `std::lround` / `std::llround` | https://en.cppreference.com/w/cpp/numeric/math/round |
| 11 | Rust Reference, numeric cast (`as`) | https://doc.rust-lang.org/reference/expressions/operator-expr.html |
| 12 | Rust `num-traits` `ToPrimitive` (MIT/Apache source) | https://raw.githubusercontent.com/rust-num/num-traits/master/src/cast.rs |
| 13 | Rust `num-traits` `ToPrimitive` API docs | https://docs.rs/num-traits/latest/num_traits/cast/trait.ToPrimitive.html |
| 14 | Boost.NumericConversion `numeric_cast` | https://www.boost.org/doc/libs/latest/libs/numeric/conversion/doc/html/boost_numericconversion/improved_numeric_cast__.html |
| 15 | cppreference `std::in_range` | https://en.cppreference.com/w/cpp/utility/in_range |
| 16 | MDN `Number.MAX_SAFE_INTEGER` | https://developer.mozilla.org/en-US/docs/Web/JavaScript/Reference/Global_Objects/Number/MAX_SAFE_INTEGER |
| 17 | cppreference `std::streamoff` | https://en.cppreference.com/w/cpp/io/streamoff |
| 18 | cppreference `std::size_t` | https://en.cppreference.com/w/cpp/types/size_t |
| 19 | OpenCASCADE `Precision` Class Reference (LGPL; docs only) | https://occt3d.com/dev/doc/refman/html/class_precision.html |
| 20 | ezdxf `_construct.py` (MIT source) | https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/_construct.py |
| 21 | ezdxf `_vector.py` (MIT source) | https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/_vector.py |
| 22 | ezdxf math core docs | https://ezdxf.readthedocs.io/en/stable/math/core.html |
| 23 | Clipper2 `clipper.core.h` (BSL-1.0 source) | https://raw.githubusercontent.com/AngusJohnson/Clipper2/main/CPP/Clipper2Lib/include/clipper2/clipper.core.h |
| 24 | Clipper2 `clipper.h` umbrella header (BSL-1.0 source) | https://raw.githubusercontent.com/AngusJohnson/Clipper2/main/CPP/Clipper2Lib/include/clipper2/clipper.h |
| 25 | Clipper2 `clipper.offset.h` (BSL-1.0 source) | https://raw.githubusercontent.com/AngusJohnson/Clipper2/main/CPP/Clipper2Lib/include/clipper2/clipper.offset.h |
| 26 | CGAL 2D Snap Rounding reference manual (GPL; docs only) | https://doc.cgal.org/latest/Snap_rounding_2/group__PkgSnapRounding2Ref.html |
| 27 | CGAL 2D Snap Rounding package page (GPL; docs only) | https://doc.cgal.org/latest/Snap_rounding_2/index.html |
| 28 | Shapely `set_precision` | https://shapely.readthedocs.io/en/stable/reference/shapely.set_precision.html |
| 29 | Shapely `buffer` (quad_segs, mitre_limit) | https://shapely.readthedocs.io/en/stable/reference/shapely.buffer.html |
| 30 | Shapely `segmentize` | https://shapely.readthedocs.io/en/stable/reference/shapely.segmentize.html |
| 31 | OpenSCAD User Manual — `$fa`, `$fs`, `$fn` (GPL; docs only) | https://en.wikibooks.org/wiki/OpenSCAD_User_Manual/Other_Language_Features |
| 32 | `robust` crate docs (orient2d) | https://docs.rs/robust/latest/robust/ |
| 33 | Autodesk DXF — HEADER Section Group Codes | https://help.autodesk.com/cloudhelp/2024/ENU/AutoCAD-DXF/files/GUID-A85E8E67-27CD-4C59-BE61-4DC9FADBE74A.htm |
| 34 | Autodesk AutoCAD — LIMITS (Command) | https://help.autodesk.com/view/ACD/2025/ENU/index.html?guid=GUID-6CF82FC7-E1BC-4A8C-A23D-4396E3D99632 |
| 35 | Autodesk AutoCAD — UNDO (Command) | https://help.autodesk.com/cloudhelp/2023/ENU/AutoCAD-Core/files/GUID-2729A466-B199-4840-B92B-4D8A38A8ADB8.htm |
| 36 | Autodesk AutoCAD — UNDOCTL (System Variable) | https://help.autodesk.com/view/ACD/2026/ENU/?caas=caas/documentation/ACDLT/2014/ENU/files/GUID-A28ACE3A-D8BB-4933-8FFC-3AF0F7BA0330-htm.html |
| 37 | Jackson core `StreamReadConstraints` (Apache-2.0 source) | https://raw.githubusercontent.com/FasterXML/jackson-core/2.17/src/main/java/com/fasterxml/jackson/core/StreamReadConstraints.java |
| 38 | Go `encoding/json` `scanner.go` (BSD-3 source) | https://raw.githubusercontent.com/golang/go/master/src/encoding/json/scanner.go |
| 39 | simdjson DOM documentation | https://simdjson.github.io/simdjson/md_doc_2dom.html |
| 40 | serde_json `de.rs` (MIT/Apache-2.0 source) | https://raw.githubusercontent.com/serde-rs/json/master/src/de.rs |
| 41 | .NET `JsonSerializerOptions.MaxDepth` | https://learn.microsoft.com/en-us/dotnet/api/system.text.json.jsonserializeroptions.maxdepth |

---

*End of report. Blind research: no `nscad/` or `wiki/` file was read. Only this file was written, under `/tmp/nscad-audit/mod-policy/`.*
