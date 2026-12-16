# 2D Geometric Kernel Precedents for Analytic Geometry Functions

Unit: geometry-analytic
Scope: 2D point-segment distance, closest point on segment, line-line intersection, segment-segment intersection, collinear segment overlap, signed polygon area, atan2-style angle, angle normalization to [0,2pi), Cohen-Sutherland line clipping to an axis-aligned box, segment extension, variable polygon offset, bulge (arc from chord), bulge arc geometry, bulge tessellation, arc angle membership, line-circle intersection, circle-circle intersection, line-arc intersection, polyline tessellation.
Research type: blind external research. No file of the audited project was read.
Access date for every URL in this report: 2026-12-15.

## How to read this report

Every item below states only what a named external system documents or does. Each entry gives the system, the documented API or behaviour, a verbatim quote taken from the cited page, the URL, and the access date.

Quotes are rendered as plain text. Markdown link syntax that the documentation generator inserted around identifiers was removed; the wording, punctuation and capitalisation of the quoted text are unchanged.

Systems consulted, and the licence basis of each source:

- CGAL 2D and Circular Kernel (reference manual at doc.cgal.org). Documentation only, per the copyleft rule (CGAL is GPL/LGPL).
- Boost.Geometry (reference manual at boost.org). BSL-1.0; documentation and public headers.
- Clipper2 and ClipperLib (project wiki at github.com/PolyClipping/Clipper2, official Delphi/C++/C# documentation at angusj.com). BSL-1.0; documentation and public headers.
- clipper2-rs, a pure Rust port of Clipper2 (crates.io). BSL-1.0.
- ezdxf (project documentation at readthedocs.io, and the upstream source file src/ezdxf/path/path.py). MIT.
- geo, Rust (docs.rs). MIT OR Apache-2.0.
- planar_geo, Rust (docs.rs). MIT OR Apache-2.0.
- JTS (reference manual at locationtech.github.io). Documentation only.
- QCAD (official manual at qcad.org). Documentation only, per the copyleft rule (QCAD is GPL).
- LibreCAD (official manual at docs.librecad.org). Documentation only, per the copyleft rule (LibreCAD is GPL).
- AutoCAD (official command documentation at help.autodesk.com).
- mapbox/lineclip (source at raw.githubusercontent.com). ISC.
- svgpathtools (project page at pypi.org). MIT.
- Wikipedia articles "Cohen-Sutherland algorithm" and "Liang-Barsky", and the ACM paper by Sutherland, Sproull and Schumacker (Computing Surveys, Vol. 6, No 1, March 1974). These are general-purpose graphics references, not 2D CAD or geometric-kernel precedents; they are marked as such at each use.
- A QWT technical report on polygon clipping. General-purpose research report, not a 2D CAD or kernel precedent; marked as such at each use.

---

## 1. 2D point-segment distance

### JTS (org.locationtech.jts.geom.LineSegment)

- 'distance(Coordinate p)': "Computes the distance between this line segment and a given point."
- 'distancePerpendicular(Coordinate p)': "Computes the perpendicular distance between the (infinite) line defined by this line segment and a point."
- 'distance(LineSegment ls)': "Computes the distance between this line segment and another segment."

URL: https://locationtech.github.io/jts/javadoc/org/locationtech/jts/geom/LineSegment.html
Access date: 2026-12-15

### Boost.Geometry (boost::geometry::distance)

- "The free function distance calculates the distance between two geometries. It uses the default strategy, based on the coordinate system of the geometry."
- Signature: "template<typename Geometry1, typename Geometry2> auto distance(Geometry1 const & geometry1, Geometry2 const & geometry2)"

URL: https://www.boost.org/latest/libs/geometry/doc/html/geometry/reference/algorithms/distance/distance_2.html
Access date: 2026-12-15

### geo, Rust (algorithm::closest_point source)

The implementation of the closest-point routine on a line segment contains the degenerate-length branch:

- "let line_length = Euclidean.length(self); if line_length == F::zero() { // if we've got a zero length line, technically the entire line"

URL: https://docs.rs/geo/0.30.0/src/geo/algorithm/closest_point.rs.html
Access date: 2026-12-15

### ezdxf (ezdxf.math.closest_point)

- "Returns the closest point to a give base point."
- Signature: "ezdxf.math.closest_point(base: UVec, points: Iterable[TypeAliasForwardRef('UVec')])"

URL: https://ezdxf.readthedocs.io/en/stable/math/core.html
Access date: 2026-12-15

---

## 2. Closest point on segment

### JTS (org.locationtech.jts.geom.LineSegment)

- 'closestPoint(Coordinate p)': "Computes the closest point on this line segment to another point."
- Return description: "a Coordinate which is the closest point on the line segment to the point p"
- 'closestPoints(LineSegment line)': "Computes the closest points on two line segments."

URL: https://locationtech.github.io/jts/javadoc/org/locationtech/jts/geom/LineSegment.html
Access date: 2026-12-15

### Boost.Geometry (boost::geometry::closest_points)

- "Compute the closest points between two geometries."
- "The free function closest_points calculates the closest points between two geometries. It uses the default strategy, based on the coordinate system of the geometry."
- Parameter description: "Output segment containing the closest points"
- Example call: "boost::geometry::model::segment<point_type> sout1,sout2,sout3; boost::geometry::closest_points(p, poly, sout1);"

URL: https://www.boost.org/latest/libs/geometry/doc/html/geometry/reference/algorithms/closest_points/closest_points_3.html
Access date: 2026-12-15

### geo, Rust

- Trait listing: "ClosestPoint: Find the point on a geometry closest to a given point"
- Result type: "Closest - The result of trying to find the closest spot on an object to a point."
- Required method: "closest_point"
- Implementation branch for a parameter outside the segment span: "check the cases where the closest point is "outside" the line" and "if t < F::zero() { return Closest::SinglePoint(self.start.into());"

URLs:
https://docs.rs/geo/latest/geo/algorithm/closest_point/trait.ClosestPoint.html
https://docs.rs/geo/latest/geo/
https://docs.rs/geo/0.30.0/src/geo/algorithm/closest_point.rs.html
Access date: 2026-12-15

### ezdxf (ezdxf.math.closest_point)

- "Returns the closest point to a give base point."

URL: https://ezdxf.readthedocs.io/en/stable/math/core.html
Access date: 2026-12-15

---

## 3. Line-line intersection

### ezdxf (ezdxf.math.intersection_line_line_2d)

- "Compute the intersection of two lines in the xy-plane."
- Signature: "ezdxf.math.intersection_line_line_2d(line1: Sequence[Vec2], line2: Sequence[Vec2], virtual=True, abs_tol=1e-10) -> Vec2 | None"
- Parameters: "line1 - start- and end point of first line to test e.g. ((x1, y1), (x2, y2))." and "line2 - start- and end point of second line to test e.g. ((x3, y3), (x4, y4))."
- "virtual - True returns any intersection point, False returns only r..." (the documentation page truncates this sentence after "returns only r")
- The polyline variant: "intersect_polylines_2d - Returns the intersection points for two polylines as list of Vec2 objects, the list is empty if no intersection points exist."

URL: https://ezdxf.readthedocs.io/en/stable/math/core.html
Access date: 2026-12-15

### JTS (org.locationtech.jts.geom.LineSegment)

- 'lineIntersection(LineSegment line)': "Computes the intersection point of the lines of infinite extent defined by two line segments (if there is one)."
- 'intersection(LineSegment line)': "Computes an intersection point between two line segments, if there is one."

URL: https://locationtech.github.io/jts/javadoc/org/locationtech/jts/geom/LineSegment.html
Access date: 2026-12-15

### geo, Rust (geo::algorithm::line_intersection)

- "Returns the intersection between two Lines."
- "Lines can intersect in a Point or, for Collinear lines, in a Line."
- "See LineIntersection for more details about the result."
- Return type: "pub fn line_intersection<F>(p: Line<F>, q: Line<F>) -> Option<LineIntersection<F>>"

URL: https://docs.rs/geo/latest/geo/algorithm/line_intersection/fn.line_intersection.html
Access date: 2026-12-15

### Boost.Geometry (boost::geometry::intersection)

- "Calculate the intersection of two geometries."
- "The free function intersection calculates the spatial set theoretic intersection of two geometries."
- Output description: "GeometryOut is a Point|Calculates intersection points of input geometries|GeometryOut is a Linestring|Calculates intersection linestrings of input (multi)linestrings|GeometryOut is a Polygon|Calculates intersection polygons of input (multi)polygons and/or boxes"

URL: https://www.boost.org/doc/libs/latest/libs/geometry/doc/html/geometry/reference/algorithms/intersection/intersection_3.html
Access date: 2026-12-15

---

## 4. Segment-segment intersection

### JTS (org.locationtech.jts.geom.LineSegment)

- 'intersection(LineSegment line)': "Computes an intersection point between two line segments, if there is one."

URL: https://locationtech.github.io/jts/javadoc/org/locationtech/jts/geom/LineSegment.html
Access date: 2026-12-15

### geo, Rust (geo::algorithm::line_intersection)

- Enum definition: "pub enum LineIntersection<F: GeoFloat> { SinglePoint { intersection: Coord<F>, is_proper: bool, }, Collinear { intersection: Line<F>, } }"
- Variant documentation: "SinglePoint" with fields "intersection: Coord<F>" and "is_proper: bool".
- Crate-level description: "line_intersection: Calculates the intersection, if any, between two lines"

URLs:
https://docs.rs/geo/latest/geo/algorithm/line_intersection/enum.LineIntersection.html
https://docs.rs/geo/latest/geo/
Access date: 2026-12-15

### CGAL (2D Circular Kernel, CGAL::intersection)

- Accepted object types: "Line_2<CircularKernel> or Line_arc_2<CircularKernel> or Circle_2<CircularKernel> or Circular_arc_2<CircularKernel>"
- Result element types: "std::pair<Circular_arc_point_2<CircularKernel>, unsigned>, where the unsigned integer is the multiplicity of the corresponding intersection point between obj1 and obj2"
- "Line_arc_2<CircularKernel> in case of an overlap of two line segments"

URL: https://doc.cgal.org/latest/Kernel_23/group__intersection__circular__grp.html
Access date: 2026-12-15

### ezdxf

- "intersect_polylines_2d - Returns the intersection points for two polylines as list of Vec2 objects, the list is empty if no intersection points exist."

URL: https://ezdxf.readthedocs.io/en/stable/math/core.html
Access date: 2026-12-15

---

## 5. Collinear segment overlap

### geo, Rust (geo::algorithm::line_intersection::LineIntersection)

- Variant documentation: "Collinear" - "Overlapping Lines intersect in a line segment"
- Field: "intersection: Line<F>"

URL: https://docs.rs/geo/latest/geo/algorithm/line_intersection/enum.LineIntersection.html
Access date: 2026-12-15

### CGAL (2D Circular Kernel, CGAL::intersection)

- "Line_arc_2<CircularKernel> in case of an overlap of two line segments"
- "Line_2<CircularKernel> or Circle_2<CircularKernel> in case of two equal input lines or circles."

URL: https://doc.cgal.org/latest/Kernel_23/group__intersection__circular__grp.html
Access date: 2026-12-15

### Clipper2 (clipper.offset.h)

- The offset object carries an explicit collinear-preservation switch: "double miter_limit_ = 0.0; double arc_tolerance_ = 0.0; bool preserve_collinear_ = false;"
- Constructor parameter: "explicit ClipperOffset(double miter_limit = 2.0, double arc_tolerance = 0.0, bool preserve_collinear = false, bool reverse_solution = false)"

URL: https://raw.githubusercontent.com/AngusJohnson/Clipper2/master/CPP/Clipper2Lib/include/clipper2/clipper.offset.h
Access date: 2026-12-15

### CGAL (CGAL::Segment_2)

- "checks if point p is on segment s." for collinear_has_on, with the stated precondition on the same page: "checks if point p is on segment s. This function is faster than function has_on(). Precondition: p is on the supporting line of s."

URL: https://doc.cgal.org/latest/Kernel_23/classCGAL_1_1Segment__2.html
Access date: 2026-12-15

---

## 6. Signed polygon area

### Clipper2 / ClipperLib (Area)

- "This function returns the area of the supplied polygon."
- "It's assumed that the path is closed and does not self-intersect."
- "Depending on the path's winding orientation, this value may be positive or negative."
- "Assuming paths are displayed in a Cartesian plane (with X values increasing heading right and Y values increasing heading up) then clockwise winding will have negative areas and counter-clockwise winding have positive areas. Conversely, when paths are displayed where Y values increase heading down, then clockwise paths will have positive areas and counter-clockwise paths negative areas."
- Signature: "double Area(const Path64 &poly);"

URLs:
https://github.com/PolyClipping/Clipper2/wiki/Area
https://www.angusj.com/clipper2/Docs/Units/Clipper/Functions/Area.htm
Access date: 2026-12-15

### Boost.Geometry (boost::geometry::area)

- "Signed area of a Polygon: exterior-ring area plus the sum of interior-ring areas (interior rings are conventionally wound opposite the exterior, so their signed area already cancels)."
- "Signed area of a Ring via the Cartesian shoelace formula."
- "polygon_area - Signed area of a MultiPolygon: sum of the signed areas of its member polygons."
- "area_dyn - Runtime-dispatched signed area."

URL: https://docs.rs/boost_geometry/latest/boost_geometry/algorithm/index.html
Access date: 2026-12-15

### ezdxf (ezdxf.math.area)

- "Returns the area of a polygon. Returns the projected area in the xy-plane for any vertices (z-axis will be ignored)."
- The page states no sign convention for this function.

URL: https://ezdxf.readthedocs.io/en/stable/math/core.html
Access date: 2026-12-15

### planar_geo, Rust

- "Usually, algorithms which only need to deal with straight line segments tend to be faster as those which need to account for both straight and arc line segments (e.g. when calculating the area of a contour, albeit the one with "true" arc segments will probably be more precise)."

URL: https://docs.rs/planar_geo/latest/planar_geo/
Access date: 2026-12-15

---

## 7. atan2-style angle

### Boost.Geometry (boost::geometry::azimuth)

- "Calculate azimuth of a segment defined by a pair of points."
- "Azimuth in radians."
- Signature: "template<typename Point1, typename Point2> auto azimuth(Point1 const & point1, Point2 const & point2)"
- Conformance note: "PostGIS contains an algorithm ST_Azimuth with the same functionality but could return different results e.g. result normalized to range 0 to pi instead of range -pi to pi. See the PostGIS documentation."
- In the implementation header: "NOTE: azimuth 0 is at Y axis, increasing right as in spherical/geographic where 0 is at North axis" and "For consistency in 2d cartesian CS the reference vector is Y axis, angle is measured clockwise."

URLs:
https://www.boost.org/doc/libs/latest/libs/geometry/doc/html/geometry/reference/algorithms/azimuth/azimuth_2.html
https://www.boost.org/doc/libs/1_58_0/boost/geometry/algorithms/detail/azimuth.hpp
Access date: 2026-12-15

### JTS (org.locationtech.jts.geom.LineSegment)

- 'angle()': "Computes the angle that the vector defined by this segment makes with the X-axis."

URL: https://locationtech.github.io/jts/javadoc/org/locationtech/jts/geom/LineSegment.html
Access date: 2026-12-15

### CGAL (CGAL::Direction_2)

- "We compare the angles between the positive x-axis and the directions in counterclockwise order."
- "They can be viewed as unit vectors, although there is no normalization internally, since this is error prone. Directions are used whenever the length of a vector does not matter."

URL: https://doc.cgal.org/latest/Kernel_23/classCGAL_1_1Direction__2.html
Access date: 2026-12-15

### ezdxf (ezdxf.math.ConstructionArc)

- "class ezdxf.math.ConstructionArc(center: UVec = (0, 0), radius: float = 1.0, start_angle: float = 0.0, end_angle: float = 360.0, is_counter_clockwise: bool | None = True)"
- "start_angle - start angle in degrees" and "end_angle - end angle in degrees"

URL: https://ezdxf.readthedocs.io/en/stable/math/core.html
Access date: 2026-12-15

---

## 8. Angle normalization to [0,2pi)

### ezdxf (ezdxf.math.arc_angle_span_deg / arc_angle_span_rad)

- "Returns the counter-clockwise angle span from start to end in degrees. Returns the angle span in the range of [0, 360], 360 is a full circle. Full circle handling is a special case, because normalization of angles which describe a full circle would return 0 if treated as regular angles. e.g. (0, 360) -> 360, (0, -360) -> 360, (180, -180) -> 360. Input angles with the same value always return 0 by definition: (0, 0) -> 0, (-180, -180) -> 0, (360, 360) -> 0."
- "ezdxf.math.arc_angle_span_deg(start: float, end: float) float"

URL: https://ezdxf.mozman.at/docs/math/core.html
Access date: 2026-12-15

### Boost.Geometry (boost::geometry::azimuth)

- "Azimuth in radians."
- "PostGIS contains an algorithm ST_Azimuth with the same functionality but could return different results e.g. result normalized to range 0 to pi instead of range -pi to pi."

URL: https://www.boost.org/doc/libs/latest/libs/geometry/doc/html/geometry/reference/algorithms/azimuth/azimuth_2.html
Access date: 2026-12-15

### Rust 'angular' crate (general-purpose angle library, not a 2D CAD or kernel)

- "Create a new angle by normalizing the value into the range of [0, 2pi) rad."

URL: https://docs.rs/angular/latest/angular/enum.Angle.html
Access date: 2026-12-15

### Rust 'angular-units' crate (general-purpose angle library, not a 2D CAD or kernel)

- "Normalize the angle, wrapping it back into the standard domain. After normalization, an angle will be in the range [0, self.period())."

URL: https://docs.rs/angular-units/latest/angular_units/trait.Angle.html
Access date: 2026-12-15

---

## 9. Cohen-Sutherland line clipping to an axis-aligned box

General-purpose graphics references (not 2D CAD or geometric-kernel precedents) and one permissive implementation.

### Wikipedia, "Cohen-Sutherland algorithm" (general-purpose reference)

- "In computer graphics, the Cohen-Sutherland algorithm is an algorithm used for line clipping. The algorithm divides a two-dimensional space into 9 ..."
- "The numbers in the figure below are called outcodes. An outcode is computed for each of the two points in the line. The outcode will have 4 bits for two-dimensional clipping, or 6 bits in the three-dimensional case."
- "Note that the outcodes for endpoints must be recalculated on each iteration after the clipping occurs."
- Source comment in the published code: "Cohen-Sutherland clipping algorithm clips a line from // P0 = (x0, y0) to P1 = (x1, y1) against a rectangle with"
- "typedef int OutCode;" and "OutCode code = INSIDE; // initialised as being inside of clip window"

URL: https://en.wikipedia.org/wiki/Cohen%E2%80%93Sutherland_algorithm
Access date: 2026-12-15

### mapbox/lineclip (ISC licensed implementation)

- "Cohen-Sutherland line clippign algorithm, adapted to efficiently handle polylines rather than just segments"
- "if segment goes through the clip window, add an intersection if (inside !== prevInside) result.push(intersect(prev, p, edge, bbox));"
- "if (inside) result.push(p); // add a point if it's inside"
- "prev = points[points.length - 1]; prevInside = !(bitCode(prev, bbox) & edge);"

URL: https://raw.githubusercontent.com/mapbox/lineclip/master/index.js
Access date: 2026-12-15

### Sutherland, Sproull and Schumacker, "A Characterization of Ten Hidden-Surface Algorithms", Computing Surveys, Vol. 6, No 1, March 1974 (general-purpose reference)

- "It is essential that objects be "chipped" so those that lie off the screen or behind the observer are eliminated from further consideration. This clipping process may be performed after ..."
- "A rather simple, formulation of the clipping process for planar and nonplanar faces may be found in [20]."

URL: https://www.cs.unc.edu/~dm/UNC/COMP236/papers/Sutherland-Hidden-Surface.pdf
Access date: 2026-12-15

### Wikipedia, "Liang-Barsky" (general-purpose reference, alternative algorithm)

- "To compute the final line segment: 1. A line parallel to a clipping window edge has p_i = 0 for that boundary. 2. If for that i, q_i < 0, then the line is completely outside and can be eliminated. 3. When p_i < 0, the line proceeds outside to inside the clipping window ..."
- "If u_1 > u_2, the line is entirely outside the clip window. If u_1 < 0 < 1 < u_2 it is entirely inside it."
- Reference listed: "Liang, Y. D., and Barsky, B., "A New Concept and Method for Line Clipping", ACM Transactions on Graphics, 3(1):1-22, January 1984."

URL: https://en.wikipedia.org/wiki/Liang%E2%80%93Barsky
Access date: 2026-12-15

---

## 10. Segment extension

### AutoCAD (EXTEND command)

- "Extends objects to meet the edges of other objects."
- "Standard Mode. To extend objects, first select the boundaries and press Enter. Then select the objects to be extended."
- "Quick Mode. To extend objects, select the objects to be extended individually, press and drag to start a freehand selection path, or pick two empty locations to specify a crossing Fence. All objects automatically act as boundary edges."
- "Shift-select to trim - Trims the selected objects to the nearest boundary rather than extending them. This is an easy method to switch between trimming and extending."
- "Cutting edges - Uses the additional selected objects to define the boundary edges to which you want to extend an object."

URL: https://help.autodesk.com/view/ACD/2026/ENU/?guid=GUID-89DD7B0F-F4F1-410D-9A3A-5847CA5F8744
Access date: 2026-12-15

### QCAD (Trim and Extend commands)

- "Trims or extends a line, arc or ellipse to another entity."
- "Commands: trim | extend | rm | xt"
- "1. Choose the limiting entity to which you want to trim or extend one or more other entities. 2. Choose the entities that you want to trim to the limiting entity."

URL: https://www.qcad.org/en/manual/scripts/pro/modify/trimpro/doc/trimpro/
Access date: 2026-12-15

### QCAD (Trim Segments)

- "Use this function to trim two polyline segments. This means to extend or shorten the two segments, in a way that they meet at one common point."
- "1. Specify the first polyline segment to trim by clicking it wit h the mouse." and "2. Specify the second segment to be trimmed from the same polyline. All segments that are between the first segment and the second segment are removed to keep the polyline a continuous line string."

URL: https://www.qcad.org/user_manual_pdf/qcad_reference_manual_en.pdf
Access date: 2026-12-15

### LibreCAD (Trim segments and Lengthen)

- "Trim segments | pt, plinetrm | Extend two separate non-parallel segments of an existing polyline to intersect at a new node."
- "Lengthen | le, modlengthen | Extend the length of a line entity to an intersecting line entity."
- "Trim | tm, modtrim | Cut the length of a line entity to an intersecting line entity."
- "Trim Two | t2, tm2, modtrim2 | Cut the lengths of two intersecting lines to the point of intersection."

URL: https://docs.librecad.org/en/latest/ref/tools.html
Access date: 2026-12-15

---

## 11. Variable polygon offset

### Clipper2 (ClipperOffset, delta callback)

- Overload set: "void Execute(double delta, Paths64& paths); void Execute(double delta, PolyTree64& polytree); void Execute(DeltaCallback64 delta_cb, Paths64& paths);"
- "With closed paths (polygons), a positive delta specifies how much outer polygon contours will expand and how much inner "hole" contours will contract (and the converse with negative deltas). With open paths (polylines) including EndType::Joined, each side is offset by the magnitude of delta, so the inflated line is twice as wide as that."
- "Execute can also be called multiple times (using different deltas). The third overload sets a delta callback that gives each vertex its own delta, then offsets as Execute(1.0, paths) would. The callback stays set for later calls, including those given a constant delta, until SetDeltaCallback(nullptr) clears it."
- "A call whose delta has a magnitude under 0.5 doesn't offset (see ClipperOffset ...)"

URL: https://github.com/PolyClipping/Clipper2/wiki/ClipperOffset-Execute
Access date: 2026-12-15

### Clipper2 (clipper.offset.h, callback type)

- "typedef std::function<double(const Path64& path, const PathD& path_normals, size_t curr_idx, size_t prev_idx)> DeltaCallback64;"
- "void SetDeltaCallback(DeltaCallback64 cb) { deltaCallback64_ = cb; }"
- "double delta_ = 0.0; double group_delta_ = 0.0;"

URL: https://raw.githubusercontent.com/AngusJohnson/Clipper2/master/CPP/Clipper2Lib/include/clipper2/clipper.offset.h
Access date: 2026-12-15

### Clipper2 (project wiki, offsetting rules and limits)

- "You cannot shrink open paths (polylines). The magnitude of delta sets how far they're offset on each side."
- "When the absolute value of delta is less than 0.5 (in integer units, so after scaling for InflatePaths with PathsD), open paths return nothing. Closed paths aren't offset, but they still go through the orientation rule of note 6 and the final union, so over..."
- "When closed paths shrink (-2 44< delta <= -0.5), some corners are emitted as the single point where their two offset edges cross. A corner qualifies when the path turns there toward the side to which its edges are offset, by an angle theta of at most 90 degrees with |delta| x (1 - cos theta) < 2, so that each offset edge ends less than two..."

URL: https://github.com/PolyClipping/Clipper2/wiki/ClipperOffset
Access date: 2026-12-15

### ClipperLib 6.4 (ClipperOffset.AddPath)

- "Adds a Path to a ClipperOffset object in preparation for offsetting. Any number of paths can be added, and each has its own JoinType and EndType."
- "*Open* paths may have as few as one vertex. Open paths can only be offset with positive deltas."
- Signature: "void AddPath(const Path& path, JoinType jointype, EndType endtype);" - the offset amount is not a parameter of this method in ClipperLib 6.4; it is given to Execute.

URL: http://www.angusj.com/delphi/clipper/documentation/Docs/Units/ClipperLib/Classes/ClipperOffset/Methods/AddPath.htm
Access date: 2026-12-15

### AutoCAD (OFFSET command)

- "Creates concentric circles, parallel lines, and parallel curves."
- "You can offset an object at a specified distance or through a point."
- "The OFFSET command repeats for convenience."
- "If you offset a polyline, the result is a polyline that is parallel to the original."
- "3. Point the cursor in the direction you want to offset the object and specify the offset distance. Either enter a value using dynamic input, or click to specify the new location."

URL: https://help.autodesk.com/view/ACD/2026/ENU/?guid=GUID-C0E4246D-C420-42BD-A6FC-8B1852EFD005
Access date: 2026-12-15

### svgpathtools (MIT), piecewise-linear offset curve

- "def offset_curve(path, offset_distance, steps=1000): "Takes in a Path object, path, and a distance, offset_distance, and outputs an piecewise-linear approximation"
- The library lists its segment classes as: "Line, QuadraticBezier, CubicBezier, and Arc. There is also a fifth class, Path, whose objects are sequences of (connected or disconnected) path segment objects."

URL: https://pypi.org/project/svgpathtools/
Access date: 2026-12-15

---

## 12. Bulge (arc from chord)

### ezdxf (LWPolyline tutorial)

- "The curved segment is drawn from the point which defines the bulge value to the following point, the curved segment is always an arc."
- "The bulge value defines the ratio of the arc sagitta (segment height h) to half line segment length (point distance), a bulge value of 1 defines a semicircle."
- "The curve is on the right side of the line for a bulge value > 0, and on the left side of the line for a bulge value < 0."

URL: https://ezdxf.readthedocs.io/en/stable/tutorials/lwpolyline.html
Access date: 2026-12-15

### ezdxf (ezdxf.math bulge functions)

- "bulge_to_arc - Returns arc parameters from bulge parameters."
- "bulge_center - Returns center of arc described by the given bulge parameters."
- "bulge_radius - Returns radius of arc defined by the given bulge parameters."
- "bulge_3_points - Returns bulge value defined by three points."
- "bulge_from_radius_and_chord - Returns the bulge value for the given arc radius and chord length. Returns 0 if the radius is zero or the radius is too small for the given chord length to create an arc."
- "bulge_from_arc_angle - Returns the bulge value for the given arc angle." with parameter "angle - arc angle in radians"

URL: https://ezdxf.readthedocs.io/en/stable/math/core.html
Access date: 2026-12-15

### Autodesk DXF (LWPOLYLINE entity, group code 42)

- "|42|Bulge (multiple entries; one entry for each vertex) (optional; default = 0)"

URL: https://help.autodesk.com/cloudhelp/2023/ENU/AutoCAD-DXF/files/GUID-748FC305-F3F2-4F74-825A-61F04D757A50.htm
Access date: 2026-12-15

---

## 13. Bulge arc geometry

### ezdxf (ezdxf.math.bulge_to_arc)

- "Returns arc parameters from bulge parameters."
- "The arcs defined by bulge values of LWPolyline and 2D Polyline entities start at the vertex which includes the bulge value and ends at the following vertex."
- "Important The return values always describe a counter-clockwise oriented arc, so for clockwise arcs (negative bulge values) the start and end angles are swapped and the arc starts at the end_point and ends at the start_point."
- "Returns: (center, start_angle, end_angle, radius)"
- "Based on Bulge to Arc by Lee Mac."

URL: https://ezdxf.readthedocs.io/en/stable/math/core.html
Access date: 2026-12-15

### ezdxf (ezdxf.math.arc_to_bulge, inverse direction)

- "Returns bulge parameters from arc parameters."
- Parameters: "center - circle center point as Vec2 compatible object", "start_angle - start angle in radians", "end_angle - end angle in radians", "radius - circle radius"
- "Returns: (start_point, end_point, bulge)"

URL: https://ezdxf.readthedocs.io/en/stable/math/core.html
Access date: 2026-12-15

### ezdxf (ezdxf.math.ConstructionArc)

- "Construction tool for 2D arcs."
- "ConstructionArc represents a 2D arc in the xy-plane, use an UCS to place a DXF Arc entity in 3D space, see method add_to_layout()."
- Parameters: "center - center point as Vec2 compatible object", "radius - radius", "start_angle - start angle in degrees", "end_angle - end angle in degrees", "is_counter_clockwise - swaps start- and end angle if False"

URL: https://ezdxf.readthedocs.io/en/stable/math/core.html
Access date: 2026-12-15

### planar_geo, Rust (ArcSegment constructors)

- "let first_arc = ArcSegment::from_center_radius_start_sweep_angle([1.5, 0.0], 1.5, PI, -FRAC_PI_2).expect("radius is positive and sweep angle is not zero");"
- "let second_arc = ArcSegment::from_start_center_angle([3.5, 1.5], [3.5, 0.0], -FRAC_PI_2).expect("start and stop are not identical");"
- "These constructors can fail for invalid input data, see the expect() strings."

URL: https://docs.rs/planar_geo/latest/planar_geo/
Access date: 2026-12-15

### CGAL (CGAL::Circular_arc_2)

- "Circular_arc_2 (const Circle_2& c) Constructs an arc from a full circle."
- "Still, its source and target endpoints can be defined, supposing that its supporting circle in traversed the counterclockwise direction from source to target."
- "When the methods source and target return the same point, then the arc is in fact a full circle."
- Access functions: "supporting_circle", "center - returns the center of the supporting circle.", "squared_radius - returns the squared radius of the supporting circle."

URL: https://doc.cgal.org/latest/Circular_kernel_2/classCGAL_1_1Circular__arc__2.html
Access date: 2026-12-15

---

## 14. Bulge tessellation

### ezdxf (ezdxf.math.arc_segment_count)

- "Returns the count of required segments for the approximation of an arc for a given maximum sagitta."
- Signature: "ezdxf.math.arc_segment_count(radius: float, angle: float, sagitta: float) -> int"

URL: https://ezdxf.readthedocs.io/en/stable/math/core.html
Access date: 2026-12-15

### ezdxf (ezdxf.math.cubic_bezier_from_arc)

- "ezdxf.math.cubic_bezier_from_arc(center=(0, 0), radius=1.0, start_angle=0.0, end_angle=360.0, segments=1) -> Iterable[Bezier4P]"

URL: https://ezdxf.readthedocs.io/en/stable/math/core.html
Access date: 2026-12-15

### ezdxf (ezdxf.path.Path.flattening, upstream source)

- "Approximate path by vertices and use adaptive recursive flattening to approximate Bezier curves. The argument segments is the minimum count of approximation segments for each curve, if the distance from the center of ..."
- "distance: maximum distance from the center of the curve to the center of the line segment between two approximation points to determine if a segment should be subdivided. segments: minimum segment count per Bezier curve"
- "if distance == 0.0: raise ValueError(f"invalid max distance: 0.0")"

URL: https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/path/path.py
Access date: 2026-12-15

### Clipper2 (ArcTolerance)

- "Arc tolerance is user defined since there isn't an optimal number of line segments for any given arc radius (ie that perfectly balances curve approximation with performance)."
- "The Clipper2 library approximates arcs by using series of relatively short straight line segments (see Trigonometry)."
- "ArcTolerance is only relevant when offsetting with JoinType.Round and / or EndType.Round (see ClipperOffset.AddPath and ClipperOffset.AddPaths)."

URL: https://github.com/PolyClipping/Clipper2/wiki/ClipperOffset-ArcTolerance
Access date: 2026-12-15

### Clipper2 (clipper.offset.h)

- "//ArcTolerance: needed for rounded offsets (See offset_triginometry2.svg) double ArcTolerance() const { return arc_tolerance_; } void ArcTolerance(double arc_tolerance) { arc_tolerance_ = arc_tolerance; }"

URL: https://raw.githubusercontent.com/AngusJohnson/Clipper2/master/CPP/Clipper2Lib/include/clipper2/clipper.offset.h
Access date: 2026-12-15

---

## 15. Arc angle membership

### CGAL (CGAL::Direction_2::counterclockwise_in_between)

- "returns true, iff d is not equal to d1, and while rotating counterclockwise starting at d1, d is reached strictly before d2 is reached."
- The class documents the angular ordering it uses: "We compare the angles between the positive x-axis and the directions in counterclockwise order."

URL: https://doc.cgal.org/latest/Kernel_23/classCGAL_1_1Direction__2.html
Access date: 2026-12-15

### ezdxf (ezdxf.math.arc_angle_span_deg / arc_angle_span_rad)

- "Returns the counter-clockwise angle span from start to end in degrees. Returns the angle span in the range of [0, 360], 360 is a full circle."
- "Full circle handling is a special case, because normalization of angles which describe a full circle would return 0 if treated as regular angles. e.g. (0, 360) -> 360, (0, -360) -> 360, (180, -180) -> 360. Input angles with the same value always return 0 by definition: (0, 0) -> 0, (-180, -180) -> 0, (360, 360) -> 0."

URL: https://ezdxf.mozman.at/docs/math/core.html
Access date: 2026-12-15

### ezdxf (ezdxf.math.ConstructionArc)

- "angle_span - Returns angle span of arc from start- to end param."
- "start_angle_rad - Returns the start angle in radians."
- "end_angle_rad - Returns the end angle in radians."

URL: https://ezdxf.readthedocs.io/en/stable/math/core.html
Access date: 2026-12-15

### CGAL (CGAL::Circular_arc_2)

- "Still, its source and target endpoints can be defined, supposing that its supporting circle in traversed the counterclockwise direction from source to target."
- "When the methods source and target return the same point, then the arc is in fact a full circle."

URL: https://doc.cgal.org/latest/Circular_kernel_2/classCGAL_1_1Circular__arc__2.html
Access date: 2026-12-15

### planar_geo, Rust

- Arc construction takes an explicit sweep: "ArcSegment::from_center_radius_start_sweep_angle([1.5, 0.0], 1.5, PI, -FRAC_PI_2).expect("radius is positive and sweep angle is not zero");"

URL: https://docs.rs/planar_geo/latest/planar_geo/
Access date: 2026-12-15

---

## 16. Line-circle intersection

### ezdxf (ConstructionCircle.intersect_line / intersect_ray)

- "Returns intersection points of arc and line as sequence of objects."
- Parameter: "abs_tol - absolute tolerance for tests (e.g. test for tangents)"
- Return table for a line: "|0|no intersection| |1|line intersects or touches the circle at one point| |2|line intersects the circle at two points|"
- Return table for a ray: "|0|no intersection| |1|ray is a tangent to circle| |2|ray intersects with the circle|"

URL: https://ezdxf.readthedocs.io/en/stable/math/core.html
Access date: 2026-12-15

### CGAL (2D Circular Kernel, CGAL::intersection)

- Object types: "Line_2<CircularKernel> or Line_arc_2<CircularKernel> or Circle_2<CircularKernel> or Circular_arc_2<CircularKernel>"
- Result element: "std::pair<Circular_arc_point_2<CircularKernel>, unsigned>, where the unsigned integer is the multiplicity of the corresponding intersection point between obj1 and obj2"
- "Constructs the intersection elements between the two input objects and stores them in the OutputIterator in lexicographic order, where both, Type1 and Type2, can be either."

URL: https://doc.cgal.org/latest/Kernel_23/group__intersection__circular__grp.html
Access date: 2026-12-15

### CGAL (CGAL::do_intersect, 2D Circular Kernel)

- "Two objects obj1 and obj2 intersect if there is a point p that is part of both obj1 and obj2."
- "Note that while for a polygon we consider the enclosed domain, for an object of type Circle_2 only the curve is considered."

URL: https://doc.cgal.org/latest/Kernel_23/group__do__intersect__circular__grp.html
Access date: 2026-12-15

### planar_geo, Rust

- "planar_geo takes a different approach: circular arcs are treated as first-class geometric primitives rather than discretized approximations. Computations involving arc segments (e.g. finding the intersections between two arc segments or a circle and a line) are therefore as exact as possible within the limits of float precision."

URL: https://docs.rs/planar_geo/latest/planar_geo/
Access date: 2026-12-15

---

## 17. Circle-circle intersection

### CGAL (2D Circular Kernel, CGAL::intersection)

- "Line_2<CircularKernel> or Line_arc_2<CircularKernel> or Circle_2<CircularKernel> or Circular_arc_2<CircularKernel>" are the accepted input types, so Circle_2 against Circle_2 is covered by the same overload.
- Result element: "std::pair<Circular_arc_point_2<CircularKernel>, unsigned>, where the unsigned integer is the multiplicity of the corresponding intersection point between obj1 and obj2"
- Special result: "Circle_2<CircularKernel> in case of two equal input lines or circles."

URL: https://doc.cgal.org/latest/Kernel_23/group__intersection__circular__grp.html
Access date: 2026-12-15

### planar_geo, Rust

- "Computations involving arc segments (e.g. finding the intersections between two arc segments or a circle and a line) are therefore as exact as possible within the limits of float precision."

URL: https://docs.rs/planar_geo/latest/planar_geo/
Access date: 2026-12-15

### CGAL (CGAL::Circle_2)

- "An object c of type Circle_2 is a circle in the two-dimensional Euclidean plane E 2."
- "The circle is oriented, i.e. its boundary has clockwise or counterclockwise orientation. The boundary splits E 2 into a positive and a negative side, where the positive side is to the left of the boundary. The boundary also splits E 2 into a bounded and an unbounded side. Note that the circle can be degenerated, i.e. ..."

URL: https://doc.cgal.org/latest/Kernel_23/classCGAL_1_1Circle__2.html
Access date: 2026-12-15

---

## 18. Line-arc intersection

### ezdxf (ConstructionArc.intersect_line)

- "Returns intersection points of arc and line as sequence of objects."
- Return table: "|0|no intersection| |1|line intersects or touches the arc at one point| |2|line intersects the arc at two points|"
- Parameter: "abs_tol - absolute tolerance for tests (e.g. test for tangents)"

URL: https://ezdxf.readthedocs.io/en/stable/math/core.html
Access date: 2026-12-15

### CGAL (2D Circular Kernel, CGAL::intersection)

- "Line_2<CircularKernel>" and "Circular_arc_2<CircularKernel>" are both accepted input types of the same overload.
- Result element: "std::pair<Circular_arc_point_2<CircularKernel>, unsigned>, where the unsigned integer is the multiplicity of the corresponding intersection point between obj1 and obj2"
- "Constructs the intersection elements between the two input objects and stores them in the OutputIterator in lexicographic order"

URL: https://doc.cgal.org/latest/Kernel_23/group__intersection__circular__grp.html
Access date: 2026-12-15

### planar_geo, Rust

- "Computations involving arc segments (e.g. finding the intersections between two arc segments or a circle and a line) are therefore as exact as possible within the limits of float precision."

URL: https://docs.rs/planar_geo/latest/planar_geo/
Access date: 2026-12-15

---

## 19. Polyline tessellation

### ezdxf (ezdxf.path.Path.flattening, upstream source)

- "Approximate path by vertices and use adaptive recursive flattening to approximate Bezier curves."
- "distance: maximum distance from the center of the curve to the center of the line segment between two approximation points to determine if a segment should be subdivided. segments: minimum segment count per Bezier curve"
- "Does not yield any vertices for empty paths, where only a start point is present! Flattening of Multi-Path objects is possible, but gaps are indistinguishable from line segments."
- "if distance == 0.0: raise ValueError(f"invalid max distance: 0.0")"

URL: https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/path/path.py
Access date: 2026-12-15

### ezdxf (ezdxf.math.arc_segment_count)

- "Returns the count of required segments for the approximation of an arc for a given maximum sagitta."

URL: https://ezdxf.readthedocs.io/en/stable/math/core.html
Access date: 2026-12-15

### Clipper2 (ArcTolerance)

- "The Clipper2 library approximates arcs by using series of relatively short straight line segments (see Trigonometry)."
- "Arc tolerance is user defined since there isn't an optimal number of line segments for any given arc radius (ie that perfectly balances curve approximation with performance)."

URL: https://github.com/PolyClipping/Clipper2/wiki/ClipperOffset-ArcTolerance
Access date: 2026-12-15

### svgpathtools (MIT)

- "def offset_curve(path, offset_distance, steps=1000): "Takes in a Path object, path, and a distance, offset_distance, and outputs an piecewise-linear approximation"
- The library is organised around segment classes: "Line, QuadraticBezier, CubicBezier, and Arc. There is also a fifth class, Path, whose objects are sequences of (connected or disconnected) path segment objects."

URL: https://pypi.org/project/svgpathtools/
Access date: 2026-12-15

### Clipper2 (project wiki, closed path handling)

- "Simple polygons are formed by single closed paths that don't self-intersect." and "Complex polygons are polygons that aren't simple, whether because they self-intersect or because they require more than one path to define their enclosed "filling" regions."

URL: https://github.com/PolyClipping/Clipper2/wiki/Overview
Access date: 2026-12-15

---

## 20. Edge cases across the above functions

### NaN and infinite values

Clipper2 Rust port (clipper2-rs, BSL-1.0), documenting the behaviour of the upstream C++ library:

- "A NaN or infinite offset delta, including one returned by a delta callback, is ClipperError::InvalidDelta."
- "Scaling rejects zero or non-finite factors with ClipperError::InvalidScale, and non-finite coordinates or rounded integer results outside MIN_COORD..=MAX_COORD with ClipperError::CoordinateOutOfRange."
- "Clipper64 and ClipperOffset reject integer coordinates outside MIN_COORD..=MAX_COORD with ClipperError::CoordinateOutOfRange. Upstream checks the range only when scaling floating-point input."
- "An invalid result is an error, rather than a successful empty path or tree."

URL: https://crates.io/crates/clipper2-rs/0.3.1
Access date: 2026-12-15

Boost.Geometry (release notes), on NaN and Infinity input:

- "is_simple and is_valid - Points that are NaN or Infinity"
- "Fix potential infinite loop in detail::has_spikes (the loop can happen if the points passed have NaN coordinates)"
- "Fix nan result in geographic distance."

URL: https://www.boost.org/doc/libs/1_74_0/libs/geometry/doc/html/geometry/release_notes.html
Access date: 2026-12-15

QWT technical report on polygon clipping (general-purpose research report, not a 2D CAD or kernel precedent):

- "NaN coordinates make every comparison false (always "outside")"
- "A NaN vertex always tests "outside", yet writes NaN into the output coordinates through the intersection formula (measured (nan, 100.0))."

URL: https://czyt1988.github.io/QWT/tech-report/polygon-clipping/
Access date: 2026-12-15

### Zero-length segments

CGAL (CGAL::Segment_2):

- "segment s is degenerate, if source and target are equal." (is_degenerate)

URL: https://doc.cgal.org/latest/Kernel_23/classCGAL_1_1Segment__2.html
Access date: 2026-12-15

geo, Rust (closest_point source):

- "let line_length = Euclidean.length(self); if line_length == F::zero() { // if we've got a zero length line, technically the entire line"

URL: https://docs.rs/geo/0.30.0/src/geo/algorithm/closest_point.rs.html
Access date: 2026-12-15

### Parallel and tangent inputs

ezdxf (intersection_line_line_2d and the circle/arc intersection helpers):

- "abs_tol=1e-10" in the signature of intersection_line_line_2d.
- "abs_tol - absolute tolerance for tests (e.g. test for tangents)"

URL: https://ezdxf.readthedocs.io/en/stable/math/core.html
Access date: 2026-12-15

CGAL (CGAL::Direction_2::counterclockwise_in_between):

- "returns true, iff d is not equal to d1, and while rotating counterclockwise starting at d1, d is reached strictly before d2 is reached."

URL: https://doc.cgal.org/latest/Kernel_23/classCGAL_1_1Direction__2.html
Access date: 2026-12-15

CGAL (kernel choice for exact predicates):

- "It provides exact geometric predicates, but geometric constructions are not exact in general."
- The predefined kernel list includes "CGAL::Exact_predicates_inexact_constructions_kernel" and "CGAL::Exact_predicates_exact_constructions_kernel".

URLs:
https://doc.cgal.org/latest/Kernel_23/classCGAL_1_1Exact__predicates__inexact__constructions__kernel.html
https://doc.cgal.org/latest/Kernel_23/group__kernel__predef.html
Access date: 2026-12-15

Boost.Geometry (robustness policy headers):

- The rescale policy header exposes "init_rescale_policy" with "min_point", "min_robust_point" and "factor" arguments, and the policy selection "struct rescale_policy_type { typedef no_rescale_policy type; };".

URL: https://www.boost.org/doc/libs/1_81_0/boost/geometry/policies/robustness/get_rescale_policy.hpp
Access date: 2026-12-15

### Range overflow

Clipper2 (project wiki, coordinate range):

- "Even though Path64 paths can be assigned using all 64bits, clipping can't be performed using quite this full range. At a minimum there must be room to allow integer addition and subtraction without overflow. To accommodate this (and the sign bit too), coordinates must remain within +-MAX_COORD (2^61 - 1, about 2.3 x 10^18)"
- "Most offset points are worked out by adding a displacement to an input coordinate in double precision. Beyond 2^53 (about 9 x 10^15) doubles can't hold every integer. Between 2^k and 2^(k+1) they are 2^(k-52) units apart."

URL: https://github.com/PolyClipping/Clipper2/wiki/Overview
Access date: 2026-12-15

clipper2-rs (coordinate range enforcement):

- "rejects coordinates outside MIN_COORD..=MAX_COORD with TriangulateError::CoordinateOutOfRange"

URL: https://crates.io/crates/clipper2-rs/0.3.1
Access date: 2026-12-15

### Degenerate and self-intersecting input polygons

Clipper2 (Area):

- "It's assumed that the path is closed and does not self-intersect."

URL: https://github.com/PolyClipping/Clipper2/wiki/Area
Access date: 2026-12-15

Clipper2 (project wiki, polygon classification):

- "Simple polygons are formed by single closed paths that don't self-intersect." and "Complex polygons are polygons that aren't simple, whether because they self-intersect or because they require more than one path to define their enclosed "filling" regions."

URL: https://github.com/PolyClipping/Clipper2/wiki/Overview
Access date: 2026-12-15

ezdxf (empty path):

- "Empty-Path - Contains only a start point, the length of the path is 0 and the methods Path.approximate(), Path.flattening() ..."

URL: https://ezdxf.readthedocs.io/en/stable/path.html
Access date: 2026-12-15

---

## 21. Items with fewer than three verified 2D CAD or kernel precedents

The following items of the unit list have fewer than three independently verified precedents among 2D CAD systems and geometric kernels. Where only general-purpose references exist, this is stated.

1. **Angle normalization to [0,2pi)** - One 2D CAD/kernel precedent with an explicitly documented closed range: ezdxf (arc_angle_span_deg/arc_angle_span_rad, range [0, 360] with a documented full-circle special case). Boost.Geometry azimuth documents "Azimuth in radians" and its conformance note contrasts PostGIS "result normalized to range 0 to pi instead of range -pi to pi", which documents a signed range rather than a [0,2pi) range. The two crates that state a [0, 2pi) range exactly (angular, angular-units) are general-purpose angle libraries, not 2D CAD or geometric kernels.

2. **Circle-circle intersection** - Two verified precedents: CGAL (2D Circular Kernel, with multiplicity-tagged intersection points) and planar_geo ("finding the intersections between two arc segments"). No additional 2D CAD system or kernel with a documented circle-circle intersection routine was verified.

3. **Variable polygon offset** - One 2D CAD/kernel with a documented per-vertex or per-call varying offset amount: Clipper2 (DeltaCallback64, "a delta callback that gives each vertex its own delta"). ClipperLib 6.4 and AutoCAD document a single offset amount per path set or per command invocation. svgpathtools documents a single offset_distance with a step count.

4. **Cohen-Sutherland line clipping to an axis-aligned box** - No 2D CAD system or geometric kernel with a documented Cohen-Sutherland implementation was verified. The verified material is the Wikipedia article, the ISC-licensed mapbox/lineclip implementation, the 1974 ACM paper, and the Wikipedia article on Liang-Barsky; all are general-purpose graphics references rather than CAD-kernel precedents.

5. **Bulge tessellation** - Two verified 2D CAD/kernel precedents with a documented tolerance parameter: ezdxf (arc_segment_count, "maximum sagitta"; Path.flattening with a maximum distance) and Clipper2 (ArcTolerance, arcs approximated by "series of relatively short straight line segments").

6. **Arc angle membership** - Two verified 2D CAD/kernel precedents: CGAL (Direction_2::counterclockwise_in_between, and Circular_arc_2 with counterclockwise source-to-target orientation) and ezdxf (arc_angle_span_deg/rad, and ConstructionArc with angle_span, start_angle_rad, end_angle_rad). No additional 2D CAD system or kernel with a documented angle-in-arc-span test was verified.

7. **Line-circle intersection** - Two verified 2D CAD/kernel precedents with a documented result count: ezdxf (0 / 1 tangent or touching / 2 points, with an absolute tolerance parameter) and CGAL (2D Circular Kernel, multiplicity-tagged intersection points). planar_geo states the computation exists but the documentation page read did not expose a result-count contract.

8. **Point-segment distance and closest point on segment** - Four verified 2D CAD/kernel precedents (JTS, Boost.Geometry, geo, ezdxf). Of these, only the geo source exposes the clamping behaviour explicitly in text: "check the cases where the closest point is "outside" the line" and "if t < F::zero() { return Closest::SinglePoint(self.start.into());".

9. **Line-arc intersection** - Three verified 2D CAD/kernel precedents: ezdxf (0 / 1 / 2 points with a tolerance parameter), CGAL (2D Circular Kernel, Line_2 against Circular_arc_2 with multiplicity), planar_geo (arc-arc and arc-line intersection stated in the crate description).
