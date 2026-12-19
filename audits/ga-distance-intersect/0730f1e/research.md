# Research Report: ga-distance-intersect

## 0. Scope, method and source handling

- Unit: `ga-distance-intersect`.
- Function/concept names researched (as given in the task): `finite_pt`, `distance`, `closest_point_on_segment`, `distance_to_segment`, `intersect_lines`, `intersect_segments`, `segments_overlap`.
- Subject area as given in the task: 2D point finiteness, Euclidean distance, closest point on segment, distance to segment, line/segment intersection, collinear segment overlap.
- Method: blind web research over 2D CAD systems and geometric kernels. No file under `nscad/`, no file under `audits/` and no `lessons.md` content was read. `NSCAD_WIKI` was not modified.
- Access date for every URL in this report: **2026-12-19**.
- Licensing handling: source code was read only for permissively licensed projects - Rust `geo` / `geo-types` (MIT OR Apache-2.0) and Boost.Geometry (BSL-1.0; the fetched header states "Licensed under the Boost Software License version 1.0"). For CGAL, JTS, Shapely/GEOS and PostGIS only the official documentation pages listed below were read; no source code of those projects was downloaded, cloned or read.
- Systems covered: Rust `geo` / `geo-types`; Boost.Geometry; CGAL (2D/3D linear geometry kernel); JTS; Shapely (GEOS backend); PostGIS; Turf.js.
- Quotation convention: every quote below is copied verbatim from the cited page or file. Fenced blocks reproduce source code exactly as published.

---

## 1. `finite_pt` - 2D point finiteness

### 1.1 Rust `geo` crate / `geo-types`

The point type carries an explicit statement that its ordinates are valid numbers.

URL: https://docs.rs/geo/latest/geo/geometry/struct.Coord.html
Accessed: 2026-12-19

> ## Semantics
> This type does not represent any geospatial primitive, but is used in their definitions. The only requirement is that the coordinates it contains are valid numbers (for eg. not `f64::NAN`).

The closest-point algorithm of the same crate contains an explicit finiteness guard on the inputs.

URL: https://raw.githubusercontent.com/georust/geo/master/geo/src/algorithm/closest_point.rs
Accessed: 2026-12-19

```rust
        // The dot products overflow or underflow for long or short segments.
        // Use the same test as `line_segment_distance` in geo-types. A NaN or
        // infinite input keeps the unscaled quotient.
        let scaled = !(squared_length.is_normal() && numerator.is_finite())
            && is_finite(self.start)
            && is_finite(self.end)
            && is_finite(p.0);
```

The point-to-segment distance routine of `geo-types` tests the squared segment length for finiteness and for underflow before using the projection parameter.

URL: https://raw.githubusercontent.com/georust/geo/master/geo-types/src/private_utils.rs
Accessed: 2026-12-19

```rust
    // The squared segment length can overflow or underflow, which makes the projection
    // parameter NaN or wrong. Use the raw differences only where it does neither.
    let d_squared = dx * dx + dy * dy;
    if !(d_squared.is_finite() && d_squared >= T::min_positive_value()) {
        return scaled_line_segment_distance(point, start, end);
    }
```

### 1.2 JTS (`org.locationtech.jts.geom.Coordinate`)

JTS exposes a per-coordinate validity predicate on the 2D point type.

URL: https://locationtech.github.io/jts/javadoc/org/locationtech/jts/geom/Coordinate.html
Accessed: 2026-12-19

> `boolean` | `isValid()`Tests if the coordinate has valid X and Y ordinate values.

The same page states that a missing ordinate is represented by NaN:

> If an Z-ordinate value is not specified or not defined, constructed coordinates have a Z-ordinate of `NaN` (which is also the value of `NULL_ORDINATE`).

### 1.3 Boost.Geometry

Boost.Geometry exposes a geometry-level validity predicate and documents which geometries it accepts.

URL: https://www.boost.org/doc/libs/latest/libs/geometry/doc/html/geometry/reference/algorithms/is_valid/is_valid_1.html
Accessed: 2026-12-19

> Returns true if the geometry is valid (in the OGC sense); furthermore, the following geometries are considered valid: multi-geometries with no elements, linear geometries containing spikes, areal geometries with duplicate (consecutive) points

### 1.4 CGAL (2D/3D linear geometry kernel)

CGAL describes the numeric-range consequences of the coordinate types a kernel is used with.

URL: https://doc.cgal.org/latest/Kernel_23/index.html
Accessed: 2026-12-19

> Note, that unless you use an arbitrary precision ring type, incorrect results might arise due to overflow.

> Still other people will prefer the built-in type `double`, because they need speed and can live with approximate results, or even algorithms that, from time to time, crash or compute incorrect results due to accumulated rounding errors.

### 1.5 Shapely (GEOS backend)

Shapely documents the value produced for an empty or absent geometry in the distance operation; no per-point finiteness predicate is documented on the pages read.

URL: https://shapely.readthedocs.io/en/latest/reference/shapely.distance.html
Accessed: 2026-12-19

> >>> shapely . distance ( Point (), point )
> nan

> >>> shapely . distance ( None , point )
> nan

### 1.6 Side by side

| System | Finiteness mechanism as documented | Source |
|---|---|---|
| Rust geo / geo-types | Point type requires valid numbers, not `f64::NAN`; algorithms guard with `is_finite` / `is_normal` | https://docs.rs/geo/latest/geo/geometry/struct.Coord.html , https://raw.githubusercontent.com/georust/geo/master/geo/src/algorithm/closest_point.rs |
| JTS | `Coordinate.isValid()` - valid X and Y ordinate values | https://locationtech.github.io/jts/javadoc/org/locationtech/jts/geom/Coordinate.html |
| Boost.Geometry | `is_valid` geometry-level predicate, OGC sense | https://www.boost.org/doc/libs/latest/libs/geometry/doc/html/geometry/reference/algorithms/is_valid/is_valid_1.html |
| CGAL | Number-type selection governs overflow and rounding; `double` may crash or compute incorrect results | https://doc.cgal.org/latest/Kernel_23/index.html |
| Shapely / GEOS | No documented per-point finiteness predicate; empty/absent inputs yield `nan` from `distance` | https://shapely.readthedocs.io/en/latest/reference/shapely.distance.html |
| PostGIS | No finiteness predicate located in the pages read | (not found) |
| Turf.js | No finiteness predicate located in the README read | (not found) |

---

## 2. `distance` - Euclidean distance

### 2.1 Boost.Geometry `pythagoras` strategy

Boost.Geometry computes the squared distance by a recursive per-axis accumulation, and promotes integer coordinates to `double`.

URL: https://www.boost.org/doc/libs/master/boost/geometry/strategies/cartesian/distance_pythagoras.hpp
Accessed: 2026-12-19

```cpp
template <size_t I, typename T>
struct compute_pythagoras
{
    template <typename Point1, typename Point2>
    static inline T apply(Point1 const& p1, Point2 const& p2)
    {
        T const c1 = util::numeric_cast<T>(get<I-1>(p1));
        T const c2 = util::numeric_cast<T>(get<I-1>(p2));
        T const d = c1 - c2;
        return d * d + compute_pythagoras<I-1, T>::apply(p1, p2);
    }
};
```

The non-comparable `pythagoras` strategy promotes the calculation type as follows.

```cpp
    template <typename P1, typename P2>
    struct calculation_type
        : util::calculation_type::geometric::binary
          <
              P1,
              P2,
              CalculationType,
              double,
              double // promote integer to double
          >
    {};
```

The comparable variant of the same strategy omits the square root; the projected-point strategy documents the same switch.

URL: https://www.boost.org/doc/libs/master/boost/geometry/strategies/cartesian/distance_projected_point.hpp
Accessed: 2026-12-19

> \note If the Strategy is a "comparable::pythagoras", this strategy
>     automatically is a comparable projected_point strategy (so without sqrt)

### 2.2 Rust `geo` crate

The Euclidean metric space computes a point-to-point distance with `hypot` and delegates a point-to-line distance to a helper in `geo-types`.

URL: https://raw.githubusercontent.com/georust/geo/master/geo/src/algorithm/line_measures/metric_spaces/euclidean/distance.rs
Accessed: 2026-12-19

```rust
impl<F: CoordFloat> Distance<F, Coord<F>, Coord<F>> for Euclidean {
    fn distance(&self, origin: Coord<F>, destination: Coord<F>) -> F {
        let delta = origin - destination;
        delta.x.hypot(delta.y)
    }
}
impl<F: CoordFloat> Distance<F, Coord<F>, &Line<F>> for Euclidean {
    fn distance(&self, coord: Coord<F>, line: &Line<F>) -> F {
        ::geo_types::private_utils::point_line_euclidean_distance(Point(coord), *line)
    }
}
```

The crate also states the degenerate-input contracts of its distance trait:

URL: https://docs.rs/geo/latest/src/geo/algorithm/euclidean_distance.rs.html
Accessed: 2026-12-19

> /// If a `Point` is contained by a `Polygon`, the distance is `0.0`
> ///
> /// If a `Point` lies on a `Polygon`'s exterior or interior rings, the distance is `0.0`
> ///
> /// If a `Point` lies on a `LineString`, the distance is `0.0`
> ///
> /// The distance between a `Point` and an empty `LineString` is `0.0`

### 2.3 Shapely

URL: https://shapely.readthedocs.io/en/latest/reference/shapely.distance.html
Accessed: 2026-12-19

> Compute the Cartesian distance between two geometries.

> >>> shapely . distance ( Point ( 10 , 0 ), point )
> 10.0
> >>> shapely . distance ( LineString ([( 1 , 1 ), ( 1 , - 1 )]), point )
> 1.0
> >>> shapely . distance ( Polygon ([( 3 , 0 ), ( 5 , 0 ), ( 5 , 5 ), ( 3 , 5 ), ( 3 , 0 )]), point )
> 3.0

### 2.4 PostGIS

URL: https://www.postgis.net/docs/ST_Distance.html
Accessed: 2026-12-19

> For geometry types returns the minimum 2D Cartesian (planar) distance between two geometries, in
> projected units (spatial ref units).

> This method implements the OGC Simple Features
> Implementation Specification for SQL 1.1.

### 2.5 Turf.js

URL: https://unpkg.com/@turf/point-to-line-distance/readme.md
Accessed: 2026-12-19

> ## pointToLineDistance
> 
> Calculates the distance between a given point and the nearest point on a
> line. Sometimes referred to as the cross track distance.

### 2.6 Side by side

| System | Distance definition as documented | Source |
|---|---|---|
| Boost.Geometry | Per-axis squared accumulation, `pythagoras` / `comparable::pythagoras` strategies, integer promoted to `double` | https://www.boost.org/doc/libs/master/boost/geometry/strategies/cartesian/distance_pythagoras.hpp |
| Rust geo | `delta.x.hypot(delta.y)` for point-point; point-line delegated to `geo-types` helper | https://raw.githubusercontent.com/georust/geo/master/geo/src/algorithm/line_measures/metric_spaces/euclidean/distance.rs |
| Shapely | Cartesian distance between two geometries | https://shapely.readthedocs.io/en/latest/reference/shapely.distance.html |
| PostGIS | Minimum 2D Cartesian (planar) distance, OGC SFA 1.1 and SQL/MM 3: 5.1.23 | https://www.postgis.net/docs/ST_Distance.html |
| Turf.js | Point to nearest point on a line (cross track distance), planar or geodesic method option | https://unpkg.com/@turf/point-to-line-distance/readme.md |
| JTS | `LineSegment.getLength()`, `distancePerpendicular(Coordinate)` documented on the `LineSegment` class | https://locationtech.github.io/jts/javadoc/org/locationtech/jts/geom/LineSegment.html |
| CGAL | `Segment_2::squared_length()` documented ("returns the squared length of `s`") | https://doc.cgal.org/latest/Kernel_23/classCGAL_1_1Segment__2.html |

## 3. `closest_point_on_segment` - closest point of a point on a segment

### 3.1 Boost.Geometry

The point-to-segment closest point is computed by a projection parameter, with the two
endpoint branches selected by exact comparisons of the dot products. A zero-length
segment is covered by the first branch, because a zero vector gives `c1 = 0`.

URL: https://www.boost.org/doc/libs/master/boost/geometry/strategies/cartesian/closest_points_pt_seg.hpp
Accessed: 2026-12-19

```cpp
template <typename CalculationType>
struct compute_closest_point_to_segment
{
    template <typename Point, typename PointOfSegment>
    static inline auto
    apply(Point const& p, PointOfSegment const& p1, PointOfSegment const& p2)
    {
        // A projected point of points in Integer coordinates must be able to be
        // represented in FP.
        using fp_point_type = model::point
            <
                CalculationType,
                dimension<PointOfSegment>::value,
                coordinate_system_t<PointOfSegment>
            >;

        // For convenience
        using fp_vector_type = fp_point_type;

        /*
            Algorithm [p: (px,py), p1: (x1,y1), p2: (x2,y2)]
            VECTOR v(x2 - x1, y2 - y1)
            VECTOR w(px - x1, py - y1)
            c1 = w . v
            c2 = v . v
            b = c1 / c2
            RETURN POINT(x1 + b * vx, y1 + b * vy)
        */

        // v is multiplied below with a (possibly) FP-value, so should be in FP
        // For consistency we define w also in FP
        fp_vector_type v, w, projected;

        geometry::convert(p2, v);
        geometry::convert(p, w);
        geometry::convert(p1, projected);
        subtract_point(v, projected);
        subtract_point(w, projected);

        CalculationType const zero = CalculationType();
        CalculationType const c1 = dot_product(w, v);
        if (c1 <= zero)
        {
            fp_vector_type fp_p1;
            geometry::convert(p1, fp_p1);
            return fp_p1;
        }
        CalculationType const c2 = dot_product(v, v);
        if (c2 <= c1)
        {
            fp_vector_type fp_p2;
            geometry::convert(p2, fp_p2);
            return fp_p2;
        }

        // See above, c1 > 0 AND c2 > c1 so: c2 != 0
        CalculationType const b = c1 / c2;

        multiply_value(v, b);
        add_point(projected, v);

        return projected;
    }
};
```

The public strategy that exposes the same computation is documented as follows.

```cpp
    template <typename Point, typename PointOfSegment>
    inline auto
    apply(Point const& p, PointOfSegment const& p1, PointOfSegment const& p2) const
    {
        assert_dimension_equal<Point, PointOfSegment>();

        using calculation_type = typename calculation_type<Point, PointOfSegment>::type;

        return detail::compute_closest_point_to_segment<calculation_type>::apply(p, p1, p2);
    }
```

URL: https://www.boost.org/doc/libs/latest/libs/geometry/doc/html/geometry/reference/algorithms/closest_points/closest_points_3.html
Accessed: 2026-12-19

> Compute the closest points between two geometries.

### 3.2 Rust `geo` crate

The crate exposes a `ClosestPoint` trait whose return type distinguishes a unique
point, an intersection and an indeterminate result.

URL: https://docs.rs/geo/latest/geo/algorithm/closest_point/trait.ClosestPoint.html
Accessed: 2026-12-19

> Find the closest `Point` between a given geometry and an input `Point`. The closest point may intersect the geometry, be a single point, or be indeterminate, as indicated by the value of the returned enum.

> pub trait ClosestPoint {
>  // Required method
>  fn closest_point(&self, p: &Rhs) -> Closest ;
> }

URL: https://docs.rs/geo/latest/geo/enum.Closest.html
Accessed: 2026-12-19

> ### [Variants](https://docs.rs/geo/latest/geo/enum.Closest.html#variants)
> * [Indeterminate](https://docs.rs/geo/latest/geo/enum.Closest.html#variant.Indeterminate "Indeterminate")
> * [Intersection](https://docs.rs/geo/latest/geo/enum.Closest.html#variant.Intersection "Intersection")
> * [SinglePoint](https://docs.rs/geo/latest/geo/enum.Closest.html#variant.SinglePoint "SinglePoint")

The implementation for a segment uses the projection parameter `t`, returns
`Indeterminate` for a zero-length segment, and falls back to a scaled computation
when the dot products overflow or underflow.

URL: https://raw.githubusercontent.com/georust/geo/master/geo/src/algorithm/closest_point.rs
Accessed: 2026-12-19

```rust
#[allow(clippy::many_single_char_names)]
impl<F: GeoFloat> ClosestPoint<F> for Line<F> {
    fn closest_point(&self, p: &Point<F>) -> Closest<F> {
        // For some line AB, there is some point, C, which will be closest to
        // P. The line AB will be perpendicular to CP.
        //
        // Line equation: P = start + t * (end - start)

        let direction_vector = Point::from(self.end - self.start);
        // This is the zero-length test without the cost of a hypot call.
        if direction_vector.x() == F::zero() && direction_vector.y() == F::zero() {
            // if we've got a zero length line, technically the entire line
            // is the closest point...
            return Closest::Indeterminate;
        }
        let to_p = Point::from(p.0 - self.start);

        let numerator = to_p.dot(direction_vector);
        let squared_length = direction_vector.dot(direction_vector);
        // The dot products overflow or underflow for long or short segments.
        // Use the same test as `line_segment_distance` in geo-types. A NaN or
        // infinite input keeps the unscaled quotient.
        let scaled = !(squared_length.is_normal() && numerator.is_finite())
            && is_finite(self.start)
            && is_finite(self.end)
            && is_finite(p.0);
        let t = if scaled {
            scaled_projection(self.start, self.end, p.0)
        } else {
            numerator / squared_length
        };
```

The remaining branch of the same implementation selects the endpoint when the
projection parameter leaves the unit interval.

URL: https://raw.githubusercontent.com/georust/geo/master/geo/src/algorithm/closest_point.rs
Accessed: 2026-12-19

```rust
        // check the cases where the closest point is "outside" the line
        if t < F::zero() {
            return Closest::SinglePoint(self.start.into());
        }
        if t > F::one() {
            return Closest::SinglePoint(self.end.into());
        }
```

### 3.3 JTS (`org.locationtech.jts.geom.LineSegment`)

URL: https://locationtech.github.io/jts/javadoc/org/locationtech/jts/geom/LineSegment.html
Accessed: 2026-12-19

> | `Coordinate` | `project(Coordinate p)`Compute the projection of a point onto the line determined by this line segment. |

> | `double` | `projectionFactor(Coordinate p)`Computes the Projection Factor for the projection of the point p onto this LineSegment. |

> | `double` | `segmentFraction(Coordinate inputPt)`Computes the fraction of distance (in [0.0, 1.0]) that the projection of a point occurs along this line segment. |

### 3.4 Shapely

URL: https://shapely.readthedocs.io/en/latest/reference/shapely.shortest_line.html
Accessed: 2026-12-19

> Return the shortest line between two geometries.
> The resulting line consists of two points, representing the nearest
> points between the geometry pair. The line always starts in the first
> geometry a and ends in the second geometry b . The endpoints of the
> line will not necessarily be existing vertices of the input geometries
> a and b , but can also be a point along a line segment. If a and
> b intersect, the result is a line with start and end at an
> intersection point.

> >>> shapely . shortest_line ( line1 , line2 )
> <LINESTRING (1 1, 1.5 1.5)>

### 3.5 PostGIS

URL: https://www.postgis.net/docs/manual-3.3/ST_ClosestPoint.html
Accessed: 2026-12-19

> Returns the 2-dimensional point on `geom1` that is closest to `geom2`. This is the first point of the shortest line between the geometries (as computed by ST_ShortestLine).

> The closest point for a Point and a LineString is the point itself. The closest point for a LineString and a Point is a point on the line.

### 3.6 Side by side

| System | Closest point on segment as documented | Source |
|---|---|---|
| Boost.Geometry | Projection parameter `b = c1 / c2`; endpoint returned when `c1 <= 0` or `c2 <= c1` | https://www.boost.org/doc/libs/master/boost/geometry/strategies/cartesian/closest_points_pt_seg.hpp |
| Rust geo | Projection parameter `t`, clamped to the unit interval; `Closest::Indeterminate` for a zero-length segment | https://raw.githubusercontent.com/georust/geo/master/geo/src/algorithm/closest_point.rs |
| JTS | `project(Coordinate)`, `projectionFactor(Coordinate)`, `segmentFraction(Coordinate)` | https://locationtech.github.io/jts/javadoc/org/locationtech/jts/geom/LineSegment.html |
| Shapely | `shortest_line` returns the two nearest points; endpoints may lie inside a segment | https://shapely.readthedocs.io/en/latest/reference/shapely.shortest_line.html |
| PostGIS | `ST_ClosestPoint` returns the first point of the shortest line | https://www.postgis.net/docs/manual-3.3/ST_ClosestPoint.html |
| CGAL | `Segment_2::has_on` and `Segment_2::collinear_has_on` are point-on-segment predicates, not closest-point queries | https://doc.cgal.org/latest/Kernel_23/classCGAL_1_1Segment__2.html |

---

## 4. `distance_to_segment` - distance from a point to a segment

### 4.1 Boost.Geometry

The point-to-segment distance is obtained by computing the closest point first and
then applying the point-point distance strategy.

URL: https://www.boost.org/doc/libs/master/boost/geometry/strategies/cartesian/distance_projected_point.hpp
Accessed: 2026-12-19

```cpp
    template <typename Point, typename PointOfSegment>
    inline typename calculation_type<Point, PointOfSegment>::type
    apply(Point const& p, PointOfSegment const& p1, PointOfSegment const& p2) const
    {
        assert_dimension_equal<Point, PointOfSegment>();

        typedef typename calculation_type<Point, PointOfSegment>::type calculation_type;

        auto closest_point = closest_points::detail::compute_closest_point_to_segment
            <calculation_type>::apply(p, p1, p2);

        return Strategy().apply(p, closest_point);
    }
```

### 4.2 Rust `geo-types` / `geo`

The point-to-segment distance uses the projection parameter `r`, returns the
point-to-point distance at the two endpoint branches, and switches to a scaled
routine when the squared segment length is not finite or underflows.

URL: https://raw.githubusercontent.com/georust/geo/master/geo-types/src/private_utils.rs
Accessed: 2026-12-19

```rust
pub fn line_segment_distance<T, C>(point: C, start: C, end: C) -> T
where
    T: CoordFloat,
    C: Into<Coord<T>>,
{
    let point = point.into();
    let start = start.into();
    let end = end.into();

    if start == end {
        return line_euclidean_length(Line::new(point, start));
    }
    let (dx, dy) = (end.x - start.x, end.y - start.y);
    let (px, py) = (point.x - start.x, point.y - start.y);

    // The squared segment length can overflow or underflow, which makes the projection
    // parameter NaN or wrong. Use the raw differences only where it does neither.
    let d_squared = dx * dx + dy * dy;
    if !(d_squared.is_finite() && d_squared >= T::min_positive_value()) {
        return scaled_line_segment_distance(point, start, end);
    }
    let r = (px * dx + py * dy) / d_squared;
    if r <= T::zero() {
        return line_euclidean_length(Line::new(point, start));
    }
    if r >= T::one() {
        return line_euclidean_length(Line::new(point, end));
    }
    ((py * dx - px * dy) / d_squared).abs() * dx.hypot(dy)
}

/// The distance from `point` to a segment of distinct endpoints whose squared length
/// overflows or underflows.
#[cold]
#[inline(never)]
fn scaled_line_segment_distance<T>(point: Coord<T>, start: Coord<T>, end: Coord<T>) -> T
where
    T: CoordFloat,
{
    let two = T::one() + T::one();
    let (mut dx, mut dy) = (end.x - start.x, end.y - start.y);
    let (mut px, mut py) = (point.x - start.x, point.y - start.y);
    let mut segment_scale = dx.abs().max(dy.abs());
    let mut point_scale = px.abs().max(py.abs());

    // The difference of two finite coordinates can overflow. Halve the coordinates before
    // the subtraction, and keep the factor of 2 separately.
```

The `geo` crate routes the point-to-line query through the same helper.

URL: https://raw.githubusercontent.com/georust/geo/master/geo/src/algorithm/line_measures/metric_spaces/euclidean/distance.rs
Accessed: 2026-12-19

```rust
impl<F: CoordFloat> Distance<F, Coord<F>, &Line<F>> for Euclidean {
    fn distance(&self, coord: Coord<F>, line: &Line<F>) -> F {
        ::geo_types::private_utils::point_line_euclidean_distance(Point(coord), *line)
    }
}
```

The trait-level contract of the crate is documented as follows.

URL: https://docs.rs/geo/latest/src/geo/algorithm/euclidean_distance.rs.html
Accessed: 2026-12-19

> /// If a `Point` lies on a `LineString`, the distance is `0.0`
>
> /// The distance between a `Point` and an empty `LineString` is `0.0`

### 4.3 Turf.js

URL: https://unpkg.com/@turf/point-to-line-distance/readme.md
Accessed: 2026-12-19

> Calculates the distance between a given point and the nearest point on a
> line. Sometimes referred to as the cross track distance.

> *   `options.method` **[string][8]** whether to calculate the distance based on geodesic (spheroid) or
>         planar (flat) method. Valid options are 'geodesic' or 'planar'. (optional, default `"geodesic"`)

### 4.4 Shapely

URL: https://shapely.readthedocs.io/en/latest/reference/shapely.distance.html
Accessed: 2026-12-19

> Compute the Cartesian distance between two geometries.

> >>> shapely . distance ( LineString ([( 1 , 1 ), ( 1 , - 1 )]), point )
> 1.0

### 4.5 PostGIS

URL: https://www.postgis.net/docs/ST_Distance.html
Accessed: 2026-12-19

> For geometry types returns the minimum 2D Cartesian (planar) distance between two geometries, in
> projected units (spatial ref units).

### 4.6 Side by side

| System | Point-to-segment distance as documented | Source |
|---|---|---|
| Boost.Geometry | `projected_point` strategy: closest point first, then the point-point distance strategy | https://www.boost.org/doc/libs/master/boost/geometry/strategies/cartesian/distance_projected_point.hpp |
| Rust geo-types | Projection parameter `r`, endpoint branches at `r <= 0` and `r >= 1`, scaled fallback on overflow or underflow | https://raw.githubusercontent.com/georust/geo/master/geo-types/src/private_utils.rs |
| Turf.js | Point to nearest point on a line, geodesic or planar method option | https://unpkg.com/@turf/point-to-line-distance/readme.md |
| Shapely | Cartesian distance between two geometries | https://shapely.readthedocs.io/en/latest/reference/shapely.distance.html |
| PostGIS | Minimum 2D Cartesian (planar) distance | https://www.postgis.net/docs/ST_Distance.html |
| JTS | `LineSegment.distancePerpendicular(Coordinate)` - perpendicular distance to the (infinite) line of the segment | https://locationtech.github.io/jts/javadoc/org/locationtech/jts/geom/LineSegment.html |

---

## 5. `intersect_lines` - intersection of two lines

### 5.1 Rust `geo` crate

URL: https://docs.rs/geo/latest/geo/algorithm/line_intersection/fn.line_intersection.html
Accessed: 2026-12-19

> Returns the intersection between two [`Lines`](https://docs.rs/geo/latest/geo/geometry/struct.Line.html "struct geo::geometry::Line").
> Lines can intersect in a Point or, for Collinear lines, in a Line. See [`LineIntersection`](https://docs.rs/geo/latest/geo/algorithm/line_intersection/enum.LineIntersection.html "enum geo::algorithm::line_intersection::LineIntersection") for more details about the result.

The result type distinguishes a single point from a collinear overlap.

URL: https://docs.rs/geo/latest/geo/algorithm/line_intersection/enum.LineIntersection.html
Accessed: 2026-12-19

```rust
pub enum LineIntersection<F: GeoFloat> {
SinglePoint {
intersection: Coord<F>,
is_proper: bool,
},
Collinear {
intersection: Line<F>,
},
}
```

> ### SinglePoint
> Lines intersect in a single point
> #### Fields
> `intersection: Coord<F>`
> `is_proper: bool`
> For Lines which intersect in a single point, that point may be either an endpoint
> or in the interior of each Line.
> If the point lies in the interior of both Lines, we call it a *proper* intersection.

> ##### Note
> Due to the limited precision of most float data-types, the
> calculated intersection point may be snapped to one of the
> end-points even though all the end-points of the two
> lines are distinct points.
> In such cases, this field is
> still set to `true`.

> ### Collinear
> Overlapping Lines intersect in a line segment
> #### Fields
> `intersection: Line<F>`

The implementation rejects non-overlapping bounding boxes, then uses robust
orientation predicates, and copies an endpoint verbatim when the intersection lies
on an endpoint.

URL: https://raw.githubusercontent.com/georust/geo/master/geo/src/algorithm/line_intersection.rs
Accessed: 2026-12-19

```rust
pub fn line_intersection<F>(p: Line<F>, q: Line<F>) -> Option<LineIntersection<F>>
where
    F: GeoFloat,
{
    if !p.bounding_rect().intersects(&q.bounding_rect()) {
        return None;
    }

    use crate::kernels::{Kernel, Orientation::*, RobustKernel};
    let p_q1 = RobustKernel::orient2d(p.start, p.end, q.start);
    let p_q2 = RobustKernel::orient2d(p.start, p.end, q.end);
    if matches!(
        (p_q1, p_q2),
        (Clockwise, Clockwise) | (CounterClockwise, CounterClockwise)
    ) {
        return None;
    }

    let q_p1 = RobustKernel::orient2d(q.start, q.end, p.start);
    let q_p2 = RobustKernel::orient2d(q.start, q.end, p.end);
    if matches!(
        (q_p1, q_p2),
        (Clockwise, Clockwise) | (CounterClockwise, CounterClockwise)
    ) {
        return None;
    }

    if matches!(
        (p_q1, p_q2, q_p1, q_p2),
        (Collinear, Collinear, Collinear, Collinear)
    ) {
        return collinear_intersection(p, q);
    }
```

The interior-intersection branch of the same function is documented in the source as
follows.

URL: https://raw.githubusercontent.com/georust/geo/master/geo/src/algorithm/line_intersection.rs
Accessed: 2026-12-19

```rust
fn proper_intersection<F: GeoFloat>(p: Line<F>, q: Line<F>) -> Coord<F> {
    // Computes a segment intersection using homogeneous coordinates.
    // Round-off error can cause the raw computation to fail,
    // (usually due to the segments being approximately parallel).
    // If this happens, a reasonable approximation is computed instead.
    let mut int_pt = raw_line_intersection(p, q).unwrap_or_else(|| nearest_endpoint(p, q));

    // NOTE: At this point, JTS does a `Envelope::contains(coord)` check, but confusingly,
    // Envelope::contains(coord) in JTS is actually an *intersection* check, not a true SFS
    // `contains`, because it includes the boundary of the rect.
    if !(p.bounding_rect().intersects(&int_pt) && q.bounding_rect().intersects(&int_pt)) {
        // compute a safer result
        // copy the coordinate, since it may be rounded later
        int_pt = nearest_endpoint(p, q);
    }
    int_pt
}
```

The endpoint surrogate used by that branch is documented in the same file.

URL: https://raw.githubusercontent.com/georust/geo/master/geo/src/algorithm/line_intersection.rs
Accessed: 2026-12-19

```rust
/// Finds the endpoint of the segments P and Q which is closest to the other segment. This is
/// a reasonable surrogate for the true intersection points in ill-conditioned cases (e.g.
/// where two segments are nearly coincident, or where the endpoint of one segment lies almost
/// on the other segment).
///
/// This replaces the older CentralEndpoint heuristic, which chose the wrong endpoint in some
/// cases where the segments had very distinct slopes and one endpoint lay almost on the other
/// segment.
///
/// `returns` the nearest endpoint to the other segment
fn nearest_endpoint(p: Line, q: Line) -> Coord {
```

### 5.2 JTS (`org.locationtech.jts.geom.LineSegment`)

URL: https://locationtech.github.io/jts/javadoc/org/locationtech/jts/geom/LineSegment.html
Accessed: 2026-12-19

> | `Coordinate` | `lineIntersection(LineSegment line)`Computes the intersection point of the lines of infinite extent defined by two line segments (if there is one). |

### 5.3 CGAL (`CGAL::Line_2`)

URL: https://doc.cgal.org/latest/Kernel_23/classCGAL_1_1Line__2.html
Accessed: 2026-12-19

> Predicates 
> bool  is_degenerate () const 
>    line l is degenerate, if the coefficients a and b of the line equation are zero.
> bool  is_horizontal () const 
> bool  is_vertical () const 
> Oriented_side   oriented_side (const Point_2 < Kernel > &p) const 
>    returns ON_ORIENTED_BOUNDARY , ON_NEGATIVE_SIDE , or the constant ON_POSITIVE_SIDE , depending on the position of p relative to the oriented line l . 
> Convenience Boolean Functions 
> bool  has_on (const Point_2 < Kernel > &p) const 
> bool  has_on_positive_side (const Point_2 < Kernel > &p) const 
> bool  has_on_negative_side (const Point_2 < Kernel > &p) const 
> Miscellaneous 
> Vector_2 < Kernel >  to_vector () const 
>    returns a vector having the direction of l . 
> Direction_2 < Kernel >  direction () const 
>    returns the direction of l . 
> Line_2 < Kernel >  opposite () const 
>    returns the line with opposite direction.
> Line_2 < Kernel >  perpendicular (const Point_2 < Kernel > &p) const 
>    returns the line perpendicular to l and passing through p , where the direction is the direction of l rotated counterclockwise by 90 degrees.

### 5.4 Boost.Geometry

URL: https://www.boost.org/doc/libs/latest/libs/geometry/doc/html/geometry/reference/algorithms/intersection/intersection_3.html
Accessed: 2026-12-19

> The free function intersection calculates the spatial set theoretic intersection of two geometries.

> template 
> bool intersection(Geometry1 const & geometry1, Geometry2 const & geometry2, GeometryOut & geometry_out)

> | Case | Behavior |
> | --- | --- |
> | GeometryOut is a Point | Calculates intersection points of input geometries |
> | GeometryOut is a Linestring | Calculates intersection linestrings of input (multi)linestrings |
> | GeometryOut is a Polygon | Calculates intersection polygons of input (multi)polygons and/or boxes |

### 5.5 Side by side

| System | Line intersection as documented | Source |
|---|---|---|
| Rust geo | `line_intersection` returns `Option<LineIntersection>`; bounding-box rejection, robust orientation predicates, endpoint snapping | https://raw.githubusercontent.com/georust/geo/master/geo/src/algorithm/line_intersection.rs |
| JTS | `LineSegment.lineIntersection` - intersection of the lines of infinite extent | https://locationtech.github.io/jts/javadoc/org/locationtech/jts/geom/LineSegment.html |
| CGAL | `Line_2` exposes `has_on`, `oriented_side`, `is_degenerate`, `direction`, `perpendicular` | https://doc.cgal.org/latest/Kernel_23/classCGAL_1_1Line__2.html |
| Boost.Geometry | `intersection` with a Point output for point results | https://www.boost.org/doc/libs/latest/libs/geometry/doc/html/geometry/reference/algorithms/intersection/intersection_3.html |
| Turf.js | `lineIntersect` operates on LineString or Polygon inputs | https://unpkg.com/@turf/line-intersect/readme.md |

---

## 6. `intersect_segments` - intersection of two segments

### 6.1 Rust `geo` crate

In the `geo` crate the segment is the type `Line`, so segment intersection and line
intersection are the same entry point; the result carries the `is_proper` flag and the
`Collinear` variant.

URL: https://raw.githubusercontent.com/georust/geo/master/geo/src/algorithm/line_intersection.rs
Accessed: 2026-12-19

```rust
    // At this point we know that there is a single intersection point (since the lines are not
    // collinear).
    //
    // Check if the intersection is an endpoint. If it is, copy the endpoint as the
    // intersection point. Copying the point rather than computing it ensures the point has the
    // exact value, which is important for robustness. It is sufficient to simply check for an
    // endpoint which is on the other line, since at this point we know that the inputLines
    // must intersect.
    if p_q1 == Collinear || p_q2 == Collinear || q_p1 == Collinear || q_p2 == Collinear {
        // Check for two equal endpoints.
        // This is done explicitly rather than by the orientation tests below in order to improve
        // robustness.
        let intersection: Coord = if p.start == q.start || p.start == q.end {
            p.start
        } else if p.end == q.start || p.end == q.end {
            p.end
        // Now check to see if any endpoint lies on the interior of the other segment.
        } else if p_q1 == Collinear {
            q.start
        } else if p_q2 == Collinear {
            q.end
        } else if q_p1 == Collinear {
            p.start
        } else {
            assert_eq!(q_p2, Collinear);
            p.end
        };
        Some(LineIntersection::SinglePoint {
            intersection,
            is_proper: false,
        })
    } else {
        let intersection = proper_intersection(p, q);
        Some(LineIntersection::SinglePoint {
            intersection,
            is_proper: true,
        })
    }
```

### 6.2 JTS (`org.locationtech.jts.geom.LineSegment`)

URL: https://locationtech.github.io/jts/javadoc/org/locationtech/jts/geom/LineSegment.html
Accessed: 2026-12-19

> | `Coordinate` | `intersection(LineSegment line)`Computes an intersection point between two line segments, if there is one. |

> | `boolean` | `orientationIndex(Coordinate p)`Determines the orientation index of a `Coordinate` relative to this segment. |

> | `boolean` | `orientationIndex(LineSegment seg)`Determines the orientation of a LineSegment relative to this segment. |

### 6.3 Turf.js

URL: https://unpkg.com/@turf/line-intersect/readme.md
Accessed: 2026-12-19

> ## lineIntersect
> 
> Takes any LineString or Polygon GeoJSON and returns the intersecting point(s).
> 
> *   `line1` **[GeoJSON][1]** any LineString or Polygon
> *   `line2` **[GeoJSON][1]** any LineString or Polygon
> *   `options` **[Object][2]** Optional parameters (optional, default `{}`)
> 
>     *   `options.removeDuplicates` **[boolean][3]** remove duplicate intersections (optional, default `true`)
>     *   `options.ignoreSelfIntersections` **[boolean][3]** ignores self-intersections on input features (optional, default `true`)

> Returns **[FeatureCollection][4]<[Point][5]>** point(s) that intersect both

### 6.4 Boost.Geometry

URL: https://www.boost.org/doc/libs/latest/libs/geometry/doc/html/geometry/reference/algorithms/intersection/intersection_3.html
Accessed: 2026-12-19

> The free function intersection calculates the spatial set theoretic intersection of two geometries.

> | GeometryOut & | Collection of geometries (e.g. std::vector, std::deque, boost::geometry::multi*) of which the value_type fulfills a Point, LineString or Polygon concept, or it is the output geometry (e.g. for a box) | geometry_out | The output geometry, either a multi_point, multi_polygon, multi_linestring, or a box (for intersection of two boxes) |

### 6.5 CGAL (`CGAL::Segment_2`)

URL: https://doc.cgal.org/latest/Kernel_23/classCGAL_1_1Segment__2.html
Accessed: 2026-12-19

> bool  has_on (const Point_2 < Kernel > &p) const 
>    A point is on s , iff it is equal to the source or target of s , or if it is in the interior of s . 
> bool  collinear_has_on (const Point_2 < Kernel > &p) const 
>    checks if point p is on segment s . 

> This function is faster than function `has_on()` . 
> Precondition
> p is on the supporting line of s .

### 6.6 Side by side

| System | Segment intersection as documented | Source |
|---|---|---|
| Rust geo | Single point with `is_proper` flag, or `Collinear` with a `Line` | https://raw.githubusercontent.com/georust/geo/master/geo/src/algorithm/line_intersection.rs |
| JTS | `LineSegment.intersection(LineSegment)` returning an intersection point if there is one | https://locationtech.github.io/jts/javadoc/org/locationtech/jts/geom/LineSegment.html |
| Turf.js | `lineIntersect` returning a FeatureCollection of intersecting points | https://unpkg.com/@turf/line-intersect/readme.md |
| Boost.Geometry | `intersection` with a Point, Linestring or Polygon output geometry | https://www.boost.org/doc/libs/latest/libs/geometry/doc/html/geometry/reference/algorithms/intersection/intersection_3.html |
| CGAL | `Segment_2::has_on` and `Segment_2::collinear_has_on` point-on-segment predicates | https://doc.cgal.org/latest/Kernel_23/classCGAL_1_1Segment__2.html |

---

## 7. `segments_overlap` - collinear segment overlap

### 7.1 Rust `geo` crate

The `geo` crate is the only system found that exposes the collinear overlap as a
distinct result variant of its intersection function. The overlap is decided from the
bounding boxes of the two segments and the equality of their endpoints.

URL: https://raw.githubusercontent.com/georust/geo/master/geo/src/algorithm/line_intersection.rs
Accessed: 2026-12-19

```rust
fn collinear_intersection<F: GeoFloat>(p: Line<F>, q: Line<F>) -> Option<LineIntersection<F>> {
    fn collinear<F: GeoFloat>(intersection: Line<F>) -> LineIntersection<F> {
        LineIntersection::Collinear { intersection }
    }

    fn improper<F: GeoFloat>(intersection: Coord<F>) -> LineIntersection<F> {
        LineIntersection::SinglePoint {
            intersection,
            is_proper: false,
        }
    }

    let p_bounds = p.bounding_rect();
    let q_bounds = q.bounding_rect();
    Some(
        match (
            p_bounds.intersects(&q.start),
            p_bounds.intersects(&q.end),
            q_bounds.intersects(&p.start),
            q_bounds.intersects(&p.end),
        ) {
            (true, true, _, _) => collinear(q),
            (_, _, true, true) => collinear(p),
            (true, false, true, false) if q.start == p.start => improper(q.start),
            (true, _, true, _) => collinear(Line::new(q.start, p.start)),
            (true, false, false, true) if q.start == p.end => improper(q.start),
            (true, _, _, true) => collinear(Line::new(q.start, p.end)),
            (false, true, true, false) if q.end == p.start => improper(q.end),
            (_, true, true, _) => collinear(Line::new(q.end, p.start)),
            (false, true, false, true) if q.end == p.end => improper(q.end),
            (_, true, _, true) => collinear(Line::new(q.end, p.end)),
            _ => return None,
        },
    )
}
```

The matching variant documentation states the semantics of the overlap result.

URL: https://docs.rs/geo/latest/geo/algorithm/line_intersection/enum.LineIntersection.html
Accessed: 2026-12-19

> ### Collinear
> Overlapping Lines intersect in a line segment
> #### Fields
> `intersection: Line<F>`

### 7.2 Boost.Geometry

Boost.Geometry has no dedicated overlap primitive; the overlap of two collinear
linear geometries is produced by the set-theoretic `intersection` algorithm with a
Linestring output.

URL: https://www.boost.org/doc/libs/latest/libs/geometry/doc/html/geometry/reference/algorithms/intersection/intersection_3.html
Accessed: 2026-12-19

> | GeometryOut is a Linestring | Calculates intersection linestrings of input (multi)linestrings |

> The free function intersection calculates the spatial set theoretic intersection of two geometries.

### 7.3 CGAL (`CGAL::Segment_2`)

CGAL exposes the supporting-line and segment-membership predicates used to state
collinearity of a point with a segment, and the degenerate-segment predicate.

URL: https://doc.cgal.org/latest/Kernel_23/classCGAL_1_1Segment__2.html
Accessed: 2026-12-19

> bool  is_degenerate () const 
>    segment s is degenerate, if source and target are equal.

> bool  collinear_has_on (const Point_2 < Kernel > &p) const 
>    checks if point p is on segment s . 
> This function is faster than function `has_on()` . 
> Precondition
> p is on the supporting line of s .

> Line_2 < Kernel >  supporting_line () const 
>    returns the line l passing through s .

### 7.4 Turf.js

The Turf.js `lineIntersect` README read for this research documents only a
point-valued result type and documents no collinear-overlap result; no dedicated
overlap operation is listed there.

URL: https://unpkg.com/@turf/line-intersect/readme.md
Accessed: 2026-12-19

> Returns **[FeatureCollection][4]<[Point][5]>** point(s) that intersect both

### 7.5 Side by side

| System | Collinear overlap as documented | Source |
|---|---|---|
| Rust geo | `LineIntersection::Collinear { intersection: Line<F> }` - "Overlapping Lines intersect in a line segment" | https://raw.githubusercontent.com/georust/geo/master/geo/src/algorithm/line_intersection.rs |
| Boost.Geometry | Produced by `intersection` with a Linestring output for (multi)linestring inputs | https://www.boost.org/doc/libs/latest/libs/geometry/doc/html/geometry/reference/algorithms/intersection/intersection_3.html |
| CGAL | `Segment_2::collinear_has_on` with the precondition that the point is on the supporting line | https://doc.cgal.org/latest/Kernel_23/classCGAL_1_1Segment__2.html |
| Turf.js | No overlap result documented in the README read | https://unpkg.com/@turf/line-intersect/readme.md |
| JTS | No dedicated overlap operation documented in the `LineSegment` javadoc read | https://locationtech.github.io/jts/javadoc/org/locationtech/jts/geom/LineSegment.html |
| Shapely | No dedicated overlap operation documented in the pages read | https://shapely.readthedocs.io/en/latest/reference/shapely.intersection.html |
| PostGIS | No dedicated overlap operation documented in the pages read | https://www.postgis.net/docs/manual-3.3/ST_ClosestPoint.html |

---

## 8. Edge-case behaviour as documented by each system

All cells below restate a documented or quoted statement of the cited source.

| System | NaN / Inf input | Zero-length segment | Parallel or tangent inputs | Range overflow | Source |
|---|---|---|---|---|---|
| Rust geo | "A NaN or infinite input keeps the unscaled quotient."; guard `is_finite(self.start) && is_finite(self.end) && is_finite(p.0)` | `Closest::Indeterminate`, "technically the entire line is the closest point..."; `line_segment_distance` returns the point-to-point length when `start == end` | Non-collinear parallel lines return `None`; collinear lines return the `Collinear` variant; approximately parallel segments fall back to `nearest_endpoint` | `scaled_projection` and `scaled_line_segment_distance` used when the dot products or the squared length are not finite or underflow | https://raw.githubusercontent.com/georust/geo/master/geo/src/algorithm/closest_point.rs , https://raw.githubusercontent.com/georust/geo/master/geo-types/src/private_utils.rs , https://raw.githubusercontent.com/georust/geo/master/geo/src/algorithm/line_intersection.rs |
| Boost.Geometry | no handling documented on the pages read | `c1 <= 0` branch returns `p1`, which covers the zero-length segment because `c2 = 0` | exact comparisons `c1 <= zero` and `c2 <= c1`, no epsilon documented | integer coordinates "promote[d] integer to double"; `numeric_cast` used per ordinate | https://www.boost.org/doc/libs/master/boost/geometry/strategies/cartesian/closest_points_pt_seg.hpp , https://www.boost.org/doc/libs/master/boost/geometry/strategies/cartesian/distance_pythagoras.hpp |
| CGAL | "incorrect results might arise due to overflow" for the built-in `double`; kernel selection documented | `Segment_2::is_degenerate`, "segment s is degenerate, if source and target are equal" | exact-predicates kernels documented: `Exact_predicates_inexact_constructions_kernel` and `Exact_predicates_exact_constructions_kernel` | "even algorithms that, from time to time, crash or compute incorrect results due to accumulated rounding errors" | https://doc.cgal.org/latest/Kernel_23/index.html , https://doc.cgal.org/latest/Kernel_23/classCGAL_1_1Segment__2.html |
| JTS | `Coordinate.isValid()` - "Tests if the coordinate has valid X and Y ordinate values" | `segmentFraction` documented as "the fraction of distance (in [0.0, 1.0])" of the projection | `intersection` (segments) and `lineIntersection` (infinite lines) are separate documented operations | not documented on the pages read | https://locationtech.github.io/jts/javadoc/org/locationtech/jts/geom/Coordinate.html , https://locationtech.github.io/jts/javadoc/org/locationtech/jts/geom/LineSegment.html |
| Shapely | `distance` of an empty `Point()` and of `None` documented as `nan` | not documented on the pages read | `shortest_line` documented: "If a and b intersect, the result is a line with start and end at an intersection point." | not documented on the pages read | https://shapely.readthedocs.io/en/latest/reference/shapely.distance.html , https://shapely.readthedocs.io/en/latest/reference/shapely.shortest_line.html |
| PostGIS | not documented on the pages read | not documented on the pages read | `ST_ClosestPoint` documented as the first point of `ST_ShortestLine` | not documented on the pages read | https://www.postgis.net/docs/ST_Distance.html , https://www.postgis.net/docs/manual-3.3/ST_ClosestPoint.html |
| Turf.js | not documented in the READMEs read | not documented in the READMEs read | `pointToLineDistance` offers a geodesic or planar method; `lineIntersect` returns points only | not documented in the READMEs read | https://unpkg.com/@turf/point-to-line-distance/readme.md , https://unpkg.com/@turf/line-intersect/readme.md |

---

## 9. Items with fewer than two verified precedents, or with no verified precedent

The following items of the unit did not reach two independently documented 2D CAD
systems or geometric kernels on the pages read.

1. **`finite_pt` as a named public predicate on a 2D point type.** Only one documented
   public per-point finiteness predicate was found: JTS `Coordinate.isValid()`
   (https://locationtech.github.io/jts/javadoc/org/locationtech/jts/geom/Coordinate.html).
   The Rust `geo` crate states the requirement on the point type and guards the
   algorithms internally, but no public "is finite" coordinate predicate is listed on
   the pages read (https://docs.rs/geo/latest/geo/geometry/struct.Coord.html).
   Boost.Geometry exposes only the geometry-level `is_valid`
   (https://www.boost.org/doc/libs/latest/libs/geometry/doc/html/geometry/reference/algorithms/is_valid/is_valid_1.html).
   No point-finiteness predicate was found in the CGAL, Shapely, PostGIS or Turf.js
   pages read.

2. **A documented result for `distance` when the inputs contain NaN or Inf.** Only one
   system documents a non-numeric result, and only for empty or absent geometries:
   Shapely returns `nan` for `Point()` and for `None`
   (https://shapely.readthedocs.io/en/latest/reference/shapely.distance.html). No page
   read for Rust `geo`, Boost.Geometry, CGAL, JTS, PostGIS or Turf.js states the result
   of a distance computation on NaN or Inf coordinates.

3. **A dedicated `segments_overlap` primitive that returns the overlap extent.** One
   system was found with an explicit overlap result: the Rust `geo` crate
   (`LineIntersection::Collinear { intersection: Line<F> }`,
   https://raw.githubusercontent.com/georust/geo/master/geo/src/algorithm/line_intersection.rs).
   Boost.Geometry produces the overlap indirectly through `intersection` with a
   Linestring output
   (https://www.boost.org/doc/libs/latest/libs/geometry/doc/html/geometry/reference/algorithms/intersection/intersection_3.html).
   No explicit overlap function was found in the CGAL, JTS, Shapely, PostGIS or
   Turf.js pages read.

4. **A documented numeric tolerance for line or segment intersection.** No epsilon or
   tolerance value was documented on any of the pages read. The Rust `geo` crate uses
   robust orientation predicates and a nearest-endpoint surrogate for ill-conditioned
   cases (https://raw.githubusercontent.com/georust/geo/master/geo/src/algorithm/line_intersection.rs);
   Boost.Geometry uses exact comparisons of dot products
   (https://www.boost.org/doc/libs/master/boost/geometry/strategies/cartesian/closest_points_pt_seg.hpp).

5. **A separate classification for a tangent (single-point touching) intersection.** The
   only such distinction found is the Rust `geo` `is_proper` flag, which marks whether
   the point lies in the interior of both segments
   (https://docs.rs/geo/latest/geo/algorithm/line_intersection/enum.LineIntersection.html).
   JTS separates segment intersection from infinite-line intersection, not tangency
   (https://locationtech.github.io/jts/javadoc/org/locationtech/jts/geom/LineSegment.html).

6. **A dedicated `closest_point_on_segment` API in CGAL, Shapely, PostGIS or Turf.js.**
   None of the pages read for those systems documents a closest-point-on-a-single-
   segment operation. CGAL documents point-on-segment predicates
   (https://doc.cgal.org/latest/Kernel_23/classCGAL_1_1Segment__2.html); Shapely and
   PostGIS document nearest-point operations between whole geometries
   (https://shapely.readthedocs.io/en/latest/reference/shapely.shortest_line.html ,
   https://www.postgis.net/docs/manual-3.3/ST_ClosestPoint.html).

7. **`distance_to_segment` as a named public operation.** Three systems were found:
   Boost.Geometry `projected_point` strategy
   (https://www.boost.org/doc/libs/master/boost/geometry/strategies/cartesian/distance_projected_point.hpp),
   Rust `geo-types` `line_segment_distance`
   (https://raw.githubusercontent.com/georust/geo/master/geo-types/src/private_utils.rs),
   and Turf.js `pointToLineDistance`
   (https://unpkg.com/@turf/point-to-line-distance/readme.md). No named
   point-to-segment distance operation was found in the CGAL, JTS, Shapely or PostGIS
   pages read.

---

## 10. Source index

Access date for every entry: **2026-12-19**.

| # | URL | Read mode |
|---|---|---|
| 1 | https://docs.rs/geo/latest/geo/geometry/struct.Coord.html | documentation |
| 2 | https://docs.rs/geo/latest/geo/enum.Closest.html | documentation |
| 3 | https://docs.rs/geo/latest/geo/algorithm/closest_point/trait.ClosestPoint.html | documentation |
| 4 | https://docs.rs/geo/latest/geo/algorithm/line_intersection/fn.line_intersection.html | documentation |
| 5 | https://docs.rs/geo/latest/geo/algorithm/line_intersection/enum.LineIntersection.html | documentation |
| 6 | https://docs.rs/geo/latest/src/geo/algorithm/euclidean_distance.rs.html | documentation |
| 7 | https://raw.githubusercontent.com/georust/geo/master/geo/src/algorithm/closest_point.rs | source (MIT OR Apache-2.0) |
| 8 | https://raw.githubusercontent.com/georust/geo/master/geo/src/algorithm/line_intersection.rs | source (MIT OR Apache-2.0) |
| 9 | https://raw.githubusercontent.com/georust/geo/master/geo/src/algorithm/line_measures/metric_spaces/euclidean/distance.rs | source (MIT OR Apache-2.0) |
| 10 | https://raw.githubusercontent.com/georust/geo/master/geo-types/src/private_utils.rs | source (MIT OR Apache-2.0) |
| 11 | https://www.boost.org/doc/libs/master/boost/geometry/strategies/cartesian/closest_points_pt_seg.hpp | source (BSL-1.0) |
| 12 | https://www.boost.org/doc/libs/master/boost/geometry/strategies/cartesian/distance_projected_point.hpp | source (BSL-1.0) |
| 13 | https://www.boost.org/doc/libs/master/boost/geometry/strategies/cartesian/distance_pythagoras.hpp | source (BSL-1.0) |
| 14 | https://www.boost.org/doc/libs/latest/libs/geometry/doc/html/geometry/reference/algorithms/intersection/intersection_3.html | documentation |
| 15 | https://www.boost.org/doc/libs/latest/libs/geometry/doc/html/geometry/reference/algorithms/closest_points/closest_points_3.html | documentation |
| 16 | https://www.boost.org/doc/libs/latest/libs/geometry/doc/html/geometry/reference/algorithms/is_valid/is_valid_1.html | documentation |
| 17 | https://doc.cgal.org/latest/Kernel_23/classCGAL_1_1Segment__2.html | documentation only |
| 18 | https://doc.cgal.org/latest/Kernel_23/classCGAL_1_1Line__2.html | documentation only |
| 19 | https://doc.cgal.org/latest/Kernel_23/index.html | documentation only |
| 20 | https://locationtech.github.io/jts/javadoc/org/locationtech/jts/geom/Coordinate.html | documentation only |
| 21 | https://locationtech.github.io/jts/javadoc/org/locationtech/jts/geom/LineSegment.html | documentation only |
| 22 | https://shapely.readthedocs.io/en/latest/reference/shapely.distance.html | documentation only |
| 23 | https://shapely.readthedocs.io/en/latest/reference/shapely.shortest_line.html | documentation only |
| 24 | https://shapely.readthedocs.io/en/latest/reference/shapely.intersection.html | documentation only |
| 25 | https://www.postgis.net/docs/ST_Distance.html | documentation only |
| 26 | https://www.postgis.net/docs/manual-3.3/ST_ClosestPoint.html | documentation only |
| 27 | https://unpkg.com/@turf/point-to-line-distance/readme.md | README |
| 28 | https://unpkg.com/@turf/line-intersect/readme.md | README |

End of report.

