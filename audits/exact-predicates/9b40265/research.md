# External Research Report: exact-predicates

Unit: exact-predicates
Report path: audits/exact-predicates/9b40265/research.md
Access date for every source in this report: 2026-12-13
Research mode: blind. No file under `nscad/` was read; `lessons.md` and `audits/` were not read.

## 0. Scope, method, and quote conventions

Research topics (as given in the task prompt):

- Adaptive Shewchuk orientation predicates (`orient2d` / exact orientation).
- `two_sum`, `two_prod`, error-free expansion, `grow` (predicate arithmetic).
- `orient_sign`, `exact_range_ok`, segment intersection via orientation (`on_closed_segment`, `segments_meet`, `same_point`, `same_value`).
- BigInt multi-precision for exact segment crossing (`cmp_abs`, `add_abs`, `mul_term`, `exact_proper_crossing`).
- Scaled parametric tolerance on segments (`param_inside`, `param_on_segment`, `param_before_start`, `param_after_end`, `same_param`, `arc_angle_tol`, `length_reaches`).

Quote conventions:

- Every claim about another system carries a source URL, a verbatim quote, and the access date (2026-12-13 for all entries).
- Quotes are verbatim. Line breaks inside a quote are collapsed to single spaces. Non-ASCII characters that occur in the source text are transliterated to ASCII (`+-` for the plus-minus sign, `*` for the middle dot, `->` for the rightwards arrow, `-` for the en dash); each such quote is marked `[ASCII transliteration]`.
- Source code was read only for permissively licensed software: Shewchuk's `predicates.c` (public domain), Google S2 Geometry (Apache-2.0), Clipper2 (Boost Software License 1.0), Geogram (BSD 3-clause). For CGAL, Open CASCADE Technology, and JTS only official user or API documentation was used; no copyleft source code was downloaded or read.
- The text layer of the Shewchuk PDF drops mathematical symbols. Only symbol-free sentences are quoted from that PDF; symbol-bearing passages are quoted from the public-domain C source or from other sources instead.

### 0.1 Source inventory

| System | Kind | Basis for use | URL |
| --- | --- | --- | --- |
| Shewchuk, CMU-CS-96-140 | Foundational paper | Public academic paper | https://graphics.stanford.edu/courses/cs268-07-winter/manuals/robust-arithmetic.pdf |
| Shewchuk, robust.html | Author page | Public web page | https://www.cs.cmu.edu/afs/cs/project/quake/public/www/robust.html |
| Shewchuk, predicates.c | Predicate source | Public domain (source read) | https://www.cs.cmu.edu/afs/cs/project/quake/public/code/predicates.c |
| Google S2 Geometry, s2predicates.h | Geometric kernel (spherical, not planar 2D) | Apache-2.0 (source read) | https://raw.githubusercontent.com/google/s2geometry/master/src/s2/s2predicates.h |
| Google S2 Geometry, s2edge_crossings.h | Geometric kernel (spherical, not planar 2D) | Apache-2.0 (source read) | https://raw.githubusercontent.com/google/s2geometry/master/src/s2/s2edge_crossings.h |
| Clipper2, clipper.core.h | 2D polygon clipping library | BSL-1.0 (source read) | https://raw.githubusercontent.com/AngusJohnson/Clipper2/main/CPP/Clipper2Lib/include/clipper2/clipper.core.h |
| Geogram, multi_precision.h | Geometric kernel | BSD 3-clause (source read) | https://raw.githubusercontent.com/BrunoLevy/geogram/main/src/lib/geogram/numerics/multi_precision.h |
| Geogram, expansion_nt.h | Geometric kernel | BSD 3-clause (source read) | https://raw.githubusercontent.com/BrunoLevy/geogram/main/src/lib/geogram/numerics/expansion_nt.h |
| Geogram, predicates.h reference | Geometric kernel | Official API documentation | https://brunolevy.github.io/geogram/predicates_8h.html |
| CGAL Kernel_23 user manual | Geometric kernel | Official documentation only | https://doc.cgal.org/latest/Kernel_23/index.html |
| CGAL orientation() reference | Geometric kernel | Official documentation only | https://doc.cgal.org/latest/Kernel_23/group__orientation__grp.html |
| CGAL do_intersect() reference | Geometric kernel | Official documentation only | https://doc.cgal.org/latest/Kernel_23/group__do__intersect__linear__grp.html |
| CGAL Number Types manual | Geometric kernel | Official documentation only | https://doc.cgal.org/latest/Number_types/index.html |
| Open CASCADE Technology, Precision class | Geometric kernel | Official documentation only | https://occt3d.com/dev/doc/refman/html/class_precision.html |
| AutoCAD ObjectARX DevGuide, Tolerances | 2D/3D CAD system | Official documentation only | https://help.autodesk.com/cloudhelp/2025/ENU/OARX-DevGuide/files/GUID-1888D166-6E65-4182-8871-F79C81054DB5.htm |
| Rhino, RhinoMath class | 2D/3D CAD system | Official API documentation only | https://mcneel.github.io/rhinocommon-api-docs/api/RhinoCommon/html/T_Rhino_RhinoMath.htm |
| Rhino, RhinoMath.ZeroTolerance field | 2D/3D CAD system | Official API documentation only | https://mcneel.github.io/rhinocommon-api-docs/api/RhinoCommon/html/F_Rhino_RhinoMath_ZeroTolerance.htm |
| JTS, LineIntersector | 2D geometry library | Official API documentation only | https://locationtech.github.io/jts/javadoc/org/locationtech/jts/algorithm/LineIntersector.html |
| JTS, RobustLineIntersector | 2D geometry library | Official API documentation only | https://locationtech.github.io/jts/javadoc/org/locationtech/jts/algorithm/RobustLineIntersector.html |
| Shapely, equals_exact | 2D geometry library | Official documentation only | https://shapely.readthedocs.io/en/2.1.1/reference/shapely.equals_exact.html |
| Attene, Indirect Predicates for Geometric Constructions | Research paper | Public arXiv HTML | https://arxiv.org/html/2105.09772v2 |
| go-geometry/predicates | General-purpose predicates library (NOT a 2D CAD kernel) | BSD-3-Clause, official package documentation | https://pkg.go.dev/github.com/go-geometry/predicates |
| onemath, Exact geometric predicates | General-purpose math library (NOT a 2D CAD kernel) | Public library documentation | https://recursiveai.org/onemath/docs/predicates/ |

Two sources in the table are general-purpose libraries, not 2D CAD systems or geometric kernels: go-geometry/predicates (Go) and onemath (C#). They are included only for behaviors for which no 2D CAD or geometric-kernel documentation was located (finite-input and exponent-range contracts, and an explicit orientation-based closed-segment classification table). This is stated at each use.

---

## 1. Adaptive orientation predicates (orient2d / exact orientation)

### 1.1 Shewchuk: adaptive precision, filter, and the determinant sign

Source: https://www.cs.cmu.edu/afs/cs/project/quake/public/www/robust.html (accessed 2026-12-13)

> "If these coordinates are expressed in single or double precision floating-point numbers, roundoff error may lead to an incorrect result when the true determinant is near zero.  In turn, this misinformation can lead an application to fail or produce incorrect results."

> "My algorithms are faster than traditional arbitrary precision libraries for two reasons.  First, I use an unusual approach to exact arithmetic, pioneered by Douglas Priest and sped by me, that has its greatest advantage over traditional techniques when manipulating numbers of relatively small complexity (a few hundred or thousand bits).  Second, the algorithms are adaptive in the sense that they do only as much work as necessary to guarantee a correct result."

Source: https://graphics.stanford.edu/courses/cs268-07-winter/manuals/robust-arithmetic.pdf (accessed 2026-12-13)

> "These robust geometric predicates are adaptive; their running time depends on the degree of uncertainty of the result, and is usually small. These algorithms work on computers whose floating-point arithmetic uses radix two and exact rounding, including machines complying with the IEEE 754 standard. The inputs to the predicates may be arbitrary single or double precision floating-point numbers."

> "In the context of determinant evaluation for computational geometry, Fortune and Van Wyk [9] suggest using a floating-point filter. An expression is evaluated approximately in hardware precision arithmetic first. Forward error analysis determines whether the approximate result can be trusted; if not, an exact result is computed."

> "The algorithms presented herein rely on the assumption that addition, subtraction, and multiplication are performed with exact rounding."

Source: https://www.cs.cmu.edu/afs/cs/project/quake/public/code/predicates.c (accessed 2026-12-13; public domain)

> "In orient2d() only, this determinant is computed adaptively, in the sense that exact arithmetic is used only to the degree it is needed to ensure that the returned value has the correct sign.  Hence, orient2d() is usually quite fast, but will run more slowly when the input points are collinear or nearly so."

> "The last three use exact arithmetic to ensure a correct answer.  The result returned is the determinant of a matrix."

Error-bound constants used by the adaptive stages:

```
REAL splitter;     /* = 2^ceiling(p / 2) + 1.  Used to split floats in half. */
REAL epsilon;                /* = 2^(-p).  Used to estimate roundoff errors. */
/* A set of coefficients used to calculate maximum roundoff errors.          */
REAL resulterrbound;
REAL ccwerrboundA, ccwerrboundB, ccwerrboundC;
```

### 1.2 Google S2: triage filter, then exact fallback with symbolic perturbation

Source: https://raw.githubusercontent.com/google/s2geometry/master/src/s2/s2predicates.h (accessed 2026-12-13; Apache-2.0)

> "This class contains various predicates that are guaranteed to produce correct, consistent results.  They are also relatively efficient.  This is achieved by computing conservative error bounds and falling back to high precision or even exact arithmetic when the result is uncertain.  Such predicates are useful in implementing robust algorithms."

> "This version of Sign returns +1 if the points are definitely CCW, -1 if they are definitely CW, and 0 if two points are identical or the result is uncertain.  Uncertain cases can be resolved, if desired, by calling ExpensiveSign."

> "This function is invoked by Sign() if the sign of the determinant is uncertain.  It always returns a non-zero result unless two of the input points are the same.  It uses a combination of multiple-precision arithmetic and symbolic perturbations to ensure that its results are always self-consistent (cf. Simulation of Simplicity, Edelsbrunner and Muecke)."

> "If \"perturb\" is false, then instead the exact sign of the unperturbed input points is returned, which can be zero even when all three points are distinct."

Dispatch code:

```
inline int Sign(const S2Point& a, const S2Point& b, const S2Point& c,
                const Vector3_d& a_cross_b) {
  int sign = TriageSign(a, b, c, a_cross_b);
  if (sign == 0) sign = ExpensiveSign(a, b, c);
  return sign;
}
```

Filter bound documented in the same header:

> "kMaxDetError is the maximum error in computing (AxB).C where all vectors are unit length."

### 1.3 CGAL: filtered kernel with exact predicates, orientation returned as an enum

Source: https://doc.cgal.org/latest/Kernel_23/index.html (accessed 2026-12-13)

> "All these 5 kernels provide exact geometric predicates."

> "Exact_predicates_inexact_constructions_kernel: provides exact geometric predicates, but geometric constructions may be inexact due to round-off errors."

> "The Filtered_kernel provides a way to apply filtering techniques to achieve a kernel with exact and efficient predicates."

> "CGAL provides predicates for the orientation of point sets (orientation(), left_turn(), right_turn(), collinear(), coplanar()), for comparing points according to some given order, especially for comparing Cartesian coordinates (e.g. lexicographically_xy_smaller()), in-circle and in-sphere tests, and predicates to compare distances."

> "In CGAL, we provide predicates in which such geometric decisions are made directly with a reference to the input points p, q, r, s, without an intermediary object like a plane."

Source: https://doc.cgal.org/latest/Kernel_23/group__orientation__grp.html (accessed 2026-12-13)

> "returns CGAL::LEFT_TURN, if r lies to the left of the oriented line l defined by p and q, returns CGAL::RIGHT_TURN if r lies to the right of l, and returns CGAL::COLLINEAR if r lies on l."

### 1.4 Geogram: PCK predicate returning a Sign, SOS mode

Source: https://brunolevy.github.io/geogram/predicates_8h.html (accessed 2026-12-13)

> "Sign GEO::PCK::orient_2d (const double *p0, const double *p1, const double *p2) Computes the orientation predicate in 2d."

> "SOSMode GEO::PCK::set_SOS_mode (SOSMode m) Sets the current mode for handling symbolic perturbations (SOS for Simulation Of Simplicity)."

### 1.5 Clipper2: integer cross-product sign instead of a floating-point determinant

Source: https://raw.githubusercontent.com/AngusJohnson/Clipper2/main/CPP/Clipper2Lib/include/clipper2/clipper.core.h (accessed 2026-12-13; BSL-1.0)

```
template <typename T>
inline int CrossProductSign(const Point<T>& pt1, const Point<T>& pt2, const Point<T>& pt3)
{
    const auto a = pt2.x - pt1.x;
    const auto b = pt3.y - pt2.y;
    const auto c = pt2.y - pt1.y;
    const auto d = pt3.x - pt2.x;

#if (defined(__clang__) || defined(__GNUC__)) && UINTPTR_MAX >= UINT64_MAX
    const auto ab = static_cast<__int128_t>(a) * static_cast<__int128_t>(b);
    const auto cd = static_cast<__int128_t>(c) * static_cast<__int128_t>(d);
    if (ab > cd) return 1;
    else if (ab < cd) return -1;
    else return 0;
#else
    const auto ab = MultiplyUInt64(std::abs(a), std::abs(b));
```

### 1.6 Indirect predicates (Attene): three computation models, fastest model that guarantees exactness

Source: https://arxiv.org/html/2105.09772v2 (accessed 2026-12-13)

> "Upon invocation, an indirect predicate determines which of its input parameters are implicit, and internally calculates \lambda and d for each of them. In our implementation we consider three computation models: floating point arithmetic (with semi-static filter), interval arithmetic (with dynamic filter), expansion arithmetic (exact). The predicate is evaluated with the fastest model which guarantees exactness."

> "As soon as one of the filters fail we stop and switch to exact arithmetic"

---

## 2. Error-free transformations: two_sum, two_prod, expansions, grow

### 2.1 Shewchuk: nonoverlapping expansions, TWO-SUM / TWO-PRODUCT, and the expansion operation set

Source: https://graphics.stanford.edu/courses/cs268-07-winter/manuals/robust-arithmetic.pdf (accessed 2026-12-13)

> "An important basic operation in all the algorithms for performing arithmetic with expansions is the addition of two p-bit values to form a nonoverlapping expansion (of length two). Two such algorithms, due to Dekker and Knuth respectively, are presented."

> "A nonoverlapping expansion is desirable because it is easy to determine its sign (take the sign of the largest component) or to produce a crude approximation of its value (take the component with largest magnitude)."

Source: https://www.cs.cmu.edu/afs/cs/project/quake/public/code/predicates.c (accessed 2026-12-13; public domain)

> "Many of the operations are broken up into two pieces, a main part that performs an approximate operation, and a \"tail\" that computes the roundoff error of that operation."

> "The operations Fast_Two_Sum(), Fast_Two_Diff(), Two_Sum(), Two_Diff(), Split(), and Two_Product() are all implemented as described in the reference."

The expansion-level operation set listed in the same file:

```
/*    grow_expansion(elen, e, b, h)                                          */
/*    grow_expansion_zeroelim(elen, e, b, h)                                 */
/*    expansion_sum(elen, e, flen, f, h)                                     */
/*    expansion_sum_zeroelim1(elen, e, flen, f, h)                           */
/*    expansion_sum_zeroelim2(elen, e, flen, f, h)                           */
/*    fast_expansion_sum(elen, e, flen, f, h)                                */
/*    fast_expansion_sum_zeroelim(elen, e, flen, f, h)                       */
/*    linear_expansion_sum(elen, e, flen, f, h)                              */
/*    linear_expansion_sum_zeroelim(elen, e, flen, f, h)                     */
/*    scale_expansion(elen, e, b, h)                                         */
```

### 2.2 Geogram: two_sum, fast_two_sum precondition, two_product, grow_expansion_zeroelim

Source: https://raw.githubusercontent.com/BrunoLevy/geogram/main/src/lib/geogram/numerics/multi_precision.h (accessed 2026-12-13; BSD 3-clause)

```
inline void two_sum(double a, double b, double& x, double& y) {
    x = a + b;
    double bvirt = x - a;
    double avirt = x - bvirt;
    double bround = b - bvirt;
    double around = a - avirt;
    y = around + bround;
}
```

> "\brief Computes the sum of two doubles into a length 2 expansion. \param[in] a first argument \param[in] b second argument \param[out] x high-magnitude component of the result \param[out] y low-magnitude component of the result \pre |\p a| > |\p b|"

> "Note: under gcc, automatic generations of fma() for a*b+c needs to be deactivated, using -ffp-contract=off, else it may break other functions such as fast_expansion_sum_zeroelim()."

> "\brief Adds a scalar to an expansion, eliminating zero components from the output expansion. \details Sets \p h = (\p e + \p b). \p e and \p h can be the same. This function is adapted from Jonathan Shewchuk's code. See the long version of his paper for details. Maintains the nonoverlapping property.  If round-to-even is used (as with IEEE 754), maintains the strongly nonoverlapping and nonadjacent properties as well."

### 2.3 onemath: expansion invariants, transformation formulas, and output-size rules

General-purpose library (not a 2D CAD kernel). Source: https://recursiveai.org/onemath/docs/predicates/ (accessed 2026-12-13)

> "An expansion is a list of doubles, sorted by increasing magnitude, nonoverlapping (the highest set bit of each component is below the lowest set bit of the next), with no zero component. The value is the exact sum; the sign is the sign of the last component; zero is the empty list."

> "`TwoSum(a,b)`: `x = a+b; bv = x-a; av = x-bv; y = (a-av)+(b-bv)`. `TwoDiff` likewise with `bv = a-x; av = x+bv; y = (a-av)+(bv-b)`."

> "`Split(a)`: `c = (2^27+1)*a; abig = c-a; hi = c-abig; lo = a-hi`. `TwoProduct(a,b)`: `x = a*b`, then with both operands split, `y = alo*blo - (((x - ahi*bhi) - alo*bhi) - ahi*blo)`. Requires |a|,|b| < 2^995 and the product's error term not to underflow." [ASCII transliteration]

> "`Sum(e,f)`: copy e, then for each component of f run Grow-Expansion (Shewchuk Alg. 3): `Q = b; for each h_i: (Q, hh) = TwoSum(Q, h_i); keep hh if nonzero`; append Q if nonzero. `Difference` adds the negated components."

> "Output sizes: `Sum`/`Difference` <= |e|+|f|; `Scale` <= 2|e|; `Product` <= 2|e||f| (the caller's buffer needs that capacity)."

### 2.4 Geogram expansion number type: exact sign as a first-class operation

Source: https://raw.githubusercontent.com/BrunoLevy/geogram/main/src/lib/geogram/numerics/expansion_nt.h (accessed 2026-12-13; BSD 3-clause)

> "\brief Expansion_nt (expansion Number Type) is used to compute the sign of polynoms exactly. \details Expansion_nt can be used like float and double. It supports three arithmetic operations (+,-,*), comparisons (>,>=,<,<=,==,!=) and exact sign computation."

---

## 3. Orientation sign and range guards (orient_sign, exact_range_ok)

### 3.1 Sign semantics (three-valued orientation results)

S2 (Apache-2.0), https://raw.githubusercontent.com/google/s2geometry/master/src/s2/s2predicates.h (accessed 2026-12-13):

> "Returns +1 if the points A, B, C are counterclockwise, -1 if the points are clockwise, and 0 if any two points are the same."

> "Sign satisfies the following conditions: (1) Sign(a,b,c) == 0 if and only if a == b, b == c, or c == a (2) Sign(b,c,a) == Sign(a,b,c) for all a,b,c (3) Sign(c,b,a) == -Sign(a,b,c) for all a,b,c"

Geogram (BSD 3-clause), https://raw.githubusercontent.com/BrunoLevy/geogram/main/src/lib/geogram/numerics/multi_precision.h (accessed 2026-12-13):

```
Sign sign() const {
    if(length() == 0) {
        return ZERO;
    }
    return geo_sgn(x_[length() - 1]);
}
```

> "\brief Gets the sign of the expansion. \return the sign of this expansion, computed exactly."

Clipper2 (BSL-1.0), https://raw.githubusercontent.com/AngusJohnson/Clipper2/main/CPP/Clipper2Lib/include/clipper2/clipper.core.h (accessed 2026-12-13):

```
inline int TriSign(int64_t x) // returns 0, 1 or -1
{
    return (x > 0) - (x < 0);
}

template<typename T>
inline int GetSign(const T& val)
{
    if (!val) return 0;
    return (val > 0) ? 1 : -1;
}
```

CGAL, https://doc.cgal.org/latest/Kernel_23/group__orientation__grp.html (accessed 2026-12-13):

> "returns CGAL::LEFT_TURN if u and v form a left turn, returns CGAL::RIGHT_TURN if u and v form a right turn, and returns CGAL::COLLINEAR if u and v are collinear."

### 3.2 Range, overflow, and underflow guards (exact_range_ok)

Shewchuk, https://graphics.stanford.edu/courses/cs268-07-winter/manuals/robust-arithmetic.pdf (accessed 2026-12-13):

> "This report does not address issues of overflow and underflow"

(The remainder of that sentence states an exponent range and is not legible in the PDF text layer; it is not quoted here.)

Shewchuk, https://www.cs.cmu.edu/afs/cs/project/quake/public/www/robust.html (accessed 2026-12-13):

> "Warning: This code will not work correctly on a processor that uses extended precision internal floating-point registers, such as the Intel 80486 and Pentium, unless the processor is configured to round internally to double precision."

S2, https://raw.githubusercontent.com/google/s2geometry/master/src/s2/s2predicates.h (accessed 2026-12-13; Apache-2.0):

> "REQUIRES: |a|^2 <= 2 and |b|^2 <= 2"

Geogram, https://raw.githubusercontent.com/BrunoLevy/geogram/main/src/lib/geogram/numerics/multi_precision.h (accessed 2026-12-13; BSD 3-clause):

> "\note Does not check for overflows/underflows"

Clipper2, https://raw.githubusercontent.com/AngusJohnson/Clipper2/main/CPP/Clipper2Lib/include/clipper2/clipper.core.h (accessed 2026-12-13; BSL-1.0):

```
static const int64_t MAX_COORD = INT64_MAX >> 2;
static const int64_t MIN_COORD = -MAX_COORD;
static const int64_t INVALID = INT64_MAX;
```

```
if ((r.left * scale_x) < min_coord ||
    (r.right * scale_x) > max_coord ||
    (r.top * scale_y) < min_coord ||
    (r.bottom * scale_y) > max_coord)
{
    error_code |= range_error_i;
    DoError(range_error_i);
    return result; // empty path
}
```

```
inline void CheckPrecisionRange(int& precision, int& error_code)
{
    if (precision >= -CLIPPER2_MAX_DEC_PRECISION &&
      precision <= CLIPPER2_MAX_DEC_PRECISION) return;
    error_code |= precision_error_i; // non-fatal error
    DoError(precision_error_i);      // does nothing when exceptions are disabled
    precision = precision > 0 ? CLIPPER2_MAX_DEC_PRECISION : -CLIPPER2_MAX_DEC_PRECISION;
}
```

CGAL, https://doc.cgal.org/latest/Number_types/index.html (accessed 2026-12-13):

> "With floating point arithmetic, roundoff errors may cause the answer of the check to be `false`. With the built-in integer types overflow might occur."

General-purpose library (not a 2D CAD kernel): go-geometry/predicates, https://pkg.go.dev/github.com/go-geometry/predicates (accessed 2026-12-13):

> "Floating-point expansions are exact only while nothing overflows or underflows. Each predicate therefore checks that every nonzero coordinate lies in a range that depends on the degree of its determinant:"

> "Orient2D  [2^-400, 2^480]"

> "Inputs outside the range are still answered exactly, by a slower big-integer evaluation. NaN and +-Inf yield NaN." [ASCII transliteration]

General-purpose library (not a 2D CAD kernel): onemath, https://recursiveai.org/onemath/docs/predicates/ (accessed 2026-12-13):

> "Exactness is guaranteed when each coordinate is 0 or has magnitude in [2^-140, 2^200]. The determinants have degree at most 5 (in-sphere), so every product then stays within [2^-960, 2^1005]: nothing overflows and the error term of no product underflows."

> "Out-of-range input may throw. Outside that range a call that needs the exact path throws `ArgumentOutOfRangeException`; its `ParamName` is the coordinate parameter of the method that was called (`cx`, `dz`, ...)."

---

## 4. Segment intersection via orientation (on_closed_segment, segments_meet, same_point, same_value)

### 4.1 onemath: orientation-based classification of closed segments

General-purpose library (not a 2D CAD kernel). Source: https://recursiveai.org/onemath/docs/predicates/ (accessed 2026-12-13)

> "With `o1 = Orient2D(a,b,c)`, `o2 = Orient2D(a,b,d)`, `o3 = Orient2D(c,d,a)`, `o4 = Orient2D(c,d,b)`:"

> "1.   A segment with equal endpoints is a point; point-point is `Touching` if equal else `Disjoint`; point-segment is `Touching` if collinear and inside the segment's bounding box, else `Disjoint`."

> "2.   `Disjoint` if `o1*o2 > 0` or `o3*o4 > 0`." [ASCII transliteration]

> "3.   If `o1 = o2 = 0` (collinear): order each segment's endpoints lexicographically (x, then y, the order along the line), take the larger lower end and smaller upper end: `CollinearOverlap` if lower < upper, `Touching` if equal, else `Disjoint`."

> "4.   `Proper` if `o1*o2 < 0` and `o3*o4 < 0`; otherwise `Touching`." [ASCII transliteration]

> "`SegmentPredicates.Classify(a, b, c, d)` | relation of closed segments ab and cd: `Disjoint`, `Proper`, `Touching`, `CollinearOverlap`."

### 4.2 Google S2: CrossingSign, degenerate edges, shared vertices

Source: https://raw.githubusercontent.com/google/s2geometry/master/src/s2/s2edge_crossings.h (accessed 2026-12-13; Apache-2.0)

> "This function determines whether the edge AB intersects the edge CD. Returns +1 if AB crosses CD at a point that is interior to both edges. Returns  0 if any two vertices from different edges are the same. Returns -1 otherwise."

> "Note that if an edge is degenerate (A == B or C == D), the return value is 0 if two vertices from different edges are the same and -1 otherwise."

> "(1) CrossingSign(b,a,c,d) == CrossingSign(a,b,c,d) (2) CrossingSign(c,d,a,b) == CrossingSign(a,b,c,d) (3) CrossingSign(a,b,c,d) == 0 if a==c, a==d, b==c, b==d (3) CrossingSign(a,b,c,d) <= 0 if a==b or c==d (see above)"

> "This function implements an exact, consistent perturbation model such that no three points are ever considered to be collinear.  This means that even if you have 4 points A, B, C, D that lie exactly in a line (say, around the equator), C and D will be treated as being slightly to one side or the other of AB.  This is done in a way such that the results are always consistent (see s2pred::Sign)."

> "A convenience function that calls CrossingSign() to handle cases where all four vertices are distinct, and VertexCrossing() to handle cases where two or more vertices are the same.  This defines a crossing function such that point-in-polygon containment tests can be implemented by simply counting edge crossings."

> "It is an error to call this method with 4 distinct vertices."

### 4.3 JTS: three intersection outcomes and the proper-intersection test

Source: https://locationtech.github.io/jts/javadoc/org/locationtech/jts/algorithm/LineIntersector.html (accessed 2026-12-13)

> "NO_INTERSECTION - the segments do not intersect"

> "POINT_INTERSECTION - the segments intersect in a single point"

> "COLLINEAR_INTERSECTION - the segments are collinear and they intersect in a line segment"

> "For segments which intersect in a single point, the point may be either an endpoint or in the interior of each segment. If the point lies in the interior of both segments, this is termed a _proper intersection_. The method isProper() test for this situation."

> "The intersection point(s) may be computed in a precise or non-precise manner. Computing an intersection point precisely involves rounding it via a supplied PrecisionModel."

> "LineIntersectors do not perform an initial envelope intersection test to determine if the segments are disjoint."

Source: https://locationtech.github.io/jts/javadoc/org/locationtech/jts/algorithm/RobustLineIntersector.html (accessed 2026-12-13)

> "A robust version of LineIntersector."

> "Compute the intersection of a point p and the line p1-p2. This function computes the boolean value of the hasIntersection test. The actual value of the intersection (if there is one) is equal to the value of p."

### 4.4 Clipper2: parametric segment test with inclusive and exclusive variants, parallel rejection

Source: https://raw.githubusercontent.com/AngusJohnson/Clipper2/main/CPP/Clipper2Lib/include/clipper2/clipper.core.h (accessed 2026-12-13; BSL-1.0)

```
inline bool SegmentsIntersect(const Point64& seg1a, const Point64& seg1b,
    const Point64& seg2a, const Point64& seg2b, bool inclusive = false)
{
    double dy1 = static_cast<double>(seg1b.y - seg1a.y);
    double dx1 = static_cast<double>(seg1b.x - seg1a.x);
    double dy2 = static_cast<double>(seg2b.y - seg2a.y);
    double dx2 = static_cast<double>(seg2b.x - seg2a.x);
    double cp = dy1 * dx2 - dy2 * dx1;
    if (cp == 0) return false; // ie parallel segments

    if (inclusive)
    {
      //result **includes** segments that touch at an end point
      double t = ((seg1a.x - seg2a.x) * dy2 - (seg1a.y - seg2a.y) * dx2);
      if (t == 0) return true;
      if (t > 0)
      {
        if (cp < 0 || t > cp) return false;
      }
      else if (cp > 0 || t < cp) return false; // false when t more neg. than cp

      t = ((seg1a.x - seg2a.x) * dy1 - (seg1a.y - seg2a.y) * dx1);
      if (t == 0) return true;
      if (t > 0)  return (cp > 0 && t <= cp);
      else return (cp < 0 && t >= cp);        // true when t less neg. than cp
    }
    else
    {
      //result **excludes** segments that touch at an end point
      double t = ((seg1a.x - seg2a.x) * dy2 - (seg1a.y - seg2a.y) * dx2);
      if (t == 0) return false;
      if (t > 0)
      {
        if (cp < 0 || t >= cp) return false;
      }
      else if (cp > 0 || t <= cp ) return false; // false when t more neg. than cp

      t = ((seg1a.x - seg2a.x) * dy1 - (seg1a.y - seg2a.y) * dx1);
      if (t == 0) return false;
      if (t > 0)  return (cp > 0 && t < cp);
      else return (cp < 0 && t > cp);
    }
}
```

Point-on-boundary detection through the same sign function:

```
enum class PointInPolygonResult { IsOn, IsInside, IsOutside };
```

```
int d = CrossProductSign(*prev, *curr, pt);
if (d == 0) return PointInPolygonResult::IsOn;
```

### 4.5 CGAL: definition of intersection for closed objects

Source: https://doc.cgal.org/latest/Kernel_23/group__do__intersect__linear__grp.html (accessed 2026-12-13)

> "Two objects obj1 and obj2 intersect if there is a point p that is part of both obj1 and obj2. The intersection region of those two objects is defined as the set of all points p that are part of both obj1 and obj2. Note that for objects like triangles and polygons that enclose a bounded region, this region is part of the object."

### 4.6 Point and value sameness (same_point, same_value)

AutoCAD, https://help.autodesk.com/cloudhelp/2025/ENU/OARX-DevGuide/files/GUID-1888D166-6E65-4182-8871-F79C81054DB5.htm (accessed 2026-12-13):

> "Two points, p1 and p2, are equal if (p1 - p2).length() <= equalPoint"

> "Two vectors, v1 and v2, are equal if (v1 - v2).length() <= equalVector"

Open CASCADE Technology, https://occt3d.com/dev/doc/refman/html/class_precision.html (accessed 2026-12-13):

> "Two points are considered to be coincident if their distance is smaller than the tolerance of confusion."

Rhino, https://mcneel.github.io/rhinocommon-api-docs/api/RhinoCommon/html/F_Rhino_RhinoMath_ZeroTolerance.htm (accessed 2026-12-13):

> "Gets Rhino's Zero Tolerance constant, which is 2^-32. In cases when an absolute \"zero\" tolerance is required to compare model space coordinates, ZeroTolerance is used."

Rhino, https://mcneel.github.io/rhinocommon-api-docs/api/RhinoCommon/html/T_Rhino_RhinoMath.htm (accessed 2026-12-13):

> "Represents a default value that is used when comparing square roots. This value is several orders of magnitude larger than ZeroTolerance."

Shapely, https://shapely.readthedocs.io/en/2.1.1/reference/shapely.equals_exact.html (accessed 2026-12-13):

> "This method uses exact coordinate equality, which requires coordinates to be equal (within specified tolerance) and in the same order for all components (vertices, rings, or parts) of a geometry."

> "tolerance float or array_like (default: 0.) The tolerance to use in the comparison."

Clipper2, https://raw.githubusercontent.com/AngusJohnson/Clipper2/main/CPP/Clipper2Lib/include/clipper2/clipper.core.h (accessed 2026-12-13; BSL-1.0) - exact integer coordinate comparison:

```
if (curr->y == pt.y)
{
  if (curr->x == pt.x ||
    (curr->y == prev->y &&
      ((pt.x < prev->x) != (pt.x < curr->x))))
        return PointInPolygonResult::IsOn;
```

---

## 5. BigInt / multi-precision for exact segment crossing (cmp_abs, add_abs, mul_term, exact_proper_crossing)

### 5.1 Clipper2: 128-bit products, magnitude comparison with separate sign handling

Source: https://raw.githubusercontent.com/AngusJohnson/Clipper2/main/CPP/Clipper2Lib/include/clipper2/clipper.core.h (accessed 2026-12-13; BSL-1.0)

```
inline UInt128Struct MultiplyUInt64(uint64_t a, uint64_t b) // #834, #835
{
    // note to self - lamba expressions follow
    const auto lo = [](uint64_t x) { return x & 0xFFFFFFFF; };
    const auto hi = [](uint64_t x) { return x >> 32; };

    const uint64_t x1 = lo(a) * lo(b);
    const uint64_t x2 = hi(a) * lo(b) + hi(x1);
    const uint64_t x3 = lo(a) * hi(b) + lo(x2);
    return { uint64_t(lo(x3) << 32 | lo(x1)), uint64_t(hi(a) * hi(b) + hi(x2) + hi(x3)) };
}

// returns true if (and only if) a * b == c * d
inline bool ProductsAreEqual(int64_t a, int64_t b, int64_t c, int64_t d)
{
#if (defined(__clang__) || defined(__GNUC__)) && UINTPTR_MAX >= UINT64_MAX
    const auto ab = static_cast<__int128_t>(a) * static_cast<__int128_t>(b);
    const auto cd = static_cast<__int128_t>(c) * static_cast<__int128_t>(d);
    return ab == cd;
#else
    // nb: unsigned values needed for calculating overflow carry
    const auto abs_a = static_cast<uint64_t>(std::abs(a));
    const auto abs_b = static_cast<uint64_t>(std::abs(b));
    const auto abs_c = static_cast<uint64_t>(std::abs(c));
    const auto abs_d = static_cast<uint64_t>(std::abs(d));

    const auto ab = MultiplyUInt64(abs_a, abs_b);
    const auto cd = MultiplyUInt64(abs_c, abs_d);

    // nb: it's important to differentiate 0 values here from other values
    const auto sign_ab = TriSign(a) * TriSign(b);
    const auto sign_cd = TriSign(c) * TriSign(d);

    return ab == cd && sign_ab == sign_cd;
#endif
}
```

### 5.2 CGAL: arbitrary-precision integer, rational, and multi-precision float types plus interval filtering

Source: https://doc.cgal.org/latest/Number_types/index.html (accessed 2026-12-13)

> "CGAL provides several number types that can be used for exact computation."

> "The file CGAL/Gmpz.h provides the class Gmpz, a wrapper class for the arbitrary-precision integer type mpz_t, which is compliant with the CGAL number type requirements. The file CGAL/Gmpq.h provides the class Gmpq, a wrapper class for the arbitrary-precision rational type mpq_t, which is compliant with the CGAL number type requirements."

> "The file CGAL/Gmpzf.h provides the class Gmpzf, an exact arbitrary-precision floating-point type. Hence, It does not support operators like / to guarantee exactness of the operations."

> "The number type MP_Float is able to represent multi-precision floating point values, a generalization of integers scaled by a (potentially negative) power of 2."

> "A number type for doing interval arithmetic, Interval_nt, is provided. This number type helps in doing arithmetic filtering in many places such as Filtered_predicate."

> "The templated number type Lazy_exact_nt<NT> is able to represent any number that NT is able to represent, but because it first tries to use an approximate value to perform computations it can be faster than NT."

### 5.3 Google S2: multi-precision arithmetic combined with symbolic perturbation

Source: https://raw.githubusercontent.com/google/s2geometry/master/src/s2/s2predicates.h (accessed 2026-12-13; Apache-2.0)

> "It uses a combination of multiple-precision arithmetic and symbolic perturbations to ensure that its results are always self-consistent (cf. Simulation of Simplicity, Edelsbrunner and Muecke)."

### 5.4 Geogram: exact sign of expansions and of rational fractions

Source: https://raw.githubusercontent.com/BrunoLevy/geogram/main/src/lib/geogram/numerics/multi_precision.h (accessed 2026-12-13; BSD 3-clause)

> "\brief Gets the sign of the expansion. \return the sign of this expansion, computed exactly."

Source: https://brunolevy.github.io/geogram/namespaceGEO.html (accessed 2026-12-13)

> "rationalg (generic rational) is used to compute the sign of rational fractions exactly."

> "Expansion_nt (expansion Number Type) is used to compute the sign of polynoms exactly."

### 5.5 Big-integer fallbacks outside the expansion-safe exponent range

General-purpose library (not a 2D CAD kernel): go-geometry/predicates, https://pkg.go.dev/github.com/go-geometry/predicates (accessed 2026-12-13):

> "Coordinates outside the range in which floating-point expansions cannot overflow or underflow (see the package documentation) are answered by an exact big-integer evaluation. NaN or +-Inf gives NaN." [ASCII transliteration]

> "OrientN, InSphereN | exact orientation and in-sphere tests in any dimension 1 <= d <= 16: floating-point expansion determinants up to order 8, big-integer elimination above" [ASCII transliteration]

### 5.6 BigInteger as the exactness oracle in test suites

General-purpose library (not a 2D CAD kernel): onemath, https://recursiveai.org/onemath/docs/predicates/ (accessed 2026-12-13):

> "tests/OneMath.Tests/PredicateTests.cs compares every predicate with exact BigInteger evaluation (inputs scaled by 2^1074 so each double is an integer) on random, small-integer, wide-exponent, large-offset, and near-degenerate sets"

General-purpose library (not a 2D CAD kernel): go-geometry/predicates, https://pkg.go.dev/github.com/go-geometry/predicates (accessed 2026-12-13):

> "Every predicate's sign is compared with a math/big rational evaluation on random, near-degenerate (rounded onto a line, circle, plane or sphere, then nudged by a few ulps), exactly degenerate (collinear and coplanar lattices, Pythagorean circles and spheres, repeated points under inexact translations), Shewchuk's tilted grid, and huge / tiny / mixed-magnitude inputs: zero mismatches."

### 5.7 Indirect predicates: expansions instead of lazy exact intermediate representations

Source: https://arxiv.org/html/2105.09772v2 (accessed 2026-12-13)

> "This makes it possible to keep track of the floating point approximation, and thus to exploit efficient filters and expansion arithmetic to exactly resolve the predicate with minimal overhead with respect to a naive floating point implementation."

---

## 6. Scaled parametric tolerance on segments (param_inside, param_on_segment, param_before_start, param_after_end, same_param, arc_angle_tol, length_reaches)

### 6.1 Open CASCADE Technology: real-space tolerances converted to parametric space by a tangent-length factor

Source: https://occt3d.com/dev/doc/refman/html/class_precision.html (accessed 2026-12-13)

> "Convert a real space precision to a parametric space precision. <T> is the mean value of the length of the tangent of the curve or the surface."

> "Returns a precision value in parametric space, which may be used by intersection algorithms, to decide that a solution is reached. The purpose of this function is to provide an acceptable level of precision in parametric space, for an intersection process to define the adjustment limits. The parametric tolerance of intersection is designed to give a mean value in relation with the dimension of the curve or the surface. It considers that a variation of parameter equal to 1. along a curve (or an isoparametric curve of a surface) generates a segment whose length is equal to 100. (default value), or T."

> "Returns the recommended precision value when checking coincidence of two points in real space. The tolerance of confusion is used for testing a 3D distance"

> "Returns the recommended precision value when checking the equality of two angles (given in radians)."

> "Returns a precision value at machine epsilon level, used for low-level numerical computations and floating-point comparisons. Unlike the geometric tolerances (Confusion, Intersection, Approximation) which are application-level values for modeling operations, this value represents the fundamental limit of floating-point arithmetic precision."

> "The tolerance of intersection is designed to ensure that a point computed by an iterative algorithm as the intersection between two curves is indeed on the intersection. It is obvious that two tangent curves are close to each other, on a large distance."

> "Returns a big number that can be considered as infinite. Use -Infinite() for a negative big number."

> "Returns True if R may be considered as an infinite number."

### 6.2 AutoCAD: point and vector tolerances, parallelism by normalized difference, and a diameter-scaled caveat

Source: https://help.autodesk.com/cloudhelp/2025/ENU/OARX-DevGuide/files/GUID-1888D166-6E65-4182-8871-F79C81054DB5.htm (accessed 2026-12-13)

> "Many methods accept a tolerance value as one of their parameters. This value is of the AcGeTol class and always has a default value, as defined in AcGeContext::gTol. Functions such as isClosed() and isPlanar() calculate whether the start points and endpoints are within the defined tolerance before returning a Boolean value."

> "Two vectors, v1 and v2, are parallel if (v1/v1.length() - v2/v2.length()).length() < equalVector OR (v1/v1.length() + v2/v2.length()).length() < equalVector"

> "Two vectors, v1 and v2, are perpendicular if abs((v1.dotProduct(v2))/(v1.length()*v2.length())) <= equalVector"

> "Two lines or rays are parallel (perpendicular) if their directional vectors are parallel (perpendicular)"

> "Two lines are equal if the points at parameter 0 are equal and their directions are equal"

> "Note: These rules mean that two lines are close to each other as point sets in the part of the modeling space of diameter diam only if the tolerance equalVector is set tighter than equalPoint/diam."

### 6.3 Rhino: absolute zero tolerance, angle tolerance, and validity of doubles

Source: https://mcneel.github.io/rhinocommon-api-docs/api/RhinoCommon/html/T_Rhino_RhinoMath.htm (accessed 2026-12-13)

> "Represents the default angle tolerance, used when no other values are provided. This is one degree, expressed in radians."

> "Represents a default value that is used when comparing square roots. This value is several orders of magnitude larger than ZeroTolerance."

> "Determines whether a Double value is valid within the RhinoCommon context. Rhino does not use Double.NaN by convention, so this test evaluates to true if: x is not equal to RhinoMath.UnsetValue System.Double.IsNaN(x) evaluates to false System.Double.IsInfinity(x) evaluates to false"

Source: https://mcneel.github.io/rhinocommon-api-docs/api/RhinoCommon/html/F_Rhino_RhinoMath_ZeroTolerance.htm (accessed 2026-12-13)

> "Gets Rhino's Zero Tolerance constant, which is 2^-32. In cases when an absolute \"zero\" tolerance is required to compare model space coordinates, ZeroTolerance is used."

### 6.4 Google S2: guaranteed error bound for a computed intersection point

Source: https://raw.githubusercontent.com/google/s2geometry/master/src/s2/s2edge_crossings.h (accessed 2026-12-13; Apache-2.0)

> "Given two edges AB and CD such that CrossingSign(A, B, C, D) > 0, returns their intersection point."

> "The returned intersection point X is guaranteed to be very close to the true intersection point of AB and CD, even if the edges intersect at a very small angle.  See \"kIntersectionError\" below for details."

> "kIntersectionError is an upper bound on the distance from the intersection point returned by GetIntersection() to the true intersection point."

```
constexpr S1Angle kIntersectionError = S1Angle::Radians(8 * s2pred::DBL_ERR);
```

### 6.5 Clipper2: parametric tests and clamping of the parameter to the closed interval

Source: https://raw.githubusercontent.com/AngusJohnson/Clipper2/main/CPP/Clipper2Lib/include/clipper2/clipper.core.h (accessed 2026-12-13; BSL-1.0)

```
double det = dy1 * dx2 - dy2 * dx1;
if (det == 0.0) return false;
double t = ((ln1a.x - ln2a.x) * dy2 - (ln1a.y - ln2a.y) * dx2) / det;
if (t <= 0.0) ip = ln1a;
else if (t >= 1.0) ip = ln1b;
else
{
    ip.x = static_cast<T>(ln1a.x + t * dx1);
    ip.y = static_cast<T>(ln1a.y + t * dy1);
```

```
double q =
  (static_cast<double>(offPt.x - seg1.x) * dx +
    static_cast<double>(offPt.y - seg1.y) * dy) /
  (Sqr(dx) + Sqr(dy));
if (q < 0) q = 0; else if (q > 1) q = 1;
```

The inclusive and exclusive parametric branches of `SegmentsIntersect` are quoted in full in section 4.4.

### 6.6 Shapely: tolerance parameter on a structural equality test

Source: https://shapely.readthedocs.io/en/2.1.1/reference/shapely.equals_exact.html (accessed 2026-12-13)

> "Return True if the geometries are structurally equivalent within a given tolerance."

> "tolerance float or array_like (default: 0.) The tolerance to use in the comparison."

---

## 7. Edge and error case matrix

Each row states documented behavior in another system, with its source. No evaluation is attached.

| Case | System | Documented behavior | Source (accessed 2026-12-13) |
| --- | --- | --- | --- |
| NaN input | onemath (general-purpose) | "Every coordinate must be finite. NaN or +-Inf throws ArgumentOutOfRangeException." [ASCII transliteration] | https://recursiveai.org/onemath/docs/predicates/ |
| NaN / infinity input | go-geometry/predicates (general-purpose) | "NaN or +-Inf gives NaN." and "NaN/+-Inf are refused with ErrNotFinite." [ASCII transliteration] | https://pkg.go.dev/github.com/go-geometry/predicates |
| NaN / infinity input | Rhino | "Rhino does not use Double.NaN by convention"; IsValidDouble is true only if the value is not UnsetValue, not NaN, and not infinite | https://mcneel.github.io/rhinocommon-api-docs/api/RhinoCommon/html/T_Rhino_RhinoMath.htm |
| Infinity sentinel | Open CASCADE Technology | "Returns a big number that can be considered as infinite." and "Returns True if R may be considered as an infinite number." | https://occt3d.com/dev/doc/refman/html/class_precision.html |
| Identical points | Google S2 | "Returns +1 if the points A, B, C are counterclockwise, -1 if the points are clockwise, and 0 if any two points are the same." | https://raw.githubusercontent.com/google/s2geometry/master/src/s2/s2predicates.h |
| Identical points (perturbation off) | Google S2 | "If \"perturb\" is false, then instead the exact sign of the unperturbed input points is returned, which can be zero even when all three points are distinct." | https://raw.githubusercontent.com/google/s2geometry/master/src/s2/s2predicates.h |
| Zero-length (degenerate) segment | Google S2 | "Note that if an edge is degenerate (A == B or C == D), the return value is 0 if two vertices from different edges are the same and -1 otherwise." | https://raw.githubusercontent.com/google/s2geometry/master/src/s2/s2edge_crossings.h |
| Zero-length (degenerate) segment | onemath (general-purpose) | "A segment with equal endpoints is a point; point-point is Touching if equal else Disjoint" | https://recursiveai.org/onemath/docs/predicates/ |
| Shared vertex between two edges | Google S2 | "Returns  0 if any two vertices from different edges are the same."; VertexCrossing handles these cases; "It is an error to call this method with 4 distinct vertices." | https://raw.githubusercontent.com/google/s2geometry/master/src/s2/s2edge_crossings.h |
| Collinear / parallel segments | Clipper2 | "if (cp == 0) return false; // ie parallel segments" | https://raw.githubusercontent.com/AngusJohnson/Clipper2/main/CPP/Clipper2Lib/include/clipper2/clipper.core.h |
| Collinear segments | JTS | "COLLINEAR_INTERSECTION - the segments are collinear and they intersect in a line segment" | https://locationtech.github.io/jts/javadoc/org/locationtech/jts/algorithm/LineIntersector.html |
| Collinear segments | onemath (general-purpose) | lexicographic endpoint ordering, then CollinearOverlap / Touching / Disjoint | https://recursiveai.org/onemath/docs/predicates/ |
| Endpoint touching | Clipper2 | separate `inclusive` and exclusive branches; "result **includes** segments that touch at an end point" vs "result **excludes** segments that touch at an end point" | https://raw.githubusercontent.com/AngusJohnson/Clipper2/main/CPP/Clipper2Lib/include/clipper2/clipper.core.h |
| Endpoint touching | JTS | "If the point lies in the interior of both segments, this is termed a proper intersection." | https://locationtech.github.io/jts/javadoc/org/locationtech/jts/algorithm/LineIntersector.html |
| Collinear degeneracy under exact predicates | Google S2 | "This function implements an exact, consistent perturbation model such that no three points are ever considered to be collinear." | https://raw.githubusercontent.com/google/s2geometry/master/src/s2/s2edge_crossings.h |
| Tangent / near-degenerate curves | Open CASCADE Technology | "It is obvious that two tangent curves are close to each other, on a large distance." | https://occt3d.com/dev/doc/refman/html/class_precision.html |
| Very small crossing angle | Google S2 | "The returned intersection point X is guaranteed to be very close to the true intersection point of AB and CD, even if the edges intersect at a very small angle." | https://raw.githubusercontent.com/google/s2geometry/master/src/s2/s2edge_crossings.h |
| Range overflow | Clipper2 | "static const int64_t MAX_COORD = INT64_MAX >> 2;" with `range_error_i` reported and an empty result returned | https://raw.githubusercontent.com/AngusJohnson/Clipper2/main/CPP/Clipper2Lib/include/clipper2/clipper.core.h |
| Range overflow | go-geometry/predicates (general-purpose) | per-predicate exponent range check; out-of-range inputs answered by big-integer evaluation | https://pkg.go.dev/github.com/go-geometry/predicates |
| Range overflow | onemath (general-purpose) | exactness range [2^-140, 2^200]; out-of-range calls that need the exact path throw | https://recursiveai.org/onemath/docs/predicates/ |
| Range overflow | CGAL | "With the built-in integer types overflow might occur." | https://doc.cgal.org/latest/Number_types/index.html |
| Underflow / overflow in predicate arithmetic | Shewchuk | "This report does not address issues of overflow and underflow" | https://graphics.stanford.edu/courses/cs268-07-winter/manuals/robust-arithmetic.pdf |
| Underflow / overflow in expansion scaling | Geogram | "\note Does not check for overflows/underflows" | https://raw.githubusercontent.com/BrunoLevy/geogram/main/src/lib/geogram/numerics/multi_precision.h |
| Fused multiply-add contraction | Geogram | "Note: under gcc, automatic generations of fma() for a*b+c needs to be deactivated, using -ffp-contract=off" | https://raw.githubusercontent.com/BrunoLevy/geogram/main/src/lib/geogram/numerics/multi_precision.h |
| Fused multiply-add contraction | go-geometry/predicates (general-purpose) | "every product is rounded by an explicit float64(...) conversion, so Go never fuses it into an FMA" | https://pkg.go.dev/github.com/go-geometry/predicates |
| Extended precision registers | Shewchuk | "This code will not work correctly on a processor that uses extended precision internal floating-point registers" | https://www.cs.cmu.edu/afs/cs/project/quake/public/www/robust.html |
| Operand magnitude precondition | Geogram | fast_two_sum documented with "\pre |\p a| > |\p b|" | https://raw.githubusercontent.com/BrunoLevy/geogram/main/src/lib/geogram/numerics/multi_precision.h |
| Input magnitude precondition | Google S2 | "REQUIRES: |a|^2 <= 2 and |b|^2 <= 2" | https://raw.githubusercontent.com/google/s2geometry/master/src/s2/s2predicates.h |
| Zero-length vector in a parallel test | AutoCAD | parallelism is tested on normalized vectors: "(v1/v1.length() - v2/v2.length()).length() < equalVector" | https://help.autodesk.com/cloudhelp/2025/ENU/OARX-DevGuide/files/GUID-1888D166-6E65-4182-8871-F79C81054DB5.htm |
| Unnormalized input points | Google S2 | "Unlike Sign(), this method does not require the input points to be normalized." (ExpensiveSign) | https://raw.githubusercontent.com/google/s2geometry/master/src/s2/s2predicates.h |

---

## 8. Items with fewer than two verified precedents, or none

Listed per researched concept. "Verified precedent" means a page or source file that was actually opened and from which a verbatim quote is given above.

1. **A single named function that performs an explicit exponent-range check before an exact predicate (`exact_range_ok` as a named API).** Verified precedents are all from general-purpose libraries, not from 2D CAD systems or geometric kernels: go-geometry/predicates (per-predicate documented ranges) and onemath (documented [2^-140, 2^200] exactness range). In geometric kernels and 2D CAD systems the range contract appears as a coordinate clamp with an error code (Clipper2 `MAX_COORD`, `range_error_i`), as a documented non-guarantee (Shewchuk, Geogram `scale_fast`), or as a documented precondition (S2 `REQUIRES: |a|^2 <= 2`). No verified precedent was located for a 2D CAD system or geometric kernel exposing a separately named range-check function.
2. **A named orientation-sign function (`orient_sign`) distinct from the orientation predicate itself.** Verified precedents for three-valued sign results are S2 (`Sign`, `TriageSign`, `ExpensiveSign`), Geogram (`expansion::sign()`, `GEO::PCK::orient_2d` returning `Sign`), CGAL (`Orientation` enum from `orientation()`), and Clipper2 (`TriSign`, `GetSign`, `CrossProductSign`). No verified precedent was located where a sign-only wrapper is documented as a separate public API in a 2D CAD system.
3. **`two_prod` / `two_product` implemented with an FMA branch.** Verified precedents: Geogram (`two_product` with `#ifdef FP_FAST_FMA`, `y = fma(a,b,-x)`) and onemath (split-based `TwoProduct`, with an explicit requirement that the error term not underflow). Shewchuk's public-domain `predicates.c` documents the split-based `Two_Product` only.
4. **Expansion-level `grow` operation with zero elimination as a separately documented API.** Verified precedents: Shewchuk `predicates.c` (`grow_expansion`, `grow_expansion_zeroelim`), Geogram (`grow_expansion_zeroelim` with the nonoverlapping/nonadjacent property statement), and onemath (`Sum` described as running Grow-Expansion).
5. **Absolute-value comparison of multi-precision products with the sign handled separately (`cmp_abs` / `add_abs` / `mul_term` analogues).** Verified precedent: Clipper2 `ProductsAreEqual` and `MultiplyUInt64` (magnitude products compared as unsigned 128-bit values, signs compared separately). No second verified precedent was located in a 2D CAD system or geometric kernel for the same magnitude-plus-sign decomposition; CGAL documents arbitrary-precision types (Gmpz, Gmpq, Gmpzf, MP_Float) without a quoted magnitude/sign split.
6. **`exact_proper_crossing` as an exact, non-perturbed proper-crossing test on closed planar segments.** Verified precedents: onemath `SegmentPredicates.Classify` (general-purpose library), JTS `LineIntersector` proper intersection plus `RobustLineIntersector`, and Clipper2 `SegmentsIntersect` (parametric, with an `inclusive` flag). S2 provides an exact crossing sign but under a perturbation model in which no three points are collinear.
7. **A tolerance scaled by a segment length or by a mean tangent length (`length_reaches`).** Verified precedents: Open CASCADE Technology `Precision::Parametric(P, T)` and the parametric tolerance family, and AutoCAD's `equalVector`/`equalPoint` diameter note. No third verified 2D CAD precedent was located.
8. **An angular tolerance constant expressed as a documented default in a 2D CAD system (`arc_angle_tol`).** Verified precedents: Rhino `RhinoMath.DefaultAngleTolerance` (one degree in radians) and Open CASCADE Technology `Precision::Angular()` (equality of two angles in radians) and AutoCAD's normalized-vector parallelism rule. No verified precedent was located for an angular tolerance expressed in parametric space on a 2D curve; the OCCT page lists parametric tolerance functions but no parametric angular function was found in the fetched text.
9. **Named parameter-window predicates on a segment (`param_inside`, `param_on_segment`, `param_before_start`, `param_after_end`, `same_param`) as documented public API.** Verified precedents are at the level of behavior rather than names: Clipper2's parametric branches (`t == 0`, `t > cp`, `t < cp`) and parameter clamping (`if (q < 0) q = 0; else if (q > 1) q = 1;`), onemath's collinear interval overlap rule, and JTS's proper-intersection definition. No verified precedent was located for a 2D CAD system documenting these five names as separate public functions.
10. **Point-or-value sameness with an explicit tolerance argument (`same_point`, `same_value`) in a geometric kernel.** Verified precedents: AutoCAD (`equalPoint`, `equalVector`), Open CASCADE Technology (`Precision::Confusion()` coincidence rule), Rhino (`ZeroTolerance`, `SqrtEpsilon`), and Shapely (`equals_exact` tolerance parameter). In kernels with exact integer coordinates, sameness is exact coordinate equality (Clipper2).
11. **NaN handling inside an exact orientation predicate of a 2D CAD system or geometric kernel.** No verified precedent was located in a 2D CAD system or geometric kernel. The verified precedents are from general-purpose libraries (onemath, go-geometry/predicates) and from a CAD API validity helper (Rhino `IsValidDouble`).

---

## 9. Search-result items that were not verified by opening the page

These items appeared in search results only; the pages were not opened, so no claim in this report rests on them.

- AutoCAD AcGeTol default construction value (1e-12) - https://help.autodesk.com/view/OARX/2027/ENU/?guid=OARX-RefGuide-AcGeTol__AcGeTol
- AutoCAD ManagedRefGuide Tolerance structure - https://help.autodesk.com/view/OARX/2026/ENU/?guid=OARX-ManagedRefGuide-Autodesk_AutoCAD_Geometry_Tolerance
- Geogram PCK paper - https://inria.hal.science/hal-01225202/file/CAD_PCK.pdf
- Rhino developer.rhino3d.com RhinoMath Epsilon and SqrtEpsilon prose - https://developer.rhino3d.com/api/rhinocommon/type/rhino.rhinomath/
- Clipper2 Rust port documentation - https://docs.rs/clipper2-rs/latest/src/clipper2_rs/core.rs.html

---

## 10. Method notes

- Source code was read only for Shewchuk `predicates.c` (public domain), Google S2 Geometry (Apache-2.0), Clipper2 (BSL-1.0), and Geogram (BSD 3-clause). No GPL, LGPL, or AGPL source code was downloaded or read.
- CGAL, Open CASCADE Technology, and JTS were consulted through official user or API documentation only.
- Clipper2's license is recorded in the fetched file header: "License   :  https://www.boost.org/LICENSE_1_0.txt" (https://raw.githubusercontent.com/AngusJohnson/Clipper2/main/CPP/Clipper2Lib/include/clipper2/clipper.core.h, accessed 2026-12-13).
- Geogram's license is recorded in the fetched file headers: "Redistribution and use in source and binary forms, with or without modification, are permitted provided that the following conditions are met:" (https://raw.githubusercontent.com/BrunoLevy/geogram/main/src/lib/geogram/numerics/multi_precision.h, accessed 2026-12-13).
- Shewchuk's code status is recorded on his page: "This code is in the public domain." (https://www.cs.cmu.edu/afs/cs/project/quake/public/www/robust.html, accessed 2026-12-13) and in the file header: "Placed in the public domain by" (https://www.cs.cmu.edu/afs/cs/project/quake/public/code/predicates.c, accessed 2026-12-13).
- S2 Geometry's license is recorded in the fetched headers: "Licensed under the Apache License, Version 2.0" (https://raw.githubusercontent.com/google/s2geometry/master/src/s2/s2predicates.h and .../s2edge_crossings.h, accessed 2026-12-13).
- Google S2 is a spherical geometry kernel; its predicates operate on points of the unit sphere rather than on planar 2D coordinates. Clipper2 is a 2D polygon clipping library operating on integer coordinates. Both facts are stated where their behavior is used above.
