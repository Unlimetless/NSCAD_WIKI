# mod-policy — Web Research Report (blind)

- Research topic: centralized 2D CAD geometric kernel numerical tolerance policy, coordinate/integral/resource limits, safe float-to-integer and streamsize conversion helpers, umbrella public header design.
- Access date for every source in this report: **2026-12-11**.
- Method: blind research. No file under `nscad/` was read; no repo file was created or modified.
- Copyleft rule: source code was read only for permissive-licensed projects (Clipper2 — Boost Software License 1.0; Boost.Geometry / Boost.Math / Boost.NumericConversion — Boost Software License 1.0; ezdxf — MIT; simdjson — Apache-2.0; Jackson core — Apache-2.0). For OpenCASCADE (LGPL) only the official reference manual page was read. QCAD, LibreCAD, CGAL, SolveSpace and FreeCAD were not used.
- Each claim below is a verbatim quote from the cited page plus the page URL. No evaluation, recommendation or advice is given.
- Sources read by direct page fetch: all URLs below were fetched on the access date, except where a section explicitly says otherwise.

---

## 1. Comparison helpers (`nearly_equal`, `is_zero`)

### 1.1 Boost.Geometry — `math::equals` (geometric kernel, BSL-1.0)

URL: https://raw.githubusercontent.com/boostorg/geometry/develop/include/boost/geometry/util/math.hpp

Floating-point specialization of `equals`, verbatim:

```cpp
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
```

Relative scaling of the comparison factor (default policy), verbatim:

```cpp
    explicit equals_factor_policy(T const& v)
        : factor(greatest(abs<T>::apply(v), T(1)))
    {}
```

```cpp
struct scaled_epsilon
{
    static inline T apply(T const& val)
    {
        return (std::max)(abs<T>::apply(val), T(1))
                    * std::numeric_limits<T>::epsilon();
    }
```

Comment above `scaled_epsilon`, verbatim:

```cpp
// This must be consistent with math::equals.
// By default math::equals() scales the error by epsilon using the greater of
// compared values but here is only one value, though it should work the same way.
// (a-a) <= max(a, a) * EPS       -> 0 <= a*EPS
// (a+da-a) <= max(a+da, a) * EPS -> da <= (a+da)*EPS
```

Documentation note of `math::equals`, verbatim:

> `\note If both a and b are of an integral type, comparison is done by ==. If one of the types is floating point, comparison is done by abs and comparing with epsilon. If one of the types is non-fundamental, it might be a high-precision number and comparison is done using the == operator of that class.`

### 1.2 ezdxf — `Vec3.isclose`, module-level `isclose`, `is_null` (2D CAD library, MIT)

URL: https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/_vector.py

Module-level constants and helper, verbatim:

```python
ABS_TOL = 1e-12
isclose = partial(math.isclose, abs_tol=ABS_TOL)
```

Absolute zero test (`is_null`), verbatim:

```python
    @property
    def is_null(self) -> bool:
        """``True`` if all components are close to zero: ``Vec3(0, 0, 0)``.
        Has a fixed absolute testing tolerance of 1e-12!
        """
        return (
            abs(self._x) <= ABS_TOL
            and abs(self._y) <= ABS_TOL
            and abs(self._z) <= ABS_TOL
        )
```

Tolerant equality, verbatim:

```python
    def isclose(
        self, other: UVec, *, rel_tol: float = 1e-9, abs_tol: float = 1e-12
    ) -> bool:
        """Returns ``True`` if `self` is close to `other`.
        Uses :func:`math.isclose` to compare all axis.

        Learn more about the :func:`math.isclose` function in
        `PEP 485 <https://www.python.org/dev/peps/pep-0485/>`_.

        """
        x, y, z = self.decompose(other)
        return (
            math.isclose(self._x, x, rel_tol=rel_tol, abs_tol=abs_tol)
            and math.isclose(self._y, y, rel_tol=rel_tol, abs_tol=abs_tol)
            and math.isclose(self._z, z, rel_tol=rel_tol, abs_tol=abs_tol)
        )
```

`Vec2` zero test uses the same constant, verbatim:

```python
    @property
    def is_null(self) -> bool:
        return abs(self.x) <= ABS_TOL and abs(self.y) <= ABS_TOL
```

### 1.3 OpenCASCADE — `Precision` (geometric kernel, reference manual only)

URL: https://occt3d.com/dev/doc/refman/html/class_precision.html

> The Precision package offers a set of functions defining precision criteria for use in conventional situations when comparing two numbers.

> It is not advisable to use floating number equality. Instead, the difference between numbers must be compared with a given precision

> static constexpr double Confusion () Returns the recommended precision value when checking coincidence of two points in real space.

> static constexpr double Computational () Returns a precision value at machine epsilon level, used for low-level numerical computations and floating-point comparisons. Unlike the geometric tolerances (Confusion, Intersection, Approximation) which are application-level values for modeling operations, this value represents th[…]

### 1.4 Python `math.isclose` / PEP 485 (general-purpose; no 2D CAD precedent was needed for the non-finite rules, used only as a documented non-finite-behaviour reference)

URL: https://peps.python.org/pep-0485/

> `rel_tol`: is the relative tolerance – it is the amount of error allowed, relative to the larger absolute value of a or b. […] `abs_tol`: is a minimum absolute tolerance level – useful for comparisons near zero. Modulo error checking, etc, the function will return the result of: abs(a-b) <= max( rel_tol * max(abs(a), abs(b)), abs_tol )

> ### Handling of non-finite numbers
> The IEEE 754 special values of NaN, inf, and -inf will be handled according to IEEE rules. Specifically, NaN is not considered close to any other value, including NaN. inf and -inf are only considered close to themselves.

### 1.5 Shapely — `set_precision` grid snapping and its degenerate outcomes (2D geometry library, BSD-3)

URL: https://shapely.readthedocs.io/en/stable/reference/shapely.set_precision.html

> Return geometry with the precision set to a precision grid size. By default, geometries use double precision coordinates (grid_size = 0). Coordinates will be rounded if the precision grid specified is less precise than the input geometry. Duplicated vertices will be dropped from lines and polygons for grid sizes greater than 0. Line and polygon geometries may collapse to empty geometries if all vertices are closer together than `grid_size` or if a polygon becomes significantly narrower than `grid_size`.

---

## 2. Checked float-to-integer and stream-size conversion helpers (`checked_floor_to_int64`, `checked_ceil_to_int64`, `checked_floor_to_size`, `checked_ceil_to_size`, `checked_stream_size`)

No 2D CAD kernel or geometric kernel was found that documents a dedicated checked float-to-integer helper with this naming. The documented precedents below are the C++ standard library and Boost.NumericConversion; this is stated explicitly because no 2D CAD / geometric-kernel precedent was verified.

### 2.1 C++ standard library — `std::floor` (cppreference)

URL: https://en.cppreference.com/w/cpp/numeric/math/floor

> * The current rounding mode has no effect.
> * If `num` is ±∞, it is returned, unmodified.
> * If `num` is ±0, it is returned, unmodified.
> * If `num` is NaN, NaN is returned.

### 2.2 C++ standard library — `std::round` / `std::lround` / `std::llround` (cppreference)

URL: https://en.cppreference.com/w/cpp/numeric/math/round

> If the result of `std::lround` or `std::llround` is outside the range representable by the return type, a domain error or a range error may occur.

> For the `std::lround` and `std::llround` functions:
> * FE_INEXACT is never raised.
> * The current rounding mode has no effect.
> * If `num` is ±∞, FE_INVALID is raised and an implementation-defined value is returned.
> * If the result of the rounding is outside the range of the return type, FE_INVALID is raised and an implementation-defined value is returned.
> * If `num` is NaN, FE_INVALID is raised and an implementation-defined value is returned.

### 2.3 Boost.NumericConversion — `numeric_cast<>` (BSL-1.0)

URL: https://www.boost.org/doc/libs/1_87_0/libs/numeric/conversion/doc/html/boost_numericconversion/improved_numeric_cast__.html

> The lack of preservation of range makes conversions between numeric types error prone. This is true for both implicit conversions and explicit conversions (through `static_cast`). `numeric_cast` detects loss of range when a numeric type is converted, and throws an exception if the range cannot be preserved.

> There are several situations where conversions are unsafe:
> * Conversions from an integral type with a wider range than the target integral type.
> * Conversions from unsigned to signed (and vice versa) integral types.
> * Conversions from floating point types to integral types.

> The C++ Standard does not specify the behavior when a numeric type is assigned a value that cannot be represented by the type, except for unsigned integral types [3.9.1.4], which must obey the laws of arithmetic modulo 2n (this implies that the result will be reduced modulo the number that is one greater than the largest value that can be represented).

> `numeric_cast` returns the result of converting a value of type Source to a value of type Target. If out-of-range is detected, an overflow policy is executed whose default behavior is to throw an an exception (see `bad_numeric_cast`, […]

### 2.4 `std::streamsize` (cplusplus.com reference)

URL: https://cplusplus.com/reference/ios/streamsize/

> # std::streamsize
> Stream size type
> Type to represent sizes and character counts in streams. It is a _typedef_ of one the fundamental signed integral types. It is convertible to/from streamoff.

(The corresponding cppreference page https://en.cppreference.com/w/cpp/types/streamsize was requested on the access date but returned a bot-verification interstitial instead of page text; it is therefore not quoted.)

### 2.5 Clipper2 — integer coordinate model behind conversions (2D clipping kernel, BSL-1.0)

URL: https://raw.githubusercontent.com/AngusJohnson/Clipper2/main/CPP/Clipper2Lib/include/clipper2/clipper.core.h

```cpp
  static const int64_t MAX_COORD = INT64_MAX >> 2;
  static const int64_t MIN_COORD = -MAX_COORD;
  static const int64_t INVALID = INT64_MAX;
  const double max_coord = static_cast<double>(MAX_COORD);
  const double min_coord = static_cast<double>(MIN_COORD);
```

---

## 3. Numerical tolerance and geometric threshold concepts

### 3.1 `GEOMETRIC_EPS` (general geometric tolerance)

**OpenCASCADE** (reference manual): https://occt3d.com/dev/doc/refman/html/class_precision.html

> static constexpr double Confusion () Returns the recommended precision value when checking coincidence of two points in real space.

> static constexpr double SquareConfusion () Returns square of Confusion. Created for speed and convenience.

> static constexpr double PConfusion (const double T) Returns a precision value in parametric space, which may be used : […]

> static constexpr double SquarePConfusion () Returns square of PConfusion. Created for speed and convenience.

**ezdxf** (MIT): https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/_construct.py

```python
TOLERANCE = 1e-10
RAD_ABS_TOL = 1e-15
DEG_ABS_TOL = 1e-13
```

**Boost.Geometry** (BSL-1.0): https://raw.githubusercontent.com/boostorg/geometry/develop/include/boost/geometry/util/math.hpp

```cpp
struct relaxed_epsilon
{
    static inline T apply(T const& factor)
    {
        return factor * std::numeric_limits<T>::epsilon();
    }
};
```

**Shapely** (BSD-3): https://shapely.readthedocs.io/en/stable/reference/shapely.set_precision.html — quote in section 1.5.

### 3.2 `ANGLE_EPS` / `ANGLE_ABS` (angular tolerance)

**OpenCASCADE** (reference manual): https://occt3d.com/dev/doc/refman/html/class_precision.html

> static constexpr double Angular () Returns the recommended precision value when checking the equality of two angles (given in radians). […] The tolerance of angular equality may be used to check the parallelism of two vectors : gp_Vec V1, V2 ; V1 = ... V2 = ... If ( V1.IsParallel (V2, Precision::Angular()....") ) ) ... The tolerance of angular equality is equal to 1.e-12. Note : The tolerance of angular equality can be used when working with scalar products or cross products since sines and angles are equivalent for small angles.

**ezdxf** (MIT): https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/_construct.py

```python
TOLERANCE = 1e-10
RAD_ABS_TOL = 1e-15
DEG_ABS_TOL = 1e-13
```

```python
    # Input values are equal, returns 0 by definition:
    if math.isclose(start, end, abs_tol=DEG_ABS_TOL):
        return 0.0
```

```python
    # Input values are equal, returns 0 by definition:
    if math.isclose(start, end, abs_tol=RAD_ABS_TOL):
        return 0.0
```

### 3.3 `PARALLEL_REL_TOL`, `DET_EPS`, `DENOM_EPS` (parallel / near-zero determinant / denominator)

**ezdxf — explicit parallel test** (MIT): https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/_vector.py

```python
    def is_parallel(
        self, other: Vec3, *, rel_tol: float = 1e-9, abs_tol: float = 1e-12
    ) -> bool:
        """Returns ``True`` if `self` and `other` are parallel to vectors."""
        v1 = self.normalize()
        v2 = other.normalize()
        return v1.isclose(v2, rel_tol=rel_tol, abs_tol=abs_tol) or v1.isclose(
            -v2, rel_tol=rel_tol, abs_tol=abs_tol
        )
```

**ezdxf — 2D line/line intersection with denominator guard** (MIT): https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/_construct.py

```python
    den = (c2y - c1y) * (s2x - s1x) - (c2x - c1x) * (s2y - s1y)
    if math.fabs(den) <= abs_tol:
        return None
```

Documented return contract of the same function, verbatim:

> ``None`` if there is no intersection point (parallel lines) or intersection point as :class:`Vec2`

Segment-parameter bounds in the same function, verbatim:

```python
    lwr = 0.0  # tolerances required?
    upr = 1.0  # tolerances required?
    if lwr <= us <= upr:  # intersection point is on the subject line
```

**ezdxf — 3D ray/ray intersection with parallel guard** (MIT), same URL:

```python
    d1xd2 = d1.cross(d2)
    denominator = d1xd2.magnitude_square
    if denominator <= abs_tol:
        # ray1 is parallel to ray2
        return tuple()
```

**OpenCASCADE** (reference manual): https://occt3d.com/dev/doc/refman/html/class_precision.html — the `Precision::Angular()` / `gp_Vec::IsParallel` passage quoted in section 3.2.

### 3.4 `MIN_LEN_SQ`, `NORMALIZATION_EPS` (squared length, normalization)

**ezdxf** (MIT): https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/_vector.py

```python
    @property
    def magnitude_square(self) -> float:
        """Square length of vector."""
        x, y, z = self._x, self._y, self._z
        return x * x + y * y + z * z
```

```python
    def normalize(self, length: float = 1.0) -> Vec3:
        """Returns normalized vector, optional scaled by `length`."""
        return self.__mul__(length / self.magnitude)
```

**ezdxf — squared magnitude used as the parallelism denominator** (MIT): https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/_construct.py

```python
    d1xd2 = d1.cross(d2)
    denominator = d1xd2.magnitude_square
    if denominator <= abs_tol:
```

### 3.5 `AREA_EPS` (area / orientation sign)

**Clipper2** (BSL-1.0): https://raw.githubusercontent.com/AngusJohnson/Clipper2/main/CPP/Clipper2Lib/include/clipper2/clipper.core.h

```cpp
size_t cnt = path.size(); if (cnt < 3) return 0.0; double a = 0.0;
```

**ezdxf** (MIT): https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/_construct.py

```python
    vertices = Vec2.list(vertices)
    if len(vertices) < 3:
        raise ValueError("At least 3 vertices required.")
```

```python
    return (
        sum(
            (p2.x - p1.x) * (p2.y + p1.y)
            for p1, p2 in zip(vertices, vertices[1:])
        )
        > 0.0
    )
```

**ezdxf docs**: https://ezdxf.readthedocs.io/en/stable/math/core.html

> `area` Returns the area of a polygon.

### 3.6 `TESSELLATION_CHORD_ERROR` (chord/sagitta tolerance for arc approximation)

**ezdxf docs**: https://ezdxf.readthedocs.io/en/stable/dxfentities/arc.html

> flattening(_sagitta:float_)→Iterator[Vec3] Approximate the arc by vertices in WCS, the argument sagitta) defines the maximum distance from the center of an arc segment to the center of its chord.

**ezdxf docs**: https://ezdxf.readthedocs.io/en/stable/math/core.html

> `arc_chord_length` Returns the chord length for an arc defined by radius and the sagitta.

> `arc_segment_count` Returns the count of required segments for the approximation of an arc for a given maximum sagitta.

### 3.7 `TEXT_WIDTH_FACTOR`

**ezdxf** (MIT): https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/entities/text.py

```python
    # Relative X scale factor—width (optional)
    # This value is also adjusted when fit-type text is used
    "width": DXFAttr(
        41,
        default=1,
        optional=True,
        validator=validator.is_greater_zero,
        fixer=RETURN_DEFAULT,
    ),
```

### 3.8 `INV_SQRT_2`

**Boost.Math constants** (BSL-1.0): https://raw.githubusercontent.com/boostorg/math/develop/include/boost/math/constants/constants.hpp

```cpp
BOOST_DEFINE_MATH_CONSTANT(root_two, 1.414213562373095048801688724209698078e+00, "1.41421356237309504880168872420969807856967187537694807317667973799073247846210703885038753432764157273501384623e+00")
BOOST_DEFINE_MATH_CONSTANT(half_root_two, 7.071067811865475244008443621048490392e-01, "7.07106781186547524400844362104849039284835937688474036588339868995366239231053519425193767163820786367506923115e-01")
```

**C++20 `<numbers>`** (cppreference): https://en.cppreference.com/w/cpp/numeric/constants

> Defined in header `<numbers>`
> Defined in namespace `std::numbers`
> […] sqrt2_v √2 (variable template) […] sqrt3_v √3 (variable template) […] inv_sqrtpi_v 1/√π (variable template) […] inv_sqrt3_v 1/√3 (variable template) […]

The constant list on that page contains `sqrt2_v`, `sqrt3_v`, `inv_sqrtpi_v` and `inv_sqrt3_v`; no `1/√2` entry appears in that list.

### 3.9 `UNDERFLOW_EPS`

No 2D CAD or geometric-kernel precedent was verified on the access date (see section 6).

---

## 4. Coordinate, safe-integral and resource / DoS bound concepts

### 4.1 `MAX_COORDINATE`

**Clipper2** (BSL-1.0): https://raw.githubusercontent.com/AngusJohnson/Clipper2/main/CPP/Clipper2Lib/include/clipper2/clipper.core.h

```cpp
  static const int64_t MAX_COORD = INT64_MAX >> 2;
  static const int64_t MIN_COORD = -MAX_COORD;
  static const int64_t INVALID = INT64_MAX;
  const double max_coord = static_cast<double>(MAX_COORD);
  const double min_coord = static_cast<double>(MIN_COORD);

  static const double MAX_DBL = (std::numeric_limits<double>::max)();
```

Range enforcement when scaling to integer coordinates, verbatim:

```cpp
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

Error strings and codes in the same header, verbatim:

```cpp
  static const char* precision_error =
    "Precision exceeds the permitted range";
  static const char* range_error =
    "Values exceed permitted range";
  static const char* scale_error =
    "Invalid scale (either 0 or too large)";
  static const char* non_pair_error =
    "There must be 2 values for each coordinate";
  static const char* undefined_error =
    "There is an undefined error in Clipper2";
```

```cpp
  // error codes (2^n)
  const int precision_error_i   = 1;  // non-fatal
  const int scale_error_i       = 2;  // non-fatal
  const int non_pair_error_i    = 4;  // non-fatal
  const int undefined_error_i   = 32; // fatal
  const int range_error_i       = 64;
```

**Shapely** (BSD-3): https://shapely.readthedocs.io/en/stable/reference/shapely.set_precision.html — `grid_size` behaviour quoted in section 1.5.

### 4.2 `MAX_SAFE_INTEGRAL`

**Clipper2** (BSL-1.0) — integer coordinate model: https://raw.githubusercontent.com/AngusJohnson/Clipper2/main/CPP/Clipper2Lib/include/clipper2/clipper.core.h

```cpp
  static const int64_t MAX_COORD = INT64_MAX >> 2;
```

**MDN** (general-purpose; no 2D CAD precedent was verified for a "safe integral" bound): https://developer.mozilla.org/en-US/docs/Web/JavaScript/Reference/Global_Objects/Number/MAX_SAFE_INTEGER

> The **`Number.MAX_SAFE_INTEGER`** static data property represents the maximum safe integer in JavaScript (2 53 – 1).

> `9007199254740991` (9,007,199,254,740,991, or ~9 quadrillion).

### 4.3 `MAX_DIM_PRECISION`

**AutoCAD 2026 Help — LUPREC**: https://help.autodesk.com/view/ACD/2026/ENU/index.html?guid=GUID-5FFF39D6-EFC7-49F5-B56A-6023EB5C0DE7

> Sets the display precision for linear units and coordinates.

> Initial value:4

> Valid values are integers from 0 to 8.

**AutoCAD 2026 Help — DIMDEC**: https://help.autodesk.com/view/ACD/2026/ENU/index.html?guid=GUID-8F311450-A848-4682-81A5-D0EC6E3499C9

> Sets the number of decimal places displayed for the primary units of a dimension.

> Initial value:4 (imperial) or 2 (metric)

**Clipper2** (BSL-1.0) — decimal precision bound: https://raw.githubusercontent.com/AngusJohnson/Clipper2/main/CPP/Clipper2Lib/include/clipper2/clipper.core.h

```cpp
#ifdef CLIPPER2_MAX_DECIMAL_PRECISION
  const int CLIPPER2_MAX_DEC_PRECISION = CLIPPER2_MAX_DECIMAL_PRECISION;
#else
  const int CLIPPER2_MAX_DEC_PRECISION = 8; // see Discussions #564
#endif
```

```cpp
  inline void CheckPrecisionRange(int& precision, int& error_code)
  {
    if (precision >= -CLIPPER2_MAX_DEC_PRECISION &&
      precision <= CLIPPER2_MAX_DEC_PRECISION) return;
    error_code |= precision_error_i; // non-fatal error
    DoError(precision_error_i);      // does nothing when exceptions are disabled
    precision = precision > 0 ? CLIPPER2_MAX_DEC_PRECISION : -CLIPPER2_MAX_DEC_PRECISION;
  }
```

### 4.4 `MAX_ENTITY_ID`

**AutoCAD DXF Group Codes in Numerical Order Reference**: https://help.autodesk.com/view/OARX/2024/ENU/?guid=GUID-3F0380A5-1C15-464D-BC66-2C5F094BCFB9

> | 5 | Entity handle; text string of up to 16 hexadecimal digits (fixed) |

> | 1005 | Entity handle in extended data; text string of up to 16 hexadecimal digits |

### 4.5 `MAX_HATCH_SCANLINES_PER_PATTERN_LINE` (hatch line generation bound)

**AutoCAD 2026 Help — HPMAXLINES**: https://help.autodesk.com/view/ACD/2026/ENU/index.html?guid=GUID-0DE22398-D77D-40C6-83CA-06A24581539A

> Sets the maximum number of hatch lines that are generated in a hatch operation.

> Initial value:100000

> Valid values are from 100 to 10,000,000.

### 4.6 `MAX_JSON_DEPTH`, `MAX_DOCUMENT_BYTES`, `MAX_JSON_VALUES` and byte/length bounds

No 2D CAD or geometric-kernel precedent was verified for these bounds; the precedents below are general-purpose JSON parsers (stated explicitly).

**simdjson** (Apache-2.0): https://raw.githubusercontent.com/simdjson/simdjson/master/include/simdjson/base.h

```cpp
/** By default, simdjson supports this many nested objects and arrays.
 * This is the default for parser::max_depth(). */
constexpr size_t DEFAULT_MAX_DEPTH = 1024;
```

```cpp
constexpr size_t SIMDJSON_MAX_DEPTH = SIMDJSON_MAXSIZE_BYTES/2;
```

Comment preceding `SIMDJSON_MAX_DEPTH`, verbatim (leading characters elided):

> […] is not reasonable and would be adversarial, but it serves as an upper bound for validation purposes.

**simdjson** (Apache-2.0): https://raw.githubusercontent.com/simdjson/simdjson/master/include/simdjson/generic/ondemand/parser.h

> The max_depth parameter is only relevant when the macro SIMDJSON_DEVELOPMENT_CHECKS is set to true. The document's instance current_depth() method should be used to monitor the parsing depth and limit it if desired.

**simdjson API documentation**: https://simdjson.org/api/4.6.4/classsimdjson_1_1_s_i_m_d_j_s_o_n___i_m_p_l_e_m_e_n_t_a_t_i_o_n_1_1ondemand_1_1parser.html

> The maximum depth of this parser (the most deeply nested objects and arrays it can process).

**simdjson API documentation (error codes)**: https://simdjson.org/api/4.6.4/namespacesimdjson.html — the `error_code` enumeration lists `DEPTH_ERROR` among `SUCCESS`, `CAPACITY`, `MEMALLOC`, `TAPE_ERROR`, `STRING_ERROR`, `T_ATOM_ERROR`, `F_ATOM_ERROR`, `N_ATOM_ERROR`.

**Jackson core `StreamReadConstraints`** (Apache-2.0): https://raw.githubusercontent.com/FasterXML/jackson-core/2.19/src/main/java/com/fasterxml/jackson/core/StreamReadConstraints.java

> Currently constrained aspects, with default settings, are:
> * Maximum Number value length: default 1000 (see `DEFAULT_MAX_NUM_LEN`)
> * Maximum String value length: default 20_000_000 (see `DEFAULT_MAX_STRING_LEN`)
> * Maximum Property name length: default 50_000 (see `DEFAULT_MAX_NAME_LEN`)
> * Maximum Nesting depth: default 1000 (see `DEFAULT_MAX_DEPTH`)
> * Maximum Document length: default `unlimited` (coded as `-1`, (see `DEFAULT_MAX_DOC_LEN`)
> * Maximum Token count: default `unlimited` (coded as `-1`, (see `DEFAULT_MAX_TOKEN_COUNT`)

```java
    public static final int DEFAULT_MAX_DEPTH = 1000;
```

```java
    public static final long DEFAULT_MAX_DOC_LEN = -1L;
```

---

## 5. Public umbrella header paired with a centralized policy header

### 5.1 Clipper2 — `clipper.h` umbrella over `clipper.core.h` (2D clipping kernel, BSL-1.0)

URL: https://raw.githubusercontent.com/AngusJohnson/Clipper2/main/CPP/Clipper2Lib/include/clipper2/clipper.h

```cpp
#include "clipper2/clipper.core.h"
#include "clipper2/clipper.engine.h"
#include "clipper2/clipper.offset.h"
#include "clipper2/clipper.rectclip.h"
#include "clipper2/clipper.minkowski.h"
#include "clipper2/clipper.triangulation.h"
```

License line of the same project, verbatim (from `clipper.core.h` header):

> License   :  https://www.boost.org/LICENSE_1_0.txt

Centralized constants and error handling in `clipper.core.h`: the `MAX_COORD` / `MIN_COORD` / `INVALID` / `MAX_DBL` / `CLIPPER2_MAX_DEC_PRECISION` / `PI` block, the error-string block and the `DoError` dispatcher quoted in sections 3.5, 4.1 and 4.3; verbatim dispatcher excerpt:

```cpp
    case range_error_i:
      throw Clipper2Exception(range_error);
```

```cpp
#ifndef PI
  static const double PI = 3.141592653589793238;
#endif
```

### 5.2 Boost.Geometry — `boost/geometry.hpp` umbrella (geometric kernel, BSL-1.0)

URL: https://raw.githubusercontent.com/boostorg/geometry/develop/include/boost/geometry.hpp

```cpp
#ifndef BOOST_GEOMETRY_HPP
#define BOOST_GEOMETRY_HPP

#include <boost/geometry/geometry.hpp>

#endif // BOOST_GEOMETRY_HPP
```

URL: https://raw.githubusercontent.com/boostorg/geometry/develop/include/boost/geometry/geometry.hpp

```cpp
// Shortcut to include all header files

#include <boost/geometry/core/closure.hpp>
#include <boost/geometry/core/coordinate_dimension.hpp>
#include <boost/geometry/core/coordinate_system.hpp>
#include <boost/geometry/core/coordinate_type.hpp>
#include <boost/geometry/core/cs.hpp>
#include <boost/geometry/core/geometry_types.hpp>
#include <boost/geometry/core/interior_type.hpp>
#include <boost/geometry/core/point_order.hpp>
#include <boost/geometry/core/point_type.hpp>
#include <boost/geometry/core/ring_type.hpp>
#include <boost/geometry/core/tag.hpp>
#include <boost/geometry/core/tag_cast.hpp>
#include <boost/geometry/core/tags.hpp>
#include <boost/geometry/core/visit.hpp>
```

### 5.3 OpenCASCADE — `Precision` as a centralized tolerance provider (reference manual only)

URL: https://occt3d.com/dev/doc/refman/html/class_precision.html

> The Precision package offers a set of functions defining precision criteria for use in conventional situations when comparing two numbers.

> `#include <Precision.hxx>`

### 5.4 ezdxf — module-level tolerance constants (MIT)

URL: https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/_construct.py

```python
# Copyright (c) 2011-2024, Manfred Moitzi
# License: MIT License
```

```python
TOLERANCE = 1e-10
RAD_ABS_TOL = 1e-15
DEG_ABS_TOL = 1e-13
```

URL: https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/_vector.py

```python
ABS_TOL = 1e-12
isclose = partial(math.isclose, abs_tol=ABS_TOL)
```

---

## 6. Items with fewer or no verified precedents

Verified precedents exist for (2+ systems): `nearly_equal` / `is_zero`-style comparison (Boost.Geometry, ezdxf, OpenCASCADE, plus PEP 485 for non-finite rules); `GEOMETRIC_EPS` (OpenCASCADE, ezdxf, Boost.Geometry, Shapely); `ANGLE_EPS` / `ANGLE_ABS` (OpenCASCADE, ezdxf); `PARALLEL_REL_TOL` / `DET_EPS` / `DENOM_EPS` (ezdxf, OpenCASCADE); `MIN_LEN_SQ` / `NORMALIZATION_EPS` (ezdxf); `AREA_EPS` (Clipper2, ezdxf); `TESSELLATION_CHORD_ERROR` (ezdxf); `TEXT_WIDTH_FACTOR` (ezdxf); `INV_SQRT_2` (Boost.Math, C++ `<numbers>` list); `MAX_COORDINATE` (Clipper2, Shapely); `MAX_DIM_PRECISION` (AutoCAD LUPREC/DIMDEC, Clipper2); `MAX_ENTITY_ID` (AutoCAD DXF group code 5); `MAX_HATCH_SCANLINES_PER_PATTERN_LINE` (AutoCAD HPMAXLINES); umbrella header pattern (Clipper2, Boost.Geometry).

Fewer than two verified precedents, or none:

- `checked_floor_to_int64`, `checked_ceil_to_int64`, `checked_floor_to_size`, `checked_ceil_to_size`, `checked_stream_size` — no 2D CAD / geometric-kernel precedent verified; only C++ standard-library (`std::floor`, `std::lround`/`std::llround`), `std::streamsize` and Boost.NumericConversion `numeric_cast` documentation was verified.
- `UNDERFLOW_EPS` — no verified precedent.
- `MIN_ARC_STEP_RAD` — no verified precedent (ezdxf documents sagitta-driven segment counts only).
- `DIM_CHAIN_MERGE_DIST` — no verified precedent.
- `MAX_SAFE_INTEGRAL` — one CAD-side data point (Clipper2 `int64_t` coordinate model) and one general-purpose source (MDN `Number.MAX_SAFE_INTEGER`).
- `MAX_ENTITIES` — no verified precedent.
- `MAX_CONSTRAINTS` — no verified precedent.
- `MAX_HATCH_SEGMENTS`, `MAX_HATCH_EDGE_TESTS` — no verified precedent (only the AutoCAD hatch-line count bound HPMAXLINES).
- `MAX_SNAP_PAIR_TESTS` — no verified precedent.
- `MAX_UNDO_BYTES` — no verified precedent.
- `MAX_SIMPLE_CHECK_VERTICES` — no verified precedent (Shapely documents `is_valid` without a vertex cap).
- `MAX_DOCUMENT_BYTES` — no CAD precedent; general-purpose only (Jackson `DEFAULT_MAX_DOC_LEN`, simdjson capacity).
- `MAX_JSON_DEPTH` — no CAD precedent; general-purpose only (simdjson `DEFAULT_MAX_DEPTH` / `DEPTH_ERROR`, Jackson `DEFAULT_MAX_DEPTH`).
- `MAX_JSON_VALUES` — no CAD precedent; general-purpose only (Jackson `DEFAULT_MAX_TOKEN_COUNT`).
- `MAX_SEMANTIC_KEY_BYTES`, `MAX_SEMANTIC_TEXT_BYTES`, `MAX_SEMANTIC_LIST_ITEMS`, `MAX_SEMANTIC_FIELDS`, `MAX_SEMANTIC_BYTES` — no CAD precedent; general-purpose only (Jackson string / property-name length defaults).

Not verified on the access date: cppreference `std::streamsize` page (bot-verification interstitial returned instead of page text); cplusplus.com `numeric_limits::denorm_min` page (HTTP 404); Autodesk DXF group-code table row for group code 41 (the fetched page text contained the handle rows but no width-factor row); ezdxf source definitions of `arc_segment_count` / `arc_chord_length` (only the rendered documentation text was verified).

---

## Sources (all accessed 2026-12-11)

1. https://raw.githubusercontent.com/AngusJohnson/Clipper2/main/CPP/Clipper2Lib/include/clipper2/clipper.core.h
2. https://raw.githubusercontent.com/AngusJohnson/Clipper2/main/CPP/Clipper2Lib/include/clipper2/clipper.h
3. https://raw.githubusercontent.com/boostorg/geometry/develop/include/boost/geometry/util/math.hpp
4. https://raw.githubusercontent.com/boostorg/geometry/develop/include/boost/geometry.hpp
5. https://raw.githubusercontent.com/boostorg/geometry/develop/include/boost/geometry/geometry.hpp
6. https://raw.githubusercontent.com/boostorg/math/develop/include/boost/math/constants/constants.hpp
7. https://www.boost.org/doc/libs/1_87_0/libs/numeric/conversion/doc/html/boost_numericconversion/improved_numeric_cast__.html
8. https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/_construct.py
9. https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/_vector.py
10. https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/entities/text.py
11. https://ezdxf.readthedocs.io/en/stable/math/core.html
12. https://ezdxf.readthedocs.io/en/stable/dxfentities/arc.html
13. https://occt3d.com/dev/doc/refman/html/class_precision.html
14. https://en.cppreference.com/w/cpp/numeric/math/floor
15. https://en.cppreference.com/w/cpp/numeric/math/round
16. https://en.cppreference.com/w/cpp/numeric/constants
17. https://cplusplus.com/reference/ios/streamsize/
18. https://peps.python.org/pep-0485/
19. https://shapely.readthedocs.io/en/stable/reference/shapely.set_precision.html
20. https://developer.mozilla.org/en-US/docs/Web/JavaScript/Reference/Global_Objects/Number/MAX_SAFE_INTEGER
21. https://help.autodesk.com/view/ACD/2026/ENU/index.html?guid=GUID-0DE22398-D77D-40C6-83CA-06A24581539A
22. https://help.autodesk.com/view/ACD/2026/ENU/index.html?guid=GUID-5FFF39D6-EFC7-49F5-B56A-6023EB5C0DE7
23. https://help.autodesk.com/view/ACD/2026/ENU/index.html?guid=GUID-8F311450-A848-4682-81A5-D0EC6E3499C9
24. https://help.autodesk.com/view/OARX/2024/ENU/?guid=GUID-3F0380A5-1C15-464D-BC66-2C5F094BCFB9
25. https://raw.githubusercontent.com/simdjson/simdjson/master/include/simdjson/base.h
26. https://raw.githubusercontent.com/simdjson/simdjson/master/include/simdjson/generic/ondemand/parser.h
27. https://simdjson.org/api/4.6.4/classsimdjson_1_1_s_i_m_d_j_s_o_n___i_m_p_l_e_m_e_n_t_a_t_i_o_n_1_1ondemand_1_1parser.html
28. https://simdjson.org/api/4.6.4/namespacesimdjson.html
29. https://raw.githubusercontent.com/FasterXML/jackson-core/2.19/src/main/java/com/fasterxml/jackson/core/StreamReadConstraints.java
