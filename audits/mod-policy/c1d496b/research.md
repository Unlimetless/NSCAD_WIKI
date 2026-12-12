# mod-policy -- External research report

Topic: floating-point equality/zero-testing policy, geometric tolerance hierarchy, checked
floating-point-to-integer and stream-size conversions, resource and DoS safety caps in 2D
CAD kernels, and umbrella header vs modular header design.

Method: blind external research. No file under NSCAD_WIKI was read. Only public web sources
were used. For copyleft software (Open CASCADE, CGAL, FreeCAD, Blender) only official
documentation was read; source code was read only for permissively licensed software
(Skia BSD-3-Clause, Clipper2 BSL-1.0, Boost BSL-1.0). General-purpose libraries and language
specifications are used only where no 2D CAD or geometric kernel precedent was found; each
such use is stated explicitly in place.

Access date for every source below: 2026-12-12.

All statements below describe what other systems do. Quotes are verbatim from the cited page.

====================================================================
1. FLOATING-POINT EQUALITY AND ZERO TESTING
====================================================================

1.1 Skia -- absolute tolerance, one tolerance per purpose
Source kind: source code (BSD-3-Clause).
URL: https://raw.githubusercontent.com/google/skia/main/include/core/SkScalar.h

    "#define SK_ScalarNearlyZero         (SK_Scalar1 / (1 << 12))"

    "static inline bool SkScalarNearlyZero(SkScalar x,
                                          SkScalar tolerance = SK_ScalarNearlyZero) {
        SkASSERT(tolerance >= 0);
        return SkScalarAbs(x) <= tolerance;
    }"

    "static inline bool SkScalarNearlyEqual(SkScalar x, SkScalar y,
                                           SkScalar tolerance = SK_ScalarNearlyZero) {
        SkASSERT(tolerance >= 0);
        return SkScalarAbs(x-y) <= tolerance;
    }"

    "#define SK_ScalarSinCosNearlyZero   (SK_Scalar1 / (1 << 16))"

    "static inline float SkScalarSinSnapToZero(SkScalar radians) {
        float v = SkScalarSin(radians);
        return SkScalarNearlyZero(v, SK_ScalarSinCosNearlyZero) ? 0.0f : v;
    }"

Observed behavior: the zero test and the equality test use the same absolute tolerance
constant; a second, tighter constant exists for sine/cosine results; the tolerance is a
parameter with a default; the comparison is inclusive (<=); a negative tolerance is an
assertion failure.

1.2 Skia -- ULP comparison for doubles
Source kind: source code (BSD-3-Clause).
URL: https://raw.githubusercontent.com/google/skia/main/include/private/SkFloatingPoint.h

    "// Returns true iff the provided number is within a small epsilon of 0.
    bool sk_double_nearly_zero(double a);

    // Compare two doubles and return true if they are within maxUlpsDiff of each other.
    // * nan as a or b - returns false.
    // * infinity, infinity or -infinity, -infinity - returns true.
    // * infinity and any other number - returns false.
    //
    // ulp is an initialism for Units in the Last Place.
    bool sk_doubles_nearly_equal_ulps(double a, double b, uint8_t maxUlpsDiff = 16);"

Observed behavior: a separate ULP-based double comparator exists with a default of 16 ULPs;
NaN on either side yields false; equal infinities yield true; infinity against a finite
value yields false.

1.3 Boost.Geometry -- epsilon scaled by max(|a|,|b|,1), with finiteness guards
Source kind: source code (BSL-1.0).
URL: https://raw.githubusercontent.com/boostorg/geometry/develop/include/boost/geometry/util/math.hpp

    "struct equals_default_policy
    {
        template <typename T>
        static inline T apply(T const& a, T const& b)
        {
            // See http://www.parashift.com/c++-faq-lite/newbie.html#faq-29.17
            return greatest(abs<T>::apply(a), abs<T>::apply(b), T(1));
        }
    };"

    "template <typename Type>
    struct equals<Type, true>
    {
        template <typename Policy>
        static inline bool apply(Type const& a, Type const& b, Policy const& policy)
        {
            boost::ignore_unused(policy);

            if (a == b)
            {
                return true;
            }

            if (boost::math::isfinite(a) && boost::math::isfinite(b))
            {
                // If a is INF and b is e.g. 0, the expression below returns true
                // but the values are obviously not equal, hence the condition
                return abs<Type>::apply(a - b)
                    <= std::numeric_limits<Type>::epsilon() * policy.apply(a, b);
            }
            else
            {
                return a == b;
            }
        }
    };"

    "    explicit equals_factor_policy(T const& v) : factor(greatest(abs<T>::apply(v), T(1))) {}"

    "    template <typename E>
        void multiply_epsilon(E const& multiplier)
        {
            factor *= multiplier;
        }"

Observed behavior: exact equality short-circuits; non-finite operands fall back to exact
==; the tolerance is machine epsilon multiplied by a scale factor that is the maximum of
|a|, |b| and 1; the scale factor can be multiplied by a caller-supplied multiplier.

1.4 approx (Rust crate, used by the geo geometry crate) -- absolute, relative, and ULP
Source kind: official API documentation (docs.rs).
URL: https://docs.rs/approx/latest/approx/trait.AbsDiffEq.html

    "Equality that is defined using the absolute difference of two numbers.

    For two numbers `a` and `b`, if `|a - b| < epsilon`, then the two numbers are
    considered to be equal under the absolute difference equality."

    "The default tolerance to use when testing values that are close together."

URL: https://docs.rs/approx/latest/approx/trait.RelativeEq.html

    "Equality comparisons between two numbers using both the absolute difference and
    relative based comparisons.

    For two number `a` and `b`, if `a` and `b` are epsilon equal under AbsDiffEq or
    if `|a - b| <= max_relative * max(|a|, |b|)`, then the two numbers are considered to
    be relative equal."

    "The default epsilon for testing values that are close to zero"

URL: https://docs.rs/approx/latest/approx/trait.UlpsEq.html

    "Equality comparisons between two numbers using both the absolute difference and ULPs
    (Units in Last Place) based comparisons."

    "The default ULPs to tolerate when testing values that are far-apart."

URL: https://docs.rs/approx/latest/approx/

    "assert_relative_ne!(0.0, 1e-6, max_relative = 1e-5);  // maximum possible relative
    diff is 1.0 (when one side is 0)"

    "assert_relative_eq!(0.0, 1e-6, epsilon = 1e-5, max_relative = 1e-5);  // passing
    `epsilon` allows short-circuiting based on small abs diff"

    "assert_ulps_eq!(1., 1. + 1e-17);                // default: max_ulps = 4"

Observed behavior: three separate comparison models (absolute, absolute-or-relative,
absolute-or-ULP); a pure relative comparison degenerates when one side is zero; the hybrid
model short-circuits on an absolute epsilon; the ULP model has a default of 4 ULPs.

1.5 Boost.Math -- ULP distance as a measurement primitive
Source kind: official documentation (BSL-1.0 library).
URL: https://www.boost.org/doc/libs/latest/libs/math/doc/html/math_toolkit/next_float/float_distance.html

    "Function float_distance finds the number of gaps/bits/ULP between any two
    floating-point values. If the significands of floating-point numbers are viewed as
    integers, then their difference is the number of ULP/gaps/bits different."

1.6 Open CASCADE -- geometric epsilon separate from machine epsilon
Source kind: official API documentation (LGPL software; documentation only).
URL: https://dev.opencascade.org/doc/refman/html/class_precision.html

    "Returns the recommended precision value when checking coincidence of two points in
    real space."

    "The tolerance of confusion is equal to 1.e-7."

    "The computational tolerance is equal to DBL_EPSILON (approximately 2.22e-16), which is
    the smallest positive value such that 1.0 + eps != 1.0 in double precision
    floating-point arithmetic. This is the fundamental machine epsilon for double (double)
    type."

    "Note: This value should NOT be used for geometric comparisons. Use
    Precision::Confusion() for comparing geometric distances, Precision::Angular() for
    angles, etc."

1.7 Clipper2 -- coordinate range bounds instead of a geometric epsilon
Source kind: source code (BSL-1.0).
URL: https://raw.githubusercontent.com/AngusJohnson/Clipper2/main/CPP/Clipper2Lib/include/clipper2/clipper.core.h

    "  static const int64_t MAX_COORD = INT64_MAX >> 2;
      static const int64_t MIN_COORD = -MAX_COORD;
      static const int64_t INVALID = INT64_MAX;
      const double max_coord = static_cast<double>(MAX_COORD);
      const double min_coord = static_cast<double>(MIN_COORD);"

    "  static const double MAX_DBL = (std::numeric_limits<double>::max)();"

    "  static const char* precision_error =
        "Precision exceeds the permitted range";
      static const char* range_error =
        "Values exceed permitted range";
      static const char* scale_error =
        "Invalid scale (either 0 or too large)";"

    "  const int CLIPPER2_MAX_DEC_PRECISION = 8; // see Discussions #564"

    "  inline void CheckPrecisionRange(int& precision, int& error_code)
      {
        if (precision >= -CLIPPER2_MAX_DEC_PRECISION &&
          precision <= CLIPPER2_MAX_DEC_PRECISION) return;
        error_code |= precision_error_i; // non-fatal error
        DoError(precision_error_i);      // does nothing when exceptions are disabled
        precision = precision > 0 ? CLIPPER2_MAX_DEC_PRECISION : -CLIPPER2_MAX_DEC_PRECISION;
      }"

Observed behavior: an explicit integer coordinate range (one quarter of int64 range) with a
sentinel INVALID value; a bounded decimal precision parameter that is clamped rather than
rejected; distinct non-fatal error codes for precision, scale, and range.

====================================================================
2. GEOMETRIC TOLERANCE HIERARCHY
====================================================================

2.1 Open CASCADE Precision class -- linear, angular, approximation, intersection,
    computational, squared, parametric, infinity
Source kind: official API documentation (LGPL software; documentation only).
URL: https://dev.opencascade.org/doc/refman/html/class_precision.html

Linear (confusion):

    "Two points are considered to be coincident if their distance is smaller than the
    tolerance of confusion."

    "A vector is considered to be null if it has a null length"

    "The tolerance of confusion is equal to 1.e-7."

Unit dependence:

    "So pay particular attention to the type of your application, in relation with the
    impact of your unit on the precision criterion."

    "For example in mechanical design, if the unit is the millimeter, the tolerance of
    confusion corresponds to a distance of 1 / 10000 micron, which is rather difficult to
    measure."

Angular:

    "Returns the recommended precision value when checking the equality of two angles
    (given in radians)."

    "The tolerance of angular equality may be used to check the parallelism of two vectors"

    "The tolerance of angular equality is equal to 1.e-12."

    "Note : The tolerance of angular equality can be used when working with scalar products
    or cross products since sines and angles are equivalent for small angles."

Approximation and intersection (derived from confusion):

    "The tolerance of approximation is designed to ensure an acceptable computation time
    when performing an approximation process. That is why the tolerance of approximation is
    greater than the tolerance of confusion. The tolerance of approximation is equal to :
    Precision::Confusion() * 10. (that is, 1.e-6). You may use a smaller tolerance in an
    approximation algorithm, but this option might be costly."

    "In order to force the intersection algorithm to continue the iteration process until a
    correct point is found on the tangent objects, the tolerance of intersection must be
    smaller than the tolerance of confusion. On the other hand, the tolerance of
    intersection must be large enough to minimize the time required by the process to
    converge to a solution. The tolerance of intersection is equal to :
    Precision::Confusion() / 100. (that is, 1.e-9)."

Squared variants:

    "Returns square of Confusion. Created for speed and convenience."

    "Returns square of Computational. Created for speed and convenience when comparing
    squared values."

Parametric variants:

    "Convert a real space precision to a parametric space precision. <T> is the mean value
    of the length of the tangent of the curve or the surface."

    "It considers that a variation of parameter equal to 1. along a curve (or an
    isoparametric curve of a surface) generates a segment whose length is equal to 100.
    (default value), or T."

Infinity:

    "Returns True if R may be considered as an infinite number. Currently std::abs(R) >
    1e100."

    "Returns True if R may be considered as a positive infinite number. Currently R > 1e100."

    "Returns True if R may be considered as a negative infinite number. Currently R < -1e100."

2.2 Open CASCADE -- normalization and parallelism with tolerance parameters
Source kind: official API documentation (LGPL software; documentation only).
URL: https://dev.opencascade.org/doc/refman/html/classgp___dir.html

    "Normalizes the vector theV and creates a direction. Raises ConstructionError if
    theV.Magnitude() <= Resolution."

    "Creates a direction from a triplet of coordinates. Raises ConstructionError if
    theCoord.Modulus() <= Resolution from gp."

    "Computes the cross product between two directions Raises the exception
    ConstructionError if the two directions are parallel because the computed vector cannot
    be normalized to create a direction."

URL: https://dev.opencascade.org/doc/refman/html/classgp___vec.html

    "Returns True if Angle(<me>, theOther) <= theAngularTolerance or PI - Angle(<me>,
    theOther) <= theAngularTolerance This definition means that two parallel vectors cannot
    define a plane but two vectors with opposite directions are considered as parallel.
    Raises VectorWithNullMagnitude if <me>.Magnitude()<= Resolution or Other.Magnitude() <=
    Resolution from gp."

    "Returns True if abs(<me>.Angle(theOther) - PI/2.) <= theAngularTolerance Raises
    VectorWithNullMagnitude if <me>.Magnitude()<= Resolution or theOther.Magnitude() <=
    Resolution from gp."

    Fragment of the vector equality description: "theLinearTolerance for the magnitude and
    theAngularTolerance for the direction."

Observed behavior: parallel and perpendicular tests take an angular tolerance parameter and
raise an exception when either magnitude falls to or below the resolution value; anti-parallel
vectors count as parallel.

2.3 Clipper2 -- arc tolerance converted to a segment count, plus a fixed small epsilon
Source kind: source code (BSL-1.0).
URL: https://raw.githubusercontent.com/AngusJohnson/Clipper2/main/CPP/Clipper2Lib/src/clipper.offset.cpp

    "const double floating_point_tolerance = 1e-12;"

    "// Clipper2 approximates arcs by using series of relatively short straight
    //line segments. And logically, shorter line segments will produce better arc
    // approximations. But very short segments can degrade performance, usually
    // with little or no discernable improvement in curve quality. Very short
    // segments can even detract from curve quality, due to the effects of integer
    // rounding. Since there isn't an optimal number of line segments for any given
    // arc radius (that perfectly balances curve approximation with performance),
    // arc tolerance is user defined. Nevertheless, when the user doesn't define
    // an arc tolerance (ie leaves alone the 0 default value), the calculated
    // default arc tolerance (offset_radius / 500) generally produces good (smooth)
    // arc approximations without producing excessively small segment lengths.
    // See also: https://www.angusj.com/clipper2/Docs/Trigonometry.htm
    const double arc_const = 0.002; // <-- 1/500"

    "    double abs_delta = std::fabs(group_delta_);
        double arcTol = (arc_tolerance_ > floating_point_tolerance ?
          std::min(abs_delta, arc_tolerance_) : abs_delta * arc_const);
        double steps_per_360 = std::min(PI / std::acos(1 - arcTol / abs_delta),
          abs_delta * PI);"

    "    int steps = static_cast<int>(std::ceil(steps_per_rad_ * std::abs(angle)));"

URL: https://raw.githubusercontent.com/AngusJohnson/Clipper2/main/CPP/Clipper2Lib/include/clipper2/clipper.offset.h

    "//ArcTolerance: needed for rounded offsets (See offset_triginometry2.svg)
    double ArcTolerance() const { return arc_tolerance_; }
    void ArcTolerance(double arc_tolerance) { arc_tolerance_ = arc_tolerance; }"

Observed behavior: an arc tolerance expressed as a chord error is clamped to the offset
radius, converted to a step count through acos(1 - arcTol/abs_delta), and the step count per
full turn is additionally capped by abs_delta * PI; the user value of 0 selects a default of
radius/500; a module-level epsilon of 1e-12 separates "user supplied" from "default".

2.4 Open CASCADE GCPnts_TangentialDeflection -- angular deflection, curvature deflection,
    minimum points, minimum length
Source kind: official API documentation (LGPL software; documentation only).
URL: https://dev.opencascade.org/doc/refman/html/class_g_c_pnts___tangential_deflection.html

    "Computes a set of points on a curve from package Adaptor3d such as between two
    successive points P1(u1)and P2(u2) :"

    "GCPnts_TangentialDeflection (const Adaptor3d_Curve &theC, const double
    theAngularDeflection, const double theCurvatureDeflection, const int
    theMinimumOfPoints=2, const double theUTol=1.0e-9, const double theMinLen=1.0e-7)
    Constructor for 3D curve."

    "GCPnts_TangentialDeflection (const Adaptor2d_Curve2d &theC, const double
    theAngularDeflection, const double theCurvatureDeflection, const int
    theMinimumOfPoints=2, const double theUTol=1.0e-9, const double theMinLen=1.0e-7)
    Constructor for 2D curve."

Observed behavior: tessellation takes an angular deflection, a curvature (chord)
deflection, a minimum point count of 2, a parameter tolerance of 1e-9 and a minimum segment
length of 1e-7; a 2D curve constructor exists with the same defaults.

2.5 Skia -- tolerance constants per quantity class
Source kind: source code (BSD-3-Clause).
URL: https://raw.githubusercontent.com/google/skia/main/include/core/SkScalar.h

    "#define SK_ScalarNearlyZero         (SK_Scalar1 / (1 << 12))"
    "#define SK_ScalarSinCosNearlyZero   (SK_Scalar1 / (1 << 16))"

====================================================================
3. CHECKED FLOATING-POINT-TO-INTEGER AND STREAM-SIZE CONVERSIONS
====================================================================

3.1 C++ language rule for floating-point to integer conversion
Source kind: language specification reference (cppreference); used because no 2D CAD kernel
documents its own rule for this conversion.
URL: https://en.cppreference.com/w/cpp/language/implicit_conversion

    "A prvalue of floating-point type can be converted to a prvalue of any integer type.
    The fractional part is truncated, that is, the fractional part is discarded. If the
    truncated value cannot fit into the destination type, the behavior is undefined (even
    when the destination type is unsigned, modulo arithmetic does not apply)."

3.2 std::lround / std::llround range behavior
Source kind: language/library specification reference (cppreference).
URL: https://en.cppreference.com/w/cpp/numeric/math/round

    "If the result of std::lround or std::llround is outside the range representable by the
    return type, a domain error or a range error may occur."

    "If a domain error occurs, an implementation-defined value is returned."

3.3 double mantissa width (exact integer range basis)
Source kind: language/library specification reference (cppreference).
URL: https://en.cppreference.com/w/cpp/types/numeric_limits/digits

    "The value of std::numeric_limits<T>::digits is the number of digits in base radix that
    can be represented by the type T without change. For integer types, this is the number
    of bits not counting the sign bit and the padding bits (if any). For floating-point
    types, this is the digits of the mantissa (for IEC 559/IEEE 754 implementations, this
    is the number of digits stored for the mantissa plus one, because the mantissa has an
    implicit leading 1 and binary point)."

    Standard specialization table row: "double : 53"

3.4 Boost numeric_cast -- range-preserving conversion that throws
Source kind: official documentation (BSL-1.0 library).
URL: https://www.boost.org/latest/libs/numeric/conversion/doc/html/boost_numericconversion/improved_numeric_cast__.html

    "numeric_cast detects loss of range when a numeric type is converted, and throws an
    exception if the range cannot be preserved."

    "There are several situations where conversions are unsafe:

    *    Conversions from an integral type with a wider range than the target integral type.
    *    Conversions from unsigned to signed (and vice versa) integral types.
    *    Conversions from floating point types to integral types."

    "The C++ Standard does not specify the behavior when a numeric type is assigned a value
    that cannot be represented by the type, except for unsigned integral types [3.9.1.4],
    which must obey the laws of arithmetic modulo 2n"

URL: https://www.boost.org/doc/libs/1_31_0/libs/conversion/cast.htm

    "template<typename Target, typename Source>
      inline Target numeric_cast(Source arg);
        // Throws:  bad_numeric_cast unless, in converting arg from Source to Target,
        //          there is no loss of negative range, and no underflow, and no
        //          overflow, as determined by std::numeric_limits
        // Returns: static_cast<Target>(arg)"

3.5 Skia -- saturating float to integer conversions with explicit NaN policy
Source kind: source code (BSD-3-Clause).
URL: https://raw.githubusercontent.com/google/skia/main/include/private/SkFloatingPoint.h

    "inline constexpr int SK_MaxS32FitsInFloat = 2147483520;
    inline constexpr int SK_MinS32FitsInFloat = -SK_MaxS32FitsInFloat;

    // 0x7fffff8000000000
    inline constexpr int64_t SK_MaxS64FitsInFloat = SK_MaxS64 >> (63-24) << (63-24);
    inline constexpr int64_t SK_MinS64FitsInFloat = -SK_MaxS64FitsInFloat;"

    "// sk_[float|double]_saturate2int are written to return their maximum values when
    passed NaN."

    "/**
     *  Return the closest int for the given float. Returns SK_MaxS32FitsInFloat for NaN.
     */
    static constexpr int sk_float_saturate2int(float x) {
        SK_CHECK_NAN(SK_MaxS32FitsInFloat)
        x = x < SK_MaxS32FitsInFloat ? x : SK_MaxS32FitsInFloat;
        x = x > SK_MinS32FitsInFloat ? x : SK_MinS32FitsInFloat;
        return (int)x;
    }"

    "/**
     *  Return the closest int64_t for the given float. Returns SK_MaxS64FitsInFloat for NaN.
     */"

    "#define sk_float_floor2int(x)   sk_float_saturate2int(std::floor(x))
    #define sk_float_round2int(x)   sk_float_saturate2int(sk_float_round(x))
    #define sk_float_ceil2int(x)    sk_float_saturate2int(std::ceil(x))

    #define sk_float_floor2int_no_saturate(x)   ((int)std::floor(x))
    #define sk_float_round2int_no_saturate(x)   ((int)sk_float_round(x))
    #define sk_float_ceil2int_no_saturate(x)    ((int)std::ceil(x))"

    "// Cast double to float, ignoring any warning about too-large finite values being cast
    to float.
    // Clang thinks this is undefined, but it's actually implementation defined to return
    either
    // the largest float or infinity (one of the two bracketing representable floats).  Good
    enough!"

Observed behavior: the saturation bound is not INT_MAX but the largest integer exactly
representable in the source float type (2147483520); NaN maps to the maximum bound; floor,
ceil and round wrappers exist in both saturating and non-saturating forms.

3.6 Rust -- saturating float to integer cast, NaN to zero
Source kind: language specification reference (Rust); used because no 2D CAD kernel documents
a NaN policy for this conversion.
URL: https://doc.rust-lang.org/reference/expressions/operator-expr.html

    "Casting from a float to an integer will round the float towards zero"
    "NaN will return 0"
    "Values larger than the maximum integer value, including INFINITY, will saturate to the
    maximum value of the integer type."
    "Values smaller than the minimum integer value, including NEG_INFINITY, will saturate to
    the minimum value of the integer type."

3.7 std::streamsize
Source kind: language/library specification reference (cppreference); used because no 2D CAD
kernel documents a stream-size conversion policy.
URL: https://en.cppreference.com/w/cpp/io/streamsize

    "The type std::streamsize is a signed integral type used to represent the number of
    characters transferred in an I/O operation or the size of an I/O buffer. It is used as a
    signed counterpart of std::size_t, similar to the POSIX type ssize_t."

    "Except in the constructors of std::strstreambuf, negative values of std::streamsize are
    never used."

====================================================================
4. RESOURCE AND DoS SAFETY CAPS
====================================================================

4.1 Hatch line count -- AutoCAD
Source kind: official user documentation.
URL: https://help.autodesk.com/view/ACD/2027/ENU/?guid=GUID-27C104F2-B687-4025-B50B-A58E37329832

    "Note: * To prevent memory and performance problems, the maximum number of hatch lines
    created in a single hatch operation is limited. However, you can change the maximum
    number of hatch lines with the HPMAXLINES system variable."

URL: https://help.autodesk.com/view/ACD/2025/ENU/index.html?guid=GUID-0DE22398-D77D-40C6-83CA-06A24581539A

    "Sets the maximum number of hatch lines that are generated in a hatch operation.
    Type:Integer
    Saved in:Registry
    Initial value:100000
    Valid values are from 100 to 10,000,000."

4.2 Entity selection caps -- progeCAD
Source kind: official user documentation.
URL: https://www.progesoft.com/products/progecad-professional/manual?mp=system-variables/propobjlimit

    "Determines the maximum number of selected entities that can be tracked using the
    Properties and Quick Properties panes. If the number of selected entities exceeds the
    limit, the Properties and Quick Properties panes are disabled. When set to 0, the limit
    is turned off and selecting a large number of entities may be slower."

    "Type:Integer
    Saved:In the registry
    Range:0 to 32767"

URL: https://www.progesoft.com/products/progecad-professional/manual?mp=system-variables/propselobjlimit

    "Determines the maximum number of selected entities of the same type that can display in
    tree view of the Properties pane. If the number of selected entities of the same type
    exceeds its current value, "limit exceeded" displays for the related entity type node."

    "Type:Integer
    Saved:In the registry
    Range:0 to 32767
    Default:100"

4.3 Undo budgets -- Blender (memory limit and step count) and FreeCAD (step count)
Source kind: official user documentation (GPL software; documentation only).
URL: https://docs.blender.org/manual/en/4.5/editors/preferences/system.html

    "Undo Steps
    Number of Undo steps available."

    "Undo Memory Limit
    Maximum memory usage in Mb (0 is unlimited)."

URL: https://wiki.freecad.org/Preferences_Editor/en

    "Maximum undo/redo steps
    Specifies how many Undo/Redo steps should be recorded."

4.4 Polygon vertex cap -- Unity 2D physics (not a CAD kernel)
Source kind: official API documentation.
URL: https://docs.unity3d.com/ScriptReference/Unity.U2D.Physics.PolygonGeometry.html

    "The geometry of a closed convex polygon. The geometry has a fixed maximum number of
    vertices as defined by the constant PhysicsConstants.MaxPolygonVertices."

    "The number of vertices must be in the range 3 to PhysicsConstants.MaxPolygonVertices."

4.5 Document/JSON parsing caps -- Jackson, simdjson, nlohmann/json, RapidJSON
Used because no 2D CAD kernel document-format parser cap was found in official documentation.

Jackson (official wiki):
URL: https://github.com/FasterXML/jackson-core/wiki/StreamReadConstraints

    "* **Maximum nesting depth**
    * **Default:** `1000`
    * **Accessor:** `getMaxNestingDepth()`
    * **Builder method:** `builder().maxNestingDepth(int)`
    * Depth is the number of open objects `{` and arrays `[` that have not yet been closed.
    * Setting a negative value throws `IllegalArgumentException`.
    * **Validation helper:** `validateNestingDepth(int depth)` Throws
    `StreamConstraintsException` if exceeded."

    "* **Maximum document length**
    * **Default:** unlimited (`-1`)
    * **Accessor:** `getMaxDocumentLength()`
    * **Builder method:** `builder().maxDocumentLength(long)`
    * Checked when reading new chunks of input."

    "* **Maximum token count**
    * **Default:** unlimited (`-1`)"

    "* **Maximum number length**
    * **Default:** `1000`"

    "* **Maximum string length**
    * **Default:** `20_000_000`"

    "* **Maximum name length**
    * **Default:** `50_000`"

    "* **Maximum magnitude of BigDecimal scale**
    * **Default:** `100_000`"

simdjson (official documentation):
URL: https://simdjson.github.io/simdjson/md_doc_2dom.html

    "JSON documents can be nested arbitrarily deeply (`[[[[[[ ... ]]]]]]`). The simdjson
    library parses such documents iteratively: however deep the document is, parsing it
    costs the library no stack space."

    "Running out of stack is not a recoverable error: there is no exception and no error
    code, just a crash. A hostile input of a few kilobytes (`[[[[[[...`) is enough to
    cause one."

    "The DOM parser refuses to parse a document nested more deeply than its `max_depth`,
    and reports `DEPTH_ERROR`"

    "The first argument to `allocate` is a capacity to reserve up front, not a limit:
    passing zero is fine, and the parser still grows its buffers by itself as documents are
    passed to it."

    "To put a hard limit on the document size, use `parser.set_max_capacity(1024 * 1024)`."

    "The default depth limit is 1024 (`simdjson::DEFAULT_MAX_DEPTH`)."

nlohmann/json (official documentation):
URL: https://json.nlohmann.me/features/parsing/parser_callbacks/

    "The library has no built-in limit on recursion/nesting depth while parsing."

    "A parser callback can only *discard* content it has already parsed (by returning
    `false`); it cannot make parsing fail once a nesting limit is exceeded partway through
    reading a deeply nested value."

    "If you need to reject over-deep untrusted input outright, track `depth` in a callback
    and `throw` from it once your limit is exceeded (a thrown exception propagates out of
    `parse()` as usual)."

URL: https://json.nlohmann.me/api/macros/json_recursion_depth_limit/

    "This macro sets how many nesting levels the operations that walk a value recurse into
    on the call stack. Beyond that, they continue with an explicit stack on the heap."

    "The value is an integer constant from `0` to `254`; the default is `128`."

RapidJSON (official documentation): the published parse-error code list contains no
nesting-depth error.
URL: https://raw.githubusercontent.com/Tencent/rapidjson/master/doc/dom.md

    "Parse Error Code                            | Description
    --------------------------------------------|---------------------------------------------------
    `kParseErrorNone`                           | No error.
    `kParseErrorDocumentEmpty`                  | The document is empty.
    `kParseErrorDocumentRootNotSingular`        | The document root must not follow by other values.
    `kParseErrorValueInvalid`                   | Invalid value.
    `kParseErrorObjectMissName`                 | Missing a name for object member.
    `kParseErrorObjectMissColon`                | Missing a colon after an object member.
    `kParseErrorObjectMissCommaOrCurlyBracket`  | Missing a comma or `}` after an object member.
    `kParseErrorArrayMissCommaOrSquareBracket`  | Missing a comma or `]` after an array element.
    `kParseErrorStringUnicodeEscapeInvalidHex`  | Incorrect hex digit after `\\u` escape in string.
    `kParseErrorStringUnicodeSurrogateInvalid`  | The surrogate pair in string is invalid.
    `kParseErrorStringEscapeInvalid`            | Invalid escape character in string.
    `kParseErrorStringMissQuotationMark`        | Missing a closing quotation mark in string.
    `kParseErrorStringInvalidEncoding`          | Invalid encoding in string.
    `kParseErrorNumberTooBig`                   | Number too big to be stored in `double`.
    `kParseErrorNumberMissFraction`             | Miss fraction part in number.
    `kParseErrorNumberMissExponent`             | Miss exponent in number."

    "The offset of error is defined as the character number from beginning of stream.
    Currently RapidJSON does not keep track of line number."

RapidJSON number parsing also guards an exponent overflow boundary:
URL: https://raw.githubusercontent.com/Tencent/rapidjson/master/include/rapidjson/reader.h

    "// positive exp
                int maxExp = 308 - expFrac;
                while (RAPIDJSON_LIKELY(s.Peek() >= '0' && s.Peek() <= '9')) {
                    exp = exp * 10 + static_cast<int>(s.Take() - '0');
                    if (RAPIDJSON_UNLIKELY(exp > maxExp))
                        RAPIDJSON_PARSE_ERROR(kParseErrorNumberTooBig, startOffset);
                }"

====================================================================
5. PUBLIC UMBRELLA HEADER VS MODULAR HEADERS IN C++ GEOMETRY KERNELS
====================================================================

5.1 Clipper2 -- modular headers plus a convenience umbrella header
Source kind: source code (BSL-1.0).
URL: https://raw.githubusercontent.com/AngusJohnson/Clipper2/main/CPP/Clipper2Lib/include/clipper2/clipper.h

    "#ifndef CLIPPER_H
    #define CLIPPER_H

    #include "clipper2/clipper.core.h"
    #include "clipper2/clipper.engine.h"
    #include "clipper2/clipper.offset.h"
    #include "clipper2/clipper.rectclip.h"
    #include "clipper2/clipper.minkowski.h"
    #include "clipper2/clipper.triangulation.h"
    #include <type_traits>"

Individual headers carry their own guards, for example:
URL: https://raw.githubusercontent.com/AngusJohnson/Clipper2/main/CPP/Clipper2Lib/include/clipper2/clipper.offset.h

    "#ifndef CLIPPER_OFFSET_H_
    #define CLIPPER_OFFSET_H_

    #include "clipper.core.h"
    #include "clipper.engine.h""

5.2 Boost.Geometry -- umbrella header forwarding to an internal umbrella
Source kind: source code (BSL-1.0).
URL: https://raw.githubusercontent.com/boostorg/geometry/develop/include/boost/geometry.hpp

    "#ifndef BOOST_GEOMETRY_HPP
    #define BOOST_GEOMETRY_HPP

    #include <boost/geometry/geometry.hpp>

    #endif // BOOST_GEOMETRY_HPP"

5.3 Eigen -- umbrella header over a documented table of modular headers
Source kind: official documentation.
URL: https://libeigen.gitlab.io/eigen/docs-nightly/GettingStarted.html

    "The `Eigen/Dense` header file defines all member functions for the MatrixXd type and
    related types (see also the table of header files)."

5.4 CGAL -- header-only, per-header inclusion
Source kind: official documentation (LGPL/GPL software; documentation only).
URL: https://doc.cgal.org/latest/Manual/usage.html

    "Since CGAL version 5.0, CGAL is header-only by default, which means that there is **no
    need to build CGAL before it can be used**."

    "Note that even though CGAL is a header-only library, not all its dependencies are
    header-only. The libraries GMP and MPFR, for example, are not header-only."

5.5 nlohmann/json -- single header as a distribution option
Source kind: official documentation.
URL: https://json.nlohmann.me/integration/

    "* **Single header**: copy `json.hpp` into your project; no build-system integration
    required."

5.6 Skia -- per-header guards, no umbrella header in the public scalar API
Source kind: source code (BSD-3-Clause).
URL: https://raw.githubusercontent.com/google/skia/main/include/core/SkScalar.h

    "#ifndef SkScalar_DEFINED
    #define SkScalar_DEFINED

    #include "include/private/SkAssert.h"
    #include "include/private/SkFloatingPoint.h""

5.7 C++20 modules as a language-level alternative to headers
Source kind: language specification reference (cppreference).
URL: https://en.cppreference.com/w/cpp/language/modules

    "Modules are a language feature to share declarations and definitions across translation
    units. They are an alternative to some use cases of headers."

    "Modules are orthogonal to namespaces."

====================================================================
6. ITEMS WITH FEWER OR NO VERIFIED PRECEDENTS
====================================================================

Each item below had either one verified precedent or none in the sources that could be
retrieved and read.

- Constraint count caps in a 2D sketcher: no verified precedent found in official
  documentation of a 2D CAD system or geometric kernel.
- Entity ID space caps (identifier exhaustion or wrap policy): no verified precedent found.
- Snap pair test caps: no verified precedent found. A vector design application's snapping
  candidate limit appeared in search results, but the page content could not be read
  (see section 7).
- Hatch scanline or segment counts beyond the hatch line count: only the AutoCAD hatch line
  cap (4.1) is verified. No verified precedent for per-scanline or per-edge test caps.
- Polygon simplicity vertex caps: only the Unity 2D convex polygon vertex cap (4.4) is
  verified, and that library is a physics engine rather than a CAD kernel.
- Undo memory budgets inside a 2D CAD kernel: only Blender's undo memory limit (4.3) is
  verified; FreeCAD documents a step count only.
- Minimum squared length constant: only the Open CASCADE squared-tolerance accessors (2.1)
  are verified as a precedent for comparing squared values.
- Determinant, area, denominator, normalization, and underflow epsilons as separate named
  constants: no verified precedent found beyond the machine-epsilon-level Computational
  value and IsInfinite thresholds in Open CASCADE (2.1) and the 1e-12 module constant in
  Clipper2 (2.3).
- Minimum arc step: no verified precedent found under that name. The closest verified
  items are the Open CASCADE GCPnts_TangentialDeflection minimum point count and minimum
  length parameters (2.4) and the Clipper2 step-count cap abs_delta * PI (2.3).
- A checked stream-size conversion helper in a 2D CAD kernel: no verified precedent found.
  The verified material is the std::streamsize type contract (3.7) and Boost numeric_cast
  (3.4).
- A coordinate range bound expressed as an explicit integer limit: one verified precedent,
  Clipper2 MAX_COORD / MIN_COORD (1.7).

====================================================================
7. SOURCES ATTEMPTED BUT NOT READ
====================================================================

- Qt documentation page https://doc.qt.io/qt-6/qtglobal.html was fetched twice; the
  retrieved content did not contain the qFuzzyCompare or qFuzzyIsNull descriptions, so no
  Qt behavior is reported here.
- QCAD user reference manual PDF at
  https://www-mdp.eng.cam.ac.uk/web/CD/engapps/qcad/qcadmanual.pdf failed to download twice
  (host not resolvable), so no QCAD behavior is reported here.
- Affinity snapping page https://affinity.help/designer2/English.lproj/pages/DesignAids/snapping.html
  was fetched, but the retrieved content did not contain the snapping candidate limit text,
  so no Affinity behavior is reported here.
- Search results mentioned an entity-count import limit in a third-party workstation
  guideline document; that document was not opened, so it is not reported.

====================================================================
8. SOURCE LIST
====================================================================

Source code read (permissive licenses):
- https://raw.githubusercontent.com/google/skia/main/include/core/SkScalar.h
- https://raw.githubusercontent.com/google/skia/main/include/private/SkFloatingPoint.h
- https://raw.githubusercontent.com/AngusJohnson/Clipper2/main/CPP/Clipper2Lib/include/clipper2/clipper.core.h
- https://raw.githubusercontent.com/AngusJohnson/Clipper2/main/CPP/Clipper2Lib/include/clipper2/clipper.offset.h
- https://raw.githubusercontent.com/AngusJohnson/Clipper2/main/CPP/Clipper2Lib/include/clipper2/clipper.h
- https://raw.githubusercontent.com/AngusJohnson/Clipper2/main/CPP/Clipper2Lib/src/clipper.offset.cpp
- https://raw.githubusercontent.com/boostorg/geometry/develop/include/boost/geometry/util/math.hpp
- https://raw.githubusercontent.com/boostorg/geometry/develop/include/boost/geometry.hpp
- https://raw.githubusercontent.com/Tencent/rapidjson/master/include/rapidjson/reader.h
- https://raw.githubusercontent.com/Tencent/rapidjson/master/doc/dom.md

Official documentation:
- https://dev.opencascade.org/doc/refman/html/class_precision.html
- https://dev.opencascade.org/doc/refman/html/classgp___dir.html
- https://dev.opencascade.org/doc/refman/html/classgp___vec.html
- https://dev.opencascade.org/doc/refman/html/class_g_c_pnts___tangential_deflection.html
- https://docs.rs/approx/latest/approx/
- https://docs.rs/approx/latest/approx/trait.AbsDiffEq.html
- https://docs.rs/approx/latest/approx/trait.RelativeEq.html
- https://docs.rs/approx/latest/approx/trait.UlpsEq.html
- https://www.boost.org/doc/libs/latest/libs/math/doc/html/math_toolkit/next_float/float_distance.html
- https://www.boost.org/latest/libs/numeric/conversion/doc/html/boost_numericconversion/improved_numeric_cast__.html
- https://www.boost.org/doc/libs/1_31_0/libs/conversion/cast.htm
- https://help.autodesk.com/view/ACD/2027/ENU/?guid=GUID-27C104F2-B687-4025-B50B-A58E37329832
- https://help.autodesk.com/view/ACD/2025/ENU/index.html?guid=GUID-0DE22398-D77D-40C6-83CA-06A24581539A
- https://www.progesoft.com/products/progecad-professional/manual?mp=system-variables/propobjlimit
- https://www.progesoft.com/products/progecad-professional/manual?mp=system-variables/propselobjlimit
- https://docs.blender.org/manual/en/4.5/editors/preferences/system.html
- https://wiki.freecad.org/Preferences_Editor/en
- https://docs.unity3d.com/ScriptReference/Unity.U2D.Physics.PolygonGeometry.html
- https://github.com/FasterXML/jackson-core/wiki/StreamReadConstraints
- https://simdjson.github.io/simdjson/md_doc_2dom.html
- https://json.nlohmann.me/features/parsing/parser_callbacks/
- https://json.nlohmann.me/api/macros/json_recursion_depth_limit/
- https://json.nlohmann.me/integration/
- https://libeigen.gitlab.io/eigen/docs-nightly/GettingStarted.html
- https://doc.cgal.org/latest/Manual/usage.html

Language and library specification references:
- https://en.cppreference.com/w/cpp/language/implicit_conversion
- https://en.cppreference.com/w/cpp/numeric/math/round
- https://en.cppreference.com/w/cpp/types/numeric_limits/digits
- https://en.cppreference.com/w/cpp/io/streamsize
- https://en.cppreference.com/w/cpp/language/modules
- https://doc.rust-lang.org/reference/expressions/operator-expr.html

All sources accessed 2026-12-12.
