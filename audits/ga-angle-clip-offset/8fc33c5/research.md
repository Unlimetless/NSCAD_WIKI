# Research Report: Angle, Clip, Offset and Signed-Area Precedents in 2D CAD Systems and Geometric Kernels

Unit: ga-angle-clip-offset
Functions and concepts researched (from the task prompt only):
  - nscad::kernel::signed_area
  - nscad::kernel::angle
  - nscad::kernel::normalize_angle
  - nscad::kernel::clip_line_to_box
  - nscad::kernel::extend_segment
  - nscad::kernel::offset_polygon_variable

Access date for every source listed in this report: 2026-12-21.

## 0. Method, scope and reading rules applied

- Blind research. No file of the NSCAD_WIKI repository, of nscad/, of lessons.md or of any audits/ tree was opened. Only the function and concept names above were used as search keys.
- Source code was read only for permissively licensed software: Clipper2 (Boost Software License 1.0), Boost.Geometry (Boost Software License 1.0), the Rust crate geo (MIT OR Apache-2.0). For copyleft software (QCAD, CGAL, GEOS, Open CASCADE, PostGIS, GRASS GIS, R package polyclip, OpenCV) only official user or API documentation was used.
- Every factual statement below is followed by the source URL, the verbatim quote from that page or file, and the access date.
- Retrieval note: doc.cgfal.org did not resolve from this host (NXDOMAIN confirmed with a DNS-over-HTTPS query on 2026-12-21) and docs.opencv.org answered HTTP 403 to direct requests on 2026-12-21; the pages of those two projects were read through the search index on 2026-12-21. For Open CASCADE the URL of the reference-manual mirror is given, because dev.opencascade.org did not serve the requested page from this host on 2026-12-21.
- This report contains no recommendation, evaluation or advice. It records only what the cited systems document or implement.

====================================================================
1. SIGNED AREA  (nscad::kernel::signed_area)
====================================================================

1.1 CGAL - Polygon_2::area() returns a signed value

URL: https://doc.cgfal.org/latest/Polygon/classCGAL_1_1Polygon__2.html (accessed 2026-12-21, via search index)

Verbatim:
    FT|area () const
    | |Returns the signed area of the polygon.

Same page, on how the method is built:
    The methods `is_simple()`, `is_convex()`, `orientation()`, `oriented_side()`, `bounded_side()`, `bbox()`, `area()`, `left_vertex()`, `right_vertex()`, `top_vertex()` and `bottom_vertex()` are all implemented using the algorithms on sequences of 2D points.

1.2 Clipper2 - shoelace accumulation, signed result, zero for short paths

URL (source, BSL-1.0): https://github.com/AngusJohnson/Clipper2/blob/main/CPP/Clipper2Lib/include/clipper2/clipper.core.h (accessed 2026-12-21)

Verbatim:
    template <typename T>
    inline double Area(const Path<T>& path)
    {
      size_t cnt = path.size();
      if (cnt < 3) return 0.0;
      double a = 0.0;
      typename Path<T>::const_iterator it1, it2 = path.cend() - 1, stop = it2;
      if (!(cnt & 1)) ++stop;
      for (it1 = path.cbegin(); it1 != stop;)
      {
        a += static_cast<double>(it2->y + it1->y) * (it2->x - it1->x);
        it2 = it1 + 1;
        a += static_cast<double>(it1->y + it2->y) * (it1->x - it2->x);
        it1 += 2;
      }
      if (cnt & 1)
        a += static_cast<double>(it2->y + it1->y) * (it2->x - it1->x);
      return (a * 0.5);
    }

Verbatim (orientation helper built on the same value):
    template <typename T>
    inline bool IsPositive(const Path<T>& poly)
    {
      // A curve has positive orientation [and area] if a region 'R'
      // is on the left when traveling around the outside of 'R'.
      //https://mathworld.wolfram.com/CurveOrientation.html
      //nb: This statement is premised on using Cartesian coordinates
      return Area<T>(poly) >= 0;
    }

Documented degenerate case: a path with fewer than three points returns 0.0 (line "if (cnt < 3) return 0.0;").

1.3 Rust crate geo - one trait exposing signed and unsigned area

URL (documentation): https://docs.rs/geo/0.34.0/geo/algorithm/area/trait.Area.html (accessed 2026-12-21)
URL (source, MIT/Apache-2.0): https://docs.rs/geo/0.34.0/src/geo/algorithm/area.rs.html (accessed 2026-12-21)

Verbatim (trait definition):
    pub trait Area<T>
    where
    T: CoordNum,
    {
        fn signed_area( & self ) -> T;

        fn unsigned_area( & self ) -> T;
    }

Verbatim (documented sign behaviour, orientation of the ring flips the sign, magnitude does not change):
        assert_eq!(polygon.signed_area(), 30.);
        assert_eq!(polygon.unsigned_area(), 30.);

        polygon.exterior_mut(|line_string| {
            line_string.0.reverse();
        });

        assert_eq!(polygon.signed_area(), -30.);
        assert_eq!(polygon.unsigned_area(), 30.);

Verbatim (how the signed area is produced):
    // Calculation of simple (no interior holes) Polygon area
    pub ( crate ) fn get_linestring_area<T>(linestring: & LineString<T>) -> T
    where
    T: CoordFloat,
    {
        twice_signed_ring_area(linestring) / (T::one() + T::one())
    }

Verbatim (non-areal geometries return zero):
        fn signed_area( & self ) -> T {
            T::zero()
        }

1.4 Boost.Geometry - area over the closed-clockwise view of a ring

URL (documentation): https://www.boost.org/doc/libs/master/libs/geometry/doc/html/geometry/reference/algorithms/area/area_1.html (accessed 2026-12-21)
URL (source, BSL-1.0): https://github.com/boostorg/geometry/blob/master/include/boost/geometry/algorithms/area.hpp (accessed 2026-12-21)

Verbatim (documentation):
    The free function area calculates the area of a geometry. It uses the
    default strategy, based on the coordinate system of the geometry.

    The area algorithm calculates the surface area of all geometries having
    a surface, namely box, polygon, ring, multipolygon. The units are the
    square of the units used for the points defining the surface. If subject
    geometry is defined in meters, then area is calculated in square meters.

Verbatim (source, ring_area):
        // An open ring has at least three points,
        // A closed ring has at least four points,
        // if not, there is no (zero) area
        if (boost::size(ring) < detail::minimum_ring_size<Ring>::value)
        {
            return typename area_result<Ring, Strategies>::type();
        }

        detail::closed_clockwise_view<Ring const> const view(ring);

1.5 GEOS - orientation index as the signed quantity

URL: https://libgeos.org/doxygen/classgeos_1_1algorithm_1_1Orientation.html (accessed 2026-12-21)

Verbatim:
    static int index (const geom::CoordinateXY &p1, const geom::CoordinateXY &p2, const geom::CoordinateXY &q)

    Returns the orientation index of the direction of the point q relative to a directed infinite line specified by p1-p2.

    The index indicates whether the point lies to the Orientation::LEFT or Orientation::RIGHT of the line, or lies on it Orientation::COLLINEAR . The index also indicates the orientation of the triangle formed by the three points ( Orientation::COUNTERCLOCKWISE , Orientation::CLOCKWISE , or Orientation::STRAIGHT )

    static bool isCCW (const geom::CoordinateSequence *ring)

    static bool isCCWArea (const geom::CoordinateSequence *ring)

Enumeration members on the same page: COLLINEAR = 0 (and the corresponding LEFT / RIGHT members).

1.6 PostGIS - area of a polygon (magnitude)

URL: https://postgis.net/docs/ST_Area.html (accessed 2026-12-21)

Verbatim:
    Returns the area of a polygonal geometry.

    For geometry types a 2D Cartesian (planar) area is computed, with units specified by the SRID.

1.7 OpenCV - contour area with an orientation switch

URL: https://docs.opencv.org/5.x/main_modules/geometry_shape.html (accessed 2026-12-21, via search index; direct request returned HTTP 403)

Verbatim (function table row):
    double | cv::contourArea( InputArray contour, bool oriented = false ) | Calculates a contour area.

1.8 Signed-area precedents, side by side

| System | Function | Sign of the result | Documented degenerate case |
| --- | --- | --- | --- |
| CGAL | Polygon_2::area() | signed ("Returns the signed area of the polygon.") | none stated on the class page |
| Clipper2 | Area(path) | signed; IsPositive() tests Area >= 0 | "if (cnt < 3) return 0.0;" |
| Rust geo | Area::signed_area() / unsigned_area() | signed and unsigned are separate methods of one trait | non-areal types return T::zero() |
| Boost.Geometry | area() | magnitude (ring iterated through closed_clockwise_view) | "if not, there is no (zero) area" for too-short rings |
| GEOS | Orientation::index / isCCW / isCCWArea | categorical sign (LEFT/RIGHT/COLLINEAR, CW/CCW/STRAIGHT) | COLLINEAR = 0 |
| PostGIS | ST_Area | magnitude | not stated |
| OpenCV | contourArea(contour, oriented) | magnitude by default, orientation is a parameter | not stated |

====================================================================
2. ANGLE  (nscad::kernel::angle)
====================================================================

2.1 QCAD - angle of a line

URL: http://qcad.org/api/classes/RLine/ (accessed 2026-12-21)

Verbatim:
    double RLine:: getAngle () const
    Returns: Angle of the line from start to end point (in rad).

Same page, the angle of a line at a given distance:
    virtual double RLine:: getAngleAt ( double distance , RS::From from = RS::FromStart) const
    Returns: Angle of the line at the given distance from the given end (always constant for a line).

2.2 Boost.Geometry - azimuth of a segment

URL: https://www.boost.org/doc/libs/master/libs/geometry/doc/html/geometry/reference/algorithms/azimuth/azimuth_2.html (accessed 2026-12-21)

Verbatim:
    Calculate azimuth of a segment defined by a pair of points.

    Returns
    Azimuth in radians.

    Behavior
    The algorithm calculates the azimuth of a segment defined by a pair of points.

    Note
    The result is in the range -pi to pi radians.

    Note
    PostGIS contains an algorithm ST_Azimuth with the same functionality but could return different results e.g. result normalized to range 0 to pi instead of range -pi to pi.

2.3 PostGIS - ST_Azimuth, and the coincident-point case

URL: https://postgis.net/docs/ST_Azimuth.html (accessed 2026-12-21)

Verbatim:
    Returns the azimuth in radians of the target point from the origin point,
    or NULL if the two points are coincident.

    The azimuth angle is a positive clockwise angle
    referenced from the positive Y axis (geometry) or the North meridian (geography):
    North = 0; Northeast = pi/4; East = pi/2; Southeast = 3pi/4;
    South = pi; Southwest 5pi/4; West = 3pi/2; Northwest = 7pi/4.

2.4 Open CASCADE - angle between two directions

URL: https://occt3d.com/dev/doc/refman/html/classgp___dir.html (accessed 2026-12-21)

Verbatim:
    double gp_Dir::Angle ( const gp_Dir & theOther ) const
    Computes the angular value in radians between <me> and <theOther>. This value is always positive in 3 D space. Returns the angle in the range [0, PI].

Verbatim (signed angle against a reference direction):
    double gp_Dir::AngleWithRef ( const gp_Dir & theOther , const gp_Dir & theVRef ) const
    Computes the angular value between <me> and <theOther>. <theVRef> is the direction of reference normal to <me> and <theOther> and its orientation gives the positive sense of rotation. If the cross product <me> ^ <theOther> has the same orientation as <theVRef> the angular value is positive else negative. Returns the angular value in the range -PI and PI (in radians). Raises DomainError if <me> and <theOther> are not parallel this exception is raised when <theVRef> is in the same plane as <me> and <theOther> The tolerance criterion is Resolution from package gp.

Verbatim (degenerate input, zero-length vector, and the tolerance used):
    Normalizes the vector theV and creates a direction. Raises ConstructionError if theV.Magnitude() <= Resolution.

    Creates a direction with its 3 cartesian coordinates. Raises ConstructionError if std::sqrt(theXv*theXv + theYv*theYv + theZv*theZv) <= Resolution

2.5 CGAL - angle() is categorical, not numeric

URL: https://doc.cgfal.org/latest/Kernel_23/group__angle__grp.html (accessed 2026-12-21, via search index)

Verbatim:
    template<typename Kernel >
    Angle CGAL::angle (const CGAL::Vector_2< Kernel > &u, const CGAL::Vector_2< Kernel > &v)
    returns `CGAL::OBTUSE`, `CGAL::RIGHT` or `CGAL::ACUTE` depending on the angle formed by the two vectors `u` and `v`.

    template<typename Kernel >
    Angle CGAL::angle (const CGAL::Point_2< Kernel > &p, const CGAL::Point_2< Kernel > &q, const CGAL::Point_2< Kernel > &r)
    returns `CGAL::OBTUSE`, `CGAL::RIGHT` or `CGAL::ACUTE` depending on the angle formed by the three points `p`, `q`, `r` (`q` being the vertex of the angle).

2.6 Angle precedents, side by side

| System | Function | Numeric range stated | Degenerate case stated |
| --- | --- | --- | --- |
| QCAD | RLine::getAngle | none stated ("in rad") | none stated |
| Boost.Geometry | azimuth(p1,p2) | "The result is in the range -pi to pi radians." | none stated |
| PostGIS | ST_Azimuth | North = 0 ... Northwest = 7pi/4 (clockwise from north) | "or NULL if the two points are coincident" |
| Open CASCADE | gp_Dir::Angle | "the range [0, PI]" | "Raises ConstructionError if theV.Magnitude() <= Resolution" |
| Open CASCADE | gp_Dir::AngleWithRef | "the range -PI and PI (in radians)" | "Raises DomainError if <me> and <theOther> are not parallel" |
| CGAL | angle(u,v) | categorical enum OBTUSE / RIGHT / ACUTE | none stated |

====================================================================
3. NORMALIZE ANGLE  (nscad::kernel::normalize_angle)
====================================================================

3.1 Intervals actually documented by the 2D systems

Boost.Geometry (URL: https://www.boost.org/doc/libs/master/libs/geometry/doc/html/geometry/reference/algorithms/azimuth/azimuth_2.html, accessed 2026-12-21):
    The result is in the range -pi to pi radians.

PostGIS (URL: https://postgis.net/docs/ST_Azimuth.html, accessed 2026-12-21):
    The azimuth angle is a positive clockwise angle
    referenced from the positive Y axis (geometry) or the North meridian (geography):
    North = 0; Northeast = pi/4; East = pi/2; Southeast = 3pi/4;
    South = pi; Southwest 5pi/4; West = 3pi/2; Northwest = 7pi/4.

Open CASCADE (URL: https://occt3d.com/dev/doc/refman/html/classgp___dir.html, accessed 2026-12-21):
    Returns the angle in the range [0, PI].
    Returns the angular value in the range -PI and PI (in radians).

QCAD (URL: http://qcad.org/api/classes/RLine/, accessed 2026-12-21):
    Returns: Angle of the line from start to end point (in rad).
    (no interval is stated in the reference page)

3.2 CGAL - directions are compared by angle, without a numeric interval

URL: https://doc.cgfal.org/latest/Kernel_23/classCGAL_1_1Direction__2.html (accessed 2026-12-21, via search index)

Verbatim:
    An object `d` of the class `Direction_2` is a vector in the two-dimensional vector space ( R^2 ) where we forget about its length.

    Further, they can be used to indicate angles.
    The slope of a direction is `dy()`/`dx()`.

    There is a total order on directions.We compare the angles between the positive `x`-axis and the directions in counterclockwise order.

    bool counterclockwise_in_between (const Direction_2< Kernel > &d1, const Direction_2< Kernel > &d2) const
    returns true, iff `d` is not equal to `d1`, and `d` is in the angle sector defined by `d1` and `d2`, oriented counterclockwise.

3.3 General-purpose language reference (explicitly not a CAD kernel; used because no 2D CAD kernel documented the special values of its angle primitive)

C++ std::atan2 (URL: https://en.cppreference.com/w/cpp/numeric/math/atan2, accessed 2026-12-21)

Verbatim:
    If no errors occur, the arc tangent of y / x ( arctan( y x ) ) in the range [-pi, +pi] radians, is returned.

    If a domain error occurs, an implementation-defined value is returned (NaN where supported).

    If a range error occurs due to underflow, the correct result (after rounding) is returned.

3.4 Normalization precedents, side by side

| System | Documented interval | Direction of the sweep | Special values documented |
| --- | --- | --- | --- |
| Boost.Geometry | -pi .. pi | counterclockwise (positive x-axis reference) | none |
| PostGIS | 0 .. 2pi | clockwise from positive Y axis | NULL for coincident points |
| Open CASCADE (Angle) | 0 .. PI | unsigned magnitude | ConstructionError when the vector magnitude <= Resolution |
| Open CASCADE (AngleWithRef) | -PI .. PI | sign taken from the cross product | DomainError when the two directions are not parallel |
| CGAL | no numeric interval (total order on directions) | counterclockwise from positive x-axis | none |
| QCAD | none stated | not stated | none |

====================================================================
4. CLIP LINE TO BOX  (nscad::kernel::clip_line_to_box)
====================================================================

4.1 QCAD - Liang-Barsky clipping of a line to a 2D box

URL: http://qcad.org/api/classes/RLine/ (accessed 2026-12-21)

Verbatim:
    void RLine:: clipToXY ( const RBox & box )
    Clips this line to the given 2D bounding box using the Liang-Barsky algorithm.
    Sets both endpoints to invalid if the line is entirely outside the box.

4.2 Clipper2 - dedicated fast rectangular clipping, separate class for lines

URL (source, BSL-1.0): https://github.com/AngusJohnson/Clipper2/blob/main/CPP/Clipper2Lib/include/clipper2/clipper.rectclip.h (accessed 2026-12-21)
URL (source, BSL-1.0): https://github.com/AngusJohnson/Clipper2/blob/main/CPP/Clipper2Lib/include/clipper2/clipper.h (accessed 2026-12-21)

Verbatim (header banner):
    Purpose   :   FAST rectangular clipping

Verbatim (public entry points, clipper.h):
    inline Paths64 RectClip(const Rect64& rect, const Path64& path)
    inline Paths64 RectClipLines(const Rect64& rect, const Path64& line)
    inline Paths64 RectClipLines(const Rect64& rect, const Paths64& lines)

Verbatim (clipper.rectclip.h):
    // Location: the order is important here, see StartLocsIsClockwise()
    enum class Location { Left, Top, Right, Bottom, Inside };

    class RectClip64 {
      ...
      OutPt2List results_;  // each path can be broken into multiples
      OutPt2List edges_[8]; // clockwise and counter-clockwise
    };

    class RectClipLines64 : public RectClip64 {
     private:
      void ExecuteInternal(const Path64& path);
      Path64 GetPath(OutPt2*& op);
     public:
      explicit RectClipLines64(const Rect64& rect) : RectClip64(rect) {}
      Paths64 Execute(const Paths64& paths);
    };

4.3 GEOS - GEOSClipByRect

URL: https://libgeos.org/doxygen/geos__c_8h.html (accessed 2026-12-21; the C API header page, function GEOSClipByRect)

Verbatim:
    GEOSGeometry * GEOSClipByRect ( const GEOSGeometry * g , double xmin , double ymin , double xmax , double ymax )

    Intersection optimized for a rectangular clipping polygon. Supposed to be faster than using GEOSIntersection() . Not guaranteed to return valid results.

    This function does not support curved types directly. If curve-to-line conversion parameters are registered with the context, curved inputs will be automatically converted to lines. Otherwise, the operation will fail. This function outputs linear geometry types only.

    Parameters
    g The input geometry to be clipped
    xmin Left bound of clipping rectangle

4.4 Shapely - clip_by_rect

URL: https://shapely.readthedocs.io/en/stable/reference/shapely.clip_by_rect.html (accessed 2026-12-21)

Verbatim:
    Return the portion of a geometry within a rectangle.
    The geometry is clipped in a fast but possibly dirty way. The output is
    not guaranteed to be valid. No exceptions will be raised for topological
    errors.

    Note: empty geometries or geometries that do not overlap with the
    specified bounds will result in GEOMETRYCOLLECTION EMPTY.

Verbatim (documented example, a line clipped by a rectangle):
    >>> import shapely
    >>> from shapely import LineString , Polygon
    >>> line = LineString ([( 0 , 0 ), ( 10 , 10 )])
    >>> shapely . clip_by_rect ( line , 0. , 0. , 1. , 1. )
    <LINESTRING (0 0, 1 1)>

4.5 Boost.Geometry - intersection, boxes are an accepted input

URL: https://www.boost.org/doc/libs/master/libs/geometry/doc/html/geometry/reference/algorithms/intersection/intersection_3.html (accessed 2026-12-21)

Verbatim:
    The free function intersection calculates the spatial set theoretic intersection
    of two geometries.

    Behavior
    GeometryOut is a Point | Calculates intersection points of input geometries
    GeometryOut is a Linestring | Calculates intersection linestrings of input (multi)linestrings
    GeometryOut is a Polygon | Calculates intersection polygons of input (multi)polygons and/or boxes

4.6 Clip-line-to-box precedents, side by side

| System | Entry point | Algorithm named | Degenerate / out-of-range case documented |
| --- | --- | --- | --- |
| QCAD | RLine::clipToXY(box) | "using the Liang-Barsky algorithm" | "Sets both endpoints to invalid if the line is entirely outside the box." |
| Clipper2 | RectClipLines(rect, line) | not named ("FAST rectangular clipping") | result container holds "each path can be broken into multiples" |
| GEOS | GEOSClipByRect(g, xmin, ymin, xmax, ymax) | not named | "Not guaranteed to return valid results." |
| Shapely | clip_by_rect(geometry, xmin, ymin, xmax, ymax) | not named | "geometries that do not overlap with the specified bounds will result in GEOMETRYCOLLECTION EMPTY." |
| Boost.Geometry | intersection(geometry1, geometry2, geometry_out) | not named | "GeometryOut is a Polygon | Calculates intersection polygons of input (multi)polygons and/or boxes" |

====================================================================
5. EXTEND SEGMENT  (nscad::kernel::extend_segment)
====================================================================

5.1 PostGIS - ST_LineExtend, extension by a distance along the line

URL: https://postgis.net/docs/ST_LineExtend.html (accessed 2026-12-21)

Verbatim:
    ST_LineExtend - Returns a line extended forwards and backwards by specified distances.

    Synopsis
    geometry ST_LineExtend(geometry line, float distance_forward, float distance_backward=0.0)

    Returns a line extended forwards and backwards by adding new start (and end) points at the given distance(s).
    A distance of zero does not add a point.
    Only non-negative distances are allowed.
    The direction(s) of the added point(s) is determined by the first (and last) two distinct points of the line.
    Duplicate points are ignored.
    Availability: 3.4.0

Verbatim (documented example):
    SELECT ST_AsText(ST_LineExtend('LINESTRING(0 0, 0 10)'::geometry, 5, 6));
    LINESTRING(0 -6,0 0,0 10,0 15)

5.2 Clipper2 - end caps extend an open path by the offset distance

URL (source, BSL-1.0): https://github.com/AngusJohnson/Clipper2/blob/main/CPP/Clipper2Lib/include/clipper2/clipper.offset.h (accessed 2026-12-21)
URL (source, BSL-1.0): https://github.com/AngusJohnson/Clipper2/blob/main/CPP/Clipper2Lib/src/clipper.offset.cpp (accessed 2026-12-21)

Verbatim (header, end types):
    enum class EndType {Polygon, Joined, Butt, Square, Round};
    //Butt   : offsets both sides of a path, with square blunt ends
    //Square : offsets both sides of a path, with square extended ends
    //Round  : offsets both sides of a path, with round extended ends
    //Joined : offsets both sides of a path, with joined ends
    //Polygon: offsets only one side of a closed path

Verbatim (implementation, the two end caps of an open path):
    void ClipperOffset::OffsetOpenPath(Group& group, const Path64& path)
    {
        // do the line start cap
    ...
        // do the line end cap

Verbatim (implementation, square end = the end is extended by the offset distance and the corner point is found by intersecting the two offset lines):
    void ClipperOffset::DoSquare(const Path64& path, size_t j, size_t k)
    {
    ...
        // now offset the original vertex delta units along unit vector
        PointD ptQ = PointD(path[j]);
        ptQ = TranslatePoint(ptQ, abs_delta * vec.x, abs_delta * vec.y);
        // get perpendicular vertices
        PointD pt1 = TranslatePoint(ptQ, group_delta_ * vec.y, group_delta_ * -vec.x);
        PointD pt2 = TranslatePoint(ptQ, group_delta_ * -vec.y, group_delta_ * vec.x);
        // get 2 vertices along one edge offset
        PointD pt3 = GetPerpendicD(path[k], norms[k], group_delta_);

5.3 GEOS - LineIntersector, intersection points along a segment

URL: https://libgeos.org/doxygen/classgeos_1_1algorithm_1_1LineIntersector.html (accessed 2026-12-21)

Verbatim:
    A LineIntersector is an algorithm that can both test whether two line segments intersect and compute the intersection point if they do.

    The intersection point may be computed in a precise or non-precise manner. Computing it precisely involves rounding it to an integer. (This assumes that the input coordinates have been made precise by scaling them to an integer grid.)

    Enumerator NO_INTERSECTION Indicates that line segments do not intersect.
    Enumerator POINT_INTERSECTION Indicates that line segments intersect in a single point.
    Enumerator COLLINEAR_INTERSECTION Indicates that line segments intersect in a line segment.

    bool isProper () const
    Tests whether an intersection is proper.

    double getEdgeDistance (std::size_t geomIndex, std::size_t intIndex) const
    Computes the "edge distance" of an intersection point along the specified input line segment.

    std::size_t getIndexAlongSegment (std::size_t segmentIndex, std::size_t intIndex)
    Computes the index of the intIndex'th intersection point in the direction of a specified input line segment.

5.4 CGAL - Segment_2 as a directed, closed segment primitive

URL: https://doc.cgfal.org/latest/Kernel_23/classCGAL_1_1Segment__2.html (accessed 2026-12-21, via search index)

Verbatim:
    An object `s` of the data type `Segment_2` is a directed straight line segment in the two-dimensional Euclidean plane, i.e. a straight line segment [p,q] connecting two points p,q in R^2.

    The segment is topologically closed, i.e. the end points belong to it.

    Point `p` is called the source and `q` is called the target of `s`.

    The length of `s` is the Euclidean distance between `p` and `q`.

    Segment_2 (const Point_2< Kernel > &p, const Point_2< Kernel > &q)
    introduces a segment `s` with source `p` and target `q`.

5.5 Extend-segment precedents, side by side

| System | What it documents | Distance-based extension | Degenerate case documented |
| --- | --- | --- | --- |
| PostGIS | ST_LineExtend(line, distance_forward, distance_backward) | yes, along the first/last two distinct points | "A distance of zero does not add a point." / "Only non-negative distances are allowed." / "Duplicate points are ignored." |
| Clipper2 | open-path end caps (Butt/Square/Round/Joined) | the end is extended by the offset distance | no separate statement |
| GEOS | LineIntersector, intersection point and its position along a segment | no (intersection distance only) | COLLINEAR_INTERSECTION / NO_INTERSECTION / POINT_INTERSECTION |
| CGAL | Segment_2 primitive, source/target, closed segment | no | none stated |

====================================================================
6. VARIABLE POLYGON OFFSET  (nscad::kernel::offset_polygon_variable)
====================================================================

6.1 Clipper2 - a per-vertex delta callback (variable offset)

URL (source, BSL-1.0): https://github.com/AngusJohnson/Clipper2/blob/main/CPP/Clipper2Lib/include/clipper2/clipper.offset.h (accessed 2026-12-21)
URL (source, BSL-1.0): https://github.com/AngusJohnson/Clipper2/blob/main/CPP/Clipper2Lib/src/clipper.offset.cpp (accessed 2026-12-21)

Verbatim (header, the callback type and the entry points):
    typedef std::function<double(const Path64& path, const PathD& path_normals, size_t curr_idx, size_t prev_idx)> DeltaCallback64;

    void Execute(double delta, Paths64& sols_64);
    void Execute(double delta, PolyTree64& polytree);
    void Execute(DeltaCallback64 delta_cb, Paths64& paths);

    void SetDeltaCallback(DeltaCallback64 cb);

Verbatim (implementation, the delta is re-queried per vertex):
    group_delta_ = deltaCallback64_(path, norms, j, k);
    if (group.is_reversed) group_delta_ = -group_delta_;
    }
    if (std::fabs(group_delta_) <= floating_point_tolerance)
    {
        path_out.emplace_back(path[j]);
        return;
    }

Verbatim (implementation, the constant-delta assumption is dropped when a callback is used):
    if (deltaCallback64_) {
        // when deltaCallback64_ is assigned, group_delta_ won't be constant,
        // so we'll need to do the following calculations for *every* vertex.
        double abs_delta = std::fabs(group_delta_);
        double arcTol = (arc_tolerance_ > floating_point_tolerance ?
            std::min(abs_delta, arc_tolerance_) : abs_delta * arc_const);
        double steps_per_360 = std::min(PI / std::acos(1 - arcTol / abs_delta), abs_delta * PI);
        step_sin_ = std::sin(2 * PI / steps_per_360);
        step_cos_ = std::cos(2 * PI / steps_per_360);
        if (group_delta_ < 0.0) step_sin_ = -step_sin_;
        steps_per_rad_ = steps_per_360 / (2 * PI);
    }

Verbatim (implementation, the concave-join test depends on the sign of the local delta):
    if (cos_a > -0.999 && (sin_a * group_delta_ < 0)) // test for concavity first (#593)

Verbatim (implementation, near-straight join and the miter limit):
    else if (cos_a > 0.999 && join_type_ != JoinType::Round)
    {
        // almost straight - less than 2.5 degree (#424, #482, #526 & #724)
        DoMiter(path, j, k, cos_a);
    }
    else if (join_type_ == JoinType::Miter)
    {
        // miter unless the angle is sufficiently acute to exceed ML
        if (cos_a > temp_lim_ - 1) DoMiter(path, j, k, cos_a);

    temp_lim_ = (miter_limit_ <= 1) ?
        2.0 :
        2.0 / (miter_limit_ * miter_limit_);

Verbatim (implementation, the tolerances and the degenerate cases):
    const double floating_point_tolerance = 1e-12;

    const double arc_const = 0.002; // <-- 1/500

    if (std::abs(delta) < 0.5) // ie: offset is insignificant
    {
        Paths64::size_type sol_size = 0;
        for (const Group& group : groups_) sol_size += group.paths_in.size();
        solution->reserve(sol_size);
        for (const Group& group : groups_)
            copy(group.paths_in.begin(), group.paths_in.end(), back_inserter(*solution));
    }

Verbatim (header, the arc tolerance knob):
    //ArcTolerance: needed for rounded offsets (See offset_triginometry2.svg)
    double ArcTolerance() const { return arc_tolerance_; }

Verbatim (implementation, single-vertex path):
            if (group_delta_ < 1) continue;

Verbatim (header, the join types):
    enum class JoinType { Square, Bevel, Round, Miter };
    //Square : Joins are 'squared' at exactly the offset distance (more complex code)
    //Bevel  : Similar to Square, but the offset distance varies with angle (simple code & faster)

6.2 GRASS GIS v.buffer - per-feature buffer distance and anisotropic buffer

URL: https://grass.osgeo.org/grass-stable/manuals/v.buffer.html (accessed 2026-12-21, via search index)

Verbatim:
    v.buffer
    Creates a buffer around vector features of given type.

    distance=float
    Buffer distance along major axis in map units

    minordistance=float
    Buffer distance along minor axis in map units

    angle=float
    Angle of major axis in degrees
    Default: 0

    column=name
    Name of column to use for buffer distances

    scale=float
    Scaling factor for attribute column values
    Default: 1.0

    tolerance=float
    Maximum distance between theoretical arc and polygon segments as multiple of buffer (default 0.01)

    -c
    Do not make caps at the ends of polylines

    -s
    Make outside corners straight

6.3 Boost.Geometry - buffer with a distance and a chord length

URL: https://www.boost.org/doc/libs/master/libs/geometry/doc/html/geometry/reference/algorithms/buffer/buffer_4.html (accessed 2026-12-21)

Verbatim:
    The free function buffer calculates the buffer (a polygon being the spatial
    point set collection within a specified maximum distance from a geometry)
    of a geometry.

    Synopsis
    template < typename Input , typename Output , typename Distance >
    void buffer ( Input const & geometry_in , Output & geometry_out , Distance const & distance ,
    Distance const & chord_length = - 1 )

    distance
    The distance to be used for the buffer

6.4 GEOS - buffer parameters (single distance, join and cap styles, mitre limit)

URL: https://libgeos.org/doxygen/classgeos_1_1operation_1_1buffer_1_1BufferParameters.html (accessed 2026-12-21)
URL: https://libgeos.org/doxygen/classgeos_1_1operation_1_1buffer_1_1BufferBuilder.html (accessed 2026-12-21)

Verbatim:
    BufferParameters (int quadrantSegments)
    BufferParameters (int quadrantSegments, EndCapStyle endCapStyle)
    Creates a set of parameters with the given quadrantSegments and endCapStyle values.
    BufferParameters (int quadrantSegments, EndCapStyle endCapStyle, JoinStyle joinStyle, double mitreLimit)

    void setQuadrantSegments (int quadSegs)
    EndCapStyle getEndCapStyle () const
    void setEndCapStyle ( EndCapStyle style)
    JoinStyle getJoinStyle () const
    void setJoinStyle ( JoinStyle style)

    enum EndCapStyle { CAP_ROUND = 1, ... }
    CAP_ROUND Specifies a round line buffer end cap style.
    CAP_FLAT Specifies a flat line buffer end cap style.

    enum JoinStyle { JOIN_ROUND = 1, ... }

6.5 R package polyclip - polylineoffset with join type, end type and tolerances

URL: https://cloud.r-project.org/web/packages/polyclip/polyclip.pdf (accessed 2026-12-21, via search index)

Verbatim:
    polylineoffset
    Polygonal Line Offset
    Given a list of polygonal lines, compute the offset region (guard region, buffer region, morphological dilation) formed by shifting the boundary outwards by a specified distance.

    Usage
    polylineoffset(A, delta,
    ...
    eps, x0, y0,
    miterlim=2, arctol=abs(delta)/100,
    jointype=c("square", "round", "miter"),
    endtype = c("closedpolygon", "closedline",
    "openbutt", "opensquare", "openround",
    "closed", "butt", "square", "round"))

    delta
    Distance over which the boundary should be shifted.

    miterlim, arctol
    Tolerance parameters: see Details.

    jointype
    Type of join operation to be performed at each vertex.

    endtype
    Type of geometrical operation to be performed at the start and end of each line.

6.6 Variable-offset precedents, side by side

| System | Entry point | Distance can vary | Documented tolerances | Documented degenerate case |
| --- | --- | --- | --- | --- |
| Clipper2 | SetDeltaCallback / Execute(DeltaCallback64, Paths64&) | yes, per vertex and per path end | floating_point_tolerance = 1e-12, arc_const = 0.002, miter_limit (default 2.0), arc_tolerance | "if (std::fabs(group_delta_) <= floating_point_tolerance)" emits the original vertex; "if (std::abs(delta) < 0.5) // ie: offset is insignificant" returns the input paths; "if (group_delta_ < 1) continue;" for a single-point path |
| GRASS GIS | v.buffer | yes, per feature through an attribute column; anisotropic via distance/minordistance/angle | "tolerance ... Maximum distance between theoretical arc and polygon segments as multiple of buffer (default 0.01)" | caps can be suppressed with -c |
| Boost.Geometry | buffer(in, out, distance, chord_length = -1) | no, one distance per call | chord_length for round joins and caps | not stated |
| GEOS | BufferParameters(quadrantSegments, endCapStyle, joinStyle, mitreLimit) | no, one distance per operation | mitreLimit, quadrantSegments | not stated |
| R polyclip | polylineoffset(A, delta, ...) | no, one delta | miterlim = 2, arctol = abs(delta)/100 | endtype "openbutt"/"opensquare"/"openround" |

====================================================================
7. ITEMS WITH FEWER OR NO VERIFIED PRECEDENT
====================================================================

7.1 offset_polygon_variable
Only two documented variable-distance behaviours were found in the 2D CAD / GIS / kernel domain: the Clipper2 DeltaCallback64, which re-queries the offset distance per vertex and per path end, and the GRASS GIS v.buffer, which takes the distance from an attribute column per feature and can also use an anisotropic major/minor distance pair. Boost.Geometry buffer, GEOS BufferParameters, R polyclip polylineoffset and Shapely use a single constant distance per operation. No 2D CAD kernel documentation was found that describes a per-vertex variable offset with miter/round join semantics described independently of Clipper2.

7.2 normalize_angle
No 2D CAD system or geometric kernel was found that documents a standalone wrapping function with a stated interval. The intervals that exist are attached to the angle function itself: Boost.Geometry azimuth (-pi .. pi), PostGIS ST_Azimuth (0 .. 2pi, clockwise from north), Open CASCADE gp_Dir::Angle (0 .. PI) and gp_Dir::AngleWithRef (-PI .. PI). QCAD RLine::getAngle states the unit but no interval. CGAL provides a total order on directions rather than a numeric angle interval.

7.3 extend_segment
Only PostGIS ST_LineExtend documents extension of a segment by a distance in the segment direction, together with its edge cases (zero distance, negative distance, duplicate points). The other precedents cover a different part of the family: Clipper2 end caps extend an open path by the offset distance, GEOS LineIntersector computes where two segments meet and how far along a segment that point is, and CGAL Segment_2 defines the directed closed segment primitive. No 2D CAD kernel documentation was found for extending a segment to the intersection with another segment.

7.4 clip_line_to_box
Only the QCAD reference page names the algorithm ("using the Liang-Barsky algorithm"). GEOS, Shapely and Clipper2 document rectangular clipping of lines and polygons without naming the algorithm and without documenting the exact behaviour for a line that misses the box (GEOS: "Not guaranteed to return valid results."; Shapely: the empty result is a GEOMETRYCOLLECTION EMPTY). Boost.Geometry documents boxes only as inputs to polygon intersection; no documented line-against-box entry point was found on the pages reached.

7.5 signed_area
Documented degenerate handling is limited to Clipper2 ("if (cnt < 3) return 0.0;") and Boost.Geometry ("An open ring has at least three points, A closed ring has at least four points, if not, there is no (zero) area"). No 2D CAD kernel documentation was found for the behaviour of a signed area when the input coordinates contain NaN or infinity. PostGIS ST_Area and GEOS Orientation expose a magnitude or a categorical sign rather than a signed magnitude.

7.6 angle
No 2D CAD kernel documentation was found for the numeric value of an angle when one of the two operands has zero length. Open CASCADE is the only system found that documents a rule for that situation, and it is expressed as a construction error on the direction object rather than on an angle function ("Raises ConstructionError if theV.Magnitude() <= Resolution"). The NaN behaviour of the underlying arc-tangent primitive appears only in a general-purpose language reference (std::atan2), not in any 2D CAD or geometric kernel documentation reached.

====================================================================
8. SOURCE LIST
====================================================================

All URLs accessed on 2026-12-21. "direct" = page fetched directly; "search index" = page read through the search index because the host did not serve the page to a direct request from this machine.

2D CAD systems and geometric kernels
 1. CGAL, Polygon_2::area() - https://doc.cgfal.org/latest/Polygon/classCGAL_1_1Polygon__2.html (search index; doc.cgfal.org did not resolve from this host)
 2. CGAL, CGAL::angle() - https://doc.cgfal.org/latest/Kernel_23/group__angle__grp.html (search index)
 3. CGAL, Direction_2 - https://doc.cgfal.org/latest/Kernel_23/classCGAL_1_1Direction__2.html (search index)
 4. CGAL, Segment_2 - https://doc.cgfal.org/latest/Kernel_23/classCGAL_1_1Segment__2.html (search index)
 5. QCAD, RLine - http://qcad.org/api/classes/RLine/ (direct)
 6. GEOS, GEOSClipByRect (C API header page) - https://libgeos.org/doxygen/geos__c_8h.html (direct)
 7. GEOS, geos::algorithm::Orientation - https://libgeos.org/doxygen/classgeos_1_1algorithm_1_1Orientation.html (direct)
 8. GEOS, geos::algorithm::LineIntersector - https://libgeos.org/doxygen/classgeos_1_1algorithm_1_1LineIntersector.html (direct)
 9. GEOS, geos::operation::buffer::BufferParameters - https://libgeos.org/doxygen/classgeos_1_1operation_1_1buffer_1_1BufferParameters.html (direct)
10. GEOS, geos::operation::buffer::BufferBuilder - https://libgeos.org/doxygen/classgeos_1_1operation_1_1buffer_1_1BufferBuilder.html (direct)
11. Clipper2, clipper.core.h (Area, IsPositive) - https://github.com/AngusJohnson/Clipper2/blob/main/CPP/Clipper2Lib/include/clipper2/clipper.core.h (direct, source, BSL-1.0)
12. Clipper2, clipper.offset.h (JoinType, EndType, DeltaCallback64) - https://github.com/AngusJohnson/Clipper2/blob/main/CPP/Clipper2Lib/include/clipper2/clipper.offset.h (direct, source, BSL-1.0)
13. Clipper2, clipper.offset.cpp (variable delta, miter limit, arc tolerance) - https://github.com/AngusJohnson/Clipper2/blob/main/CPP/Clipper2Lib/src/clipper.offset.cpp (direct, source, BSL-1.0)
14. Clipper2, clipper.rectclip.h (RectClip64, RectClipLines64) - https://github.com/AngusJohnson/Clipper2/blob/main/CPP/Clipper2Lib/include/clipper2/clipper.rectclip.h (direct, source, BSL-1.0)
15. Clipper2, clipper.h (RectClip, RectClipLines) - https://github.com/AngusJohnson/Clipper2/blob/main/CPP/Clipper2Lib/include/clipper2/clipper.h (direct, source, BSL-1.0)
16. Boost.Geometry, area - https://www.boost.org/doc/libs/master/libs/geometry/doc/html/geometry/reference/algorithms/area/area_1.html (direct); source https://github.com/boostorg/geometry/blob/master/include/boost/geometry/algorithms/area.hpp (direct, source, BSL-1.0)
17. Boost.Geometry, azimuth - https://www.boost.org/doc/libs/master/libs/geometry/doc/html/geometry/reference/algorithms/azimuth/azimuth_2.html (direct)
18. Boost.Geometry, buffer - https://www.boost.org/doc/libs/master/libs/geometry/doc/html/geometry/reference/algorithms/buffer/buffer_4.html (direct)
19. Boost.Geometry, intersection - https://www.boost.org/doc/libs/master/libs/geometry/doc/html/geometry/reference/algorithms/intersection/intersection_3.html (direct)
20. Rust crate geo, Area trait - https://docs.rs/geo/0.34.0/geo/algorithm/area/trait.Area.html (direct); source https://docs.rs/geo/0.34.0/src/geo/algorithm/area.rs.html (direct, source, MIT/Apache-2.0)
21. Shapely, clip_by_rect - https://shapely.readthedocs.io/en/stable/reference/shapely.clip_by_rect.html (direct)
22. PostGIS, ST_Azimuth - https://postgis.net/docs/ST_Azimuth.html (direct)
23. PostGIS, ST_Area - https://postgis.net/docs/ST_Area.html (direct)
24. PostGIS, ST_LineExtend - https://postgis.net/docs/ST_LineExtend.html (direct)
25. GRASS GIS, v.buffer - https://grass.osgeo.org/grass-stable/manuals/v.buffer.html (search index)
26. R package polyclip manual - https://cloud.r-project.org/web/packages/polyclip/polyclip.pdf (search index)
27. Open CASCADE, gp_Dir - https://occt3d.com/dev/doc/refman/html/classgp___dir.html (direct; reference-manual mirror of dev.opencascade.org)
28. OpenCV, shape analysis module (contourArea) - https://docs.opencv.org/5.x/main_modules/geometry_shape.html (search index; direct request returned HTTP 403)

General-purpose language reference (no 2D CAD or geometric kernel precedent was found for the documented special values)
29. C++ std::atan2 - https://en.cppreference.com/w/cpp/numeric/math/atan2 (direct)
