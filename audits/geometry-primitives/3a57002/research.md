# External Research: 2D Geometry Primitives in Other CAD Systems and Geometric Kernels

Unit under research: geometry-primitives
API names researched (no access to the unit's own source): Point2D, Bounds2D, ResolveBudget,
nearly_equals, normalized, distance_to, distance_to_sq, exact_equal, dot, cross, length,
length_sq, perpendicular, expand (bounds), contains, intersects, is_empty, width, height,
area, center, reset.

All pages and files below were read on 2026-12-13 (access date for every quote in this
report). Only external systems are described here; no claim is made about the audited unit.

## 1. Sources consulted

| System | Kind | License / access rule used | Reference type | URL |
| --- | --- | --- | --- | --- |
| Clipper2 (AngusJohnson) | 2D polygon clipping / boolean library (2D CAD kernel) | BSL-1.0 (permissive) | source read | https://raw.githubusercontent.com/AngusJohnson/Clipper2/main/CPP/Clipper2Lib/include/clipper2/clipper.core.h and https://raw.githubusercontent.com/AngusJohnson/Clipper2/main/CPP/Clipper2Lib/include/clipper2/clipper.engine.h |
| Apache Commons Geometry | Euclidean 2D/3D geometry library | Apache-2.0 (permissive) | source read | https://github.com/apache/commons-geometry (commons-geometry-core, commons-geometry-euclidean) |
| Flatten.js (alexbol99/flatten-js) | 2D geometry library for SVG/CAD shapes | MIT (permissive) | source read | https://raw.githubusercontent.com/alexbol99/flatten-js/master/src/classes/point.js , vector.js , box.js and https://raw.githubusercontent.com/alexbol99/flatten-js/master/src/utils/utils.js |
| Boost.Geometry | computational geometry kernel | BSL-1.0 (permissive) | official documentation | https://www.boost.org/latest/libs/geometry/doc/html/geometry/reference.html |
| ezdxf (mozman) | 2D CAD (DXF) library | MIT (permissive) | source read | https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/_vector.py and .../math/bbox.py |
| JTS (LocationTech) | 2D topology library | EPL-1.0, official javadoc only (no source read) | official documentation | https://locationtech.github.io/jts/javadoc/org/locationtech/jts/geom/Envelope.html |
| Qt (QRectF) | 2D graphics geometry types | LGPL/commercial, official documentation only | official documentation | https://doc.qt.io/qt-6/qrectf.html |
| Open CASCADE Technology | geometric modeling kernel | LGPL, official documentation only | official documentation (mirror of the OCCT Reference Manual) | https://occt3d.com/dev/doc/refman/html/class_precision.html |
| CGAL | 2D/3D geometry kernel | GPL/LGPL, official documentation only | official documentation | https://doc.cgal.org/latest/Polygon/classCGAL_1_1Polygon__2.html and https://doc.cgal.org/latest/Polygon/index.html |
| QCAD | 2D CAD application, C++ API | GPL, official API documentation only | official documentation | https://www.qcad.org/api/classes/RPoint/ |

Shapely (BSD-3) was attempted for the same concepts, but its reference pages
(shapely.readthedocs.io/en/stable/reference/shapely.html and .../en/latest/...) returned
"Documentation page not found" on 2026-12-13, so no Shapely claim is made anywhere in this
report.

## 2. Point2D (2D point type)

### Clipper2

Clipper2 uses a single templated point struct for integer and floating point coordinates:

```cpp
  //nb: using 'using' here (instead of typedef) as they can be used in templates
  using Point64 = Point<int64_t>;
  using PointD = Point<double>;
```

Source: https://raw.githubusercontent.com/AngusJohnson/Clipper2/main/CPP/Clipper2Lib/include/clipper2/clipper.core.h (accessed 2026-12-13)

Exact equality is the default `operator==` on coordinates, with no tolerance:

```cpp
    friend bool operator==(const Point& a, const Point& b)
    {
      return a.x == b.x && a.y == b.y;
    }

    friend bool operator!=(const Point& a, const Point& b)
    {
      return !(a == b);
    }
```

Source: same URL (accessed 2026-12-13)

The struct also provides arithmetic and sign operations on the two components only:

```cpp
    inline Point operator+(const Point& b) const
    {
      return Point(x + b.x, y + b.y);
    }

    inline Point operator-(const Point& b) const
    {
      return Point(x - b.x, y - b.y);
    }

    inline void Negate() { x = -x; y = -y; }
```

Source: same URL (accessed 2026-12-13)

### Apache Commons Geometry

The 2D point role is carried by `Vector2D`; the euclidean module's twod package contains
`Bounds2D.java`, `Vector2D.java` and `LinecastPoint2D.java` (package listing read from the
repository tree on 2026-12-13), while a generic point contract exists in the core module:

```java
public interface Point<P extends Point<P>> extends Spatial {

    /** Compute the distance between this point and another point.
     * @param p second point
     * @return the distance between this point and p
     */
    double distance(P p);
}
```

Source: https://raw.githubusercontent.com/apache/commons-geometry/master/commons-geometry-core/src/main/java/org/apache/commons/geometry/core/Point.java (accessed 2026-12-13)

### Flatten.js

```javascript
    /**
     * Returns true if points are equal up to [Flatten.Utils.DP_TOL]{@link DP_TOL} tolerance
     * @param {Point} pt Query point
     * @returns {boolean}
     */
    equalTo(pt) {
        return Flatten.Utils.EQ(this.x, pt.x) && Flatten.Utils.EQ(this.y, pt.y);
    }
```

Source: https://raw.githubusercontent.com/alexbol99/flatten-js/master/src/classes/point.js (accessed 2026-12-13)

### ezdxf

ezdxf names its 2D vector type `Vec2` and offers a component-wise closeness test:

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

Source: https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/_vector.py (accessed 2026-12-13)

### QCAD

The QCAD API reference describes its point type as:

```text
|RPoint|Low-level mathematical representation of a point.|
```

Source: https://www.qcad.org/api/classes/ (accessed 2026-12-13)

The RPoint class page lists only a length accessor among the numeric primitives:

```text
`virtual double RPoint::getLength() const`
```

Source: https://www.qcad.org/api/classes/RPoint/ (accessed 2026-12-13)

## 3. Bounds2D (axis aligned bounding box)

### Clipper2

Clipper2 models the box as `Rect<T>` with four component fields and an explicit invalid
sentinel:

```cpp
  template <typename T>
  struct Rect {
    T left;
    T top;
    T right;
    T bottom;

    Rect(T l, T t, T r, T b) :
      left(l),
      top(t),
      right(r),
      bottom(b) {}

    Rect(bool is_valid = true)
    {
      if (is_valid)
      {
        left = right = top = bottom = 0;
      }
      else
      {
        left = top = (std::numeric_limits<T>::max)();
        right = bottom = std::numeric_limits<T>::lowest();
      }
    }
```

Source: https://raw.githubusercontent.com/AngusJohnson/Clipper2/main/CPP/Clipper2Lib/include/clipper2/clipper.core.h (accessed 2026-12-13)

```cpp
    static Rect<T> InvalidRect()
    {
      return {
        (std::numeric_limits<T>::max)(),
        (std::numeric_limits<T>::max)(),
        std::numeric_limits<T>::lowest(),
        std::numeric_limits<T>::lowest() };
    }

    bool IsValid() const { return left != (std::numeric_limits<T>::max)(); }
```

Source: same URL (accessed 2026-12-13)

### Apache Commons Geometry

The bounds type is `Bounds2D`, and the shared contract in `AbstractBounds` states the
containment rule and the strictness of floating point comparisons:

```java
    /** Return true if the given point is strictly within or on the boundary of the bounding box.
     * In other words, true is returned if <code>p<sub>t</sub> &gt;= min<sub>t</sub></code> and
     * <code>p<sub>t</sub> &lt;= max<sub>t</sub></code> for each coordinate value <code>t</code>.
     * Floating point comparisons are strict; values are considered equal only if they match exactly.
     * @param pt the point to check
     * @return true if the given point is strictly within or on the boundary of the instance
     * @see #contains(EuclideanVector, Precision.DoubleEquivalence)
     */
    public abstract boolean contains(P pt);
```

Source: https://raw.githubusercontent.com/apache/commons-geometry/master/commons-geometry-euclidean/src/main/java/org/apache/commons/geometry/euclidean/AbstractBounds.java (accessed 2026-12-13)

A second overload takes an explicit precision context:

```java
    /** Return true if the given point is within or on the boundary of the bounding box, using the given
     * precision context for floating point comparisons. This is similar to {@link #contains(EuclideanVector)}
     * but allows points that may be strictly outside of the box due to floating point errors to be considered
     * inside.
     * @param pt the point to check
     * @param precision precision context used to compare floating point values
     * @return if the given point is within or on the boundary of the bounds, as determined
     *      by the given precision context
     * @see #contains(EuclideanVector, Precision.DoubleEquivalence)
     */
    public abstract boolean contains(P pt, Precision.DoubleEquivalence precision);
```

Source: same URL (accessed 2026-12-13)

### Flatten.js

The box type stores four coordinates that start out undefined, i.e. an "empty" box is
represented by undefined members rather than by a flag:

```javascript
    constructor(xmin = undefined, ymin = undefined, xmax = undefined, ymax = undefined) {
```

Source: https://raw.githubusercontent.com/alexbol99/flatten-js/master/src/classes/box.js (accessed 2026-12-13)

### ezdxf

ezdxf uses infinity as the "no bounds yet" sentinel and tests it explicitly:

```python
    def has_data(self) -> bool:
        """Returns ``True`` if the bonding box has known limits."""
        return math.isfinite(self.extmin.x)
```

Source: https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/bbox.py (accessed 2026-12-13)

```python
class BoundingBox(AbstractBoundingBox[Vec3]):
    __slots__ = ("extmin", "extmax")

    def __init__(self, vertices: Optional[Iterable[UVec]] = None):
        self.extmin = Vec3(math.inf, math.inf, math.inf)
        self.extmax = self.extmin
```

Source: same URL (accessed 2026-12-13)

### JTS

The JTS envelope keeps null (empty) state separate from numeric extents:

```text
| `void` | `init()`Initialize to a null `Envelope`.
| `boolean` | `isNull()`Returns `true` if this `Envelope` is a "null" envelope.
| `void` | `setToNull()`Makes this `Envelope` a "null" envelope, that is, the envelope of the empty geometry.
```

Source: https://locationtech.github.io/jts/javadoc/org/locationtech/jts/geom/Envelope.html (accessed 2026-12-13)

### Boost.Geometry

The Boost box model is defined by two corner points:

```text
Box is always described by a min_corner() and a max_corner() point. If another rectangle is used, use linear_ring or polygon.
```

Source: https://www.boost.org/latest/libs/geometry/doc/html/geometry/reference/models/model_box.html (accessed 2026-12-13)

The same page documents the default construction state:

```text
box () Default constructor, no initialization.
```

Source: same URL (accessed 2026-12-13)

### Qt

Qt's QRectF exposes `isNull()` and `isValid()` next to `isEmpty()`, distinguishing a
null rectangle from an empty one:

```text
The isEmpty() function returns `true` if the rectangle's width or height is less than, or equal to, 0. Note that an empty rectangle is not valid: The isValid() function returns `true` if both width and height is larger than 0. A null rectangle (isNull() == true) on the other hand, has both width and height set to 0.
```

Source: https://doc.qt.io/qt-6/qrectf.html (accessed 2026-12-13)

## 4. ResolveBudget (bounded resolution work / iteration or tolerance budget)

No 2D CAD system or geometric kernel examined in this study exposes an API carrying the
name "ResolveBudget" or an equivalent object that explicitly counts down remaining
resolution work. The documented mechanisms in the same systems that bound the amount of
geometric work are listed below.

### Open CASCADE Technology (tolerance that bounds iterative convergence)

OCCT defines a ladder of tolerances, and documents the intersection tolerance explicitly in
terms of iteration effort:

```text
Returns the precision value in real space, frequently used by intersection algorithms to decide that a solution is reached. This function provides an acceptable level of precision for an intersection process to define the adjustment limits. The tolerance of intersection is designed to ensure that a point computed by an iterative algorithm as the intersection between two curves is indeed on the intersection. It is obvious that two tangent curves are close to each other, on a large distance. An iterative algorithm of intersection may find points on these curves within the scope of the confusion tolerance, but still far from the true intersection point. In order to force the intersection algorithm to continue the iteration process until a correct point is found on the tangent objects, the tolerance of intersection must be smaller than the tolerance of confusion. On the other hand, the tolerance of intersection must be large enough to minimize the time required by the process to converge to a solution. The tolerance of intersection is equal to : Precision::Confusion() / 100. (that is, 1.e-9).
```

Source: https://occt3d.com/dev/doc/refman/html/class_precision.html (accessed 2026-12-13)

The approximation tolerance documents the same accuracy-versus-work trade-off:

```text
Returns the precision value in real space, frequently used by approximation algorithms. This function provides an acceptable level of precision for an approximation process to define adjustment limits. The tolerance of approximation is designed to ensure an acceptable computation time when performing an approximation process. That is why the tolerance of approximation is greater than the tolerance of confusion. The tolerance of approximation is equal to : Precision::Confusion() * 10. (that is, 1.e-6). You may use a smaller tolerance in an approximation algorithm, but this option might be costly.
```

Source: same URL (accessed 2026-12-13)

And the machine-level limit is kept separate from the application-level tolerances:

```text
Returns a precision value at machine epsilon level, used for low-level numerical computations and floating-point comparisons. Unlike the geometric tolerances (Confusion, Intersection, Approximation) which are application-level values for modeling operations, this value represents the fundamental limit of floating-point arithmetic precision.
```

Source: same URL (accessed 2026-12-13)

### Boost.Geometry (bounded allowance in offsetting)

Boost.Geometry expresses a bound as a multiplier of the operation distance, in the join
strategy for buffered corners:

```text
This strategy can be used as JoinStrategy for the buffer algorithm. It creates a sharp corners around each convex vertex. It can be applied for (multi)linestrings and (multi)polygons. If corners are sharp by themselves, the miters might become very long. Therefore there is a limit (miter_limit), in terms of the used distance, which limits their length. The miter is not changed to a bevel form (as done in some other software), it is just adapted to the specified miter_limit but keeps its miter form. If the buffer distance is 5.0, and the miter limit is 2.0, generated points will be located at a distance of at most 10.0 (2*5) units.
```

Source: https://www.boost.org/latest/libs/geometry/doc/html/geometry/reference/strategies/strategy_buffer_join_miter.html (accessed 2026-12-13)

### Clipper2 (decimal precision as the working resolution)

Clipper2's floating point engine converts to a scaled integer representation whose
resolution is set by a decimal precision parameter:

```cpp
		explicit ClipperD(int precision = 2) : ClipperBase()
		{
			CheckPrecisionRange(precision, error_code_);
			// to optimize scaling / descaling precision
			// set the scale to a power of double's radix (2) (#25)
			scale_ = std::pow(std::numeric_limits<double>::radix,
				std::ilogb(std::pow(10, precision)) + 1);
			invScale_ = 1 / scale_;
		}
```

Source: https://raw.githubusercontent.com/AngusJohnson/Clipper2/main/CPP/Clipper2Lib/include/clipper2/clipper.engine.h (accessed 2026-12-13)

No iteration counter, iteration limit, or "budget" member was found in the engine header
read on 2026-12-13; the only precision control present in that file is the constructor
shown above.

### Apache Commons Geometry (precision context object)

Commons Geometry passes a precision context object into the comparison methods instead of
a work budget:

```java
    /** Return true if the bounding box has non-zero size along each coordinate axis, as
     * evaluated by the given precision context.
     * @param precision precision context used for floating point comparisons
     * @return true if the bounding box has non-zero size along each coordinate axis
     */
    public abstract boolean hasSize(Precision.DoubleEquivalence precision);
```

Source: https://raw.githubusercontent.com/apache/commons-geometry/master/commons-geometry-euclidean/src/main/java/org/apache/commons/geometry/euclidean/AbstractBounds.java (accessed 2026-12-13)

## 5. nearly_equals

### Apache Commons Geometry

Commons Geometry separates exact equality from tolerance based equality: `equals(Object)` is
exact, while `eq(...)` takes a precision context.

```java
    @Override
    public boolean eq(final Vector2D vec, final Precision.DoubleEquivalence precision) {
        return precision.eq(x, vec.x) &&
                precision.eq(y, vec.y);
    }
```

Source: https://raw.githubusercontent.com/apache/commons-geometry/master/commons-geometry-euclidean/src/main/java/org/apache/commons/geometry/euclidean/twod/Vector2D.java (accessed 2026-12-13)

### Flatten.js

Flatten.js uses a single global tolerance for comparisons:

```javascript
/**
 * Floating point comparison tolerance.
 * Default value is 0.000001 (10e-6)
 * @type {number}
 */
let DP_TOL = 0.000001;
```

```javascript
/**
 * Returns *true* if two values are equal up to DP_TOL
 * @param {number} x
 * @param {number} y
 * @return {boolean}
 */
export function EQ(x, y) {
    return (x - y < DP_TOL && x - y > -DP_TOL);
}
```

Source: https://raw.githubusercontent.com/alexbol99/flatten-js/master/src/utils/utils.js (accessed 2026-12-13)

The same file also defines the zero test used for degenerate vectors:

```javascript
/**
 * Returns *true* if value comparable to zero
 * @param {number} x
 * @param {number} y
 * @return {boolean}
 */
export function EQ_0(x) {
    return (x < DP_TOL && x > -DP_TOL);
}
```

Source: same URL (accessed 2026-12-13)

### ezdxf

ezdxf uses the Python `math.isclose` convention with both relative and absolute
tolerances, as quoted in section 2 (defaults `rel_tol: float = 1e-9, abs_tol: float = 1e-12`).

### Open CASCADE Technology

OCCT uses named tolerance constants instead of a comparison helper:

```text
Returns the recommended precision value when checking coincidence of two points in real space. The tolerance of confusion is used for testing a 3D distance
```

Source: https://occt3d.com/dev/doc/refman/html/class_precision.html (accessed 2026-12-13)

### Qt

Qt documents the empty/valid distinction that follows from its width and height accessors
(quoted in section 3 and section 14) and links the comparison of rectangle sizes to those
accessors rather than to a tolerance object.

### JTS

The JTS envelope comparison methods are exact comparisons on doubles; the tolerance based
entry point in the same library is `Geometry.equalsExact(other, tolerance)`, whose javadoc
was not retrievable from the pages reachable on 2026-12-13, so no JTS tolerance quote is
included here.

## 6. normalized (direction vector scaled to unit length)

### Apache Commons Geometry

Commons Geometry offers a throwing variant and a null returning variant, and documents the
failure domain for both:

```java
    /** Get a normalized vector aligned with the instance. The returned
     * vector has a magnitude of 1.
     * @return normalized vector
     * @throws IllegalArgumentException if the norm is zero, NaN, or infinite
     * @see #normalizeOrNull()
     */
    V normalize();
```

```java
    /** Attempt to compute a normalized vector aligned with the instance, returning {@code null} if
     * such a vector cannot be computed. This method is equivalent to {@link #normalize()}
     * but returns null instead of throwing an exception on failure.
     * @return normalized vector or {@code null} if such a vector cannot be computed, i.e. if the
     *      norm is zero, NaN, or infinite
     * @see #normalize()
     */
    V normalizeOrNull();
```

Source: https://raw.githubusercontent.com/apache/commons-geometry/master/commons-geometry-core/src/main/java/org/apache/commons/geometry/core/Vector.java (accessed 2026-12-13)

### Flatten.js

Flatten.js throws a dedicated error code for the zero length case:

```javascript
    /**
     * Returns unit vector.<br/>
     * Throw error if given vector has zero length
     * @returns {Vector}
     */
    normalize() {
        if (this.isZeroLength()) {
            throw Errors.ZERO_DIVISION;
        }
        return (new Flatten.Vector(this.x / this.length, this.y / this.length));
    }
```

Source: https://raw.githubusercontent.com/alexbol99/flatten-js/master/src/classes/vector.js (accessed 2026-12-13)

### ezdxf

ezdxf normalizes with a target length parameter and divides by the magnitude:

```python
    def normalize(self, length: float = 1.0) -> Vec2:
        return self.__mul__(length / self.magnitude)
```

Source: https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/_vector.py (accessed 2026-12-13)

### Clipper2, Boost.Geometry

Clipper2 exposes `Negate()` on the point struct (quoted in section 2) but no unit-length
normalization helper was found in `clipper.core.h` on 2026-12-13. Boost.Geometry's algorithm
reference lists no `normalize` algorithm; the closest documented item is the
`withNorm` style operation exposed by Commons Geometry, quoted above.

## 7. distance_to and distance_to_sq

### Apache Commons Geometry

The squared distance is defined as an operation that avoids building an intermediate
vector:

```java
    /** Compute the square of the distance between the instance and another vector.
     * <p>Calling this method is equivalent to calling:
     * <code>q.subtract(p).getNormSq()</code> except that no intermediate
     * vector is built</p>
     * @see #normSq()
     * @param v second vector
     * @return the square of the distance between the instance and p
     */
    double distanceSq(V v);
```

Source: https://raw.githubusercontent.com/apache/commons-geometry/master/commons-geometry-core/src/main/java/org/apache/commons/geometry/core/Vector.java (accessed 2026-12-13)

### Clipper2

Clipper2 provides the squared distance as a free function and does not provide a
non-squared counterpart in the same header:

```cpp
  template <typename T>
  inline double DistanceSqr(const Point<T> pt1, const Point<T> pt2)
  {
    return Sqr(pt1.x - pt2.x) + Sqr(pt1.y - pt2.y);
  }
```

Source: https://raw.githubusercontent.com/AngusJohnson/Clipper2/main/CPP/Clipper2Lib/include/clipper2/clipper.core.h (accessed 2026-12-13)

### Flatten.js

Flatten.js returns distance and shortest segment together:

```javascript
    /**
     * Calculate distance and shortest segment from point to shape and return as array [distance, shortest segment]
     * @param {Shape} shape Shape of the one of supported types Point, Line, Circle, Segment, Arc, Box, Polygon or Planar Set
     * @returns {number} distance from point to shape
     * @returns {Segment} shortest segment between point and shape (started at point, ended at shape)
     */
    distanceTo(shape) {
        if (shape instanceof Point) {
            let dx = shape.x - this.x;
            let dy = shape.y - this.y;
            return [Math.sqrt(dx * dx + dy * dy), new Flatten.Segment(this, shape)];
        }
```

Source: https://raw.githubusercontent.com/alexbol99/flatten-js/master/src/classes/point.js (accessed 2026-12-13)

### ezdxf

```python
    def distance(self, other: UVec) -> float:
        """Returns distance between `self` and `other` vector."""
        return v.__sub__(self).magnitude
```

Source: https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/_vector.py (accessed 2026-12-13)

### Boost.Geometry

```text
The free function distance calculates the distance between two geometries. It uses the default strategy, based on the coordinate system of the geometry.
```

Source: https://www.boost.org/latest/libs/geometry/doc/html/geometry/reference/algorithms/distance/distance_2.html (accessed 2026-12-13)

## 8. exact_equal

### Clipper2

Exact equality is the coordinate-wise `operator==` quoted in section 2.

### Apache Commons Geometry

Commons Geometry keeps the exact `equals(Object)` and the tolerance based `eq(...)` as
separate operations (both quoted in section 5), and states the exactness rule in the bounds
contract:

```text
Floating point comparisons are strict; values are considered equal only if they match exactly.
```

Source: https://raw.githubusercontent.com/apache/commons-geometry/master/commons-geometry-euclidean/src/main/java/org/apache/commons/geometry/euclidean/AbstractBounds.java (accessed 2026-12-13)

### Flatten.js

Flatten.js exposes only one equality predicate for points, and that predicate is tolerance
based (quoted in section 2):

```javascript
    equalTo(pt) {
        return Flatten.Utils.EQ(this.x, pt.x) && Flatten.Utils.EQ(this.y, pt.y);
    }
```

Source: https://raw.githubusercontent.com/alexbol99/flatten-js/master/src/classes/point.js (accessed 2026-12-13)

### ezdxf

ezdxf provides both a plain equality operator and the separate closeness test:

```python
    def __eq__(self, other: UVec) -> bool:
```

```python
    def isclose(
        self, other: UVec, *, rel_tol: float = 1e-9, abs_tol: float = 1e-12
    ) -> bool:
```

Source: https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/_vector.py (accessed 2026-12-13)

### Boost.Geometry

Boost.Geometry's `equals` is a spatial (point set) comparison, not a coordinate comparison:

```text
The free function equals checks if the first geometry is spatially equal the second geometry. Spatially equal means that the same point set is included. A box can therefore be spatially equal to a ring or a polygon, or a linestring can be spatially equal to a multi-linestring or a segment. This only works theoretically, not all combinations are implemented yet.
```

Source: https://www.boost.org/latest/libs/geometry/doc/html/geometry/reference/algorithms/equals/equals_2.html (accessed 2026-12-13)

## 9. dot

### Clipper2

```cpp
  template <typename T>
  inline double DotProduct(const Point<T>& vec1, const Point<T>& vec2)
  {
    return static_cast<double>(vec1.x * vec2.x) + static_cast<double>(vec1.y * vec2.y);
  }
```

Source: https://raw.githubusercontent.com/AngusJohnson/Clipper2/main/CPP/Clipper2Lib/include/clipper2/clipper.core.h (accessed 2026-12-13)

Clipper2 also provides the chained three point form:

```cpp
  template <typename T>
  inline double DotProduct(const Point<T>& pt1, const Point<T>& pt2, const Point<T>& pt3) {
    return (static_cast<double>(pt2.x - pt1.x) * static_cast<double>(pt3.x - pt2.x) +
      static_cast<double>(pt2.y - pt1.y) * static_cast<double>(pt3.y - pt2.y));
  }
```

Source: same URL (accessed 2026-12-13)

### Apache Commons Geometry

```java
    /** Compute the dot-product of the instance and another vector.
     * @param v second vector
     * @return the dot product (this &middot; v)
     */
    double dot(V v);
```

Source: https://raw.githubusercontent.com/apache/commons-geometry/master/commons-geometry-core/src/main/java/org/apache/commons/geometry/core/Vector.java (accessed 2026-12-13)

### Flatten.js

```javascript
    /**
     * Returns scalar product (dot product) of two vectors <br/>
     * <code>dot_product = (this * v)</code>
     * @param {Vector} v Other vector
     * @returns {number}
     */
    dot(v) {
        return (this.x * v.x + this.y * v.y);
    }
```

Source: https://raw.githubusercontent.com/alexbol99/flatten-js/master/src/classes/vector.js (accessed 2026-12-13)

### ezdxf

```python
    def dot(self, other: UVec) -> float:
        """Dot operator: `self` . `other`

        Args:
            other: :class:`Vec3` compatible object
        """
        x, y, z = self.decompose(other)
        return self._x * x + self._y * y + self._z * z
```

Source: https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/_vector.py (accessed 2026-12-13)

### Boost.Geometry

```text
Computes the dot product (or scalar product) of 2 vectors (points).
```

Source: https://www.boost.org/latest/libs/geometry/doc/html/geometry/reference/arithmetic/dot_product.html (accessed 2026-12-13)

## 10. cross

### Clipper2

Clipper2 has separate overloads for the two-vector cross product and for the three point
orientation form:

```cpp
  template <typename T>
  inline double CrossProduct(const Point<T>& vec1, const Point<T>& vec2)
  {
    return static_cast<double>(vec1.y * vec2.x) - static_cast<double>(vec2.y * vec1.x);
  }
```

```cpp
  template <typename T>
  inline double CrossProduct(const Point<T>& pt1, const Point<T>& pt2, const Point<T>& pt3) {
    return (static_cast<double>(pt2.x - pt1.x) * static_cast<double>(pt3.y -
      pt2.y) - static_cast<double>(pt2.y - pt1.y) * static_cast<double>(pt3.x - pt2.x));
  }
```

Source: https://raw.githubusercontent.com/AngusJohnson/Clipper2/main/CPP/Clipper2Lib/include/clipper2/clipper.core.h (accessed 2026-12-13)

Clipper2 also exposes a sign only variant used for point-in-polygon tests:

```cpp
  template<typename T>
  inline int CrossProductSign(const Point<T>& pt1, const Point<T>& pt2, const Point<T>& pt3)
  {
```

Source: same URL (accessed 2026-12-13)

### Flatten.js

```javascript
    /**
     * Returns vector product (cross product) of two vectors <br/>
     * <code>cross_product = (this x v)</code>
     * @param {Vector} v Other vector
     * @returns {number}
     */
    cross(v) {
        return (this.x * v.y - this.y * v.x);
    }
```

Source: https://raw.githubusercontent.com/alexbol99/flatten-js/master/src/classes/vector.js (accessed 2026-12-13)

### ezdxf

```python
    def cross(self, other: UVec) -> Vec3:
        """Cross operator: `self` x `other`

        Args:
            other: :class:`Vec3` compatible object
        """
        return self.__class__(
            self._y * z - self._z * y,
            self._z * x - self._x * z,
            self._x * y - self._y * x,
        )
```

Source: https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/_vector.py (accessed 2026-12-13)

### Apache Commons Geometry

Commons Geometry does not expose a cross product method on `Vector2D`; the signed area of the
parallelogram formed by two vectors is exposed instead:

```java
    /** Compute the signed area of the parallelogram with sides formed by this instance
     * and the given vector.
```

Source: https://raw.githubusercontent.com/apache/commons-geometry/master/commons-geometry-euclidean/src/main/java/org/apache/commons/geometry/euclidean/twod/Vector2D.java (accessed 2026-12-13)

## 11. length and length_sq

### Apache Commons Geometry

```java
    /** Get the L<sub>2</sub> norm (commonly known as the Euclidean norm) for the vector.
     * This corresponds to the common notion of vector magnitude or length and
     * is defined as the square root of the sum of the squares of all vector components.
     * @see <a href="https://mathworld.wolfram.com/L2-Norm.html">L2 Norm</a>
     * @return L<sub>2</sub> norm for the vector
     */
    double norm();

    /** Get the square of the L<sub>2</sub> norm (also known as the Euclidean norm)
     * for the vector. This is equal to the sum of the squares of all vector components.
     * @see #norm()
     * @return square of the L<sub>2</sub> norm for the vector
     */
    double normSq();
```

Source: https://raw.githubusercontent.com/apache/commons-geometry/master/commons-geometry-core/src/main/java/org/apache/commons/geometry/core/Vector.java (accessed 2026-12-13)

### Flatten.js

Flatten.js derives the length from the dot product with itself:

```javascript
    /**
     * Length of vector
     * @returns {number}
     */
    get length() {
        return Math.sqrt(this.dot(this));
    }
```

Source: https://raw.githubusercontent.com/alexbol99/flatten-js/master/src/classes/vector.js (accessed 2026-12-13)

### ezdxf

```python
    def magnitude(self) -> float:
```

```python
    def magnitude_square(self) -> float:
```

Source: https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/_vector.py (accessed 2026-12-13)

### Boost.Geometry

```text
The free function length calculates the length (the sum of distances between consecutive points) of a geometry. It uses the default strategy, based on the coordinate system of the geometry.
```

Source: https://www.boost.org/latest/libs/geometry/doc/html/geometry/reference/algorithms/length/length_1.html (accessed 2026-12-13)

### Clipper2

No length or squared length member was found on the Clipper2 point struct on 2026-12-13;
the closest available quantity is the squared distance free function `DistanceSqr` quoted in
section 7.

## 12. perpendicular

### Apache Commons Geometry

```java
    /** {@inheritDoc}
     * The returned vector is computed by rotating the current instance {@code pi/2} radians
     * counterclockwise around the origin and normalizing. For example, if this method is
     * called on a vector pointing along the positive x-axis, then a unit vector representing
     * the positive y-axis is returned.
     * @return a unit vector orthogonal to the current instance
     * @throws IllegalArgumentException if the norm of the current instance is zero, NaN, or infinite
     */
    @Override
    public Vector2D.Unit orthogonal() {
        return Unit.from(-y, x);
    }
```

Source: https://raw.githubusercontent.com/apache/commons-geometry/master/commons-geometry-euclidean/src/main/java/org/apache/commons/geometry/euclidean/twod/Vector2D.java (accessed 2026-12-13)

### Flatten.js

Flatten.js exposes the perpendicular as two fixed 90 degree rotations:

```javascript
    rotate90CCW() {
```

```javascript
    rotate90CW() {
```

Source: https://raw.githubusercontent.com/alexbol99/flatten-js/master/src/classes/vector.js (accessed 2026-12-13)

### Clipper2

Clipper2 provides the squared perpendicular distance from a point to a line segment, and
defines the degenerate line case explicitly:

```cpp
  template <typename T>
  inline double PerpendicDistFromLineSqrd(const Point<T>& pt,
    const Point<T>& line1, const Point<T>& line2)
  {
    //perpendicular distance of point (x3,y3) = (Ax3 + By3 + C)/Sqrt(A2 + B2)
    //see https://en.wikipedia.org/wiki/Perpendicular_distance
    double a = static_cast<double>(pt.x - line1.x);
    double b = static_cast<double>(pt.y - line1.y);
    double c = static_cast<double>(line2.x - line1.x);
    double d = static_cast<double>(line2.y - line1.y);
    if (c == 0 && d == 0) return 0;
    return Sqr(a * d - c * b) / (c * c + d * d);
  }
```

Source: https://raw.githubusercontent.com/AngusJohnson/Clipper2/main/CPP/Clipper2Lib/include/clipper2/clipper.core.h (accessed 2026-12-13)

Note: the two comment lines inside the quoted block are reproduced here with plain ASCII digits (x3, y3 and A2 + B2); the original file writes them with superscript digits.

### ezdxf

ezdxf exposes rotation by angle rather than a named perpendicular operation:

```python
    def rotate(self, angle: float) -> Vec3:
        """Returns vector rotated about `angle` around the z-axis.
        """
```

Source: https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/_vector.py (accessed 2026-12-13)

## 13. expand (bounds)

### Boost.Geometry

Boost.Geometry expands an existing box by the envelope of another geometry, in place:

```text
| Box & | type of the box | box | box to be expanded using another geometry, mutable |
| Geometry const & | Any type fulfilling a Geometry Concept | geometry | A model of the specified concept geometry which envelope (bounding box) will be added to the box |
```

Source: https://www.boost.org/latest/libs/geometry/doc/html/geometry/reference/algorithms/expand/expand_2.html (accessed 2026-12-13)

The companion envelope algorithm defines the box that is fed into the expansion:

```text
The free function envelope calculates the envelope (also known as axis aligned bounding box, aabb, or minimum bounding rectangle, mbr) of a geometry.
```

Source: https://www.boost.org/latest/libs/geometry/doc/html/geometry/reference/algorithms/envelope/envelope_2.html (accessed 2026-12-13)

### JTS

```text
| `void` | `expandToInclude(Coordinate p)`Enlarges this `Envelope` so that it contains the given [`Coordinate`](https://locationtech.github.io/jts/javadoc/org/locationtech/jts/geom/Coordinate.html "class in org.locationtech.jts.geom").
| `void` | ``` expandToInclude(double x, double y) ``` Enlarges this `Envelope` so that it contains the given point.
| `void` | `expandToInclude(Envelope other)`Enlarges this `Envelope` so that it contains the `other` Envelope.
```

Source: https://locationtech.github.io/jts/javadoc/org/locationtech/jts/geom/Envelope.html (accessed 2026-12-13)

### Flatten.js

Flatten.js merges two boxes into a new box and can extend a box by a positive amount:

```javascript
    /**
     * Returns new box merged with other box
     * @param {Box} other_box - Other box to merge with
     * @returns {Box}
     */
    merge(other_box) {
        return new Box(
            this.xmin === undefined ? other_box.xmin : Math.min(this.xmin, other_box.xmin),
            this.ymin === undefined ? other_box.ymin : Math.min(this.ymin, other_box.ymin),
            this.xmax === undefined ? other_box.xmax : Math.max(this.xmax, other_box.xmax),
            this.ymax === undefined ? other_box.ymax : Math.max(this.ymax, other_box.ymax)
        );
    }
```

```javascript
    /**
     * Return new extended box
     * @param {number} extension - positive number, how much to extend the box
     * @returns {Box}
     */
    extend(extension) {
        if (extension <= 0) return this.clone();
```

Source: https://raw.githubusercontent.com/alexbol99/flatten-js/master/src/classes/box.js (accessed 2026-12-13)

### ezdxf

```python
    def union(self, other: AbstractBoundingBox[T]) -> AbstractBoundingBox[T]:
        """Returns a new bounding box as union of this and `other` bounding
        box.
        """
```

```python
    def extend(self, vertices: Iterable[UVec]) -> None:
```

Source: https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/bbox.py (accessed 2026-12-13)

### Apache Commons Geometry

Commons Geometry grows a bounds through a builder rather than in place:

```java
    public Builder add(final Vector2D pt) {
```

```java
    public Builder add(final Bounds2D bounds) {
```

Source: https://raw.githubusercontent.com/apache/commons-geometry/master/commons-geometry-euclidean/src/main/java/org/apache/commons/geometry/euclidean/twod/Bounds2D.java (accessed 2026-12-13)

## 14. contains

### Clipper2

Clipper2 uses strict inequalities for point containment and inclusive ones for box
containment:

```cpp
    bool Contains(const Point<T>& pt) const
    {
      return pt.x > left && pt.x < right&& pt.y > top && pt.y < bottom;
    }

    bool Contains(const Rect<T>& rec) const
    {
      return rec.left >= left && rec.right <= right &&
        rec.top >= top && rec.bottom <= bottom;
    }
```

Source: https://raw.githubusercontent.com/AngusJohnson/Clipper2/main/CPP/Clipper2Lib/include/clipper2/clipper.core.h (accessed 2026-12-13)

### Flatten.js

```javascript
    /**
     * Return true if box contains shape: no point of shape lies outside the box
     * @param {AnyShape} shape - test shape
     * @returns {boolean}
     */
    contains(shape) {
        if (shape instanceof Flatten.Point) {
            return (shape.x >= this.xmin) && (shape.x <= this.xmax) && (shape.y >= this.ymin) && (shape.y <= this.ymax);
        }
```

Source: https://raw.githubusercontent.com/alexbol99/flatten-js/master/src/classes/box.js (accessed 2026-12-13)

### Apache Commons Geometry

Both the strict and the precision tolerant containment overloads are quoted in section 3.

### Qt

```text
Returns `true` if the given _point_ is inside or on the edge of the rectangle; otherwise returns `false`.
```

Source: https://doc.qt.io/qt-6/qrectf.html (accessed 2026-12-13)

### Boost.Geometry

```text
The free function within checks if the first geometry is completely inside the second geometry.
```

```text
Returns true if geometry1 is completely contained within geometry2, else false
```

```text
Note OGC defines within as completely within and not on the border.
```

Source: https://www.boost.org/latest/libs/geometry/doc/html/geometry/reference/algorithms/within/within_2.html (accessed 2026-12-13)

### ezdxf

```python
    def inside(self, vertex: UVec) -> bool:
```

```python
    def contains(self, other: AbstractBoundingBox[T]) -> bool:
        """Returns ``True`` if the `other` bounding box is completely inside
        this bounding box.

        """
```

Source: https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/bbox.py (accessed 2026-12-13)

## 15. intersects

### Clipper2

```cpp
    bool Intersects(const Rect<T>& rec) const
    {
      return ((std::max)(left, rec.left) <= (std::min)(right, rec.right)) &&
        ((std::max)(top, rec.top) <= (std::min)(bottom, rec.bottom));
    }
```

Source: https://raw.githubusercontent.com/AngusJohnson/Clipper2/main/CPP/Clipper2Lib/include/clipper2/clipper.core.h (accessed 2026-12-13)

### Apache Commons Geometry

```java
    /** Return true if any point on the interior or boundary of this instance is also considered to be
     * on the interior or boundary of the argument. Specifically, true is returned if
     * <code>aMin<sub>t</sub> &lt;= bMax<sub>t</sub></code> and <code>aMax<sub>t</sub> &gt;= bMin<sub>t</sub></code>
     * for all coordinate values {@code t}, where {@code a} is the current instance and {@code b} is the argument.
     * Floating point comparisons are strict; values are considered equal only if they match exactly.
     * @param other bounding box to intersect with
     * @return true if the bounds intersect
     */
    public abstract boolean intersects(B other);
```

Source: https://raw.githubusercontent.com/apache/commons-geometry/master/commons-geometry-euclidean/src/main/java/org/apache/commons/geometry/euclidean/AbstractBounds.java (accessed 2026-12-13)

### Flatten.js

```javascript
    /**
     * Returns true if not intersected with other box
     * @param {Box} other_box - other box to test
     * @returns {boolean}
     */
    not_intersect(other_box) {
        return (
            this.xmax < other_box.xmin ||
            this.xmin > other_box.xmax ||
            this.ymax < other_box.ymin ||
            this.ymin > other_box.ymax
        );
    }
```

Source: https://raw.githubusercontent.com/alexbol99/flatten-js/master/src/classes/box.js (accessed 2026-12-13)

### Qt

```text
Returns `true` if this rectangle intersects with the given _rectangle_ (i.e. there is a non-empty area of overlap between them), otherwise returns `false`.
```

Source: https://doc.qt.io/qt-6/qrectf.html (accessed 2026-12-13)

### Boost.Geometry

```text
Returns true if two geometries intersect each other
```

Source: https://www.boost.org/latest/libs/geometry/doc/html/geometry/reference/algorithms/intersects/intersects_2_two_geometries.html (accessed 2026-12-13)

### JTS

```text
| `boolean` | `intersects(Envelope other)`Tests if the region defined by `other` intersects the region of this `Envelope`.
```

Source: https://locationtech.github.io/jts/javadoc/org/locationtech/jts/geom/Envelope.html (accessed 2026-12-13)

### ezdxf

```python
    def has_intersection(self, other: AbstractBoundingBox[T]) -> bool:
```

Source: https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/bbox.py (accessed 2026-12-13)

## 16. is_empty

### Clipper2

```cpp
    bool IsEmpty() const { return bottom <= top || right <= left; }
```

Source: https://raw.githubusercontent.com/AngusJohnson/Clipper2/main/CPP/Clipper2Lib/include/clipper2/clipper.core.h (accessed 2026-12-13)

### Qt

```text
Returns `true` if the rectangle is empty, otherwise returns `false`.

An empty rectangle has [width](https://doc.qt.io/qt-6/qrectf.html#width)() <= 0 or [height](https://doc.qt.io/qt-6/qrectf.html#height)() <= 0. An empty rectangle is not valid (i.e., isEmpty() == ![isValid](https://doc.qt.io/qt-6/qrectf.html#isValid)()).
```

Source: https://doc.qt.io/qt-6/qrectf.html (accessed 2026-12-13)

### ezdxf

```python
    def is_empty(self) -> bool:
        ...
```

and, in the concrete box implementation, the emptiness test is expressed through the size
and the presence of limits:

```python
    def is_empty(self) -> bool:
        """..."""
        if self.has_data:
            sx, sy, sz = self.size
```

Source: https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/bbox.py (accessed 2026-12-13)

### Boost.Geometry

```text
Returns true if the geometry is the empty set
```

Source: https://www.boost.org/latest/libs/geometry/doc/html/geometry/reference/algorithms/is_empty.html (accessed 2026-12-13)

### JTS

```text
| `boolean` | `isNull()`Returns `true` if this `Envelope` is a "null" envelope.
```

Source: https://locationtech.github.io/jts/javadoc/org/locationtech/jts/geom/Envelope.html (accessed 2026-12-13)

### Flatten.js

Flatten.js represents an empty box by undefined members rather than by a predicate; the
constructor defaults are quoted in section 3, and `merge` tests each member against
`undefined` before taking the minimum or maximum.

### Apache Commons Geometry

Commons Geometry expresses the empty state as "has no size along an axis", evaluated with
a precision context (quoted in section 4), and returns `null` from `intersection` when the
boxes do not meet (quoted in section 17).

## 17. width, height, area, center

### width and height

Clipper2:

```cpp
    T Width() const { return right - left; }
    T Height() const { return bottom - top; }
```

Source: https://raw.githubusercontent.com/AngusJohnson/Clipper2/main/CPP/Clipper2Lib/include/clipper2/clipper.core.h (accessed 2026-12-13)

Flatten.js:

```javascript
    /**
     * Return the width of the box
     * @returns {number}
     */
    get width() {
        return Math.abs(this.xmax - this.xmin);
    }

    /**
     * Return the height of the box
     * @returns {number}
     */
    get height() {
        return Math.abs(this.ymax - this.ymin);
    }
```

Source: https://raw.githubusercontent.com/alexbol99/flatten-js/master/src/classes/box.js (accessed 2026-12-13)

JTS:

```text
| `double` | `getWidth()`Returns the difference between the maximum and minimum x values.
| `double` | `getHeight()`Returns the difference between the maximum and minimum y values.
```

Source: https://locationtech.github.io/jts/javadoc/org/locationtech/jts/geom/Envelope.html (accessed 2026-12-13)

Qt:

```text
Returns the width of the rectangle.
```

Source: https://doc.qt.io/qt-6/qrectf.html (accessed 2026-12-13)

ezdxf:

```python
    def size(self) -> T:
        """Returns size of bounding box."""
        return self.extmax - self.extmin
```

Source: https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/bbox.py (accessed 2026-12-13)

### area

Clipper2 (shoelace sum, with an explicit degenerate path count):

```cpp
  template <typename T>
  inline double Area(const Path<T>& path)
  {
    size_t cnt = path.size();
    if (cnt < 3) return 0.0;
```

Source: https://raw.githubusercontent.com/AngusJohnson/Clipper2/main/CPP/Clipper2Lib/include/clipper2/clipper.core.h (accessed 2026-12-13)

Boost.Geometry:

```text
The free function area calculates the area of a geometry. It uses the default strategy, based on the coordinate system of the geometry. The area algorithm calculates the surface area of all geometries having a surface, namely box, polygon, ring, multipolygon. The units are the square of the units used for the points defining the surface. If subject geometry is defined in meters, then area is calculated in square meters.
```

Source: https://www.boost.org/latest/libs/geometry/doc/html/geometry/reference/algorithms/area/area_1.html (accessed 2026-12-13)

JTS (area of the envelope itself):

```text
| `double` | `getArea()`Gets the area of this envelope.
```

Source: https://locationtech.github.io/jts/javadoc/org/locationtech/jts/geom/Envelope.html (accessed 2026-12-13)

CGAL (signed area as a polygon algorithm over point sequences):

```text
The methods `is_simple()`, `is_convex()`, `orientation()`, `oriented_side()`, `bounded_side()`, `bbox()`, `area()`, `left_vertex()`, `right_vertex()`, `top_vertex()` and `bottom_vertex()` are all implemented using the algorithms on sequences of 2D points.
```

Source: https://doc.cgal.org/latest/Polygon/classCGAL_1_1Polygon__2.html (accessed 2026-12-13)

```text
The following algorithms are available:
* find the leftmost, rightmost, topmost and bottommost vertex.
* compute the (signed) area.
* check if a polygon is simple.
* check if a polygon is convex.
* find the orientation (clockwise or counterclockwise)
* check if a point lies inside a polygon.
```

Source: https://doc.cgal.org/latest/Polygon/index.html (accessed 2026-12-13)

### center

Clipper2 (midpoint of the rectangle):

```cpp
    Point<T> MidPoint() const
    {
      return Point<T>((left + right) / 2, (top + bottom) / 2);
    }
```

Source: https://raw.githubusercontent.com/AngusJohnson/Clipper2/main/CPP/Clipper2Lib/include/clipper2/clipper.core.h (accessed 2026-12-13)

Apache Commons Geometry (centroid of the bounds, computed as the midpoint of the corners):

```java
    /** Get the centroid, or geometric center, of the bounding box.
     * @return the centroid of the bounding box
     */
    public P getCentroid() {
        return min.lerp(max, 0.5);
    }
```

Source: https://raw.githubusercontent.com/apache/commons-geometry/master/commons-geometry-euclidean/src/main/java/org/apache/commons/geometry/euclidean/AbstractBounds.java (accessed 2026-12-13)

Flatten.js:

```javascript
    /**
     * Return center of the box
     * @returns {Point}
     */
    get center() {
        return new Flatten.Point((this.xmin + this.xmax) / 2, (this.ymin + this.ymax) / 2);
    }
```

Source: https://raw.githubusercontent.com/alexbol99/flatten-js/master/src/classes/box.js (accessed 2026-12-13)

Qt:

```text
Returns the center point of the rectangle.
```

Source: https://doc.qt.io/qt-6/qrectf.html (accessed 2026-12-13)

Boost.Geometry:

```text
The free function centroid calculates the geometric center (or: center of mass) of a geometry. It uses the default strategy, based on the coordinate system of the geometry.
```

Source: https://www.boost.org/latest/libs/geometry/doc/html/geometry/reference/algorithms/centroid/centroid_2.html (accessed 2026-12-13)

ezdxf:

```python
    @property
    def center(self) -> T:
        """Returns center of bounding box."""
        return self.extmin.lerp(self.extmax)
```

Source: https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/bbox.py (accessed 2026-12-13)

## 18. reset (returning a value to its empty or initial state)

### Boost.Geometry

```text
Clears a linestring, ring or polygon (exterior+interiors) or multi*.
```

```text
Generic function to clear a geometry. All points will be removed from the collection or collections making up the geometry. In most cases this is equivalent to the .clear() method of a std::vector<...>. In the case of a polygon, this clear functionality is automatically called for the exterior ring, and for the interior ring collection. In the case of a point, boxes and segments, nothing will happen.
```

Source: https://www.boost.org/latest/libs/geometry/doc/html/geometry/reference/algorithms/clear.html (accessed 2026-12-13)

### JTS

```text
| `void` | `init()`Initialize to a null `Envelope`.
| `void` | `setToNull()`Makes this `Envelope` a "null" envelope, that is, the envelope of the empty geometry.
```

Source: https://locationtech.github.io/jts/javadoc/org/locationtech/jts/geom/Envelope.html (accessed 2026-12-13)

### Clipper2

Clipper2 resets a rectangle to a sentinel invalid state through construction and reports
validity separately from emptiness:

```cpp
    Rect(bool is_valid = true)
    {
      if (is_valid)
      {
        left = right = top = bottom = 0;
      }
      else
      {
        left = top = (std::numeric_limits<T>::max)();
        right = bottom = std::numeric_limits<T>::lowest();
      }
    }
```

```cpp
    bool IsValid() const { return left != (std::numeric_limits<T>::max)(); }
```

Source: https://raw.githubusercontent.com/AngusJohnson/Clipper2/main/CPP/Clipper2Lib/include/clipper2/clipper.core.h (accessed 2026-12-13)

### Flatten.js

```javascript
    /**
     * Set new values to the box object
     * @param {number} xmin - mininal x coordinate
     * @param {number} ymin - minimal y coordinate
     * @param {number} xmax - maximal x coordinate
     * @param {number} ymax - maximal y coordinate
     */
    set(xmin, ymin, xmax, ymax) {
        this.xmin = xmin;
        this.ymin = ymin;
        this.xmax = xmax;
        this.ymax = ymax;
    }
```

Source: https://raw.githubusercontent.com/alexbol99/flatten-js/master/src/classes/box.js (accessed 2026-12-13)

### ezdxf

ezdxf represents "no bounds" as infinite limits and tests for that state:

```python
    def has_data(self) -> bool:
        """Returns ``True`` if the bonding box has known limits."""
        return math.isfinite(self.extmin.x)
```

Source: https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/bbox.py (accessed 2026-12-13)

## 19. Edge cases as handled by other systems

### NaN and infinite inputs

Apache Commons Geometry classifies non-finite components explicitly:

```java
    public boolean isNaN() {
        return Double.isNaN(x) || Double.isNaN(y);
    }
```

```java
    public boolean isInfinite() {
        return !isNaN() && (Double.isInfinite(x) || Double.isInfinite(y));
    }
```

Source: https://raw.githubusercontent.com/apache/commons-geometry/master/commons-geometry-euclidean/src/main/java/org/apache/commons/geometry/euclidean/twod/Vector2D.java (accessed 2026-12-13)

The same class exposes a finite test and a NaN aware hash code:

```java
    /**
     * Get a hashCode for the 2D coordinates.
     * <p>
     * All NaN values have the same hash code.</p>
     *
     * @return a hash code value for this object
     */
    @Override
    public int hashCode() {
        if (isNaN()) {
            return 542;
```

Source: same URL (accessed 2026-12-13)

Commons Geometry excludes non-finite norms from normalization and from angle
computation (quoted in section 6 and below):

```java
    /** Compute the angular separation between two vectors in radians.
     * @param v other vector
     * @return angular separation between this instance and v in radians
     * @throws IllegalArgumentException if either vector has a zero, NaN, or infinite norm
     */
    double angle(V v);
```

Source: https://raw.githubusercontent.com/apache/commons-geometry/master/commons-geometry-core/src/main/java/org/apache/commons/geometry/core/Vector.java (accessed 2026-12-13)

ezdxf detects the "no limits" state with an infinity test (quoted in section 3), and
Clipper2 uses the extreme values of the coordinate type as its invalid sentinel (quoted in
sections 3 and 18).

Flatten.js compares with the operators `(x - y < DP_TOL && x - y > -DP_TOL)` (quoted in
section 5); with IEEE 754 double semantics a NaN operand makes both comparisons false, so
the comparison reports inequality for NaN operands.

Open CASCADE keeps the machine epsilon limit separate from the application tolerances
(quoted in section 4):

```text
Returns a precision value at machine epsilon level, used for low-level numerical computations and floating-point comparisons. Unlike the geometric tolerances (Confusion, Intersection, Approximation) which are application-level values for modeling operations, this value represents the fundamental limit of floating-point arithmetic precision.
```

Source: https://occt3d.com/dev/doc/refman/html/class_precision.html (accessed 2026-12-13)

### Zero length and zero area

Flatten.js raises a dedicated error code for the zero length vector (quoted in section 6),
Commons Geometry throws `IllegalArgumentException` for a zero, NaN or infinite norm
(quoted in section 6), and Clipper2 returns zero area for a path with fewer than three
points (quoted in section 17).

### Degenerate, parallel and tangent inputs

Clipper2 states the degenerate line case of the perpendicular distance helper explicitly
(quoted in section 12, `if (c == 0 && d == 0) return 0;`), and documents the parallel case
of its line intersection helper:

```text
// GetLineIntersectPt - a 'true' result is non-parallel. The 'ip' will also
// be constrained to seg1. However, it's possible that 'ip' won't be inside
// seg2, even when 'ip' hasn't been constrained (ie 'ip' is inside seg1).
```

Source: https://raw.githubusercontent.com/AngusJohnson/Clipper2/main/CPP/Clipper2Lib/include/clipper2/clipper.core.h (accessed 2026-12-13)

Open CASCADE describes the tangent curve case for iterative intersection algorithms
(quoted in section 4), where the intersection tolerance is set below the confusion
tolerance precisely to keep iterating on tangent inputs.

### Large coordinate values

Clipper2 documents a dedicated product comparison used instead of the cross product when
coordinates are very large:

```text
    // When checking for collinearity with very large coordinate values
    // then ProductsAreEqual is more accurate than using CrossProduct.
    return ProductsAreEqual(a, b, c, d);
```

Source: https://raw.githubusercontent.com/AngusJohnson/Clipper2/main/CPP/Clipper2Lib/include/clipper2/clipper.core.h (accessed 2026-12-13)

Clipper2 also keeps an integer coordinate type available for exact integer arithmetic:

```text
  using Point64 = Point<int64_t>;
```

Source: same URL (accessed 2026-12-13)

## 20. Items with fewer or no verified precedents

| API name | Verified precedents | Status |
| --- | --- | --- |
| ResolveBudget | none with this name; closest documented mechanisms: OCCT intersection/approximation tolerance constants (section 4), Boost.Geometry miter limit (section 4), Clipper2 decimal precision scaling (section 4) | no direct precedent found in the 2D CAD systems and geometric kernels examined |
| nearly_equals | Apache Commons Geometry `eq` with precision context, Flatten.js `EQ` with global DP_TOL, ezdxf `isclose` with rel_tol/abs_tol, OCCT named tolerance constants | 4 systems verified; JTS tolerance comparison page not reachable on 2026-12-13, Qt has no dedicated tolerance comparison for points |
| normalized | Apache Commons Geometry `normalize`/`normalizeOrNull`, Flatten.js `normalize`, ezdxf `normalize(length)` | 3 systems verified; Clipper2 and Boost.Geometry have no unit-length normalization helper found |
| length_sq | Apache Commons Geometry `normSq`, Flatten.js `length` derived from `dot(self)`, ezdxf `magnitude_square` | 3 systems verified; Clipper2 exposes only the squared distance free function |
| perpendicular | Apache Commons Geometry `orthogonal()`, Flatten.js `rotate90CCW`/`rotate90CW`, Clipper2 `PerpendicDistFromLineSqrd` | 3 systems verified; ezdxf exposes rotation by angle only |
| exact_equal | Clipper2 `operator==`, ezdxf `__eq__` vs `isclose`, Flatten.js `equalTo` (tolerance based only), Commons Geometry `equals` vs `eq`, Boost.Geometry `equals` (spatial) | 5 systems verified with differing semantics; no system exposes an "exact_equal" name |
| Point2D | Clipper2 `Point<T>`, Commons Geometry `Vector2D` plus generic `Point` interface, Flatten.js `Point`, ezdxf `Vec2`, QCAD `RPoint`, CGAL `Point_2` type parameter | 5 systems verified; Commons Geometry master has no class named `Point2D` (the twod package contains `Bounds2D`, `Vector2D`, `LinecastPoint2D`) |
| area | Clipper2 `Area(Path)`, Boost.Geometry `area`, JTS `Envelope.getArea`, CGAL signed polygon area | 4 systems verified; the CGAL reference manual page for the global `area()` function (doc.cgal.org/latest/Polygon/functionCGAL_1_1area.html) returned 404 on 2026-12-13 |
| reset | Boost.Geometry `clear`, JTS `init`/`setToNull`, Clipper2 invalid rect construction, Flatten.js `Box.set`, ezdxf infinite-limit sentinel | 5 systems verified; no system exposes a "reset" name for bounds |
| is_empty | Clipper2 `IsEmpty`, Qt `isEmpty`, ezdxf `is_empty`, Boost.Geometry `is_empty`, JTS `isNull`, Flatten.js undefined members | 6 systems verified; Commons Geometry expresses the same state through `hasSize(precision)` |
| width / height | Clipper2 `Width`/`Height`, Flatten.js `width`/`height`, JTS `getWidth`/`getHeight`, Qt `width`/`height`, ezdxf `size` | 5 systems verified |
| center | Clipper2 `MidPoint`, Commons Geometry `getCentroid`, Flatten.js `center`, Qt `center`, Boost.Geometry `centroid`, ezdxf `center` | 6 systems verified |
| contains | Clipper2 `Contains`, Flatten.js `contains`, Commons Geometry `contains` (two overloads), Qt `contains`, Boost.Geometry `within`, ezdxf `inside`/`contains` | 6 systems verified |
| intersects | Clipper2 `Intersects`, Commons Geometry `intersects`, Flatten.js `not_intersect`, Qt `intersects`, Boost.Geometry `intersects`, JTS `intersects`, ezdxf `has_intersection` | 7 systems verified |
| expand (bounds) | Boost.Geometry `expand`, JTS `expandToInclude`, Flatten.js `merge`/`extend`, ezdxf `union`/`extend`, Commons Geometry `Bounds2D.Builder.add` | 5 systems verified; Clipper2 has no bounds expansion helper found |
| distance_to / distance_to_sq | Commons Geometry `distance`/`distanceSq`, Clipper2 `DistanceSqr`, Flatten.js `distanceTo`, ezdxf `distance`, Boost.Geometry `distance` | 5 systems verified |
| dot | Clipper2 `DotProduct`, Commons Geometry `dot`, Flatten.js `dot`, ezdxf `dot`, Boost.Geometry `dot_product` | 5 systems verified |
| cross | Clipper2 `CrossProduct` (two and three point forms), Flatten.js `cross`, ezdxf `cross`, Commons Geometry `signedArea` | 4 systems verified; Commons Geometry exposes no cross product method |
| Bounds2D | Clipper2 `Rect<T>`, Commons Geometry `Bounds2D`, Flatten.js `Box`, ezdxf `BoundingBox`, JTS `Envelope`, Boost.Geometry `model::box`, Qt `QRectF` | 7 systems verified |

## 21. Notes on method

- No file of the audited repository was read. The unit's own source, its tests and its
  internal wiki pages were not opened.
- Copyleft systems (CGAL, QCAD, Qt, Open CASCADE, JTS) were used through official
  documentation only; no source code of those projects was downloaded or read.
  Permissive systems (Clipper2 BSL-1.0, Boost.Geometry BSL-1.0, Apache Commons Geometry
  Apache-2.0, Flatten.js MIT, ezdxf MIT) were read as source.
- Every quotation above was taken from the URL given in the same section, on 2026-12-13.
  Where a URL was not reachable on that date, the item is listed in section 20 and no
  claim is made about it.